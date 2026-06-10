#include "./Events.h"

#include "./Applet.h"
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

void InkCore::Events::begin() {}

// Short press of the user button
void InkCore::Events::onButtonShort()
{
    // Todo: audio feedback
    // playChirp();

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
    // Todo: audio feedback
    // playBoop();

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
    MESH_DEBUG_PRINTLN("InkCore::Events::onPeerData");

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
    MESH_DEBUG_PRINTLN("InkCore::Events::onGroupData");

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

void InkCore::Events::onJoystick(JoystickInput direction, bool relative)
{
    /*     // Rotate joystick directions to match display rotation
        // Applies in situation where user has physically rotated the device
        if (relative) {
            uint8_t &rotDefault = ui->persistence->defaultSettings.rotation;
            uint8_t &rotCurrent = settings->rotation;
            uint8_t rotDelta = (4 + rotCurrent - rotDefault) % 4;

            direction = static_cast<Events::JoystickInput>((4 + static_cast<uint8_t>(direction) - rotDelta) % 4);
        }

        // Audio feedback
        if (direction == Events::JoystickInput::CENTER)
            playBoop();
        else
            playChirp();

        // Attempt to dismiss any notifications
        if (dismissExternalNotification())
            return;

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
        } */
}

// Place device into deep sleep
void InkCore::Events::shutdown()
{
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

    // User has successful executed a safe shutdown
    // We don't need to nag at boot anymore
    settings->tips.safeShutdownSeen = true;

    ui->persistence->save();

    // No need to save MeshCore datastore at this point
    // Seems that no device-state info is kept

    // LogoApplet::onShutdown attempted to heal the display by drawing a "shutting down" screen twice,
    // then prepared a final powered-off screen for us, which shows device shortname.
    // We're updating to show that one now.

    ui->forceUpdate(Drivers::EInk::UpdateTypes::FULL, false);

    // Todo: audio feedback
    // playShutdownMelody();

    board.powerOff();
}

// Same as shutdown, without drawing the logoApplet
// Makes sure we don't lose message history / InkCore config
int InkCore::Events::beforeReboot(void *unused)
{
    /*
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

        // Save settings to flash, or erase if factory reset in progress
        if (!eraseOnReboot) {
            ui->persistence->save();
            ui->persistence->saveLatestMessage();
        } else {
            NicheGraphics::clearFlashData();
        }

        // Note: no forceUpdate call here
        // We don't have any final screen to draw, although LogoApplet::onReboot did already display a "rebooting" screen

        return 0; // No special status to report. Ignored anyway by this Observable */
}

// // Callback when a new text message is received
// // Caches the most recently received message, for use by applets
// // Rx does not trigger a save to flash, however the data *will* be saved alongside other during shutdown, etc.
// // Note: this is different from devicestate.rx_text_message, which may contain an *outgoing* message
// int InkCore::Events::onReceiveTextMessage(const meshtastic_MeshPacket *packet)
// {
//     /*    // Short circuit: don't store outgoing messages
//        if (getFrom(packet) == nodeDB->getNodeNum())
//            return 0;

//        // Determine whether the message is broadcast or a DM
//        // Store this info to prevent confusion after a reboot
//        // Avoids need to compare timestamps, because of situation where "future" messages block newly received, if time
//        // not set
//        ui->persistence->latestMessage.wasBroadcast = isBroadcast(packet->to);

//        // Pick the appropriate variable to store the message in
//        MessageStore::Message *storedMessage = ui->persistence->latestMessage.wasBroadcast
//                                                   ? &ui->persistence->latestMessage.broadcast
//                                                   : &ui->persistence->latestMessage.dm;

//        // Store nodenum of the sender
//        // Applets can use this to fetch user data from nodedb, if they want
//        storedMessage->sender = packet->from;

//        // Store the time (epoch seconds) when message received
//        storedMessage->timestamp = getValidTime(RTCQuality::RTCQualityDevice, true); // Current RTC time

//        // Store the channel
//        // - (potentially) used to determine whether notification shows
//        // - (potentially) used to determine which applet to focus
//        storedMessage->channelIndex = packet->channel;

//        // Store the text
//        // Need to specify manually how many bytes, because source not null-terminated
//        storedMessage->text =
//            std::string(&packet->decoded.payload.bytes[0], &packet->decoded.payload.bytes[packet->decoded.payload.size]);

//        return 0; // Tell caller to continue notifying other observers. (No reason to abort this event) */
// }

// int InkCore::Events::onAdminMessage(AdminModule_ObserverData *data)
// {
//     switch (data->request->which_payload_variant) {
//     // Factory reset
//     // Two possible messages. One preserves BLE bonds, other wipes. Both should clear InkCore data.
//     case meshtastic_AdminMessage_factory_reset_device_tag:
//     case meshtastic_AdminMessage_factory_reset_config_tag:
//         eraseOnReboot = true;
//         *data->result = AdminMessageHandleResult::HANDLED;
//         break;

//     default:
//         break;
//     }

//     return 0; // Tell caller to continue notifying other observers. (No reason to abort this event)
// }

#ifdef ARCH_ESP32
// Callback for lightSleepObserver
// Make sure the display is not partway through an update when we begin light sleep
// This is because some displays require active input from us to terminate the update process, and protect the panel
// hardware
int InkCore::Events::beforeLightSleep(void *unused)
{
    ui->awaitUpdate();
    return 0; // No special status to report. Ignored anyway by this Observable
}
#endif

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
