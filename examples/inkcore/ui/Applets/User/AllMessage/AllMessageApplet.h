/*

Shows the latest received text message, either in channel or from a contact

*/

#pragma once

#include "Applet.h"

namespace InkCore
{

class AllMessageApplet : public Applet
{
  public:
    void onRender() override;
    void onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text) override;
    void onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, std::string sender,
                          std::string text) override;

  private:
    bool hasMessage = false;
    bool inChannel = false;
    std::string text = "";
    std::string sender = "";
    std::string channel = "";
    uint32_t timestamp = 0;
};

} // namespace InkCore