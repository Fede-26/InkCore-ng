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
#include "Inputs/CardKB.h"

#include "einkDetect.h"
#include "EInk/E0213A367.h"
#include "EInk/LCMEN2R13EFC1.h"

#include "Fonts/NotoUniMoji16px.h"

HeltecE213Board board;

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


  // Detect E-Ink Model
  // -------------------

  EInkDetectionResult displayModel = detectEInk();

  // SPI
  // -----------------------------

  // Display is connected to HSPI
  SPIClass *hspi = new SPIClass(HSPI);
  hspi->begin(DISP_SCLK, -1, DISP_MOSI, DISP_CS); // Complains about unspecified MISO pin, but works just fine

  // E-Ink Driver
  // -----------------------------

  Drivers::EInk *driver;

  if (displayModel == EInkDetectionResult::LCMEN213EFC1) // V1 (unmarked)
    driver = new Drivers::LCMEN213EFC1;
  else if (displayModel == EInkDetectionResult::E0213A367) // V1.1
    driver = new Drivers::E0213A367;

  driver->begin(hspi, DISP_DC, DISP_CS, DISP_BUSY, DISP_RST);

  // UI
  // ----------------------------
  UI *ui = UI::getInstance();

  // Set the E-Ink driver
  ui->setDriver(driver);

  // Set how many FAST updates per FULL update
  // Set how unhealthy additional FAST updates beyond this number are

  if (displayModel == EInkDetectionResult::LCMEN213EFC1) // V1.1 (unmarked)
    ui->setDisplayResilience(10, 1.5);
  else if (displayModel == EInkDetectionResult::E0213A367) // V1.1.1, V1.2
    ui->setDisplayResilience(15, 3);

  // Pass MeshCore's interfaces, from main.cpp
  ui->setSerialInterfaces(interfaceManager);

  // Select fonts
  Applet::fontHuge = AppletFont(u8g2_font_logisoso42_tr, 21, 42);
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
