#include "./GPSBeacon.h"

#include "MapUtils.h"
#include "Persistence.h"
#include "SystemApplet.h"
#include "UI.h"

#include "MyMesh.h"
#include "target.h" // For sensors

using namespace InkCore;

// How often we take a look. Well below the shortest interval on offer, so a move is noticed promptly
static constexpr uint32_t CHECK_INTERVAL_MS = 60 * 1000UL;

// Runs unable to transmit before we admit there's a problem
// The M5's receiver drops its fix for a moment at a time (see GPSInfoApplet), and the icon shouldn't follow it
static constexpr uint8_t BLOCKED_RUNS_ALLOWED = 3;

// Runs with a fix before we trust it
// A receiver which has just reacquired can be badly wrong, and that position would also become
// the reference for every distance check after it
static constexpr uint8_t SETTLE_RUNS = 2;

// Values the menu offers, in the order it cycles them
// Below 25m we'd be reacting to the receiver's own noise rather than to the user walking
static constexpr uint16_t THRESHOLDS_M[] = {25, 50, 100, 250};
static constexpr uint16_t MOVING_MINUTES[] = {2, 5, 10, 15, 30};
static constexpr uint16_t STILL_MINUTES[] = {15, 30, 60, 0}; // 0: say nothing at all while we're standing still
static constexpr uint16_t DURATION_HOURS[] = {1, 2, 4, 8};

// Get access to (or create) the singleton instance of this class
GPSBeacon *GPSBeacon::getInstance()
{
    static GPSBeacon *const singletonInstance = new GPSBeacon;

    return singletonInstance;
}

GPSBeacon::GPSBeacon() : OSThread("GPS Beacon")
{
    OSThread::disable(); // Nothing to do until we're armed

    lp = sensors.getLocationProvider();
}

bool GPSBeacon::hasHardware()
{
    return lp != nullptr;
}

// Everything which has to be true before the beacon is any use
// The menu prints whichever of these is missing, rather than letting the user arm a beacon which can't transmit
GPSBeacon::Blocker GPSBeacon::blocker()
{
    if (the_mesh.getNodePrefs()->advert_loc_policy == ADVERT_LOC_NONE)
        return Blocker::LOCATION_POLICY;

    if (!lp || !lp->isEnabled())
        return Blocker::GPS_OFF;

    if (!lp->isValid())
        return Blocker::NO_FIX;

    return Blocker::NONE;
}

bool GPSBeacon::isArmed()
{
    return armed;
}

bool GPSBeacon::isReady()
{
    return ready;
}

void GPSBeacon::arm()
{
    if (blocker() != Blocker::NONE)
        return;

    armed = true;
    ready = true;
    sentSinceArmed = false;
    blockedRuns = 0;
    settledRuns = SETTLE_RUNS; // The fix has been there all along: nothing to settle
    armedAtMs = millis();

    // The first advert goes out now: no point making the user wait to find out it works
    OSThread::setIntervalFromNow(0);
    OSThread::enabled = true;

    updateIcon();
}

// Note: leaves our thread running. It disables itself on its next run
void GPSBeacon::disarm()
{
    armed = false;
    ready = false;

    updateIcon();
}

void GPSBeacon::deferNext()
{
    // Our next advert would be a copy of the one which just went out
    // Where we last reported from is unchanged: only the waiting starts again
    lastTxMs = millis();
}

int32_t GPSBeacon::runOnce()
{
    if (!armed)
        return OSThread::disable();

    const Persistence::Settings::Beacon &cfg = UI::getInstance()->persistence->settings.beacon;

    // Time's up
    if (millis() - armedAtMs >= cfg.durationHours * 60 * 60 * 1000UL) {
        disarm();
        return OSThread::disable();
    }

    // The whole lot, not just the fix: location sharing can be switched off from the app while we run,
    // and an advert with no position in it is worse than no advert at all
    if (blocker() == Blocker::NONE) {
        blockedRuns = 0;
        if (settledRuns < SETTLE_RUNS)
            settledRuns++;
    } else {
        settledRuns = 0;
        if (blockedRuns < BLOCKED_RUNS_ALLOWED)
            blockedRuns++;
    }

    const bool lost = (blockedRuns >= BLOCKED_RUNS_ALLOWED);
    const bool settled = (settledRuns >= SETTLE_RUNS); // Implies we can transmit: the counter resets whenever we can't

    // The icon rides out a brief dropout, and waits for the receiver to settle before claiming we're back
    const bool nowReady = ready ? !lost : settled;
    if (nowReady != ready) {
        ready = nowReady;
        updateIcon();
    }

    if (!settled)
        return CHECK_INTERVAL_MS;

    // First advert of this session
    if (!sentSinceArmed) {
        transmit();
        return CHECK_INTERVAL_MS;
    }

    // Never more often than this, however fast we're moving
    if (millis() - lastTxMs < cfg.movingMinutes * 60 * 1000UL)
        return CHECK_INTERVAL_MS;

    const float moved = MapUtils::latLongToMeter(lastTxLat, lastTxLon, sensors.node_lat, sensors.node_lon);
    const bool overdue = cfg.stillMinutes && (millis() - lastTxMs >= cfg.stillMinutes * 60 * 1000UL);

    if (moved >= cfg.thresholdMeters || overdue)
        transmit();

    return CHECK_INTERVAL_MS;
}

void GPSBeacon::transmit()
{
    if (!the_mesh.advert())
        return; // Packet pool was empty. We'll be back in a minute

    lastTxMs = millis();
    sentSinceArmed = true;

    // What actually went out: MyMesh::advert reads these same values
    lastTxLat = sensors.node_lat;
    lastTxLon = sensors.node_lon;
}

void GPSBeacon::updateIcon()
{
    UI *ui = UI::getInstance();
    SystemApplet *icon = ui->getSystemApplet("BeaconIcon");

    if (armed != icon->isForeground()) {
        if (armed)
            icon->bringToForeground();
        else
            icon->sendToBackground();
    }

    // The renderer ignores an update requested by a background applet, so we ask on its behalf
    ui->forceUpdate(Drivers::EInk::UpdateTypes::FAST);
}

uint16_t GPSBeacon::nextValue(Setting setting, uint16_t current)
{
    const uint16_t *values;
    uint8_t count;

    switch (setting) {
    case Setting::THRESHOLD_M:
        values = THRESHOLDS_M;
        count = sizeof(THRESHOLDS_M) / sizeof(THRESHOLDS_M[0]);
        break;

    case Setting::MOVING_MIN:
        values = MOVING_MINUTES;
        count = sizeof(MOVING_MINUTES) / sizeof(MOVING_MINUTES[0]);
        break;

    case Setting::STILL_MIN:
        values = STILL_MINUTES;
        count = sizeof(STILL_MINUTES) / sizeof(STILL_MINUTES[0]);
        break;

    case Setting::DURATION_H:
        values = DURATION_HOURS;
        count = sizeof(DURATION_HOURS) / sizeof(DURATION_HOURS[0]);
        break;
    }

    for (uint8_t i = 0; i < count; i++) {
        if (values[i] == current)
            return values[(i + 1) % count];
    }

    return values[0]; // Saved value isn't one we offer anymore
}
