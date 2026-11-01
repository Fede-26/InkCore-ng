#include "./LogoApplet.h"

#include "MyMesh.h"

InkCore::LogoApplet::LogoApplet() : OSThread("LogoApplet")
{
    OSThread::setIntervalFromNow(4 * 1000UL);
    OSThread::enabled = true;

    fontTitle = fontMedium;
    textLeft = "";
    textRight = "";
    textTitle1 = FIRMWARE_VERSION;
#if defined(MESH_DEBUG) && MESH_DEBUG == 1
    textTitle2 = "DEBUG";
#endif

    bringToForeground();
    // This is then drawn with a FULL refresh by Renderer::begin
}

void InkCore::LogoApplet::onRender()
{
    // Size  of the region which the logo should "scale to fit"
    uint16_t logoWLimit = X(0.8);
    uint16_t logoHLimit = Y(0.5);

    // Get the max width and height we can manage within the region, while still maintaining aspect ratio
    uint16_t logoW = getLogoWidth(logoWLimit, logoHLimit);
    uint16_t logoH = getLogoHeight(logoWLimit, logoHLimit);

    // Where to place the center of the logo
    int16_t logoCX = X(0.5);
    int16_t logoCY = Y(0.5 - 0.05);

    // Invert colors if black-on-white
    // Used during shutdown, to report display health
    // Todo: handle this in InkCore::Renderer instead
    if (inverted) {
        fillScreen(BLACK);
        setTextColor(WHITE);
    }

    drawLogo(logoCX, logoCY, logoW, logoH, inverted ? WHITE : BLACK);

    if (!textLeft.empty()) {
        setFont(fontSmall);
        printAt(0, 0, textLeft, LEFT, TOP);
    }

    if (!textRight.empty()) {
        setFont(fontSmall);
        printAt(X(1), 0, textRight, RIGHT, TOP);
    }

    if (!textTitle1.empty()) {
        int16_t logoB = logoCY + (logoH / 2); // Bottom of the logo
        setFont(fontTitle);
        printAt(X(0.5), logoB + Y(0.1), textTitle1, CENTER, TOP);
    }

    if (!textTitle2.empty()) {
        setFont(fontTitle);
        uint16_t lh = getLineHeight();
        int16_t logoB = logoCY + (logoH / 2) + lh; // Below textTitle1
        printAt(X(0.5), logoB + Y(0.1), textTitle2, CENTER, TOP);
    }
}

void InkCore::LogoApplet::onForeground()
{
    SystemApplet::lockRendering = true;
    SystemApplet::lockRequests = true;
    SystemApplet::handleInput = true; // We don't actually use this input. Just blocking other applets from using it.
}

void InkCore::LogoApplet::onBackground()
{
    SystemApplet::lockRendering = false;
    SystemApplet::lockRequests = false;
    SystemApplet::handleInput = false;

    // Need to force an update, as a polite request wouldn't be honored, seeing how we are now in the background
    // Usually, onBackground is followed by another applet's onForeground (which requests update), but not in this case
    ui->forceUpdate(EInk::UpdateTypes::FULL);
}

// Begin displaying the screen which is shown at shutdown
void InkCore::LogoApplet::onShutdown()
{
    bringToForeground();

    textLeft = "";
    textRight = "";
    textTitle1 = STR_SHUTTINGDOWN "...";
    textTitle2 = "";
    fontTitle = fontSmall;

    // Draw a shutting down screen, twice.
    // Once white on black, once black on white.
    // Intention is to restore display health.

    inverted = true;
    ui->forceUpdate(Drivers::EInk::FULL, false);
    delay(1000); // Cooldown. Back to back updates aren't great for health.
    inverted = false;
    ui->forceUpdate(Drivers::EInk::FULL, false);
    delay(1000); // Cooldown

    // Prepare for the powered-off screen now
    // We can change these values because the initial "shutting down" screen has already rendered at this point
    textLeft = "";
    textRight = "";
    textTitle1 = the_mesh.getNodeName();
    textTitle2 = "";
    fontTitle = fontMedium;

    // This is then drawn by InkCore::Events::onShutdown, with a blocking FULL update, after InkCore's flash write is complete
}

void InkCore::LogoApplet::onReboot()
{
    bringToForeground();

    textLeft = "";
    textRight = "";
    textTitle1 = STR_REBOOTING "...";
    textTitle2 = "";
    fontTitle = fontSmall;

    ui->forceUpdate(Drivers::EInk::FULL, false);
    // Perform the update right now, waiting here until complete
}

// When formatting on initial boot
void InkCore::LogoApplet::onFormat()
{
    textLeft = "";
    textRight = "";
    textTitle1 = STR_FORMATTING_1;
    textTitle2 = STR_FORMATTING_2;
    fontTitle = fontMedium;

    ui->forceUpdate(InkCore::Drivers::EInk::FULL, false);
    // Perform the update right now, waiting here until complete
}

int32_t InkCore::LogoApplet::runOnce()
{
    sendToBackground();
    return OSThread::disable();
}