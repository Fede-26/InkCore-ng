#include "./Persistence.h"

// Load settings and latestMessage data
void InkCore::Persistence::load()
{
    // A copy of the defaults set in nicheGraphics.h
    defaultSettings = settings;

    // Load the InkCore settings from flash, and check version number
    bool loadSucceeded = FlashData<Settings>::load(&settings, "settings");
    if (!loadSucceeded || settings.meta.version != SETTINGS_VERSION || settings.meta.version == 0) {
        MESH_DEBUG_PRINTLN("WARN: Using default InkCore settings");
        settings = defaultSettings;
    }
}

// Save the InkCore settings to flash
void InkCore::Persistence::save()
{
    FlashData<Settings>::save(&settings, "settings");
}

/*
void InkCore::Persistence::printSettings(Settings *settings)
{
    if (SETTINGS_VERSION != 1)
        MESH_DEBUG_PRINTLN("WARN: Persistence::printSettings was written for SETTINGS_VERSION=1, current is %d",
SETTINGS_VERSION);

    MESH_DEBUG_PRINTLN("meta.version=%d", settings->meta.version);
    MESH_DEBUG_PRINTLN("userTiles.count=%d", settings->userTiles.count);
    MESH_DEBUG_PRINTLN("userTiles.maxCount=%d", settings->userTiles.maxCount);
    MESH_DEBUG_PRINTLN("userTiles.focused=%d", settings->userTiles.focused);
    for (uint8_t i = 0; i < MAX_TILES_GLOBAL; i++)
        MESH_DEBUG_PRINTLN("userTiles.displayedUserApplet[%d]=%d", i, settings->userTiles.displayedUserApplet[i]);
    for (uint8_t i = 0; i < MAX_USERAPPLETS_GLOBAL; i++)
        MESH_DEBUG_PRINTLN("userApplets.active[%d]=%d", i, settings->userApplets.active[i]);
    for (uint8_t i = 0; i < MAX_USERAPPLETS_GLOBAL; i++)
        MESH_DEBUG_PRINTLN("userApplets.autoshow[%d]=%d", i, settings->userApplets.autoshow[i]);
    MESH_DEBUG_PRINTLN("optionalFeatures.batteryIcon=%d", settings->optionalFeatures.batteryIcon);
    MESH_DEBUG_PRINTLN("optionalMenuItems.nextTile=%d", settings->optionalMenuItems.nextTile);
    MESH_DEBUG_PRINTLN("optionalMenuItems.backlight=%d", settings->optionalMenuItems.backlight);
    MESH_DEBUG_PRINTLN("tips.firstBoot=%d", settings->tips.firstBoot);
    MESH_DEBUG_PRINTLN("tips.safeShutdownSeen=%d", settings->tips.safeShutdownSeen);
    MESH_DEBUG_PRINTLN("rotation=%d", settings->rotation);
    MESH_DEBUG_PRINTLN("recentlyActiveSeconds=%d", settings->recentlyActiveSeconds);
}
*/