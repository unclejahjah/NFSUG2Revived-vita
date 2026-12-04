// Nikki SerializationHeader.Read, the managers' Import header checks and Interop.Decompress.
#include "serialized.h"
#include "binkeys.h"
#include "lz.h"
#include "padding.h"

namespace ug2 { namespace bin {

bool readSerialized(const Bytes& file, const char* manager, bool* nikki, Bytes* payload, std::string* error)
{
    Reader r(file);
    const uint32_t id = r.u32();
    r.u32();
    const uint32_t game = r.u32();
    const uint32_t name = r.u32();
    if (!r.ok())
    {
        *error = std::string(manager) + ": collection file too short";
        return false;
    }
    *nikki = id == NikkiBlock;
    if (!*nikki)
    {
        *payload = file;
        return true;
    }
    if (game != GameUnderground2)
    {
        *error = std::string(manager) + ": collection file is not for Underground 2";
        return false;
    }
    if (name != binHash(manager, nullptr))
    {
        *error = std::string("imported collection is not a collection of type ") + manager;
        return false;
    }
    const uint32_t size = r.u32();
    Bytes packedData = r.bytes(size);
    if (!r.ok() || packedData.size() < 0x10)
    {
        *error = std::string(manager) + ": collection payload is cut short";
        return false;
    }
    if (!packed(packedData.data(), packedData.size()))
    {
        *payload = std::move(packedData);
        return true;
    }
    if (!unpack(packedData.data(), packedData.size(), payload))
    {
        *error = std::string(manager) + ": collection payload does not unpack";
        return false;
    }
    return true;
}

} }
