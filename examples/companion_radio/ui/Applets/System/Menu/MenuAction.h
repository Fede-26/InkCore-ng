/*

Set of end-point actions for the Menu Applet

Added as menu entries in MenuApplet::showPage
Behaviors assigned in MenuApplet::execute

*/

#pragma once

namespace InkCore
{

enum MenuAction {
    NO_ACTION,
    ADVERT,
    SHUTDOWN,
    NEXT_TILE,
    TOGGLE_FRONTLIGHT,
    TOGGLE_GPS,
    TOGGLE_BLUETOOTH,
    ENABLE_BLUETOOTH,
    TOGGLE_APPLET,
    TOGGLE_AUTOSHOW_APPLET,
    ROTATE,
    LAYOUT,
    TOGGLE_BATTERY_ICON,
    // TOGGLE_NOTIFICATIONS, -- Mothballed --
    TOGGLE_INVERT_COLOR,
    TOGGLE_12H_CLOCK,
    SET_TIMEZONE,
};

} // namespace InkCore