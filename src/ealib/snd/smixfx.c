#include "common.h"
#include "eeasm.h"
#include "ealib/smixfx.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"
#include "libc.h"

// The software mixer's effect (ealib/smixfx.h). MIXI_mixScaled was matched in peak3project's fork
// (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("ealib/snd/smixfx", MIXI_mixScaled);
#ifdef SKIP_ASM
// dst[k] += src[k] * scale: the mixer's mix routine (MIX_reset).
// PORT: hand-written VU0 loop dst[k] += src[k] * scale over n floats, 16 per pass (trapping add/addi have no gcc 2.95
// pattern; the block moves its operands into fixed $4/$6/$7 itself: retail's double copies `daddu $3,$4` then
// `daddu $4,$3` are gcc moving n out of the clobbered $4 for the asm's own `move $4, %0`). A port replaces it with
// the C loop.
void MIXI_mixScaled(int n, float *src, float *dst, float scale) {
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set noreorder\n"
        "mfc1 $8, %3\n"
        "move $4, %0\n"
        "qmtc2.ni $8, $vf1\n"
        "sll $4, $4, 2\n"
        "move $6, %1\n"
        "move $7, %2\n"
        "add $4, $4, $6\n"
        "1:\n"
        "lqc2 $vf2, 0x0($6)\n"
        "lqc2 $vf3, 0x10($6)\n"
        "lqc2 $vf4, 0x20($6)\n"
        "lqc2 $vf5, 0x30($6)\n"
        "lqc2 $vf6, 0x0($7)\n"
        "lqc2 $vf7, 0x10($7)\n"
        "lqc2 $vf8, 0x20($7)\n"
        "lqc2 $vf9, 0x30($7)\n"
        "vmulx.xyzw $vf2, $vf2, $vf1x\n"
        "vmulx.xyzw $vf3, $vf3, $vf1x\n"
        "vmulx.xyzw $vf4, $vf4, $vf1x\n"
        "vmulx.xyzw $vf5, $vf5, $vf1x\n"
        "vadd.xyzw $vf6, $vf6, $vf2\n"
        "vadd.xyzw $vf7, $vf7, $vf3\n"
        "addi $6, $6, 0x40\n"
        "vadd.xyzw $vf8, $vf8, $vf4\n"
        "vadd.xyzw $vf9, $vf9, $vf5\n"
        "sqc2 $vf6, 0x0($7)\n"
        "sqc2 $vf7, 0x10($7)\n"
        "sqc2 $vf8, 0x20($7)\n"
        "sqc2 $vf9, 0x30($7)\n"
        "bne $4, $6, 1b\n"
        "addi $7, $7, 0x40\n"
        ".set reorder\n"
        : : "r"(n), "r"(src), "r"(dst), "f"(scale)
        : "$4", "$6", "$7", "$8", "memory");
#else
    const float *end = src + n;

    do {
        int k;
        for (k = 0; k < 16; k++)
            dst[k] = dst[k] + src[k] * scale;
        src += 16;
        dst += 16;
    } while (src != end);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", MIX_setFxSendOutput);
#ifdef SKIP_ASM
// With an output set the send goes there, and the effect does not run here.
void MIX_setFxSendOutput(int *sendOutput) {
    sndmix.wetbusactive = sendOutput;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", MIX_getFxSendBuffer);
#ifdef SKIP_ASM
// Nothing calls it.
SNDFXSEND *MIX_getFxSendBuffer(void) {
    return &MIX_fxSendBuffer;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_getFxOutputSlot);
#ifdef SKIP_ASM
// channel: as a node names it, 1..6; the slot is that of the output it plays on.
unsigned char SNDMIXI_getFxOutputSlot(int effectChannels, int outputs, int channel) {
    return SNDMIXI_fxOutputSlotTable[effectChannels - 1][outputs - 1][channel - 1];
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_runFx);
#ifdef SKIP_ASM
// Runs the effect over what was sent in this slice and adds it to the mix. It stops 3000 slices after the last send,
// when its tail has died away.
void SNDMIXI_runFx(int n) {
    int done[6];
    float *scratch;
    float *wet;
    int i, j;
    SFILTERNODE *node;
    signed char *route;
    signed char *routes;
    SNDFXSEND *send;

    memset(done, 0, sizeof(done));
    if (sndmix.wetbusactive != 0) {
        Util_MemCpy(sndmix.wetbusactive, &MIX_fxSendBuffer, n * sizeof(float));
        memset(&MIX_fxSendBuffer, 0, n * sizeof(float));
        return;
    }
    send = &MIX_fxSendBuffer;
    scratch = sndmix.ptempbuf[0];
    wet = sndmix.ptempbuf[1];
    if (++send->idle >= 3000) {
        return;
    }
    if (SNDI_getb(&SNDMIXI_fxDescPtr->numnodes[SNDMIXI_fxChannelCount - 1], 4) != 0) {
        SFILTER_initSOURCE((SRCSTATE *)SNDMIXI_fxNodeTable[SNDMIXI_fxNodeCount], send->samples);
        for (i = 0; i < sndmix.mc.outputchannels; i++) {
            if (done[i] != 0) {
                continue;
            }
            node = SNDMIXI_fxOutputSlots[i + 1];
            if (node == 0) {
                continue;
            }
            node->filterfn(node, n, scratch, wet, i + 1);
            sndmix.mix(n, wet, sndmix.pmixbuf[i], 1.0f);
            done[i] = 1;
            routes = (signed char *)SNDMIXI_fxRouteTable[SNDMIXI_fxChannelCount];
            route = routes + sndmix.mc.outputchannels * 36 + i * 6;
            for (j = 0; j < sndmix.mc.outputchannels; j++, route++) {
                if (*route >= 0) {
                    sndmix.mix(n, wet, sndmix.pmixbuf[*route], 1.0f);
                    done[*route] = 1;
                }
            }
        }
    }
    memset(&MIX_fxSendBuffer, 0, n * sizeof(float));
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_destroyFxGraph);
#ifdef SKIP_ASM
// The four record pointers' names matter to the match: the compiler numbers the halves of their addresses by a hash of
// the names, and that number decides which one it does not keep in a register.
void SNDMIXI_destroyFxGraph(void) {
    int count;
    int i;

    if (SNDMIXI_fxGraphBuilt != 0) {
        count = SNDI_getb(&SNDMIXI_fxDescPtr->numnodes[SNDMIXI_fxGraphChannels - 1], 4);
        if (count != 0) {
            for (i = 0; i < count; i++) {
                if (SNDMIXI_fxNodeTable[i]->restorefn != 0) {
                    SNDMIXI_fxNodeTable[i]->restorefn(SNDMIXI_fxNodeTable[i]);
                    SNDMIXI_fxNodeTable[i]->restorefn = 0;
                }
                if (SNDMIXI_fxNodeTable[i] != 0) {
                    SNDMEMI_free(SNDMIXI_fxNodeTable[i]);
                    SNDMIXI_fxNodeTable[i] = 0;
                }
            }
        }
        if (SNDMIXI_fxNodeTable != 0) {
            SNDMEMI_free(SNDMIXI_fxNodeTable);
            SNDMIXI_fxNodeTable = 0;
        }
        for (i = 0; i < 6; i++) {
            if (SNDMIXI_fxOutputSlots[i] != 0) {
                SNDMIXI_fxOutputSlots[i] = 0;
            }
        }
        if (SNDMIXI_fxOutputSlots != 0) {
            SNDMEMI_free(SNDMIXI_fxOutputSlots);
            SNDMIXI_fxOutputSlots = 0;
        }
        SNDMIXI_fxNewNodeRecord = 0;
        SNDMIXI_fxNewLinkRecord = 0;
        SNDMIXI_fxCurLinkRecord = 0;
        SNDMIXI_fxCurNodeRecord = 0;
        SNDMIXI_fxGraphBuilt = 0;
        memset(&MIX_fxSendBuffer, 0, 0x800);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_buildFxGraph);
#ifdef SKIP_ASM
// The slot of the node that plays on this channel of the effect.
#define OUTPUTSLOT(channel) \
    SNDMIXI_fxOutputSlots[SNDMIXI_getFxOutputSlot(SNDMIXI_fxChannelCount, sndmix.mc.outputchannels, channel)]

// Makes the graph that SNDMIXI_fxNewNodeRecord and SNDMIXI_fxNewLinkRecord describe.
void SNDMIXI_buildFxGraph(int outputrate, unsigned char *data) {
    int i;
    int graph;
    int count;
    unsigned char *record;
    unsigned char *link;
    SFILTERNODE *node;
    int params[4];                  // rates and frequencies 24.8

    SNDMIXI_fxDescPtr = &SNDMIXI_fxDesc;
    SNDMIXI_fxOutputSlots = SNDMEMI_alloc(7 * sizeof(SFILTERNODE *));
    memset(SNDMIXI_fxOutputSlots, 0, 7 * sizeof(SFILTERNODE *));
    graph = SNDMIXI_fxChannelCount - 1;
    SNDMIXI_fxCurNodeRecord = SNDMIXI_fxNewNodeRecord;
    SNDMIXI_fxCurLinkRecord = SNDMIXI_fxNewLinkRecord;
    count = SNDI_getb(&SNDMIXI_fxDescPtr->numnodes[graph], 4);
    SNDMIXI_fxNodeTable = SNDMEMI_alloc(count * sizeof(SFILTERNODE *));
    record = SNDMIXI_fxCurNodeRecord;
    for (i = 0; i < count; i++) {
        SNDMIXI_fxNodeTable[i] = SNDMEMI_alloc(SNDMIXI_fxNodeSizes[*record]);
        memset(SNDMIXI_fxNodeTable[i], 0, SNDMIXI_fxNodeSizes[*record]);
        memset_call(params, 0, sizeof(params));
        switch (*record) {
        case kSNDFXNODE_SOURCE:
            SFILTER_createSOURCE((SRCSTATE *)SNDMIXI_fxNodeTable[i]);
            break;
        case kSNDFXNODE_LOWPASS:
            node = SNDMIXI_fxNodeTable[i];
            params[0] = SNDI_getb(record + 4, 2) << 8;
            params[1] = outputrate << 8;
            params[2] = SNDI_getb(record + 6, 2);
            SFILTER_createLPFRC((LPFRCSTATE *)node);
            SFILTER_modifyLPFRC((LPFRCSTATE *)node, params);
            break;
        case kSNDFXNODE_LOWPASSFIR:
            node = SNDMIXI_fxNodeTable[i];
            params[0] = SNDI_getb(record + 2, 2) << 8;
            params[1] = outputrate << 8;
            SFILTER_createLPFFIR8((HPFSTATE *)node);
            SFILTER_modifyLPFFIR8((HPFSTATE *)node, params);
            break;
        case kSNDFXNODE_HIGHPASSFIR:
            node = SNDMIXI_fxNodeTable[i];
            params[0] = SNDI_getb(record + 2, 2) << 8;
            params[1] = outputrate << 8;
            SFILTER_createHPFFIR8((HPFSTATE *)node);
            SFILTER_modifyHPFFIR8((HPFSTATE *)node, params);
            break;
        case kSNDFXNODE_BANDPASSFIR:
            node = SNDMIXI_fxNodeTable[i];
            params[0] = SNDI_getb(record + 4, 2) << 8;
            params[1] = SNDI_getb(record + 6, 2) << 8;
            params[2] = outputrate << 8;
            SFILTER_createBPFFIR8((HPFSTATE *)node);
            SFILTER_modifyBPFFIR8((HPFSTATE *)node, params);
            break;
        case kSNDFXNODE_RESONATOR:
            node = SNDMIXI_fxNodeTable[i];
            params[0] = SNDI_getb(record + 2, 2) << 8;
            params[1] = outputrate << 8;
            params[2] = SNDI_getb(record + 4, 2) << 8;
            params[3] = SNDI_getb(record + 6, 2);
            SFILTER_createRESON((RESONSTATE *)node);
            SFILTER_modifyRESON((RESONSTATE *)node, params);
            break;
        case kSNDFXNODE_AMPLIFIER:
            node = SNDMIXI_fxNodeTable[i];
            params[0] = SNDI_getb(record + 2, 2);
            SFILTER_createAMPLF((AMPLFSTATE *)node);
            SFILTER_modifyAMPLF((AMPLFSTATE *)node, params);
            break;
        case kSNDFXNODE_ECHO:
            node = SNDMIXI_fxNodeTable[i];
            params[0] = SNDI_getb(record + 2, 2);
            params[1] = outputrate << 8;
            params[2] = SNDI_getb(record + 4, 2) << 8;
            SFILTER_createECHO((ECHOSTATE *)node);
            SFILTER_modifyECHO((ECHOSTATE *)node, params);
            break;
        case kSNDFXNODE_MIXER:
            SFILTER_createMIX((MIXERSTATE *)SNDMIXI_fxNodeTable[i]);
            break;
        case kSNDFXNODE_SPLITTER:
            SFILTER_createSPLIT((SPLITSTATE *)SNDMIXI_fxNodeTable[i]);
            break;
        }
        if (record[1] != 0) {
            if (record[0] == kSNDFXNODE_SPLITTER && SNDMIXI_fxDescPtr->version >= 11) {
                unsigned char channels = record[1];     // two of them
                OUTPUTSLOT(channels & 0xF) = SNDMIXI_fxNodeTable[i];
                OUTPUTSLOT(channels >> 4) = SNDMIXI_fxNodeTable[i];
            } else {
                OUTPUTSLOT(record[1]) = SNDMIXI_fxNodeTable[i];
            }
        }
        record += SNDMIXI_fxNodeRecordSizes[*record];
    }
    link = SNDMIXI_fxCurLinkRecord;
    for (i = 0; i < SNDI_getb(&SNDMIXI_fxDescPtr->numlinks[graph], 4); i++) {
        SFILTER_connect(SNDMIXI_fxNodeTable[SNDI_getb(link, 4)], SNDMIXI_fxNodeTable[SNDI_getb(link + 4, 4)], link[8],
                        link[9]);
        link += 12;
    }
    MIX_fxSendBuffer.idle = 3000;
    memset(&MIX_fxSendBuffer, 0, 0x800);
    // which node is the source
    record = SNDMIXI_fxCurNodeRecord;
    SNDMIXI_fxNodeCount = 0;
    while (*record != kSNDFXNODE_SOURCE) {
        unsigned char kind = *record;
        SNDMIXI_fxNodeCount++;
        record += SNDMIXI_fxNodeRecordSizes[kind];
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smixfx", MIX_startSoftwareFx);
#ifdef SKIP_ASM
// Starts an effect: the graph for as many channels as the mixer has, or for the most below that.
void MIX_startSoftwareFx(int outputrate, unsigned char *data) {
    unsigned char *cursor = data + sizeof(SNDFXDESC);
    int graph;
    int i;
    int j;
    int count;

    MIX_stopSoftwareFx();
    SNDMIXI_fxGraphBuilt = 1;
    Util_MemCpy(&SNDMIXI_fxDesc, data, sizeof(SNDFXDESC));
    graph = sndmix.mc.outputchannels - 1;
    if (SNDI_getb(&SNDMIXI_fxDesc.numnodes[graph], 4) != 0) {
        SNDMIXI_fxChannelCount = sndmix.mc.outputchannels;
    } else {
        while (SNDI_getb(&SNDMIXI_fxDesc.numnodes[graph], 4) == 0) {
            graph--;
        }
        SNDMIXI_fxChannelCount = graph + 1;
    }
    SNDMIXI_fxGraphChannels = SNDMIXI_fxChannelCount;
    for (i = 0; i < graph; i++) {
        count = SNDI_getb(&SNDMIXI_fxDesc.numnodes[i], 4);
        for (j = 0; j < count; j++) {
            cursor += SNDMIXI_fxNodeRecordSizes[*cursor];
        }
        cursor += SNDI_getb(&SNDMIXI_fxDesc.numlinks[i], 4) * 12;
    }
    SNDMIXI_fxNewNodeRecord = cursor;
    count = SNDI_getb(&SNDMIXI_fxDesc.numnodes[graph], 4);
    for (j = 0; j < count; j++) {
        cursor += SNDMIXI_fxNodeRecordSizes[*cursor];
    }
    SNDMIXI_fxNewLinkRecord = cursor;
    SNDMIXI_buildFxGraph(outputrate, data);
    sndmix.fxadd = SNDMIXI_runFx;
    sndmix.wetbuson[0] = 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smixfx", MIX_stopSoftwareFx);
#ifdef SKIP_ASM
void MIX_stopSoftwareFx(void) {
    sndmix.fxadd = 0;
    SNDMIXI_destroyFxGraph();
    sndmix.wetbuson[0] = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_sendFxToIop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Gives the send to the IOP, whose effect it is for, as integers.
// PORT: hand-written VU0 loop (trapping add/addi have no gcc 2.95 pattern; the block moves its operands into fixed
// $4/$5/$6 itself: retail's `daddu $7,$4` then `daddu $4,$7` is gcc moving n out of the clobbered $4 for the asm's own
// `move $4, %0`): scales n floats of the send buffer by 127, converts them to int into the output buffer and clears
// the send buffer, 16 per pass. A port replaces it with the C loop.
void SNDMIXI_sendFxToIop(int n) {
    int *dst = sndmix.wetbusactive;
    if (dst != 0) {
        // PORT: PS2-only VU0 hand-written loop (scale by 127, convert, clear source); one inline asm block.
#if EE_INLINE_ASM
        __asm__ volatile(
            ".set push\n\t"
            ".set noreorder\n\t"
            ".set noat\n\t"
            "move $4, %0\n\t"
            "move $5, %1\n\t"
            "move $6, %2\n\t"
            "addiu $8, $0, 0x7F\n\t"
            "sll $4, $4, 2\n\t"
            "qmtc2.ni $8, $vf1\n\t"
            "add $4, $4, $5\n\t"
            "vitof0.xyzw $vf1, $vf1\n"
            "1:\n\t"
            "lqc2 $vf2, 0x0($5)\n\t"
            "lqc2 $vf3, 0x10($5)\n\t"
            "lqc2 $vf4, 0x20($5)\n\t"
            "lqc2 $vf5, 0x30($5)\n\t"
            "vmulx.xyzw $vf2, $vf2, $vf1x\n\t"
            "sq $0, 0x0($5)\n\t"
            "vmulx.xyzw $vf3, $vf3, $vf1x\n\t"
            "sq $0, 0x10($5)\n\t"
            "vmulx.xyzw $vf4, $vf4, $vf1x\n\t"
            "sq $0, 0x20($5)\n\t"
            "vmulx.xyzw $vf5, $vf5, $vf1x\n\t"
            "sq $0, 0x30($5)\n\t"
            "addi $5, $5, 0x40\n\t"
            "addi $6, $6, 0x40\n\t"
            "vftoi0.xyzw $vf2, $vf2\n\t"
            "vftoi0.xyzw $vf3, $vf3\n\t"
            "vftoi0.xyzw $vf4, $vf4\n\t"
            "vftoi0.xyzw $vf5, $vf5\n\t"
            "sqc2 $vf2, -0x40($6)\n\t"
            "sqc2 $vf3, -0x30($6)\n\t"
            "sqc2 $vf4, -0x20($6)\n\t"
            "bne $4, $5, 1b\n\t"
            "sqc2 $vf5, -0x10($6)\n\t"
            ".set pop\n"
            : : "r"(n), "r"(MIX_fxSendBuffer.samples), "r"(dst)
            : "$4", "$5", "$6", "$8", "memory");
#else
        {
            float *send = MIX_fxSendBuffer.samples;
            const float *end = send + n;
            do {
                int k;
                for (k = 0; k < 16; k++) {
                    dst[k] = (int)(send[k] * 127.0f);
                    send[k] = 0.0f;
                }
                send += 16;
                dst += 16;
            } while (send != end);
        }
#endif /* EE_INLINE_ASM */
    }
}
#endif
