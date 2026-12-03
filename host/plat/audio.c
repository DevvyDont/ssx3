// Host platform layer: plat/audio, the snd library's platform layer (notes/port/PLATFORM.md, plat/audio).
//
// On the PS2, SNDPLATFORM_* drive EA's SNDDRV.IRX on the IOP (SIF RPC, IOP heap, SPU2 voices). The host replaces
// them at that seam (host/replaced_functions.txt): for now a null driver whose init succeeds and starts nothing, so
// no SNDDRV thread, RPC or vblank handler exists and no voice ever sounds.
// TODO(plat/audio): the real module (PLATFORM.md): an output sink for MIX_audio's PCM, a software voice engine for
// the SPU2 voices (render kind 8), a reverb; and the rest of the null driver (downloads accepted into host memory,
// voices ended at once) as the boot reaches those calls.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "hostlog.h"

/** SNDPLATFORM_init: starts the platform sound driver. The null driver has nothing to start; 0 is success. */
int SNDPLATFORM_init(void)
{
    HostLog("audio", "SNDPLATFORM_init: null driver (no sound)");
    return 0;
}

/** SNDPLATFORM_restore: shuts the platform sound driver down; 0 is success. */
int SNDPLATFORM_restore(void)
{
    return 0;
}

/**
 * SNDPLATFORM_packetplay: starts a packet stream's voices (movie and music streams). On the PS2 it hands them to the
 * EE software mixer (MIX_playinit / MIX_play) that SNDPLATFORM_init created; the null driver created none, so no
 * voice starts (BOOT.md crash 33: MIX_playinit on the missing mixer). 0 is what the game's version returns.
 * TODO(plat/audio): the real module keeps the game's body and creates the mixer in its init.
 */
int SNDPLATFORM_packetplay(int pktChan, int idx, int timeMult, int filterAmount, int lowpassCutoff, int highpassCutoff,
                           void* sampleFormat, void* sampleAttr)
{
    static int logged;
    (void)pktChan, (void)idx, (void)timeMult, (void)filterAmount, (void)lowpassCutoff, (void)highpassCutoff;
    (void)sampleFormat, (void)sampleAttr;
    if (!logged++)
        HostLog("audio", "SNDPLATFORM_packetplay: null driver, the stream's voices stay silent");
    return 0;
}
