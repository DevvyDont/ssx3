#include "common.h"
#include "eeasm.h"
#include "ealib/sballoc.h"
#include "ealib/shape.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"
#include "ealib/threads.h"

#ifdef SKIP_ASM
extern void Util_MemCpy(void *, void *, int);
int SFILTER_connect(SFILTERNODE* source, SFILTERNODE* dest, int outSlot, int inSlot);
extern void SFILTER_lpfRC();
int SFILTER_createLPFRC(LPFRCSTATE* node);
void SFILTER_modifyLPFRC(LPFRCSTATE* node, int *params);
extern int SFILTER_hpfFIR8_x(void *, int, void *, void *, int) __asm__("SFILTER_hpfFIR8");
int SFILTER_createHPFFIR8(HPFSTATE *self);
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", MIXI_mixScaled);
#ifdef SKIP_ASM
/**
 * Adds a block of float samples, scaled, into another: dst[k] += src[k] * scale (MMI / VU0 loop, 16 at a time).
 *
 * MIX_reset installs it as the mixer's mix function (+0x1E0 of sndmix).
 *
 * @param n  the number of samples
 * @param src  the source samples
 * @param dst  the destination samples
 * @param scale  the gain
 */
// From peak3project's fork (github.com/peak3project/ssx3).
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
/**
 * Sets where the effect send is delivered (D_00515B54, +0x14 of the mixer state): SNDMIXI_sendFxToIop converts the send
 * buffer into it and SNDMIXI_runFx copies into it instead of running the effect.
 *
 * SNDDRV_buildIopCommandBuffer sets it and SNDPLATFORM_restore clears it at shutdown.
 *
 * @param sendOutput  the destination, or 0
 */
void MIX_setFxSendOutput(int sendOutput) {
    *(int*)&sndmix.wetbusactive = sendOutput;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", MIX_getFxSendBuffer);
#ifdef SKIP_ASM
extern int MIX_fxSendBuffer_BC10[4] __asm__("MIX_fxSendBuffer");

/**
 * Returns the mixer's effect send buffer (MIX_fxSendBuffer). No callers.
 *
 * @return the buffer
 */
int *MIX_getFxSendBuffer(void) {
    return MIX_fxSendBuffer_BC10;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_getFxOutputSlot);
#ifdef SKIP_ASM
/**
 * Looks up which effect output feeds a speaker: entry [effect layout - 1][mixer outputs - 1][code - 1] of the 6 x 6 x 6
 * table SNDMIXI_fxOutputSlotTable.
 *
 * Called by SNDMIXI_buildFxGraph when it wires an effect's output nodes.
 *
 * @param effectChannels  the channel count the effect was made for
 * @param mixerChannels  the mixer's output count
 * @param channelCode  the node's channel code (1-6)
 * @return the output slot
 */
unsigned char SNDMIXI_getFxOutputSlot(int effectChannels, int mixerChannels, int channelCode) {
    return SNDMIXI_fxOutputSlotTable[effectChannels - 1][mixerChannels - 1][channelCode - 1];
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_runFx);
#ifdef SKIP_ASM
struct Q_BC58 { int x; int arr[1]; };
struct Obj_BC58 { int (*fn)(struct Obj_BC58 *, int, int, int, int); };
extern char MIX_fxSendBuffer_BC58[] __asm__("MIX_fxSendBuffer");
extern int SNDMIXI_fxDescPtr_BC58 __asm__("SNDMIXI_fxDescPtr");
extern int *SNDMIXI_fxNodeTable_BC58 __asm__("SNDMIXI_fxNodeTable");
extern struct Obj_BC58 **SNDMIXI_fxOutputSlots_BC58 __asm__("SNDMIXI_fxOutputSlots");
extern int SNDMIXI_fxNodeCount_BC58 __asm__("SNDMIXI_fxNodeCount");
extern signed char SNDMIXI_fxRouteTable_BC58[][6][6][6] __asm__("SNDMIXI_fxRouteTable");
extern void *f_6210_BC58(void *, int, int) __asm__("memset");
extern void f_51E8_BC58(int, void *, int) __asm__("Util_MemCpy");
extern int f_72F8_BC58(int, int) __asm__("SNDI_getb");
extern void f_F798_BC58(int, void *) __asm__("SFILTER_initSOURCE");

/**
 * Runs the software effect after each mix slice (installed as the mixer's output hook by MIX_startSoftwareFx).
 *
 * When a send destination is set (D_00515B54) the send buffer is just copied there and cleared. Otherwise the effect
 * stops after 3000 slices without send input (the counter at +0x1800 of the send buffer, cleared by MIX_audioslice).
 * When the layout has nodes, the send buffer feeds the graph (SFILTER_initSOURCE) and each output node is pulled and mixed
 * into its mixer output and, per the routing table SNDMIXI_fxRouteTable, into the others it covers. The send buffer is then
 * cleared.
 *
 * @param n  the frames in the slice
 */
void SNDMIXI_runFx(int n) {
    int done[6];
    int scratchBuffer, wetBuffer, i, j;
    struct Obj_BC58 *obj;
    signed char *routeEntry;
    signed char *routeTable;
    char *buf;

    f_6210_BC58(done, 0, 0x18);
    if ((sndmix.wetbusactive) != 0) {
        f_51E8_BC58(((int)sndmix.wetbusactive), MIX_fxSendBuffer_BC58, n * 4);
        f_6210_BC58(MIX_fxSendBuffer_BC58, 0, n * 4);
        return;
    }
    buf = MIX_fxSendBuffer_BC58;
    scratchBuffer = ((int)sndmix.ptempbuf[0]);
    wetBuffer = ((int)sndmix.ptempbuf[1]);
    if (++*(int *)(buf + 0x1800) >= 3000) {
        return;
    }
    if (f_72F8_BC58((int)&((struct Q_BC58 *)SNDMIXI_fxDescPtr_BC58)->arr[SNDMIXI_fxChannelCount], 4) != 0) {
        f_F798_BC58(SNDMIXI_fxNodeTable_BC58[SNDMIXI_fxNodeCount_BC58], buf);
        for (i = 0; i < sndmix.mc.outputchannels; i++) {
            if (done[i] != 0) continue;
            obj = SNDMIXI_fxOutputSlots_BC58[i + 1];
            if (obj == 0) continue;
            obj->fn(obj, n, scratchBuffer, wetBuffer, i + 1);
            ((void (*)(int, int, int, float))sndmix.mix)(n, wetBuffer, (int)sndmix.pmixbuf[i], 1.0f);
            done[i] = 1;
            routeTable = (signed char *)SNDMIXI_fxRouteTable_BC58[SNDMIXI_fxChannelCount];
            routeEntry = routeTable + sndmix.mc.outputchannels * 36 + i * 6;
            for (j = 0; j < sndmix.mc.outputchannels; j++, routeEntry++) {
                if (*routeEntry >= 0) {
                    ((void (*)(int, int, int, float))sndmix.mix)(n, wetBuffer, (int)sndmix.pmixbuf[*routeEntry], 1.0f);
                    done[*routeEntry] = 1;
                }
            }
        }
    }
    f_6210_BC58(MIX_fxSendBuffer_BC58, 0, n * 4);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_destroyFxGraph);
#ifdef SKIP_ASM
struct FXDESC_BEC8 { unsigned char head[8]; int nodeCount[6]; };
extern struct FXDESC_BEC8 *SNDMIXI_fxDescPtr_BEC8 __asm__("SNDMIXI_fxDescPtr");
extern void **SNDMIXI_fxNodeTable;
extern void **SNDMIXI_fxOutputSlots;
// The names SNDMIXI_fx{Cur,New}{Node,Link}Record are ours, not EA's: they say what the pointers are, and were picked
// among such names because the compiler orders these four by a hash of their names (SNDMIXI_destroyFxGraph matches with them).
extern int SNDMIXI_fxGraphChannels_BEC8 __asm__("SNDMIXI_fxGraphChannels");
extern int SNDMIXI_fxGraphBuilt_BEC8 __asm__("SNDMIXI_fxGraphBuilt");
extern int MIX_fxSendBuffer_BEC8[] __asm__("MIX_fxSendBuffer");
extern void SNDMEMI_free_BEC8(void *) __asm__("SNDMEMI_free");
extern int SNDI_getb_BEC8(void *, int) __asm__("SNDI_getb");
extern void *memset_BEC8(void *, int, unsigned int) __asm__("memset");

/**
 * Frees the software effect's filter graph (EA's MIX_destroy), if one is built (SNDMIXI_fxGraphBuilt).
 *
 * Releases and frees every node of the current layout, the node list and the output slots, forgets the layout's node
 * and link records and clears the send buffer. MIX_stopSoftwareFx calls it.
 *
 * The four record pointers' names matter: the compiler numbers their hoisted address halves by a hash of the names,
 * and that number decides which one it does not keep in a register.
 */
void SNDMIXI_destroyFxGraph(void) {
    int count;
    int i;

    if (SNDMIXI_fxGraphBuilt_BEC8 != 0) {
        count = SNDI_getb_BEC8(&SNDMIXI_fxDescPtr_BEC8->nodeCount[SNDMIXI_fxGraphChannels_BEC8 - 1], 4);
        if (count != 0) {
            for (i = 0; i < count; i++) {
                if (((SFILTERNODE *)SNDMIXI_fxNodeTable[i])->restorefn != 0) {
                    ((SFILTERNODE *)SNDMIXI_fxNodeTable[i])->restorefn(SNDMIXI_fxNodeTable[i]);
                    ((SFILTERNODE *)SNDMIXI_fxNodeTable[i])->restorefn = 0;
                }
                if (SNDMIXI_fxNodeTable[i] != 0) {
                    SNDMEMI_free_BEC8(SNDMIXI_fxNodeTable[i]);
                    SNDMIXI_fxNodeTable[i] = 0;
                }
            }
        }
        if (SNDMIXI_fxNodeTable != 0) {
            SNDMEMI_free_BEC8(SNDMIXI_fxNodeTable);
            SNDMIXI_fxNodeTable = 0;
        }
        for (i = 0; i < 6; i++) {
            if (SNDMIXI_fxOutputSlots[i] != 0) {
                SNDMIXI_fxOutputSlots[i] = 0;
            }
        }
        if (SNDMIXI_fxOutputSlots != 0) {
            SNDMEMI_free_BEC8(SNDMIXI_fxOutputSlots);
            SNDMIXI_fxOutputSlots = 0;
        }
        SNDMIXI_fxNewNodeRecord = 0;
        SNDMIXI_fxNewLinkRecord = 0;
        SNDMIXI_fxCurLinkRecord = 0;
        SNDMIXI_fxCurNodeRecord = 0;
        SNDMIXI_fxGraphBuilt_BEC8 = 0;
        memset_BEC8(MIX_fxSendBuffer_BEC8, 0, 0x800);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_buildFxGraph);
#ifdef SKIP_ASM
struct Hdr_C070 {
    unsigned char b0;
    unsigned char b1;
    unsigned char ver;
    unsigned char b3;
    int f4;
    int cnt[6];
    int len[6];
};
extern struct Hdr_C070 *SNDMIXI_fxDescPtr;
extern int MIX_fxSendBuffer_C070[] __asm__("MIX_fxSendBuffer");
extern struct Hdr_C070 SNDMIXI_fxDesc_C070 __asm__("SNDMIXI_fxDesc");
extern int SNDMIXI_fxNodeCount;
extern int SNDMIXI_fxNodeSizes[];
extern int SNDMIXI_fxNodeRecordSizes_C070[] __asm__("SNDMIXI_fxNodeRecordSizes");
extern void *f_5C60_C070(int) __asm__("SNDMEMI_alloc");
extern void *memset_C070(void *, int, unsigned int) __asm__("memset");
extern int f_72F8_C070(void *, int) __asm__("SNDI_getb");
extern int f_EE88_C070(void *) __asm__("SFILTER_createLPFFIR8");
extern void f_EED0_C070(void *, int *) __asm__("SFILTER_modifyLPFFIR8");
extern void f_A9D8_C070(void *, int *) __asm__("SFILTER_modifyHPFFIR8");
extern int f_EFB0_C070(void *) __asm__("SFILTER_createBPFFIR8");
extern void f_EFF8_C070(void *, int *) __asm__("SFILTER_modifyBPFFIR8");
extern int f_F128_C070(void *) __asm__("SFILTER_createAMPLF");
extern void f_F158_C070(void *, int *) __asm__("SFILTER_modifyAMPLF");
extern int f_F2C0_C070(void *) __asm__("SFILTER_createMIX");
extern int f_F498_C070(void *) __asm__("SFILTER_createRESON");
extern void f_F4D0_C070(void *, int *) __asm__("SFILTER_modifyRESON");
extern int f_F6F8_C070(void *) __asm__("SFILTER_createSPLIT");
extern int f_F7B0_C070(void *) __asm__("SFILTER_createSOURCE");
extern int f_F998_C070(void *) __asm__("SFILTER_createECHO");
extern void f_F9D8_C070(void *, int *) __asm__("SFILTER_modifyECHO");

/**
 * Builds the software effect's filter graph from its description (SNDMIXI_fxDesc, read by MIX_startSoftwareFx).
 *
 * Allocates the node list and output slots (SNDMIXI_fxNodeTable, SNDMIXI_fxOutputSlots), then for each node record of the chosen layout
 * creates the node by type (0-9; type 1 a one-pole low-pass, type 3 a high-pass FIR, the others set up by SFILTER_createLPFFIR8
 * .. SFILTER_createECHO) with its parameters at the output rate, and maps nodes with a channel code to their output slot
 * (SNDMIXI_getFxOutputSlot). Then it connects the links (12-byte records: source, destination, slots; SFILTER_connect), primes the
 * send buffer's idle counter at 3000, clears the buffer and counts the nodes (SNDMIXI_fxNodeCount).
 *
 * @param rate  the output sample rate
 */
void SNDMIXI_buildFxGraph(int rate) {
    int i;
    int last;
    int count;
    unsigned char *nodeRecord;
    unsigned char *link;
    void *obj;
    int params[4];

    SNDMIXI_fxDescPtr = &SNDMIXI_fxDesc_C070;
    SNDMIXI_fxOutputSlots = f_5C60_C070(0x1C);
    memset_C070(SNDMIXI_fxOutputSlots, 0, 0x1C);
    last = SNDMIXI_fxChannelCount - 1;
    SNDMIXI_fxCurNodeRecord = SNDMIXI_fxNewNodeRecord;
    SNDMIXI_fxCurLinkRecord = SNDMIXI_fxNewLinkRecord;
    count = f_72F8_C070(&SNDMIXI_fxDescPtr->cnt[last], 4);
    SNDMIXI_fxNodeTable = f_5C60_C070(count * 4);
    nodeRecord = SNDMIXI_fxCurNodeRecord;
    for (i = 0; i < count; i++) {
        SNDMIXI_fxNodeTable[i] = f_5C60_C070(SNDMIXI_fxNodeSizes[*nodeRecord]);
        memset_C070(SNDMIXI_fxNodeTable[i], 0, SNDMIXI_fxNodeSizes[*nodeRecord]);
        memset_C070(params, 0, 0x10);
        switch (*nodeRecord) {
        case 0:
            f_F7B0_C070(SNDMIXI_fxNodeTable[i]);
            break;
        case 1:
            obj = SNDMIXI_fxNodeTable[i];
            params[0] = f_72F8_C070(nodeRecord + 4, 2) << 8;
            params[1] = rate << 8;
            params[2] = f_72F8_C070(nodeRecord + 6, 2);
            SFILTER_createLPFRC((LPFRCSTATE*)obj);
            SFILTER_modifyLPFRC((LPFRCSTATE*)obj, params);
            break;
        case 2:
            obj = SNDMIXI_fxNodeTable[i];
            params[0] = f_72F8_C070(nodeRecord + 2, 2) << 8;
            params[1] = rate << 8;
            f_EE88_C070(obj);
            f_EED0_C070(obj, params);
            break;
        case 3:
            obj = SNDMIXI_fxNodeTable[i];
            params[0] = f_72F8_C070(nodeRecord + 2, 2) << 8;
            params[1] = rate << 8;
            SFILTER_createHPFFIR8(obj);
            f_A9D8_C070(obj, params);
            break;
        case 4:
            obj = SNDMIXI_fxNodeTable[i];
            params[0] = f_72F8_C070(nodeRecord + 4, 2) << 8;
            params[1] = f_72F8_C070(nodeRecord + 6, 2) << 8;
            params[2] = rate << 8;
            f_EFB0_C070(obj);
            f_EFF8_C070(obj, params);
            break;
        case 5:
            obj = SNDMIXI_fxNodeTable[i];
            params[0] = f_72F8_C070(nodeRecord + 2, 2) << 8;
            params[1] = rate << 8;
            params[2] = f_72F8_C070(nodeRecord + 4, 2) << 8;
            params[3] = f_72F8_C070(nodeRecord + 6, 2);
            f_F498_C070(obj);
            f_F4D0_C070(obj, params);
            break;
        case 6:
            obj = SNDMIXI_fxNodeTable[i];
            params[0] = f_72F8_C070(nodeRecord + 2, 2);
            f_F128_C070(obj);
            f_F158_C070(obj, params);
            break;
        case 7:
            obj = SNDMIXI_fxNodeTable[i];
            params[0] = f_72F8_C070(nodeRecord + 2, 2);
            params[1] = rate << 8;
            params[2] = f_72F8_C070(nodeRecord + 4, 2) << 8;
            f_F998_C070(obj);
            f_F9D8_C070(obj, params);
            break;
        case 8:
            f_F2C0_C070(SNDMIXI_fxNodeTable[i]);
            break;
        case 9:
            f_F6F8_C070(SNDMIXI_fxNodeTable[i]);
            break;
        }
        if (nodeRecord[1] != 0) {
            if (nodeRecord[0] == 9 && SNDMIXI_fxDescPtr->ver >= 11) {
                unsigned char ch = nodeRecord[1];
                SNDMIXI_fxOutputSlots[SNDMIXI_getFxOutputSlot(SNDMIXI_fxChannelCount, sndmix.mc.outputchannels, ch & 0xF)] = SNDMIXI_fxNodeTable[i];
                SNDMIXI_fxOutputSlots[SNDMIXI_getFxOutputSlot(SNDMIXI_fxChannelCount, sndmix.mc.outputchannels, ch >> 4)] = SNDMIXI_fxNodeTable[i];
            } else {
                SNDMIXI_fxOutputSlots[SNDMIXI_getFxOutputSlot(SNDMIXI_fxChannelCount, sndmix.mc.outputchannels, nodeRecord[1])] = SNDMIXI_fxNodeTable[i];
            }
        }
        nodeRecord += SNDMIXI_fxNodeRecordSizes_C070[*nodeRecord];
    }
    link = SNDMIXI_fxCurLinkRecord;
    for (i = 0; i < f_72F8_C070(&SNDMIXI_fxDescPtr->len[last], 4); i++) {
        SFILTER_connect((SFILTERNODE*)SNDMIXI_fxNodeTable[f_72F8_C070(link, 4)], (SFILTERNODE*)SNDMIXI_fxNodeTable[f_72F8_C070(link + 4, 4)], link[8], link[9]);
        link += 12;
    }
    MIX_fxSendBuffer_C070[0x1800 / 4] = 3000;
    memset_C070(MIX_fxSendBuffer_C070, 0, 0x800);
    nodeRecord = SNDMIXI_fxCurNodeRecord;
    SNDMIXI_fxNodeCount = 0;
    while (*nodeRecord != 0) {
        unsigned char nodeKind = *nodeRecord;
        SNDMIXI_fxNodeCount++;
        nodeRecord += SNDMIXI_fxNodeRecordSizes_C070[nodeKind];
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smixfx", MIX_startSoftwareFx);
#ifdef SKIP_ASM
struct Hdr_C630 {
    int f0;
    int f4;
    int cnt[6];
    int len[6];
};
struct G_C630 {
    char pad00[0x5];
    unsigned char n;
    char pad06[0xF - 0x6];
    signed char fF;
    void *f10;
};
extern struct Hdr_C630 SNDMIXI_fxDesc_C630 __asm__("SNDMIXI_fxDesc");
extern int D_005175C8_C630[] __asm__("D_005175C8");
extern int SNDMIXI_fxNodeRecordSizes_C630[] __asm__("SNDMIXI_fxNodeRecordSizes");
extern int SNDMIXI_fxGraphBuilt;
extern int SNDMIXI_fxGraphChannels;
extern int SNDI_getb_C630(void *p, int size) __asm__("SNDI_getb");
extern void SNDMIXI_buildFxGraph_C630(int a, unsigned char *data) __asm__("SNDMIXI_buildFxGraph");

extern struct G_C630 sndmix_C630 __asm__("sndmix");
/**
 * Loads a software effect (reverb) and starts it.
 *
 * Removes the current one (MIX_stopSoftwareFx), copies the 0x38-byte header, picks the largest channel layout the effect has
 * nodes for up to the mixer's output count (SNDMIXI_fxChannelCount), finds that layout's node and link lists
 * (SNDMIXI_fxNewNodeRecord, SNDMIXI_fxNewLinkRecord), builds the graph (SNDMIXI_buildFxGraph), installs SNDMIXI_runFx
 * as the mixer's output hook (+0x10) and turns the send on (+0x0F). Called by SNDDRV_applyFxBus.
 * @param outputRate  the output sample rate
 * @param data  the effect description
 */
void MIX_startSoftwareFx(int outputRate, unsigned char *data) {
    unsigned char *nodeCursor = data + 0x38;
    int n;
    int i;
    int j;
    int k;

    MIX_stopSoftwareFx();
    SNDMIXI_fxGraphBuilt = 1;
    Util_MemCpy(&SNDMIXI_fxDesc_C630, data, 0x38);
    n = sndmix_C630.n - 1;
    if (SNDI_getb_C630(&SNDMIXI_fxDesc_C630.cnt[n], 4) != 0) {
        SNDMIXI_fxChannelCount = sndmix_C630.n;
    } else {
        while (SNDI_getb_C630(&D_005175C8_C630[n], 4) == 0) {
            n--;
        }
        SNDMIXI_fxChannelCount = n + 1;
    }
    SNDMIXI_fxGraphChannels = SNDMIXI_fxChannelCount;
    for (i = 0; i < n; i++) {
        k = SNDI_getb_C630(&D_005175C8_C630[i], 4);
        for (j = 0; j < k; j++) {
            nodeCursor += SNDMIXI_fxNodeRecordSizes_C630[*nodeCursor];
        }
        nodeCursor += SNDI_getb_C630(&D_005175C8_C630[i + 6], 4) * 12;
    }
    SNDMIXI_fxNewNodeRecord = nodeCursor;
    k = SNDI_getb_C630(&D_005175C8_C630[n], 4);
    for (j = 0; j < k; j++) {
        nodeCursor += SNDMIXI_fxNodeRecordSizes_C630[*nodeCursor];
    }
    SNDMIXI_fxNewLinkRecord = nodeCursor;
    SNDMIXI_buildFxGraph_C630(outputRate, data);
    sndmix_C630.f10 = SNDMIXI_runFx;
    sndmix_C630.fF = 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smixfx", MIX_stopSoftwareFx);
#ifdef SKIP_ASM
struct S_C848 { char pad[0xF]; char a; int b; };

extern struct S_C848 sndmix_C848 __asm__("sndmix");
/**
 * Stops the software effect: clears the mixer's output hook (+0x10), frees the graph (SNDMIXI_destroyFxGraph) and turns the send
 * off (+0x0F).
 *
 * Called by SNDDRV_applyFxBus and MIX_startSoftwareFx.
 */
void MIX_stopSoftwareFx(void) {
    sndmix_C848.b = 0;
    SNDMIXI_destroyFxGraph();
    sndmix_C848.a = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixfx", SNDMIXI_sendFxToIop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

struct s5D80 {                      /* MIX_fxSendBuffer: the effect send buffer */
    float f0000[0x600];
    int f1800;
};

extern struct s5D80 MIX_fxSendBuffer;

/**
 * Delivers the effect send to the IOP instead of running it here (an output hook installed by SNDDRV_setupIopEffect).
 *
 * When a destination is set (D_00515B54), an MMI / VU0 loop scales the send buffer's floats by 127, converts them to
 * integers into it and clears the send buffer, 16 at a time.
 *
 * @param n  the number of samples
 */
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
            : : "r"(n), "r"(MIX_fxSendBuffer.f0000), "r"(dst)
            : "$4", "$5", "$6", "$8", "memory");
#else
        {
            float *send = MIX_fxSendBuffer.f0000;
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
