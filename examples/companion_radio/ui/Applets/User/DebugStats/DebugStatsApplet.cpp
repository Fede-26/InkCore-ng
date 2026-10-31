#include "./DebugStatsApplet.h"

#include "MemGet.h"

InkCore::DebugStatsApplet::DebugStatsApplet() : OSThread("Debug Stats")
{
    // Run thread every minute to update displayed info
    OSThread::setIntervalFromNow(1000UL * 60); // Every minute
    OSThread::enabled = true;
}

void InkCore::DebugStatsApplet::onRender()
{
    uint32_t now = millis();

    // Handle millis overflow
    if (prevMillis > now)
        millisOverflows++;

    // Calculate uptime

    constexpr uint32_t MILLIS_PER_MIN = 1000UL * 60;
    constexpr uint32_t MILLIS_PER_HOUR = MILLIS_PER_MIN * 60;
    constexpr uint32_t MILLIS_PER_DAY = MILLIS_PER_HOUR * 24;

    uint32_t days = (now / MILLIS_PER_DAY);
    uint32_t hours = (now % MILLIS_PER_DAY) / MILLIS_PER_HOUR;
    uint32_t minutes = (now % MILLIS_PER_HOUR) / MILLIS_PER_MIN;

    for (uint32_t i = 1; i <= millisOverflows; i++) {
        days += UINT32_MAX / MILLIS_PER_DAY;
        hours += (UINT32_MAX % MILLIS_PER_DAY) / MILLIS_PER_HOUR;
        minutes += (UINT32_MAX % MILLIS_PER_HOUR) / MILLIS_PER_MIN;
        // We might be one second off per overflow..
    }

    // Draw the info
    // ==============

    drawHeader("Debug Stats");

    // Uptime

    const uint16_t lineHeight = getLineHeight();

    std::string uptime;
    uptime += "Uptime: ";
    int16_t cursor = getHeaderHeight();

    if (days > 0)
        uptime += to_string(days) + "d ";

    if (days > 0 || hours > 0)
        uptime += to_string(hours) + "h ";

    if (minutes != 0 || (days == 0 && hours == 0)) // Print zero minutes only at start-up. Not at 1h 0m etc
        uptime += to_string(minutes) + "m";

    printAt(0, cursor, uptime);
    cursor += lineHeight;

    // Heap memory

    std::string heap;
    heap += "Heap free: ";
    heap += to_string(memGet.getFreeHeap()) + " B";
    printAt(0, cursor, heap);
    cursor += lineHeight;

    // Stack high water

    uint32_t stackHighWater = uxTaskGetStackHighWaterMark(NULL);
    if (prevStackHighWater < stackHighWater)
        stackOverflow = true; // This sticks until reboot
    prevStackHighWater = stackHighWater;

    std::string stack;
    stack += "Stack free: ";
    if (stackOverflow)
        stack += "Overflow!";
    else
        stack += to_string(stackHighWater) + " B";
    printAt(0, cursor, stack);
    cursor += lineHeight;
}

// Timer
int32_t InkCore::DebugStatsApplet::runOnce()
{
    requestUpdate(); // Update display

    prevMillis = millis(); // Save timestamp so we can catch overflows
    return interval;
}