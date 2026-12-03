// Nikki BinaryUtils padding blocks (id 0, "Padding Block" and the watermark), written into the file being saved.
#pragma once
#include "bytes.h"

namespace ug2 { namespace bin {

const uint32_t NikkiBlock = 0x42704D67;      // "gMpB"

struct Alignment
{
    enum Type { Modular = 1, Actual = 2 };
    int align = 0x10;
    Type type = Modular;
};

// Nikki GeneratePadding: nothing at file offset 0.
void generatePadding(Writer& w, const std::string& mark, Alignment a);
// Nikki Map.BlockToAlignment: false when the id has no entry.
bool blockToAlignment(uint32_t id, Alignment* out);
// Nikki GenerateAlignment for a raw block copied from offset.
void generateAlignment(Writer& w, const std::string& mark, size_t offset, uint32_t id);
// Nikki AlignWriter: 0x11 bytes up to a multiple of a.
void alignWriter(Writer& w, int a, size_t base = 0);

} }
