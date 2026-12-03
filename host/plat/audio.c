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
