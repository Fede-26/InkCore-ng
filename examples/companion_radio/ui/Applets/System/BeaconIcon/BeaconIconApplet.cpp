#include "./BeaconIconApplet.h"

#include "GPSBeacon.h"

// Same flag either way, so the icon doesn't change shape when the fix comes and goes
// Solid: we have a position to send. Hollow: armed, but the GPS isn't giving us one
static const char *ICON_READY = "⚑";
static const char *ICON_WAITING = "⚐";

void InkCore::BeaconIconApplet::onRender()
{
    // Need to fill background, seeing how we're drawing overtop another applet
    fillScreen(WHITE);

    setFont(fontMedium);
    printAt(X(0.5), Y(0.5), GPSBeacon::getInstance()->isReady() ? ICON_READY : ICON_WAITING, CENTER, MIDDLE);
}
