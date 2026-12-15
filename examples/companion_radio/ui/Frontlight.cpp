#include "./Frontlight.h"

#include "Mesh.h"
#include "target.h"

#include "assert.h"

// Get access to (or create) the singleton instance of this class
InkCore::Frontlight *InkCore::Frontlight::getInstance()
{
    // Instantiate the class the first time this method is called
    static Frontlight *const singletonInstance = new Frontlight;

    return singletonInstance;
}

// Which pin controls the frontlight?
// Is the light active HIGH (default) or active LOW?
void InkCore::Frontlight::setPin(uint8_t pin, bool activeWhen)
{
    this->pin = pin;
    this->logicActive = activeWhen;

#ifdef EXP_PIN_BACKLIGHT
    expander.pinMode(pin, OUTPUT);
#else
    pinMode(pin, OUTPUT);
#endif

    off(); // Explicit off seem required by T-Echo?
}

// Change intensity of the frontlight
void InkCore::Frontlight::setBrightness(float brightness)
{
    this->brightness = brightness;
}

// Called when device is shutting down
// Ensures the frontlight is off
void InkCore::Frontlight::onShutdown()
{
    if (pin != 0xFF) {
        off();
#ifdef EXP_PIN_BACKLIGHT
        expander.pinMode(pin, INPUT);
#else
        pinMode(pin, INPUT); // High impedance - unnecessary?
#endif
    }
}

// Turn the frontlight on *temporarily*
// This should be used for momentary illumination, such as while a button is held
void InkCore::Frontlight::peek()
{
    assert(pin != -1);
    if (brightness == 1.0)
        write(pin, logicActive); // On
    else
        write(pin, brightness); // On, partially
    on = true;
    latched = false;
}

// Turn the frontlight on, and keep it on
// This should be used when the frontlight should remain active, even after user input ends
// e.g. when enabled via the menu
// The effect on the frontlight is the same; peek and latch are separated to simplify short vs long press button handling
void InkCore::Frontlight::latch()
{
    assert(pin != static_cast<uint8_t>(-1));

    // Fully on
    if (brightness == 1.0) {
        // Blink if moving from peek to latch
        // Indicates to user that the transition has taken place
        if (on && !latched) {
            write(pin, !logicActive); // Off
            delay(25);
            write(pin, logicActive); // On
            delay(25);
            write(pin, !logicActive); // Off
            delay(25);
        }
        write(pin, logicActive); // On
    }

    // Partially on, using PWM
    else {
        // Blink if moving from peek to latch
        // Indicates to user that the transition has taken place
        if (on && !latched) {
            write(pin, !logicActive); // Off
            delay(25);
            write(pin, brightness); // On
            delay(25);
            write(pin, !logicActive); // Off
            delay(25);
        }
        write(pin, brightness); // On
    }

    on = true;
    latched = true;
}

// Turn the frontlight off
// Suitable for ending both peek and latch
void InkCore::Frontlight::off()
{
    assert(pin != 0xFF);
    write(pin, !logicActive); // Off
    on = false;
    latched = false;
}

bool InkCore::Frontlight::isOn()
{
    return on;
}

bool InkCore::Frontlight::isLatched()
{
    return latched;
}

// A wrapper for digitalWrite, which allows us to support port exanders
void InkCore::Frontlight::write(uint8_t pin, bool val)
{

#ifdef NRF52_PLATFORM
    // Allow digitalWrite after an earlier analogWrite
    if (pwm)
        analogWriteReleasePin(pin);
#endif

#ifdef EXP_PIN_BACKLIGHT
    expander.digitalWrite(pin, val);
#else
    digitalWrite(pin, val);
#endif
}

// Partial brightness, using PWM
void InkCore::Frontlight::write(uint8_t pin, float brightness)
{
#ifdef EXP_PIN_BACKLIGHT
    assert(false); // Unsure whether we can analogWrite with port expander
#endif

    uint8_t val = round(255.0 * brightness * brightness * brightness); // Emperical brightness seems to be non-linear?
    analogWrite(pin, roundf(val));

    // Mark that we are now using pwm, and will need to release the pin before calling digitalWrite again
    pwm = true;
}

#ifdef NRF52_PLATFORM
// Workaround for a long-standing NRF52 bug where pin is unable to digitalWrite after analogWrite
// https://github.com/adafruit/Adafruit_nRF52_Arduino/issues/447
void InkCore::Frontlight::analogWriteReleasePin(uint8_t pin)
{
    constexpr uint32_t ANALOG_TOKEN = 0x676f6c41; // From wiring_analog.cpp

    for (int i = 0; i < HWPWM_MODULE_NUM; i++) {
        if (HwPWMx[i]->isOwner(ANALOG_TOKEN) && HwPWMx[i]->removePin(pin)) {
            if (HwPWMx[i]->usedChannelCount() == 0) {
                HwPWMx[i]->stop();
                HwPWMx[i]->releaseOwnership(ANALOG_TOKEN);
            }
            return;
        }
    }
}
#endif