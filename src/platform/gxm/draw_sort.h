#ifndef PLATFORM_GXM_DRAW_SORT_H_
#define PLATFORM_GXM_DRAW_SORT_H_

// alpha_draw_order=sorted: a depth-tested scene's alpha-tested draws move after the opaque draws (FrameRenderer::
// sortScene). Separate from gxm_render.cpp for the host test.

#include <platform/render.h>
#include <cstdint>
#include <cstring>
#include <vector>

namespace pf { namespace gxm
{

enum SortClass
{
    SortFixed,          // stays in place; no draw moves across it
    SortOpaque,
    SortDiscard
};

inline SortClass sortClass(const render::DrawCall& d, const render::TextureStorage* target)
{
    if (!d.count)
        return SortOpaque;
    const render::DrawState& s = d.state;
    // D3DCMP_LESS 2, D3DCMP_LESSEQUAL 4.
    if (s.vertexProgram == render::VpClear || s.blendEnable || s.colorMask != 0xf || !s.depthEnable || !s.depthWrite
        || (s.depthFunc != 2 && s.depthFunc != 4))
        return SortFixed;
    for (const render::TextureStorage* t : s.textures)
        if (t && t == target)
            return SortFixed;
    return s.alphaTest ? SortDiscard : SortOpaque;
}

// Every cache line of a draw.
inline void prefetchDraw(const render::DrawCall* d)
{
    const char* p = reinterpret_cast<const char*>(d);
    __builtin_prefetch(p);
    __builtin_prefetch(p + 32);
    __builtin_prefetch(p + 64);
    __builtin_prefetch(p + sizeof(render::DrawCall) - 1);
}

// An alpha-tested draw not placed yet.
struct HeldDraw
{
    const void*             vertices;
    const uint16_t*         indices;
    uint32_t                count;
    uint32_t                index;
};

// Bit of a draw's first vertex in the 256-bit filter of the held draws.
inline uint32_t geometrySlot(const void* vertices)
{
    const uintptr_t v = uintptr_t(vertices);
    return uint32_t((v >> 4) ^ (v >> 12)) & 255;
}

// Reorders count draw indices: alpha-tested draws wait until a fixed draw, or a draw of the same geometry, then go
// first; the rest keep their order.
inline void sortDraws(const render::DrawCall* draws, uint32_t* order, uint32_t count,
                      const render::TextureStorage* target, std::vector<HeldDraw>& held)
{
    held.clear();
    uint32_t filter[8] = {};
    uint32_t out = 0;
    for (uint32_t n = 0; n < count; ++n)
    {
        const uint32_t index = order[n];
        if (n + 4 < count)
            prefetchDraw(&draws[order[n + 4]]);
        const render::DrawCall& d = draws[index];
        const SortClass c = sortClass(d, target);
        const uint32_t slot = geometrySlot(d.vertices);
        if (c == SortDiscard)
        {
            held.push_back(HeldDraw{ d.vertices, d.indices, d.count, index });
            filter[slot >> 5] |= 1u << (slot & 31);
            continue;
        }
        bool release = c == SortFixed;
        // The same geometry drawn again stays after its alpha-tested draw.
        if (!release && (filter[slot >> 5] & (1u << (slot & 31))))
        {
            for (const HeldDraw& e : held)
            {
                if (e.vertices == d.vertices && e.indices == d.indices && e.count == d.count)
                {
                    release = true;
                    break;
                }
            }
        }
        if (release)
        {
            for (const HeldDraw& e : held)
                order[out++] = e.index;
            held.clear();
            memset(filter, 0, sizeof(filter));
        }
        order[out++] = index;
    }
    for (const HeldDraw& e : held)
        order[out++] = e.index;
    held.clear();
}

}}

#endif
