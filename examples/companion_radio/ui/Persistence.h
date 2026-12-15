/*

    InkCore's UI settings
    Saves to flash

*/

#pragma once

#include "./FlashData.h"
#include "./MessageStore.h"
#include "./UI.h"

#include "Inputs/ButtonActions.h"

namespace InkCore
{

class Persistence
{
  public:
    static constexpr uint8_t MAX_TILES_GLOBAL = 4;
    static constexpr uint8_t MAX_USERAPPLETS_GLOBAL = 16;

    // Used to invalidate old settings, if needed
    // Version 0 is reserved for testing, and will always load defaults
    static constexpr uint32_t SETTINGS_VERSION = 7;

    struct Settings {
        struct Meta {
            // Used to invalidate old savefiles, if we make breaking changes
            uint32_t version = SETTINGS_VERSION;
        } meta;

        struct UserTiles {
            // How many tiles are shown
            uint8_t count = 1;

            // Maximum amount of tiles for this display
            uint8_t maxCount = 4;

            // Which tile is focused (responding to user button input)
            uint8_t focused = 0;

            // Which applet is displayed on which tile
            // Index of array: which tile, as indexed in WindowManager::userTiles
            // Value of array: which applet, as indexed in InkCore::userApplets
            uint8_t displayedUserApplet[MAX_TILES_GLOBAL] = {0, 1, 2, 3};
        } userTiles;

        struct UserApplets {
            // Which applets are running (either displayed, or in the background)
            // Index of array: which applet, as indexed in InkCore::userApplets
            // Initial value is set by the "activeByDefault" parameter of InkCore::addApplet, in setupNicheGraphics method
            bool active[MAX_USERAPPLETS_GLOBAL]{false};

            // Which user applets should be automatically shown when they have important data to show
            // If none set, foreground applets should remain foreground without manual user input
            // If multiple applets request this at once,
            // priority is the order which they were passed to InkCore::addApplets, in setupNicheGraphics method
            bool autoshow[MAX_USERAPPLETS_GLOBAL]{false};
        } userApplets;

        // Features which the user can enable / disable via the on-screen menu
        struct OptionalFeatures {
            /* -- Notifications are mothballed --
            bool notifications = true;
            */
            bool batteryIcon = false;

            // Whether buzzer should play tone when new message arrive
            bool messageTone = true;

            // Whether buzzer should play tone on hardware button press
            bool keyTone = true;

            // Whether to display a percentage in the battery icon
            bool batteryPercentage = false;
        } optionalFeatures;

        // Some menu items may not be required, based on device / configuration
        // We can enable them only when needed, to de-clutter the menu
        struct OptionalMenuItems {
            // If aux button is used to swap between tiles, we have no need for this menu item
            bool nextTile = true;

            // Used if frontlight present, and not controlled by AUX button
            // If this item is added to menu: frontlight is always active when menu is open
            // The added menu items then allows the user to "Keep Front Light On", globally.
            bool frontlight = false;

            // Used if device may have gps hardware, but does not have a hardware switch to enable / disable
            bool gps = false;

            // Whether to allow user to rotate joystick relative to display
            bool inputRotation = false;

            // Used if frontlight should be dimmed by software
            bool frontlightBrightness = false;
        } optionalMenuItems;

        // Behavior of the aux ("function") button
        // Kept as the actions themselves, not as an index into ButtonActions' presets:
        // reordering those shouldn't silently change the user's choice
        struct AuxButton {
            Inputs::ButtonAction shortPress = Inputs::ButtonAction::LIGHT_PEEK;
            Inputs::ButtonAction longPress = Inputs::ButtonAction::LIGHT_LATCH;

            uint16_t longPressMs = 500; // How long to hold, before the long press fires
        } auxButton;

        // Periodic zero-hop advert carrying our position
        // Whether it is running is deliberately not saved: a beacon shouldn't outlive a reboot
        struct Beacon {
            uint16_t thresholdMeters = 50; // How far we must have moved, before it's worth telling anyone
            uint8_t movingMinutes = 10;    // Shortest gap between adverts
            uint8_t stillMinutes = 30;     // Longest gap between adverts. 0: say nothing while stationary
            uint8_t durationHours = 4;     // How long the beacon stays armed
        } beacon;

        /* Message persistence is mothballed
        // Values are updated by InkCore::Events, as a courtesy to applets
        struct Message {
            char from[31] = "";  // Tied to max name size (helpers/ContactInfo)
            char text[172] = ""; // Tied to max frame length
            uint32_t timestamp = 0;
        } latestContactMessage, latestChannelMessage;
        */

        // Rotation of the display
        // Multiples of 90 degrees clockwise
        // Most commonly: rotation is 0 when flex connector is oriented below display
        uint8_t rotation = 0;

        // Stores the time zone used by Applet::applyTimeZone
        struct TimeZone {
            bool ahead = false; // Ahead: UTC +X, Behind: UTC -X
            uint8_t hours = 0;
            uint8_t minutes = 0;
        } timezone;

        // Whether times should be printed in 24-hour format
        // 23:00 rather than 11:00PM
        bool twentyFourHourTime = true;

        // Rotation of the joystick, relative to the display
        // Multiples of 90 degrees clockwise
        // Needed by custom hardware builds which may have moved display from original orientation
        uint8_t inputRotation = 0;

        // Whether to draw display as light-on-dark, rather than the usual dark-on-light
        bool invertColor = false;

        // Kilometers rather than miles
        bool metricUnits = true;

        // Brightness of frontlight, 0.0 to 1.0
        float frontlightBrightness = 1.0;
    };

    void load();
    void save();

    Settings settings;
    Settings defaultSettings; // As set in nicheGraphics.h
};

} // namespace InkCore