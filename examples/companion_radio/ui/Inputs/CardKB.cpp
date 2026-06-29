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

// Runs in its own FreeRTOS task
void pollInput(void *)
{
    while (true) {
        Wire.requestFrom(CARDKB_ADDR, 1); // Request 1 byte from the slave device.
        while (Wire.available())          // If received data is detected.
        {
            char c = Wire.read(); // Store the received data.
            if (c != 0) {
                xQueueSend(queue, &c, 0);
            }
        }
        vTaskDelay(rateMs * portTICK_PERIOD_MS);
    }
}

// Get access to (or create) the singleton instance of this class
InkCore::Inputs::CardKB *InkCore::Inputs::CardKB::getInstance()
{
    // Instantiate the class the first time this method is called
    static CardKB *const singletonInstance = new CardKB;

    return singletonInstance;
}

InkCore::Inputs::CardKB::CardKB() : OSThread("CardKB") {}

void InkCore::Inputs::CardKB::begin()
{
    Wire.begin();

    queue = xQueueCreate(queueSize, sizeof(uint8_t));
    xTaskCreate(pollInput, "CardKB", 2048, NULL, tskIDLE_PRIORITY, &task);

    setInterval(rateMs);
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
