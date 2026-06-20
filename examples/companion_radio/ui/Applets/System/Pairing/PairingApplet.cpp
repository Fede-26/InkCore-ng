#include "./PairingApplet.h"

void InkCore::PairingApplet::onRender()
{
    // Header
    setFont(fontLarge);
    printAt(X(0.5), Y(0.25), STR_BLUETOOTH, CENTER, BOTTOM);
    setFont(fontMedium);
    printAt(X(0.5), Y(0.25), STR_BLUETOOTH_ENTERCODE, CENTER, TOP);

    // Passkey
    setFont(fontLarge);
    printThick(X(0.5), Y(0.5), passKey.substr(0, 3) + " " + passKey.substr(3), 3, 2);

    // Device's bluetooth name, if it will fit
    setFont(fontMedium);
    std::string name = STR_NAME ": " + deviceName;
    if (getTextWidth(name) > width()) // Too wide, try without the leading "Name: "
        name = deviceName;
    if (getTextWidth(name) < width()) // Does it fit?
        printAt(X(0.5), Y(0.75), name, CENTER, MIDDLE);
}

void InkCore::PairingApplet::onForeground()
{
    // Prevent most other applets from requesting update, and skip their rendering entirely
    // Another system applet with a higher precedence can potentially ignore this
    SystemApplet::lockRendering = true;
    SystemApplet::lockRequests = true;
}
void InkCore::PairingApplet::onBackground()
{
    // Allow normal update behavior to resume
    SystemApplet::lockRendering = false;
    SystemApplet::lockRequests = false;

    // Need to force an update, as a polite request wouldn't be honored, seeing how we are now in the background
    // Usually, onBackground is followed by another applet's onForeground (which requests update), but not in this case
    ui->forceUpdate(EInk::UpdateTypes::FULL);
}

void InkCore::PairingApplet::onBLEPairing(std::string deviceName, std::string passKey)
{
    // Store the passkey for rendering
    this->deviceName = deviceName;
    this->passKey = passKey;

    // Show pairing screen
    bringToForeground();
}

void InkCore::PairingApplet::onBLEConnect()
{
    if (isForeground())
        sendToBackground();
}

void InkCore::PairingApplet::onBLEDisconnect()
{
    if (isForeground())
        sendToBackground();
}