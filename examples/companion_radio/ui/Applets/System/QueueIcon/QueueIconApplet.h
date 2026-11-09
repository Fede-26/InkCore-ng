/*

    This applet indicates when the device has messages which have not yet been tranferred to app (offline queue)
    Floats top-right (left of battery icon)

*/

#pragma once

#include "Concurrency/OSThread.h"
#include "SystemApplet.h"

namespace InkCore
{

class QueueIconApplet : public SystemApplet, public OSThread
{
  public:
    QueueIconApplet();
    void onRender() override;
    void onForeground() override;
    void onOfflineQueueChange(uint32_t queueLength) override;

    static constexpr uint16_t paddingX = 1;
    static constexpr uint16_t paddingY = 1; // Width of cleared whitespace above and below

  private:
    int32_t runOnce() override;

    uint32_t queueLength = 0;
};

} // namespace InkCore