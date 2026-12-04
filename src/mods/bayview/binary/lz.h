// EA block compression of the Binary port: JDLZ and RAWW decode, RAWW encode (Nikki's LZCompressLib stand-in).
#pragma once
#include "bytes.h"

namespace ug2 { namespace bin {

const uint32_t Raww = 0x57574152, Jdlz = 0x5A4C444A, Huff = 0x46465548, Comp = 0x504D4F43;

// True when the block starts with a known compression magic.
bool packed(const uint8_t* data, size_t size);
// Unpacks a JDLZ, HUFF or RAWW block; false on a bad or unknown block.
bool unpack(const uint8_t* data, size_t size, Bytes* out);
// A RAWW block of the bytes.
Bytes raww(const uint8_t* data, size_t size);

} }
