/*

    Singleton class
    Periodic zero-hop advert, carrying our GPS position

    Whoever is in direct range watches us move. Nothing of it travels further:
    repeaters don't forward a zero-hop packet.

    Armed from the on-screen menu only, and deliberately forgotten on reboot:
    a device left in a drawer shouldn't keep announcing where it is.

*/

#pragma once

#include <Concurrency/OSThread.h>

class LocationProvider;

namespace InkCore
{

class GPSBeacon : public OSThread
{
  public:
    // Why we can't be armed. The menu shows the reason in place of the toggle
    enum class Blocker : uint8_t {
        NONE,
        LOCATION_POLICY, // Location sharing is off in the app: our adverts would carry no position
        GPS_OFF,
        NO_FIX,
    };

    // Settings the menu cycles, each through its own list of values
    enum class Setting : uint8_t {
        THRESHOLD_M,
        MOVING_MIN,
        STILL_MIN,
        DURATION_H,
    };

    static GPSBeacon *getInstance(); // Create or get the singleton instance

    bool hasHardware(); // Devices without a GPS don't get the menu item
    Blocker blocker();  // NONE if we could be armed right now
    bool isArmed();
    bool isReady(); // Armed, and the GPS is giving us a position: decides which icon is drawn

    void arm();
    void disarm();
    void deferNext(); // An advert just went out by hand: don't send ours right behind it

    static uint16_t nextValue(Setting setting, uint16_t current);

  private:
    GPSBeacon(); // Constructor made private: force use of getInstance

    int32_t runOnce() override;
    void transmit();
    void updateIcon(); // Show, hide or redraw the title bar icon, to match our state

    LocationProvider *lp = nullptr;

    bool armed = false;
    bool ready = false;
    bool sentSinceArmed = false;
    uint8_t blockedRuns = 0; // Runs unable to transmit. A GPS which drops out for a moment shouldn't flicker the icon
    uint8_t settledRuns = 0; // Runs able to transmit. A receiver which has just reacquired isn't trusted yet

    uint32_t armedAtMs = 0;
    uint32_t lastTxMs = 0;
    double lastTxLat = 0; // Where we were when we last transmitted, not where we are
    double lastTxLon = 0;
};

} // namespace InkCore
