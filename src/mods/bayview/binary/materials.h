// Nikki UG2 MaterialManager: one Materials block (0x135200) per material.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

const uint32_t MaterialsId = 0x135200;

// Keys may be null, else must outlive the manager.
std::unique_ptr<Manager> makeMaterials(BinKeys* keys);

} }
