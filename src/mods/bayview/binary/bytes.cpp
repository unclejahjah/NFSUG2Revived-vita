// Byte helpers of the Binary port.
#include "bytes.h"

namespace ug2 { namespace bin {

std::string Reader::text(size_t n)
{
    std::string s;
    const size_t end = n ? m_pos + n : m_size;
    if (n && !has(n))
    {
        m_ok = false;
        return s;
    }
    size_t p = m_pos;
    while (p < end && p < m_size && m_data[p])
        s.push_back(char(m_data[p++]));
    m_pos = n ? end : (p < m_size ? p + 1 : p);
    return s;
}

void Writer::text(const std::string& s, size_t n)
{
    if (!n)
    {
        bytes(reinterpret_cast<const uint8_t*>(s.data()), s.size());
        u8(0);
        return;
    }
    const size_t len = s.size() < n ? s.size() : n - 1;
    bytes(reinterpret_cast<const uint8_t*>(s.data()), len);
    zeros(n - len);
}

bool split(const uint8_t* data, size_t size, std::vector<Chunk>* out)
{
    out->clear();
    size_t at = 0;
    while (at + 8 <= size)
    {
        uint32_t id, len;
        memcpy(&id, data + at, 4);
        memcpy(&len, data + at + 4, 4);
        if (len > size - at - 8)
            return false;
        Chunk c;
        c.id = id;
        c.body.assign(data + at + 8, data + at + 8 + len);
        out->push_back(std::move(c));
        at += 8 + len;
    }
    return at == size;
}

void put(Writer& w, const Chunk& c)
{
    w.u32(c.id);
    w.u32(uint32_t(c.body.size()));
    w.bytes(c.body);
}

} }
