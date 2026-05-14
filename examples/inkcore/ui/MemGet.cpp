#include "MemGet.h"

#ifdef STM32_PLATFORM
#include <malloc.h>
#endif

MemGet memGet;

/**
 * Returns the amount of free heap memory in bytes.
 * @return uint32_t The amount of free heap memory in bytes.
 */
uint32_t MemGet::getFreeHeap()
{
#ifdef ESP32
    return ESP.getFreeHeap();
#elif defined(NRF52_PLATFORM)
    return dbgHeapFree();
#elif defined(RP2040_PLATFORM)
    return rp2040.getFreeHeap();
#elif defined(STM32_PLATFORM)
    struct mallinfo m = mallinfo();
    return m.fordblks; // Total free space (bytes)
#else
    // this platform does not have heap management function implemented
    return UINT32_MAX;
#endif
}

/**
 * Returns the size of the heap memory in bytes.
 * @return uint32_t The size of the heap memory in bytes.
 */
uint32_t MemGet::getHeapSize()
{
#ifdef ESP32
    return ESP.getHeapSize();
#elif defined(NRF52_PLATFORM)
    return dbgHeapTotal();
#elif defined(RP2040_PLATFORM)
    return rp2040.getTotalHeap();
#elif defined(STM32_PLATFORM)
    struct mallinfo m = mallinfo();
    return m.arena; // Non-mmapped space allocated (bytes)
#else
    // this platform does not have heap management function implemented
    return UINT32_MAX;
#endif
}

/**
 * Returns the amount of free psram memory in bytes.
 *
 * @return The amount of free psram memory in bytes.
 */
uint32_t MemGet::getFreePsram()
{
#ifdef ESP32
    return ESP.getFreePsram();
#elif defined(ARCH_PORTDUINO)
    return 4194252;
#else
    return 0;
#endif
}

/**
 * @brief Returns the size of the PSRAM memory.
 *
 * @return uint32_t The size of the PSRAM memory.
 */
uint32_t MemGet::getPsramSize()
{
#ifdef ESP32
    return ESP.getPsramSize();
#elif defined(ARCH_PORTDUINO)
    return 4194252;
#else
    return 0;
#endif
}