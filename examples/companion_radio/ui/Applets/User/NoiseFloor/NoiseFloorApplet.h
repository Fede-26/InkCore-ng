/*

    Displays information about the noise floor
        - line graph on left
        - current value on right, with max and min

*/

#pragma once

#include "Applet.h"

#include "Concurrency/OSThread.h"

#include <vector>

namespace InkCore
{

class NoiseFloorApplet : public Applet, public OSThread
{
  public:
    NoiseFloorApplet();
    void onRender() override;
    void onActivate() override;
    void onDeactivate() override;
    void onForeground() override;

  private:
    int32_t runOnce() override; // Timer method

    std::vector<int32_t> noiseObservations;

    const int16_t xSpacing = 10; // 15px between graph points
    uint8_t numPoints = 20;      // How many graph points will fit on the screen. Calculated on render.
    uint32_t foregroundAtMs = 0; // When the applet became foreground
    uint32_t updatedAtMs = 0;
};

} // namespace InkCore