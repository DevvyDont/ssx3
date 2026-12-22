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

/*
 * Round TH (docs/tracks/THUMBNAILS.md): one frame's picture for the game itself, as SSX3_FRAME_DIR would dump it (the
 * frame target after the display multiplier, before pc/ui, the console and the overlays), for the thumbnail cameras
 * (pc/tracks/thumbs.cpp). The game thread asks; the back end that draws the frame (D3D11 or the software one) puts
 * the frame's pixels; the game thread takes them a frame or two later. Any thread (a lock).
 */
#ifdef __cplusplus
extern "C" {
#endif
/** Asks for the next drawn frame's picture (a picture not taken yet is dropped). */
void GfxCaptureRequest(void);
/** Back ends, at the frame's end: 1 while a request waits for a frame. */
int GfxCaptureWanted(void);
/** Back ends: the frame's picture (@p rgba R, G, B, A, @p stride bytes a row), copied; A becomes 255. */
void GfxCapturePut(const unsigned char* rgba, int width, int height, int stride);
/** Game thread: the picture put since the request (malloc'd RGBA, @p width x @p height; the caller frees), or 0. */
unsigned char* GfxCaptureTake(int* width, int* height);
/** Round K15 (pc/testctl.cpp's shot; SSX3_FRAME_DIR set): the next frame drawn is dumped too, named in the log ("shot
 *  NAME: frame N"). Any thread. */
void GfxShotAsk(const char* name);
/** Back ends: 1 when frame @p frame is the one a shot asked for (the same answer all through that frame). */
int GfxShotWanted(int frame);
#ifdef __cplusplus
}
#endif

#endif /* HOST_GFX_FRAMEDUMP_H */
