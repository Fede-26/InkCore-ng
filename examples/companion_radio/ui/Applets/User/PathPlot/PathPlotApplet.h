/*

    Plots position of all contacts, and lines showing path of the most recently received packet
    Only shows packets which are intended for us

*/

#pragma once

#include "Applets/Bases/Map/MapApplet.h"

#include <vector>

namespace InkCore
{

class PathPlotApplet : public MapApplet
{
  public:
    void onRender() override;
    void onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text) override;
    void onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, std::string sender,
                          std::string text) override;

    virtual void getMapCenter(float *lat, float *lng) override;
    virtual void getMapSize(uint32_t *widthMeters, uint32_t *heightMeters) override;
    virtual uint16_t getMapHeight();
    virtual int16_t getMapVCenter();

  private:
    void handleReceive(mesh::Packet *packet, uint8_t type);

    uint8_t path[MAX_PATH_SIZE];
    uint8_t pathHashSize = 0;
    uint8_t pathHashCount = 0;
    uint8_t pathByteLen = 0;
    std::string from;    // Sender's name (if peer data), or target channel (if group data)
    float originLat = 0; // Sender's position, if known
    float originLon = 0;
    uint32_t timestamp = 0;
    bool hasPath = false;
};

} // namespace InkCore