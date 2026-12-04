// Nikki Core/Map.cs ReloadBinKeys and Core/Loader.cs LoadBinKeys for the Binary port.
#include "keys.h"

namespace ug2 { namespace bin {

namespace {

const char* const Builtin[] = {
    "CV", "RED", "BLUE", "RED2", "MAT0", "MAT1", "MAT2", "MAT3", "MAT4", "MAT5", "MAT6", "MAT7", "NAME", "SIZE",
    "DISPGREEN", "AcidEffects", "ALPHA", "BLEND", "BLUE2", "GREEN", "GLOSS", "REMAP", "SHAPE", "STOCK", "TIREHUE",
    "TIRELUM", "TIRESAT", "DISPBLUE", "USEMARKER1", "USEMARKER2", "HOODRIGHT", "HOODUNDER", "TEXTURE_NAME",
    "MODEL_TABLE_OFFSET", "SlotOverrides", "SPOKE_COUNT", "KITNOTPAINT01", "KITNOTPAINT03", "KITNOTPAINT04",
    "KITNOTPAINT06", "KITNOTPAINT07", "KITNOTPAINT10", "KITNOTPAINT18", "GCareers", "MORPHTARGET_NUM",
    "GROUPLANGUAGEHASH", "Collisions", "HUDINDEX", "DISPRED", "GCareerRaces", "TPKBlocks", "ANIMSTYLE", "VERTSPLIT",
    "LOD_CHARACTERS_OFFSET", "LANGUAGEHASH", "FNGroups", "DAMAGELEVEL", "AcidEmitters", "ALPHA2", "CENTER",
    "NUMCOLOURS", "CarTypeInfos", "SunInfos", "Materials", "GREEN2", "NUMREMAPCOLOURS", "VINYLLANGUAGEHASH",
    "LOD_NAME_PREFIX_SELECTOR", "WHEELLEFT", "FULLBODY", "LIGHT_MATERIAL_NAME", "MIRROR", "STOCK_MATERIAL", "ONLINE",
    "CARBONFIBRE", "DBModelParts", "RANDOM", "HOODHUE", "HOODLUM", "HOODSAT", "KITNUMBER", "SWATCH", "HOODLEFT",
    "NAME_OFFSET", "Tracks", "COMPLEXTARGET", "TEXTUREHASH", "SPECIFICCARNAME", "STRBlocks", "PART_NAME_BASE_HASH",
    "PARTID_UPGRADE_GROUP", "PART_NAME_SELECTOR", "SPINNER_TEXTURE", "LOD_NAME_PREFIX_NAMEHASH", "SPINNEROFFSET",
    "VectorVinyls", "NUM_DECALS", "PART_NAME_OFFSETS", "HOODEMITTER", "WHEELRIGHT", "LANGUAGEHASHABR", "OUTER_RADIUS",
    "ISDECAL", "PresetRides", "PresetSkins", "SPEECHCOLOUR", "COLOR0ID", "COLOR1ID", "COLOR2ID", "COLOR3ID", "MAX_LOD",
    "SlotTypes", "EXCLUDEDECAL", "INNER_RADIUS", "BRAND_NAME", "PAINTGROUP", "WHEELEMITTER", "MATNAMEA", "MATNAMEB",
    "EXCLUDE_SUV", "EXCLUDE_UG1", "EXCLUDE_UG2", "WARNONDELETE", "TEXTURE", "LOD_BASE_NAME",
};

// UTF-16 units' low bytes from UTF-8; bad bytes give U+FFFD.
void decode(const uint8_t* p, size_t n, std::string* out)
{
    size_t i = 0;
    while (i < n)
    {
        const uint8_t c = p[i];
        uint32_t cp = 0xFFFD;
        size_t len = 1, need = 0;
        if (c < 0x80)
            cp = c, need = 0;
        else if (c >= 0xC2 && c <= 0xDF)
            cp = c & 0x1F, need = 1;
        else if (c >= 0xE0 && c <= 0xEF)
            cp = c & 0x0F, need = 2;
        else if (c >= 0xF0 && c <= 0xF4)
            cp = c & 0x07, need = 3;
        else
            need = 0;
        bool good = c < 0x80 || need > 0;
        for (size_t k = 1; good && k <= need; ++k)
        {
            if (i + k >= n || (p[i + k] & 0xC0) != 0x80)
            {
                good = false;
                len = k;
                break;
            }
            cp = (cp << 6) | (p[i + k] & 0x3F);
        }
        if (good && need)
        {
            len = need + 1;
            if ((need == 2 && (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))) || (need == 3 && (cp < 0x10000 || cp > 0x10FFFF)))
                good = false;
        }
        if (!good)
            cp = 0xFFFD;
        if (cp >= 0x10000)
        {
            cp -= 0x10000;
            out->push_back(char(uint8_t(0xD800 + (cp >> 10))));
            out->push_back(char(uint8_t(0xDC00 + (cp & 0x3FF))));
        }
        else
            out->push_back(char(uint8_t(cp)));
        i += len;
    }
}

}

Keys::Keys()
{
    m_map[0] = std::string();
    m_map[0xFFFFFFFFu] = std::string();
    for (const char* s : Builtin)
        hash(s);
}

bool Keys::find(uint32_t key, std::string* value) const
{
    auto it = m_map.find(key);
    if (it == m_map.end())
        return false;
    *value = it->second;
    return true;
}

void Keys::add(uint32_t key, const std::string& value)
{
    m_map.emplace(key, value);
}

void Keys::load(const uint8_t* data, size_t size)
{
    size_t at = 0;
    if (size >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF)
        at = 3;
    while (at < size)
    {
        size_t end = at;
        while (end < size && data[end] != '\r' && data[end] != '\n')
            ++end;
        std::string line;
        decode(data + at, end - at, &line);
        if (line.compare(0, 2, "//") != 0 && line.compare(0, 1, "#") != 0)
            hash(line);
        at = end;
        if (at < size && data[at] == '\r')
            ++at;
        if (at < size && data[at] == '\n')
            ++at;
    }
}

std::string nikkiText(const std::string& utf8)
{
    std::string out;
    decode(reinterpret_cast<const uint8_t*>(utf8.data()), utf8.size(), &out);
    return out;
}

} }
