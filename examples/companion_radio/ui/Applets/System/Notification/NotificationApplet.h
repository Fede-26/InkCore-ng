/*

Pop-up notification bar, on screen top edge
Displays information we feel is important, but which is not shown on currently focused applet(s)
E.g.: messages, while viewing map, etc

Feature should be optional; enable disable via on-screen menu

*/

/* -- Notifications are mothballed --

#pragma once

#include "Notification.h"
#include "SystemApplet.h"

namespace InkCore
{

class NotificationApplet : public SystemApplet
{
  public:
    void onRender() override;
    void onForeground() override;
    void onBackground() override;
    void onButtonShortPress() override;
    void onButtonLongPress() override;
    void onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text) override;
    void onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, const char *text) override;

    bool isApproved(); // Does a foreground applet make notification redundant?
    void dismiss();    // Close the Notification Popup

  protected:
    std::string getNotificationText(uint16_t widthAvailable); // Get text for notification, to suit screen width

    bool hasNotification = false;                      // Only used for assert. Todo: remove?
    Notification currentNotification = Notification(); // Set when something notification-worthy happens. Used by render()
};

} // namespace InkCore
*/