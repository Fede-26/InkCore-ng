#include "./GeoFormat.h"

#include <cmath>

namespace
{

    // Open Location Code (OLC) aka "Plus Codes" (https://en.wikipedia.org/wiki/Open_Location_Code)

    constexpr char OLC_ALPHABET[] = "23456789CFGHJMPQRVWX";
    constexpr uint8_t ENCODING_BASE = 20;
    constexpr uint8_t PAIR_CODE_LENGTH = 10;
    constexpr uint8_t GRID_CODE_LENGTH = 5;
    constexpr uint8_t GRID_ROWS = 5;
    constexpr uint8_t GRID_COLUMNS = 4;
    constexpr char SEPARATOR = '+';
    constexpr uint8_t SEPARATOR_POSITION = 8;

    // Converts the position to integer, to keep the decimal part intact
    constexpr int64_t LAT_MULTIPLIER = 8000LL * 5 * 5 * 5 * 5 * 5; // 25,000,000
    constexpr int64_t LON_MULTIPLIER = 8000LL * 4 * 4 * 4 * 4 * 4; // 8,192,000
    constexpr int64_t LAT_MAX_INT = 2LL * 90 * LAT_MULTIPLIER;
    constexpr int64_t LON_MAX_INT = 2LL * 180 * LON_MULTIPLIER;


    // Maidenhead locator (https://en.wikipedia.org/wiki/Maidenhead_Locator_System)
    constexpr double MAIDENHEAD_LON_SIZE[4] = {20.0, 2.0, 2.0 / 24.0, 2.0 / 240.0};
    constexpr double MAIDENHEAD_LAT_SIZE[4] = {10.0, 1.0, 1.0 / 24.0, 1.0 / 240.0};
    constexpr char MAIDENHEAD_BASE[4] = {'A', '0', 'a', '0'};

    // Normalize both lat and lon. Lon can wrap around, but lat must be clipped
    void normalize(double &lat, double &lon)
    {
        while (lon < -180.0)
            lon += 360.0;
        while (lon >= 180.0)
            lon -= 360.0;

        if (lat < -90.0)
            lat = -90.0;
        else if (lat > 90.0)
            lat = 90.0;
    }

} // namespace

std::string InkCore::GeoFormat::toOLC(double lat, double lon, uint8_t codeLength)
{
    if (codeLength < PAIR_CODE_LENGTH)
    {
        codeLength = PAIR_CODE_LENGTH;
    }
    else if (codeLength > PAIR_CODE_LENGTH + GRID_CODE_LENGTH)
    {
        codeLength = PAIR_CODE_LENGTH + GRID_CODE_LENGTH;
    }

    normalize(lat, lon);

    int64_t latVal = (int64_t)floor(lat * LAT_MULTIPLIER) + (90LL * LAT_MULTIPLIER);
    int64_t lonVal = (int64_t)floor(lon * LON_MULTIPLIER) + (180LL * LON_MULTIPLIER);

    // If the position is exactly at the edge (like a dateline or pole), use the last cell
    if (latVal >= LAT_MAX_INT)
        latVal = LAT_MAX_INT - 1;
    if (lonVal >= LON_MAX_INT)
        lonVal = LON_MAX_INT - 1;
    if (latVal < 0)
        latVal = 0;
    if (lonVal < 0)
        lonVal = 0;

    char digits[PAIR_CODE_LENGTH + GRID_CODE_LENGTH];

    // Grid section
    for (int8_t i = GRID_CODE_LENGTH - 1; i >= 0; --i) {
        const uint8_t row = (uint8_t)(latVal % GRID_ROWS);
        const uint8_t column = (uint8_t)(lonVal % GRID_COLUMNS);
        digits[PAIR_CODE_LENGTH + i] = OLC_ALPHABET[(row * GRID_COLUMNS) + column];
        latVal /= GRID_ROWS;
        lonVal /= GRID_COLUMNS;
    }

    // Pair section
    for (int8_t i = (PAIR_CODE_LENGTH / 2) - 1; i >= 0; --i) {
        digits[(i * 2)] = OLC_ALPHABET[latVal % ENCODING_BASE];
        digits[(i * 2) + 1] = OLC_ALPHABET[lonVal % ENCODING_BASE];
        latVal /= ENCODING_BASE;
        lonVal /= ENCODING_BASE;
    }

    std::string code(digits, SEPARATOR_POSITION);
    code += SEPARATOR;
    code.append(digits + SEPARATOR_POSITION, codeLength - SEPARATOR_POSITION);
    return code;
}

std::string InkCore::GeoFormat::toMaidenhead(double lat, double lon, uint8_t pairs)
{
    if (pairs < 1)
        pairs = 1;
    if (pairs > 4)
        pairs = 4;

    normalize(lat, lon);

    // Shift into positive ranges
    double x = lon + 180.0;
    double y = lat + 90.0;

    // Pull back at the north pole
    if (y >= 180.0)
        y = 179.999999;

    std::string locator;
    locator.reserve(pairs * 2);

    for (uint8_t i = 0; i < pairs; ++i) {
        const uint8_t xIndex = (uint8_t)(x / MAIDENHEAD_LON_SIZE[i]);
        const uint8_t yIndex = (uint8_t)(y / MAIDENHEAD_LAT_SIZE[i]);

        locator += (char)(MAIDENHEAD_BASE[i] + xIndex);
        locator += (char)(MAIDENHEAD_BASE[i] + yIndex);

        x -= xIndex * MAIDENHEAD_LON_SIZE[i];
        y -= yIndex * MAIDENHEAD_LAT_SIZE[i];
    }

    return locator;
}