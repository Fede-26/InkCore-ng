/*
 *
 *  Driver for M5Stack's CardKB
 *  https://shop.m5stack.com/products/cardkb-mini-keyboard-programmable-unit-v1-1-mega8a
 *
 */

#pragma once

#include "Concurrency/OSThread.h"
#include "Inputs/SpecialKeys.h"

#include <Wire.h>
#include <functional>

namespace InkCore::Inputs
{

class CardKB : public OSThread
{
  public:
    static CardKB *getInstance(); // Create or get the singleton instance
    void begin(TwoWire *w);
    void setHandlerChar(std::function<void(char)> onChar);             // Handler for printable ASCII chars
    void setHandlerSpecial(std::function<void(SpecialKey)> onSpecial); // Handler for special buttons e.g. arrows, enter, etc

  private:
    CardKB(); // Private, to force use of getInstance
    int32_t runOnce() override;

    std::function<void(char)> onChar = [](char c) {};
    std::function<void(SpecialKey)> onSpecial = [](SpecialKey k) {};
};

} // namespace InkCore::Inputs