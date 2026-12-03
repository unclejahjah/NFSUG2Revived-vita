// Nikki Map.BinKeys (Core/Map.cs, Core/Loader.cs): the one hash-to-string table every file of a run shares.
#pragma once
#include "binkeys.h"
#include "bytes.h"

namespace ug2 { namespace bin {

class Keys : public BinKeys
{
public:
    // Nikki Map.ReloadBinKeys: the built-in strings only.
    Keys();
    bool find(uint32_t key, std::string* value) const override;
    void add(uint32_t key, const std::string& value) override;
    // Nikki Loader.LoadBinKeys over one key list's bytes.
    void load(const uint8_t* data, size_t size);
    void load(const Bytes& text) { load(text.data(), text.size()); }
    // Nikki BinHash, saving the string.
    uint32_t hash(const std::string& s) { return binHash(s, this); }
    // Nikki BinString with LookupReturn.EMPTY.
    std::string text(uint32_t key) const { return binString(key, this); }
    size_t size() const { return m_map.size(); }

private:
    std::unordered_map<uint32_t, std::string> m_map;
};

// UTF-8 to Nikki's byte-wide chars (each UTF-16 unit's low byte).
std::string nikkiText(const std::string& utf8);

} }
