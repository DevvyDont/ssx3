// Host platform layer: plat/gfx, AMD FidelityFX Super Resolution 1 for the D3D11 back end (round D2; fsr1.h).
// Never compiled by the PS2 build.
//
// GfxFsr1Constants follows FsrEasuCon / FsrRcasCon of AMD's ffx_fsr1.h, which carries this notice:
//   Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.
//   Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
//   documentation files (the "Software"), to deal in the Software without restriction, including without limitation
//   the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
//   to permit persons to whom the Software is furnished to do so, subject to the following conditions: The above
//   copyright notice and this permission notice shall be included in all copies or substantial portions of the
//   Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT
//   LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT
//   SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
//   OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
//   DEALINGS IN THE SOFTWARE.
// The headers themselves are compiled in from refs/toolchains/fsr1 (HOST_FSR1), never copied into git.
#include "fsr1.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#if HOST_FSR1

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
static const char kFfxA[] = {
#embed "ffx_a.h"
    , 0};
static const char kFfxFsr1[] = {
#embed "ffx_fsr1.h"
    , 0};
#pragma clang diagnostic pop

/** Before ffx_a.h: the constants, the input, HLSL fp32. */
static const char kHead[] =
    "cbuffer cFsr : register(b9)\n"
    "{\n"
    "    uint4 gEasu0, gEasu1, gEasu2, gEasu3;  // FsrEasuCon's\n"
    "    float4 gRcas;                         // x: exp2(-stops) (FsrRcasCon's con.x), z, w: the input's size - 1\n"
    "};\n"
    "Texture2D gFsrIn : register(t0);\n"
    "SamplerState gFsrSampler : register(s0);       // clamp, bilinear\n"
    "#define A_GPU 1\n"
    "#define A_HLSL 1\n";

/** Between ffx_a.h and ffx_fsr1.h: the callbacks FSR 1 reads the input through. */
static const char kMiddle[] =
    "\n#define FSR_EASU_F 1\n"
    "AF4 FsrEasuRF(AF2 p) { return gFsrIn.GatherRed(gFsrSampler, p, int2(0, 0)); }\n"
    "AF4 FsrEasuGF(AF2 p) { return gFsrIn.GatherGreen(gFsrSampler, p, int2(0, 0)); }\n"
    "AF4 FsrEasuBF(AF2 p) { return gFsrIn.GatherBlue(gFsrSampler, p, int2(0, 0)); }\n"
    "#define FSR_RCAS_F 1\n"
    "#define FSR_RCAS_PASSTHROUGH_ALPHA 1\n"
    "AF4 FsrRcasLoadF(ASU2 p) { return gFsrIn.Load(int3(clamp(p, int2(0, 0), int2(gRcas.zw)), 0)); }\n"
    "void FsrRcasInputF(inout AF1 r, inout AF1 g, inout AF1 b) {}\n";

/** After ffx_fsr1.h: the pixel shaders (mPresentVs's output: the position and the target's UV). */
static const char kTail[] =
    "\nstruct sFsrIn { float4 mPos : SV_Position; float2 mUv : TEXCOORD0; };\n"
    "float4 EasuPs(sFsrIn i) : SV_Target\n"
    "{\n"
    "    AF3 c;\n"
    "    FsrEasuF(c, AU2(i.mPos.xy), gEasu0, gEasu1, gEasu2, gEasu3);\n"
    "    return float4(saturate(c), gFsrIn.SampleLevel(gFsrSampler, i.mUv, 0).a);\n"
    "}\n"
    "float4 RcasPs(sFsrIn i) : SV_Target\n"
    "{\n"
    "    float4 c;\n"
    "    FsrRcasF(c.r, c.g, c.b, c.a, AU2(i.mPos.xy), AU4(asuint(gRcas.x), 0, 0, 0));\n"
    "    return float4(saturate(c.rgb), c.a);\n"
    "}\n";

const char* GfxFsr1Source()
{
    static char* source;
    if (!source) {
        size_t n = strlen(kHead) + strlen(kFfxA) + strlen(kMiddle) + strlen(kFfxFsr1) + strlen(kTail) + 1;
        source = (char*)malloc(n);
        if (!source)
            return 0;
        strcpy(source, kHead);
        strcat(source, kFfxA);
        strcat(source, kMiddle);
        strcat(source, kFfxFsr1);
        strcat(source, kTail);
    }
    return source;
}

#else

const char* GfxFsr1Source()
{
    return 0;
}

#endif /* HOST_FSR1 */

/** A float's bits. */
static unsigned Bits(float f)
{
    unsigned u;
    memcpy(&u, &f, sizeof u);
    return u;
}

void GfxFsr1Constants(unsigned out[20], float inW, float inH, float outW, float outH, float stops, int rcasW,
                      int rcasH)
{
    // FsrEasuCon(con0..3, viewport = the input's size, input size, output size)
    out[0] = Bits(inW / outW), out[1] = Bits(inH / outH);
    out[2] = Bits(0.5f * inW / outW - 0.5f), out[3] = Bits(0.5f * inH / outH - 0.5f);
    out[4] = Bits(1.0f / inW), out[5] = Bits(1.0f / inH), out[6] = Bits(1.0f / inW), out[7] = Bits(-1.0f / inH);
    out[8] = Bits(-1.0f / inW), out[9] = Bits(2.0f / inH), out[10] = Bits(1.0f / inW), out[11] = Bits(2.0f / inH);
    out[12] = Bits(0.0f / inW), out[13] = Bits(4.0f / inH), out[14] = out[15] = 0;
    // FsrRcasCon: con.x = exp2(-sharpness); the input's last pixel for the edge clamp
    out[16] = Bits(stops < 0.0f ? 0.0f : exp2f(-stops)), out[17] = 0;
    out[18] = Bits((float)(rcasW - 1)), out[19] = Bits((float)(rcasH - 1));
}
