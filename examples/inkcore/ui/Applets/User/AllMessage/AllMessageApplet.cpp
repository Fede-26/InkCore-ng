#include "./AllMessageApplet.h"

#include "MyMesh.h"

void InkCore::AllMessageApplet::onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp,
                                                 const char *text)
{
    // Abort if applet fully deactivated
    if (!isActive())
        return;

    // Store message content
    this->text = text;
    this->from = from.name;
    this->timestamp = sender_timestamp;
    hasMessage = true;

    // Want to update display, if applet is foreground
    requestUpdate();

    // Suggest that our applet becomes foreground, if permitted
    requestAutoshow();
}

void InkCore::AllMessageApplet::onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp,
                                                 std::string sender, std::string text)
{
    // Abort if applet fully deactivated
    if (!isActive())
        return;

    // Try get the channel name
    ChannelDetails channel_details;
    if (the_mesh.getChannel(the_mesh.findChannelIdx(channel), channel_details)) {
        this->from = channel_details.name;
    } else {
        this->from = "Unknown Channel";
    }

    this->inChannel = true;
    this->text = sender + ": " + text; // Recombine sender name with text.. no room to print in header
    this->timestamp = timestamp;
    hasMessage = true;

    // Want to update display, if applet is foreground
    requestUpdate();

    // Suggest that our applet becomes foreground, if permitted
    requestAutoshow();
}

void InkCore::AllMessageApplet::onRender()
{
    // Abort if no text message
    if (!hasMessage) {
        printAt(X(0.5), Y(0.5), "No message", CENTER, MIDDLE);
        return;
    }

    // ===========================
    // Header (sender, timestamp, channel)
    // ===========================

    // Y position for divider
    // - between header text and messages

    std::string header;

    // RX Time
    // - if valid
    std::string timeString = getTimeString(timestamp);
    if (timeString.length() > 0) {
        header += timeString;
        header += ": ";
    }

    // Sender name, if contact message
    // Channel name, if in channel
    header += from;

    // Draw a "standard" applet header
    drawHeader(header);

    // Fade the right edge of the header, if text spills over edge
    uint8_t wF = getLineHeight() / 2; // Width of fade effect
    uint8_t hF = getHeaderHeight();   // Height of fade effect
    if (getCursorX() > width())
        hatchRegion(width() - wF - 1, 1, wF, hF, 2, WHITE);

    // Dimensions of the header
    constexpr int16_t padDivH = 2;
    const int16_t headerDivY = Applet::getHeaderHeight() - 1;

    // ===================
    // Print message text
    // ===================

    // Extra gap below the header
    int16_t textTop = headerDivY + padDivH;

    // Attempt to print with fontLarge
    uint32_t textHeight;
    setFont(fontLarge);
    textHeight = getWrappedTextHeight(0, width(), text);
    if (textHeight <= (uint32_t)height()) {
        printWrapped(0, textTop, width(), text);
        return;
    }

    // Fallback (too large): attempt to print with fontMedium
    setFont(fontMedium);
    textHeight = getWrappedTextHeight(0, width(), text);
    if (textHeight <= (uint32_t)height()) {
        printWrapped(0, textTop, width(), text);
        return;
    }

    // Fallback (too large): print with fontSmall
    setFont(fontSmall);
    printWrapped(0, textTop, width(), text);
}