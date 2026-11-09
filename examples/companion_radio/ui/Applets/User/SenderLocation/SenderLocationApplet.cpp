#include "./SenderLocationApplet.h"

#include "MapUtils.h"
#include "MyMesh.h"
#include "Patcher.h"

void InkCore::SenderLocationApplet::onRender()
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
        if (settings->invertColor) {
            // If display is inverted, we also draw the basemap inverted, so the second inversion returns it to normal
            fillScreen(BLACK);
            drawXBitmap(basemapX, basemapY, getCustomMapXBM(), mapPx, mapPx, WHITE);
        } else
            drawXBitmap(basemapX, basemapY, getCustomMapXBM(), mapPx, mapPx, BLACK);
    } else {
        // Draw dots indicating position of all nodes
        MapApplet::plotMarkers();
    }

    // Draw marker to indicate position of sender
    // ===========================================

    bool hasSenderPosition = (senderLat != 0 || senderLon != 0);
    if (!hasSenderPosition)
        return;

    Point senderPoint = getMarkerPoint(senderLat, senderLon);

    // Box with border, around point where marker will be drawn
    constexpr uint16_t boxSize = 11;
    const int16_t boxL = senderPoint.x - (boxSize / 2);
    const int16_t boxT = senderPoint.y - (boxSize / 2);
    fillRect(boxL, boxT, boxSize, boxSize, WHITE);
    drawRect(boxL, boxT, boxSize, boxSize, BLACK);

    // Cross marking sender's position
    drawCross(senderPoint.x, senderPoint.y, 5);

    // Text at top of applet
    // =======================

    // Drawn last so it will overdraw the map & lines
    // Optional arg for drawHeader fills background behind the header

    std::string headerText;
    headerText += getTimeString(timestamp);

    // If we got a time
    if (!headerText.empty() && !senderName.empty())
        headerText += ": ";

    // If we have name/channel, and spare room to print
    if (!senderName.empty())
        headerText += senderName; // This will be sender for peer data, or channel for group data

    drawHeader(headerText, true); // True: fill background
}

void InkCore::SenderLocationApplet::onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp,
                                                     const char *text)
{
    if (from.gps_lat != 0 && from.gps_lat != 0) { // If contact found, and has position
        // Store info
        this->senderName = from.name;
        this->senderLat = from.gps_lat / 1E6;
        this->senderLon = from.gps_lon / 1E6;
        this->timestamp = sender_timestamp;
    } else { // Clear if unknown
        this->senderName = "";
        this->senderLat = 0;
        this->senderLon = 0;
        this->timestamp = 0;
    }

    // Want to update display, if applet is foreground
    requestUpdate();

    // Suggest that our applet becomes foreground, if permitted
    requestAutoshow();
}

void InkCore::SenderLocationApplet::onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp,
                                                     std::string sender, std::string text)
{
    // Attempt to find an contact matching sender's name
    // Note that this identity is unverified
    ContactInfo *contact = the_mesh.searchContactsByPrefix(sender.c_str());

    if (contact && (contact->gps_lat != 0 || contact->gps_lat != 0)) { // If contact found, and has position
        this->senderName = contact->name;
        this->senderLat = contact->gps_lat / 1E6;
        this->senderLon = contact->gps_lon / 1E6;
        this->timestamp = rtc_clock.getCurrentTime();
    } else { // Clear if unknown
        this->senderName = "";
        this->senderLat = 0;
        this->senderLon = 0;
        this->timestamp = 0;
    }

    requestUpdate();   // Ask for our applet to be redrawn
    requestAutoshow(); // Ask for our applet to be moved to foreground (if autoshow enabled)
}

// If firmware has been patched with a basemap, use the exact size specified
// If no basemap available, find center of all markers
void InkCore::SenderLocationApplet::getMapCenter(float *lat, float *lng)
{
    if (isPatched()) {
        *lat = getCustomMapLatitude() / 1E6;
        *lng = getCustomMapLongitude() / 1E6;
    } else {
        MapApplet::getMapCenter(lat, lng);
    }
}

// If firmware has been patched with a basemap, use the exact size specified
// If no basemap available, we will scale the map to fit all markers
void InkCore::SenderLocationApplet::getMapSize(uint32_t *widthMeters, uint32_t *heightMeters)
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
uint16_t InkCore::SenderLocationApplet::getMapHeight()
{
    if (isPatched())
        return height();
    else
        return MapApplet::getMapHeight();
}

// If firmware has been patched with a basemap, use the exact center of screen
// If no basemap available, our center has been offset by the header
int16_t InkCore::SenderLocationApplet::getMapVCenter()
{
    if (isPatched())
        return getMapHeight() / 2;
    else
        return MapApplet::getMapVCenter();
}
