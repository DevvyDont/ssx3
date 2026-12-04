// Host graphics: gfx/console, the developer console's drawing (round C1; notes/port/CONSOLE.md). Never compiled by
// the PS2 build.
//
// The console's state lives in plat/console (../plat/console.h); this draws it over a finished picture, at the
// target's own resolution: a panel over the top 40% (dark, semi-transparent), the scrollback, and the "] " prompt line
// with a blinking cursor. Text is an 8 x 8 bitmap font (font8x8_basic, public domain), scaled by a whole factor to the
// target's height. Nothing is drawn while the console is closed.
// - the D3D11 back end calls GfxConsoleDrawD3D11 in its present, after the picture is in the back buffer (so the
//   console sits over the letterbox too, and SSX3_FRAME_WINDOW's dumps show it);
// - the software back end calls GfxConsoleDrawRgba on its frame before the PNG is written (SSX3_FRAME_DIR).
#ifndef HOST_GFX_CONSOLE_H
#define HOST_GFX_CONSOLE_H

/**
 * Blends the open console over an RGBA8 picture (@p rgba, @p width x @p height, @p pitch bytes per row); the alpha
 * channel is left as it is. Does nothing while the console is closed.
 */
void GfxConsoleDrawRgba(unsigned char* rgba, int width, int height, int pitch);

/** The console font's glyph of character @p ch (8 rows, bit 0 the leftmost pixel), or 0 outside U+0020..U+007E. */
const unsigned char* GfxConsoleGlyph(int ch);

#ifdef _WIN32
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;
/**
 * Draws the open console over render target @p target (@p width x @p height pixels: the back buffer) with @p context.
 * The console is rasterised on the CPU into a texture (only when what it shows changes) and drawn as one alpha-blended
 * quad; the pipeline state it changes is restored. Does nothing while the console is closed.
 */
void GfxConsoleDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                         int width, int height);
#endif

#endif /* HOST_GFX_CONSOLE_H */
