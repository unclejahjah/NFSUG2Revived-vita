// Byte reading and writing for the Binary 2.8.3 port (Nikki and Endscript by MaxHwoy, MIT): little-endian, bounds
// checked, Nikki's string and hash helpers.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace ug2 { namespace bin {

using Bytes = std::vector<uint8_t>;

// Nikki Bin.Hash: 33-multiply hash from 0xFFFFFFFF, case kept.
inline uint32_t hash(const std::string& s)
{
    uint32_t h = 0xFFFFFFFFu;
    for (unsigned char c : s)
        h = h * 33u + c;
    return h;
}

class Reader
{
public:
    Reader(const uint8_t* data, size_t size) : m_data(data), m_size(size) {}
    explicit Reader(const Bytes& b) : m_data(b.data()), m_size(b.size()) {}

    size_t pos() const { return m_pos; }
    size_t size() const { return m_size; }
    bool ok() const { return m_ok; }
    void seek(size_t p) { if (p > m_size) m_ok = false; else m_pos = p; }
    void skip(size_t n) { seek(m_pos + n); }
    bool has(size_t n) const { return m_ok && n <= m_size - m_pos; }

    uint8_t u8() { uint8_t v = 0; read(&v, 1); return v; }
    uint16_t u16() { uint16_t v = 0; read(&v, 2); return v; }
    uint32_t u32() { uint32_t v = 0; read(&v, 4); return v; }
    int32_t i32() { return int32_t(u32()); }
    int16_t i16() { return int16_t(u16()); }
    float f32() { float v = 0; read(&v, 4); return v; }
    Bytes bytes(size_t n) { Bytes b(has(n) ? n : 0); if (!b.empty()) read(b.data(), n); else if (n) m_ok = false; return b; }
    // NUL-terminated text in a field of n bytes (n = 0: up to the NUL).
    std::string text(size_t n = 0);
    const uint8_t* data() const { return m_data; }

private:
    void read(void* out, size_t n)
    {
        if (!has(n)) { m_ok = false; return; }
        memcpy(out, m_data + m_pos, n);
        m_pos += n;
    }
    const uint8_t* m_data;
    size_t m_size, m_pos = 0;
    bool m_ok = true;
};

class Writer
{
public:
    Bytes& out() { return m_out; }
    size_t pos() const { return m_out.size(); }
    void u8(uint8_t v) { m_out.push_back(v); }
    void u16(uint16_t v) { put(&v, 2); }
    void u32(uint32_t v) { put(&v, 4); }
    void i32(int32_t v) { put(&v, 4); }
    void f32(float v) { put(&v, 4); }
    void bytes(const uint8_t* p, size_t n) { m_out.insert(m_out.end(), p, p + n); }
    void bytes(const Bytes& b) { bytes(b.data(), b.size()); }
    void zeros(size_t n) { m_out.insert(m_out.end(), n, 0); }
    // Text and its NUL, padded with zeros to n bytes (cut to n - 1); n = 0: text and one NUL.
    void text(const std::string& s, size_t n = 0);
    void patch32(size_t at, uint32_t v) { memcpy(&m_out[at], &v, 4); }
    // Zeros up to the next multiple of a.
    void align(size_t a) { zeros((a - m_out.size() % a) % a); }

private:
    void put(const void* p, size_t n) { const uint8_t* b = static_cast<const uint8_t*>(p); m_out.insert(m_out.end(), b, b + n); }
    Bytes m_out;
};

// One chunk: id and body (without the 8-byte header).
struct Chunk
{
    uint32_t id = 0;
    Bytes body;
};

// Top-level chunks of a buffer; false when a size runs past the end.
bool split(const uint8_t* data, size_t size, std::vector<Chunk>* out);
void put(Writer& w, const Chunk& c);

} }
