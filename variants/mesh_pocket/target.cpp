#include <Arduino.h>
#include "target.h"
#include <helpers/ArduinoHelpers.h>
#include <helpers/sensors/MicroNMEALocationProvider.h>

// InkCore
// ---------------------------
#include "UI.h"

#include "Applets/User/ThreadedMessage/ThreadedMessageApplet.h"
#include "Applets/User/ContactMessage/ContactMessageApplet.h"
#include "Applets/User/AllMessage/AllMessageApplet.h"
#include "Applets/User/ChannelMessage/ChannelMessageApplet.h"
#include "Applets/User/Advert/AdvertApplet.h"
#include "Applets/User/GPSInfo/GPSInfoApplet.h"
#include "Applets/User/Nearby/NearbyApplet.h"
#include "Applets/User/NoiseFloor/NoiseFloorApplet.h"
#include "Applets/User/PathPlot/PathPlotApplet.h"
#include "Applets/User/SenderLocation/SenderLocationApplet.h"
#include "Applets/User/BatteryPercent/BatteryPercentApplet.h"
#include "Applets/User/Clock/ClockApplet.h"

#include "Fonts/NotoUniMoji16px.h"

#include "Inputs/TwoButton.h"
#include "Inputs/GPIOJoystick.h"
#include "EInk/LCMEN2R13ECC1.h"

HeltecMeshPocket board;

RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY, SPI);

WRAPPER_CLASS radio_driver(radio, board);

SensorManager sensors = SensorManager();

VolatileRTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);

#ifdef DISPLAY_CLASS
  DISPLAY_CLASS display;
  MomentaryButton user_btn(PIN_USER_BTN, 1000, true);
  UITask ui_task(&board, &display);
#endif

bool radio_init() {
  return radio.std_init(&SPI);
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng);  // create new random identity
}

void inkcore_init(MultiSerialInterface *interfaceManager) {
  using namespace InkCore;

  // SPI
  // -----------------------------
  // For NRF52 platforms, SPI pins are defined in variant.h
  SPI1.begin();

  // E-Ink Driver
  // -----------------------------
  Drivers::EInk *driver = new Drivers::LCMEN2R13ECC1;
  driver->begin(&SPI1, PIN_DISPLAY_DC, PIN_DISPLAY_CS, PIN_DISPLAY_BUSY, PIN_DISPLAY_RST);

  // UI
  // ----------------------------
  UI *ui = UI::getInstance();

  // Set the E-Ink driver
  ui->setDriver(driver);

  // Set how many FAST updates per FULL update
  // Set how unhealthy additional FAST updates beyond this number are
  ui->setDisplayResilience(10, 1.5);

  // Pass MeshCore's interfaces, from main.cpp
  ui->setSerialInterfaces(interfaceManager);

  // Select fonts
  Applet::fontHuge = AppletFont(u8g2_font_logisoso42_tr, 21, 42);
  Applet::fontLarge = AppletFont(u8g2_font_helvR18_te, 8, 28);
  Applet::fontMedium = AppletFont(NotoUniMoji16px, 5, 16);
  Applet::fontSmall = AppletFont(u8g2_font_helvR08_te, 4, 12);

  // Customize default settings
  ui->persistence->settings.rotation = 3;           // 270 degrees clockwise
  ui->persistence->settings.userTiles.count = 1;    // Two tiles by default, so joystick makes sense
  ui->persistence->settings.userTiles.maxCount = 2; // Two applets side-by-side
  ui->persistence->settings.optionalFeatures.batteryIcon = true; // Device has built-in battery

  // Applets
  ui->addApplet(STR_GROUPCHANNEL " 0", new InkCore::ThreadedMessageApplet(), true, true, 0);
  ui->addApplet(STR_GROUPCHANNEL " 1", new InkCore::ThreadedMessageApplet(), false, true);
  ui->addApplet(STR_GROUPCHANNEL " 2", new InkCore::ThreadedMessageApplet(), false, true);
  ui->addApplet(STR_APPLET_CONTACTMSG, new InkCore::ContactMessageApplet, true, true);
  ui->addApplet(STR_APPLET_CHANNELMSG, new InkCore::ChannelMessageApplet, false, true);
  ui->addApplet(STR_APPLET_MESSAGES, new InkCore::AllMessageApplet, false, false);
  ui->addApplet(STR_APPLET_ADVERTS, new InkCore::AdvertApplet, true, false);
  ui->addApplet(STR_APPLET_NEARBY, new InkCore::NearbyApplet, true, false, 1);
  ui->addApplet(STR_APPLET_PATHPLOT, new InkCore::PathPlotApplet, false, false);
  ui->addApplet(STR_APPLET_SENDERLOCATION, new InkCore::SenderLocationApplet, true, false);
  ui->addApplet(STR_APPLET_NOISEFLOOR, new InkCore::NoiseFloorApplet, true, false);
  ui->addApplet(STR_APPLET_BATTERYPERCENT, new InkCore::BatteryPercentApplet, true, false);
  ui->addApplet(STR_APPLET_CLOCK, new InkCore::ClockApplet, false, false);

  // Start running the InkCore UI
  ui->begin();

  // Buttons
  // --------------------------
  Inputs::TwoButton *buttons = Inputs::TwoButton::getInstance();

  // #0: User Button
  buttons->setWiring(0, BUTTON_PIN);
  buttons->setTiming(0, 50, 500);
  buttons->setHandlerShortPress(0, [ui]() { ui->shortpress(); });
  buttons->setHandlerLongPress(0, [ui]() { ui->longpress(); });

  // Begin handling button events
  buttons->start();
}
