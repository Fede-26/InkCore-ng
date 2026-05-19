/*

Shows the latest text message received in any channel

*/

#pragma once

#include "Applet.h"

namespace InkCore
{

class ChannelMessageApplet : public Applet
{
  public:
    void onRender() override;
    void onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, const char *text) override;

  private:
    bool hasMessage = false;
    std::string text = "";
    std::string channelName = "";
    uint32_t timestamp = 0;
};

} // namespace InkCore