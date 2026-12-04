// Nikki UG2 TrackManager: the Tracks block (0x34201) of 0x128-byte track records.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

const uint32_t TracksId = 0x34201;

// Keys may be null, else must outlive the manager.
std::unique_ptr<Manager> makeTracks(BinKeys* keys);

} }
