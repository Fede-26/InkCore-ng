/*

This applet floats top-left, giving a graphical representation of battery remaining
It should be optional, enabled by the on-screen menu

*/

#pragma once

#include "MyMesh.h"
#include "SystemApplet.h"

namespace InkCore
{

class BatteryIconApplet : public SystemApplet, public OSThread
{
  public:
    BatteryIconApplet();

    void onRender() override;
    static constexpr uint16_t hatchW = 3;   // Width of background blur to left of battery (depth effect for applet header)
    static constexpr uint16_t paddingY = 1; // Width of cleared whitespace above and below battery

  private:
    int32_t runOnce() override;
    uint8_t socRounded = 0; // Battery state of charge, rounded to nearest 10%
};

} // namespace InkCore