#include "CardKB.h"

#include "MyMesh.h"

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

const uint8_t CARDKB_ADDR(0x5F); // Define the I2C address of CardKB
const uint8_t queueSize = 10;
const uint32_t rateMs = 50;

TaskHandle_t task = NULL;
QueueHandle_t queue = NULL;

TwoWire *wire = nullptr;

// Runs in its own FreeRTOS task
void pollInput(void *)
{
    while (true) {
        wire->requestFrom(CARDKB_ADDR, 1); // Request 1 byte from the slave device.
        while (wire->available())          // If received data is detected.
        {
            char c = wire->read(); // Store the received data.
            if (c != 0) {
                xQueueSend(queue, &c, 0);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(rateMs));
    }
}

// Get access to (or create) the singleton instance of this class
InkCore::Inputs::CardKB *InkCore::Inputs::CardKB::getInstance()
{
    // Instantiate the class the first time this method is called
    static CardKB *const singletonInstance = new CardKB;

    return singletonInstance;
}

InkCore::Inputs::CardKB::CardKB() : OSThread("CardKB")
{
    // Don't start calling runOnce until begin()
    OSThread::disable();
}

void InkCore::Inputs::CardKB::begin(TwoWire *w)
{
    wire = w;      // Store the TwoWire instance
    wire->begin(); // Probably already started by EnvironmentSensorManager, but doesn't hurt to call begin again

    // Get priority of main task
    // Our keyboard thread needs to match this priority, otherwise it gets buried on NRF52 and doesn't run often enough
    UBaseType_t priority = uxTaskPriorityGet(NULL);

    // Setup the keyboard task, and queue to pass items back to this thread
    queue = xQueueCreate(queueSize, sizeof(uint8_t));
    xTaskCreate(pollInput, "CardKB", 2048, NULL, priority, &task);

    // Begin running the OSThread periodically
    OSThread::setInterval(rateMs);
    OSThread::enabled = true;
}

// Callback for a printable character
void InkCore::Inputs::CardKB::setHandlerChar(std::function<void(char)> onChar)
{
    this->onChar = onChar;
}

// Callback for a special key, e.g. arrows, backspace etc
void InkCore::Inputs::CardKB::setHandlerSpecial(std::function<void(SpecialKey)> onSpecial)
{
    this->onSpecial = onSpecial;
}

// Runs periodically in the main FreeRTOS thread
int32_t InkCore::Inputs::CardKB::runOnce()
{
    uint8_t keycode = 0;
    while (xQueueReceive(queue, &keycode, 0)) {
        // If keycode is a printable ASCII char
        if (keycode >= 0x20 && keycode <= 0x7E) {
            onChar((char)keycode);
        } else { // Special keys
            // Codes from https://docs.m5stack.com/en/unit/cardkb
            switch (keycode) {
            case 0x1B:
                onSpecial(SpecialKey::ESCAPE);
                break;
            case 0x08:
                onSpecial(SpecialKey::BACKSPACE);
                break;
            case 0xB5:
                onSpecial(SpecialKey::UP);
                break;
            case 0x09:
                onSpecial(SpecialKey::TAB);
                break;
            case 0xB6:
                onSpecial(SpecialKey::DOWN);
                break;
            case 0x0D:
                onSpecial(SpecialKey::ENTER);
                break;
            case 0xB4:
                onSpecial(SpecialKey::LEFT);
                break;
            case 0xB7:
                onSpecial(SpecialKey::RIGHT);
                break;
            default:
                MESH_DEBUG_PRINTLN("CardKB: special key not implemented");
            }
        }
    }

    return OSThread::interval;
}
