/*

    Displays current time

*/

#pragma once

#include "Applet.h"

#include "Concurrency/OSThread.h"

#include "target.h"

namespace InkCore
{

class ClockApplet : public Applet, public OSThread
{
  public:
    ClockApplet();
    void onRender() override;

  private:
    int32_t runOnce() override;

    std::string prevTimeString = getTimeString();
};

} // namespace InkCore