/*

    Send messages using a connected keyboard

*/

#pragma once

#include "SystemApplet.h"

#include "Concurrency/OSThread.h"

namespace InkCore
{

class SendMessageApplet : public SystemApplet, public OSThread
{
  public:
    SendMessageApplet();
    void onRender() override;
    void onForeground() override;
    void onBackground() override;
    void onKey(char c) override;
    void onKey(Inputs::SpecialKey k) override;

  private:
    // Which view the applet is showing
    enum class STATE {
        HIDDEN,
        RECIPIENT_SELECT,
        COMPOSE,
    } state = STATE::HIDDEN;

    // An entry in the list of recipients shown for the user to select
    struct Recipient {
        std::string label;
        uint32_t index;
        enum class Type {
            CHANNEL,
            USER,
        } type;
    };

    int32_t runOnce() override;

    void drawRecipientSelect(); // Render elements of the recipient selection stage
    void drawCompose();         // Render elements of the message-entry stage

    void handleSpecialKeyRecipient(Inputs::SpecialKey k); // Handle special keys when user is selecting recipient
    void handleSpecialKeyCompose(Inputs::SpecialKey k);   // Handle special keys when user is entering the message text

    void populateRecipients(uint32_t limit);
    void send(Recipient &recipient, std::string &message);

    std::string input; // Unprocessed input, from the keyboard driver

    // Recipient view
    std::vector<Recipient> recipients;
    std::string search;
    int8_t selectionIndex = 0;

    // Compose view
    Recipient recipient;
    std::string text;
};

} // namespace InkCore