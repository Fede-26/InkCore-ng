/*

    When battery is low, displays graphic of an empty battery on display,
    and triggers shutdown.

*/

#ifdef AUTO_SHUTDOWN_MILLIVOLTS

#pragma once

#include "SystemApplet.h"

#include "Concurrency/OSThread.h"

namespace InkCore
{

class LowBatteryApplet : public SystemApplet, public OSThread
{
  public:
    LowBatteryApplet();
    void onRender() override;
    void onForeground() override;

  private:
    int32_t runOnce() override;
};

} // namespace InkCore

#endif