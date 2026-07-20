#include "./NearbyApplet.h"

#include "MapUtils.h"
#include "NearbyRepeaters.h"

#include "MyMesh.h"

// When NearbyRepeater class informs that we have a new observtion
void InkCore::NearbyApplet::onNearbyRepeater(ContactInfo &contact)
{
    // Want to update display, if applet is foreground
    requestUpdate();

    // Suggest that our applet becomes foreground, if permitted
    requestAutoshow();
}

void InkCore::NearbyApplet::onRender()
{
    // Title at top of applet
    std::string headerText = STR_NEARBYREPEATERS ": ";
    if (getUTF8Width(headerText.c_str()) > width() / 2) // Measure to check if we can fit full title
        headerText = STR_NEARBYREPEATERS_ABRV ": ";
    headerText += to_string(ui->getNearbyRepeaterCount());
    drawHeader(headerText);

    setFont(fontMedium);
    uint16_t lh = getLineHeight();
    uint16_t pad = lh / 4;

    // Top of each line
    // Will increment as we draw
    int16_t cursorY = getHeaderHeight() + pad;

    // For each nearby repeater
    for (auto ob : ui->getNearbyRepeaterObservations()) {

        // Attempt to get contact
        // Only matching 3 bytes to save time
        ContactInfo *contact = the_mesh.lookupContactByPubKey(ob.id.pub_key, 3);

        // Skip if no contact found
        if (!contact)
            continue;

        drawCard(cursorY, contact, ob.snr);

        // Move down, ready to draw next line
        cursorY += lh + pad;

        // No need to keep drawing if we're already off screen
        if (cursorY > height() + lh)
            break;
    }
}

void InkCore::NearbyApplet::drawCard(int16_t cardY, ContactInfo *contact, float snr)
{
    const uint16_t lh = getLineHeight();
    const uint16_t dividerX = (width() - 1) - getUTF8Width("XXXkm");

    // Mobile phone style indicator
    drawSignalIndicator(0, cardY + 1, lh * 1.5, lh, snr); // +1 fudge factor: aligns better with the center of most chars

    // Restrict drawing, to keep a region free for the distance values
    // Only if both we and node have position
    if ((contact->gps_lat != 0 || contact->gps_lon != 0) && (sensors.node_lat != 0 || sensors.node_lon != 0))
        setCrop(0, 0, dividerX - 1, height());

    printAt(lh * 2, cardY, contact->name);

    resetCrop();

    // Distance
    // ===========

    // If both we and repeater have a position
    if ((contact->gps_lat != 0 || contact->gps_lon != 0) && (sensors.node_lat != 0.0 || sensors.node_lon != 0.0)) {
        // Get distance to repeater
        float metersAway =
            MapUtils::latLongToMeter(sensors.node_lat, sensors.node_lon, contact->gps_lat / 1E6, contact->gps_lon / 1E6);

        // Todo: imperial units
        printAt(X(1.0) - 1, cardY, localizeDistance(metersAway), RIGHT, TOP);

        // GFX effect: "hatch" the right edge of longName area
        // If name has been cropped, it will appear to fade out,
        // creating a soft barrier with the distance info
        const uint16_t dividerX = (width() - 1) - getUTF8Width("XXXkm");
        const int16_t hatchLeft = dividerX - 1 - lh;
        const int16_t hatchWidth = lh;
        hatchRegion(hatchLeft, cardY, hatchWidth, lh, 2, WHITE);
    }
}

// Draw element: a "mobile phone" style signal indicator
// We will calculate values as floats, then "rasterize" at the last moment, relative to x and w, etc
// This prevents issues with premature rounding when rendering tiny elements
void InkCore::NearbyApplet::drawSignalIndicator(int16_t x, int16_t y, uint16_t w, uint16_t h, float snr)
{

    /*
    +-------------------------------------------+
    |                                           |
    |                                           |
    |                                  barHeightRelative=1.0
    |                                  +--+ ^   |
    |        gutterW          +--+     |  | |   |
    |          <-->  +--+     |  |     |  | |   |
    |     +--+       |  |     |  |     |  | |   |
    |     |  |       |  |     |  |     |  | |   |
    | <-> +--+       +--+     +--+     +--+ v   |
    | paddingW             ^                    |
    |             paddingH |                    |
    |                      v                    |
    +-------------------------------------------+
    */

    constexpr float paddingW = 0.1; // Either side
    constexpr float paddingH = 0.1; // Above and below
    constexpr float gutterW = 0.1;  // Between bars

    constexpr float barHRel[] = {0.3, 0.5, 0.7, 1.0}; // Heights of the signal bars, relative to the tallest
    constexpr uint8_t barCount = 4; // How many bars we draw. Reference only: changing value won't change the count.

    // Dynamically calculate the width of the bars, and height of the rightmost, relative to other dimensions
    float barW = (1.0 - (paddingW + ((barCount - 1) * gutterW) + paddingW)) / barCount;
    float barHMax = 1.0 - (paddingH + paddingH);

    // Interpret the SNR
    SignalStrength strength = getSignalStrength(snr);

    int16_t rBot = 0;

    // Draw signal bar rectangles, then placeholder lines once strength reached
    for (uint8_t i = 0; i < barCount; i++) {
        // Coords for this specific bar
        float barH = barHMax * barHRel[i];
        float barX = paddingW + (i * (gutterW + barW));
        float barY = paddingH + (barHMax - barH);

        // Rasterize to px coords at the last moment
        int16_t rX = (x + (w * barX));
        int16_t rY = (y + (h * barY));
        uint16_t rW = (w * barW);
        uint16_t rH = (h * barH);

        // Make sure all bars sit on the same baseline
        if (rBot == 0) {
            rBot = rY + rH;
        }
        rY = rBot - rH; // Realign

        // Draw signal bars, until we are displaying the correct "signal strength", then just draw placeholder lines
        if (i <= strength)
            drawRect(rX, rY, rW, rH, BLACK);
        else {
            // Just draw a placeholder line
            float lineY = barY + barH;
            uint16_t rLineY = (y + (h * lineY)) + 0.5; // Rasterize
            drawLine(rX, rLineY, rX + rW - 1, rLineY, BLACK);
        }
    }
}
