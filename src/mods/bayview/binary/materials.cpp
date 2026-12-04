// Nikki UG2 MaterialManager.cs and Class/Material.cs: read, import, write.
#include "materials.h"
#include "padding.h"
#include "serialized.h"

namespace ug2 { namespace bin {

namespace {

const uint32_t ClassKey = 0x0041440F, Localizer = 3;

struct Material
{
    std::string name;
    uint32_t values[28] = {};                  // diffuse, specular and envmap levels and colours
};

class Materials : public Manager
{
public:
    explicit Materials(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "Materials"; }
    bool contains(const std::string& collection) const override { return find(collection) >= 0; }

    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override
    {
        Reader r(file);
        for (size_t off : offsets)
        {
            r.seek(off);
            Material m;
            read(r, &m);
            if (!r.ok())
            {
                *error = "Materials block runs past the end of the file";
                return false;
            }
            if (find(m.name) < 0)
                m_list.push_back(m);
            binHash(m.name, m_keys);
        }
        return true;
    }

    bool assemble(Writer& w, const std::string& mark, std::string*) override
    {
        if (m_list.empty())
            return true;
        generatePadding(w, mark, Alignment());
        for (const Material& m : m_list)
        {
            w.u32(MaterialsId);
            w.u32(0xA0);
            w.u32(ClassKey);
            w.u32(Localizer);
            w.u32(Localizer);
            w.u32(binHash(m.name, m_keys));
            w.u32(Localizer);
            w.text(m.name, 0x1C);
            for (uint32_t v : m.values)
                w.u32(v);
        }
        return true;
    }

    bool import(ImportType type, const Bytes& file, std::string* error) override
    {
        bool nikki;
        Bytes payload;
        if (!readSerialized(file, name(), &nikki, &payload, error))
            return false;
        Reader r(payload);
        Material m;
        if (nikki)
        {
            m.name = r.text();
            for (uint32_t& v : m.values)
                v = r.u32();
        }
        else
            read(r, &m);
        if (!r.ok())
        {
            *error = "Materials collection file is cut short";
            return false;
        }
        const int index = find(m.name);
        if (index < 0)
            m_list.push_back(m);
        else if (type != ImportType::Negate)
            m_list[size_t(index)] = m;
        return true;
    }

private:
    static void read(Reader& r, Material* m)
    {
        r.skip(0x1C);
        m->name = r.text(0x1C);
        for (uint32_t& v : m->values)
            v = r.u32();
    }

    int find(const std::string& collection) const
    {
        for (size_t i = 0; i < m_list.size(); ++i)
            if (m_list[i].name == collection)
                return int(i);
        return -1;
    }

    BinKeys* m_keys;
    std::vector<Material> m_list;
};

}

std::unique_ptr<Manager> makeMaterials(BinKeys* keys)
{
    return std::unique_ptr<Manager>(new Materials(keys));
}

} }
