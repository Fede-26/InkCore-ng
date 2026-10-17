#include "./OSThread.h"

#include "MemGet.h"
#include "Mesh.h" // For MESH_DEBUG_PRINTLN

#include <assert.h>

namespace InkCore
{

// Debugging tools
const OSThread *OSThread::currentThread; // For debug printing only (might be null)
bool OSThread::showDisabled = false;     // Show debugging info for disabled threads
bool OSThread::showRun = false;          // Show debugging info for threads when we run them
bool OSThread::showWaiting = false;      // Show debugging info for threads we decide not to run;

ThreadController *OSThread::getController()
{
    // Create the singleton instance of the controller, if not yet done
    static ThreadController *instance = nullptr;
    if (!instance) {
        instance = new ThreadController;
        instance->ThreadName = "OSThreadController";
    }

    return instance;
}

OSThread::OSThread(const char *_name, uint32_t period) : Thread(NULL, period)
{
#ifdef MESH_DEBUG
    uint32_t threadCount = getController()->size();
    if (threadCount == MAX_THREADS)
        MESH_DEBUG_PRINTLN("ERROR: Too many OSThreads");
    else
        MESH_DEBUG_PRINTLN("OSThread Count: %u, Name: %s", threadCount, _name);
#endif

    // Set own name
    ThreadName = _name;

    // Add this thread to the controller
    bool added = getController()->add(this);
    assert(added);
}

OSThread::~OSThread()
{
    getController()->remove(this);
}

void OSThread::setIntervalFromNow(unsigned long _interval)
{
    // Save interval
    interval = _interval;

    // Cache the next run based on the last_run
    _cached_next_run = millis() + interval;
}

bool OSThread::shouldRun(unsigned long time)
{
    bool r = Thread::shouldRun(time);

    if (showRun && r) {
        MESH_DEBUG_PRINTLN("Thread %s: run", ThreadName.c_str());
    }

    if (showWaiting && enabled && !r) {
        MESH_DEBUG_PRINTLN("Thread %s: wait %lu", ThreadName.c_str(), interval);
    }

    if (showDisabled && !enabled) {
        MESH_DEBUG_PRINTLN("Thread %s: disabled", ThreadName.c_str());
    }

    return r;
}

void OSThread::run()
{
#ifdef DEBUG_HEAP
    auto heap = memGet.getFreeHeap();
#endif
    currentThread = this;
    auto newDelay = runOnce();
#ifdef DEBUG_HEAP
    auto newHeap = memGet.getFreeHeap();
    if (newHeap < heap)
        MESH_DEBUG_PRINTLN("------ Thread %s leaked heap %d -> %d (%d) ------", ThreadName.c_str(), heap, newHeap,
                           newHeap - heap);
    if (heap < newHeap)
        MESH_DEBUG_PRINTLN("++++++ Thread %s freed heap %d -> %d (%d) ++++++", ThreadName.c_str(), heap, newHeap, newHeap - heap);
#endif
#ifdef DEBUG_LOOP_TIMING
    MESH_DEBUG_PRINTLN("====== Thread next run in: %d", newDelay);
#endif
    runned();

    if (newDelay >= 0)
        setInterval(newDelay);

    currentThread = NULL;
}

int32_t OSThread::disable()
{
    enabled = false;
    setInterval(INT32_MAX);

    return INT32_MAX;
}

void OSThread::loop()
{
    getController()->run();
}

} // namespace InkCore
