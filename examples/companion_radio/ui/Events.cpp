#include "./Events.h"

#include "./Applet.h"
#include "./Frontlight.h"
#include "./NearbyRepeaters.h"
#include "./SystemApplet.h"

#include "MyMesh.h"
#include "target.h"

InkCore::Events::Events()
{
    // Get convenient references
    ui = UI::getInstance();
    settings = &ui->persistence->settings;
}

void InkCore::Events::begin()
{
#ifdef PIN_BUZZER
    buzzer = Buzzer::getInstance();

    // If not *totally* muted
    if (settings->optionalFeatures.keyTone || settings->optionalFeatures.messageTone)
        buzzer->hello();
#endif
}

// Short press of the user button
void InkCore::Events::onButtonShort()
{
#ifdef PIN_BUZZER
    if (settings->optionalFeatures.keyTone)
        buzzer->peep();
#endif

    /* -- Notifications are mothballed --
    // Attempt to dismiss any notifications
    if (dismissExternalNotification())
        return;
    */

    // Check which system applet wants to handle input (if any)
    SystemApplet *handler = getHandler();

    if (handler)
        handler->onButtonShortPress();
    else
        ui->nextApplet();
}

// Long press of the user button
void InkCore::Events::onButtonLong()
{
#ifdef PIN_BUZZER
    if (settings->optionalFeatures.keyTone)
        buzzer->peepHigh();
#endif

    /* -- Notifications are mothballed --
    // Attempt to dismiss any notifications
    if (dismissExternalNotification())
        return;
    */

    // Check which system applet wants to handle input (if any)
    SystemApplet *handler = getHandler();

    if (handler)
        handler->onButtonLongPress();
    else
        ui->openMenu();
}

void InkCore::Events::onPacket(mesh::Packet *packet)
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onPacket(packet);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onPacket(packet);
    }
}

void InkCore::Events::onPeerData(mesh::Packet *packet, uint8_t type, ContactInfo &from)
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onPeerData(packet, type, from);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onPeerData(packet, type, from);
    }
}

void InkCore::Events::onGroupData(mesh::Packet *packet, uint8_t type, const mesh::GroupChannel &channel)
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onGroupData(packet, type, channel);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onGroupData(packet, type, channel);
    }
}

void InkCore::Events::onAdvert(ContactInfo &contact)
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onAdvert(contact);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onAdvert(contact);
    }
}

void InkCore::Events::onNearbyRepeater(ContactInfo &contact)
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onNearbyRepeater(contact);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onNearbyRepeater(contact);
    }
}

void InkCore::Events::onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text)
{
#ifdef PIN_BUZZER
    if (settings->optionalFeatures.messageTone)
        buzzer->sweep();
#endif

    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onContactMessage(from, pkt, sender_timestamp, text);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onContactMessage(from, pkt, sender_timestamp, text);
    }
}

void InkCore::Events::onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, const char *text)
{
#ifdef PIN_BUZZER
    if (settings->optionalFeatures.messageTone)
        buzzer->kerplop();
#endif

    // Attempt to extract sender's name
    // Note that the identity is unverified
    std::string rawText = text;
    int32_t delimeter = rawText.find(':');
    std::string sender = rawText.substr(0, delimeter);
    std::string processedText = rawText.substr(delimeter + 2); // Drop the ": " characters

    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onChannelMessage(channel, pkt, timestamp, sender, processedText);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onChannelMessage(channel, pkt, timestamp, sender, processedText);
    }
}

void InkCore::Events::onSendChannelMessage(uint32_t timestamp, mesh::GroupChannel &channel, const char *sender_name,
                                           const char *text, int text_len)
{
    // Make sure we only use the specified length
    // The text c-string we are passed is not cleared between messages
    std::string messageText = std::string(text).substr(0, text_len);

    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onSendChannelMessage(timestamp, channel, sender_name, messageText);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onSendChannelMessage(timestamp, channel, sender_name, messageText);
    }
}

void InkCore::Events::onOfflineQueueChange(uint32_t queueLength)
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onOfflineQueueChange(queueLength);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onOfflineQueueChange(queueLength);
    }
}

void InkCore::Events::onBLEPairing(std::string passKey, std::string deviceName)
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onBLEPairing(passKey, deviceName);
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onBLEPairing(passKey, deviceName);
    }
}

void InkCore::Events::onBLEConnect()
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onBLEConnect();
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onBLEConnect();
    }
}

void InkCore::Events::onBLEDisconnect()
{
    // Notify all applets
    for (Applet *ua : ui->userApplets) {
        if (ua->isActive())
            ua->onBLEDisconnect();
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onBLEDisconnect();
    }
}

void InkCore::Events::onFormat()
{
    // Only applies to System Applets
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: System applets are always active.
        sa->onFormat();
    }
}

void InkCore::Events::onJoystick(JoystickInput direction, bool relative)
{
    // Rotate joystick directions to match display rotation
    // Applies in situation where user has physically rotated the device
    if (relative) {
        uint8_t &rotDefault = ui->persistence->defaultSettings.rotation;
        uint8_t &rotCurrent = settings->rotation;
        uint8_t rotDelta = (4 + rotCurrent - rotDefault) % 4;

        direction = static_cast<Events::JoystickInput>((4 + static_cast<uint8_t>(direction) - rotDelta) % 4);
    }

    // Add extra rotation, if user has rotated display relative to joystick
    // This applies to a popular custom L1 Tracker build with a vertical display
    if (settings->inputRotation != 0 && direction != JoystickInput::CENTER)
        direction = static_cast<Events::JoystickInput>((4 + static_cast<uint8_t>(direction) - settings->inputRotation) % 4);

        // Audio feedback
#ifdef PIN_BUZZER
    if (settings->optionalFeatures.keyTone) {
        if (direction == Events::JoystickInput::CENTER)
            buzzer->peepHigh();
        else
            buzzer->peep();
    }
#endif

    /* Notifications are mothballed
    // Attempt to dismiss any notifications
    if (dismissExternalNotification())
        return;
    */

    // Check which system applet wants to handle input (if any)
    SystemApplet *handler = getHandler();

    // Pass off to a handler, if found
    if (handler) {
        switch (direction) {
        case Events::JoystickInput::UP:
            if (handler)
                handler->onJoystickUp();
            break;
        case Events::JoystickInput::LEFT:
            handler->onJoystickLeft();
            break;
        case Events::JoystickInput::DOWN:
            handler->onJoystickDown();
            break;
        case Events::JoystickInput::RIGHT:
            handler->onJoystickRight();
            break;
        case Events::JoystickInput::CENTER:
            handler->onJoystickCenter();
            break;
        }
    }

    // Default behaviours (if special tile layout - two vertical)
    // More natural to switch between tiles with up / down
    else if (settings->userTiles.count == 2 && ui->height() > ui->width()) {
        switch (direction) {
        case Events::JoystickInput::UP:
            ui->previousTile();
            break;
        case Events::JoystickInput::LEFT:
            ui->previousApplet();
            break;
        case Events::JoystickInput::DOWN:
            ui->nextTile();
            break;
        case Events::JoystickInput::RIGHT:
            ui->nextApplet();
            break;
        case Events::JoystickInput::CENTER:
            ui->openMenu();
            break;
        }
    }

    // Default behaviours (all other tile layouts)
    else {
        switch (direction) {
        case Events::JoystickInput::UP:
            ui->previousApplet();
            break;
        case Events::JoystickInput::LEFT:
            ui->previousTile();
            break;
        case Events::JoystickInput::DOWN:
            ui->nextApplet();
            break;
        case Events::JoystickInput::RIGHT:
            ui->nextTile();
            break;
        case Events::JoystickInput::CENTER:
            ui->openMenu();
            break;
        }
    }
}

// Printable character from keyboard
void InkCore::Events::onKey(char c)
{
    // Audio feedback
#ifdef PIN_BUZZER
    if (settings->optionalFeatures.keyTone)
        buzzer->peep();
#endif

    SystemApplet *handler = getHandler();

    if (handler)
        handler->onKey(c);
    else {
        // Default behavior
        ui->composeMessage();
    }
}

// Special keys from keyboard e.g. arrows, backspace etc
void InkCore::Events::onKey(Inputs::SpecialKey k)
{
    using namespace Inputs;

    // Audio feedback
#ifdef PIN_BUZZER
    if (settings->optionalFeatures.keyTone)
        buzzer->peep();
#endif

    SystemApplet *handler = getHandler();

    if (handler)
        handler->onKey(k);

    else {
        // Default behaviors
        switch (k) {
        case SpecialKey::ENTER:
            onJoystick(JoystickInput::CENTER);
            break;
        case SpecialKey::UP:
            onJoystick(JoystickInput::UP);
            break;
        case SpecialKey::DOWN:
            onJoystick(JoystickInput::DOWN);
            break;
        case SpecialKey::RIGHT:
            onJoystick(JoystickInput::RIGHT);
            break;
        case SpecialKey::LEFT:
        case SpecialKey::BACKSPACE:
            onJoystick(JoystickInput::LEFT);
            break;
        }
    }
}

// Place device into deep sleep
void InkCore::Events::shutdown()
{
#ifdef PIN_BUZZER
    // Wait for previous keytone to complete, otherwise blocking display update will prevent it
    buzzer->await();
#endif

    // If a previous display update is in progress, wait for it to complete.
    ui->awaitUpdate();

    // Notify all applets that we're shutting down
    for (Applet *ua : ui->userApplets) {
        ua->onDeactivate();
        ua->onShutdown();
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: no onDeactivate. System applets are always active.
        sa->onShutdown();
    }

    // Turn off display light, if on
    Frontlight::getInstance()->onShutdown();

    // The only data which isn't already saved is probably just the focussed tile
    ui->persistence->save();

    // No need to save MeshCore datastore at this point
    // Seems that no device-state info is kept

    // LogoApplet::onShutdown attempted to heal the display by drawing a "shutting down" screen twice,
    // then prepared a final powered-off screen for us, which shows device shortname.
    // We're updating to show that one now.

    ui->forceUpdate(Drivers::EInk::UpdateTypes::FULL, false);

#ifdef PIN_BUZZER
    // If not *totally* muted
    if (settings->optionalFeatures.keyTone || settings->optionalFeatures.messageTone) {
        buzzer->farewell();
        buzzer->await();
    }
#endif

    board.powerOff();
}

void InkCore::Events::reboot()
{
    // Notify all applets that we're "shutting down"
    // They don't need to know that it's really a reboot
    for (Applet *a : ui->userApplets) {
        a->onDeactivate();
        a->onShutdown();
    }
    for (SystemApplet *sa : ui->systemApplets) {
        // Note: no onDeactivate. System applets are always active.
        sa->onReboot();
    }

    // Turn off display light, if on
    Frontlight::getInstance()->onShutdown();

    // The only data which isn't already saved is probably just the focussed tile
    ui->persistence->save();

    // Note: no forceUpdate call here
    // We don't have any final screen to draw, although LogoApplet::onReboot did already display a "rebooting" screen

    board.reboot();
}

InkCore::SystemApplet *InkCore::Events::getHandler()
{
    // Check which system applet wants to handle the button press (if any)
    SystemApplet *handler = nullptr;
    for (SystemApplet *sa : ui->systemApplets) {
        if (sa->handleInput) {
            handler = sa;
            break;
        }
    }

    return handler;
}
