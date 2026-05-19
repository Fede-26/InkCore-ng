/* Message persistence is mothballed

#include "./MessageStore.h"

#include "DataStore.h"
#include "helpers/IdentityStore.h" // For FILESYSTEM type macro

#include <Arduino.h>
#include <Mesh.h> // For debug logging
#include <assert.h>

// Hard limits on how much message data to write to flash
// Avoid filling the storage if something goes wrong
// Normal usage should be well below this size
constexpr uint8_t MAX_MESSAGES_SAVED = 10;
constexpr uint32_t MAX_MESSAGE_SIZE = 250;

extern DataStore store; // Meshcore's fs ops class

InkCore::MessageStore::MessageStore(const std::string &label)
{
    filename = "";
    filename += "/InkCore";
    filename += "/";
    filename += label;
    filename += ".msgs";
}

// Write the contents of the MessageStore::messages object to flash
void InkCore::MessageStore::saveToFlash()
{
    assert(!filename.empty());

    // Get the fs object from MeshCore's DataStore class
    FILESYSTEM *fs = store.getPrimaryFS();

    // Make the directory, if doesn't already exist
    // This is the same directory accessed by FlashData.h
    fs->mkdir("/InkCore");

    // Open or create the file
    auto f = store.openWrite(fs, filename.c_str());

    MESH_DEBUG_PRINTLN("Saving messages in %s", filename.c_str());

    // 1st byte: how many messages will be written to store
    f.write(messages.size());

    // For each message
    for (uint8_t i = 0; i < messages.size() && i < MAX_MESSAGES_SAVED; i++) {
        Message &m = messages.at(i);
        f.write(reinterpret_cast<const uint8_t *>(&m.timestamp), sizeof(m.timestamp)); // Write timestamp. 4 bytes
        f.write(reinterpret_cast<const uint8_t *>(m.name.c_str()), min(MAX_MESSAGE_SIZE, m.text.size()));    // Write sender name
        f.write("");                                                                                         // Append null term
        f.write(reinterpret_cast<const uint8_t *>(m.channel.c_str()), min(MAX_MESSAGE_SIZE, m.text.size())); // Write channel name
        f.write("");                                                                                         // Append null term
        f.write(reinterpret_cast<const uint8_t *>(m.text.c_str()), min(MAX_MESSAGE_SIZE, m.text.size()));    // Write message text
        f.write("");                                                                                         // Append null term
        MESH_DEBUG_PRINTLN("Wrote message %u, length %u, text \"%s\"", static_cast<uint32_t>(i),
                           min(MAX_MESSAGE_SIZE, m.text.size()), m.text.c_str());
    }

    f.close();
}

// Attempt to load the previous contents of the MessageStore:message deque from flash.
// Filename is controlled by the "label" parameter
// Takes the firmware's SPI lock during FS operations. Implemented for consistency, but only relevant when using SD card.
void InkCore::MessageStore::loadFromFlash()
{
    // Hopefully redundant. Initial intention is to only load / save once per boot.
    messages.clear();

    // Get the fs object from MeshCore's DataStore class
    FILESYSTEM *fs = store.getPrimaryFS();

    // Check that the file *does* actually exist
    if (fs->exists(filename.c_str())) {
        MESH_DEBUG_PRINTLN("WARN: '%s' not found", filename.c_str());
        return;
    }

    // Check that the file *does* actually exist
    if (fs->exists(filename.c_str())) {
        MESH_DEBUG_PRINTLN("'%s' not found.", filename.c_str());
        return;
    }

    // Open the file
    auto f = fs->open(filename.c_str(), FILE_O_READ);

    if (f.size() == 0) {
        MESH_DEBUG_PRINTLN("%s is empty", filename.c_str());
        f.close();
        return;
    }

    // If opened, start reading
    if (f) {
        MESH_DEBUG_PRINTLN("Loading threaded messages '%s'", filename.c_str());

        // First byte: how many messages are in the flash store
        uint8_t flashMessageCount = 0;
        f.readBytes(reinterpret_cast<char *>(&flashMessageCount), 1);
        MESH_DEBUG_PRINTLN("Messages available: %u", static_cast<uint32_t>(flashMessageCount));

        // For each message
        for (uint8_t i = 0; i < flashMessageCount && i < MAX_MESSAGES_SAVED; i++) {
            Message m;

            // Read meta data (fixed width)
            f.readBytes(reinterpret_cast<char *>(&m.timestamp), sizeof(m.timestamp));

            // Read characters until we find a null term

            // name
            {
                char c;
                while (m.name.size() < MAX_MESSAGE_SIZE) { // TODO: max name size
                    f.readBytes(&c, 1);
                    if (c != '\0')
                        m.name += c;
                    else
                        break;
                }
            }

            // channel
            {
                char c;
                while (m.channel.size() < MAX_MESSAGE_SIZE) { // TODO: max channel size
                    f.readBytes(&c, 1);
                    if (c != '\0')
                        m.channel += c;
                    else
                        break;
                }
            }

            // text
            {
                char c;
                while (m.channel.size() < MAX_MESSAGE_SIZE) { // TODO: max text size
                    f.readBytes(&c, 1);
                    if (c != '\0')
                        m.text += c;
                    else
                        break;
                }
            }

            // Store in RAM
            messages.push_back(m);

            MESH_DEBUG_PRINTLN("#%u, timestamp=%u, sender=%s, channel=%s, text=\"%s\"", static_cast<uint32_t>(i), m.timestamp,
                               m.name.c_str(), m.channel.c_str(), m.text.c_str());
        }

        f.close();
    } else {
        MESH_DEBUG_PRINTLN("ERROR: MessageStore could not load  %s", filename.c_str());
    }

    return;
}

*/