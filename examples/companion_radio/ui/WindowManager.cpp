#include "./WindowManager.h"

#include "./SystemApplet.h"

#include "./Applets/System/BatteryIcon/BatteryIconApplet.h"
#include "./Applets/System/BeaconIcon/BeaconIconApplet.h"
#include "./Applets/System/Logo/LogoApplet.h"
#include "./Applets/System/LowBattery/LowBatteryApplet.h"
#include "./Applets/System/Menu/MenuApplet.h"
#include "./Applets/System/Pairing/PairingApplet.h"
#include "./Applets/System/Placeholder/PlaceholderApplet.h"
#include "./Applets/System/QueueIcon/QueueIconApplet.h"
#include "./Applets/System/SendMessage/SendMessageApplet.h"
#include "./Applets/System/Timezone/TimezoneApplet.h"
#include "./Applets/User/DebugStats/DebugStatsApplet.h"
#include "MapUtils.h"
#include "MyMesh.h"

#include <assert.h>

InkCore::WindowManager::WindowManager() : OSThread("WindowManager")
{
    // Convenient references
    ui = UI::getInstance();
    settings = &ui->persistence->settings;

    // Attempt to get the LocationProvider instance, for accessing info about the gps
    lp = sensors.getLocationProvider();

    // Set interval and start thread
    // Will check if times or distances become invalid
    OSThread::setIntervalFromNow(5 * 60 * 1000UL);
    OSThread::enabled = true;
}

// Register a user applet with InkCore
// This is called in setupNicheGraphics()
// This should be the only time that specific user applets are mentioned in the code
// If a user applet is not added with this method, its code should not be built
// Call before begin
void InkCore::WindowManager::addApplet(const char *name, Applet *a, bool defaultActive, bool defaultAutoshow, uint8_t onTile)
{
    ui->userApplets.push_back(a);

    // If requested, mark in settings that this applet should be active by default
    // This means that it will be available for the user to cycle to with short-press of the button
    // This is the default state only: user can activate or deactivate applets through the menu.
    // User's choice of active applets is stored in settings, and will be honored instead of these defaults, if present
    if (defaultActive)
        settings->userApplets.active[ui->userApplets.size() - 1] = true;

    // If requested, mark in settings that this applet should "autoshow" by default
    // This means that the applet will be automatically brought to foreground when it has new data to show
    // This is the default state only: user can select which applets have this behavior through the menu
    // User's selection is stored in settings, and will be honored instead of these defaults, if present
    if (defaultAutoshow)
        settings->userApplets.autoshow[ui->userApplets.size() - 1] = true;

    // If specified, mark this as the default applet for a given tile index
    // Used only to avoid placeholder applet "out of the box", when default settings have more than one tile
    if (onTile != (uint8_t)-1)
        settings->userTiles.displayedUserApplet[onTile] = ui->userApplets.size() - 1;

    // The label that will be show in the applet selection menu, on the device
    a->name = name;
}

// Initial configuration at startup
void InkCore::WindowManager::begin()
{
    assert(ui);

    createSystemApplets();
    placeSystemTiles();
    createUserApplets();
    createDebugApplets();
    createUserTiles();
    placeUserTiles();
    assignUserAppletsToTiles();
    refocusTile();
}

// Focus on a different tile
// The "focused tile" is the one which cycles applets on user button press,
// and the one where the menu will be displayed
// If "reverse", method move to previous tile, instead of next tile.
// (Reverse is only meaningful in layouts with more than two tiles)
void InkCore::WindowManager::nextTile(bool reverse)
{
    // Close the menu applet if open
    // We don't *really* want to do this, but it simplifies handling *a lot*
    MenuApplet *menu = (MenuApplet *)ui->getSystemApplet("Menu");
    bool menuWasOpen = false;
    if (menu->isForeground()) {
        menu->sendToBackground();
        menuWasOpen = true;
    }

    // Swap to next tile (or previous, if seeking in reverse)
    if (!reverse)
        settings->userTiles.focused = (settings->userTiles.focused + 1) % settings->userTiles.count;
    else
        settings->userTiles.focused = (settings->userTiles.focused + settings->userTiles.count - 1) % settings->userTiles.count;

    // Make sure that we don't get stuck on the placeholder tile
    refocusTile();

    if (menuWasOpen)
        menu->show(userTiles.at(settings->userTiles.focused));

    // Ask the tile to draw an indicator showing which tile is now focused
    // Requests a render
    // We only draw this indicator if the device uses an aux button to switch tiles.
    // Assume aux button is used to switch tiles if the "next tile" menu item is hidden
    if (!settings->optionalMenuItems.nextTile)
        userTiles.at(settings->userTiles.focused)->requestHighlight();
}

// Show the menu (on the the focused tile)
// The applet previously displayed there will be restored once the menu closes
void InkCore::WindowManager::openMenu()
{
    MenuApplet *menu = (MenuApplet *)ui->getSystemApplet("Menu");
    menu->show(userTiles.at(settings->userTiles.focused));
}

void InkCore::WindowManager::closeMenu()
{
    MenuApplet *menu = (MenuApplet *)ui->getSystemApplet("Menu");
    menu->sendToBackground();
}

// Open the message composer, for devices with a keyboard
void InkCore::WindowManager::composeMessage()
{
    ui->getSystemApplet("SendMessage")->bringToForeground();
}

// On the currently focussed tile: cycle to the next available user applet
// Applets available for this must be activated, and not already displayed on another tile
// If "reverse", method moves to previous applet, instead of next applet. Useful with directional inputs
void InkCore::WindowManager::nextApplet(bool reverse)
{
    Tile *t = userTiles.at(settings->userTiles.focused);

    // Abort if zero applets available
    // nullptr means WindowManager::refocusTile determined that there were no available applets
    if (!t->getAssignedApplet())
        return;

    // Find the index of the applet currently shown on the tile
    uint8_t appletIndex = -1;
    for (uint8_t i = 0; i < ui->userApplets.size(); i++) {
        if (ui->userApplets.at(i) == t->getAssignedApplet()) {
            appletIndex = i;
            break;
        }
    }

    // Confirm that we did find the applet
    assert(appletIndex != (uint8_t)-1);

    // Iterate through the WindowManager::applets, looking for the next valid applet
    Applet *nextValidApplet = nullptr;
    for (uint8_t i = 1; i < ui->userApplets.size(); i++) {
        // Either add or subtract iterator, depending on whether we're seeking forwards or backwards
        // Used for InkCore::previousApplet
        uint8_t newAppletIndex;
        if (!reverse)
            newAppletIndex = (appletIndex + i) % ui->userApplets.size();
        else
            newAppletIndex = (appletIndex + ui->userApplets.size() - i) % ui->userApplets.size();

        Applet *a = ui->userApplets.at(newAppletIndex);

        // Looking for an applet which is active (enabled by user), but currently in background
        if (a->isActive() && !a->isForeground()) {
            nextValidApplet = a;
            settings->userTiles.displayedUserApplet[settings->userTiles.focused] =
                newAppletIndex; // Remember this setting between boots!
            break;
        }
    }

    // Confirm that we found another applet
    if (!nextValidApplet)
        return;

    // Hide old applet, show new applet
    t->getAssignedApplet()->sendToBackground();
    t->assignApplet(nextValidApplet);
    nextValidApplet->bringToForeground();
    ui->forceUpdate(EInk::UpdateTypes::FAST); // bringToForeground already requested, but we're manually forcing FAST */
}

// Rotate the display image by 90 degrees
void InkCore::WindowManager::rotate()
{
    settings->rotation = (settings->rotation + 1) % 4;
    changeLayout();
}

// Change whether the battery icon is displayed (top right corner)
// Don't toggle the OptionalFeatures value before calling this, our method handles it internally
void InkCore::WindowManager::toggleBatteryIcon()
{
    BatteryIconApplet *batteryIcon = (BatteryIconApplet *)ui->getSystemApplet("BatteryIcon");

    settings->optionalFeatures.batteryIcon = !settings->optionalFeatures.batteryIcon; // Preserve the change between boots

    // Show or hide the applet
    if (settings->optionalFeatures.batteryIcon)
        batteryIcon->bringToForeground();
    else
        batteryIcon->sendToBackground();

    // Move QueueIconApplet's tile over
    changeLayout();

    // Force-render
    // - redraw all applets
    ui->forceUpdate(EInk::UpdateTypes::FAST);
}

// Perform necessary reconfiguration when user changes number of tiles (or rotation) at run-time
// Call after changing settings.tiles.count
void InkCore::WindowManager::changeLayout()
{
    // Recreate tiles
    // - correct number created, from settings.userTiles.count
    // - set dimension and position of tiles, according to layout
    createUserTiles();
    placeUserTiles();
    placeSystemTiles();

    // Handle fewer tiles
    // - background any applets which have lost their tile
    findOrphanApplets();

    // Handle more tiles
    // - create extra applets
    // - assign them to the new extra tiles
    createUserApplets();
    assignUserAppletsToTiles();

    // Focus a valid tile
    // - info: focused tile is the one which cycles applets when user button pressed
    // - may now be out of bounds if tile count has decreased
    refocusTile();

    // Restore menu
    // - its tile was just destroyed and recreated (createUserTiles)
    // - its assignment was cleared (assignUserAppletsToTiles)
    MenuApplet *menu = (MenuApplet *)ui->getSystemApplet("Menu");
    if (menu->isForeground()) {
        Tile *ft = userTiles.at(settings->userTiles.focused);
        menu->show(ft);
    }

    // Force-render
    // - redraw all applets
    ui->forceUpdate(EInk::UpdateTypes::FAST);
}

// Perform necessary reconfiguration when user activates or deactivates applets at run-time
// Call after changing settings.userApplets.active
void InkCore::WindowManager::changeActivatedApplets()
{
    MenuApplet *menu = (MenuApplet *)ui->getSystemApplet("Menu");

    assert(menu->isForeground());

    // Activate or deactivate applets
    // - to match value of settings.userApplets.active
    createUserApplets();

    // Assign the placeholder applet
    // - if applet was foreground on a tile when deactivated, swap it with a placeholder
    // - placeholder applet may be assigned to multiple tiles, if needed
    assignUserAppletsToTiles();

    // Ensure focused tile has a valid applet
    // - if focused tile's old applet was deactivated, give it a real applet, instead of placeholder
    // - reason: nextApplet() won't cycle applets if placeholder is shown
    refocusTile();

    // Restore menu
    // - its assignment was cleared (assignUserAppletsToTiles)
    if (menu->isForeground()) {
        Tile *ft = userTiles.at(settings->userTiles.focused);
        menu->show(ft);
    }

    // Force-render
    // - redraw all applets
    ui->forceUpdate(EInk::UpdateTypes::FAST);
}

// Some applets may be permitted to bring themselves to foreground, to show new data
// User selects which applets have this permission via on-screen menu
// Priority is determined by the order which applets were added to WindowManager in setupNicheGraphics
// We will only autoshow one applet
void InkCore::WindowManager::autoshow()
{
    // Don't perform autoshow if a system applet has exclusive use of the display right now
    // Note: lockRequests prevents autoshow attempting to hide menuApplet
    for (const SystemApplet *sa : ui->systemApplets) {
        if (sa->lockRendering || sa->lockRequests)
            return;
    }

    /* -- Notifications are mothballed --
    NotificationApplet *notificationApplet = (NotificationApplet *)ui->getSystemApplet("Notification");
    */

    for (uint8_t i = 0; i < ui->userApplets.size(); i++) {
        Applet *a = ui->userApplets.at(i);
        if (a->wantsToAutoshow()                  // Applet wants to become foreground
            && settings->userApplets.autoshow[i]) // User permits this applet to autoshow
        {
            // Applet may *already* be foreground
            // Still need to break the for loop though to prevent conflicts
            if (!a->isForeground()) {
                Tile *t = userTiles.at(settings->userTiles.focused); // Get focused tile
                t->getAssignedApplet()->sendToBackground();          // Background whichever applet is already on the tile
                t->assignApplet(a);                                  // Assign our new applet to tile
                a->bringToForeground();                              // Foreground our new applet

                /* -- Notifications are mothballed --
                // Check if autoshown applet shows the same information as notification intended to
                // In this case, we can dismiss the notification before it is shown
                // Note: we are re-running the approval process. This normally occurs when the notification is initially
                triggered. if (notificationApplet->isForeground() && !notificationApplet->isApproved())
                    notificationApplet->dismiss();
                */
            }

            break; // One autoshow only! Avoid conflicts
        }
    }
}

// Decides whether the various status icon applets should draw
// These icons are drawn on-top of one of the tiles, after its applet has rendered
// An applet may ask request that these icons not be drawn
// If the requesting applet's tile is underneath the icons, this request will be honest
// Also, users may optionally disable some of the icons
void InkCore::WindowManager::updateIcons()
{
    SystemApplet *battery = ui->getSystemApplet("BatteryIcon");
    SystemApplet *queue = ui->getSystemApplet("QueueIcon");

    bool showBattery = settings->optionalFeatures.batteryIcon;
    bool showQueue = true;

    // Check for user applets which would be covered by icons, and wish to hide them
    for (Applet *ua : ui->userApplets) {
        if (!ua->wantsBatteryIcon() && iconsObscure(ua))
            showBattery = false;
        if (!ua->wantsQueueIcon() && iconsObscure(ua))
            showQueue = false;
    }

    // Check for system applets which would be covered by icons, and wish to hide them
    for (SystemApplet *sa : ui->systemApplets) {
        if (!sa->wantsBatteryIcon() && iconsObscure(sa))
            showBattery = false;
        if (!sa->wantsQueueIcon() && iconsObscure(sa))
            showQueue = false;
    }

    // Show / Hide the battery icon, and update tile positions accordingly
    if (showBattery && !battery->isForeground()) {
        battery->bringToForeground();
        placeSystemTiles(); // Queue icon's tile needs to move leftwards
    } else if (!showBattery && battery->isForeground()) {
        battery->sendToBackground();
        placeSystemTiles(); // Queue icon's tile needs to move rightwards
    }

    // Show / Hide queue icon
    if (!showQueue && queue->isForeground())
        queue->sendToBackground();
    else if (showQueue && !queue->isForeground())
        queue->bringToForeground();
    // Note: we are only *offering* to restore QueueIconApplet here.
    // It will decide for itself onForeground whether there are still unread messages queued
    // Hacky, but saves having to pass a bunch of data backwards and forwards between Renderer and WindowManager
}

// A collection of any user tiles which do not have a valid user applet
// This can occur in various situations, such as when a user enables fewer applets than their layout has tiles
// The tiles (and which regions the occupy) are private information of the window manager
// The renderer needs to know which regions (if any) are empty,
// in order to fill them with a "placeholder" pattern.
// -- There may be a tidier way to accomplish this --
std::vector<InkCore::Tile *> InkCore::WindowManager::getEmptyTiles()
{
    std::vector<Tile *> empty;

    for (Tile *t : userTiles) {
        Applet *a = t->getAssignedApplet();
        if (!a || !a->isActive())
            empty.push_back(t);
    }

    return empty;
}

// Determine whether an applet would be partly obscured by any icon applets
// Used to determine whether to honour an applets request to suppress the icons
bool InkCore::WindowManager::iconsObscure(Applet *a)
{
    uint8_t batIndex; // Which tile is below the battery

    switch (settings->userTiles.count) {
    case 1:
        batIndex = 0;
        break;
    case 2:
        // ">", not ">=", because square displays are vertical
        if (ui->width() > ui->height())
            batIndex = 1; // Rightmost of two side-by-side
        else
            batIndex = 0; // Topmost of two vertical
        break;
    case 4:
        batIndex = 1; // Top right of four
        break;
    default:
        assert(false); // Layout not handled
        break;
    }

    if (userTiles.at(batIndex) == a->getTile())
        return true;
    else
        return false;
}

// Complete the configuration of one newly instantiated system applet
// - link it with its tile
//      Unlike user applets, most system applets have their own unique tile;
//      the only reference to this tile is held by the system applet itself.
// - give it a name
//      A system applet's name is its unique identifier.
//      The name is our only reference to specific system applets, via ui->getSystemApplet
// - add it to the list of system applets

void InkCore::WindowManager::addSystemApplet(const char *name, SystemApplet *applet, Tile *tile)
{
    // Some system applets might not have their own tile (e.g. menu, placeholder)
    if (tile)
        tile->assignApplet(applet);

    applet->name = name;
    ui->systemApplets.push_back(applet);
}

// Create the "system applets"
// These handle things like bootscreen, pop-up notifications etc
// They are processed separately from the user applets, because they might need to do "weird things"
// Order of initialization here sets the z-index (first = topmost)
void InkCore::WindowManager::createSystemApplets()
{
#ifdef AUTO_SHUTDOWN_MILLIVOLTS
    addSystemApplet("LowBattery", new LowBatteryApplet, new Tile);
#endif

    addSystemApplet("Logo", new LogoApplet, new Tile);
    addSystemApplet("Pairing", new PairingApplet, new Tile);
    // addSystemApplet("Tips", new TipsApplet, new Tile);

    addSystemApplet("SendMessage", new SendMessageApplet, new Tile);

    addSystemApplet("Menu", new MenuApplet, nullptr);
    addSystemApplet("TimeZone", new TimeZoneApplet, new Tile);

    // Battery, queue, notifications *behind* the menu
    /* addSystemApplet("Notification", new NotificationApplet, new Tile); - Mothballed */
    addSystemApplet("BatteryIcon", new BatteryIconApplet, new Tile);
    addSystemApplet("QueueIcon", new QueueIconApplet, new Tile);
    addSystemApplet("BeaconIcon", new BeaconIconApplet, new Tile);

    // Special handling only, via Rendering::renderPlaceholders
    addSystemApplet("Placeholder", new PlaceholderApplet, nullptr);

    // System applets are always active
    for (SystemApplet *sa : ui->systemApplets)
        sa->activate();
}

// Set the position and size of most system applets
// Most system applets have their own tile. We manually set the region this tile occupies
void InkCore::WindowManager::placeSystemTiles()
{
#ifdef AUTO_SHUTDOWN_MILLIVOLTS
    ui->getSystemApplet("LowBattery")->getTile()->setRegion(0, 0, ui->width(), ui->height());
#endif

    ui->getSystemApplet("Logo")->getTile()->setRegion(0, 0, ui->width(), ui->height());
    ui->getSystemApplet("Pairing")->getTile()->setRegion(0, 0, ui->width(), ui->height());
    ui->getSystemApplet("TimeZone")->getTile()->setRegion(0, 0, ui->width(), ui->height());
    ui->getSystemApplet("SendMessage")->getTile()->setRegion(0, 0, ui->width(), ui->height());

    /* -- Notofications are mothballed --
    ui->getSystemApplet("Notification")->getTile()->setRegion(0, 0, ui->width(), 20);
    */

    // BatteryIcon
    // - margin is outside tile: for positioning
    // - padding is inside tile: area around battery which will be overfilled with white
    SystemApplet *batteryIconApplet = ui->getSystemApplet("BatteryIcon");
    constexpr uint16_t tileMarginY = 2;
    const uint16_t batteryHeight = batteryIconApplet->getHeaderHeight() - (2 * tileMarginY);
    const uint16_t batteryWidth = batteryHeight * 1.8; // (Aesthetic choice)

    const int16_t batteryTileX = ui->width() - batteryWidth - BatteryIconApplet::hatchW;
    const int16_t batteryTileY = tileMarginY - BatteryIconApplet::paddingY;
    const uint16_t batteryTileWidth = batteryWidth + BatteryIconApplet::hatchW;
    const uint16_t batteryTileHeight = batteryHeight + (2 * BatteryIconApplet::paddingY);

    batteryIconApplet->getTile()->setRegion(batteryTileX, batteryTileY, batteryTileWidth, batteryTileHeight);

    // QueueIcon
    SystemApplet *queueIconApplet = ui->getSystemApplet("QueueIcon");
    const uint16_t queueHeight = batteryHeight;
    const uint16_t queueWidth = queueHeight * 1.5; // (Aesthetic choice)

    uint16_t queueTileX;
    uint16_t queueTileY;
    uint16_t queueTileWidth;
    uint16_t queueTileHeight;

    // X position of the tile changes to make space for the battery icon
    queueTileX = (batteryIconApplet->isForeground() ? batteryTileX : ui->width()) - queueWidth - (2 * QueueIconApplet::paddingX);
    queueTileY = batteryTileY;
    queueTileWidth = queueWidth;
    queueTileHeight = batteryTileHeight;

    // Make sure icon has even width, for symmetry
    if (queueTileWidth % 2)
        queueTileWidth + 1;

    queueIconApplet->getTile()->setRegion(queueTileX, queueTileY, queueTileWidth, queueTileHeight);

    // BeaconIcon
    // Sits in its own place whether or not the queue icon is currently showing
    SystemApplet *beaconIconApplet = ui->getSystemApplet("BeaconIcon");
    const int16_t beaconTileX = queueTileX - queueTileWidth - (2 * BeaconIconApplet::paddingX);

    beaconIconApplet->getTile()->setRegion(beaconTileX, queueTileY, queueTileWidth, queueTileHeight);

    // Note: the tiles of placeholder and menu applets are manipulated specially
    // - menuApplet borrows user tiles
    // - placeholder applet is temporarily assigned to each user tile of WindowManager::getEmptyTiles
}

// Activate or deactivate user applets, to match settings
// Called at boot, or after run-time config changes via menu
// Note: this method does not instantiate the applets;
// this is done in setupNicheGraphics, when passing to InkCore::addApplet
// (apart from debugging applets)
void InkCore::WindowManager::createUserApplets()
{
    // Deactivate and remove any no-longer-needed applets
    for (uint8_t i = 0; i < ui->userApplets.size(); i++) {
        Applet *a = ui->userApplets.at(i);

        // If the applet is active, but settings say it shouldn't be:
        // - run applet's custom deactivation code
        // - mark applet as inactive (internally)
        if (a->isActive() && !settings->userApplets.active[i])
            a->deactivate();
    }

    // Activate and add any new applets
    for (uint8_t i = 0; i < ui->userApplets.size(); i++) {

        // If not activated, but it now should be:
        // - run applet's custom activation code
        // - mark applet as active (internally)
        if (!ui->userApplets.at(i)->isActive() && settings->userApplets.active[i])
            ui->userApplets.at(i)->activate();
    }
}

// Add applets used for debugging
// Automatically included if MESH_DEBUG == 1
void InkCore::WindowManager::createDebugApplets()
{
#if defined(MESH_DEBUG) && MESH_DEBUG == 1
    DebugStatsApplet *dsa = new DebugStatsApplet();
    addApplet("Debug Stats", dsa, true, false, -1);
    dsa->activate();
#endif
}

// Creates the tiles which will host user applets
// The amount of these is controlled by the user, via "layout" option in the InkCore menu
void InkCore::WindowManager::createUserTiles()
{
    // Delete any tiles which currently exist
    for (Tile *t : userTiles)
        delete t;
    userTiles.clear();

    // Create new tiles
    for (uint8_t i = 0; i < settings->userTiles.count; i++) {
        Tile *t = new Tile;
        userTiles.push_back(t);
    }
}

// Calculate the display region occupied by each tile
// This determines how pixels are translated from "relative" applet-space to "absolute" windowmanager-space
// The size and position depend on the amount of tiles the user prefers, set by the "layout" option
void InkCore::WindowManager::placeUserTiles()
{
    for (uint8_t i = 0; i < userTiles.size(); i++)
        userTiles.at(i)->setRegion(settings->userTiles.count, i);
}

// Link "foreground" user applets with tiles
// Which applet should be *initially* shown on a tile?
// This initial state changes once WindowManager::nextApplet is called.
// Performed at startup, or during certain run-time reconfigurations (e.g number of tiles)
// This state of "which applets are foreground" is preserved between reboots, but the value needs validating at startup.
void InkCore::WindowManager::assignUserAppletsToTiles()
{
    // Each user tile
    for (uint8_t i = 0; i < userTiles.size(); i++) {
        Tile *t = userTiles.at(i);

        // Check whether tile can display the previously shown applet again
        uint8_t oldIndex = settings->userTiles.displayedUserApplet[i]; // Previous index in WindowManager::userApplets
        bool canRestore = true;
        if (oldIndex > ui->userApplets.size() - 1) // Check if old index is now out of bounds
            canRestore = false;
        else if (!settings->userApplets.active[oldIndex]) // Check that old applet is still activated
            canRestore = false;
        else { // Check that the old applet isn't now shown already on a different tile
            for (uint8_t i2 = 0; i2 < i; i2++) {
                if (settings->userTiles.displayedUserApplet[i2] == oldIndex) {
                    canRestore = false;
                    break;
                }
            }
        }

        // Restore previously shown applet if possible,
        // otherwise assign nullptr, which will render specially using placeholderApplet
        if (canRestore) {
            Applet *a = ui->userApplets.at(oldIndex);
            t->assignApplet(a);
            a->bringToForeground();
        } else {
            t->assignApplet(nullptr);
            settings->userTiles.displayedUserApplet[i] = -1; // Update settings: current tile has no valid applet
        }
    }
}

// During layout changes, our focused tile setting can become invalid
// This method identifies that situation and corrects for it
void InkCore::WindowManager::refocusTile()
{
    // Validate "focused tile" setting
    // - info: focused tile responds to button presses: applet cycling, menu, etc
    // - if number of tiles changed, might now be out of index
    if (settings->userTiles.focused >= userTiles.size())
        settings->userTiles.focused = 0;

    // Give "focused tile" a valid applet
    // - scan for another valid applet, which we can addSubstitution
    // - reason: nextApplet() won't cycle if no applet is assigned
    Tile *focusedTile = userTiles.at(settings->userTiles.focused);
    if (!focusedTile->getAssignedApplet()) {
        // Search for available applets
        for (uint8_t i = 0; i < ui->userApplets.size(); i++) {
            Applet *a = ui->userApplets.at(i);
            if (a->isActive() && !a->isForeground()) {
                // Found a suitable applet
                // Assign it to the focused tile
                focusedTile->assignApplet(a);
                a->bringToForeground();
                settings->userTiles.displayedUserApplet[settings->userTiles.focused] = i; // Record change: persist after reboot
                break;
            }
        }
    }
}

// Search for any applets which believe they are foreground, but no longer have a valid tile
// Tidies up after layout changes at runtime
void InkCore::WindowManager::findOrphanApplets()
{
    for (uint8_t ia = 0; ia < ui->userApplets.size(); ia++) {
        Applet *a = ui->userApplets.at(ia);

        // Applet doesn't believe it is displayed: not orphaned
        if (!a->isForeground())
            continue;

        // Check each tile, to see if anyone claims this applet
        bool foundOwner = false;
        for (uint8_t it = 0; it < userTiles.size(); it++) {
            Tile *t = userTiles.at(it);
            // A tile claims this applet: not orphaned
            if (t->getAssignedApplet() == a) {
                foundOwner = true;
                break;
            }
        }

        // Orphan found
        // Tell the applet that no tile is currently displaying it
        // This allows the focussed tile to cycle to this applet again by pressing user button
        if (!foundOwner)
            a->sendToBackground();
    }
}

// Runs periodically
// Checks for invalidated distances / timestamps
int32_t InkCore::WindowManager::runOnce()
{
    bool shouldUpdate = false;
    uint32_t now = the_mesh.getRTCClock()->getCurrentTime();

    // To ensure timestamps remain up to date
    if (now - prevRefreshTimestampMs > 6 * 60 * 60 * 1000UL) { // Every six hours
        prevRefreshTimestampMs = now;
        shouldUpdate = true;
    }

    // To update distances, in case node moves
    if (lp && lp->isValid()) {
        float lat = lp->getLatitude() / 1E6;
        float lon = lp->getLongitude() / 1E6;

        float distance = MapUtils::latLongToMeter(lat, lon, prevRefreshLat, prevRefreshLon);

        // If more than 500m difference
        if (distance > 500) {
            prevRefreshLat = lat;
            prevRefreshLon = lon;
            shouldUpdate = true;
        }
    }

    if (shouldUpdate)
        ui->forceUpdate();

    return OSThread::interval; // Set in constructor
}