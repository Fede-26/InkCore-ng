/*

    Tools for working with node positions

*/

#include "MyMesh.h"

namespace InkCore::MapUtils
{
double toRadians(double deg);
float latLongToMeter(double lat_a, double lng_a, double lat_b, double lng_b);
float bearing(double lat1, double lon1, double lat2, double lon2);
bool resolvePathHash(ContactInfo *contact, uint8_t *pathHash, uint8_t pathHashSize, double latNeighbour = 0.0,
                     double lngNeighbour = 0.0);
} // namespace InkCore::MapUtils