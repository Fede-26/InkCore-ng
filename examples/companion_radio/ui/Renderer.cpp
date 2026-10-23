#include "./Renderer.h"

#include "./Applet.h"
#include "./SystemApplet.h"
#include "./Tile.h"

#include <assert.h>

InkCore::Renderer::Renderer() : OSThread("Renderer")
{
    // Nothing for the timer to do just yet
    OSThread::disable();

    // Convenient references
    ui = UI::getInstance();
    settings = &ui->persistence->settings;
}

// Connect the (fully set-up) E-Ink driver to InkCore
// Should happen in your variant's nicheGraphics.h file, before InkCore::begin is called
void InkCore::Renderer::setDriver(Drivers::EInk *driver)
{
    // Make sure not already set
    if (this->driver) {
        MESH_DEBUG_PRINTLN("ERROR: Driver already set");
        delay(2000); // Wait for native serial..
        assert(false);
    }

    // Store the driver which was created in setupNicheGraphics()
    this->driver = driver;

    // Determine the dimensions of the image buffer, in bytes.
    // Along rows, pixels are stored 8 per byte.
    // Not all display widths are divisible by 8. Need to make sure bytecount accommodates padding for these.
    imageBufferWidth = ((driver->width - 1) / 8) + 1;
    imageBufferHeight = driver->height;

    // Allocate the image buffer
    imageBuffer = new uint8_t[imageBufferWidth * imageBufferHeight];
}

// Set the target number of FAST display updates in a row, before a FULL update is used for display health
// This value applies only to updates with an UNSPECIFIED update type
// If explicitly requested FAST updates exceed this target, the stressMultiplier parameter determines how many
// subsequent FULL updates will be performed, in an attempt to restore the display's health
void InkCore::Renderer::setDisplayResilience(uint8_t fastPerFull, float stressMultiplier)
{
    displayHealth.fastPerFull = fastPerFull;
    displayHealth.stressMultiplier = stressMultiplier;
}

void InkCore::Renderer::begin()
{
    // If white-on-black, tell driver to use a black border
    // May not be implemented for all drivers
    if (settings->invertColor)
        driver->setBorderColor(Drivers::EInk::BorderColor::BLACK);

    forceUpdate(Drivers::EInk::UpdateTypes::FULL, false);
}

// Set a flag, which will be picked up by runOnce, ASAP.
// Quite likely, multiple applets will all want to respond to one event (Observable, etc)
// Each affected applet can independently call requestUpdate(), and all share the one opportunity to render, at next runOnce
void InkCore::Renderer::requestUpdate()
{
    requested = true;

    // We will run the thread as soon as we loop(),
    // after all Applets have had a chance to observe whatever event set this off
    OSThread::setIntervalFromNow(0);
    OSThread::enabled = true;
/*     runASAP = true;
 */}

// requestUpdate will not actually update if no requests were made by applets which are actually visible
// This can occur, because applets requestUpdate even from the background,
// in case the user's autoshow settings permit them to be moved to foreground.
// Sometimes, however, we will want to trigger a display update manually, in the absence of any sort of applet event
// Display health, for example.
// In these situations, we use forceUpdate
void InkCore::Renderer::forceUpdate(Drivers::EInk::UpdateTypes type, bool async)
{
    requested = true;
    forced = true;
    displayHealth.forceUpdateType(type);

    // Normally, we need to start the timer, in case the display is busy and we briefly defer the update
    if (async) {
        // We will run the thread as soon as we loop(),
        // after all Applets have had a chance to observe whatever event set this off
        OSThread::setIntervalFromNow(0);
        OSThread::enabled = true;
/*         runASAP = true;
 */    }

    // If the update is *not* asynchronous, we begin the render process directly here
    // so that it can block code flow while running
    else
    render(false);
}

// Wait for any in-progress display update to complete before continuing
void InkCore::Renderer::awaitUpdate()
{
    if (driver->busy()) {
        MESH_DEBUG_PRINTLN("Waiting for display");
        driver->await(); // Wait here for update to complete
    }
}

// Set a ready-to-draw pixel into the image buffer
// All rotations / translations have already taken place: this buffer data is formatted ready for the driver
void InkCore::Renderer::handlePixel(int16_t x, int16_t y, Color c)
{
    rotatePixelCoords(&x, &y);

    uint32_t byteNum = (y * imageBufferWidth) + (x / 8); // X data is 8 pixels per byte
    uint8_t bitNum = 7 - (x % 8); // Invert order: leftmost bit (most significant) is leftmost pixel of byte.

    bitWrite(imageBuffer[byteNum], bitNum, c);
}

// Width of the display, relative to rotation
uint16_t InkCore::Renderer::width()
{
    if (settings->rotation % 2)
        return driver->height;
    else
        return driver->width;
}

// Height of the display, relative to rotation
uint16_t InkCore::Renderer::height()
{
    if (settings->rotation % 2)
        return driver->width;
    else
        return driver->height;
}

// Runs at regular intervals
// - postponing render: until next loop(), allowing all applets to be notified of some Mesh event before render
// - queuing another render: while one is already is progress
int32_t InkCore::Renderer::runOnce()
{
    // If an applet asked to render, and hardware is able, lets try now
    if (requested && !driver->busy()) {
        render();
    }

    // If our render() call failed, try again shortly
    // otherwise, stop our thread until next update due
    if (requested)
        return 250UL;
    else
        return OSThread::disable();
}

// Applies the system-wide rotation to pixel positions
// This step is applied to image data which has already been translated by a Tile object
// This is the final step before the pixel is placed into the image buffer
// No return: values of the *x and *y parameters are modified by the method
void InkCore::Renderer::rotatePixelCoords(int16_t *x, int16_t *y)
{
    // Apply a global rotation to pixel locations
    int16_t x1 = 0;
    int16_t y1 = 0;
    switch (settings->rotation) {
    case 0:
        x1 = *x;
        y1 = *y;
        break;
    case 1:
        x1 = (driver->width - 1) - *y;
        y1 = *x;
        break;
    case 2:
        x1 = (driver->width - 1) - *x;
        y1 = (driver->height - 1) - *y;
        break;
    case 3:
        x1 = *y;
        y1 = (driver->height - 1) - *x;
        break;
    }
    *x = x1;
    *y = y1;
}

// Make an attempt to gather image data from some / all applets, and update the display
// Might not be possible right now, if update already is progress.
void InkCore::Renderer::render(bool async)
{
    // Make sure the display is ready for a new update
    if (async) {
        // Previous update still running, Will try again shortly, via runOnce()
        if (driver->busy())
            return;
    } else {
        // Wait here for previous update to complete
        driver->await();
    }

    // Determine if a system applet has requested exclusive rights to request an update,
    // or exclusive rights to render
    checkLocks();

    // (Potentially) change applet to display new info,
    // then check if this newly displayed applet makes a pending notification redundant
    ui->autoshow();

    // Check whether the battery icon and or message queue icon should be drawn
    // Considers user prefs and requests from applets
    ui->updateIcons();

    // If an update is justified.
    // We don't know this until after autoshow has run, as new applets may now be in foreground
    if (shouldUpdate()) {

        // Decide which technique the display will use to change image
        // Done early, as rendering resets the Applets' requested types
        Drivers::EInk::UpdateTypes updateType = decideUpdateType();

        // Render the new image
        clearBuffer();
        renderUserApplets();
        renderPlaceholders();
        renderSystemApplets();

        // Invert Buffer if set by user
        if (settings->invertColor) {
            for (size_t i = 0; i < imageBufferWidth * imageBufferHeight; ++i) {
                imageBuffer[i] = ~imageBuffer[i];
            }
        }

        // Tell display to begin process of drawing new image
        driver->update(imageBuffer, updateType);

        // If not async, wait here until the update is complete
        if (!async)
            driver->await();
    }

    // Our part is done now.
    // If update is async, the display hardware is still performing the update process,
    // but that's all handled by NicheGraphics::Drivers::EInk

    // Tidy up, ready for a new request
    clearAppletFlags();
    requested = false;
    forced = false;
}

// Manually fill the image buffer with WHITE
// Clears any old drawing
// Note: benchmarking revealed that this is *much* faster than setting pixels individually
// So much so that it's more efficient to re-render all applets,
// rather than rendering selectively, and manually blanking a portion of the display
void InkCore::Renderer::clearBuffer()
{
    memset(imageBuffer, 0xFF, imageBufferHeight * imageBufferWidth);
}

void InkCore::Renderer::checkLocks()
{
    lockRendering = nullptr;
    lockRequests = nullptr;

    for (SystemApplet *sa : ui->systemApplets) {
        if (!lockRendering && sa->lockRendering && sa->isForeground()) {
            lockRendering = sa;
        }
        if (!lockRequests && sa->lockRequests && sa->isForeground()) {
            lockRequests = sa;
        }
    }
}

bool InkCore::Renderer::shouldUpdate()
{
    bool should = false;

    // via forceUpdate
    should |= forced;

    // via a system applet (which has locked update requests)
    if (lockRequests) {
        should |= lockRequests->wantsToRender();
        return should; // Early exit - no other requests considered
    }

    // via system applet (not locked)
    for (SystemApplet *sa : ui->systemApplets) {
        if (sa->wantsToRender()    // This applet requested
            && sa->isForeground()) // This applet is currently shown
        {
            should = true;
            break;
        }
    }

    // via user applet
    for (Applet *ua : ui->userApplets) {
        if (ua                     // Tile has valid applet
            && ua->wantsToRender() // This applet requested display update
            && ua->isForeground()) // This applet is currently shown
        {
            should = true;
            break;
        }
    }

    return should;
}

// Determine which type of E-Ink update the display will perform, to change the image.
// Considers the needs of the various applets, then weighs against display health.
// An update type specified by forceUpdate will be granted with no further questioning.
InkCore::Drivers::EInk::UpdateTypes InkCore::Renderer::decideUpdateType()
{
    // Ask applets which update type they would prefer
    // Some update types take priority over others

    // No need to consider the "requests" if somebody already forced an update
    if (!forced) {
        // User applets
        for (Applet *ua : ui->userApplets) {
            if (ua && ua->isForeground())
                displayHealth.requestUpdateType(ua->wantsUpdateType());
        }
        // System Applets
        for (SystemApplet *sa : ui->systemApplets) {
            if (sa && sa->isForeground())
                displayHealth.requestUpdateType(sa->wantsUpdateType());
        }
    }

    return displayHealth.decideUpdateType();
}

// Run the drawing operations of any user applets which are currently displayed
// Pixel output is placed into the framebuffer, ready for handoff to the EInk driver
void InkCore::Renderer::renderUserApplets()
{
    // Don't render user applets if a system applet has demanded the whole display to itself
    if (lockRendering)
        return;

    // Render any user applets which are currently visible
    for (Applet *ua : ui->userApplets) {
        if (ua && ua->isActive() && ua->isForeground()) {
#ifdef MESH_DEBUG
            uint32_t start = millis();
#endif
            ua->render(); // Draw!
#ifdef MESH_DEBUG
            uint32_t stop = millis();
            MESH_DEBUG_PRINTLN("%s took %dms to render", ua->name, stop - start);
#endif
        }
    }
}

// Run the drawing operations of any system applets which are currently displayed
// Pixel output is placed into the framebuffer, ready for handoff to the EInk driver
void InkCore::Renderer::renderSystemApplets()
{
    SystemApplet *battery = ui->getSystemApplet("BatteryIcon");
    SystemApplet *menu = ui->getSystemApplet("Menu");
    SystemApplet *queue = ui->getSystemApplet("QueueIcon");
    /* -- Notifications are mothballed --
    SystemApplet *notifications = ui->getSystemApplet("Notification");
    */

    // Each system applet
    for (SystemApplet *sa : ui->systemApplets) {

        // Skip if not shown
        if (!sa->isForeground())
            continue;

        // Skip if locked by another applet
        if (lockRendering && lockRendering != sa)
            continue;

        assert(sa->getTile());

#ifdef MESH_DEBUG
        uint32_t start = millis();
#endif
        sa->render(); // Draw!
#ifdef MESH_DEBUG
        uint32_t stop = millis();
        MESH_DEBUG_PRINTLN("%s took %dms to render", sa->name, stop - start);
#endif
    }
}

// In some situations (e.g. layout or applet selection changes),
// a user tile can end up without an assigned applet.
// In this case, we will fill the empty space with diagonal lines.
void InkCore::Renderer::renderPlaceholders()
{
    // Don't fill empty space with placeholders if a system applet wants exclusive use of the display
    if (lockRendering)
        return;

    // Ask the window manager which tiles are empty
    std::vector<Tile *> emptyTiles = ui->getEmptyTiles();

    // No empty tiles
    if (emptyTiles.size() == 0)
        return;

    SystemApplet *placeholder = ui->getSystemApplet("Placeholder");

#ifdef MESH_DEBUG
    uint32_t start = millis();
#endif

    for (Tile *t : emptyTiles) {
        t->assignApplet(placeholder);
        placeholder->render();
        t->assignApplet(nullptr);
    }

#ifdef MESH_DEBUG
    uint32_t stop = millis();
    MESH_DEBUG_PRINTLN("Placeholders took %dms to render", stop - start);
#endif
}

// Reset any requests made by applets, ready for next render
// (A clean up stage)
void InkCore::Renderer::clearAppletFlags()
{
    for (Applet *ua : ui->userApplets)
        ua->clearFlags();

    for (Applet *sa : ui->systemApplets)
        sa->clearFlags();
}

void InkCore::Renderer::invertColor(bool invert)
{
    settings->invertColor = invert;
    if (invert)
        driver->setBorderColor(EInk::BorderColor::BLACK);
    else
        driver->setBorderColor(EInk::BorderColor::WHITE);

    forceUpdate(Drivers::EInk::UpdateTypes::FULL); // Full refresh because partial may not drive the border
}