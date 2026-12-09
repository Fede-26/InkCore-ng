/*

    Base class for InkCore applets
    Must be overridden

    An applet is one "program" which may show info on the display.

*/

#pragma once

#include <U8G2GFX.h> // Drawing lib
#include <string>

#include "Localization/Localization.h"

#include "./AppletFont.h"
#include "./EInk/EInk.h"
#include "./Persistence.h"
#include "./SignalStrength.h"
#include "./Tile.h"
#include "./UI.h"

namespace InkCore
{

using Drivers::EInk;
using std::to_string;

class Applet : public U8G2GFX
{
  public:
    // Which edge Applet::printAt will place on the Y parameter
    enum VerticalAlignment : uint8_t {
        TOP,
        MIDDLE,
        BOTTOM,
    };

    // Which edge Applet::printAt will place on the X parameter
    enum HorizontalAlignment : uint8_t {
        LEFT,
        RIGHT,
        CENTER,
    };

    Applet();

    void setTile(Tile *t); // Should only be called via Tile::setApplet
    Tile *getTile();       // Tile with which this applet is linked

    // Rendering

    void render();                                   // Draw the applet
    bool wantsToRender();                            // Check whether applet wants to render
    bool wantsToAutoshow();                          // Check whether applet wants to become foreground
    virtual bool wantsBatteryIcon() { return true; } // Check whether applet tolerates battery icon drawn overtop
    virtual bool wantsQueueIcon() { return true; }   // Check whether applet tolerates message queue icon drawn overotp
    EInk::UpdateTypes wantsUpdateType();             // Check which display update type the applet would prefer
    void updateDimensions();                         // Get current size from tile
    void resetDrawingSpace();                        // Makes sure every render starts with same parameters
    void clearFlags();                               // Reset requestUpdate, requestAutoshow, etc

    // State of the applet

    void activate();          // Begin running
    void deactivate();        // Stop running
    void bringToForeground(); // Show
    void sendToBackground();  // Hide
    bool isActive();
    bool isForeground();

    // Event handlers

    virtual void onRender() = 0; // All drawing happens here
    virtual void onActivate() {}
    virtual void onDeactivate() {}
    virtual void onForeground() {}
    virtual void onBackground() {}
    virtual void onShutdown() {}

    virtual void onPacket(mesh::Packet *packet) {}

    virtual void onAdvert(ContactInfo &contact) {}
    virtual void onNearbyRepeater(ContactInfo &contact) {}
    virtual void onOfflineQueueChange(uint32_t queueLength) {}
    virtual void onBLEPairing(std::string deviceName, std::string passKey) {}
    virtual void onBLEConnect() {}
    virtual void onBLEDisconnect() {}
    virtual void onContactMessage(const ContactInfo &from, mesh::Packet *pkt, uint32_t sender_timestamp, const char *text) {}
    virtual void onChannelMessage(const mesh::GroupChannel &channel, mesh::Packet *pkt, uint32_t timestamp, std::string sender,
                                  std::string text)
    {
    }
    virtual void onSendChannelMessage(uint32_t timestamp, mesh::GroupChannel &channel, const char *sender_name, std::string text)
    {
    }

    /* -- Notification are mothballed --
    // virtual bool approveNotification(Notification &n); // Allow an applet to veto a notification
    */
    uint16_t getHeaderHeight(); // How tall the "standard" applet header is

    // The general purpose fonts, used by all applets
    static AppletFont fontSmall;
    static AppletFont fontMedium;
    static AppletFont fontLarge;
    static AppletFont fontHuge;

    const char *name = nullptr; // Shown in applet selection menu. Also used as an identifier by InkCore::getSystemApplet

  protected:
    void drawPixel(int16_t x, int16_t y, uint16_t color) override; // Place a single pixel. All drawing output passes through here

    void requestUpdate(EInk::UpdateTypes type = EInk::UpdateTypes::UNSPECIFIED); // Ask WindowManager to schedule a display update
    void requestAutoshow();                                                      // Ask for applet to be moved to foreground

    uint16_t X(float f);                                                      // Map applet width, mapped from 0 to 1.0
    uint16_t Y(float f);                                                      // Map applet height, mapped from 0 to 1.0
    void setCrop(int16_t left, int16_t top, uint16_t width, uint16_t height); // Ignore pixels drawn outside a certain region
    void resetCrop();                                                         // Removes setCrop()

    // Text

    void setFont(AppletFont font);
    uint16_t getLineHeight();
    uint16_t getTextWidth(const std::string &text);
    uint16_t getTextWidth(const char *text);
    uint32_t getWrappedTextHeight(int16_t left, uint16_t width, const std::string &text); // Result of printWrapped
    void printAt(int16_t x, int16_t y, const char *text, HorizontalAlignment ha = LEFT, VerticalAlignment va = TOP);
    void printAt(int16_t x, int16_t y, const std::string &text, HorizontalAlignment ha = LEFT, VerticalAlignment va = TOP);
    void printThick(int16_t xCenter, int16_t yCenter, const std::string &text, uint8_t thicknessX,
                    uint8_t thicknessY); // Faux bold
    void printWrapped(int16_t left, int16_t top, uint16_t width, const std::string &text,
                      const std::string &delimiters = " \n"); // Per-word line wrapping
    void printRightWrapped(int16_t right, int16_t top, uint16_t width, const std::string &text,
                           const std::string &delimiters = " \n"); // Per-word line wrapping, aligned to right edge

    void hatchRegion(int16_t x, int16_t y, uint16_t w, uint16_t h, uint8_t spacing, Color color); // Fill with sparse lines
    void drawHeader(const std::string &text, bool fillBg = false); // Draw the standard applet header

    static constexpr float LOGO_ASPECT_RATIO = 5;                      // Width:Height for drawing the logo
    uint16_t getLogoWidth(uint16_t limitWidth, uint16_t limitHeight);  // Size logo to fit within region
    uint16_t getLogoHeight(uint16_t limitWidth, uint16_t limitHeight); // Size logo to fit within region
    void drawLogo(int16_t centerX, int16_t centerY, uint16_t width, uint16_t height,
                  Color color = BLACK); // Draw the InkCore logo

    // std::string hexifyNodeNum(NodeNum num);                    // Style as !0123abdc
    std::string getTimeString(uint32_t epochSeconds); // Human readable
    std::string getTimeString();                      // Current time, human readable
    uint32_t applyTimeZone(uint32_t epochSeconds);    // Convert time from UTC to our saved time zone
    uint16_t getActiveNodeCount();                    // Duration determined by user, in onscreen menu
    std::string localizeDistance(uint32_t meters);    // Human readable distance, imperial or metric
    std::string parse(const std::string &text);       // Handle text which might contain special chars
    // std::string parseShortName(meshtastic_NodeInfoLite *node); // Get the shortname, or a substitute if has unprintable chars
    bool isPrintable(const std::string &text); // Check for characters which the font can't print

    // Convenient references

    UI *ui = nullptr;
    Persistence::Settings *settings = nullptr;

  private:
    using U8G2GFX::setFont;     // Make sure derived classes use the AppletFont struct
    using U8G2GFX::setRotation; // Block setRotation calls. Rotation is handled globally by WindowManager.

    Tile *assignedTile = nullptr; // Rendered pixels are fed into a Tile object, which translates them, then passes to WM
    bool active = false;          // Has the user enabled this applet (at run-time)?
    bool foreground = false;      // Is the applet currently drawn on a tile?

    bool wantRender = false;   // In some situations, checked by WindowManager when updating, to skip unneeded redrawing.
    bool wantAutoshow = false; // Does the applet have new data it would like to display in foreground?
    Drivers::EInk::UpdateTypes wantUpdateType =
        Drivers::EInk::UpdateTypes::UNSPECIFIED; // Which update method we'd prefer when redrawing the display

    AppletFont currentFont = fontMedium;

    // As set by setCrop
    int16_t cropLeft = 0;
    int16_t cropTop = 0;
    uint16_t cropWidth = 0;
    uint16_t cropHeight = 0;
};

}; // namespace InkCore
