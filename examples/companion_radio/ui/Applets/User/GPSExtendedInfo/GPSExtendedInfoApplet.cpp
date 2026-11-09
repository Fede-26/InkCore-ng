#include "./GPSExtendedInfoApplet.h"

#include "GeoFormat.h"

#include <cmath>

// Rate limit for display updates
// Without this, GPS jitter redraws the screen every poll, and DisplayHealth
// promotes every tenth redraw to a FULL refresh. Same limit used by GPSInfoApplet
static const uint32_t MIN_UPDATE_INTERVAL = 60 * 1000UL;

// How far we need to have moved before a redraw is worth it
// Roughly 110 m
static const double MOVED_ENOUGH = 0.001;

// Number of significant digits in the plus code
// 11 gives roughly 3.5 x 2.8 m, and still fits the narrowest panel in fontMedium
static const uint8_t OLC_DIGITS = 11;

// NUmber of pairs in the Maidenhead locator
static const uint8_t MAIDENHEAD_PAIRS = 4;

// Label and value blocks we draw
static const uint8_t BLOCK_COUNT = 2;


InkCore::GPSExtendedInfoApplet::GPSExtendedInfoApplet() : OSThread("GPS Extended Info")
{
    // Don't start running our thread just yet
    OSThread::disable();

    // Attempt to get the LocationProvider instance, for accessing info about the gps
    lp = sensors.getLocationProvider();
}

void InkCore::GPSExtendedInfoApplet::onForeground()
{
    // Begin calling runOnce periodically
    // Our values change slowly, so poll less often than GPSInfoApplet
    OSThread::setIntervalFromNow(10 * 1000UL);
    OSThread::enabled = true;
}

void InkCore::GPSExtendedInfoApplet::onBackground()
{
    OSThread::disable();
}

// Poll GPS. If any of our values would now draw differently, update the display
int32_t InkCore::GPSExtendedInfoApplet::runOnce()
{
    const uint32_t now = millis();
    bool update = false;

    if (lp) {
        const bool hasFix = lp->isValid();

        // Show gain or loss of fix straight away
        if (hasFix != hadFix) {
            hadFix = hasFix;
            update = true;
        }

        // Rate limit the position check, to protect the display
        const bool tooSoonForUpdate = (now - updatedAtMs < MIN_UPDATE_INTERVAL);

        if (hasFix && !tooSoonForUpdate) {
            const double lat = lp->getLatitude() / 1E6;
            const double lon = lp->getLongitude() / 1E6;

            // Moved far enough that the codes will print differently
            if (fabs(lat - prevLat) >= MOVED_ENOUGH || fabs(lon - prevLon) >= MOVED_ENOUGH) {
                prevLat = lat;
                prevLon = lon;
                update = true;
            }
        }
    }

    if (update) {
        updatedAtMs = now;
        requestUpdate();
    }

    return OSThread::interval;
}

void InkCore::GPSExtendedInfoApplet::onRender()
{
    drawHeader(STR_GNSSEXTINFO);

    // Without a fix there is nothing to derive
    if (!lp || !lp->isValid()) {
        setFont(fontSmall);
        printAt(X(0.5), Y(0.5), STR_GNSSNOFIX, CENTER, MIDDLE);
        return;
    }

    // Note: divide by 1E6 because lat and lon are stored as integers
    const double lat = lp->getLatitude() / 1E6;
    const double lon = lp->getLongitude() / 1E6;

    const std::string plusCode = GeoFormat::toOLC(lat, lon, OLC_DIGITS);
    const std::string locator = GeoFormat::toMaidenhead(lat, lon, MAIDENHEAD_PAIRS);

    const AppletFont fontValue = chooseValueFont(plusCode, locator);

    // Center the group vertically, so it doesn't hug the header on a tall tile
    setFont(fontSmall);
    const uint16_t hLabel = getLineHeight();
    const uint16_t gap = hLabel / 2;
    setFont(fontValue);
    const uint16_t used = (BLOCK_COUNT * (hLabel + getLineHeight())) + ((BLOCK_COUNT - 1) * gap);

    const uint16_t avail = height() - getHeaderHeight();
    int16_t y = getHeaderHeight() + ((avail > used) ? (avail - used) / 2 : 0);

    printBlock(y, fontValue, STR_PLUSCODE, plusCode);
    y += gap;
    printBlock(y, fontValue, STR_MAIDENHEAD, locator);
}

// How far the value is indented beneath its label
// Call with the value font already set
uint16_t InkCore::GPSExtendedInfoApplet::valueIndent()
{
    return getLineHeight() / 4;
}


// Largest value font which fits this tile, both down it and across it
InkCore::AppletFont InkCore::GPSExtendedInfoApplet::chooseValueFont(const std::string &plusCode, const std::string &locator)
{
    // Labels always use the small font to leave more room for the value
    setFont(fontSmall);
    const uint16_t hLabel = getLineHeight();
    const uint16_t gap = hLabel / 2;

    const uint16_t avail = height() - getHeaderHeight();

    const AppletFont candidates[] = {fontLarge, fontMedium, fontSmall};
    for (const AppletFont &candidate : candidates) {
        setFont(candidate);

        // Values are drawn indented, so they have less room than the full width of the tile
        const uint16_t room = (width() > valueIndent()) ? width() - valueIndent() : 0;

        const uint16_t needed = (BLOCK_COUNT * (hLabel + getLineHeight())) + ((BLOCK_COUNT - 1) * gap);
        if (needed <= avail && getUTF8Width(plusCode.c_str()) <= room && getUTF8Width(locator.c_str()) <= room)
            return candidate;
    }

    // Nothing fits properly and fall back to the smallest font
    return fontSmall;
}



// Draw one label + value block, advancing y past it
void InkCore::GPSExtendedInfoApplet::printBlock(int16_t &y, const AppletFont &fontValue, const char *label,
                                                const std::string &value)
{
    setFont(fontSmall);
    printAt(0, y, label);
    y += getLineHeight();

    setFont(fontValue);
    printAt(valueIndent(), y, value); // Slight indent, to sit the value under its label
    y += getLineHeight();
}
