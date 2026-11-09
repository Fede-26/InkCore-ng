#ifdef ENABLE_WIFI_INTERFACE

#include "./WifiInfoApplet.h"

#include "MyMesh.h"

#include "WiFi.h"

InkCore::WifiInfoApplet::WifiInfoApplet() : OSThread("Wifi Info")
{
    // Don't start running our thread just yet
    OSThread::disable();
}

void InkCore::WifiInfoApplet::onForeground()
{
    // Begin calling runOnce periodically
    OSThread::setIntervalFromNow(3 * 1000UL); // Every three seconds
    OSThread::enabled = true;
}

void InkCore::WifiInfoApplet::onBackground()
{
    OSThread::disable();
}

int32_t InkCore::WifiInfoApplet::runOnce()
{
    return OSThread::interval; // Same delay before next execution
}

void InkCore::WifiInfoApplet::onRender()
{
    // Applet name, in bar at top of our canvas
    drawHeader(STR_WIFIINFO);

    uint16_t infoHeight = height() - getHeaderHeight();
    int16_t top = getHeaderHeight();
    NodePrefs *prefs = the_mesh.getNodePrefs();

    // Decide whether we can fit medium font
    setFont(fontMedium);
    bool squish = false;
    if (infoHeight < 3 * getLineHeight()) {
        setFont(fontSmall);
        squish = true;
    }

    // Titles, left side
    // ------------------

    const char *strState = STR_STATE;
    const char *strSsid = STR_WIFISSID;
    const char *strIp = STR_WIFIIP;

    const uint16_t wStrState = getUTF8Width(strState);
    const uint16_t wStrSsid = getUTF8Width(strSsid);
    const uint16_t wStrIp = getUTF8Width(strIp);

    uint16_t wTitle = 0;
    wTitle = max(wTitle, wStrState);
    if (prefs->wifi_enabled) {
        wTitle = max(wTitle, wStrSsid);
        wTitle = max(wTitle, wStrIp);
    }

    const uint16_t lh = getLineHeight();
    const uint16_t xPad = lh / 3;
    const uint16_t yPad = squish ? 0 : lh / 4; // Pack lines closer together if we don't have much room
    const uint16_t ySp = lh + yPad;            // Y Spacing

    printAt(0, top + yPad, strState);

    if (prefs->wifi_enabled) {
        printAt(0, top + yPad + (1 * ySp), strSsid);
        printAt(0, top + yPad + (2 * ySp), strIp);
    }

    // Draw a dashed divider between title and value section
    // ------------------------------------------------------

    const int16_t xDiv = wTitle + xPad;
    for (int16_t y = top + 3; y < Y(1.0); ++y) { // Manual padding at top, in case squash
        if (!(y % 5))
            drawPixel(xDiv, y, BLACK); // Every fifth pixel
    }

    // Print info on right
    // -------------------

    const int16_t xInfo = xDiv + (2 * xPad);

    // Status
    if (!prefs->wifi_enabled)
        printAt(xInfo, top + yPad, STR_WIFIDISABLED);
    else if (WiFi.isConnected())
        printAt(xInfo, top + yPad, STR_WIFICONNECTED);
    else
        printAt(xInfo, top + yPad, STR_WIFIDISCONNECTED);

    if (WiFi.isConnected()) {
        // Network name
        printAt(xInfo, top + yPad + (1 * ySp), prefs->getWifiSSID());

        // IP Address
        IPAddress ip = WiFi.localIP();
        printWrapped(xInfo, top + yPad + (2 * ySp), width() - xInfo, ip.toString().c_str(), ".:");

        // Note: IP address may wrap lines if screen is narrow
    }
}

#endif