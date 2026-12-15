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
#include "Applets/User/GPSExtendedInfo/GPSExtendedInfoApplet.h"
#include "Applets/User/Nearby/NearbyApplet.h"
#include "Applets/User/NoiseFloor/NoiseFloorApplet.h"
#include "Applets/User/PathPlot/PathPlotApplet.h"
#include "Applets/User/SenderLocation/SenderLocationApplet.h"
#include "Applets/User/BatteryPercent/BatteryPercentApplet.h"
#include "Applets/User/Clock/ClockApplet.h"

#include "Fonts/NotoUniMoji16px.h"

#include "Inputs/TwoButton.h"
#include "Inputs/CardKB.h"
#include "Inputs/GPIOJoystick.h"
#include "EInk/ZJY122250_0213BAAMFGN.h"
#include "Buzzer.h"


WioTrackerL1Board board;

RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY, SPI);

WRAPPER_CLASS radio_driver(radio, board);

VolatileRTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);

#ifdef ENV_INCLUDE_GPS
NmeaGpsDriver gps_driver(Serial1);
MicroNMEALocationProvider nmea = MicroNMEALocationProvider(gps_driver, &rtc_clock);
EnvironmentSensorManager sensors = EnvironmentSensorManager(nmea);
#else
EnvironmentSensorManager sensors = EnvironmentSensorManager();
#endif

#ifdef DISPLAY_CLASS
  DISPLAY_CLASS display;
  MomentaryButton user_btn(PIN_USER_BTN, 1000, true, false, false);
  MomentaryButton joystick_left(JOYSTICK_LEFT, 1000, true, false, false);
  MomentaryButton joystick_right(JOYSTICK_RIGHT, 1000, true, false, false);
  MomentaryButton back_btn(PIN_BACK_BTN, 1000, true, false, true);
#endif

bool radio_init() {
  rtc_clock.begin(Wire);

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
  Drivers::EInk *driver = new Drivers::ZJY122250_0213BAAMFGN;
  driver->begin(&SPI1, PIN_DISPLAY_DC, PIN_DISPLAY_CS, PIN_DISPLAY_BUSY, PIN_DISPLAY_RST);

  // UI
  // ----------------------------
  UI *ui = UI::getInstance();

  // Set the E-Ink driver
  ui->setDriver(driver);  ui->setDisplayResilience(10, 2);

  // Set how many FAST updates per FULL update
  // Set how unhealthy additional FAST updates beyond this number are
  ui->setDisplayResilience(15);

  // Pass MeshCore's interfaces, from main.cpp
  ui->setSerialInterfaces(interfaceManager);

  // Select fonts
  Applet::fontHuge = AppletFont(u8g2_font_logisoso42_tr, 21, 42);
  Applet::fontLarge = AppletFont(u8g2_font_helvR18_te, 8, 28);
  Applet::fontMedium = AppletFont(NotoUniMoji16px, 5, 16);
  Applet::fontSmall = AppletFont(u8g2_font_helvR08_te, 4, 12);

  // Customize default settings
  ui->persistence->settings.rotation = 1;                        // 90 degrees clockwise
  ui->persistence->settings.optionalMenuItems.nextTile = false;  // Controlled with Joystick instead
  ui->persistence->settings.userTiles.count = 2;    // Two tiles by default, so joystick makes sense
  ui->persistence->settings.userTiles.maxCount = 2; // Two applets side-by-side
  ui->persistence->settings.optionalMenuItems.gps = true; // No hardware toggle for GPS
  ui->persistence->settings.optionalMenuItems.inputRotation = true; // Custom builds with rotated joystick are common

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
  ui->addApplet(STR_APPLET_GPSINFO, new InkCore::GPSInfoApplet, true, false);
  ui->addApplet(STR_APPLET_GPSEXTINFO, new InkCore::GPSExtendedInfoApplet, false, false);
  ui->addApplet(STR_APPLET_NOISEFLOOR, new InkCore::NoiseFloorApplet, true, false);
  ui->addApplet(STR_APPLET_BATTERYPERCENT, new InkCore::BatteryPercentApplet, false, false);
  ui->addApplet(STR_APPLET_CLOCK, new InkCore::ClockApplet, false, false);

  // Start running the InkCore UI
  ui->begin();

  // Buttons
  // --------------------------

  Inputs::TwoButton *buttons = Inputs::TwoButton::getInstance();
  Buzzer *buzzer = Buzzer::getInstance();

  // #0: Aux button, beside joystick
  buttons->setWiring(0, PIN_BUTTON1);
  buttons->setTiming(0, 0, 500);
  buttons->setHandlerShortPress(0, [ui, buzzer]() {
    if(ui->persistence->settings.optionalFeatures.keyTone) buzzer->peepHigh();
    ui->closeMenu();
  });
  buttons->setHandlerLongPress(0, [ui, buzzer]() { 
    if(ui->persistence->settings.optionalFeatures.keyTone) buzzer->peepHigh();
    ui->shutdown(); 
  });

  // Begin handling button events
  buttons->start();

  // Joystick
  // ---------

  using Inputs::GPIOJoystick;
  GPIOJoystick *joystick = GPIOJoystick::getInstance();

  joystick->setWiringType(GPIOJoystick::WiringType::ACTIVE_LOW);

  joystick->setPin(GPIOJoystick::Direction::UP, JOYSTICK_UP);
  joystick->setPin(GPIOJoystick::Direction::RIGHT, JOYSTICK_RIGHT);
  joystick->setPin(GPIOJoystick::Direction::DOWN, JOYSTICK_DOWN);
  joystick->setPin(GPIOJoystick::Direction::LEFT, JOYSTICK_LEFT);
  joystick->setPin(GPIOJoystick::Direction::CENTER, JOYSTICK_PRESS);

  joystick->setHandler(GPIOJoystick::Direction::UP, [ui]() { ui->joystickRelativeUp(); });
  joystick->setHandler(GPIOJoystick::Direction::RIGHT, [ui]() { ui->joystickRelativeRight(); });
  joystick->setHandler(GPIOJoystick::Direction::DOWN, [ui]() { ui->joystickRelativeDown(); });
  joystick->setHandler(GPIOJoystick::Direction::LEFT, [ui]() { ui->joystickRelativeLeft(); });
  joystick->setHandler(GPIOJoystick::Direction::CENTER, [ui]() { ui->joystickCenter(); });

  joystick->start();

  // Keyboard
  // --------------------------

  Inputs::CardKB *cardKb = Inputs::CardKB::getInstance();
  cardKb->setHandlerChar([ui](char key) { ui->keyboard(key); });
  cardKb->setHandlerSpecial([ui](Inputs::SpecialKey key) { ui->keyboard(key); });
  cardKb->begin(&Wire1);
}
