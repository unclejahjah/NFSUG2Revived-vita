// Nikki UG2 SunInfoManager.cs, Class/SunInfo.cs and Shared SunLayer.cs: read and write (no import: Bayview has none).
#include "suninfos.h"
#include "padding.h"

namespace ug2 { namespace bin {

namespace {

const size_t SunSize = 0x110;

struct SunLayer
{
    int32_t texture = 0, alpha = 0;
    uint32_t intensity = 0, size = 0, offsetX = 0, offsetY = 0;
    uint8_t color[4] = {};                     // alpha, red, green, blue
    int32_t angle = 0;
    uint32_t sweep = 0;
};

struct SunInfo
{
    int32_t version = 2;
    std::string name;
    uint32_t positions[6] = {};                // position xyz, car shadow position xyz
    SunLayer layers[6];
};

class SunInfos : public Manager
{
public:
    explicit SunInfos(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "SunInfos"; }
    bool contains(const std::string& collection) const override { return find(collection) >= 0; }

    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override
    {
        Reader r(file);
        for (size_t off : offsets)
        {
            r.seek(off + 4);
            const int32_t count = r.i32() / int32_t(SunSize);
            r.skip(8);
            for (int32_t i = 0; i < count; ++i)
            {
                SunInfo s;
                s.version = r.i32();
                r.skip(4);
                s.name = r.text(0x18);
                for (uint32_t& v : s.positions)
                    v = r.u32();
                for (SunLayer& l : s.layers)
                {
                    l.texture = r.i32();
                    l.alpha = r.i32();
                    l.intensity = r.u32();
                    l.size = r.u32();
                    l.offsetX = r.u32();
                    l.offsetY = r.u32();
                    for (uint8_t& c : l.color)
                        c = r.u8();
                    l.angle = r.i32();
                    l.sweep = r.u32();
                }
                if (!r.ok())
                {
                    *error = "SunInfos block runs past the end of the file";
                    return false;
                }
                if (find(s.name) < 0)
                    m_list.push_back(s);
                binHash(s.name, m_keys);
            }
        }
        return true;
    }

    bool assemble(Writer& w, const std::string& mark, std::string*) override
    {
        if (m_list.empty())
            return true;
        generatePadding(w, mark, Alignment());
        w.u32(SunInfosId);
        w.u32(uint32_t(m_list.size() * SunSize + 8));
        w.u32(0x11111111);
        w.u32(0x11111111);
        for (const SunInfo& s : m_list)
        {
            w.i32(s.version);
            w.u32(binHash(s.name, m_keys));
            w.text(s.name, 0x18);
            for (uint32_t v : s.positions)
                w.u32(v);
            for (const SunLayer& l : s.layers)
            {
                w.i32(l.texture);
                w.i32(l.alpha);
                w.u32(l.intensity);
                w.u32(l.size);
                w.u32(l.offsetX);
                w.u32(l.offsetY);
                for (uint8_t c : l.color)
                    w.u8(c);
                w.i32(l.angle);
                w.u32(l.sweep);
            }
        }
        return true;
    }

private:
    int find(const std::string& collection) const
    {
        for (size_t i = 0; i < m_list.size(); ++i)
            if (m_list[i].name == collection)
                return int(i);
        return -1;
    }

    BinKeys* m_keys;
    std::vector<SunInfo> m_list;
};

}

std::unique_ptr<Manager> makeSunInfos(BinKeys* keys)
{
    return std::unique_ptr<Manager>(new SunInfos(keys));
}

} }
