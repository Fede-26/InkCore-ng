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

    storeObservation(hash, hash_size, packet->getSNR());
}

void InkCore::NearbyRepeaters::storeObservation(uint8_t *pathHash, uint8_t pathHashSize, float snr)
{
    // Find best matching contact (possible path conflict)
    // ===================================================

    // Grab all possible matches for the path hash
    ContactsIterator iter;
    ContactInfo candidate;
    ContactInfo bestMatch;
    bool foundMatch = false;
    while (iter.hasNext(&the_mesh, candidate)) {
        // Skip if not match
        if (!candidate.id.isHashMatch(pathHash, pathHashSize))
            continue;

        // First match
        if (!foundMatch) {
            foundMatch = true;
            bestMatch = candidate;
            continue;
        }

        // Subsequent matches

        // Compare by out paths, if known
        if (bestMatch.out_path_len != OUT_PATH_UNKNOWN && candidate.out_path_len != OUT_PATH_UNKNOWN) {
            if (candidate.out_path_len < bestMatch.out_path_len) {
                bestMatch = candidate;
                continue;
            }
        }

        // Compare by distances, if known
        if ((bestMatch.gps_lat != 0 || bestMatch.gps_lon != 0)       // best match has position
            && (candidate.gps_lat != 0 || candidate.gps_lon != 0)    // candidate has position
            && (sensors.node_lat != 0.0 || sensors.node_lon != 0.0)) // our node has position
        {
            double distanceToBestMatch =
                MapUtils::latLongToMeter(sensors.node_lat, sensors.node_lon, bestMatch.gps_lat / 1E6, bestMatch.gps_lon / 1E6);
            double distanceToCandidate =
                MapUtils::latLongToMeter(sensors.node_lat, sensors.node_lon, candidate.gps_lat / 1E6, candidate.gps_lon / 1E6);

            if (distanceToCandidate < distanceToBestMatch) {
                bestMatch = candidate;
                continue;
            }
        }

        // Fallbacks

        // Accept the node which does have an out path
        if (bestMatch.out_path_len == OUT_PATH_UNKNOWN && bestMatch.out_path_len != OUT_PATH_UNKNOWN) {
            bestMatch = candidate;
            continue;
        }

        // Accept the node which does have a position
        if (bestMatch.gps_lat == 0 && bestMatch.gps_lon == 0     // If current best match does not have positoin
            && candidate.gps_lat != 0 && candidate.gps_lon != 0) // and candidate does
        {
            bestMatch = candidate; // accept candidate
            continue;
        }
    }

    // Store in the observation list
    // =================================

    // Check (approx) if an entry for this repeater already exists
    for (auto it = observations.begin(); it != observations.end(); ++it) {
        if (it->id.isHashMatch(bestMatch.id.pub_key, 3)) {
            // Remove existing entry. We will re-add below
            observations.erase(it);
            break;
        }
    }

    // Add the new entry
    if (observations.size() < MAX_NEARBY_REPEATER_OBS) {
        observations.push_front(NodeObservation());
        observations.front().id = bestMatch.id;
        observations.front().timestamp = the_mesh.getRTCClock()->getCurrentTime();
        observations.front().snr = snr;
    }

    // Allow applets to react to this event
    UI::getInstance()->handleNearbyRepeater(bestMatch);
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