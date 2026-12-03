// Direct3D 9 primitive types as the layer draws them: vertex counts, and line strips as line lists.
#ifndef WINAPI_D3D9_PRIMITIVES_H_
#define WINAPI_D3D9_PRIMITIVES_H_

#include <cstdint>

namespace win32 { namespace d3d9 {

enum PrimitiveType : uint32_t
{
    D3DPT_POINTLIST = 1, D3DPT_LINELIST = 2, D3DPT_LINESTRIP = 3, D3DPT_TRIANGLELIST = 4, D3DPT_TRIANGLESTRIP = 5,
    D3DPT_TRIANGLEFAN = 6
};

// Vertices a draw of count primitives reads; 0 for points.
inline uint32_t primitiveVertices(uint32_t type, uint32_t count)
{
    switch (type)
    {
    case D3DPT_LINELIST:      return count * 2;
    case D3DPT_LINESTRIP:     return count + 1;
    case D3DPT_TRIANGLELIST:  return count * 3;
    case D3DPT_TRIANGLESTRIP:
    case D3DPT_TRIANGLEFAN:   return count + 2;
    default:                  return 0;
    }
}

// Line list indices of a strip of count lines; null indices mean 0, 1, 2...
inline void stripToLines(const uint16_t* indices, uint32_t count, uint16_t* out)
{
    for (uint32_t i = 0; i < count; ++i)
    {
        out[2 * i] = indices ? indices[i] : uint16_t(i);
        out[2 * i + 1] = indices ? indices[i + 1] : uint16_t(i + 1);
    }
}

}}

#endif /* !WINAPI_D3D9_PRIMITIVES_H_ */
