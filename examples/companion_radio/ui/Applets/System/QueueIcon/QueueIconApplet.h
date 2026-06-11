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
    void onOfflineQueueChange(uint32_t queueLength) override;
    int32_t runOnce() override;

    static constexpr uint16_t paddingX = 1;
    static constexpr uint16_t paddingY = 1; // Width of cleared whitespace above and below

    uint32_t queueLength = 0;
};

} // namespace InkCore