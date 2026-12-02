// Baked visibility tables. File: "UGV1", track, cell size, counts; keys with positions, sorted cells, key references.

#include "visibility.h"
#include "game_folder.h"

#include <platform/config.h>
#include <platform/log.h>
#include <recomp.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace ug2 { namespace visibility {

bool g_on = false;

namespace
{

const uint32_t RaceTrack = 0x0089e7a0;     // race parameters: track number
const uint32_t PlayerViews[2] = {0x00832e50, 0x00832ec0};
const float PositionSlack = 0.5f;

struct Key
{
    uint32_t key;
    float x, y;
};

struct Cell
{
    int16_t cx, cy;
    uint32_t first, count;
};

struct Table
{
    int track = -1;
    float cellSize = 8.0f;
    std::vector<Key> keys;
    std::vector<Cell> cells;
    std::vector<uint32_t> refs;
};

Table s_table;
float s_lastX = NAN, s_lastY = NAN;
int s_cx = 0x7fffffff, s_cy = 0x7fffffff;
std::vector<uint32_t> s_slots;     // open addressing: key index + 1, 0 empty
uint32_t s_shift = 32, s_count = 0;

template <typename T>
bool readAll(FILE* f, std::vector<T>& v, uint32_t n)
{
    v.resize(n);
    return n == 0 || fread(v.data(), sizeof(T), n, f) == n;
}

void load(int track)
{
    s_table = Table();
    s_table.track = track;
    s_count = 0;
    s_cx = s_cy = 0x7fffffff;
    s_lastX = s_lastY = NAN;
    const std::string name = "visibility/" + std::to_string(track) + ".vis";
    std::string path = "app0:" + name;
    FILE* f = nullptr;
#ifdef DEV_TOOLS
    const std::string override = gameFolder() + "/" + name;
    if ((f = fopen(override.c_str(), "rb")))
        path = override;
#endif
    if (!f)
        f = fopen(path.c_str(), "rb");
    if (!f)
        return;
    char magic[4];
    uint32_t fileTrack = 0, keys = 0, cells = 0, refs = 0;
    float size = 0;
    bool ok = fread(magic, 4, 1, f) == 1 && memcmp(magic, "UGV1", 4) == 0 && fread(&fileTrack, 4, 1, f) == 1
              && fread(&size, 4, 1, f) == 1 && fread(&keys, 4, 1, f) == 1 && fread(&cells, 4, 1, f) == 1
              && fread(&refs, 4, 1, f) == 1 && int(fileTrack) == track && size >= 1.0f && keys < (1u << 20)
              && cells < (1u << 20) && refs < (1u << 24);
    ok = ok && readAll(f, s_table.keys, keys) && readAll(f, s_table.cells, cells) && readAll(f, s_table.refs, refs);
    fclose(f);
    for (const Cell& c : s_table.cells)
        ok = ok && c.first <= refs && c.count <= refs - c.first;
    for (uint32_t r : s_table.refs)
        ok = ok && r < keys;
    if (!ok)
    {
        pf::logError("visibility: %s is not a valid table for track %d, ignored", path.c_str(), track);
        s_table = Table();
        s_table.track = track;
        return;
    }
    s_table.cellSize = size;
    pf::logInfo("visibility: track %d: %u cells of %.0f m, %u objects, %u hidden entries (%s)", track, cells,
                double(size), keys, refs, path.c_str());
}

void select(int cx, int cy)
{
    s_cx = cx;
    s_cy = cy;
    s_count = 0;
    const Cell probe = {int16_t(cx), int16_t(cy), 0, 0};
    const auto less = [](const Cell& a, const Cell& b) { return a.cx != b.cx ? a.cx < b.cx : a.cy < b.cy; };
    const auto it = std::lower_bound(s_table.cells.begin(), s_table.cells.end(), probe, less);
    if (it == s_table.cells.end() || it->cx != cx || it->cy != cy || it->count == 0)
        return;
    uint32_t bits = 4;
    while ((1u << bits) < it->count * 2)
        ++bits;
    s_shift = 32 - bits;
    s_slots.assign(size_t(1) << bits, 0);
    for (uint32_t i = 0; i < it->count; ++i)
    {
        const uint32_t k = s_table.refs[it->first + i];
        uint32_t h = (s_table.keys[k].key * 2654435761u) >> s_shift;
        while (s_slots[h])
            h = (h + 1) & (uint32_t(s_slots.size()) - 1);
        s_slots[h] = k + 1;
    }
    s_count = it->count;
}

}

void configure()
{
    g_on = pf::Config::getBool("dev_visibility_tables", true);
}

bool hidden(uint32_t sec, uint32_t index, uint32_t inst, uint32_t ci)
{
    const uint32_t camera = rc::ld32(ci + 0x40);
    if (camera != PlayerViews[0] && camera != PlayerViews[1])
        return false;
    const int track = int(rc::ld32(RaceTrack));
    if (track != s_table.track)
        load(track);
    if (s_table.cells.empty())
        return false;
    const float x = rc::ldf32(ci + 0x60), y = rc::ldf32(ci + 0x64);
    if (x != s_lastX || y != s_lastY)
    {
        s_lastX = x;
        s_lastY = y;
        const int cx = int(std::floor(x / s_table.cellSize)), cy = int(std::floor(y / s_table.cellSize));
        if (cx != s_cx || cy != s_cy)
            select(cx, cy);
    }
    if (!s_count)
        return false;
    const uint32_t key = rc::ld32(sec + 0xc) << 16 | (index & 0xffff);
    const uint32_t mask = uint32_t(s_slots.size()) - 1;
    for (uint32_t h = (key * 2654435761u) >> s_shift; s_slots[h]; h = (h + 1) & mask)
    {
        const Key& k = s_table.keys[s_slots[h] - 1];
        if (k.key == key)
            return std::fabs(rc::ldf32(inst + 0x20) - k.x) < PositionSlack
                   && std::fabs(rc::ldf32(inst + 0x24) - k.y) < PositionSlack;
    }
    return false;
}

}}
