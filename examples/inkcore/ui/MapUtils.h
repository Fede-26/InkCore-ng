/*

    Tools for working with node positions

*/

namespace InkCore::MapUtils
{
double toRadians(double deg);
float latLongToMeter(double lat_a, double lng_a, double lat_b, double lng_b);
float bearing(double lat1, double lon1, double lat2, double lon2);
} // namespace InkCore::MapUtils