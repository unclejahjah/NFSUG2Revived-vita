// Nikki Support.Underground2 Datamap.cs, Framework/DatabaseLoader.cs and DatabaseSaver.cs for the Binary port.
#include "database.h"
#include "lz.h"
#include "padding.h"
#include <algorithm>

namespace ug2 { namespace bin {

namespace {

struct Owned
{
    const char* name;
    uint32_t ids[2];
};

// DatabaseLoader.Disassemble order and the blocks each manager reads.
const Owned LoadOrder[] = {
    { "STRBlocks", { 0x00039000, 0 } },    { "Materials", { 0x00135200, 0 } },
    { "TPKBlocks", { 0xB3300000, 0x0003BD00 } }, { "CarTypeInfos", { 0x00034600, 0x00034601 } },
    { "SunInfos", { 0x00034202, 0 } },     { "Tracks", { 0x00034201, 0 } },
    { "PresetRides", { 0x00030220, 0 } },  { "FNGroups", { 0x00030203, 0x00030210 } },
    { "SlotTypes", { 0x00034607, 0x00034608 } }, { "AcidEffects", { 0x00035020, 0 } },
    { "AcidEmitters", { 0x00035021, 0 } }, { "DBModelParts", { 0x80034602, 0 } },
    { "GCareers", { 0x80034A10, 0 } },
};

const uint32_t Rfpk = 0x4B504652, Best = 0x54534542;

uint32_t get32(const Bytes& b, size_t at)
{
    uint32_t v;
    memcpy(&v, &b[at], 4);
    return v;
}

const char* unsupported(uint32_t id)
{
    switch (id)
    {
    case 0x000B5846: return "FX Effects files are not supported";
    case 0x434B4241: return "ABKC Sound files are not supported";
    case 0x48434F4C: return "LOCH Localization files are not supported";
    case 0x4B415056: return "VPAK Vault files are not supported";
    case 0x52494F4D: return "MOIR Sound files are not supported";
    case 0x53219999: return "Memory Data files are not supported";
    case 0x6468564D: return "VP6 Encoded files are not supported";
    case 0x75736E47: return "GNSU Sound files are not supported";
    default: return nullptr;
    }
}

// DatabaseSaver.WriteBlockOffsets: blocks the managers write themselves.
bool managed(uint32_t id)
{
    switch (id)
    {
    case 0x42704D67: case 0x00034201: case 0x80034A10: case 0x00034601: case 0x00034202: case 0x00030203:
    case 0x00135200: case 0x00034607: case 0x00039000: case 0xB3300000: case 0x80034602: case 0x00035020:
    case 0x00030210: case 0x00030220: case 0x0003BD00: case 0x00035021: case 0x00034600: case 0x00034609:
    case 0x00034608:
        return true;
    default:
        return false;
    }
}

// ReadBlockOffsets' block walk; false on a cut header.
bool walk(const Bytes& file, std::vector<std::pair<size_t, uint32_t>>* blocks, std::string* error)
{
    size_t at = 0;
    while (at < file.size())
    {
        if (file.size() - at < 8)
        {
            *error = "block header past the end of the file";
            return false;
        }
        const uint32_t id = get32(file, at);
        const int32_t size = int32_t(get32(file, at + 4));
        if (size < 0)
        {
            *error = "negative block size";
            return false;
        }
        blocks->push_back({ at, id });
        at += 8 + size_t(size);
    }
    return true;
}

}

const char* const Database::Names[13] = {
    "STRBlocks", "Materials", "TPKBlocks", "CarTypeInfos", "SlotTypes", "DBModelParts", "Tracks",
    "SunInfos", "AcidEmitters", "AcidEffects", "GCareers", "PresetRides", "FNGroups",
};

void Registry::add(const std::string& name, Factory make)
{
    for (auto& e : m_list)
        if (e.first == name)
        {
            e.second = std::move(make);
            return;
        }
    m_list.push_back({ name, std::move(make) });
}

const Factory* Registry::find(const std::string& name) const
{
    for (auto& e : m_list)
        if (e.first == name)
            return &e.second;
    return nullptr;
}

Database::Database(Keys& keys, const Registry& registry) : m_keys(keys)
{
    for (const char* name : Names)
        if (const Factory* make = registry.find(name))
            m_managers.push_back({ name, (*make)(keys) });
}

Manager* Database::manager(const std::string& name) const
{
    for (auto& e : m_managers)
        if (e.first == name)
            return e.second.get();
    return nullptr;
}

std::vector<size_t> blockOffsets(const Bytes& file, uint32_t id)
{
    std::vector<std::pair<size_t, uint32_t>> blocks;
    std::string error;
    walk(file, &blocks, &error);
    std::vector<size_t> out;
    for (auto& b : blocks)
        if (b.second == id)
            out.push_back(b.first);
    return out;
}

bool Database::load(const Bytes& file, std::string* error)
{
    const uint32_t magic = file.size() >= 4 ? get32(file, 0) : 0;
    if (magic == Raww || magic == Jdlz || magic == Huff || magic == Comp || magic == Rfpk || magic == Best)
    {
        if (!unpack(file.data(), file.size(), &m_file))
        {
            *error = "cannot unpack the file";
            return false;
        }
    }
    else
        m_file = file;

    std::vector<std::pair<size_t, uint32_t>> blocks;
    if (!walk(m_file, &blocks, error))
        return false;
    for (auto& b : blocks)
        if (const char* why = unsupported(b.second))
        {
            *error = why;
            return false;
        }

    for (const Owned& o : LoadOrder)
    {
        std::vector<size_t> offsets;
        for (auto& b : blocks)
            if (b.second == o.ids[0] || (o.ids[1] && b.second == o.ids[1]))
                offsets.push_back(b.first);
        Manager* m = manager(o.name);
        if (!m)
        {
            if (!offsets.empty())
            {
                *error = std::string(o.name) + " has blocks but no manager is registered";
                return false;
            }
            continue;
        }
        if (!m->disassemble(m_file, offsets, error))
            return false;
    }
    return true;
}

bool Database::save(Bytes* out, std::string* error)
{
    Writer w;
    for (auto& e : m_managers)
        if (!e.second->assemble(w, watermark, error))
            return false;

    const Bytes& f = m_file;
    size_t at = 0;
    while (at < f.size())
    {
        if (f.size() - at < 8)
        {
            *error = "block header past the end of the file";
            return false;
        }
        const size_t off = at;
        const uint32_t id = get32(f, at);
        const int32_t size = int32_t(get32(f, at + 4));
        if (size < 0)
        {
            *error = "negative block size";
            return false;
        }
        at += 8;
        const uint32_t next = at + 4 < f.size() ? get32(f, at) : 0;
        if ((id == 0 && next == NikkiBlock) || managed(id))
        {
            at += size_t(size);
            continue;
        }
        generateAlignment(w, watermark, off, id);
        w.u32(id);
        w.u32(uint32_t(size));
        const size_t n = std::min(size_t(size), f.size() - at);
        w.bytes(f.data() + at, n);
        at += n;
    }
    *out = std::move(w.out());
    return true;
}

} }
