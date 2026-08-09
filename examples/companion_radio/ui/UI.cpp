#include "./UI.h"

#include "./Applet.h"
#include "./Events.h"
#include "./NearbyRepeaters.h"
#include "./Persistence.h"
#include "./Renderer.h"
#include "./SystemApplet.h"
#include "./Tile.h"
#include "./WindowManager.h"

#include <assert.h>

// Get or create the singleton
InkCore::UI *InkCore::UI::getInstance()
{
    // Create the singleton instance of our class, if not yet done
    static UI *instance = nullptr;
    if (!instance) {
        instance = new UI;

        instance->persistence = new Persistence;
        instance->windowManager = new WindowManager;
        instance->renderer = new Renderer;
        instance->events = new Events;
        instance->nearbyRepeaters = new NearbyRepeaters;
    }

    return instance;
}

// Connect the (fully set-up) E-Ink driver to InkCore
// Should happen in your variant's nicheGraphics.h file, before UI::begin is called
void InkCore::UI::setDriver(Drivers::EInk *driver)
{
    renderer->setDriver(driver);
}

// Set the target number of FAST display updates in a row, before a FULL update is used for display health
// This value applies only to updates with an UNSPECIFIED update type
// If explicitly requested FAST updates exceed this target, the stressMultiplier parameter determines how many
// subsequent FULL updates will be performed, in an attempt to restore the display's health
void InkCore::UI::setDisplayResilience(uint8_t fastPerFull, float stressMultiplier)
{
    renderer->setDisplayResilience(fastPerFull, stressMultiplier);
}

// Pass MeshCore's serial interface to the InkCore UI
// This object lives in the example's main.cpp, and there doesn't seem to be a more convenient way to get at it
// We only need it to enable / disable bluetooth
void InkCore::UI::setSerialInterface(BaseSerialInterface *serial)
{
    this->serial = serial;
}

// Register a user applet with InkCore
// A variant's nicheGraphics.h file should instantiate your chosen applets, then pass them to this method
// Passing an applet to this method is all that is required to make it available to the user in your InkCore build
void InkCore::UI::addApplet(const char *name, Applet *a, bool defaultActive, bool defaultAutoshow, uint8_t onTile)
{
    windowManager->addApplet(name, a, defaultActive, defaultAutoshow, onTile);
}

// Start InkCore!
// Call this only after you have configured InkCore
void InkCore::UI::begin()
{
    persistence->load();

    windowManager->begin();
    events->begin();
    renderer->begin();
    // LogoApplet shows boot screen here
}

// Call this when your user button gets a short press
// Should be connected to an input source in nicheGraphics.h (NicheGraphics::Inputs::TwoButton?)
void InkCore::UI::shortpress()
{
    events->onButtonShort();
}

// Call this when your user button gets a long press
// Should be connected to an input source in nicheGraphics.h (NicheGraphics::Inputs::TwoButton?)
void InkCore::UI::longpress()
{
    events->onButtonLong();
}

// Call this when a 4-directional input is moved upwards
// Should be connected to an input source in nicheGraphics.h
void InkCore::UI::joystickUp()
{
    events->onJoystick(Events::JoystickInput::UP);
}

// Call this when a 4-directional input is moved downwards
// Should be connected to an input source in nicheGraphics.h
void InkCore::UI::joystickDown()
{
    events->onJoystick(Events::JoystickInput::DOWN);
}

// Call this when a 4-directional input is moved leftwards
// Should be connected to an input source in nicheGraphics.h
void InkCore::UI::joystickLeft()
{
    events->onJoystick(Events::JoystickInput::LEFT);
}

// Call this when a 4-directional input is moved rightwards
// Should be connected to an input source in nicheGraphics.h
void InkCore::UI::joystickRight()
{
    events->onJoystick(Events::JoystickInput::RIGHT);
}

// Call this when the center button of a joystick is pressed down
// This is specifically the "OK" / "Select" input, not one of the directions
void InkCore::UI::joystickCenter()
{
    events->onJoystick(Events::JoystickInput::CENTER);
}

// Call this when a 4-directional input is moved upwards, relative to the display's rotation
// Should be connected to an input source in nicheGraphics.h
void InkCore::UI::joystickRelativeUp()
{
    events->onJoystick(Events::JoystickInput::UP, true);
}

// Call this when a 4-directional input is moved downwards, relative to the display's rotation
// Should be connected to an input source in nicheGraphics.h
void InkCore::UI::joystickRelativeDown()
{
    events->onJoystick(Events::JoystickInput::DOWN, true);
}

// Call this when a 4-directional input is moved leftwards, relative to the display's rotation
// Should be connected to an input source in nicheGraphics.h
void InkCore::UI::joystickRelativeLeft()
{
    events->onJoystick(Events::JoystickInput::LEFT, true);
}

// Call this when a 4-directional input is moved rightwards, relative to the display's rotation
// Should be connected to an input source in nicheGraphics.h
void InkCore::UI::joystickRelativeRight()
{
    events->onJoystick(Events::JoystickInput::RIGHT, true);
}

// Call this when keyboard sends a char
void InkCore::UI::keyboard(char c)
{
    events->onKey(c);
}

// Call this when keyboard sends a special key (non-printable)
// E.g. arrows, enter, hotkeys etc
void InkCore::UI::keyboard(Inputs::SpecialKey k)
{
    events->onKey(k);
}

// Call this when *any* packet arrives
void InkCore::UI::handlePacket(mesh::Packet *packet)
{
    nearbyRepeaters->onPacket(packet);
    events->onPacket(packet); // Offer to applets
}

// Call this when we receive data directed to us (onPeerDataRecv)
// We're not intending to actually parse this packet, just react to its arrival
// Includes contact messages
void InkCore::UI::handlePeerData(mesh::Packet *packet, uint8_t type, ContactInfo &from)
{
    events->onPeerData(packet, type, from);
}

// Call this when we receive data directed to us (onGroupDataRecv)
// We're not intending to actually parse this packet, just react to its arrival
// Includes channel messages
void InkCore::UI::handleGroupData(mesh::Packet *packet, uint8_t type, const mesh::GroupChannel &channel)
{
    events->onGroupData(packet, type, channel);
}

// Call this when we receive an advert
void InkCore::UI::handleAdvert(ContactInfo &contact)
{
    events->onAdvert(contact);
}

void InkCore::UI::handleNearbyRepeater(ContactInfo &contact)
{
    events->onNearbyRepeater(contact);
}

// Call this to pass a Meshcore text message received from a contact
void InkCore::UI::handleContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text)
{
    events->onContactMessage(from, pkt, sender_timestamp, text);
}

// Call this to pass a Meshcore text message received via channel
void InkCore::UI::handleChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, const char *text)
{
    events->onChannelMessage(channel, pkt, timestamp, text);
}

// Call this when our node is sending a text message to a channel
void InkCore::UI::handleSendChannelMessage(uint32_t timestamp, mesh::GroupChannel &channel, const char *sender_name,
                                           const char *text, int text_len)
{
    events->onSendChannelMessage(timestamp, channel, sender_name, text, text_len);
}

// Call this when messages are stored or retrieved for a disconnected client app
void InkCore::UI::handleOfflineQueueChange(uint32_t queueLength)
{
    events->onOfflineQueueChange(queueLength);
}

// Call when bluetooth pairing begins
void InkCore::UI::handleBLEPairing(std::string deviceName, std::string passKey)
{
    events->onBLEPairing(deviceName, passKey);
}

// Call when bluetooth is connected
// May be *after* pairing complete
void InkCore::UI::handleBLEConnect()
{
    events->onBLEConnect();
}

// Call during initial boot, before lengthy formatting process begins
void InkCore::UI::handleFormat()
{
    events->onFormat();
}

// Call when bluetooth is disconnected
// May be after pairing fails
void InkCore::UI::handleBLEDisconnect()
{
    events->onBLEDisconnect();
}

// Cycle the next user applet to the foreground
// Only activated applets are cycled
// If user has a multi-applet layout, the applets will cycle on the "focused tile"
void InkCore::UI::nextApplet()
{
    windowManager->nextApplet();
}

// Similar to UI:nextApplet, except we iterate backwards through the list of applets
// Useful for inputs like joystick
void InkCore::UI::previousApplet()
{
    windowManager->nextApplet(true); // Seek in reverse direction
}

// Show the menu (on the the focused tile)
// The applet previously displayed there will be restored once the menu closes
void InkCore::UI::openMenu()
{
    windowManager->openMenu();
}

// Show the SendMessageApplet,
// which devices with a connected keyboard can use to send a message
void InkCore::UI::composeMessage()
{
    windowManager->composeMessage();
}

// In layouts where multiple applets are shown at once, change which tile is focused
// The focused tile in the one which cycles applets on button short press, and displays menu on long press
void InkCore::UI::nextTile()
{
    windowManager->nextTile();
}

// Similar to UI::nextTile, except we cycle backwards through the tiles
// Useful with a joystick. Only noticeable on layouts with more than two tiles.
void InkCore::UI::previousTile()
{
    windowManager->nextTile(true); // Seek in reverse direction
}

// Rotate the display image by 90 degrees
void InkCore::UI::rotate()
{
    windowManager->rotate();
}

// Show / hide the battery indicator in top-right
void InkCore::UI::toggleBatteryIcon()
{
    windowManager->toggleBatteryIcon();
}

void InkCore::UI::shutdown()
{
    events->shutdown();
}

void InkCore::UI::reboot()
{
    events->reboot();
}

void InkCore::UI::erase()
{
    clearFlashData();
}

void InkCore::UI::invertColor(bool invert)
{
    renderer->invertColor(invert);
}

// An applet asking for the display to be updated
// This does not occur immediately
// Instead, rendering is scheduled ASAP, for the next Renderer::runOnce call
// This allows multiple applets to observe the same event, and then share the same opportunity to update
// Applets should requestUpdate, whether or not they are currently displayed ("foreground")
// This is because they *might* be automatically brought to foreground by WindowManager::autoshow
void InkCore::UI::requestUpdate()
{
    renderer->requestUpdate();
}

// Demand that the display be updated
// Ignores all diplomacy:
//  - the display *will* update
//  - the specified update type *will* be used
// If the async parameter is false, code flow is blocked while the update takes place
void InkCore::UI::forceUpdate(EInk::UpdateTypes type, bool async)
{
    renderer->forceUpdate(type, async);
}

// Wait for any in-progress display update to complete before continuing
void InkCore::UI::awaitUpdate()
{
    renderer->awaitUpdate();
}

// Ask the window manager to potentially bring a different user applet to foreground
// An applet will be brought to foreground if it has just received new and relevant info
// For Example: AllMessagesApplet has just received a new text message
// Permission for this autoshow behavior is granted by the user, on an applet-by-applet basis
// If autoshow brings an applet to foreground, an InkCore notification will not be generated for the same event
void InkCore::UI::autoshow()
{
    windowManager->autoshow();
}

// Tell the window manager that the Persistence::Settings value for applet activation has changed,
// and that it should reconfigure accordingly.
// This is triggered at boot, or when the user enables / disabled applets via the on-screen menu
void InkCore::UI::updateAppletSelection()
{
    windowManager->changeActivatedApplets();
}

// Tell the window manager that the Persistence::Settings value for layout or rotation has changed,
// and that it should reconfigure accordingly.
// This is triggered at boot, or by rotate / layout options in the on-screen menu
void InkCore::UI::updateLayout()
{
    windowManager->changeLayout();
}

// Width of the display, in the context of the current rotation
uint16_t InkCore::UI::width()
{
    return renderer->width();
}

// Height of the display, in the context of the current rotation
uint16_t InkCore::UI::height()
{
    return renderer->height();
}

// A collection of any user tiles which do not have a valid user applet
// This can occur in various situations, such as when a user enables fewer applets than their layout has tiles
// The tiles (and which regions the occupy) are private information of the window manager
// The renderer needs to know which regions (if any) are empty,
// in order to fill them with a "placeholder" pattern.
// -- There may be a tidier way to accomplish this --
std::vector<InkCore::Tile *> InkCore::UI::getEmptyTiles()
{
    return windowManager->getEmptyTiles();
}

// The number of heard repeaters to which we have a direct connection
uint32_t InkCore::UI::getNearbyRepeaterCount()
{
    return nearbyRepeaters->getCount();
}

// Names of repeaters we have heard, to which we have a direct connection
std::list<InkCore::NodeObservation> InkCore::UI::getNearbyRepeaterObservations()
{
    return nearbyRepeaters->getList();
}

// MeshCore's serial interface, created in the example's main.cpp file
BaseSerialInterface *InkCore::UI::getSerialInterface()
{
    assert(serial); // Make sure serial was passed during inkcore_init
    return serial;
}

// Get a system applet by its name
// This isn't particularly elegant, but it does avoid:
// - passing around a big set of references
// - having two sets of references (systemApplet vector for iteration)
InkCore::SystemApplet *InkCore::UI::getSystemApplet(const char *name)
{
    for (SystemApplet *sa : systemApplets) {
        if (strcmp(name, sa->name) == 0)
            return sa;
    }

    assert(false); // Invalid name
}

// Place a pixel into the image buffer
// The x and y coordinates are in the context of the current display rotation
// - Applets pass "relative" pixels to tiles
// - Tiles pass translated pixels to this method
// - this methods (Renderer) places rotated pixels into the image buffer
// This method provides the final formatting step required. The image buffer is suitable for writing to display
void InkCore::UI::drawPixel(int16_t x, int16_t y, Color c)
{
    renderer->handlePixel(x, y, c);
}