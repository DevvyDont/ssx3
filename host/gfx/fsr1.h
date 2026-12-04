// Host platform layer: plat/gfx, AMD FidelityFX Super Resolution 1 (EASU, RCAS) for the D3D11 back end (round D2,
// notes/port/AA.md). Never compiled by the PS2 build. No Windows headers here.
//
// The shaders are AMD's (ffx_a.h, ffx_fsr1.h: FidelityFX-FSR v1.0.2, MIT; tools/port/fetch_deps.sh fetches them into
// refs/toolchains/fsr1, never into git) compiled in at build time (#embed, HOST_FSR1), with our entry points:
//   EasuPs   the render-size picture (t0) to the output's size: FSR 1's upscaler (cFsr b9: gEasu0..3)
//   RcasPs   sharpening at one size (t0): FSR 1's RCAS (gRcas.x: exp2(-stops); 0 stops is the strongest)
// Both keep the picture's alpha (the 2D after the resolve blends with it). Without HOST_FSR1 (a build without the
// headers) GfxFsr1Source returns 0 and FSR 1 / sharpening are unavailable.
#ifndef HOST_GFX_FSR1_H
#define HOST_GFX_FSR1_H

/** The HLSL of EasuPs / RcasPs (ps_5_0), or 0 when the build has no FSR 1 headers. */
const char* GfxFsr1Source();

/**
 * cFsr's contents (16 uints, then 4 floats as uints: 80 bytes) for EASU from @p inW x @p inH (the whole input) to
 * @p outW x @p outH, and RCAS at @p stops (0 strongest, 1 half as strong ...; negative: no RCAS) over an input of
 * @p rcasW x @p rcasH. FsrEasuCon's and FsrRcasCon's maths (ffx_fsr1.h).
 */
void GfxFsr1Constants(unsigned out[20], float inW, float inH, float outW, float outH, float stops, int rcasW,
                      int rcasH);

#endif /* HOST_GFX_FSR1_H */
