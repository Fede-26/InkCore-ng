#include "./BatteryPercentApplet.h"

#include "target.h"

#include "MemGet.h"

InkCore::BatteryPercentApplet::BatteryPercentApplet() : OSThread("Battery Percentage")
{
    OSThread::setIntervalFromNow(RUN_SAME);
    OSThread::enabled = true;
}

void InkCore::BatteryPercentApplet::onRender()
{
    uint8_t socRounded = round(soc);

    // Select appropriate font
    setFont(fontHuge);
    std::string strSoc = to_string(socRounded) + "%";
    if (getTextWidth(strSoc) > width() * 0.75)
        setFont(fontLarge);

    const uint16_t th = 2; // Thickness
    const uint16_t nubSize = width() / 20;

    // Dimensions of main battery rectangle
    const uint16_t batPad = getLineHeight() * 0.3;
    const int16_t batW = getTextWidth("100%") + (2 * batPad);
    const int16_t batH = getLineHeight() + (2 * batPad);
    const int16_t batL = X(0.5) - (nubSize / 2) - (batW / 2);
    const int16_t batR = batL + batW;
    const int16_t batT = Y(0.5) - (batH / 2);
    const int16_t batB = batT + batH;

    // Dimensions of battery nub
    const uint16_t nubH = batH / 2;
    const uint16_t nubW = nubSize;
    const uint16_t nubL = batR;
    const uint16_t nubT = Y(0.5) - (nubH / 2);

    // Dimensions of hatched level
    const uint16_t hatchPad = 5;
    const int16_t hatchL = batL + th + hatchPad;
    const int16_t hatchT = batT + th + hatchPad;
    const uint16_t hatchH = batH - (2 * th) - (2 * hatchPad);
    uint16_t hatchW = batW - (2 * th) - (2 * hatchPad);

    fillRect(batL, batT, batW, batH, BLACK);                                 // Outer dimensions of battery rectangle
    fillRect(batL + th, batT + th, batW - (2 * th), batH - (2 * th), WHITE); // Inner dimensions of battery rectangle

    fillRect(nubL, nubT, nubW, nubH, BLACK);
    fillRect(nubL, nubT + th, nubW - th, nubH - (2 * th), WHITE); // Erase inside of nub

    hatchW = (hatchW * socRounded) / 100; // Apply percentage
    hatchRegion(hatchL, hatchT, hatchW, hatchH, 3, BLACK);

    printAt(X(0.5) - (nubSize / 2), Y(0.5), to_string(socRounded) + "%", CENTER, MIDDLE);
}

// Timer
int32_t InkCore::BatteryPercentApplet::runOnce()
{
    uint8_t newSoc = board.getBattPercent();
    uint8_t oldSoc = this->soc;

    // Smooth the readings and store
    if (this->soc == 0) {
        this->soc = newSoc; // Initial reading
    } else {
        this->soc = round(this->soc * 0.7 + newSoc * 0.3); // A lazy weighted average implementation
    }

    // If rounded value has changed, trigger a display update
    if (round(newSoc) != this->soc)
        requestUpdate();

    return 1000UL * 60; // Every minute
}