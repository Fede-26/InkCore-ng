/*

A bare-minimum example of an InkCore applet.
Only prints Hello World.

In variants/<your device>/target.cpp:

    - include this .h file
    - add the following line of code to ui_init():
        ui->addApplet("Basic", new InkCore::BasicExampleApplet);

*/

#pragma once

#include "Applet.h"

namespace InkCore
{

class TimerExampleApplet : public Applet, public OSThread
{
  public:
    TimerExampleApplet();

    // You must have an onRender() method
    // All drawing happens here

    void onRender() override;

  private:
    int32_t runOnce() override;

    uint8_t exampleCounter = 0;
};

} // namespace InkCore