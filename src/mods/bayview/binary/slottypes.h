// Nikki UG2 SlotTypeManager and SlotOverrideManager: SlotTypes 0x34607 with the anim hookup 0x34608 and hideup 0x34609.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

const uint32_t SlotTypesId = 0x34607, CarInfoAnimHookupId = 0x34608, CarInfoAnimHideupId = 0x34609;

class SlotTypes : public Manager
{
public:
    // The "SlotOverrides" manager: imports only, SlotTypes reads and writes its entries.
    virtual Manager& overrides() = 0;
};

// Disassemble takes SlotTypes and CarInfoAnimHookup offsets; keys may be null, else outlive it.
std::unique_ptr<SlotTypes> makeSlotTypes(BinKeys* keys);

} }
