#include "./MapUtils.h"

#include <cmath>

#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif

const float DEG_CONVERT = (180 / PI);

double InkCore::MapUtils::toRadians(double deg)
{
    return deg * PI / 180;
}

// Returns distance in meters along the globe surface
// Ported from Meshtastic
float InkCore::MapUtils::latLongToMeter(double lat_a, double lng_a, double lat_b, double lng_b)
{
    // Don't do math if the points are the same
    if (lat_a == lat_b && lng_a == lng_b)
        return 0.0;

    double a1 = lat_a / DEG_CONVERT;
    double a2 = lng_a / DEG_CONVERT;
    double b1 = lat_b / DEG_CONVERT;
    double b2 = lng_b / DEG_CONVERT;
    double cos_b1 = cos(b1);
    double cos_a1 = cos(a1);
    double t1 = cos_a1 * cos(a2) * cos_b1 * cos(b2);
    double t2 = cos_a1 * sin(a2) * cos_b1 * sin(b2);
    double t3 = sin(a1) * sin(b1);
    double tt = acos(t1 + t2 + t3);
    if (std::isnan(tt))
        tt = 0.0; // Must have been the same point?

    return (float)(6366000 * tt);
}

// Computes the bearing in degrees between two points on Earth.
// Ported from Meshtastic
float InkCore::MapUtils::bearing(double lat1, double lon1, double lat2, double lon2)
{
    double lat1Rad = toRadians(lat1);
    double lat2Rad = toRadians(lat2);
    double deltaLonRad = toRadians(lon2 - lon1);
    double y = sin(deltaLonRad) * cos(lat2Rad);
    double x = cos(lat1Rad) * sin(lat2Rad) - (sin(lat1Rad) * cos(lat2Rad) * cos(deltaLonRad));
    return atan2(y, x);
}