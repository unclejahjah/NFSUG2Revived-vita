// Nikki Core/SerializationHeader.cs and Deserialize's packed payload: reads an exported collection file.
#pragma once
#include "bytes.h"

namespace ug2 { namespace bin {

const uint32_t GameUnderground2 = 3;

// Header and payload of a collection file; nikki false: a plain block, payload is the file.
bool readSerialized(const Bytes& file, const char* manager, bool* nikki, Bytes* payload, std::string* error);

} }
