#include "Patcher.h"

#include "Mesh.h"

// This block of memory will be modified by the patcher tool
volatile const uint8_t blob[4 + 4 + 4 + 10952] = "INKCORE_PATCHER_MAGIC_STRING123";

// Get an int32_t val from the blob
// Used for post-build customization
int32_t getInt32(volatile const uint8_t *addr)
{
    // Having absolutely no luck wrangling pointers, so we'll just work with bytes manually
    volatile int32_t val = 0;
    for (uint8_t i = 0; i < 4; i++) {
        volatile int32_t byteval = pgm_read_byte(addr + i);
        val |= byteval << (i * 8);
    }

    return val;
}

// Has user customized the firmware post-build
bool isPatched()
{
    // Cache result
    // Only calc first time
    static bool done = false;
    static bool patched = false;
    if (!done) {
        // Compare first part of the string
        // Can't compare exact string, as it would share a string literal, which we're overwriting with the patch tool
        const char *match = "INKCORE_PATCHER_MAGIC";
        for (uint8_t i = 0; i < strlen(match); i++) {
            if (match[i] != blob[i]) {
                patched = true;
                break;
            }
        }
        done = true;
    }
    return patched;
}

// Post-build customization: v-center of basemap image
// Divide by 1E6 for float val
int32_t getCustomMapLatitude()
{
    return getInt32(&blob[0]);
}

// Post build customization: h-center of basemap image
// Divide by 1E6 for float value
int32_t getCustomMapLongitude()
{
    return getInt32(&blob[4]);
}

// Post build customization: width/height of basemap image
// Unit is meters
int32_t getCustomMapSize()
{
    return getInt32(&blob[8]);
}

// Post build customization: address of bitmap data for basemap image
const uint8_t *getCustomMapXBM()
{
    return const_cast<const uint8_t *>(blob + 12);
}