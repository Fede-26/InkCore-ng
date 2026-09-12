/*

    Utility functions for formatting coordinates into various formats.

*/

#pragma once

#include <cstdint>
#include <string>

namespace InkCore
{
    namespace GeoFormat
    {
        // Open Location Code (OLC) aka "Plus Codes" (https://en.wikipedia.org/wiki/Open_Location_Code)
        // codeLength is the number of characters in the code excluding the '+' separator
        // 10 characters is roughly 14m x 14m
        std::string toOLC(double lat, double lon, uint8_t codeLength = 10);

        // Maidenhead locator (https://en.wikipedia.org/wiki/Maidenhead_Locator_System)
        // pairs is the number of pairs of characters in the locator
        std::string toMaidenhead(double lat, double lon, uint8_t pairs = 3);
    } // namespace GeoFormat
} // namespace InkCore