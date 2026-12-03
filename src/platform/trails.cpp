// optimised_light_trails: the light trails' full-screen fade and composite are drawn only over the 32-pixel cells
// with light, each kept live until its light has faded.

#include <platform/config.h>
#include <platform/log.h>
#include <platform/render.h>
#include <platform/switches.h>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pf { namespace render {

namespace
{

const uint32_t Cell = 32, MaxColumns = 32, MaxRows = 32, MaxRects = 160, TooMany = ~0u;
const uint8_t Life = 18; // frames until the slowest channel (x 0.667 a frame) has faded from 255
const float Margin = 2.0f;

struct Rect
{
    float x0, y0, x1, y1;
};

struct Trails
{
    const TextureStorage*   buffer = nullptr;
    uint32_t                frame = 0;
    uint8_t                 life[MaxRows][MaxColumns] = {};
#ifdef DEV_TOOLS
    uint32_t                frames = 0, sprites = 0, cuts[2] = {};
    double                  fading = 0.0, lit = 0.0, rects = 0.0, area = 0.0;
#endif
};
Trails s_trails;

// Full-target quad that multiplies the target by the trails' fade colour.
bool fadeDraw(const Frame& f, const Scene& s, const DrawCall& d)
{
    const DrawState& st = d.state;
    if (!s.target.color || !st.blendEnable || st.factorOutput != FactorColor || st.alphaTest || st.depthEnable
        || d.fragmentConstants == NoConstants)
        return false;
    const FragmentProgramInfo& info = fragmentProgram(FragmentProgram(st.fragmentProgram));
    const float* k = f.constants + d.fragmentConstants + info.blendFactor;
    float x0, y0, x1, y1;
    return info.blendFactor && std::fabs(k[0] - 120.0f / 255.0f) < 0.002f && std::fabs(k[1] - 90.0f / 255.0f) < 0.002f
        && std::fabs(k[2] - 170.0f / 255.0f) < 0.002f && quadBounds(f, d, &x0, &y0, &x1, &y1) && x0 <= 0.5f && y0 <= 0.5f
        && x1 >= float(s.width) - 0.75f && y1 >= float(s.height) - 0.75f;
}

// Full-screen quad that adds the trail buffer.
bool compositeDraw(const Frame& f, const Scene& s, const DrawCall& d, const TextureStorage* buffer)
{
    const DrawState& st = d.state;
    float x0, y0, x1, y1;
    return st.textures[0] == buffer && st.blendEnable && st.srcBlend == 2 && st.dstBlend == 2 && !st.factorOutput
        && !st.alphaTest && !st.depthEnable && s.width == f.width && s.height == f.height
        && quadBounds(f, d, &x0, &y0, &x1, &y1);
}

// Window rectangle of a world draw's vertices; false when a vertex is behind the eye or the draw is of another kind.
bool bounds(const Frame& f, const DrawCall& d, Rect* r)
{
    const VertexLayout& l = layout(d.state.layout);
    if (d.state.vertexProgram != VpWorld || d.vertexConstants == NoConstants || !d.vertices || !l.count
        || l.elements[0].usage != UsagePosition || l.elements[0].type != TypeFloat3)
        return false;
    const Viewport& vp = f.viewports[d.viewport];
    const float* m = f.constants + d.vertexConstants;
    *r = Rect{ 1e9f, 1e9f, -1e9f, -1e9f };
    for (uint32_t i = 0; i < d.vertexCount; ++i)
    {
        float p[3];
        memcpy(p, static_cast<const uint8_t*>(d.vertices) + i * l.stride + l.elements[0].offset, sizeof(p));
        const float w = p[0] * m[3] + p[1] * m[7] + p[2] * m[11] + m[15];
        if (!(w > 0.001f))
            return false;
        const float x = vp.x + ((p[0] * m[0] + p[1] * m[4] + p[2] * m[8] + m[12]) / w + 1.0f) * 0.5f * vp.width;
        const float y = vp.y + (1.0f - (p[0] * m[1] + p[1] * m[5] + p[2] * m[9] + m[13]) / w) * 0.5f * vp.height;
        r->x0 = std::min(r->x0, x);
        r->y0 = std::min(r->y0, y);
        r->x1 = std::max(r->x1, x);
        r->y1 = std::max(r->y1, y);
    }
    return r->x0 <= r->x1;
}

// Marks the cells of a rectangle.
void mark(Trails& t, Rect r, uint32_t columns, uint32_t rows)
{
    const auto cell = [](float v, uint32_t count) {
        return uint32_t(std::min(std::max(std::floor(v / float(Cell)), 0.0f), float(count - 1)));
    };
    if (r.x1 + Margin < 0.0f || r.y1 + Margin < 0.0f || r.x0 - Margin >= float(columns * Cell)
        || r.y0 - Margin >= float(rows * Cell))
        return;
    for (uint32_t y = cell(r.y0 - Margin, rows); y <= cell(r.y1 + Margin, rows); ++y)
        for (uint32_t x = cell(r.x0 - Margin, columns); x <= cell(r.x1 + Margin, columns); ++x)
            t.life[y][x] = Life;
}

// Live cells as rectangles in cells: row runs, equal ones in the rows below joined.
uint32_t rectangles(const Trails& t, uint32_t columns, uint32_t rows, Rect* out, uint32_t* cells)
{
    uint32_t count = 0, open = 0;
    *cells = 0;
    for (uint32_t y = 0; y < rows; ++y)
    {
        const uint32_t first = count;
        for (uint32_t x = 0; x < columns;)
        {
            if (!t.life[y][x])
            {
                ++x;
                continue;
            }
            uint32_t e = x;
            while (e < columns && t.life[y][e])
                ++e;
            *cells += e - x;
            bool joined = false;
            for (uint32_t i = open; i < first && !joined; ++i)
                if (out[i].x0 == float(x) && out[i].x1 == float(e) && out[i].y1 == float(y))
                {
                    out[i].y1 = float(y + 1);
                    joined = true;
                }
            if (!joined)
            {
                if (count == MaxRects)
                    return TooMany;
                out[count++] = Rect{ float(x), float(y), float(e), float(y + 1) };
            }
            x = e;
        }
        while (open < count && out[open].y1 < float(y + 1))
            ++open;
    }
    return count;
}

#ifdef DEV_TOOLS
// trails_log: averages of 100 frames.
void count(Trails& t, const Frame& f, const Scene& s, uint32_t fading, uint32_t lit, uint32_t rects, uint32_t all)
{
    static const bool log = NFSU_DEV_BOOL("trails_log", false);
    if (!log)
        return;
    ++t.frames;
    t.sprites += s.drawCount - 1;
    t.fading += 100.0 * fading / all;
    t.lit += 100.0 * lit / all;
    t.rects += rects;
    for (uint32_t n = 1; n < s.drawCount; ++n)
    {
        const DrawCall& d = f.draws[s.firstDraw + n];
        Rect r;
        if (bounds(f, d, &r))
            t.area += double(std::max(0.0f, std::min(r.x1, float(s.width)) - std::max(r.x0, 0.0f)))
                * std::max(0.0f, std::min(r.y1, float(s.height)) - std::max(r.y0, 0.0f)) / (double(s.width) * s.height);
        if (t.frame < 400 && n < 12 && d.state.textures[0])
        {
            const TextureDesc& td = d.state.textures[0]->desc;
            logInfo("trails: sprite texture %ux%u format %u levels %u, blend %u/%u, %u vertices, stride %u", td.width, td.height,
                    unsigned(td.format), unsigned(td.levels), unsigned(d.state.srcBlend), unsigned(d.state.dstBlend), d.vertexCount,
                    unsigned(layout(d.state.layout).stride));
        }
    }
    if (t.frames < 100)
        return;
    logInfo("trails: frame %u: %.1f sprites, %.2f screens of them, faded %.1f%% of the cells, composited %.1f%%, %.1f rectangles, %u fades and %u composites cut", f.index,
            t.sprites / 100.0, t.area / 100.0, t.fading / 100.0, t.lit / 100.0, t.rects / 100.0, t.cuts[0], t.cuts[1]);
    t.cuts[0] = t.cuts[1] = 0;
    t.frames = t.sprites = 0;
    t.fading = t.lit = t.rects = t.area = 0.0;
}
#endif

// Draws only the live cells of a full-target quad; false leaves it as it is.
bool cut(Frame& f, const Scene& s, DrawCall& d, const Rect* r, uint32_t count)
{
    const VertexLayout& l = layout(d.state.layout);
    const bool screen = d.state.vertexProgram == VpFixedScreen;
    float x0, y0, x1, y1;
    if ((!screen && d.state.vertexProgram != VpFilter) || d.count != 4 || l.stride > 64
        || !quadBounds(f, d, &x0, &y0, &x1, &y1))
        return false;
    if (!count)
    {
        d.count = 0;
        return true;
    }
    // Corner 0 is the left top one, 1 right top, 2 left bottom, 3 right bottom.
    uint8_t corner[4][64];
    float low[2] = { 1e9f, 1e9f };
    const uint8_t* v = static_cast<const uint8_t*>(d.vertices);
    float p[4][2];
    for (uint32_t i = 0; i < 4; ++i)
    {
        memcpy(p[i], v + i * l.stride + l.elements[0].offset, 8);
        low[0] = std::min(low[0], p[i][0]);
        low[1] = std::min(low[1], p[i][1]);
    }
    for (uint32_t i = 0; i < 4; ++i)
        memcpy(corner[(p[i][0] > low[0] ? 1 : 0) | ((p[i][1] > low[1]) == screen ? 2 : 0)], v + i * l.stride, l.stride);
    bool linear[64 / 4] = {};
    for (uint32_t e = 0; e < l.count; ++e)
    {
        const uint32_t words = uint32_t(l.elements[e].type) - TypeFloat1 + 1;
        if (l.elements[e].type > TypeFloat4)
            continue;
        for (uint32_t i = 0; i < words; ++i)
            linear[l.elements[e].offset / 4 + i] = true;
    }
    const uint32_t stride = l.stride / 4;
    float c[4][16];
    for (uint32_t i = 0; i < 4; ++i)
        memcpy(c[i], corner[i], l.stride);
    for (uint32_t i = 0; i < stride; ++i)
    {
        if (linear[i] ? std::fabs(c[1][i] + c[2][i] - c[0][i] - c[3][i]) > 1e-4f
                      : memcmp(&c[0][i], &c[1][i], 4) || memcmp(&c[0][i], &c[2][i], 4) || memcmp(&c[0][i], &c[3][i], 4))
            return false;
    }
    float* out = static_cast<float*>(allocateVertices(f, count * 6 * l.stride));
    if (!out)
        return false;
    d.vertices = out;
    for (uint32_t k = 0; k < count; ++k)
    {
        // Cell edges lie between pixel centres; the outer ones are the quad's.
        const float left = r[k].x0 > 0.0f ? r[k].x0 * Cell - 0.5f : x0, top = r[k].y0 > 0.0f ? r[k].y0 * Cell - 0.5f : y0;
        const float right = r[k].x1 * Cell < s.width ? r[k].x1 * Cell - 0.5f : x1;
        const float bottom = r[k].y1 * Cell < s.height ? r[k].y1 * Cell - 0.5f : y1;
        const float u[2] = { (left - x0) / (x1 - x0), (right - x0) / (x1 - x0) };
        const float w[2] = { (top - y0) / (y1 - y0), (bottom - y0) / (y1 - y0) };
        static const uint8_t order[6] = { 0, 1, 3, 0, 3, 2 };
        for (const uint8_t o : order)
            for (uint32_t i = 0; i < stride; ++i, ++out)
            {
                if (!linear[i])
                    memcpy(out, &c[0][i], 4);
                else
                    *out = c[0][i] + u[o & 1] * (c[1][i] - c[0][i]) + w[o >> 1] * (c[2][i] - c[0][i]);
            }
    }
    d.indices = nullptr;
    d.count = d.vertexCount = count * 6;
    d.state.primitive = PrimitiveTriangles;
    d.state.cullMode = 1;
    return true;
}

}

void trails(Frame& f)
{
    static const bool on = Config::getBool("optimised_light_trails", true);
    if (!on)
        return;
    Trails& t = s_trails;
    for (uint32_t i = 0; i < f.sceneCount; ++i)
    {
        const Scene& s = f.scenes[i];
        if (!s.drawCount || !fadeDraw(f, s, f.draws[s.firstDraw]))
            continue;
        const uint32_t columns = (s.width + Cell - 1) / Cell, rows = (s.height + Cell - 1) / Cell;
        if (columns > MaxColumns || rows > MaxRows)
            return;
        // After a frame without trails the buffer's contents are unknown.
        const bool fresh = t.buffer != s.target.color || t.frame + 1 != f.index;
        t.buffer = s.target.color;
        t.frame = f.index;
        Rect rects[MaxRects];
        uint32_t fading = 0, lit = 0, cutFade = 0, cutComposite = 0;
        for (uint32_t y = 0; y < rows; ++y)
            for (uint32_t x = 0; x < columns; ++x)
                t.life[y][x] = fresh ? Life : t.life[y][x] ? uint8_t(t.life[y][x] - 1) : 0;
        const uint32_t fadeCount = rectangles(t, columns, rows, rects, &fading);
        if (fadeCount != TooMany)
            cutFade = cut(f, s, f.draws[s.firstDraw], rects, fadeCount);
        for (uint32_t n = 1; n < s.drawCount; ++n)
        {
            const DrawCall& d = f.draws[s.firstDraw + n];
            Rect r;
            if (d.count)
                mark(t, bounds(f, d, &r) ? r : Rect{ 0.0f, 0.0f, float(s.width), float(s.height) }, columns, rows);
        }
        const uint32_t litCount = rectangles(t, columns, rows, rects, &lit);
        for (uint32_t k = i + 1; k < f.sceneCount && litCount != TooMany; ++k)
            for (uint32_t n = 0; n < f.scenes[k].drawCount; ++n)
            {
                DrawCall& d = f.draws[f.scenes[k].firstDraw + n];
                if (d.count && compositeDraw(f, f.scenes[k], d, t.buffer))
                    cutComposite += cut(f, f.scenes[k], d, rects, litCount);
            }
#ifdef DEV_TOOLS
        t.cuts[0] += cutFade;
        t.cuts[1] += cutComposite;
        count(t, f, s, fading, lit, litCount, columns * rows);
#else
        (void)cutFade;
        (void)cutComposite;
#endif
        return;
    }
}

}}
