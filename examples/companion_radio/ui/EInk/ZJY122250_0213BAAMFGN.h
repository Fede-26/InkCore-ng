/*

    E-Ink display driver
        - ZJY122250_0213BAAMFGN
        - Manufacturer: Zhongjingyuan
        - Size: 2.13 inch
        - Resolution: 250px x 122px
        - Flex connector marking (not a unique identifier): FPC-A002

*/

#pragma once

#include "./SSD16XX.h"

namespace InkCore::Drivers
{
class ZJY122250_0213BAAMFGN : public SSD16XX
{
    // Display properties
  private:
    static constexpr uint32_t width = 122;
    static constexpr uint32_t height = 250;
    static constexpr UpdateTypes supported = (UpdateTypes)(FULL | FAST);

  public:
    ZJY122250_0213BAAMFGN() : SSD16XX(width, height, supported) {}

  protected:
    virtual void configScanning() override;
    virtual void configWaveform() override;
    virtual void configUpdateSequence() override;
    void detachFromUpdate() override;
};

} // namespace InkCore::Drivers