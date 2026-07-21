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

// Called when device is shutting down
// Ensures the frontlight is off
void InkCore::Frontlight::onShutdown()
{
    if (pin != -1) {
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
    write(pin, logicActive); // On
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
    on = true;
    latched = true;
}

// Turn the frontlight off
// Suitable for ending both peek and latch
void InkCore::Frontlight::off()
{
    assert(pin != static_cast<uint8_t>(-1));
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
#ifdef EXP_PIN_BACKLIGHT
    expander.digitalWrite(pin, val);
#else
    digitalWrite(pin, val);
#endif
}