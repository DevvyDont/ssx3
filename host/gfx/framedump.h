// Host platform layer: plat/gfx, image file output for frame dumps and the decoder test. Never compiled by the PS2
// build. Portable C stdio only (it also builds for i686-w64-mingw32).
#ifndef HOST_GFX_FRAMEDUMP_H
#define HOST_GFX_FRAMEDUMP_H

/**
 * Writes @p rgba (@p width x @p height, bytes R, G, B, A, @p stride bytes per row) as a PNG: 8-bit RGBA, filter 0,
 * zlib "stored" blocks (no compression library). @p opaque writes A = 255 everywhere (a frame's alpha is the GS
 * destination alpha, not coverage).
 * @return 1, or 0 when the file cannot be written
 */
int GfxWritePng(const char* path, int width, int height, const unsigned char* rgba, int stride, int opaque);

#endif /* HOST_GFX_FRAMEDUMP_H */
