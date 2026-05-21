#pragma once

#include <Arduino.h>

namespace InkCore
{
class AppletFont
{
  public:
    const uint8_t *u8g2Font = nullptr;
    int8_t yAdjust = 0; // How many pixels to shift downwards, in order to correctly align MIDDLE
    int8_t customLineHeight = 0;
    AppletFont(){};
    AppletFont(const uint8_t *u8g2Font) : u8g2Font(u8g2Font) {}
    AppletFont(const uint8_t *u8g2Font, int8_t yAdjust, int8_t customLineHeight)
        : u8g2Font(u8g2Font), yAdjust(yAdjust), customLineHeight(customLineHeight)
    {
    }
};
} // namespace InkCore
