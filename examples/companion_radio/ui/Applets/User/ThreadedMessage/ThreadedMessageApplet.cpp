#include "./ThreadedMessageApplet.h"

#include "MyMesh.h"

#include "assert.h"

/* Message persistence is mothballed
// Hard limits on how much message data to write to flash
// Avoid filling the storage if something goes wrong
// Normal usage should be well below this size
constexpr uint8_t MAX_MESSAGES_SAVED = 10;
constexpr uint32_t MAX_MESSAGE_SIZE = 250;
*/

InkCore::ThreadedMessageApplet::ThreadedMessageApplet()
{
    // Attempt to find next channel in sequence
    // This is because MeshCore doesn't adjust indexes when a channel is deleted
    // If channel 1 is deleted, channel 2 will remain at index 2, and channel 1 will be empty
    ChannelDetails channelDetails;
    bool found = false;
    static uint8_t channelSearch = 0;
    for (/* channelSearch */; channelSearch < MAX_GROUP_CHANNELS; channelSearch++) {
        the_mesh.getChannel(channelSearch, channelDetails);
        if (channelDetails.name[0]) {
            found = true;
            break;
        }
    }

    if (found) {
        channelIndex = channelSearch;
        channelSearch++; // Increment, so next instance of ThreadedMessageApplet will start searching from next channel
    }

    // Create the message store (RAM only)
    store = new MessageStore("ch" + to_string(channelIndex));
}

void InkCore::ThreadedMessageApplet::onRender()
{
    // =============
    // Draw a header
    // =============

    // Header text
    std::string headerText;
    headerText += STR_GROUPCHANNEL;
    headerText += ": ";

    // Grab info about channel
    ChannelDetails channelDetails;
    if (the_mesh.getChannel(channelIndex, channelDetails))
        headerText += channelDetails.name;
    else
        headerText += STR_UNKNOWN;

    // Draw a "standard" applet header
    drawHeader(headerText);

    // Y position for divider
    const int16_t dividerY = Applet::getHeaderHeight() - 1;

    // ==================
    // Draw each message
    // ==================

    setFont(fontMedium);

    // Restrict drawing area
    // - don't overdraw the header
    // - small gap below divider
    setCrop(0, dividerY + 2, width(), height() - (dividerY + 2));

    // Set padding
    // - separates text from the vertical line which marks its edge
    constexpr uint16_t padW = 2;
    constexpr int16_t msgL = padW;
    const int16_t msgR = (width() - 1) - padW;
    const uint16_t msgW = (msgR - msgL) + 1;

    int16_t msgB = height() - 1; // Vertical cursor for drawing. Messages are bottom-aligned to this value.
    uint8_t i = 0;               // Index of stored message

    // Loop over messages
    // - until no messages left, or
    // - until no part of message fits on screen
    while (msgB >= (0 - getLineHeight()) && i < store->messages.size()) {

        // Grab data for message
        const MessageStore::Message &m = store->messages.at(i);

        // Cache bottom Y of message text
        // - Used when drawing vertical line alongside
        const int16_t dotsB = msgB;

        // Get dimensions for message text
        uint16_t bodyH = getWrappedTextHeight(msgL, msgW, m.text);
        int16_t bodyT = msgB - bodyH;

        // Print message
        // - if incoming
        if (!m.fromUs)
            printWrapped(msgL, bodyT, msgW, m.text);

        // Print message
        // - if outgoing
        else {
            if (getTextWidth(m.text) < width())          // If short,
                printAt(msgR, bodyT, m.text, RIGHT);     // print right align
            else                                         // If long,
                printWrapped(msgL, bodyT, msgW, m.text); // need printWrapped(), which doesn't support right align
        }

        // Move cursor up
        // - above message text
        msgB -= bodyH;
        msgB -= getLineHeight() * 0.2; // Padding between message and header

        // Compose info string
        // - time received, if possible
        // - sender name, or "me"
        std::string info;

        std::string timeString = getTimeString(m.timestamp);
        if (timeString.length() > 0) {
            info += timeString;
            info += ": ";
        }

        info += m.name;

        // Print the info string
        // - Faux bold: printed twice, shifted horizontally by one px
        printAt(m.fromUs ? msgR : msgL, msgB, info, m.fromUs ? RIGHT : LEFT, BOTTOM);
        printAt(m.fromUs ? msgR - 1 : msgL + 1, msgB, info, m.fromUs ? RIGHT : LEFT, BOTTOM);

        // Underline the info string
        const int16_t divY = msgB;
        int16_t divL;
        int16_t divR;
        if (!m.fromUs) {
            // Left side - incoming
            divL = msgL;
            divR = getTextWidth(info) + getLineHeight() / 2;
        } else {
            // Right side - outgoing
            divR = msgR;
            divL = divR - getTextWidth(info) - getLineHeight() / 2;
        }
        for (int16_t x = divL; x <= divR; x += 2)
            drawPixel(x, divY, BLACK);

        // Move cursor up: above info string
        msgB -= getLineHeight();

        // Vertical line alongside message
        for (int16_t y = msgB; y < dotsB; y += 1)
            drawPixel(m.fromUs ? width() - 1 : 0, y, BLACK);

        // Move cursor up: padding before next message
        msgB -= getLineHeight() * 0.5;

        i++;
    } // End of loop: drawing each message

    // Fade effect:
    // Area immediately below the divider. Overdraw with sparse white lines.
    // Make text appear to pass behind the header
    hatchRegion(0, dividerY + 1, width(), getLineHeight() / 3, 2, WHITE);

    // If we've run out of screen to draw messages, we can drop any leftover data from the queue
    // Those messages have been pushed off the screen-top by newer ones
    while (i < store->messages.size())
        store->messages.pop_back();
}

// Handle new text messages
// These might be incoming, from the mesh, or outgoing from phone
// Each instance of the ThreadMessageApplet will only listen on one specific channel
void InkCore::ThreadedMessageApplet::onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp,
                                                      std::string sender, std::string text)
{
    // Abort if applet fully deactivated
    if (!isActive())
        return;

    // Abort if wrong channel
    ChannelDetails channelDetails;
    int32_t msgChannelIndex = the_mesh.findChannelIdx(channel);
    if (msgChannelIndex != this->channelIndex)
        return;

    // Extract into our "StoredMessage" type
    MessageStore::Message newMessage;
    newMessage.timestamp = timestamp; // Current RTC time
    newMessage.name = sender;
    newMessage.text = text;
    newMessage.fromUs = false;

    // Remove any newlines: makes formatting easier
    for (uint8_t i = 0; i < newMessage.text.length(); i++) {
        if (newMessage.text.at(i) == '\r' || newMessage.text.at(i) == '\n')
            newMessage.text.at(i) = ' ';
    }

    // Store newest message at front
    // These records are used when rendering, and also stored in flash at shutdown
    store->messages.push_front(newMessage);

    requestAutoshow();

    // Redraw the applet, perhaps.
    requestUpdate(); // Want to update display, if applet is foreground
}

void InkCore::ThreadedMessageApplet::onSendChannelMessage(uint32_t timestamp, mesh::GroupChannel &channel,
                                                          const char *sender_name, std::string text)
{
    // Abort if applet fully deactivated
    if (!isActive())
        return;

    // Abort if wrong channel
    ChannelDetails channelDetails;
    int32_t msgChannelIndex = the_mesh.findChannelIdx(channel);
    if (msgChannelIndex != this->channelIndex)
        return;

    // Extract into our "StoredMessage" type
    MessageStore::Message newMessage;
    newMessage.timestamp = timestamp; // Current RTC time
    newMessage.name = STR_ME;
    newMessage.text = text;
    newMessage.fromUs = true;

    // Remove any newlines: makes formatting easier
    for (uint8_t i = 0; i < newMessage.text.length(); i++) {
        if (newMessage.text.at(i) == '\r' || newMessage.text.at(i) == '\n')
            newMessage.text.at(i) = ' ';
    }

    // Store newest message at front
    // These records are used when rendering, and also stored in flash at shutdown
    store->messages.push_front(newMessage);

    // Redraw the applet, perhaps.
    requestUpdate(); // Want to update display, if applet is foreground
}

/* Notifications are mothballed
// Don't show notifications for text messages broadcast to our channel, when the applet is displayed
bool InkHUD::ThreadedMessageApplet::approveNotification(Notification &n)
{
    if (n.type == Notification::Type::NOTIFICATION_MESSAGE_BROADCAST && n.getChannel() == channelIndex)
        return false;

    // None of our business. Allow the notification.
    else
        return true;
}
*/

/* Message persistence is mothballed
// Save several recent messages to flash
// Stores the contents of ThreadedMessageApplet::messages
// Just enough messages to fill the display
// Messages are packed "back-to-back", to minimize blocks of flash used
void InkCore::ThreadedMessageApplet::saveMessagesToFlash()
{
    // Create a label (will become the filename in flash)
    std::string label = "ch" + to_string(channelIndex);

    store->saveToFlash();
}

// Load recent messages to flash
// Fills ThreadedMessageApplet::messages with previous messages
// Just enough messages have been stored to cover the display
void InkCore::ThreadedMessageApplet::loadMessagesFromFlash()
{
    // Create a label (will become the filename in flash)
    std::string label = "ch" + to_string(channelIndex);

    store->loadFromFlash();
}

// Code which runs when the applet begins running
// This might happen at boot, or if user enables the applet at run-time, via the menu
void InkCore::ThreadedMessageApplet::onActivate()
{
    loadMessagesFromFlash();
}

// Code to run when device is shutting down
// This is in addition to any onDeactivate() code, which will also run
void InkCore::ThreadedMessageApplet::onShutdown()
{
    // Save our current set of messages to flash, provided the applet isn't disabled
    if (isActive())
        saveMessagesToFlash();
}
*/