// Nikki UG2 AcidEffectManager and AcidEmitterManager: AcidEffects (0x35020) and AcidEmitters (0x35021) blocks.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

const uint32_t AcidEffectsId = 0x35020, AcidEmittersId = 0x35021;

// Keys may be null, else must outlive the manager.
std::unique_ptr<Manager> makeAcidEffects(BinKeys* keys);
std::unique_ptr<Manager> makeAcidEmitters(BinKeys* keys);

} }
