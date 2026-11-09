#include "./NoiseFloorApplet.h"

#include "target.h"

InkCore::NoiseFloorApplet::NoiseFloorApplet() : OSThread("NoiseFloorApplet")
{
    // Don't start begin running our thread until applet is activated
    OSThread::disable();
}

void InkCore::NoiseFloorApplet::onActivate()
{
    // Schedule to run every 15 seconds
    OSThread::setIntervalFromNow(15 * 1000UL);
    OSThread::enabled = true;
}

void InkCore::NoiseFloorApplet::onDeactivate()
{
    OSThread::disable();
}

void InkCore::NoiseFloorApplet::onForeground()
{
    // Remember when applet became foreground.
    // We decrease update frequency after a few minutes, to protect display.
    foregroundAtMs = millis();
}

void InkCore::NoiseFloorApplet::onRender()
{
    // If no observations yet
    if (noiseObservations.size() == 0) {
        runOnce(); // (Hacky) make sure we have at least one observation
    }

    // Create the label which will be draw right of the newest marker
    // Need to create now, so we can leave space for it while plotting the graph
    setFont(fontSmall);
    std::string label;
    label += to_string(noiseObservations.front());
    label += STR_DBM_ABRV;

    // Measure the string,
    // and if we've got space, use a larger font
    AppletFont fontLabel = fontMedium;
    setFont(fontLabel);
    uint16_t wLabel = getUTF8Width(label.c_str()); // Approx width of the label we'll print by rightmost marker
    if (wLabel < X(0.25)) {
        fontLabel = fontLarge;
        setFont(fontLabel);
        wLabel = getUTF8Width(label.c_str());
    }

    // Set dimensions for the graph area
    setFont(fontSmall); // Limited by the max / min val labels
    const int16_t yTop = getHeaderHeight() + getLineHeight() + 2;
    const int16_t yBot = Y(1.0) - getLineHeight() - 2;

    // Count how many points we can fit on the x axis
    // This value is used to prune the vector, in runOnce()
    numPoints = (width() - wLabel - xSpacing) / xSpacing; // Make sure we have enough room to print the label

    // Prune the vector
    // This is also done in runOnce, but we don't know width() until rendering
    if (noiseObservations.size() > numPoints) {
        noiseObservations.resize(numPoints);
        noiseObservations.shrink_to_fit();
    }

    // Find scale for the graph
    // This scale persists between runs
    static int32_t loudest = noiseObservations.front();
    static int32_t quietest = noiseObservations.back();
    for (auto noise : noiseObservations) {
        loudest = max(loudest, noise);
        quietest = min(quietest, noise);
    }
    int32_t mid = (loudest + quietest) / 2;
    int32_t range = (loudest - quietest);

    // Draw title at top of display
    drawHeader(STR_NOISEFLOOR);

    // Draw the graph points, and connecting lines
    // --------------------------------------------

    uint32_t yPoint;
    uint32_t yPointPrev;
    uint32_t xPoint = 3; // Initial offset
    uint32_t xPointPrev;

    // Most recent observation is first, so we step backwards, and draw from left to right
    for (int32_t i = noiseObservations.size() - 1; i >= 0; i--) {
        int32_t noise = noiseObservations.at(i); // Noise (in dBm) of this observation

        // Scale Y, so we can fit all points on display
        if (range > 0) {
            yPoint = map(noise, quietest, loudest, yBot, yTop);
        } else {
            yPoint = Y(0.5);
        }

        // Draw line connecting points
        if (i != noiseObservations.size() - 1) { // Skip first loop, no previous point yet
            int16_t xPointPrev = xPoint - xSpacing;
            drawLine(xPointPrev, yPointPrev, xPoint, yPoint, BLACK);
        }
        yPointPrev = yPoint; // Store for drawing next point

        // Draw marker
        fillCircle(xPoint, yPoint, 1, BLACK);

        // Increment the cursor
        xPoint += xSpacing;
    }

    // Print min and max values for noise floor
    // ----------------------------------------

    setFont(fontSmall);
    uint16_t lhSmall = getLineHeight();

    std::string labelLoud = to_string(loudest) + STR_DBM_ABRV;
    std::string labelQuiet = to_string(quietest) + STR_DBM_ABRV;

    const uint16_t wLabelLoud = getUTF8Width(labelLoud.c_str());
    const uint16_t wLabelQuiet = getUTF8Width(labelQuiet.c_str());
    const uint16_t wPadLabel = 2;

    // Print max and/or min labels
    // Todo: tidy this?
    if (noiseObservations.front() != loudest)
        printAt(X(1.0) - wPadLabel, yTop - 2, STR_MAX_ABRV " " + to_string(loudest) + STR_DBM_ABRV, RIGHT, BOTTOM);

    if (noiseObservations.front() != quietest)
        printAt(X(1.0) - wPadLabel, yBot + 2, STR_MIN_ABRV " " + to_string(quietest) + STR_DBM_ABRV, RIGHT, TOP);

    // Print the current noise floor right of the rightmost marker
    // ------------------------------------------------------------

    setFont(fontLabel);
    uint16_t lhLabel = getLineHeight(); // Need to measure this now too, before font changes again
    printAt(X(1.0) - wPadLabel, yPoint, label, RIGHT, MIDDLE);
    printAt(X(1.0) - wPadLabel - 1, yPoint, label, RIGHT, MIDDLE); // Double print for faux bold
}

// Our thread's task, to be run periodically
int32_t InkCore::NoiseFloorApplet::runOnce()
{
    // Prune the vector
    // numPoints isn't calculated until the applet renders, but we've initialized with a sensible value
    if (noiseObservations.size() > numPoints) {
        noiseObservations.resize(numPoints);
        noiseObservations.shrink_to_fit();
    }

    noiseObservations.insert(noiseObservations.begin(), radio_driver.getNoiseFloor());

    // Slow down updates once we've been foreground for five minutes
    // Protects display

    const uint32_t now = millis();
    const uint32_t foregroundMs = now - foregroundAtMs;
    const uint32_t sinceUpdateMs = now - updatedAtMs;

    if (foregroundMs < 5 * 60 * 1000UL  // Applet became foreground recently, or
        || sinceUpdateMs > 60 * 1000UL) // Applet hasn't updated recently
    {
        requestUpdate();
        updatedAtMs = now;
    }
    return OSThread::interval;
}