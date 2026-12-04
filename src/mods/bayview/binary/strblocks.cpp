// Nikki UG2 Class/STRBlock.cs, Framework/STRBlockManager.cs and Endscript AddOrUpdateStringCommand.cs.
#include "strblocks.h"
#include "database.h"
#include "padding.h"
#include <algorithm>

namespace ug2 { namespace bin {

namespace {

bool i32At(const Bytes& f, size_t at, int32_t* v)
{
    if (at > f.size() || f.size() - at < 4)
        return false;
    memcpy(v, &f[at], 4);
    return true;
}

// ReadNullTermUTF8: fails when the NUL is past the end.
bool cstr(const Bytes& f, size_t at, std::string* out)
{
    out->clear();
    for (size_t p = at; p < f.size(); ++p)
    {
        if (!f[p])
            return true;
        out->push_back(char(f[p]));
    }
    return false;
}

// IsHexString then Convert.ToUInt32(s, 16); false on overflow.
bool hexKey(const std::string& s, uint32_t* out)
{
    if (s.size() < 3 || s[0] != '0' || (s[1] != 'x' && s[1] != 'X'))
        return false;
    uint64_t v = 0;
    for (size_t i = 2; i < s.size(); ++i)
    {
        const char c = s[i];
        int d;
        if (c >= '0' && c <= '9')
            d = c - '0';
        else if (c >= 'A' && c <= 'F')
            d = c - 'A' + 10;
        else if (c >= 'a' && c <= 'f')
            d = c - 'a' + 10;
        else
            return false;
        v = v * 16 + uint64_t(d);
        if (v > 0xFFFFFFFFull)
            return false;
    }
    *out = uint32_t(v);
    return true;
}

bool readBlock(const Bytes& f, size_t offset, const std::string& name, STRBlocks::Block* b, const Keys& keys,
               std::string* error)
{
    int32_t size, udat, count, hash, text;
    const size_t base = offset + 8;
    if (!i32At(f, offset + 4, &size) || !i32At(f, base, &udat) || !i32At(f, base + 4, &count) ||
        !i32At(f, base + 8, &hash) || !i32At(f, base + 12, &text))
    {
        *error = "STRBlocks: block header cut";
        return false;
    }
    b->name = name;
    if (udat > 0x10 && hash > 0x10 && text > 0x10)
    {
        std::string cname;
        if (!cstr(f, base + 0x10, &cname))
        {
            *error = "STRBlocks: collection name cut";
            return false;
        }
        if (!cname.empty())
            b->name = cname;
    }
    const int32_t unk = hash - udat;
    if (unk < 0 || udat < 0)
    {
        *error = "STRBlocks: bad unknown data size";
        return false;
    }
    const size_t from = std::min(f.size(), base + size_t(udat));
    b->unknown.assign(f.begin() + from, f.begin() + std::min(f.size(), from + size_t(unk)));
    for (int32_t i = 0; i < count; ++i)
    {
        STRBlocks::Record r;
        int32_t key, at;
        const long long slot = (long long)base + hash + (long long)i * 8;
        if (slot < 0 || !i32At(f, size_t(slot), &key) || !i32At(f, size_t(slot) + 4, &at))
        {
            *error = "STRBlocks: record table cut";
            return false;
        }
        const long long where = (long long)base + text + at;
        if (where < 0 || !cstr(f, size_t(where), &r.text))
        {
            *error = "STRBlocks: string cut";
            return false;
        }
        r.key = uint32_t(key);
        r.label = keys.text(r.key);
        b->records.push_back(std::move(r));
    }
    return true;
}

}

using Record = STRBlocks::Record;

const STRBlocks::Block* STRBlocks::find(const std::string& collection) const
{
    for (const Block& b : m_blocks)
        if (b.name == collection)
            return &b;
    return nullptr;
}

STRBlocks::Block* STRBlocks::find(const std::string& collection)
{
    for (Block& b : m_blocks)
        if (b.name == collection)
            return &b;
    return nullptr;
}

bool STRBlocks::disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error)
{
    for (size_t offset : offsets)
    {
        Block b;
        const std::string name = m_blocks.empty() ? "GLOBAL" : "GLOBAL" + std::to_string(m_blocks.size());
        if (!readBlock(file, offset, name, &b, m_keys, error))
            return false;
        if (!find(b.name))
            m_blocks.push_back(std::move(b));
    }
    return true;
}

bool STRBlocks::assemble(Writer& w, const std::string& mark, std::string*)
{
    for (Block& b : m_blocks)
    {
        generatePadding(w, mark, Alignment());
        std::stable_sort(b.records.begin(), b.records.end(),
                         [](const Record& x, const Record& y) { return x.key < y.key; });
        const uint32_t udat = 0x20, hash = udat + uint32_t(b.unknown.size()),
                       text = hash + uint32_t(b.records.size()) * 8;
        w.u32(0x00039000);
        const size_t sizeAt = w.pos();
        w.u32(0xFFFFFFFFu);
        const size_t start = w.pos();
        w.u32(udat);
        w.u32(uint32_t(b.records.size()));
        w.u32(hash);
        w.u32(text);
        w.text(b.name, 0x10);
        w.bytes(b.unknown);
        uint32_t length = 0;
        for (const Record& r : b.records)
        {
            w.u32(r.key);
            w.u32(length);
            length += uint32_t(r.text.size()) + 1;
        }
        for (const Record& r : b.records)
            w.text(r.text);
        w.align(0x10);
        w.patch32(sizeAt, uint32_t(w.pos() - start));
    }
    return true;
}

bool STRBlocks::addOrUpdateString(const std::string& collection, const std::string& key, const std::string& label,
                                  const std::string& text, std::string* error)
{
    Block* b = find(collection);
    if (!b)
    {
        *error = "STRBlocks: collection " + collection + " does not exist";
        return false;
    }
    auto get = [b](uint32_t k) -> Record* {
        for (Record& r : b->records)
            if (r.key == k)
                return &r;
        return nullptr;
    };
    uint32_t hash = 0;
    if (key == "AUTO")
        hash = m_keys.hash(label);
    else if (!hexKey(key, &hash))
        hash = 0;
    if (hash != 0 && !get(hash))
    {
        STRBlocks::Record r;
        r.key = hash;
        r.label = label;
        r.text = text;
        b->records.push_back(std::move(r));
        return true;
    }
    Record* r = get(m_keys.hash(label));
    if (!r)
    {
        *error = "STRBlocks: no string to update for " + label;
        return false;
    }
    r->text = text;
    return true;
}

std::unique_ptr<Manager> makeSTRBlocks(Keys& keys)
{
    return std::unique_ptr<Manager>(new STRBlocks(keys));
}

bool loadLangLabels(const Bytes& file, Keys& keys, std::string* error)
{
    Registry registry;
    registry.add("STRBlocks", makeSTRBlocks);
    Database db(keys, registry);
    if (!db.load(file, error))
        return false;
    STRBlocks* str = static_cast<STRBlocks*>(db.manager("STRBlocks"));
    for (const STRBlocks::Block& b : str->blocks())
        for (const Record& r : b.records)
            keys.hash(r.text);
    return true;
}

} }
