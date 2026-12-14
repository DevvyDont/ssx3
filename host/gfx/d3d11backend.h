// Host platform layer: plat/gfx, the D3D11 back end (docs/port/PORT_LAYER.md P3). Never compiled by the PS2 build.
// No game headers and no Windows headers here: cPCGraphicsMan includes this next to the game's.
//
// cGfxD3D11Backend (d3d11backend.cpp, Windows only) draws each frame's sGfxDrawList with Direct3D 11 into a 640 x 448
// RGBA16 target that stands for the GS frame buffer, then shows it in the game window (plat/window: SDL3), scaled to
// the window at 4:3 and letterboxed, through the display copy's colour multiplier (sGfxDrawList::mPresent). One
// present per game frame (EndFrame), vsync on: the game paces itself on the EE kernel's 59.94 Hz virtual vblank
// (cPS2ExecutionMan::wait), so on a 60 Hz display Present seldom waits. The GS semantics follow the software back end
// (swbackend.cpp):
//   - vertices: on the GS's 1/16-pixel grid and shifted by half a pixel (the GS samples pixel (i, j) at (i, j), D3D
//     at the centre); depth is 1 - z / w, the GS's own sense (1 near, 0 far: reversed Z in D32_FLOAT, cleared to 0),
//     so the GS's tests map directly (GEQUAL is GREATER_EQUAL);
//   - terrain patches (round S2): their grids in one dynamic buffer per frame, one DrawIndexed each through
//     TerrainVs / TerrainPs (base x lightmap, GfxTerrainShade's maths), the record's view in a constant buffer;
//   - the pixel shader does the texture function (TFX, 0x80 = 1.0, integer >> 7 steps) and the alpha test with the
//     GS's AFAIL modes: a draw whose failing pixels still write something is drawn twice, the second time with the
//     test inverted and the AFAIL write masks;
//   - the ALPHA equation ((A - B) * C >> 7) + D maps to a D3D11 blend state. The frame's alpha channel holds A / 128
//     (clamped to 1), so the As / Ad / FIX factors are the GS's for A <= 0x80; RGB saturates like COLCLAMP. The GS
//     truncates each blend to a byte: the frame keeps 16 bits per channel, the shader lowers each blended result by
//     0.499 / 255, and the final pass rounds, so one blend over the frame gives the GS's byte exactly and a stack of
//     them is off by less than one. Measured 2026-12-03 (RTX 5080; a probe blending every Cs 0..255, As 0..128 over
//     eight Cd values with (Cs - Cd) * As + Cd): an RGBA8 target is off by one from the rounded exact value for 5-13%
//     of the inputs whatever the bias (17,000 of 33,000 off from the GS's floor without one); RGBA16 then floor
//     matches the GS for all of them. The title against the software back end (same draw lists, 22 frames): mean
//     absolute difference R / G / B 0.50 / 0.94 / 0.52 with RGBA8, 0.16 / 0.17 / 0.18 now, never more than 4;
//   - the display copy's multiplier and the window scale are the final pass.
// Shaders are HLSL compiled at start-up with d3dcompiler_47.dll (a Windows system DLL, linked: round DF).
//
// SSX3_FRAME_DIR / SSX3_FRAME_EVERY dump frames as the software back end does (frame_NNNNNN.png, 640 x 448, after the
// display multiplier), read back from the GPU; SSX3_FRAME_DIR_SW=dir2 has the software back end rasterize the same
// frames from the same draw lists into dir2 (cGfxTeeBackend), for exact comparisons; SSX3_FRAME_WINDOW=1 also writes
// the back buffer as presented (window_NNNNNN.png: window size, letterboxed). SSX3_D3D11_WARP=1 uses the WARP
// software device. SSX3_GFX_STATS=1 logs the frame rate and the time spent in Present every 600 frames.
#ifndef HOST_GFX_D3D11BACKEND_H
#define HOST_GFX_D3D11BACKEND_H

#include "gfxdraw.h"

/**
 * Starts SDL's video and creates the D3D11 back end on the calling thread (the game's main thread: the window opens
 * there at the first present, and EndFrame pumps its events).
 * @return the back end, or 0 when SDL, the device or the shader compiler is unavailable (the caller falls back to the
 * software back end); always 0 on hosts other than Windows
 */
cGfxBackend* GfxCreateD3D11Backend();

#endif /* HOST_GFX_D3D11BACKEND_H */
