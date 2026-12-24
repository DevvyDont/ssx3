#include "common.h"
#include "minmax.h"
#include "render/bezierman.h"
#include "visualfx/visualeffectsman.h"
#include "render/garbageman.h"
#include "ui/uianimation.h"
#include "ui/uithing.h"   // tARGB
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "render/ps2lightman.h"
#include "render/ps2graphicsman.h"
#include "bx/memory.h"
#include "bx/ps2main.h"

//100%
INCLUDE_ASM("render/ps2dmabuffer", cSinCosTable_cSinCosTable);
#ifdef SKIP_ASM
/**
 * Fills a 640-entry float table with sines: entry i = fSin(i * 2 * pi / 512), so it covers one and a quarter turns.
 *
 * Called from the render unit's static initialiser (__sti__all_in_one_render_cpp).
 *
 * @return @p self (the table)
 */
extern "C" void* cSinCosTable_cSinCosTable(float* self)
{
    int i;
    for (i = 0; i < 640; i++) {
        self[i] = fSin((float)i * 0.012271846f);
    }
    return self;
}
#endif

//100%
INCLUDE_ASM("render/ps2dmabuffer", vifPacket_openUnpack);
#ifdef SKIP_ASM
/**
 * Opens a VIF unpack block in a packet builder: records the unpack settings and reserves one quadword for the STCYCL
 * and UNPACK codes that vifPacket_closeUnpack writes when the block is closed.
 *
 * Stores the current write position as the block start (+0x8), @p cycleLength at +0x18, @p writeLength at +0x1C,
 * @p unpackMode at +0x20, @p vuAddr at +0x24 and whether @p vuAddr is nonzero at +0x28 (the UNPACK's FLG bit), sets the
 * open flag at +0x2C and advances the write position (+0x0) by 0x10.
 *
 * @param packet  the packet builder
 * @param writeLength  the STCYCL write length (WL)
 * @param cycleLength  the STCYCL cycle length (CL)
 * @param unpackMode  the UNPACK format (vn/vl bits, 0-15)
 * @param vuAddr  the VU memory address to unpack to
 */
extern "C" void vifPacket_openUnpack(void *packet, int writeLength, int cycleLength, int unpackMode, int vuAddr) {
    int cur = *(int *)packet;
    *(int *)((char*)packet + 0x8) = cur;
    *(int *)((char*)packet + 0x2C) = 1;
    *(int *)((char*)packet + 0x18) = cycleLength;
    *(int *)((char*)packet + 0x24) = vuAddr;
    *(int *)((char*)packet + 0x1C) = writeLength;
    *(int *)((char*)packet + 0x20) = unpackMode;
    *(int *)((char*)packet + 0x28) = vuAddr != 0;
    *(int *)packet = cur + 0x10;
}
#endif
//100%
INCLUDE_ASM("render/ps2dmabuffer", vifPacket_closeUnpack);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sFontPkt_2E98 {
    char* cur;       // 0x00
    int pad04;
    char* start;     // 0x08
    int pad0C[3];
    int w;           // 0x18
    int h;           // 0x1C
    int mode;        // 0x20
    int flagY;       // 0x24
    int flagX;       // 0x28
    int done;        // 0x2C
};

static inline int64_t packWord_2E98(int y, int n, int x, int mode, int mask)
{
    return (int64_t)(y | ((n << 16) | (x ? mask : 0)) | ((mode | 0x60) << 24)) << 32;
}

/**
 * Closes the VIF unpack block opened by vifPacket_openUnpack: writes its STCYCL and UNPACK codes at the block start.
 *
 * With a negative @p count the element count comes from the bytes written since the block start (minus the 16-byte
 * header) divided by the element size of the unpack mode (eVIFUnpackFormat: 12, 6, 3, 16, 8, 4 or 2 bytes;
 * kVIF_UNPACK_S_8 counts bytes), then scaled by max(CL, WL) / min(CL, WL). The STCYCL word is CL | WL << 8 and the
 * UNPACK word carries the VU address, the count (low 8 bits), the FLG bit when the address was nonzero and the mode.
 * Clears the open flag.
 *
 * @param count  the number of elements, or negative to compute it
 */
extern "C" void vifPacket_closeUnpack(sFontPkt_2E98* self, int count)
{
    int n;
    int requested = count;
    if (requested < 0) {
        n = self->cur - self->start - 16;
        switch (self->mode) {
        case kVIF_UNPACK_V3_32:
            n /= 12;
            break;
        case kVIF_UNPACK_V3_16:
            n /= 6;
            break;
        case kVIF_UNPACK_V3_8:
            n /= 3;
            break;
        case kVIF_UNPACK_V4_32:
            n /= 16;
            break;
        case kVIF_UNPACK_V2_32:
        case kVIF_UNPACK_V4_16:
            n /= 8;
            break;
        case kVIF_UNPACK_S_32:
        case kVIF_UNPACK_V2_16:
        case kVIF_UNPACK_V4_8:
            n /= 4;
            break;
        case kVIF_UNPACK_S_16:
        case kVIF_UNPACK_V2_8:
        case kVIF_UNPACK_V4_5:
            n /= 2;
            break;
        }
        n = n / MinOf(self->w, self->h) * MaxOf(self->w, self->h);
    } else {
        n = requested;
    }
    n &= 0xFF;
    self->done = 0;
    *(int64_t*)self->start = (int64_t)(self->w | (self->h << 8) | 0x1000000) << 32;
    int64_t* unpackWord = (int64_t*)(self->start + 8);
    *unpackWord = packWord_2E98(self->flagY, n, self->flagX, self->mode, 0x8000);
}
#endif
//100%
INCLUDE_ASM("render/ps2dmabuffer", func_00393008);
#ifdef SKIP_ASM
/**
 * Returns @p self unchanged, ignoring any further arguments (a variadic no-op).
 *
 * @return @p self
 */
extern "C" void* func_00393008(void* self, ...)
{
    return self;
}
#endif
