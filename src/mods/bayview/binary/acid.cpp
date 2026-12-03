// Nikki UG2 AcidEffectManager.cs, AcidEmitterManager.cs, Class/AcidEffect.cs and Class/AcidEmitter.cs: read and write.
#include "acid.h"
#include "padding.h"

namespace ug2 { namespace bin {

namespace {

const size_t EffectSize = 0xD0, EmitterSize = 0x220;

struct Effect
{
    std::string name, emitterName, sceneryBarrierGroup;
    int32_t state = 0;
    uint16_t sectionNumber = 0;
    uint32_t transform[16] = {};
};

struct Emitter
{
    std::string name, textureName, groupName;
    uint8_t body[0x168] = {};                  // SpreadAsDisc to ExtraBasis, 0x18-0x180: bytes, ints and floats as read
};

template <class T>
int find(const std::vector<T>& list, const std::string& collection)
{
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].name == collection)
            return int(i);
    return -1;
}

bool fail(std::string* error, const char* text)
{
    *error = text;
    return false;
}

class AcidEffects : public Manager
{
public:
    explicit AcidEffects(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "AcidEffects"; }
    bool contains(const std::string& collection) const override { return find(m_list, collection) >= 0; }

    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override
    {
        Reader r(file);
        for (size_t off : offsets)
        {
            r.seek(off + 4);
            const int32_t count = (r.i32() - 0x18) / int32_t(EffectSize);
            r.skip(0x18);
            for (int32_t i = 0; i < count; ++i)
            {
                Effect e;
                r.skip(0xC);
                e.emitterName = binString(r.u32(), m_keys);
                e.state = r.i32();
                r.skip(0x16);
                e.sectionNumber = r.u16();
                e.sceneryBarrierGroup = binString(r.u32(), m_keys);
                r.skip(0x10);
                for (uint32_t& v : e.transform)
                    v = r.u32();
                r.skip(0x10);
                e.name = r.text(0x40);
                if (!r.ok())
                    return fail(error, "AcidEffects block runs past the end of the file");
                if (find(m_list, e.name) < 0)
                    m_list.push_back(e);
                binHash(e.name, m_keys);
            }
        }
        return true;
    }

    bool assemble(Writer& w, const std::string& mark, std::string*) override
    {
        if (m_list.empty())
            return true;
        generatePadding(w, mark, Alignment());
        w.u32(AcidEffectsId);
        w.u32(uint32_t(m_list.size() * EffectSize + 0x18));
        w.u32(0x11111111);
        w.u32(0x11111111);
        w.zeros(8);
        w.i32(6);
        w.i32(int32_t(m_list.size()));
        for (const Effect& e : m_list)
        {
            w.zeros(8);
            w.u32(binHash(e.name, m_keys));
            w.u32(binHash(e.emitterName, m_keys));
            w.i32(e.state);
            w.zeros(0x16);
            w.u16(e.sectionNumber);
            w.u32(binHash(e.sceneryBarrierGroup, m_keys));
            w.zeros(0x10);
            for (uint32_t v : e.transform)
                w.u32(v);
            w.zeros(0x10);
            w.text(e.name, 0x40);
        }
        return true;
    }

private:
    BinKeys* m_keys;
    std::vector<Effect> m_list;
};

class AcidEmitters : public Manager
{
public:
    explicit AcidEmitters(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "AcidEmitters"; }
    bool contains(const std::string& collection) const override { return find(m_list, collection) >= 0; }

    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override
    {
        Reader r(file);
        for (size_t off : offsets)
        {
            r.seek(off + 4);
            const int32_t count = (r.i32() - 0x18) / int32_t(EmitterSize);
            r.skip(0x18);
            for (int32_t i = 0; i < count; ++i)
            {
                Emitter e;
                r.skip(0x18);
                Bytes body = r.bytes(sizeof e.body);
                if (body.size() == sizeof e.body)
                    memcpy(e.body, body.data(), sizeof e.body);
                e.name = r.text(0x40);
                e.textureName = r.text(0x30);
                e.groupName = r.text(0x30);
                if (!r.ok())
                    return fail(error, "AcidEmitters block runs past the end of the file");
                binHash(e.textureName, m_keys);
                binHash(e.groupName, m_keys);
                if (find(m_list, e.name) < 0)
                    m_list.push_back(e);
                binHash(e.name, m_keys);
            }
        }
        return true;
    }

    bool assemble(Writer& w, const std::string& mark, std::string*) override
    {
        if (m_list.empty())
            return true;
        generatePadding(w, mark, Alignment());
        w.u32(AcidEmittersId);
        w.u32(uint32_t(m_list.size() * EmitterSize + 0x18));
        w.u32(0x11111111);
        w.u32(0x11111111);
        w.i32(7);
        w.i32(7);
        w.i32(4);
        w.i32(int32_t(m_list.size()));
        for (const Emitter& e : m_list)
        {
            w.i32(0);
            w.i32(0);
            w.u32(binHash(e.name, m_keys));
            w.u32(binHash(e.textureName, m_keys));
            w.u32(binHash(e.groupName, m_keys));
            w.i32(0);
            w.bytes(e.body, sizeof e.body);
            w.text(e.name, 0x40);
            w.text(e.textureName, 0x30);
            w.text(e.groupName, 0x30);
        }
        return true;
    }

private:
    BinKeys* m_keys;
    std::vector<Emitter> m_list;
};

}

std::unique_ptr<Manager> makeAcidEffects(BinKeys* keys)
{
    return std::unique_ptr<Manager>(new AcidEffects(keys));
}

std::unique_ptr<Manager> makeAcidEmitters(BinKeys* keys)
{
    return std::unique_ptr<Manager>(new AcidEmitters(keys));
}

} }
