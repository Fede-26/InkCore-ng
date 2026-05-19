/*

We hold a few recent messages, for features like the threaded message applet.
This class contains a struct for storing those messages,
and methods for serializing them to flash.

*/

/* Message persistence is mothballed

#pragma once

#include <deque>
#include <string>

namespace InkCore
{

class MessageStore
{
  public:
    // A stored message
    struct Message {
        uint32_t timestamp; // Epoch seconds
        std::string name;
        std::string channel;
        std::string text;
    };

    MessageStore() = delete;
    explicit MessageStore(const std::string &label); // Label determines filename in flash

    void saveToFlash();
    void loadFromFlash();

    std::deque<Message> messages; // Interact with this object!

  private:
    std::string filename;
};

} // namespace InkCore
*/