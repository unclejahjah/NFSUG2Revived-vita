// Nikki UG2 CarTypeInfoManager: CarTypeInfos (0x34600) and the CarSkins block (0x34601) it writes after them.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

const uint32_t CarTypeInfosId = 0x34600, CarSkinsId = 0x34601;

// Disassemble takes both ids' offsets; keys may be null, else outlive the manager.
std::unique_ptr<Manager> makeCarTypeInfos(BinKeys* keys);

} }
