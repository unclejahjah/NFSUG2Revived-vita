// Colour maths of the fragment programs: half with HALF (the _half programs, setting shader_precision), float
// otherwise. Texture coordinates, fog and depth varyings and the alpha test stay float.
#ifdef HALF
#define colour half
#define colour3 half3
#define colour4 half4
#define TEX2D(s, t) h4tex2D(s, t)
#define TEX2DPROJ(s, t) h4tex2Dproj(s, t)
#define TEXCUBE(s, t) h4texCUBE(s, t)
#else
#define colour float
#define colour3 float3
#define colour4 float4
#define TEX2D(s, t) tex2D(s, t)
#define TEX2DPROJ(s, t) tex2Dproj(s, t)
#define TEXCUBE(s, t) texCUBE(s, t)
#endif
