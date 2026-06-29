#include "./SendMessageApplet.h"

#include "MyMesh.h"

#include <assert.h>

const uint32_t KEYWAIT_MS = 1000;

InkCore::SendMessageApplet::SendMessageApplet() : OSThread("SendMessageApplet")
{
    // Don't run the timer method yet
    OSThread::disable();
}

void InkCore::SendMessageApplet::onRender()
{
    switch (state) {
    case STATE::COMPOSE:
        drawCompose();
        break;
    case STATE::RECIPIENT_SELECT:
        drawRecipientSelect();
        break;
    };
}

void InkCore::SendMessageApplet::drawCompose()
{
    drawHeader(STR_COMPOSEMESSAGE ": " + recipient.label);
    const int16_t top = getHeaderHeight() + 1;

    printWrapped(0, top, width(), text);
}

void InkCore::SendMessageApplet::drawRecipientSelect()
{
    // Title, with current search string
    std::string header = STR_SELECTRECIPIENT ": " + search;
    drawHeader(header);
    const int16_t top = getHeaderHeight() + (getLineHeight() * 0.2);

    // Size of each found contact, and number that fit on display
    const int16_t contactHeight = 1.2 * getLineHeight();
    const uint8_t contactLineCount = ((height() - top) / contactHeight);

    // Generate list of recipients which match our search string
    populateRecipients(contactLineCount);

    // Check that selection is still within bounds
    // Couldn't do this in handleSpecialKeyRecipient, because we did not yet know contactLineCount
    if (selectionIndex < 0)
        selectionIndex = 0;
    else if (selectionIndex >= recipients.size())
        selectionIndex = recipients.size() - 1;

    // Print the list of possible recipients
    int16_t cursorY = top;
    int32_t i = 0;
    while (cursorY < height() - getLineHeight() && i < recipients.size()) {
        const uint16_t pad = 2;

        // Indicate that this is the currently selected entry
        if (i == selectionIndex) {
            uint16_t selectionWidth = getUTF8Width(recipients.at(i).label.c_str());
            drawRect(0, cursorY - pad, selectionWidth + (2 * pad), getLineHeight() + (2 * pad), BLACK);
        }

        // Print the entry
        printAt(pad, cursorY, recipients.at(i).label);

        // Move the cursor down and iterate
        cursorY += contactHeight;
        i++;
    }
}

// Rebuild list of contacts which match the search string
void InkCore::SendMessageApplet::populateRecipients(uint32_t limit)
{
    recipients.clear();

    // Add any matching channels
    for (uint32_t i = 0; i < MAX_GROUP_CHANNELS && recipients.size() < limit; i++) {

        ChannelDetails channelDetails;
        bool channelFound = the_mesh.getChannel(i, channelDetails);
        if (channelFound) {
            // Ignore if name shorter than search term
            if (strlen(channelDetails.name) < search.length())
                continue;

            // Ignore if channel is unused
            if (strlen(channelDetails.name) == 0) {
                continue;
            }

            // Check if contact matches search string (case insensitive)
            bool match = true;
            for (uint8_t i = 0; i < search.length(); i++) {
                if (toupper(channelDetails.name[i]) != toupper(search[i])) { // If not match
                    match = false;
                    break;
                }
            }

            if (match) {
                Recipient r;
                r.label = channelDetails.name;
                r.index = i;
                r.type = Recipient::Type::CHANNEL;
                recipients.push_back(r);
            }
        }
    }

    // Add any matching contacts
    ContactInfo contact;
    for (uint32_t i = 0; the_mesh.getContactByIdx(i, contact) && recipients.size() < limit; i++) {
        // Ignore if name shorter than search term
        if (strlen(contact.name) < search.length())
            continue;

        // Check if contact matches search string (case insensitive)
        bool match = true;
        for (uint8_t i = 0; i < search.length(); i++) {
            if (toupper(contact.name[i]) != toupper(search[i])) { // If not match
                match = false;
                break;
            }
        }

        // If match
        if (match) {
            Recipient r;
            r.label = contact.name;
            r.index = i;
            r.type = Recipient::Type::USER;
            recipients.push_back(r);
        }
    }
}

void InkCore::SendMessageApplet::onForeground()
{
    handleInput = true;
    lockRendering = true;
    lockRequests = true;

    // Begin by selecting recipient
    state = STATE::RECIPIENT_SELECT;
}

void InkCore::SendMessageApplet::onBackground()
{
    handleInput = false;
    lockRendering = false;
    lockRequests = false;

    input = "";
    search = "";
    text = "";
    recipient = Recipient();
    selectionIndex = 0;
    state = STATE::HIDDEN;

    // Need to force update, as requestUpdate would be ignored seeing how we are now background
    ui->forceUpdate(Drivers::EInk::FULL);
}

void InkCore::SendMessageApplet::onKey(char c)
{
    if (!isForeground())
        bringToForeground();

    // Store for future processing
    input.push_back(c);

    // Start the timer, which will process this input once the user finishes entering keys
    OSThread::setIntervalFromNow(KEYWAIT_MS);
    OSThread::enabled = true;
}

void InkCore::SendMessageApplet::onKey(Inputs::SpecialKey k)
{
    using namespace Inputs;

    switch (state) {
    case STATE::COMPOSE:
        handleSpecialKeyCompose(k);
        break;

    case STATE::RECIPIENT_SELECT:
        handleSpecialKeyRecipient(k);
        break;
    }
}

void InkCore::SendMessageApplet::handleSpecialKeyRecipient(Inputs::SpecialKey k)
{
    using namespace Inputs;

    switch (k) {
    case SpecialKey::BACKSPACE:
        runOnce(); // Process any pending input
        if (!search.empty())
            search.pop_back(); // Drop last char
        requestUpdate(Drivers::EInk::UpdateTypes::FAST);
        break;

    case SpecialKey::DOWN:
        selectionIndex++;
        requestUpdate(Drivers::EInk::UpdateTypes::FAST);
        break;

    case SpecialKey::UP:
        selectionIndex--;
        requestUpdate(Drivers::EInk::UpdateTypes::FAST);
        break;

    case SpecialKey::ESCAPE:
        sendToBackground();
        break;

    case SpecialKey::ENTER:
        if (recipients.empty()) // Ignore if nothing to select
            break;
        recipient = recipients.at(selectionIndex);       // Store selection
        recipients.clear();                              // Clean up
        state = STATE::COMPOSE;                          // Move to next stage (message text entry)
        requestUpdate(Drivers::EInk::UpdateTypes::FULL); // Clean display
        break;
    }
}

void InkCore::SendMessageApplet::handleSpecialKeyCompose(Inputs::SpecialKey k)
{
    using namespace Inputs;

    switch (k) {
    case SpecialKey::BACKSPACE:
        runOnce(); // Process any pending input
        if (!text.empty())
            text.pop_back(); // Drop last char
        requestUpdate(Drivers::EInk::UpdateTypes::FAST);
        break;

    case SpecialKey::ESCAPE:
        sendToBackground();
        break;

    case SpecialKey::ENTER: {
        if (text.empty()) // Ignore if no text entered yet
            break;

        ContactInfo contact;
        bool found = the_mesh.getContactByIdx(recipient.index, contact);
        assert(found);
        assert(strcmp(contact.name, recipient.label.c_str())); // Make sure contact hasn't moved during message composition..

        send(recipient, text);

        sendToBackground();
        break;
    }
    }
}

void InkCore::SendMessageApplet::send(Recipient &recipient, std::string &message)
{
    if (recipient.type == Recipient::Type::USER) {
        // Gather info
        ContactInfo *contact = nullptr;
        uint32_t timestamp = the_mesh.getRTCClock()->getCurrentTime();
        contact = the_mesh.searchContactsByPrefix(recipient.label.c_str());
        if (!contact)
            return;

        // Passed back by sendMessage method
        int32_t result;
        uint32_t expected_ack;
        uint32_t est_timeout;

        result = the_mesh.sendMessage(*contact, timestamp, 0, message.c_str(), expected_ack, est_timeout);
    } else if (recipient.type == Recipient::Type::CHANNEL) {
        // Gather info
        uint32_t timestamp = the_mesh.getRTCClock()->getCurrentTime();
        ChannelDetails channelDetails;
        bool found = the_mesh.getChannel(recipient.index, channelDetails);
        if (!found)
            return;
        const char *name = the_mesh.getNodeName();

        // Inform UI of outgoing message
        // The companion_radio code doesn't do this for us if the message doesn't come from a companion app
        ui->handleSendChannelMessage(timestamp, channelDetails.channel, name, message.c_str(), message.length());

        // Send the message out
        the_mesh.sendGroupMessage(timestamp, channelDetails.channel, name, message.c_str(), message.length());
    }
}

int32_t InkCore::SendMessageApplet::runOnce()
{
    // Decide where the input should be sent
    switch (state) {
    case STATE::RECIPIENT_SELECT:
        search.append(input);
        break;

    case STATE::COMPOSE:
        text.append(input);
        break;
    }

    input.clear(); // Purge input buffer

    requestUpdate(Drivers::EInk::UpdateTypes::FAST);

    return OSThread::disable(); // Stop this method from being called
}