/*

Responsible for managing which applets are shown, and their sizes / positions

*/

#pragma once

#include "./Persistence.h"
#include "./Tile.h"
#include "./UI.h"

#include "target.h"

namespace InkCore
{

class WindowManager : public OSThread
{
  public:
    WindowManager();
    void addApplet(const char *name, Applet *a, bool defaultActive, bool defaultAutoshow, uint8_t onTile);
    void begin();

    // - call these to make stuff change

    void nextTile(bool reverse = false);
    void openMenu();
    void closeMenu();
    void composeMessage();
    void nextApplet(bool reverse = false);
    void rotate();
    void toggleBatteryIcon();

    // - call these to manifest changes already made to the relevant Persistence::Settings values

    void changeLayout();           // Change tile layout or count
    void changeActivatedApplets(); // Change which applets are activated

    // - called during the rendering operation

    void autoshow();                     // Show a different applet, to display new info
    void updateIcons();                  // Decide whether the status icons should be drawn overtop the applets
    std::vector<Tile *> getEmptyTiles(); // Any user tiles without a valid applet

  private:
    // Steps for configuring (or reconfiguring) the window manager
    // - all steps required at startup
    // - various combinations of steps required for on-the-fly reconfiguration (by user, via menu)

    void addSystemApplet(const char *name, SystemApplet *applet, Tile *tile);
    void createSystemApplets(); // Instantiate the system applets
    void placeSystemTiles();    // Assign manual positions to (most) system applets
    void createUserApplets();   // Activate user's selected applets
    void createDebugApplets();  // Create applets used for debugging
    void createUserTiles();     // Instantiate enough tiles for user's selected layout
    void assignUserAppletsToTiles();
    void placeUserTiles(); // Automatically place tiles, according to user's layout
    void refocusTile();    // Ensure focused tile has a valid applet

    int32_t runOnce();            // Periodically check for invalid timestamps / distances
    void findOrphanApplets();     // Find any applets left-behind when layout changes
    bool iconsObscure(Applet *a); // Would an applet be over-drawn by the icon applets?

    std::vector<Tile *> userTiles; // Tiles which can host user applets

    LocationProvider *lp; // For accessing GPS info
    uint32_t prevRefreshTimestampMs = 0;
    float prevRefreshLat = 0.0;
    float prevRefreshLon = 0.0;

    // For convenience
    UI *ui = nullptr;
    Persistence::Settings *settings = nullptr;
};

} // namespace InkCore