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
    void onPeerData(mesh::Packet *packet, uint8_t type, ContactInfo &from) override;
    void onGroupData(mesh::Packet *packet, uint8_t type, const mesh::GroupChannel &channel) override;

  private:
    void handleReceive(mesh::Packet *packet, uint8_t type);

    uint8_t path[MAX_PATH_SIZE];
    uint8_t pathHashSize = 0;
    uint8_t pathHashCount = 0;
    uint8_t pathByteLen = 0;
    uint8_t payloadType = 0;
    std::string from; // Sender's name (if peer data), or target channel (if group data)
    uint32_t timestamp = 0;
    bool hasPath = false;
};

} // namespace InkCore