// Nikki DBModelPartManager.cs, DBModelPart.cs, Parts/CarParts and Attributes (UG2): read, import and write DBCarParts.
#include "dbparts.h"
#include "lz.h"
#include "padding.h"
#include <algorithm>
#include <map>

namespace ug2 { namespace bin {

namespace {

enum Type
{
    TBoolean = 1, TInteger = 2, TFloating = 3, TString = 4, TTwoString = 5, TColor = 6, TCarPartID = 7, TKey = 8,
    TModelTable = 9, TCustom = 10
};

const uint32_t IdHeader = 0x34603, IdArray = 0x34604, IdAttribs = 0x34605, IdStrings = 0x34606, IdStructs = 0x3460A,
               IdModels = 0x3460B, IdOffsets = 0x3460C, IdCustom = 0x3460D;

// Nikki Map.CarPartKeys.
const std::map<uint32_t, int>& carPartKeys()
{
    static const std::map<uint32_t, int> keys = {
        { 0x03B83203, TBoolean }, { 0x039DD714, TBoolean }, { 0x70FBB1E4, TBoolean }, { 0x545C3440, TBoolean },
        { 0x6BFA56DA, TBoolean }, { 0xCDAB2874, TBoolean }, { 0x6B66D0E0, TBoolean }, { 0x7C811574, TBoolean },
        { 0x0D128B87, TBoolean }, { 0x3DA5ADAC, TBoolean }, { 0x6AB42ADF, TBoolean }, { 0xC1A84E52, TBoolean },
        { 0x09163F9F, TBoolean }, { 0x09163FA0, TBoolean }, { 0x87557E1E, TBoolean }, { 0x6509EC92, TBoolean },
        { 0x721AFF7C, TBoolean }, { 0xF7933C86, TBoolean }, { 0xF7934315, TBoolean }, { 0xF7934316, TBoolean },
        { 0xF9661A07, TBoolean }, { 0x1BC91595, TBoolean }, { 0x1BC91597, TBoolean }, { 0x1BC91598, TBoolean },
        { 0x1BC9159A, TBoolean }, { 0x1BC9159B, TBoolean }, { 0x1BC915B5, TBoolean }, { 0x1BC915BD, TBoolean },
        { 0x6DB4AF51, TBoolean },
        { 0x02800544, TFloating }, { 0x7822E22B, TFloating }, { 0x7822F337, TFloating }, { 0x78230E71, TFloating },
        { 0x06159D55, TFloating }, { 0x0615AE61, TFloating }, { 0x0615C99B, TFloating }, { 0x9A9B6DDC, TFloating },
        { 0xA0773FA5, TFloating },
        { 0xD90271FB, TColor }, { 0xD902763C, TColor }, { 0xD9027A7D, TColor }, { 0xD9027EBE, TColor },
        { 0xFD35FE70, TString }, { 0x7D65A926, TString }, { 0x46B79643, TString },
        { 0xFE613B98, TTwoString }, { 0xBB318B8F, TTwoString },
        { 0x9239CF16, TCarPartID },
        { 0x10CB799D, TModelTable },
        { 0x000004B8, TKey }, { 0x00194031, TKey }, { 0x00194032, TKey }, { 0x00194033, TKey }, { 0x00194034, TKey },
        { 0x00194035, TKey }, { 0x00194036, TKey }, { 0x00194037, TKey }, { 0x00194038, TKey }, { 0x0019CBC0, TKey },
        { 0x001CAD5A, TKey }, { 0x03B16390, TKey }, { 0x7AED5629, TKey }, { 0xF073C523, TKey }, { 0xF073C524, TKey },
        { 0x0D4B85C7, TKey }, { 0xEBB03E66, TKey }, { 0xEDB20048, TKey }, { 0xBCADE4C3, TKey }, { 0x8C185134, TKey },
        { 0xE80A3B62, TKey }, { 0x4732DA07, TKey }, { 0xD68A7BAB, TKey }, { 0x10C98090, TKey }, { 0xEDBF864E, TKey },
        { 0x8E73B5DC, TKey }, { 0x931FF82E, TKey }, { 0x29008B14, TKey }, { 0x6223C6F9, TKey }, { 0x65F58556, TKey },
        { 0xB5548ED7, TKey }, { 0x04B39858, TKey }, { 0x5412A1D9, TKey }, { 0x6BA02C05, TKey }, { 0x900449D3, TKey },
        { 0x956326AF, TKey },
        { 0x0000D99A, TInteger }, { 0x001C0D0C, TInteger }, { 0x00136707, TInteger }, { 0x026E1AC5, TInteger },
        { 0x02DDC8F0, TInteger }, { 0x02DAAB07, TInteger }, { 0x02804819, TInteger }, { 0x50317397, TInteger },
        { 0x5E96E722, TInteger }, { 0xD90F9423, TInteger }, { 0x368A1A6A, TInteger }, { 0x07C4C1D7, TInteger },
        { 0x311151F8, TInteger }, { 0x38A30E75, TInteger }, { 0x00BA7DC0, TInteger }, { 0x796C0CB0, TInteger },
        { 0x564B8CB6, TInteger }, { 0xA77BDCFA, TInteger }, { 0x7D29CF3E, TInteger }, { 0x48620C16, TInteger },
        { 0x1B0EA1A9, TInteger }, { 0xEB0101E2, TInteger }, { 0xCE7D8DB5, TInteger }, { 0xC9818DFC, TInteger },
        { 0x6212682B, TInteger }, { 0x2850A03B, TInteger }, { 0x927097F6, TInteger }, { 0x643DABEB, TInteger },
    };
    return keys;
}

int carPartKey(uint32_t key)
{
    const auto it = carPartKeys().find(key);
    return it == carPartKeys().end() ? 0 : it->second;
}

bool blank(const std::string& s)
{
    for (unsigned char c : s)
        if (!(c == ' ' || (c >= 9 && c <= 13) || c == 0x85 || c == 0xA0))
            return false;
    return true;
}


// .NET Tuple.CombineHashCodes.
uint32_t combine(uint32_t h1, uint32_t h2) { return ((h1 << 5) + h1) ^ h2; }

// .NET float.GetHashCode: zeros alike, every NaN as infinity.
uint32_t floatHash(uint32_t bits) { return ((bits - 1) & 0x7FFFFFFFu) >= 0x7F800000u ? bits & 0x7F800000u : bits; }

bool floatEq(uint32_t a, uint32_t b)
{
    float x, y;
    memcpy(&x, &a, 4);
    memcpy(&y, &b, 4);
    return x == y;
}

void keyU32(std::string& k, uint32_t v) { k.append(reinterpret_cast<const char*>(&v), 4); }
void keyStr(std::string& k, const std::string& s) { keyU32(k, uint32_t(s.size())); k += s; }

struct Attrib
{
    int cls = TInteger;          // C# class: TBoolean, TInteger, TFloating, TString, TKey or TCustom
    uint32_t key = 0;            // non-custom
    uint8_t b = 0, exists = 0, e1 = 0, e2 = 0;
    int32_t i = 0;
    uint32_t f = 0;              // float bits
    std::string s;               // String / Key value, custom ValueString
    std::string name = "CUSTOM"; // custom
    int32_t type = 0;            // custom
    std::string k, s1, s2;       // custom ValueKey, ValueString1, ValueString2
    uint8_t red = 0, green = 0, blue = 0, alpha = 0;
};

struct Lod
{
    uint8_t exists = 0, templated = 0, concatExists = 0;
    std::string concat;
    std::string geo[8];
    uint8_t geoExists[8] = {};
};

struct Part
{
    std::string label, debug;
    uint8_t group = 0;
    uint16_t upgrade = 0;
    Lod lod;
    std::vector<Attrib> attribs;
};

struct Model
{
    std::string name;
    std::vector<Part> parts;
};

// Strict ReadNullTermUTF8: false at the end of the data.
bool cstr(const uint8_t* d, size_t size, uint64_t pos, std::string* out)
{
    out->clear();
    for (uint64_t p = pos; p < size; ++p)
    {
        if (!d[p])
            return true;
        out->push_back(char(d[p]));
    }
    return false;
}

bool cstr(Reader& r, std::string* out)
{
    if (!cstr(r.data(), r.size(), r.pos(), out))
        return false;
    r.skip(out->size() + 1);
    return true;
}

class DBModelParts : public Manager
{
public:
    explicit DBModelParts(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "DBModelParts"; }
    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override;
    bool assemble(Writer& w, const std::string& mark, std::string* error) override;
    bool import(ImportType type, const Bytes& data, std::string* error) override;
    bool contains(const std::string& collection) const override { return find(collection) >= 0; }

private:
    int find(const std::string& name) const
    {
        for (size_t i = 0; i < m_models.size(); ++i)
            if (m_models[i].name == name)
                return int(i);
        return -1;
    }
    uint32_t hashOf(const std::string& s) { return binHash(s, m_keys); }
    std::string stringOf(uint32_t key) const { return binString(key, m_keys); }
    uint32_t keyOf(const Attrib& a) { return a.cls == TCustom ? hashOf(a.name) : a.key; }
    bool decode(const Bytes& file, size_t start, int32_t size, std::string* error);
    bool readAttrib(Reader& r, const uint8_t* str, size_t strSize, Attrib* a, std::string* error);
    bool readLod(Reader& r, const uint8_t* str, size_t strSize, Lod* lod);
    std::string attribId(const Attrib& a);
    std::string lodId(const Lod& l);
    bool attribEq(const Attrib& x, const Attrib& y);
    bool lodEq(const Lod& x, const Lod& y);
    bool partEq(const Part& x, const Part& y);
    bool encode(Writer& w, const std::string& mark, std::string* error);
    bool deserialize(const uint8_t* d, size_t n, Model* m, std::string* error);

    BinKeys* m_keys;
    std::vector<Model> m_models;
};

bool fail(std::string* error, const std::string& what)
{
    *error = "DBModelParts: " + what;
    return false;
}

bool DBModelParts::disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error)
{
    for (size_t off : offsets)
    {
        Reader r(file);
        r.seek(off + 4);
        const int32_t size = r.i32();
        if (!r.ok())
            return fail(error, "block past the end");
        if (!decode(file, off + 8, size, error))
            return false;
    }
    return true;
}

bool DBModelParts::readAttrib(Reader& r, const uint8_t* str, size_t strSize, Attrib* a, std::string* error)
{
    switch (a->cls)
    {
    case TBoolean: a->b = r.i32() == 0 ? 0 : 1; return true;
    case TInteger: a->i = r.i32(); return true;
    case TFloating: a->f = r.u32(); return true;
    case TKey: a->s = stringOf(r.u32()); return true;
    case TString:
    {
        const uint32_t p = r.u32();
        if (p < 0xFFFFFFFFu)
        {
            if (!cstr(str, strSize, uint32_t(p << 2), &a->s))
                return fail(error, "string past the table");
            a->exists = 1;
        }
        return true;
    }
    default: break;
    }
    switch (a->type)
    {
    case TBoolean: a->b = r.i32() == 0 ? 0 : 1; return true;
    case TInteger: a->i = r.i32(); return true;
    case TFloating: a->f = r.u32(); return true;
    case TKey: a->k = stringOf(r.u32()); return true;
    case TString:
    {
        const uint32_t p = r.u32();
        if (p < 0xFFFFFFFFu)
        {
            if (!cstr(str, strSize, uint32_t(p << 2), &a->s))
                return fail(error, "string past the table");
            a->exists = 1;
        }
        return true;
    }
    case TTwoString:
    {
        const uint16_t p1 = r.u16(), p2 = r.u16();
        if (p1 != 0xFFFF)
        {
            if (!cstr(str, strSize, uint64_t(p1) << 2, &a->s1))
                return fail(error, "string past the table");
            a->e1 = 1;
        }
        if (p2 != 0xFFFF)
        {
            if (!cstr(str, strSize, uint64_t(p2) << 2, &a->s2))
                return fail(error, "string past the table");
            a->e2 = 1;
        }
        return true;
    }
    case TColor:
        a->red = r.u8();
        a->green = r.u8();
        a->blue = r.u8();
        a->alpha = r.u8();
        return true;
    default: return true;
    }
}

bool DBModelParts::readLod(Reader& r, const uint8_t* str, size_t strSize, Lod* lod)
{
    lod->exists = 1;
    lod->templated = r.i16() == 0 ? 0 : 1;
    if (lod->templated)
    {
        const uint16_t c = r.u16();
        if (c != 0xFFFF)
        {
            if (!cstr(str, strSize, uint64_t(c) << 2, &lod->concat))
                return false;
            lod->concatExists = 1;
        }
        for (int g = 0; g < 8; ++g)
        {
            const uint32_t p = r.u32();
            if (p == 0xFFFFFFFFu)
                continue;
            if (!cstr(str, strSize, uint64_t(p) << 2, &lod->geo[g]))
                return false;
            lod->geoExists[g] = 1;
        }
        return true;
    }
    r.u16();
    for (int g = 0; g < 8; ++g)
    {
        const uint32_t key = r.u32();
        if (key == 0xFFFFFFFFu)
            continue;
        lod->geo[g] = stringOf(key);
        lod->geoExists[g] = 1;
    }
    return true;
}

bool DBModelParts::decode(const Bytes& file, size_t start, int32_t size, std::string* error)
{
    Reader r(file);
    int64_t o[8] = { 0, 0, 0, 0, 0, 0, 0, -1 };
    r.seek(start);
    while (r.ok() && int64_t(r.pos()) < int64_t(start) + size)
    {
        const uint32_t id = r.u32();
        int slot = -1;
        switch (id)
        {
        case IdHeader: slot = 0; break;
        case IdStrings: slot = 1; break;
        case IdOffsets: slot = 2; break;
        case IdAttribs: slot = 3; break;
        case IdStructs: slot = 4; break;
        case IdModels: slot = 5; break;
        case IdArray: slot = 6; break;
        case IdCustom: slot = 7; break;
        default: break;
        }
        if (slot >= 0)
            o[slot] = int64_t(r.pos());
        const int32_t skip = r.i32();
        if (r.ok())
            r.seek(size_t(int64_t(r.pos()) + skip));
    }
    if (!r.ok())
        return fail(error, "chunk past the end");

    r.seek(size_t(o[0] + 0x24));
    const int32_t maxattrib = r.i32();
    r.seek(size_t(o[0] + 0x2C));
    const int32_t maxmodels = r.i32();
    r.seek(size_t(o[0] + 0x34));
    const int32_t maxstruct = r.i32();
    r.seek(size_t(o[0] + 0x3C));
    const int32_t maxcparts = r.i32();

    bool haveMap = false;
    std::map<uint32_t, std::pair<std::string, int32_t>> cpmap;
    if (o[7] != -1)
    {
        haveMap = true;
        r.seek(size_t(o[7]));
        if (r.i32() > 0)
        {
            const int32_t count = r.i32();
            for (int32_t i = 0; i < count && r.ok(); ++i)
            {
                std::string n;
                if (!cstr(r, &n))
                    return fail(error, "custom name past the end");
                const uint32_t key = r.u32();
                const int32_t type = r.i32();
                cpmap[key] = { n, type };
            }
        }
    }

    r.seek(size_t(o[1]));
    const int32_t length = r.i32();
    if (!r.ok() || length < 0)
        return fail(error, "bad string block");
    const size_t strSize = std::min(size_t(length), r.size() - r.pos());
    const uint8_t* str = file.data() + r.pos();

    std::map<int, std::vector<uint16_t>> offsetDict;
    {
        r.seek(size_t(o[2]));
        const int32_t sz = r.i32();
        const int64_t base = int64_t(r.pos());
        while (r.ok() && int64_t(r.pos()) < base + sz)
        {
            const int position = int(int64_t(r.pos()) - base);
            const uint16_t count = r.u16();
            std::vector<uint16_t> list;
            for (int i = 0; i < count; ++i)
                list.push_back(r.u16());
            offsetDict[position >> 1] = list;
        }
    }

    std::vector<Attrib> attribs;
    std::vector<bool> attribSet;
    {
        r.seek(size_t(o[3]));
        const int32_t sz = r.i32();
        const int64_t base = int64_t(r.pos());
        if (sz < 0)
            return fail(error, "bad attribute block");
        attribs.resize(size_t(sz >> 3));
        attribSet.assign(attribs.size(), false);
        int count = 0;
        while (r.ok() && count < maxattrib && int64_t(r.pos()) < base + sz)
        {
            Attrib a;
            const uint32_t key = r.u32();
            int type = carPartKey(key);
            if (!type)
            {
                if (!haveMap)
                    return fail(error, "unknown attribute key without custom table");
                a.cls = TCustom;
                const auto it = cpmap.find(key);
                std::string cpName = it != cpmap.end() ? it->second.first : stringOf(key);
                const int32_t cpType = it != cpmap.end() ? it->second.second : TInteger;
                a.name = stringOf(key);
                if (blank(a.name) || blank(cpName))
                    return fail(error, "blank custom attribute name");
                a.name = cpName;
                if (cpType == TCarPartID || cpType == TCustom || cpType == TModelTable)
                    return fail(error, "unsupported custom attribute type");
                a.type = cpType;
            }
            else
            {
                a.cls = (type == TBoolean || type == TFloating || type == TString || type == TKey) ? type : TInteger;
                a.key = key;
            }
            if (!readAttrib(r, str, strSize, &a, error))
                return false;
            if (size_t(count) >= attribs.size())
                return fail(error, "attribute index out of range");
            attribs[size_t(count)] = a;
            attribSet[size_t(count)] = true;
            ++count;
        }
    }

    std::vector<std::string> models;
    {
        r.seek(size_t(o[5]));
        int32_t count = r.i32() >> 2;
        if (count > maxmodels)
            count = maxmodels;
        if (count < 0)
            return fail(error, "bad model count");
        for (int32_t i = 0; i < count; ++i)
            models.push_back(stringOf(r.u32()));
    }

    std::map<int, Lod> lods;
    {
        r.seek(size_t(o[4]));
        const int32_t sz = r.i32();
        const int64_t base = int64_t(r.pos());
        while (r.ok() && 0 < maxstruct && int64_t(r.pos()) < base + sz)
        {
            const int position = int(int64_t(r.pos()) - base);
            Lod lod;
            if (!readLod(r, str, strSize, &lod))
                return fail(error, "struct string past the table");
            lods[position / 0x24] = lod;
        }
    }

    struct Temp
    {
        uint32_t hash;
        uint8_t group, index;
        uint16_t upgrade, attribOffset, structOffset;
        std::string debug;
    };
    std::vector<Temp> temps;
    {
        r.seek(size_t(o[6]));
        const int32_t sz = r.i32();
        const int64_t base = int64_t(r.pos());
        int count = 0;
        while (r.ok() && count < maxcparts && int64_t(r.pos()) < base + sz)
        {
            Temp t;
            t.hash = r.u32();
            t.group = r.u8();
            t.upgrade = r.u16();
            t.index = r.u8();
            const uint16_t at = r.u16();
            if (r.ok() && !cstr(str, strSize, uint64_t(at) * 4, &t.debug))
                return fail(error, "debug name past the table");
            t.attribOffset = r.u16();
            t.structOffset = r.u16();
            temps.push_back(t);
            ++count;
        }
    }
    if (!r.ok())
        return fail(error, "chunk past the end");

    for (size_t a1 = 0; a1 < models.size(); ++a1)
    {
        const std::string& name = models[a1];
        if (name.empty() || blank(name) || name.find(' ') != std::string::npos || find(name) >= 0)
            continue;
        hashOf(name);
        Model m;
        m.name = name;
        for (const Temp& t : temps)
        {
            if (t.index != a1)
                continue;
            const auto off = offsetDict.find(t.attribOffset);
            const auto lod = lods.find(t.structOffset);
            Part p;
            p.label = stringOf(t.hash);
            p.debug = t.debug;
            p.group = t.group;
            p.upgrade = t.upgrade;
            if (lod != lods.end())
                p.lod = lod->second;
            if (off != offsetDict.end())
                for (uint16_t at : off->second)
                {
                    if (at >= attribs.size())
                        continue;
                    if (!attribSet[at])
                        return fail(error, "missing attribute");
                    p.attribs.push_back(attribs[at]);
                }
            m.parts.push_back(std::move(p));
        }
        m_models.push_back(std::move(m));
    }
    return true;
}

std::string DBModelParts::attribId(const Attrib& a)
{
    std::string k;
    switch (a.cls)
    {
    case TInteger: k = "D"; keyU32(k, combine(a.key, uint32_t(a.i))); return k;
    case TFloating: k = "D"; keyU32(k, combine(a.key, floatHash(a.f))); return k;
    case TKey: k = "D"; keyU32(k, combine(a.key, hashOf(a.s))); return k;
    case TBoolean: k = "B"; keyU32(k, a.key); k.push_back(char(a.b)); return k;
    case TString: k = "S"; keyU32(k, a.key); keyStr(k, a.s); k.push_back(char(a.exists)); return k;
    default: break;
    }
    k = "C";
    keyU32(k, uint32_t(a.type));
    keyStr(k, a.name);
    switch (a.type)
    {
    case TBoolean: k.push_back(char(a.b)); break;
    case TInteger: keyU32(k, uint32_t(a.i)); break;
    case TFloating: keyU32(k, floatHash(a.f)); break;
    case TKey: keyStr(k, a.k); break;
    case TString: keyStr(k, a.s); k.push_back(char(a.exists)); break;
    case TTwoString:
        keyStr(k, a.s1);
        k.push_back(char(a.e1));
        keyStr(k, a.s2);
        k.push_back(char(a.e2));
        break;
    case TColor:
        k.push_back(char(a.alpha));
        k.push_back(char(a.blue));
        k.push_back(char(a.green));
        k.push_back(char(a.red));
        break;
    default: break;
    }
    return k;
}

std::string DBModelParts::lodId(const Lod& l)
{
    std::string k;
    if (l.templated == 1)
    {
        k = "T";
        keyStr(k, l.concat);
        k.push_back(char(l.concatExists));
        for (const std::string& g : l.geo)
            keyStr(k, g);
    }
    else
    {
        k = "N";
        for (const std::string& g : l.geo)
            keyU32(k, hashOf(g));
    }
    for (uint8_t e : l.geoExists)
        k.push_back(char(e));
    return k;
}

bool DBModelParts::encode(Writer& w, const std::string& mark, std::string* error)
{
    std::map<std::string, int> strings;
    Writer sb;
    {
        int length = 0x28;
        strings[""] = 1;
        sb.u32(0);
        sb.u32(0);
        sb.text(mark, 0x20);
        auto inject = [&](const std::string& v) {
            if (strings.count(v))
                return;
            strings[v] = length >> 2;
            length += int(v.size()) + 1;
            const int diff = 4 - length % 4;
            if (diff != 4)
                length += diff;
            sb.text(v);
            sb.align(4);
        };
        for (const Model& m : m_models)
            for (const Part& p : m.parts)
            {
                inject(p.debug);
                if (p.lod.exists == 1 && p.lod.templated == 1)
                {
                    inject(p.lod.concat);
                    for (const std::string& g : p.lod.geo)
                        inject(g);
                }
                for (const Attrib& a : p.attribs)
                {
                    if (a.cls == TString)
                        inject(a.s);
                    else if (a.cls == TCustom && a.type == TString)
                        inject(a.s);
                    else if (a.cls == TCustom && a.type == TTwoString)
                    {
                        inject(a.s1);
                        inject(a.s2);
                    }
                }
            }
        const size_t dif = 0x10 - (sb.pos() + 4) % 0x10;
        if (dif != 0x10)
            sb.zeros(dif);
    }
    bool missing = false;
    auto strAt = [&](const std::string& s) -> int {
        const auto it = strings.find(s);
        if (it == strings.end())
        {
            missing = true;
            return 0;
        }
        return it->second;
    };

    std::map<std::string, int> structs;
    Writer stb;
    for (const Model& m : m_models)
        for (const Part& p : m.parts)
        {
            if (p.lod.exists == 0)
                continue;
            const std::string id = lodId(p.lod);
            if (structs.count(id))
                continue;
            const int n = int(structs.size());
            structs[id] = n;
            const Lod& l = p.lod;
            if (l.templated == 1)
            {
                stb.u16(1);
                stb.u16(l.concatExists == 0 ? 0xFFFF : uint16_t(strAt(l.concat)));
                for (int g = 0; g < 8; ++g)
                    stb.i32(l.geoExists[g] == 0 ? -1 : strAt(l.geo[g]));
            }
            else
            {
                stb.u32(0xFFFF0000u);
                for (int g = 0; g < 8; ++g)
                    stb.u32(l.geoExists[g] == 0 ? 0xFFFFFFFFu : hashOf(l.geo[g]));
            }
        }
    stb.align(0x10);

    std::map<std::string, int> attribIdx;
    Writer ab;
    for (const Model& m : m_models)
        for (const Part& p : m.parts)
            for (const Attrib& a : p.attribs)
            {
                const std::string id = attribId(a);
                if (attribIdx.count(id))
                    continue;
                const int n = int(attribIdx.size());
                attribIdx[id] = n;
                ab.u32(keyOf(a));
                const int t = a.cls == TCustom ? a.type : a.cls;
                if (a.cls == TKey)
                {
                    ab.u32(a.s.empty() ? 0xFFFFFFFFu : hashOf(a.s));
                    continue;
                }
                switch (t)
                {
                case TBoolean: ab.i32(a.b == 0 ? 0 : 1); break;
                case TInteger: ab.i32(a.i); break;
                case TFloating: ab.u32(a.f); break;
                case TKey: ab.u32(hashOf(a.k)); break;
                case TString: ab.i32(a.exists == 0 ? -1 : strAt(a.s)); break;
                case TTwoString:
                    ab.u16(a.e1 == 0 ? 0xFFFF : uint16_t(strAt(a.s1)));
                    ab.u16(a.e2 == 0 ? 0xFFFF : uint16_t(strAt(a.s2)));
                    break;
                case TColor:
                    ab.u8(a.red);
                    ab.u8(a.green);
                    ab.u8(a.blue);
                    ab.u8(a.alpha);
                    break;
                default: ab.i32(0); break;
                }
            }
    ab.align(0x10);

    std::map<std::vector<uint16_t>, int> offsetMap;
    std::vector<int> partOffsets;
    Writer ob;
    {
        int length = 0;
        for (const Model& m : m_models)
            for (const Part& p : m.parts)
            {
                if (p.attribs.empty())
                {
                    partOffsets.push_back(-1);
                    continue;
                }
                std::vector<uint16_t> list;
                for (const Attrib& a : p.attribs)
                    list.push_back(uint16_t(attribIdx[attribId(a)]));
                std::vector<uint16_t> sorted = list;
                std::sort(sorted.begin(), sorted.end());
                if (!offsetMap.count(sorted))
                {
                    offsetMap[sorted] = length;
                    ob.u16(uint16_t(list.size()));
                    for (uint16_t v : list)
                        ob.u16(v);
                    length += 1 + int(list.size());
                }
                partOffsets.push_back(offsetMap[sorted]);
            }
        const size_t dif = 0x10 - (ob.pos() + 0xC) % 0x10;
        if (dif != 0x10)
            ob.zeros(dif);
    }

    Writer mb;
    {
        size_t size = m_models.size() * 4;
        const size_t dif = 0x10 - (size + 4) % 0x10;
        if (dif != 0x10)
            size += dif;
        for (const Model& m : m_models)
            mb.u32(hashOf(m.name));
        mb.zeros(size - mb.pos());
    }

    Writer pb;
    int numparts = 0;
    {
        uint8_t count = 0;
        size_t at = 0;
        for (const Model& m : m_models)
        {
            for (const Part& p : m.parts)
            {
                pb.u32(hashOf(p.label));
                pb.u8(p.group);
                pb.u16(p.upgrade);
                pb.u8(count);
                pb.u16(uint16_t(strAt(p.debug)));
                pb.u16(p.attribs.empty() ? 0xFFFF : uint16_t(partOffsets[at]));
                pb.u16(p.lod.exists == 0 ? 0xFFFF : uint16_t(structs[lodId(p.lod)]));
                ++at;
                ++numparts;
            }
            ++count;
        }
        const size_t dif = 0x10 - (pb.pos() + 0xC) % 0x10;
        if (dif != 0x10)
            pb.zeros(dif);
    }
    if (missing)
        return fail(error, "string not in the table");

    Writer cb;
    {
        cb.i32(-1);
        std::map<std::string, bool> seen;
        int count = 0;
        for (const Model& m : m_models)
            for (const Part& p : m.parts)
                for (const Attrib& a : p.attribs)
                {
                    if (a.cls != TCustom)
                        continue;
                    const std::string id = attribId(a);
                    if (seen.count(id))
                        continue;
                    seen[id] = true;
                    cb.text(a.name);
                    cb.u32(hashOf(a.name));
                    cb.i32(a.type);
                    ++count;
                }
        const size_t dif = 0x10 - (cb.pos() + 8) % 0x10;
        if (dif != 0x10)
            cb.zeros(dif);
        cb.patch32(0, uint32_t(count));
    }

    Writer hb;
    hb.zeros(0x3C);
    hb.patch32(0x08, 6);
    hb.patch32(0x20, uint32_t(attribIdx.size()));
    hb.patch32(0x28, uint32_t(m_models.size()));
    hb.patch32(0x30, uint32_t(structs.size()));
    hb.patch32(0x38, uint32_t(numparts));

    const struct { uint32_t id; Writer* b; } blocks[] = {
        { IdHeader, &hb }, { IdStrings, &sb }, { IdOffsets, &ob }, { IdAttribs, &ab },
        { IdStructs, &stb }, { IdModels, &mb }, { IdArray, &pb }, { IdCustom, &cb },
    };
    size_t size = 0;
    for (const auto& b : blocks)
        size += b.b->pos() + 8;
    w.u32(DBCarParts);
    w.u32(uint32_t(size));
    for (const auto& b : blocks)
    {
        w.u32(b.id);
        w.u32(uint32_t(b.b->pos()));
        w.bytes(b.b->out());
    }
    return true;
}

bool DBModelParts::assemble(Writer& w, const std::string& mark, std::string* error)
{
    if (m_models.empty())
        return true;
    Alignment a;
    a.align = 0x4;
    a.type = Alignment::Actual;
    generatePadding(w, mark, a);
    return encode(w, mark, error);
}

bool DBModelParts::deserialize(const uint8_t* d, size_t n, Model* m, std::string* error)
{
    Reader r(d, n);
    auto text = [&](std::string* s) { return cstr(r, s); };
    if (!text(&m->name))
        return fail(error, "import name past the end");
    const int32_t count = r.i32();
    for (int32_t loop = 0; r.ok() && loop < count; ++loop)
    {
        const int32_t num = r.i32();
        Part p;
        if (!text(&p.label) || !text(&p.debug))
            return fail(error, "import string past the end");
        p.group = r.u8();
        p.upgrade = r.u16();
        Lod& l = p.lod;
        l.exists = r.u8();
        if (l.exists != 0)
        {
            l.templated = r.u8();
            l.concatExists = r.u8();
            if (l.concatExists == 1 && !text(&l.concat))
                return fail(error, "import string past the end");
            for (uint8_t& e : l.geoExists)
                e = r.u8();
            for (int g = 0; g < 8; ++g)
                if (l.geoExists[g] == 1 && !text(&l.geo[g]))
                    return fail(error, "import string past the end");
        }
        for (int32_t i = 0; r.ok() && i < num; ++i)
        {
            Attrib a;
            const uint32_t key = r.u32();
            const int type = carPartKey(key);
            if (type == TBoolean || type == TInteger || type == TFloating || type == TString || type == TKey)
            {
                a.cls = type;
                a.key = key;
            }
            else
            {
                a.cls = TCustom;
                a.name = stringOf(key);
                if (blank(a.name))
                    return fail(error, "blank custom attribute name");
            }
            bool ok = true;
            switch (a.cls)
            {
            case TBoolean: a.b = r.u8(); break;
            case TInteger: a.i = r.i32(); break;
            case TFloating: a.f = r.u32(); break;
            case TString:
                a.exists = r.u8();
                if (a.exists == 1)
                    ok = text(&a.s);
                break;
            case TKey: ok = text(&a.s); break;
            default:
                ok = text(&a.name);
                if (ok && blank(a.name))
                    return fail(error, "blank custom attribute name");
                a.type = r.i32();
                if (a.type == TCarPartID || a.type == TCustom || a.type == TModelTable)
                    return fail(error, "unsupported custom attribute type");
                switch (a.type)
                {
                case TBoolean: a.b = r.u8(); break;
                case TInteger: a.i = r.i32(); break;
                case TFloating: a.f = r.u32(); break;
                case TKey: ok = ok && text(&a.k); break;
                case TString:
                    a.exists = r.u8();
                    if (a.exists == 1)
                        ok = ok && text(&a.s);
                    break;
                case TTwoString:
                    a.e1 = r.u8();
                    a.e2 = r.u8();
                    if (a.e1 == 1)
                        ok = ok && text(&a.s1);
                    if (a.e2 == 1)
                        ok = ok && text(&a.s2);
                    break;
                case TColor:
                    a.alpha = r.u8();
                    a.blue = r.u8();
                    a.green = r.u8();
                    a.red = r.u8();
                    break;
                default: break;
                }
                break;
            }
            if (!ok)
                return fail(error, "import string past the end");
            p.attribs.push_back(a);
        }
        m->parts.push_back(std::move(p));
    }
    if (!r.ok())
        return fail(error, "import data past the end");
    return true;
}

bool DBModelParts::attribEq(const Attrib& x, const Attrib& y)
{
    if (x.cls != y.cls)
        return false;
    switch (x.cls)
    {
    case TBoolean: return x.key == y.key && x.b == y.b;
    case TInteger: return x.key == y.key && x.i == y.i;
    case TFloating: return x.key == y.key && floatEq(x.f, y.f);
    case TKey: return x.key == y.key && hashOf(x.s) == hashOf(y.s);
    case TString: return x.key == y.key && x.exists == y.exists && x.s == y.s;
    default: break;
    }
    if (x.type != y.type || x.name != y.name)
        return false;
    switch (x.type)
    {
    case TBoolean: return x.b == y.b;
    case TInteger: return x.i == y.i;
    case TFloating: return floatEq(x.f, y.f);
    case TKey: return x.k == y.k;
    case TString: return x.exists == y.exists && x.s == y.s;
    case TTwoString: return x.e1 == y.e1 && x.e2 == y.e2 && x.s1 == y.s1 && x.s2 == y.s2;
    case TColor: return x.red == y.red && x.green == y.green && x.blue == y.blue && x.alpha == y.alpha;
    default: return true;
    }
}

bool DBModelParts::lodEq(const Lod& x, const Lod& y)
{
    if (x.templated != y.templated)
        return false;
    for (int g = 0; g < 8; ++g)
    {
        if (x.geoExists[g] != y.geoExists[g])
            return false;
        if (x.templated == 1 ? x.geo[g] != y.geo[g] : hashOf(x.geo[g]) != hashOf(y.geo[g]))
            return false;
    }
    return x.templated != 1 || (x.concat == y.concat && x.concatExists == y.concatExists);
}

bool DBModelParts::partEq(const Part& x, const Part& y)
{
    if (hashOf(x.label) != hashOf(y.label) || x.attribs.size() != y.attribs.size())
        return false;
    std::vector<Attrib> a = x.attribs, b = y.attribs;
    auto byKey = [&](const Attrib& l, const Attrib& r) { return keyOf(l) < keyOf(r); };
    std::stable_sort(a.begin(), a.end(), byKey);
    std::stable_sort(b.begin(), b.end(), byKey);
    for (size_t i = 0; i < a.size(); ++i)
        if (!attribEq(a[i], b[i]))
            return false;
    return x.group == y.group && x.debug == y.debug && x.upgrade == y.upgrade && lodEq(x.lod, y.lod);
}

bool DBModelParts::import(ImportType type, const Bytes& data, std::string* error)
{
    Reader r(data);
    const uint32_t id = r.u32();
    r.i32();
    const int32_t game = r.i32();
    const uint32_t nameKey = r.u32();
    if (!r.ok() || id != NikkiBlock)
        return fail(error, "missing serialized header in the imported collection");
    if (game != 3)
        return fail(error, "imported collection is not for Underground2");
    if (stringOf(nameKey) != name())
        return fail(error, "imported collection is not of type DBModelParts");
    const int32_t size = r.i32();
    if (!r.ok() || size < 0)
        return fail(error, "bad import size");
    const size_t avail = std::min(size_t(size), r.size() - r.pos());
    const uint8_t* p = data.data() + r.pos();
    if (avail < 0x10)
        return fail(error, "import payload too small");
    uint32_t magic;
    memcpy(&magic, p, 4);
    const bool known = magic == Raww || magic == Jdlz || magic == Huff || magic == Comp || magic == 0x4B504652u ||
                       magic == 0x54534542u;
    Bytes payload;
    if (!known)
        payload.assign(p, p + avail);
    else if (!unpack(p, avail, &payload))
        return fail(error, "bad import payload");

    Model m;
    if (!deserialize(payload.data(), payload.size(), &m, error))
        return false;
    const int index = find(m.name);
    if (index < 0)
    {
        m_models.push_back(std::move(m));
        return true;
    }
    Model& old = m_models[size_t(index)];
    switch (type)
    {
    case ImportType::Negate: break;
    case ImportType::Override: old = std::move(m); break;
    case ImportType::Synchronize:
    {
        std::vector<Part> parts = m.parts;
        for (const Part& mine : old.parts)
        {
            bool found = false;
            for (const Part& theirs : m.parts)
                if (partEq(theirs, mine))
                {
                    found = true;
                    break;
                }
            if (!found)
                parts.push_back(mine);
        }
        old.parts = std::move(parts);
        break;
    }
    }
    return true;
}

}

std::unique_ptr<Manager> makeDBModelParts(BinKeys* keys)
{
    return std::unique_ptr<Manager>(new DBModelParts(keys));
}

} }
