// Host graphics: gfx/perfoverlay, the performance overlay (round P1; docs/port/TELEMETRY.md). Never compiled by the
// PS2 build.
//
// One thin row at the window's top-left corner: a small dark translucent box per metric (FPS, CPU TIME, TICK TIME,
// GPU TIME, INPUT LATENCY, ...: plat/perf's view, settings perf_overlay_items), a caps label and a right-aligned value
// in fixed-width digit cells, so the boxes never change size. Sized with the window's height (24 px boxes at 1080) and
// pixel-snapped. In an online race the network's boxes (PING, LOSS, ...) follow on the same line, and round VS's BUILD
// box (the version, hostlog.h HostBuildLabel) ends it; a box that would cross the window's right edge starts a second
// line (round N3G). The text is drawn on the CPU, only when the values
// change (twice a second): with a Windows font (Bahnschrift SemiBold, else Segoe UI Semibold, through GDI) on
// Windows, the console's 8 x 8 font elsewhere.
// - the D3D11 back end draws it in its present after the picture, before the dev console (gfx/screenpanel);
// - the software back end blends it over its dumped frames.
// The D3D11 back end's GPU timestamps (GPU TIME) live here too.
#ifndef HOST_GFX_PERFOVERLAY_H
#define HOST_GFX_PERFOVERLAY_H

/** Blends the overlay over an RGBA8 picture (@p rgba, @p width x @p height, @p pitch bytes per row) while it is on. */
void GfxPerfOverlayDrawRgba(unsigned char* rgba, int width, int height, int pitch);

#ifdef _WIN32
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;

/** Draws the overlay at the top-left of render target @p target (@p width x @p height: the back buffer) while it is
 *  on; its CPU cost goes to plat/perf (PlatPerfOverlayCost). */
void GfxPerfOverlayDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                             int width, int height);

/**
 * GPU TIME: a timestamp before the picture's first command (the back end's BeginFrame). Pictures are timed with a
 * ring of query sets read back a few pictures later without a stall (a picture is not timed while its slot is still
 * in flight). Only while PlatPerfWantGpu.
 */
void GfxPerfGpuBegin(ID3D11Device* device, ID3D11DeviceContext* context);
/** GPU TIME: a timestamp after the picture's last command, before the swap chain's Present. */
void GfxPerfGpuEnd(ID3D11DeviceContext* context);
#endif

#endif /* HOST_GFX_PERFOVERLAY_H */
