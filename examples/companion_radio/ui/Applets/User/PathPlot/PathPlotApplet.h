/*

    Plots position of all contacts, and lines showing path of the most recently received packet
    Only shows packets which are intended for us

*/

#pragma once

#include "Applets/Bases/Map/MapApplet.h"

#ifdef INKCORE_MAP_LAT
#include "basemap.xbm"
#endif

#include <vector>

namespace InkCore
{

class PathPlotApplet : public MapApplet
{
  public:
    void onRender() override;
    void onPeerData(mesh::Packet *packet, uint8_t type, ContactInfo &from) override;
    void onGroupData(mesh::Packet *packet, uint8_t type, const mesh::GroupChannel &channel) override;
    void onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, std::string sender,
                          std::string text) override;

#ifdef INKCORE_MAP_LAT
    virtual void getMapCenter(float *lat, float *lng) override;
    virtual void getMapSize(uint32_t *widthMeters, uint32_t *heightMeters) override;
    virtual uint16_t getMapHeight();
    virtual int16_t getMapVCenter();
#endif

  private:
    void handleReceive(mesh::Packet *packet, uint8_t type);

    uint8_t path[MAX_PATH_SIZE];
    uint8_t pathHashSize = 0;
    uint8_t pathHashCount = 0;
    uint8_t pathByteLen = 0;
    uint8_t payloadType = 0;
    std::string from;    // Sender's name (if peer data), or target channel (if group data)
    float originLat = 0; // Sender's position, if known
    float originLon = 0;
    uint32_t timestamp = 0;
    bool hasPath = false;
};

} // namespace InkCore