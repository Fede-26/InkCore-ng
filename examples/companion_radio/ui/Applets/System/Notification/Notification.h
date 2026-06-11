/*

A notification which might be displayed by the NotificationApplet

An instance of this class is offered to Applets via Applet::approveNotification, in case they want to veto the notification.
An Applet should veto a notification if it is already displaying the same info which the notification would convey.

*/

/* -- Notifications are mothballed --
#pragma once

#include "helpers/ChannelDetails.h"
#include "helpers/ContactInfo.h"

namespace InkCore
{

class Notification
{
  public:
    enum Type : uint8_t { NOTIFICATION_MESSAGE_CONTACT, NOTIFICATION_MESSAGE_CHANNEL, NOTIFICATION_BATTERY } type;

    uint32_t timestamp;

    const ContactInfo *getContact() { return contact; }
    const ChannelDetails *getChannel() { return channel; }
    uint8_t getBatteryPercentage() { return batteryPercentage; }

    friend class NotificationApplet;

  protected:
    const ContactInfo *contact;
    const ChannelDetails *channel;
    uint8_t batteryPercentage;
};

} // namespace InkCore
*/