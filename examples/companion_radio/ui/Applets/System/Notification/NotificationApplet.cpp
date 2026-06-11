/* -- Notifications are mothballed --

#include "./NotificationApplet.h"

#include "Persistence.h"

#include "MyMesh.h"
#include "helpers/ChannelDetails.h"
#include "helpers/ContactInfo.h"
#include <assert.h>

// Collect meta-info about the text message, and ask for approval for the notification
void InkCore::NotificationApplet::onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp,
                                                   const char *text)
{
    Notification n;
    n.timestamp = sender_timestamp;
    n.type = Notification::Type::NOTIFICATION_MESSAGE_CONTACT;
    n.contact = &from;

    // Close an old notification, if shown
    dismiss();

    // Check if we should display the notification
    // A foreground applet might already be displaying this info
    hasNotification = true;
    currentNotification = n;
    if (isApproved()) {
        bringToForeground();
        ui->forceUpdate();
    } else
        hasNotification = false; // Clear the pending notification: it was rejected
}

void InkCore::NotificationApplet::onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp,
                                                   const char *text)
{
    Notification n;
    n.timestamp = timestamp;
    n.type = Notification::Type::NOTIFICATION_MESSAGE_CHANNEL;

    // Get channel details
    assert(the_mesh.getChannel(&n.channel, &(n.channel)));

    // Close an old notification, if shown
    dismiss();

    // Check if we should display the notification
    // A foreground applet might already be displaying this info
    hasNotification = true;
    currentNotification = n;
    if (isApproved()) {
        bringToForeground();
        ui->forceUpdate();
    } else
        hasNotification = false; // Clear the pending notification: it was rejected
}

void InkCore::NotificationApplet::onRender()
{
    // Clear the region beneath the tile
    // Most applets are drawing onto an empty frame buffer and don't need to do this
    // We do need to do this with the battery though, as it is an "overlay"
    fillRect(0, 0, width(), height(), WHITE);

    // Padding (horizontal)
    const uint16_t padW = 4;

    // Main border
    drawRect(0, 0, width(), height(), BLACK);
    // drawRect(1, 1, width() - 2, height() - 2, BLACK);

    // Timestamp (potentially)
    // ====================
    std::string ts = getTimeString(currentNotification.timestamp);
    uint16_t tsW = 0;
    int16_t divX = 0;

    // Timestamp available
    if (ts.length() > 0) {
        tsW = getTextWidth(ts);
        divX = padW + tsW + padW;

        hatchRegion(0, 0, divX, height(), 2, BLACK);  // Fill with a dark background
        drawLine(divX, 0, divX, height() - 1, BLACK); // Draw divider between timestamp and main text

        setCrop(1, 1, divX - 1, height() - 2);

        // Drop shadow
        setTextColor(WHITE);
        printThick(padW + (tsW / 2), height() / 2, ts, 4, 4);

        // Bold text
        setTextColor(BLACK);
        printThick(padW + (tsW / 2), height() / 2, ts, 2, 1);
    }

    // Main text
    // =====================

    // Background fill
    // - medium dark (1/3)
    hatchRegion(divX, 0, width() - divX - 1, height(), 3, BLACK);

    uint16_t availableWidth = width() - divX - padW;
    std::string text = getNotificationText(availableWidth);

    int16_t textM = divX + padW + (getTextWidth(text) / 2);

    // Restrict area for printing
    // - don't overlap border, or divider
    setCrop(divX + 1, 1, (width() - (divX + 1) - 1), height() - 2);

    // Drop shadow
    // - thick white text
    setTextColor(WHITE);
    printThick(textM, height() / 2, text, 4, 4);

    // Main text
    // - faux bold: double width
    setTextColor(BLACK);
    printThick(textM, height() / 2, text, 2, 1);
}

void InkCore::NotificationApplet::onForeground()
{
    handleInput = true; // Intercept the button input for our applet, so we can dismiss the notification
}

void InkCore::NotificationApplet::onBackground()
{
    handleInput = false;
}

void InkCore::NotificationApplet::onButtonShortPress()
{
    dismiss();
    ui->forceUpdate(EInk::UpdateTypes::FULL);
}

void InkCore::NotificationApplet::onButtonLongPress()
{
    dismiss();
    ui->forceUpdate(EInk::UpdateTypes::FULL);
}

// Ask the WindowManager to check whether any displayed applets are already displaying the info from this notification
// Called internally when we first get a "notifiable event", and then again before render,
// in case autoshow swapped which applet was displayed
bool InkCore::NotificationApplet::isApproved()
{
    // Instead of an assert
    if (!hasNotification) {
        MESH_DEBUG_PRINTLN("WARN: No notif to approve");
        return false;
    }

    // Ask all visible user applets for approval
    for (Applet *ua : ui->userApplets) {
        if (ua->isForeground() && !ua->approveNotification(currentNotification))
            return false;
    }

    return true;
}

// Mark that the notification should no-longer be rendered
// In addition to calling thing method, code needs to request a re-render of all applets
void InkCore::NotificationApplet::dismiss()
{
    sendToBackground();
    hasNotification = false;
    // Not requesting update directly from this method,
    // as it is used to dismiss notifications which have been made redundant by autoshow settings, before they are ever drawn
}

// Get a string for the main body text of a notification
// Formatted to suit screen width
// Takes info from InkCore::currentNotification
std::string InkCore::NotificationApplet::getNotificationText(uint16_t widthAvailable)
{
    assert(hasNotification);

    std::string text;

    // Text message
    // ==============

    if (currentNotification.type == Notification::Type::NOTIFICATION_MESSAGE_CONTACT) {
        text += "Msg from: ";
        text += parse(currentNotification.getContact()->name);
    }

    else if (currentNotification.type == Notification::Type::NOTIFICATION_MESSAGE_CHANNEL) {
        text += "Msg in: ";
        text += parse(currentNotification.getChannel()->name);
    }

    return text;
}
*/