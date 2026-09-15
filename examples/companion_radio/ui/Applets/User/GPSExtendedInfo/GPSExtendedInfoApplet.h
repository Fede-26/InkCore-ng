/*

    Displays extended information about the position and GPS.

*/

#pragma once

#include "Applet.h"

#include "Concurrency/OSThread.h"

#include "target.h"

namespace InkCore
{

class GPSExtendedInfoApplet : public Applet, public OSThread
{
  public:
    GPSExtendedInfoApplet();
    void onRender() override;
    void onForeground() override;
    void onBackground() override;

  private:
    int32_t runOnce() override;

    // Draw one label + value block, advancing y past it
    void printBlock(int16_t &y, const AppletFont &fontValue, const char *label, const std::string &value);

    // How far the value is indented beneath its label
    uint16_t valueIndent();

    // Largest value font which fits this tile, both down it and across it
    AppletFont chooseValueFont(const std::string &plusCode, const std::string &locator);

    bool hadFix = false;  // Whether the GPS had a fix when runOnce last ran
    double prevLat = 0;   // Latitude when the display was last updated
    double prevLon = 0;   // Longitude when the display was last updated
    uint32_t updatedAtMs = 0; // millis() when we last asked the display to update

    LocationProvider *lp; // For accessing GPS info
};

} // namespace InkCore