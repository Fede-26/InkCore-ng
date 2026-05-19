#include <Arduino.h>

namespace InkCore
{
class AppletFont
{
  public:
    const uint8_t *u8g2Font = nullptr;
    int8_t paddingTop = 0;
    int8_t paddingBottom = 0;
    AppletFont(){};
    AppletFont(const uint8_t *u8g2Font) : u8g2Font(u8g2Font) {}
    AppletFont(const uint8_t *u8g2Font, int8_t paddingTop, int8_t paddingBottom)
        : u8g2Font(u8g2Font), paddingTop(paddingTop), paddingBottom(paddingBottom)
    {
    }
};
} // namespace InkCore
