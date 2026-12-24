#include "common.h"
#include "vu0prog.h"
#include "bx/math3d.h"
#include "render/ps2lightman.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "bx/memory.h"
#include "render/lightman.h"
#include "sce/eekernel.h"

#ifdef HOST
extern Vu0PatchVertices gVu0PatchVertices;
#endif /* HOST */

//100%
INCLUDE_ASM("render/vu0prog", vu0_uploadProgramChainA);
#ifdef SKIP_ASM
extern char vu0_programChainA[];

/**
 * Uploads the VU0 microprogram chain at vu0_programChainA through the VIF0 DMA channel and waits for it.
 *
 * Waits for VIF0 DMA (0x10008000) to be idle, starts it in chain mode from vu0_programChainA (CHCR 260), waits again and calls
 * FlushCache(0). Caller: cPS2GraphicsMan_Init.
 */
// PORT: kicks a DMA chain on channel 0 (VIF0) through the PS2 hardware registers at
// 0x10008000 (CHCR), 0x10008020 (QWC) and 0x10008030 (TADR); needs a platform shim.
extern "C" void vu0_uploadProgramChainA(void)
{
    while (*(volatile int*)0x10008000 & 0x100) {
    }
    // ORIGINAL-PTR: the DMA tag address register (D0_TADR) takes the chain's address as a 32-bit word (Sony SDK
    // eeregs.h, DPUT_D0_TADR(u_int)).
    *(volatile int*)0x10008030 = (int)vu0_programChainA;
    *(volatile int*)0x10008020 = 0;
    *(volatile int*)0x10008000 = 260;
    while (*(volatile int*)0x10008000 & 0x100) {
    }
    FlushCache(0);
}
#endif

//100%
INCLUDE_ASM("render/vu0prog", vu0_uploadProgramChainB);
#ifdef SKIP_ASM
extern char vu0_programChainB[];

/**
 * Uploads the VU0 microprogram chain at vu0_programChainB through the VIF0 DMA channel and waits for it.
 *
 * Same sequence as vu0_uploadProgramChainA with the chain at vu0_programChainB. Caller: cPS2GraphicsMan_Init.
 */
// PORT: kicks a DMA chain on channel 0 (VIF0) through the PS2 hardware registers at
// 0x10008000 (CHCR), 0x10008020 (QWC) and 0x10008030 (TADR); needs a platform shim.
extern "C" void vu0_uploadProgramChainB(void)
{
    while (*(volatile int*)0x10008000 & 0x100) {
    }
    // ORIGINAL-PTR: the DMA tag address register (D0_TADR) takes the chain's address as a 32-bit word (Sony SDK
    // eeregs.h, DPUT_D0_TADR(u_int)).
    *(volatile int*)0x10008030 = (int)vu0_programChainB;
    *(volatile int*)0x10008020 = 0;
    *(volatile int*)0x10008000 = 260;
    while (*(volatile int*)0x10008000 & 0x100) {
    }
    FlushCache(0);
}
#endif

//100%
INCLUDE_ASM("render/vu0prog", vu0_runProgramWithMatrices);
#ifdef SKIP_ASM
/**
 * Loads 16 quadwords from @p mats into VU0 registers vf1-vf16 and starts the VU0 microprogram at address 0.
 *
 * @p self is unused. Caller: cAIFwdDiffCache_TesselatePatch.
 *
 * @param mats  16 quadwords (four 4x4 matrices)
 */
// PORT: PS2-only VU0 inline asm (lqc2 x16 into vf1-vf16, then vcallmsr of the
// microprogram at VU0 micro-memory address 0); other builds call Vu0TessellatePatch (include/vu0prog.h).
extern "C" void vu0_runProgramWithMatrices(void* self, const t4Matrix* mats)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf1, 0x0(%0)\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "lqc2      $vf5, 0x40(%0)\n"
        "lqc2      $vf6, 0x50(%0)\n"
        "lqc2      $vf7, 0x60(%0)\n"
        "lqc2      $vf8, 0x70(%0)\n"
        "lqc2      $vf9, 0x80(%0)\n"
        "lqc2      $vf10, 0x90(%0)\n"
        "lqc2      $vf11, 0xA0(%0)\n"
        "lqc2      $vf12, 0xB0(%0)\n"
        "lqc2      $vf13, 0xC0(%0)\n"
        "lqc2      $vf14, 0xD0(%0)\n"
        "lqc2      $vf15, 0xE0(%0)\n"
        "lqc2      $vf16, 0xF0(%0)\n"
        "lui       $2, 0\n"
        "addiu     $2, $2, 0\n"
        "srl       $2, $2, 3\n"
        "ctc2.ni   $2, $vi27\n"
        "vnop\n"
        "vnop\n"
        "vcallmsr  $vi27\n"
        ".set pop\n"
        :
        : "r"(mats)
        : "$2", "memory");
#else
    Vu0TessellatePatch(mats);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("render/vu0prog", vu0_readDataMemory);
#ifdef SKIP_ASM
/**
 * Copies 100 quadwords from VU0 data memory (0x11004200: the patch program's output) to @p dst.
 *
 * @p self is unused. Caller: cAIFwdDiffCache_TesselatePatch.
 *
 * @param dst  the 1600-byte destination
 */
// PORT: reads VU0 data memory through its EE address; other builds read gVu0PatchVertices (include/vu0prog.h).
extern "C" void vu0_readDataMemory(void* self, t4Vector* dst)
{
#if EE_INLINE_ASM
    t4Vector* src = (t4Vector*)0x11004200;
#else
    t4Vector* src = gVu0PatchVertices.vertex;
#endif /* EE_INLINE_ASM */
    int i;
    for (i = 0; i < 10; i++) {
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
        dst[4] = src[4];
        dst[5] = src[5];
        dst[6] = src[6];
        dst[7] = src[7];
        dst[8] = src[8];
        dst[9] = src[9];
        src += 10;
        dst += 10;
    }
}
#endif

//100%
INCLUDE_ASM("render/vu0prog", vu0_waitReadVi1);
#ifdef SKIP_ASM
/**
 * Reads VU0 integer register vi1, waiting for the running microprogram to finish (cfc2.i).
 *
 * Caller: cAIFwdDiffCache_TesselatePatch.
 *
 * @return the value of vi1
 */
// PORT: PS2-only VU0 integer register read (vi1); other builds run each microprogram to its end at once.
extern "C" int vu0_waitReadVi1(void)
{
    int result = 0; // 0 on the host: the patch program leaves vi1 as it was, and the only caller ignores it
#if EE_INLINE_ASM
    __asm__ __volatile__("cfc2.i %0, $vi1" : "=r"(result));
#endif /* EE_INLINE_ASM */
    return result;
}
#endif
