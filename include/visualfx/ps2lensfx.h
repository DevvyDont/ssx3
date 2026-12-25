#ifndef VISUALFX_PS2LENSFX_H
#define VISUALFX_PS2LENSFX_H
#pragma interface

// cPS2LensFxMan: the PS2 lens-flare manager. It adds the halo visibility test cLensFxMan leaves pure virtual
// (sampleZBuffer, slot 4): read a halo's depth-buffer rectangle back from the GS and count the samples in front of it.
// EA's source: d:/ssx/code/source/visualfx/ps2lensfx.cpp (preview assert strings); retail code: cLensFxMan_construct,
// cPS2LensFxMan_cPS2LensFxMan, _$_13cPS2LensFxMan and cPS2LensFxMan_sampleZBuffer in the visualfx/ps2lensfx
// splat unit (0x2EC3E0 ... 0x2EC9D0). On Tour (a PSP build) has cPSPLensFxMan instead, with no data of its own.
//
// Size 0x6820: [R] cLensFxMan_construct: cMemMan_alloc(0x6820, "LensFX") + cPS2LensFxMan_cPS2LensFxMan; the last
// region (the read-back buffer at 0x6510) runs to the end.
// Base: cLensFxMan (visualfx/lensfx.h, 0x64A0, vptr at 0x649C). The ctor runs cLensFxMan_cLensFxMan and stores
// cPS2LensFxMan_vtbl (0x00487F00, 4 slots: 1 dtor _$_13cPS2LensFxMan, 2 cLensFxMan_beginDrawFrame,
// 3 cLensFxMan_endDrawFrame, 4 cPS2LensFxMan_sampleZBuffer); the dtor stores it again and tail-calls
// _$_10cLensFxMan.
//
// A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table).
// Evidence tags: [R] retail constructor / destructor / allocation; [U] how retail code uses the field
// (cPS2LensFxMan_sampleZBuffer); [O] SSX On Tour's DWARF (for the cLensFxMan base, see
// visualfx/lensfx.h); [P] the preview's cLensFxMan accessors (base fields).

#include "common.h"
#include "layout.h"
#include "vtable.h"
#include "visualfx/lensfx.h"

struct tRect;
struct tARGB;

struct cPS2LensFxMan : cLensFxMan {
    // inherited from cLensFxMan (0x0000-0x649F): mViewInfo, mNumHalo, mLightHalo, mSunHalo, mNumViews, mbLocked, the
    // vptr (0x649C: [R] cPS2LensFxMan_vtbl, stored by cPS2LensFxMan_cPS2LensFxMan and the dtor)
    ulong mFinishPacket[4]; // 0x64A0 [U] sampleZBuffer builds a 2-qword GIF packet here (GIFtag NLOOP 1, EOP,
                                    //       A+D; then FINISH = 0) and sends it with dma_sendGifNormal(this+0x64A0, 2, 6)
                                    //       before the read-back (EE long = 8 bytes)
    ulong mTransferPacket[10]; // 0x64C0 [U] sampleZBuffer's 5-qword GIF packet (GIFtag NLOOP 4, EOP, A+D;
                                    //       BITBLTBUF 0x50 built from the graphics manager's current buffer, TRXPOS
                                    //       0x51 / TRXREG 0x52 from the halo's mZSRect, TRXDIR 0x53 = 1, local ->
                                    //       host); sent with dma_sendGifNormal(this+0x64C0, 5, 6)
    unsigned char mZBuffer[0x310];  // 0x6510 [U] sampleZBuffer points VIF1 DMA (D1_MADR) here and reads the
                                    //       rectangle's 24-bit z samples back (3 bytes each; at most 16 x 16 = 0x300
                                    //       bytes are used), then counts those at or below the halo's mZDist

    cPS2LensFxMan() __asm__("cPS2LensFxMan_cPS2LensFxMan");

    // The cLensFxMan virtuals it overrides (cPS2LensFxMan_vtbl slots 1 and 4).
    virtual ~cPS2LensFxMan();
    virtual int sampleZBuffer(cHalo* halo, float* visibility) __asm__("cPS2LensFxMan_sampleZBuffer");
};

CHECK_OFFSET(cPS2LensFxMan, mFinishPacket, 0x64A0);
CHECK_OFFSET(cPS2LensFxMan, mTransferPacket, 0x64C0);
CHECK_OFFSET(cPS2LensFxMan, mZBuffer, 0x6510);
CHECK_SIZE(cPS2LensFxMan, 0x6820);
RETAIL_VTABLE_ALIAS("_vt$13cPS2LensFxMan", "cPS2LensFxMan_vtbl")

extern float gUEnd;
extern float gUStart;
extern float gUWidth;
extern float gVEnd;
extern float gVHeight;
extern float gVStart;

extern "C" void FigureOutTransitionUVs();
// A flat rectangle: its place on the screen (0..640 by 0..480), the part of the texture on it, its colour and depth.
void drawRect(const tRect& pos, const tRect& uv, const tARGB& colour, float z) __asm__("func_002EB938");

#endif /* VISUALFX_PS2LENSFX_H */
