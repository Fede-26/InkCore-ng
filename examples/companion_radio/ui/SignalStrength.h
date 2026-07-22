/*

    An easy-to-understand interpretation of SNR

*/

#pragma once

#include <Arduino.h>

namespace InkCore
{

// An easy-to-understand interpretation of SNR
// Calculate with InkCore::getSignalStrength
enum SignalStrength : int8_t {
    SIGNAL_UNKNOWN = -1,
    SIGNAL_NONE,
    SIGNAL_BAD,
    SIGNAL_FAIR,
    SIGNAL_GOOD,
};

SignalStrength getSignalStrength(float snr); // Interpret SNR as an easy to understand value

} // namespace InkCore