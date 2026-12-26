#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/shape.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"
#include "ealib/pathlib.h"
#include "ealib/threads.h"
#include "ealib/timer.h"
#include "libc.h"
#include "sce/eekernel.h"
#include "sce/sifdev.h"
#include "fakematch.h"

#ifdef SKIP_ASM
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void SNDSYSI_variabletimerservice(void);
void SNDSYSI_timerservice(unsigned timerHertz);
extern int SNDPLATFORM_memlargestunused(int);
void SNDVOICEI_free(int i, unsigned char iopCpuVoices);
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setVu0MacFlags);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 FPU-flag probe: builds two float4s from flag bits and multiplies them on VU0.
/**
 * Recreates saved VU0 MAC flags by performing one vector multiply that sets them.
 *
 * For each lane (four, shifting @p flags left each time) it picks a pair of operands: 0 for the zero bit, 1 otherwise,
 * or 1e-30 / 1e30 when the underflow / overflow bits (0x8800) are set, the second operand negated for the sign bit
 * (0x80); vf1 and vf2 are preserved around the vmul. Called by SNDDRV_restoreVu0 with the flags SNDDRV_saveVu0 saved.
 *
 * @param flags  the saved MAC flag word
 */
void SNDDRV_setVu0MacFlags(int flags)
{
    float lhs[4] __attribute__((aligned(16)));
    float rhs[4] __attribute__((aligned(16)));
    int i;
    for (i = 0; i < 4; i++) {
        float laneValue;
        if ((flags & 0x8800) == 0) {
            laneValue = 0.0f;
            if (!(flags & 8))
                laneValue = 1.0f;
        } else {
            laneValue = 1.0e-30f;
            if (!(flags & 8))
                laneValue = 1.0e30f;
        }
        lhs[i] = laneValue;
        if (flags & 0x80)
            laneValue = -laneValue;
        rhs[i] = laneValue;
        flags <<= 1;
    }
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "qmfc2.ni   $8, $vf1\n"
        "qmfc2.ni   $9, $vf2\n"
        "lqc2       $vf1, %0\n"
        "lqc2       $vf2, %1\n"
        "vmul.xyzw  $vf1, $vf1, $vf2\n"
        "qmtc2.ni   $8, $vf1\n"
        "qmtc2.ni   $9, $vf2\n"
        "vnop\n"
        :
        : "m"(lhs[0]), "m"(rhs[0])
        : "$8", "$9");
#else
    // The host has no VU0 MAC flags: the values above only feed the PS2's flag-setting multiply.
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_saveVu0);
#ifdef SKIP_ASM
/* PORT: PS2-only VU0 state save; vu0_saveState without the $vi22/$vi18
   saves, and with ctc2 (not cfc2) on $vi16 as in the shipped code. */
/**
 * Saves the VU0 register file into a buffer (0x208 bytes used) before the sound thread uses VU0.
 *
 * Stores vf1..vf31 at 0x10 * (n - 1), the accumulator (read into vf1 with vmaddx after vf1 is saved) at 0x1F0 and the
 * MAC flags ($vi17) at 0x200. The sound thread SNDDRV_thread calls it and restores with SNDDRV_restoreVu0. It is
 * vu0_saveState without the $vi22/$vi18 saves. Likely bug, kept from the shipped code: where the status flags should be
 * read it does ctc2 $9, $vi16, which writes the MAC flags into the status register, and then stores the MAC flags again
 * at 0x204.
 *
 * @param buf  the save area (16-byte aligned, at least 0x208 bytes)
 */
void SNDDRV_saveVu0(void* buf)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "daddu      $8, %0, $0\n"
        "cfc2.i     $9, $vi17\n"
        "sqc2       $vf1, 0x0($8)\n"
        "sqc2       $vf2, 0x10($8)\n"
        "sw         $9, 0x200($8)\n"
        "sqc2       $vf3, 0x20($8)\n"
        "sqc2       $vf4, 0x30($8)\n"
        "ctc2.ni    $9, $vi16\n"
        "sqc2       $vf5, 0x40($8)\n"
        "sqc2       $vf6, 0x50($8)\n"
        "sw         $9, 0x204($8)\n"
        "sqc2       $vf7, 0x60($8)\n"
        "sqc2       $vf8, 0x70($8)\n"
        "vmaddx.xyzw $vf1, $vf0, $vf0x\n"
        "sqc2       $vf9, 0x80($8)\n"
        "sqc2       $vf10, 0x90($8)\n"
        "sqc2       $vf11, 0xA0($8)\n"
        "sqc2       $vf12, 0xB0($8)\n"
        "sqc2       $vf13, 0xC0($8)\n"
        "sqc2       $vf14, 0xD0($8)\n"
        "sqc2       $vf15, 0xE0($8)\n"
        "sqc2       $vf16, 0xF0($8)\n"
        "sqc2       $vf17, 0x100($8)\n"
        "sqc2       $vf18, 0x110($8)\n"
        "sqc2       $vf19, 0x120($8)\n"
        "sqc2       $vf20, 0x130($8)\n"
        "sqc2       $vf21, 0x140($8)\n"
        "sqc2       $vf22, 0x150($8)\n"
        "sqc2       $vf23, 0x160($8)\n"
        "sqc2       $vf24, 0x170($8)\n"
        "sqc2       $vf25, 0x180($8)\n"
        "sqc2       $vf26, 0x190($8)\n"
        "sqc2       $vf27, 0x1A0($8)\n"
        "sqc2       $vf28, 0x1B0($8)\n"
        "sqc2       $vf29, 0x1C0($8)\n"
        "sqc2       $vf30, 0x1D0($8)\n"
        "sqc2       $vf31, 0x1E0($8)\n"
        "sqc2       $vf1, 0x1F0($8)\n"
        ".set pop\n"
        :
        : "r"(buf)
        : "$8", "$9", "memory");
#else
    // The host has no VU0 register state to save (the sound thread shares no VU0 with the game).
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_restoreVu0);
#ifdef SKIP_ASM
/* PORT: PS2-only VU0 state restore; same as vu0_restoreState without the
   $vi22/$vi18 restore. */
/**
 * Restores the VU0 register file that SNDDRV_saveVu0 saved.
 *
 * Reloads the accumulator from 0x1F0 (vaddax with vf0.x), vf1..vf6, then re-creates the MAC flags from the word at
 * 0x200 with SNDDRV_setVu0MacFlags (which preserves vf1/vf2 around its vmul), then reloads vf7..vf31. The status word at 0x204
 * is not used. It is vu0_restoreState without the $vi22/$vi18 restore; the sound thread SNDDRV_thread calls it after
 * mixing.
 *
 * @param buf  the save area written by SNDDRV_saveVu0
 */
void SNDDRV_restoreVu0(void* buf)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push
"
        ".set noreorder
"
        "daddu      $8, %0, $0
"
        "lqc2       $vf1, 0x1F0($8)
"
        "vaddax.xyzw ACC, $vf1, $vf0x
"
        "lqc2       $vf1, 0x0($8)
"
        "lqc2       $vf2, 0x10($8)
"
        "lqc2       $vf3, 0x20($8)
"
        "lqc2       $vf4, 0x30($8)
"
        "lqc2       $vf5, 0x40($8)
"
        "lqc2       $vf6, 80($8)
"
        ".set pop
"
        :
        : "r"(buf)
        : "$8", "$9", "memory");
#else
    // The host has no VU0 register state to restore.
#endif /* EE_INLINE_ASM */
    SNDDRV_setVu0MacFlags(*(int*)((char*)buf + 0x200));
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push
"
        ".set noreorder
"
        "daddu      $8, %0, $0
"
        "lqc2       $vf7, 0x60($8)
"
        "lqc2       $vf8, 0x70($8)
"
        "lqc2       $vf9, 0x80($8)
"
        "lqc2       $vf10, 144($8)
"
        "lqc2       $vf11, 160($8)
"
        "lqc2       $vf12, 176($8)
"
        "lw         $9, 516($8)
"
        "lqc2       $vf13, 0xC0($8)
"
        "lqc2       $vf14, 208($8)
"
        "ctc2.ni    $9, $vi16
"
        "lqc2       $vf15, 0xE0($8)
"
        "lqc2       $vf16, 0xF0($8)
"
        "lqc2       $vf17, 0x100($8)
"
        "lqc2       $vf18, 272($8)
"
        "lqc2       $vf19, 288($8)
"
        "lqc2       $vf20, 304($8)
"
        "lqc2       $vf21, 320($8)
"
        "lqc2       $vf22, 336($8)
"
        "lqc2       $vf23, 352($8)
"
        "lqc2       $vf24, 368($8)
"
        "lqc2       $vf25, 0x180($8)
"
        "lqc2       $vf26, 400($8)
"
        "lqc2       $vf27, 416($8)
"
        "lqc2       $vf28, 432($8)
"
        "lqc2       $vf29, 0x1C0($8)
"
        "lqc2       $vf30, 464($8)
"
        "lqc2       $vf31, 0x1E0($8)
"
        ".set pop
"
        :
        : "r"(buf)
        : "$8", "$9", "memory");
#else
    // The host has no VU0 registers to restore.
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_saveScratchpad);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Saves seven DMA channel registers (0x1000D010..D420) into the block, then calls SNDDRV_dmaFromScratchpad.
struct G_09B8 { char p[0x1AAE]; unsigned short rate; char p2[0x1B1C - 0x1AB0]; int save[7]; int h; };
extern struct G_09B8 SNDDRV_state_09B8 __asm__("SNDDRV_state");
extern void SNDDRV_dmaFromScratchpad_09B8(void *, int, int, int) __asm__("SNDDRV_dmaFromScratchpad");
/**
 * Saves the scratchpad DMA registers and copies the scratchpad area the DTS encoder will use out to main memory.
 *
 * Keeps the seven registers 0x1000D010, D080, D020 (channel 8) and D410, D430, D480, D420 (channel 9) in +0x1B1C of the
 * IOP sound state SNDDRV_state, then has SNDDRV_dmaFromScratchpad copy (+0x1AAE >> 4) quadwords from
 * sndgs.sso.set.fastramaddr to the save buffer +0x1B38, waiting for it. The sound thread SNDDRV_thread calls it before
 * encoding when +0x1AAE is set; SNDDRV_restoreScratchpad undoes it.
 */
void SNDDRV_saveScratchpad(void) {
    SNDDRV_state_09B8.save[0] = *(volatile int *)0x1000D010;
    SNDDRV_state_09B8.save[1] = *(volatile int *)0x1000D080;
    SNDDRV_state_09B8.save[2] = *(volatile int *)0x1000D020;
    SNDDRV_state_09B8.save[3] = *(volatile int *)0x1000D410;
    SNDDRV_state_09B8.save[4] = *(volatile int *)0x1000D430;
    SNDDRV_state_09B8.save[5] = *(volatile int *)0x1000D480;
    SNDDRV_state_09B8.save[6] = *(volatile int *)0x1000D420;
    SNDDRV_dmaFromScratchpad_09B8(sndgs.sso.set.fastramaddr, SNDDRV_state_09B8.h, SNDDRV_state_09B8.rate >> 4, 0x10000);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_restoreScratchpad);
#ifdef SKIP_ASM
extern void SNDDRV_dmaToScratchpad_0A60(int, void *, unsigned int, int) __asm__("SNDDRV_dmaToScratchpad");
extern char SNDDRV_state_0A60[] __asm__("SNDDRV_state");

/**
 * Copies the saved scratchpad area back and restores the scratchpad DMA registers SNDDRV_saveScratchpad saved.
 *
 * SNDDRV_dmaToScratchpad copies (+0x1AAE >> 4) quadwords from the save buffer +0x1B38 of SNDDRV_state back to
 * sndgs.sso.set.fastramaddr, waiting for it; then the seven channel 8 / 9 registers are rewritten from +0x1B1C. Called
 * by the sound thread SNDDRV_thread after encoding.
 */
void SNDDRV_restoreScratchpad(void) {
    char *soundState = SNDDRV_state_0A60;
    SNDDRV_dmaToScratchpad_0A60(*(int *)(soundState + 0x1B38), sndgs.sso.set.fastramaddr,
                                *(unsigned short *)(soundState + 0x1AAE) >> 4, 0x10000);
    *(volatile int *)0x1000D010 = *(int *)(soundState + 0x1B1C);
    *(volatile int *)0x1000D080 = *(int *)(soundState + 0x1B20);
    *(volatile int *)0x1000D020 = *(int *)(soundState + 0x1B24);
    *(volatile int *)0x1000D410 = *(int *)(soundState + 0x1B28);
    *(volatile int *)0x1000D430 = *(int *)(soundState + 0x1B2C);
    *(volatile int *)0x1000D480 = *(int *)(soundState + 0x1B30);
    *(volatile int *)0x1000D420 = *(int *)(soundState + 0x1B34);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_callIopRpc);
#ifdef SKIP_ASM
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: the per-function sAD00 view with volatile fields (the unit's other accessors read them plain); the `volatile int i` busy-wait counter itself is honest (without it the delay loop is deleted, 66.64%). Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
/* SNDDRV_state_0B10: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
struct sAD00Voice_0B10 { int key; int val; };

struct sAD00SpuVoice_0B10 {              /* 8 bytes, sAD00Spu_0B10.f20[] */
    int key;
    short pitch;
    signed char l;
    signed char r;
};

struct sAD00SpuChan_0B10 {               /* 16 bytes, sAD00Spu_0B10.f1A0[] */
    int key;
    short pitch;
    signed char vol[6];
    signed char f0C[4];
};

struct sAD00Spu_0B10 {                   /* 0x2A0, block 3 of the shared buffer (SNDDRV_state_0B10.fCB0) */
    long f00;                       /* voice on bits */
    unsigned long f08;
    char f10;
    char f11;
    char f12;
    unsigned char f13;
    short f14;
    short f16;
    char pad18[0x20 - 0x18];
    struct sAD00SpuVoice_0B10 f20[48];
    struct sAD00SpuChan_0B10 f1A0[16];
};

struct sAD00Xfer_0B10 {                  /* 16 bytes, SNDDRV_state_0B10.fCC8[] (also D_0050B9C8) */
    unsigned int key;
    int f04;
    int f08;
    unsigned short f0C;
    unsigned char f0E;
    char pad0F;
};

struct sAD00Spk_0B10 {                   /* 0x20, SNDDRV_state_0B10.fE98[] (also D_0050BB98) */
    float f00[6];
    unsigned int f18;
    short f1C;
    short f1E;
};

struct sAD00Seg_0B10 { unsigned short a; unsigned short b; };

struct sAD00Port_0B10 { int f00; int f04; int pad08[2]; };   /* 16 bytes, SNDDRV_state_0B10.fE88[] */

struct sAD00_0B10 {
    char f000[0x83C];               /* RPC send buffer */
    struct sAD00Voice_0B10 f83C[48];
    struct sAD00Voice_0B10 f9BC[16];
    char padA3C[0xC80 - 0xA3C];
    char fC80[0x30];                /* RPC client data */
    struct sAD00Spu_0B10 *fCB0;          /* also D_0050B9B0 */
    int *fCB4;
    void *fCB8;
    volatile int fCBC;              /* last transfer id */
    volatile unsigned char fCC0;    /* queued transfers */
    volatile unsigned char fCC1;    /* selected transfer */
    volatile unsigned char fCC2;    /* transfer running */
    char padCC3;
    int fCC4;                       /* tick of the last transfer */
    struct sAD00Xfer_0B10 fCC8[28];
    struct sAD00Port_0B10 fE88[1];
    struct sAD00Spk_0B10 fE98[96];
    unsigned short f1A98;           /* number of f1AA0 segments */
    unsigned short f1A9A;
    unsigned short f1A9C;
    unsigned short f1A9E;
    struct sAD00Seg_0B10 *f1AA0;
    int f1AA4;
    int f1AA8;
    char f1AAC;
    unsigned char f1AAD;
    unsigned short f1AAE;
    char pad1AB0[0x1AB2 - 0x1AB0];
    unsigned short f1AB2;           /* fill offset while SNDDRV_buildIopCommandBuffer lays out f1AB4 */
    char *f1AB4;
    int f1AB8;
    void *f1ABC[6];
    int f1AD4;
    int f1AD8;
    char pad1ADC[0x1AF4 - 0x1ADC];
    void *f1AF4;
    int f1AF8;
    char pad1AFC[0x1B00 - 0x1AFC];
    void *f1B00;
    int f1B04;
    int f1B08;
    int f1B0C;
    volatile int f1B10;             /* lock: semaphore, owner thread, depth */
    volatile int f1B14;
    volatile int f1B18;
    int f1B1C[7];                   /* saved SPU2 DMA registers */
    int f1B38;
};

extern struct sAD00_0B10 SNDDRV_state_0B10 __asm__("SNDDRV_state");

extern void Util_MemCpy(void *, void *, int);
extern int sceSifCheckStatRpc(void *);
extern void sceSifCallRpc(void *, int, int, void *, int, int, int, int, int);

/**
 * Sends a command to the IOP sound driver over SIF RPC.
 *
 * Copies @p sendSize bytes of @p sendData into the RPC send buffer (+0x000 of SNDDRV_state, Util_MemCpy) when the size is non-zero,
 * waits (10000-iteration delay loops) while the client +0xC80 is busy (sceSifCheckStatRpc), then calls the function with
 * sceSifCallRpc (sceSifCallRpc), no-wait mode for function 2. Used by the platform init SNDPLATFORM_init (function 0),
 * SNDPLATFORM_restore and SNDDRV_setupIopEffect.
 *
 * @param rpcFunction  the RPC function number
 * @param sendData  the command data
 * @param sendSize  its size in bytes
 */
void SNDDRV_callIopRpc(int rpcFunction, void *sendData, int sendSize) {
    volatile int i;
    int two = rpcFunction == 2;
    if (sendSize) {
        Util_MemCpy(SNDDRV_state_0B10.f000, sendData, sendSize);
    }
    while (sceSifCheckStatRpc(SNDDRV_state_0B10.fC80)) {
        for (i = 0; i < 10000; i++) {
        }
    }
    sceSifCallRpc(SNDDRV_state_0B10.fC80, rpcFunction, two, SNDDRV_state_0B10.f000, sendSize, 0, 0, 0, 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_mixvoicefree);
#ifdef SKIP_ASM
/**
 * Frees a mixer voice, given its index among the software voices, with SNDVOICEI_free.
 *
 * The driver voice is the index plus the counts +0x30 and +0x2F of sndgs (the voices before the mixer's), and that
 * second count is passed too. The platform init SNDPLATFORM_init hands it to the mixer setup MIX_create as its
 * voice-free callback.
 *
 * @param voiceIndex  the mixer voice index
 */
void SNDDRV_mixvoicefree(int voiceIndex) {
    SNDVOICEI_free(voiceIndex + sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu, sndgs.sso.set.voicesiopcpu);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_getvoicerange);
#ifdef SKIP_ASM
/**
 * Returns the range of driver voices a render mode plays on.
 *
 * Mode bit 8 (SPU hardware voices) gives [0, +0x30 of sndgs); bit 0x100 gives [+0x30, +0x30 + +0x2F); bit 4 (the
 * software mixer) gives [+0x30 + +0x2F, +0x17E, the channel count). Other modes leave the outputs alone.
 * SNDBANKI_playtimbre and SNDPKTPLAY_start pass the range to SNDVOICEI_alloc.
 *
 * @param renderMode  the render mode
 * @param minVoice  receives the first voice
 * @param maxVoice  receives the end of the range (exclusive)
 */
void SNDPLATFORM_getvoicerange(int renderMode, int *minVoice, int *maxVoice) {
    if (renderMode & 8) {
        *minVoice = 0;
        *maxVoice = sndgs.sso.set.voicesspu;
        return;
    }
    if (renderMode & 0x100) {
        SNDGLOBALSTATE* driverState = &sndgs;
        *minVoice = driverState->sso.set.voicesspu;
        *maxVoice = driverState->sso.set.voicesspu + driverState->sso.set.voicesiopcpu;
        return;
    }
    if (renderMode & 4) {
        SNDGLOBALSTATE* driverState = &sndgs;
        *minVoice = driverState->sso.set.voicesspu + driverState->sso.set.voicesiopcpu;
        *maxVoice = driverState->voicestotal;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_outputcaps);
#ifdef SKIP_ASM
extern char* SNDDRV_defaultModulePath_0C90[] __asm__("SNDDRV_defaultModulePath");
/**
 * Fills the platform part of the default sound options in sndgs and returns 0.
 *
 * Rates 24000 (+0x00) and 48000 (+0x02, +0x2A, +0x2C), voice limits (+0x04..+0x08: 1, 5, 32, 16, 48), 6 at +0x13, voice
 * counts +0x2F (8) and +0x30 (48), output channels +0x47 (2), option bits +0x49 (1), 3 output ports at +0x4C, the
 * module directory +0x6C from SNDDRV_defaultModulePath, and the default speaker angle tables (+0x84..+0xB0: 0x4000 / 0xC000 for two
 * speakers, then 3, 4 and 5 speaker layouts). SNDSYS_getopts calls it on first use and keeps its result.
 *
 * @return 0
 */
int SNDPLATFORM_outputcaps(void) {
    sndgs.sso.cap.unk_0C = 0;
    sndgs.sso.cap.outputratemin = 24000;
    sndgs.sso.cap.voicesmaincpumax = 0x20;
    sndgs.sso.cap.outputratemax = 48000;
    sndgs.sso.cap.voicesiopcpumax = 0x10;
    sndgs.sso.cap.outputchannelsmax = 5;
    sndgs.sso.cap.outputchannelsmin = 1;
    sndgs.sso.set.outputspdifmode = 1;
    sndgs.sso.cap.voicesspumax = 0x30;
    sndgs.sso.cap.rendermode[0] = 40;
    sndgs.sso.cap.numrendermodes = 6;
    sndgs.sso.set.useeax = 0;
    sndgs.sso.set.voicesmaincpu = 8;
    sndgs.sso.cap.rendermode[3] = 72;
    sndgs.sso.cap.rendermode[1] = 36;
    sndgs.sso.cap.rendermode[4] = 68;
    sndgs.sso.cap.rendermode[2] = 288;
    sndgs.sso.set.voicesiopcpu = 8;
    sndgs.sso.set.rendermode[0] = 40;
    sndgs.sso.set.rendermode[1] = 36;
    sndgs.sso.set.outputrate = 48000;
    sndgs.sso.cap.rendermode[5] = 320;
    sndgs.sso.set.numrendermodes = 3;
    sndgs.sso.set.rendermode[2] = 288;
    sndgs.sso.set.voicesspu = 0x30;
    sndgs.sso.set.maxstreams = 8;
    sndgs.sso.set.outputrateiopcpu = 48000;
    sndgs.sso.set.outputchannels = 2;
    sndgs.sso.set.routemaincpufxtoiopcpu = 0;
    sndgs.sso.set.resamplequality = 25;
    sndgs.sso.set.loadiopmodules = 1;
    sndgs.sso.set.iopmodulepath = SNDDRV_defaultModulePath_0C90[0];
    sndgs.sso.set.iopcpuresamplequality = 25;
    sndgs.sso.set.virtualspkrcfg3d[0][0] = 0;
    sndgs.sso.set.virtualspkrcfg3d[1][0] = 0x4000;
    sndgs.sso.set.virtualspkrcfg3d[1][1] = 0xC000;
    sndgs.sso.set.virtualspkrcfg3d[2][0] = 10922;
    sndgs.sso.set.virtualspkrcfg3d[2][1] = 0x8000;
    sndgs.sso.set.virtualspkrcfg3d[2][2] = 54613;
    sndgs.sso.set.virtualspkrcfg3d[3][0] = 0x2000;
    sndgs.sso.set.virtualspkrcfg3d[3][1] = 0x6000;
    sndgs.sso.set.virtualspkrcfg3d[3][2] = 40960;
    sndgs.sso.set.virtualspkrcfg3d[3][3] = 0xE000;
    sndgs.sso.set.virtualspkrcfg3d[4][0] = 0;
    sndgs.sso.set.virtualspkrcfg3d[4][1] = 0x2000;
    sndgs.sso.set.virtualspkrcfg3d[4][2] = 0x6000;
    sndgs.sso.set.virtualspkrcfg3d[4][3] = 40960;
    sndgs.sso.set.virtualspkrcfg3d[4][4] = 0xE000;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_outputset);
#ifdef SKIP_ASM
struct O_0E28 { char pad[0x13]; unsigned char b13; };
extern struct SNDSYSSET D_0050A908_0E28 __asm__("D_0050A908");
extern struct O_0E28 *D_0050B9B0_0E28 __asm__("D_0050B9B0");
extern void f8148_0E28(int) __asm__("MIX_setresamplequality");

/**
 * Validates the requested sound options (D_0050A908) and applies them to the driver.
 *
 * Rounds both sample rates (+0x0A, +0x0C) up to 24000, 36000 or 48000; option bit 2 (+0x29, DTS) forces +0x10 to 0x18
 * and at least 4 output channels, bit 1 at most 2; clamps the DTS quality +0x2A to 100, the output channels +0x27 to
 * the platform range (+0x04/+0x05 of sndgs) with +0x28 set only for 5, the three voice counts +0x0E..+0x10 to the
 * platform limits (+0x06..+0x08) and +0x26 to 0x20; passes +0x20 to MIX_setresamplequality and rounds the buffer +0x44 up to 16
 * (shrinking +0x48). Before the system is started (+0x174) it stores everything and sets the channel count +0x17E to
 * the sum of the voice counts. Once started, a change of the option bits is refused (returns 0 with the saved options
 * put back) and only +0x20, +0x21 (also to +0x13 of the voice block D_0050B9B0) and the output channels are applied,
 * the latter re-panning (SNDPLATFORM_setpan) every live master channel (+0x69 == 1, +0x28 < 0). Called by SNDSYS_setopts.
 *
 * @return 0
 */
int SNDPLATFORM_outputset(void) {
    struct SNDSYSSET requested;
    int i;

    requested = D_0050A908_0E28;
    if (sndgs.installed) {
        sndgs.sso.set = sndgs.prevset;
        if (sndgs.prevset.outputspdifmode != requested.outputspdifmode) {
            return 0;
        }
    }
    if (requested.outputrate <= 24000) {
        requested.outputrate = 24000;
    } else if (requested.outputrate <= 36000) {
        requested.outputrate = 36000;
    } else {
        requested.outputrate = 48000;
    }
    if (requested.outputrateiopcpu <= 24000) {
        requested.outputrateiopcpu = 24000;
    } else if (requested.outputrateiopcpu <= 36000) {
        requested.outputrateiopcpu = 36000;
    } else {
        requested.outputrateiopcpu = 48000;
    }
    if (requested.outputspdifmode & 2) {
        requested.voicesspu = 0x18;
        if (requested.outputchannels < 4) {
            requested.outputchannels = 4;
        }
    }
    if (requested.outputspdifmode & 1) {
        if (requested.outputchannels > 2) {
            requested.outputchannels = 2;
        }
        requested.outputlfe = 0;
    }
    if (requested.dtsquality > 100) {
        requested.dtsquality = 100;
    }
    if (requested.outputchannels < sndgs.sso.cap.outputchannelsmin) {
        requested.outputchannels = sndgs.sso.cap.outputchannelsmin;
    } else if (requested.outputchannels > sndgs.sso.cap.outputchannelsmax) {
        requested.outputchannels = sndgs.sso.cap.outputchannelsmax;
    }
    if (requested.outputchannels == 5) {
        requested.outputlfe = 1;
    } else {
        requested.outputlfe = 0;
    }
    if (requested.voicesmaincpu > sndgs.sso.cap.voicesmaincpumax) {
        requested.voicesmaincpu = sndgs.sso.cap.voicesmaincpumax;
    }
    if (requested.voicesiopcpu > sndgs.sso.cap.voicesiopcpumax) {
        requested.voicesiopcpu = sndgs.sso.cap.voicesiopcpumax;
    }
    if (requested.voicesspu > sndgs.sso.cap.voicesspumax) {
        requested.voicesspu = sndgs.sso.cap.voicesspumax;
    }
    if (requested.maxstreams > 0x20) {
        requested.maxstreams = 0x20;
    }
    f8148_0E28(requested.resamplequality);
    if (sndgs.sso.set.fastramaddr != 0 && (((unsigned int)requested.fastramaddr) & 0xF)) {
        (*(unsigned int*)&requested.fastramaddr) = ((((unsigned int)requested.fastramaddr) + 0xF) >> 4) << 4;
        requested.fastramsize -= 0x10;
    }
    if (sndgs.installed) {
        sndgs.sso.set.resamplequality = requested.resamplequality;
        sndgs.sso.set.iopcpuresamplequality = requested.iopcpuresamplequality;
        D_0050B9B0_0E28->b13 = requested.iopcpuresamplequality;
        if (sndgs.prevset.outputchannels != requested.outputchannels) {
            sndgs.sso.set.outputchannels = requested.outputchannels;
            for (i = 0; i < sndgs.voicestotal; i++) {
                if (sndgs.chan[i].status == 1 && sndgs.chan[i].masterchan < 0) {
                    SNDPLATFORM_setpan(i);
                }
            }
        }
        return 0;
    }
    sndgs.voicestotal = requested.voicesmaincpu + requested.voicesiopcpu + requested.voicesspu;
    sndgs.sso.set = requested;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_getEndedVoices);
#ifdef SKIP_ASM
struct KV_1298 { int key; int val; };
struct T_1298 {
    char pad0[0x20];
    struct KV_1298 e[(0x1A0 - 0x20) / 8];
    struct { int a; int b; int c; int d; } f[1];
};
struct H_1298 {
    char pad0[0x83C];
    struct KV_1298 k[(0x9BC - 0x83C) / 8];
    struct KV_1298 k2[(0xCAC - 0x9BC) / 8];
    int padCAC;
    struct T_1298 *tbl;
};
extern struct H_1298 SNDDRV_state_1298 __asm__("SNDDRV_state");
extern void f_A550_1298(int) __asm__("SNDVOICEI_free");

/**
 * Frees the driver voices whose sound has ended on the IOP.
 *
 * For each SPU voice (< +0x30 of sndgs) whose entry in the IOP voice block (+0xCB0 of SNDDRV_state, +0x20 table) is
 * keyed and whose channel is a group master (+0x28 == -1): a key different from the EE copy (+0x83C) resets the copy's
 * remaining count to key & 0x7FFFFF, and a count of 0 clears every grouped voice's key (and the +0x18 twin in mode 2,
 * +0x49) and frees it with SNDVOICEI_free. The +0x2F mixer voices (table +0x1A0, copies +0x9BC) end on a count of -1.
 * Called by the sound thread SNDDRV_thread each tick.
 */
void SNDDRV_getEndedVoices(void) {
    int i;
    int j;
    int groupVoice;

    for (i = 0; i < sndgs.sso.set.voicesspu; i++) {
        if (SNDDRV_state_1298.tbl->e[i].key != 0 && sndgs.chan[i].masterchan == -1) {
            if (SNDDRV_state_1298.k[i].key != SNDDRV_state_1298.tbl->e[i].key) {
                SNDDRV_state_1298.k[i].val = SNDDRV_state_1298.tbl->e[i].key & 0x7FFFFF;
            }
            if (SNDDRV_state_1298.k[i].val == 0) {
                for (j = 0; j < sndgs.chan[i].numchan; j++) {
                    groupVoice = sndgs.chan[i].voices[j];
                    SNDDRV_state_1298.tbl->e[groupVoice].key = 0;
                    f_A550_1298(groupVoice);
                    if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                        SNDDRV_state_1298.tbl->e[groupVoice + 0x18].key = 0;
                    }
                }
            }
        }
    }
    for (i = 0; i < sndgs.sso.set.voicesiopcpu; i++) {
        if (SNDDRV_state_1298.tbl->f[i].a != 0 && sndgs.chan[i + sndgs.sso.set.voicesspu].masterchan == -1) {
            if (SNDDRV_state_1298.k2[i].key != SNDDRV_state_1298.tbl->f[i].a) {
                SNDDRV_state_1298.k2[i].val = 0;
            }
            if (SNDDRV_state_1298.k2[i].val == -1) {
                for (j = 0; j < sndgs.chan[i + sndgs.sso.set.voicesspu].numchan; j++) {
                    groupVoice = sndgs.chan[i + sndgs.sso.set.voicesspu].voices[j];
                    SNDDRV_state_1298.tbl->f[groupVoice - sndgs.sso.set.voicesspu].a = 0;
                    f_A550_1298(groupVoice);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_handleSifCommand);
#ifdef SKIP_ASM
typedef struct { char pad[0xC]; int v; int mode; } A_1578;
typedef struct { char pad[0x1AA4]; int a; char pad2[0x5C]; int b; } G_1578;
extern G_1578 SNDDRV_state_AD00 __asm__("SNDDRV_state");

/**
 * Handles a SIF command from the IOP sound driver.
 *
 * Mode (+0x10) 2 passes the value (+0x0C) to SNDDRV_completeTransfer, mode 0 stores it in +0x1B04 of SNDDRV_state and signals the
 * sound thread's semaphore (+0x1AA4) with iSignalSema; mode 3 and others are ignored. The platform init SNDPLATFORM_init
 * registers it as SIF command handler 1.
 *
 * @param command  the command packet
 */
void SNDDRV_handleSifCommand(A_1578 *command) {
    switch (command->mode) {
    case 2:
        SNDDRV_completeTransfer(command->v);
        return;
    case 3:
        break;
    case 0:
        SNDDRV_state_AD00.b = command->v;
        iSignalSema(SNDDRV_state_AD00.a);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_appendString);
#ifdef SKIP_ASM
/**
 * Appends the string @p src to the string @p dst (strcat without a return value).
 *
 * The platform init SNDPLATFORM_init builds the IOP module paths with it.
 *
 * @param dst  the string to extend
 * @param src  the string to append
 */
void SNDDRV_appendString(char *dst, char *src) {
    while (*dst) dst++;
    while (*src) {
        *dst++ = *src++;
    }
    *dst = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_buildIopCommandBuffer);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// FAKEMATCH: unused local `p` with a dead store `p = (int *)(buf + pos);` in the b49 & 2 block (the 0xC header it would point at is
// never written here); plain form 99.23%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
struct H_1638 {
    char pad0[0xCB0];
    char *cb0;
    char *cb4;
    char *cb8;
    char padCBC[0x1AB2 - 0xCBC];
    unsigned short pos;
    char *buf;
    int pad1AB8;
    char *chan[(0x1AF4 - 0x1ABC) / 4];
    char *x1AF4;
    char pad1AF8[0x1B00 - 0x1AF8];
    char *x1B00;
    int pad1B04;
    int x1B08;
    int x1B0C;
};
struct G_1638 {
    char pad0[0x2A];
    unsigned short rate;
    char pad2C[0x42 - 0x2C];
    unsigned char b42;
    char pad43[0x47 - 0x43];
    unsigned char b47;
    unsigned char b48;
    unsigned char b49;
};
extern struct H_1638 SNDDRV_state_1638 __asm__("SNDDRV_state");
extern char SNDDRV_commandBuffer_1638[] __asm__("SNDDRV_commandBuffer");
extern void *memset_1638(void *, int, int) __asm__("memset");
extern void f_BC00_1638(char *) __asm__("MIX_setFxSendOutput");

/**
 * Lays out the shared EE-to-IOP command buffer the sound thread sends each tick.
 *
 * Uses SNDDRV_commandBuffer through its uncached mirror (+0x1AB4 of SNDDRV_state), clears 11264 bytes and appends tagged blocks
 * (offset +0x1AB2): tag 0 with a 0xC-byte header (+0xCB4), tag 3 with the 672-byte voice block (+0xCB0, padded to 16),
 * tag 2 when +0x42 of sndgs is set (initialised by MIX_setFxSendOutput, rate * 4 bytes), tag 1 with one PCM buffer of
 * (rate * 512 / 48000) samples per output channel (+0x47 + +0x48; a second buffer for mono) in +0x1ABC, tag 4 with a
 * 0x800-byte buffer (+0x1AF4) when option bit 2 (+0x49) is set, tag 5 with a 0xC-byte block (+0xCB8), and the end tag
 * 6. The total length goes to the header and +0x1B08; +0x1B00 gets the cached address. Called by SNDPLATFORM_init.
 */
void SNDDRV_buildIopCommandBuffer(void) {
    int rate;
    int len;
    int *sizeField;
    unsigned short *pcmSize;
    int n;
    int i;

    SNDDRV_state_1638.buf = (char *)((int)SNDDRV_commandBuffer_1638 | 0x20000000);
    memset_1638(SNDDRV_state_1638.buf, 0, 11264);
    len = rate = (sndgs.sso.set.outputrate << 9) / 48000;
    SNDDRV_state_1638.pos = 0;
    *(int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos) = 0;
    SNDDRV_state_1638.pos += 4;
    SNDDRV_state_1638.cb4 = SNDDRV_state_1638.buf + SNDDRV_state_1638.pos;
    SNDDRV_state_1638.pos += 0xC;
    *(int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos) = 3;
    SNDDRV_state_1638.pos += 4;
    sizeField = (int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos);
    SNDDRV_state_1638.pos += 4;
    SNDDRV_state_1638.cb0 = SNDDRV_state_1638.buf + SNDDRV_state_1638.pos;
    *sizeField = 672;
    SNDDRV_state_1638.pos += 672;
    while (SNDDRV_state_1638.pos & 0xF) {
        SNDDRV_state_1638.pos++;
        (*sizeField)++;
    }
    if (sndgs.sso.set.routemaincpufxtoiopcpu) {
        *(int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos) = 2;
        SNDDRV_state_1638.pos += 0x10;
        f_BC00_1638(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos);
        SNDDRV_state_1638.pos += rate * 4;
    }
    *(int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos) = 1;
    SNDDRV_state_1638.pos += 4;
    pcmSize = (unsigned short *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos);
    SNDDRV_state_1638.pos += 0xC;
    n = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
    for (i = 0; i < n; i++) {
        SNDDRV_state_1638.chan[i] = SNDDRV_state_1638.buf + (SNDDRV_state_1638.pos + i * len * 2);
    }
    *pcmSize = len * ((sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe) << 1);
    if (sndgs.sso.set.outputchannels == 1) {
        SNDDRV_state_1638.chan[1] = SNDDRV_state_1638.buf + (SNDDRV_state_1638.pos + rate * 2);
        *pcmSize += rate * 2;
    }
    SNDDRV_state_1638.pos += *pcmSize;
    if (sndgs.sso.set.outputspdifmode & 2) {
        *(int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos) = 4;
        SNDDRV_state_1638.pos += 4;
        sizeField = (int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos);
        SNDDRV_state_1638.pos += 0xC;
        SNDDRV_state_1638.x1AF4 = SNDDRV_state_1638.buf + SNDDRV_state_1638.pos;
        SNDDRV_state_1638.pos += 0x800;
    }
    *(int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos) = 5;
    SNDDRV_state_1638.pos += 4;
    SNDDRV_state_1638.cb8 = SNDDRV_state_1638.buf + SNDDRV_state_1638.pos;
    SNDDRV_state_1638.pos += 0xC;
    *(int *)(SNDDRV_state_1638.buf + SNDDRV_state_1638.pos) = 6;
    SNDDRV_state_1638.pos += 0x10;
    *(int *)(SNDDRV_state_1638.cb4 + 4) = SNDDRV_state_1638.pos;
    SNDDRV_state_1638.x1B00 = SNDDRV_commandBuffer_1638;
    SNDDRV_state_1638.x1B0C = 0;
    SNDDRV_state_1638.x1B08 = SNDDRV_state_1638.pos;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_vblankHandler);
#ifdef SKIP_ASM
/**
 * VBlank interrupt handler that counts sound ticks: bumps +0x1C0 of sndgs, then sync and ei.
 *
 * The platform init SNDPLATFORM_init installs it on INTC 2 when no update rate was set (+0x34 == -1.0f).
 *
 * @return 0
 */
int SNDDRV_vblankHandler(void) {
    sndgs.updatetick = sndgs.updatetick + 1;
    // PORT: MIPS sync + EE ei (no C equivalent)
#if EE_INLINE_ASM
    __asm__ volatile("sync\n\tei");
#else
    PlatSyncMemory();
    PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_thread);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only COP0 (disable / enable interrupts, pipeline sync, read the Status register).
#if EE_INLINE_ASM
#define DI_2B45_19A8() __asm__ volatile("di")

#define EI_2B45_19A8() __asm__ volatile("ei")

#define SYNCP_2B45_19A8() __asm__ volatile("sync.p")

#define MFC0_STATUS_2B45_19A8(v) __asm__ volatile("mfc0 %0, $12" : "=r"(v))
#else
#define EI_2B45_19A8() PlatEnableInterrupts()
#endif /* EE_INLINE_ASM */


/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
struct sAD00Voice_19A8 { int key; int val; };

struct sAD00SpuVoice_19A8 {              /* 8 bytes, sAD00Spu_19A8.f20[] */
    int key;
    short pitch;
    signed char l;
    signed char r;
};

struct sAD00SpuChan_19A8 {               /* 16 bytes, sAD00Spu_19A8.f1A0[] */
    int key;
    short pitch;
    signed char vol[6];
    signed char f0C[4];
};

struct sAD00Spu_19A8 {                   /* 0x2A0, block 3 of the shared buffer (SNDDRV_state.fCB0) */
    int64_t f00;                    /* voice on bits */
    ulong f08;
    char f10;
    char f11;
    char f12;
    unsigned char f13;
    short f14;
    short f16;
    char pad18[0x20 - 0x18];
    struct sAD00SpuVoice_19A8 f20[48];
    struct sAD00SpuChan_19A8 f1A0[16];
};

struct sAD00Xfer_19A8 {                  /* 16 bytes, SNDDRV_state.fCC8[] (also D_0050B9C8) */
    unsigned int key;
    int f04;
    int f08;
    unsigned short f0C;
    unsigned char f0E;
    char pad0F;
};

struct sAD00Spk_19A8 {                   /* 0x20, SNDDRV_state.fE98[] (also D_0050BB98) */
    float f00[6];
    unsigned int f18;
    short f1C;
    short f1E;
};

struct sAD00Seg_19A8 { unsigned short a; unsigned short b; };

struct sAD00Port_19A8 { int f00; int f04; int pad08[2]; };

   /* 16 bytes, SNDDRV_state.fE88[] */
struct sAD00_19A8 {
    char f000[0x83C];               /* RPC send buffer */
    struct sAD00Voice_19A8 f83C[48];
    struct sAD00Voice_19A8 f9BC[16];
    char padA3C[0xC80 - 0xA3C];
    char fC80[0x30];                /* RPC client data */
    struct sAD00Spu_19A8 *fCB0;          /* also D_0050B9B0 */
    int *fCB4;
    void *fCB8;
    int fCBC;              /* last transfer id */
    unsigned char fCC0;    /* queued transfers */
    unsigned char fCC1;    /* selected transfer */
    unsigned char fCC2;    /* transfer running */
    char padCC3;
    int fCC4;                       /* tick of the last transfer */
    struct sAD00Xfer_19A8 fCC8[28];
    struct sAD00Port_19A8 fE88[1];
    struct sAD00Spk_19A8 fE98[96];
    unsigned short f1A98;           /* number of f1AA0 segments */
    unsigned short f1A9A;
    unsigned short f1A9C;
    unsigned short f1A9E;
    struct sAD00Seg_19A8 *f1AA0;
    int f1AA4;
    int f1AA8;
    char f1AAC;
    signed char f1AAD;
    unsigned short f1AAE;
    short f1AB0;
    unsigned short f1AB2;           /* fill offset while SNDDRV_buildIopCommandBuffer lays out f1AB4 */
    char *f1AB4;
    int f1AB8;
    void *f1ABC[6];
    int f1AD4;
    int f1AD8;
    char f1ADC[0x1AF4 - 0x1ADC];
    void *f1AF4;
    int f1AF8;
    int f1AFC;
    void *f1B00;
    int f1B04;
    int f1B08;
    int f1B0C;
    int f1B10;             /* lock: semaphore, owner thread, depth */
    int f1B14;
    int f1B18;
    int f1B1C[7];                   /* saved SPU2 DMA registers */
    int f1B38;
};

extern struct sAD00_19A8 SNDDRV_state_19A8 __asm__("SNDDRV_state");

// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern void (*gMutexLockFn_19A8)(void) __asm__("gMutexLockFn");

extern void *SNDDRV_dtsEncodeFrame_19A8 __asm__("SNDDRV_dtsEncodeFrame");

// (prototype from their definition at line 8102)

// (prototype from their definition at line 1557)

// (prototype from their definition at line 8119)

// (prototype from their definition at line 7983)
/* PORT: PS2-only VU0 state save; vu0_saveState without the $vi22/$vi18
   saves, and with ctc2 (not cfc2) on $vi16 as in the shipped code. */

// (prototype from their definition at line 1578)

// (prototype from their definition at line 8040)
/* PORT: PS2-only VU0 state restore; same as vu0_restoreState without the
   $vi22/$vi18 restore. */

// (prototype from their definition at line 8288)

extern void (*gMutexUnlockFn)(void);
extern char SNDDRV_vu0Save[];
extern char D_0050C800[];

/**
 * The sound thread: mixes, encodes and sends one buffer to the IOP every time its semaphore is signalled.
 *
 * Waits on +0x1AA4 of SNDDRV_state and skips until started (+0x1AAD). Each pass: lock hook gMutexLockFn, pre-tick hook
 * +0x328 of sndgs, SNDSYSI_timerservice(94), +0x1C0 bumped when there is no VBlank handler, SNDSYSI_variabletimerservice (notify
 * callbacks), copies the IOP's 576-byte reply (+0x800) to +0xA40, frees ended voices (SNDDRV_getEndedVoices), saves VU0
 * (SNDDRV_saveVu0) and the scratchpad (SNDDRV_saveScratchpad, when +0x1AAE), mixes into the PCM buffers (MIX_audio), runs
 * the DTS encoder hook SNDDRV_dtsEncodeFrame when option bit 2 (+0x49) is set or else copies channel 0 to channel 1 for mono
 * output, restores the scratchpad and VU0, runs SNDPKTPLAYI_flushcallbackdata, stamps the tick +0x330 into the buffer headers, flushes
 * the cache, starts the SIF DMA of D_0050C800 with interrupts off, then the post-tick hook +0x32C and the unlock hook
 * gMutexUnlockFn. Created by SNDPLATFORM_init; never returns.
 */
void SNDDRV_thread(void) {
    int s;

    for (;;) {
        WaitSema(SNDDRV_state_19A8.f1AA4);
        if (SNDDRV_state_19A8.f1AAD == 0) continue;
        gMutexLockFn_19A8();
        if ((void (*)(void))sndgs.profileenter != 0) ((void (*)(void))sndgs.profileenter)();
        SNDSYSI_timerservice(94);
        if (SNDDRV_state_19A8.f1AA8 < 0) sndgs.updatetick++;
        SNDSYSI_variabletimerservice();
        Util_MemCpy(SNDDRV_state_19A8.f000 + 0x800, (char *)&SNDDRV_state_19A8 + 0xA40, 576);
        SNDDRV_getEndedVoices();
        SNDDRV_saveVu0(SNDDRV_vu0Save);
        if (SNDDRV_state_19A8.f1AAE != 0) SNDDRV_saveScratchpad();
        MIX_audio((int *)SNDDRV_state_19A8.f1ABC, SNDDRV_state_19A8.f1AB0);
        if (sndgs.sso.set.outputspdifmode & 2) {
            ((void (*)(void *, void *, int))SNDDRV_dtsEncodeFrame_19A8)(SNDDRV_state_19A8.f1ADC, SNDDRV_state_19A8.f1AF4, SNDDRV_state_19A8.f1AFC);
        } else if (sndgs.sso.set.outputchannels == 1) {
            Util_MemCpy(SNDDRV_state_19A8.f1ABC[1], SNDDRV_state_19A8.f1ABC[0], SNDDRV_state_19A8.f1AB0 << 1);
        }
        if (SNDDRV_state_19A8.f1AAE != 0) SNDDRV_restoreScratchpad();
        SNDDRV_restoreVu0(SNDDRV_vu0Save);
        SNDPKTPLAYI_flushcallbackdata();
        *SNDDRV_state_19A8.fCB4 = sndgs.servertick;
        *(int *)SNDDRV_state_19A8.fCB8 = sndgs.servertick;
        FlushCache(0);
#if EE_INLINE_ASM
        do {
            DI_2B45_19A8();
            SYNCP_2B45_19A8();
            MFC0_STATUS_2B45_19A8(s);
        } while (s & 0x10000);
#else
        PlatDisableInterrupts();
#endif /* EE_INLINE_ASM */
        sceSifSetDma(D_0050C800, 1);
        EI_2B45_19A8();
        if ((void (*)(void))sndgs.profileleave != 0) ((void (*)(void))sndgs.profileleave)();
        gMutexUnlockFn();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_init);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm (EE di/ei interrupt mask); needs a C fallback off-PS2.
typedef struct {
    char pad0[0x8];
    ulong f8;
    char pad10[0x3];
    unsigned char f13;
} P_1B80;
typedef struct { int h; int pad4; int f8; int padC; } V_1B80;
typedef struct {
    char pad0[0xC80];
    char fC80[0x24];
    int fCA4;
    char padCA8[0xCB0 - 0xCA8];
    P_1B80 *fCB0;
    char padCB4[0xE8C - 0xCB4];
    V_1B80 v[1];
    char padE9C[0x1A9A - 0xE9C];
    short f1A9A;
    unsigned short f1A9C;
    char pad1A9E[0x1AA0 - 0x1A9E];
    int f1AA0;
    int f1AA4;
    int f1AA8;
    char pad1AAC;
    unsigned char f1AAD;
    unsigned short f1AAE;
    short f1AB0;
    char pad1AB2[0x1AD4 - 0x1AB2];
    int f1AD4;
    int f1AD8;
    int f1ADC;
    int f1AE0;
    int f1AE4;
    int f1AE8;
    int f1AEC;
    int f1AF0;
    char pad1AF4[0x1AF8 - 0x1AF4];
    int f1AF8;
    int f1AFC;
    char pad1B00[0x1B38 - 0x1B00];
    int f1B38;
} S_1B80;
typedef struct {
    char pad0[0x28];
    unsigned short f28;
    unsigned short f2A;
    unsigned short f2C;
    unsigned char f2E;
    unsigned char f2F;
    char pad30[0x34 - 0x30];
    float f34;
    char pad38[0x3F - 0x38];
    unsigned char f3F;
    char pad40;
    unsigned char f41;
    char pad42;
    unsigned char f43;
    char pad44[0x47 - 0x44];
    unsigned char f47;
    unsigned char f48;
    unsigned char f49;
    unsigned char f4A;
    char pad4B;
    unsigned char f4C;
    char pad4D;
    unsigned short f4E[(0x64 - 0x4E) / 2];
    int f64;
    unsigned int f68;
    char *f6C;
    char pad70[0x1C4 - 0x70];
    float f1C4;
} C_1B80;
typedef struct { int f0; int f4; int f8; } R_1B80;
typedef struct { int f0; void *f4; void *f8; int fC; void *f10; int f14; char pad18[0x20 - 0x18]; int f20; } T_1B80;
typedef struct {
    int f0;
    void *f4;
    int f8;
    unsigned short fC;
    unsigned short fE;
    unsigned char f10;
    unsigned char f11;
    unsigned char f12;
    unsigned char f13;
} K_1B80;
typedef struct { char pad[0x1098]; int f1098; } B_1B80;
typedef struct { char pad[2]; short f2; } M_1B80;
typedef struct {
    int f0;
    unsigned char f4;
    unsigned char f5;
    unsigned char f6;
    void *f8;
} L_1B80;

extern S_1B80 SNDDRV_state_1B80 __asm__("SNDDRV_state");
extern R_1B80 SNDDRV_threadSemaParam_1B80 __asm__("SNDDRV_threadSemaParam");
extern T_1B80 SNDDRV_threadParam_1B80 __asm__("SNDDRV_threadParam");
extern K_1B80 SNDDRV_iopInit_1B80 __asm__("SNDDRV_iopInit");
extern B_1B80 D_0050B740_1B80 __asm__("D_0050B740");
extern int (*SNDDRV_dtsGetBufferSizes_1B80)(int, int, int *, int *) __asm__("SNDDRV_dtsGetBufferSizes");
extern int (*SNDDRV_dtsInit_1B80)(int, int, int) __asm__("SNDDRV_dtsInit");
extern int SNDDRV_iopStarted_1B80 __asm__("SNDDRV_iopStarted");
extern int SNDDRV_threadId_1B80 __asm__("SNDDRV_threadId");
extern unsigned int sndmixfastramleft_1B80 __asm__("sndmixfastramleft");
extern char SNDDRV_threadStack_1B80[] __asm__("SNDDRV_threadStack");
extern char SNDDRV_cmdHandlers_1B80[] __asm__("SNDDRV_cmdHandlers");
extern char SNDDRV_cmdHandlerData_1B80[] __asm__("SNDDRV_cmdHandlerData");

extern void SNDSYS_entercritical_1B80(void) __asm__("SNDSYS_entercritical");
extern void SNDSYS_leavecritical_1B80(void) __asm__("SNDSYS_leavecritical");
extern int SNDMEMI_alloc_1B80(int) __asm__("SNDMEMI_alloc");
extern void SNDDRV_callIopRpc_1B80(int, void *, int) __asm__("SNDDRV_callIopRpc");
extern void SNDDRV_buildIopCommandBuffer_1B80(int) __asm__("SNDDRV_buildIopCommandBuffer");
extern void SNDDRV_setSpuReverbLevels_1B80(int, int) __asm__("SNDDRV_setSpuReverbLevels");
extern void MIX_create_1B80(L_1B80 *) __asm__("MIX_create");
extern M_1B80 *sceGsGetGParam_1B80(void) __asm__("sceGsGetGParam");
extern void *memset_1B80(int, int, int) __asm__("memset");
extern int AddIntcHandler_1B80(int, void *, int) __asm__("AddIntcHandler");
extern int CreateThread_1B80(T_1B80 *) __asm__("CreateThread");
extern int ChangeThreadPriority_1B80(int, int) __asm__("ChangeThreadPriority");
extern int CreateSema_1B80(R_1B80 *) __asm__("CreateSema");
extern void EnableIntc_1B80(int) __asm__("EnableIntc");
extern int sceSifBindRpc_1B80(void *, int, int) __asm__("sceSifBindRpc");
extern void sceSifInitIopHeap_1B80(void) __asm__("sceSifInitIopHeap");
extern char SNDDRV_mixvoicefree_1B80[] __asm__("SNDDRV_mixvoicefree");
extern char SNDDRV_handleSifCommand_1B80[] __asm__("SNDDRV_handleSifCommand");
extern char SNDDRV_vblankHandler_1B80[] __asm__("SNDDRV_vblankHandler");
extern char SNDDRV_thread_1B80[] __asm__("SNDDRV_thread");

extern C_1B80 sndgs_1B80 __asm__("sndgs");
/**
 * Starts the PS2 sound platform: buffers, IOP modules and RPC, the sound thread and the timer.
 *
 * Allocates the sound-RAM segment table (+0x1AA0), picks the frame length (+0x1AB0: 0x100/0x180/0x200 samples at
 * 24/36/48 kHz), lays out the command buffer (SNDDRV_buildIopCommandBuffer). With option bit 2 (+0x49, DTS) it sizes and sets up the
 * encoder through the hooks SNDDRV_dtsGetBufferSizes / SNDDRV_dtsInit (mode 2 for 5 output channels, else 1; quality +0x4A), using the
 * caller's buffer +0x64 as work area when it is big enough, and allocates the per-channel input buffers. Creates the
 * thread semaphore, loads the IOP modules from the directory +0x6C (with fallbacks D_00495840 / D_00495880) unless done
 * before (SNDDRV_iopStarted), allocates IOP memory, starts the sound thread SNDDRV_thread (priority 6, 0x6000 stack), sets up
 * the mixer (MIX_create) for a software output port, registers the SIF command handler SNDDRV_handleSifCommand, binds RPC
 * 0x534E44 ("SND"), installs the VBlank handler SNDDRV_vblankHandler (16.68 ms or 20 ms per tick) or uses 10.67 ms, sends the
 * init command (SNDDRV_callIopRpc, function 0) and marks itself started (+0x1AAD, SNDDRV_iopStarted). Called by SNDSYSI_init.
 *
 * @return 0, or -1 when an IOP module fails to load or the RPC bind fails
 */
int SNDPLATFORM_init(void) {
    char path[0x80];
    L_1B80 st;
    int size0;
    int size1;
    int hz;
    int encoderState;
    int size;
    unsigned int base;
    unsigned int i;
    int stat;

    SNDDRV_state_1B80.f1AAE = 0;
    SNDSYS_entercritical_1B80();
    SNDDRV_state_1B80.f1AA0 = SNDMEMI_alloc_1B80(sndgs_1B80.f28 * 4);
    hz = sndgs_1B80.f2A;
    if (hz == 24000) {
        SNDDRV_state_1B80.f1AB0 = 0x100;
    } else if (hz == 36000) {
        SNDDRV_state_1B80.f1AB0 = 0x180;
    } else {
        SNDDRV_state_1B80.f1AB0 = 0x200;
    }
    SNDDRV_buildIopCommandBuffer_1B80(hz);
    SNDDRV_state_1B80.fCB0->f8 = 0xFFFFFFFFFFFFUL;
    if (sndgs_1B80.f49 & 2) {
        if (sndgs_1B80.f47 == 5) {
            SNDDRV_dtsGetBufferSizes_1B80(2, sndgs_1B80.f4A, &size0, &size1);
        } else {
            SNDDRV_dtsGetBufferSizes_1B80(1, sndgs_1B80.f4A, &size0, &size1);
        }
        if (sndgs_1B80.f64 != 0 && size1 < (int)sndgs_1B80.f68) {
            encoderState = SNDMEMI_alloc_1B80(size0);
            SNDDRV_state_1B80.f1AF8 = encoderState;
            SNDDRV_state_1B80.f1AFC = sndgs_1B80.f64;
            SNDDRV_state_1B80.f1AAE = size1;
        } else {
            SNDDRV_state_1B80.f1AF8 = SNDMEMI_alloc_1B80(size0 + size1);
            SNDDRV_state_1B80.f1AFC = SNDDRV_state_1B80.f1AF8 + size0;
        }
        if (sndgs_1B80.f47 == 5) {
            SNDDRV_dtsInit_1B80(2, sndgs_1B80.f4A, SNDDRV_state_1B80.f1AF8);
        } else {
            SNDDRV_dtsInit_1B80(1, sndgs_1B80.f4A, SNDDRV_state_1B80.f1AF8);
        }
        size = ((sndgs_1B80.f47 + sndgs_1B80.f48) << 10) + 0x40;
        SNDDRV_state_1B80.f1AD4 = SNDMEMI_alloc_1B80(size);
        memset_1B80(SNDDRV_state_1B80.f1AD4, 0, size);
        base = ((unsigned int)(SNDDRV_state_1B80.f1AD4 + 0x3F) >> 6) << 6;
        SNDDRV_state_1B80.f1AD8 = base;
        if (sndgs_1B80.f47 == 4) {
            SNDDRV_state_1B80.f1AE0 = base;
            SNDDRV_state_1B80.f1ADC = base + 0xC00;
            SNDDRV_state_1B80.f1AE4 = base + 0x800;
            SNDDRV_state_1B80.f1AE8 = base + 0x400;
        } else {
            SNDDRV_state_1B80.f1ADC = base;
            SNDDRV_state_1B80.f1AE0 = base + 0x1000;
            SNDDRV_state_1B80.f1AE4 = base + 0x400;
            SNDDRV_state_1B80.f1AE8 = base + 0xC00;
            SNDDRV_state_1B80.f1AEC = base + 0x800;
            SNDDRV_state_1B80.f1AF0 = base + 5120;
        }
    }
    SNDDRV_setSpuReverbLevels_1B80(0, 8);
    SNDDRV_state_1B80.fCB0->f13 = sndgs_1B80.f41;
    SNDDRV_state_1B80.f1A9A = 321;
    SNDDRV_state_1B80.f1A9C = 0x8000;
    SNDSYS_leavecritical_1B80();
    SNDDRV_threadSemaParam_1B80.f4 = 1;
    SNDDRV_threadSemaParam_1B80.f8 = 0;
    SNDDRV_state_1B80.f1AA4 = CreateSema_1B80(&SNDDRV_threadSemaParam_1B80);
    if (SNDDRV_iopStarted_1B80 == 0) {
        sceSifInitRpc(0);
        sceSifInitIopHeap_1B80();
    }
    if (sndgs_1B80.f3F != 0 && SNDDRV_iopStarted_1B80 == 0) {
        path[0] = 0;
        SNDDRV_appendString(path, sndgs_1B80.f6C);
        SNDDRV_appendString(path, "libsd.irx");
        if (sceSifLoadModule(path, 0, 0) < 0 &&
            sceSifLoadModule("host0:/usr/local/sce/iop/modules/libsd.irx", 0, 0) < 0) {
            return -1;
        }
        path[0] = 0;
        SNDDRV_appendString(path, sndgs_1B80.f6C);
        SNDDRV_appendString(path, "snddrv.irx");
        if (sceSifLoadModule(path, 0, 0) < 0 && sceSifLoadModule("host0:snddrv.irx", 0, 0) < 0) {
            return -1;
        }
    }
    for (i = 0; i < 1; i++) {
        SNDDRV_state_1B80.v[i].h = sceSifAllocIopHeap(0x1000);
        SNDDRV_state_1B80.v[i].f8 = 0;
    }
    SNDDRV_threadParam_1B80.f4 = SNDDRV_thread_1B80;
    SNDDRV_threadParam_1B80.f8 = SNDDRV_threadStack_1B80;
    SNDDRV_threadParam_1B80.fC = 0x6000;
    SNDDRV_threadParam_1B80.f14 = 6;
    SNDDRV_threadParam_1B80.f10 = "CPAT";
    SNDDRV_threadParam_1B80.f20 = 0;
    SNDDRV_threadId_1B80 = CreateThread_1B80(&SNDDRV_threadParam_1B80);
    StartThread(SNDDRV_threadId_1B80, 0);
    ChangeThreadPriority_1B80(GetThreadId(), 100);
    SNDDRV_applyFxBus(8);
    SNDDRV_applyFxBus(4);
    for (i = 0; i < sndgs_1B80.f4C; i++) {
        if (sndgs_1B80.f4E[i] & 4) {
            st.f5 = sndgs_1B80.f47 + sndgs_1B80.f48;
            st.f4 = sndgs_1B80.f2E;
            st.f0 = sndgs_1B80.f2A;
            st.f8 = SNDDRV_mixvoicefree_1B80;
            st.f6 = 0;
            MIX_create_1B80(&st);
            break;
        }
    }
    if (sndgs_1B80.f64 != 0 && sndgs_1B80.f68 - sndmixfastramleft_1B80 > SNDDRV_state_1B80.f1AAE) {
        SNDDRV_state_1B80.f1AAE = sndgs_1B80.f68 - sndmixfastramleft_1B80;
    }
    if (SNDDRV_state_1B80.f1AAE != 0) {
        SNDSYS_entercritical_1B80();
        SNDDRV_state_1B80.f1B38 = SNDMEMI_alloc_1B80(SNDDRV_state_1B80.f1AAE + 0x10);
        SNDSYS_leavecritical_1B80();
    }
    if (SNDDRV_iopStarted_1B80 == 0) {
#if EE_INLINE_ASM
        do {
            __asm__ volatile("di\n\tsync.p\n\tmfc0 %0, $12" : "=r"(stat));
        } while (stat & 0x10000);
#else
        PlatDisableInterrupts();
#endif /* EE_INLINE_ASM */
        sceSifSetCmdBuffer(SNDDRV_cmdHandlers_1B80, 0x10);
        sceSifAddCmdHandler(1, SNDDRV_handleSifCommand_1B80, SNDDRV_cmdHandlerData_1B80);
#if EE_INLINE_ASM
        __asm__ volatile("ei");
#else
        PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
        do {
            if (sceSifBindRpc_1B80(SNDDRV_state_1B80.fC80, 0x534E44, 0) < 0) {
                return -1;
            }
        } while (SNDDRV_state_1B80.fCA4 == 0);
    }
    if (sndgs_1B80.f34 == -1.0f) {
        sndgs_1B80.f1C4 = (sceGsGetGParam_1B80()->f2 == 2) ? 16.68335f : 20.0f;
        DisableIntc(2);
        SNDDRV_state_1B80.f1AA8 = AddIntcHandler_1B80(2, SNDDRV_vblankHandler_1B80, 0);
        EnableIntc_1B80(2);
    } else {
        sndgs_1B80.f1C4 = 10.666667f;
        SNDDRV_state_1B80.f1AA8 = -1;
    }
    SNDDRV_iopInit_1B80.f0 = 0x80303;
    SNDDRV_iopInit_1B80.f4 = &D_0050B740_1B80;
    SNDDRV_iopInit_1B80.f8 = D_0050B740_1B80.f1098;
    SNDDRV_iopInit_1B80.f10 = sndgs_1B80.f47;
    SNDDRV_iopInit_1B80.f11 = sndgs_1B80.f48;
    SNDDRV_iopInit_1B80.f12 = sndgs_1B80.f2F;
    SNDDRV_iopInit_1B80.fC = sndgs_1B80.f2A;
    SNDDRV_iopInit_1B80.fE = sndgs_1B80.f2C;
    if (sndgs_1B80.f47 >= 4) {
        SNDDRV_iopInit_1B80.f13 = sndgs_1B80.f43;
    } else {
        SNDDRV_iopInit_1B80.f13 = 0;
    }
    SNDDRV_callIopRpc_1B80(0, &SNDDRV_iopInit_1B80, 20);
    SNDDRV_state_1B80.f1AAD = SNDDRV_iopStarted_1B80 = 1;
    SNDI_setDefaultSpeakerLayouts();
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_restore);
#ifdef SKIP_ASM
typedef struct { int h; int pad[3]; } V_2268;
typedef struct {
    char pad0[0xE8C];
    V_2268 v[1];
    char padE9C[0x1AA0 - 0xE9C];
    int f1AA0;
    int f1AA4;
    int f1AA8;
    char pad1AAC;
    unsigned char f1AAD;
    char pad1AAE[0x1AD4 - 0x1AAE];
    int f1AD4;
    int f1AD8;
    char pad1ADC[0x1AF8 - 0x1ADC];
    int f1AF8;
    char pad1AFC[0x1B38 - 0x1AFC];
    int f1B38;
} H_2268;
extern H_2268 SNDDRV_state_2268 __asm__("SNDDRV_state");
extern int SNDDRV_threadId_2268[] __asm__("SNDDRV_threadId");
extern void SNDSYS_leavecritical_2268(void) __asm__("SNDSYS_leavecritical");
extern void SNDSYS_entercritical_2268(void) __asm__("SNDSYS_entercritical");
extern void SNDMEMI_free_2268(int) __asm__("SNDMEMI_free");
extern void SNDDRV_callIopRpc_2268(int, int, int) __asm__("SNDDRV_callIopRpc");
extern int RemoveIntcHandler_2268(int, int) __asm__("RemoveIntcHandler");
extern void EnableIntc_2268(int) __asm__("EnableIntc");
extern void sceSifFreeIopHeap_2268(int) __asm__("sceSifFreeIopHeap");

/**
 * Shuts the PS2 sound platform down: everything SNDPLATFORM_init set up.
 *
 * Leaves any critical sections still held (+0x176 of sndgs), lets 10 ticks pass (SNDSYS_service until +0x180 has
 * advanced), removes the VBlank handler (+0x1AA8 of SNDDRV_state) with INTC 2 masked around it, sends RPC function 1
 * (SNDDRV_callIopRpc), deletes the sound thread (terminating it unless it is dormant, status 0x10) and the semaphore
 * +0x1AA4, frees the IOP heap block (sceSifFreeIopHeap), resets MIX_setFxSendOutput, clears the started flag +0x1AAD and, in a
 * critical section, frees the DTS buffers (+0x1AD4, +0x1AF8), the scratchpad save buffer (+0x1B38), the mixer
 * (MIX_destroy) and the sound-RAM segment table (+0x1AA0). Called by SNDSYS_restore and by SNDSYSI_init when the
 * start fails.
 *
 * @return 0
 */
int SNDPLATFORM_restore(void) {
    int st[12];
    unsigned int targetTick;
    int i;

    while (sndgs.incritical != 0) {
        SNDSYS_leavecritical_2268();
    }
    targetTick = sndgs.audiotick + 10;
    while (sndgs.audiotick < targetTick) {
        SNDSYS_service();
    }
    if (SNDDRV_state_2268.f1AA8 >= 0) {
        DisableIntc(2);
        if (RemoveIntcHandler_2268(2, SNDDRV_state_2268.f1AA8) > 0) {
            EnableIntc_2268(2);
        }
    }
    SNDDRV_callIopRpc_2268(1, 0, 0);
    ReferThreadStatus(SNDDRV_threadId_2268[0], st);
    if (st[0] == 0x10) {
        DeleteThread(SNDDRV_threadId_2268[0]);
    } else {
        TerminateThread(SNDDRV_threadId_2268[0]);
        DeleteThread(SNDDRV_threadId_2268[0]);
    }
    DeleteSema(SNDDRV_state_2268.f1AA4);
    for (i = 0; i < 1; i++) {
        sceSifFreeIopHeap_2268(SNDDRV_state_2268.v[i].h);
    }
    MIX_setFxSendOutput(0);
    SNDDRV_state_2268.f1AAD = 0;
    SNDSYS_entercritical_2268();
    if (SNDDRV_state_2268.f1AD4 != 0) {
        SNDMEMI_free_2268(SNDDRV_state_2268.f1AD4);
        SNDDRV_state_2268.f1AD4 = 0;
        SNDDRV_state_2268.f1AD8 = 0;
    }
    if (SNDDRV_state_2268.f1AF8 != 0) {
        SNDMEMI_free_2268(SNDDRV_state_2268.f1AF8);
        SNDDRV_state_2268.f1AF8 = 0;
    }
    if (SNDDRV_state_2268.f1B38 != 0) {
        SNDMEMI_free_2268(SNDDRV_state_2268.f1B38);
        SNDDRV_state_2268.f1B38 = 0;
    }
    MIX_destroy();
    SNDMEMI_free_2268(SNDDRV_state_2268.f1AA0);
    SNDSYS_leavecritical_2268();
    return 0;
}
#endif

/**
 * Does nothing: the platform's per-tick service hook, empty on PS2.
 *
 * SNDSYSI_100hzserver calls it first on every tick.
 */
void iSNDserve(void) {
}

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_stop);
#ifdef SKIP_ASM
struct P_2440 { int v; int pad; };
struct Q_2440 { int v; int pad[3]; };
struct V_2440 { char pad[0x20]; struct P_2440 a[0x30]; };
struct V2_2440 { char pad[0x1A0]; struct Q_2440 a[0x30]; };

struct H_2440 { char pad[0xCB0]; struct V_2440 *m; };
extern struct H_2440 SNDDRV_state_2440 __asm__("SNDDRV_state");
extern void f_A550_2440(int) __asm__("SNDVOICEI_free");

/**
 * Stops all voices of a channel and frees them.
 *
 * For each voice in the channel's list (+0x04, count +0x23 of the sndgs channel table): render kind 8 (SPU voices,
 * +0x24) clears its key in the IOP voice block (+0xCB0 of SNDDRV_state, and the +0x18 twin when +0x49 is 2), kind 0x100
 * clears its key in the block's +0x1A0 table, and mixer voices are stopped with MIX_stop; every voice is then
 * freed with SNDVOICEI_free. Called by SNDstop and SNDrelease.
 *
 * @param idx  the channel index
 * @return 0
 */
int SNDPLATFORM_stop(int idx) {
    struct CHANPUB *channel = &sndgs.chan[idx];
    int i;
    if (channel->rendermode & 8) {
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state_2440.m->a[channel->voices[i]].v = 0;
            f_A550_2440(channel->voices[i]);
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts)
                SNDDRV_state_2440.m->a[channel->voices[i] + 0x18].v = 0;
        }
    } else if (channel->rendermode & 0x100) {
        for (i = 0; i < channel->numchan; i++) {
            ((struct V2_2440 *)SNDDRV_state_2440.m)->a[channel->voices[i] - sndgs.sso.set.voicesspu].v = 0;
            f_A550_2440(channel->voices[i]);
        }
    } else {
        for (i = 0; i < channel->numchan; i++) {
            MIX_stop(channel->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu));
            f_A550_2440(channel->voices[i]);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_setpitch);
#ifdef SKIP_ASM
struct A8_25E0 {
    int a;
    short v;
    short b;
};
struct B16_25E0 {
    int a;
    short v;
    char pad[10];
};
struct T_25E0 {
    char pad[0x20];
    struct A8_25E0 a[48];
    struct B16_25E0 b[1];
};
struct H_25E0 {
    char pad[0xCB0];
    struct T_25E0 *tbl;
};
extern struct H_25E0 SNDDRV_state_25E0 __asm__("SNDDRV_state");

/**
 * Sends a channel's current pitch to each of its voices.
 *
 * The pitch is the channel's sample rate (+0x20) << 12 divided by the output rate, times the 4.12 pitch +0x8A. Render
 * kind 8 (SPU) uses 48000, shifts back by 12 and caps it at 0x3FFF, storing it in each voice's entry of the IOP voice
 * block (+0xCB0 of SNDDRV_state, plus the +0x18 twin when +0x49 is 2); kind 0x100 divides by +0x2C into the block's
 * +0x1A0 table; mixer voices divide by +0x2A, shift by 8 and go through MIX_setpitch. Called by SNDSYSI_100hzserver,
 * SNDpitchbend, SNDpitchmult, SNDPLATFORM_playtimbre and SNDPLATFORM_packetplay.
 *
 * @param idx  the channel index
 * @return 0
 */
int SNDPLATFORM_setpitch(int idx) {
    struct CHANPUB *channel = &sndgs.chan[idx];
    unsigned int hwPitch;
    int i;

    if (channel->rendermode & 8) {
        hwPitch = (unsigned int)((channel->samplerate << 12) / 48000 * channel->finalpitch) >> 12;
        if (hwPitch >= 0x4000) {
            hwPitch = 0x3FFF;
        }
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state_25E0.tbl->a[channel->voices[i]].v = hwPitch;
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                SNDDRV_state_25E0.tbl->a[channel->voices[i] + 0x18].v = hwPitch;
            }
        }
    } else if (channel->rendermode & 0x100) {
        hwPitch = (unsigned int)((channel->samplerate << 12) / sndgs.sso.set.outputrateiopcpu * channel->finalpitch) >> 12;
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state_25E0.tbl->b[channel->voices[i] - sndgs.sso.set.voicesspu].v = hwPitch;
        }
    } else {
        hwPitch = (unsigned int)((channel->samplerate << 12) / sndgs.sso.set.outputrate * channel->finalpitch) >> 8;
        for (i = 0; i < channel->numchan; i++) {
            MIX_setpitch(channel->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), hwPitch);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_setfxlevel);
#ifdef SKIP_ASM
struct V_27E0 { char pad[0x1AC]; char v[1][16]; };
struct A_27E0 { char pad[0xCB0]; int64_t *mask; };
extern struct A_27E0 SNDDRV_state_27E0 __asm__("SNDDRV_state");

/**
 * Applies a channel's effect-send level for bus @p k to its voices.
 *
 * Render kind 8 (SPU): sets or clears each voice's bit (and its +0x18 twin when +0x49 is 2) in the effect mask at the
 * start of the IOP voice block (+0xCB0 of SNDDRV_state), on when the bus-0 send (+0x62) is non-zero. Kind 0x100: stores
 * volume * send * 0.003876 into byte @p k of the voice's entry at +0x1AC. Mixer voices: SNDMIX_setwetgain with volume *
 * send / 32767. Called by SNDvol, SND_setFxLevel (send level), SNDPLATFORM_playtimbre and SNDPLATFORM_packetplay.
 *
 * @param id  the channel index
 * @param k  the effect bus
 * @return 0
 */
int SNDPLATFORM_setfxlevel(int id, int k) {
    struct CHANPUB *ch;
    int i, sendLevel;
    float sendGain;

    ch = &((struct CHANPUB*)sndgs.chan)[id];
    if (ch->rendermode & 8) {
        for (i = 0; i < ch->numchan; i++) {
            if (ch->fxsend[0] != 0) {
                *SNDDRV_state_27E0.mask |= (int64_t)1 << ch->voices[i];
            } else {
                *SNDDRV_state_27E0.mask &= ~((int64_t)1 << ch->voices[i]);
            }
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                if (ch->fxsend[0] != 0) {
                    *SNDDRV_state_27E0.mask |= (int64_t)1 << (ch->voices[i] + 0x18);
                } else {
                    *SNDDRV_state_27E0.mask &= ~((int64_t)1 << (ch->voices[i] + 0x18));
                }
            }
        }
    } else if (ch->rendermode & 0x100) {
        sendLevel = ch->finalvol * ch->fxsend[k] * 0.0038758507f;
        for (i = 0; i < ch->numchan; i++) {
            ((struct V_27E0 *)SNDDRV_state_27E0.mask)->v[ch->voices[i] - sndgs.sso.set.voicesspu][k] = sendLevel;
        }
    } else {
        sendGain = ch->finalvol * ch->fxsend[k] / 32767.0f;
        for (i = 0; i < ch->numchan; i++) {
            SNDMIX_setwetgain(ch->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), k, sendGain);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_applyVolume);
#ifdef SKIP_ASM
struct W8_2A50 { char pad[6]; signed char l; signed char r; };
struct W16_2A50 { char pad[6]; signed char c[10]; };
struct T_2A50 {
    char pad0[0x20];
    struct W8_2A50 a[48];
    struct W16_2A50 b[1];
};
struct Spk_2A50 { float p[5]; char pad14[0x20 - 0x14]; };
struct A_2A50 {
    char pad0[0xCB0];
    struct T_2A50 *tbl;
    char padCB4[0xE98 - 0xCB4];
    struct Spk_2A50 spk[1];
};
extern struct A_2A50 SNDDRV_state_2A50 __asm__("SNDDRV_state");
extern struct Spk_2A50 D_0050BB98_2A50[] __asm__("D_0050BB98");

/**
 * Applies a channel's volume and speaker gains to each of its voices.
 *
 * Uses the voice's speaker gains (+0xE98 of SNDDRV_state, D_0050BB98, six floats) and the channel volume (float). Render
 * kind 8 (SPU): left/right = gain[1] / gain[0] * volume * 127 in the IOP voice block; with +0x49 == 2 each voice and
 * its +0x18 twin carry two speaker pairs (gains 3,0 and 2,1 for four outputs, 4,1 and 3,2 otherwise). Kind 0x100 writes
 * volume * dry level (+0x5F / 127) * gain[j] * 127 for every output j (+0x47 + +0x48) to the +0x1A0 table; mixer voices
 * get the same factor per output through SNDMIX_setdrygain. Called by SNDSYSI_100hzserver, SNDmastervol, SNDvol,
 * SNDDRV_applyDryLevel and SNDPLATFORM_setpan.
 *
 * @param id  the channel index
 */
void SNDDRV_applyVolume(int id) {
    struct CHANPUB *ch;
    float sc;
    int i;
    int j;
    int outputCount;

    ch = &((struct CHANPUB*)sndgs.chan)[id];
    if (ch->rendermode & 8) {
        for (i = 0; i < ch->numchan; i++) {
            if (sndgs.sso.set.outputspdifmode != kSNDSPDIF_Dts) {
                SNDDRV_state_2A50.tbl->a[ch->voices[i]].l = SNDDRV_state_2A50.spk[ch->voices[i]].p[1] * ch->finalvol * 127.0f;
                SNDDRV_state_2A50.tbl->a[ch->voices[i]].r = SNDDRV_state_2A50.spk[ch->voices[i]].p[0] * ch->finalvol * 127.0f;
            } else {
                if (sndgs.sso.set.outputchannels == 4) {
                    SNDDRV_state_2A50.tbl->a[ch->voices[i]].l = SNDDRV_state_2A50.spk[ch->voices[i]].p[3] * ch->finalvol * 127.0f;
                    SNDDRV_state_2A50.tbl->a[ch->voices[i]].r = SNDDRV_state_2A50.spk[ch->voices[i]].p[0] * ch->finalvol * 127.0f;
                    SNDDRV_state_2A50.tbl->a[ch->voices[i] + 0x18].l = SNDDRV_state_2A50.spk[ch->voices[i]].p[2] * ch->finalvol * 127.0f;
                    SNDDRV_state_2A50.tbl->a[ch->voices[i] + 0x18].r = SNDDRV_state_2A50.spk[ch->voices[i]].p[1] * ch->finalvol * 127.0f;
                } else {
                    SNDDRV_state_2A50.tbl->a[ch->voices[i]].l = SNDDRV_state_2A50.spk[ch->voices[i]].p[4] * ch->finalvol * 127.0f;
                    SNDDRV_state_2A50.tbl->a[ch->voices[i]].r = SNDDRV_state_2A50.spk[ch->voices[i]].p[1] * ch->finalvol * 127.0f;
                    SNDDRV_state_2A50.tbl->a[ch->voices[i] + 0x18].l = SNDDRV_state_2A50.spk[ch->voices[i]].p[3] * ch->finalvol * 127.0f;
                    SNDDRV_state_2A50.tbl->a[ch->voices[i] + 0x18].r = SNDDRV_state_2A50.spk[ch->voices[i]].p[2] * ch->finalvol * 127.0f;
                }
            }
        }
    } else if (ch->rendermode & 0x100) {
        outputCount = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
        sc = ch->finalvol * (float)ch->drylevel * (1.0f / 127.0f);
        for (i = 0; i < ch->numchan; i++) {
            for (j = 0; j < outputCount; j++) {
                SNDDRV_state_2A50.tbl->b[ch->voices[i] - sndgs.sso.set.voicesspu].c[j] = sc * SNDDRV_state_2A50.spk[ch->voices[i]].p[j] * 127.0f;
            }
        }
    } else {
        outputCount = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
        sc = ch->finalvol * (float)ch->drylevel * (1.0f / 127.0f);
        for (i = 0; i < ch->numchan; i++) {
            for (j = 0; j < outputCount; j++) {
                SNDMIX_setdrygain(ch->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), j,
                                  sc * D_0050BB98_2A50[ch->voices[i]].p[j]);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_applyDryLevel);
#ifdef SKIP_ASM
struct M_2EC8 { char pad[8]; int64_t mask; };
struct H_2EC8 { char pad[0xCB0]; struct M_2EC8 *m; };
extern struct H_2EC8 SNDDRV_state_2EC8 __asm__("SNDDRV_state");

/**
 * Applies a channel's dry level to its voices.
 *
 * Render kind 8 (SPU): sets or clears each voice's bit (and the +0x18 twin when +0x49 is 2) in the dry mask at +0x08 of
 * the IOP voice block, on when the dry level +0x5F is non-zero. Other kinds fold the dry level into the volume, so they
 * recompute it with SNDDRV_applyVolume. Called by SND_setDryLevel (dry level) and SNDPLATFORM_playtimbre.
 *
 * @param idx  the channel index
 */
void SNDDRV_applyDryLevel(int idx) {
    struct CHANPUB *channel = &sndgs.chan[idx];
    int i;
    if (channel->rendermode & 8) {
        for (i = 0; i < channel->numchan; i++) {
            if (channel->drylevel) SNDDRV_state_2EC8.m->mask |= (int64_t)1 << channel->voices[i];
            else SNDDRV_state_2EC8.m->mask &= ~((int64_t)1 << channel->voices[i]);
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                if (channel->drylevel) SNDDRV_state_2EC8.m->mask |= (int64_t)1 << (channel->voices[i] + 0x18);
                else SNDDRV_state_2EC8.m->mask &= ~((int64_t)1 << (channel->voices[i] + 0x18));
            }
        }
    } else if (channel->rendermode & 0x100) {
        SNDDRV_applyVolume(idx);
    } else {
        SNDDRV_applyVolume(idx);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_timemult);
#ifdef SKIP_ASM
/**
 * Applies a time multiplier to a channel's software-mixer voices.
 *
 * Only render kind 4 (mixer) channels: each voice, as a mixer index (driver voice minus +0x30 and +0x2F of sndgs),
 * goes to MIX_settimemult. Called by SNDCTRL_timemult, SNDPLATFORM_playtimbre and SNDPLATFORM_packetplay.
 *
 * @param channelIndex  the channel index
 * @param timeMult  the time multiplier (0x1000 = 1.0)
 * @return 0
 */
int SNDPLATFORM_timemult(int channelIndex, int timeMult) {
    struct CHANPUB *channel;
    int i;
    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & 4) {
        for (i = 0; i < channel->numchan; i++)
            MIX_settimemult(channel->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), timeMult);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setClipLevel);
#ifdef SKIP_ASM
/**
 * Sets the clip level of a channel's software-mixer voices (a clipping, distortion-like filter).
 *
 * Only render kind 4 (mixer) channels: each voice (as a mixer index) goes to MIX_setClipFilter, which adds the voice's
 * 80-byte clipping node for a positive value (or updates it) and removes it for 0 or less. SNDPLATFORM_playtimbre passes its
 * fifth argument (between the time multiplier and the low-pass cutoff); SNDPLATFORM_packetplay calls it too.
 *
 * @param channelIndex  the channel index
 * @param amount  the clip level (0 or less removes the filter)
 */
void SNDDRV_setClipLevel(int channelIndex, int amount) {
    struct CHANPUB *channel;
    int i;
    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & 4) {
        for (i = 0; i < channel->numchan; i++)
            MIX_setClipFilter(channel->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), amount);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_lowpass);
#ifdef SKIP_ASM
/**
 * Sets the low-pass cutoff of a channel's software-mixer voices.
 *
 * Only render kind 4 (mixer) channels: the cutoff is divided by half the mixer rate (sndgs.sso.set.outputrate) and
 * passed with each voice's mixer index to MIX_setlowpass. Called by SND_setLowPass, SNDPLATFORM_playtimbre and
 * SNDPLATFORM_packetplay.
 *
 * @param idx  the channel index
 * @param cutoff  the cutoff frequency in Hz
 */
void SNDPLATFORM_lowpass(int idx, int cutoff) {
    CHANPUB* channel = &sndgs.chan[idx];
    int i;
    short *voiceList;
    float normCutoff;

    if (channel->rendermode & 4) {
        normCutoff = (float)cutoff * (1.0f / ((float)sndgs.sso.set.outputrate * 0.5f));
        i = 0;
        if (i < channel->numchan) {
            voiceList = (short *)(&channel->voices[0]);
            do {
                MIX_setlowpass(*voiceList++ - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), normCutoff);
            } while (++i < channel->numchan);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_highpass);
#ifdef SKIP_ASM
/**
 * Sets the high-pass cutoff of a channel's software-mixer voices.
 *
 * Only render kind 4 (mixer) channels: each voice's mixer index and the cutoff go to MIX_sethighpass, which adds (or
 * updates) the voice's 288-byte filter for a positive cutoff and removes it for 0. Called by SNDPLATFORM_playtimbre and
 * SNDPLATFORM_packetplay.
 *
 * @param channelIndex  the channel index
 * @param cutoff  the cutoff (0 or less removes the filter)
 */
void SNDPLATFORM_highpass(int channelIndex, int cutoff) {
    struct CHANPUB *channel;
    int i;
    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & 4) {
        for (i = 0; i < channel->numchan; i++)
            MIX_sethighpass(channel->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), cutoff);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDI_mutexalloc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
struct sAD00Voice { int key; int val; };

struct sAD00SpuVoice {              /* 8 bytes, sAD00Spu.f20[] */
    int key;
    short pitch;
    signed char l;
    signed char r;
};

struct sAD00SpuChan {               /* 16 bytes, sAD00Spu.f1A0[] */
    int key;
    short pitch;
    signed char vol[6];
    signed char f0C[4];
};

struct sAD00Spu {                   /* 0x2A0, block 3 of the shared buffer (SNDDRV_state.fCB0) */
    int64_t f00;                    /* voice on bits */
    ulong f08;
    char f10;
    char f11;
    char f12;
    unsigned char f13;
    short f14;
    short f16;
    char pad18[0x20 - 0x18];
    struct sAD00SpuVoice f20[48];
    struct sAD00SpuChan f1A0[16];
};

struct sAD00Xfer {                  /* 16 bytes, SNDDRV_state.fCC8[] (also D_0050B9C8) */
    unsigned int key;
    int f04;
    int f08;
    unsigned short f0C;
    unsigned char f0E;
    char pad0F;
};

struct sAD00Spk {                   /* 0x20, SNDDRV_state.fE98[] (also D_0050BB98) */
    float f00[6];
    unsigned int f18;
    short f1C;
    short f1E;
};

struct sAD00Seg { unsigned short a; unsigned short b; };

struct sAD00Port { int f00; int f04; int pad08[2]; };   /* 16 bytes, SNDDRV_state.fE88[] */

struct sAD00 {
    char f000[0x83C];               /* RPC send buffer */
    struct sAD00Voice f83C[48];
    struct sAD00Voice f9BC[16];
    char padA3C[0xC80 - 0xA3C];
    char fC80[0x30];                /* RPC client data */
    struct sAD00Spu *fCB0;          /* also D_0050B9B0 */
    int *fCB4;
    void *fCB8;
    volatile int fCBC;              /* last transfer id */
    volatile unsigned char fCC0;    /* queued transfers */
    volatile unsigned char fCC1;    /* selected transfer */
    volatile unsigned char fCC2;    /* transfer running */
    char padCC3;
    int fCC4;                       /* tick of the last transfer */
    struct sAD00Xfer fCC8[28];
    struct sAD00Port fE88[1];
    struct sAD00Spk fE98[96];
    unsigned short f1A98;           /* number of f1AA0 segments */
    unsigned short f1A9A;
    unsigned short f1A9C;
    unsigned short f1A9E;
    struct sAD00Seg *f1AA0;
    int f1AA4;
    int f1AA8;
    char f1AAC;
    unsigned char f1AAD;
    unsigned short f1AAE;
    char pad1AB0[0x1AB2 - 0x1AB0];
    unsigned short f1AB2;           /* fill offset while SNDDRV_buildIopCommandBuffer lays out f1AB4 */
    char *f1AB4;
    int f1AB8;
    void *f1ABC[6];
    int f1AD4;
    int f1AD8;
    char pad1ADC[0x1AF4 - 0x1ADC];
    void *f1AF4;
    int f1AF8;
    char pad1AFC[0x1B00 - 0x1AFC];
    void *f1B00;
    int f1B04;
    int f1B08;
    int f1B0C;
    volatile int f1B10;             /* lock: semaphore, owner thread, depth */
    volatile int f1B14;
    volatile int f1B18;
    int f1B1C[7];                   /* saved SPU2 DMA registers */
    int f1B38;
};

extern struct sAD00 SNDDRV_state;

extern int SNDDRV_mutexSemaParam_3300[] __asm__("SNDDRV_mutexSemaParam");
extern int CreateSema_3300(int *) __asm__("CreateSema");

/**
 * Creates the sound driver's recursive lock: a semaphore (SNDDRV_mutexSemaParam parameters) in +0x1B10 of SNDDRV_state.
 *
 * The owner (+0x1B14) starts at -1 and the depth (+0x1B18) at 0. Called by SNDSYSI_init at start-up; SNDI_mutexfree
 * deletes it.
 */
void SNDI_mutexalloc(void) {
    SNDDRV_mutexSemaParam_3300[1] = 20;
    SNDDRV_state.f1B14 = -1;
    SNDDRV_mutexSemaParam_3300[2] = 1;
    SNDDRV_state.f1B18 = 0;
    SNDDRV_state.f1B10 = CreateSema_3300(SNDDRV_mutexSemaParam_3300);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDI_mutexfree);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
/* 16 bytes, SNDDRV_state.fE88[] */



/**
 * Deletes the sound driver's lock semaphore (+0x1B10 of SNDDRV_state).
 *
 * Called by SNDSYS_restore and by SNDSYSI_init when the start fails.
 */
void SNDI_mutexfree(void) {
    DeleteSema(SNDDRV_state.f1B10);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDI_mutexlock);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
/* 16 bytes, SNDDRV_state.fE88[] */



/**
 * Takes the sound driver's recursive lock: the semaphore at +0x1B10 of SNDDRV_state, owner thread +0x1B14, depth +0x1B18.
 *
 * Recursive lock (pairs with SNDI_mutexunlock). The owner's re-entry bumps the count and returns early; jump2
 * cross-jumps the two count increments into one copy, and the return label left behind keeps the epilogue
 * restores below the final store, as in the target. Any other thread waits on the semaphore (WaitSema), then
 * records its GetThreadId as the owner and bumps the count.
 */
void SNDI_mutexlock(void) {
    int threadId = GetThreadId();
    if (SNDDRV_state.f1B14 == threadId) {
        SNDDRV_state.f1B18++;
        return;
    }
    WaitSema(SNDDRV_state.f1B10);
    SNDDRV_state.f1B14 = threadId;
    SNDDRV_state.f1B18++;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDI_mutexunlock);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
/* 16 bytes, SNDDRV_state.fE88[] */



/**
 * Releases the sound driver's recursive lock.
 *
 * For the owning thread it drops the depth (+0x1B18 of SNDDRV_state) and clears the owner at 0. Whenever the depth is 0
 * or less it signals the semaphore +0x1B10, also when called by a thread that does not own the lock. Called through
 * DefaultMutexUnlockFn.
 */
void SNDI_mutexunlock(void) {
    int threadId = GetThreadId();
    if (SNDDRV_state.f1B14 == threadId) {
        SNDDRV_state.f1B18--;
        if (SNDDRV_state.f1B18 == 0) {
            SNDDRV_state.f1B14 = -1;
        }
    }
    if (SNDDRV_state.f1B18 <= 0) {
        SignalSema(SNDDRV_state.f1B10);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setupIopEffect);
#ifdef SKIP_ASM
extern void f_0B10_3450(int, void *, int) __asm__("SNDDRV_callIopRpc");
extern int f_72F8_3450(void *, int) __asm__("SNDI_getb");
struct G_3450 { char pad[0xF]; char c; void *fn; };
extern char str_FX_3450[] __asm__("SNDDRV_noEffect");
extern char f_C878_3450[] __asm__("SNDMIXI_sendFxToIop");

extern struct G_3450 sndmix_3450[] __asm__("sndmix");
/**
 * Sets up the IOP effect for the kind-0x100 bus (sndgs.unk_20C, its type passed in).
 *
 * With +0x42 of sndgs set it installs SNDMIXI_sendFxToIop as the IOP effect callback (sndmix). Type 1 (a custom
 * effect) sends the effect data from the bus record's +0x04 with RPC function 2 (SNDDRV_callIopRpc), its length read from
 * the data by SNDI_getb; any other type sends the 4-byte SNDDRV_noEffect (effect off) and clears the callback flag.
 * Called by SNDDRV_applyFxBus.
 *
 * @param busType  the bus type (1 = custom effect data)
 */
void SNDDRV_setupIopEffect(int busType) {
    char *busRecord = sndgs.unk_20C;
    char *driverState = busRecord - 0x20C;
    char *effectData;
    if (*(unsigned char *)(driverState + 0x42) != 0) {
        sndmix_3450[0].fn = f_C878_3450;
        sndmix_3450[0].c = 1;
    }
    if (busType != 1) {
        f_0B10_3450(2, str_FX_3450, 4);
        if (*(unsigned char *)(driverState + 0x42) != 0)
            sndmix_3450[0].c = 0;
    } else {
        effectData = *(char **)(busRecord + 4);
        if (*(unsigned char *)(driverState + 0x42) != 0)
            sndmix_3450[0].c = busType;
        f_0B10_3450(2, effectData, f_72F8_3450(effectData + 4, 4));
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setupSpuReverb);
#ifdef SKIP_ASM
struct A_3500 {
    char pad0[0xCB0];
    char *p;
    char pad1[0x1A9E - 0xCB4];
    short s;
};
struct B_3500 {
    char pad0[0x224];
    unsigned char a;
    char pad1[3];
    unsigned char b;
};
extern struct A_3500 SNDDRV_state_3500 __asm__("SNDDRV_state");

extern struct B_3500 sndgs_3500 __asm__("sndgs");
/**
 * Sets up the SPU2 reverb for the kind-8 bus from its type (D_0050AB08).
 *
 * Maps the type to the hardware reverb mode: below 2 off, 5 room, 10 / 20 / 30 studio A/B/C, 40 hall, 50 space, 100
 * pipe, 110 delay, 120 echo (other values pass through). Stores the work-area start ((0x200000 - SNDDRV_reverbWorkSizeTable[mode]) >>
 * 6) in +0x1A9E of SNDDRV_state and the mode, then the bus record's +0x04 and +0x08 bytes (depth / delay), in
 * +0x10..+0x12 of the IOP voice block. Called by SNDDRV_applyFxBus.
 *
 * @param busType  the bus type
 */
void SNDDRV_setupSpuReverb(unsigned busType) {
    unsigned reverbMode = busType;
    if (busType < 2) {
        reverbMode = 0;
    } else if (busType == 5) {
        reverbMode = 1;
    } else if (busType == 10) {
        reverbMode = 2;
    } else if (busType == 20) {
        reverbMode = 3;
    } else if (busType == 30) {
        reverbMode = 4;
    } else if (busType == 40) {
        reverbMode = 5;
    } else if (busType == 50) {
        reverbMode = 6;
    } else if (busType == 100) {
        reverbMode = 9;
    } else if (busType == 110) {
        reverbMode = 8;
    } else if (busType == 120) {
        reverbMode = 7;
    }
    SNDDRV_state_3500.s = (0x200000 - SNDDRV_reverbWorkSizeTable[reverbMode]) >> 6;
    // PC: the host's reverb has its own buffer, so its sound RAM is usable to the raised end (host/plat/audio.c)
    PC_HOOK(spu_reverb_area, &SNDDRV_state_3500.s);
    SNDDRV_state_3500.p[0x10] = reverbMode;
    SNDDRV_state_3500.p[0x11] = sndgs_3500.a;
    SNDDRV_state_3500.p[0x12] = sndgs_3500.b;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_applyFxBus);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct G_35F8 {
    char pad0[0x2A];
    unsigned short u2A;
    char pad1[0x42 - 0x2C];
    unsigned char b42;
    char pad2[0x1F8 - 0x43];
    short s1F8;
    short pad3;
    int w1FC;
};
extern short D_0050AAF4_35F8 __asm__("D_0050AAF4");
extern short D_0050AB08_35F8 __asm__("D_0050AB08");
extern int D_00515B50_35F8 __asm__("D_00515B50");

extern struct G_35F8 sndgs_35F8 __asm__("sndgs");
/**
 * Applies the effect-bus configuration of one render kind, inside a critical section.
 *
 * Kind 8 sets up the SPU reverb (SNDDRV_setupSpuReverb), kind 0x100 the IOP effect (SNDDRV_setupIopEffect), kind 4 the mixer reverb:
 * MIX_startSoftwareFx with the mixer rate (+0x2A) and the bus's effect data (+0x1FC) when the kind-4 bus type (+0x1F8) is 1
 * and +0x42 is clear, else MIX_stopSoftwareFx (clearing D_00515B50 when +0x42 is clear). Called by SNDPLATFORM_init (kinds 8
 * and 4) and SNDDRV_updateFxBus.
 *
 * @param renderKind  the render kind (8, 0x100 or 4)
 */
void SNDDRV_applyFxBus(int renderKind) {
    SNDSYS_entercritical();
    if (renderKind == 8) {
        SNDDRV_setupSpuReverb(D_0050AB08_35F8);
    } else if (renderKind == 0x100) {
        SNDDRV_setupIopEffect(D_0050AAF4_35F8);
    } else if (renderKind == 4) {
        if (sndgs_35F8.s1F8 != 1 || sndgs_35F8.b42 != 0) {
            if (sndgs_35F8.b42 == 0) D_00515B50_35F8 = 0;
            MIX_stopSoftwareFx();
        } else {
            MIX_startSoftwareFx(sndgs_35F8.u2A, (unsigned char *)sndgs_35F8.w1FC);
        }
    }
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_updateFxBus);
#ifdef SKIP_ASM
/**
 * Applies a bus configuration change for one render kind (SNDDRV_applyFxBus) and returns 0.
 *
 * SNDFX_configureBuses calls it after writing a bus record; the bus number is not used.
 *
 * @param busIndex  the bus number (unused)
 * @param renderKind  the render kind
 * @return 0
 */
int SNDDRV_updateFxBus(int busIndex, int renderKind) {
    SNDDRV_applyFxBus(renderKind);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setSpuReverbLevels);
#ifdef SKIP_ASM
struct O_36C8 { char pad[0x14]; short x; short y; };
struct G_36C8 { char pad[0xCB0]; struct O_36C8 *o; };
extern struct G_36C8 SNDDRV_state_36C8[] __asm__("SNDDRV_state");
extern float D_0050AB08_36C8[] __asm__("D_0050AB08");

/**
 * Writes the kind-8 bus's pan pair to the SPU reverb output levels.
 *
 * With flag 8 and the IOP voice block set up, the bus's left/right gains (D_0050AB08 +0x0C / +0x10) times 32767 go to
 * +0x14 / +0x16 of the block. Called by SNDFX_setBusPan and SNDPLATFORM_init.
 *
 * @param busIndex  the bus number (unused)
 * @param flags  render-kind flags (8 applies)
 */
void SNDDRV_setSpuReverbLevels(int busIndex, int flags) {
    struct G_36C8 *soundState = &SNDDRV_state_36C8[0];
    if (soundState->o != 0 && (flags & 8)) {
        soundState->o->x = (int)(D_0050AB08_36C8[3] * 32767.0f);
        soundState->o->y = (int)(D_0050AB08_36C8[4] * 32767.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_lookupPanGains);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct S2_3728 { short v[2]; };
extern struct S2_3728 SNDDRV_panGainTable_3728[] __asm__("SNDDRV_panGainTable");

/**
 * Looks up a pair of pan gains for an azimuth from the 256-entry table SNDDRV_panGainTable.
 *
 * Bits 8-15 of the azimuth pick the entry; both of its shorts are divided by 32767. Used by SNDPLATFORM_setpan.
 *
 * @param azimuth  the azimuth (0x10000 = full circle)
 * @param out  receives the two gains
 */
void SNDDRV_lookupPanGains(unsigned int azimuth, float *out) {
    int i;
    for (i = 0; i < 2; i++) {
        out[i] = (float)SNDDRV_panGainTable_3728[(azimuth >> 8) & 0xFF].v[i] / 32767.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_mirrorGains);
#ifdef SKIP_ASM
/**
 * Mirrors a pair of speaker gains into the quadrant of a direction.
 *
 * Classifies the direction (@p dx, @p dy) into one of four regions by its signs and which component is larger, and the
 * gains into another by @p ang (front or rear half) and which gain is larger; negates @p x for a negative @p dx and @p
 * y for a negative @p dy, then one more axis when the two regions disagree. Used by SNDPLATFORM_setpan.
 *
 * @param ang  the azimuth
 * @param x  the first gain, adjusted in place
 * @param y  the second gain, adjusted in place
 * @param dx  the direction's x component
 * @param dy  the direction's y component
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void SNDDRV_mirrorGains(int ang, float *x, float *y, int dx, int dy) {
    int deltaRegion, flipAxis, pointRegion;
    if (dx < 0 && dy < 0) {
        deltaRegion = dx < dy ? 1 : 2;
    } else if (dx >= 0 && dy >= 0) {
        deltaRegion = dx < dy ? 2 : 1;
    } else {
        int ax = dx > -1 ? dx : -dx;
        if (dy < 0 ? -dy < ax : dy < ax)
            deltaRegion = 4;
        else
            deltaRegion = 3;
    }
    flipAxis = 0;
    if ((unsigned)(ang - 0x4000) < 0x8000) {
        pointRegion = 4;
        if (*x < *y) pointRegion = 3;
        if (deltaRegion < 3) flipAxis = (pointRegion == 3 && deltaRegion == 2) ? 1 : 2;
    } else {
        pointRegion = 1;
        if (*x < *y) pointRegion = 2;
        if (deltaRegion >= 3) flipAxis = (pointRegion == 2 && deltaRegion == 3) ? 1 : 2;
    }
    if (dx < 0) *x = -*x;
    if (dy < 0) *y = -*y;
    if (flipAxis == 1) *x = -*x;
    else if (flipAxis == 2) *y = -*y;
}
#endif

INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_setpan);

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_asyncresolvetimbre);
#ifdef SKIP_ASM
/**
 * Points a patch header's sample at its place in uploaded sample data.
 *
 * The first call (*@p firstOffset == 0) records the header's sample offset (sampleoffset[0]); the address
 * @p sampleData + (offset - first offset) is stored through the header's paudioramaddr. Called by SNDBANKI_resolvePatchSamples.
 *
 * @param patchHeader  the parsed patch header
 * @param sampleData  where the samples were uploaded
 * @param firstOffset  in/out: the offset of the first sample
 * @return 0
 */
int SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER *patchHeader, int sampleData, int *firstOffset) {
    if (*firstOffset == 0) {
        *firstOffset = patchHeader->sampleoffset[0];
    }
    *patchHeader->paudioramaddr = sampleData + (patchHeader->sampleoffset[0] - *firstOffset);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_playtimbre);
#ifdef SKIP_ASM
struct W8_3EE0 { int w; int pad; };
struct W16_3EE0 { int w; char pad[12]; };
struct T_3EE0 {
    char pad0[0x20];
    struct W8_3EE0 a[48];
    struct W16_3EE0 b[1];
};
struct E32_3EE0 { int w; char pad[28]; };
struct A_3EE0 {
    char pad0[0x840];
    struct W8_3EE0 x840[48];
    struct W8_3EE0 x9C0[(0xCB0 - 0x9C0) / 8];
    struct T_3EE0 *tbl;
    char padCB4[0xEB0 - 0xCB4];
    struct E32_3EE0 e[96];
    char pad1AB0[0x1AB8 - 0x1AB0];
    int x1AB8;
};
extern struct A_3EE0 SNDDRV_state_3EE0 __asm__("SNDDRV_state");

/**
 * Starts a timbre's voices on a channel through its render path.
 *
 * Render kind 8 (SPU): pitch (SNDPLATFORM_setpitch), pan (SNDPLATFORM_setpan), dry (SNDDRV_applyDryLevel) and send (SNDPLATFORM_setfxlevel), then
 * per voice the sample address (the header's +0x64 pointer plus the voice's offset +0x68[i]) goes to the +0xEB0 table
 * of SNDDRV_state and, tagged with a new sequence number (+0x1AB8 += 0x800000), as the key in the IOP voice block (with
 * the +0x18 twin when +0x49 is 2) and the EE copy +0x840. Kind 0x100 does the same into the +0x1A0 table without the
 * dry step. Mixer voices are set up one by one with MIX_playinit (sample data, loop points, format), get pitch, pan
 * and send on the first voice, then SNDPLATFORM_timemult, SNDDRV_setClipLevel, SNDPLATFORM_lowpass and SNDPLATFORM_highpass, and are started with
 * MIX_play. Called by SNDBANKI_playtimbre.
 *
 * @param patchHeader  the parsed patch header
 * @param base  the sample data address
 * @param id  the channel index
 * @param timeMult  the time multiplier
 * @param filterAmount  the clip level for SNDDRV_setClipLevel
 * @param lowPassCutoff  the low-pass cutoff
 * @param highPassCutoff  the high-pass cutoff
 * @return 0
 */
int SNDPLATFORM_playtimbre(struct SNDIPATCHHEADER *patchHeader, int base, int id, int timeMult, int filterAmount, int lowPassCutoff, int highPassCutoff) {
    struct CHANPUB *ch;
    int i;

    ch = &((struct CHANPUB*)sndgs.chan)[id];
    if (ch->rendermode & 8) {
        SNDPLATFORM_setpitch(id);
        SNDPLATFORM_setpan(id);
        SNDDRV_applyDryLevel(id);
        SNDPLATFORM_setfxlevel(id, 0);
        for (i = 0; i < ch->numchan; i++) {
            SNDDRV_state_3EE0.e[ch->voices[i]].w = *patchHeader->paudioramaddr + (patchHeader->sampleoffset[i] - patchHeader->sampleoffset[0]);
            SNDDRV_state_3EE0.x1AB8 += 0x800000;
            SNDDRV_state_3EE0.tbl->a[ch->voices[i]].w = SNDDRV_state_3EE0.e[ch->voices[i]].w | SNDDRV_state_3EE0.x1AB8;
            SNDDRV_state_3EE0.x840[ch->voices[i]].w = SNDDRV_state_3EE0.e[ch->voices[i]].w;
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                SNDDRV_state_3EE0.tbl->a[ch->voices[i] + 0x18].w = SNDDRV_state_3EE0.e[ch->voices[i]].w | SNDDRV_state_3EE0.x1AB8;
                SNDDRV_state_3EE0.x840[ch->voices[i] + 0x18].w = SNDDRV_state_3EE0.e[ch->voices[i]].w;
            }
        }
    } else if (ch->rendermode & 0x100) {
        SNDPLATFORM_setpitch(id);
        SNDPLATFORM_setpan(id);
        SNDPLATFORM_setfxlevel(id, 0);
        for (i = 0; i < ch->numchan; i++) {
            SNDDRV_state_3EE0.e[ch->voices[i]].w = *patchHeader->paudioramaddr + (patchHeader->sampleoffset[i] - patchHeader->sampleoffset[0]);
            SNDDRV_state_3EE0.x1AB8 += 0x800000;
            SNDDRV_state_3EE0.tbl->b[ch->voices[i] - sndgs.sso.set.voicesspu].w = SNDDRV_state_3EE0.e[ch->voices[i]].w | SNDDRV_state_3EE0.x1AB8;
            SNDDRV_state_3EE0.x9C0[ch->voices[i] - sndgs.sso.set.voicesspu].w = 0;
        }
    } else {
        for (i = 0; i < ch->numchan; i++) {
            MIX_playinit(ch->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu),
                         patchHeader->samplerep, 1,
                       base + patchHeader->sampleoffset[i], base + patchHeader->sampleoffset[0] + patchHeader->loopoffset[i], ((int*)&patchHeader->ptimestretchdata[0])[i], ch->numchan, (int)ch->frames,
                       patchHeader->sustainstart, patchHeader->sustainend, 0, 0, patchHeader->platformver, i);
        }
        SNDPLATFORM_setpitch(ch->voices[0]);
        SNDPLATFORM_setpan(ch->voices[0]);
        SNDPLATFORM_setfxlevel(ch->voices[0], 0);
        SNDPLATFORM_timemult(ch->voices[0], timeMult);
        SNDDRV_setClipLevel(ch->voices[0], filterAmount);
        SNDPLATFORM_lowpass(ch->voices[0], lowPassCutoff);
        SNDPLATFORM_highpass(ch->voices[0], highPassCutoff);
        for (i = 0; i < ch->numchan; i++) {
            MIX_play(ch->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu));
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_download);
#ifdef SKIP_ASM
/**
 * Queues an upload of sample data to sound memory with priority 10 (SNDDRV_queueUpload) and returns its handle.
 *
 * SNDbankadd uploads banks with it (play location 0x100 or 8), polling the handle with SNDPLATFORM_downloadcomplete.
 *
 * @param playLoc  the play location (render kind)
 * @param srcAddr  the source in main memory
 * @param dstAddr  the destination in sound memory
 * @param byteCount  the size in bytes
 * @return the upload handle
 */
int SNDPLATFORM_download(int playLoc, int srcAddr, int dstAddr, int byteCount) {
    return SNDDRV_queueUpload(playLoc, srcAddr, dstAddr, byteCount, 10);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_downloadcomplete);
#ifdef SKIP_ASM
/**
 * Reports whether a sound-memory upload has finished (forwards to SNDDRV_isTransferDone). SNDbankadd polls it until
 * it is non-zero.
 *
 * @param key  the upload's key
 * @return non-zero once the transfer is done
 */
int SNDPLATFORM_downloadcomplete(int key) {
    return SNDDRV_isTransferDone(key);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_getcurframe);
#ifdef SKIP_ASM
struct P_4318 { int a; int b; };
struct Q_4318 { char pad[0x18]; unsigned int v; char pad2[4]; };
extern struct Q_4318 D_0050BB98_4318[] __asm__("D_0050BB98");

/**
 * Returns a channel's current play position.
 *
 * Render kind 8 (SPU): the voice's current address (+0x840 table of SNDDRV_state) minus its sample start (+0x18 of its
 * D_0050BB98 record), * 0x1C >> 4 (SPU-ADPCM bytes to samples); kind 0x100: the voice's word in the +0x9C0 table; mixer
 * voices: MIX_getframe. Called by SNDtimeremaining.
 *
 * @param n  the channel index
 * @return the position in samples
 */
unsigned int SNDPLATFORM_getcurframe(int n) {
    struct CHANPUB *channel = &sndgs.chan[n];
    struct Q_4318 *speakerRecord = &D_0050BB98_4318[n];
    if (channel->rendermode & 8) {
        return ((((struct P_4318 *)D_0050BB98_4318)[n - 203].a - speakerRecord->v) * 0x1C) >> 4;
    }
    if (channel->rendermode & 0x100) {
        return ((struct P_4318 *)D_0050BB98_4318)[n - sndgs.sso.set.voicesspu - 155].a;
    }
    return MIX_getframe(n - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu));
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_copyToIop);
#ifdef SKIP_ASM
struct S_43C0 { int a, b, c, d; };

/**
 * Copies a block from EE memory to IOP memory with one SIF DMA, waiting for the previous one first.
 *
 * Flushes the data cache, waits until the last transfer (SNDDRV_lastIopTransfer) is done and starts the new one, remembering its
 * id; the interrupt-safe variants (iFlushCache, isceSifDmaStat, isceSifSetDma) are used when @p inInterrupt is set. Used by
 * the sound-memory transfer queue (SNDDRV_startNextTransfer, SNDDRV_queueTransfer).
 *
 * @param srcAddr  the source in EE memory
 * @param iopAddr  the destination in IOP memory
 * @param byteCount  the size in bytes
 * @param inInterrupt  non-zero when called from an interrupt handler
 */
void SNDDRV_copyToIop(int srcAddr, int iopAddr, int byteCount, int inInterrupt) {
    struct S_43C0 dmaDesc;
    dmaDesc.a = srcAddr;
    dmaDesc.c = byteCount;
    dmaDesc.b = iopAddr;
    dmaDesc.d = 0;
    if (inInterrupt != 0) {
        iFlushCache(0);
        while (isceSifDmaStat(SNDDRV_lastIopTransfer[0]) >= 0) {}
        SNDDRV_lastIopTransfer[0] = isceSifSetDma(&dmaDesc, 1);
    } else {
        FlushCache(0);
        while (sceSifDmaStat(SNDDRV_lastIopTransfer[0]) >= 0) {}
        SNDDRV_lastIopTransfer[0] = sceSifSetDma(&dmaDesc, 1);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_startNextTransfer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3); loop rewritten without the D_0050B9C8 inner label (cfg_1).


struct Dst_4450 { char b0; char pad1[0xF]; int f10; int f14; int f18; int f1C; unsigned short h20; short h22; };
extern struct Dst_4450 SNDDRV_transferCmd_4450 __asm__("SNDDRV_transferCmd");
extern void f61F0_4450(int, void *, int, int, int, int) __asm__("isceSifSendCmd");

/**
 * Starts the next queued sound-memory transfer.
 *
 * Picks among the queued entries (+0xCC8 of SNDDRV_state, 28 slots) the one with the highest priority (+0x0E), the oldest
 * (lowest id) among equals, as +0xCC1; stamps the tick (+0xCC4), DMAs its data to the IOP staging block (+0xE88 port,
 * SNDDRV_copyToIop), marks a transfer running (+0xCC2) and sends the IOP a 0x30-byte request (SNDDRV_transferCmd: id, staging
 * address, destination, size, priority) with isceSifSendCmd (from an interrupt) or sceSifSendCmd.
 *
 * @param inInterrupt  non-zero when called from an interrupt handler
 */
void SNDDRV_startNextTransfer(int inInterrupt) {
    int cnt = 0;
    unsigned best = 0xFFFFFFFF;
    unsigned char pri = 0;
    int i;
    struct sAD00Xfer *chosen;
    for (i = 0; i < 0x1C; i++) {
        struct sAD00Xfer *e = &SNDDRV_state.fCC8[i];
        if (e->key != 0) {
            cnt++;
            if (pri < e->f0E) {
                SNDDRV_state.fCC1 = i;
                best = e->key;
                pri = e->f0E;
            } else if (e->f0E == pri && e->key < best) {
                SNDDRV_state.fCC1 = i;
                best = e->key;
            }
            if (cnt >= (signed char)SNDDRV_state.fCC0) break;
        }
    }
    chosen = &SNDDRV_state.fCC8[(signed char)SNDDRV_state.fCC1];
    SNDDRV_state.fCC4 = sndgs.audiotick;
    SNDDRV_copyToIop(chosen->f04, SNDDRV_state.fE88[0].f04, chosen->f0C, inInterrupt);
    SNDDRV_state.fCC2 = 1;
    SNDDRV_transferCmd_4450.b0 = 0x30;
    SNDDRV_transferCmd_4450.f10 = 1;
    SNDDRV_transferCmd_4450.f14 = chosen->key;
    SNDDRV_transferCmd_4450.f18 = SNDDRV_state.fE88[0].f04;
    SNDDRV_transferCmd_4450.f1C = chosen->f08;
    SNDDRV_transferCmd_4450.h20 = chosen->f0C;
    SNDDRV_transferCmd_4450.h22 = chosen->f0E;
    if (inInterrupt != 0) {
        f61F0_4450(0, &SNDDRV_transferCmd_4450, 0x30, 0, 0, 0);
        return;
    }
    sceSifSendCmd(0, &SNDDRV_transferCmd_4450, 0x30, 0, 0, 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_kickTransfers);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only COP0 (disable / enable interrupts, pipeline sync, read the Status register).
#if EE_INLINE_ASM
#define DI_2B45() __asm__ volatile("di")

#define EI_2B45() __asm__ volatile("ei")

#define SYNCP_2B45() __asm__ volatile("sync.p")

#define MFC0_STATUS_2B45(v) __asm__ volatile("mfc0 %0, $12" : "=r"(v))
#else
#define EI_2B45() PlatEnableInterrupts()
#endif /* EE_INLINE_ASM */

/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
/* 16 bytes, SNDDRV_state.fE88[] */



/**
 * Starts the next sound-memory transfer if none is running and some are queued (SNDDRV_startNextTransfer).
 *
 * Outside an interrupt handler it runs with interrupts disabled. Called when a transfer is queued (SNDDRV_queueTransfer),
 * while waiting for room (SNDDRV_queueUpload) and when one completes (SNDDRV_completeTransfer).
 *
 * @param inInterrupt  non-zero when called from an interrupt handler
 */
void SNDDRV_kickTransfers(int inInterrupt) {
    int s;
    if (inInterrupt == 0) {
#if EE_INLINE_ASM
        do {
            DI_2B45();
            SYNCP_2B45();
            MFC0_STATUS_2B45(s);
        } while (s & 0x10000);
#else
        PlatDisableInterrupts();
#endif /* EE_INLINE_ASM */
    }
    if (SNDDRV_state.fCC2 == 0 && (signed char)SNDDRV_state.fCC0 > 0) {
        SNDDRV_startNextTransfer(inInterrupt);
    }
    if (inInterrupt == 0) {
        EI_2B45();
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_queueTransfer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only COP0 (disable / enable interrupts, pipeline sync, read the Status register).
#if EE_INLINE_ASM
#define DI_2B45() __asm__ volatile("di")

#define EI_2B45() __asm__ volatile("ei")

#define SYNCP_2B45() __asm__ volatile("sync.p")

#define MFC0_STATUS_2B45(v) __asm__ volatile("mfc0 %0, $12" : "=r"(v))
#else
#define EI_2B45() PlatEnableInterrupts()
#endif /* EE_INLINE_ASM */

/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
/* 16 bytes, SNDDRV_state.fE88[] */


/**
 * Queues one transfer to sound memory and returns its id.
 *
 * Rounds the size up to 64 bytes and, with interrupts disabled, takes the next transfer id (+0xCBC of SNDDRV_state, never
 * 0). Play location 0x100 copies straight to IOP memory (SNDDRV_copyToIop) and returns. Otherwise the first free slot of
 * +0xCC8 gets {id, source, destination, size, priority}, the queue count +0xCC0 grows and SNDDRV_kickTransfers starts it if
 * idle. Called by SNDDRV_queueUpload.
 *
 * @param op  the play location (0x100 for a direct copy)
 * @param srcAddr  the source in main memory
 * @param dstAddr  the destination
 * @param size  the size in bytes
 * @param priority  the priority
 * @return the id, or 0 when all 28 slots are taken
 */
int SNDDRV_queueTransfer(int op, int srcAddr, int dstAddr, int size, int priority) {
    int s, i;
    if (size & 0x3F) {
        size += 0x40;
        size &= 0xFFFFFFC0;
    }
#if EE_INLINE_ASM
    do {
        DI_2B45();
        SYNCP_2B45();
        MFC0_STATUS_2B45(s);
    } while (s & 0x10000);
#else
    PlatDisableInterrupts();
#endif /* EE_INLINE_ASM */
    SNDDRV_state.fCBC++;
    if (SNDDRV_state.fCBC == 0) {
        SNDDRV_state.fCBC = 1;
    }
    if (op == 0x100) {
        SNDDRV_copyToIop(srcAddr, dstAddr, size, 0);
        EI_2B45();
        return SNDDRV_state.fCBC;
    }
    for (i = 0; i < 28; i++) {
        struct sAD00Xfer *slot = &SNDDRV_state.fCC8[i];
        if (slot->key == 0) {
            SNDDRV_state.fCC0++;
            slot->key = SNDDRV_state.fCBC;
            slot->f04 = srcAddr;
            slot->f08 = dstAddr;
            slot->f0C = size;
            slot->f0E = priority;
            EI_2B45();
            SNDDRV_kickTransfers(0);
            return SNDDRV_state.fCBC;
        }
    }
    EI_2B45();
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_queueUpload);
#ifdef SKIP_ASM
extern volatile unsigned char SNDDRV_state_4788[] __asm__("SNDDRV_state");

/**
 * Queues a transfer to sound memory in pieces of up to 4 KB and returns the last piece's id.
 *
 * Before each piece it waits (driving SNDDRV_kickTransfers) until at least 5 of the 28 queue slots are free, then queues it
 * with SNDDRV_queueTransfer. Called by SNDPLATFORM_download.
 *
 * @param playLoc  the play location
 * @param srcAddr  the source
 * @param dstAddr  the destination
 * @param byteCount  the size in bytes
 * @param priority  the priority
 * @return the id of the last piece, or 0 for a size of 0
 */
int SNDDRV_queueUpload(int playLoc, int srcAddr, int dstAddr, int byteCount, int priority) {
    int transferId = 0;
    int chunkSize;
    int queuedCount;
    while (byteCount > 0) {
        chunkSize = 0x1000;
        if (!(byteCount > 0xFFF)) chunkSize = byteCount;
        queuedCount = SNDDRV_state_4788[0xCC0];
        while (0x1C - (signed char)queuedCount < 5) {
            SNDDRV_kickTransfers(0);
            queuedCount = SNDDRV_state_4788[0xCC0];
        }
        transferId = SNDDRV_queueTransfer(playLoc, srcAddr, dstAddr, chunkSize, priority);
        srcAddr += chunkSize;
        dstAddr += chunkSize;
        byteCount -= chunkSize;
    }
    return transferId;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_isTransferDone);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
/* 16 bytes, SNDDRV_state.fE88[] */



/**
 * Returns whether the sound-memory transfer with id @p key has finished.
 *
 * Returns 1 when nothing is queued or the id is not in the queue; otherwise 0, restarting the transfer (SNDDRV_startNextTransfer)
 * when the current one has run for more than 500 ticks. Reached through SNDPLATFORM_downloadcomplete.
 *
 * @param key  the transfer id
 * @return 1 when done, 0 while pending
 */
int SNDDRV_isTransferDone(int key) {
    int i;
    if ((signed char)SNDDRV_state.fCC0 <= 0) return 1;
    for (i = 0; i < 28; i++) {
        if (SNDDRV_state.fCC8[i].key == key) {
            if (SNDDRV_state.fCC4 + 500 < sndgs.audiotick) {
                SNDDRV_startNextTransfer(0);
            }
            return 0;
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_completeTransfer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
/* 16 bytes, SNDDRV_state.fE88[] */



/**
 * Completes a sound-memory transfer the IOP reports done and starts the next one.
 *
 * Frees the queue slot with that id, clears the running flag (+0xCC2 of SNDDRV_state), drops the queue count and calls
 * SNDDRV_kickTransfers in interrupt mode. Called from the SIF command handler SNDDRV_handleSifCommand (mode 2).
 *
 * @param key  the finished transfer's id
 */
void SNDDRV_completeTransfer(int key) {
    int i;
    for (i = 0; i < 28; i++) {
        if (SNDDRV_state.fCC8[i].key == key) {
            SNDDRV_state.fCC2 = 0;
            SNDDRV_state.fCC0--;
            SNDDRV_state.fCC8[i].key = 0;
            SNDDRV_kickTransfers(1);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_dmaToScratchpad);
#ifdef SKIP_ASM
/**
 * Copies quadwords from main memory to the scratchpad with DMA channel 9 (to SPR), the same code as DTSENC_dmaToScratchpad.
 *
 * Waits for the channel to be idle, sets MADR (0x1000D410), SADR (0x1000D480) and QWC (0x1000D420) and starts it (CHCR
 * 0x1000D400 = 0x100); flag 0x10000 waits for the end. SNDDRV_restoreScratchpad restores the DTS encoder's scratchpad area with
 * it.
 *
 * @param memAddr  the source in main memory
 * @param sprAddr  the destination in the scratchpad
 * @param qwordCount  the number of quadwords
 * @param flags  0x10000 to wait for completion
 */
void SNDDRV_dmaToScratchpad(int memAddr, int sprAddr, int qwordCount, int flags) {
    if (*(volatile int *)0x1000D400 & 0x100) {
        do {
        } while (*(volatile int *)0x1000D400 & 0x100);
    }
    *(volatile int *)0x1000D410 = memAddr;
    *(volatile int *)0x1000D480 = sprAddr;
    *(volatile int *)0x1000D420 = qwordCount;
    *(volatile int *)0x1000D400 = 0x100;
    if ((flags & 0x10000) && (*(volatile int *)0x1000D400 & 0x100)) {
        do {
        } while (*(volatile int *)0x1000D400 & 0x100);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_dmaFromScratchpad);
#ifdef SKIP_ASM
/**
 * Copies quadwords from the scratchpad to main memory with DMA channel 8 (from SPR), the same code as DTSENC_dmaFromScratchpad.
 *
 * Waits for the channel to be idle, sets MADR (0x1000D010), SADR (0x1000D080) and QWC (0x1000D020) and starts it (CHCR
 * 0x1000D000 = 0x100); flag 0x10000 waits for the end. SNDDRV_saveScratchpad saves the scratchpad area with it.
 *
 * @param sprAddr  the source in the scratchpad
 * @param memAddr  the destination in main memory
 * @param qwordCount  the number of quadwords
 * @param flags  0x10000 to wait for completion
 */
void SNDDRV_dmaFromScratchpad(int sprAddr, int memAddr, int qwordCount, int flags) {
    if (*(volatile int *)0x1000D000 & 0x100) {
        do {
        } while (*(volatile int *)0x1000D000 & 0x100);
    }
    *(volatile int *)0x1000D010 = memAddr;
    *(volatile int *)0x1000D080 = sprAddr;
    *(volatile int *)0x1000D020 = qwordCount;
    *(volatile int *)0x1000D000 = 0x100;
    if ((flags & 0x10000) && (*(volatile int *)0x1000D000 & 0x100)) {
        do {
        } while (*(volatile int *)0x1000D000 & 0x100);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_clipFreeGap);
#ifdef SKIP_ASM
extern char SNDDRV_state_4AF8[] __asm__("SNDDRV_state");

/**
 * Clips a free sound-RAM gap to the usable range (in 64-byte units).
 *
 * Raises @p start to the low limit (+0x1A9A of SNDDRV_state, shrinking the length to match) and cuts the length so the gap
 * ends by the high limit (+0x1A9C) and by the reverb work area (+0x1A9E). Used by SNDPLATFORM_memalloc and SNDPLATFORM_memlargestunused.
 *
 * @param start  in/out: the gap's start
 * @param length  in/out: the gap's length
 */
void SNDDRV_clipFreeGap(int *start, int *length) {
    char *soundState = SNDDRV_state_4AF8;
    int temp_4;
    int temp_6;
    int lo = *(unsigned short *)(soundState + 0x1A9A);

    temp_6 = *start;
    if (temp_6 < lo) {
        *start = lo;
        *length -= lo - temp_6;
    }
    if ((int)*(unsigned short *)(soundState + 0x1A9C) < *start + *length) {
        *length = *(unsigned short *)(soundState + 0x1A9C) - *start;
    }
    temp_4 = *start;
    if ((int)*(unsigned short *)(soundState + 0x1A9E) < temp_4 + *length) {
        *length = *(unsigned short *)(soundState + 0x1A9E) - temp_4;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_memalloc);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
#include "fakematch.h"
struct Blk_4B70 {
    unsigned short start;
    unsigned short size;
};
struct G_4B70 {
    char pad0000[0x1A98];
    unsigned short count;
    unsigned short base;
    unsigned short end;
    char pad1A9E[2];
    struct Blk_4B70 *list;
};
extern struct G_4B70 SNDDRV_state_4B70 __asm__("SNDDRV_state");
extern unsigned short D_0050A910_4B70 __asm__("D_0050A910");
extern void SNDDRV_clipFreeGap_4B70(int *start, int *len) __asm__("SNDDRV_clipFreeGap");
extern int sceSifAllocIopHeap_4B70(int size) __asm__("sceSifAllocIopHeap");
/**
 * Allocates sound memory for a play location and returns its address.
 *
 * Play location 0x100 takes @p size + 0x40 bytes of IOP heap (sceSifAllocIopHeap). Otherwise, while fewer than D_0050A910
 * segments are in use, it finds the first gap of the sorted segment table (+0x1AA0 of SNDDRV_state, count +0x1A98)
 * between the low and high limits, clipped by SNDDRV_clipFreeGap, that holds the size in 64-byte units, inserts the segment
 * there and returns its byte address. Called by SNDbankadd.
 *
 * @param type  the play location (0x100 IOP memory, otherwise SPU RAM)
 * @param size  the size in bytes
 * @return the address, or 0 when nothing fits
 */
// FAKEMATCH: an empty `do {} while (0);` before the in-loop call (its loop notes act as a sched barrier: retail's unscheduled
// join block, probably a disabled debug macro), a `do { ... } while (0)` around the insert block (doubles its refs of the
// GCSE-hoisted %hi(SNDDRV_state), so that pseudo outranks its loop copy: retail s5 / s6, ours swapped), and two fakematch.h
// pins: `register int s FM_REG("$3")` (slot start in the loop) and `register struct G_4B70 *g FM_REG("$4") = &SNDDRV_state_4B70;`
// for the insert block's list access (retail a0, ours v1/a1); plain form 94.61%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int SNDPLATFORM_memalloc(int type, int size) {
    int start;
    int len;
    int i;
    int j;
    register int gapStart FM_REG("$3");
    struct Blk_4B70 *segment;
    struct Blk_4B70 *prevSegment;

    i = 0;
    if (type == 0x100) return sceSifAllocIopHeap_4B70(size + 0x40);
    if (SNDDRV_state_4B70.count >= D_0050A910_4B70) return 0;
    size += 0x3F;
    size >>= 6;
    if (SNDDRV_state_4B70.count == 0) {
        start = SNDDRV_state_4B70.base;
        len = SNDDRV_state_4B70.end - SNDDRV_state_4B70.base;
        SNDDRV_clipFreeGap_4B70(&start, &len);
        if (len < size) return 0;
    } else {
        for (i = 0; i < SNDDRV_state_4B70.count; i++) {
            segment = &SNDDRV_state_4B70.list[i];
            if (i == 0) {
                gapStart = SNDDRV_state_4B70.base;
            } else {
                prevSegment = &SNDDRV_state_4B70.list[i - 1];
                gapStart = prevSegment->start;
                gapStart += prevSegment->size;
            }
            start = gapStart;
            len = segment->start - gapStart;
            do {} while (0);
            SNDDRV_clipFreeGap_4B70(&start, &len);
            if (len >= size) {
                for (j = SNDDRV_state_4B70.count; i < j; j--) SNDDRV_state_4B70.list[j] = SNDDRV_state_4B70.list[j - 1];
                goto insert;
            }
        }
        prevSegment = &SNDDRV_state_4B70.list[i - 1];
        start = prevSegment->start + prevSegment->size;
        len = SNDDRV_state_4B70.end - start;
        SNDDRV_clipFreeGap_4B70(&start, &len);
        if (len >= size) goto insert;
        return 0;
    }
insert:
    do {
        register struct G_4B70 *soundState FM_REG("$4") = &SNDDRV_state_4B70;
        segment = &soundState->list[i];
        segment->start = start;
        segment->size = size;
        SNDDRV_state_4B70.count++;
        return start << 6;
    } while (0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_memfree);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct K_4D78 { unsigned short key; unsigned short v; };
struct G_4D78 { char pad[0x1A98]; unsigned short cnt; char pad2[6]; struct K_4D78 *list; };
extern struct G_4D78 SNDDRV_state_4D78 __asm__("SNDDRV_state");
extern int sceSifFreeIopHeap_4D78(unsigned int) __asm__("sceSifFreeIopHeap");

/**
 * Frees sound memory a play location's allocation took.
 *
 * Play location 0x100 frees the IOP heap block (sceSifFreeIopHeap). Otherwise it removes the segment starting at that
 * address (in 64-byte units) from the sorted table +0x1AA0 of SNDDRV_state, closing the gap. Called by SNDbankremove.
 *
 * @param playLoc  the play location
 * @param address  the address SNDPLATFORM_memalloc returned
 * @return 0, or -8 when no segment starts there
 */
int SNDPLATFORM_memfree(int playLoc, unsigned int address) {
    int i;
    if (playLoc == 0x100) return sceSifFreeIopHeap_4D78(address);
    address >>= 6;
    for (i = 0; i < SNDDRV_state_4D78.cnt; i++) {
        struct K_4D78 *segment = &SNDDRV_state_4D78.list[i];
        if (segment->key == address) {
            SNDDRV_state_4D78.cnt--;
            for (; i < SNDDRV_state_4D78.cnt; i++) {
                SNDDRV_state_4D78.list[i] = SNDDRV_state_4D78.list[i + 1];
            }
            return 0;
        }
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_memlimits);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SNDDRV_state: the IOP sound side's state (RPC buffers, the shared voice block SNDDRV_buildIopCommandBuffer lays out, the transfer
   queue, speaker gains, sound-RAM segments, the recursive lock). Layout from every use in this unit; field names are
   their offsets. */
/* 16 bytes, SNDDRV_state.fE88[] */


/**
 * Sets the range of SPU RAM the allocator may use.
 *
 * Both limits are rounded up to 64-byte units: the start (+0x1A9A of SNDDRV_state) must be at least 321 units (0x5040,
 * past the reserved area), the end (+0x1A9C) at most 0x8000 units (2 MB); -1 selects those defaults. Called by
 * SNDSYS_setMemLimits.
 *
 * @param startAddr  the first usable byte address, or -1
 * @param endAddr  the end address, or -1
 * @return 0, or -8 for a limit out of range
 */
int SNDPLATFORM_memlimits(int startAddr, int endAddr) {
    if (startAddr == -1) {
        SNDDRV_state.f1A9A = 321;
    } else {
        startAddr = (startAddr + 0x3F) >> 6;
        if (startAddr < 321) return -8;
        SNDDRV_state.f1A9A = startAddr;
    }
    if (endAddr == -1) {
        SNDDRV_state.f1A9C = 0x8000;
    } else {
        endAddr = (endAddr + 0x3F) >> 6;
        if (endAddr > 0x8000) return -8;
        SNDDRV_state.f1A9C = endAddr;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_memlargestunused);
#ifdef SKIP_ASM
struct S_4EC8 { unsigned short a; unsigned short b; };
struct G_4EC8 { char pad[0x1A98]; unsigned short n; unsigned short lo; unsigned short hi; unsigned short max; struct S_4EC8 *segs; };
extern struct G_4EC8 SNDDRV_state_4EC8 __asm__("SNDDRV_state");
int f_4EC8(int *out) __asm__("SNDPLATFORM_memlargestunused");
/**
 * Finds the largest free block of SPU RAM and returns its size.
 *
 * Checks every gap of the segment table (+0x1AA0 of SNDDRV_state) clipped by SNDDRV_clipFreeGap: the whole low-to-high range
 * when nothing is allocated, else before, between and after the segments (up to +0x1A9E). Likely bug: the gap before
 * the first segment is measured from the segment's own start with the fixed 321 as low limit (len = start - 321), not
 * from +0x1A9A. Called by SNDSYS_getLargestUnusedMem.
 *
 * @param out  receives the block's byte address
 * @return the block's size in bytes
 */
int f_4EC8(int *out) {
    int start;
    int len;
    int best = 0;
    int i;
    struct S_4EC8 *seg;
    struct S_4EC8 *prev;

    if (SNDDRV_state_4EC8.n == 0) {
        start = SNDDRV_state_4EC8.lo;
        len = SNDDRV_state_4EC8.hi - SNDDRV_state_4EC8.lo;
        SNDDRV_clipFreeGap(&start, &len);
        best = len;
        *out = start;
    } else {
        for (i = 0; i < SNDDRV_state_4EC8.n; i++) {
            seg = &SNDDRV_state_4EC8.segs[i];
            if (i == 0) {
                start = seg->a;
                len = seg->a - 321;
                SNDDRV_clipFreeGap(&start, &len);
                if (best < len) {
                    best = len;
                    *out = start;
                }
            } else {
                prev = &SNDDRV_state_4EC8.segs[i - 1];
                start = prev->a + prev->b;
                len = seg->a - start;
                SNDDRV_clipFreeGap(&start, &len);
                if (best < len) {
                    best = len;
                    *out = start;
                }
            }
        }
        prev = &SNDDRV_state_4EC8.segs[i - 1];
        start = prev->a + prev->b;
        len = SNDDRV_state_4EC8.max - start;
        SNDDRV_clipFreeGap(&start, &len);
        if (best < len) {
            best = len;
            *out = start;
        }
    }
    *out <<= 6;
    return best << 6;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_filteradd);
#ifdef SKIP_ASM
/**
 * Adds a custom filter to each software-mixer voice of a channel.
 *
 * Only render kind 4 (mixer) channels: each voice's mixer index, its position in the channel and the descriptor go to
 * MIX_filteradd, which builds the filter and links it into the voice's chain. Reached through SNDCTRL_filteradd, which
 * SNDSTRMI_startstream calls with the stream's first track record.
 *
 * @param channelIndex  the channel index
 * @param filterDesc  the filter descriptor (+0x00 parameter, +0x04 state size, +0x08 order, +0x0C init, +0x10 process, +0x14
 * release)
 * @return 0, or -7 for a channel that is not on the mixer
 */
int SNDPLATFORM_filteradd(int channelIndex, SNDFILTERDEF *filterDesc) {
    struct CHANPUB *channel;
    int i;
    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & 4) {
        for (i = 0; i < channel->numchan; i++)
            MIX_filteradd(channel->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), i, filterDesc);
        return 0;
    }
    return -7;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_filterremove);
#ifdef SKIP_ASM
/**
 * Removes a custom filter from each software-mixer voice of a channel: the one with the given order (MIX_filterremove).
 *
 * Only render kind 4 (mixer) channels; reached through SNDCTRL_filterremove.
 *
 * @param channelIndex  the channel index
 * @param filterOrder  the filter's order (+0x18 of the node)
 * @return 0
 */
int SNDPLATFORM_filterremove(int channelIndex, int filterOrder) {
    struct CHANPUB *channel;
    int i;
    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & 4) {
        for (i = 0; i < channel->numchan; i++)
            MIX_filterremove(channel->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu), filterOrder);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_outputlatency);
#ifdef SKIP_ASM
/**
 * Returns the platform's output latency: always 0 on PS2.
 *
 * SNDPROFILE_outputlatency returns it when the system is started.
 *
 * @return 0
 */
int SNDPLATFORM_outputlatency(void) {
    return 0;
}
#endif
