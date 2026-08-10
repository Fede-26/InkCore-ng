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

// Find best matching contact (possible path conflict)
// Returns true if found
// Result in set via the *contact parameter
bool InkCore::MapUtils::resolvePathHash(ContactInfo *contact, uint8_t *pathHash, uint8_t pathHashSize, double latNeighbor,
                                        double lngNeighbor)
{
    // If no neighbour given (to hint position),
    // use our own position
    if (!latNeighbor && !lngNeighbor) {
        latNeighbor = sensors.node_lat / 1E6;
        lngNeighbor = sensors.node_lon / 1E6;
    }
    // ===================================================

    ContactsIterator iter = the_mesh.startContactsIterator();
    ContactInfo candidate;
    ContactInfo bestMatch;
    bool foundMatch = false;
    while (iter.hasNext(&the_mesh, candidate)) {
        // Skip if not match
        if (!candidate.id.isHashMatch(pathHash, pathHashSize))
            continue;

        // First match
        if (!foundMatch) {
            foundMatch = true;
            bestMatch = candidate;
            continue;
        }

        // Subsequent matches

        // Compare by out paths, if known
        if (bestMatch.out_path_len != OUT_PATH_UNKNOWN && candidate.out_path_len != OUT_PATH_UNKNOWN) {
            if (candidate.out_path_len < bestMatch.out_path_len) {
                bestMatch = candidate;
                continue;
            }
        }

        // Compare by distances, if known
        if ((bestMatch.gps_lat != 0 || bestMatch.gps_lon != 0)    // best match has position
            && (candidate.gps_lat != 0 || candidate.gps_lon != 0) // candidate has position
            && (latNeighbor != 0.0 || lngNeighbor != 0.0))        // our node has position
        {
            double distanceToBestMatch =
                MapUtils::latLongToMeter(latNeighbor, lngNeighbor, bestMatch.gps_lat / 1E6, bestMatch.gps_lon / 1E6);
            double distanceToCandidate =
                MapUtils::latLongToMeter(latNeighbor, lngNeighbor, candidate.gps_lat / 1E6, candidate.gps_lon / 1E6);

            if (distanceToCandidate < distanceToBestMatch) {
                bestMatch = candidate;
                continue;
            }
        }

        // Fallbacks

        // Accept the node which does have an out path
        if (bestMatch.out_path_len == OUT_PATH_UNKNOWN && bestMatch.out_path_len != OUT_PATH_UNKNOWN) {
            bestMatch = candidate;
            continue;
        }

        // Accept the node which does have a position
        if (bestMatch.gps_lat == 0 && bestMatch.gps_lon == 0     // If current best match does not have positoin
            && candidate.gps_lat != 0 && candidate.gps_lon != 0) // and candidate does
        {
            bestMatch = candidate; // accept candidate
            continue;
        }
    }

    if (foundMatch) {
        *contact = bestMatch;
        return true;
    } else {
        return false;
    }
}