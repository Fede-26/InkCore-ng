/*

    InkCore UI's main class
    - singleton
    - mediator between the various components

*/

#pragma once

#include "./EInk/EInk.h"

#include "Inputs/SpecialKeys.h"
#include "NearbyRepeaters.h"

#include "Mesh.h"
#include "helpers/ContactInfo.h"
#include "helpers/MultiSerialInterface.h"

#include <list>
#include <string>
#include <u8g2_fonts.h>
#include <vector>

namespace InkCore
{

// Color, understood by display controller IC (as bit values)
// Also suitable for use as AdafruitGFX colors
enum Color : uint8_t {
    BLACK = 0,
    WHITE = 1,
};

class Applet;
class Events;
class NearbyRepeaters;
class Persistence;
class Renderer;
class SystemApplet;
class Tile;
class WindowManager;

class UI
{
  public:
    static UI *getInstance(); // Access to this singleton class

    // Configuration
    // - before UI::begin, in variant nicheGraphics.h,

    void setDriver(Drivers::EInk *driver);
    void setDisplayResilience(uint8_t fastPerFull = 5, float stressMultiplier = 2.0);
    void setSerialInterfaces(MultiSerialInterface *interfaceManager);
    void addApplet(const char *name, Applet *a, bool defaultActive = false, bool defaultAutoshow = false, uint8_t onTile = -1);

    void begin();

    // Handle user-button press
    // - connected to an input source, in variant nicheGraphics.h

    void shortpress();
    void longpress();

    // Handle input from a 4-direction "joystick style" input device
    // - connected to an input source, in variant nicheGraphics.h

    void joystickUp();
    void joystickDown();
    void joystickLeft();
    void joystickRight();
    void joystickCenter(); // "OK", "Select"

    void joystickRelativeUp();    // Towards top of rotated display
    void joystickRelativeDown();  // Towards bottom of rotated display
    void joystickRelativeLeft();  // Towards left of rotated display
    void joystickRelativeRight(); // Towards right of rotated display

    // Handle input from a keyboard
    void keyboard(char c);
    void keyboard(Inputs::SpecialKey k);

    // Handle mesh events

    void handlePacket(mesh::Packet *packet);
    void handlePeerData(mesh::Packet *packet, uint8_t type, ContactInfo &from);
    void handleGroupData(mesh::Packet *packet, uint8_t type, const mesh::GroupChannel &channel);

    void handleAdvert(ContactInfo &contact);
    void handleNearbyRepeater(ContactInfo &contact);
    void handleContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text);
    void handleChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, const char *text);
    void handleSendChannelMessage(uint32_t timestamp, mesh::GroupChannel &channel, const char *sender_name, const char *text,
                                  int text_len);
    void handleOfflineQueueChange(uint32_t queueLength);
    void handleBLEPairing(std::string deviceName, std::string passKey);
    void handleBLEConnect();
    void handleBLEDisconnect();
    void handleFormat();

    // Trigger UI changes
    // - called by various UI components
    // - suitable(?) for use by aux button, connected in variant nicheGraphics.h

    void nextApplet();
    void previousApplet(); // Reverse of nextApplet
    void openMenu();
    void closeMenu();
    void composeMessage();
    void nextTile();
    void previousTile(); // Reverse of nextTile
    void rotate();
    void toggleBatteryIcon();
    void shutdown(); // Safe shutdown. Call this.
    void reboot();
    void erase();                  // Remove InkCore's prefs and data
    void invertColor(bool invert); // If true, draws white text on black bg

    // Updating the display
    // - called by various UI components

    void requestUpdate();
    void forceUpdate(Drivers::EInk::UpdateTypes type = Drivers::EInk::UpdateTypes::UNSPECIFIED, bool async = true);
    void awaitUpdate();

    // (Re)configuring WindowManager

    void autoshow();              // Bring an applet to foreground
    void updateAppletSelection(); // Change which applets are active
    void updateLayout();          // Change multiplexing (count, rotation)
    void updateIcons();           // Change which of the icons (battery, mesasge queue) are shown

    // Information passed between components

    uint16_t width();                    // From E-Ink driver
    uint16_t height();                   // From E-Ink driver
    std::vector<Tile *> getEmptyTiles(); // From WindowManager
    uint32_t getNearbyRepeaterCount();
    std::list<NodeObservation> getNearbyRepeaterObservations();
    MultiSerialInterface *getSerialInterfaces(); // From main.cpp

    // Applets

    SystemApplet *getSystemApplet(const char *name);
    std::vector<Applet *> userApplets;
    std::vector<SystemApplet *> systemApplets;

    // Pass drawing output to Renderer
    void drawPixel(int16_t x, int16_t y, Color c);

    // Shared data which persists between boots
    Persistence *persistence = nullptr;

  private:
    UI() {} // Constructor made private to force use of UI::getInstance

    Events *events = nullptr;                   // Handle non-specific firmware events
    NearbyRepeaters *nearbyRepeaters = nullptr; // Track number of direct repeaters
    Renderer *renderer = nullptr;               // Co-ordinate display updates
    WindowManager *windowManager = nullptr;     // Multiplexing of applets

    MultiSerialInterface *serialInterfaceManager = nullptr; // Reference for MeshCore's various serial interfaces
};

} // namespace InkCore