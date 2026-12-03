// Nikki PresetRideManager/PresetRide (UG2): chunk 0x30220 of 0x338-byte preset cars, re-encoded on save.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

struct PresetRide
{
    static const int Hashes = 170;             // part, paint, vinyl, decal and HUD keys from 0x4C to 0x2F4
    bool feSponsor = false;
    std::string model, name;
    int32_t performanceLevel = 0;
    std::string hashes[Hashes];
    uint8_t perfSpecs[68] = {};
};

class PresetRides : public Manager
{
public:
    explicit PresetRides(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "PresetRides"; }
    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override;
    bool assemble(Writer& w, const std::string& mark, std::string* error) override;
    bool contains(const std::string& collection) const override;
    const std::vector<PresetRide>& rides() const { return m_rides; }

private:
    BinKeys* m_keys;
    std::vector<PresetRide> m_rides;
};

std::unique_ptr<PresetRides> makePresetRides(BinKeys* keys);

} }
