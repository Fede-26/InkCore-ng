#include <Arduino.h>
#include "target.h"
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
#include "Frontlight.h"
#include "EInk/GDEY0154D67.h"
#include "Buzzer.h"

ThinknodeM5Board board;

#if defined(P_LORA_SCLK)
  static SPIClass spi;
  RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY, spi);
#else
  RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY);
#endif

WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock fallback_clock;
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
  MomentaryButton user_btn(PIN_USER_BTN, 1000, true);
  MomentaryButton backlight_btn(BACKLIGHT_BTN, 1000, true);

  UITask ui_task(&board, &display);
#endif

bool radio_init() {
  fallback_clock.begin();
  rtc_clock.begin(Wire);
  pinMode(P_LORA_EN, OUTPUT);
  digitalWrite(P_LORA_EN, HIGH);
  #if defined(P_LORA_SCLK)
  spi.begin(P_LORA_SCLK, P_LORA_MISO, P_LORA_MOSI);
  return radio.std_init(&spi);
#else
  return radio.std_init();
#endif
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng);  // create new random identity
}

void inkcore_init(MultiSerialInterface *interfaceManager) {
  using namespace InkCore;

  // SPI
  // -----------------------------

  // Display is connected to FSPI, according to MeshCore's GxEPD2 implementation
  SPIClass *fspi = new SPIClass(FSPI);
  fspi->begin(PIN_DISPLAY_SCLK, -1, PIN_DISPLAY_MOSI, PIN_DISPLAY_CS); // Complains about unspecified MISO pin, but works just fine


  // E-Ink Driver
  // -----------------------------
  Drivers::EInk *driver = new Drivers::GDEY0154D67;
  driver->begin(fspi, PIN_DISPLAY_DC, PIN_DISPLAY_CS, PIN_DISPLAY_BUSY, PIN_DISPLAY_RST);

  // UI
  // ----------------------------
  UI *ui = UI::getInstance();

  // Set the E-Ink driver
  ui->setDriver(driver);

  // Set how many FAST updates per FULL update
  // Set how unhealthy additional FAST updates beyond this number are
  ui->setDisplayResilience(10, 2);

  // Pass MeshCore's interfaces, from main.cpp
  ui->setSerialInterfaces(interfaceManager);

  // Select fonts
  Applet::fontHuge = AppletFont(u8g2_font_logisoso42_tr, 21, 42);
  Applet::fontLarge = AppletFont(u8g2_font_helvR18_te, 8, 28);
  // Applet::fontMedium = AppletFont(NotoUniMoji20px, 7, 20);
  Applet::fontMedium = AppletFont(NotoUniMoji16px, 5, 16);
  Applet::fontSmall = AppletFont(u8g2_font_helvR08_te, 4, 12);

  // Customize default settings
  ui->persistence->settings.userTiles.count = 1;
  ui->persistence->settings.userTiles.maxCount = 2;              // Two applets side-by-side
  ui->persistence->settings.optionalFeatures.batteryIcon = true; // Device definitely has a battery

  // Setup display frontlight controller
  // Note: button is attached further down
  Frontlight *frontlight = Frontlight::getInstance();
  frontlight->setPin(EXP_PIN_BACKLIGHT);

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

  // Elecrow diagram: https://www.elecrow.com/download/product/CIL12901M/ThinkNode-M1_User_Manual.pdf

  // #0: Main User Button
  // Labeled "Page Turn Button" by manual
  buttons->setWiring(0, PIN_USER_BTN);
  buttons->setTiming(0, 50, 500);
  buttons->setHandlerShortPress(0, [ui]() { ui->shortpress(); });
  buttons->setHandlerLongPress(0, [ui]() { ui->longpress(); });

  // #1: Aux Button
  // Labeled "Function Button" by manual
  // Frontlight for display
  Buzzer *buzzer = Buzzer::getInstance();
  buttons->setWiring(1, PIN_BUTTON2);
  buttons->setTiming(1, 50, 500); // 500ms before latch
  buttons->setHandlerDown(1, [frontlight]() { frontlight->peek(); });
  buttons->setHandlerLongPress(1, [ui, buzzer, frontlight]() {
    if(ui->persistence->settings.optionalFeatures.keyTone) buzzer->peepHigh();
    frontlight->latch();
  });
  buttons->setHandlerShortPress(1, [ui, buzzer, frontlight]() {
    if(ui->persistence->settings.optionalFeatures.keyTone) buzzer->peep();
    frontlight->off();
  });

  // Begin handling button events
  buttons->start();
}
