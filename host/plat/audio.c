// Host platform layer: plat/audio, the snd library's platform layer (notes/port/PLATFORM.md, plat/audio).
//
// On the PS2, SNDPLATFORM_* drive EA's SNDDRV.IRX on the IOP (SIF RPC, IOP heap, SPU2 voices). The host replaces
// them at that seam (host/replaced_functions.txt): for now a null driver. Its init does the one EE-side part of the
// real init that the game's own platform bodies need: it lays out the EE-to-IOP command buffer
// (SNDDRV_buildIopCommandBuffer: the SPU / IOP-CPU voice block the voice calls write) and creates the EE software mixer
// (MIX_create, sndmix) that packet streams (movies, music, speech) play on. It starts nothing: no SNDDRV thread, RPC or
// vblank handler, so the buffer is never sent, the mixer never runs (MIX_audio), no voice ever sounds or ends, and the
// sound system's tick (SNDSYSI_timerservice, which SNDDRV_thread runs once per mixed buffer) never runs.
// It also keeps the real init's sound-memory bookkeeping (the SPU2 segment table and its limits), so banks load:
// SNDPLATFORM_memalloc places them as there, and the downloads land in host memory at once (an SPU2 RAM image for
// render kind 8, the IOP heap block, which is host memory, for kind 0x100).
// TODO(plat/audio): the real module (PLATFORM.md): the driver tick (SNDDRV_thread's work at the output rate), an output
// sink for MIX_audio's PCM, a software voice engine for the SPU2 voices (render kind 8, reading gSpuRam), a reverb;
// and the rest of the null driver (voices ended at once) as the boot reaches those calls.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "hostlog.h"

// The game's declarations (sndgs, MIXCONFIG), seen as the game's host units see them (host_compile.py: -DSKIP_ASM
// -DHOST, warnings off).
#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ealib/snd.h"
#pragma clang diagnostic pop

#include <stdlib.h>
#include <string.h>

void SNDDRV_buildIopCommandBuffer(void);
void* SNDMEMI_alloc(int size);
void MIX_create(struct MIXCONFIG* cfg);
void SNDDRV_mixvoicefree(void);     // the mixer's channel-over callback (the real init's choice)

/** SPU2 sound RAM is 2 MB; SNDPLATFORM_memalloc hands out kind-8 memory in 64-byte units below it. */
#define SPU_RAM_SIZE 0x200000

/**
 * The SPU2 RAM image: kind-8 sample data the banks upload (SNDPLATFORM_download). Heap, not .bss: the host image must
 * stay below the game arena (plat/mem.c).
 */
static unsigned char* gSpuRam;

/**
 * The sound-memory part of SNDDRV_state (a plain C struct, so the retail layout holds on the host): the segment
 * table SNDPLATFORM_memalloc keeps sorted, and the usable range in 64-byte units. The real init sets the table and
 * the low / high limits; SNDDRV_setupSpuReverb sets the reverb work area's start, which caps the range from above.
 */
struct SndDrvMemory {
    char before[0x1A98];
    unsigned short numSegments;     // 0x1A98 in use (SNDPLATFORM_memalloc, SNDPLATFORM_memfree)
    unsigned short low;             // 0x1A9A first usable unit (the real init: 321, above the SPU2's reserved RAM)
    unsigned short high;            // 0x1A9C end of RAM (0x8000 units, 2 MB)
    unsigned short reverbStart;     // 0x1A9E start of the reverb work area (SNDDRV_setupSpuReverb)
    void* segments;                 // 0x1AA0 {start, size} pairs, maxbanks of them
};
extern struct SndDrvMemory SNDDRV_state;

/** The real init's SPU2 range, in 64-byte units: the first usable unit and the end of the 2 MB RAM. */
#define SPU_FIRST_UNIT 321
#define SPU_END_UNIT (SPU_RAM_SIZE >> 6)

/**
 * SNDPLATFORM_init: starts the platform sound driver; 0 is success. Of the real init (IOP modules, RPC, the SNDDRV
 * thread, the vblank tick, the IOP heap, the DTS encoder) the null driver keeps the command buffer, so the SPU and
 * IOP-CPU voice bodies (SNDPLATFORM_stop, _setpitch, _setfxlevel, ...) write into a block that is never sent, and the
 * EE mixer: created, as there, when a render mode mixes on the EE (rendermode bit 2), with the same configuration.
 */
int SNDPLATFORM_init(void)
{
    struct SNDSYSSET* set = &sndgs.sso.set;
    int i;

    if (!gSpuRam)
        gSpuRam = calloc(1, SPU_RAM_SIZE);
    SNDDRV_state.segments = SNDMEMI_alloc(set->maxbanks * 4);
    SNDDRV_buildIopCommandBuffer();     // the real init passes the output rate, which the builder reads from sndgs
    SNDDRV_state.low = SPU_FIRST_UNIT;
    SNDDRV_state.high = SPU_END_UNIT;
    if (SNDDRV_state.reverbStart == 0)
        SNDDRV_state.reverbStart = SPU_END_UNIT;    // no reverb work area until SNDDRV_setupSpuReverb places one
    for (i = 0; i < set->numrendermodes; i++) {
        if (set->rendermode[i] & 4) {
            struct MIXCONFIG mc;
            mc.outputrate = set->outputrate;
            mc.inputchannels = set->voicesmaincpu;
            mc.outputchannels = set->outputchannels + set->outputlfe;
            mc.outputinterleaved = 0;
            mc.chanovercallback = SNDDRV_mixvoicefree;
            MIX_create(&mc);
            HostLog("audio", "SNDPLATFORM_init: null driver (no sound); EE mixer: %d Hz, %d voices, %d channels",
                    mc.outputrate, mc.inputchannels, mc.outputchannels);
            return 0;
        }
    }
    HostLog("audio", "SNDPLATFORM_init: null driver (no sound); no render mode mixes on the EE: no mixer");
    return 0;
}

/** SNDPLATFORM_restore: shuts the platform sound driver down; 0 is success. */
int SNDPLATFORM_restore(void)
{
    return 0;
}

/**
 * SNDPLATFORM_download: uploads sample data to sound memory; returns the transfer's handle. The real one queues it
 * for the driver thread (SNDDRV_queueUpload); here the copy is done at once: kind 8 into the SPU2 RAM image (the
 * destination is an SPU2 address), kind 0x100 into the IOP heap block (host memory, the destination is a pointer).
 */
int SNDPLATFORM_download(int playLoc, int srcAddr, int dstAddr, int byteCount)
{
    if (playLoc == 8) {
        if (!gSpuRam || dstAddr < 0 || byteCount < 0 || dstAddr + byteCount > SPU_RAM_SIZE) {
            HostLog("audio", "SNDPLATFORM_download: SPU2 range 0x%x + 0x%x is outside its RAM; dropped",
                    dstAddr, byteCount);
            return 1;
        }
        memcpy(gSpuRam + dstAddr, (const void*)srcAddr, (size_t)byteCount);
    } else {
        memcpy((void*)dstAddr, (const void*)srcAddr, (size_t)byteCount);
    }
    return 1;
}

/** SNDPLATFORM_downloadcomplete: nonzero once an upload has finished, which with the copy done at once is always. */
int SNDPLATFORM_downloadcomplete(int key)
{
    (void)key;
    return 1;
}
