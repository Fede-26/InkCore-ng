/*

Shows the Bluetooth passkey during pairing

*/

#pragma once

#include "SystemApplet.h"

namespace InkCore
{

class PairingApplet : public SystemApplet
{
  public:
    void onRender() override;
    void onForeground() override;
    void onBackground() override;
    void onBLEPairing(std::string deviceName, std::string passKey) override;
    void onBLEConnect() override;
    void onBLEDisconnect() override;

  protected:
    std::string deviceName = "";
    std::string passKey = ""; // Passkey. Six digits, possibly with leading zeros
};

} // namespace InkCore