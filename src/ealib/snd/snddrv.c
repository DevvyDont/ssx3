#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/snddrv.h"
#include "ealib/dtsenc.h"
#include "ealib/ealib.h"
#include "ealib/eedma.h"
#include "ealib/mix.h"
#include "ealib/sfilter.h"
#include "ealib/system.h"
#include "libc.h"
#include "sce/eekernel.h"
#include "sce/libgraph.h"
#include "sce/sifdev.h"
#include "pc_hook.h"
#include "fakematch.h"

// The PS2's sound driver, the EE's side (ealib/snddrv.h). Many of these functions were matched in peak3project's
// (github.com/peak3project/ssx3) and candidtheartist's (github.com/candidtheartist/ssx3) forks.

#ifdef SKIP_ASM
// A voice of the software mixer, from its number among all of the driver's voices: the SPU2's come first, then the
// IOP's.
#define MIXERVOICE(voice) ((voice) - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu))

// `di` can be missed; the EE's manual has it repeated until the status register says so.
static __inline__ void disableInterrupts(void) {
#if EE_INLINE_ASM
    int status;
    do {
        __asm__ volatile("di");
        __asm__ volatile("sync.p");
        __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    } while (status & 0x10000);
#else
    PlatDisableInterrupts();
#endif /* EE_INLINE_ASM */
}

static __inline__ void enableInterrupts(void) {
#if EE_INLINE_ASM
    __asm__ volatile("ei");
#else
    PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setVu0MacFlags);
#ifdef SKIP_ASM
// Puts VU0's MAC flags back: nothing can write them, so four products are formed that set the same ones.
void SNDDRV_setVu0MacFlags(int flags) {
    float lhs[4] __attribute__((aligned(16)));
    float rhs[4] __attribute__((aligned(16)));
    int i;

    for (i = 0; i < 4; i++) {
        float value;
        if ((flags & 0x8800) == 0) {        // no overflow, no underflow
            value = 0.0f;
            if (!(flags & 8)) {             // not zero
                value = 1.0f;
            }
        } else {
            value = 1.0e-30f;
            if (!(flags & 8)) {
                value = 1.0e30f;
            }
        }
        lhs[i] = value;
        if (flags & 0x80) {                 // negative
            value = -value;
        }
        rhs[i] = value;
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
    // The host has no VU0 MAC flags.
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_saveVu0);
#ifdef SKIP_ASM
// Keeps VU0's registers while the thread uses it: vf1..vf31, then the accumulator, then the MAC flags. EA's slip: where
// the status flags should be read it writes them instead (ctc2 for cfc2), so the MAC flags are kept twice.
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
void SNDDRV_restoreVu0(void* buf)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "daddu      $8, %0, $0\n"
        "lqc2       $vf1, 0x1F0($8)\n"
        "vaddax.xyzw ACC, $vf1, $vf0x\n"
        "lqc2       $vf1, 0x0($8)\n"
        "lqc2       $vf2, 0x10($8)\n"
        "lqc2       $vf3, 0x20($8)\n"
        "lqc2       $vf4, 0x30($8)\n"
        "lqc2       $vf5, 0x40($8)\n"
        "lqc2       $vf6, 80($8)\n"
        ".set pop\n"
        :
        : "r"(buf)
        : "$8", "$9", "memory");
#else
    // The host has no VU0 register state to restore.
#endif /* EE_INLINE_ASM */
    SNDDRV_setVu0MacFlags(*(int*)((char*)buf + 0x200));
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "daddu      $8, %0, $0\n"
        "lqc2       $vf7, 0x60($8)\n"
        "lqc2       $vf8, 0x70($8)\n"
        "lqc2       $vf9, 0x80($8)\n"
        "lqc2       $vf10, 144($8)\n"
        "lqc2       $vf11, 160($8)\n"
        "lqc2       $vf12, 176($8)\n"
        "lw         $9, 516($8)\n"
        "lqc2       $vf13, 0xC0($8)\n"
        "lqc2       $vf14, 208($8)\n"
        "ctc2.ni    $9, $vi16\n"
        "lqc2       $vf15, 0xE0($8)\n"
        "lqc2       $vf16, 0xF0($8)\n"
        "lqc2       $vf17, 0x100($8)\n"
        "lqc2       $vf18, 272($8)\n"
        "lqc2       $vf19, 288($8)\n"
        "lqc2       $vf20, 304($8)\n"
        "lqc2       $vf21, 320($8)\n"
        "lqc2       $vf22, 336($8)\n"
        "lqc2       $vf23, 352($8)\n"
        "lqc2       $vf24, 368($8)\n"
        "lqc2       $vf25, 0x180($8)\n"
        "lqc2       $vf26, 400($8)\n"
        "lqc2       $vf27, 416($8)\n"
        "lqc2       $vf28, 432($8)\n"
        "lqc2       $vf29, 0x1C0($8)\n"
        "lqc2       $vf30, 464($8)\n"
        "lqc2       $vf31, 0x1E0($8)\n"
        ".set pop\n"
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
// The DTS encoder works in the scratchpad, which the game uses too: the thread keeps the game's data and the state of
// the two DMA channels, and puts them back after its work.
void SNDDRV_saveScratchpad(void) {
    SNDDRV_state.scratchDma[0] = *D8_MADR;
    SNDDRV_state.scratchDma[1] = *D8_SADR;
    SNDDRV_state.scratchDma[2] = *D8_QWC;
    SNDDRV_state.scratchDma[3] = *D9_MADR;
    SNDDRV_state.scratchDma[4] = *D9_TADR;
    SNDDRV_state.scratchDma[5] = *D9_SADR;
    SNDDRV_state.scratchDma[6] = *D9_QWC;
    SNDDRV_dmaFromScratchpad(sndgs.sso.set.fastramaddr, SNDDRV_state.scratchBuf, SNDDRV_state.scratchSave >> 4,
                             kSCRATCHDMA_WAIT);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_restoreScratchpad);
#ifdef SKIP_ASM
void SNDDRV_restoreScratchpad(void) {
    struct SndDrvState *state = &SNDDRV_state;

    SNDDRV_dmaToScratchpad(state->scratchBuf, sndgs.sso.set.fastramaddr, state->scratchSave >> 4, kSCRATCHDMA_WAIT);
    *D8_MADR = state->scratchDma[0];
    *D8_SADR = state->scratchDma[1];
    *D8_QWC = state->scratchDma[2];
    *D9_MADR = state->scratchDma[3];
    *D9_TADR = state->scratchDma[4];
    *D9_SADR = state->scratchDma[5];
    *D9_QWC = state->scratchDma[6];
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_callIopRpc);
#ifdef SKIP_ASM
// Calls a function of the IOP's driver (kSNDDRVRPC_*), once the call before it is over. Only the effect's data is sent
// without waiting for the answer.
void SNDDRV_callIopRpc(int rpcFunction, void *sendData, int sendSize) {
    volatile int i;
    int noWait = rpcFunction == kSNDDRVRPC_EFFECT;

    if (sendSize) {
        Util_MemCpy(SNDDRV_state.rpcSend, sendData, sendSize);
    }
    while (sceSifCheckStatRpc(&SNDDRV_state.rpcClient)) {
        for (i = 0; i < 10000; i++) {
        }
    }
    sceSifCallRpc(&SNDDRV_state.rpcClient, rpcFunction, noWait, SNDDRV_state.rpcSend, sendSize, 0, 0, 0, 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_mixvoicefree);
#ifdef SKIP_ASM
// The software mixer's callback (MIXCONFIG): one of its voices has ended.
void SNDDRV_mixvoicefree(int mixerVoice) {
    SNDVOICEI_free(mixerVoice + sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_getvoicerange);
#ifdef SKIP_ASM
// The voices a render mode can play on: [*minVoice, *maxVoice).
void SNDPLATFORM_getvoicerange(int renderMode, int *minVoice, int *maxVoice) {
    if (renderMode & kSNDRENDER_SPU) {
        *minVoice = 0;
        *maxVoice = sndgs.sso.set.voicesspu;
        return;
    }
    if (renderMode & kSNDRENDER_IOP) {
        SNDGLOBALSTATE *state = &sndgs;
        *minVoice = state->sso.set.voicesspu;
        *maxVoice = state->sso.set.voicesspu + state->sso.set.voicesiopcpu;
        return;
    }
    if (renderMode & kSNDRENDER_MAINCPU) {
        SNDGLOBALSTATE *state = &sndgs;
        *minVoice = state->sso.set.voicesspu + state->sso.set.voicesiopcpu;
        *maxVoice = state->voicestotal;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_outputcaps);
#ifdef SKIP_ASM
#define DEGREES(d) ((unsigned short)((d) * 65536 / 360))

// What the PS2 can do, and the options it starts with (SNDSYS_getopts asks once).
int SNDPLATFORM_outputcaps(void) {
    sndgs.sso.cap.unk_0C = 0;
    sndgs.sso.cap.outputratemin = 24000;
    sndgs.sso.cap.voicesmaincpumax = 32;
    sndgs.sso.cap.outputratemax = 48000;
    sndgs.sso.cap.voicesiopcpumax = 16;
    sndgs.sso.cap.outputchannelsmax = 5;
    sndgs.sso.cap.outputchannelsmin = 1;
    sndgs.sso.set.outputspdifmode = kSNDSPDIF_Pcm;
    sndgs.sso.cap.voicesspumax = 48;
    sndgs.sso.cap.rendermode[0] = 0x20 | kSNDRENDER_SPU;
    sndgs.sso.cap.numrendermodes = 6;
    sndgs.sso.set.useeax = 0;
    sndgs.sso.set.voicesmaincpu = 8;
    sndgs.sso.cap.rendermode[3] = 0x40 | kSNDRENDER_SPU;
    sndgs.sso.cap.rendermode[1] = 0x20 | kSNDRENDER_MAINCPU;
    sndgs.sso.cap.rendermode[4] = 0x40 | kSNDRENDER_MAINCPU;
    sndgs.sso.cap.rendermode[2] = 0x20 | kSNDRENDER_IOP;
    sndgs.sso.set.voicesiopcpu = 8;
    sndgs.sso.set.rendermode[0] = 0x20 | kSNDRENDER_SPU;
    sndgs.sso.set.rendermode[1] = 0x20 | kSNDRENDER_MAINCPU;
    sndgs.sso.set.outputrate = 48000;
    sndgs.sso.cap.rendermode[5] = 0x40 | kSNDRENDER_IOP;
    sndgs.sso.set.numrendermodes = 3;
    sndgs.sso.set.rendermode[2] = 0x20 | kSNDRENDER_IOP;
    sndgs.sso.set.voicesspu = 48;
    sndgs.sso.set.maxstreams = 8;
    sndgs.sso.set.outputrateiopcpu = 48000;
    sndgs.sso.set.outputchannels = 2;
    sndgs.sso.set.routemaincpufxtoiopcpu = 0;
    sndgs.sso.set.resamplequality = 25;
    sndgs.sso.set.loadiopmodules = 1;
    sndgs.sso.set.iopmodulepath = SNDDRV_defaultModulePath;
    sndgs.sso.set.iopcpuresamplequality = 25;
    // the speakers' angles, for one output to five
    sndgs.sso.set.virtualspkrcfg3d[0][0] = 0;
    sndgs.sso.set.virtualspkrcfg3d[1][0] = DEGREES(90);
    sndgs.sso.set.virtualspkrcfg3d[1][1] = DEGREES(270);
    sndgs.sso.set.virtualspkrcfg3d[2][0] = DEGREES(60);
    sndgs.sso.set.virtualspkrcfg3d[2][1] = DEGREES(180);
    sndgs.sso.set.virtualspkrcfg3d[2][2] = DEGREES(300);
    sndgs.sso.set.virtualspkrcfg3d[3][0] = DEGREES(45);
    sndgs.sso.set.virtualspkrcfg3d[3][1] = DEGREES(135);
    sndgs.sso.set.virtualspkrcfg3d[3][2] = DEGREES(225);
    sndgs.sso.set.virtualspkrcfg3d[3][3] = DEGREES(315);
    sndgs.sso.set.virtualspkrcfg3d[4][0] = 0;
    sndgs.sso.set.virtualspkrcfg3d[4][1] = DEGREES(45);
    sndgs.sso.set.virtualspkrcfg3d[4][2] = DEGREES(135);
    sndgs.sso.set.virtualspkrcfg3d[4][3] = DEGREES(225);
    sndgs.sso.set.virtualspkrcfg3d[4][4] = DEGREES(315);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_outputset);
#ifdef SKIP_ASM
// Takes the options that SNDSYS_setopts has put into sndgs: brings them into what the PS2 can do. Once the system runs,
// only the resamplers' quality and the output channels can change, and with another S/PDIF mode nothing does.
int SNDPLATFORM_outputset(void) {
    struct SNDSYSSET *options = &sndgs.sso.set;
    struct SNDSYSSET requested;
    int i;

    requested = *options;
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
    if (requested.outputspdifmode & kSNDSPDIF_Dts) {
        requested.voicesspu = kDTSTWIN;     // each takes two of the SPU2's
        if (requested.outputchannels < 4) {
            requested.outputchannels = 4;
        }
    }
    if (requested.outputspdifmode & kSNDSPDIF_Pcm) {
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
    if (requested.maxstreams > 32) {
        requested.maxstreams = 32;
    }
    MIX_setresamplequality(requested.resamplequality);
    if (sndgs.sso.set.fastramaddr && ((unsigned int)requested.fastramaddr & 0xF)) {
        requested.fastramaddr = (void *)((((unsigned int)requested.fastramaddr + 0xF) >> 4) << 4);
        requested.fastramsize -= 0x10;
    }
    if (sndgs.installed) {
        sndgs.sso.set.resamplequality = requested.resamplequality;
        sndgs.sso.set.iopcpuresamplequality = requested.iopcpuresamplequality;
        SNDDRV_state.voiceBlock->iopResampleQuality = requested.iopcpuresamplequality;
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
// Frees the voices that the IOP says have ended. A key it has not taken yet is no news about the old sound: such a
// voice counts as playing.
void SNDDRV_getEndedVoices(void) {
    int i;
    int j;
    int voice;

    for (i = 0; i < sndgs.sso.set.voicesspu; i++) {
        if (SNDDRV_state.voiceBlock->spu[i].key != 0 && sndgs.chan[i].masterchan == -1) {
            if (SNDDRV_state.reply.spu[i].key != SNDDRV_state.voiceBlock->spu[i].key) {
                SNDDRV_state.reply.spu[i].addr = SNDDRV_state.voiceBlock->spu[i].key & kKEY_ADDRESS;
            }
            if (SNDDRV_state.reply.spu[i].addr == 0) {
                for (j = 0; j < sndgs.chan[i].numchan; j++) {
                    voice = sndgs.chan[i].voices[j];
                    SNDDRV_state.voiceBlock->spu[voice].key = 0;
                    SNDVOICEI_free(voice);
                    if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                        SNDDRV_state.voiceBlock->spu[voice + kDTSTWIN].key = 0;
                    }
                }
            }
        }
    }
    for (i = 0; i < sndgs.sso.set.voicesiopcpu; i++) {
        if (SNDDRV_state.voiceBlock->iop[i].key != 0 && sndgs.chan[i + sndgs.sso.set.voicesspu].masterchan == -1) {
            if (SNDDRV_state.reply.iop[i].key != SNDDRV_state.voiceBlock->iop[i].key) {
                SNDDRV_state.reply.iop[i].pos = 0;
            }
            if (SNDDRV_state.reply.iop[i].pos == -1) {
                for (j = 0; j < sndgs.chan[i + sndgs.sso.set.voicesspu].numchan; j++) {
                    voice = sndgs.chan[i + sndgs.sso.set.voicesspu].voices[j];
                    SNDDRV_state.voiceBlock->iop[voice - sndgs.sso.set.voicesspu].key = 0;
                    SNDVOICEI_free(voice);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_handleSifCommand);
#ifdef SKIP_ASM
// The IOP's commands, in an interrupt: it wants the next buffer, or a piece of sample data has arrived.
void SNDDRV_handleSifCommand(struct SndIopCmd *command) {
    switch (command->mode) {
    case kSNDDRVCMD_TRANSFERDONE:
        SNDDRV_completeTransfer(command->value);
        return;
    case kSNDDRVCMD_NONE:
        break;
    case kSNDDRVCMD_TICK:
        SNDDRV_state.bufDma.addr = command->value;
        iSignalSema(SNDDRV_state.sema);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_appendString);
#ifdef SKIP_ASM
void SNDDRV_appendString(char *dst, char *src) {
    while (*dst) {
        dst++;
    }
    while (*src) {
        *dst++ = *src++;
    }
    *dst = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_buildIopCommandBuffer);
#ifdef SKIP_ASM
// Lays out the command buffer, block after block (kSNDDRVBLOCK_*); from then on the thread and the voices' functions
// write into the places kept here. It is written through its uncached mirror, so that the DMA sees it.
//
// FAKEMATCH: `word`, set and never used in the DTS block; without it 99.23%.
void SNDDRV_buildIopCommandBuffer(void) {
    int frames;
    int len;
    int *word;
    unsigned short *pcmSize;
    int channels;
    int i;

    SNDDRV_state.buf = (char *)((int)SNDDRV_commandBuffer | 0x20000000);
    PC_HOOK(snd_command_buffer, &SNDDRV_state.buf);
    memset(SNDDRV_state.buf, 0, kSNDDRV_COMMANDBUFFERSIZE);
    len = frames = (sndgs.sso.set.outputrate << 9) / 48000;
    SNDDRV_state.pos = 0;
    *(int *)(SNDDRV_state.buf + SNDDRV_state.pos) = kSNDDRVBLOCK_HEADER;
    SNDDRV_state.pos += 4;
    SNDDRV_state.header = (int *)(SNDDRV_state.buf + SNDDRV_state.pos);
    SNDDRV_state.pos += 0xC;

    *(int *)(SNDDRV_state.buf + SNDDRV_state.pos) = kSNDDRVBLOCK_VOICES;
    SNDDRV_state.pos += 4;
    word = (int *)(SNDDRV_state.buf + SNDDRV_state.pos);
    SNDDRV_state.pos += 4;
    SNDDRV_state.voiceBlock = (struct VoiceBlock *)(SNDDRV_state.buf + SNDDRV_state.pos);
    *word = sizeof(struct VoiceBlock);
    SNDDRV_state.pos += sizeof(struct VoiceBlock);
    while (SNDDRV_state.pos & 0xF) {
        SNDDRV_state.pos++;
        (*word)++;
    }

    if (sndgs.sso.set.routemaincpufxtoiopcpu) {
        *(int *)(SNDDRV_state.buf + SNDDRV_state.pos) = kSNDDRVBLOCK_FXSEND;
        SNDDRV_state.pos += 0x10;
        MIX_setFxSendOutput((int *)(SNDDRV_state.buf + SNDDRV_state.pos));
        SNDDRV_state.pos += frames * sizeof(float);
    }

    *(int *)(SNDDRV_state.buf + SNDDRV_state.pos) = kSNDDRVBLOCK_PCM;
    SNDDRV_state.pos += 4;
    pcmSize = (unsigned short *)(SNDDRV_state.buf + SNDDRV_state.pos);
    SNDDRV_state.pos += 0xC;
    channels = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
    for (i = 0; i < channels; i++) {
        SNDDRV_state.pcm[i] = (short *)(SNDDRV_state.buf + (SNDDRV_state.pos + i * len * 2));
    }
    *pcmSize = len * ((sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe) << 1);
    if (sndgs.sso.set.outputchannels == 1) {        // the thread copies the one channel to the other
        SNDDRV_state.pcm[1] = (short *)(SNDDRV_state.buf + (SNDDRV_state.pos + frames * 2));
        *pcmSize += frames * 2;
    }
    SNDDRV_state.pos += *pcmSize;

    if (sndgs.sso.set.outputspdifmode & kSNDSPDIF_Dts) {
        *(int *)(SNDDRV_state.buf + SNDDRV_state.pos) = kSNDDRVBLOCK_DTS;
        SNDDRV_state.pos += 4;
        word = (int *)(SNDDRV_state.buf + SNDDRV_state.pos);
        SNDDRV_state.pos += 0xC;
        SNDDRV_state.dtsBlock = SNDDRV_state.buf + SNDDRV_state.pos;
        SNDDRV_state.pos += 0x800;
    }

    *(int *)(SNDDRV_state.buf + SNDDRV_state.pos) = kSNDDRVBLOCK_TRAILER;
    SNDDRV_state.pos += 4;
    SNDDRV_state.trailer = (int *)(SNDDRV_state.buf + SNDDRV_state.pos);
    SNDDRV_state.pos += 0xC;
    *(int *)(SNDDRV_state.buf + SNDDRV_state.pos) = kSNDDRVBLOCK_END;
    SNDDRV_state.pos += 0x10;
    SNDDRV_state.header[1] = SNDDRV_state.pos;
    SNDDRV_state.bufDma.data = (unsigned int)SNDDRV_commandBuffer;
    SNDDRV_state.bufDma.mode = 0;
    SNDDRV_state.bufDma.size = SNDDRV_state.pos;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_vblankHandler);
#ifdef SKIP_ASM
int SNDDRV_vblankHandler(void) {
    sndgs.updatetick = sndgs.updatetick + 1;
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
// The sound thread: each time the IOP asks for a buffer it runs the timers' clients, frees the voices that have ended,
// mixes the software voices into the buffer and sends it.
void SNDDRV_thread(void) {
    for (;;) {
        WaitSema(SNDDRV_state.sema);
        if (SNDDRV_state.started == 0) {
            continue;
        }
        gMutexLockFn();
        if (sndgs.profileenter != 0) {
            sndgs.profileenter();
        }
        SNDSYSI_timerservice(94);           // 48000 / 512 buffers a second
        if (SNDDRV_state.vblankHandler < 0) {
            sndgs.updatetick++;
        }
        SNDSYSI_variabletimerservice();
        Util_MemCpy(&SNDDRV_state.reply, &SNDDRV_state.replyIn, sizeof(struct IopReply));
        SNDDRV_getEndedVoices();
        SNDDRV_saveVu0(SNDDRV_vu0Save);
        if (SNDDRV_state.scratchSave != 0) {
            SNDDRV_saveScratchpad();
        }
        MIX_audio(SNDDRV_state.pcm, SNDDRV_state.frameLength);
        if (sndgs.sso.set.outputspdifmode & kSNDSPDIF_Dts) {
            SNDDRV_dtsEncodeFrame(SNDDRV_state.dtsInput, SNDDRV_state.dtsBlock, SNDDRV_state.dtsWork);
        } else if (sndgs.sso.set.outputchannels == 1) {
            Util_MemCpy(SNDDRV_state.pcm[1], SNDDRV_state.pcm[0], SNDDRV_state.frameLength << 1);
        }
        if (SNDDRV_state.scratchSave != 0) {
            SNDDRV_restoreScratchpad();
        }
        SNDDRV_restoreVu0(SNDDRV_vu0Save);
        SNDPKTPLAYI_flushcallbackdata();
        *SNDDRV_state.header = sndgs.servertick;
        *SNDDRV_state.trailer = sndgs.servertick;
        FlushCache(0);
        disableInterrupts();
        sceSifSetDma(&SNDDRV_state.bufDma, 1);
        enableInterrupts();
        if (sndgs.profileleave != 0) {
            sndgs.profileleave();
        }
        gMutexUnlockFn();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_init);
#ifdef SKIP_ASM
// Starts the driver: its memory, the IOP's modules, the thread, the mixer, the IOP's side.
int SNDPLATFORM_init(void) {
    char path[0x80];
    struct MIXCONFIG mixConfig;
    int stateSize;
    int workSize;
    int rate;
    char *dtsState;
    int size;
    char *base;
    unsigned int i;

    SNDDRV_state.scratchSave = 0;
    SNDSYS_entercritical();
    SNDDRV_state.segments = SNDMEMI_alloc(sndgs.sso.set.maxbanks * sizeof(struct SpuSegment));
    rate = sndgs.sso.set.outputrate;
    if (rate == 24000) {
        SNDDRV_state.frameLength = 0x100;
    } else if (rate == 36000) {
        SNDDRV_state.frameLength = 0x180;
    } else {
        SNDDRV_state.frameLength = 0x200;
    }
    SNDDRV_buildIopCommandBuffer();
    SNDDRV_state.voiceBlock->dryMask = 0xFFFFFFFFFFFFUL;        // all 48
    if (sndgs.sso.set.outputspdifmode & kSNDSPDIF_Dts) {
        if (sndgs.sso.set.outputchannels == 5) {
            SNDDRV_dtsGetBufferSizes(kDTS_5_1, sndgs.sso.set.dtsquality, &stateSize, &workSize);
        } else {
            SNDDRV_dtsGetBufferSizes(kDTS_4_0, sndgs.sso.set.dtsquality, &stateSize, &workSize);
        }
        if (sndgs.sso.set.fastramaddr != 0 && workSize < sndgs.sso.set.fastramsize) {
            dtsState = SNDMEMI_alloc(stateSize);
            SNDDRV_state.dtsState = dtsState;
            SNDDRV_state.dtsWork = sndgs.sso.set.fastramaddr;
            SNDDRV_state.scratchSave = workSize;
        } else {
            SNDDRV_state.dtsState = SNDMEMI_alloc(stateSize + workSize);
            SNDDRV_state.dtsWork = SNDDRV_state.dtsState + stateSize;
        }
        if (sndgs.sso.set.outputchannels == 5) {
            SNDDRV_dtsInit(kDTS_5_1, sndgs.sso.set.dtsquality, SNDDRV_state.dtsState);
        } else {
            SNDDRV_dtsInit(kDTS_4_0, sndgs.sso.set.dtsquality, SNDDRV_state.dtsState);
        }
        size = ((sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe) << 10) + 0x40;
        SNDDRV_state.dtsInputMem = SNDMEMI_alloc(size);
        memset(SNDDRV_state.dtsInputMem, 0, size);
        base = (char *)(((unsigned int)(SNDDRV_state.dtsInputMem + 0x3F) >> 6) << 6);
        SNDDRV_state.dtsInputBase = base;
        if (sndgs.sso.set.outputchannels == 4) {
            SNDDRV_state.dtsInput[1] = base;
            SNDDRV_state.dtsInput[0] = base + 0xC00;
            SNDDRV_state.dtsInput[2] = base + 0x800;
            SNDDRV_state.dtsInput[3] = base + 0x400;
        } else {
            SNDDRV_state.dtsInput[0] = base;
            SNDDRV_state.dtsInput[1] = base + 0x1000;
            SNDDRV_state.dtsInput[2] = base + 0x400;
            SNDDRV_state.dtsInput[3] = base + 0xC00;
            SNDDRV_state.dtsInput[4] = base + 0x800;
            SNDDRV_state.dtsInput[5] = base + 0x1400;
        }
    }
    SNDDRV_setSpuReverbLevels(0, kSNDRENDER_SPU);
    SNDDRV_state.voiceBlock->iopResampleQuality = sndgs.sso.set.iopcpuresamplequality;
    SNDDRV_state.low = kSPUFIRSTUNIT;
    SNDDRV_state.high = kSPUENDUNIT;
    SNDSYS_leavecritical();
    SNDDRV_threadSemaParam.maxCount = 1;
    SNDDRV_threadSemaParam.initCount = 0;
    SNDDRV_state.sema = CreateSema(&SNDDRV_threadSemaParam);
    if (SNDDRV_iopStarted == 0) {
        sceSifInitRpc(0);
        sceSifInitIopHeap();
    }
    if (sndgs.sso.set.loadiopmodules != 0 && SNDDRV_iopStarted == 0) {
        path[0] = 0;
        SNDDRV_appendString(path, sndgs.sso.set.iopmodulepath);
        SNDDRV_appendString(path, "libsd.irx");
        if (sceSifLoadModule(path, 0, 0) < 0 &&
            sceSifLoadModule("host0:/usr/local/sce/iop/modules/libsd.irx", 0, 0) < 0) {
            return -1;
        }
        path[0] = 0;
        SNDDRV_appendString(path, sndgs.sso.set.iopmodulepath);
        SNDDRV_appendString(path, "snddrv.irx");
        if (sceSifLoadModule(path, 0, 0) < 0 && sceSifLoadModule("host0:snddrv.irx", 0, 0) < 0) {
            return -1;
        }
    }
    for (i = 0; i < 1; i++) {
        SNDDRV_state.port[i].iopBlock = sceSifAllocIopHeap(0x1000);
        SNDDRV_state.port[i].unk_C = 0;
    }
    SNDDRV_threadParam.entry = SNDDRV_thread;
    SNDDRV_threadParam.stack = SNDDRV_threadStack;
    SNDDRV_threadParam.stackSize = sizeof(SNDDRV_threadStack);
    SNDDRV_threadParam.initPriority = 6;
    SNDDRV_threadParam.gpReg = "CPAT";
    SNDDRV_threadParam.option = 0;
    SNDDRV_threadId = CreateThread(&SNDDRV_threadParam);
    StartThread(SNDDRV_threadId, 0);
    ChangeThreadPriority(GetThreadId(), 100);
    SNDDRV_applyFxBus(kSNDRENDER_SPU);
    SNDDRV_applyFxBus(kSNDRENDER_MAINCPU);
    for (i = 0; i < sndgs.sso.set.numrendermodes; i++) {
        if (sndgs.sso.set.rendermode[i] & kSNDRENDER_MAINCPU) {
            mixConfig.outputchannels = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
            mixConfig.inputchannels = sndgs.sso.set.voicesmaincpu;
            mixConfig.outputrate = sndgs.sso.set.outputrate;
            mixConfig.chanovercallback = SNDDRV_mixvoicefree;
            mixConfig.outputinterleaved = 0;
            MIX_create(&mixConfig);
            break;
        }
    }
    if (sndgs.sso.set.fastramaddr != 0 && sndgs.sso.set.fastramsize - sndmixfastramleft > SNDDRV_state.scratchSave) {
        SNDDRV_state.scratchSave = sndgs.sso.set.fastramsize - sndmixfastramleft;
    }
    if (SNDDRV_state.scratchSave != 0) {
        SNDSYS_entercritical();
        SNDDRV_state.scratchBuf = SNDMEMI_alloc(SNDDRV_state.scratchSave + 0x10);
        SNDSYS_leavecritical();
    }
    if (SNDDRV_iopStarted == 0) {
        disableInterrupts();
        sceSifSetCmdBuffer(SNDDRV_cmdHandlers, 0x10);
        sceSifAddCmdHandler(1, SNDDRV_handleSifCommand, SNDDRV_cmdHandlerData);
        enableInterrupts();
        do {
            if (sceSifBindRpc(&SNDDRV_state.rpcClient, 0x534E44, 0) < 0) {      // "SND"
                return -1;
            }
        } while (SNDDRV_state.rpcClient.serve == 0);
    }
    if (sndgs.sso.set.updateperiod == -1.0f) {
        sndgs.updateperiodms = (sceGsGetGParam()->sceGsOutMode == 2) ? 16.68335f : 20.0f;       // NTSC or PAL
        DisableIntc(INTC_VBLANK_S);
        SNDDRV_state.vblankHandler = AddIntcHandler(INTC_VBLANK_S, (int (*)(int))SNDDRV_vblankHandler, 0);
        EnableIntc(INTC_VBLANK_S);
    } else {
        sndgs.updateperiodms = 10.666667f;  // one buffer
        SNDDRV_state.vblankHandler = -1;
    }
    SNDDRV_iopInit.version = 0x80303;
    SNDDRV_iopInit.reply = &SNDDRV_state.replyIn;
    SNDDRV_iopInit.dtsInput = SNDDRV_state.dtsInputBase;
    SNDDRV_iopInit.outputChannels = sndgs.sso.set.outputchannels;
    SNDDRV_iopInit.outputLfe = sndgs.sso.set.outputlfe;
    SNDDRV_iopInit.numIopVoices = sndgs.sso.set.voicesiopcpu;
    SNDDRV_iopInit.outputRate = sndgs.sso.set.outputrate;
    SNDDRV_iopInit.outputRateIop = sndgs.sso.set.outputrateiopcpu;
    if (sndgs.sso.set.outputchannels >= 4) {
        SNDDRV_iopInit.routeSpuFx = sndgs.sso.set.routespufxtoiopcpu;
    } else {
        SNDDRV_iopInit.routeSpuFx = 0;
    }
    SNDDRV_callIopRpc(kSNDDRVRPC_INIT, &SNDDRV_iopInit, sizeof(SNDDRV_iopInit));
    SNDDRV_state.started = SNDDRV_iopStarted = 1;
    SNDI_setDefaultSpeakerLayouts();
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_restore);
#ifdef SKIP_ASM
#define THS_DORMANT 0x10

int SNDPLATFORM_restore(void) {
    struct ThreadParam status;
    unsigned int targetTick;
    int i;

    while (sndgs.incritical != 0) {
        SNDSYS_leavecritical();
    }
    targetTick = sndgs.audiotick + 10;
    while (sndgs.audiotick < targetTick) {
        SNDSYS_service();
    }
    if (SNDDRV_state.vblankHandler >= 0) {
        DisableIntc(INTC_VBLANK_S);
        if (RemoveIntcHandler(INTC_VBLANK_S, SNDDRV_state.vblankHandler) > 0) {
            EnableIntc(INTC_VBLANK_S);
        }
    }
    SNDDRV_callIopRpc(kSNDDRVRPC_RESTORE, 0, 0);
    ReferThreadStatus(SNDDRV_threadId, &status);
    if (status.status == THS_DORMANT) {
        DeleteThread(SNDDRV_threadId);
    } else {
        TerminateThread(SNDDRV_threadId);
        DeleteThread(SNDDRV_threadId);
    }
    DeleteSema(SNDDRV_state.sema);
    for (i = 0; i < 1; i++) {
        sceSifFreeIopHeap(SNDDRV_state.port[i].iopBlock);
    }
    MIX_setFxSendOutput(0);
    SNDDRV_state.started = 0;
    SNDSYS_entercritical();
    if (SNDDRV_state.dtsInputMem != 0) {
        SNDMEMI_free(SNDDRV_state.dtsInputMem);
        SNDDRV_state.dtsInputMem = 0;
        SNDDRV_state.dtsInputBase = 0;
    }
    if (SNDDRV_state.dtsState != 0) {
        SNDMEMI_free(SNDDRV_state.dtsState);
        SNDDRV_state.dtsState = 0;
    }
    if (SNDDRV_state.scratchBuf != 0) {
        SNDMEMI_free(SNDDRV_state.scratchBuf);
        SNDDRV_state.scratchBuf = 0;
    }
    MIX_destroy();
    SNDMEMI_free(SNDDRV_state.segments);
    SNDSYS_leavecritical();
    return 0;
}
#endif

// The platform's share of each tick (SNDSYSI_100hzserver calls it first): nothing on the PS2.
void iSNDserve(void) {
}

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_stop);
#ifdef SKIP_ASM
// Stops a sound: every voice its channel has.
int SNDPLATFORM_stop(int idx) {
    CHANPUB *channel = &sndgs.chan[idx];
    int i;

    if (channel->rendermode & kSNDRENDER_SPU) {
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state.voiceBlock->spu[channel->voices[i]].key = 0;
            SNDVOICEI_free(channel->voices[i]);
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                SNDDRV_state.voiceBlock->spu[channel->voices[i] + kDTSTWIN].key = 0;
            }
        }
    } else if (channel->rendermode & kSNDRENDER_IOP) {
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state.voiceBlock->iop[channel->voices[i] - sndgs.sso.set.voicesspu].key = 0;
            SNDVOICEI_free(channel->voices[i]);
        }
    } else {
        for (i = 0; i < channel->numchan; i++) {
            MIX_stop(MIXERVOICE(channel->voices[i]));
            SNDVOICEI_free(channel->voices[i]);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_setpitch);
#ifdef SKIP_ASM
// Gives a channel's voices its pitch: the sample's rate against the rate they play at, times the channel's.
int SNDPLATFORM_setpitch(int idx) {
    CHANPUB *channel = &sndgs.chan[idx];
    unsigned int pitch;
    int i;

    if (channel->rendermode & kSNDRENDER_SPU) {
        pitch = (unsigned int)((channel->samplerate << 12) / 48000 * channel->finalpitch) >> 12;
        if (pitch >= 0x4000) {              // the SPU2 plays at most four times as fast
            pitch = 0x3FFF;
        }
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state.voiceBlock->spu[channel->voices[i]].pitch = pitch;
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                SNDDRV_state.voiceBlock->spu[channel->voices[i] + kDTSTWIN].pitch = pitch;
            }
        }
    } else if (channel->rendermode & kSNDRENDER_IOP) {
        pitch = (unsigned int)((channel->samplerate << 12) / sndgs.sso.set.outputrateiopcpu
                               * channel->finalpitch) >> 12;
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state.voiceBlock->iop[channel->voices[i] - sndgs.sso.set.voicesspu].pitch = pitch;
        }
    } else {
        pitch = (unsigned int)((channel->samplerate << 12) / sndgs.sso.set.outputrate * channel->finalpitch) >> 8;
        for (i = 0; i < channel->numchan; i++) {
            MIX_setpitch(MIXERVOICE(channel->voices[i]), pitch);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_setfxlevel);
#ifdef SKIP_ASM
// Gives a channel's voices its send to an effect bus. The SPU2 knows only on and off, and only one bus.
int SNDPLATFORM_setfxlevel(int id, int bus) {
    CHANPUB *channel;
    int i, sendLevel;
    float sendGain;

    channel = &sndgs.chan[id];
    if (channel->rendermode & kSNDRENDER_SPU) {
        for (i = 0; i < channel->numchan; i++) {
            if (channel->fxsend[0] != 0) {
                SNDDRV_state.voiceBlock->fxMask |= (int64_t)1 << channel->voices[i];
            } else {
                SNDDRV_state.voiceBlock->fxMask &= ~((int64_t)1 << channel->voices[i]);
            }
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                if (channel->fxsend[0] != 0) {
                    SNDDRV_state.voiceBlock->fxMask |= (int64_t)1 << (channel->voices[i] + kDTSTWIN);
                } else {
                    SNDDRV_state.voiceBlock->fxMask &= ~((int64_t)1 << (channel->voices[i] + kDTSTWIN));
                }
            }
        }
    } else if (channel->rendermode & kSNDRENDER_IOP) {
        sendLevel = channel->finalvol * channel->fxsend[bus] * (127.0f / 32767.0f);
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state.voiceBlock->iop[channel->voices[i] - sndgs.sso.set.voicesspu].fxsend[bus] = sendLevel;
        }
    } else {
        sendGain = channel->finalvol * channel->fxsend[bus] / 32767.0f;
        for (i = 0; i < channel->numchan; i++) {
            SNDMIX_setwetgain(MIXERVOICE(channel->voices[i]), bus, sendGain);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_applyVolume);
#ifdef SKIP_ASM
// Gives a channel's voices its volume, spread over the outputs by SNDPLATFORM_setpan's gains. With DTS an SPU2 voice
// and its twin take a pair of outputs each. The dry level is the mixers' business only: the SPU2 has a switch for it
// (SNDDRV_applyDryLevel).
void SNDDRV_applyVolume(int id) {
    CHANPUB *channel;
    float vol;
    int i;
    int j;
    int outputs;

    channel = &sndgs.chan[id];
    if (channel->rendermode & kSNDRENDER_SPU) {
        for (i = 0; i < channel->numchan; i++) {
            if (sndgs.sso.set.outputspdifmode != kSNDSPDIF_Dts) {
                SNDDRV_state.voiceBlock->spu[channel->voices[i]].vol[0] =
                    SNDDRV_state.speakers[channel->voices[i]].gain[1] * channel->finalvol * 127.0f;
                SNDDRV_state.voiceBlock->spu[channel->voices[i]].vol[1] =
                    SNDDRV_state.speakers[channel->voices[i]].gain[0] * channel->finalvol * 127.0f;
            } else {
                if (sndgs.sso.set.outputchannels == 4) {
                    SNDDRV_state.voiceBlock->spu[channel->voices[i]].vol[0] =
                        SNDDRV_state.speakers[channel->voices[i]].gain[3] * channel->finalvol * 127.0f;
                    SNDDRV_state.voiceBlock->spu[channel->voices[i]].vol[1] =
                        SNDDRV_state.speakers[channel->voices[i]].gain[0] * channel->finalvol * 127.0f;
                    SNDDRV_state.voiceBlock->spu[channel->voices[i] + kDTSTWIN].vol[0] =
                        SNDDRV_state.speakers[channel->voices[i]].gain[2] * channel->finalvol * 127.0f;
                    SNDDRV_state.voiceBlock->spu[channel->voices[i] + kDTSTWIN].vol[1] =
                        SNDDRV_state.speakers[channel->voices[i]].gain[1] * channel->finalvol * 127.0f;
                } else {
                    SNDDRV_state.voiceBlock->spu[channel->voices[i]].vol[0] =
                        SNDDRV_state.speakers[channel->voices[i]].gain[4] * channel->finalvol * 127.0f;
                    SNDDRV_state.voiceBlock->spu[channel->voices[i]].vol[1] =
                        SNDDRV_state.speakers[channel->voices[i]].gain[1] * channel->finalvol * 127.0f;
                    SNDDRV_state.voiceBlock->spu[channel->voices[i] + kDTSTWIN].vol[0] =
                        SNDDRV_state.speakers[channel->voices[i]].gain[3] * channel->finalvol * 127.0f;
                    SNDDRV_state.voiceBlock->spu[channel->voices[i] + kDTSTWIN].vol[1] =
                        SNDDRV_state.speakers[channel->voices[i]].gain[2] * channel->finalvol * 127.0f;
                }
            }
        }
    } else if (channel->rendermode & kSNDRENDER_IOP) {
        outputs = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
        vol = channel->finalvol * (float)channel->drylevel * (1.0f / 127.0f);
        for (i = 0; i < channel->numchan; i++) {
            for (j = 0; j < outputs; j++) {
                SNDDRV_state.voiceBlock->iop[channel->voices[i] - sndgs.sso.set.voicesspu].vol[j] =
                    vol * SNDDRV_state.speakers[channel->voices[i]].gain[j] * 127.0f;
            }
        }
    } else {
        outputs = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
        vol = channel->finalvol * (float)channel->drylevel * (1.0f / 127.0f);
        for (i = 0; i < channel->numchan; i++) {
            for (j = 0; j < outputs; j++) {
                SNDMIX_setdrygain(MIXERVOICE(channel->voices[i]), j,
                                  vol * SNDDRV_state.speakers[channel->voices[i]].gain[j]);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_applyDryLevel);
#ifdef SKIP_ASM
void SNDDRV_applyDryLevel(int idx) {
    CHANPUB *channel = &sndgs.chan[idx];
    int i;

    if (channel->rendermode & kSNDRENDER_SPU) {
        for (i = 0; i < channel->numchan; i++) {
            if (channel->drylevel) {
                SNDDRV_state.voiceBlock->dryMask |= (int64_t)1 << channel->voices[i];
            } else {
                SNDDRV_state.voiceBlock->dryMask &= ~((int64_t)1 << channel->voices[i]);
            }
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                if (channel->drylevel) {
                    SNDDRV_state.voiceBlock->dryMask |= (int64_t)1 << (channel->voices[i] + kDTSTWIN);
                } else {
                    SNDDRV_state.voiceBlock->dryMask &= ~((int64_t)1 << (channel->voices[i] + kDTSTWIN));
                }
            }
        }
    } else if (channel->rendermode & kSNDRENDER_IOP) {
        SNDDRV_applyVolume(idx);
    } else {
        SNDDRV_applyVolume(idx);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_timemult);
#ifdef SKIP_ASM
// Slower or faster at the same pitch (0x1000: as it is). Like the filters below, only the software mixer can do it.
int SNDPLATFORM_timemult(int channelIndex, int timeMult) {
    CHANPUB *channel;
    int i;

    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & kSNDRENDER_MAINCPU) {
        for (i = 0; i < channel->numchan; i++) {
            MIX_settimemult(MIXERVOICE(channel->voices[i]), timeMult);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setClipLevel);
#ifdef SKIP_ASM
void SNDDRV_setClipLevel(int channelIndex, int level) {
    CHANPUB *channel;
    int i;

    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & kSNDRENDER_MAINCPU) {
        for (i = 0; i < channel->numchan; i++) {
            MIX_setClipFilter(MIXERVOICE(channel->voices[i]), level);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_lowpass);
#ifdef SKIP_ASM
// cutoff in Hz; the mixer takes it as a share of half its rate.
void SNDPLATFORM_lowpass(int channelIndex, int cutoff) {
    CHANPUB *channel = &sndgs.chan[channelIndex];
    int i;

    if (channel->rendermode & kSNDRENDER_MAINCPU) {
        float share = (float)cutoff * (1.0f / ((float)sndgs.sso.set.outputrate * 0.5f));
        for (i = 0; i < channel->numchan; i++) {
            MIX_setlowpass(MIXERVOICE(channel->voices[i]), share);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_highpass);
#ifdef SKIP_ASM
void SNDPLATFORM_highpass(int channelIndex, int cutoff) {
    CHANPUB *channel;
    int i;

    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & kSNDRENDER_MAINCPU) {
        for (i = 0; i < channel->numchan; i++) {
            MIX_sethighpass(MIXERVOICE(channel->voices[i]), cutoff);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDI_mutexalloc);
#ifdef SKIP_ASM
// The sound system's lock: a thread that holds it can take it again.
void SNDI_mutexalloc(void) {
    SNDDRV_mutexSemaParam.maxCount = 20;
    SNDDRV_state.mutexOwner = -1;
    SNDDRV_mutexSemaParam.initCount = 1;
    SNDDRV_state.mutexDepth = 0;
    SNDDRV_state.mutexSema = CreateSema(&SNDDRV_mutexSemaParam);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDI_mutexfree);
#ifdef SKIP_ASM
void SNDI_mutexfree(void) {
    DeleteSema(SNDDRV_state.mutexSema);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDI_mutexlock);
#ifdef SKIP_ASM
void SNDI_mutexlock(void) {
    int threadId = GetThreadId();

    if (SNDDRV_state.mutexOwner == threadId) {
        SNDDRV_state.mutexDepth++;
        return;
    }
    WaitSema(SNDDRV_state.mutexSema);
    SNDDRV_state.mutexOwner = threadId;
    SNDDRV_state.mutexDepth++;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDI_mutexunlock);
#ifdef SKIP_ASM
void SNDI_mutexunlock(void) {
    int threadId = GetThreadId();

    if (SNDDRV_state.mutexOwner == threadId) {
        SNDDRV_state.mutexDepth--;
        if (SNDDRV_state.mutexDepth == 0) {
            SNDDRV_state.mutexOwner = -1;
        }
    }
    if (SNDDRV_state.mutexDepth <= 0) {
        SignalSema(SNDDRV_state.mutexSema);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setupIopEffect);
#ifdef SKIP_ASM
// Gives the IOP the effect its bus has now: the effect's data, or word that there is none. The software mixer's send
// can go through it too (routemaincpufxtoiopcpu).
void SNDDRV_setupIopEffect(int type) {
    SNDFXBUS *bus = &sndgs.fxbusiop[0];

    if (sndgs.sso.set.routemaincpufxtoiopcpu != 0) {
        sndmix.fxadd = SNDMIXI_sendFxToIop;
        sndmix.wetbuson[0] = 1;
    }
    if (type != kSNDFX_CUSTOM) {
        SNDDRV_callIopRpc(kSNDDRVRPC_EFFECT, SNDDRV_noEffect, sizeof(SNDDRV_noEffect));
        if (sndgs.sso.set.routemaincpufxtoiopcpu != 0) {
            sndmix.wetbuson[0] = 0;
        }
    } else {
        unsigned char *effect = bus->data;
        if (sndgs.sso.set.routemaincpufxtoiopcpu != 0) {
            sndmix.wetbuson[0] = kSNDFX_CUSTOM;
        }
        SNDDRV_callIopRpc(kSNDDRVRPC_EFFECT, effect, SNDI_getb(effect + 4, 4));
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setupSpuReverb);
#ifdef SKIP_ASM
// Gives the SPU2 the reverb its bus has now. Its work area is the end of the SPU2's RAM.
void SNDDRV_setupSpuReverb(unsigned int type) {
    unsigned int mode = type;           // SCE's SD_REV_MODE_*

    if (type < 2) {
        mode = 0;
    } else if (type == kSNDFX_ROOM) {
        mode = 1;
    } else if (type == kSNDFX_STUDIO_A) {
        mode = 2;
    } else if (type == kSNDFX_STUDIO_B) {
        mode = 3;
    } else if (type == kSNDFX_STUDIO_C) {
        mode = 4;
    } else if (type == kSNDFX_HALL) {
        mode = 5;
    } else if (type == kSNDFX_SPACE) {
        mode = 6;
    } else if (type == kSNDFX_PIPE) {
        mode = 9;
    } else if (type == kSNDFX_DELAY) {
        mode = 8;
    } else if (type == kSNDFX_ECHO) {
        mode = 7;
    }
    SNDDRV_state.reverbStart = (0x200000 - SNDDRV_reverbWorkSizeTable[mode]) >> kSPUUNITSHIFT;
    // PC: the host's reverb has its own buffer, so its sound RAM is usable to the raised end (host/plat/audio.c)
    PC_HOOK(spu_reverb_area, &SNDDRV_state.reverbStart);
    SNDDRV_state.voiceBlock->reverbMode = mode;
    SNDDRV_state.voiceBlock->reverbDepth = (int)sndgs.fxbusspu[0].data;
    SNDDRV_state.voiceBlock->reverbDelay = sndgs.fxbusspu[0].param;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_applyFxBus);
#ifdef SKIP_ASM
void SNDDRV_applyFxBus(int renderMode) {
    SNDSYS_entercritical();
    if (renderMode == kSNDRENDER_SPU) {
        SNDDRV_setupSpuReverb(sndgs.fxbusspu[0].type);
    } else if (renderMode == kSNDRENDER_IOP) {
        SNDDRV_setupIopEffect(sndgs.fxbusiop[0].type);
    } else if (renderMode == kSNDRENDER_MAINCPU) {
        if (sndgs.fxbusmain[0].type != kSNDFX_CUSTOM || sndgs.sso.set.routemaincpufxtoiopcpu != 0) {
            if (sndgs.sso.set.routemaincpufxtoiopcpu == 0) {
                sndmix.fxadd = 0;
            }
            MIX_stopSoftwareFx();
        } else {
            MIX_startSoftwareFx(sndgs.sso.set.outputrate, sndgs.fxbusmain[0].data);
        }
    }
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_updateFxBus);
#ifdef SKIP_ASM
int SNDDRV_updateFxBus(int busIndex, int renderMode) {
    SNDDRV_applyFxBus(renderMode);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_setSpuReverbLevels);
#ifdef SKIP_ASM
void SNDDRV_setSpuReverbLevels(int busIndex, int renderModes) {
    struct SndDrvState *state = &SNDDRV_state;

    if (state->voiceBlock != 0 && (renderModes & kSNDRENDER_SPU)) {
        SNDFXBUS *bus = &sndgs.fxbusspu[0];
        state->voiceBlock->reverbVol[0] = (int)(bus->pan.left * 32767.0f);
        state->voiceBlock->reverbVol[1] = (int)(bus->pan.right * 32767.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_lookupPanGains);
#ifdef SKIP_ASM
void SNDDRV_lookupPanGains(unsigned int azimuth, float *gains) {
    int i;

    for (i = 0; i < 2; i++) {
        gains[i] = (float)SNDDRV_panGainTable[(azimuth >> 8) & 0xFF][i] / 32767.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_mirrorGains);
#ifdef SKIP_ASM
// Mirrors a pair of gains into the quadrant of a direction (dx, dy): first by its signs, then by one axis more where
// the eighth of the circle the azimuth and the gains mean is not the direction's. Regions 1 and 2 are the halves of the
// quadrants where dx and dy have one sign, 3 and 4 those of the others.
void SNDDRV_mirrorGains(int azimuth, float *x, float *y, int dx, int dy) {
    int region, flipAxis, gainRegion;

    if (dx < 0 && dy < 0) {
        region = dx < dy ? 1 : 2;
    } else if (dx >= 0 && dy >= 0) {
        region = dx < dy ? 2 : 1;
    } else {
        int ax = dx > -1 ? dx : -dx;
        if (dy < 0 ? -dy < ax : dy < ax) {
            region = 4;
        } else {
            region = 3;
        }
    }
    flipAxis = 0;
    if ((unsigned int)(azimuth - 0x4000) < 0x8000) {        // the rear half
        gainRegion = 4;
        if (*x < *y) {
            gainRegion = 3;
        }
        if (region < 3) {
            flipAxis = (gainRegion == 3 && region == 2) ? 1 : 2;
        }
    } else {
        gainRegion = 1;
        if (*x < *y) {
            gainRegion = 2;
        }
        if (region >= 3) {
            flipAxis = (gainRegion == 2 && region == 3) ? 1 : 2;
        }
    }
    if (dx < 0) {
        *x = -*x;
    }
    if (dy < 0) {
        *y = -*y;
    }
    if (flipAxis == 1) {
        *x = -*x;
    } else if (flipAxis == 2) {
        *y = -*y;
    }
}
#endif

INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_setpan);

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_asyncresolvetimbre);
#ifdef SKIP_ASM
// Tells a patch where in sound memory its sample is: the bank's samples lie there as in the file, from the first one
// on.
int SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER *patchHeader, void *sampleData, int *firstOffset) {
    if (*firstOffset == 0) {
        *firstOffset = patchHeader->sampleoffset[0];
    }
    *patchHeader->paudioramaddr = (int)sampleData + (patchHeader->sampleoffset[0] - *firstOffset);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_playtimbre);
#ifdef SKIP_ASM
// Starts a sound on the voices its channel has been given.
int SNDPLATFORM_playtimbre(SNDIPATCHHEADER *patchHeader, int base, int id, int timeMult, int clipLevel,
                           int lowPassCutoff, int highPassCutoff) {
    CHANPUB *channel;
    int i;

    channel = &sndgs.chan[id];
    if (channel->rendermode & kSNDRENDER_SPU) {
        SNDPLATFORM_setpitch(id);
        SNDPLATFORM_setpan(id);
        SNDDRV_applyDryLevel(id);
        SNDPLATFORM_setfxlevel(id, 0);
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state.speakers[channel->voices[i]].start =
                *patchHeader->paudioramaddr + (patchHeader->sampleoffset[i] - patchHeader->sampleoffset[0]);
            SNDDRV_state.keySeq += kKEY_STEP;
            SNDDRV_state.voiceBlock->spu[channel->voices[i]].key =
                SNDDRV_state.speakers[channel->voices[i]].start | SNDDRV_state.keySeq;
            SNDDRV_state.reply.spu[channel->voices[i]].addr = SNDDRV_state.speakers[channel->voices[i]].start;
            if (sndgs.sso.set.outputspdifmode == kSNDSPDIF_Dts) {
                SNDDRV_state.voiceBlock->spu[channel->voices[i] + kDTSTWIN].key =
                    SNDDRV_state.speakers[channel->voices[i]].start | SNDDRV_state.keySeq;
                SNDDRV_state.reply.spu[channel->voices[i] + kDTSTWIN].addr =
                    SNDDRV_state.speakers[channel->voices[i]].start;
            }
        }
    } else if (channel->rendermode & kSNDRENDER_IOP) {
        SNDPLATFORM_setpitch(id);
        SNDPLATFORM_setpan(id);
        SNDPLATFORM_setfxlevel(id, 0);
        for (i = 0; i < channel->numchan; i++) {
            SNDDRV_state.speakers[channel->voices[i]].start =
                *patchHeader->paudioramaddr + (patchHeader->sampleoffset[i] - patchHeader->sampleoffset[0]);
            SNDDRV_state.keySeq += kKEY_STEP;
            SNDDRV_state.voiceBlock->iop[channel->voices[i] - sndgs.sso.set.voicesspu].key =
                SNDDRV_state.speakers[channel->voices[i]].start | SNDDRV_state.keySeq;
            SNDDRV_state.reply.iop[channel->voices[i] - sndgs.sso.set.voicesspu].pos = 0;
        }
    } else {
        for (i = 0; i < channel->numchan; i++) {
            MIX_playinit(MIXERVOICE(channel->voices[i]), patchHeader->samplerep, 1,
                         base + patchHeader->sampleoffset[i],
                         base + patchHeader->sampleoffset[0] + patchHeader->loopoffset[i],
                         (int)patchHeader->ptimestretchdata[i], channel->numchan, (int)channel->frames,
                         patchHeader->sustainstart, patchHeader->sustainend, 0, 0, patchHeader->platformver, i);
        }
        SNDPLATFORM_setpitch(channel->voices[0]);
        SNDPLATFORM_setpan(channel->voices[0]);
        SNDPLATFORM_setfxlevel(channel->voices[0], 0);
        SNDPLATFORM_timemult(channel->voices[0], timeMult);
        SNDDRV_setClipLevel(channel->voices[0], clipLevel);
        SNDPLATFORM_lowpass(channel->voices[0], lowPassCutoff);
        SNDPLATFORM_highpass(channel->voices[0], highPassCutoff);
        for (i = 0; i < channel->numchan; i++) {
            MIX_play(MIXERVOICE(channel->voices[i]));
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_download);
#ifdef SKIP_ASM
int SNDPLATFORM_download(int playLoc, int srcAddr, int dstAddr, int byteCount) {
    return SNDDRV_queueUpload(playLoc, srcAddr, dstAddr, byteCount, 10);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_downloadcomplete);
#ifdef SKIP_ASM
int SNDPLATFORM_downloadcomplete(int key) {
    return SNDDRV_isTransferDone(key);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_getcurframe);
#ifdef SKIP_ASM
// The sample a voice plays now. The SPU2's blocks hold 28 samples in 16 bytes.
unsigned int SNDPLATFORM_getcurframe(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    struct VoiceSpeakers *speakers = &SNDDRV_state.speakers[voice];

    if (channel->rendermode & kSNDRENDER_SPU) {
        return (unsigned int)((SNDDRV_state.reply.spu[voice].addr - speakers->start) * 28) >> 4;
    }
    if (channel->rendermode & kSNDRENDER_IOP) {
        return SNDDRV_state.reply.iop[voice - sndgs.sso.set.voicesspu].pos;
    }
    return MIX_getframe(MIXERVOICE(voice));
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_copyToIop);
#ifdef SKIP_ASM
// Copies to IOP memory, once the copy before it is over.
void SNDDRV_copyToIop(int srcAddr, int iopAddr, int byteCount, int inInterrupt) {
    struct sceSifDmaData dma;

    dma.data = srcAddr;
    dma.size = byteCount;
    dma.addr = iopAddr;
    dma.mode = 0;
    if (inInterrupt != 0) {
        iFlushCache(0);
        while (isceSifDmaStat(SNDDRV_lastIopTransfer) >= 0) {
        }
        SNDDRV_lastIopTransfer = isceSifSetDma(&dma, 1);
    } else {
        FlushCache(0);
        while (sceSifDmaStat(SNDDRV_lastIopTransfer) >= 0) {
        }
        SNDDRV_lastIopTransfer = sceSifSetDma(&dma, 1);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_startNextTransfer);
#ifdef SKIP_ASM
// Sends the piece with the highest priority, the oldest of those, to the IOP, which passes it on to the SPU2.
void SNDDRV_startNextTransfer(int inInterrupt) {
    int seen = 0;
    unsigned int oldest = 0xFFFFFFFF;
    unsigned char priority = 0;
    int i;
    struct SpuTransfer *chosen;

    for (i = 0; i < 28; i++) {
        struct SpuTransfer *transfer = &SNDDRV_state.transfers[i];
        if (transfer->id != 0) {
            seen++;
            if (priority < transfer->priority) {
                SNDDRV_state.curTransfer = i;
                oldest = transfer->id;
                priority = transfer->priority;
            } else if (transfer->priority == priority && transfer->id < oldest) {
                SNDDRV_state.curTransfer = i;
                oldest = transfer->id;
            }
            if (seen >= SNDDRV_state.numTransfers) {
                break;
            }
        }
    }
    chosen = &SNDDRV_state.transfers[SNDDRV_state.curTransfer];
    SNDDRV_state.transferTick = sndgs.audiotick;
    SNDDRV_copyToIop(chosen->src, SNDDRV_state.port[0].iopBlock, chosen->size, inInterrupt);
    SNDDRV_state.transferRuns = 1;
    SNDDRV_transferCmd.hdr.psize = sizeof(SNDDRV_transferCmd);
    SNDDRV_transferCmd.mode = 1;
    SNDDRV_transferCmd.id = chosen->id;
    SNDDRV_transferCmd.iopBlock = SNDDRV_state.port[0].iopBlock;
    SNDDRV_transferCmd.dst = chosen->dst;
    SNDDRV_transferCmd.size = chosen->size;
    SNDDRV_transferCmd.priority = chosen->priority;
    if (inInterrupt != 0) {
        isceSifSendCmd(0, &SNDDRV_transferCmd, sizeof(SNDDRV_transferCmd), 0, 0, 0);
        return;
    }
    sceSifSendCmd(0, &SNDDRV_transferCmd, sizeof(SNDDRV_transferCmd), 0, 0, 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_kickTransfers);
#ifdef SKIP_ASM
void SNDDRV_kickTransfers(int inInterrupt) {
    if (inInterrupt == 0) {
        disableInterrupts();
    }
    if (SNDDRV_state.transferRuns == 0 && SNDDRV_state.numTransfers > 0) {
        SNDDRV_startNextTransfer(inInterrupt);
    }
    if (inInterrupt == 0) {
        enableInterrupts();
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_queueTransfer);
#ifdef SKIP_ASM
// Queues a piece of sample data and returns its id, 0 when the queue is full. The IOP's own memory needs no queue.
int SNDDRV_queueTransfer(int playLoc, int srcAddr, int dstAddr, int size, int priority) {
    int i;

    if (size & 0x3F) {
        size += 0x40;
        size &= 0xFFFFFFC0;
    }
    disableInterrupts();
    SNDDRV_state.lastTransferId++;
    if (SNDDRV_state.lastTransferId == 0) {
        SNDDRV_state.lastTransferId = 1;
    }
    if (playLoc == kSNDRENDER_IOP) {
        SNDDRV_copyToIop(srcAddr, dstAddr, size, 0);
        enableInterrupts();
        return SNDDRV_state.lastTransferId;
    }
    for (i = 0; i < 28; i++) {
        struct SpuTransfer *transfer = &SNDDRV_state.transfers[i];
        if (transfer->id == 0) {
            SNDDRV_state.numTransfers++;
            transfer->id = SNDDRV_state.lastTransferId;
            transfer->src = srcAddr;
            transfer->dst = dstAddr;
            transfer->size = size;
            transfer->priority = priority;
            enableInterrupts();
            SNDDRV_kickTransfers(0);
            return SNDDRV_state.lastTransferId;
        }
    }
    enableInterrupts();
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_queueUpload);
#ifdef SKIP_ASM
// Queues sample data in pieces of 4 KB, waiting while fewer than five places are free, and returns the last piece's id.
int SNDDRV_queueUpload(int playLoc, int srcAddr, int dstAddr, int byteCount, int priority) {
    int transferId = 0;
    int pieceSize;

    while (byteCount > 0) {
        pieceSize = 0x1000;
        if (byteCount < 0x1000) {
            pieceSize = byteCount;
        }
        while (28 - SNDDRV_state.numTransfers < 5) {
            SNDDRV_kickTransfers(0);
        }
        transferId = SNDDRV_queueTransfer(playLoc, srcAddr, dstAddr, pieceSize, priority);
        srcAddr += pieceSize;
        dstAddr += pieceSize;
        byteCount -= pieceSize;
    }
    return transferId;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_isTransferDone);
#ifdef SKIP_ASM
// A transfer that has not come through after 500 ticks is sent again.
int SNDDRV_isTransferDone(int id) {
    int i;

    if (SNDDRV_state.numTransfers <= 0) {
        return 1;
    }
    for (i = 0; i < 28; i++) {
        if (SNDDRV_state.transfers[i].id == id) {
            if (SNDDRV_state.transferTick + 500 < sndgs.audiotick) {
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
void SNDDRV_completeTransfer(int id) {
    int i;

    for (i = 0; i < 28; i++) {
        if (SNDDRV_state.transfers[i].id == id) {
            SNDDRV_state.transferRuns = 0;
            SNDDRV_state.numTransfers--;
            SNDDRV_state.transfers[i].id = 0;
            SNDDRV_kickTransfers(1);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_dmaToScratchpad);
#ifdef SKIP_ASM
void SNDDRV_dmaToScratchpad(void *mem, void *scratch, int quadwords, int flags) {
    if (*D9_CHCR & CHCR_STR) {
        do {
        } while (*D9_CHCR & CHCR_STR);
    }
    *D9_MADR = (int)mem;
    *D9_SADR = (int)scratch;
    *D9_QWC = quadwords;
    *D9_CHCR = CHCR_STR;
    if ((flags & kSCRATCHDMA_WAIT) && (*D9_CHCR & CHCR_STR)) {
        do {
        } while (*D9_CHCR & CHCR_STR);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_dmaFromScratchpad);
#ifdef SKIP_ASM
void SNDDRV_dmaFromScratchpad(void *scratch, void *mem, int quadwords, int flags) {
    if (*D8_CHCR & CHCR_STR) {
        do {
        } while (*D8_CHCR & CHCR_STR);
    }
    *D8_MADR = (int)mem;
    *D8_SADR = (int)scratch;
    *D8_QWC = quadwords;
    *D8_CHCR = CHCR_STR;
    if ((flags & kSCRATCHDMA_WAIT) && (*D8_CHCR & CHCR_STR)) {
        do {
        } while (*D8_CHCR & CHCR_STR);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDDRV_clipFreeGap);
#ifdef SKIP_ASM
// Cuts a gap between two segments down to what may be used of it.
void SNDDRV_clipFreeGap(int *start, int *length) {
    struct SndDrvState *state = &SNDDRV_state;
    int low = state->low;
    int from;

    if (*start < low) {
        int gap = low - *start;
        *start = low;
        *length -= gap;
    }
    if (state->high < *start + *length) {
        *length = state->high - *start;
    }
    from = *start;
    if (state->reverbStart < from + *length) {
        *length = state->reverbStart - from;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_memalloc);
#ifdef SKIP_ASM
// Allocates sound memory: IOP memory, or the first gap of the SPU2's RAM that is large enough. 0 when nothing fits.
//
// FAKEMATCH: an empty `do {} while (0);` before the call in the loop (retail does not schedule that block; probably a
// debug macro's rest), a `do { ... } while (0)` around the insertion (it makes &SNDDRV_state outrank its copy in the
// loop for a register), and two pins (fakematch.h: FM_REG for gapStart, FM_REG for state). The plain form is 94.61%,
// and does the same.
int SNDPLATFORM_memalloc(int playLoc, int size) {
    int start;
    int len;
    int i;
    int j;
    register int gapStart FM_REG("$3");
    struct SpuSegment *segment;
    struct SpuSegment *previous;

    i = 0;
    if (playLoc == kSNDRENDER_IOP) {
        return sceSifAllocIopHeap(size + 0x40);
    }
    if (SNDDRV_state.numSegments >= sndgs.sso.set.maxbanks) {
        return 0;
    }
    size += 0x3F;
    size >>= kSPUUNITSHIFT;
    if (SNDDRV_state.numSegments == 0) {
        start = SNDDRV_state.low;
        len = SNDDRV_state.high - SNDDRV_state.low;
        SNDDRV_clipFreeGap(&start, &len);
        if (len < size) {
            return 0;
        }
    } else {
        for (i = 0; i < SNDDRV_state.numSegments; i++) {
            segment = &SNDDRV_state.segments[i];
            if (i == 0) {
                gapStart = SNDDRV_state.low;
            } else {
                previous = &SNDDRV_state.segments[i - 1];
                gapStart = previous->start;
                gapStart += previous->size;
            }
            start = gapStart;
            len = segment->start - gapStart;
            do {} while (0);
            SNDDRV_clipFreeGap(&start, &len);
            if (len >= size) {
                for (j = SNDDRV_state.numSegments; i < j; j--) {
                    SNDDRV_state.segments[j] = SNDDRV_state.segments[j - 1];
                }
                goto insert;
            }
        }
        previous = &SNDDRV_state.segments[i - 1];
        start = previous->start + previous->size;
        len = SNDDRV_state.high - start;
        SNDDRV_clipFreeGap(&start, &len);
        if (len >= size) {
            goto insert;
        }
        return 0;
    }
insert:
    do {
        register struct SndDrvState *state FM_REG("$4") = &SNDDRV_state;
        segment = &state->segments[i];
        segment->start = start;
        segment->size = size;
        SNDDRV_state.numSegments++;
        return start << kSPUUNITSHIFT;
    } while (0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_memfree);
#ifdef SKIP_ASM
int SNDPLATFORM_memfree(int playLoc, unsigned int address) {
    int i;

    if (playLoc == kSNDRENDER_IOP) {
        return sceSifFreeIopHeap(address);
    }
    address >>= kSPUUNITSHIFT;
    for (i = 0; i < SNDDRV_state.numSegments; i++) {
        struct SpuSegment *segment = &SNDDRV_state.segments[i];
        if (segment->start == address) {
            SNDDRV_state.numSegments--;
            for (; i < SNDDRV_state.numSegments; i++) {
                SNDDRV_state.segments[i] = SNDDRV_state.segments[i + 1];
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
// Sets which part of the SPU2's RAM may be used; -1 for all that the driver leaves.
int SNDPLATFORM_memlimits(int startAddr, int endAddr) {
    if (startAddr == -1) {
        SNDDRV_state.low = kSPUFIRSTUNIT;
    } else {
        startAddr = (startAddr + 0x3F) >> kSPUUNITSHIFT;
        if (startAddr < kSPUFIRSTUNIT) {
            return -8;
        }
        SNDDRV_state.low = startAddr;
    }
    if (endAddr == -1) {
        SNDDRV_state.high = kSPUENDUNIT;
    } else {
        endAddr = (endAddr + 0x3F) >> kSPUUNITSHIFT;
        if (endAddr > kSPUENDUNIT) {
            return -8;
        }
        SNDDRV_state.high = endAddr;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_memlargestunused);
#ifdef SKIP_ASM
// The largest gap in the SPU2's RAM: its size, and where it starts. EA's slip: the gap before the first segment is
// taken from the segment's own start on, not from the first unit that may be used.
int SNDPLATFORM_memlargestunused(int *address) {
    int start;
    int len;
    int largest = 0;
    int i;
    struct SpuSegment *segment;
    struct SpuSegment *previous;

    if (SNDDRV_state.numSegments == 0) {
        start = SNDDRV_state.low;
        len = SNDDRV_state.high - SNDDRV_state.low;
        SNDDRV_clipFreeGap(&start, &len);
        largest = len;
        *address = start;
    } else {
        for (i = 0; i < SNDDRV_state.numSegments; i++) {
            segment = &SNDDRV_state.segments[i];
            if (i == 0) {
                start = segment->start;
                len = segment->start - kSPUFIRSTUNIT;
                SNDDRV_clipFreeGap(&start, &len);
                if (largest < len) {
                    largest = len;
                    *address = start;
                }
            } else {
                previous = &SNDDRV_state.segments[i - 1];
                start = previous->start + previous->size;
                len = segment->start - start;
                SNDDRV_clipFreeGap(&start, &len);
                if (largest < len) {
                    largest = len;
                    *address = start;
                }
            }
        }
        previous = &SNDDRV_state.segments[i - 1];
        start = previous->start + previous->size;
        len = SNDDRV_state.reverbStart - start;
        SNDDRV_clipFreeGap(&start, &len);
        if (largest < len) {
            largest = len;
            *address = start;
        }
    }
    *address <<= kSPUUNITSHIFT;
    return largest << kSPUUNITSHIFT;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_filteradd);
#ifdef SKIP_ASM
int SNDPLATFORM_filteradd(int channelIndex, SNDFILTERDEF *filterDef) {
    CHANPUB *channel;
    int i;

    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & kSNDRENDER_MAINCPU) {
        for (i = 0; i < channel->numchan; i++) {
            MIX_filteradd(MIXERVOICE(channel->voices[i]), i, filterDef);
        }
        return 0;
    }
    return -7;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_filterremove);
#ifdef SKIP_ASM
// order: the filter's place in the voice's chain, which names it.
int SNDPLATFORM_filterremove(int channelIndex, int order) {
    CHANPUB *channel;
    int i;

    channel = &sndgs.chan[channelIndex];
    if (channel->rendermode & kSNDRENDER_MAINCPU) {
        for (i = 0; i < channel->numchan; i++) {
            MIX_filterremove(MIXERVOICE(channel->voices[i]), order);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/snddrv", SNDPLATFORM_outputlatency);
#ifdef SKIP_ASM
int SNDPLATFORM_outputlatency(void) {
    return 0;
}
#endif
