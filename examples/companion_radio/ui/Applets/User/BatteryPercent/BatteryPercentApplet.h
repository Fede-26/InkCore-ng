/*

    Displays battery percentage

*/

#pragma once

#include "Applet.h"

#include "Concurrency/OSThread.h"

#include "target.h"

namespace InkCore
{

class BatteryPercentApplet : public Applet, public OSThread
{
  public:
    BatteryPercentApplet();
    void onRender() override;
    bool wantsBatteryIcon() override { return false; } // Do not draw the small battery icon overtop this applet

  private:
    int32_t runOnce() override;

    const AppletFont fontHuge = AppletFont(u8g2_font_logisoso58_tr, 58 / 2, 58);
    float soc = 0; // Battery state of charge
};

} // namespace InkCore