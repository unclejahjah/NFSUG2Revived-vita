// Nikki BinaryUtils GeneratePadding, GenerateAlignment and AlignWriter, and Map.BlockToAlignment.
#include "padding.h"

namespace ug2 { namespace bin {

namespace {

void block(Writer& w, const std::string& mark, size_t size)
{
    const size_t end = w.pos() + size;
    w.u32(0);
    w.u32(uint32_t(size - 8));
    w.u32(NikkiBlock);
    w.u32(0);
    w.text("Padding Block", 0x20);
    w.text(mark, 0x20);
    while (w.pos() < end)
        w.u8(0);
}

}

void generatePadding(Writer& w, const std::string& mark, Alignment a)
{
    const size_t start = w.pos();
    if (start == 0)
        return;
    if (a.type == Alignment::Actual)
    {
        const size_t difference = 0x10 - start % 0x10 + size_t(a.align);
        block(w, mark, difference + 0x50);
        return;
    }
    size_t difference = size_t(a.align) - (start + 0x50) % size_t(a.align);
    if (difference == size_t(a.align))
        difference = 0;
    block(w, mark, difference + 0x50);
}

namespace {

void bigAlign(Writer& w, const std::string& mark, size_t alignment)
{
    const size_t start = w.pos();
    if (start == 0)
        return;
    alignment += 0x100;
    size_t difference = alignment - (start + 0x50) % 0x100;
    if (difference == alignment)
        difference = 0;
    block(w, mark, difference + 0x50);
}

struct Entry
{
    uint32_t id;
    int align;
    Alignment::Type type;
};

const Entry Table[] = {
    { 0x00030201, 0x10, Alignment::Modular },  { 0x00030203, 0x10, Alignment::Modular },
    { 0x00030210, 0x10, Alignment::Modular },  { 0x00030220, 0x10, Alignment::Modular },
    { 0x00030230, 0x10, Alignment::Modular },  { 0x00030231, 0x10, Alignment::Modular },
    { 0x00030240, 0x10, Alignment::Modular },  { 0x00030250, 0x10, Alignment::Modular },
    { 0x00034201, 0x10, Alignment::Modular },  { 0x00034600, 0x10, Alignment::Modular },
    { 0x00034601, 0x10, Alignment::Modular },  { 0x00034608, 0x10, Alignment::Modular },
    { 0x00034A07, 0x80, Alignment::Modular },  { 0x00034A08, 0x80, Alignment::Modular },
    { 0x00034B00, 0x80, Alignment::Modular },  { 0x00035020, 0x80, Alignment::Modular },
    { 0x00035021, 0x80, Alignment::Modular },  { 0x00039000, 0x10, Alignment::Modular },
    { 0x00039001, 0x10, Alignment::Modular },  { 0x00039010, 0x10, Alignment::Modular },
    { 0x00039020, 0x80, Alignment::Modular },  { 0x0003B200, 0x80, Alignment::Modular },
    { 0x0003B802, 0x800, Alignment::Modular }, { 0x0003BD00, 0x80, Alignment::Modular },
    { 0x0003CE12, 0x10, Alignment::Modular },  { 0x0003CE13, 0x10, Alignment::Modular },
    { 0x00135200, 0x10, Alignment::Modular },  { 0x00E34009, 0x80, Alignment::Modular },
    { 0x00E34010, 0x10, Alignment::Modular },  { 0x30300200, 0x80, Alignment::Modular },
    { 0x30300300, 0x80, Alignment::Modular },  { 0x30300201, 0x10, Alignment::Modular },
    { 0x80034A10, 0x80, Alignment::Modular },  { 0x80034A00, 0x80, Alignment::Modular },
    { 0x00034A0A, 0x80, Alignment::Modular },  { 0x80034A30, 0x80, Alignment::Modular },
    { 0x80037050, 0x10, Alignment::Modular },  { 0x8003B000, 0x80, Alignment::Modular },
    { 0x8003B200, 0x10, Alignment::Modular },  { 0x8003B201, 0x10, Alignment::Modular },
    { 0x8003B202, 0x10, Alignment::Modular },  { 0x8003B203, 0x10, Alignment::Modular },
    { 0x8003B204, 0x10, Alignment::Modular },  { 0x8003B209, 0x10, Alignment::Modular },
    { 0x8003B500, 0x10, Alignment::Modular },  { 0x8003B810, 0x08, Alignment::Actual },
    { 0x8003B900, 0x08, Alignment::Actual },   { 0x8003CE00, 0x800, Alignment::Modular },
    { 0x8003CE0D, 0x10, Alignment::Modular },  { 0x80134000, 0x80, Alignment::Modular },
    { 0xB0300100, 0x80, Alignment::Modular },  { 0xB0300300, 0x80, Alignment::Modular },
    { 0xB3300000, 0x80, Alignment::Modular },
};

}

bool blockToAlignment(uint32_t id, Alignment* out)
{
    for (const Entry& e : Table)
        if (e.id == id)
        {
            out->align = e.align;
            out->type = e.type;
            return true;
        }
    return false;
}

void generateAlignment(Writer& w, const std::string& mark, size_t offset, uint32_t id)
{
    switch (id)
    {
    case 0x00000000:
        return;
    case 0x00035020: case 0x00035021: case 0x00E34009: case 0x00E34010: case 0x80135000: case 0x0003BC00:
    case 0x80036000: case 0x8003B810: case 0x00030201: case 0x80134000: case 0x00034A0A: case 0x80037020:
    case 0x0003B811: case 0x30300300: case 0x8003B000: case 0x80034100: case 0x00034A07: case 0x00034146:
    case 0x00034027: case 0x0003B801: case 0x00034250: case 0x0003B800:
        bigAlign(w, mark, offset % 0x100);
        return;
    case 0x00037220: case 0x00037240: case 0x00037250: case 0x00037260: case 0x00037270:
        if (uint8_t(offset) == uint8_t(w.pos()))
            return;
        bigAlign(w, mark, offset % 0x100);
        return;
    default:
        break;
    }
    Alignment a;
    if (!blockToAlignment(id, &a))
    {
        a.align = int(offset % 0x10);
        a.type = Alignment::Actual;
    }
    generatePadding(w, mark, a);
}

void alignWriter(Writer& w, int a, size_t base)
{
    size_t diff = size_t(a) - (base + w.pos()) % size_t(a);
    if (diff == size_t(a))
        diff = 0;
    for (size_t i = 0; i < diff; ++i)
        w.u8(0x11);
}

} }
