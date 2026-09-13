#include "./ButtonActions.h"
#include "./TwoButton.h"

#include "Buzzer.h"
#include "Frontlight.h"
#include "GPSBeacon.h"
#include "Persistence.h"
#include "SystemApplet.h"
#include "UI.h"

#include "Localization/Localization.h"
#include "MyMesh.h" // For the ADVERT action

#include <assert.h>

using namespace InkCore;
using namespace InkCore::Inputs;

// Short press first, long press second
// Each preset keeps a light action: MenuApplet grabs its Frontlight pointer in its constructor,
// so we can't hand the light back to the menu at runtime
static constexpr ButtonActions::Preset PRESETS[] = {
    {ButtonAction::LIGHT_PEEK, ButtonAction::LIGHT_LATCH}, // Stock behavior
    {ButtonAction::PREVIOUS_APPLET, ButtonAction::LIGHT_LATCH},
    {ButtonAction::LIGHT_LATCH, ButtonAction::ADVERT},
    {ButtonAction::LIGHT_LATCH, ButtonAction::LIGHT_LATCH},
    {ButtonAction::LIGHT_PEEK, ButtonAction::LIGHT_PEEK},
    {ButtonAction::NEXT_TILE, ButtonAction::LIGHT_LATCH},
};

static_assert(sizeof(PRESETS) / sizeof(PRESETS[0]) == ButtonActions::PRESET_COUNT, "PRESET_COUNT doesn't match PRESETS");

// Durations offered for the long press
// A slower button is easier to live with, once a long press does something which matters
static constexpr uint16_t HOLD_TIMES_MS[] = {500, 750, 1000, 1500};

// Get access to (or create) the singleton instance of this class
ButtonActions *ButtonActions::getInstance()
{
    static ButtonActions *const singletonInstance = new ButtonActions;

    return singletonInstance;
}

// All four handlers are ours: which of them does anything depends on the preset in use
void ButtonActions::attach(TwoButton *buttons, uint8_t whichButton, bool hasFrontlight, uint32_t debounceMs)
{
    this->buttons = buttons;
    this->whichButton = whichButton;
    this->hasFrontlight = hasFrontlight;
    this->debounceMs = debounceMs;
    this->attached = true;

    buttons->setHandlerDown(whichButton, [this]() { onDown(); });
    buttons->setHandlerUp(whichButton, [this]() { onUp(); });
    buttons->setHandlerShortPress(whichButton, [this]() { onShortPress(); });
    buttons->setHandlerLongPress(whichButton, [this]() { onLongPress(); });

    applySettings();
}

// Also called by attach, to apply whatever was loaded from flash
void ButtonActions::applySettings()
{
    if (!attached)
        return;

    Persistence::Settings *settings = &UI::getInstance()->persistence->settings;

    buttons->setTiming(whichButton, debounceMs, settings->auxButton.longPressMs);

    // If our button cycles the tiles, the menu doesn't need an item for it,
    // and WindowManager should start highlighting the tile which becomes focused
    if (settings->userTiles.maxCount > 1) {
        settings->optionalMenuItems.nextTile = (settings->auxButton.shortPress != ButtonAction::NEXT_TILE &&
                                                settings->auxButton.longPress != ButtonAction::NEXT_TILE);
    }
}

bool ButtonActions::isAttached()
{
    return attached;
}

const ButtonActions::Preset &ButtonActions::preset(uint8_t index)
{
    assert(index < PRESET_COUNT);

    return PRESETS[index];
}

std::string ButtonActions::presetLabel(uint8_t index)
{
    const Preset &p = preset(index);

    std::string label = actionLabel(p.shortPress);
    label += "/";
    label += actionLabel(p.longPress);

    return label;
}

// Which presets make sense on this device
bool ButtonActions::isPresetAvailable(uint8_t index)
{
    const Preset &p = preset(index);
    const ButtonAction actions[] = {p.shortPress, p.longPress};

    for (ButtonAction action : actions) {
        if (!hasFrontlight && (action == ButtonAction::LIGHT_PEEK || action == ButtonAction::LIGHT_LATCH))
            return false;

        if (action == ButtonAction::NEXT_TILE && UI::getInstance()->persistence->settings.userTiles.maxCount < 2)
            return false;
    }

    return true;
}

// Cycle through HOLD_TIMES_MS
uint16_t ButtonActions::nextHoldTime(uint16_t currentMs)
{
    constexpr uint8_t count = sizeof(HOLD_TIMES_MS) / sizeof(HOLD_TIMES_MS[0]);

    for (uint8_t i = 0; i < count; i++) {
        if (HOLD_TIMES_MS[i] == currentMs)
            return HOLD_TIMES_MS[(i + 1) % count];
    }

    return HOLD_TIMES_MS[0]; // Not one of ours: start over
}

void ButtonActions::onDown()
{
    const Persistence::Settings::AuxButton &cfg = UI::getInstance()->persistence->settings.auxButton;
    Frontlight *frontlight = Frontlight::getInstance();

    // peek clears the latch, so take note now: LIGHT_LATCH needs to know what it is really toggling
    latchedAtPress = hasFrontlight && frontlight->isLatched();

    peeking = hasFrontlight && (cfg.shortPress == ButtonAction::LIGHT_PEEK || cfg.longPress == ButtonAction::LIGHT_PEEK);
    if (peeking)
        frontlight->peek();
}

// Fired before onShortPress, and also after a long press has already fired
void ButtonActions::onUp()
{
    // End of the peek, unless a long press latched the light in the meantime
    if (peeking && !Frontlight::getInstance()->isLatched())
        Frontlight::getInstance()->off();

    peeking = false;
}

void ButtonActions::onShortPress()
{
    const ButtonAction action = UI::getInstance()->persistence->settings.auxButton.shortPress;

    if (run(action))
        playTone(action, false);
}

void ButtonActions::onLongPress()
{
    const ButtonAction action = UI::getInstance()->persistence->settings.auxButton.longPress;

    if (run(action))
        playTone(action, true);
}

// Light actions always work. Anything which drives the UI is ignored while a system applet
// (menu, time zone editor, pairing screen) is handling button input: that applet owns the display
// Returns false when we ignored the press, so the caller can skip the tone
bool ButtonActions::run(ButtonAction action)
{
    UI *ui = UI::getInstance();

    switch (action) {
    case ButtonAction::NO_ACTION:
        return false;

    case ButtonAction::LIGHT_PEEK:
        return hasFrontlight; // onDown lit the display, onUp will turn it off

    case ButtonAction::LIGHT_LATCH:
        if (!hasFrontlight)
            return false;
        // latchedAtPress, not isLatched: a peek earlier in this same press already cleared the latch
        if (latchedAtPress) {
            Frontlight::getInstance()->off();
            peeking = false; // Nothing left for onUp to do
        } else
            Frontlight::getInstance()->latch();
        return true;

    case ButtonAction::PREVIOUS_APPLET:
        if (inputClaimed())
            return false;
        ui->previousApplet();
        return true;

    case ButtonAction::NEXT_TILE:
        if (inputClaimed())
            return false;
        ui->nextTile();
        return true;

    case ButtonAction::MENU:
        if (inputClaimed())
            return false;
        ui->openMenu();
        return true;

    case ButtonAction::ADVERT:
        if (inputClaimed())
            return false;
        the_mesh.advert();
        GPSBeacon::getInstance()->deferNext();
        return true;
    }

    return false;
}

// Mirrors Events::getHandler, which isn't ours to call
bool ButtonActions::inputClaimed()
{
    for (SystemApplet *sa : UI::getInstance()->systemApplets) {
        if (sa->handleInput)
            return true;
    }

    return false;
}

// Only called once the action has actually happened
void ButtonActions::playTone(ButtonAction action, bool longPress)
{
#ifdef PIN_BUZZER
    // Anything we make noise about here is a key tone, which the user is free to mute
    if (!UI::getInstance()->persistence->settings.optionalFeatures.keyTone)
        return;

    Buzzer *buzzer = Buzzer::getInstance();

    switch (action) {
    case ButtonAction::LIGHT_PEEK:
    case ButtonAction::LIGHT_LATCH:
        break; // The light speaks for itself

    case ButtonAction::ADVERT:
        buzzer->ping(); // Unlike the rest, this one puts a packet on the air
        break;

    default:
        if (longPress)
            buzzer->peepHigh();
        else
            buzzer->peep();
        break;
    }
#endif
}

const char *ButtonActions::actionLabel(ButtonAction action)
{
    switch (action) {
    case ButtonAction::LIGHT_PEEK:
        return STR_AUXACT_LIGHT;
    case ButtonAction::LIGHT_LATCH:
        return STR_AUXACT_LOCK;
    case ButtonAction::PREVIOUS_APPLET:
        return STR_AUXACT_BACK;
    case ButtonAction::NEXT_TILE:
        return STR_AUXACT_TILE;
    case ButtonAction::MENU:
        return STR_AUXACT_MENU;
    case ButtonAction::ADVERT:
        return STR_AUXACT_ADVERT;
    default:
        return STR_AUXACT_NONE;
    }
}
