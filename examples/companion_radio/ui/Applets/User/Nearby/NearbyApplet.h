/*

    Displays a list (and count) of repeters to which we have a direct connection,
    along with signal strength, and distance, if known.

*/

#pragma once

#include "Applet.h"

namespace InkCore
{

class NearbyApplet : public Applet
{
  public:
    void onRender() override;
    void onNearbyRepeater(ContactInfo &contact) override;

  private:
    void drawCard(int16_t y, ContactInfo *contact, SignalStrength signal);
    void drawSignalIndicator(int16_t x, int16_t y, uint16_t w, uint16_t h, SignalStrength signal);
};

} // namespace InkCore