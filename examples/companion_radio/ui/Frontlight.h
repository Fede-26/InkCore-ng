/*

    Singleton class
    On-demand control of a display's light, connected to a GPIO
    Initial use case is control of T-Echo's frontlight, via the capacitive touch button

*/

#pragma once

#include <Arduino.h>

namespace InkCore
{

class Frontlight
{
  public:
    static Frontlight *getInstance(); // Create or get the singleton instance
    void setPin(uint8_t pin, bool activeWhen = HIGH);
    void setBrightness(float brightness); // Partially on, using PWM

    void onShutdown(); // On device shutdown

    void peek();  // Frontlight on temporarily, e.g. while button held
    void latch(); // Frontlight on permanently, e.g. toggled via menu
    void off();   // Frontlight off. Suitable for both peek and latch

    bool isOn(); // Either peek or latch
    bool isLatched();

  private:
    Frontlight() {} // Constructor made private: force use of getInstance

    void write(uint8_t pin, bool val);
    void write(uint8_t pin, float brightness);
#ifdef NRF52_PLATFORM
    void analogWriteReleasePin(uint8_t pin); // Workaround for NRF52 bug
#endif

    uint8_t pin = 0xFF;
    bool logicActive = HIGH; // Is light active HIGH or active LOW

    bool on = false;        // Is light on (either peek or latched)
    bool latched = false;   // Is light latched on
    float brightness = 1.0; // How bright should the light be
    bool pwm = false;       // Is the light currently using PWM for reduced brightness
};

} // namespace InkCore