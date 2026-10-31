#include "./ClockApplet.h"

#include "target.h"

#include "MemGet.h"

InkCore::ClockApplet::ClockApplet() : OSThread("Clock")
{
    OSThread::setIntervalFromNow(1000UL * 60);
    OSThread::enabled = true;
}

void InkCore::ClockApplet::onRender()
{
    std::string text = getTimeString();

    if (text.empty()) {
        printAt(X(0.5), Y(0.5), STR_CLOCK_UNSET, CENTER, MIDDLE);
        return;
    }

    uint16_t textWidth = 0;
    uint16_t textHeight = 0;

    // Test fit with fontHuge
    setFont(fontHuge);
    textWidth = getTextWidth(text);
    textHeight = getLineHeight();

    // Test fit with fontLarge
    if (textWidth > width() || textHeight > height()) {
        setFont(fontLarge);
        textWidth = getTextWidth(text);
        textHeight = getLineHeight();
    }

    // Test fit with fontMedium
    if (textWidth > width() || textHeight > height()) {
        setFont(fontMedium);
        // We won't bother trying fontSmall. Nobody wants a tiny clock
    }

    printAt(X(0.5), Y(0.5), text, CENTER, MIDDLE);
}

// Timer
// Check every 60 seconds whether time has changed
// We check for change to avoid extra refreshes, in case another applet has already caused a render
int32_t InkCore::ClockApplet::runOnce()
{
    std::string timeString = getTimeString();

    if (timeString != prevTimeString) {
        prevTimeString = timeString;
        requestUpdate();
    }

    return interval;
}