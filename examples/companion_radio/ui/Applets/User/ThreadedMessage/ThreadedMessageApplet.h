/*

Displays a thread-view of incoming and outgoing message for a specific channel

The channel for this applet is set in the constructor,
when the applet is added in target.cpp, in the inkcore_init method.

Multiple instances of this channel may be used. This must be done at buildtime.

Class has unused functionality to save several messages to flash at shutdown, to preserve applet between reboots.
This class has its own internal method for saving and loading to fs; independent of Persistence.h

*/

#pragma once

#include "./Applet.h"

#include "./MessageStore.h"

namespace InkCore
{

class Applet;

class ThreadedMessageApplet : public Applet
{
  public:
    explicit ThreadedMessageApplet(uint8_t channelIndex);
    ThreadedMessageApplet() = delete;

    void onRender() override;
    void onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, std::string sender,
                          std::string text) override;
    void onSendChannelMessage(uint32_t timestamp, mesh::GroupChannel &channel, const char *sender_name,
                              std::string text) override;

    /* Notifications are mothballed
        bool approveNotification(Notification &n) override; // Which notifications to suppress
    */

  protected:
    /* Message persistence is mothballed
        void saveMessagesToFlash();
        void loadMessagesFromFlash();
    */

    MessageStore *store; // Messages, held in RAM for use, ready to save to flash on shutdown
    uint8_t channelIndex = 0;
};

} // namespace InkCore
