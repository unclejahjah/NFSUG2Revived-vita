// HUFF block decode of the Binary port, rebuilt from the game's own decoder (SPEED2.EXE 0x5744c0 and 0x573840).
#include "lz.h"

namespace ug2 { namespace bin {

namespace {

const uint32_t Escaped = 0x60, Long = 0x40;

struct Bits
{
    const uint8_t* src;
    const uint8_t* end;
    uint32_t bits = 0, buf = 0;
    int32_t cnt = -16;  // valid bits in `bits` minus 16
    size_t over = 0;    // bytes read past the end

    uint32_t next16()
    {
        uint32_t v = 0;
        for (int i = 0; i < 2; ++i, ++src)
            v = (v << 8) | (src < end ? *src : (++over, 0u));
        return v;
    }
    void refill()
    {
        if (cnt < 0)
        {
            buf = (buf << 16) | next16();
            bits = buf << (uint32_t(-cnt) & 31);
            cnt += 16;
        }
    }
    uint32_t get(uint32_t n)
    {
        const uint32_t v = bits >> ((32 - n) & 31);
        bits <<= n & 31;
        cnt -= int32_t(n);
        refill();
        return v;
    }
    // The game's variable-length count; false past 30 bits.
    bool num(uint32_t* out)
    {
        if (int32_t(bits) < 0)
        {
            *out = get(3) - 4;
            return true;
        }
        uint32_t n = 2;
        if (bits & 0xFFFF0000u)
        {
            do
            {
                bits <<= 1;
                ++n;
            } while (int32_t(bits) >= 0);
            cnt += 1 - int32_t(n);
            bits <<= 1;
            refill();
        }
        else
        {
            uint32_t one;
            do
            {
                one = bits >> 31;
                ++n;
                bits <<= 1;
                --cnt;
                refill();
                if (n > 30)
                    return false;
            } while (!one);
        }
        if (n > 30)
            return false;
        uint32_t v;
        if (n > 16)
        {
            v = get(n - 16) << 16;
            v |= get(16);
        }
        else
            v = get(n);
        *out = v + (1u << n) - 4;
        return true;
    }
};

bool decode(const uint8_t* data, size_t size, size_t expect, Bytes* out)
{
    Bits b{ data, data + size };
    b.refill();
    uint32_t type = b.get(16), hi;
    if (type & 0x8000)
    {
        if (type & 0x100)
        {
            b.get(16);
            b.get(16);
        }
        type &= ~0x100u;
        hi = b.get(16);
    }
    else
    {
        if (type & 0x100)
        {
            b.get(8);
            b.get(16);
        }
        type &= ~0x100u;
        hi = b.get(8);
    }
    const uint32_t ulen = (hi << 16) | b.get(16);
    const uint8_t escape = uint8_t(b.get(8));
    if (ulen != expect)
        return false;

    uint32_t count[34] = {}, limit[34], offset[34] = {};
    for (uint32_t& l : limit)
        l = 0xFFFFFFFFu;
    uint32_t code = 0, total = 0, i = 1;
    for (;;)
    {
        if (i > 32)
            return false;
        code <<= 1;
        offset[i] = code - total;
        uint32_t n;
        if (!b.num(&n))
            return false;
        count[i] = n;
        code += n;
        total += n;
        const uint32_t lim = n ? (code << ((16 - i) & 31)) & 0xFFFF : 0;
        limit[i++] = lim;
        if (n && !lim)
            break;
    }
    const uint32_t maxlen = i - 1;
    limit[maxlen] = 0xFFFFFFFFu;
    if (total > 256)
        return false;

    uint8_t used[256] = {}, sym[256] = {}, last = 0xFF;
    for (uint32_t j = 0; j < total; ++j)
    {
        uint32_t n;
        if (!b.num(&n))
            return false;
        uint64_t k = uint32_t(n + 1) ? uint32_t(n + 1) : (1ull << 32);
        const uint64_t unused = 256 - j;
        k = (k - 1) % unused + 1;
        do
        {
            ++last;
            if (!used[last])
                --k;
        } while (k);
        used[last] = 1;
        sym[j] = last;
    }

    uint8_t lentab[256], *symtab = used;
    memset(lentab, Long, sizeof lentab);
    uint32_t pos = 0, sp = 0, escLen = 0;
    for (uint32_t len = 1, shift = 7; len <= maxlen && int32_t(shift) > -1; ++len, --shift)
    {
        const uint32_t width = 1u << shift;
        for (uint32_t c = 0; c < count[len]; ++c)
        {
            if (sp >= total || pos + width > 256)
                return false;
            const uint8_t s = sym[sp++];
            uint8_t v = uint8_t(len);
            if (s == escape)
            {
                escLen = len;
                v = Escaped;
            }
            memset(lentab + pos, v, width);
            memset(symtab + pos, s, width);
            pos += width;
        }
    }

    out->assign(ulen, 0);
    uint8_t* o = out->data();
    size_t n = 0;
    for (;;)
    {
        const uint32_t top = b.bits >> 24, len = lentab[top];
        b.cnt -= int32_t(len);
        if (b.cnt >= 0)
        {
            if (n >= ulen)
                return false;
            o[n++] = symtab[top];
            b.bits <<= len & 31;
            continue;
        }
        b.cnt += 16;
        if (b.cnt >= 0)
        {
            if (n >= ulen)
                return false;
            o[n++] = symtab[top];
            b.buf = (b.buf << 16) | b.next16();
            b.bits = b.buf << (uint32_t(16 - b.cnt) & 31);
            continue;
        }
        b.cnt += int32_t(len) - 16;
        uint32_t l;
        if (len == Escaped)
            l = escLen;
        else
        {
            const uint32_t top16 = b.bits >> 16;
            l = 8;
            do
                ++l;
            while (l < maxlen && top16 >= limit[l]);
        }
        if (l == 0 || l > maxlen)
            return false;
        const uint32_t at = (b.bits >> ((32 - l) & 31)) - offset[l];
        b.bits <<= l & 31;
        b.cnt -= int32_t(l);
        if (at >= total)
            return false;
        const uint8_t s = sym[at];
        b.refill();
        if (s != escape)
        {
            if (n >= ulen)
                return false;
            o[n++] = s;
            continue;
        }
        uint32_t run;
        if (!b.num(&run))
            return false;
        if (run)
        {
            if (n == 0 || run > ulen - n)
                return false;
            memset(o + n, o[n - 1], run);
            n += run;
            continue;
        }
        if (b.get(1))
            break;
        if (n >= ulen)
            return false;
        o[n++] = uint8_t(b.get(8));
    }
    if (n != ulen || b.over > 8)
        return false;

    if (type == 0x32FB || type == 0xB2FB)
    {
        uint8_t c = 0;
        for (uint8_t& x : *out)
            x = c = uint8_t(c + x);
    }
    else if (type == 0x34FB || type == 0xB4FB)
    {
        uint32_t c = 0, d = 0;
        for (uint8_t& x : *out)
        {
            c += x;
            d += c;
            x = uint8_t(d);
        }
    }
    return true;
}

}

bool unhuff(const uint8_t* data, size_t size, Bytes* out)
{
    if (size < 0x10 || data[4] != 1)
        return false;
    uint32_t unpacked, stream;
    memcpy(&unpacked, data + 8, 4);
    memcpy(&stream, data + 12, 4);
    if (stream > size - 0x10)
        return false;
    return decode(data + 0x10, stream, unpacked, out);
}

} }
