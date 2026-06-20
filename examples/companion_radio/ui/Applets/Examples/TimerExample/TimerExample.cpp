#include "./TimerExample.h"

// Constructor
InkCore::TimerExampleApplet::TimerExampleApplet() : OSThread("TimerExample") /* Note: OSThread named here */
{
    OSThread::setIntervalFromNow(RUN_SAME);
    OSThread::enabled = true;
}

// When timer ticks
int32_t InkCore::TimerExampleApplet::runOnce()
{
    exampleCounter++;
    requestUpdate();
    return 10 * 1000UL; // Run again it ten seconds
}

// All drawing happens here
// Our basic example doesn't do anything useful. It just passively prints some text.
void InkCore::TimerExampleApplet::onRender()
{
    printAt(0, 0, STR_UPDATE ": " + to_string(exampleCounter));
    printAt(0, getLineHeight(), "millis: " + to_string(millis()));

    // If text might contain "special characters", is needs parsing first
    // This applies to data such as text-messages and and node names

    // std::string greeting = parse("Grüezi mitenand!");
    // printAt(0, 0, greeting);
}