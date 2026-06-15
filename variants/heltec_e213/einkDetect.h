#pragma once

#include <Arduino.h>

enum class EInkDetectionResult : uint8_t {
    LCMEN213EFC1 = 0, // V1 (unmarked)
    E0213A367 = 1,    // V1.1
};

EInkDetectionResult detectEInk()
{
    // Test 1: Logic of BUSY pin

    // Determines controller IC manufacturer
    // Fitipower: busy when LOW
    // Solomon Systech: busy when HIGH

    // Force display BUSY by holding reset pin active
    pinMode(DISP_RST, OUTPUT);
    digitalWrite(DISP_RST, LOW);

    delay(10);

    // Read whether pin is HIGH or LOW while busy
    pinMode(DISP_BUSY, INPUT);
    bool busyLogic = digitalRead(DISP_BUSY);

    // Test complete. Release pin
    pinMode(DISP_RST, INPUT);

    if (busyLogic == LOW)
        return EInkDetectionResult::LCMEN213EFC1;
    else // busy HIGH
        return EInkDetectionResult::E0213A367;
}