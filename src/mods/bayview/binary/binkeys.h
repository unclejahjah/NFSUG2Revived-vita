// Nikki Map.BinKeys for the Binary port (Utils/Hashing.cs): the hash-to-string table and Nikki's BinHash and BinString.
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>

namespace ug2 { namespace bin {

class BinKeys
{
public:
    virtual ~BinKeys() {}
    virtual bool find(uint32_t key, std::string* value) const = 0;
    // Dictionary.TryAdd: the first string of a key stays.
    virtual void add(uint32_t key, const std::string& value) = 0;
};

// BinKeys over a hash map.
class KeyMap : public BinKeys
{
public:
    bool find(uint32_t key, std::string* value) const override
    {
        auto it = map.find(key);
        if (it == map.end())
            return false;
        *value = it->second;
        return true;
    }
    void add(uint32_t key, const std::string& value) override { map.emplace(key, value); }
    std::unordered_map<uint32_t, std::string> map;
};

// Nikki TryHexStringToUInt32: "0x" text, overflowing digits wrap.
bool hexText(const std::string& s, uint32_t* out);
// Nikki BinHash: 0 when blank or "NULL", hex text as is; saved into keys.
uint32_t binHash(const std::string& s, BinKeys* keys);
// Nikki BinString with LookupReturn.EMPTY.
std::string binString(uint32_t key, const BinKeys* keys);

} }
