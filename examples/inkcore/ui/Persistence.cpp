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