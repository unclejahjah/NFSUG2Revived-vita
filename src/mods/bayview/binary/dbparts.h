// Nikki DBModelPartManager (UG2): the DBCarParts chunk 0x80034602 as model part collections, and Nikki's key map.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <memory>
#include <string>

namespace ug2 { namespace bin {

const uint32_t DBCarParts = 0x80034602;

// Nikki DBModelPartManager; keys (may be null) must outlive it.
std::unique_ptr<Manager> makeDBModelParts(BinKeys* keys = nullptr);

} }
