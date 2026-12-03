// Nikki PresetRideManager.cs, PresetRide.cs and PresetParts: read and write UG2 preset rides.
#include "presetrides.h"
#include "padding.h"

namespace ug2 { namespace bin {

namespace {

const uint32_t PresetRidesId = 0x30220;
const size_t Size = 0x338;
const int32_t InFe[12] = { 0x431440, 0x8B3090, 0x8B33D0, 0x8B3710, 0x8D85A0, 0x8D88E0,
                           0x8D8C20, 0x93D348, 0xA00510, 0xA37800, 0xBC0300, 0xBC0640 };

// C# ToUpperInvariant on byte chars, truncated to a byte.
std::string upper(std::string s)
{
    for (char& ch : s)
    {
        const unsigned char c = (unsigned char)ch;
        if ((c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7))
            ch = char(c - 0x20);
        else if (c == 0xB5)
            ch = char(0x9C);
        else if (c == 0xFF)
            ch = char(0x78);
    }
    return s;
}

}

bool PresetRides::disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error)
{
    m_rides.clear();
    for (size_t off : offsets)
    {
        Reader br(file);
        br.seek(off + 4);
        const int32_t count = br.i32() / int32_t(Size);
        for (int32_t i = 0; i < count; ++i)
        {
            PresetRide r;
            const int32_t fe = br.i32();
            br.skip(4);
            for (int32_t v : InFe)
                if (v == fe)
                {
                    r.feSponsor = true;
                    break;
                }
            r.model = br.text(0x20);
            r.name = upper(br.text(0x20));
            r.performanceLevel = br.i32();
            for (std::string& h : r.hashes)
                h = binString(br.u32(), m_keys);
            for (uint8_t& b : r.perfSpecs)
                b = br.u8();
            if (!br.ok())
            {
                *error = "PresetRides block past the end";
                return false;
            }
            binHash(r.name, m_keys);
            if (!contains(r.name))
                m_rides.push_back(std::move(r));
        }
    }
    return true;
}

bool PresetRides::assemble(Writer& w, const std::string& mark, std::string*)
{
    if (m_rides.empty())
        return true;
    generatePadding(w, mark, Alignment());
    w.u32(PresetRidesId);
    w.u32(uint32_t(m_rides.size() * Size));
    for (const PresetRide& r : m_rides)
    {
        w.i32(r.feSponsor ? InFe[0] : 0);
        w.i32(0);
        w.text(r.model, 0x20);
        w.text(r.name, 0x20);
        w.i32(r.performanceLevel);
        for (const std::string& h : r.hashes)
            w.u32(binHash(h, m_keys));
        for (uint8_t b : r.perfSpecs)
            w.u8(b);
    }
    return true;
}

bool PresetRides::contains(const std::string& collection) const
{
    for (const PresetRide& r : m_rides)
        if (r.name == collection)
            return true;
    return false;
}

std::unique_ptr<PresetRides> makePresetRides(BinKeys* keys)
{
    return std::unique_ptr<PresetRides>(new PresetRides(keys));
}

} }
