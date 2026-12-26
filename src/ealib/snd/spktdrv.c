#include "common.h"
#include "ealib/snddrv.h"
#include "ealib/shape.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDDRV_getmastervoice);
#ifdef SKIP_ASM
typedef struct { char pad[0x28]; short f; char pad2[0x62]; } R_E0E0;
typedef struct { R_E0E0 arr[100]; } W_E0E0;

// Returns the master voice of a voice: the channel's link when it has one, else the voice itself.
int SNDDRV_getmastervoice(int voice) {
    SNDGLOBALSTATE* driverState = &sndgs;
    int temp_2;
    int temp_4;

    temp_4 = voice + driverState->sso.set.voicesspu + driverState->sso.set.voicesiopcpu;
    temp_2 = ((W_E0E0*)driverState->chan)->arr[temp_4].f;
    return (temp_2 == -1) ? temp_4 : temp_2;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDDRV_getsamplechan);
#ifdef SKIP_ASM
// Returns which sample channel (1-5) of its master voice a voice is, or 0 when it has no master.
int SNDDRV_getsamplechan(int voice) {
    short *member;
    int master;
    int chanIndex;
    int slot;
    SNDGLOBALSTATE* driverState = &sndgs;
    CHANPUB *channel;

    chanIndex = voice + driverState->sso.set.voicesspu + driverState->sso.set.voicesiopcpu;
    channel = &driverState->chan[chanIndex];
    master = channel->masterchan;
    if (master == -1) {
        return 0;
    }
    member = &driverState->chan[master].voices[1];
    for (slot = 1; slot < 6; slot++, member++) {
        if (*member == chanIndex) {
            return slot;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDPLATFORM_packetoverhead);
#ifdef SKIP_ASM
// Returns 0: the platform layer needs no extra memory per packet player.
int SNDPLATFORM_packetoverhead(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDPLATFORM_packetplaycreate);
#ifdef SKIP_ASM
// Returns 0: creating a packet player needs no platform work.
int SNDPLATFORM_packetplaycreate(int instanceHandle, void *mem) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDPLATFORM_packetplaydestroy);
#ifdef SKIP_ASM
// Returns 0: destroying a packet player needs no platform work.
int SNDPLATFORM_packetplaydestroy(void) {
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/spktdrv", SNDPLATFORM_packetplay);
#ifdef SKIP_ASM
// Starts a packet-player voice on the software mixer: sets up each of its channels, applies the play options and
// starts them.
int SNDPLATFORM_packetplay(int pktChan, int idx, int timeMult, int filterAmount, int lowpassCutoff, int highpassCutoff,
                           SNDSAMPLEFORMAT *sampleFormat, SNDSAMPLEATTR *sampleAttr) {
    CHANPUB *chanEntry;
    int i;

    chanEntry = &sndgs.chan[idx];
    if (!(chanEntry->rendermode & 8)) {
    if (chanEntry->rendermode & 4) {
    for (i = 0; i < chanEntry->numchan; i++) {
        MIX_playinit(chanEntry->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu),
                          sampleFormat->samplerep, 0, 0, 0xFFFFFFFF, (int)sampleAttr->ptsdata[i], chanEntry->numchan,
                          ((int)chanEntry->frames), -1, -1, 0, 0, sampleAttr->platformver, i);
    }
    SNDPLATFORM_setpitch(chanEntry->voices[0]);
    SNDPLATFORM_setpan(chanEntry->voices[0]);
    SNDPLATFORM_setfxlevel(chanEntry->voices[0], 0);
    SNDPLATFORM_timemult(chanEntry->voices[0], timeMult);
    SNDDRV_setClipLevel(chanEntry->voices[0], filterAmount);
    SNDPLATFORM_lowpass(chanEntry->voices[0], lowpassCutoff);
    SNDPLATFORM_highpass(chanEntry->voices[0], highpassCutoff);
    for (i = 0; i < chanEntry->numchan; i++) {
        MIX_play(chanEntry->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu));
    }
    }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDPKTPLAYI_voicetopackethandle);
#ifdef SKIP_ASM
// Returns the packet player whose voice is a given channel, or -1.
int SNDPKTPLAYI_voicetopackethandle(int key) {
    int i;
    for (i = 0; i < sndgs.sso.set.maxstreams; i++) {
        SNDPACKETCHAN *pktChan = sndpps.ppc[i];
        if (pktChan != 0 && SNDVOICEI_get(pktChan->shandle) == key) return i;
    }
    return -1;
}
#endif
