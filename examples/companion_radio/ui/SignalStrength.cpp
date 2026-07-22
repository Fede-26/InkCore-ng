#include "SignalStrength.h"

#include "MyMesh.h"

// Evaluate SNR to qualify signal strength at one of four discrete levels
// Matches values used by Meshcore Open app
InkCore::SignalStrength InkCore::getSignalStrength(float snr)
{
    // Spreading factor
    uint8_t sf = the_mesh.getNodePrefs()->sf;

    switch (sf) {
    case 7:
        if (snr >= -2.0)
            return SignalStrength::SIGNAL_GOOD;
        if (snr >= -4.0)
            return SignalStrength::SIGNAL_FAIR;
        if (snr >= -6.0)
            return SignalStrength::SIGNAL_BAD;
        // else
        return SignalStrength::SIGNAL_NONE;

        // return [ 4.0, -2.0, -4.0, -6.0 ];
    case 8:
        if (snr >= -4.0)
            return SignalStrength::SIGNAL_GOOD;
        if (snr >= -6.0)
            return SignalStrength::SIGNAL_FAIR;
        if (snr >= -8.0)
            return SignalStrength::SIGNAL_BAD;
        // else
        return SignalStrength::SIGNAL_NONE;
    case 9:
        if (snr >= -6.0)
            return SignalStrength::SIGNAL_GOOD;
        if (snr >= -8.0)
            return SignalStrength::SIGNAL_FAIR;
        if (snr >= -10.0)
            return SignalStrength::SIGNAL_BAD;
        // else
        return SignalStrength::SIGNAL_NONE;
    case 10:
        if (snr >= -8.0)
            return SignalStrength::SIGNAL_GOOD;
        if (snr >= -10.0)
            return SignalStrength::SIGNAL_FAIR;
        if (snr >= -13.0)
            return SignalStrength::SIGNAL_BAD;
        // else
        return SignalStrength::SIGNAL_NONE;
    case 11:
        if (snr >= -10.0)
            return SignalStrength::SIGNAL_GOOD;
        if (snr >= -12.5)
            return SignalStrength::SIGNAL_FAIR;
        if (snr >= -15.0)
            return SignalStrength::SIGNAL_BAD;
        // else
        return SignalStrength::SIGNAL_NONE;
    case 12:
        if (snr >= -12.5)
            return SignalStrength::SIGNAL_GOOD;
        if (snr >= -15.0)
            return SignalStrength::SIGNAL_FAIR;
        if (snr >= -18.0)
            return SignalStrength::SIGNAL_BAD;
        // else
        return SignalStrength::SIGNAL_NONE;
    default:
        MESH_DEBUG_PRINTLN("WARN: spreading factor not handled by getSignalStrength");
        return SignalStrength::SIGNAL_UNKNOWN;
    };
}
