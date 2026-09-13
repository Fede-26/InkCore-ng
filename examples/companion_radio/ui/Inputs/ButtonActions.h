/*

Re-usable NicheGraphics input component

User configurable behavior for the aux button:
a "preset" pairs an action for short press with one for long press.
The user picks a preset from the menu, Persistence remembers it.

The main user button is left alone on purpose. On some devices it is the only one,
and a bad mapping would leave them unnavigable.

*/

#pragma once

#include <Arduino.h>
#include <string>

namespace InkCore::Inputs
{

class TwoButton;

// Stored in Persistence: append to the end, don't reorder
enum class ButtonAction : uint8_t {
    NO_ACTION,
    LIGHT_PEEK,      // Light on while the button is held
    LIGHT_LATCH,     // Light on / off, permanently
    PREVIOUS_APPLET, // The main button goes forwards, this one goes back
    NEXT_TILE,
    MENU,
    ADVERT,
};

class ButtonActions
{
  public:
    struct Preset {
        ButtonAction shortPress;
        ButtonAction longPress;
    };

    static constexpr uint8_t PRESET_COUNT = 6;

    static ButtonActions *getInstance(); // Create or get the singleton instance

    // Take over one of the TwoButton component's buttons
    // Call after UI::begin, from the variant's inkcore_init: we read settings which are loaded there
    void attach(TwoButton *buttons, uint8_t whichButton, bool hasFrontlight = true, uint32_t debounceMs = 50);

    void applySettings(); // For the menu to call, once it has changed any of this
    bool isAttached();    // Devices without an aux button don't get the menu items

    static const Preset &preset(uint8_t index);
    static std::string presetLabel(uint8_t index); // "Light/Lock": short press first
    bool isPresetAvailable(uint8_t index);
    static uint16_t nextHoldTime(uint16_t currentMs);

  private:
    ButtonActions() {} // Constructor made private: force use of getInstance

    // Our handlers, in the order TwoButton fires them
    void onDown();
    void onUp();
    void onShortPress();
    void onLongPress();

    bool run(ButtonAction action); // False if we decided to ignore the press
    bool inputClaimed();           // Is a system applet handling button input? (menu open, etc)

    static void playTone(ButtonAction action, bool longPress);
    static const char *actionLabel(ButtonAction action);

    TwoButton *buttons = nullptr;
    uint8_t whichButton = 0;
    uint32_t debounceMs = 50;
    bool attached = false;
    bool hasFrontlight = true;

    bool peeking = false;        // Light was turned on when the button went down
    bool latchedAtPress = false; // Was the light latched, before this press began?
};

}; // namespace InkCore::Inputs
