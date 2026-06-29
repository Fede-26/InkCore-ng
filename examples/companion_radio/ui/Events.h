#pragma once

/*

    Handles events for InkCore
    - dispatches events for applets to handle
    - directly handles some general events, e.g. shutdown

*/

#include "./Buzzer.h"
#include "./Persistence.h"
#include "./UI.h"
#include "Inputs/SpecialKeys.h"

#include "Mesh.h"

namespace InkCore
{

class Events
{
  public:
    Events();
    void begin();

    void onButtonShort(); // User button: short press
    void onButtonLong();  // User button: long press

    void onPacket(mesh::Packet *packet);
    void onPeerData(mesh::Packet *packet, uint8_t type, ContactInfo &from);
    void onGroupData(mesh::Packet *packet, uint8_t type, const mesh::GroupChannel &channel);
    void onAdvert(ContactInfo &contact);
    void onNearbyRepeater(ContactInfo &contact);
    void onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text);
    void onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, const char *text);
    void onSendChannelMessage(uint32_t timestamp, mesh::GroupChannel &channel, const char *sender_name, const char *text,
                              int text_len);
    void onOfflineQueueChange(uint32_t queueLength);
    void onBLEPairing(std::string deviceName, std::string passKey);
    void onBLEConnect();
    void onBLEDisconnect();
    void onFormat();

    enum class JoystickInput {
        UP = 0,
        RIGHT = 1,
        DOWN = 2,
        LEFT = 3,
        CENTER = 4,
    };
    void onJoystick(JoystickInput direction, bool relative = false); // Input from a 4-direction "joystick style" input device
    void onKey(char c);
    void onKey(Inputs::SpecialKey k);

    void shutdown();
    void reboot();

  private:
    // Get which system applet is currently handling input (if any)
    SystemApplet *getHandler();

    // For convenience
    UI *ui = nullptr;
    Persistence::Settings *settings = nullptr;

#ifdef PIN_BUZZER
    Buzzer *buzzer;
#endif
};

} // namespace InkCore