#include "./PathPlotApplet.h"

#include "MapUtils.h"
#include "MyMesh.h"
#include "Patcher.h"

void InkCore::PathPlotApplet::onRender()
{
    // Calculate information about the map size and scale, then calculate markers
    // If firmware has been patched with a basemap, we already know this info
    MapApplet::prepare();

    if (isPatched()) {
        // Find size of basemap
        // This is a square with the size of our largest display dimension
        uint16_t mapPx = max(ui->width(), ui->height());

        // Draw the image for the basemap
        const int16_t basemapCenter = mapPx / 2; // Image is square
        const int16_t basemapX = X(0.5) - basemapCenter;
        const int16_t basemapY = Y(0.5) - basemapCenter;
        drawXBitmap(basemapX, basemapY, getCustomMapXBM(), mapPx, mapPx, BLACK);
    } else {
        // Draw dots indicating position of all nodes
        MapApplet::plotMarkers();
    }

    // If no packets received yet, don't attempt to render a path
    if (!hasPath)
        return;

    // Draw lines which indicate packet path
    // ======================================

    bool hasOwnPosition = (sensors.node_lat != 0 || sensors.node_lon != 0);
    bool hasOriginPosition = (originLat != 0 || originLon != 0);

    // If no drawable path
    // A direct connection normally has no path, but we are adding our own position and the sender's positoin,
    // so if both of those are set, we *do* have a path for a direct connection
    if (pathHashCount == 0 && !(hasOwnPosition && hasOriginPosition))
        return;

    double hintLat = sensors.node_lat;
    double hintLng = sensors.node_lon;

    // Will contain x and y coords for each hop
    // We will later link these points with lines
    std::vector<Point> points;

    // Add our own position first
    if (sensors.node_lat != 0 && sensors.node_lon != 0) {
        Point us = getMarkerPoint(sensors.node_lat, sensors.node_lon);
        points.push_back(us);
    }

    // Step backwards through path, tracing from our node to theirs
    // Allows us to use position of previous node to hint at next, in case of hash conflicts
    for (int32_t i = pathByteLen - pathHashSize; i >= 0; i -= pathHashSize) {
        ContactInfo c;
        bool resolved = MapUtils::resolvePathHash(&c, path + i, pathHashSize, hintLat, hintLng);
        if (!resolved) {                          // If contact not found
            points.push_back({.x = -1, .y = -1}); // Indicate that no lines should be drawn to/from this hop
            continue;
        }

        // If this hop has no position
        if (!c.gps_lat && !c.gps_lon) {
            points.push_back({.x = -1, .y = -1}); // Indicate that no lines should be drawn to/from this hop
            continue;
        }

        // Position of this hop
        double lat = c.gps_lat / 1E6;
        double lng = c.gps_lon / 1E6;

        // Calc and store x and y coords for this hop
        Point p = getMarkerPoint(lat, lng);
        points.push_back(p);

        // Store for next loop, to hint position of next node
        hintLat = lat;
        hintLng = lng;
    }

    // Add sender's position as last hop, if known
    // Not originally included in the path, but we'd like to draw it
    if (originLat != 0 || originLon != 0) {
        Point p = getMarkerPoint(originLat, originLon);
        points.push_back(p);
    }

    // Draw lines linking all the points
    for (uint8_t i = 0; i + 1 < points.size(); i++) {
        Point p1 = points.at(i);     // This point
        Point p2 = points.at(i + 1); // Next point

        // If hop was marked as unknown position, don't draw
        if (p1.x == -1 || p2.x == -1)
            continue;

        // Draw one line linking points
        drawLine(p1.x, p1.y, p2.x, p2.y, BLACK);

        // -- Thicken the line  --

        // Check whether line is more horizontal or more vertical
        int16_t deltaX = p2.x - p1.x;
        int16_t deltaY = p2.y - p1.y;

        if (abs(deltaX) > abs(deltaY)) { // If more horizontal
            // Thicken by adding parallel lines above and below
            drawLine(p1.x, p1.y - 1, p2.x, p2.y - 1, BLACK);
            drawLine(p1.x, p1.y + 1, p2.x, p2.y + 1, BLACK);
        } else { // If more vertical
            // Thicken by adding parallel lines left and right
            drawLine(p1.x - 1, p1.y, p2.x - 1, p2.y, BLACK);
            drawLine(p1.x + 1, p1.y, p2.x + 1, p2.y, BLACK);
        }
    }

    // Text at top of applet
    // =======================

    // Drawn last so it will overdraw the map & lines
    // Optional arg for drawHeader fills background behind the header

    std::string headerText;
    headerText += getTimeString(timestamp);

    // If we have name/channel, and spare room to print
    if (!from.empty()) {
        headerText += ": ";
        headerText += from; // This will be sender for peer data, or channel for group data
    }

    drawHeader(headerText, true); // True: fill background
}

void InkCore::PathPlotApplet::onPeerData(mesh::Packet *packet, uint8_t type, ContactInfo &from)
{
    // Store the data for rendering
    memcpy(this->path, packet->path, packet->getPathByteLen());
    this->pathHashSize = packet->getPathHashSize();
    this->pathHashCount = packet->getPathHashCount();
    this->pathByteLen = packet->getPathByteLen();
    this->payloadType = type;
    this->from = from.name;
    this->timestamp = rtc_clock.getCurrentTime();

    // Set position of the sender
    if (from.gps_lat != 0 || from.gps_lon != 0) {
        originLat = from.gps_lat / 1E6;
        originLon = from.gps_lon / 1E6;
    } else {
        // Clear if unknown
        originLat = 0;
        originLon = 0;
    }

    hasPath = true;
    requestUpdate();   // Ask for our applet to be redrawn
    requestAutoshow(); // Ask for our applet to be moved to foreground (if autoshow enabled)
}

void InkCore::PathPlotApplet::onGroupData(mesh::Packet *packet, uint8_t type, const mesh::GroupChannel &channel)
{
    // If group text, don't handle here
    // We'll handle as a channel message instead, so we can attempt to find a contact
    if (type == PAYLOAD_TYPE_GRP_TXT)
        return;

    // Lookup channel details
    ChannelDetails channelDetails;
    bool channelFound = the_mesh.getChannel(the_mesh.findChannelIdx(channel), channelDetails);

    // Store the data for rendering
    memcpy(this->path, packet->path, packet->getPathByteLen());
    this->pathHashSize = packet->getPathHashSize();
    this->pathHashCount = packet->getPathHashCount();
    this->pathByteLen = packet->getPathByteLen();
    this->payloadType = type;
    this->timestamp = rtc_clock.getCurrentTime();
    this->from = channelFound ? channelDetails.name : "";

    hasPath = true;
    requestUpdate();   // Ask for our applet to be redrawn
    requestAutoshow(); // Ask for our applet to be moved to foreground (if autoshow enabled)
}

void InkCore::PathPlotApplet::onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp,
                                               std::string sender, std::string text)
{
    // Lookup channel details
    ChannelDetails channelDetails;
    bool channelFound = the_mesh.getChannel(the_mesh.findChannelIdx(channel), channelDetails);

    // Attempt to find an contact matching sender's name
    // Note that this identity is unverified
    ContactInfo *contact = the_mesh.searchContactsByPrefix(sender.c_str());

    // Store the data for rendering
    memcpy(this->path, pkt->path, pkt->getPathByteLen());
    this->pathHashSize = pkt->getPathHashSize();
    this->pathHashCount = pkt->getPathHashCount();
    this->pathByteLen = pkt->getPathByteLen();
    this->payloadType = PAYLOAD_TYPE_GRP_TXT;
    this->timestamp = rtc_clock.getCurrentTime();
    this->from = channelFound ? channelDetails.name : "";
    if (contact && (contact->gps_lat != 0 || contact->gps_lat != 0)) { // If contact found, and has position
        this->originLat = contact->gps_lat / 1E6;
        this->originLon = contact->gps_lon / 1E6;
    } else { // Clear if unknown
        this->originLat = 0;
        this->originLon = 0;
    }

    hasPath = true;
    requestUpdate();   // Ask for our applet to be redrawn
    requestAutoshow(); // Ask for our applet to be moved to foreground (if autoshow enabled)
}

void InkCore::PathPlotApplet::getMapCenter(float *lat, float *lng)
{
    if (isPatched()) {
        *lat = getCustomMapLatitude() / 1E6;
        *lng = getCustomMapLongitude() / 1E6;
    } else {
        MapApplet::getMapCenter(lat, lng);
    }
}

void InkCore::PathPlotApplet::getMapSize(uint32_t *widthMeters, uint32_t *heightMeters)
{
    if (isPatched()) {
        // Basemap image is square, but some of it will draw off-screen
        // Longest edge of display fits width/height of the square image
        // Short edge needs to be calculated
        if (width() > height()) {
            *widthMeters = getCustomMapSize();
            *heightMeters = (*widthMeters * height()) / width();
        } else {
            *heightMeters = getCustomMapSize();
            *widthMeters = (*heightMeters * width()) / height();
        }
    } else {
        MapApplet::getMapSize(widthMeters, heightMeters);
    }
}

// If firmware has been patched with a basemap, use the exact size specified
// If no basemap available, we will scale the map so no markers are covered by the header
uint16_t InkCore::PathPlotApplet::getMapHeight()
{
    if (isPatched())
        return height();
    else
        return MapApplet::getMapHeight();
}

// If firmware has been patched with a basemap, use the exact center of screen
// If no basemap available, our center has been offset by the header
int16_t InkCore::PathPlotApplet::getMapVCenter()
{
    if (isPatched())
        return getMapHeight() / 2;
    else
        return MapApplet::getMapVCenter();
}
