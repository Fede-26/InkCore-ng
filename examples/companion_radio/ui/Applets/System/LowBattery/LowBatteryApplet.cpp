#include "./LowBatteryApplet.h"

#ifdef AUTO_SHUTDOWN_MILLIVOLTS

#include "target.h"

InkCore::LowBatteryApplet::LowBatteryApplet() : OSThread("LowBatteryApplet")
{
    OSThread::setIntervalFromNow(60 * 1000UL); // Run thread every 60 seconds
    OSThread::enabled = true;
}

void InkCore::LowBatteryApplet::onRender()
{
    // Battery body

    const float aspectRatio = 0.5;
    const uint16_t batH = Y(0.5);
    const uint16_t batW = batH * aspectRatio;
    const int16_t batL = X(0.5) - (batW / 2);
    const int16_t batT = (height() - batH) / 2;
    const uint16_t batWall = 2; // Thickness

    fillRect(batL, batT, batW, batH, BLACK);
    fillRect(batL + batWall, batT + batWall, batW - (2 * batWall), batH - (2 * batWall), WHITE);

    // Battery level

    const uint16_t lvlW = batW * 0.75;
    const uint16_t lvlH = batH * 0.1;
    const uint16_t lvlPad = (batW - lvlW) / 2;
    const int16_t lvlL = X(0.5) - (lvlW / 2);
    const int16_t lvlT = batT + batH - lvlPad - lvlH;

    hatchRegion(lvlL, lvlT, lvlW, lvlH, 2, BLACK);

    // Bump on battery top

    const uint16_t bumpH = 4;
    const uint16_t bumpW = batW / 2;
    const int16_t bumpT = batT - bumpH;
    const int16_t bumpL = X(0.5) - (bumpW / 2);

    fillRect(bumpL, bumpT, bumpW, bumpH, BLACK);

    // Exclamation mark in center

    setFont(fontLarge);
    printAt(X(0.5), Y(0.5) - lvlPad, "!", CENTER, MIDDLE);
}

void InkCore::LowBatteryApplet::onForeground()
{
    SystemApplet::lockRendering = true;
    SystemApplet::lockRequests = true;
    SystemApplet::handleInput = true;
    // No need to ever unlock
    // If this applet is displayed, the device is shutting down due to low bat
}

int32_t InkCore::LowBatteryApplet::runOnce()
{
    // If voltage too low
    if (board.getBattMilliVolts() < AUTO_SHUTDOWN_MILLIVOLTS) {
        bringToForeground();
        UI::getInstance()->shutdown();
    }

    return OSThread::interval;
}

#endif