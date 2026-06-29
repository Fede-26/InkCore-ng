/*

    Allow user to set timezone offset, manually, relative to UTC

*/

#pragma once

#include "SystemApplet.h"

namespace InkCore
{

class TimeZoneApplet : public SystemApplet
{
  public:
    void onRender() override;
    void onForeground() override;
    void onBackground() override;
    void onButtonShortPress() override;
    void onButtonLongPress() override;
    void onJoystickUp() override;
    void onJoystickDown() override;
    void onJoystickLeft() override;
    void onJoystickRight() override;
    void onJoystickCenter() override;
    void onKey(Inputs::SpecialKey k) override;
    void onShutdown() override;
    void onReboot() override;

  private:
    // Which section of the time zone the user is editing
    enum class Boxes {
        SIGN,
        HOURS,
        MINUTES,
    } currentBox;
};

} // namespace InkCore