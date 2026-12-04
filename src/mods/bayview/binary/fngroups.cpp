// Nikki UG2 Class/FNGroup.cs, Framework/FNGroupManager.cs and Utils/EA/SAT.cs for the Binary port.
#include "fngroups.h"
#include "lz.h"
#include "padding.h"
#include <algorithm>

namespace ug2 { namespace bin {

namespace {

const uint32_t FEngFiles = 0x00030203, FNGCompress = 0x00030210;

uint32_t get32(const uint8_t* p)
{
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

// Interop.Decompress: unknown data comes back as it is.
bool decompress(const uint8_t* p, size_t n, Bytes* out, std::string* error)
{
    if (n < 0x10)
    {
        *error = "FNGroups: packed package shorter than its header";
        return false;
    }
    const uint32_t m = get32(p);
    if (m != Raww && m != Jdlz && m != Huff && m != Comp && m != 0x4B504652 && m != 0x54534542)
    {
        out->assign(p, p + n);
        return true;
    }
    if (!unpack(p, n, out))
    {
        *error = "FNGroups: cannot unpack a package";
        return false;
    }
    return true;
}

// SAT.Decompress: a FEngFiles block may hold a FNGCompress one.
bool sat(const Bytes& body, uint32_t id, Bytes* out, std::string* error)
{
    if (id == FEngFiles)
    {
        if (body.size() < 8)
        {
            *error = "FNGroups: package too short";
            return false;
        }
        if (get32(body.data()) != FNGCompress)
        {
            *out = body;
            return true;
        }
        if (body.size() < 12)
        {
            *error = "FNGroups: package too short";
            return false;
        }
        return decompress(body.data() + 12, body.size() - 12, out, error);
    }
    if (body.size() < 4)
    {
        *error = "FNGroups: package too short";
        return false;
    }
    return decompress(body.data() + 4, body.size() - 4, out, error);
}

// String.ToUpper over byte-wide chars (ASCII and Latin-1 letters).
std::string upper(std::string s)
{
    for (char& ch : s)
    {
        const uint8_t c = uint8_t(ch);
        if ((c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7))
            ch = char(c - 0x20);
    }
    return s;
}

// The FEngColor scan; false where Nikki's reader overruns.
bool scanColors(const Bytes& d)
{
    size_t p = 0x28;
    while (p < d.size())
    {
        if (d.size() - p < 4)
            return false;
        const uint8_t b1 = d[p], b2 = d[p + 1], b3 = d[p + 2], b4 = d[p + 3];
        p += 4;
        if ((b1 == 'S' && b2 == 'A') || (b1 == 0xFF && b2 == 0xFF && b3 == 0xFF && b4 == 0xFF))
        {
            if (d.size() - p < 16)
                return false;
            p += 16;
        }
    }
    return true;
}

}

bool FNGroups::contains(const std::string& collection) const
{
    for (const Group& g : m_groups)
        if (g.name == collection)
            return true;
    return false;
}

bool FNGroups::disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error)
{
    for (size_t offset : offsets)
    {
        if (file.size() - offset < 8)
        {
            *error = "FNGroups: block header cut";
            return false;
        }
        const uint32_t id = get32(&file[offset]);
        const uint32_t size = get32(&file[offset + 4]);
        const size_t from = offset + 8, n = std::min<size_t>(size, file.size() - from);
        Group g;
        if (!sat(Bytes(file.begin() + from, file.begin() + from + n), id, &g.data, error))
            return false;
        size_t p = 0x28;
        while (p < g.data.size() && g.data[p])
            g.name.push_back(char(g.data[p++]));
        if (p >= g.data.size())
        {
            *error = "FNGroups: package name cut";
            return false;
        }
        g.name = upper(g.name);
        if (g.name.size() >= 4 && g.name.compare(g.name.size() - 4, 4, ".FNG") == 0)
            g.name.resize(g.name.size() - 4);
        if (!scanColors(g.data))
        {
            *error = "FNGroups: colour scan runs past a package's end";
            return false;
        }
        if (!contains(g.name))
            m_groups.push_back(std::move(g));
    }
    return true;
}

bool FNGroups::assemble(Writer& w, const std::string& mark, std::string*)
{
    for (const Group& g : m_groups)
    {
        generatePadding(w, mark, Alignment());
        w.u32(FEngFiles);
        w.u32(uint32_t(g.data.size()));
        w.bytes(g.data);
    }
    return true;
}

std::unique_ptr<Manager> makeFNGroups(Keys&)
{
    return std::unique_ptr<Manager>(new FNGroups());
}

} }
