/*

    Displays information about location and the GPS hardware

*/

#pragma once

#include "Applet.h"

#include "Concurrency/OSThread.h"

#include "target.h"

namespace InkCore
{

class DebugStatsApplet : public Applet, public OSThread
{
  public:
    DebugStatsApplet();
    void onRender() override;

  private:
    int32_t runOnce() override;

    bool millisOverflows = 0; // How many times millis() overflowed
    uint32_t prevMillis = 0;
    uint32_t prevStackHighWater = -1;
    bool stackOverflow = false;
};

} // namespace InkCore