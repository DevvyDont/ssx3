// Host platform layer: plat/audio, the snd library's platform layer (notes/port/PLATFORM.md, plat/audio).
//
// On the PS2, SNDPLATFORM_* drive EA's SNDDRV.IRX on the IOP (SIF RPC, IOP heap, SPU2 voices). The host replaces
// them at that seam (host/replaced_functions.txt): for now a null driver. Its init does the one EE-side part of the
// real init that the game's own platform bodies need: it lays out the EE-to-IOP command buffer
// (SNDDRV_buildIopCommandBuffer: the SPU / IOP-CPU voice block the voice calls write) and creates the EE software mixer
// (MIX_create, sndmix) that packet streams (movies, music, speech) play on. It starts nothing: no SNDDRV thread, RPC or
// vblank handler, so the buffer is never sent, the mixer never runs (MIX_audio), no voice ever sounds or ends, and the
// sound system's tick (SNDSYSI_timerservice, which SNDDRV_thread runs once per mixed buffer) never runs.
// TODO(plat/audio): the real module (PLATFORM.md): the driver tick (SNDDRV_thread's work at the output rate), an output
// sink for MIX_audio's PCM, a software voice engine for the SPU2 voices (render kind 8), a reverb; and the rest of the
// null driver (downloads accepted into host memory, voices ended at once) as the boot reaches those calls.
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

void SNDDRV_buildIopCommandBuffer(void);
void MIX_create(struct MIXCONFIG* cfg);
void SNDDRV_mixvoicefree(void);     // the mixer's channel-over callback (the real init's choice)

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

    SNDDRV_buildIopCommandBuffer();     // the real init passes the output rate, which the builder reads from sndgs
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
