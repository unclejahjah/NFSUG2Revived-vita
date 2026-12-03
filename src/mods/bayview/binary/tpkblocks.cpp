// Nikki UG2 Class/TPKBlock.cs, Class/Texture.cs, Framework/TPKBlockManager.cs, Shared TPKBlock.cs and Endscript texture commands.
#include "tpkblocks.h"
#include "padding.h"
#include <algorithm>
#include <cmath>

namespace ug2 { namespace bin {

namespace {

const uint32_t TPKBlock = 0xB3300000, InfoBlock = 0xB3310000, DataBlock = 0xB3320000, BinData = 0xB3312000,
               AnimBlock = 0xB3312004, AnimPart1 = 0x33312001, AnimPart2 = 0x33312002, InfoPart1 = 0x33310001,
               InfoPart2 = 0x33310002, InfoPart3 = 0x33310003, InfoPart4 = 0x33310004, InfoPart5 = 0x33310005,
               DataPart1 = 0x33320001, DataPart2 = 0x33320002, DataPart3 = 0x33320003, TexturePage = 0x0003BD00;
const long long Max = 0x7FFFFFFF;

// A C# BinaryReader over the file; reads past the end clear ok.
struct Cursor
{
    const Bytes& f;
    long long pos;
    bool ok = true;

    bool has(long long n) const { return ok && pos >= 0 && n >= 0 && pos + n <= (long long)f.size(); }
    void get(void* out, long long n)
    {
        if (!has(n))
        {
            ok = false;
            memset(out, 0, size_t(n));
            return;
        }
        memcpy(out, &f[size_t(pos)], size_t(n));
        pos += n;
    }
    uint32_t u32() { uint32_t v; get(&v, 4); return v; }
    int32_t i32() { return int32_t(u32()); }
    int16_t i16() { int16_t v; get(&v, 2); return v; }
    uint8_t u8() { uint8_t v; get(&v, 1); return v; }
    // ReadNullTermUTF8(length).
    std::string text(long long n)
    {
        std::string s;
        const long long end = pos + n;
        for (long long i = 0; i < n; ++i)
        {
            const uint8_t b = u8();
            if (!ok || !b)
                break;
            s.push_back(char(b));
        }
        pos = end;
        return s;
    }
    // ReadBytes: fewer at the end.
    Bytes bytes(long long n)
    {
        if (!ok || pos < 0 || n < 0)
        {
            ok = false;
            return Bytes();
        }
        const long long left = std::max(0LL, (long long)f.size() - pos), take = std::min(n, left);
        Bytes b(f.begin() + size_t(pos), f.begin() + size_t(pos + take));
        pos += take;
        return b;
    }
};

bool hasPalette(uint8_t c)
{
    switch (c)
    {
    case 4: case 131: case 142: case 140: case 8: case 128: case 129: case 130: case 143: case 141: case 16: case 17:
    case 19: case 18:
        return true;
    default:
        return false;
    }
}

uint32_t compInt(uint8_t c)
{
    switch (c)
    {
    case 34: return 0x31545844;
    case 36: return 0x33545844;
    case 38: return 0x35545844;
    case 8: case 128: case 129: return 0x29;
    default: return 0x15;
    }
}

uint8_t log2of(int16_t v)
{
    if (v <= 0)
        return 0;
    return uint8_t(int(std::log(double(v)) / std::log(2.0)));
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

// Windows Path.GetFileNameWithoutExtension.
std::string baseName(const std::string& path)
{
    size_t from = 0;
    const size_t slash = path.find_last_of("\\/");
    if (slash != std::string::npos)
        from = slash + 1;
    else if (path.size() >= 2 && path[1] == ':')
        from = 2;
    std::string name = path.substr(from);
    const size_t dot = name.rfind('.');
    return dot == std::string::npos ? name : name.substr(0, dot);
}

bool endsWith(const std::string& s, const char* tail)
{
    const size_t n = strlen(tail);
    return s.size() >= n && s.compare(s.size() - n, n, tail) == 0;
}

bool blank(const std::string& s)
{
    for (unsigned char c : s)
        if (!((c >= 0x09 && c <= 0x0D) || c == 0x20 || c == 0x85 || c == 0xA0))
            return false;
    return true;
}

// Comp.GetPaddingArray; false where Nikki indexes past the array.
bool paddingArray(Writer& w, size_t length, int at)
{
    int difference = at - int(length % size_t(at));
    if (difference == at)
        return true;
    if (difference == 4)
    {
        const size_t start = w.pos();
        w.zeros(4 + at);
        w.out()[start + 4] = uint8_t(at - 4);
        return true;
    }
    if (difference == 8)
    {
        w.zeros(8);
        return true;
    }
    if (difference < 5)
        return false;
    const size_t start = w.pos();
    w.zeros(size_t(difference));
    w.out()[start + 4] = uint8_t(difference - 8);
    return true;
}

bool isDDS(const Bytes& d)
{
    if (d.size() < 0x80)
        return false;
    uint32_t magic, flag, code;
    memcpy(&magic, &d[0], 4);
    memcpy(&flag, &d[0x50], 4);
    memcpy(&code, &d[0x54], 4);
    if (magic != 0x20534444)
        return false;
    switch (flag)
    {
    case 0x04: return code == 0x31545844 || code == 0x33545844 || code == 0x35545844;
    case 0x20: case 0x21: case 0x41: return true;
    default: return false;
    }
}

uint32_t flipToBase(int32_t size)
{
    uint32_t x = uint32_t(size);
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    x -= x >> 1;
    return x;
}

// UG2 Texture.Initialize through Generator(data, false).GetDDSSettings.
void initialize(TPKBlocks::Texture* t, const Bytes& d)
{
    int32_t height, width, mips;
    uint32_t flag, code;
    memcpy(&height, &d[0x0C], 4);
    memcpy(&width, &d[0x10], 4);
    memcpy(&mips, &d[0x1C], 4);
    memcpy(&flag, &d[0x50], 4);
    memcpy(&code, &d[0x54], 4);
    if (mips == 0)
        mips = 1;
    uint8_t comp = 32;
    int32_t palette = 0;
    if (flag == 0x04)
        comp = code == 0x31545844 ? 34 : code == 0x33545844 ? 36 : 38;
    else if (flag == 0x20)
        comp = 8, palette = 0x400;
    else if (flag == 0x21)
        comp = 130, palette = 0x400;
    const int32_t size = int32_t(d.size() - 0x80) - palette;
    int32_t area;
    switch (comp)
    {
    case 8: case 130: area = width * height; break;
    case 32: area = width * height * 4; break;
    default: area = int32_t(flipToBase(size)); break;
    }
    t->size = size;
    t->paletteSize = palette;
    t->area = area;
    t->width = int16_t(width);
    t->height = int16_t(height);
    t->mipmaps = uint8_t(mips);
    t->compression = comp;
    t->data.assign(d.begin() + 0x80, d.end());
    t->numPalettes = int16_t(palette / 4);
    t->scrollTimestep = 0;
    t->scrollSpeedS = 0;
    t->scrollSpeedT = 0;
    t->offsetS = 0;
    t->offsetT = 0x100;
    t->scaleS = 0x100;
    t->scaleT = 0;
}

bool readTexture(Cursor& c, TPKBlocks::Texture* t, Keys& keys)
{
    c.pos += 0xC;
    const std::string cname = c.text(0x18);
    t->key = c.u32();
    t->classKey = c.u32();
    t->unknown0 = c.i32();
    t->offset = c.i32();
    t->paletteOffset = c.i32();
    t->size = c.i32();
    t->paletteSize = c.i32();
    t->area = c.i32();
    t->width = c.i16();
    t->height = c.i16();
    c.pos += 2;
    t->compression = c.u8();
    t->palComp = c.u8();
    t->numPalettes = c.i16();
    t->mipmaps = c.u8();
    t->tileable = c.u8();
    t->biasLevel = c.u8();
    t->renderingOrder = c.u8();
    t->scrollType = c.u8();
    t->usedFlag = c.u8();
    t->alphaSort = c.u8();
    t->alphaUsage = c.u8();
    t->alphaBlend = int8_t(c.u8());
    t->flags = c.u8();
    t->mipmapBias = c.u8();
    t->padding = c.u8();
    t->scrollTimestep = c.i16();
    t->scrollSpeedS = c.i16();
    t->scrollSpeedT = c.i16();
    t->offsetS = c.i16();
    t->offsetT = c.i16();
    t->scaleS = c.i16();
    t->scaleT = c.i16();
    for (int32_t& u : t->unknown)
        u = c.i32();
    if (!c.ok)
        return false;
    if (!keys.find(t->key, &t->name))
    {
        t->name = cname;
        keys.hash(cname);
    }
    return true;
}

void writeTexture(Writer& w, const TPKBlocks::Texture& t)
{
    w.u32(0);
    w.zeros(8);
    w.text(t.name, 0x18);
    w.u32(t.key);
    w.u32(t.classKey);
    w.i32(t.unknown0);
    w.i32(t.offset);
    w.i32(hasPalette(t.compression) ? t.paletteOffset : -1);
    w.i32(t.size);
    w.i32(t.paletteSize);
    w.i32(t.area);
    w.u16(uint16_t(t.width));
    w.u16(uint16_t(t.height));
    w.u8(log2of(t.width));
    w.u8(log2of(t.height));
    w.u8(t.compression);
    w.u8(t.palComp);
    w.u16(uint16_t(t.numPalettes));
    w.u8(t.mipmaps);
    w.u8(t.tileable);
    w.u8(t.biasLevel);
    w.u8(t.renderingOrder);
    w.u8(t.scrollType);
    w.u8(t.usedFlag);
    w.u8(t.alphaSort);
    w.u8(t.alphaUsage);
    w.u8(uint8_t(t.alphaBlend));
    w.u8(t.flags);
    w.u8(t.mipmapBias);
    w.u8(t.padding);
    w.u16(uint16_t(t.scrollTimestep));
    w.u16(uint16_t(t.scrollSpeedS));
    w.u16(uint16_t(t.scrollSpeedT));
    w.u16(uint16_t(t.offsetS));
    w.u16(uint16_t(t.offsetT));
    w.u16(uint16_t(t.scaleS));
    w.u16(uint16_t(t.scaleT));
    for (int32_t u : t.unknown)
        w.i32(u);
}

// AnimSlot.Read.
void readAnim(Cursor& c, TPKBlocks::Anim* a, Keys& keys)
{
    if (c.u32() != AnimPart1)
        return;
    c.pos += 0xC;
    a->name = c.text(0x10);
    a->key = c.u32();
    c.u8();
    a->fps = c.u8();
    a->timeBase = c.u8();
    c.pos += 0xD;
    while (c.ok && c.u32() != AnimPart2)
    {
    }
    const int32_t count = c.i32() / 0xC;
    for (int32_t i = 0; i < count && c.ok; ++i)
    {
        a->frames.push_back(keys.text(c.u32()));
        c.pos += 8;
    }
}

}

const TPKBlocks::Pack* TPKBlocks::find(const std::string& collection) const
{
    for (const Pack& p : m_packs)
        if (p.name == collection)
            return &p;
    return nullptr;
}

TPKBlocks::Pack* TPKBlocks::find(const std::string& collection)
{
    for (Pack& p : m_packs)
        if (p.name == collection)
            return &p;
    return nullptr;
}

bool TPKBlocks::readPack(const Bytes& f, size_t start, Pack* p, std::string* error)
{
    Cursor c{ f, (long long)start };
    c.u32();
    c.i32();

    long long parts[9];
    for (long long& v : parts)
        v = Max;
    uint32_t id = 0;
    int32_t infoSize = 0, dataSize = 0;
    while (c.ok && id != InfoBlock)
    {
        id = c.u32();
        infoSize = c.i32();
        if (id != InfoBlock)
            c.pos += infoSize;
    }
    long long from = c.pos;
    while (c.ok && c.pos < from + infoSize)
    {
        id = c.u32();
        switch (id)
        {
        case InfoPart1: parts[0] = c.pos; break;
        case InfoPart2: parts[1] = c.pos; break;
        case InfoPart3: parts[2] = c.pos; break;
        case InfoPart4: parts[3] = c.pos; break;
        case InfoPart5: parts[4] = c.pos; break;
        case BinData: parts[8] = c.pos; break;
        default: break;
        }
        c.pos += c.i32();
    }
    while (c.ok && id != DataBlock)
    {
        id = c.u32();
        dataSize = c.i32();
        if (id != DataBlock)
            c.pos += dataSize;
    }
    from = c.pos;
    while (c.ok && c.pos < from + dataSize)
    {
        id = c.u32();
        switch (id)
        {
        case DataPart1: parts[5] = c.pos; break;
        case DataPart2: parts[6] = c.pos; break;
        case DataPart3: parts[7] = c.pos; break;
        default: break;
        }
        c.pos += c.i32();
    }
    if (!c.ok)
    {
        *error = "TPKBlocks: pack layout runs past the end";
        return false;
    }

    int32_t count = 0;
    if (parts[1] != Max)
    {
        c.pos = parts[1];
        count = c.i32() / 8;
    }
    if (parts[0] == Max)
    {
        *error = "TPKBlocks: pack without a header";
        return false;
    }
    c.pos = parts[0];
    if (c.i32() != 0x7C)
    {
        *error = "TPKBlocks: pack header of an unknown size";
        return false;
    }
    c.pos += 4;
    const std::string cname = c.text(0x1C);
    std::string fname = c.text(0x40);
    if (endsWith(fname, ".tpk") || endsWith(fname, ".TPK"))
    {
        fname = upper(baseName(fname));
        p->name = !contains(fname) ? fname : !contains(cname) ? cname : "TPK" + std::to_string(m_packs.size());
    }
    else
        p->name = !contains(cname) ? cname : "TPK" + std::to_string(m_packs.size());
    if (parts[2] != Max)
    {
        *error = "TPKBlocks: compressed packs are not supported";
        return false;
    }
    if (count > 0 && (parts[3] == Max || parts[4] == Max || parts[6] == Max))
    {
        *error = "TPKBlocks: pack without texture headers or data";
        return false;
    }

    std::vector<long long> headers;
    if (parts[3] != Max)
    {
        c.pos = parts[3];
        const int32_t n = c.i32();
        const long long at = c.pos;
        while ((int32_t)headers.size() < count && c.pos < at + n)
        {
            headers.push_back(c.pos);
            c.pos += 0x7C;
        }
    }
    struct Slot { int32_t v1, v2, v3; };
    std::vector<Slot> slots;
    if (parts[4] != Max)
    {
        c.pos = parts[4];
        const int32_t n = c.i32();
        const long long at = c.pos;
        while (c.ok && c.pos < at + n)
        {
            c.pos += 8;
            Slot s;
            s.v1 = c.i32();
            s.v2 = c.i32();
            s.v3 = c.i32();
            c.u32();
            c.pos += 8;
            slots.push_back(s);
        }
    }
    if ((int32_t)headers.size() < count || (int32_t)slots.size() < count || !c.ok)
    {
        *error = "TPKBlocks: texture tables cut";
        return false;
    }
    for (int32_t i = 0; i < count; ++i)
    {
        c.pos = headers[size_t(i)];
        Texture t;
        if (!readTexture(c, &t, m_keys))
        {
            *error = "TPKBlocks: texture header cut";
            return false;
        }
        t.comp1 = slots[size_t(i)].v1;
        t.comp2 = slots[size_t(i)].v2;
        t.comp3 = slots[size_t(i)].v3;
        p->textures.push_back(std::move(t));
    }
    for (Texture& t : p->textures)
    {
        const long long base = parts[6] + 0x7C;
        if (t.paletteSize < 0 || t.size < 0)
        {
            *error = "TPKBlocks: negative texture size";
            return false;
        }
        c.pos = base + t.paletteOffset;
        Bytes pal = c.bytes(t.paletteSize);
        c.pos = base + t.offset;
        Bytes img = c.bytes(t.size);
        if (!c.ok || (int32_t)pal.size() != t.paletteSize || (int32_t)img.size() != t.size)
        {
            *error = "TPKBlocks: texture data cut";
            return false;
        }
        t.data = std::move(pal);
        t.data.insert(t.data.end(), img.begin(), img.end());
    }
    if (parts[8] != Max)
    {
        c.pos = parts[8];
        const int32_t n = c.i32();
        const long long at = c.pos;
        while (c.ok && c.pos < at + n)
        {
            const uint32_t aid = c.u32();
            const int32_t to = c.i32();
            if (aid != AnimBlock)
            {
                c.pos += to;
                continue;
            }
            Anim a;
            readAnim(c, &a, m_keys);
            p->anims.push_back(std::move(a));
        }
        if (!c.ok)
        {
            *error = "TPKBlocks: animations cut";
            return false;
        }
    }
    return true;
}

bool TPKBlocks::disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error)
{
    long long settings = -1;
    for (size_t offset : offsets)
    {
        Cursor c{ file, (long long)offset };
        const uint32_t id = c.u32();
        if (id == TexturePage)
        {
            settings = (long long)offset;
            continue;
        }
        if (id != TPKBlock)
            continue;
        Pack p;
        if (!readPack(file, offset, &p, error))
            return false;
        if (settings != -1)
        {
            Cursor s{ file, settings };
            const uint32_t sid = s.u32();
            int32_t size = s.i32();
            if (sid == TexturePage)
            {
                const long long current = s.pos;
                const long long diff = 0x10 - (s.pos & 0xF);
                if (diff != 0x10)
                    s.pos += diff;
                size -= int32_t(s.pos - current);
                for (int32_t i = 0; i < (size >> 5); ++i)
                {
                    Page g;
                    g.u0 = s.u32();
                    g.u1 = s.u32();
                    g.v0 = s.u32();
                    g.v1 = s.u32();
                    g.flags = s.u32();
                    g.texture = m_keys.text(s.u32());
                    s.pos += 8;
                    p.pages.push_back(std::move(g));
                }
                if (!s.ok)
                {
                    *error = "TPKBlocks: texture pages cut";
                    return false;
                }
            }
            settings = -1;
        }
        if (!contains(p.name))
            m_packs.push_back(std::move(p));
    }
    return true;
}

bool TPKBlocks::writePack(Writer& w, Pack& p, const std::string& mark)
{
    std::stable_sort(p.textures.begin(), p.textures.end(),
                     [](const Texture& x, const Texture& y) { return x.key < y.key; });
    const std::string filename = p.name + ".tpk";

    w.u32(TPKBlock);
    const size_t size0 = w.pos();
    w.u32(0xFFFFFFFFu);
    const size_t pos0 = w.pos();
    w.u32(0);
    w.u32(0x30);
    w.zeros(0x30);
    w.u32(InfoBlock);
    const size_t size1 = w.pos();
    w.u32(0xFFFFFFFFu);
    const size_t pos1 = w.pos();

    w.u32(InfoPart1);
    w.u32(0x7C);
    w.u32(5);
    w.text(p.name, 0x1C);
    w.text(filename, 0x40);
    w.u32(m_keys.hash(filename));
    w.zeros(0x18);

    w.u32(InfoPart2);
    w.u32(uint32_t(p.textures.size() * 8));
    for (const Texture& t : p.textures)
    {
        w.u32(t.key);
        w.u32(0);
    }

    int32_t length = 0;
    w.u32(InfoPart4);
    w.u32(uint32_t(p.textures.size() * 0x7C));
    for (Texture& t : p.textures)
    {
        t.paletteOffset = length;
        t.offset = length + t.paletteSize;
        writeTexture(w, t);
        length += t.paletteSize + t.size;
        const int32_t pad = 0x80 - length % 0x80;
        if (pad != 0x80)
            length += pad;
    }

    w.u32(InfoPart5);
    w.u32(uint32_t(p.textures.size() * 0x20));
    for (const Texture& t : p.textures)
    {
        w.zeros(8);
        w.i32(t.comp1);
        w.i32(t.comp2);
        w.i32(t.comp3);
        w.u32(compInt(t.compression));
        w.zeros(8);
    }

    if (!p.anims.empty())
    {
        w.u32(BinData);
        const size_t sizeA = w.pos();
        w.u32(0xFFFFFFFFu);
        const size_t posA = w.pos();
        for (const Anim& a : p.anims)
        {
            w.u32(AnimBlock);
            w.u32(uint32_t(0x3C + a.frames.size() * 0xC));
            w.u32(AnimPart1);
            w.u32(0x2C);
            w.zeros(8);
            w.text(a.name, 0x10);
            w.u32(a.key);
            w.u8(uint8_t(a.frames.size()));
            w.u8(a.fps);
            w.u8(a.timeBase);
            w.zeros(0xD);
            w.u32(AnimPart2);
            w.u32(uint32_t(a.frames.size() * 0xC));
            for (const std::string& frame : a.frames)
            {
                w.u32(m_keys.hash(frame));
                w.zeros(8);
            }
        }
        w.patch32(sizeA, uint32_t(w.pos() - posA));
    }
    w.patch32(size1, uint32_t(w.pos() - pos1));
    if (!paddingArray(w, w.pos(), 0x80))
        return false;

    w.u32(DataBlock);
    const size_t size2 = w.pos();
    w.u32(0xFFFFFFFFu);
    const size_t pos2 = w.pos();
    w.u32(DataPart1);
    w.u32(0x18);
    w.zeros(8);
    w.u32(1);
    w.u32(m_keys.hash(filename));
    w.zeros(8);
    w.u32(0);
    w.u32(0x50);
    w.text(mark, 0x20);
    w.zeros(0x30);

    w.u32(DataPart2);
    const size_t size3 = w.pos();
    w.u32(0xFFFFFFFFu);
    const size_t pos3 = w.pos();
    for (int i = 0; i < 30; ++i)
        w.u32(0x11111111);
    for (const Texture& t : p.textures)
    {
        w.bytes(t.data);
        w.align(0x80);
    }
    w.patch32(size3, uint32_t(w.pos() - pos3));
    w.patch32(size2, uint32_t(w.pos() - pos2));
    w.patch32(size0, uint32_t(w.pos() - pos0));
    return true;
}

bool TPKBlocks::assemble(Writer& w, const std::string& mark, std::string* error)
{
    Alignment a;
    a.align = 0x80;
    for (Pack& p : m_packs)
    {
        generatePadding(w, mark, a);
        if (!p.pages.empty())
        {
            w.u32(TexturePage);
            const size_t sizeAt = w.pos();
            w.u32(0xFFFFFFFFu);
            const size_t start = w.pos();
            const size_t diff = 0x10 - (w.pos() & 0xF);
            if (diff != 0x10)
                for (size_t i = 0; i < diff; ++i)
                    w.u8(0x11);
            for (const Page& g : p.pages)
            {
                w.u32(g.u0);
                w.u32(g.u1);
                w.u32(g.v0);
                w.u32(g.v1);
                w.u32(g.flags);
                w.u32(m_keys.hash(g.texture));
                w.zeros(8);
            }
            w.patch32(sizeAt, uint32_t(w.pos() - start));
            generatePadding(w, mark, a);
        }
        if (!writePack(w, p, mark))
        {
            *error = "TPKBlocks: info block of " + p.name + " ends off a 4-byte step";
            return false;
        }
    }
    return true;
}

bool TPKBlocks::rename(const std::string& collection, const std::string& name, std::string* error)
{
    Pack* p = find(collection);
    if (!p)
    {
        *error = "TPKBlocks: collection " + collection + " does not exist";
        return false;
    }
    if (blank(name) || name.find(' ') != std::string::npos || name.size() > 0x40 || find(name))
    {
        *error = "TPKBlocks: cannot name a collection " + name;
        return false;
    }
    p->name = name;
    return true;
}

bool TPKBlocks::addOrReplaceTexture(const std::string& collection, const std::string& key, const std::string& cname,
                                    const Bytes& dds, std::string* error)
{
    Pack* p = find(collection);
    if (!p)
    {
        *error = "TPKBlocks: collection " + collection + " does not exist";
        return false;
    }
    auto get = [p](uint32_t k) -> Texture* {
        for (Texture& t : p->textures)
            if (t.key == k)
                return &t;
        return nullptr;
    };
    if (!blank(cname) && !get(m_keys.hash(cname)) && isDDS(dds))
    {
        Texture t;
        t.name = cname;
        t.key = m_keys.hash(cname);
        t.paletteOffset = 0;
        t.padding = 1;
        initialize(&t, dds);
        p->textures.push_back(std::move(t));
        return true;
    }
    uint32_t k = 0;
    bool hex = key.size() >= 3 && key[0] == '0' && (key[1] == 'x' || key[1] == 'X');
    for (size_t i = 2; hex && i < key.size(); ++i)
        hex = isxdigit(uint8_t(key[i])) != 0;
    if (hex)
    {
        uint64_t v = 0;
        for (size_t i = 2; i < key.size(); ++i)
        {
            v = v * 16 + uint64_t(isdigit(uint8_t(key[i])) ? key[i] - '0' : (tolower(uint8_t(key[i])) - 'a' + 10));
            if (v > 0xFFFFFFFFull)
            {
                *error = "TPKBlocks: texture key " + key + " overflows";
                return false;
            }
        }
        k = uint32_t(v);
    }
    else
        k = m_keys.hash(key);
    Texture* t = get(k);
    if (!t)
    {
        *error = "TPKBlocks: texture " + key + " does not exist";
        return false;
    }
    if (!isDDS(dds))
    {
        *error = "TPKBlocks: texture file is not a supported DDS";
        return false;
    }
    initialize(t, dds);
    return true;
}

std::unique_ptr<Manager> makeTPKBlocks(Keys& keys)
{
    return std::unique_ptr<Manager>(new TPKBlocks(keys));
}

} }
