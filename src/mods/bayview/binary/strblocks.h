// Nikki UG2 STRBlock and STRBlockManager for the Binary port: language string tables, add_or_update_string.
#pragma once
#include "keys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

class STRBlocks : public Manager
{
public:
    struct Record
    {
        uint32_t key = 0;
        std::string label, text;  // byte-wide Nikki chars
    };
    struct Block
    {
        std::string name;
        Bytes unknown;
        std::vector<Record> records;
    };

    explicit STRBlocks(Keys& keys) : m_keys(keys) {}
    const char* name() const override { return "STRBlocks"; }
    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override;
    bool assemble(Writer& w, const std::string& mark, std::string* error) override;
    bool contains(const std::string& collection) const override { return find(collection) != nullptr; }

    std::vector<Block>& blocks() { return m_blocks; }
    const Block* find(const std::string& collection) const;
    Block* find(const std::string& collection);
    // Endscript AddOrUpdateStringCommand; key is AUTO or 0x hex.
    bool addOrUpdateString(const std::string& collection, const std::string& key, const std::string& label,
                           const std::string& text, std::string* error);

private:
    Keys& m_keys;
    std::vector<Block> m_blocks;
};

std::unique_ptr<Manager> makeSTRBlocks(Keys& keys);
// Nikki Loader.LoadLangLabels: hashes every string of a language file.
bool loadLangLabels(const Bytes& file, Keys& keys, std::string* error);

} }
