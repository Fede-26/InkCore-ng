/*

    Save settings / data to flash

*/

#pragma once

#include "DataStore.h"
#include "Mesh.h"                  // For debug logging
#include "helpers/IdentityStore.h" // For FILESYSTEM type macro

#include <string>

extern DataStore store; // Meshcore's fs ops class

namespace InkCore
{

template <typename T> class FlashData
{
  private:
    static std::string getFilename(const char *label)
    {
        std::string filename;
        filename += "/InkCore";
        filename += "/";
        filename += label;
        filename += ".data";

        return filename;
    }

    static uint32_t getHash(T *data)
    {
        uint32_t hash = 0;

        // Sum all bytes of the image buffer together
        for (uint32_t i = 0; i < sizeof(T); i++)
            hash ^= ((uint8_t *)data)[i] + 1;

        return hash;
    }

  public:
    static bool load(T *data, const char *label)
    {
        // Get the fs object from MeshCore's DataStore class
        FILESYSTEM *fs = store.getPrimaryFS();

        // Set false if we run into issues
        bool okay = true;

        // Get a filename based on the label
        std::string filename = getFilename(label);

        // Check that the file *does* actually exist
        if (!fs->exists(filename.c_str())) {
            MESH_DEBUG_PRINTLN("WARN: '%s' not found", filename.c_str());
            okay = false;
            return okay;
        }

        // Open the file
        auto f = store.openRead(fs, filename.c_str());

        // If opened, start reading
        if (f) {
            MESH_DEBUG_PRINTLN("Loading InkCore data '%s'", filename.c_str());

            // Create an object which will received data from flash
            // We read here first, so we can verify the checksum, without committing to overwriting the *data object
            // Allows us to retain any defaults that might be set after we declared *data, but before loading settings,
            // in case the flash values are corrupt
            T flashData;

            // Read the actual data
            f.readBytes((char *)&flashData, sizeof(T));

            // Read the hash
            uint32_t savedHash = 0;
            f.readBytes((char *)&savedHash, sizeof(savedHash));

            // Calculate hash of the loaded data, then compare with the saved hash
            // If hash looks good, copy the values to the main data object
            uint32_t calculatedHash = getHash(&flashData);
            if (savedHash != calculatedHash) {
                MESH_DEBUG_PRINTLN("WARN: '%s' is corrupt (hash mismatch). Using default values", filename.c_str());
                okay = false;
            } else
                *data = flashData;

            f.close();
        } else {
            MESH_DEBUG_PRINTLN("ERROR: Could not load %s", filename.c_str());
            okay = false;
        }

        return okay;
    }

    // Save module's custom data (settings?) to flash. Doesn't use protobufs
    static void save(T *data, const char *label)
    {
        // Get a filename based on the label
        std::string filename = getFilename(label);

        // Get the fs object from MeshCore's DataStore class
        FILESYSTEM *fs = store.getPrimaryFS();

        fs->mkdir("/InkCore");

        auto f = store.openWrite(fs, filename.c_str());

        MESH_DEBUG_PRINTLN("Saving %s", filename.c_str());

        // Calculate a hash of the data
        uint32_t hash = getHash(data);

        f.write((uint8_t *)data, sizeof(T));     // Write the actual data
        f.write((uint8_t *)&hash, sizeof(hash)); // Append the hash

        f.close();
    }
};

// Erase contents of the NicheGraphics data directory
inline void clearFlashData()
{
    // Get the fs object from MeshCore's DataStore class
    FILESYSTEM *fs = store.getPrimaryFS();

    File dir = fs->open("/InkCore"); // Open the directory
    File file = dir.openNextFile();  // Attempt to open the first file in the directory

    // While the directory still contains files
    while (file) {
        std::string path = "/InkCore/";
        path += file.name();
        MESH_DEBUG_PRINTLN("Erasing %s", path.c_str());
        file.close();
        store.removeFile(fs, path.c_str());

        file = dir.openNextFile();
    }
}

inline void listDir(std::string dirname, uint8_t levels)
{
    Serial.printf("Listing directory: %s\r\n", dirname.c_str());

    FILESYSTEM *fs = store.getPrimaryFS();

    File root = fs->open(dirname.c_str());
    if (!root) {
        Serial.println("- failed to open directory");
        return;
    }
    if (!root.isDirectory()) {
        Serial.println(" - not a directory");
        return;
    }

    File file = root.openNextFile();
    while (file) {
        if (file.isDirectory()) {
            Serial.print("  DIR : ");
            Serial.println(file.name());
        } else {
            Serial.print("  FILE: ");
            Serial.print(file.name());
            Serial.print("\tSIZE: ");
            Serial.println(file.size());
        }
        file = root.openNextFile();
    }
}

} // namespace InkCore