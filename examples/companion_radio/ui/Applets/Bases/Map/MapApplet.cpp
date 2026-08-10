#include "./MapApplet.h"

#include "MapUtils.h"
#include "MyMesh.h"

#include <assert.h>

// Call at beginning of onRender
// Calculates map size and scale
void InkCore::MapApplet::prepare()
{
    // Find center of map
    // - latitude and longitude
    // - will be placed at X(0.5), getMapVCenter()
    getMapCenter(&latCenter, &lngCenter);

    // Find each node's offset from center of map
    calculateMarkers();

    // Set the region shown on the map
    // - default: fit all nodes, plus padding
    // - maybe overriden by derived applet
    // - getMapSize *sets* passed parameters (C-style)
    getMapSize(&widthMeters, &heightMeters);

    // Set the metersToPx conversion value
    calculateMapScale();
}

// Find the center point, in the middle of all node positions
// Calculated values are written to the *lat and *long pointer args
// - Finds the "mean lat long"
// - Calculates furthest nodes from "mean lat long"
// - Place map center directly between these furthest nodes

void InkCore::MapApplet::getMapCenter(float *lat, float *lng)
{
    // Find mean lat long coords
    // ============================
    // - assigning X, Y and Z values to position on Earth's surface in 3D space, relative to center of planet
    // - averages the x, y and z coords
    // - uses tan to find angles for lat / long degrees
    //   - longitude: triangle formed by x and y (on plane of the equator)
    //   - latitude: triangle formed by z (north south),
    //     and the line along plane of equator which stretches from earth's axis to where point xyz intersects planet's surface

    // Working totals, averaged after nodeDB processed
    uint32_t positionCount = 0;
    float xAvg = 0;
    float yAvg = 0;
    float zAvg = 0;

    // For each contact
    ContactsIterator iter = the_mesh.startContactsIterator();
    ContactInfo node;
    while (iter.hasNext(&the_mesh, node)) {
        // Skip if no position
        if (!node.gps_lat && !node.gps_lon)
            continue;

        // Skip if derived applet doesn't want to show this node on the map
        if (!shouldDrawNode(node))
            continue;

        // Latitude and Longitude of node, in radians
        float latRad = (node.gps_lat / 1E6) * DEG_TO_RAD;
        float lngRad = (node.gps_lon / 1E6) * DEG_TO_RAD;

        // Convert to cartesian points, with center of earth at 0, 0, 0
        // Exact distance from center is irrelevant, as we're only interested in the vector
        float x = cos(latRad) * cos(lngRad);
        float y = cos(latRad) * sin(lngRad);
        float z = sin(latRad);

        // To find mean values shortly
        xAvg += x;
        yAvg += y;
        zAvg += z;
        positionCount++;
    }

    // All NodeDB processed, find mean values
    xAvg /= positionCount;
    yAvg /= positionCount;
    zAvg /= positionCount;

    // Longitude from cartesian coords
    // (Angle from 3D coords describing a point of globe's surface)
    /*
                      UK
                   /-------\
    (Top View)   /-         -\
               /-      (You)  -\
             /-           .     -\
           /-             . X     -\
     Asia -             ...         - USA
           \-           Y         -/
             \-                 -/
               \-             -/
                 \-         -/
                   \- -----/
                   Pacific

    */

    *lng = atan2(yAvg, xAvg) * RAD_TO_DEG;

    // Latitude from cartesian coords
    // (Angle from 3D coords describing a point on the globe's surface)
    // As latitude increases, distance from the Earth's north-south axis out to our surface point decreases.
    // Means we need to first find the hypotenuse which becomes base of our triangle in the second step
    /*
                       UK                                         North
                    /-------\                 (Front View)      /-------\
     (Top View)   /-         -\                               /-         -\
                /-       (You) -\                           /-(You)        -\
              /-         /.      -\                       /-   .             -\
            /-    √X²+Y²/ . X      -\                   /-   Z .               -\
    Asia   -           /...          - USA             -       .....             -
            \-           Y         -/                   \-     √X²+Y²          -/
              \-                 -/                       \-                 -/
                \-             -/                           \-             -/
                  \-         -/                               \-         -/
                    \- -----/                                   \- -----/
                     Pacific                                      South
    */

    float hypotenuse = sqrt((xAvg * xAvg) + (yAvg * yAvg)); // Distance from globe's north-south axis to surface intersect
    *lat = atan2(zAvg, hypotenuse) * RAD_TO_DEG;

    // ----------------------------------------------
    // This has given us the "mean position"
    // This will be a position *somewhere* near the center of our nodes.
    // What we actually want is to place our center so that our outermost nodes end up on the border of our map.
    // The only real use of our "mean position" is to give us a reference frame:
    // which direction is east, and which is west.
    //------------------------------------------------

    // Find furthest nodes from "mean lat long"
    // ========================================

    float northernmost = latCenter;
    float southernmost = latCenter;
    float easternmost = lngCenter;
    float westernmost = lngCenter;

    iter = the_mesh.startContactsIterator();
    while (iter.hasNext(&the_mesh, node)) {

        // Skip if no position
        if (!node.gps_lat && !node.gps_lon)
            continue;

        // Skip if derived applet doesn't want to show this node on the map
        if (!shouldDrawNode(node))
            continue;

        // Check for a new top or bottom latitude
        float testLat = node.gps_lat / 1E6;
        northernmost = max(northernmost, testLat);
        southernmost = min(southernmost, testLat);

        // Longitude is trickier
        float testLng = node.gps_lon / 1E6;
        float degEastward = fmod(((testLng - lngCenter) + 360), 360);      // Degrees traveled east from lngCenter to reach node
        float degWestward = abs(fmod(((testLng - lngCenter) - 360), 360)); // Degrees traveled west from lngCenter to reach node
        if (degEastward < degWestward)
            easternmost = max(easternmost, lngCenter + degEastward);
        else
            westernmost = min(westernmost, lngCenter - degWestward);
    }

    // Todo: check for issues with map spans >180 deg. MQTT only..
    latCenter = (northernmost + southernmost) / 2;
    lngCenter = (westernmost + easternmost) / 2;

    // In case our new center is west of -180, or east of +180, for some reason
    lngCenter = fmod(lngCenter, 180);
}

// Size of map in meters
// Grown to fit the nodes furthest from map center
// Overridable if derived applet wants a custom map size (fixed size?)
void InkCore::MapApplet::getMapSize(uint32_t *widthMeters, uint32_t *heightMeters)
{
    // Reset the value
    *widthMeters = 0;
    *heightMeters = 0;

    // Find the greatest distance horizontally and vertically from map center
    for (Marker m : markers) {
        *widthMeters = max(*widthMeters, (uint32_t)abs(m.eastMeters) * 2);
        *heightMeters = max(*heightMeters, (uint32_t)abs(m.northMeters) * 2);
    }

    // Add padding
    *widthMeters *= 1.1;
    *heightMeters *= 1.1;
}

// Convert and store info we need for drawing a marker
// Lat / long to "meters relative to map center", for position on screen
// Info about hopsAway, for marker size
InkCore::MapApplet::Marker InkCore::MapApplet::calculateMarker(float lat, float lng)
{
    assert(lat != 0 || lng != 0); // Not null island. Applets should check this before calling.

    // Bearing and distance from map center to node
    float distanceFromCenter = MapUtils::latLongToMeter(latCenter, lngCenter, lat, lng);
    float bearingFromCenter = MapUtils::bearing(latCenter, lngCenter, lat, lng); // in radians

    // Split into meters north and meters east components (signed)
    // - signedness of cos / sin automatically sets negative if south or west
    float northMeters = cos(bearingFromCenter) * distanceFromCenter;
    float eastMeters = sin(bearingFromCenter) * distanceFromCenter;

    // Store this as a new marker
    Marker m;
    m.eastMeters = eastMeters;
    m.northMeters = northMeters;
    return m;
}

// Check if we actually have enough nodes which would be shown on the map
// Need at least two, to draw a sensible map
bool InkCore::MapApplet::enoughMarkers()
{
    uint8_t count = 0;
    ContactsIterator iter = the_mesh.startContactsIterator();
    ContactInfo node;
    while (iter.hasNext(&the_mesh, node)) {
        // Count node if has position
        if (node.gps_lat && node.gps_lon)
            count++;

        // We need to find two
        if (count == 2)
            return true; // Two nodes is enough for a sensible map
    }

    return false; // No nodes would be drawn (or just the one, uselessly at 0,0)
}

// Get x and y coords for a specific latitude and longitude
// Used by derived applets to place specific markers
InkCore::MapApplet::Point InkCore::MapApplet::getMarkerPoint(float lat, float lng)
{
    assert(metersToPx); // Ensure scale in set

    Marker m = calculateMarker(lat, lng);

    Point p;
    p.x = X(0.5) + (m.eastMeters * metersToPx);
    p.y = getMapVCenter() - (m.northMeters * metersToPx);

    return p;
}

void InkCore::MapApplet::plotMarkers()
{
    if (!enoughMarkers()) {
        printAt(X(0.5), Y(0.5), STR_NOPATH_1, CENTER, BOTTOM);
        printAt(X(0.5), Y(0.5), STR_NOPATH_2, CENTER, TOP);
        return;
    }

    // Draw all markers
    for (Marker m : markers) {
        int16_t x = X(0.5) + (m.eastMeters * metersToPx);
        int16_t y = getMapVCenter() - (m.northMeters * metersToPx);

        drawCross(x, y, 2);
        // drawPixel(x, y, BLACK);
    }
}

// Offsetting for header
uint16_t InkCore::MapApplet::getMapHeight()
{
    return height() - getHeaderHeight();
}

// Center of the applet's available area below the header
int16_t InkCore::MapApplet::getMapVCenter()
{
    return getHeaderHeight() + (getMapHeight() / 2);
}

// Calculate how far north and east of map center each node is
// Derived applets can control which nodes to calculate (and later, draw) by overriding MapApplet::shouldDrawNode
void InkCore::MapApplet::calculateMarkers()
{
    // Clear old markers
    markers.clear();

    // For each node in db
    ContactsIterator iter = the_mesh.startContactsIterator();
    ContactInfo node;
    while (iter.hasNext(&the_mesh, node)) {
        // Skip if no position
        if (!node.gps_lat && !node.gps_lon)
            continue;

        // Skip if derived applet doesn't want to show this node on the map
        if (!shouldDrawNode(node))
            continue;

        // Calculate marker and store it
        markers.push_back(calculateMarker(node.gps_lat / 1E6, node.gps_lon / 1E6));
    }
}

// Determine the conversion factor between metres, and pixels on screen
// May be overriden by derived applet, if custom scale required (fixed map size?)
void InkCore::MapApplet::calculateMapScale()
{
    // Aspect ratio of map and screen
    // - larger = wide, smaller = tall
    // - used to set scale, so that widest map dimension fits in applet
    float mapAspectRatio = (float)widthMeters / heightMeters;
    float appletAspectRatio = (float)width() / getMapHeight();

    // "Shrink to fit"
    // Scale the map so that the largest dimension is fully displayed
    // Because aspect ratio will be maintained, the other dimension will appear "padded"
    if (mapAspectRatio > appletAspectRatio)
        metersToPx = (float)width() / widthMeters; // Too wide for applet. Constrain to fit width.
    else
        metersToPx = (float)getMapHeight() / heightMeters; // Too tall for applet. Constrain to fit height.
}

// Draw an x, centered on a specific point
// Most markers will draw with this method
void InkCore::MapApplet::drawCross(int16_t x, int16_t y, uint8_t size)
{
    int16_t x0 = x - (size / 2);
    int16_t y0 = y - (size / 2);
    int16_t x1 = x0 + size - 1;
    int16_t y1 = y0 + size - 1;
    drawLine(x0, y0, x1, y1, BLACK);
    drawLine(x0, y1, x1, y0, BLACK);
}