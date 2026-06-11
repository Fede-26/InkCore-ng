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

class BasicExampleApplet : public Applet
{
  public:
    // You must have an onRender() method
    // All drawing happens here

    void onRender() override;
};

} // namespace InkCore