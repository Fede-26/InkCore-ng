/*

Sub-menu for InkCore::MenuApplet
Structure of the menu is defined in showPage()

*/

#pragma once

#include <Arduino.h>

namespace InkCore
{

// Sub-menu for MenuApplet
enum MenuPage : uint8_t {
    ROOT, // Initial menu page
    SYSTEM_OPTIONS,
    DISPLAY_OPTIONS,
    APPLETS,
    AUTOSHOW,
    AUX_BUTTON,
    BEACON,
    EXIT, // Dismiss the menu applet
};

} // namespace InkCore