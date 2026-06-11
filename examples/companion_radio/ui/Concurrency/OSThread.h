/*

    Pseudo threading layer

    Built on top of ivanseidel/ArduinoThread.
    Originally authored by geeksville as part of the Meshtastic firmware.

*/

#pragma once

#include "Thread.h"
#include "ThreadController.h"

namespace InkCore
{

#define RUN_SAME -1

class OSThread : public Thread
{

  public:
    OSThread(const char *name, uint32_t period = 0);
    virtual ~OSThread();
    static void loop(); // Call from main arduino loop() to service all threads

    virtual bool shouldRun(unsigned long time);
    virtual int32_t disable();
    void setIntervalFromNow(unsigned long _interval); // Schedule next execution in x msecs, starting from the current time

  protected:
    // The method that will be called each time our thread gets a chance to run
    // Returns desired period for next invocation (or RUN_SAME for no change)
    virtual int32_t runOnce() = 0;

    // Do not override this
    virtual void run();

  private:
    static ThreadController *getController(); // Access the main controller singleton

    static const OSThread *currentThread; // For debug printing only (might be null)
    static bool showDisabled;             // Show debugging info for disabled threads
    static bool showRun;                  // Show debugging info for threads when we run them
    static bool showWaiting;              // Show debugging info for threads we decide not to run;
};

} // namespace InkCore