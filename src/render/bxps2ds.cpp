#include "common.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "ai/rider.h"
#include "ui/uithing.h"
#include "bx/appman.h"
#include "render/bxps2deferman.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animcombonode.h"
#include "object/transformmodifier.h"
#include "object/splinemodifier.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "bx/memory.h"
#include "render/bxps2ds.h"
#include "render/lightman.h"

//100%
INCLUDE_ASM("render/bxps2ds", gsPacket_addScissor);
#ifdef SKIP_ASM
struct sGifPacket {
    int qwc;        // 0x0
    ulong* cur;     // 0x4
};

/**
 * Appends SCISSOR_1 and SCISSOR_2 GS register writes (A+D pairs) for the same rectangle to a packet.
 *
 * Both get x .. x + w - 1 and y .. y + height - 1; the packet advances by four 64-bit words and its count by 2.
 *
 * @param pkt  packet being built
 * @param x  left edge
 * @param w  width
 * @param y  top edge
 * @param height  height
 */
// PORT: 64-bit GS register writes (ulong).
extern "C" void gsPacket_addScissor(sGifPacket* pkt, int x, int w, int y, int height)
{
    ulong scissor = (ulong)x | ((ulong)(x + (w - 1)) << 16) | ((ulong)y << 32) | ((ulong)(y + (height - 1)) << 48);
    pkt->cur[0] = scissor;
    pkt->cur[1] = 0x40;
    pkt->cur[2] = scissor;
    pkt->cur[3] = 65;
    pkt->cur += 4;
    pkt->qwc += 2;
}
#endif

//100%
INCLUDE_ASM("render/bxps2ds", gsPacket_addTexFlush);
#ifdef SKIP_ASM
struct sPair64 {
    int64_t a;
    int64_t b;
};

/**
 * Appends a TEXFLUSH GS register write (A+D pair, register 0x3F, data 0) to a packet and counts it.
 */
extern "C" void gsPacket_addTexFlush(void* self)
{
    sPair64*& cur = *(sPair64**)((char*)self + 0x4);
    cur->a = 0;
    cur->b = 0x3F;
    cur = cur + 1;
    *(int*)((char*)self + 0x0) += 1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2ds", gsPacket_addAlpha);
#ifdef SKIP_ASM
/**
 * Appends an ALPHA blend register write (A+D pair) for a blend mode to a packet.
 *
 * Context 1 selects ALPHA_2 (0x43), anything else ALPHA_1 (0x42). Each mode has a fixed register value; modes 11-14 put
 * fix in the FIX field and mode 2 uses FIX 0x80.
 *
 * Quirk: modes 15 and 18-20 (and any value not listed) leave the data word as it was, but the entry is still added and
 * counted.
 *
 * @param pkt  packet being built
 * @param mode  blend mode
 * @param fix  fixed alpha for modes 11-14
 * @param ctx  GS context (0 or 1)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: 64-bit GS register writes (ulong).
// Emits one GS ALPHA register write (0x42 for context 1, 0x43 for context 2) for the given blend mode.
extern "C" void gsPacket_addAlpha(sGifPacket* pkt, int mode, int fix, int ctx)
{
    switch (ctx) {
    case 0:
        pkt->cur[1] = 66;
        break;
    case 1:
        pkt->cur[1] = 67;
        break;
    default:
        pkt->cur[1] = 66;
        break;
    }
    switch (mode) {
    case 0: pkt->cur[0] = 170; break;
    case 1: pkt->cur[0] = 42; break;
    case 5: pkt->cur[0] = 68; break;
    case 6: pkt->cur[0] = 70; break;
    case 7: pkt->cur[0] = 72; break;
    case 8: pkt->cur[0] = 129; break;
    case 9: pkt->cur[0] = 66; break;
    case 4: pkt->cur[0] = 137; break;
    case 3: pkt->cur[0] = 106; break;
    case 11: pkt->cur[0] = ((ulong)fix << 32) | 0x64; break;
    case 12: pkt->cur[0] = ((ulong)fix << 32) | 0x68; break;
    case 13:
    case 14: pkt->cur[0] = ((ulong)fix << 32) | 0x88; break;
    case 2: pkt->cur[0] = ((ulong)0x80 << 32) | 0x68; break;
    case 16: pkt->cur[0] = 152; break;
    case 17: pkt->cur[0] = 88; break;
    case 10:
    case 21: pkt->cur[0] = 73; break;
    case 15:
    case 18:
    case 19:
    case 20:
        break;
    }
    pkt->cur += 2;
    pkt->qwc++;
}
#endif

//100%
INCLUDE_ASM("render/bxps2ds", gsPacket_addClamp);
#ifdef SKIP_ASM
/**
 * Appends a CLAMP register write (A+D pair) for a texture wrap mode to a packet.
 *
 * Context 1 selects CLAMP_2 (9), anything else CLAMP_1 (8). Mode 3 clamps both axes (5), mode 1 clamps T only (4), mode
 * 2 clamps S only (1), anything else repeats both (0).
 *
 * @param pkt  packet being built
 * @param mode  wrap mode
 * @param ctx  GS context (0 or 1)
 */
// PORT: 64-bit GS register writes (ulong).
extern "C" void gsPacket_addClamp(sGifPacket* pkt, int mode, int ctx)
{
    ulong reg;
    switch (ctx) {
    case 0:
        reg = 8;
        break;
    case 1:
        reg = 9;
        break;
    default:
        reg = 8;
        break;
    }
    switch (mode) {
    case 3:
        pkt->cur[0] = 5;
        break;
    case 1:
        pkt->cur[0] = 4;
        break;
    case 2:
        pkt->cur[0] = 1;
        break;
    default:
        pkt->cur[0] = 0;
        break;
    }
    pkt->cur[1] = reg;
    pkt->cur += 2;
    pkt->qwc++;
}
#endif

//100%
INCLUDE_ASM("render/bxps2ds", gsPacket_addZBuf);
#ifdef SKIP_ASM
/**
 * Appends a ZBUF register write (A+D pair) to a packet.
 *
 * Context 1 selects ZBUF_2 (0x4F), anything else ZBUF_1 (0x4E). The value holds zbp, the Z format (psm - 0x30) at bit
 * 24 and ZMSK (bit 32) when zmsk is 1.
 *
 * @param pkt  packet being built
 * @param zbp  Z buffer base pointer
 * @param psm  Z pixel format (0x30-0x3A)
 * @param zmsk  1 to mask Z writes
 * @param ctx  GS context (0 or 1)
 */
// PORT: 64-bit GS register writes (ulong).
extern "C" void gsPacket_addZBuf(sGifPacket* pkt, unsigned int zbp, unsigned int psm, int zmsk, int ctx)
{
    ulong reg;
    switch (ctx) {
    case 0:
        reg = 78;
        break;
    case 1:
        reg = 79;
        break;
    default:
        reg = 78;
        break;
    }
    pkt->cur[0] = (ulong)zbp | ((ulong)(psm - 0x30) << 24) | ((zmsk == 1) ? ((ulong)1 << 32) : 0);
    pkt->cur[1] = reg;
    pkt->cur += 2;
    pkt->qwc++;
}
#endif

//100%
INCLUDE_ASM("render/bxps2ds", gsPacket_addTest);
#ifdef SKIP_ASM
struct sRmGsPacket {
    int count;      // 0x0
    ulong* ptr;     // 0x4
};

/**
 * Appends a TEST register write (A+D pair) for an alpha and depth test to a packet.
 *
 * Context 1 selects TEST_2 (0x48), anything else TEST_1 (0x47). Alpha test is on with ATST ALWAYS for atest 0/1 (and
 * unknown values), LESS for 2 and GREATER for 3, reference aref, AFAIL 1 (keep frame buffer only); depth test is on
 * with ZTST GEQUAL for ztest 1, GREATER for 0 and ALWAYS otherwise.
 *
 * @param pkt  packet being built
 * @param ztest  depth test mode
 * @param atest  alpha test mode
 * @param aref  alpha reference
 * @param ctx  GS context (0 or 1)
 */
extern "C" void gsPacket_addTest(sRmGsPacket* pkt, int ztest, int atest, unsigned int aref, int ctx)
{
    ulong reg;
    int atst;
    int ztst;

    switch (ctx) {
    case 0:
        reg = 71;
        break;
    case 1:
        reg = 72;
        break;
    default:
        reg = 71;
        break;
    }

    switch (atest) {
    case 0:
    case 1:
        atst = 1;
        break;
    case 2:
        atst = 2;
        break;
    case 3:
        atst = 6;
        break;
    default:
        atst = 1;
        break;
    }

    ztst = 1;
    switch (ztest) {
    case 1:
        ztst = 2;
        break;
    case 0:
        ztst = 3;
        break;
    case 2:
        break;
    }

    pkt->ptr[0] = (ulong)1 | ((ulong)atst << 1) | ((ulong)aref << 4) | ((ulong)1 << 12)
                | ((ulong)0 << 14) | ((ulong)0 << 15) | ((ulong)1 << 16) | ((ulong)ztst << 17);
    pkt->ptr[1] = reg;
    pkt->ptr += 2;
    pkt->count++;
}
#endif

//100%
INCLUDE_ASM("render/bxps2ds", gsPacket_writeHeader);
#ifdef SKIP_ASM
struct sRmPkt27A8 {
    int count;      // 0x0
    ulong* cur;     // 0x4
    ulong* base;    // 0x8
};

/**
 * Writes the DMA/VIF/GIF header in front of a block of count A+D register writes; does nothing when count is 0.
 *
 * The header is six 64-bit words: a DMA tag for count + 2 quadwords, a VIF NOP, a VIF DIRECT of count + 1 quadwords
 * (mode 2: an UNPACK V4-32 to VU1 address 0x3F2 instead) and a GIF tag (NLOOP count, EOP, one A+D register). Mode 0
 * builds it at gsPacket_headerBuffer with a RET tag and appends a CALL to gsPacket_headerBuffer at *pp; modes 1 and 2 write it at the packet
 * base with a CNT tag after handing the packet's current end back through *pp.
 *
 * @param pp  the caller's DMA chain cursor
 * @param mode  0, 1 or 2 as above
 */
// PORT: 64-bit DMA/VIF/GIF tag writes (ulong) and addresses held in int.
extern "C" void gsPacket_writeHeader(sRmPkt27A8* self, ulong** pp, int mode)
{
    if (self->count == 0) {
        return;
    }
    switch (mode) {
    case 0:
        self->cur = gsPacket_headerBuffer;
        self->cur[0] = (self->count + 2) | 0x60000000;
        self->cur[1] = 0;
        self->cur[2] = 0;
        self->cur[3] = (ulong)(unsigned int)((self->count + 1) | 0x50000000) << 32;
        self->cur[4] = (ulong)(self->count | 0x8000) | ((ulong)1 << 60);
        self->cur[5] = 0xE;
        self->cur += 6;
        (*pp)[0] = ((ulong)(unsigned int)gsPacket_headerBuffer << 32) | 0x50000000;
        (*pp)[1] = 0;
        *pp += 2;
        break;
    case 1:
        *pp = self->cur;
        self->cur = self->base;
        self->cur[0] = (self->count + 2) | 0x10000000;
        self->cur[1] = 0;
        self->cur[2] = 0;
        self->cur[3] = (ulong)(unsigned int)((self->count + 1) | 0x50000000) << 32;
        self->cur[4] = (ulong)(self->count | 0x8000) | ((ulong)1 << 60);
        self->cur[5] = 0xE;
        self->cur += 6;
        break;
    case 2:
        *pp = self->cur;
        self->cur = self->base;
        self->cur[0] = (self->count + 2) | 0x10000000;
        self->cur[1] = 0;
        self->cur[2] = 0;
        self->cur[3] = (ulong)(unsigned int)(((self->count + 1) << 16) | 0x6C0003F2) << 32;
        self->cur[4] = (ulong)(self->count | 0x8000) | ((ulong)1 << 60);
        self->cur[5] = 0xE;
        self->cur += 6;
        break;
    }
}
#endif
