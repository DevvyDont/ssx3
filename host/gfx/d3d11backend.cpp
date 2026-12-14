// Host platform layer: plat/gfx, the D3D11 back end (see d3d11backend.h). Windows only; elsewhere the factory
// returns 0. Plain C-style COM: every D3D11 / DXGI method is __stdcall through its interface's vtable, and nothing
// here calls libc++ (the host's C++ members are cdecl on Windows: host_win32.cdecl_members).

#include "d3d11backend.h"

#ifndef _WIN32

cGfxBackend* GfxCreateD3D11Backend()
{
    return 0;
}

#else /* _WIN32 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dxgi1_5.h>
#include <d3dcompiler.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "console.h"
#include "dlssbridge.h"
#include "framedump.h"
#include "framepace.h"
#include "fsr1.h"
#include "perfoverlay.h"
#include "uipass.h"
#include "versionlabel.h"
#include "../plat/eekernel.h"
#include "../plat/hostlog.h"
#include "../plat/perf.h"
#include "../plat/settings.h"
#include "../plat/window.h"

#include <math.h>

/** The vertex layout below reads sGfxVertex in place. */
typedef char tGfxVertexIs28Bytes[sizeof(sGfxVertex) == 28 ? 1 : -1];

/**
 * The shaders. Draw*: one run of the draw list (GS semantics, see d3d11backend.h); colours and texels are handled as
 * the GS's integer bytes (floor after each >> 7 step, as the software back end). Present*: the frame (t0) through the
 * display multiplier into the window or the dump target, a triangle covering the viewport.
 */
static const char kShaderSource[] =
    "cbuffer cDraw : register(b0)\n"
    "{\n"
    "    float4 gTfx;      // x: eGfxTexFunc, y: textured, z: perspective-correct UV, w: 1 = UV at the pixel's own\n"
    "                      // point (no attribute shift: round RF1, characters)\n"
    "    float4 gTest;     // x: alpha test, y: eGfxAlphaFunc, z: AREF, w: 1 = draw the pixels that fail\n"
    "    float4 gBlend;    // x: the Cs term's factor (SourceTerm), y: its sign, z: FIX / 128\n"
    "    float4 gLod;      // x: the texture's LOD bias (K / 16), y: its top mip level, z: 1 = mipmapped (3D)\n"
    "};\n"
    "cbuffer cPresent : register(b1)\n"
    "{\n"
    "    float4 gScale;    // the display copy's RGB multiplier / 128; w: the brightness gamma (1: none)\n"
    "    float4 gUvRect;   // the frame's picture: UV origin and size (round S8)\n"
    "};\n"
    "cbuffer cTerrain : register(b2)\n"
    "{\n"
    "    row_major float4x4 gClip;   // world -> the list's clip space (sGfxView)\n"
    "};\n"
    "cbuffer cModel : register(b3)\n"
    "{\n"
    "    row_major float4x4 gObjClip; // a mesh record's model vertex -> clip (object matrix x view)\n"
    "};\n"
    "cbuffer cTerrainLod : register(b4)\n"
    "{\n"
    "    float4 gBaseLod;  // the base texture's x: LOD bias, y: top mip level\n"
    "};\n"
    "cbuffer cPass : register(b5)\n"
    "{\n"
    "    float4 gPassA;    // full-screen passes (round S7): per pass, see the Pass shaders\n"
    "    float4 gPassB;\n"
    "    float4 gPassC;\n"
    "    float4 gPassD;\n"
    "    float4 gFogTable[64]; // depth fog: the alpha per GS Z >> 8, four to an entry\n"
    "};\n"
    "cbuffer cSpace : register(b6)\n"
    "{\n"
    "    float4 gSpaceA;   // the draw's space (round S8): x, y half its logical size; z, w device pixels per unit\n"
    "    float4 gSpaceB;   // x, y its origin in the target (device pixels); z, w 2 / the target's size\n"
    "    float4 gSpaceC;   // x, y (A.zw - 1) / 2: the attribute shift; z the GS LOD's resolution shift\n"
    "    float4 gSpaceD;   // round A1 (TAA): x, y the 3D's jitter (device pixels); z the textures' LOD bias\n"
    "};\n"
    "#ifdef TAA\n"
    "cbuffer cMotion : register(b7)\n"
    "{\n"
    "    row_major float4x4 gPrevClip; // round A1: the draw's vertex -> clip in the previous picture (records)\n"
    "    float4 gMotion;   // x: 1 = the draw has motion vectors (records); y: the reactive mask's weight\n"
    "};\n"
    "#define SAMPLE_HW(uv) gTexture.SampleBias(gSampler, uv, gSpaceD.z)\n"
    "#else\n"
    "#define SAMPLE_HW(uv) gTexture.Sample(gSampler, uv)\n"
    "#endif\n"

    "Texture2D gTexture : register(t0);\n"
    "Texture2D gLightPage : register(t1);\n"
    "Texture2D gDepth : register(t2);\n"
    "Texture2D gGlow : register(t3);\n"
    "#ifdef MSAA\n"
    "// round S8: the multisampled frame copy and depth, read per sample (the pass runs once per sample)\n"
    "Texture2DMS<float4> gFrameMs : register(t4);\n"
    "Texture2DMS<float4> gDepthMs : register(t5);\n"
    "#define PASS_IN sPresentOut i, uint s : SV_SampleIndex\n"
    "#define FRAME_AT(p) gFrameMs.Load(int2(p), s)\n"
    "#define DEPTH_AT(p) gDepthMs.Load(int2(p), s).r\n"
    "#else\n"
    "#define PASS_IN sPresentOut i\n"
    "#define FRAME_AT(p) gTexture.Load(int3(p, 0))\n"
    "#define DEPTH_AT(p) gDepth.Load(int3(p, 0)).r\n"
    "#endif\n"

    "SamplerState gSampler : register(s0);\n"
    "SamplerState gLightSampler : register(s1);\n"
    "\n"
    "struct sDrawIn { float4 mPos : POSITION; float2 mUv : TEXCOORD0; float4 mColour : COLOR0; };\n"
    "struct sDrawOut {\n"
    "    float4 mPos : SV_Position;\n"
    "    float2 mUvPersp : TEXCOORD0;\n"
    "    noperspective float2 mUvAffine : TEXCOORD1;\n"
    "    noperspective float4 mColour : COLOR0;\n"
    "    float mW : TEXCOORD2;            // clip w (the GS LOD: log2(1 / Q))\n"
    "#ifdef TAA\n"
    "    float4 mCur : TEXCOORD3;          // round A1: the clip position now and in the previous picture\n"
    "    float4 mPrev : TEXCOORD4;\n"
    "#endif\n"
    "};\n"
    "\n"
    "// as the software back end: the GS's 1/16-pixel vertex grid (XYZ2 is 12.4 fixed point), here 1/16 of a\n"
    "// device pixel of the draw's space (cSpace: the list's 640 x 448 clip space onto the target at N device\n"
    "// pixels per unit, round S8); and the GS samples pixel (i, j) at (i, j), D3D at (i + 0.5, j + 0.5): the\n"
    "// picture moves half a device pixel (DrawPs moves the attributes back the rest of half a GS pixel). Depth is\n"
    "// reversed: 1 - z / w, the GS's Z sense (1 near, 0 far), so the GS's GEQUAL is GREATER_EQUAL (and float depth\n"
    "// keeps its precision far out)\n"
    "float4 GsPosition(float4 p)\n"
    "{\n"
    "    float4 o = p;\n"
    "    float2 n = gSpaceA.xy * gSpaceA.zw;\n"
    "    if (p.w > 0.0) {\n"
    "        float2 s = float2(p.x / p.w + 1.0, 1.0 - p.y / p.w) * n;\n"
    "        s = floor(s * 16.0 + 0.5) / 16.0 + 0.5 + gSpaceB.xy;\n"
    "        o.xy = float2(s.x * gSpaceB.z - 1.0, 1.0 - s.y * gSpaceB.w) * p.w;\n"
    "    } else {\n"
    "        o.x = p.x * n.x * gSpaceB.z + p.w * ((n.x + gSpaceB.x + 0.5) * gSpaceB.z - 1.0);\n"
    "        o.y = p.y * n.y * gSpaceB.w + p.w * (1.0 - (n.y + gSpaceB.y + 0.5) * gSpaceB.w);\n"
    "    }\n"
    "#ifdef TAA\n"
    "    o.xy += float2(gSpaceD.x * gSpaceB.z, -gSpaceD.y * gSpaceB.w) * p.w;   // round A1: the jitter\n"
    "#endif\n"
    "    o.z = p.w - p.z;\n"
    "    return o;\n"
    "}\n"
    "\n"
    "sDrawOut DrawVs(sDrawIn v)\n"
    "{\n"
    "    sDrawOut o;\n"
    "    o.mPos = GsPosition(v.mPos);\n"
    "    o.mUvPersp = v.mUv;\n"
    "    o.mUvAffine = v.mUv;\n"
    "    o.mColour = round(v.mColour * 255.0);\n"
    "    o.mW = v.mPos.w;\n"
    "#ifdef TAA\n"
    "    o.mCur = v.mPos;\n"
    "    o.mPrev = v.mPos;\n"
    "#endif\n"
    "    return o;\n"
    "}\n"
    "\n"
    "// world model meshes (round S3, RENDERER3D.md §3.1): a record's context through its object x view matrix;\n"
    "// the pixel stage is DrawPs (the GS state of the record's draw)\n"
    "#ifdef TAA\n"
    "struct sModelIn { float3 mPos : POSITION; float2 mUv : TEXCOORD0; float4 mColour : COLOR0;\n"
    "                  float3 mPrevPos : TEXCOORD5; };   // round A1: the vertex in the previous picture\n"
    "#else\n"
    "struct sModelIn { float3 mPos : POSITION; float2 mUv : TEXCOORD0; float4 mColour : COLOR0; };\n"
    "#endif\n"
    "\n"
    "sDrawOut ModelVs(sModelIn v)\n"
    "{\n"
    "    sDrawOut o;\n"
    "    float4 c = mul(float4(v.mPos, 1.0), gObjClip);\n"
    "    o.mPos = GsPosition(c);\n"
    "    o.mUvPersp = v.mUv;\n"
    "    o.mUvAffine = v.mUv;\n"
    "    o.mColour = round(v.mColour * 255.0);\n"
    "    o.mW = c.w;\n"
    "#ifdef TAA\n"
    "    o.mCur = c;\n"
    "    o.mPrev = mul(float4(v.mPrevPos, 1.0), gPrevClip);\n"
    "#endif\n"
    "    return o;\n"
    "}\n"
    "\n"
    "// the GS LOD (TEX1 LCM 0, L 0): log2(1 / Q) + K, clamped to the mip levels (GfxMipLevel)\n"
    "float MipLevel(float w, float k, float top)\n"
    "{\n"
    "    return w > 0.0 ? clamp(log2(w) + k - gSpaceC.z, 0.0, top) : 0.0;\n"
    "}\n"
    "\n"
    "bool AlphaPasses(int func, float a, float ref)\n"
    "{\n"
    "    if (func == 0) return false;\n"
    "    if (func == 2) return a < ref;\n"
    "    if (func == 3) return a <= ref;\n"
    "    if (func == 4) return a == ref;\n"
    "    if (func == 5) return a >= ref;\n"
    "    if (func == 6) return a > ref;\n"
    "    if (func == 7) return a != ref;\n"
    "    return true;\n"
    "}\n"
    "\n"
    "float4 DrawPs(sDrawOut i) : SV_Target\n"
    "{\n"
    "    float4 c = floor(i.mColour + 0.001);\n"
    "    if (gTfx.y > 0.5) {\n"
    "        float2 uv = gTfx.z > 0.5 ? i.mUvPersp : i.mUvAffine;\n"
    "        if (gTfx.w < 0.5)                                 // at the GS pixel's own sample point (round RF1:\n"
    "            uv -= ddx(uv) * gSpaceC.x + ddy(uv) * gSpaceC.y;   // not for characters, see drawMesh)\n"
    "        float4 t;\n"
    "        if (gLod.z > 1.5)\n"
    "            t = SAMPLE_HW(uv);                           // the hardware's LOD (anisotropic)\n"
    "        else\n"
    "            t = gTexture.SampleLevel(gSampler, uv,\n"
    "                                     gLod.z > 0.5 ? MipLevel(i.mW, gLod.x + gLod.w, gLod.y) : 0.0);\n"
    "        t = floor(t * 255.0 + 0.5);\n"

    "        int tfx = (int)gTfx.x;\n"
    "        if (tfx == 1) {\n"
    "            c = t;\n"
    "        } else if (tfx >= 2) {\n"
    "            c.rgb = floor(t.rgb * c.rgb / 128.0) + c.a;\n"
    "            c.a = tfx == 2 ? t.a + c.a : t.a;\n"
    "        } else {\n"
    "            c = floor(t * c / 128.0);\n"
    "        }\n"
    "        c = min(c, 255.0);\n"
    "    }\n"
    "    if (gTest.x > 0.5 && AlphaPasses((int)gTest.y, c.a, gTest.z) == (gTest.w > 0.5))\n"
    "        discard;\n"
    "    // the GS floors each blend ((A - B) * C >> 7), the frame keeps 16 bits: Cs moves the result 0.499 / 255\n"
    "    // down, and the present rounds\n"
    "    float3 rgb = c.rgb / 255.0;\n"
    "    int k = (int)gBlend.x;\n"
    "    float a = min(c.a / 128.0, 1.0);\n"
    "    if (k >= 6)  // round G1: Cd x (1 + C), blended as C x Cd + Cd\n"
    "        return float4(float3(1.0, 1.0, 1.0) * (k == 6 ? a : gBlend.z), c.a / 128.0);\n"
    "    float f = k == 1 ? a : k == 2 ? 1.0 - a : k == 3 ? gBlend.z : k == 4 ? 1.0 - gBlend.z : 1.0;\n"
    "    if (k != 0 && f > 0.0)\n"
    "        rgb = saturate(rgb - gBlend.y * (0.499 / 255.0) / f);\n"
    "    return float4(rgb, c.a / 128.0);\n"
    "}\n"
    "\n"
    "// the terrain (round S2, RENDERER3D.md §3.2): a patch grid in one pass, the PS2's base pass then its\n"
    "// lightmap pass (ALPHA_2 mode 8 on the base pass's colour: Cv = ((Cd - Cs) * As >> 7), COLCLAMP), as\n"
    "// GfxTerrainShade; the frame alpha is the base pass's (round V2: FRAME_2 masks the lightmap pass's)\n"
    "struct sTerrainIn { float3 mPos : POSITION; float2 mUv : TEXCOORD0; float2 mLightUv : TEXCOORD1; };\n"
    "struct sTerrainOut {\n"
    "    float4 mPos : SV_Position;\n"
    "    float2 mUv : TEXCOORD0;\n"
    "    float2 mLightUv : TEXCOORD1;\n"
    "    float mW : TEXCOORD2;\n"
    "#ifdef TAA\n"
    "    float4 mCur : TEXCOORD3;\n"
    "    float4 mPrev : TEXCOORD4;\n"
    "#endif\n"
    "};\n"
    "\n"
    "sTerrainOut TerrainVs(sTerrainIn v)\n"
    "{\n"
    "    sTerrainOut o;\n"
    "    float4 c = mul(float4(v.mPos, 1.0), gClip);\n"
    "    o.mPos = GsPosition(c);\n"
    "    o.mW = c.w;\n"
    "    o.mUv = v.mUv;\n"
    "    o.mLightUv = v.mLightUv;\n"
    "#ifdef TAA\n"
    "    o.mCur = c;\n"
    "    o.mPrev = mul(float4(v.mPos, 1.0), gPrevClip);\n"
    "#endif\n"
    "    return o;\n"
    "}\n"
    "\n"
    "float4 TerrainPs(sTerrainOut i) : SV_Target\n"
    "{\n"
    "    float4 b;\n"
    "    if (gBaseLod.z > 1.5)\n"
    "        b = SAMPLE_HW(i.mUv);\n"
    "    else\n"
    "        b = gTexture.SampleLevel(gSampler, i.mUv, MipLevel(i.mW, gBaseLod.x + gBaseLod.w, gBaseLod.y));\n"
    "    float4 base = floor(b * 255.0 + 0.5);\n"

    "    float4 lm = floor(gLightPage.SampleLevel(gLightSampler, i.mLightUv, 0) * 255.0 + 0.5);\n"
    "    float3 c = min(floor(max(base.rgb - lm.rgb, 0.0) * lm.a / 128.0), 255.0);\n"
    "    return float4(c / 255.0, base.a / 128.0);\n"
    "}\n"
    "\n"
    "#ifdef TAA\n"
    "// round A1: the 3D's extra targets: the motion vector (the frame's UV now minus in the previous picture,\n"
    "// without the jitter; kNoVector: none, the resolve takes the camera's at the depth) and the reactive mask (how\n"
    "// much a blended draw covers the pixel: the history counts less there)\n"
    "struct sTaaOut { float4 mColour : SV_Target0; float2 mMotion : SV_Target1; float mReactive : SV_Target2; };\n"
    "static const float kNoVector = 32768.0;\n"
    "float2 Motion(float4 cur, float4 prev)\n"
    "{\n"
    "    if (gMotion.x < 0.5 || cur.w <= 0.0 || prev.w <= 0.0)\n"
    "        return float2(kNoVector, 0.0);\n"
    "    return (cur.xy / cur.w - prev.xy / prev.w) * float2(0.5, -0.5) * gSpaceA.xy * gSpaceA.zw * gSpaceB.zw;\n"
    "}\n"
    "\n"
    "sTaaOut DrawTaaPs(sDrawOut i)\n"
    "{\n"
    "    sTaaOut o;\n"
    "    o.mColour = DrawPs(i);\n"
    "    o.mMotion = Motion(i.mCur, i.mPrev);\n"
    "    int k = (int)gBlend.x;\n"
    "    float a = min(o.mColour.a, 1.0);\n"
    "    float f = k == 1 || k == 6 ? a : k == 2 ? 1.0 - a : k == 3 || k == 7 ? gBlend.z : k == 4 ? 1.0 - gBlend.z\n"
    "              : max(o.mColour.r, max(o.mColour.g, o.mColour.b));\n"
    "    o.mReactive = saturate(f * gMotion.y);\n"
    "    return o;\n"
    "}\n"
    "\n"
    "sTaaOut TerrainTaaPs(sTerrainOut i)\n"
    "{\n"
    "    sTaaOut o;\n"
    "    o.mColour = TerrainPs(i);\n"
    "    o.mMotion = Motion(i.mCur, i.mPrev);\n"
    "    o.mReactive = 0.0;\n"
    "    return o;\n"
    "}\n"
    "#endif\n"
    "\n"
    "struct sPresentOut { float4 mPos : SV_Position; float2 mUv : TEXCOORD0; };\n"
    "\n"
    "sPresentOut PresentVs(uint id : SV_VertexID)\n"
    "{\n"
    "    sPresentOut o;\n"
    "    float2 uv = float2((id << 1) & 2, id & 2);\n"
    "    o.mPos = float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0);\n"
    "    o.mUv = uv;\n"
    "    return o;\n"
    "}\n"
    "\n"
    "// the full-screen passes (round S7, gfxdraw.h sGfxPass): t0 a copy of the frame, drawn over the pass's\n"
    "// rectangle (the scissor) as the GS steps, each floored\n"
    "float3 FrameAt(float4 pos)\n"
    "{\n"
    "    return floor(gTexture.Load(int3(pos.xy, 0)).rgb * 255.0 + 0.5);\n"
    "}\n"
    "\n"
    "// depth fog: A: the fog colour; where the GS Z < 0xFFFF, ((C - fog) * table[Z >> 8] >> 7) + fog\n"
    "float4 FogPs(PASS_IN) : SV_Target\n"
    "{\n"
    "    float4 cd = FRAME_AT(i.mPos.xy);\n"
    "    float3 c = floor(cd.rgb * 255.0 + 0.5);\n"
    "    float z = floor(DEPTH_AT(i.mPos.xy) * 16777215.0 + 0.5);\n"
    "    if (z < 65535.0) {\n"
    "        int k = (int)z >> 8;\n"
    "        float4 e = gFogTable[k >> 2];\n"
    "        int j = k & 3;\n"
    "        float a = j == 0 ? e.x : (j == 1 ? e.y : (j == 2 ? e.z : e.w));\n"
    "        c = clamp(floor((c - gPassA.rgb) * a / 128.0) + gPassA.rgb, 0.0, 255.0);\n"
    "    }\n"
    "    return float4(c / 255.0, cd.a);\n"
    "}\n"
    "\n"
    "// screen tint: A: the MODULATE colour, B: the fill (added)\n"
    "float4 TintPs(PASS_IN) : SV_Target\n"
    "{\n"
    "    float4 cd = FRAME_AT(i.mPos.xy);\n"
    "    float3 c = min(floor(floor(cd.rgb * 255.0 + 0.5) * gPassA.rgb / 128.0), 255.0);\n"
    "    return float4(min(c + gPassB.rgb, 255.0) / 255.0, cd.a);\n"
    "}\n"
    "\n"
    "// a bilinear read of glow level texels (x, y) of a size gPassB.y level kept in an gPassB.x square texture\n"
    "float3 GlowAt(float2 p)\n"
    "{\n"
    "    float2 q = clamp(p, 0.5, gPassB.y - 0.5) / gPassB.x;\n"
    "    return floor(gGlow.SampleLevel(gSampler, q, 0).rgb * 255.0 + 0.5);\n"
    "}\n"
    "\n"
    "// glow downsample: A: the view rectangle (device pixels); B.x: the buffer size; C: source scale, min grey,\n"
    "// mod; D.xy: 1 / the frame's size\n"
    "float4 GlowDownPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    float2 p = gPassA.xy + (floor(i.mPos.xy) + 0.5) * gPassA.zw / gPassB.x;\n"
    "    p = clamp(p, gPassA.xy + 0.5, gPassA.xy + gPassA.zw - 0.5) * gPassD.xy;\n"
    "    float3 t = floor(gTexture.SampleLevel(gSampler, p, 0).rgb * 255.0 + 0.5);\n"
    "    float3 v = min(floor(t * gPassC.x / 128.0), 255.0);\n"
    "    return float4(clamp(floor((v - gPassC.y) * gPassC.z / 128.0), 0.0, 255.0) / 255.0, 1.0);\n"
    "}\n"
    "\n"
    "// glow blur into the half-size level: B.x texture size, B.y the level read; C.x per-tap colour, C.y jitter\n"
    "float4 GlowBlurPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    float2 c = floor(i.mPos.xy) * 2.0 + 1.0;\n"
    "    float2 o[4] = {float2(-1, -1), float2(1, 1), float2(1, -1), float2(-1, 1)};\n"
    "    float3 acc = 0.0;\n"
    "    for (int k = 0; k < 4; k++)\n"
    "        acc = min(acc + min(floor(GlowAt(c + o[k] * gPassC.y) * gPassC.x / 128.0), 255.0), 255.0);\n"
    "    return float4(acc / 255.0, 1.0);\n"
    "}\n"
    "\n"
    "// glow add: A the view rectangle, B.x texture size, B.y level size; C.x strength, C.y FrameDstScale\n"
    "float4 GlowAddPs(PASS_IN) : SV_Target\n"
    "{\n"
    "    float4 cd = FRAME_AT(i.mPos.xy);\n"
    "    float2 p = (floor(i.mPos.xy) - gPassA.xy + 0.5) * gPassB.y / gPassA.zw;\n"
    "    float3 cs = min(floor(GlowAt(p) * gPassC.x / 128.0), 255.0);\n"
    "    float3 d = floor(floor(cd.rgb * 255.0 + 0.5) * gPassC.y / 128.0);\n"
    "    return float4(min(cs + d, 255.0) / 255.0, cd.a);\n"
    "}\n"
    "\n"
    "// a lens-flare depth read: the rectangle (scissor) at the halo's GS depth A.x, GEQUAL, counted by a query\n"
    "float4 ZSamplePs(sPresentOut i, out float depth : SV_Depth) : SV_Target\n"
    "{\n"
    "    depth = gPassA.x;\n"
    "    return 0.0;\n"
    "}\n"
    "\n"
    "float4 PresentPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    float3 c = floor(gTexture.SampleLevel(gSampler, gUvRect.xy + i.mUv * gUvRect.zw, 0).rgb * 255.0 + 0.5);\n"
    "    float3 o = min(floor(c * gScale.rgb), 255.0) / 255.0;\n"
    "    if (gScale.w != 1.0)\n"
    "        o = pow(o, gScale.w);     // round O2: brightness (the settings' brightness, 50 = 1: the PS2's)\n"
    "    return float4(o, 1.0);\n"
    "}\n";

/**
 * Round A1: the passes at the resolve (docs/port/AA.md), between the 3D (the frame, at the render resolution) and
 * the output target (the picture's size) the screen-space passes and the 2D draw into. FxaaPs: FXAA 3.11's quality
 * algorithm (Timothy Lottes' public description, written anew here), luma computed from RGB, preset 29's steps.
 */
static const char kPostSource[] =
    "cbuffer cTaa : register(b8)\n"
    "{\n"
    "    row_major float4x4 gReproj;  // TAA: the main view's clip now -> its clip in the previous picture\n"
    "    float4 gTaaA;     // x, y: device pixels per clip unit (half the 3D's size); z, w: its origin + jitter\n"
    "    float4 gTaaB;     // x, y: 1 / the frame's (render) size; z, w: the frame's size\n"
    "    float4 gTaaC;     // TAA: x reset, y, z the jitter (render pixels), w the output / render scale\n"
    "    float4 gTaaD;     // TAA: x the debug view, y the history's weight, z sharpening, w the reactive weight\n"
    "    float4 gTaaE;     // x, y: 1 / the output's size; z, w: the output's size\n"
    "};\n"
    "Texture2D gTexture : register(t0);\n"
    "Texture2D gDepth : register(t2);\n"
    "Texture2D<float2> gMotionRaw : register(t6);   // TAA: the draws' vectors (kNoVector: none)\n"
    "Texture2D<float2> gMotionTex : register(t7);   // TAA: the final vectors (MotionPs)\n"
    "Texture2D<float> gReactive : register(t8);     // TAA: the reactive mask\n"
    "Texture2D gHistory : register(t9);             // TAA: the previous output (the output's size)\n"
    "Texture2D gUpscaled : register(t3);            // round D2: DLSS's picture (the output's size)\n"
    "SamplerState gSampler : register(s0);\n"
    "struct sPresentOut { float4 mPos : SV_Position; float2 mUv : TEXCOORD0; };\n"
    "\n"
    "float Luma(float3 c)\n"
    "{\n"
    "    return dot(c, float3(0.299, 0.587, 0.114));\n"
    "}\n"
    "\n"
    "float LumaAt(float2 p)\n"
    "{\n"
    "    return Luma(gTexture.SampleLevel(gSampler, p, 0).rgb);\n"
    "}\n"
    "\n"
    "// FXAA 3.11, quality: the local contrast decides an edge; its direction (horizontal / vertical) from the 3 x 3\n"
    "// second differences; the edge is walked both ways until its luma leaves the pair's average; the pixel moves\n"
    "// towards the nearer end by up to half a pixel (and a sub-pixel blend for single-pixel features)\n"
    "static const float kFxaaSteps[12] = {1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 4.0, 8.0};\n"
    "float4 FxaaPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    const float kSubpix = 0.75, kEdge = 0.166, kEdgeMin = 0.0833;\n"
    "    float2 rcp = gTaaB.xy;\n"
    "    float2 pos = i.mPos.xy * rcp;\n"
    "    float4 m = gTexture.SampleLevel(gSampler, pos, 0);\n"
    "    float lumaM = Luma(m.rgb);\n"
    "    float lumaS = LumaAt(pos + float2(0, 1) * rcp), lumaE = LumaAt(pos + float2(1, 0) * rcp);\n"
    "    float lumaN = LumaAt(pos + float2(0, -1) * rcp), lumaW = LumaAt(pos + float2(-1, 0) * rcp);\n"
    "    float rangeMax = max(max(max(lumaS, lumaE), max(lumaN, lumaW)), lumaM);\n"
    "    float rangeMin = min(min(min(lumaS, lumaE), min(lumaN, lumaW)), lumaM);\n"
    "    float range = rangeMax - rangeMin;\n"
    "    if (range < max(kEdgeMin, rangeMax * kEdge))\n"
    "        return m;\n"
    "    float lumaNW = LumaAt(pos + float2(-1, -1) * rcp), lumaSE = LumaAt(pos + float2(1, 1) * rcp);\n"
    "    float lumaNE = LumaAt(pos + float2(1, -1) * rcp), lumaSW = LumaAt(pos + float2(-1, 1) * rcp);\n"
    "    float lumaNS = lumaN + lumaS, lumaWE = lumaW + lumaE;\n"
    "    float edgeHorz = abs(-2.0 * lumaW + lumaNW + lumaSW) + abs(-2.0 * lumaM + lumaNS) * 2.0\n"
    "                     + abs(-2.0 * lumaE + lumaNE + lumaSE);\n"
    "    float edgeVert = abs(-2.0 * lumaS + lumaSW + lumaSE) + abs(-2.0 * lumaM + lumaWE) * 2.0\n"
    "                     + abs(-2.0 * lumaN + lumaNW + lumaNE);\n"
    "    bool horzSpan = edgeHorz >= edgeVert;\n"
    "    float subpixA = (lumaNS + lumaWE) * 2.0 + lumaNW + lumaSW + lumaNE + lumaSE;\n"
    "    float lengthSign = horzSpan ? rcp.y : rcp.x;\n"
    "    if (!horzSpan) {\n"
    "        lumaN = lumaW;\n"
    "        lumaS = lumaE;\n"
    "    }\n"
    "    float subpixB = subpixA / 12.0 - lumaM;\n"
    "    float gradientN = lumaN - lumaM, gradientS = lumaS - lumaM;\n"
    "    float lumaNN = lumaN + lumaM, lumaSS = lumaS + lumaM;\n"
    "    bool pairN = abs(gradientN) >= abs(gradientS);\n"
    "    float gradient = max(abs(gradientN), abs(gradientS));\n"
    "    if (pairN)\n"
    "        lengthSign = -lengthSign;\n"
    "    float subpixC = saturate(abs(subpixB) / range);\n"
    "    float2 posB = pos;\n"
    "    float2 offNP = horzSpan ? float2(rcp.x, 0.0) : float2(0.0, rcp.y);\n"
    "    if (horzSpan)\n"
    "        posB.y += lengthSign * 0.5;\n"
    "    else\n"
    "        posB.x += lengthSign * 0.5;\n"
    "    if (!pairN)\n"
    "        lumaNN = lumaSS;\n"
    "    float gradientScaled = gradient * 0.25;\n"
    "    bool lumaMLTZero = lumaM - lumaNN * 0.5 < 0.0;\n"
    "    float2 posN = posB - offNP * kFxaaSteps[0], posP = posB + offNP * kFxaaSteps[0];\n"
    "    float lumaEndN = LumaAt(posN) - lumaNN * 0.5, lumaEndP = LumaAt(posP) - lumaNN * 0.5;\n"
    "    bool doneN = abs(lumaEndN) >= gradientScaled, doneP = abs(lumaEndP) >= gradientScaled;\n"
    "    [loop] for (int k = 1; k < 12 && !(doneN && doneP); k++) {\n"
    "        if (!doneN) {\n"
    "            posN -= offNP * kFxaaSteps[k];\n"
    "            lumaEndN = LumaAt(posN) - lumaNN * 0.5;\n"
    "            doneN = abs(lumaEndN) >= gradientScaled;\n"
    "        }\n"
    "        if (!doneP) {\n"
    "            posP += offNP * kFxaaSteps[k];\n"
    "            lumaEndP = LumaAt(posP) - lumaNN * 0.5;\n"
    "            doneP = abs(lumaEndP) >= gradientScaled;\n"
    "        }\n"
    "    }\n"
    "    float dstN = horzSpan ? pos.x - posN.x : pos.y - posN.y;\n"
    "    float dstP = horzSpan ? posP.x - pos.x : posP.y - pos.y;\n"
    "    bool goodSpanN = (lumaEndN < 0.0) != lumaMLTZero, goodSpanP = (lumaEndP < 0.0) != lumaMLTZero;\n"
    "    float dst = min(dstN, dstP);\n"
    "    bool goodSpan = dstN < dstP ? goodSpanN : goodSpanP;\n"
    "    float pixelOffset = 0.5 - dst / (dstP + dstN);\n"
    "    float subpixF = (-2.0 * subpixC + 3.0) * subpixC * subpixC;\n"
    "    float offset = max(goodSpan ? pixelOffset : 0.0, subpixF * subpixF * kSubpix);\n"
    "    if (horzSpan)\n"
    "        pos.y += offset * lengthSign;\n"
    "    else\n"
    "        pos.x += offset * lengthSign;\n"
    "    return float4(gTexture.SampleLevel(gSampler, pos, 0).rgb, m.a);\n"
    "}\n"
    "\n"
    "// TAA: the final motion vectors: the draws' own, else (kNoVector: an immediate draw, or nothing drawn) the main\n"
    "// view's camera motion at the pixel's depth (gReproj: clip now -> clip in the previous picture)\n"
    "float2 MotionPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    float2 m = gMotionRaw.Load(int3(i.mPos.xy, 0));\n"
    "    if (m.x < 16384.0)\n"
    "        return m;\n"
    "    float d = gDepth.Load(int3(i.mPos.xy, 0)).r;\n"
    "    float2 ndc = float2((i.mPos.x - 0.5 - gTaaA.z) / gTaaA.x - 1.0, 1.0 - (i.mPos.y - 0.5 - gTaaA.w) / gTaaA.y);\n"
    "    float4 p = mul(float4(ndc, 1.0 - d, 1.0), gReproj);\n"
    "    if (p.w <= 0.0)\n"
    "        return float2(0.0, 0.0);\n"
    "    return (ndc - p.xy / p.w) * float2(gTaaA.x, -gTaaA.y) * gTaaB.xy;\n"
    "}\n"
    "\n"
    "// SSX3_AA_DEBUG (TAA): D.x 1 = the motion vectors (red, green: 0.5 + x, y / 16 render pixels; blue: from the\n"
    "// depth), 2 = the reactive mask, 3 = the depth (x 8)\n"
    "float4 DebugPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    int3 p = int3(min(i.mUv * gTaaB.zw, gTaaB.zw - 1.0), 0);\n"
    "    if (gTaaD.x < 1.5) {\n"
    "        float2 m = gMotionTex.Load(p) * gTaaB.zw;\n"
    "        float raw = gMotionRaw.Load(p).x > 16384.0 ? 0.6 : 0.0;\n"
    "        return float4(saturate(0.5 + m / 16.0), raw, 1.0);\n"
    "    }\n"
    "    if (gTaaD.x < 2.5)\n"
    "        return float4(gReactive.Load(p).xxx, 1.0);\n"
    "    return float4(saturate(gDepth.Load(p).rrr * 8.0), 1.0);\n"
    "}\n"
    "\n"
    "// TAA: the previous output at @p uv, Catmull-Rom from five bilinear taps (sharper than one bilinear read)\n"
    "float3 HistoryAt(float2 uv)\n"
    "{\n"
    "    float2 pos = uv * gTaaE.zw, t1 = floor(pos - 0.5) + 0.5, f = pos - t1;\n"
    "    float2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w1 = 1.0 + f * f * (-2.5 + 1.5 * f);\n"
    "    float2 w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w3 = f * f * (-0.5 + 0.5 * f);\n"
    "    float2 w12 = w1 + w2;\n"
    "    float2 t0 = (t1 - 1.0) * gTaaE.xy, t3 = (t1 + 2.0) * gTaaE.xy, t12 = (t1 + w2 / w12) * gTaaE.xy;\n"
    "    float3 c = gHistory.SampleLevel(gSampler, float2(t12.x, t0.y), 0).rgb * (w12.x * w0.y)\n"
    "               + gHistory.SampleLevel(gSampler, float2(t0.x, t12.y), 0).rgb * (w0.x * w12.y)\n"
    "               + gHistory.SampleLevel(gSampler, t12, 0).rgb * (w12.x * w12.y)\n"
    "               + gHistory.SampleLevel(gSampler, float2(t3.x, t12.y), 0).rgb * (w3.x * w12.y)\n"
    "               + gHistory.SampleLevel(gSampler, float2(t12.x, t3.y), 0).rgb * (w12.x * w3.y);\n"
    "    float w = w12.x * w0.y + w0.x * w12.y + w12.x * w12.y + w3.x * w12.y + w12.x * w3.y;\n"
    "    return max(c / w, 0.0);\n"
    "}\n"
    "\n"
    "float3 ToYCoCg(float3 c)\n"
    "{\n"
    "    return float3(dot(c, float3(0.25, 0.5, 0.25)), dot(c, float3(0.5, 0.0, -0.5)),\n"
    "                  dot(c, float3(-0.25, 0.5, -0.25)));\n"
    "}\n"
    "\n"
    "float3 FromYCoCg(float3 c)\n"
    "{\n"
    "    return float3(c.x + c.y - c.z, c.x + c.z, c.x - c.y - c.z);\n"
    "}\n"
    "\n"
    "struct sTaaResolveOut { float4 mOut : SV_Target0; float4 mHistory : SV_Target1; };\n"
    "\n"
    "// TAA (and TAAU: the output larger than the frame): per output pixel, the frame's 3 x 3 texels around where it\n"
    "// lands in the jittered frame give the current colour (a Gaussian of their distance) and the YCoCg box (mean +-\n"
    "// sigma) the history is clipped to; the vector of the nearest of them (closest-depth dilation: edges move with\n"
    "// the front object) finds the history; the history's weight drops with the reactive mask, the distance to the\n"
    "// nearest texel (upscaling) and speed, and is 0 after a cut or off screen\n"
    "sTaaResolveOut TaaPs(sPresentOut i)\n"
    "{\n"
    "    float2 uv = i.mPos.xy * gTaaE.xy;\n"
    "    float2 pr = uv * gTaaB.zw + gTaaC.yz;\n"
    "    int2 c = int2(floor(pr));\n"
    "    float3 m1 = 0.0, m2 = 0.0, cur = 0.0, lo = 1e9, hi = -1e9;\n"
    "    float wsum = 0.0, wmax = 0.0, best = -1.0, react = 0.0;\n"
    "    int2 bp = c;\n"
    "    [unroll] for (int y = -1; y <= 1; y++) {\n"
    "        [unroll] for (int x = -1; x <= 1; x++) {\n"
    "            int2 p = clamp(c + int2(x, y), int2(0, 0), int2(gTaaB.zw) - 1);\n"
    "            float3 s = ToYCoCg(gTexture.Load(int3(p, 0)).rgb);\n"
    "            float2 dl = float2(p) + 0.5 - pr;     // render pixels; x gTaaC.w: output pixels\n"
    "            float w = exp(-2.29 * dot(dl, dl));\n"
    "            cur += s * w;\n"
    "            wsum += w;\n"
    "            wmax = max(wmax, exp(-2.29 * dot(dl, dl) * gTaaC.w * gTaaC.w));\n"
    "            m1 += s;\n"
    "            m2 += s * s;\n"
    "            lo = min(lo, s);\n"
    "            hi = max(hi, s);\n"
    "            float d = gDepth.Load(int3(p, 0)).r;\n"
    "            if (d > best) {\n"
    "                best = d;\n"
    "                bp = p;\n"
    "            }\n"
    "            react = max(react, gReactive.Load(int3(p, 0)));\n"
    "        }\n"
    "    }\n"
    "    cur /= wsum;\n"
    "    float3 mean = m1 / 9.0, sigma = sqrt(max(m2 / 9.0 - mean * mean, 0.0));\n"
    "    float3 bmin = max(lo, mean - sigma * 1.25), bmax = min(hi, mean + sigma * 1.25);\n"
    "    float2 mv = gMotionTex.Load(int3(bp, 0));\n"
    "    float2 puv = uv - mv;\n"
    "    float alpha = gTaaD.y;\n"
    "    float4 frame = gTexture.Load(int3(clamp(c, int2(0, 0), int2(gTaaB.zw) - 1), 0));\n"
    "    if (gTaaC.x > 0.5 || any(puv < 0.0) || any(puv > 1.0)) {\n"
    "        float3 o = FromYCoCg(cur);\n"
    "        sTaaResolveOut r = {float4(o, frame.a), float4(o, 1.0)};\n"
    "        return r;\n"
    "    }\n"
    "    float3 h = ToYCoCg(HistoryAt(puv));\n"
    "    float3 centre = (bmin + bmax) * 0.5, ext = max((bmax - bmin) * 0.5, 1e-5);\n"
    "    float3 dv = (h - centre) / ext;\n"
    "    float k = max(abs(dv.x), max(abs(dv.y), abs(dv.z)));\n"
    "    if (k > 1.0)\n"
    "        h = centre + (h - centre) / k;            // clipped towards the box's centre\n"
    "    float speed = length(mv * gTaaB.zw);\n"
    "    alpha = saturate(alpha * (0.5 + 0.5 * wmax) + speed * 0.01);\n"
    "    alpha = lerp(alpha, 1.0, saturate(react * gTaaD.w));\n"
    "    float wc = alpha / (1.0 + cur.x), wh = (1.0 - alpha) / (1.0 + h.x);   // luma-weighted (less flicker)\n"
    "    float3 o = FromYCoCg((cur * wc + h * wh) / (wc + wh));\n"
    "    sTaaResolveOut r = {float4(saturate(o), frame.a), float4(saturate(o), 1.0)};\n"
    "    return r;\n"
    "}\n"
    "\n"
    "// the render-resolution picture to the output's size (bilinear)\n"
    "float4 CopyUpPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    return gTexture.SampleLevel(gSampler, i.mUv, 0);\n"
    "}\n"
    "\n"
    "// the render-resolution depth into the output's depth buffer (nearest), for the draws after the resolve\n"
    "float DepthUpPs(sPresentOut i) : SV_Depth\n"
    "{\n"
    "    return gDepth.Load(int3(min(i.mUv * gTaaB.zw, gTaaB.zw - 1.0), 0)).r;\n"
    "}\n"
    "\n"
    "// round D2: the depth for DLSS (R32F, the render size)\n"
    "float DepthCopyPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    return gDepth.Load(int3(i.mPos.xy, 0)).r;\n"
    "}\n"
    "\n"
    "// round D2: DLSS's picture with the frame's alpha (bilinear): the 2D after the resolve blends with it\n"
    "float4 DlssOutPs(sPresentOut i) : SV_Target\n"
    "{\n"
    "    return float4(gUpscaled.Load(int3(i.mPos.xy, 0)).rgb, gTexture.SampleLevel(gSampler, i.mUv, 0).a);\n"
    "}\n";

/** Releases a COM pointer and clears it. */
template <class tInterface> static void Release(tInterface*& p)
{
    if (p) {
        p->Release();
        p = 0;
    }
}

static double NowMs()
{
    LARGE_INTEGER c, f;
    QueryPerformanceCounter(&c);
    QueryPerformanceFrequency(&f);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}

class cGfxD3D11Backend : public cGfxBackend {
public:
    cGfxD3D11Backend();
    virtual ~cGfxD3D11Backend();
    /** Creates the device, the shaders, the fixed states and the targets (the window comes at the first present).
     *  @return 1, or 0 */
    int Init();

    virtual void CreateTexture(int id, int width, int height, const unsigned char* rgba, int levels, float lodK);
    virtual void DestroyTexture(int id);
    virtual void CreateTarget(int id, int width, int height);
    virtual int CreateReplacement(int id, const unsigned char* file, unsigned int size, int dds, int gsWidth,
                                  int gsHeight, float lodK);
    virtual void BeginFrame(const sGfxDrawList& list);
    virtual void Draw(const sGfxDrawList& list);
    virtual void EndFrame(const sGfxDrawList& list);
    virtual int DisplayPaced();
    virtual int WaitDisplay(unsigned long long untilNs);

private:
    enum {
        kMaxBlendStates = 128,
        kSwapBuffers = 2,
        kSwapBuffersPaced = 3,                  ///< fps not native: one on screen, one queued, one drawn into
        kStatsFrames = 600
    };
    /** What the input assembler and shaders are set up for. */
    enum { kBoundNone = -1, kBoundTriangles = 0, kBoundLines = 1, kBoundTerrain = 2, kBoundModel = 3 };
    /** cDraw in the shader. */
    struct sDrawConstants {
        float mTfx[4];
        float mTest[4];
        float mBlend[4];
        float mLod[4];
    };
    /** A model vertex as ModelVs reads it (the frame's mesh records, copied per frame). */
    struct sModelVertex {
        float mX, mY, mZ, mU, mV;
        unsigned char mRgba[4];
    };

    int fail(const char* what, HRESULT hr);
    int createDevice();
    int createSwapChain();
    void recreateSwapChain();
    int createSamplers();
    void applySettings();
    int compileShader(const char* entry, const char* profile, ID3DBlob** code, int msaa = 0, int taa = 0,
                      const char* source = 0);
    int createShaders();
    int createStates();
    int createTargets();
    void resizeSwapChain(int width, int height);
    ID3D11BlendState* blendState(const sGfxRenderState& st, unsigned int writeMask, unsigned int motion = 0);
    void drawRun(const sGfxDraw& draw, int first, int count, int indexed = 0, int baseVertex = 0, int uvAtPixel = 0);
    int growBuffer(ID3D11Buffer** buffer, int* capacity, int need, int stride, const char* what);
    void buildWireframes(const sGfxDrawList& list);
    void buildTerrain(const sGfxDrawList& list);
    void buildModels(const sGfxDrawList& list);
    void drawMesh(const sGfxDrawList& list, const sGfxDraw& draw, const sGfxRecord& rec, int d);
    void bindKind(int kind);
    void drawPatch(const sGfxDrawList& list, const sGfxDraw& draw, const sGfxRecord& rec, int first);
    /**
     * Round H8: a run of pc/ui's text (tGfxUiTextDraw, uipass.h): the game's own 2D draws of it through drawRun (the
     * front end's text pipeline: its shader, the font's texture, sampler and blend) onto the back buffer, in the 4:3
     * layout's scale with its left edge at the picture's (@p rect: left, top, width, height).
     */
    void drawUiText(const sGfxDraw* draws, int count, const sGfxVertex* vertices, int numVertices, const int* rect);
    static void UiText(void* self, const sGfxDraw* draws, int count, const sGfxVertex* vertices, int numVertices,
                       const int* rect)
    {
        static_cast<cGfxD3D11Backend*>(self)->drawUiText(draws, count, vertices, numVertices, rect);
    }
    void finalPass(ID3D11RenderTargetView* target, int x, int y, int width, int height, int point,
                   const sGfxDrawList& list);
    // round S8: resolution independence, the picture's spaces, MSAA, filtering (docs/port/SETTINGS.md)
    /**
     * How the list's 640 x 448 clip space lands in a render target: half its logical size, device pixels per logical
     * one, and its origin in the target (device pixels).
     */
    struct sSpace {
        float mHalfW, mHalfH, mNx, mNy, mX, mY;
        float mJx, mJy, mLodBias;               ///< round A1 (TAA): the 3D's jitter; the textures' LOD bias
    };
    void readSettings();
    void layout(const sGfxDrawList& list);
    int resizeFrame(int width, int height, int samples);
    void releaseFrame();
    void setSpace(const sSpace& space, int targetWidth, int targetHeight, float lodShift);
    /**
     * Round S12: the 2D space of a kGfxOverlayWarp draw: the 4:3 layout's scale in y; in x the line through its two
     * knots, each where the layout against its edge (eGfxWarpEdge: the picture's left or right edge, centred, or
     * spread) puts it. Knots at one edge: that layout moved whole; at 4:3 (every edge the same): mOverlay itself.
     */
    sSpace warpSpace(const sGfxDraw& draw) const
    {
        const float w = (float)kGfxScreenWidth;
        float wide = (mActiveSpace.mNx - mOverlay.mNx) * w;    // the picture's width beyond the 4:3 layout's
        float l = mActiveSpace.mX;
        float base[4] = {l, mOverlay.mX, l + wide, l + draw.mOverlayMix * wide};   // eGfxWarpEdge's
        float a = base[draw.mWarpEdge[0] < 4 ? draw.mWarpEdge[0] : 1];
        float b = base[draw.mWarpEdge[1] < 4 ? draw.mWarpEdge[1] : 1];
        sSpace s = mOverlay;
        float xa = draw.mWarpX[0], xb = draw.mWarpX[1];
        if (a == b || xb - xa < 1e-3f)
            s.mX = a;
        else {
            s.mNx = (b - a) / (xb - xa) + mOverlay.mNx;     // (a + xa nx) .. (b + xb nx) over xa .. xb
            s.mX = a + xa * (mOverlay.mNx - s.mNx);
        }
        return s;
    }
    /** Round Q1: the 2D space of eGfxOverlay @p overlay at ui=native: mOverlayLeft / mOverlayRight, else mOverlay. */
    const sSpace& overlaySpace(int overlay) const
    {
        return overlay == kGfxOverlayLeft ? mOverlayLeft : overlay == kGfxOverlayRight ? mOverlayRight : mOverlay;
    }
    void spaceRect(int x0, int y0, int x1, int y1, D3D11_RECT* out);
    ID3D11ShaderResourceView* resolvedFrame();
    void dumpFrame(const sGfxDrawList& list);
    void dumpBackBuffer(const sGfxDrawList& list);
    /** Round TH: the dump targets at the frame's size when SSX3_FRAME_DIR did not make them. @return 1 when there */
    int makeDumpTargets();
    /** Round TH: the frame's picture for the game (framedump.h GfxCaptureRequest), as dumpFrame reads it back. */
    void captureFrame(const sGfxDrawList& list);
    void present(const sGfxDrawList& list);
    // the full-screen passes (round S7)
    enum { kZFrames = 4, kZPerFrame = 96, kZResults = 512, kPassShaders = 6 };
    /** A depth read's answer, as the software back end keeps them. */
    struct sZResult {
        const void* mKey;
        int mVisible, mTotal;
    };
    /** One frame's occlusion queries (the lens flares' depth reads), answered a frame or more later. */
    struct sZFrame {
        int mCount;
        const void* mKeys[kZPerFrame];
        int mTotals[kZPerFrame];               ///< the samples the query read (device pixels x samples)
        int mLogical[kZPerFrame];              ///< the rectangle's area in GS pixels (what the game is answered in)
        ID3D11Query* mQueries[kZPerFrame];
    };
    virtual int ZSampleResult(const void* key, int* visible, int* total);
    int createPassResources();
    void runPass(const sGfxDrawList& list, const sGfxPass& pass);
    void passConstants(const float* a, const float* b, const float* c, const unsigned char* fogTable);
    void passDraw(int shader, ID3D11RenderTargetView* target, int width, int height, const int* rect);
    void copyFrame(int sampled = 0);
    void glowPass(const sGfxPass& pass);
    void zSamples(const sGfxDrawList& list);
    void pollZSamples(int wait);
    void storeZResult(const void* key, int visible, int total);
    int glowTargets(int size);

    HMODULE mCompilerDll;
    pD3DCompile mCompile;
    ID3D11Device* mDevice;
    ID3D11DeviceContext* mContext;
    IDXGISwapChain1* mSwapChain;
    ID3D11RenderTargetView* mBackBufferView;
    int mBackWidth, mBackHeight;
    ID3D11Texture2D* mFrame;                    ///< the GS frame buffer: 640 x 448 RGBA16 (alpha = A / 128)
    ID3D11RenderTargetView* mFrameView;
    ID3D11ShaderResourceView* mFrameTexture;
    ID3D11DepthStencilView* mDepthView;         ///< D32: 1 - z / w (the GS's Z sense, reversed), cleared to 0 (far)
    ID3D11Texture2D* mDump;                     ///< 640 x 448 after the display multiplier, for SSX3_FRAME_DIR
    ID3D11RenderTargetView* mDumpView;
    ID3D11Texture2D* mDumpStaging;
    ID3D11Texture2D* mWindowStaging;            ///< the back buffer's CPU copy (SSX3_FRAME_WINDOW)
    int mWindowStagingWidth, mWindowStagingHeight;
    int mDumpWindow;
    ID3D11VertexShader* mDrawVs;
    ID3D11PixelShader* mDrawPs;
    ID3D11InputLayout* mLayout;
    ID3D11VertexShader* mPresentVs;
    ID3D11PixelShader* mPresentPs;
    ID3D11VertexShader* mTerrainVs;
    ID3D11PixelShader* mTerrainPs;
    ID3D11InputLayout* mTerrainLayout;
    ID3D11Buffer* mTerrainBuffer;               ///< this frame's patch grids (sGfxTerrainVertex), one after another
    int mTerrainCapacity;
    sGfxTerrainVertex* mTerrainVerts;           ///< the same, CPU side
    int mNumTerrainVerts, mMaxTerrainVerts;
    int* mTerrainFirst;                         ///< per draw: its patch grid's first vertex, or -1
    int mMaxTerrainDraws;
    ID3D11Buffer* mPatchIndices;                ///< GfxPatchGridIndices (immutable)
    ID3D11Buffer* mTerrainConstants;            ///< cTerrain: the view
    int mTerrainView;                           ///< the view index cTerrain holds this frame, or -1
    int mBound;                                 ///< the pipeline bound: kBound*
    ID3D11ShaderResourceView* mNeutralLight;    ///< a missing light page: (0, 0, 0, 0x80), the base unchanged
    ID3D11Buffer* mTerrainLod;                  ///< cTerrainLod: the base texture's LOD
    int mTerrainLodTexture;                     ///< the texture cTerrainLod holds, or -2
    ID3D11VertexShader* mModelVs;
    ID3D11InputLayout* mModelLayout;
    ID3D11Buffer* mModelBuffer;                 ///< this frame's mesh record vertices (sModelVertex)
    int mModelCapacity;
    ID3D11Buffer* mModelIndexBuffer;            ///< ... and their indices
    int mModelIndexCapacity;
    sModelVertex* mModelVerts;                  ///< CPU side
    int mNumModelVerts, mMaxModelVerts;
    unsigned short* mModelIndices;
    int mNumModelIndices, mMaxModelIndices;
    int* mModelFirst;                           ///< per draw: its first vertex (mModelFirst[2d]) and index, or -1
    int mMaxModelDraws;
    ID3D11Buffer* mModelConstants;              ///< cModel: the record's object x view matrix
    int mMeshDraws;                             ///< mesh records drawn since the last stats line
    int mMeshUvShift;                           ///< round RF1: SSX3_GFX_UVSHIFT (drawMesh): 0 characters sample at
                                                ///< their pixels (the default), 1 every draw shifted (S8), 2 every
                                                ///< mesh record (world models too) at its pixels
    int mTexLevels[kGfxMaxTextures];            ///< per texture: mip levels
    float mTexLodK[kGfxMaxTextures];            ///< per texture: the GS LOD bias
    double mDrawMs, mDrawMax;                   ///< Draw's CPU time (SSX3_GFX_STATS)
    int mPatchDraws;                            ///< patches filled since the last stats line
    ID3D11Buffer* mVertexBuffer;
    int mVertexCapacity;
    ID3D11Buffer* mUiTextBuffer;                ///< round H8: pc/ui's text runs' vertices (drawUiText)
    int mUiTextCapacity;
    ID3D11Buffer* mLineBuffer;                  ///< the 3D records' wireframes (SSX3_GFX_BOXES): a line list
    int mLineCapacity;
    sGfxVertex* mLines;                         ///< this frame's wireframe vertices (CPU side)
    int mNumLines, mMaxLines;
    int* mLineFirst;                            ///< per draw: its first wireframe vertex, and how many
    int* mLineCount;
    int mMaxLineDraws;
    ID3D11Buffer* mDrawConstants;
    ID3D11Buffer* mPresentConstants;
    ID3D11RasterizerState* mRaster;
    ID3D11SamplerState* mSamplers[16];          ///< bit 0: clamp U, bit 1: clamp V, bit 2: bilinear, bit 3:
                                                ///< anisotropic (with bit 2; mAniso)
    ID3D11DepthStencilState* mDepthStates[4][2][3]; ///< eGfxZFunc (no Z test: Always), Z write, stencil mode:
                                                    ///< 0 off, 1 kGfxStencilWrite (REPLACE), 2 kGfxStencilTest
    unsigned int mBlendKeys[kMaxBlendStates];
    ID3D11BlendState* mBlendStates[kMaxBlendStates];
    int mNumBlendStates;
    ID3D11ShaderResourceView* mTextures[kGfxMaxTextures];
    ID3D11ShaderResourceView* mBlank;           ///< a textured draw whose texture has no pixels samples 0 (as sw)
    const char* mDumpDir;
    int mDumpEvery;
    int mDumpRanges[8][3];                      ///< round S10: SSX3_FRAME_RANGES (first, last, step), last 0 = none
    int wantDump(int frame) const;
    unsigned char mWarnedBlend[81];             ///< blend equations already reported as approximate (A, B, C, D)
    int mWarnedPresent;
    // round R2 (FRAMERATE.md 8): the swap chain's flags (again at each ResizeBuffers), vsync = 0's tearing, and with
    // vsync and fps not native the frame-latency waitable object (a semaphore: one count per picture the display can
    // take) and whether this picture took its count already (WaitDisplay)
    UINT mSwapFlags;
    int mTearing;
    HANDLE mLatencyWait;
    int mSlotHeld;
    int mNoWindow;                              ///< the window or its swap chain failed: frames are only dumped
    int mStats;
    double mStatsStart, mPresentMs, mPresentMax;
    int mStatsFrames;
    ID3D11Texture2D* mFrameCopy;                ///< the passes' copy of the frame (t0)
    ID3D11ShaderResourceView* mFrameCopyTexture;
    ID3D11ShaderResourceView* mDepthTexture;    ///< the depth buffer read by the depth fog (t2)
    ID3D11PixelShader* mPassPs[kPassShaders];   ///< FogPs, TintPs, GlowDownPs, GlowBlurPs, GlowAddPs, ZSamplePs
    ID3D11Buffer* mPassConstants;               ///< cPass
    ID3D11BlendState* mNoColour;                ///< the depth reads write no colour
    ID3D11Texture2D* mGlow[2];                  ///< the glow's two buffers, mGlowSize square (RGBA8: C / 255)
    ID3D11RenderTargetView* mGlowView[2];
    ID3D11ShaderResourceView* mGlowTexture[2];
    int mGlowSize;
    sZFrame mZFrames[kZFrames];                 ///< the depth reads in flight, a ring by frame
    int mZFrame;                                ///< the ring slot of the newest frame
    sZResult mZResults[kZResults];
    int mZNext;
    /** A render target texture (CreateTarget: the rider shadows); its shader view is mTextures[mId]. */
    struct sTarget {
        int mId, mWidth, mHeight;               ///< the game's size (the texture is mScale times it)
        int mScale;
        ID3D11RenderTargetView* mView;
    };
    enum { kMaxTargets = 16 };
    sTarget mTargets[kMaxTargets];
    int mNumTargets;
    // round S8
    int mFrameW, mFrameH;                       ///< the frame target's size (device pixels)
    int mSamples;                               ///< its MSAA sample count (1: none)
    int mWantSamples, mAniso, mVsync, mShadowScale, mRenderScale, mWidescreen;
    // round O2: the settings read again when they change (PlatSettingsGeneration: the Graphics Options menu)
    int mStretch;                               ///< aspect_scaling = stretch: a fixed aspect stretched to the window
    int mRenderPercent;                         ///< render_resolution: the frame's size, percent of the picture's
    int mFilter;                                ///< anisotropy = bilinear: 0 (mips by point), else trilinear
    float mGamma;                               ///< brightness as the final pass's gamma (1: none)
    unsigned int mSettingsGen;                  ///< the settings' generation readSettings saw
    int mSwapKeep;                              ///< GfxPaceKeep when the swap chain was made (its flags follow it)
    enum { kUiNative = 0, kUiCentre = 1, kUiStretch = 2 };
    int mUi;                                    ///< round S10: the ui setting: native, 43, stretch
    int mUiImagesStretch;                       ///< round S10: ui_images=stretch (screen-wide images across)
    float mUiAspect;                            ///< round S10: ui_width: the widest the 2D's edges sit apart, 0 = all
    float mAspect;                              ///< the setting: the picture's aspect, or 0 (the window's)
    float mPictureAspect;                       ///< this frame's picture aspect
    int mInitWidth, mInitHeight;                ///< the window's size before it opens (and with no window)
    int mActive[4];                             ///< this frame's picture in the frame target (x, y, w, h)
    sSpace mScene, mOverlay, mSpace;            ///< the 3D layers' space, the 2D layers' one, the bound one
    sSpace mActiveSpace;                        ///< round S10: the whole picture (screen-wide fills, ui=stretch)
    sSpace mExtend[2];                          ///< round S10, ui_images=extend: the left / right side bar (x 0..640)
    sSpace mOverlayLeft, mOverlayRight;         ///< ui=native: the 2D layout against the left / right edge
    sSpace mCover;                              ///< round S11: the 2D layout scaled to the picture's width, bottoms met
    int mScissorWide;                           ///< round S11: drawRun: a full-width scissor covers the whole target
    int mSpaceTargetW, mSpaceTargetH;
    float mSpaceLod;
    ID3D11Buffer* mSpaceConstants;              ///< cSpace (b6)
    ID3D11Texture2D* mResolved;                 ///< MSAA: the frame resolved (the final pass, the glow's source)
    ID3D11ShaderResourceView* mResolvedTexture;
    ID3D11PixelShader* mPassPsMs[kPassShaders]; ///< MSAA: the per-sample fog, tint and glow add (others 0)
    float mTexLevelOffset[kGfxMaxTextures];     ///< per texture: log2(its width / the GS width) (replacements)
    unsigned char mTexHardwareLod[kGfxMaxTextures]; ///< per texture: 3D draws take the hardware's LOD
    // ---- round A1 (docs/port/AA.md): anti-aliasing after the 3D: FXAA, TAA (and its upscaling) ----
    enum { kAaClassic = 0, kAaFxaa = 1, kAaTaa = 2 };
    /**
     * A frame target set: the colour, its copy for the passes (also a render target: FXAA's scratch), the depth
     * buffer, the dump target, and their size. The output set (mOut) swaps with the frame's members at the resolve.
     */
    struct sFrameSet {
        ID3D11Texture2D* mFrame;
        ID3D11RenderTargetView* mFrameView;
        ID3D11ShaderResourceView* mFrameTexture;
        ID3D11Texture2D* mFrameCopy;
        ID3D11RenderTargetView* mFrameCopyView;
        ID3D11ShaderResourceView* mFrameCopyTexture;
        ID3D11DepthStencilView* mDepthView;
        ID3D11ShaderResourceView* mDepthTexture;
        ID3D11Texture2D* mDump;
        ID3D11RenderTargetView* mDumpView;
        ID3D11Texture2D* mDumpStaging;
        int mW, mH;
    };
    void swapFrame();
    int resizeOut(int width, int height);
    int postResources();
    void postDraw(ID3D11PixelShader* ps, ID3D11RenderTargetView* target, ID3D11DepthStencilView* depth, int width,
                  int height, ID3D11RenderTargetView* target2 = 0);
    void resolvePost(const sGfxDrawList& list);
    void resolveTaa(ID3D11RenderTargetView* dest);
    int mAa;                                    ///< this frame's kAa* (the setting's, unless its targets failed)
    int mAaSetting;                             ///< the antialiasing setting's kAa* (msaa when it is empty)
    int mSplit;                                 ///< 1 after the resolve: the frame's members are the output set
    sFrameSet mOut;                             ///< the output set (before the resolve), or the frame's (after)
    ID3D11RenderTargetView* mFrameCopyView;     ///< the frame copy as a render target (FXAA at a smaller size)
    sSpace mSceneOut;                           ///< the 3D layers' space at the output's size (after the resolve)
    int mPostReady;                             ///< 0: not tried, 1: the post shaders made, -1: they failed
    ID3D11PixelShader* mFxaaPs;
    ID3D11PixelShader* mCopyUpPs;
    ID3D11PixelShader* mDepthUpPs;
    ID3D11Buffer* mTaaConstants;                ///< cTaa (b8)
    // round A1 (TAA): the motion vectors, the jitter, the previous picture (docs/port/AA.md)
public:
    /**
     * What a temporal resolve reads (our TAA now, DLSS / DLAA next): the frame's colour (the render size, jittered),
     * its depth (1 - z / w: 1 near, 0 far; R32F), the motion vectors (RG16F: the frame's UV now minus in the
     * previous picture, without the jitter: x mMotionScale gives pixels), the reactive mask (R8: 0..1, how much
     * blended effects cover the pixel), the jitter (render pixels the 3D was moved by this picture), and whether the
     * history must start again (a camera cut). Valid from the resolve to the next frame.
     */
    struct sTemporalInputs {
        ID3D11ShaderResourceView* mColour;
        ID3D11ShaderResourceView* mDepth;
        ID3D11ShaderResourceView* mMotion;
        ID3D11ShaderResourceView* mReactive;
        int mRenderW, mRenderH, mOutW, mOutH;
        float mJitterX, mJitterY;
        float mMotionScaleX, mMotionScaleY;
        int mReset;
    };
    const sTemporalInputs& TemporalInputs() const { return mTemporal; }

private:
    enum { kMotionViews = 16 };
    /** A mesh record of a picture: its key (the pacer's RecordHash fields), clip matrix, skinned vertices' place. */
    struct sMotionRecord {
        unsigned int mHash;
        int mKind, mCharPass;
        const void* mOwner;
        const void* mSource;
        const void* mIndices;
        unsigned int mId;
        float mObjClip[4][4];
        int mFirst, mCount;                     ///< characters: its vertices in mPos[], else -1, 0
    };
    int taaResources();
    int motionTargets(int width, int height);
    void releaseMotion();
    void bindFrame();
    void motionConstants(const float m[4][4], int vectors, int key);
    void buildMotion(const sGfxDrawList& list);
    int mMrt;                                   ///< the 3D's draws also write the motion and reactive targets
    int mTaaReady;                              ///< 0: not tried, 1: the TAA shaders made, -1: they failed
    ID3D11Texture2D* mMotionTex[3];             ///< the draws' vectors, the final ones (RG16F), the reactive mask (R8)
    ID3D11RenderTargetView* mMotionView[3];
    ID3D11ShaderResourceView* mMotionSrv[3];
    int mMotionW, mMotionH;
    ID3D11VertexShader* mDrawTaaVs;
    ID3D11VertexShader* mModelTaaVs;
    ID3D11VertexShader* mTerrainTaaVs;
    ID3D11PixelShader* mDrawTaaPs;
    ID3D11PixelShader* mTerrainTaaPs;
    ID3D11PixelShader* mMotionPs;
    ID3D11PixelShader* mDebugPs;
    ID3D11InputLayout* mModelTaaLayout;
    ID3D11Buffer* mMotionConstants;             ///< cMotion (b7)
    int mMotionKey;                             ///< what cMotion holds: a mesh draw, -10 - a terrain view, -1 none
    ID3D11Buffer* mModelPrevBuffer;             ///< per model vertex: its position in the previous picture
    int mModelPrevCapacity;
    float* mPrevPos;                            ///< ... CPU side (x, y, z)
    int mMaxPrevPos;
    float (*mDrawPrev)[4][4];                   ///< per draw (mesh records): the previous picture's clip matrix
    int mMaxDrawPrev;
    sMotionRecord* mRecs[2];                    ///< the mesh records of the previous picture and of this one
    int mNumRecs[2], mMaxRecs[2];
    float* mPos[2];                             ///< their characters' skinned vertices (x, y, z)
    int mNumPos[2], mMaxPos[2];
    int mRecPrev;                               ///< mRecs[mRecPrev] / mPos[mRecPrev]: the previous picture's
    int* mRecHash;                              ///< the previous picture's records by hash (open addressing)
    int mRecHashSize;
    unsigned char* mRecUsed;
    int mMaxRecUsed;
    float mPrevViews[kMotionViews][4][4];       ///< the previous picture's views
    float mPrevOf[kMotionViews][4][4];          ///< this picture's views as they were in the previous one
    int mNumPrevViews, mPrevMain, mPrevWide, mPrevOverlay, mPrevW, mPrevH, mPrevOutW, mHavePrev;
    float mReproj[4][4];                        ///< the main view's clip now -> clip before (the depth's vectors)
    unsigned int mTaaPicture;                   ///< pictures drawn with TAA (the jitter's phase)
    int mAaDebug;                               ///< SSX3_AA_DEBUG: 0, 1 mv, 2 reactive, 3 depth
    int mJitterOff;                             ///< SSX3_TAA_JITTER=0
    float mReactiveWeight;
    sTemporalInputs mTemporal;
    // the TAA resolve (round A1_03)
    int historyTargets(int width, int height);
    ID3D11PixelShader* mTaaPs;
    ID3D11Texture2D* mHist[2];                  ///< the TAA history (the output's size, RGBA16F), ping-pong
    ID3D11RenderTargetView* mHistView[2];
    ID3D11ShaderResourceView* mHistSrv[2];
    int mHistW, mHistH, mHistCur, mHistValid;
    float mTaaWeight;                           ///< the current picture's weight (SSX3_TAA_ALPHA; 0.1)
    // ---- round D2 (docs/port/AA.md): DLSS / DLAA (through ssx3_dlss.exe), FSR 1, sharpening ----
    enum { kUpOff = 0, kUpTaa = 1, kUpDlss = 2, kUpFsr1 = 3 };
    int resolveDlss(ID3D11RenderTargetView* dest);
    int fsrResources();
    void fsrPass(ID3D11PixelShader* ps, ID3D11ShaderResourceView* in, int inW, int inH, ID3D11RenderTargetView* out,
                 int outW, int outH);
    int mUpscale;                               ///< the upscaling setting's kUp*
    float mUpRatio;                             ///< upscaling / DLAA: the render size over the output's; 0: none
    int mDlssQuality;                           ///< NVSDK_NGX_PerfQuality_Value (DLAA 5; -1 auto)
    int mDlssQualityNow;                        ///< ... this frame's (auto resolved by the output's size)
    int mDlssPreset;                            ///< NVSDK_NGX_DLSS_Hint_Render_Preset (0: the SDK's default)
    int mDlssWant;                              ///< DLSS or DLAA chosen (TAA resolves until the helper is ready)
    int mDlssNow;                               ///< this picture is resolved by DLSS
    int mFxaaOff;                               ///< FSR 1 with anti-aliasing off: EASU reads the frame itself
    float mSharpen;                             ///< RCAS's stops after the resolve, or -1 (none)
    float mJitterSign;                          ///< SSX3_DLSS_JITTER=-1: the jitter's sign for DLSS (test switch)
    cDlssBridge* mDlss;
    ID3D11PixelShader* mDepthCopyPs;
    ID3D11PixelShader* mDlssOutPs;
    int mFsrReady;                              ///< 0: not tried, 1: EASU / RCAS made, -1: they failed (or no FSR 1)
    ID3D11PixelShader* mEasuPs;
    ID3D11PixelShader* mRcasPs;
    ID3D11Buffer* mFsrConstants;                ///< cFsr (b9)
};

cGfxD3D11Backend::cGfxD3D11Backend()
{
    mCompilerDll = 0;
    mCompile = 0;
    mDevice = 0;
    mContext = 0;
    mSwapChain = 0;
    mBackBufferView = 0;
    mBackWidth = mBackHeight = 0;
    mFrame = 0;
    mFrameView = 0;
    mFrameTexture = 0;
    mDepthView = 0;
    mDump = 0;
    mDumpView = 0;
    mDumpStaging = 0;
    mWindowStaging = 0;
    mWindowStagingWidth = mWindowStagingHeight = 0;
    const char* window = getenv("SSX3_FRAME_WINDOW");
    mDumpWindow = window && *window && *window != '0';
    mDrawVs = 0;
    mDrawPs = 0;
    mLayout = 0;
    mPresentVs = 0;
    mPresentPs = 0;
    mTerrainVs = 0;
    mTerrainPs = 0;
    mTerrainLayout = 0;
    mTerrainBuffer = 0;
    mTerrainCapacity = 0;
    mTerrainVerts = 0;
    mNumTerrainVerts = mMaxTerrainVerts = 0;
    mTerrainFirst = 0;
    mMaxTerrainDraws = 0;
    mPatchIndices = 0;
    mTerrainConstants = 0;
    mTerrainView = -1;
    mBound = kBoundNone;
    mNeutralLight = 0;
    mTerrainLod = 0;
    mTerrainLodTexture = -2;
    mModelVs = 0;
    mModelLayout = 0;
    mModelBuffer = mModelIndexBuffer = 0;
    mModelCapacity = mModelIndexCapacity = 0;
    mModelVerts = 0;
    mNumModelVerts = mMaxModelVerts = 0;
    mModelIndices = 0;
    mNumModelIndices = mMaxModelIndices = 0;
    mModelFirst = 0;
    mMaxModelDraws = 0;
    mModelConstants = 0;
    mMeshDraws = 0;
    const char* uvShift = getenv("SSX3_GFX_UVSHIFT");    // round RF1 (drawMesh): 1 = S8 everywhere, meshes = none
    mMeshUvShift = !uvShift ? 0 : !strcmp(uvShift, "meshes") ? 2 : atoi(uvShift) != 0;
    memset(mTexLevels, 0, sizeof mTexLevels);
    memset(mTexLodK, 0, sizeof mTexLodK);
    mDrawMs = mDrawMax = 0.0;
    mPatchDraws = 0;
    mVertexBuffer = 0;
    mVertexCapacity = 0;
    mUiTextBuffer = 0;
    mUiTextCapacity = 0;
    mLineBuffer = 0;
    mLineCapacity = 0;
    mLines = 0;
    mNumLines = mMaxLines = 0;
    mLineFirst = mLineCount = 0;
    mMaxLineDraws = 0;
    mDrawConstants = 0;
    mPresentConstants = 0;
    mRaster = 0;
    memset(mSamplers, 0, sizeof mSamplers);
    memset(mDepthStates, 0, sizeof mDepthStates);
    memset(mBlendKeys, 0, sizeof mBlendKeys);
    memset(mBlendStates, 0, sizeof mBlendStates);
    mNumBlendStates = 0;
    memset(mTextures, 0, sizeof mTextures);
    mBlank = 0;
    mDumpDir = getenv("SSX3_FRAME_DIR");
    if (mDumpDir && !*mDumpDir)
        mDumpDir = 0;
    const char* every = getenv("SSX3_FRAME_EVERY");
    mDumpEvery = every ? atoi(every) : 1;
    if (mDumpEvery < 1)
        mDumpEvery = 1;
    memset(mDumpRanges, 0, sizeof mDumpRanges);
    const char* ranges = getenv("SSX3_FRAME_RANGES");     // "a-b/n,c-d/n": also every n-th frame from a to b
    for (int i = 0; ranges && *ranges && i < 8; i++) {
        int a = 0, b = 0, n = 1;
        if (sscanf(ranges, "%d-%d/%d", &a, &b, &n) < 2)
            break;
        mDumpRanges[i][0] = a, mDumpRanges[i][1] = b, mDumpRanges[i][2] = n < 1 ? 1 : n;
        ranges = strchr(ranges, ',');
        ranges = ranges ? ranges + 1 : 0;
    }
    memset(mWarnedBlend, 0, sizeof mWarnedBlend);
    mWarnedPresent = 0;
    mSwapFlags = 0;
    mTearing = 0;
    mLatencyWait = 0;
    mSlotHeld = 0;
    mNoWindow = 0;
    mFrameCopy = 0;
    mFrameCopyTexture = 0;
    mDepthTexture = 0;
    memset(mPassPs, 0, sizeof mPassPs);
    mPassConstants = 0;
    mNoColour = 0;
    memset(mGlow, 0, sizeof mGlow);
    memset(mGlowView, 0, sizeof mGlowView);
    memset(mGlowTexture, 0, sizeof mGlowTexture);
    mGlowSize = 0;
    memset(mZFrames, 0, sizeof mZFrames);
    mZFrame = 0;
    memset(mZResults, 0, sizeof mZResults);
    mZNext = 0;
    memset(mTargets, 0, sizeof mTargets);
    mNumTargets = 0;
    mFrameW = mFrameH = 0;
    mSamples = 1;
    mWantSamples = 1, mAniso = 1, mVsync = 1, mShadowScale = 1, mRenderScale = 1, mWidescreen = 0;
    mUi = kUiNative, mUiImagesStretch = 0, mUiAspect = 0.0f;
    mStretch = 0, mRenderPercent = 100, mFilter = 0, mGamma = 1.0f;
    mSettingsGen = 0, mSwapKeep = 0;
    mAspect = 0.0f;
    mPictureAspect = 4.0f / 3.0f;
    mInitWidth = kGfxScreenWidth, mInitHeight = kGfxScreenHeight;
    memset(mActive, 0, sizeof mActive);
    memset(&mScene, 0, sizeof mScene);
    memset(&mOverlay, 0, sizeof mOverlay);
    memset(&mOverlayLeft, 0, sizeof mOverlayLeft);
    memset(&mActiveSpace, 0, sizeof mActiveSpace);
    memset(mExtend, 0, sizeof mExtend);
    memset(&mOverlayRight, 0, sizeof mOverlayRight);
    memset(&mCover, 0, sizeof mCover);
    mScissorWide = 0;
    memset(&mSpace, 0, sizeof mSpace);
    mSpaceTargetW = mSpaceTargetH = 0;
    mSpaceLod = 0.0f;
    mSpaceConstants = 0;
    mResolved = 0;
    mResolvedTexture = 0;
    memset(mPassPsMs, 0, sizeof mPassPsMs);
    memset(mTexLevelOffset, 0, sizeof mTexLevelOffset);
    memset(mTexHardwareLod, 0, sizeof mTexHardwareLod);
    mAa = mAaSetting = kAaClassic;
    mSplit = 0;
    memset(&mOut, 0, sizeof mOut);
    mFrameCopyView = 0;
    memset(&mSceneOut, 0, sizeof mSceneOut);
    mPostReady = 0;
    mFxaaPs = mCopyUpPs = mDepthUpPs = 0;
    mTaaConstants = 0;
    mMrt = mTaaReady = 0;
    memset(mMotionTex, 0, sizeof mMotionTex);
    memset(mMotionView, 0, sizeof mMotionView);
    memset(mMotionSrv, 0, sizeof mMotionSrv);
    mMotionW = mMotionH = 0;
    mDrawTaaVs = mModelTaaVs = mTerrainTaaVs = 0;
    mDrawTaaPs = mTerrainTaaPs = mMotionPs = mDebugPs = 0;
    mModelTaaLayout = 0;
    mMotionConstants = 0;
    mMotionKey = -1;
    mModelPrevBuffer = 0;
    mModelPrevCapacity = 0;
    mPrevPos = 0;
    mMaxPrevPos = 0;
    mDrawPrev = 0;
    mMaxDrawPrev = 0;
    for (int k = 0; k < 2; k++)
        mRecs[k] = 0, mNumRecs[k] = mMaxRecs[k] = 0, mPos[k] = 0, mNumPos[k] = mMaxPos[k] = 0;
    mRecPrev = 0;
    mRecHash = 0;
    mRecHashSize = 0;
    mRecUsed = 0;
    mMaxRecUsed = 0;
    mNumPrevViews = mPrevMain = mPrevWide = mPrevOverlay = mPrevW = mPrevH = mPrevOutW = mHavePrev = 0;
    memset(mReproj, 0, sizeof mReproj);
    mTaaPicture = 0;
    const char* dbg = getenv("SSX3_AA_DEBUG");
    mAaDebug = !dbg ? 0 : !strcmp(dbg, "mv") ? 1 : !strcmp(dbg, "reactive") ? 2 : !strcmp(dbg, "depth") ? 3 : 0;
    const char* jit = getenv("SSX3_TAA_JITTER");
    mJitterOff = jit && !strcmp(jit, "0");
    memset(&mTemporal, 0, sizeof mTemporal);
    mTaaPs = 0;
    for (int k = 0; k < 2; k++)
        mHist[k] = 0, mHistView[k] = 0, mHistSrv[k] = 0;
    mHistW = mHistH = mHistCur = mHistValid = 0;
    const char* ta = getenv("SSX3_TAA_ALPHA");
    mTaaWeight = ta && atof(ta) > 0.0 && atof(ta) <= 1.0 ? (float)atof(ta) : 0.1f;
    mUpscale = kUpOff;
    mUpRatio = 0.0f;
    mDlssQuality = mDlssQualityNow = 5;
    mDlssPreset = mDlssWant = mDlssNow = mFxaaOff = 0;
    mSharpen = -1.0f;
    const char* js = getenv("SSX3_DLSS_JITTER");
    mJitterSign = js && !strcmp(js, "-1") ? -1.0f : 1.0f;
    mDlss = 0;
    mDepthCopyPs = mDlssOutPs = 0;
    mFsrReady = 0;
    mEasuPs = mRcasPs = 0;
    mFsrConstants = 0;
    const char* tr = getenv("SSX3_TAA_REACTIVE");
    mReactiveWeight = tr && atof(tr) >= 0.0 ? (float)atof(tr) : 1.0f;
    const char* stats = getenv("SSX3_GFX_STATS");
    mStats = stats && *stats && *stats != '0';
    mStatsStart = mPresentMs = mPresentMax = 0.0;
    mStatsFrames = 0;
}

cGfxD3D11Backend::~cGfxD3D11Backend()
{
    if (mContext)
        mContext->ClearState();
    for (int i = 0; i < kGfxMaxTextures; i++)
        Release(mTextures[i]);
    for (int i = 0; i < mNumBlendStates; i++)
        Release(mBlendStates[i]);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 2; j++)
            for (int k = 0; k < 3; k++)
                Release(mDepthStates[i][j][k]);
    for (int i = 0; i < 16; i++)
        Release(mSamplers[i]);
    Release(mBlank);
    Release(mNeutralLight);
    Release(mTerrainLod);
    Release(mModelConstants);
    Release(mModelBuffer);
    Release(mModelIndexBuffer);
    free(mModelVerts);
    free(mModelIndices);
    free(mModelFirst);
    Release(mModelLayout);
    Release(mModelVs);
    Release(mTerrainConstants);
    Release(mPatchIndices);
    Release(mTerrainBuffer);
    free(mTerrainVerts);
    free(mTerrainFirst);
    Release(mTerrainLayout);
    Release(mTerrainPs);
    Release(mTerrainVs);
    Release(mRaster);
    Release(mPresentConstants);
    Release(mDrawConstants);
    Release(mVertexBuffer);
    Release(mUiTextBuffer);
    Release(mLineBuffer);
    free(mLines);
    free(mLineFirst);
    free(mLineCount);
    Release(mPresentPs);
    Release(mPresentVs);
    Release(mLayout);
    Release(mDrawPs);
    Release(mDrawVs);
    Release(mDumpStaging);
    Release(mWindowStaging);
    Release(mDumpView);
    Release(mDump);
    for (int f = 0; f < kZFrames; f++)
        for (int q = 0; q < kZPerFrame; q++)
            Release(mZFrames[f].mQueries[q]);
    for (int k = 0; k < mNumTargets; k++)
        Release(mTargets[k].mView);
    for (int k = 0; k < 2; k++) {
        Release(mGlowTexture[k]);
        Release(mGlowView[k]);
        Release(mGlow[k]);
    }
    for (int k = 0; k < kPassShaders; k++) {
        Release(mPassPs[k]);
        Release(mPassPsMs[k]);
    }
    Release(mSpaceConstants);
    if (mSplit)
        swapFrame();
    swapFrame();                                // round A1: the output set
    releaseFrame();
    swapFrame();
    Release(mFxaaPs);
    Release(mCopyUpPs);
    Release(mDepthUpPs);
    Release(mTaaConstants);
    delete mDlss;                               // round D2: ends the helper
    Release(mDepthCopyPs);
    Release(mDlssOutPs);
    Release(mEasuPs);
    Release(mRcasPs);
    Release(mFsrConstants);
    releaseMotion();
    historyTargets(0, 0);
    Release(mTaaPs);
    Release(mDrawTaaVs);
    Release(mModelTaaVs);
    Release(mTerrainTaaVs);
    Release(mDrawTaaPs);
    Release(mTerrainTaaPs);
    Release(mMotionPs);
    Release(mDebugPs);
    Release(mModelTaaLayout);
    Release(mMotionConstants);
    Release(mModelPrevBuffer);
    free(mPrevPos);
    free(mDrawPrev);
    for (int k = 0; k < 2; k++)
        free(mRecs[k]), free(mPos[k]);
    free(mRecHash);
    free(mRecUsed);
    Release(mFrameCopyView);
    Release(mResolvedTexture);
    Release(mResolved);
    Release(mPassConstants);
    Release(mNoColour);
    Release(mFrameCopyTexture);
    Release(mFrameCopy);
    Release(mDepthTexture);
    Release(mDepthView);
    Release(mFrameTexture);
    Release(mFrameView);
    Release(mFrame);
    Release(mBackBufferView);
    if (mLatencyWait)
        CloseHandle(mLatencyWait);
    Release(mSwapChain);
    Release(mContext);
    Release(mDevice);
    if (mCompilerDll)
        FreeLibrary(mCompilerDll);
}

int cGfxD3D11Backend::fail(const char* what, HRESULT hr)
{
    HostLog("gfx", "D3D11: %s failed (0x%08lx)", what, (unsigned long)hr);
    return 0;
}

// ---- set-up -----------------------------------------------------------------------------------------------------

int cGfxD3D11Backend::Init()
{
    mCompilerDll = LoadLibraryA("d3dcompiler_47.dll");
    if (mCompilerDll)
        mCompile = (pD3DCompile)(void*)GetProcAddress(mCompilerDll, "D3DCompile");
    if (!mCompile) {
        HostLog("gfx", "D3D11: d3dcompiler_47.dll / D3DCompile not found");
        return 0;
    }
    readSettings();
    if (!createDevice())
        return 0;
    mDlss = new cDlssBridge(mDevice, mContext);     // round D2: the helper starts when DLSS is chosen or asked about
    return createShaders() && createStates() && createTargets() && createPassResources();
}

/** A hardware device (feature level 10.0 or better: shader model 4), else WARP; SSX3_D3D11_WARP=1 forces WARP. */
int cGfxD3D11Backend::createDevice()
{
    static const D3D_FEATURE_LEVEL kLevels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1,
                                                D3D_FEATURE_LEVEL_10_0};
    const char* warp = getenv("SSX3_D3D11_WARP");
    int useWarp = warp && *warp && *warp != '0';
    D3D_FEATURE_LEVEL level;
    HRESULT hr = E_FAIL;
    if (!useWarp)
        hr = D3D11CreateDevice(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, kLevels, 3, D3D11_SDK_VERSION, &mDevice, &level,
                               &mContext);
    if (FAILED(hr)) {
        if (!useWarp)
            HostLog("gfx", "D3D11: no hardware device (0x%08lx): WARP", (unsigned long)hr);
        hr = D3D11CreateDevice(0, D3D_DRIVER_TYPE_WARP, 0, 0, kLevels, 3, D3D11_SDK_VERSION, &mDevice, &level,
                               &mContext);
        if (FAILED(hr))
            return fail("D3D11CreateDevice", hr);
    }
    char name[128] = "?";
    IDXGIDevice* dxgi = 0;
    IDXGIAdapter* adapter = 0;
    DXGI_ADAPTER_DESC desc;
    if (SUCCEEDED(mDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgi))
        && SUCCEEDED(dxgi->GetAdapter(&adapter)) && SUCCEEDED(adapter->GetDesc(&desc)))
        WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof name, 0, 0);
    Release(adapter);
    Release(dxgi);
    HostLog("gfx", "D3D11: %s, feature level %d.%d", name, (level >> 12) & 15, (level >> 8) & 15);
    return 1;
}

/** Round R2: 1 when DXGI can present with tearing (IDXGIFactory5, Windows 10 1607 and later; variable refresh). */
static int TearingSupported(IDXGIFactory2* factory)
{
    IDXGIFactory5* f5 = 0;
    BOOL allow = FALSE;
    if (FAILED(factory->QueryInterface(__uuidof(IDXGIFactory5), (void**)&f5)))
        return 0;
    if (FAILED(f5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allow, sizeof allow)))
        allow = FALSE;
    f5->Release();
    return allow != FALSE;
}

/**
 * A flip-model swap chain on the SDL window's HWND (FLIP_DISCARD, else FLIP_SEQUENTIAL), RGBA8, frame latency 1.
 * Round R2: vsync = 0 allows tearing when DXGI can; fps not native has 3 buffers (a picture never waits for the one
 * on screen), and with vsync a frame-latency waitable object the pacer waits on (WaitDisplay).
 */
int cGfxD3D11Backend::createSwapChain()
{
    HWND hwnd = (HWND)PlatWindowNativeHandle();
    if (!hwnd) {
        HostLog("gfx", "D3D11: the window has no HWND");
        return 0;
    }
    PlatWindowPixelSize(&mBackWidth, &mBackHeight);
    if (mBackWidth <= 0 || mBackHeight <= 0)
        mBackWidth = kGfxScreenWidth, mBackHeight = kGfxScreenHeight;
    IDXGIDevice1* dxgi = 0;
    IDXGIAdapter* adapter = 0;
    IDXGIFactory2* factory = 0;
    HRESULT hr = mDevice->QueryInterface(__uuidof(IDXGIDevice1), (void**)&dxgi);
    if (SUCCEEDED(hr))
        hr = dxgi->GetAdapter(&adapter);
    if (SUCCEEDED(hr))
        hr = adapter->GetParent(__uuidof(IDXGIFactory2), (void**)&factory);
    if (FAILED(hr)) {
        Release(adapter);
        Release(dxgi);
        return fail("IDXGIFactory2 (DXGI 1.2)", hr);
    }
    DXGI_SWAP_CHAIN_DESC1 sd;
    memset(&sd, 0, sizeof sd);
    sd.Width = (UINT)mBackWidth;
    sd.Height = (UINT)mBackHeight;
    sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    mSwapKeep = GfxPaceKeep();
    sd.BufferCount = mSwapKeep ? kSwapBuffersPaced : kSwapBuffers;
    sd.Scaling = DXGI_SCALING_STRETCH;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    sd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    mTearing = !mVsync && TearingSupported(factory);
    sd.Flags = (mTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0)
               | (mVsync && mSwapKeep ? DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT : 0);
    hr = factory->CreateSwapChainForHwnd(mDevice, hwnd, &sd, 0, 0, &mSwapChain);
    if (FAILED(hr)) {
        sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;          // before Windows 10
        hr = factory->CreateSwapChainForHwnd(mDevice, hwnd, &sd, 0, 0, &mSwapChain);
    }
    if (FAILED(hr) && sd.Flags) {
        sd.Flags = 0;                                               // Windows 8: neither flag
        mTearing = 0;
        hr = factory->CreateSwapChainForHwnd(mDevice, hwnd, &sd, 0, 0, &mSwapChain);
    }
    if (SUCCEEDED(hr)) {
        factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
        IDXGISwapChain2* sc2 = 0;
        if ((sd.Flags & DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT)
            && SUCCEEDED(mSwapChain->QueryInterface(__uuidof(IDXGISwapChain2), (void**)&sc2))) {
            sc2->SetMaximumFrameLatency(1);
            mLatencyWait = sc2->GetFrameLatencyWaitableObject();
            sc2->Release();
        } else {
            dxgi->SetMaximumFrameLatency(1);
        }
        mSwapFlags = sd.Flags;
    }
    Release(factory);
    Release(adapter);
    Release(dxgi);
    if (FAILED(hr))
        return fail("CreateSwapChainForHwnd", hr);
    ID3D11Texture2D* back = 0;
    hr = mSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateRenderTargetView(back, 0, &mBackBufferView);
    Release(back);
    if (FAILED(hr))
        return fail("the back buffer's view", hr);
    HostLog("gfx", "D3D11: swap chain %dx%d, %s, %u buffers, %s", mBackWidth, mBackHeight,
            sd.SwapEffect == DXGI_SWAP_EFFECT_FLIP_DISCARD ? "flip discard" : "flip sequential", sd.BufferCount,
            mLatencyWait ? "vsync, waitable (the pacer waits for each refresh)" : mVsync ? "vsync"
            : mTearing ? "no vsync, tearing allowed" : "no vsync (no tearing support: the compositor drops pictures)");
    return 1;
}

/** @p msaa / @p taa: with the MSAA / TAA variants' macro; @p source: kShaderSource, or round A1's kPostSource. */
int cGfxD3D11Backend::compileShader(const char* entry, const char* profile, ID3DBlob** code, int msaa, int taa,
                                    const char* source)
{
    ID3DBlob* errors = 0;
    static const D3D_SHADER_MACRO kMsaa[] = {{"MSAA", "1"}, {0, 0}};
    static const D3D_SHADER_MACRO kTaa[] = {{"TAA", "1"}, {0, 0}};
    const char* src = source ? source : kShaderSource;
    HRESULT hr = mCompile(src, strlen(src), "ssx3_gfx.hlsl", msaa ? kMsaa : taa ? kTaa : 0, 0, entry, profile,
                          D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, code, &errors);
    if (FAILED(hr)) {
        HostLog("gfx", "D3D11: compiling %s failed (0x%08lx): %.600s", entry, (unsigned long)hr,
                errors ? (const char*)errors->GetBufferPointer() : "");
        Release(errors);
        return 0;
    }
    Release(errors);
    return 1;
}

int cGfxD3D11Backend::createShaders()
{
    ID3DBlob* vs = 0;
    ID3DBlob* ps = 0;
    ID3DBlob* pvs = 0;
    ID3DBlob* pps = 0;
    ID3DBlob* tvs = 0;
    ID3DBlob* tps = 0;
    ID3DBlob* mvs = 0;
    int ok = compileShader("DrawVs", "vs_4_0", &vs) && compileShader("DrawPs", "ps_4_0", &ps)
             && compileShader("PresentVs", "vs_4_0", &pvs) && compileShader("PresentPs", "ps_4_0", &pps)
             && compileShader("TerrainVs", "vs_4_0", &tvs) && compileShader("TerrainPs", "ps_4_0", &tps)
             && compileShader("ModelVs", "vs_4_0", &mvs);
    HRESULT hr = S_OK;
    if (ok) {
        static const D3D11_INPUT_ELEMENT_DESC kLayout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        };
        hr = mDevice->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), 0, &mDrawVs);
        if (SUCCEEDED(hr))
            hr = mDevice->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), 0, &mDrawPs);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateInputLayout(kLayout, 3, vs->GetBufferPointer(), vs->GetBufferSize(), &mLayout);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateVertexShader(pvs->GetBufferPointer(), pvs->GetBufferSize(), 0, &mPresentVs);
        if (SUCCEEDED(hr))
            hr = mDevice->CreatePixelShader(pps->GetBufferPointer(), pps->GetBufferSize(), 0, &mPresentPs);
        static const D3D11_INPUT_ELEMENT_DESC kTerrainLayout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        };
        if (SUCCEEDED(hr))
            hr = mDevice->CreateVertexShader(tvs->GetBufferPointer(), tvs->GetBufferSize(), 0, &mTerrainVs);
        if (SUCCEEDED(hr))
            hr = mDevice->CreatePixelShader(tps->GetBufferPointer(), tps->GetBufferSize(), 0, &mTerrainPs);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateInputLayout(kTerrainLayout, 3, tvs->GetBufferPointer(), tvs->GetBufferSize(),
                                            &mTerrainLayout);
        static const D3D11_INPUT_ELEMENT_DESC kModelLayout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        };
        if (SUCCEEDED(hr))
            hr = mDevice->CreateVertexShader(mvs->GetBufferPointer(), mvs->GetBufferSize(), 0, &mModelVs);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateInputLayout(kModelLayout, 3, mvs->GetBufferPointer(), mvs->GetBufferSize(),
                                            &mModelLayout);
        if (FAILED(hr))
            ok = fail("creating the shaders", hr);
    }
    Release(vs);
    Release(ps);
    Release(pvs);
    Release(pps);
    Release(tvs);
    Release(tps);
    Release(mvs);
    return ok;
}

/** The fixed states: rasterizer (no culling: the GS draws both windings; scissor on), samplers, depth, buffers. */
/**
 * The samplers (mSamplers): bit 0 clamp U, bit 1 clamp V, bit 2 filtered (trilinear; bilinear with mFilter 0: mips by
 * point), bit 3 anisotropic with bit 2 (mAniso > 1). Round O2: made again when anisotropy changes.
 */
int cGfxD3D11Backend::createSamplers()
{
    for (int i = 0; i < 16; i++) {
        Release(mSamplers[i]);
        D3D11_SAMPLER_DESC sd;
        memset(&sd, 0, sizeof sd);
        sd.Filter = !(i & 4) ? D3D11_FILTER_MIN_MAG_MIP_POINT
                    : mFilter ? D3D11_FILTER_MIN_MAG_MIP_LINEAR : D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
        if ((i & 12) == 12 && mAniso > 1) {
            sd.Filter = D3D11_FILTER_ANISOTROPIC;
            sd.MaxAnisotropy = (UINT)mAniso;
        }
        sd.AddressU = (i & 1) ? D3D11_TEXTURE_ADDRESS_CLAMP : D3D11_TEXTURE_ADDRESS_WRAP;
        sd.AddressV = (i & 2) ? D3D11_TEXTURE_ADDRESS_CLAMP : D3D11_TEXTURE_ADDRESS_WRAP;
        sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        HRESULT hr = mDevice->CreateSamplerState(&sd, &mSamplers[i]);
        if (FAILED(hr))
            return fail("CreateSamplerState", hr);
    }
    return 1;
}

int cGfxD3D11Backend::createStates()
{
    D3D11_RASTERIZER_DESC rd;
    memset(&rd, 0, sizeof rd);
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    rd.ScissorEnable = TRUE;
    HRESULT hr = mDevice->CreateRasterizerState(&rd, &mRaster);
    if (FAILED(hr))
        return fail("CreateRasterizerState", hr);
    if (!createSamplers())
        return 0;
    // GS ZTST NEVER, ALWAYS, GEQUAL, GREATER on the depth GsPosition writes, 1 - z / w (the GS's sense: reversed Z)
    static const D3D11_COMPARISON_FUNC kZFunc[4] = {D3D11_COMPARISON_NEVER, D3D11_COMPARISON_ALWAYS,
                                                    D3D11_COMPARISON_GREATER_EQUAL, D3D11_COMPARISON_GREATER};
    for (int f = 0; f < 4; f++) {
        for (int w = 0; w < 2; w++) {
            for (int sm = 0; sm < 3; sm++) {
                D3D11_DEPTH_STENCIL_DESC dd;
                memset(&dd, 0, sizeof dd);
                dd.DepthEnable = TRUE;      // a draw without the Z test still writes Z when ZMSK allows (as sw)
                dd.DepthWriteMask = w ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
                dd.DepthFunc = kZFunc[f];
                dd.StencilEnable = sm != 0;
                dd.StencilReadMask = dd.StencilWriteMask = 0xFF;
                D3D11_DEPTH_STENCILOP_DESC op;
                op.StencilFailOp = op.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
                op.StencilPassOp = sm == 1 ? D3D11_STENCIL_OP_REPLACE : D3D11_STENCIL_OP_KEEP;
                op.StencilFunc = sm == 2 ? D3D11_COMPARISON_EQUAL : D3D11_COMPARISON_ALWAYS;
                dd.FrontFace = dd.BackFace = op;
                hr = mDevice->CreateDepthStencilState(&dd, &mDepthStates[f][w][sm]);
                if (FAILED(hr))
                    return fail("CreateDepthStencilState", hr);
            }
        }
    }
    D3D11_BUFFER_DESC bd;
    memset(&bd, 0, sizeof bd);
    bd.ByteWidth = sizeof(sDrawConstants);
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    hr = mDevice->CreateBuffer(&bd, 0, &mDrawConstants);
    if (SUCCEEDED(hr)) {
        bd.ByteWidth = 32;
        hr = mDevice->CreateBuffer(&bd, 0, &mPresentConstants);
    }
    if (SUCCEEDED(hr)) {
        bd.ByteWidth = 64;
        hr = mDevice->CreateBuffer(&bd, 0, &mTerrainConstants);
    }
    if (SUCCEEDED(hr)) {
        bd.ByteWidth = 64;
        hr = mDevice->CreateBuffer(&bd, 0, &mModelConstants);
    }
    if (SUCCEEDED(hr)) {
        bd.ByteWidth = 16;
        hr = mDevice->CreateBuffer(&bd, 0, &mTerrainLod);
    }
    if (FAILED(hr))
        return fail("the constant buffers", hr);
    D3D11_BUFFER_DESC ib;
    memset(&ib, 0, sizeof ib);
    ib.ByteWidth = kGfxPatchIndices * sizeof(unsigned short);
    ib.Usage = D3D11_USAGE_IMMUTABLE;
    ib.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA indices = {GfxPatchGridIndices(), 0, 0};
    hr = mDevice->CreateBuffer(&ib, &indices, &mPatchIndices);
    if (FAILED(hr))
        return fail("the patch index buffer", hr);
    static const unsigned int kZero = 0;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = td.Height = 1;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init = {&kZero, 4, 0};
    ID3D11Texture2D* blank = 0;
    hr = mDevice->CreateTexture2D(&td, &init, &blank);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(blank, 0, &mBlank);
    Release(blank);
    static const unsigned char kNeutral[4] = {0, 0, 0, 0x80};
    D3D11_SUBRESOURCE_DATA neutral = {kNeutral, 4, 0};
    ID3D11Texture2D* light = 0;
    if (SUCCEEDED(hr))
        hr = mDevice->CreateTexture2D(&td, &neutral, &light);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(light, 0, &mNeutralLight);
    Release(light);
    if (FAILED(hr))
        return fail("the blank textures", hr);
    return 1;
}

/** The frame (render target + texture), its depth buffer, and the dump target with its CPU copy. */
/** The frame targets at the settings' first size (layout() resizes them per frame as the window asks). */
int cGfxD3D11Backend::createTargets()
{
    return resizeFrame(kGfxScreenWidth, kGfxScreenHeight, 1);
}

void cGfxD3D11Backend::releaseFrame()
{
    Release(mFrameTexture);
    Release(mFrameView);
    Release(mFrame);
    Release(mFrameCopyTexture);
    Release(mFrameCopyView);
    Release(mFrameCopy);
    Release(mDepthTexture);
    Release(mDepthView);
    Release(mResolvedTexture);
    Release(mResolved);
    Release(mDumpStaging);
    Release(mDumpView);
    Release(mDump);
}

/**
 * The frame target (RGBA16: the GS frame buffer, alpha = A / 128), its copy for the passes, the depth buffer (D32 +
 * the stencil byte; the fog reads it), with @p samples MSAA samples (then also the resolved frame), and the dump
 * target, all @p width x @p height (round S8: the window's size or a multiple of the PS2's). @return 1, or 0
 */
int cGfxD3D11Backend::resizeFrame(int width, int height, int samples)
{
    releaseFrame();
    mContext->OMSetRenderTargets(0, 0, 0);
    mFrameW = mFrameH = 0;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = (UINT)width;
    td.Height = (UINT)height;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R16G16B16A16_UNORM;
    td.SampleDesc.Count = (UINT)samples;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    HRESULT hr = mDevice->CreateTexture2D(&td, 0, &mFrame);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateRenderTargetView(mFrame, 0, &mFrameView);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(mFrame, 0, &mFrameTexture);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateTexture2D(&td, 0, &mFrameCopy);          // the full-screen passes' source (S7)
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(mFrameCopy, 0, &mFrameCopyTexture);
    if (SUCCEEDED(hr) && samples == 1)
        hr = mDevice->CreateRenderTargetView(mFrameCopy, 0, &mFrameCopyView);     // round A1: FXAA's scratch
    if (FAILED(hr))
        return fail("the frame target", hr);
    if (samples > 1) {
        td.SampleDesc.Count = 1;
        hr = mDevice->CreateTexture2D(&td, 0, &mResolved);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateShaderResourceView(mResolved, 0, &mResolvedTexture);
        if (FAILED(hr))
            return fail("the resolved frame", hr);
        td.SampleDesc.Count = (UINT)samples;
    }
    ID3D11Texture2D* depth = 0;
    td.Format = DXGI_FORMAT_R32G8X24_TYPELESS;        // D32 + the stencil byte (S6); the depth fog reads it (S7)
    td.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    hr = mDevice->CreateTexture2D(&td, 0, &depth);
    D3D11_DEPTH_STENCIL_VIEW_DESC dsv;
    memset(&dsv, 0, sizeof dsv);
    dsv.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    dsv.ViewDimension = samples > 1 ? D3D11_DSV_DIMENSION_TEXTURE2DMS : D3D11_DSV_DIMENSION_TEXTURE2D;
    if (SUCCEEDED(hr))
        hr = mDevice->CreateDepthStencilView(depth, &dsv, &mDepthView);
    D3D11_SHADER_RESOURCE_VIEW_DESC srv;
    memset(&srv, 0, sizeof srv);
    srv.Format = DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
    srv.ViewDimension = samples > 1 ? D3D11_SRV_DIMENSION_TEXTURE2DMS : D3D11_SRV_DIMENSION_TEXTURE2D;
    srv.Texture2D.MipLevels = 1;
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(depth, &srv, &mDepthTexture);
    Release(depth);
    if (FAILED(hr))
        return fail("the depth buffer", hr);
    mFrameW = width, mFrameH = height, mSamples = samples;
    float clear[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    mContext->ClearRenderTargetView(mFrameView, clear);
    HostLog("gfx", "D3D11: frame %dx%d, %dx MSAA, anisotropy %d", width, height, samples, mAniso);
    if (!mDumpDir)
        return 1;
    return makeDumpTargets();
}

int cGfxD3D11Backend::makeDumpTargets()
{
    if (mDump && mDumpView && mDumpStaging)
        return 1;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = (UINT)mFrameW;
    td.Height = (UINT)mFrameH;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET;
    HRESULT hr = mDevice->CreateTexture2D(&td, 0, &mDump);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateRenderTargetView(mDump, 0, &mDumpView);
    td.Usage = D3D11_USAGE_STAGING;
    td.BindFlags = 0;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (SUCCEEDED(hr))
        hr = mDevice->CreateTexture2D(&td, 0, &mDumpStaging);
    if (FAILED(hr))
        return fail("the dump target", hr);
    return 1;
}

/** "W:H" or a number -> the aspect; "auto" or anything else -> 0 (the window's). */
static float ParseAspect(const char* v)
{
    float a = 0.0f, b = 0.0f;
    if (sscanf(v, "%f:%f", &a, &b) == 2 && a > 0.0f && b > 0.0f)
        return a / b;
    if (sscanf(v, "%f", &a) == 1 && a > 0.5f && a < 5.0f)
        return a;
    return 0.0f;
}

/**
 * The display / quality settings (plat/settings.h; SETTINGS.md), read at start and (round O2) again whenever they
 * change (applySettings).
 */
void cGfxD3D11Backend::readSettings()
{
    mSettingsGen = PlatSettingsGeneration();
    mRenderScale = PlatSettingInt("render_scale", 0);
    mRenderScale = mRenderScale < 0 ? 0 : (mRenderScale > 8 ? 8 : mRenderScale);
    mRenderPercent = PlatSettingInt("render_resolution", 100);
    mRenderPercent = mRenderPercent < 25 ? 25 : (mRenderPercent > 400 ? 400 : mRenderPercent);
    mAspect = ParseAspect(PlatSetting("aspect"));
    mStretch = !strcmp(PlatSetting("aspect_scaling"), "stretch");
    int brightness = PlatSettingInt("brightness", 50);
    brightness = brightness < 0 ? 0 : (brightness > 100 ? 100 : brightness);
    mGamma = brightness == 50 ? 1.0f : powf(2.0f, (50 - brightness) / 50.0f);     // 0: gamma 2, 100: gamma 0.5
    mWidescreen = strcmp(PlatSetting("widescreen"), "0") != 0;    // 1, or race (round S10: races only)
    const char* ui = PlatSetting("ui");
    mUi = !strcmp(ui, "stretch") ? kUiStretch : (!strcmp(ui, "43") ? kUiCentre : kUiNative);
    mUiImagesStretch = !strcmp(PlatSetting("ui_images"), "stretch");
    mUiAspect = ParseAspect(PlatSetting("ui_width"));
    mVsync = PlatSettingInt("vsync", 1) != 0;
    mWantSamples = PlatSettingInt("msaa", 4);
    mWantSamples = mWantSamples >= 8 ? 8 : (mWantSamples >= 4 ? 4 : (mWantSamples >= 2 ? 2 : 1));
    const char* aa = PlatSetting("antialiasing");       // round A1: off, fxaa, msaa2/4/8, taa; empty: msaa's count
    mAaSetting = !strcmp(aa, "fxaa") ? kAaFxaa : !strcmp(aa, "taa") ? kAaTaa : kAaClassic;
    if (!strcmp(aa, "off") || mAaSetting != kAaClassic)
        mWantSamples = 1;
    else if (!strncmp(aa, "msaa", 4) && atoi(aa + 4) >= 2)
        mWantSamples = atoi(aa + 4) >= 8 ? 8 : (atoi(aa + 4) >= 4 ? 4 : 2);
    // round D2: upscaling (off, taa, dlss, fsr1) and DLAA take the anti-aliasing over; FSR 1 keeps off / FXAA
    const char* up = PlatSetting("upscaling");
    mUpscale = !strcmp(up, "taa") ? kUpTaa : !strcmp(up, "dlss") ? kUpDlss : !strcmp(up, "fsr1") ? kUpFsr1 : kUpOff;
    mDlssWant = mUpscale == kUpDlss || (mUpscale == kUpOff && !strcmp(aa, "dlaa"));
    mFxaaOff = mUpscale == kUpFsr1 && !strcmp(aa, "off");
    if (mUpscale != kUpOff || mDlssWant)
        mWantSamples = 1, mAaSetting = mUpscale == kUpFsr1 ? kAaFxaa : kAaTaa;
    const char* q = PlatSetting("upscaling_quality");   // auto (empty), quality, balanced, performance, ultra
    mDlssQuality = !strcmp(q, "quality") ? 2 : !strcmp(q, "balanced") ? 1 : !strcmp(q, "performance") ? 0
                 : !strcmp(q, "ultra") ? 3 : -1;     // NVSDK_NGX_PerfQuality_Value; -1 auto (layout: the size's)
    if (mUpscale == kUpOff)
        mDlssQuality = 5;                               // DLAA
    const char* preset = PlatSetting("dlss_preset");    // default (empty), j, k, l, m
    mDlssPreset = preset[0] >= 'j' && preset[0] <= 'm' && !preset[1] ? 10 + preset[0] - 'j' : 0;
    const char* sharp = PlatSetting("sharpening");      // auto (empty), off, low, medium, high: RCAS's stops
    mSharpen = !strcmp(sharp, "low") ? 1.0f : !strcmp(sharp, "medium") ? 0.5f : !strcmp(sharp, "high") ? 0.2f
             : !strcmp(sharp, "off") || mUpscale != kUpFsr1 ? -1.0f : 0.2f;     // auto: AMD's 0.2 with FSR 1
    const char* filter = PlatSetting("anisotropy");
    mFilter = strcmp(filter, "bilinear") != 0;                  // trilinear, or the mips of anisotropic filtering
    mAniso = !strcmp(filter, "bilinear") || !strcmp(filter, "trilinear") ? 1 : PlatSettingInt("anisotropy", 4);
    mAniso = mAniso < 1 ? 1 : (mAniso > 16 ? 16 : mAniso);
    mShadowScale = PlatSettingInt("shadow_scale", 3);
    mShadowScale = mShadowScale < 1 ? 1 : (mShadowScale > 4 ? 4 : mShadowScale);
    mInitWidth = PlatSettingInt("window_width", 1920);
    mInitHeight = PlatSettingInt("window_height", 1080);
    const char* w = getenv("SSX3_WINDOW");
    if (w)
        sscanf(w, "%dx%d", &mInitWidth, &mInitHeight);
    if (mInitWidth < 64 || mInitHeight < 64)
        mInitWidth = 1920, mInitHeight = 1080;
}

/**
 * Round O2: the settings changed (the Graphics Options menu, the console's `set`): read again, and what each change
 * needs made anew: the samplers (anisotropy), the shadow targets (shadow_scale), the swap chain (vsync, or the pacer
 * starting: its flags). The frame target follows in layout() (render_resolution, msaa, aspect), the rest per frame.
 */
void cGfxD3D11Backend::applySettings()
{
    int aniso = mAniso, filter = mFilter, shadow = mShadowScale, vsync = mVsync, samples = mWantSamples;
    int aa = mAaSetting;
    readSettings();
    if ((aniso != mAniso || filter != mFilter) && createSamplers())
        HostLog("gfx", "D3D11: texture filtering %s", mAniso > 1 ? "anisotropic" : mFilter ? "trilinear" : "bilinear");
    if (shadow != mShadowScale) {
        int ids[kMaxTargets][3], n = mNumTargets;
        for (int k = 0; k < n; k++)
            ids[k][0] = mTargets[k].mId, ids[k][1] = mTargets[k].mWidth, ids[k][2] = mTargets[k].mHeight;
        for (int k = 0; k < n; k++)
            CreateTarget(ids[k][0], ids[k][1], ids[k][2]);  // the game draws them again each frame
        HostLog("gfx", "D3D11: shadow_scale %d: %d targets made again", mShadowScale, n);
    }
    if (mSwapChain && vsync != mVsync)
        recreateSwapChain();
    if (samples != mWantSamples)
        HostLog("gfx", "D3D11: msaa %d (the frame target follows)", mWantSamples);
    if (aa != mAaSetting)
        HostLog("gfx", "D3D11: anti-aliasing %s", mAaSetting == kAaFxaa ? "FXAA" : mAaSetting == kAaTaa ? "TAA"
                                                                                                    : "MSAA / off");
    if (mDlssWant && mDlss)
        mDlss->Want();                              // round D2: the helper starts now (TAA until it is ready)
}

/**
 * This frame's layout (round S8): the picture (the window's aspect, or the setting's, 4:3 without widescreen) fitted
 * to the window; the frame target at the picture's size (render_scale 0) or at N x 448 rows; and the spaces the
 * list's 640 x 448 clip space is drawn in. A frame the front end projected wide (sGfxDrawList::mWide: Hor+) spreads
 * its 3D layers over the whole picture; a frame during which a movie plays is 4:3 in the middle, pillarboxed. The
 * front end learns the aspect for the next frame.
 * Round S10: the 2D layers keep their shape in every frame (ui=native): the 4:3 layout at the picture's height,
 * centred, with mOverlayLeft / mOverlayRight its copies against the edges of the middle ui_width of the picture
 * (overlay.cpp decides which group goes where); screen-wide fills cover the picture.
 */
void cGfxD3D11Backend::layout(const sGfxDrawList& list)
{
    int ww = 0, wh = 0;
    if (mSwapChain)
        PlatWindowPixelSize(&ww, &wh);
    if (ww <= 0 || wh <= 0)
        ww = mBackWidth > 0 ? mBackWidth : mInitWidth, wh = mBackHeight > 0 ? mBackHeight : mInitHeight;
    float aspect = mAspect > 0.0f ? mAspect : (float)ww / (float)wh;
    if (!mWidescreen || aspect < 4.0f / 3.0f)
        aspect = 4.0f / 3.0f;                       // narrower windows keep 4:3 and get bars above and below
    int pic[4];
    PlatWindowPictureRect(ww, wh, aspect, pic);
    int fw = pic[2], fh = pic[3];
    mAa = mAaSetting;                               // round A1: FXAA / TAA draw the 2D at the picture's size
    int ow = fw < 16 ? 16 : (fw > 16384 ? 16384 : fw), oh = fh < 16 ? 16 : (fh > 16384 ? 16384 : fh);
    mUpRatio = 0.0f;                                // round D2: upscaling / DLAA set the render size
    if (mUpscale != kUpOff || mDlssWant) {
        int quality = mDlssQuality;
        if (quality < 0)                            // auto: NVIDIA's table by the output's size
            quality = ow * oh <= 2560 * 1440 ? 2 : ow * oh <= 3840 * 2160 ? 0 : 3;
        mDlssQualityNow = quality;
        mUpRatio = quality == 2 ? 1.0f / 1.5f : quality == 1 ? 0.58f : quality == 0 ? 0.5f
                 : quality == 3 ? 1.0f / 3.0f : 1.0f;
        fw = (int)((float)ow * mUpRatio + 0.5f), fh = (int)((float)oh * mUpRatio + 0.5f);
    } else if (mRenderPercent != 100) {             // round O2: render_resolution
        fw = (int)((float)fw * mRenderPercent / 100.0f + 0.5f);
        fh = (int)((float)fh * mRenderPercent / 100.0f + 0.5f);
    }
    if (mRenderScale > 0) {
        fh = kGfxScreenHeight * mRenderScale;
        fw = (int)(kGfxScreenWidth * mRenderScale * aspect * 0.75f + 0.5f);
    }
    fw = fw < 16 ? 16 : (fw > 16384 ? 16384 : fw);
    fh = fh < 16 ? 16 : (fh > 16384 ? 16384 : fh);
    int samples = mWantSamples;
    while (samples > 1) {
        UINT q1 = 0, q2 = 0;
        if (mPassPsMs[0] && SUCCEEDED(mDevice->CheckMultisampleQualityLevels(DXGI_FORMAT_R16G16B16A16_UNORM,
                                                                             (UINT)samples, &q1))
            && SUCCEEDED(mDevice->CheckMultisampleQualityLevels(DXGI_FORMAT_D32_FLOAT_S8X24_UINT, (UINT)samples, &q2))
            && q1 && q2)
            break;
        samples >>= 1;
    }
    if ((fw != mFrameW || fh != mFrameH || samples != mSamples) && !resizeFrame(fw, fh, samples))
        resizeFrame(kGfxScreenWidth, kGfxScreenHeight, 1);
    fw = mFrameW, fh = mFrameH;
    if (mAa != kAaClassic && (mSamples != 1 || !postResources() || !resizeOut(ow, oh)))
        mAa = kAaClassic;                           // drawn as with anti-aliasing off
    if (mAa == kAaTaa && (!taaResources() || !motionTargets(mFrameW, mFrameH) || !historyTargets(ow, oh)))
        mAa = kAaFxaa;
    if (mAa != kAaTaa)
        mHavePrev = mHistValid = 0;                 // TAA starts afresh when it is chosen again
    if (mDlss)
        mDlss->Poll();                              // round D2: DLSS when the helper has the feature, else TAA
    mDlssNow = 0;
    if (mAa == kAaTaa && mDlssWant && mDlss && mFrameW <= ow && mFrameH <= oh)
        mDlssNow = mDlss->Prepare(mFrameW, mFrameH, ow, oh, mDlssQualityNow, mDlssPreset);
    if (mAa != kAaClassic)
        fw = mOut.mW, fh = mOut.mH;                 // the spaces at the output's size; the 3D's scaled below
    else if (mOut.mFrame)
        resizeOut(0, 0);                            // released
    mPictureAspect = aspect;
    int w43 = (int)((float)fw * (4.0f / 3.0f) / aspect + 0.5f);
    w43 = w43 > fw ? fw : w43;
    int ox = (fw - w43) / 2;
    sSpace centre = {kGfxScreenWidth * 0.5f, kGfxScreenHeight * 0.5f, w43 / (float)kGfxScreenWidth,
                     fh / (float)kGfxScreenHeight, (float)ox, 0.0f};
    sSpace full = {kGfxScreenWidth * 0.5f, kGfxScreenHeight * 0.5f, fw / (float)kGfxScreenWidth,
                   fh / (float)kGfxScreenHeight, 0.0f, 0.0f};
    int movie = list.mOverlayState == kGfxOverlayStateMovie;
    int wide = list.mWide && !movie;
    mScene = wide ? full : centre;
    mActiveSpace = movie ? centre : full;
    for (int side = 0; side < 2; side++) {      // the side bars: their own 640 x 448 (empty for a movie, or at 4:3)
        mExtend[side] = centre;
        mExtend[side].mNx = movie ? 0.0f : (side ? fw - ox - w43 : ox) / (float)kGfxScreenWidth;
        mExtend[side].mX = side ? (float)(ox + w43) : 0.0f;
    }
    mOverlay = centre;
    mOverlayLeft = centre, mOverlayRight = centre;
    mCover = mActiveSpace;                      // round S11: k = the picture's width over its 4:3 width, uniformly
    mCover.mNy *= mActiveSpace.mNx / centre.mNx;
    mCover.mY = fh - kGfxScreenHeight * mCover.mNy;
    if (!movie) {
        int safe = mUiAspect > 0.0f ? (int)(fh * mUiAspect + 0.5f) : fw;
        safe = safe > fw ? fw : (safe < w43 ? w43 : safe);
        mOverlayLeft.mX = (float)((fw - safe) / 2);
        mOverlayRight.mX = (float)((fw - safe) / 2 + safe - w43);
    }
    mActive[0] = movie ? ox : 0;
    mActive[1] = 0;
    mActive[2] = movie ? w43 : fw;
    mActive[3] = fh;
    GfxSetDisplayAspect(aspect);
    mSceneOut = mScene;
    if (mAa != kAaClassic) {                        // round A1: the 3D at the frame's (render) size
        float sx = mFrameW / (float)mOut.mW, sy = mFrameH / (float)mOut.mH;
        mScene.mNx *= sx, mScene.mNy *= sy, mScene.mX *= sx, mScene.mY *= sy;
    }
    if (mAa == kAaTaa) {                            // the jitter: Halton (2, 3), 8 phases (16 when upscaling)
        unsigned int phases = mFrameW < mOut.mW ? 16u : 8u, n, k;
        float scale = mOut.mW / (float)mFrameW;
        if (mDlssWant)                              // round D2: DLSS's guide: 8 x the scale squared
            phases = (unsigned int)(8.0f * scale * scale + 0.999f);
        n = mTaaPicture++ % phases + 1;
        float x = 0.0f, y = 0.0f, f;
        for (k = n, f = 0.5f; k; k /= 2, f *= 0.5f)
            x += f * (float)(k % 2);
        for (k = n, f = 1.0f / 3.0f; k; k /= 3, f /= 3.0f)
            y += f * (float)(k % 3);
        mScene.mJx = mJitterOff ? 0.0f : x - 0.5f;
        mScene.mJy = mJitterOff ? 0.0f : y - 0.5f;
        mScene.mLodBias = log2f(mFrameW / (float)mOut.mW);  // the textures' detail of the output's size
        if (mDlssWant && mFrameW < mOut.mW)
            mScene.mLodBias -= 1.0f;                // round D2: DLSS's guide: one level sharper when upscaling
    }
}

/** Binds @p space (cSpace) for draws into a @p targetWidth x @p targetHeight target; @p lodShift: the GS LOD's. */
void cGfxD3D11Backend::setSpace(const sSpace& space, int targetWidth, int targetHeight, float lodShift)
{
    if (!memcmp(&space, &mSpace, sizeof space) && targetWidth == mSpaceTargetW && targetHeight == mSpaceTargetH
        && lodShift == mSpaceLod)
        return;
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mSpaceConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    float* k = (float*)m.pData;
    k[0] = space.mHalfW, k[1] = space.mHalfH, k[2] = space.mNx, k[3] = space.mNy;
    k[4] = space.mX, k[5] = space.mY, k[6] = 2.0f / targetWidth, k[7] = 2.0f / targetHeight;
    k[8] = (space.mNx - 1.0f) * 0.5f, k[9] = (space.mNy - 1.0f) * 0.5f, k[10] = lodShift, k[11] = 0.0f;
    k[12] = space.mJx, k[13] = space.mJy, k[14] = space.mLodBias, k[15] = 0.0f;   // round A1 (TAA)
    mContext->Unmap(mSpaceConstants, 0);
    mSpace = space;
    mSpaceTargetW = targetWidth, mSpaceTargetH = targetHeight;
    mSpaceLod = lodShift;
    mContext->VSSetConstantBuffers(6, 1, &mSpaceConstants);
    mContext->PSSetConstantBuffers(6, 1, &mSpaceConstants);
}

/**
 * The device rectangle of the GS pixels @p x0..@p x1, @p y0..@p y1 (inclusive) in the bound space: GS pixel i covers
 * the device pixels whose sample point GsPosition maps into [i, i + 1), clipped to the target.
 */
void cGfxD3D11Backend::spaceRect(int x0, int y0, int x1, int y1, D3D11_RECT* out)
{
    const sSpace& sp = mSpace;
    out->left = (LONG)(sp.mX + ceilf(sp.mNx * x0 - 0.001f));
    out->top = (LONG)(sp.mY + ceilf(sp.mNy * y0 - 0.001f));
    out->right = (LONG)(sp.mX + ceilf(sp.mNx * (x1 + 1) - 0.001f));
    out->bottom = (LONG)(sp.mY + ceilf(sp.mNy * (y1 + 1) - 0.001f));
    out->left = out->left < 0 ? 0 : out->left;
    out->top = out->top < 0 ? 0 : out->top;
    out->right = out->right > mSpaceTargetW ? mSpaceTargetW : out->right;
    out->bottom = out->bottom > mSpaceTargetH ? mSpaceTargetH : out->bottom;
}

/** The frame as one sample per pixel: the frame itself, or (MSAA) resolved into mResolved. */
ID3D11ShaderResourceView* cGfxD3D11Backend::resolvedFrame()
{
    if (mSamples <= 1)
        return mFrameTexture;
    mContext->OMSetRenderTargets(0, 0, 0);
    mContext->ResolveSubresource(mResolved, 0, mFrame, 0, DXGI_FORMAT_R16G16B16A16_UNORM);
    return mResolvedTexture;
}

/**
 * Round O2: the swap chain made again (vsync changed, or the pacer started: the flags DXGI takes only at creation).
 * The old one is released and the context flushed first (a flip-model window holds one swap chain at a time).
 */
void cGfxD3D11Backend::recreateSwapChain()
{
    if (mLatencyWait)
        CloseHandle(mLatencyWait);
    mLatencyWait = 0;
    mSlotHeld = 0;
    Release(mBackBufferView);
    mContext->OMSetRenderTargets(0, 0, 0);
    Release(mSwapChain);
    mContext->Flush();
    mSwapFlags = 0;
    if (!createSwapChain()) {
        HostLog("gfx", "D3D11: the swap chain could not be made again: frames are only drawn");
        Release(mSwapChain);
        mNoWindow = 1;
    }
}

void cGfxD3D11Backend::resizeSwapChain(int width, int height)
{
    Release(mBackBufferView);
    mContext->OMSetRenderTargets(0, 0, 0);
    HRESULT hr = mSwapChain->ResizeBuffers(0, (UINT)width, (UINT)height, DXGI_FORMAT_UNKNOWN, mSwapFlags);
    ID3D11Texture2D* back = 0;
    if (SUCCEEDED(hr))
        hr = mSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateRenderTargetView(back, 0, &mBackBufferView);
    Release(back);
    if (FAILED(hr)) {
        fail("ResizeBuffers", hr);
        return;
    }
    mBackWidth = width;
    mBackHeight = height;
}

// ---- textures ---------------------------------------------------------------------------------------------------

void cGfxD3D11Backend::CreateTexture(int id, int width, int height, const unsigned char* rgba, int levels,
                                     float lodK)
{
    if (id < 0 || id >= kGfxMaxTextures)
        return;
    DestroyTexture(id);
    if (levels < 1)
        levels = 1;
    if (levels > 16)
        levels = 16;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = (UINT)width;
    td.Height = (UINT)height;
    td.MipLevels = (UINT)levels;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init[16];
    const unsigned char* p = rgba;
    for (int k = 0; k < levels; k++) {
        int w = width >> k, h = height >> k;
        w = w < 1 ? 1 : w, h = h < 1 ? 1 : h;
        init[k].pSysMem = p;
        init[k].SysMemPitch = (UINT)w * 4;
        init[k].SysMemSlicePitch = 0;
        p += (size_t)w * h * 4;
    }
    ID3D11Texture2D* tex = 0;
    HRESULT hr = mDevice->CreateTexture2D(&td, init, &tex);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(tex, 0, &mTextures[id]);
    Release(tex);
    if (FAILED(hr))
        fail("CreateTexture2D", hr);
    mTexLevels[id] = levels;
    mTexLodK[id] = lodK;
    mTexLevelOffset[id] = 0.0f;
    mTexHardwareLod[id] = 0;
}

/** DXGI formats a replacement DDS may hold: bytes per 4 x 4 block (block-compressed) or per texel, and which. */
static int DdsFormat(unsigned int format, int* bytes, int* blocks)
{
    switch (format) {
    case 71: case 72: case 80: case 81:                     // BC1, BC4 (UNORM / SRGB / SNORM)
        *bytes = 8, *blocks = 1;
        return 1;
    case 74: case 75: case 77: case 78: case 83: case 84: case 95: case 96: case 98: case 99:   // BC2, 3, 5, 6H, 7
        *bytes = 16, *blocks = 1;
        return 1;
    case 28: case 29: case 87: case 91:                     // RGBA8, BGRA8 (UNORM / SRGB)
        *bytes = 4, *blocks = 0;
        return 1;
    }
    return 0;
}

/**
 * A texture pack's DDS (DX10 header, or the legacy DXT1 / DXT3 / DXT5 four-CCs) as texture @p id with its stored
 * mips; 3D draws sample it with the hardware's LOD (any size: the UVs are normalised), 2D ones its top level.
 */
int cGfxD3D11Backend::CreateReplacement(int id, const unsigned char* file, unsigned int size, int dds, int gsWidth,
                                        int gsHeight, float lodK)
{
    (void)gsHeight, (void)lodK;
    if (!dds || id < 0 || id >= kGfxMaxTextures || size < 128 || memcmp(file, "DDS ", 4))
        return 0;
    unsigned int h = (unsigned int)file[12] | (file[13] << 8) | (file[14] << 16) | ((unsigned int)file[15] << 24);
    unsigned int w = (unsigned int)file[16] | (file[17] << 8) | (file[18] << 16) | ((unsigned int)file[19] << 24);
    unsigned int mips = (unsigned int)file[28] | (file[29] << 8);
    const unsigned char* cc = file + 84;
    unsigned int format = 0, offset = 128;
    if (!memcmp(cc, "DX10", 4) && size >= 148) {
        format = (unsigned int)file[128] | (file[129] << 8);
        offset = 148;
    } else if (!memcmp(cc, "DXT1", 4)) {
        format = 71;
    } else if (!memcmp(cc, "DXT3", 4)) {
        format = 74;
    } else if (!memcmp(cc, "DXT5", 4)) {
        format = 77;
    }
    int bytes, blocks;
    if (!DdsFormat(format, &bytes, &blocks) || !w || !h || w > 16384 || h > 16384) {
        static int sWarned;
        if (!sWarned++)
            HostLog("gfx", "D3D11: a replacement DDS of DXGI format %u is not supported", format);
        return 0;
    }
    if (blocks && ((w & 3) || (h & 3)))
        return 0;
    mips = mips < 1 ? 1 : (mips > 16 ? 16 : mips);
    D3D11_SUBRESOURCE_DATA init[16];
    unsigned int at = offset, levels = 0;
    for (unsigned int k = 0; k < mips; k++) {
        unsigned int lw = w >> k ? w >> k : 1, lh = h >> k ? h >> k : 1;
        unsigned int pitch = blocks ? ((lw + 3) / 4) * bytes : lw * bytes;
        unsigned int rows = blocks ? (lh + 3) / 4 : lh;
        if (at + pitch * rows > size)
            break;
        init[k].pSysMem = file + at;
        init[k].SysMemPitch = pitch;
        init[k].SysMemSlicePitch = 0;
        at += pitch * rows;
        levels++;
    }
    if (!levels)
        return 0;
    DestroyTexture(id);
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = w;
    td.Height = h;
    td.MipLevels = levels;
    td.ArraySize = 1;
    td.Format = (DXGI_FORMAT)format;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* tex = 0;
    HRESULT hr = mDevice->CreateTexture2D(&td, init, &tex);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(tex, 0, &mTextures[id]);
    Release(tex);
    if (FAILED(hr)) {
        fail("CreateTexture2D (replacement)", hr);
        return 0;
    }
    mTexLevels[id] = (int)levels;
    mTexLodK[id] = 0.0f;
    mTexLevelOffset[id] = gsWidth > 0 ? log2f((float)w / (float)gsWidth) : 0.0f;
    mTexHardwareLod[id] = 1;
    return 1;
}

void cGfxD3D11Backend::DestroyTexture(int id)
{
    if (id >= 0 && id < kGfxMaxTextures) {
        Release(mTextures[id]);
        mTexLevels[id] = 0;
        mTexLevelOffset[id] = 0.0f;
        mTexHardwareLod[id] = 0;
    }
    for (int k = 0; k < mNumTargets; k++) {
        if (mTargets[k].mId == id) {
            Release(mTargets[k].mView);
            mTargets[k] = mTargets[--mNumTargets];
            break;
        }
    }
}

/**
 * A render target texture: RGBA8 (C / 255 as the frame), cleared to 0; mTextures[@p id] its shader view. Made
 * shadow_scale times the game's size (round S8; its draws keep the game's coordinates through their space).
 */
void cGfxD3D11Backend::CreateTarget(int id, int width, int height)
{
    if (id < 0 || id >= kGfxMaxTextures)
        return;
    DestroyTexture(id);
    if (mNumTargets >= kMaxTargets)
        return;
    int scale = mShadowScale;
    while (scale > 1 && (width * scale > 4096 || height * scale > 4096))
        scale--;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = (UINT)(width * scale);
    td.Height = (UINT)(height * scale);
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* tex = 0;
    sTarget& t = mTargets[mNumTargets];
    memset(&t, 0, sizeof t);
    HRESULT hr = mDevice->CreateTexture2D(&td, 0, &tex);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(tex, 0, &mTextures[id]);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateRenderTargetView(tex, 0, &t.mView);
    Release(tex);
    if (FAILED(hr)) {
        Release(mTextures[id]);
        Release(t.mView);
        fail("CreateTarget", hr);
        return;
    }
    float zero[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    mContext->ClearRenderTargetView(t.mView, zero);
    t.mId = id, t.mWidth = width, t.mHeight = height, t.mScale = scale;
    mNumTargets++;
    mTexLevels[id] = 1;
    mTexLodK[id] = 0.0f;
}

// ---- the frame --------------------------------------------------------------------------------------------------

/** Cleared like flipDisplayBuffers' clear strips: the clear colour with alpha 0x80 (1.0 here), Z far (0). */
void cGfxD3D11Backend::BeginFrame(const sGfxDrawList& list)
{
    GfxPerfGpuBegin(mDevice, mContext);     // round P1: GPU TIME from the picture's first command
    if (PlatSettingsGeneration() != mSettingsGen)
        applySettings();                    // round O2: a setting changed
    if (mSplit)
        swapFrame();                        // round A1: the frame's own targets again
    layout(list);
    float clear[4];
    for (int i = 0; i < 3; i++)
        clear[i] = list.mClear[i] / 255.0f;
    clear[3] = list.mClear[3] >= 0x80 ? 1.0f : list.mClear[3] / 128.0f;
    mContext->ClearRenderTargetView(mFrameView, clear);
    mContext->ClearDepthStencilView(mDepthView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 0.0f, 0);
    mMrt = mAa == kAaTaa;                   // round A1: no vector yet (the depth's), no reactive mark
    if (mMrt) {
        static const float kNone[4] = {32768.0f, 0.0f, 0.0f, 0.0f}, kZero[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        mContext->ClearRenderTargetView(mMotionView[0], kNone);
        mContext->ClearRenderTargetView(mMotionView[2], kZero);
    }
    pollZSamples(0);
}

/**
 * The D3D11 blend state of the GS ALPHA equation Cv = ((A - B) * C >> 7) + D (A, B, D: Cs, Cd, 0; C: As, Ad, FIX),
 * written as Cs * fs (op) Cd * fd: each colour's coefficient is a sum of +-C and 1 terms, which D3D11 has as ZERO,
 * ONE, C, INV_C, or -C through (REV_)SUBTRACT. A coefficient of 1 + C has no D3D11 factor: drawn with 1 (reported
 * once), except Cd x (1 + C) with no Cs term (CdPlusC, round G1: the snow sparkles' Cd x As + Cd), drawn as
 * C' x Cd + Cd with the shader writing C into the colour (SourceTerm kinds 6 / 7). Alpha is not blended: the frame
 * takes the source alpha. Cached by equation and write mask.
 */
/**
 * Round G1: 1 when @p st blends Cd x (1 + C) + 0 (A = D = Cd, B = 0) with C = As or FIX: the GS modes 10 / 21 (Cd x As
 * + Cd: the snow sparkles brighten the frame by their alpha). D3D11 has no 1 + C factor, so blendState draws it as
 * Cs x DEST_COLOR + Cd with the shader's colour C (SourceTerm kind 6: As, 7: FIX). Ad cannot be read: drawn as Cd.
 */
static int CdPlusC(const sGfxRenderState& st)
{
    return st.mBlend && st.mBlendA == kGfxBlendCd && st.mBlendD == kGfxBlendCd && st.mBlendB == kGfxBlendZero &&
           (st.mBlendC == kGfxBlendAs || st.mBlendC == kGfxBlendFix);
}

ID3D11BlendState* cGfxD3D11Backend::blendState(const sGfxRenderState& st, unsigned int writeMask,
                                               unsigned int motion)
{
    unsigned int a = st.mBlendA > 2 ? 2 : st.mBlendA, b = st.mBlendB > 2 ? 2 : st.mBlendB;
    unsigned int c = st.mBlendC > 2 ? 2 : st.mBlendC, d = st.mBlendD > 2 ? 2 : st.mBlendD;
    unsigned int key = st.mBlend ? 1u | a << 1 | b << 3 | c << 5 | d << 7 : 0u;
    key |= writeMask << 9;
    key |= mMrt ? (1u << 15) | motion << 13 : 0u;       // round A1 (TAA): the motion / reactive targets' writes
    for (int i = 0; i < mNumBlendStates; i++)
        if (mBlendKeys[i] == key)
            return mBlendStates[i];
    D3D11_BLEND_DESC bd;
    memset(&bd, 0, sizeof bd);
    D3D11_RENDER_TARGET_BLEND_DESC& rt = bd.RenderTarget[0];
    rt.RenderTargetWriteMask = (UINT8)writeMask;
    if (mMrt) {         // round A1: @p motion 1: the vectors replaced (RG), the reactive mask cleared (0 x src);
        bd.IndependentBlendEnable = TRUE;                   // 2: the reactive mask raised (MAX)
        for (int k = 1; k < 3; k++) {
            D3D11_RENDER_TARGET_BLEND_DESC& m = bd.RenderTarget[k];
            m.BlendEnable = k == 2;
            m.SrcBlend = m.SrcBlendAlpha = k == 2 && motion == 1 ? D3D11_BLEND_ZERO : D3D11_BLEND_ONE;
            m.DestBlend = m.DestBlendAlpha = k == 2 && motion == 2 ? D3D11_BLEND_ONE : D3D11_BLEND_ZERO;
            m.BlendOp = m.BlendOpAlpha = k == 2 && motion == 2 ? D3D11_BLEND_OP_MAX : D3D11_BLEND_OP_ADD;
        }
        bd.RenderTarget[1].RenderTargetWriteMask = motion == 1 ? D3D11_COLOR_WRITE_ENABLE_RED
                                                                     | D3D11_COLOR_WRITE_ENABLE_GREEN : 0;
        bd.RenderTarget[2].RenderTargetWriteMask = motion ? D3D11_COLOR_WRITE_ENABLE_RED : 0;
    }
    rt.SrcBlend = rt.SrcBlendAlpha = D3D11_BLEND_ONE;
    rt.DestBlend = rt.DestBlendAlpha = D3D11_BLEND_ZERO;
    rt.BlendOp = rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    if (st.mBlend) {
        static const D3D11_BLEND kC[3] = {D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_DEST_ALPHA, D3D11_BLEND_BLEND_FACTOR};
        static const D3D11_BLEND kInvC[3] = {D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_INV_DEST_ALPHA,
                                             D3D11_BLEND_INV_BLEND_FACTOR};
        // coefficient of Cs (k = 0) and Cd (k = 1): one * 1 + sign * C
        int cdPlus = CdPlusC(st);
        int one[2], sign[2];
        D3D11_BLEND f[2];
        for (unsigned int k = 0; k < 2; k++) {
            one[k] = d == k;
            sign[k] = (a == k) - (b == k);
            if (sign[k] == 0)
                f[k] = one[k] ? D3D11_BLEND_ONE : D3D11_BLEND_ZERO;
            else if (sign[k] > 0)
                f[k] = one[k] ? D3D11_BLEND_ONE : kC[c];        // 1 + C: no factor (approximated)
            else
                f[k] = one[k] ? kInvC[c] : kC[c];               // -C: through the blend op below
            if (sign[k] > 0 && one[k] && !cdPlus && !mWarnedBlend[a * 27 + b * 9 + c * 3 + d]) {
                mWarnedBlend[a * 27 + b * 9 + c * 3 + d] = 1;
                HostLog("gfx", "D3D11: blend A%u B%u C%u D%u has a 1 + C factor: drawn with 1", a, b, c, d);
            }
        }
        rt.BlendEnable = TRUE;
        rt.SrcBlend = f[0];
        rt.DestBlend = f[1];
        if (sign[0] < 0 && !one[0])
            rt.BlendOp = D3D11_BLEND_OP_REV_SUBTRACT;           // Cd * fd - Cs * C
        else if (sign[1] < 0 && !one[1])
            rt.BlendOp = D3D11_BLEND_OP_SUBTRACT;               // Cs * fs - Cd * C
        if (cdPlus)
            rt.SrcBlend = D3D11_BLEND_DEST_COLOR, rt.DestBlend = D3D11_BLEND_ONE;   // C' x Cd + Cd
    }
    ID3D11BlendState* state = 0;
    HRESULT hr = mDevice->CreateBlendState(&bd, &state);
    if (FAILED(hr)) {
        fail("CreateBlendState", hr);
        return 0;
    }
    if (mNumBlendStates < kMaxBlendStates) {
        mBlendKeys[mNumBlendStates] = key;
        mBlendStates[mNumBlendStates++] = state;
    } else {
        state->Release();                   // the device keeps identical states alive while bound; not cached
    }
    return state;
}

/**
 * How the shader moves Cs so that the final pass's rounding gives the GS's truncation (Cv = ((A - B) * C >> 7) + D):
 * the Cs term of blendState's equation, its factor in @p kind (1 As, 2 1 - As, 3 FIX, 4 1 - FIX, 5 one; 0 none, or
 * Ad, which the shader cannot read; round G1: 6 / 7, CdPlusC, the shader writes As / FIX as the colour) and +1 /
 * -1 in @p sign when the term is added / subtracted. Cs - sign * 0.499 / (255 * factor) lowers the blended result by
 * 0.499 / 255 (while Cs stays in 0 .. 1): round(x - 0.499) is floor(x) unless x's fraction is above 0.999. The frame
 * keeps 16 bits, so a later blend reads the unrounded value (the GS reads the byte): off by less than one byte,
 * either way.
 */
static void SourceTerm(const sGfxRenderState& st, int* kind, int* sign)
{
    static const int kC[3] = {1, 0, 3};             // As, Ad, FIX
    static const int kInvC[3] = {2, 0, 4};
    unsigned int a = st.mBlendA > 2 ? 2 : st.mBlendA, b = st.mBlendB > 2 ? 2 : st.mBlendB;
    unsigned int c = st.mBlendC > 2 ? 2 : st.mBlendC, d = st.mBlendD > 2 ? 2 : st.mBlendD;
    int one = d == kGfxBlendCs, coef = (a == kGfxBlendCs) - (b == kGfxBlendCs);
    *sign = 1;
    if (CdPlusC(st))
        *kind = st.mBlendC == kGfxBlendAs ? 6 : 7;  // round G1: the colour is C (blendState: C x Cd + Cd)
    else if (!st.mBlend)
        *kind = 0;
    else if (coef == 0 || (coef > 0 && one))
        *kind = one ? 5 : 0;                        // 1 (or 1 + C, drawn with 1)
    else if (coef > 0)
        *kind = kC[c];
    else if (one)
        *kind = kInvC[c];                           // 1 - C
    else
        *kind = kC[c], *sign = -1;                  // - C: REV_SUBTRACT
}

/**
 * One run of the draw list. With the alpha test on and an AFAIL mode that keeps failing pixels, the run is drawn a
 * second time with the test inverted: FB_ONLY without the Z write, ZB_ONLY with only the Z write, RGB_ONLY with only
 * RGB (sw's shadePixel).
 */
/**
 * Draws @p count vertices from @p first of the bound buffer and topology with @p draw's state. @p uvAtPixel 1: the
 * texture coordinates at each device pixel's own point, without the attribute shift to the GS pixel's (drawMesh).
 */
void cGfxD3D11Backend::drawRun(const sGfxDraw& draw, int first, int count, int indexed, int baseVertex,
                               int uvAtPixel)
{
    const sGfxRenderState& st = draw.mState;
    int x0 = st.mScissor[0] < 0 ? 0 : st.mScissor[0];
    int y0 = st.mScissor[1] < 0 ? 0 : st.mScissor[1];
    int x1 = st.mScissor[2] >= (int)(mSpace.mHalfW * 2.0f) ? (int)(mSpace.mHalfW * 2.0f) - 1 : st.mScissor[2];
    int y1 = st.mScissor[3] >= (int)(mSpace.mHalfH * 2.0f) ? (int)(mSpace.mHalfH * 2.0f) - 1 : st.mScissor[3];
    if (count <= 0 || x1 < x0 || y1 < y0)
        return;
    D3D11_RECT scissor;
    spaceRect(x0, y0, x1, y1, &scissor);
    if (mScissorWide && x0 == 0 && x1 == (int)(mSpace.mHalfW * 2.0f) - 1)
        scissor.left = 0, scissor.right = mSpaceTargetW;    // round S11: a spread sprite: the whole picture's width
                                                            // (S12: a warped part; N3L: a mark from the world)
    if (scissor.right <= scissor.left || scissor.bottom <= scissor.top)
        return;
    mContext->RSSetScissorRects(1, &scissor);
    ID3D11ShaderResourceView* tex = mBlank;
    if (st.mTexture >= 0 && st.mTexture < kGfxMaxTextures && mTextures[st.mTexture])
        tex = mTextures[st.mTexture];
    mContext->PSSetShaderResources(0, 1, &tex);
    int levels = st.mTexture >= 0 && st.mTexture < kGfxMaxTextures ? mTexLevels[st.mTexture] : 0;
    int mipped = st.mMipmap && levels > 1 && GfxMipsEnabled();
    int hardware = mipped && (mAniso > 1 || mTexHardwareLod[st.mTexture]);
    ID3D11SamplerState* sampler = mSamplers[(st.mClampU ? 1 : 0) | (st.mClampV ? 2 : 0) | (st.mBilinear ? 4 : 0)
                                            | (hardware && st.mBilinear ? 8 : 0)];
    mContext->PSSetSamplers(0, 1, &sampler);
    float fix = st.mBlendFix >= 0x80 ? 1.0f : st.mBlendFix / 128.0f;
    float factor[4] = {fix, fix, fix, fix};
    int test = st.mAlphaTest && st.mAlphaFunc != kGfxAlphaAlways;
    int passes = test && st.mAlphaFail != kGfxAFailKeep ? 2 : 1;
    int zfunc = st.mZTest ? (st.mZFunc & 3) : kGfxZAlways;
    for (int pass = 0; pass < passes; pass++) {
        unsigned int mask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (st.mWriteMask & kGfxWriteNoRgb)
            mask &= ~(unsigned int)(D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN
                                    | D3D11_COLOR_WRITE_ENABLE_BLUE);
        if (st.mWriteMask & kGfxWriteNoAlpha)
            mask &= ~(unsigned int)D3D11_COLOR_WRITE_ENABLE_ALPHA;
        int zwrite = st.mZWrite != 0;
        if (pass == 1) {
            if (st.mAlphaFail == kGfxAFailFbOnly)
                zwrite = 0;
            else if (st.mAlphaFail == kGfxAFailZbOnly)
                mask = 0;
            else
                mask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE,
                zwrite = 0;
        }
        if (!mask && !zwrite)
            continue;
        if (test && st.mAlphaFunc == kGfxAlphaNever && pass == 0)
            continue;                       // nothing passes NEVER
        D3D11_MAPPED_SUBRESOURCE m;
        if (FAILED(mContext->Map(mDrawConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
            return;
        sDrawConstants* k = (sDrawConstants*)m.pData;
        k->mTfx[0] = (float)st.mTexFunc;
        k->mTfx[1] = st.mTexture >= 0 ? 1.0f : 0.0f;
        k->mTfx[2] = st.mPerspective ? 1.0f : 0.0f;
        k->mTfx[3] = uvAtPixel ? 1.0f : 0.0f;
        k->mTest[0] = test ? 1.0f : 0.0f;
        k->mTest[1] = (float)st.mAlphaFunc;
        k->mTest[2] = (float)st.mAlphaRef;
        k->mTest[3] = (float)pass;
        int term, sign;
        SourceTerm(st, &term, &sign);
        k->mBlend[0] = (float)term;
        k->mBlend[1] = (float)sign;
        k->mBlend[2] = fix;
        k->mBlend[3] = 0.0f;
        k->mLod[0] = levels > 1 ? mTexLodK[st.mTexture] : 0.0f;
        k->mLod[1] = levels > 1 ? (float)(levels - 1) : 0.0f;
        k->mLod[2] = hardware ? 2.0f : (mipped ? 1.0f : 0.0f);
        k->mLod[3] = levels > 1 ? mTexLevelOffset[st.mTexture] : 0.0f;
        mContext->Unmap(mDrawConstants, 0);
        // round A1 (TAA): a pixel the draw owns (Z write, or opaque) gets its vector and no reactive mask; a
        // blended effect (layers 6 to 8: particles, sparkles, spray) tested against Z without writing it raises
        // the mask; other blends (the terrain's passes, strips and decals: they move with what is under them, a
        // screen overlay) leave both
        unsigned int motion = 0;
        if (mMrt && (mask & 7))
            motion = zwrite || !st.mBlend ? 1u
                     : zfunc >= kGfxZGEqual && ((draw.mSortState[2] >> 5) & 31) >= 6 ? 2u : 0u;
        mContext->OMSetBlendState(blendState(st, mask, motion), factor, 0xFFFFFFFFu);
        int sm = (st.mStencil & kGfxStencilTest) ? 2 : ((st.mStencil & kGfxStencilWrite) ? 1 : 0);
        mContext->OMSetDepthStencilState(mDepthStates[zfunc][zwrite][sm], st.mStencilRef);
        if (indexed)
            mContext->DrawIndexed((UINT)count, (UINT)first, baseVertex);
        else
            mContext->Draw((UINT)count, (UINT)first);
    }
}

/** Makes @p *buffer a dynamic vertex buffer of at least @p need vertices of @p stride bytes. @return 0 on failure */
int cGfxD3D11Backend::growBuffer(ID3D11Buffer** buffer, int* capacity, int need, int stride, const char* what)
{
    if (need <= *capacity && *buffer)
        return 1;
    int n = *capacity ? *capacity : 16384;
    while (n < need)
        n *= 2;
    Release(*buffer);
    *capacity = 0;
    D3D11_BUFFER_DESC bd;
    memset(&bd, 0, sizeof bd);
    bd.ByteWidth = (UINT)(n * stride);
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    HRESULT hr = mDevice->CreateBuffer(&bd, 0, buffer);
    if (FAILED(hr))
        return fail(what, hr);
    *capacity = n;
    return 1;
}

/**
 * SSX3_GFX_BOXES: the wireframe of every 3D record (GfxRecordWireframe, shared with the software back end) into
 * mLines, with each draw's range in mLineFirst / mLineCount (0 vertices for triangle draws), then into mLineBuffer.
 */
void cGfxD3D11Backend::buildWireframes(const sGfxDrawList& list)
{
    mNumLines = 0;
    if (list.mNumDraws > mMaxLineDraws) {
        int n = list.mNumDraws * 2;
        int* first = (int*)realloc(mLineFirst, sizeof(int) * n);
        if (first)
            mLineFirst = first;
        int* count = (int*)realloc(mLineCount, sizeof(int) * n);
        if (count)
            mLineCount = count;
        if (!first || !count)
            return;
        mMaxLineDraws = n;
    }
    for (int d = 0; d < list.mNumDraws; d++) {
        const sGfxDraw& draw = list.mDraws[d];
        mLineFirst[d] = mNumLines;
        mLineCount[d] = 0;
        if (draw.mRecord < 0 || !GfxBoxesEnabled())
            continue;
        if (mNumLines + kGfxMaxWireVertices > mMaxLines) {
            int n = mMaxLines ? mMaxLines * 2 : 65536;
            sGfxVertex* v = (sGfxVertex*)realloc(mLines, sizeof(sGfxVertex) * n);
            if (!v)
                return;
            mLines = v;
            mMaxLines = n;
        }
        mLineCount[d] = GfxRecordWireframe(list, list.mRecords[draw.mRecord], mLines + mNumLines);
        mNumLines += mLineCount[d];
    }
    if (!mNumLines
        || !growBuffer(&mLineBuffer, &mLineCapacity, mNumLines, (int)sizeof(sGfxVertex), "the wireframe buffer")) {
        mNumLines = 0;
        return;
    }
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mLineBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        mNumLines = 0;
        return;
    }
    memcpy(m.pData, mLines, (size_t)mNumLines * sizeof(sGfxVertex));
    mContext->Unmap(mLineBuffer, 0);
}

/**
 * The frame's patch grids (records with a grid, GfxTerrainEnabled) one after another into mTerrainVerts, each draw's
 * first vertex in mTerrainFirst (-1: none), then into mTerrainBuffer.
 */
void cGfxD3D11Backend::buildTerrain(const sGfxDrawList& list)
{
    mNumTerrainVerts = 0;
    if (list.mNumDraws > mMaxTerrainDraws) {
        int n = list.mNumDraws * 2;
        int* first = (int*)realloc(mTerrainFirst, sizeof(int) * n);
        if (!first)
            return;
        mTerrainFirst = first;
        mMaxTerrainDraws = n;
    }
    int terrain = GfxTerrainEnabled();
    for (int d = 0; d < list.mNumDraws; d++) {
        const sGfxDraw& draw = list.mDraws[d];
        mTerrainFirst[d] = -1;
        if (draw.mRecord < 0 || !terrain)
            continue;
        const sGfxRecord& rec = list.mRecords[draw.mRecord];
        if (rec.mKind != kGfxRecordPatch || !rec.mGrid)
            continue;
        if (mNumTerrainVerts + kGfxPatchVertices > mMaxTerrainVerts) {
            int n = mMaxTerrainVerts ? mMaxTerrainVerts * 2 : 64 * 1024;
            sGfxTerrainVertex* v = (sGfxTerrainVertex*)realloc(mTerrainVerts, sizeof(sGfxTerrainVertex) * n);
            if (!v)
                break;
            mTerrainVerts = v;
            mMaxTerrainVerts = n;
        }
        mTerrainFirst[d] = mNumTerrainVerts;
        memcpy(mTerrainVerts + mNumTerrainVerts, rec.mGrid->mVertices, sizeof rec.mGrid->mVertices);
        mNumTerrainVerts += kGfxPatchVertices;
    }
    if (!mNumTerrainVerts)
        return;
    if (!growBuffer(&mTerrainBuffer, &mTerrainCapacity, mNumTerrainVerts, (int)sizeof(sGfxTerrainVertex),
                    "the terrain buffer")) {
        mNumTerrainVerts = 0;
        return;
    }
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mTerrainBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        mNumTerrainVerts = 0;
        return;
    }
    memcpy(m.pData, mTerrainVerts, (size_t)mNumTerrainVerts * sizeof(sGfxTerrainVertex));
    mContext->Unmap(mTerrainBuffer, 0);
}

/**
 * The frame's mesh records (GfxModelsEnabled): each context's vertices (position, UV after the record's texgen, its
 * colours) and indices one after another into mModelVerts / mModelIndices, the draw's first vertex and index in
 * mModelFirst[2d] / [2d + 1] (-1: none), then into the dynamic buffers.
 */
void cGfxD3D11Backend::buildModels(const sGfxDrawList& list)
{
    mNumModelVerts = mNumModelIndices = 0;
    if (list.mNumDraws > mMaxModelDraws) {
        int n = list.mNumDraws * 2;
        int* first = (int*)realloc(mModelFirst, sizeof(int) * 2 * n);
        if (!first)
            return;
        mModelFirst = first;
        mMaxModelDraws = n;
    }
    int models = GfxModelsEnabled();
    for (int d = 0; d < list.mNumDraws; d++) {
        const sGfxDraw& draw = list.mDraws[d];
        mModelFirst[2 * d] = mModelFirst[2 * d + 1] = -1;
        if (draw.mRecord < 0 || !models)
            continue;
        const sGfxRecord& rec = list.mRecords[draw.mRecord];
        if (rec.mKind != kGfxRecordMesh || !rec.mMeshVertices || rec.mNumMeshIndices <= 0)
            continue;
        if (mNumModelVerts + rec.mNumMeshVertices > mMaxModelVerts) {
            int n = mMaxModelVerts ? mMaxModelVerts : 64 * 1024;
            while (n < mNumModelVerts + rec.mNumMeshVertices)
                n *= 2;
            sModelVertex* v = (sModelVertex*)realloc(mModelVerts, sizeof(sModelVertex) * n);
            if (!v)
                break;
            mModelVerts = v;
            mMaxModelVerts = n;
        }
        if (mNumModelIndices + rec.mNumMeshIndices > mMaxModelIndices) {
            int n = mMaxModelIndices ? mMaxModelIndices : 128 * 1024;
            while (n < mNumModelIndices + rec.mNumMeshIndices)
                n *= 2;
            unsigned short* ix = (unsigned short*)realloc(mModelIndices, sizeof(unsigned short) * n);
            if (!ix)
                break;
            mModelIndices = ix;
            mMaxModelIndices = n;
        }
        mModelFirst[2 * d] = mNumModelVerts;
        mModelFirst[2 * d + 1] = mNumModelIndices;
        static const float kIdentity[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
        sModelVertex* out = mModelVerts + mNumModelVerts;
        for (int i = 0; i < rec.mNumMeshVertices; i++, out++) {
            sGfxVertex v;
            GfxMeshVertex(rec, kIdentity, i, &v);
            out->mX = v.mX, out->mY = v.mY, out->mZ = v.mZ, out->mU = v.mU, out->mV = v.mV;
            out->mRgba[0] = v.mR, out->mRgba[1] = v.mG, out->mRgba[2] = v.mB, out->mRgba[3] = v.mA;
        }
        memcpy(mModelIndices + mNumModelIndices, rec.mMeshIndices, sizeof(unsigned short) * rec.mNumMeshIndices);
        mNumModelVerts += rec.mNumMeshVertices;
        mNumModelIndices += rec.mNumMeshIndices;
    }
    if (!mNumModelVerts)
        return;
    D3D11_MAPPED_SUBRESOURCE m;
    if (!growBuffer(&mModelBuffer, &mModelCapacity, mNumModelVerts, (int)sizeof(sModelVertex), "the model buffer")
        || FAILED(mContext->Map(mModelBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        mNumModelVerts = 0;
        return;
    }
    memcpy(m.pData, mModelVerts, (size_t)mNumModelVerts * sizeof(sModelVertex));
    mContext->Unmap(mModelBuffer, 0);
    if (mNumModelIndices > mModelIndexCapacity || !mModelIndexBuffer) {
        int n = mModelIndexCapacity ? mModelIndexCapacity : 128 * 1024;
        while (n < mNumModelIndices)
            n *= 2;
        Release(mModelIndexBuffer);
        mModelIndexCapacity = 0;
        D3D11_BUFFER_DESC bd;
        memset(&bd, 0, sizeof bd);
        bd.ByteWidth = (UINT)(n * sizeof(unsigned short));
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        HRESULT hr = mDevice->CreateBuffer(&bd, 0, &mModelIndexBuffer);
        if (FAILED(hr)) {
            fail("the model index buffer", hr);
            mNumModelVerts = 0;
            return;
        }
        mModelIndexCapacity = n;
    }
    if (FAILED(mContext->Map(mModelIndexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        mNumModelVerts = 0;
        return;
    }
    memcpy(m.pData, mModelIndices, (size_t)mNumModelIndices * sizeof(unsigned short));
    mContext->Unmap(mModelIndexBuffer, 0);
}

/**
 * Mesh record @p rec (draw @p d, built by buildModels) through ModelVs / DrawPs: its object matrix times its view in
 * cModel, then the draw's GS state as drawRun gives it (blend, alpha test, Z, texture function, mips).
 */
void cGfxD3D11Backend::drawMesh(const sGfxDrawList& list, const sGfxDraw& draw, const sGfxRecord& rec, int d)
{
    if (rec.mView < 0 || rec.mView >= list.mNumViews)
        return;
    bindKind(kBoundModel);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mModelConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    const float(*v)[4] = list.mViews[rec.mView].mClip;
    float* o = (float*)m.pData;
    if (rec.mAtEye)                             // round J1: the sky, composed at the view's eye
        GfxAtEyeClip(rec.mWorld, v, (float(*)[4])o);
    else
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                o[4 * i + j] = rec.mWorld[i][0] * v[0][j] + rec.mWorld[i][1] * v[1][j] + rec.mWorld[i][2] * v[2][j]
                               + rec.mWorld[i][3] * v[3][j];
    mContext->Unmap(mModelConstants, 0);
    if (mMrt)
        motionConstants(mDrawPrev[d], 1, d);    // round A1: the record in the previous picture (buildMotion)
    // round RF1: a character samples its texture at each device pixel's own point. The attribute shift (S8: the
    // GS's top-left sample point of the GS pixel, (N - 1) / 2 device pixels up and left) reaches outside the
    // triangle at its edges; along a UV seam that is the texels across it (a head's far texture edge through
    // REPEAT, the jacket beside the pants in the shared suit texture): thin lines across faces and clothes at
    // high resolution. SSX3_GFX_UVSHIFT=1 keeps the shift (S8), =meshes drops it for world models too.
    int uvAtPixel = mMeshUvShift == 2 || (mMeshUvShift == 0 && rec.mCharPass);
    drawRun(draw, mModelFirst[2 * d + 1], rec.mNumMeshIndices, 1, mModelFirst[2 * d], uvAtPixel);
    mMeshDraws++;
}

/** Sets the input assembler and shaders up for @p kind (kBound*), unless they already are. */
void cGfxD3D11Backend::bindKind(int kind)
{
    if (kind == mBound)
        return;
    mBound = kind;
    UINT offset = 0;
    if (kind == kBoundTerrain) {
        UINT stride = sizeof(sGfxTerrainVertex);
        mContext->IASetInputLayout(mTerrainLayout);
        mContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        mContext->IASetVertexBuffers(0, 1, &mTerrainBuffer, &stride, &offset);
        mContext->IASetIndexBuffer(mPatchIndices, DXGI_FORMAT_R16_UINT, 0);
        mContext->VSSetShader(mMrt ? mTerrainTaaVs : mTerrainVs, 0, 0);
        mContext->VSSetConstantBuffers(2, 1, &mTerrainConstants);
        mContext->PSSetShader(mMrt ? mTerrainTaaPs : mTerrainPs, 0, 0);
        mContext->PSSetConstantBuffers(4, 1, &mTerrainLod);
        return;
    }
    if (kind == kBoundModel) {
        UINT stride = sizeof(sModelVertex);
        mContext->IASetInputLayout(mMrt ? mModelTaaLayout : mModelLayout);
        mContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        mContext->IASetVertexBuffers(0, 1, &mModelBuffer, &stride, &offset);
        if (mMrt) {                             // round A1: stream 1, the vertices in the previous picture
            UINT prevStride = 12;
            mContext->IASetVertexBuffers(1, 1, &mModelPrevBuffer, &prevStride, &offset);
        }
        mContext->IASetIndexBuffer(mModelIndexBuffer, DXGI_FORMAT_R16_UINT, 0);
        mContext->VSSetShader(mMrt ? mModelTaaVs : mModelVs, 0, 0);
        mContext->VSSetConstantBuffers(3, 1, &mModelConstants);
        mContext->PSSetShader(mMrt ? mDrawTaaPs : mDrawPs, 0, 0);
        return;
    }
    UINT stride = sizeof(sGfxVertex);
    mContext->IASetInputLayout(mLayout);
    mContext->IASetPrimitiveTopology(kind == kBoundLines ? D3D11_PRIMITIVE_TOPOLOGY_LINELIST
                                                         : D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    mContext->IASetVertexBuffers(0, 1, kind == kBoundLines ? &mLineBuffer : &mVertexBuffer, &stride, &offset);
    mContext->VSSetShader(mMrt ? mDrawTaaVs : mDrawVs, 0, 0);
    mContext->PSSetShader(mMrt ? mDrawTaaPs : mDrawPs, 0, 0);
}

/**
 * Patch record @p rec's grid (at @p first in mTerrainBuffer) through TerrainVs / TerrainPs: the record's view, the base
 * image (CLAMP from flags 0x180000) and the light page (clamped), both bilinear; opaque, GEQUAL, Z writes as
 * rec.mZWrite, the draw's scissor, both windings (as the software back end's drawPatch).
 */
void cGfxD3D11Backend::drawPatch(const sGfxDrawList& list, const sGfxDraw& draw, const sGfxRecord& rec, int first)
{
    const sGfxRenderState& st = draw.mState;
    int x0 = st.mScissor[0] < 0 ? 0 : st.mScissor[0];
    int y0 = st.mScissor[1] < 0 ? 0 : st.mScissor[1];
    int x1 = st.mScissor[2] >= kGfxScreenWidth ? kGfxScreenWidth - 1 : st.mScissor[2];
    int y1 = st.mScissor[3] >= kGfxScreenHeight ? kGfxScreenHeight - 1 : st.mScissor[3];
    if (x1 < x0 || y1 < y0 || rec.mView < 0 || rec.mView >= list.mNumViews)
        return;
    D3D11_RECT scissor;
    spaceRect(x0, y0, x1, y1, &scissor);
    if (scissor.right <= scissor.left || scissor.bottom <= scissor.top)
        return;
    bindKind(kBoundTerrain);
    if (rec.mView != mTerrainView) {
        D3D11_MAPPED_SUBRESOURCE m;
        if (FAILED(mContext->Map(mTerrainConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
            return;
        memcpy(m.pData, list.mViews[rec.mView].mClip, 64);
        mContext->Unmap(mTerrainConstants, 0);
        mTerrainView = rec.mView;
    }
    mContext->RSSetScissorRects(1, &scissor);
    int base = rec.mTextures[0], light = rec.mTextures[1];
    ID3D11ShaderResourceView* tex[2] = {mBlank, mNeutralLight};
    if (base >= 0 && base < kGfxMaxTextures && mTextures[base])
        tex[0] = mTextures[base];
    if (light >= 0 && light < kGfxMaxTextures && mTextures[light])
        tex[1] = mTextures[light];
    mContext->PSSetShaderResources(0, 2, tex);
    int lodTexture = base >= 0 && base < kGfxMaxTextures && mTextures[base] ? base : -1;
    if (lodTexture != mTerrainLodTexture) {
        D3D11_MAPPED_SUBRESOURCE m;
        if (SUCCEEDED(mContext->Map(mTerrainLod, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            float* k = (float*)m.pData;
            int levels = lodTexture >= 0 && GfxMipsEnabled() ? mTexLevels[lodTexture] : 1;
            k[0] = levels > 1 ? mTexLodK[lodTexture] : 0.0f;
            k[1] = levels > 1 ? (float)(levels - 1) : 0.0f;
            k[2] = levels > 1 && (mAniso > 1 || mTexHardwareLod[lodTexture]) ? 2.0f : 1.0f;
            k[3] = levels > 1 ? mTexLevelOffset[lodTexture] : 0.0f;
            mContext->Unmap(mTerrainLod, 0);
            mTerrainLodTexture = lodTexture;
        }
    }
    ID3D11SamplerState* samplers[2] = {
        mSamplers[((rec.mFlags & 0x80000) ? 1 : 0) | ((rec.mFlags & 0x100000) ? 2 : 0) | 4 | (mAniso > 1 ? 8 : 0)],
        mSamplers[1 | 2 | 4]};
    mContext->PSSetSamplers(0, 2, samplers);
    sGfxRenderState opaque;
    memset(&opaque, 0, sizeof opaque);
    float factor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    if (mMrt)                                   // round A1: the view as it was in the previous picture
        motionConstants(rec.mView < kMotionViews ? mPrevOf[rec.mView] : list.mViews[rec.mView].mClip, 1,
                        -10 - rec.mView);
    mContext->OMSetBlendState(blendState(opaque, D3D11_COLOR_WRITE_ENABLE_ALL, mMrt ? 1u : 0u), factor,
                              0xFFFFFFFFu);
    mContext->OMSetDepthStencilState(mDepthStates[kGfxZGEqual][rec.mZWrite != 0][0], 0);
    mContext->DrawIndexed(kGfxPatchIndices, 0, first);
    mPatchDraws++;
}

// ---- the full-screen passes (round S7; gfxdraw.h sGfxPass, swpasses.cpp for the same steps on the CPU) ----------

/** The pass shaders, their constant buffer, the colourless blend state of the depth reads. @return 1, or 0 */
int cGfxD3D11Backend::createPassResources()
{
    static const char* const kNames[kPassShaders] = {"FogPs", "TintPs", "GlowDownPs", "GlowBlurPs", "GlowAddPs",
                                                     "ZSamplePs"};
    for (int k = 0; k < kPassShaders; k++) {
        ID3DBlob* code = 0;
        if (!compileShader(kNames[k], "ps_4_0", &code))
            return 0;
        HRESULT hr = mDevice->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), 0, &mPassPs[k]);
        Release(code);
        if (FAILED(hr))
            return fail("a pass shader", hr);
        if (mDevice->GetFeatureLevel() < D3D_FEATURE_LEVEL_11_0 || (k != 0 && k != 1 && k != 4))
            continue;                               // per-sample variants of the passes that read the frame's pixels
        if (!compileShader(kNames[k], "ps_5_0", &code, 1))
            return 0;
        hr = mDevice->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), 0, &mPassPsMs[k]);
        Release(code);
        if (FAILED(hr))
            return fail("a pass shader (MSAA)", hr);
    }
    D3D11_BUFFER_DESC bd;
    memset(&bd, 0, sizeof bd);
    bd.ByteWidth = 16 * 4;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(mDevice->CreateBuffer(&bd, 0, &mSpaceConstants)))
        return fail("the space constants", E_FAIL);
    bd.ByteWidth = 16 * (4 + 64);
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    HRESULT hr = mDevice->CreateBuffer(&bd, 0, &mPassConstants);
    if (FAILED(hr))
        return fail("the pass constants", hr);
    D3D11_BLEND_DESC blend;
    memset(&blend, 0, sizeof blend);
    blend.RenderTarget[0].SrcBlend = blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blend.RenderTarget[0].DestBlend = blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blend.RenderTarget[0].BlendOp = blend.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].RenderTargetWriteMask = 0;
    hr = mDevice->CreateBlendState(&blend, &mNoColour);
    if (FAILED(hr))
        return fail("the depth reads' blend state", hr);
    return 1;
}

/** cPass: A, B, C (4 floats each, or 0) and the fog table (256 alphas, or 0). */
void cGfxD3D11Backend::passConstants(const float* a, const float* b, const float* c, const unsigned char* fogTable)
{
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mPassConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    float* f = (float*)m.pData;
    memset(f, 0, 16 * 4);
    if (a)
        memcpy(f, a, 16);
    if (b)
        memcpy(f + 4, b, 16);
    if (c)
        memcpy(f + 8, c, 16);
    f[12] = 1.0f / (float)mFrameW, f[13] = 1.0f / (float)mFrameH;     // D: the frame's texel size (round S8)
    for (int i = 0; fogTable && i < 256; i++)
        f[16 + i] = (float)fogTable[i];
    mContext->Unmap(mPassConstants, 0);
}

/**
 * A full-screen triangle through pass shader @p shader into @p target (@p width x @p height, no depth buffer, no
 * blending), cut to @p rect (x, y, w, h; 0: all of it). The shader resources are the caller's.
 */
void cGfxD3D11Backend::passDraw(int shader, ID3D11RenderTargetView* target, int width, int height, const int* rect)
{
    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)width, (float)height, 0.0f, 1.0f};
    D3D11_RECT r = {0, 0, width, height};
    if (rect) {
        r.left = rect[0] < 0 ? 0 : rect[0];
        r.top = rect[1] < 0 ? 0 : rect[1];
        r.right = rect[0] + rect[2] > width ? width : rect[0] + rect[2];
        r.bottom = rect[1] + rect[3] > height ? height : rect[1] + rect[3];
        if (r.right <= r.left || r.bottom <= r.top)
            return;
    }
    mContext->OMSetRenderTargets(1, &target, 0);
    mContext->OMSetBlendState(0, 0, 0xFFFFFFFFu);
    mContext->OMSetDepthStencilState(0, 0);
    mContext->RSSetViewports(1, &vp);
    mContext->RSSetScissorRects(1, &r);
    mContext->IASetInputLayout(0);
    mContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    mContext->VSSetShader(mPresentVs, 0, 0);
    mContext->PSSetShader(mSamples > 1 && target == mFrameView && mPassPsMs[shader] ? mPassPsMs[shader]
                                                                                   : mPassPs[shader], 0, 0);
    mContext->PSSetConstantBuffers(5, 1, &mPassConstants);
    mContext->Draw(3, 0);
}

/**
 * The frame into mFrameCopy for the passes that read it: t0, or with MSAA t4 (per sample; the depth then at t5).
 * @p sampled: a pass that filters the frame (the glow's downsample) gets it resolved at t0 instead.
 */
void cGfxD3D11Backend::copyFrame(int sampled)
{
    ID3D11ShaderResourceView* none[6] = {0, 0, 0, 0, 0, 0};
    mContext->PSSetShaderResources(0, 6, none);
    mContext->OMSetRenderTargets(0, 0, 0);
    if (mSamples > 1 && sampled) {
        ID3D11ShaderResourceView* frame = resolvedFrame();
        mContext->PSSetShaderResources(0, 1, &frame);
    } else {
        mContext->CopyResource(mFrameCopy, mFrame);
        mContext->PSSetShaderResources(mSamples > 1 ? 4 : 0, 1, &mFrameCopyTexture);
        if (mSamples > 1)
            mContext->PSSetShaderResources(5, 1, &mDepthTexture);
    }
    ID3D11SamplerState* sampler = mSamplers[7];         // clamp, bilinear
    mContext->PSSetSamplers(0, 1, &sampler);
}

/** The glow's two buffers at @p size texels square (made again when the size changes). @return 1, or 0 */
int cGfxD3D11Backend::glowTargets(int size)
{
    if (size == mGlowSize && mGlow[0])
        return 1;
    for (int k = 0; k < 2; k++) {
        Release(mGlowTexture[k]);
        Release(mGlowView[k]);
        Release(mGlow[k]);
    }
    mGlowSize = 0;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = td.Height = (UINT)size;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    for (int k = 0; k < 2; k++) {
        HRESULT hr = mDevice->CreateTexture2D(&td, 0, &mGlow[k]);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateRenderTargetView(mGlow[k], 0, &mGlowView[k]);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateShaderResourceView(mGlow[k], 0, &mGlowTexture[k]);
        if (FAILED(hr))
            return fail("the glow buffers", hr);
    }
    mGlowSize = size;
    return 1;
}

/**
 * Light glow (queueLightGlowPass; swpasses.cpp glowPass): downsample + grey subtract into buffer 0, then per level
 * an add onto the frame (its strength permitting) and a four-tap blur into the other buffer at half size.
 */
void cGfxD3D11Backend::glowPass(const sGfxPass& pass)
{
    int n = pass.mGlowSize;
    if (n < 2 || pass.mRect[2] <= 0 || pass.mRect[3] <= 0 || !glowTargets(n))
        return;
    D3D11_RECT dr;
    spaceRect(pass.mRect[0], pass.mRect[1], pass.mRect[0] + pass.mRect[2] - 1, pass.mRect[1] + pass.mRect[3] - 1, &dr);
    if (dr.right <= dr.left || dr.bottom <= dr.top)
        return;
    int device[4] = {(int)dr.left, (int)dr.top, (int)(dr.right - dr.left), (int)(dr.bottom - dr.top)};
    float rect[4] = {(float)device[0], (float)device[1], (float)device[2], (float)device[3]};
    float b[4] = {(float)n, (float)n, 0.0f, 0.0f};
    float c[4] = {(float)pass.mGlowSrcScale, (float)pass.mGlowMinGrey, (float)pass.mGlowMod, 0.0f};
    copyFrame(1);
    passConstants(rect, b, c, 0);
    passDraw(2, mGlowView[0], n, n, 0);
    ID3D11ShaderResourceView* none = 0;
    int cur = 0, size = n;
    for (int level = 0; level < 4; level++) {
        if (pass.mGlowAlpha[level]) {
            copyFrame();
            mContext->PSSetShaderResources(3, 1, &mGlowTexture[cur]);
            float bb[4] = {(float)n, (float)size, 0.0f, 0.0f};
            float cc[4] = {(float)pass.mGlowAlpha[level], (float)pass.mGlowDstScale, 0.0f, 0.0f};
            passConstants(rect, bb, cc, 0);
            passDraw(4, mFrameView, mFrameW, mFrameH, device);
            mContext->OMSetRenderTargets(0, 0, 0);
            mContext->PSSetShaderResources(3, 1, &none);
        }
        if (level == 3 || size < 2)
            break;
        float bb[4] = {(float)n, (float)size, 0.0f, 0.0f};
        float cc[4] = {(float)pass.mGlowCopy, pass.mGlowJitter, 0.0f, 0.0f};
        passConstants(rect, bb, cc, 0);
        mContext->OMSetRenderTargets(0, 0, 0);
        mContext->PSSetShaderResources(3, 1, &mGlowTexture[cur]);
        int half[4] = {0, 0, size / 2, size / 2};
        passDraw(3, mGlowView[cur ^ 1], n, n, half);
        mContext->OMSetRenderTargets(0, 0, 0);
        mContext->PSSetShaderResources(3, 1, &none);
        cur ^= 1;
        size /= 2;
    }
}

/**
 * Runs one full-screen pass on the frame (the caller restores the draw pipeline after), over the device pixels of
 * the pass's GS rectangle in the 3D layers' space.
 */
void cGfxD3D11Backend::runPass(const sGfxDrawList& list, const sGfxPass& pass)
{
    ID3D11ShaderResourceView* none[6] = {0, 0, 0, 0, 0, 0};
    float sceneLod = mSpaceLod;
    setSpace(mScene, mFrameW, mFrameH, sceneLod);
    D3D11_RECT dr;
    spaceRect(pass.mRect[0], pass.mRect[1], pass.mRect[0] + pass.mRect[2] - 1, pass.mRect[1] + pass.mRect[3] - 1, &dr);
    int device[4] = {(int)dr.left, (int)dr.top, (int)(dr.right - dr.left), (int)(dr.bottom - dr.top)};
    if (pass.mKind == kGfxPassDepthFog) {
        float a[4] = {(float)pass.mFogColour[0], (float)pass.mFogColour[1], (float)pass.mFogColour[2], 0.0f};
        copyFrame();
        if (mSamples <= 1)
            mContext->PSSetShaderResources(2, 1, &mDepthTexture);
        passConstants(a, 0, 0, pass.mFogAlpha);
        passDraw(0, mFrameView, mFrameW, mFrameH, device);
    } else if (pass.mKind == kGfxPassScreenTint) {
        float a[4] = {(float)pass.mTintColour[0], (float)pass.mTintColour[1], (float)pass.mTintColour[2], 0.0f};
        float b[4] = {(float)pass.mTintFill[0], (float)pass.mTintFill[1], (float)pass.mTintFill[2], 0.0f};
        D3D11_RECT sr;                              // the PS2 tints whole 32-pixel strips
        spaceRect(pass.mRect[0], pass.mRect[1], pass.mRect[0] + pass.mRect[2] / 32 * 32 - 1,
                  pass.mRect[1] + pass.mRect[3] - 1, &sr);
        int strips[4] = {(int)sr.left, (int)sr.top, (int)(sr.right - sr.left), (int)(sr.bottom - sr.top)};
        copyFrame();
        passConstants(a, b, 0, 0);
        passDraw(1, mFrameView, mFrameW, mFrameH, strips);
    } else if (pass.mKind == kGfxPassLightGlow) {
        glowPass(pass);
    } else if (pass.mKind == kGfxPassZSamples) {
        zSamples(list);
    }
    mContext->OMSetRenderTargets(0, 0, 0);
    mContext->PSSetShaderResources(0, 6, none);
}

/**
 * The lens flares' depth reads: per request an occlusion query over its rectangle at the halo's depth (GEQUAL on
 * the GS-sense depth, no colour or depth writes); answered by pollZSamples a frame or more later.
 */
void cGfxD3D11Backend::zSamples(const sGfxDrawList& list)
{
    pollZSamples(0);
    int next = (mZFrame + 1) % kZFrames;
    if (mZFrames[next].mCount)
        pollZSamples(1);                                // the ring caught up: wait for its oldest frame
    mZFrame = next;
    sZFrame& fr = mZFrames[mZFrame];
    fr.mCount = 0;
    mContext->OMSetRenderTargets(1, &mFrameView, mDepthView);
    mContext->OMSetBlendState(mNoColour, 0, 0xFFFFFFFFu);
    mContext->OMSetDepthStencilState(mDepthStates[kGfxZGEqual][0][0], 0);
    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)mFrameW, (float)mFrameH, 0.0f, 1.0f};
    mContext->RSSetViewports(1, &vp);
    mContext->IASetInputLayout(0);
    mContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    mContext->VSSetShader(mPresentVs, 0, 0);
    mContext->PSSetShader(mPassPs[5], 0, 0);
    mContext->PSSetConstantBuffers(5, 1, &mPassConstants);
    for (int s = 0; s < list.mNumZSamples && fr.mCount < kZPerFrame; s++) {
        const sGfxZSample& q = list.mZSamples[s];
        int lx0 = q.mRect[0] < 0 ? 0 : q.mRect[0], ly0 = q.mRect[1] < 0 ? 0 : q.mRect[1];
        int lx1 = q.mRect[0] + q.mRect[2], ly1 = q.mRect[1] + q.mRect[3];
        lx1 = lx1 > kGfxScreenWidth ? kGfxScreenWidth : lx1;
        ly1 = ly1 > kGfxScreenHeight ? kGfxScreenHeight : ly1;
        if (lx1 <= lx0 || ly1 <= ly0)
            continue;
        D3D11_RECT r;                               // the GS pixels' device pixels (round S8)
        spaceRect(lx0, ly0, lx1 - 1, ly1 - 1, &r);
        if (r.right <= r.left || r.bottom <= r.top)
            continue;
        int k = fr.mCount;
        if (!fr.mQueries[k]) {
            D3D11_QUERY_DESC qd = {D3D11_QUERY_OCCLUSION, 0};
            if (FAILED(mDevice->CreateQuery(&qd, &fr.mQueries[k])))
                break;
        }
        float a[4] = {(float)((double)q.mZ / 16777215.0), 0.0f, 0.0f, 0.0f};
        passConstants(a, 0, 0, 0);
        mContext->RSSetScissorRects(1, &r);
        mContext->Begin(fr.mQueries[k]);
        mContext->Draw(3, 0);
        mContext->End(fr.mQueries[k]);
        fr.mKeys[k] = q.mKey;
        fr.mTotals[k] = (int)((r.right - r.left) * (r.bottom - r.top)) * mSamples;
        fr.mLogical[k] = (lx1 - lx0) * (ly1 - ly0);
        fr.mCount++;
    }
}

/** Collects the answered depth reads of every frame but the newest (@p wait: block on the oldest frame's). */
void cGfxD3D11Backend::pollZSamples(int wait)
{
    for (int age = kZFrames - 1; age >= 1; age--) {
        sZFrame& fr = mZFrames[(mZFrame + kZFrames - age) % kZFrames];
        int k = 0;
        while (k < fr.mCount) {
            UINT64 visible = 0;
            HRESULT hr;
            do {
                hr = mContext->GetData(fr.mQueries[k], &visible, sizeof visible,
                                       wait ? 0 : D3D11_ASYNC_GETDATA_DONOTFLUSH);
            } while (hr == S_FALSE && wait && age == kZFrames - 1);
            if (hr != S_OK)
                break;
            // in GS pixels, as the game counts them: the samples passed scaled by the rectangle's two areas
            int logical = fr.mTotals[k] > 0 ? (int)((visible * (UINT64)fr.mLogical[k] + fr.mTotals[k] / 2)
                                                    / (UINT64)fr.mTotals[k]) : 0;
            storeZResult(fr.mKeys[k], logical, fr.mLogical[k]);
            k++;
        }
        if (k == fr.mCount) {
            fr.mCount = 0;
        } else if (k > 0) {                             // keep the unanswered ones, in order
            for (int i = k; i < fr.mCount; i++) {
                ID3D11Query* t = fr.mQueries[i - k];
                fr.mQueries[i - k] = fr.mQueries[i];
                fr.mQueries[i] = t;
                fr.mKeys[i - k] = fr.mKeys[i];
                fr.mTotals[i - k] = fr.mTotals[i];
                fr.mLogical[i - k] = fr.mLogical[i];
            }
            fr.mCount -= k;
        }
    }
}

/**
 * Round R1: the depth answers' table: written by the picture that read them (the render thread with render_thread =
 * 1) and read by the game's render on main (ZSampleResult), which so never waits for a picture's back-end lock.
 */
static pthread_mutex_t gZLock = PTHREAD_MUTEX_INITIALIZER;

/** Keeps the newest answer per key (a ring of kZResults when keys are new). */
void cGfxD3D11Backend::storeZResult(const void* key, int visible, int total)
{
    pthread_mutex_lock(&gZLock);
    int slot = -1;
    for (int k = 0; k < kZResults && slot < 0; k++)
        if (mZResults[k].mKey == key)
            slot = k;
    if (slot < 0) {
        slot = mZNext;
        mZNext = (mZNext + 1) % kZResults;
    }
    mZResults[slot].mKey = key;
    mZResults[slot].mVisible = visible;
    mZResults[slot].mTotal = total;
    pthread_mutex_unlock(&gZLock);
}

int cGfxD3D11Backend::ZSampleResult(const void* key, int* visible, int* total)
{
    int found = 0;
    pthread_mutex_lock(&gZLock);            // round R1 (storeZResult)
    for (int k = 0; k < kZResults && !found; k++) {
        if (mZResults[k].mKey == key) {
            *visible = mZResults[k].mVisible;
            *total = mZResults[k].mTotal;
            found = 1;
        }
    }
    pthread_mutex_unlock(&gZLock);
    return found;
}

/**
 * Round A1: 1 when @p draw is the first that must come after the resolve: a light glow or screen tint pass (screen
 * space, on the resolved picture), or a 2D draw (a layer from 9 up, or placed as 2D). The rider shadows' target draws
 * and the lens flares' depth reads stay before it.
 */
static int SplitPoint(const sGfxDrawList& list, const sGfxDraw& draw)
{
    if (draw.mPass >= 0)
        return list.mPasses[draw.mPass].mKind == kGfxPassLightGlow
               || list.mPasses[draw.mPass].mKind == kGfxPassScreenTint;
    if (draw.mTarget >= 0)
        return 0;
    return draw.mOverlay != kGfxOverlayNone || ((draw.mSortState[2] >> 5) & 31) >= 9;
}

void cGfxD3D11Backend::Draw(const sGfxDrawList& list)
{
    if (list.mNumDraws <= 0)
        return;
    double start = mStats ? NowMs() : 0.0;
    if (list.mNumVertices > 0) {
        if (!growBuffer(&mVertexBuffer, &mVertexCapacity, list.mNumVertices, (int)sizeof(sGfxVertex),
                        "the vertex buffer"))
            return;
        D3D11_MAPPED_SUBRESOURCE m;
        if (FAILED(mContext->Map(mVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
            return;
        memcpy(m.pData, list.mVertices, (size_t)list.mNumVertices * sizeof(sGfxVertex));
        mContext->Unmap(mVertexBuffer, 0);
    }
    buildWireframes(list);
    buildTerrain(list);
    buildModels(list);
    if (mMrt) {
        buildMotion(list);                              // round A1: the previous picture's records and views
        mMotionKey = -100;
        mContext->VSSetConstantBuffers(7, 1, &mMotionConstants);
        mContext->PSSetConstantBuffers(7, 1, &mMotionConstants);
    }

    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)mFrameW, (float)mFrameH, 0.0f, 1.0f};
    const sSpace& lodSpace = mAa == kAaTaa ? mSceneOut : mScene;    // round A1: TAA: the output's detail
    float sceneLod = mAniso > 1 ? 0.0f : log2f(lodSpace.mNx < lodSpace.mNy ? lodSpace.mNx : lodSpace.mNy);
    memset(&mSpace, 0, sizeof mSpace);                  // cSpace is bound again below
    mSpaceTargetW = 0;
    mContext->PSSetConstantBuffers(0, 1, &mDrawConstants);
    mContext->RSSetState(mRaster);
    mContext->RSSetViewports(1, &vp);
    bindFrame();
    mBound = kBoundNone;
    mTerrainView = -1;
    mTerrainLodTexture = -2;
    for (int d = 0; d < list.mNumDraws; d++) {
        const sGfxDraw& draw = list.mDraws[d];
        if (mAa != kAaClassic && !mSplit && SplitPoint(list, draw)) {
            resolvePost(list);                  // round A1: the 3D is done; the rest at the output's size
            vp.Width = (float)mFrameW, vp.Height = (float)mFrameH;
            memset(&mSpace, 0, sizeof mSpace);
            mSpaceTargetW = 0;
            mContext->PSSetConstantBuffers(0, 1, &mDrawConstants);
            mContext->RSSetState(mRaster);
            mContext->RSSetViewports(1, &vp);
            bindFrame();
            mBound = kBoundNone;
        }
        if (draw.mPass >= 0) {
            runPass(list, list.mPasses[draw.mPass]);
            mContext->PSSetConstantBuffers(0, 1, &mDrawConstants);
            mContext->RSSetViewports(1, &vp);
            bindFrame();
            mBound = kBoundNone;
            continue;
        }
        if (draw.mRecord >= 0) {
            setSpace(mScene, mFrameW, mFrameH, sceneLod);
            if (mNumTerrainVerts && mTerrainFirst[d] >= 0)
                drawPatch(list, draw, list.mRecords[draw.mRecord], mTerrainFirst[d]);
            if (mNumModelVerts && mModelFirst[2 * d] >= 0)
                drawMesh(list, draw, list.mRecords[draw.mRecord], d);
            if (mNumLines && mLineCount[d] > 0) {
                bindKind(kBoundLines);
                if (mMrt)
                    motionConstants(0, 0, -1);
                drawRun(draw, mLineFirst[d], mLineCount[d]);
            }
            continue;
        }
        int count = draw.mNumVertices - draw.mNumVertices % 3;
        if (draw.mTarget >= 0) {                // a render target's draw (the rider shadows): its own viewport
            const sTarget* t = 0;
            for (int k = 0; k < mNumTargets && !t; k++)
                t = mTargets[k].mId == draw.mTarget ? &mTargets[k] : 0;
            if (!t || count <= 0)
                continue;
            ID3D11ShaderResourceView* none = 0;
            mContext->PSSetShaderResources(0, 1, &none);
            int tw = t->mWidth * t->mScale, th = t->mHeight * t->mScale;
            D3D11_VIEWPORT tvp = {0.0f, 0.0f, (float)tw, (float)th, 0.0f, 1.0f};
            sSpace ts = {t->mWidth * 0.5f, t->mHeight * 0.5f, (float)t->mScale, (float)t->mScale, 0.0f, 0.0f};
            setSpace(ts, tw, th, 0.0f);
            mContext->OMSetRenderTargets(1, &t->mView, 0);
            mContext->RSSetViewports(1, &tvp);
            bindKind(kBoundTriangles);
            if (mMrt)
                motionConstants(0, 0, -1);
            drawRun(draw, draw.mFirstVertex, count);
            bindFrame();
            mContext->RSSetViewports(1, &vp);
            continue;
        }
        if (count <= 0 || !GfxImmediateEnabled())
            continue;
        bindKind(kBoundTriangles);
        if (draw.mOverlay == kGfxOverlayNone)   // round AR1: a projected draw in a 2D layer (an FE rider's flares)
            setSpace(mScene, mFrameW, mFrameH,  // keeps the 2D layers' texture LOD (no scene shift), as before
                     draw.mProjected && ((draw.mSortState[2] >> 5) & 31) >= 9 ? 0.0f : sceneLod);
        else if (draw.mOverlay == kGfxOverlayExtendLeft || draw.mOverlay == kGfxOverlayExtendRight) {
            const sSpace& bar = mExtend[draw.mOverlay == kGfxOverlayExtendRight];
            if (bar.mNx <= 0.0f)
                continue;
            setSpace(bar, mFrameW, mFrameH, 0.0f);
        } else if (draw.mOverlay == kGfxOverlayWorld) { // round N3L: a mark placed from the 3D world (nametags): the
            setSpace(mOverlay, mFrameW, mFrameH, 0.0f); // 4:3 layout centred, as the world's points are, in every ui
            mScissorWide = 1;                           // mode (stretched too), clipped at the picture's edges
        } else if (draw.mOverlay == kGfxOverlayFull || draw.mOverlay == kGfxOverlayStretch || mUi == kUiStretch
                 || (draw.mOverlay == kGfxOverlayImage && mUiImagesStretch))
            setSpace(mActiveSpace, mFrameW, mFrameH, 0.0f);
        else if (draw.mOverlay == kGfxOverlayWarp) {    // round S12: a part anchored or stretched between edges
            setSpace(warpSpace(draw), mFrameW, mFrameH, 0.0f);
            mScissorWide = 1;
        } else if (draw.mOverlay == kGfxOverlayCover)   // round S11: stretch spots (stretchspots.cpp)
            setSpace(mCover, mFrameW, mFrameH, 0.0f);
        else if (draw.mOverlay == kGfxOverlaySpread) {  // the 4:3 layout moved so the draw's centre is spread
            sSpace spread = mOverlay;
            spread.mX = mActiveSpace.mX + draw.mOverlayMix * (mActiveSpace.mNx - mOverlay.mNx) * kGfxScreenWidth;
            setSpace(spread, mFrameW, mFrameH, 0.0f);
            mScissorWide = 1;
        }
        else if (mUi == kUiNative && draw.mOverlayMix > 0.0f && draw.mOverlayTo != draw.mOverlay) {
            sSpace mix = overlaySpace(draw.mOverlay);   // round Q1: a HUD flyout between its start's and end's edges
            mix.mX += (overlaySpace(draw.mOverlayTo).mX - mix.mX) * draw.mOverlayMix;
            setSpace(mix, mFrameW, mFrameH, 0.0f);
        } else if (mUi == kUiNative && draw.mOverlay == kGfxOverlayLeft)
            setSpace(mOverlayLeft, mFrameW, mFrameH, 0.0f);
        else if (mUi == kUiNative && draw.mOverlay == kGfxOverlayRight)
            setSpace(mOverlayRight, mFrameW, mFrameH, 0.0f);
        else
            setSpace(mOverlay, mFrameW, mFrameH, 0.0f);
        if (draw.mState.mStencil & kGfxStencilClear)
            mContext->ClearDepthStencilView(mDepthView, D3D11_CLEAR_STENCIL, 0.0f, 0);
        if (mMrt)
            motionConstants(0, 0, -1);          // round A1: immediate draws: the depth's vectors
        drawRun(draw, draw.mFirstVertex, count);
        mScissorWide = 0;
    }
    if (mStats) {
        double ms = NowMs() - start;
        mDrawMs += ms;
        if (ms > mDrawMax)
            mDrawMax = ms;
    }
}

void cGfxD3D11Backend::drawUiText(const sGfxDraw* draws, int count, const sGfxVertex* vertices, int numVertices,
                                  const int* rect)
{
    int lo = numVertices, hi = 0;               // the run's vertices
    for (int i = 0; i < count; i++) {
        lo = draws[i].mFirstVertex < lo ? draws[i].mFirstVertex : lo;
        hi = draws[i].mFirstVertex + draws[i].mNumVertices > hi ? draws[i].mFirstVertex + draws[i].mNumVertices : hi;
    }
    if (!rect || count <= 0 || lo < 0 || hi > numVertices || hi <= lo || !mBackBufferView
        || !growBuffer(&mUiTextBuffer, &mUiTextCapacity, hi - lo, (int)sizeof(sGfxVertex), "pc/ui's text"))
        return;
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mUiTextBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    memcpy(m.pData, vertices + lo, (size_t)(hi - lo) * sizeof(sGfxVertex));
    mContext->Unmap(mUiTextBuffer, 0);
    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)mBackWidth, (float)mBackHeight, 0.0f, 1.0f};
    UINT stride = sizeof(sGfxVertex), offset = 0;
    mContext->OMSetRenderTargets(1, &mBackBufferView, 0);
    mContext->RSSetState(mRaster);
    mContext->RSSetViewports(1, &vp);
    mContext->IASetInputLayout(mLayout);
    mContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    mContext->IASetVertexBuffers(0, 1, &mUiTextBuffer, &stride, &offset);
    mContext->VSSetShader(mDrawVs, 0, 0);
    mContext->PSSetShader(mDrawPs, 0, 0);
    mContext->VSSetConstantBuffers(0, 1, &mDrawConstants);
    mContext->PSSetConstantBuffers(0, 1, &mDrawConstants);
    mBound = kBoundNone;                        // the next bindKind binds the frame's buffers again
    // the front end's 2D space (layout(): mOverlay's scale, 640 x 448 units over the picture's 4:3 width and its
    // height), moved so x 0 is the picture's left edge; the draws keep their full-width scissor
    float w43 = rect[3] * (4.0f / 3.0f);
    sSpace text = {kGfxScreenWidth * 0.5f, kGfxScreenHeight * 0.5f, w43 / (float)kGfxScreenWidth,
                   rect[3] / (float)kGfxScreenHeight, (float)rect[0], (float)rect[1], 0.0f, 0.0f, 0.0f};
    memset(&mSpace, 0, sizeof mSpace);
    setSpace(text, mBackWidth, mBackHeight, 0.0f);
    mScissorWide = 1;
    // one glyph is one draw (cPCGraphicsMan::addSprite); a string's glyphs share the state and follow each other in
    // the vertices, so each such stretch goes to drawRun once (the same pixels as a draw a glyph)
    for (int i = 0; i < count;) {
        const sGfxDraw& d = draws[i];
        int end = d.mFirstVertex + d.mNumVertices, j = i + 1;
        while (j < count && draws[j].mFirstVertex == end && d.mNumVertices % 3 == 0
               && !memcmp(&draws[j].mState, &d.mState, sizeof d.mState))
            end += draws[j++].mNumVertices;
        int n = end - d.mFirstVertex;
        n -= n % 3;
        // uvAtPixel: each device pixel samples at its own point, as round RF1's characters do. The attribute shift
        // (S8: the GS pixel's top-left sample point) is (N - 1) / 2 device pixels of UV: a fraction of a texel for
        // the front end's own text (one texel a GS pixel), but pc/ui's small text has up to three texels a GS pixel,
        // where it moves the glyph's cell over a texel or more (a neighbour's edge in, a stem cut off)
        if (d.mPass < 0 && d.mRecord < 0 && d.mTarget < 0 && n > 0)
            drawRun(d, d.mFirstVertex - lo, n, 0, 0, 1);
        i = j;
    }
    mScissorWide = 0;
    memset(&mSpace, 0, sizeof mSpace);          // the frame's next setSpace binds its own
    mSpaceTargetW = 0;
}

/**
 * The frame's picture (mActive) through the display multiplier into @p target at (x, y, width, height); @p point:
 * 1:1 sampling.
 */
void cGfxD3D11Backend::finalPass(ID3D11RenderTargetView* target, int x, int y, int width, int height, int point,
                                 const sGfxDrawList& list)
{
    ID3D11ShaderResourceView* frame = resolvedFrame();
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mPresentConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    float* scale = (float*)m.pData;
    for (int i = 0; i < 3; i++)
        scale[i] = list.mPresent[i] / 128.0f;
    scale[3] = mGamma;                                  // round O2: brightness
    scale[4] = mActive[0] / (float)mFrameW, scale[5] = mActive[1] / (float)mFrameH;
    scale[6] = mActive[2] / (float)mFrameW, scale[7] = mActive[3] / (float)mFrameH;
    mContext->Unmap(mPresentConstants, 0);
    D3D11_VIEWPORT vp = {(float)x, (float)y, (float)width, (float)height, 0.0f, 1.0f};
    D3D11_RECT all = {x, y, x + width, y + height};
    ID3D11ShaderResourceView* none = 0;
    ID3D11SamplerState* sampler = mSamplers[point ? 3 : 7];
    mContext->OMSetRenderTargets(1, &target, 0);
    mContext->OMSetBlendState(0, 0, 0xFFFFFFFFu);
    mContext->OMSetDepthStencilState(0, 0);
    mContext->RSSetState(mRaster);
    mContext->RSSetViewports(1, &vp);
    mContext->RSSetScissorRects(1, &all);
    mContext->IASetInputLayout(0);
    mContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    mContext->VSSetShader(mPresentVs, 0, 0);
    mContext->PSSetShader(mPresentPs, 0, 0);
    mContext->PSSetConstantBuffers(1, 1, &mPresentConstants);
    mContext->PSSetShaderResources(0, 1, &frame);
    mContext->PSSetSamplers(0, 1, &sampler);
    mContext->Draw(3, 0);
    mContext->PSSetShaderResources(0, 1, &none);         // the frame is a render target again next frame
}

/**
 * SSX3_FRAME_DIR: the frame's picture after the display multiplier, read back -> DIR/frame_NNNNNN.png (as the sw
 * back end; at the frame target's size: 640 x 448 with render_scale 1 and a 4:3 picture).
 */
void cGfxD3D11Backend::dumpFrame(const sGfxDrawList& list)
{
    if (!mDump)
        return;
    finalPass(mDumpView, 0, 0, mActive[2], mActive[3], 1, list);
    mContext->CopyResource(mDumpStaging, mDump);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mDumpStaging, 0, D3D11_MAP_READ, 0, &m)))
        return;
    char path[1024];
    snprintf(path, sizeof path, "%s/frame_%06d%s.png", mDumpDir, list.mFrame, GfxSubFrameSuffix(list));
    if (!GfxWritePng(path, mActive[2], mActive[3], (const unsigned char*)m.pData, (int)m.RowPitch, 1))
        HostLog("gfx", "cannot write %s", path);
    mContext->Unmap(mDumpStaging, 0);
}

void cGfxD3D11Backend::captureFrame(const sGfxDrawList& list)
{
    if (!mFrame || !makeDumpTargets())
        return;
    finalPass(mDumpView, 0, 0, mActive[2], mActive[3], 1, list);
    mContext->CopyResource(mDumpStaging, mDump);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mDumpStaging, 0, D3D11_MAP_READ, 0, &m)))
        return;
    GfxCapturePut((const unsigned char*)m.pData, mActive[2], mActive[3], (int)m.RowPitch);
    mContext->Unmap(mDumpStaging, 0);
}

/** SSX3_FRAME_WINDOW: the back buffer as it is presented (window size, letterboxed) -> DIR/window_NNNNNN.png. */
void cGfxD3D11Backend::dumpBackBuffer(const sGfxDrawList& list)
{
    if (!mWindowStaging || mWindowStagingWidth != mBackWidth || mWindowStagingHeight != mBackHeight) {
        Release(mWindowStaging);
        D3D11_TEXTURE2D_DESC td;
        memset(&td, 0, sizeof td);
        td.Width = (UINT)mBackWidth;
        td.Height = (UINT)mBackHeight;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_STAGING;
        td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        if (FAILED(mDevice->CreateTexture2D(&td, 0, &mWindowStaging)))
            return;
        mWindowStagingWidth = mBackWidth;
        mWindowStagingHeight = mBackHeight;
    }
    ID3D11Texture2D* back = 0;
    if (FAILED(mSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back)))
        return;
    mContext->CopyResource(mWindowStaging, back);
    Release(back);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mWindowStaging, 0, D3D11_MAP_READ, 0, &m)))
        return;
    char path[1024];
    snprintf(path, sizeof path, "%s/window_%06d%s.png", mDumpDir, list.mFrame, GfxSubFrameSuffix(list));
    if (!GfxWritePng(path, mBackWidth, mBackHeight, (const unsigned char*)m.pData, (int)m.RowPitch, 1))
        HostLog("gfx", "cannot write %s", path);
    mContext->Unmap(mWindowStaging, 0);
}

/** The frame into the window (4:3, letterboxed, bilinear), then one Present (vsync). */
void cGfxD3D11Backend::present(const sGfxDrawList& list)
{
    if (!mSwapChain) {
        if (mNoWindow)
            return;
        if (!PlatWindowOpen() || !createSwapChain()) {
            HostLog("gfx", "D3D11: no window: frames are only drawn (and dumped with SSX3_FRAME_DIR)");
            if (mLatencyWait)
                CloseHandle(mLatencyWait);
            mLatencyWait = 0;
            Release(mSwapChain);
            mNoWindow = 1;
            return;
        }
    }
    int width, height;
    PlatWindowPixelSize(&width, &height);
    if (width <= 0 || height <= 0)
        return;                             // minimized: nothing to show
    if (GfxPaceKeep() != mSwapKeep)
        recreateSwapChain();                // round O2: the pacer started (fps): its buffers and waitable object
    if (!mSwapChain)
        return;
    if (width != mBackWidth || height != mBackHeight)
        resizeSwapChain(width, height);
    if (!mBackBufferView)
        return;
    static const float kBlack[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    mContext->ClearRenderTargetView(mBackBufferView, kBlack);
    int r[4];                               // the picture in the window, then the frame's active part of it
    PlatWindowPictureRect(mBackWidth, mBackHeight, mPictureAspect, r);
    if (mStretch && mAspect > 0.0f)
        r[0] = r[1] = 0, r[2] = mBackWidth, r[3] = mBackHeight;  // round O2: aspect_scaling = stretch
    int x = r[0] + (int)((float)r[2] * mActive[0] / mFrameW + 0.5f);
    int w = (int)((float)r[2] * mActive[2] / mFrameW + 0.5f);
    finalPass(mBackBufferView, x, r[1], w, r[3], w == mActive[2] && r[3] == mActive[3], list);
    GfxUiFrame(list);                       // pc/ui over the picture (round UX2)
    GfxUiDrawD3D11(mDevice, mContext, mBackBufferView, mBackWidth, mBackHeight, r, UiText, this);
    GfxPerfOverlayDrawD3D11(mDevice, mContext, mBackBufferView, mBackWidth, mBackHeight);  // round P1
    GfxConsoleDrawD3D11(mDevice, mContext, mBackBufferView, mBackWidth, mBackHeight);  // the dev console (round C1)
    GfxPerfGpuEnd(mContext);
    // round VS: the version label, always on screen; in the window dump only with SSX3_VERSION_LABEL=1
    const int label = GfxVersionLabelMode();
    if (label == kGfxVersionLabelDumps)
        GfxVersionLabelDrawD3D11(mDevice, mContext, mBackBufferView, mBackWidth, mBackHeight, r);
    if (mDumpDir && mDumpWindow && wantDump(list.mFrame))
        dumpBackBuffer(list);
    if (label == kGfxVersionLabelScreen)
        GfxVersionLabelDrawD3D11(mDevice, mContext, mBackBufferView, mBackWidth, mBackHeight, r);
    double t0 = mStats ? NowMs() : 0.0;
    // vsync: shown at the display's next refresh. Round R2: with the settings' fps paced, the pacer waited for the
    // display (the waitable object), so this Present does not block; without the object the pacer keeps to the
    // refresh rate by its clock and Present never waits (flip discard: the newest picture at each refresh). vsync = 0:
    // shown at once, tearing allowed when DXGI can (else the compositor shows the newest at each refresh)
    if (mLatencyWait && !mSlotHeld)         // a picture the pacer did not wait for (the tick's own, a dump's): wait
        mSlotHeld = WaitForSingleObject(mLatencyWait, 100) == WAIT_OBJECT_0;
    UINT sync = mVsync && (mLatencyWait || !GfxPaceKeep()) ? 1 : 0;
    unsigned long long swap0 = HostMonotonicNs();
    HRESULT hr = mSwapChain->Present(sync, mTearing ? DXGI_PRESENT_ALLOW_TEARING : 0);
    mSlotHeld = 0;
    PlatPerfPresented(list.mFrame, HostMonotonicNs() - swap0);  // round P1: a picture, and the time Present took
    if (FAILED(hr) && !mWarnedPresent) {
        mWarnedPresent = 1;
        fail("Present", hr);
    }
    if (mStats) {
        double ms = NowMs() - t0;
        mPresentMs += ms;
        if (ms > mPresentMax)
            mPresentMax = ms;
    }
}

int cGfxD3D11Backend::DisplayPaced()
{
    return mLatencyWait != 0;
}

int cGfxD3D11Backend::WaitDisplay(unsigned long long untilNs)
{
    if (!mLatencyWait || mSlotHeld)
        return 1;
    mSlotHeld = HostWaitHandleNs(mLatencyWait, untilNs);
    return mSlotHeld;
}

/** Round S10: 1 when frame @p frame is dumped (SSX3_FRAME_EVERY, or a SSX3_FRAME_RANGES step). */
int cGfxD3D11Backend::wantDump(int frame) const
{
    if (frame % mDumpEvery == 0)
        return 1;
    for (int i = 0; i < 8 && mDumpRanges[i][1]; i++) {
        const int* r = mDumpRanges[i];
        if (frame >= r[0] && frame <= r[1] && (frame - r[0]) % r[2] == 0)
            return 1;
    }
    return 0;
}

void cGfxD3D11Backend::EndFrame(const sGfxDrawList& list)
{
    if (mAa != kAaClassic && !mSplit)
        resolvePost(list);                  // round A1: a frame without 2D (or without draws)
    if (mDumpDir && wantDump(list.mFrame))
        dumpFrame(list);
    if (GfxCaptureWanted())
        captureFrame(list);                 // round TH: a thumbnail camera's picture (pc/tracks/thumbs.cpp)
    present(list);
    PlatWindowPump();
    if (!mStats)
        return;
    double now = NowMs();
    if (mStatsFrames == 0)
        mStatsStart = now;
    if (++mStatsFrames > kStatsFrames) {
        int n = mStatsFrames - 1;
        HostLog("gfx", "D3D11: frame %d: %.2f frames/s, Present %.2f ms mean, %.2f ms max; Draw (CPU) %.2f ms mean,"
                " %.2f ms max; %.1f patches filled, %.1f mesh records drawn per frame", list.mFrame,
                n * 1000.0 / (now - mStatsStart), mPresentMs / n, mPresentMax, mDrawMs / n, mDrawMax,
                (double)mPatchDraws / n, (double)mMeshDraws / n);
        mStatsFrames = 1;
        mStatsStart = now;
        mPresentMs = mPresentMax = 0.0;
        mDrawMs = mDrawMax = 0.0;
        mPatchDraws = 0;
        mMeshDraws = 0;
    }
}

// ---- round A1: anti-aliasing after the 3D (docs/port/AA.md) -------------------------------------------------------

template <class tValue> static void Swap(tValue& a, tValue& b)
{
    tValue t = a;
    a = b;
    b = t;
}

/** Swaps the frame's target members with the output set (mOut): before the resolve the frame's, after it mOut's. */
void cGfxD3D11Backend::swapFrame()
{
    Swap(mFrame, mOut.mFrame);
    Swap(mFrameView, mOut.mFrameView);
    Swap(mFrameTexture, mOut.mFrameTexture);
    Swap(mFrameCopy, mOut.mFrameCopy);
    Swap(mFrameCopyView, mOut.mFrameCopyView);
    Swap(mFrameCopyTexture, mOut.mFrameCopyTexture);
    Swap(mDepthView, mOut.mDepthView);
    Swap(mDepthTexture, mOut.mDepthTexture);
    Swap(mDump, mOut.mDump);
    Swap(mDumpView, mOut.mDumpView);
    Swap(mDumpStaging, mOut.mDumpStaging);
    Swap(mFrameW, mOut.mW);
    Swap(mFrameH, mOut.mH);
    mSplit ^= 1;
}

/** The output set at @p width x @p height, one sample (0 x 0: released). @return 1, or 0 */
int cGfxD3D11Backend::resizeOut(int width, int height)
{
    if (mOut.mFrame && mOut.mW == width && mOut.mH == height)
        return 1;
    int samples = mSamples, split = mSplit;
    ID3D11Texture2D* resolved = mResolved;          // the frame's (resizeFrame releases them)
    ID3D11ShaderResourceView* resolvedTexture = mResolvedTexture;
    mResolved = 0, mResolvedTexture = 0;
    swapFrame();
    int ok = width > 0 ? resizeFrame(width, height, 1) : (releaseFrame(), mFrameW = mFrameH = 0, 1);
    swapFrame();
    mSplit = split;
    mSamples = samples;
    mResolved = resolved, mResolvedTexture = resolvedTexture;
    return ok;
}

/** The post shaders and cTaa, made on first use. @return 1, or 0 */
int cGfxD3D11Backend::postResources()
{
    if (mPostReady)
        return mPostReady > 0;
    mPostReady = -1;
    static const char* const kNames[5] = {"FxaaPs", "CopyUpPs", "DepthUpPs", "DepthCopyPs", "DlssOutPs"};
    ID3D11PixelShader** out[5] = {&mFxaaPs, &mCopyUpPs, &mDepthUpPs, &mDepthCopyPs, &mDlssOutPs};
    for (int k = 0; k < 5; k++) {
        ID3DBlob* code = 0;
        if (!compileShader(kNames[k], "ps_4_0", &code, 0, 0, kPostSource))
            return 0;
        HRESULT hr = mDevice->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), 0, out[k]);
        Release(code);
        if (FAILED(hr))
            return fail("a post shader", hr);
    }
    D3D11_BUFFER_DESC bd;
    memset(&bd, 0, sizeof bd);
    bd.ByteWidth = 16 * 10;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    HRESULT hr = mDevice->CreateBuffer(&bd, 0, &mTaaConstants);
    if (FAILED(hr))
        return fail("the TAA constants", hr);
    mPostReady = 1;
    return 1;
}

/**
 * A full-screen triangle through @p ps into @p target (or none) and @p depth (or none) at @p width x @p height, no
 * blending (depth: written always, no colour); @p target2: a second target (TAA's history). The shader resources and
 * cTaa are the caller's.
 */
void cGfxD3D11Backend::postDraw(ID3D11PixelShader* ps, ID3D11RenderTargetView* target, ID3D11DepthStencilView* depth,
                                int width, int height, ID3D11RenderTargetView* target2)
{
    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)width, (float)height, 0.0f, 1.0f};
    D3D11_RECT r = {0, 0, width, height};
    ID3D11RenderTargetView* targets[2] = {target, target2};
    mContext->OMSetRenderTargets(target ? (target2 ? 2 : 1) : 0, target ? targets : 0, depth);
    mContext->OMSetBlendState(target ? 0 : mNoColour, 0, 0xFFFFFFFFu);
    mContext->OMSetDepthStencilState(depth ? mDepthStates[kGfxZAlways][1][0] : 0, 0);
    mContext->RSSetState(mRaster);
    mContext->RSSetViewports(1, &vp);
    mContext->RSSetScissorRects(1, &r);
    mContext->IASetInputLayout(0);
    mContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    mContext->VSSetShader(mPresentVs, 0, 0);
    mContext->PSSetShader(ps, 0, 0);
    mContext->PSSetConstantBuffers(8, 1, &mTaaConstants);
    mContext->Draw(3, 0);
}

/** Round A1: binds the frame and its depth; with TAA before the resolve also the motion and reactive targets. */
void cGfxD3D11Backend::bindFrame()
{
    if (!mMrt) {
        mContext->OMSetRenderTargets(1, &mFrameView, mDepthView);
        return;
    }
    ID3D11RenderTargetView* targets[3] = {mFrameView, mMotionView[0], mMotionView[2]};
    mContext->OMSetRenderTargets(3, targets, mDepthView);
}

/** The TAA draw variants, their model layout (two streams), cMotion and the motion pass, made on first use. */
int cGfxD3D11Backend::taaResources()
{
    if (mTaaReady)
        return mTaaReady > 0;
    mTaaReady = -1;
    ID3DBlob* vs[3] = {0, 0, 0};
    ID3DBlob* ps[4] = {0, 0, 0, 0};
    int ok = compileShader("DrawVs", "vs_4_0", &vs[0], 0, 1) && compileShader("ModelVs", "vs_4_0", &vs[1], 0, 1)
             && compileShader("TerrainVs", "vs_4_0", &vs[2], 0, 1)
             && compileShader("DrawTaaPs", "ps_4_0", &ps[0], 0, 1)
             && compileShader("TerrainTaaPs", "ps_4_0", &ps[1], 0, 1)
             && compileShader("MotionPs", "ps_4_0", &ps[2], 0, 0, kPostSource)
             && compileShader("DebugPs", "ps_4_0", &ps[3], 0, 0, kPostSource);
    ID3DBlob* taa = 0;
    ok = ok && compileShader("TaaPs", "ps_4_0", &taa, 0, 0, kPostSource);
    HRESULT hr = ok ? S_OK : E_FAIL;
    ID3D11VertexShader** vOut[3] = {&mDrawTaaVs, &mModelTaaVs, &mTerrainTaaVs};
    ID3D11PixelShader** pOut[4] = {&mDrawTaaPs, &mTerrainTaaPs, &mMotionPs, &mDebugPs};
    for (int k = 0; k < 3 && SUCCEEDED(hr); k++)
        hr = mDevice->CreateVertexShader(vs[k]->GetBufferPointer(), vs[k]->GetBufferSize(), 0, vOut[k]);
    for (int k = 0; k < 4 && SUCCEEDED(hr); k++)
        hr = mDevice->CreatePixelShader(ps[k]->GetBufferPointer(), ps[k]->GetBufferSize(), 0, pOut[k]);
    if (SUCCEEDED(hr))
        hr = mDevice->CreatePixelShader(taa->GetBufferPointer(), taa->GetBufferSize(), 0, &mTaaPs);
    Release(taa);
    static const D3D11_INPUT_ELEMENT_DESC kModelTaaLayout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 5, DXGI_FORMAT_R32G32B32_FLOAT, 1, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    if (SUCCEEDED(hr))
        hr = mDevice->CreateInputLayout(kModelTaaLayout, 4, vs[1]->GetBufferPointer(), vs[1]->GetBufferSize(),
                                        &mModelTaaLayout);
    D3D11_BUFFER_DESC bd;
    memset(&bd, 0, sizeof bd);
    bd.ByteWidth = 16 * 5;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (SUCCEEDED(hr))
        hr = mDevice->CreateBuffer(&bd, 0, &mMotionConstants);
    for (int k = 0; k < 3; k++)
        Release(vs[k]);
    for (int k = 0; k < 4; k++)
        Release(ps[k]);
    if (FAILED(hr))
        return ok ? fail("the TAA shaders", hr) : 0;
    mTaaReady = 1;
    HostLog("gfx", "D3D11: TAA ready%s", mAaDebug ? " (SSX3_AA_DEBUG)" : "");
    return 1;
}

void cGfxD3D11Backend::releaseMotion()
{
    for (int k = 0; k < 3; k++) {
        Release(mMotionSrv[k]);
        Release(mMotionView[k]);
        Release(mMotionTex[k]);
    }
    mMotionW = mMotionH = 0;
}

/** The motion targets at the frame's size: the draws' vectors, the final ones (RG16F), the reactive mask (R8). */
int cGfxD3D11Backend::motionTargets(int width, int height)
{
    if (mMotionTex[0] && mMotionW == width && mMotionH == height)
        return 1;
    releaseMotion();
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = (UINT)width;
    td.Height = (UINT)height;
    td.MipLevels = td.ArraySize = 1;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    HRESULT hr = S_OK;
    for (int k = 0; k < 3 && SUCCEEDED(hr); k++) {
        td.Format = k == 2 ? DXGI_FORMAT_R8_UNORM : DXGI_FORMAT_R16G16_FLOAT;
        hr = mDevice->CreateTexture2D(&td, 0, &mMotionTex[k]);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateRenderTargetView(mMotionTex[k], 0, &mMotionView[k]);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateShaderResourceView(mMotionTex[k], 0, &mMotionSrv[k]);
    }
    if (FAILED(hr)) {
        releaseMotion();
        return fail("the motion targets", hr);
    }
    mMotionW = width, mMotionH = height;
    return 1;
}

/** cMotion: @p m (0: identity), the previous picture's clip of the draw's vertices; @p vectors: 1 for records. */
void cGfxD3D11Backend::motionConstants(const float m[4][4], int vectors, int key)
{
    if (key == mMotionKey)
        return;
    D3D11_MAPPED_SUBRESOURCE map;
    if (FAILED(mContext->Map(mMotionConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &map)))
        return;
    float* k = (float*)map.pData;
    static const float kIdentity[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
    memcpy(k, m ? m : kIdentity, 64);
    k[16] = (float)vectors, k[17] = mReactiveWeight, k[18] = k[19] = 0.0f;
    mContext->Unmap(mMotionConstants, 0);
    mMotionKey = key;
}

/** A view's eye and forward axis (framepace.cpp's ViewEye: the point every clip x, y, w is 0). @return 0: none */
static int MotionEye(const float m[4][4], float eye[3], float fwd[3])
{
    const int col[3] = {0, 1, 3};
    double a[3][3], b[3];
    for (int r = 0; r < 3; r++) {
        for (int i = 0; i < 3; i++)
            a[r][i] = m[i][col[r]];
        b[r] = -m[3][col[r]];
    }
    double det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0])
                 + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);
    double len = sqrt((double)m[0][3] * m[0][3] + (double)m[1][3] * m[1][3] + (double)m[2][3] * m[2][3]);
    if (fabs(det) < 1e-12 || len < 1e-12)
        return 0;
    for (int k = 0; k < 3; k++) {
        double t[3][3];
        memcpy(t, a, sizeof t);
        for (int r = 0; r < 3; r++)
            t[r][k] = b[r];
        eye[k] = (float)((t[0][0] * (t[1][1] * t[2][2] - t[1][2] * t[2][1])
                          - t[0][1] * (t[1][0] * t[2][2] - t[1][2] * t[2][0])
                          + t[0][2] * (t[1][0] * t[2][1] - t[1][1] * t[2][0])) / det);
        fwd[k] = (float)(m[k][3] / len);
    }
    return 1;
}

/** @p out = the inverse of @p m (Gauss-Jordan, partial pivoting). @return 0 when singular */
static int MotionInvert(const double m[4][4], double out[4][4])
{
    double a[4][8];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 8; j++)
            a[i][j] = j < 4 ? m[i][j] : (j - 4 == i ? 1.0 : 0.0);
    for (int c = 0; c < 4; c++) {
        int p = c;
        for (int r = c + 1; r < 4; r++)
            if (fabs(a[r][c]) > fabs(a[p][c]))
                p = r;
        if (fabs(a[p][c]) < 1e-30)
            return 0;
        for (int j = 0; j < 8; j++) {
            double t = a[c][j];
            a[c][j] = a[p][j];
            a[p][j] = t;
        }
        double s = 1.0 / a[c][c];
        for (int j = 0; j < 8; j++)
            a[c][j] *= s;
        for (int r = 0; r < 4; r++) {
            if (r == c)
                continue;
            double k = a[r][c];
            for (int j = 0; j < 8; j++)
                a[r][j] -= k * a[c][j];
        }
    }
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            out[i][j] = a[i][j + 4];
    return 1;
}

/** A mesh record's vertex -> clip matrix in view @p v (drawMesh's: the sky at the view's eye). */
static void MotionObjClip(const sGfxRecord& rec, const float v[4][4], float o[4][4])
{
    if (rec.mAtEye) {
        GfxAtEyeClip(rec.mWorld, v, o);
        return;
    }
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            o[i][j] = rec.mWorld[i][0] * v[0][j] + rec.mWorld[i][1] * v[1][j] + rec.mWorld[i][2] * v[2][j]
                      + rec.mWorld[i][3] * v[3][j];
}

/** The pacer's record key (framepace.cpp RecordHash): owner, source, indices, id, kind, pass. */
static unsigned int MotionHash(const sGfxRecord& r)
{
    unsigned int h = 2166136261u;
    const unsigned int w[6] = {(unsigned int)r.mKind, (unsigned int)(unsigned long)r.mOwner,
                               (unsigned int)(unsigned long)r.mSource, (unsigned int)(unsigned long)r.mMeshIndices,
                               r.mId, (unsigned int)r.mCharPass};
    for (int i = 0; i < 6; i++)
        h = (h ^ w[i]) * 16777619u;
    return h ^ (h >> 15);
}

/**
 * Round A1 (TAA): this picture against the previous one. The views: a cut (the main view's eye jumped or turned past
 * the pacer's limits, the views or the picture changed) starts the history again (mTemporal.mReset) and gives no
 * motion. The mesh records: each matched with the previous picture's of the same key (the k-th to the k-th) gives
 * its clip matrix then (mDrawPrev; unmatched: its object in the previous view), and a character (skinned on the CPU
 * in world space) its vertices then (mPrevPos, the stream ModelVs reads; unmatched: as now). Then this picture's
 * records and views become the previous ones.
 */
void cGfxD3D11Backend::buildMotion(const sGfxDrawList& list)
{
    int nv = list.mNumViews < kMotionViews ? list.mNumViews : kMotionViews;
    int count[kMotionViews], main = 0;
    memset(count, 0, sizeof count);
    for (int i = 0; i < list.mNumRecords; i++)
        if (list.mRecords[i].mView >= 0 && list.mRecords[i].mView < nv)
            count[list.mRecords[i].mView]++;
    for (int v = 1; v < nv; v++)
        main = count[v] > count[main] ? v : main;
    int cut = !mHavePrev || list.mNumViews != mNumPrevViews || main != mPrevMain || list.mWide != mPrevWide
              || list.mOverlayState != mPrevOverlay || mFrameW != mPrevW || mFrameH != mPrevH || mOut.mW != mPrevOutW;
    float e0[3], f0[3], e1[3], f1[3];
    if (!cut && nv > 0 && MotionEye(mPrevViews[main], e0, f0) && MotionEye(list.mViews[main].mClip, e1, f1)) {
        float dx = e1[0] - e0[0], dy = e1[1] - e0[1], dz = e1[2] - e0[2];
        cut = dx * dx + dy * dy + dz * dz > 600.0f * 600.0f || f0[0] * f1[0] + f0[1] * f1[1] + f0[2] * f1[2] < 0.9f;
    }
    for (int v = 0; v < nv; v++)
        memcpy(mPrevOf[v], cut ? list.mViews[v].mClip : mPrevViews[v], 64);
    static int sCutLog;
    if (cut && mAaDebug && sCutLog++ < 40)
        HostLog("gfx", "TAA cut at frame %d.%d: have %d views %d/%d main %d/%d wide %d/%d ov %d/%d size %d/%d",
                list.mFrame, list.mSubFrame, mHavePrev, list.mNumViews, mNumPrevViews, main, mPrevMain, list.mWide,
                mPrevWide, list.mOverlayState, mPrevOverlay, mFrameW, mPrevW);
    mTemporal.mReset = cut;
    // the depth's vectors: the main view's clip now -> clip before
    memset(mReproj, 0, sizeof mReproj);
    for (int i = 0; i < 4; i++)
        mReproj[i][i] = 1.0f;
    if (nv > 0) {
        double now[4][4], inv[4][4];
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                now[i][j] = list.mViews[main].mClip[i][j];
        if (MotionInvert(now, inv))
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    mReproj[i][j] = (float)(inv[i][0] * mPrevOf[main][0][j] + inv[i][1] * mPrevOf[main][1][j]
                                            + inv[i][2] * mPrevOf[main][2][j] + inv[i][3] * mPrevOf[main][3][j]);
    }
    // the previous picture's records by key
    int prev = mRecPrev, cur = prev ^ 1;
    const sMotionRecord* pr = mRecs[prev];
    int np = cut ? 0 : mNumRecs[prev];
    int size = 64;
    while (size < 2 * np)
        size *= 2;
    if (size > mRecHashSize) {
        int* h = (int*)realloc(mRecHash, sizeof(int) * (size_t)size);
        if (!h)
            return;
        mRecHash = h;
        mRecHashSize = size;
    }
    if (np > mMaxRecUsed) {
        unsigned char* u = (unsigned char*)realloc(mRecUsed, (size_t)np);
        if (!u)
            return;
        mRecUsed = u;
        mMaxRecUsed = np;
    }
    memset(mRecHash, 0xFF, sizeof(int) * (size_t)size);
    if (np)
        memset(mRecUsed, 0, (size_t)np);
    for (int i = 0; i < np; i++) {
        unsigned int s = pr[i].mHash & (unsigned int)(size - 1);
        while (mRecHash[s] >= 0)
            s = (s + 1) & (unsigned int)(size - 1);
        mRecHash[s] = i;
    }
    if (list.mNumDraws > mMaxDrawPrev) {
        float(*p)[4][4] = (float(*)[4][4])realloc(mDrawPrev, sizeof(float) * 16 * (size_t)list.mNumDraws);
        if (!p)
            return;
        mDrawPrev = p;
        mMaxDrawPrev = list.mNumDraws;
    }
    if (mNumModelVerts * 3 > mMaxPrevPos) {
        float* p = (float*)realloc(mPrevPos, sizeof(float) * 3 * (size_t)mNumModelVerts);
        if (!p)
            return;
        mPrevPos = p;
        mMaxPrevPos = mNumModelVerts * 3;
    }
    mNumRecs[cur] = mNumPos[cur] = 0;
    for (int d = 0; d < list.mNumDraws && mNumModelVerts; d++) {
        if (mModelFirst[2 * d] < 0)
            continue;
        const sGfxRecord& rec = list.mRecords[list.mDraws[d].mRecord];
        int first = mModelFirst[2 * d], n = rec.mNumMeshVertices;
        float* stream = mPrevPos + 3 * first;
        for (int i = 0; i < n; i++)
            stream[3 * i] = mModelVerts[first + i].mX, stream[3 * i + 1] = mModelVerts[first + i].mY,
            stream[3 * i + 2] = mModelVerts[first + i].mZ;
        if (rec.mView < 0 || rec.mView >= list.mNumViews)
            continue;
        unsigned int hash = MotionHash(rec);
        int found = -1;
        for (unsigned int s = hash & (unsigned int)(size - 1); np && mRecHash[s] >= 0;
             s = (s + 1) & (unsigned int)(size - 1)) {
            const sMotionRecord& p = pr[mRecHash[s]];
            if (!mRecUsed[mRecHash[s]] && p.mHash == hash && p.mKind == rec.mKind && p.mOwner == rec.mOwner
                && p.mSource == rec.mSource && p.mIndices == rec.mMeshIndices && p.mId == rec.mId
                && p.mCharPass == rec.mCharPass) {
                found = mRecHash[s];
                break;
            }
        }
        float now[4][4];
        MotionObjClip(rec, list.mViews[rec.mView].mClip, now);
        if (found >= 0) {
            mRecUsed[found] = 1;
            memcpy(mDrawPrev[d], pr[found].mObjClip, 64);
            if (rec.mCharPass && pr[found].mCount == n)
                memcpy(stream, mPos[prev] + 3 * pr[found].mFirst, sizeof(float) * 3 * (size_t)n);
        } else if (rec.mView < nv) {
            MotionObjClip(rec, mPrevOf[rec.mView], mDrawPrev[d]);
        } else {
            memcpy(mDrawPrev[d], now, 64);
        }
        if (mNumRecs[cur] >= mMaxRecs[cur]) {
            int m = mMaxRecs[cur] ? mMaxRecs[cur] * 2 : 1024;
            sMotionRecord* r = (sMotionRecord*)realloc(mRecs[cur], sizeof(sMotionRecord) * (size_t)m);
            if (!r)
                continue;
            mRecs[cur] = r;
            mMaxRecs[cur] = m;
        }
        sMotionRecord& r = mRecs[cur][mNumRecs[cur]++];
        r.mHash = hash;
        r.mKind = rec.mKind, r.mCharPass = rec.mCharPass;
        r.mOwner = rec.mOwner, r.mSource = rec.mSource, r.mIndices = rec.mMeshIndices, r.mId = rec.mId;
        memcpy(r.mObjClip, now, 64);
        r.mFirst = -1, r.mCount = 0;
        if (!rec.mCharPass)
            continue;
        if (mNumPos[cur] + 3 * n > mMaxPos[cur]) {
            int m = mMaxPos[cur] ? mMaxPos[cur] : 3 * 65536;
            while (m < mNumPos[cur] + 3 * n)
                m *= 2;
            float* p = (float*)realloc(mPos[cur], sizeof(float) * (size_t)m);
            if (!p)
                continue;
            mPos[cur] = p;
            mMaxPos[cur] = m;
        }
        r.mFirst = mNumPos[cur] / 3, r.mCount = n;
        float* q = mPos[cur] + mNumPos[cur];
        for (int i = 0; i < n; i++)
            q[3 * i] = mModelVerts[first + i].mX, q[3 * i + 1] = mModelVerts[first + i].mY,
            q[3 * i + 2] = mModelVerts[first + i].mZ;
        mNumPos[cur] += 3 * n;
    }
    if (mNumModelVerts) {
        D3D11_MAPPED_SUBRESOURCE m;
        if (growBuffer(&mModelPrevBuffer, &mModelPrevCapacity, mNumModelVerts, 12, "the motion stream")
            && SUCCEEDED(mContext->Map(mModelPrevBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            memcpy(m.pData, mPrevPos, sizeof(float) * 3 * (size_t)mNumModelVerts);
            mContext->Unmap(mModelPrevBuffer, 0);
        }
        mBound = kBoundNone;                            // growBuffer may have made the buffer anew
    }
    mRecPrev = cur;
    for (int v = 0; v < nv; v++)
        memcpy(mPrevViews[v], list.mViews[v].mClip, 64);
    mNumPrevViews = list.mNumViews;
    mPrevMain = main, mPrevWide = list.mWide, mPrevOverlay = list.mOverlayState;
    mPrevW = mFrameW, mPrevH = mFrameH, mPrevOutW = mOut.mW;
    mHavePrev = 1;
}

/**
 * The resolve (round A1): the 3D at the render resolution (the frame) becomes the output target's picture: FXAA
 * (into the output, or at a smaller render size into the frame copy and then up), the depth copied up (the draws
 * after it test and write depth), then the output set is swapped in. The passes and draws after it, the final pass
 * and the dumps use the frame's members as before, now the output's.
 */
void cGfxD3D11Backend::resolvePost(const sGfxDrawList& list)
{
    (void)list;
    ID3D11ShaderResourceView* none[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    mContext->OMSetRenderTargets(0, 0, 0);
    mContext->PSSetShaderResources(0, 9, none);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mTaaConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    float* k = (float*)m.pData;
    memset(k, 0, 16 * 10);
    k[20] = 1.0f / mFrameW, k[21] = 1.0f / mFrameH, k[22] = (float)mFrameW, k[23] = (float)mFrameH;   // gTaaB
    k[32] = 1.0f / mOut.mW, k[33] = 1.0f / mOut.mH, k[34] = (float)mOut.mW, k[35] = (float)mOut.mH;   // gTaaE
    if (mAa == kAaTaa) {                                // round A1: TAA's
        memcpy(k, mReproj, 64);                         // gReproj
        k[16] = mScene.mHalfW * mScene.mNx, k[17] = mScene.mHalfH * mScene.mNy;          // gTaaA
        k[18] = mScene.mX + mScene.mJx, k[19] = mScene.mY + mScene.mJy;
        k[24] = (float)(mTemporal.mReset || !mHistValid), k[25] = mScene.mJx, k[26] = mScene.mJy;    // gTaaC
        k[27] = mOut.mW / (float)mFrameW;
        k[28] = (float)mAaDebug, k[29] = mTaaWeight, k[31] = 0.8f;   // gTaaD: the reactive mask's pull
    }
    mContext->Unmap(mTaaConstants, 0);
    ID3D11SamplerState* sampler = mSamplers[7];         // clamp, bilinear
    mContext->PSSetSamplers(0, 1, &sampler);
    int same = mFrameW == mOut.mW && mFrameH == mOut.mH;
    // round D2: sharpening (RCAS) after TAA / DLSS / DLAA / FSR 1: the resolve writes the output's copy first
    int sharpen = mSharpen >= 0.0f && (mAa == kAaTaa || mUpscale == kUpFsr1) && fsrResources();
    ID3D11RenderTargetView* dest = sharpen ? mOut.mFrameCopyView : mOut.mFrameView;
    mContext->PSSetShaderResources(0, 1, &mFrameTexture);
    if (mAa == kAaTaa) {
        resolveTaa(dest);
        same = 1;                                       // the output is written
    } else if (mUpscale == kUpFsr1 && !same && fsrResources()) {    // round D2: FXAA (or not), then FSR 1's EASU
        ID3D11ShaderResourceView* src = mFrameTexture;
        if (!mFxaaOff) {
            postDraw(mFxaaPs, mFrameCopyView, 0, mFrameW, mFrameH);
            src = mFrameCopyTexture;
        }
        mContext->OMSetRenderTargets(0, 0, 0);
        fsrPass(mEasuPs, src, mFrameW, mFrameH, dest, mOut.mW, mOut.mH);
        same = 1;
    } else {
        postDraw(mFxaaPs, same ? dest : mFrameCopyView, 0, mFrameW, mFrameH);
    }
    if (!same) {
        mContext->OMSetRenderTargets(0, 0, 0);
        mContext->PSSetShaderResources(0, 1, &mFrameCopyTexture);
        postDraw(mCopyUpPs, dest, 0, mOut.mW, mOut.mH);
    }
    if (sharpen) {
        mContext->OMSetRenderTargets(0, 0, 0);
        fsrPass(mRcasPs, mOut.mFrameCopyTexture, mOut.mW, mOut.mH, mOut.mFrameView, mOut.mW, mOut.mH);
    }
    mContext->OMSetRenderTargets(0, 0, 0);
    mContext->PSSetShaderResources(0, 1, none);
    mContext->ClearDepthStencilView(mOut.mDepthView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 0.0f, 0);
    mContext->PSSetShaderResources(2, 1, &mDepthTexture);
    postDraw(mDepthUpPs, 0, mOut.mDepthView, mOut.mW, mOut.mH);
    mContext->OMSetRenderTargets(0, 0, 0);
    mContext->PSSetShaderResources(2, 1, none);
    swapFrame();
    mScene = mSceneOut;
}

/** The TAA history pair at @p width x @p height (RGBA16F; 0 x 0: released). @return 1, or 0 */
int cGfxD3D11Backend::historyTargets(int width, int height)
{
    if (mHist[0] && mHistW == width && mHistH == height)
        return 1;
    for (int k = 0; k < 2; k++) {
        Release(mHistSrv[k]);
        Release(mHistView[k]);
        Release(mHist[k]);
    }
    mHistW = mHistH = mHistValid = 0;
    if (width <= 0)
        return 1;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = (UINT)width;
    td.Height = (UINT)height;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    HRESULT hr = S_OK;
    for (int k = 0; k < 2 && SUCCEEDED(hr); k++) {
        hr = mDevice->CreateTexture2D(&td, 0, &mHist[k]);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateRenderTargetView(mHist[k], 0, &mHistView[k]);
        if (SUCCEEDED(hr))
            hr = mDevice->CreateShaderResourceView(mHist[k], 0, &mHistSrv[k]);
    }
    if (FAILED(hr)) {
        historyTargets(0, 0);
        return fail("the TAA history", hr);
    }
    mHistW = width, mHistH = height;
    return 1;
}

/**
 * Round A1: TAA at the resolve (resolvePost binds cTaa and the frame at t0): the final motion vectors (MotionPs), the
 * temporal inputs, then the output picture: the debug view (SSX3_AA_DEBUG), else TaaPs (the output, and the next
 * history from the previous one).
 */
void cGfxD3D11Backend::resolveTaa(ID3D11RenderTargetView* dest)
{
    mContext->PSSetShaderResources(2, 1, &mDepthTexture);
    mContext->PSSetShaderResources(6, 1, &mMotionSrv[0]);
    postDraw(mMotionPs, mMotionView[1], 0, mFrameW, mFrameH);
    mContext->OMSetRenderTargets(0, 0, 0);
    sTemporalInputs& t = mTemporal;
    t.mColour = mFrameTexture, t.mDepth = mDepthTexture, t.mMotion = mMotionSrv[1], t.mReactive = mMotionSrv[2];
    t.mRenderW = mFrameW, t.mRenderH = mFrameH, t.mOutW = mOut.mW, t.mOutH = mOut.mH;
    t.mJitterX = mScene.mJx, t.mJitterY = mScene.mJy;
    t.mMotionScaleX = (float)mFrameW, t.mMotionScaleY = (float)mFrameH;
    if (mDlssNow && !mAaDebug && resolveDlss(dest)) {     // round D2: DLSS / DLAA; TAA starts afresh after it
        mHistValid = 0;
        mMrt = 0;
        return;
    }
    ID3D11ShaderResourceView* in[4] = {mMotionSrv[0], mMotionSrv[1], mMotionSrv[2], mHistSrv[mHistCur]};
    mContext->PSSetShaderResources(6, 4, in);
    if (mAaDebug) {
        postDraw(mDebugPs, dest, 0, mOut.mW, mOut.mH);
    } else {                                            // the output and the next history in one pass
        postDraw(mTaaPs, dest, 0, mOut.mW, mOut.mH, mHistView[mHistCur ^ 1]);
        mHistCur ^= 1;
        mHistValid = 1;
    }
    ID3D11ShaderResourceView* none4[4] = {0, 0, 0, 0};
    mContext->OMSetRenderTargets(0, 0, 0);
    mContext->PSSetShaderResources(6, 4, none4);
    mMrt = 0;
}

/**
 * Round D2: DLSS / DLAA at the resolve (resolveTaa made the temporal inputs; the frame is bound at t0): the depth into
 * the helper's R32F texture, the inputs to the helper (cDlssBridge::Evaluate), then its picture with the frame's
 * alpha into @p dest. @return 1, or 0 when the helper failed (DLSS is unavailable from now on: TAA resolves)
 */
int cGfxD3D11Backend::resolveDlss(ID3D11RenderTargetView* dest)
{
    postDraw(mDepthCopyPs, mDlss->DepthTarget(), 0, mFrameW, mFrameH);
    mContext->OMSetRenderTargets(0, 0, 0);
    const sTemporalInputs& t = mTemporal;
    // DLSS's vectors point from now to before, in render pixels: ours (UV now - before) x -size; the jitter as given
    ID3D11ShaderResourceView* picture = mDlss->Evaluate(mFrame, mMotionTex[1], mMotionTex[2], mJitterSign * t.mJitterX,
                                                        mJitterSign * t.mJitterY, -t.mMotionScaleX,
                                                        -t.mMotionScaleY, t.mReset);
    if (!picture)
        return 0;
    mContext->PSSetShaderResources(3, 1, &picture);
    postDraw(mDlssOutPs, dest, 0, mOut.mW, mOut.mH);
    ID3D11ShaderResourceView* none = 0;
    mContext->OMSetRenderTargets(0, 0, 0);
    mContext->PSSetShaderResources(3, 1, &none);
    return 1;
}

/** Round D2: FSR 1's EASU and RCAS (fsr1.cpp) and cFsr, made on first use. @return 1, or 0 (not in this build) */
int cGfxD3D11Backend::fsrResources()
{
    if (mFsrReady)
        return mFsrReady > 0;
    mFsrReady = -1;
    const char* source = GfxFsr1Source();
    if (!source) {
        HostLog("gfx", "D3D11: FSR 1 is not in this build (tools/pc/fetch_deps.sh): bilinear, no sharpening");
        return 0;
    }
    static const char* const kNames[2] = {"EasuPs", "RcasPs"};
    ID3D11PixelShader** out[2] = {&mEasuPs, &mRcasPs};
    for (int k = 0; k < 2; k++) {
        ID3DBlob* code = 0;
        if (!compileShader(kNames[k], "ps_5_0", &code, 0, 0, source))
            return 0;
        HRESULT hr = mDevice->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), 0, out[k]);
        Release(code);
        if (FAILED(hr))
            return fail("an FSR 1 shader", hr);
    }
    D3D11_BUFFER_DESC bd;
    memset(&bd, 0, sizeof bd);
    bd.ByteWidth = 80;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    HRESULT hr = mDevice->CreateBuffer(&bd, 0, &mFsrConstants);
    if (FAILED(hr))
        return fail("the FSR 1 constants", hr);
    mFsrReady = 1;
    return 1;
}

/** Round D2: @p ps (EASU or RCAS) from @p in (@p inW x @p inH) into @p out (@p outW x @p outH), cFsr filled. */
void cGfxD3D11Backend::fsrPass(ID3D11PixelShader* ps, ID3D11ShaderResourceView* in, int inW, int inH,
                               ID3D11RenderTargetView* out, int outW, int outH)
{
    unsigned k[20];
    GfxFsr1Constants(k, (float)inW, (float)inH, (float)outW, (float)outH, mSharpen, inW, inH);
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(mContext->Map(mFsrConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    memcpy(m.pData, k, sizeof k);
    mContext->Unmap(mFsrConstants, 0);
    ID3D11SamplerState* sampler = mSamplers[7];         // clamp, bilinear
    mContext->PSSetSamplers(0, 1, &sampler);
    mContext->PSSetConstantBuffers(9, 1, &mFsrConstants);
    mContext->PSSetShaderResources(0, 1, &in);
    postDraw(ps, out, 0, outW, outH);
    ID3D11ShaderResourceView* none = 0;
    mContext->OMSetRenderTargets(0, 0, 0);
    mContext->PSSetShaderResources(0, 1, &none);
}

cGfxBackend* GfxCreateD3D11Backend()
{
    if (!PlatWindowInit())
        return 0;
    cGfxD3D11Backend* b = new cGfxD3D11Backend;
    if (!b->Init()) {
        delete b;
        return 0;
    }
    return b;
}

#endif /* _WIN32 */
