// JDLZ and RAWW of the Binary port; HUFF in huff.cpp.
#include "lz.h"

namespace ug2 { namespace bin {

bool unhuff(const uint8_t* data, size_t size, Bytes* out);

namespace {

uint32_t get32(const uint8_t* p)
{
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

bool unjdlz(const uint8_t* d, size_t size, Bytes* out)
{
    const uint32_t unpacked = get32(d + 8), total = get32(d + 12);
    if (total > size || total < 0x12)
        return false;
    out->assign(unpacked, 0);
    size_t n = 0, src = 0x12;
    long left = long(total) - 0x12;
    uint32_t f1 = d[0x10] | 0x100u, f2 = d[0x11] | 0x100u;
    while (left > 0)
    {
        if (f1 & 1)
        {
            if (src + 2 > total)
                return false;
            const uint32_t b0 = d[src], b1 = d[src + 1];
            uint32_t len, dist;
            if (f2 & 1)
            {
                len = (((b0 & 0xF0) << 4) | b1) + 3;
                dist = (b0 & 0xF) + 1;
            }
            else
            {
                dist = (((b0 & 0xE0) << 3) | b1) + 0x11;
                len = (b0 & 0x1F) + 3;
            }
            if (dist > n || len > unpacked - n)
                return false;
            for (uint32_t i = 0; i < len; ++i, ++n)
                (*out)[n] = (*out)[n - dist];
            f2 >>= 1;
            src += 2;
            left -= 2;
        }
        else
        {
            if (n < unpacked)
            {
                if (src >= total)
                    return false;
                (*out)[n++] = d[src++];
            }
            left -= 1;
        }
        f1 >>= 1;
        if (f1 == 1 && left > 0)
        {
            f1 = d[src++] | 0x100u;
            --left;
        }
        if (f2 == 1 && left > 0)
        {
            f2 = d[src++] | 0x100u;
            --left;
        }
    }
    return n == unpacked;
}

}

bool packed(const uint8_t* data, size_t size)
{
    if (size < 0x10)
        return false;
    const uint32_t m = get32(data);
    return m == Raww || m == Jdlz || m == Huff || m == Comp;
}

bool unpack(const uint8_t* data, size_t size, Bytes* out)
{
    if (size < 0x10)
        return false;
    const uint32_t m = get32(data), unpacked = get32(data + 8);
    if (m == Raww)
    {
        if (unpacked > size - 0x10)
            return false;
        out->assign(data + 0x10, data + 0x10 + unpacked);
        return true;
    }
    if (m == Jdlz)
        return unjdlz(data, size, out);
    if (m == Huff)
        return unhuff(data, size, out);
    return false;
}

Bytes raww(const uint8_t* data, size_t size)
{
    Writer w;
    w.u32(Raww);
    w.u8(1);
    w.u8(0x10);
    w.u16(0);
    w.u32(uint32_t(size));
    w.u32(uint32_t(size + 0x10));
    w.bytes(data, size);
    return std::move(w.out());
}

} }
