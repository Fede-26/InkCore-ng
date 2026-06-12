#include "./BatteryIconApplet.h"

#include "MyMesh.h"

#include <assert.h>

InkCore::BatteryIconApplet::BatteryIconApplet() : OSThread("BatteryIcon")
{
    // Show at boot, if user has previously enabled the feature
    if (settings->optionalFeatures.batteryIcon)
        bringToForeground();

    // Start up our thread and run immediately
    OSThread::setIntervalFromNow(RUN_SAME);
    OSThread::enabled = true;
}

int32_t InkCore::BatteryIconApplet::runOnce()
{
    // We monitor the battery even when the feature is disabled,
    // so that we have up to date data ready if the feature is enabled later.
    // Otherwise could be 30s before new status update, with weird battery value displayed

    // System applets are always active
    assert(isActive());

    // Get current battery state of charge
#ifndef BATT_MIN_MILLIVOLTS
#define BATT_MIN_MILLIVOLTS 3000
#endif
#ifndef BATT_MAX_MILLIVOLTS
#define BATT_MAX_MILLIVOLTS 4200
#endif
    const uint32_t minMilliVolts = BATT_MIN_MILLIVOLTS;
    const uint32_t maxMilliVolts = BATT_MAX_MILLIVOLTS;
    int8_t newSoc = ((board.getBattMilliVolts() - minMilliVolts) * 100) / (maxMilliVolts - minMilliVolts);
    if (newSoc < 0)
        newSoc = 0; // Don't go below 0%

    // Round to the nearest 10%
    const int8_t newSocRounded = max(0, ((newSoc + 5) / 10) * 10);

    // If rounded value has changed, trigger a display update
    // It's okay to requestUpdate before we store the new value, as the update won't run until next loop()
    // Don't trigger an update if the feature is disabled
    if (this->socRounded != newSocRounded && settings->optionalFeatures.batteryIcon)
        requestUpdate();

    // Store the new value
    this->socRounded = newSocRounded;

    return 60 * 1000UL; // Run again in another 60 seconds
}

void InkCore::BatteryIconApplet::onRender()
{
    // Region for the battery icon, relative to tile
    // Leaves some empty whitespace above and below
    int16_t l = hatchW;
    int16_t t = paddingY;
    uint16_t w = width() - hatchW;
    int16_t h = height() - (2 * paddingY);

    // Clear the region beneath the battery
    // Most applets are drawing onto an empty frame buffer and don't need to do this
    // We do need to do this with the battery though, as it is an "overlay"
    fillRect(l, 0, width() - l, height(), WHITE);

    // Partially clear the left edge of the tile
    // Creates a "blur" effect on any underlying text
    // Illusion of depth for applet header text passing behind the battery
    hatchRegion(0, 0, l, h, 2, WHITE);

    // Vertical centerline
    const int16_t m = t + (h / 2);

    // =====================
    // Draw battery outline
    // =====================

    // Main body of battery
    const int16_t &bodyL = l;
    const int16_t &bodyT = t;
    const uint16_t &bodyH = h;
    const uint16_t bodyW = w - 2;
    drawRect(bodyL, bodyT, bodyW, bodyH, BLACK);

    // Positive terminal "bump"
    const int16_t bumpL = bodyL + bodyW;
    const uint16_t bumpW = w - bodyW;
    const uint16_t bumpH = h / 2;
    const int16_t bumpT = m - (bumpH / 2);
    fillRect(bumpL, bumpT, bumpW, bumpH, BLACK);

    // Erase join between bump and body
    drawLine(bumpL - 1, bumpT, bumpL - 1, bumpT + bumpH - 1, WHITE);

    // ===================
    // Draw battery level
    // ===================

    constexpr int16_t slicePad = 2;
    const int16_t sliceL = bodyL + slicePad;
    const int16_t sliceT = bodyT + slicePad;
    const uint16_t sliceH = bodyH - (slicePad * 2);
    uint16_t sliceW = bodyW - (slicePad * 2);

    sliceW = (sliceW * socRounded) / 100; // Apply percentage

    hatchRegion(sliceL, sliceT, sliceW, sliceH, 2, BLACK);
    drawRect(sliceL, sliceT, sliceW, sliceH, BLACK);
}
