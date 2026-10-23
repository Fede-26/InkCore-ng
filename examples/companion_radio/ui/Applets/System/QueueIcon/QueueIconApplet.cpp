#include "./QueueIconApplet.h"

InkCore::QueueIconApplet::QueueIconApplet() : OSThread("QueueIcon")
{
    // Timer disabled by default
    OSThread::disable();
}

void InkCore::QueueIconApplet::onForeground()
{
    // Applets can request that queue icon not be drawn
    // If this happens, QueueIconApplet is sent to background
    // When the applet no longer requests to hide the queue icon, it is brought back to foreground by WindowManager
    // Here we are deciding whether we actually want to be foreground
    // Not an ideal solution, but saves having to pass a bunch of information between WindowManager and Renderer

    if (queueLength == 0)
        sendToBackground();
}

void InkCore::QueueIconApplet::onOfflineQueueChange(uint32_t queueLength)
{
    this->queueLength = queueLength;

    // If need to show
    if (queueLength > 0 && !isForeground()) {
        // Schedule to come to foreground shortly
        // App doesn't *immediately* grab new messages
        // This prevents the icon briefly blinking every time we receive.
        OSThread::setIntervalFromNow(10 * 1000UL);
        OSThread::enabled = true;
    }

    // If need to hide
    else if (queueLength == 0 && isForeground()) {
        sendToBackground();
        ui->forceUpdate(); // Force update because renderer will ignore our request once we are background
    }
}

int32_t InkCore::QueueIconApplet::runOnce()
{
    // Check if we still need to show the icon
    // Phone may have grabbed the message and cleared the offline queue by now
    if (queueLength > 0 && !isForeground()) {
        bringToForeground();
        requestUpdate();
    }

    return OSThread::disable();
}

void InkCore::QueueIconApplet::onRender()
{
    // Need to fill background, seeing how we're drawing overtop another applet
    fillScreen(WHITE);

    // Envelope outline
    drawRect(paddingX,                // Left
             paddingY,                // Top
             X(1.0) - (2 * paddingX), // Width
             Y(1.0) - (2 * paddingY), // Height
             BLACK);

    // Envelope flap
    drawTriangle(paddingX, paddingY,                // Point 0
                 X(0.5), Y(0.5),                    // Point 1
                 X(1.0) - (2 * paddingX), paddingY, // Point 2
                 BLACK);
}
