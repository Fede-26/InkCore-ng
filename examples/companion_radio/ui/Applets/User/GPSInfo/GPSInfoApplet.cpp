#include "./GPSInfoApplet.h"

InkCore::GPSInfoApplet::GPSInfoApplet() : OSThread("GPS Info")
{
    // Don't start running our thread just yet
    OSThread::disable();

    // Attempt to get the LocationProvider instance, for accessing info about the gps
    lp = sensors.getLocationProvider();
}

void InkCore::GPSInfoApplet::onForeground()
{
    // Begin calling runOnce periodically
    OSThread::setIntervalFromNow(3 * 1000UL); // Every three seconds
    OSThread::enabled = true;
}

void InkCore::GPSInfoApplet::onBackground()
{
    OSThread::disable();
}

// Poll GPS. If any values have changed update display
int32_t InkCore::GPSInfoApplet::runOnce()
{
    uint32_t now = millis();
    bool update = false;

    // Check power state
#ifdef PIN_GPS_SWITCH
    bool isSwitchOn = digitalRead(PIN_GPS_SWITCH);
    bool isAppOn = getGPSState();
    if ((isSwitchOn != wasSwitchOn) || (isAppOn != wasAppOn)) { // Has the power state changed
        update = true;                                          // Need to update display
        wasSwitchOn = isSwitchOn;                               // Cache for next run
        wasAppOn = isAppOn;
    }
#else
    bool isAppOn = getGPSState();
    if (isAppOn != wasAppOn) { // Has the power state changed
        update = true;         // Need to update display
        wasAppOn = isAppOn;    // Cache for next run
    }
#endif

    // Only if we actually have a gps
    if (lp) {
        const bool hasFix = lp->isValid();
        const uint32_t sats = lp->satellitesCount();
        const double lat = lp->getLatitude() / 1E6;
        const double lon = lp->getLongitude() / 1E6;
        const double alt = lp->getAltitude() / 1000.0;

        // Lost fix
        // =========

        // Check if just lost GPS lock
        // Delay reacting to this
        if (hadFix && !hasFix) {
            lostFix = true;
            lostFixMs = now;
            hadFix = false;
        }

        // Check if lost GPS more than 3 seconds ago
        // "Debouncing"
        // Workaround for Elecrow ThinkNode M5 GPS, which reports lost fix every second??
        if (lostFix && now - lostFixMs > 3 * 1000UL) {
            lostFix = false;
            update = true;
        }

        // Got fix
        // ========

        // Check if lost or found GPS lock
        if (hasFix != hadFix) {
            update = true;
            hadFix = true;
        }

        // Values changed
        // ==============

        // Rate limit updating the remaining values
        const bool tooSoonForUpdate = (now - prevUpdateMs < 60 * 1000UL);
        if (!tooSoonForUpdate) {
            // Satellite count
            if (sats != prevSats) {
                update = true;
                prevSats = sats;
            }

            // Check if following values have changed enough that they will draw differently
            // (as a result of rounding)

            // Latitude
            if (lat - prevLat >= 0.001 || lat - prevLat <= -0.001) {
                update = true;
                prevLat = lat;
            }

            // Longitude
            if (lon - prevLon >= 0.001 || lon - prevLon <= -0.001) {
                update = true;
                prevLon = lon;
            }

            // Altitude
            if (alt - prevAlt >= 1 || alt - prevAlt <= -1) {
                update = true;
                prevAlt = alt;
            }
        }
    }

    // Actually request the update, if needed
    if (update) {
        prevUpdateMs = now;
        requestUpdate();
        requestAutoshow(); // Not sure why anyone would want this, but allow for it regardless
    }

    return OSThread::interval; // Same delay before next execution
}

void InkCore::GPSInfoApplet::onRender()
{
    // Applet name, in bar at top of our canvas
    drawHeader(STR_GNSSINFO);

    uint16_t infoHeight = height() - getHeaderHeight();
    int16_t top = getHeaderHeight();

    // Decide whether we can fit medium font
    setFont(fontMedium);
    bool squish = false;
    if (infoHeight < 7 * getLineHeight()) {
        setFont(fontSmall);
        squish = true;
    }

#ifdef PIN_GPS_SWITCH
    bool hasSwitch = true;
    bool isSwitchOn = digitalRead(PIN_GPS_SWITCH);
    bool isAppOn = getGPSState();
    bool isOn = (isSwitchOn && isAppOn);
#else
    bool hasSwitch = false;
    bool isAppOn = getGPSState();
    bool isSwitchOn = false;
    bool isOn = (isAppOn);
#endif

    // Titles, left side
    // ------------------

    const char *strPower = STR_POWER;
    const char *strState = STR_STATE;
    const char *strSats = STR_SATELLITES_ABRV;
    const char *strLat = STR_LATITUDE_ABRV;
    const char *strLong = STR_LONGITUDE_ABRV;
    const char *strAlt = STR_ALTITUDE_ABRV;

    const uint16_t wStrPower = getUTF8Width(strPower);
    const uint16_t wStrState = getUTF8Width(strState);
    const uint16_t wStrSats = getUTF8Width(strSats);
    const uint16_t wStrLat = getUTF8Width(strLat);
    const uint16_t wStrLong = getUTF8Width(strLong);
    const uint16_t wStrAlt = getUTF8Width(strAlt);

    uint16_t wTitle = 0;
    wTitle = max(wTitle, wStrPower);
    wTitle = max(wTitle, wStrState);
    if (isOn) {
        wTitle = max(wTitle, wStrSats);
        wTitle = max(wTitle, wStrLat);
        wTitle = max(wTitle, wStrLong);
        wTitle = max(wTitle, wStrAlt);
    }

    const uint16_t lh = getLineHeight();
    const uint16_t xPad = lh / 3;
    const uint16_t yPad = squish ? 0 : lh / 4; // Pack lines closer together if we don't have much room
    const uint16_t ySp = lh + yPad;            // Y Spacing

    printAt(0, top + yPad, strPower);

    if (isOn) {
        printAt(0, top + yPad + (1 * ySp), strState);

        if (lp && lp->isValid()) { // If has gps lock
            printAt(0, top + yPad + (2 * ySp), strSats);
            printAt(0, top + yPad + (3 * ySp), strLat);
            printAt(0, top + yPad + (4 * ySp), strLong);
            printAt(0, top + yPad + (5 * ySp), strAlt);
        }
    }

    // Draw a dashed divider between title and value section
    // ------------------------------------------------------

    const int16_t xDiv = wTitle + xPad;
    for (int16_t y = top + 3; y < Y(1.0); ++y) { // Manual padding at top, in case squash
        if (!(y % 5))
            drawPixel(xDiv, y, BLACK); // Every fifth pixel
    }

    // Print info on right
    // -------------------

    const int16_t xInfo = xDiv + (2 * xPad);

    // Power
    const char *strPowerVal;
    if (isOn)
        strPowerVal = STR_GNSSON;
    else if (hasSwitch && isSwitchOn && !isAppOn)
        strPowerVal = STR_GNSSOFFINAPP;
    else
        strPowerVal = STR_GNSSOFF;

    // State
    const char *strStateVal;
    if (lp == NULL)
        strStateVal = STR_GNSSERROR;
    else if (!lp->isValid())
        strStateVal = STR_GNSSNOFIX;
    else
        strStateVal = STR_GNSSFIX;

    printAt(xInfo, top + yPad, strPowerVal);

    if (isOn) {
        printAt(xInfo, top + yPad + (1 * ySp), strStateVal);

        // Only print gps data if has lock
        if (lp && lp->isValid()) {
            // Note: divide by 1E6 because lat and lon are stored as integers

            // Latitude
            char strLatVal[9] = {0}; // -XX.XXXX'\0'
            snprintf(strLatVal, 8, "%.4lf", lp->getLatitude() / 1E6);

            // Longitude
            char strLongVal[9] = {0};
            snprintf(strLongVal, 8, "%.4lf", lp->getLongitude() / 1E6);

            printAt(xInfo, top + yPad + (2 * ySp), to_string(lp->satellitesCount()));
            printAt(xInfo, top + yPad + (3 * ySp), strLatVal);
            printAt(xInfo, top + yPad + (4 * ySp), strLongVal);
            printAt(xInfo, top + yPad + (5 * ySp), to_string(lp->getAltitude() / 1000) + STR_METERS_ABRV); // TODO: imperial units
        }
    }
}

// From the stock companion radio UI (UITask::getGPSState)
bool InkCore::GPSInfoApplet::getGPSState()
{
    int32_t num = sensors.getNumSettings();
    for (int32_t i = 0; i < num; i++) {
        if (strcmp(sensors.getSettingName(i), "gps") == 0) {
            return !strcmp(sensors.getSettingValue(i), "1");
        }
    }
    return false;
}