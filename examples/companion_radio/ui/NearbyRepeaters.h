/*

    Track how many repeaters we've heard directly

*/

#pragma once

#include "Concurrency/OSThread.h"
#include "SignalStrength.h"

#include "Mesh.h"
#include "helpers/ContactInfo.h"

#include <list>

namespace InkCore
{

struct NodeObservation {
    mesh::Identity id;
    uint32_t timestamp = 0; // By our clock
    SignalStrength signal = SignalStrength::SIGNAL_UNKNOWN;
};

class NearbyRepeaters : OSThread
{
  public:
    NearbyRepeaters();
    void onPacket(mesh::Packet *packet);
    uint32_t getCount();
    std::list<NodeObservation> getList();

  private:
    int32_t runOnce() override; // To purge expired entries from list
    void storeObservation(ContactInfo &contact, float snr);

    std::list<NodeObservation> observations;
};

} // namespace InkCore
