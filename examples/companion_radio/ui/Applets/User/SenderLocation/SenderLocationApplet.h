/*

    Shows position of sender for text messages, if known
    Basemap image may be drawn, if user has patched it into the firware

*/

#pragma once

#include "Applets/Bases/Map/MapApplet.h"

#include <vector>

namespace InkCore
{

class SenderLocationApplet : public MapApplet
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

    std::string senderName = ""; // Sender's name (if peer data), or target channel (if group data)
    float senderLat = 0;         // Sender's position, if known
    float senderLon = 0;
    uint32_t timestamp = 0;
};

} // namespace InkCore