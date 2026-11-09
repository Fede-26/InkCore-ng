/*

    Displays information about location and the GPS hardware

*/

#pragma once

#include "Applet.h"

#include "Concurrency/OSThread.h"

#include "target.h"

namespace InkCore
{

class GPSInfoApplet : public Applet, public OSThread
{
  public:
    GPSInfoApplet();
    void onRender() override;
    void onForeground() override;
    void onBackground() override;

  private:
    int32_t runOnce() override;
    bool getGPSState(); // Whether GPS is on or off, according to software (not hw switch)

    bool wasSwitchOn = false;  // Whether GPS hardware switch was on when runOnce last ran
    bool wasAppOn = false;     // Whether GPS enable prefs was on when runOnce last ran
    bool hadFix = false;       // Whether the GPS had a fix when runOnce last ran
    bool lostFix = false;      // If GPS lost fix, but too soon to update. "Debouncing"..
    uint32_t prevSats = 0;     // Count of satellites when runOnce last ran
    double prevLat = 0;        // Latitude when runOnce last ran
    double prevLon = 0;        // Longitude when runOnce last ran
    double prevAlt = 0;        // Altitude when runOnce last run
    uint32_t prevUpdateMs = 0; // When the display was last updated
    uint32_t lostFixMs = 0;    // When GPS lost fix. For "debouncing".

    LocationProvider *lp; // For accessing GPS info
};

} // namespace InkCore