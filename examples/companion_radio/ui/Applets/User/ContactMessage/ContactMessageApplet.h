/*

Shows the latest private text message received from a contact

*/

#pragma once

#include "Applet.h"

namespace InkCore
{

class ContactMessageApplet : public Applet
{
  public:
    void onRender() override;
    void onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text) override;

  private:
    bool hasMessage = false;
    std::string text = "";
    std::string name = "";
    uint32_t timestamp = 0;
};

} // namespace InkCore