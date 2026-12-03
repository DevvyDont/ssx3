// Host platform layer: plat/gfx scaffolding, the libgraph / libdma / libdev calls of cPS2GraphicsMan's setup.
//
// While cPS2GraphicsMan runs headless on the host (notes/port/BOOT.md), its SDK calls act on the trapped registers
// of hwmap.c / eedevices.c: a DMA channel is its register block, every transfer completes at once, and the paths are
// always idle. Nothing reaches a GS. TODO(plat/gfx): the renderer seam (cGraphicsMan) replaces these users.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "hwmap.h"
#include "hostlog.h"

/** libgraph's state block (sceGsGParam): interlace, video mode, field / frame, GS revision, vsync callback slot. */
typedef struct GsGParam {
    short interMode;
    short outMode;
    short ffMode;
    unsigned short version;
    int vsyncCallback;
    int vsyncHandler;
} GsGParam;

static GsGParam gGsParam;

static const unsigned int kDmaChannel[10] = {
    0x10008000u, 0x10009000u, 0x1000A000u, 0x1000B000u, 0x1000B400u,
    0x1000C000u, 0x1000C400u, 0x1000C800u, 0x1000D000u, 0x1000D400u,
};

/** sceDmaGetChan(n): channel n's register block (sceDmaChan*), as an int like the SDK's; 0 past channel 9. */
int sceDmaGetChan(unsigned int n)
{
    return n < 10 ? (int)kDmaChannel[n] : 0;
}

/** sceDmaReset(enable): clears D_STAT (status and masks); enables the DMAC when @p enable is 1; returns D_CTRL.DMAE. */
int sceDmaReset(int enable)
{
    int was = (int)(HwRead32(0x1000E000u) & 1);
    HwWrite32(0x1000E010u, 0);
    if (enable == 1)
        HwWrite32(0x1000E000u, HwRead32(0x1000E000u) | 1);
    return was;
}

/** sceDevVif0Reset / sceDevVu0Reset / sceDevVu1Reset: there is no VIF or VU behind the registers. */
void sceDevVif0Reset(void)
{
}

void sceDevVu0Reset(void)
{
}

void sceDevVu1Reset(void)
{
}

/** sceGsResetPath: resets VIF1, GIF and VU1 paths: nothing to reset. */
void sceGsResetPath(void)
{
}

/** sceGsGetGParam: libgraph's state block. */
GsGParam* sceGsGetGParam(void)
{
    return &gGsParam;
}

/** sceGsResetGraph(mode, interlace, videoMode, frameMode): records the display mode (modes 0, 5); 1 is a flush. */
void sceGsResetGraph(int mode, int interlace, int videoMode, int frameMode)
{
    if (mode != 0 && mode != 5)
        return;
    gGsParam.interMode = (short)interlace;
    gGsParam.outMode = (short)videoMode;
    gGsParam.ffMode = frameMode != 0;
    gGsParam.version = (unsigned short)((HwRead32(0x12001000u) >> 16) & 0xFF);
    HostLog("gfx", "sceGsResetGraph(%d): interlace %d, video mode 0x%X, %s mode", mode, interlace, videoMode,
            frameMode ? "frame" : "field");
}

/** sceGsSyncPath(mode, timeout): waits for VIF1 / GIF / VU1 to go idle: they always are. */
int sceGsSyncPath(int mode, unsigned short timeout)
{
    (void)mode;
    (void)timeout;
    return 0;
}
