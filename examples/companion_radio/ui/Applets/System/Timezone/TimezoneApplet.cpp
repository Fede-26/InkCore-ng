#include "./TimezoneApplet.h"

void InkCore::TimeZoneApplet::onRender()
{
    // Select font to fit screen
    uint16_t wStr; // Approx width of time string
    setFont(fontLarge);
    wStr = getUTF8Width(STR_UTC "  + 00 : 00");
    if (wStr > X(0.8))
        setFont(fontMedium);
    wStr = getUTF8Width(STR_UTC "  + 00 : 00");

    // Calculate placement of each element
    const uint16_t wSp = getUTF8Width(" ");
    const uint16_t wUTC = getUTF8Width(STR_UTC);
    const uint16_t wDigits = getUTF8Width("00");
    const uint16_t wSign = getUTF8Width("+");
    const uint16_t wColon = getUTF8Width(":");

    const int16_t xUTC = X(0.5) - (wStr / 2) + (wUTC / 2);
    const int16_t xSign = xUTC + (wUTC / 2) + wSp + wSp + (wSign / 2); // Two spaces
    const int16_t xHours = xSign + (wSign / 2) + wSp + (wDigits / 2);
    const int16_t xColon = xHours + (wDigits / 2) + wSp + (wColon / 2);
    const int16_t xMinutes = xColon + (wColon / 2) + wSp + (wDigits / 2);

    const int16_t yTitle = Y(0.5) - getLineHeight();
    const int16_t yTime = Y(0.5) + getLineHeight();

    // Get current timezone from settings, and format with leading zeros
    char hours[3];
    char minutes[3];
    sprintf(hours, "%02i", settings->timezone.hours);
    sprintf(minutes, "%02i", settings->timezone.minutes);

    // Draw the current time zone
    printAt(xUTC, yTime, STR_UTC, CENTER, MIDDLE);
    printAt(xSign, yTime, settings->timezone.ahead ? "+" : "-", CENTER, MIDDLE);
    printAt(xHours, yTime, hours, CENTER, MIDDLE);
    printAt(xColon, yTime, ":", CENTER, MIDDLE);
    printAt(xMinutes, yTime, minutes, CENTER, MIDDLE);

    // Draw a box around whichever section of the time zone is current being edited
    const uint16_t xPad = max(getLineHeight() / 6, 1);
    switch (currentBox) {
    case Boxes::SIGN:
        drawRect(xSign - (wSign / 2) - xPad,    // Left
                 yTime - (getLineHeight() / 2), // Top
                 wSign + (2 * xPad),            // Width
                 getLineHeight(),               // Height
                 BLACK                          // Color
        );
        break;
    case Boxes::HOURS:
        drawRect(xHours - (wDigits / 2) - xPad, // Left
                 yTime - (getLineHeight() / 2), // Top
                 wDigits + (2 * xPad),          // Width
                 getLineHeight(),               // Height
                 BLACK                          // Color
        );
        break;
    case Boxes::MINUTES:
        drawRect(xMinutes - (wDigits / 2) - xPad, // Left
                 yTime - (getLineHeight() / 2),   // Top
                 wDigits + (2 * xPad),            // Width
                 getLineHeight(),                 // Height
                 BLACK                            // Color
        );
        break;
    }

    // Draw the title
    setFont(fontMedium);
    printAt(X(0.5), yTitle, STR_SETTIMEZONE, CENTER, MIDDLE);
}

void InkCore::TimeZoneApplet::onForeground()
{
    SystemApplet::lockRendering = true;
    SystemApplet::lockRequests = true;
    SystemApplet::handleInput = true;

    // Reset the cursor
    currentBox = Boxes::SIGN;
}

void InkCore::TimeZoneApplet::onBackground()
{
    SystemApplet::lockRendering = false;
    SystemApplet::lockRequests = false;
    SystemApplet::handleInput = false;

    // Need to force an update, as a polite request wouldn't be honored, seeing how we are now in the background
    // Usually, onBackground is followed by another applet's onForeground (which requests update), but not in this case
    ui->forceUpdate(EInk::UpdateTypes::FULL);
}

void InkCore::TimeZoneApplet::onButtonShortPress()
{

    switch (currentBox) {
    case Boxes::SIGN:
        settings->timezone.ahead = !settings->timezone.ahead;
        break;
    case Boxes::HOURS:
        settings->timezone.hours = (settings->timezone.hours + 1) % 15;
        break;
    case Boxes::MINUTES:
        settings->timezone.minutes = (settings->timezone.minutes + 15) % 60;
        break;
    }
    requestUpdate(Drivers::EInk::FAST);
}

void InkCore::TimeZoneApplet::onButtonLongPress()
{
    // Move the cursor to the next portion of the time zone
    switch (currentBox) {
    case Boxes::SIGN:
        currentBox = Boxes::HOURS;
        break;
    case Boxes::HOURS:
        currentBox = Boxes::MINUTES;
        break;
    case Boxes::MINUTES:
        ui->persistence->save(); // Update settings in flash
        sendToBackground();      // Exit (and force a full refresh)
        break;
    }
    requestUpdate(Drivers::EInk::FAST);
}

void InkCore::TimeZoneApplet::onJoystickDown()
{
    switch (currentBox) {
    case Boxes::SIGN:
        settings->timezone.ahead = !settings->timezone.ahead;
        break;
    case Boxes::HOURS:
        settings->timezone.hours = (settings->timezone.hours + 15 - 1) % 15; // Increase by mod val first to avoid negatives
        break;
    case Boxes::MINUTES:
        settings->timezone.minutes = (settings->timezone.minutes + 60 - 15) % 60; // Increase by mod val first to avoid negatives
        break;
    }
    requestUpdate(Drivers::EInk::FAST);
}

void InkCore::TimeZoneApplet::onJoystickUp()
{
    switch (currentBox) {
    case Boxes::SIGN:
        settings->timezone.ahead = !settings->timezone.ahead;
        break;
    case Boxes::HOURS:
        settings->timezone.hours = (settings->timezone.hours + 1) % 15;
        break;
    case Boxes::MINUTES:
        settings->timezone.minutes = (settings->timezone.minutes + 15) % 60;
        break;
    }
    requestUpdate(Drivers::EInk::FAST);
}

void InkCore::TimeZoneApplet::onJoystickLeft()
{
    // Move the cursor to the previous portion of the time zone, or wrap around
    switch (currentBox) {
    case Boxes::SIGN:
        currentBox = Boxes::MINUTES;
        break;
    case Boxes::HOURS:
        currentBox = Boxes::SIGN;
        break;
    case Boxes::MINUTES:
        currentBox = Boxes::HOURS;
        break;
    }
    requestUpdate(Drivers::EInk::FAST);
}

void InkCore::TimeZoneApplet::onJoystickRight()
{
    // Move the cursor to the next portion of the time zone, or wrap around
    switch (currentBox) {
    case Boxes::SIGN:
        currentBox = Boxes::HOURS;
        break;
    case Boxes::HOURS:
        currentBox = Boxes::MINUTES;
        break;
    case Boxes::MINUTES:
        currentBox = Boxes::SIGN;
        break;
    }
    requestUpdate(Drivers::EInk::FAST);
}

void InkCore::TimeZoneApplet::onJoystickCenter()
{
    ui->persistence->save(); // Update settings in flash
    sendToBackground();      // Exit (and force a full refresh)
}

// From a connected keyboard
// Used only for navigation
void InkCore::TimeZoneApplet::onKey(Inputs::SpecialKey k)
{
    using namespace Inputs;
    switch (k) {
    case SpecialKey::LEFT:
    case SpecialKey::ESCAPE:
    case SpecialKey::BACKSPACE:
        onJoystickLeft();
        break;
    case SpecialKey::RIGHT:
        onJoystickRight();
        break;
    case SpecialKey::UP:
        onJoystickUp();
        break;
    case SpecialKey::DOWN:
        onJoystickDown();
        break;
    case SpecialKey::ENTER:
        onJoystickCenter();
        break;
    }
}

void InkCore::TimeZoneApplet::onShutdown()
{
    sendToBackground();
}

void InkCore::TimeZoneApplet::onReboot()
{
    sendToBackground();
}