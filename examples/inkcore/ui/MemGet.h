/*

    Functions to get memory information.

    This file contains the implementation of MemGet class that provides functions to get
    information about free heap, heap size, free psram and psram size. If the platform
    does not have heap management function implemented, the functions return UINT32_MAX or 0.

    Extracted from the Meshtastic firmware

 */

#pragma once

#include <Arduino.h>

class MemGet
{
  public:
    uint32_t getFreeHeap();
    uint32_t getHeapSize();
    uint32_t getFreePsram();
    uint32_t getPsramSize();
};

extern MemGet memGet;
