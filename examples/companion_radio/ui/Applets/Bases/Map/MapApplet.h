/*

Base class for Applets which show nodes on a map
Tools to plot the relative position of nodes, with north facing up.

*/

#pragma once

#include "Applet.h"

#include "Mesh.h"

#include <list>

namespace InkCore
{

class MapApplet : public Applet
{
  public:
    virtual void onRender() override = 0;

  protected:
    // A point on the applet's canvas
    struct Point {
        int16_t x;
        int16_t y;
    };

    void prepare();

    virtual bool shouldDrawNode(ContactInfo node) { return true; } // Allow derived applets to filter the nodes
    virtual void getMapCenter(float *lat, float *lng);
    virtual void getMapSize(uint32_t *widthMeters, uint32_t *heightMeters);
    virtual uint16_t getMapHeight();
    virtual int16_t getMapVCenter();

    bool enoughMarkers(); // Anything to draw?
    Point getMarkerPoint(float lat, float lng);
    void plotMarkers();
    void drawCross(int16_t x, int16_t y, uint8_t size);

  private:
    // Position and size of a marker to be drawn
    struct Marker {
        float eastMeters = 0;  // Meters east of map center. Negative if west.
        float northMeters = 0; // Meters north of map center. Negative if south.
    };

    Marker calculateMarker(float lat, float lng);
    void calculateMarkers();
    void calculateMapScale();

    float metersToPx = 0; // Conversion factor for meters to pixels
    float latCenter = 0;  // Map center: latitude
    float lngCenter = 0;  // Map center: longitude

    std::list<Marker> markers;
    uint32_t widthMeters = 0;  // Map width: meters
    uint32_t heightMeters = 0; // Map height: meters
};

} // namespace InkCore