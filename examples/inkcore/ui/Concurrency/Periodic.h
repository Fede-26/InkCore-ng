/*

    Periodically invoke a callback.
    Supports both legacy function pointers and modern callables.

    Extracted from the Meshtastic firmware. See OSThread.h

*/

#pragma once

#include <functional>
#include <utility>

#include "./OSThread.h"

namespace InkCore
{

class Periodic : public OSThread
{
  public:
    // callback returns the period for the next callback invocation (or 0 if we should no longer be called)
    Periodic(const char *name, int32_t (*cb)()) : OSThread(name), callback(cb) {}
    Periodic(const char *name, std::function<int32_t()> cb) : OSThread(name), callback(std::move(cb)) {}

  protected:
    int32_t runOnce() override { return callback ? callback() : 0; }

  private:
    std::function<int32_t()> callback;
};

} // namespace InkCore
