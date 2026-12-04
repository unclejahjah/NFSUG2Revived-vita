// Nikki UG2 SunInfoManager: the SunInfos block (0x34202) of 0x110-byte sun records.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

const uint32_t SunInfosId = 0x34202;

// Keys may be null, else must outlive the manager.
std::unique_ptr<Manager> makeSunInfos(BinKeys* keys);

} }
