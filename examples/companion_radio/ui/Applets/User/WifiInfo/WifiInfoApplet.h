/*

    Displays information about wifi

*/

#pragma once

#ifdef ENABLE_WIFI_INTERFACE

#include "Applet.h"

#include "Concurrency/OSThread.h"

#include "target.h"

namespace InkCore
{

class WifiInfoApplet : public Applet, public OSThread
{
  public:
    WifiInfoApplet();
    void onRender() override;
    void onForeground() override;
    void onBackground() override;

  private:
    int32_t runOnce() override;
};

} // namespace InkCore

#endif