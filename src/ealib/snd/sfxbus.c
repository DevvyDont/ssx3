#include "common.h"
#include "ealib/snddrv.h"
#include "ealib/ealib.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDmastervol);
#ifdef SKIP_ASM
// Sets the sound system's master volume and reapplies it to every playing channel.
int SNDmastervol(int masterVol) {
    int i;
    struct CHANPUB *channel;
    SNDSYS_entercritical();
    sndgs.mastervol = masterVol;
    for (i = 0; i < sndgs.voicestotal; i++) {
        channel = &sndgs.chan[i];
        if ((channel->status) == 1 && channel->handle >= 0) {
            iSNDcalcvol(i);
            SNDDRV_applyVolume(i);
        }
    }
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDFX_getBus);
#ifdef SKIP_ASM
// Returns the effect bus record for a bus number and render kind.
SNDFXBUS *SNDFX_getBus(int busIndex, int renderMode) {
    switch (renderMode & 0x71C) {
    case kSNDRENDER_SPU:
        return &sndgs.fxbusspu[busIndex];
    case kSNDRENDER_MAINCPU:
        return &sndgs.fxbusmain[busIndex];
    case kSNDRENDER_IOP:
        return &sndgs.fxbusiop[busIndex];
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDFX_flagsToRenderKinds);
#ifdef SKIP_ASM
// Converts bus selector flags into render-kind bits. 0x10 gives 4, 0x20 gives 0x100 and 0x40 gives 8.
int SNDFX_flagsToRenderKinds(ulong flags) {
    int result = (flags & 0x40) >> 3;
    if (flags & 0x10) result |= 4;
    if (flags & 0x20) result |= 0x100;
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDFX_configureBuses);
#ifdef SKIP_ASM
// Configures the effect buses selected by the flags and sets their level.
int SNDFX_configureBuses(int flags, int busLevel, int type, int data, int param) {
    int bits;
    int kindBit = 4;
    int base;
    SNDFXBUS *bus;

    if (!(flags & 0x1F8)) flags |= 0x1F8;
    bits = SNDFX_flagsToRenderKinds(flags);
    base = flags & ~0x1F8;
    while (bits) {
        if (kindBit & bits) {
            bus = SNDFX_getBus(base, kindBit);
            bus->type = type;
            bus->data = (unsigned char *)data;
            bus->param = param;
            SNDDRV_updateFxBus(base, kindBit);
            bits &= ~kindBit;
        }
        kindBit <<= 1;
    }
    SNDFX_setBusLevel(flags, type ? busLevel : 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDFX_setBusLevel);
#ifdef SKIP_ASM
// Sets the level of the effect buses selected by the flags and reapplies every channel's sends.
int SNDFX_setBusLevel(int busFlags, int busLevel) {
    int bus = busFlags & ~0x1F8;
    int i;
    int selectsKind8;
    if ((busFlags & 0x1F8) == 0) {
        busFlags |= 0x1F8;
    }
    if (busFlags & 0x10) {
        sndgs.fxbusmain[bus].level = busLevel;
    }
    if (busFlags & 0x20) {
        sndgs.fxbusiop[bus].level = busLevel;
    }
    selectsKind8 = busFlags & 0x40;
    if (selectsKind8) {
        sndgs.fxbusspu[bus].level = busLevel;
    }
    SNDSYS_entercritical();
    if (selectsKind8) {
        SNDFXPAN panPair;
        panPair.right = panPair.left = (float)busLevel * (1.0f / 127.0f);
        SNDFX_setBusPan(bus, kSNDRENDER_SPU, 0, &panPair);
    }
    for (i = 0; i < sndgs.voicestotal; i++) {
        struct CHANPUB *channel = &sndgs.chan[i];
        SND_setFxLevel(channel->handle, bus, channel->fxsendlevel[bus]);
    }
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDFX_setBusPan);
#ifdef SKIP_ASM
// Stores a kind-8 effect bus's pan pair and passes it to the platform.
int SNDFX_setBusPan(int busIndex, int flags, int unused, SNDFXPAN *panPair) {
    if (flags & kSNDRENDER_SPU) {
        SNDFXPAN *pan = &sndgs.fxbusspu[busIndex].pan;
        *pan = *panPair;
    }
    SNDDRV_setSpuReverbLevels(busIndex, flags);
    return 0;
}
#endif
