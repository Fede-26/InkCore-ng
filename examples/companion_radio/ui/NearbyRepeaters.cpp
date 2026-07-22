#include "./NearbyRepeaters.h"
#include "./MapUtils.h"
#include "./UI.h"

#include "MyMesh.h"
#include "helpers/ContactInfo.h"

#include <algorithm>
#include <assert.h>
#include <list>
#include <string>

const uint8_t MAX_NEARBY_REPEATER_OBS = 100;
const uint32_t PURGE_MS = 60 * 1000UL;                 // Every minute
const uint32_t OBSERVATION_LIFETIME_SECONDS = 60 * 60; // One Hour

// Constructor
InkCore::NearbyRepeaters::NearbyRepeaters() : OSThread("NearbyRepeaters")
{
    // Start thread running, to periodically purge old observations (NearbyRepeaters::runOnce)
    OSThread::enabled = true;
    OSThread::setIntervalFromNow(OBSERVATION_LIFETIME_SECONDS);
}

// Analyze (almost) all packets
// Last hop indicates a repeater within direct range of us
// Todo: Catch more packets. (We're currently intercepting via filterRecvFloodPacket, which is kinda hacky)
void InkCore::NearbyRepeaters::onPacket(mesh::Packet *packet)
{
    ContactInfo *contact = NULL;

    // Abort if direct contact
    // Can't handle yet (not decoded?)
    if (packet->isRouteDirect())
        return;

    uint8_t hash_size = packet->getPathHashSize();
    uint8_t hash_count = packet->getPathHashCount();
    uint8_t n = 0;
    const uint8_t *path = packet->path;
    uint8_t hash[3] = {0, 0, 0}; // To accommodate up to 3 byte path hashes

    assert(hash_count > 0);

    // Burn off all hops except last
    while (hash_count > 1) {
        hash_count--;
        path += hash_size;
    }

    // Grab the hash of the last hop
    memcpy(&hash, path, hash_size);

    // Guess which contact (if any) this path hash represents
    ContactInfo c;
    bool foundContact = MapUtils::resolvePathHash(&c, hash, hash_size, sensors.node_lat, sensors.node_lon);

    // If no contact, don't use the observation
    if (!foundContact)
        return;

    // Check if entry already exists
    // If so, cache the details, so we can check if any info has changed, requiring a display refresh
    bool foundEntry = false;
    SignalStrength cachedSignal = SignalStrength::SIGNAL_UNKNOWN;
    uint32_t cachedIndex = 0;
    uint32_t index = 0; // Manually count items, because list, not vector.
    for (auto it = observations.begin(); it != observations.end(); ++it) {
        if (it->id.isHashMatch(c.id.pub_key, 3)) {
            foundEntry = true;
            cachedSignal = it->signal;
            cachedIndex = index;
            break;
        }
        index++;
    }

    // Update the list of nearby repeaters (and raise an event)
    storeObservation(c, packet->getSNR());

    // Check if anything changed in the list
    index = 0; // Manually count items, because list, not vector.
    for (auto it = observations.begin(); it != observations.end(); ++it) {
        if (it->id.isHashMatch(c.id.pub_key, 3)) {
            // Found the new observation in list
            if (index != cachedIndex || it->signal != cachedSignal) {
                // Something has changed
                // Allow applets to react to this event
                UI::getInstance()->handleNearbyRepeater(c);
            }

            break;
        }
        index++;
    }
}

void InkCore::NearbyRepeaters::storeObservation(ContactInfo &contact, float snr)
{
    // Check (approx) if an entry for this repeater already exists
    // If so, update it
    bool existing = false;
    for (auto it = observations.begin(); it != observations.end(); ++it) {
        if (it->id.isHashMatch(contact.id.pub_key, 3)) {
            it->timestamp = the_mesh.getRTCClock()->getCurrentTime();
            it->signal = getSignalStrength(snr);
            existing = true;
            break;
        }
    }

    // If we didn't find an existing entry, add a new one
    if (!existing && observations.size() < MAX_NEARBY_REPEATER_OBS) {
        observations.push_front(NodeObservation());
        observations.front().id = contact.id;
        observations.front().timestamp = the_mesh.getRTCClock()->getCurrentTime();
        observations.front().signal = getSignalStrength(snr);
    }

    // Sort the collection by strength
    observations.sort([](const NodeObservation &a, const NodeObservation &b) -> bool { return (a.signal > b.signal); });
}

// Periodically purge old observations
int32_t InkCore::NearbyRepeaters::runOnce()
{
    uint32_t rtcNow = the_mesh.getRTCClock()->getCurrentTime();

    uint8_t sizeBefore = observations.size();
    auto toErase = std::remove_if(observations.begin(), // Start
                                  observations.end(),   // End
                                  [rtcNow](NodeObservation obs) {
                                      return (rtcNow > obs.timestamp + OBSERVATION_LIFETIME_SECONDS); // Delete if
                                  });
    observations.erase(toErase, observations.end());
    uint8_t sizeAfter = observations.size();

    if (sizeAfter != sizeBefore) {
        // Something has changed
        // Redraw to update any details which are now invalid
        UI::getInstance()->forceUpdate();
    }

    return PURGE_MS;
}

uint32_t InkCore::NearbyRepeaters::getCount()
{
    return observations.size();
}

std::list<InkCore::NodeObservation> InkCore::NearbyRepeaters::getList()
{
    return observations;
}