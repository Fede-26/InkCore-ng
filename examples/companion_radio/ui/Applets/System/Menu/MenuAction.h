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
    TOGGLE_KEYTONE,
    TOGGLE_MSGTONE,
    CHANGE_FRONTLIGHT_BRIGHTNESS,
    TOGGLE_BLUETOOTH,
#ifdef ENABLE_WIFI_INTERFACE
    TOGGLE_WIFI,
#endif
    TOGGLE_APPLET,
    TOGGLE_AUTOSHOW_APPLET,
    ROTATE,
    ROTATE_INPUT,
    LAYOUT,
    TOGGLE_BATTERY_ICON,
    // TOGGLE_NOTIFICATIONS, -- Mothballed --
    TOGGLE_INVERT_COLOR,
    TOGGLE_24H_CLOCK,
    TOGGLE_METRIC_UNITS,
    SET_TIMEZONE,
    SET_AUX_PRESET,
    CYCLE_AUX_HOLD_TIME,
    TOGGLE_BEACON,
    CYCLE_BEACON_DISTANCE,
    CYCLE_BEACON_MOVING,
    CYCLE_BEACON_STILL,
    CYCLE_BEACON_DURATION,
};

} // namespace InkCore