/*

    Customization data added after build by patching the firmware binaries

*/

#pragma once

#include <Arduino.h>

bool isPatched();
int32_t getCustomMapLatitude();   // Divide by 1E6 for float val
int32_t getCustomMapLongitude();  // Divider by 1E6 for float val
int32_t getCustomMapSize();       // In meters
const uint8_t *getCustomMapXBM(); // XBM bytes, black and white, max 290px x 290px