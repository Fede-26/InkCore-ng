/*

    Track how many repeaters we've heard directly

*/

#pragma once

#include "Concurrency/OSThread.h"
#include "Mesh.h"
#include "helpers/ContactInfo.h"

#include <list>

namespace InkCore
{

class NearbyRepeaters : OSThread
{
  public:
    NearbyRepeaters();
    void onPacket(mesh::Packet *packet);
    uint32_t getCount();

  private:
    struct RepeaterObservation {
        mesh::Identity id;
        uint32_t timestamp = 0; // By our clock
    };

    int32_t runOnce() override; // To purge expired entries from list
    void storeObservation(uint8_t *pathHash, uint8_t pathHashSize);

    std::list<RepeaterObservation> observations;
};

} // namespace InkCore
