// Nikki Utils/Hashing.cs and CoreExtensions RegX.cs: BinHash, BinString and the hex text helpers.
#include "binkeys.h"

namespace ug2 { namespace bin {

namespace {

// C# string.IsNullOrWhiteSpace over byte-wide chars.
bool blank(const std::string& s)
{
    for (unsigned char c : s)
        if (!((c >= 0x09 && c <= 0x0D) || c == 0x20 || c == 0x85 || c == 0xA0))
            return false;
    return true;
}

}

bool hexText(const std::string& s, uint32_t* out)
{
    *out = 0;
    if (s.size() < 3 || s[0] != '0' || (s[1] != 'x' && s[1] != 'X'))
        return false;
    uint32_t r = 0;
    for (size_t i = 2, k = s.size() - 3; i < s.size(); ++i, --k)
    {
        const char c = s[i];
        const uint32_t mult = 1u << ((uint32_t(k) << 2) & 31);
        if (c >= '0' && c <= '9')
            r += uint32_t(c - '0') * mult;
        else if (c >= 'A' && c <= 'F')
            r += uint32_t(c - 'A' + 10) * mult;
        else if (c >= 'a' && c <= 'f')
            r += uint32_t(c - 'a' + 10) * mult;
        else
            return false;
    }
    *out = r;
    return true;
}

uint32_t binHash(const std::string& s, BinKeys* keys)
{
    if (blank(s) || s == "NULL")
        return 0;
    uint32_t h;
    if (hexText(s, &h))
        return h;
    h = 0xFFFFFFFFu;
    for (unsigned char c : s)
        h = h * 0x21u + c;
    if (keys)
        keys->add(h, s);
    return h;
}

std::string binString(uint32_t key, const BinKeys* keys)
{
    if (key == 0)
        return std::string();
    std::string s;
    if (keys && keys->find(key, &s))
        return s;
    static const char digits[] = "0123456789ABCDEF";
    s = "0x00000000";
    for (int i = 0; i < 8; ++i)
        s[9 - i] = digits[(key >> (i * 4)) & 0xF];
    return s;
}

} }
