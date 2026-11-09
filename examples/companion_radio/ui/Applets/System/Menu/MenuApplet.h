#include "Frontlight.h"
#include "Persistence.h"
#include "SystemApplet.h"
#include "UI.h"

#include "./MenuItem.h"
#include "./MenuPage.h"

#include "Concurrency/OSThread.h"
#include "GPSBeacon.h"
#include "Inputs/ButtonActions.h"

namespace InkCore
{

class Applet;

class MenuApplet : public SystemApplet, public OSThread
{
  public:
    MenuApplet();
    void onRender() override;
    void onForeground() override;
    void onBackground() override;

    void onButtonShortPress() override;
    void onButtonLongPress() override;
    void onJoystickDown() override;
    void onJoystickUp() override;
    void onJoystickLeft() override;
    void onJoystickCenter() override;
    void onKey(Inputs::SpecialKey k) override;

    bool wantsBatteryIcon() override { return false; } // Do not draw battery icon overtop our applet
    bool wantsQueueIcon() override { return false; }   // Do not draw message queue icon overtop our applet

    void show(Tile *t); // Open the menu, onto a user tile
    void goBack();      // Up one menu layer

  protected:
    Frontlight *frontlight = nullptr;      // Convenient access to the frontlight singleton
    BaseSerialInterface *serial = nullptr; // MeshCore's serial interface

    int32_t runOnce() override;

    void execute(MenuItem item);  // Perform the MenuAction associated with a MenuItem, if any
    void showPage(MenuPage page); // Load and display a MenuPage

    void populateAppletPage();    // Dynamically create MenuItems for toggling loaded applets
    void populateAutoshowPage();  // Dynamically create MenuItems for selecting which applets can autoshow
    void populateRecentsPage();   // Create menu items: a choice of values for settings.recentlyActiveSeconds
    void populateAuxButtonPage(); // Create menu items: one per aux button preset
    void populateBeaconPage();    // Create menu items: the beacon toggle, and the values which shape it

    uint16_t getSystemInfoPanelHeight();
    void drawSystemInfoPanel(int16_t left, int16_t top, uint16_t width,
                             uint16_t *height = nullptr); // Info panel at top of root menu
    // void sendText(NodeNum dest, ChannelIndex channel, const char *message); // Send a text message to mesh

    std::vector<MenuPage> pagePath; // Keep track of current page, and the path we took to reach it
    uint8_t cursor = 0;             // Which menu item is currently highlighted
    bool cursorShown = false;       // Is *any* item highlighted? (Root menu: no initial selection)

    uint16_t systemInfoPanelHeight = 0; // Need to know before we render

    std::vector<MenuItem> items; // MenuItems for the current page. Filled by ShowPage

    /* // Data for selecting and sending canned messages via the menu
    // Placed into a sub-class for organization only
    class CannedMessages
    {
      public:
        // Share NicheGraphics component
        // Handles loading, getting, setting
        CannedMessageStore *store;

        // One canned message
        // Links the menu item to the true message text
        struct MessageItem {
            std::string label;   // Shown in menu. Prefixed, and UTF-8 chars parsed
            std::string rawText; // The message which will be sent, if this item is selected
        } * selectedMessageItem;

        // One possible destination for a canned message
        // Links the menu item to the intended recipient
        // May represent either broadcast or DM
        struct RecipientItem {
            std::string label; // Shown in menu
            NodeNum dest = NODENUM_BROADCAST;
            uint8_t channelIndex = 0;
        } * selectedRecipientItem;

    // These lists are generated when the menu page is populated
    // Cleared onBackground (when MenuApplet closes)
    std::vector<MessageItem> messageItems;
    std::vector<RecipientItem> recipientItems;
} cm; */

    Applet *borrowedTileOwner = nullptr; // Which applet we have temporarily replaced while displaying menu

    bool invertedColors = false; // Helper to display current state of config.display.displaymode in InkCore options
    bool bleEnabled = true;
    bool wifiEnabled = false;
    bool gpsEnabled = false;
    bool frontlightEnabled = false; // Whether frontlight is kept on once menu closes

    // Checkboxes for the aux button presets. MenuItem::checkState points in here
    bool auxPresetSelected[Inputs::ButtonActions::PRESET_COUNT] = {false};

    bool beaconArmed = false;

    bool savePending = false; // Set when InkCore's settings have been updated in RAM, but not yet saved to flash
    bool rebootPending = false;
};

} // namespace InkCore