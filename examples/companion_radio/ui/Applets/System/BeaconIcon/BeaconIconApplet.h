/*

    This applet indicates that the GPS beacon is running
    Floats top-right, left of the queue and battery icons

*/

#pragma once

#include "SystemApplet.h"

namespace InkCore
{

class BeaconIconApplet : public SystemApplet
{
  public:
    void onRender() override;

    static constexpr uint16_t paddingX = 1;
    static constexpr uint16_t paddingY = 1; // Width of cleared whitespace above and below
};

} // namespace InkCore
