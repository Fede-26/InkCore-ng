/*

    Shows the Meshtastic logo fullscreen, with accompanying text
    Used for boot and shutdown

*/

#pragma once

#include "Concurrency/OSThread.h"
#include "SystemApplet.h"

namespace InkCore
{

class LogoApplet : public SystemApplet, public OSThread
{
  public:
    LogoApplet();
    void onRender() override;
    void onForeground() override;
    void onBackground() override;
    void onShutdown() override;
    void onReboot() override;
    void onFormat() override;

  protected:
    int32_t runOnce() override;

    std::string textLeft;
    std::string textRight;
    std::string textTitle1;
    std::string textTitle2;
    AppletFont fontTitle;
    bool inverted = false; // Invert colors. Used during shutdown, to restore display health.
};

} // namespace InkCore