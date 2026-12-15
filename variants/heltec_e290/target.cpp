#include "target.h"
#include <Arduino.h>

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

#include "Inputs/TwoButton.h"
#include "EInk/DEPG0290BNS800.h"
#include "Fonts/NotoUniMoji16px.h"

#include "Inputs/CardKB.h"

HeltecE290Board board;

#if defined(P_LORA_SCLK)
  static SPIClass spi(FSPI);
  RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY, spi);
#else
  RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY);
#endif

WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);

SensorManager sensors;

#ifdef DISPLAY_CLASS
DISPLAY_CLASS display(&board.periph_power);
MomentaryButton user_btn(PIN_USER_BTN, 1000, true);
UITask ui_task(&board, &display);
#endif

bool radio_init() {
  fallback_clock.begin();
  rtc_clock.begin(Wire);

#if defined(P_LORA_SCLK)
  return radio.std_init(&spi);
#else
  return radio.std_init();
#endif
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng); // create new random identity
}

void inkcore_init(MultiSerialInterface *interfaceManager) {
  using namespace InkCore;

  // Connect display to power
  // ------------------------------
  pinMode(PIN_VEXT_EN, OUTPUT);
  digitalWrite(PIN_VEXT_EN, PIN_VEXT_EN_ACTIVE);
  delay(1000); // Wait for power to stabilize

  // SPI
  // -----------------------------

  // Display is connected to HSPI
  SPIClass *hspi = new SPIClass(HSPI);
  hspi->begin(PIN_DISPLAY_SCLK, -1, PIN_DISPLAY_MOSI, PIN_DISPLAY_CS); // Complains about unspecified MISO pin, but works just fine

  // E-Ink Driver
  // -----------------------------
  Drivers::EInk *driver = new Drivers::DEPG0290BNS800;
  driver->begin(hspi, PIN_DISPLAY_DC, PIN_DISPLAY_CS, PIN_DISPLAY_BUSY, PIN_DISPLAY_RST);

  // UI
  // ----------------------------
  UI *ui = UI::getInstance();

  // Set the E-Ink driver
  ui->setDriver(driver);

  // Set how many FAST updates per FULL update
  // Set how unhealthy additional FAST updates beyond this number are
  ui->setDisplayResilience(7, 1.5);

  // Pass MeshCore's interfaces, from main.cpp
  ui->setSerialInterfaces(interfaceManager);

  // Select fonts
  Applet::fontHuge = AppletFont(u8g2_font_logisoso58_tr, 29, 58);
  Applet::fontLarge = AppletFont(u8g2_font_helvR18_te, 8, 28);
  Applet::fontMedium = AppletFont(NotoUniMoji16px, 5, 16);
  Applet::fontSmall = AppletFont(u8g2_font_helvR08_te, 4, 14);

  // Customize default settings
  ui->persistence->settings.userTiles.maxCount = 2; // How many tiles can the display handle?
  ui->persistence->settings.rotation = 1;           // 90 degrees clockwise
  ui->persistence->settings.userTiles.count = 1;    // One tile only by default, keep things simple for new users
  ui->persistence->settings.optionalMenuItems.nextTile = false; // Aux button controls this instead
  ui->persistence->settings.optionalMenuItems.gps = true; // In case user adds a GPS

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
  ui->addApplet(STR_APPLET_GPSINFO, new InkCore::GPSInfoApplet, false, false); // Disabled by default
  ui->addApplet(STR_APPLET_GPSEXTINFO, new InkCore::GPSExtendedInfoApplet, false, false);
  ui->addApplet(STR_APPLET_NOISEFLOOR, new InkCore::NoiseFloorApplet, true, false);
  ui->addApplet(STR_APPLET_BATTERYPERCENT, new InkCore::BatteryPercentApplet, false, false);
  ui->addApplet(STR_APPLET_CLOCK, new InkCore::ClockApplet, false, false);

  // Start running the InkCore UI
  ui->begin();

  // Buttons
  // --------------------------

  Inputs::TwoButton *buttons = Inputs::TwoButton::getInstance(); // Shared NicheGraphics component

  // #0: Main User Button
  buttons->setWiring(0, PIN_USER_BTN);
  buttons->setHandlerShortPress(0, [ui]() { ui->shortpress(); });
  buttons->setHandlerLongPress(0, [ui]() { ui->longpress(); });

  // #1: Aux Button
  buttons->setWiring(1, PIN_AUX_BTN);
  buttons->setHandlerShortPress(1, [ui]() { ui->nextTile(); });

  // Begin handling button events
  buttons->start();

  // Keyboard
  // --------------------------

  Inputs::CardKB *cardKb = Inputs::CardKB::getInstance();
  cardKb->setHandlerChar([ui](char key) { ui->keyboard(key); });
  cardKb->setHandlerSpecial([ui](Inputs::SpecialKey key) { ui->keyboard(key); });
  cardKb->begin(&Wire);
}
