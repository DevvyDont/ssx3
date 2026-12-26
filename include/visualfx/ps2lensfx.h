#ifndef VISUALFX_PS2LENSFX_H
#define VISUALFX_PS2LENSFX_H
#pragma interface

// cPS2LensFxMan: how much of a halo can be seen, by the PS2's depth buffer (visualfx/lensfx.h). docs/classes/lensfx.md
// says where the names and offsets come from.

#include "common.h"
#include "layout.h"
#include "vtable.h"
#include "visualfx/lensfx.h"

struct tRect;
struct tARGB;

struct cPS2LensFxMan : cLensFxMan {
    ulong mFinishPacket[4]; // 0x64A0 makes the GS say when it is done
    ulong mTransferPacket[10]; // 0x64C0 makes it send the depth
    unsigned char mZBuffer[0x310];  // 0x6510 the depth that was read back: three bytes a point

    cPS2LensFxMan();

    // The cLensFxMan virtuals it overrides (cPS2LensFxMan_vtbl slots 1 and 4).
    virtual ~cPS2LensFxMan();
    virtual int sampleZBuffer(cHalo* halo, float* visibility);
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

// A flat rectangle: its place on the screen (0..640 by 0..480), the part of the texture on it, its colour and depth.
void drawRect(const tRect& pos, const tRect& uv, const tARGB& colour, float z);

#endif /* VISUALFX_PS2LENSFX_H */
