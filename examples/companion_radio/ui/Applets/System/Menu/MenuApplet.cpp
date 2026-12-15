#include "./MenuApplet.h"

#include "MyMesh.h"
#include <assert.h>

static constexpr uint8_t MENU_TIMEOUT_SEC = 60; // How many seconds before menu auto-closes

// Options for the "Recents" menu
// These are offered to users as possible values for settings.recentlyActiveSeconds
static constexpr uint8_t RECENTS_OPTIONS_MINUTES[] = {2, 5, 10, 30, 60, 120};

InkCore::MenuApplet::MenuApplet() : OSThread("MenuApplet")
{
    // No timer tasks at boot
    OSThread::disable();

    // Grab reference to the frontlight object, if needed by menu
    if (settings->optionalMenuItems.frontlight || settings->optionalMenuItems.frontlightBrightness)
        frontlight = Frontlight::getInstance();

    /*
    // Initialize the Canned Message store
    // This is a shared nicheGraphics component
    // - handles loading & parsing the canned messages
    // - handles setting / getting of canned messages via apps (Client API Admin Messages)
    cm.store = CannedMessageStore::getInstance();
    */

    pagePath.reserve(5); // Hopefully we never have more than 5-deep menus..
}

void InkCore::MenuApplet::onForeground()
{
    // We do need this before we render, but we can optimize by just calculating it once now
    systemInfoPanelHeight = getSystemInfoPanelHeight();

    // Display initial menu page
    assert(pagePath.empty());
    showPage(MenuPage::ROOT);

    // If device has a display light which isn't controlled by aux button:
    // frontlight on always when menu opens.
    // Courtesy to T-Echo users who removed the capacitive touch button
    if (settings->optionalMenuItems.frontlight) {
        assert(frontlight);
        if (!frontlight->isOn())
            frontlight->peek();
    }

    // Prevent user applets requesting update while menu is open
    // Handle button input with this applet
    SystemApplet::lockRequests = true;
    SystemApplet::handleInput = true;

    // Update state of toggles
    bleEnabled = ui->getSerialInterfaces()->isBluetoothEnabled();
#ifdef ENABLE_WIFI_INTERFACE
    wifiEnabled = the_mesh.getNodePrefs()->wifi_enabled;
#endif
    if (settings->optionalMenuItems.gps)
        gpsEnabled = the_mesh.getNodePrefs()->gps_enabled;
    if (settings->optionalMenuItems.frontlight)
        frontlightEnabled = frontlight->isLatched();

    // Begin the auto-close timeout
    OSThread::setIntervalFromNow(MENU_TIMEOUT_SEC * 1000UL);
    OSThread::enabled = true;

    // Upgrade the refresh to FAST, for guaranteed responsiveness
    ui->forceUpdate(EInk::UpdateTypes::FAST);
}

void InkCore::MenuApplet::onBackground()
{
    /*
    // Discard any data we generated while selecting a canned message
    // Frees heap mem
    freeCannedMessageResources();
    */

    // Clear the record of which menu pages we visited
    // We had collected this data in case we needed to goBack, up one menu layer (joystick etc)
    pagePath.clear();

    // If device has a backlight which isn't controlled by aux button:
    // Item in options submenu allows keeping backlight on after menu is closed
    // If this item is deselected we will turn backlight off again, now that menu is closing
    if (settings->optionalMenuItems.frontlight) {
        assert(frontlight);
        if (!frontlight->isLatched())
            frontlight->off();
    }

    // Stop the auto-timeout
    OSThread::disable();

    // Resume normal rendering and button behavior of user applets
    SystemApplet::lockRequests = false;
    SystemApplet::handleInput = false;

    // Restore the user applet whose tile we borrowed
    if (borrowedTileOwner)
        borrowedTileOwner->bringToForeground();
    Tile *t = getTile();
    t->assignApplet(borrowedTileOwner); // Break our link with the tile, (and relink it with real owner, if it had one)
    borrowedTileOwner = nullptr;

    // If anything changed, write updated settings to flash
    if (savePending) {
        ui->persistence->save();
        the_mesh.savePrefs();
        savePending = false;
    }

    // If we need to reboot to apply a change
    if (rebootPending) {
        ui->reboot();
        // System reboots now
    }

    // Need to force an update, as a polite request wouldn't be honored, seeing how we are now in the background
    // We're only updating here to upgrade from UNSPECIFIED to FAST, to ensure responsiveness when exiting menu
    ui->forceUpdate(EInk::UpdateTypes::FAST);
}

// Open the menu
// Parameter specifies which user-tile the menu will use
// The user applet originally on this tile will be restored when the menu closes
void InkCore::MenuApplet::show(Tile *t)
{
    // Remember who *really* owns this tile
    borrowedTileOwner = t->getAssignedApplet();

    // Hide the owner, if it is a valid applet
    if (borrowedTileOwner)
        borrowedTileOwner->sendToBackground();

    // Break the owner's link with tile
    // Relink it to menu applet
    t->assignApplet(this);

    // Show menu
    bringToForeground();
}

// Move up one menu layer
// This feature is used with joystick input devices or similar
void InkCore::MenuApplet::goBack()
{
    // If already at top-layer of menu, this action exits the menu entirely
    if (pagePath.back() == MenuPage::ROOT)
        showPage(EXIT);

    else {
        // Pretend we're entering the menu from a shallower level (simplifies pagePath handling in showPage method)

        pagePath.pop_back(); // Drop current page
        const MenuPage target = pagePath.back();
        pagePath.pop_back(); // Drop the existing entry for our target page
        showPage(target);    // Re-enter the target page
    }

    requestUpdate(EInk::UpdateTypes::FAST);
}

// Auto-exit the menu applet after a period of inactivity
// The values shown on the root menu are only a snapshot: they are not re-rendered while the menu remains open.
// By exiting the menu, we prevent users mistakenly believing that the data will update.
int32_t InkCore::MenuApplet::runOnce()
{
    // runOnce's interval is pushed back when a button is pressed
    // If we do actually run, it means no button input occurred within MENU_TIMEOUT_SEC,
    // so we close the menu.
    showPage(EXIT);

    // Timer should disable after firing
    // This is redundant, as onBackground() will also disable
    return OSThread::disable();
}

// Perform action for a menu item, then change page
// Behaviors for MenuActions are defined here
void InkCore::MenuApplet::execute(MenuItem item)
{
    // Perform an action
    // ------------------
    switch (item.action) {

    // Open a submenu without performing any action
    // Also handles exit
    case NO_ACTION:
        break;

    case NEXT_TILE:
        ui->nextTile();
        // Note: focussed tile is only saved on shutdown,
        // because it may change often
        break;

    case ROTATE:
        ui->rotate();
        savePending = true;
        break;

    case ROTATE_INPUT:
        settings->inputRotation = (settings->inputRotation + 1) % 4;
        savePending = true;
        break;

    case LAYOUT:
        // Todo: smarter incrementing of tile count
        settings->userTiles.count++;

        if (settings->userTiles.count == 3) // Skip 3 tiles: not done yet
            settings->userTiles.count++;

        if (settings->userTiles.count > settings->userTiles.maxCount) // Loop around if tile count now too high
            settings->userTiles.count = 1;

        ui->updateLayout();
        savePending = true;
        break;

    case TOGGLE_APPLET:
        settings->userApplets.active[cursor] = !settings->userApplets.active[cursor];
        ui->updateAppletSelection();
        savePending = true;
        break;

    case TOGGLE_AUTOSHOW_APPLET:
        // Toggle settings.userApplets.autoshow[] value,
        // via the MenuItem::checkState pointer which is set in populateAutoshowPage()
        *items.at(cursor).checkState = !(*items.at(cursor).checkState);
        savePending = true;
        break;

        /* -- Notifications are mothballed --
        case TOGGLE_NOTIFICATIONS:
            settings->optionalFeatures.notifications = !settings->optionalFeatures.notifications;
            break;
        */

    case TOGGLE_INVERT_COLOR:
        ui->invertColor(!settings->invertColor);
        savePending = true;
        break;

    case SHUTDOWN:
        MESH_DEBUG_PRINTLN("Shutting down from menu");
        ui->shutdown();
        // Menu is then sent to background via onShutdown
        break;

    case TOGGLE_BATTERY_ICON:
        ui->toggleBatteryIcon();
        savePending = true;
        break;

    case TOGGLE_FRONTLIGHT:
        // Note: light is already on in this situation
        // We're marking that it should *remain* on once menu closes
        assert(frontlight);
        if (frontlight->isLatched()) {
            frontlight->off();
            frontlightEnabled = false; // Menu togglebox
        } else {
            frontlight->latch();
            frontlightEnabled = true; // Menu togglebox
        }
        // Note: frontlight state is not saved to flash
        break;

    case TOGGLE_24H_CLOCK:
        settings->twentyFourHourTime = !settings->twentyFourHourTime;
        savePending = true;
        break;

    case TOGGLE_GPS:
        // From original companion_radio example's ui-new
        for (int i = 0; i < sensors.getNumSettings(); i++) {
            if (strcmp(sensors.getSettingName(i), "gps") == 0) {
                if (strcmp(sensors.getSettingValue(i), "1") == 0) {
                    sensors.setSettingValue("gps", "0");
                    the_mesh.getNodePrefs()->gps_enabled = 0;
                } else {
                    sensors.setSettingValue("gps", "1");
                    the_mesh.getNodePrefs()->gps_enabled = 1;
                }
                the_mesh.savePrefs();
                break;
            }
        }

        gpsEnabled = !gpsEnabled;
        // Note: savePending not applicable, because setting is in MeshCore's prefs,
        // which we already saved manually
        break;

    case TOGGLE_MSGTONE:
        settings->optionalFeatures.messageTone = !settings->optionalFeatures.messageTone;
        savePending = true;
        break;

    case TOGGLE_KEYTONE:
        settings->optionalFeatures.keyTone = !settings->optionalFeatures.keyTone;
        savePending = true;
        break;

    case TOGGLE_BLUETOOTH:
        if (bleEnabled) {
            ui->getSerialInterfaces()->disableBluetooth();
            bleEnabled = false;
        } else {
            ui->getSerialInterfaces()->enableBluetooth();
            bleEnabled = true;
        }
        break;

    case CHANGE_FRONTLIGHT_BRIGHTNESS:
        // Cycle through brightness options
        settings->frontlightBrightness -= 0.25;
        if (settings->frontlightBrightness <= 0.0)
            settings->frontlightBrightness = 1.0;

        savePending = true;
        frontlight->setBrightness(settings->frontlightBrightness);

        // If frontlight was already on, update the brightness
        if (frontlight->isLatched())
            frontlight->latch();

        // If frontlight wasn't on, briefly blink to show the new brightness level
        else {
            frontlight->peek();
            delay(500);
            frontlight->off();
        }

        break;

#ifdef ENABLE_WIFI_INTERFACE
    case TOGGLE_WIFI:
        the_mesh.getNodePrefs()->wifi_enabled = !the_mesh.getNodePrefs()->wifi_enabled;
        savePending = true;
        rebootPending = true;
        break;
#endif

    case SET_TIMEZONE:
        ui->getSystemApplet("TimeZone")->bringToForeground();
        // Note: saved to flash by applet
        break;

    case ADVERT:
        the_mesh.advert();
        GPSBeacon::getInstance()->deferNext();
        break;

    case TOGGLE_METRIC_UNITS:
        settings->metricUnits = !settings->metricUnits;
        savePending = true;
        break;

    case SET_AUX_PRESET: {
        // Cursor isn't the preset index: unavailable presets are left out of the page. The checkbox tells us
        const uint8_t index = static_cast<uint8_t>(item.checkState - auxPresetSelected);
        const Inputs::ButtonActions::Preset &p = Inputs::ButtonActions::preset(index);

        settings->auxButton.shortPress = p.shortPress;
        settings->auxButton.longPress = p.longPress;
        Inputs::ButtonActions::getInstance()->applySettings();
        savePending = true;
        break;
    }

    case CYCLE_AUX_HOLD_TIME:
        settings->auxButton.longPressMs = Inputs::ButtonActions::nextHoldTime(settings->auxButton.longPressMs);
        Inputs::ButtonActions::getInstance()->applySettings();
        savePending = true;
        break;

    case TOGGLE_BEACON: {
        GPSBeacon *beacon = GPSBeacon::getInstance();
        if (beacon->isArmed())
            beacon->disarm();
        else
            beacon->arm();
        // Note: savePending not applicable. Whether the beacon runs is deliberately never saved
        break;
    }

    case CYCLE_BEACON_DISTANCE:
        settings->beacon.thresholdMeters =
            GPSBeacon::nextValue(GPSBeacon::Setting::THRESHOLD_M, settings->beacon.thresholdMeters);
        savePending = true;
        break;

    case CYCLE_BEACON_MOVING:
        settings->beacon.movingMinutes = GPSBeacon::nextValue(GPSBeacon::Setting::MOVING_MIN, settings->beacon.movingMinutes);
        savePending = true;
        break;

    case CYCLE_BEACON_STILL:
        settings->beacon.stillMinutes = GPSBeacon::nextValue(GPSBeacon::Setting::STILL_MIN, settings->beacon.stillMinutes);
        savePending = true;
        break;

    case CYCLE_BEACON_DURATION:
        settings->beacon.durationHours = GPSBeacon::nextValue(GPSBeacon::Setting::DURATION_H, settings->beacon.durationHours);
        savePending = true;
        break;

    default:
        MESH_DEBUG_PRINTLN("WARN: Action not implemented");
    }

    // Move to next page, as defined for the MenuItem
    showPage(item.nextPage);
}

// Display a new page of MenuItems
// May reload same page, or exit menu applet entirely
// Fills the MenuApplet::items vector
void InkCore::MenuApplet::showPage(MenuPage page)
{
    items.clear();
    items.shrink_to_fit();

    switch (page) {
    case ROOT:
        if (settings->optionalMenuItems.nextTile && settings->userTiles.count > 1)
            items.push_back(MenuItem(STR_NEXTTILE, MenuAction::NEXT_TILE, MenuPage::ROOT)); // Only if multiple applets shown

        items.push_back(MenuItem(STR_ADVERT, MenuAction::ADVERT, MenuPage::EXIT));
        items.push_back(MenuItem(STR_SYSTEM, MenuPage::SYSTEM_OPTIONS));
        items.push_back(MenuItem(STR_DISPLAY, MenuPage::DISPLAY_OPTIONS));
        items.push_back(MenuItem(STR_SHUTDOWN, MenuAction::SHUTDOWN));
        items.push_back(MenuItem(STR_EXIT, MenuPage::EXIT));
        break;

    case SYSTEM_OPTIONS:
        // Optional: frontlight
        if (settings->optionalMenuItems.frontlight)
            items.push_back(MenuItem(STR_FRONTLIGHT, MenuAction::TOGGLE_FRONTLIGHT, MenuPage::EXIT, &frontlightEnabled));

        // Optional: frontlight brightness control
        if (settings->optionalMenuItems.frontlightBrightness) {
            // Create label which includes the current brightness as a percentage
            uint8_t percent = settings->frontlightBrightness * 100;
            std::string label = STR_FRONTLIGHT_BRIGHTNESS ": " + to_string(percent) + "%";
            items.push_back(MenuItem(label.c_str(), MenuAction::CHANGE_FRONTLIGHT_BRIGHTNESS, MenuPage::SYSTEM_OPTIONS));
        }

        items.push_back(MenuItem(STR_BLUETOOTH, MenuAction::TOGGLE_BLUETOOTH, MenuPage::EXIT, &bleEnabled));

#ifdef ENABLE_WIFI_INTERFACE
        items.push_back(MenuItem(STR_WIFI, MenuAction::TOGGLE_WIFI, MenuPage::EXIT, &wifiEnabled));
#endif

        if (settings->optionalMenuItems.gps)
            items.push_back(MenuItem(STR_GNSS_ABRV, MenuAction::TOGGLE_GPS, MenuPage::EXIT, &gpsEnabled));

#ifdef PIN_BUZZER
        items.push_back(MenuItem(STR_MSGTONE_ABRV, MenuAction::TOGGLE_MSGTONE, MenuPage::SYSTEM_OPTIONS,
                                 &settings->optionalFeatures.messageTone));
        items.push_back(MenuItem(STR_KEYTONE_ABRV, MenuAction::TOGGLE_KEYTONE, MenuPage::SYSTEM_OPTIONS,
                                 &settings->optionalFeatures.keyTone));
#endif

        // Optional: aux button
        if (Inputs::ButtonActions::getInstance()->isAttached())
            items.push_back(MenuItem(STR_AUXBUTTON, MenuPage::AUX_BUTTON));

        // Optional: gps beacon
        if (GPSBeacon::getInstance()->hasHardware())
            items.push_back(MenuItem(STR_BEACON, MenuPage::BEACON));

        items.push_back(MenuItem(STR_EXIT, MenuPage::EXIT));
        break;

    case DISPLAY_OPTIONS:
        items.push_back(MenuItem(STR_TIMEZONE, MenuAction::SET_TIMEZONE, MenuPage::EXIT));
        items.push_back(MenuItem(STR_APPLETS, MenuPage::APPLETS));
        items.push_back(MenuItem(STR_AUTOSHOW, MenuPage::AUTOSHOW));

        // Optional: Layout
        if (settings->userTiles.maxCount > 1)
            items.push_back(MenuItem(STR_LAYOUT, MenuAction::LAYOUT, MenuPage::DISPLAY_OPTIONS));

        items.push_back(MenuItem(STR_ROTATE, MenuAction::ROTATE, MenuPage::DISPLAY_OPTIONS));

        // Optional: Rotate joystick (customized hw builds)
        if (settings->optionalMenuItems.inputRotation)
            items.push_back(MenuItem(STR_ROTATE_INPUT, MenuAction::ROTATE_INPUT, MenuPage::DISPLAY_OPTIONS));

        /* -- Notifications are mothballed --
        items.push_back(MenuItem("Notifications", MenuAction::TOGGLE_NOTIFICATIONS, MenuPage::DISPLAY_OPTIONS,
                                 &settings->optionalFeatures.notifications));
        */

        items.push_back(
            MenuItem(STR_INVERTCOLOR, MenuAction::TOGGLE_INVERT_COLOR, MenuPage::DISPLAY_OPTIONS, &settings->invertColor));
        items.push_back(MenuItem(STR_BATICON, MenuAction::TOGGLE_BATTERY_ICON, MenuPage::DISPLAY_OPTIONS,
                                 &settings->optionalFeatures.batteryIcon));
        items.push_back(
            MenuItem(STR_24HCLOCK_ABRV, MenuAction::TOGGLE_24H_CLOCK, MenuPage::DISPLAY_OPTIONS, &settings->twentyFourHourTime));
        items.push_back(
            MenuItem(STR_METRIC_UNITS, MenuAction::TOGGLE_METRIC_UNITS, MenuPage::DISPLAY_OPTIONS, &settings->metricUnits));

        items.push_back(MenuItem(STR_EXIT, MenuPage::EXIT));
        break;

    case APPLETS:
        populateAppletPage();
        items.push_back(MenuItem(STR_EXIT, MenuPage::EXIT));
        break;

    case AUTOSHOW:
        populateAutoshowPage();
        items.push_back(MenuItem(STR_EXIT, MenuPage::EXIT));
        break;

    case AUX_BUTTON:
        populateAuxButtonPage();
        items.push_back(MenuItem(STR_EXIT, MenuPage::EXIT));
        break;

    case BEACON:
        populateBeaconPage();
        items.push_back(MenuItem(STR_EXIT, MenuPage::EXIT));
        break;

    case EXIT:
        sendToBackground(); // Menu applet dismissed, allow normal behavior to resume
        // pagePath has now been cleared
        return;

    default:
        MESH_DEBUG_PRINTLN("WARN: Page not implemented");
    }

    // Cursor & Page Path

    // When opening root menu, move to top of page and hide cursor
    // Hiding is special behavior: allows user to open menu for a quick peek at the clock, and then exit quickly
    if (page == ROOT) {
        cursor = 0;
        cursorShown = false;
        pagePath.push_back(ROOT);
    }

    // If changing pages
    else if (pagePath.back() != page) {
        cursor = 0;               // Move cursor to top of page
        pagePath.push_back(page); // Add new page to the path
    }

    // If cursor now out of bounds, move to top of page
    else if (cursor >= items.size())
        cursor = 0;
}

void InkCore::MenuApplet::onRender()
{
    if (items.size() == 0)
        MESH_DEBUG_PRINTLN("ERROR: Empty Menu");

    setFont(fontMedium);

    // Dimensions for the slots where we will draw menuItems
    const float padding = 0.05;
    const uint16_t itemH = getLineHeight() * 1.5;
    const int16_t itemW = width() - X(padding) - X(padding);
    const int16_t itemL = X(padding);
    const int16_t itemR = X(1 - padding);
    int16_t itemT = 0; // Top (y px of current slot). Incremented as we draw. Adjusted to fit system info panel on ROOT menu.

    // How many full menuItems will fit on screen
    uint8_t slotCount = (height() - itemT) / itemH;

    // System info panel at the top of the menu
    // =========================================

    uint16_t &siH = systemInfoPanelHeight;                   // System info - height. Calculated at onForeground
    const uint8_t slotsObscured = ceilf(siH / (float)itemH); // How many slots are obscured by system info panel

    // System info - top
    // Remain at 0px, until cursor reaches bottom of screen, then begin to scroll off screen.
    // This is the same behavior we expect from the non-root menus.
    // Implementing this with the systemp panel is slightly annoying though,
    // and required adding the MenuApplet::getSystemInfoPanelHeight method
    int16_t siT;
    if (cursor < slotCount - slotsObscured - 1) // (Minus 1: comparing zero based index with a count)
        siT = 0;
    else
        siT = 0 - ((cursor - (slotCount - slotsObscured - 1)) * itemH);

    // If showing ROOT menu,
    // and the panel isn't yet scrolled off screen top
    if (pagePath.back() == ROOT) {
        drawSystemInfoPanel(0, siT, width()); // Draw the panel.
        itemT = max(siT + siH, 0);            // Offset the first menu entry, so menu starts below the system info panel
    }

    // Draw menu items
    // ===================

    // Which item will be drawn to the top-most slot?
    // Initially, this is the item 0, but may increase once we begin scrolling
    uint8_t firstItem;
    if (cursor < slotCount)
        firstItem = 0;
    else
        firstItem = cursor - (slotCount - 1);

    // Which item will be drawn to the bottom-most slot?
    // This may be beyond the slot-count, to draw a partially off-screen item below the bottom-most slow
    // This may be less than the slot-count, if we are reaching the end of the menuItems
    uint8_t lastItem = min((uint8_t)firstItem + slotCount, (uint8_t)items.size() - 1);

    // -- Loop: draw each (visible) menu item --
    for (uint8_t i = firstItem; i <= lastItem; i++) {
        // Grab the menuItem
        MenuItem item = items.at(i);

        // Center-line for the text
        int16_t center = itemT + (itemH / 2);

        // Box, if currently selected
        if (cursorShown && i == cursor)
            drawRect(itemL, itemT, itemW, itemH, BLACK);

        // Item's text
        printAt(itemL + X(padding), center, item.label, LEFT, MIDDLE);

        // Checkbox, if relevant
        if (item.checkState) {
            const uint16_t cbWH = getLineHeight();         // Checkbox: width / height
            const int16_t cbL = itemR - X(padding) - cbWH; // Checkbox: left
            const int16_t cbT = center - (cbWH / 2);       // Checkbox : top
            // Checkbox ticked
            if (*(item.checkState)) {
                fillRect(cbL, cbT, cbWH, cbWH, WHITE);
                drawRect(cbL, cbT, cbWH, cbWH, BLACK);
                // First point of tick: pen down
                const int16_t t1Y = center;
                const int16_t t1X = cbL + 3;
                // Second point of tick: base
                const int16_t t2Y = center + (cbWH / 2) - 2;
                const int16_t t2X = cbL + (cbWH / 2);
                // Third point of tick: end of tail
                const int16_t t3Y = center - (cbWH / 2) - 2;
                const int16_t t3X = cbL + cbWH + 2;
                // Draw twice: faux bold
                drawLine(t1X, t1Y, t2X, t2Y, BLACK);
                drawLine(t2X, t2Y, t3X, t3Y, BLACK);
                drawLine(t1X + 1, t1Y, t2X + 1, t2Y, BLACK);
                drawLine(t2X + 1, t2Y, t3X + 1, t3Y, BLACK);
            }
            // Checkbox ticked
            else {
                fillRect(cbL, cbT, cbWH, cbWH, WHITE);
                drawRect(cbL, cbT, cbWH, cbWH, BLACK);
            }
        }

        // Increment the y value (top) as we go
        itemT += itemH;
    }
}

void InkCore::MenuApplet::onButtonShortPress()
{
    // Push the auto-close timer back
    OSThread::setIntervalFromNow(MENU_TIMEOUT_SEC * 1000UL);

    // Move menu cursor to next entry, then update
    if (cursorShown)
        cursor = (cursor + 1) % items.size();
    else
        cursorShown = true;
    requestUpdate(Drivers::EInk::UpdateTypes::FAST);
}

void InkCore::MenuApplet::onButtonLongPress()
{
    // Push the auto-close timer back
    OSThread::setIntervalFromNow(MENU_TIMEOUT_SEC * 1000UL);

    if (cursorShown)
        execute(items.at(cursor));
    else
        showPage(MenuPage::EXIT); // Special case: Peek at root-menu; longpress again to close

    // If we didn't already request a specialized update, when handling a menu action,
    // then perform the usual fast update.
    // FAST keeps things responsive: important because we're dealing with user input
    if (!wantsToRender())
        requestUpdate(Drivers::EInk::UpdateTypes::FAST);
}

// Upwards input event from joystick
// Move up to the previous menu item (or wrap around)
void InkCore::MenuApplet::onJoystickUp()
{
    OSThread::setIntervalFromNow(MENU_TIMEOUT_SEC * 1000UL); // Push the auto-close timer back

    cursorShown = true;                                  // Show cursor, in case we just opened the menu
    cursor = (cursor + items.size() - 1) % items.size(); // Move to previous item. This might wrap around.

    requestUpdate(Drivers::EInk::UpdateTypes::FAST);
}

// Downwards input event from joystick
// Move down to next menu item
void InkCore::MenuApplet::onJoystickDown()
{
    OSThread::setIntervalFromNow(MENU_TIMEOUT_SEC * 1000UL); // Push the auto-close timer back
    onButtonShortPress();                                    // Scroll down the list of items
}

// Leftwards input event from joystick
// Move back to previous layer of the menu
// If already at root of menu: exit menu entirely
void InkCore::MenuApplet::onJoystickLeft()
{
    OSThread::setIntervalFromNow(MENU_TIMEOUT_SEC * 1000UL); // Push the auto-close timer back
    goBack();
}

// Center press of joystick
// Execute the currently selected menu item
void InkCore::MenuApplet::onJoystickCenter()
{
    OSThread::setIntervalFromNow(MENU_TIMEOUT_SEC * 1000UL); // Push the auto-close timer back
    onButtonLongPress();                                     // Select item / close
}

// Input from a connected keyboard
// Used for navigation only
void InkCore::MenuApplet::onKey(Inputs::SpecialKey k)
{
    using namespace Inputs;
    switch (k) {
    case SpecialKey::LEFT:
    case SpecialKey::BACKSPACE:
        onJoystickLeft();
        break;
    case SpecialKey::RIGHT:
        onJoystickRight();
        break;
    case SpecialKey::UP:
        onJoystickUp();
        break;
    case SpecialKey::DOWN:
        onJoystickDown();
        break;
    case SpecialKey::ENTER:
        onJoystickCenter();
        break;
    case SpecialKey::ESCAPE:
        sendToBackground();
        break;
    }
}

// Dynamically create MenuItem entries for activating / deactivating Applets, for the "Applet Selection" submenu
void InkCore::MenuApplet::populateAppletPage()
{
    assert(items.size() == 0);

    for (uint8_t i = 0; i < ui->userApplets.size(); i++) {
        const char *name = ui->userApplets.at(i)->name;
        bool *isActive = &(settings->userApplets.active[i]);

        // DebugStatsApplet is automatically added when built with MESH_DEBUG=1
        // We do not need to activate / deactivate it
        if (name == "Debug Stats")
            continue;

        items.push_back(MenuItem(name, MenuAction::TOGGLE_APPLET, MenuPage::APPLETS, isActive));
    }
}

// Dynamically create MenuItem entries for selecting which applets will automatically come to foreground when they have new
// data We only populate this menu page with applets which are actually active We use the MenuItem::checkState pointer to
// toggle the setting in MenuApplet::execute. Bit of a hack, but convenient.
void InkCore::MenuApplet::populateAutoshowPage()
{
    assert(items.size() == 0);

    for (uint8_t i = 0; i < ui->userApplets.size(); i++) {
        // Only add a menu item if applet is active
        if (settings->userApplets.active[i]) {
            const char *name = ui->userApplets.at(i)->name;
            bool *isActive = &(settings->userApplets.autoshow[i]);

            // DebugStatsApplet is only for debugging with MESH_DEBUG=1
            // We do not need to consider it for autoshow
            if (name == "Debug Stats")
                continue;

            items.push_back(MenuItem(name, MenuAction::TOGGLE_AUTOSHOW_APPLET, MenuPage::AUTOSHOW, isActive));
        }
    }
}

// Dynamically create MenuItem entries for the aux button presets, plus the long press duration
// A preset pairs an action for short press with one for long press; the checkbox marks the one in use
void InkCore::MenuApplet::populateAuxButtonPage()
{
    assert(items.size() == 0);

    Inputs::ButtonActions *auxButton = Inputs::ButtonActions::getInstance();

    for (uint8_t i = 0; i < Inputs::ButtonActions::PRESET_COUNT; i++) {
        if (!auxButton->isPresetAvailable(i))
            continue;

        const Inputs::ButtonActions::Preset &p = Inputs::ButtonActions::preset(i);
        auxPresetSelected[i] = (p.shortPress == settings->auxButton.shortPress && p.longPress == settings->auxButton.longPress);

        items.push_back(MenuItem(Inputs::ButtonActions::presetLabel(i).c_str(), MenuAction::SET_AUX_PRESET,
                                 MenuPage::AUX_BUTTON, &auxPresetSelected[i]));
    }

    std::string holdLabel = STR_AUXHOLD;
    holdLabel += ": ";
    holdLabel += to_string(settings->auxButton.longPressMs);
    holdLabel += "ms";
    items.push_back(MenuItem(holdLabel.c_str(), MenuAction::CYCLE_AUX_HOLD_TIME, MenuPage::AUX_BUTTON));
}

void InkCore::MenuApplet::populateBeaconPage()
{
    assert(items.size() == 0);

    GPSBeacon *beacon = GPSBeacon::getInstance();
    const Persistence::Settings::Beacon &cfg = settings->beacon;

    // Say what's missing, whether the beacon is running or not: a hollow icon alone doesn't explain itself
    // Selecting the warning reloads the page, so it doubles as a way to check again
    const GPSBeacon::Blocker blocker = beacon->blocker();
    if (blocker != GPSBeacon::Blocker::NONE) {
        std::string warning = "⚠ ";
        switch (blocker) {
        case GPSBeacon::Blocker::LOCATION_POLICY:
            warning += STR_BEACON_NOSHARE;
            break;
        case GPSBeacon::Blocker::GPS_OFF:
            warning += STR_BEACON_NOGPS;
            break;
        default:
            warning += STR_GNSSNOFIX;
            break;
        }
        items.push_back(MenuItem(warning.c_str(), MenuAction::NO_ACTION, MenuPage::BEACON));
    }

    // No switching on a beacon which has nothing to transmit: the item isn't there to press
    // A running beacon keeps its item whatever is wrong, or there'd be no way to switch it off
    if (blocker == GPSBeacon::Blocker::NONE || beacon->isArmed()) {
        beaconArmed = beacon->isArmed();
        items.push_back(MenuItem(STR_BEACON_ACTIVE, MenuAction::TOGGLE_BEACON, MenuPage::BEACON, &beaconArmed));
    }

    std::string label = STR_BEACON_DISTANCE ": " + to_string(cfg.thresholdMeters) + STR_METERS_ABRV;
    items.push_back(MenuItem(label.c_str(), MenuAction::CYCLE_BEACON_DISTANCE, MenuPage::BEACON));

    label = STR_BEACON_MOVING ": " + to_string(cfg.movingMinutes) + STR_MINUTES_ABRV;
    items.push_back(MenuItem(label.c_str(), MenuAction::CYCLE_BEACON_MOVING, MenuPage::BEACON));

    label = STR_BEACON_STILL ": ";
    label += cfg.stillMinutes ? to_string(cfg.stillMinutes) + STR_MINUTES_ABRV : STR_NEVER;
    items.push_back(MenuItem(label.c_str(), MenuAction::CYCLE_BEACON_STILL, MenuPage::BEACON));

    label = STR_BEACON_DURATION ": " + to_string(cfg.durationHours) + STR_HOURS_ABRV;
    items.push_back(MenuItem(label.c_str(), MenuAction::CYCLE_BEACON_DURATION, MenuPage::BEACON));
}

// Renders the panel shown at the top of the root menu.
// Displays the clock, and several other pieces of instantaneous system info,
// which we'd prefer not to have displayed in a normal applet, as they update too frequently.
void InkCore::MenuApplet::drawSystemInfoPanel(int16_t left, int16_t top, uint16_t width, uint16_t *renderedHeight)
{
    // Reset the height
    // We'll add to this as we add elements
    uint16_t height = 0;

    // Clock (potentially)
    // ====================
    std::string clockString = getTimeString();
    if (clockString.length() > 0) {
        setFont(fontLarge);
        printAt(width / 2, top, clockString, CENTER, TOP);

        height += getLineHeight();
        height += getLineHeight() * 0.1; // Padding below clock
    }

    // Stats
    // ===================

    setFont(fontMedium);

    // Position of the label row for the system info
    const int16_t labelT = top + height;
    height += getLineHeight() * 1.1; // Slightly increased spacing

    // Position of the data row for the system info
    const int16_t valT = top + height;
    height += getLineHeight() * 1.1; // Slightly increased spacing (between bottom line and divider)

    // Position of divider between the info panel and the menu entries
    const int16_t divY = top + height;
    height += getLineHeight() * 0.2; // Padding *below* the divider. (Above first menu item)

    // Create a variable number of columns
    // Either 3 or 4, depending on whether we have GPS
    // Todo
    constexpr uint8_t N_COL = 2;
    int16_t colL[N_COL];
    int16_t colC[N_COL];
    int16_t colR[N_COL];
    for (uint8_t i = 0; i < N_COL; i++) {
        colL[i] = left + ((width / N_COL) * i);
        colC[i] = colL[i] + ((width / N_COL) / 2);
        colR[i] = colL[i] + (width / N_COL);
    }

    // Info blocks, left to right

    // Voltage
    float voltage = board.getBattMilliVolts() / 1000.0;
    char voltageStr[6]; // "XX.XXV"
    sprintf(voltageStr, "%.2f" STR_VOLTS_ABRV, voltage);
    printAt(colC[0], labelT, STR_BAT_ABRV, CENTER, TOP);
    printAt(colC[0], valT, voltageStr, CENTER, TOP);

    // Divider
    for (int16_t y = valT; y <= divY; y += 3)
        drawPixel(colR[0], y, BLACK);

    // Nearby Repeaters
    printAt(colC[1], labelT, STR_NEARBY_ABRV, CENTER, TOP);
    printAt(colC[1], valT, to_string(ui->getNearbyRepeaterCount()), CENTER, TOP);

    /*
    // Divider
    for (int16_t y = valT; y <= divY; y += 3)
        drawPixel(colR[2], y, BLACK);

    // GPS satellites - todo
    printAt(colC[3], labelT, "Sats", CENTER, TOP);
    printAt(colC[3], valT, "ToDo", CENTER, TOP);
    */

    // Horizontal divider, at bottom of system info panel
    for (int16_t x = 0; x < width; x += 2) // Divider, centered in the padding between first system panel and first item
        drawPixel(x, divY, BLACK);

    if (renderedHeight != nullptr)
        *renderedHeight = height;
}

// Get the height of the the panel drawn at the top of the menu
// This is inefficient, as we do actually have to render the panel to determine the height
// It solves a catch-22 situation, where slotCount needs to know panel height, and panel height needs to know slotCount
uint16_t InkCore::MenuApplet::getSystemInfoPanelHeight()
{
    // Render *far* off screen
    uint16_t height = 0;
    drawSystemInfoPanel(INT16_MIN / 2, INT16_MIN / 2, 1, &height);

    // Note the "INT16_MIN / 2"
    // Originally this was rendered at INT16_MIN, but an underflow was causing spooky errors with the new U8G2 font support

    return height;
}