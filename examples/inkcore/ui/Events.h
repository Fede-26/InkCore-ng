#pragma once

/*

    Handles events for InkCore
    - dispatches events for applets to handle
    - directly handles some general events, e.g. shutdown

*/

#include "./Persistence.h"
#include "./UI.h"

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

    enum class JoystickInput {
        UP = 0,
        RIGHT = 1,
        DOWN = 2,
        LEFT = 3,
        CENTER = 4,
    };
    void onJoystick(JoystickInput direction, bool relative = false); // Input from a 4-direction "joystick style" input device

    void shutdown();
    int beforeReboot(void *unused); // Prepare for reboot

#ifdef ARCH_ESP32
    int beforeLightSleep(void *unused); // Prepare for light sleep
#endif

  private:
    // For convenience
    UI *ui = nullptr;
    Persistence::Settings *settings = nullptr;

    /* #ifdef ESP32
        // Get notified when the system is entering light sleep
        CallbackObserver<Events, void *> lightSleepObserver = CallbackObserver<Events, void *>(this, &Events::beforeLightSleep);
    #endif */

    // Get which system applet is currently handling input (if any)
    SystemApplet *getHandler();

    // If set, InkCore's data will be erased during beforeReboot
    bool eraseOnReboot = false;
};

} // namespace InkCore