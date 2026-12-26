#include "common.h"
#include "ealib/shape.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"

#ifdef SKIP_ASM
int SNDVOICEI_get(int soundHandle);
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
int SNDPLATFORM_setpitch(int idx);
struct V_27E0 { char pad[0x1AC]; char v[1][16]; };

struct A_27E0 { char pad[0xCB0]; int64_t *mask; };

extern struct A_27E0 SNDDRV_state_27E0 __asm__("SNDDRV_state");
int SNDPLATFORM_setfxlevel(int id, int k);
int SNDPLATFORM_timemult(int channelIndex, int timeMult);
void SNDDRV_setClipLevel(int channelIndex, int amount);
void SNDPLATFORM_lowpass(int idx, int cutoff);
void SNDPLATFORM_highpass(int channelIndex, int cutoff);
void MIX_play(int voice);
#endif

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDDRV_getmastervoice);
#ifdef SKIP_ASM
typedef struct { char pad[0x28]; short f; char pad2[0x62]; } R_E0E0;
typedef struct { R_E0E0 arr[100]; } W_E0E0;

/**
 * Returns the master voice of a voice: the channel's link (+0x28) when it has one, else the voice itself.
 *
 * The channel is entry @p voice + sndgs +0x2F + sndgs +0x30 of the driver's channel table (sndgs +0x1F0,
 * 0x8C bytes each); a link of -1 means the voice is its own master. Used by the unpack setup callbacks (SFILTER_unpackmtpfinit,
 * SFILTER_unpackxapfinit) before SNDPKTPLAYI_voicetopackethandle.
 *
 * @param voice  the voice number
 * @return the channel index of the master voice (biased by the two reserved counts)
 */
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
/**
 * Returns which sample channel (1-5) of its master voice a voice is, or 0 when it has no master.
 *
 * Looks up the voice's channel entry (index @p voice + sso.set.voicesspu + sso.set.voicesiopcpu in sndgs.chan); when
 * its master link (masterchan) is set, scans the master's member list (voices[1..5]) for this channel and returns
 * the 1-based slot. Quirk: the master's own channel (slot 0) also returns 0.
 *
 * @param voice  the voice number
 * @return the sample channel within the group, 0 for the master or an unlinked voice
 */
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
/**
 * Returns 0: the platform layer needs no extra memory per packet player.
 *
 * Added to the packet player's own overhead by SNDPKTPLAY_overhead and skipped at the start of the player memory by
 * SNDPKTPLAY_create.
 *
 * @return 0
 */
int SNDPLATFORM_packetoverhead(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDPLATFORM_packetplaycreate);
#ifdef SKIP_ASM
/**
 * Returns 0: creating a packet player needs no platform work.
 *
 * SNDPKTPLAY_create fails with -6 if it is negative.
 *
 * @return 0
 */
int SNDPLATFORM_packetplaycreate(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktdrv", SNDPLATFORM_packetplaydestroy);
#ifdef SKIP_ASM
/**
 * Returns 0: destroying a packet player needs no platform work.
 *
 * Called by SNDPKTPLAY_destroy before it clears the player's slot (sndpps +0x304).
 *
 * @return 0
 */
int SNDPLATFORM_packetplaydestroy(void) {
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/spktdrv", SNDPLATFORM_packetplay);
#ifdef SKIP_ASM
extern void MIX_playinit_E1B0(int, int, int, int, unsigned int, void *, int, int, int, int, int, int, int, int)
    __asm__("MIX_playinit");

/**
 * Starts a packet-player voice on the software mixer: sets up each of its channels, applies the play options and starts
 * them.
 *
 * Only for a mixer voice: the channel entry (sndgs +0x1F0, index @p idx) must lack flag 8 and have flag 4 in +0x24. For
 * each of its +0x23 channels (shorts at +0x4, biased by sndgs +0x2F/+0x30) MIX_playinit prepares the mixer voice from
 * the sample representation (@p sampleFormat samplerep), the channel's sample data (@p sampleAttr ptsdata[i]), the
 * channel count, +0x14 and the platform version (@p sampleAttr platformver). Then, on the first channel,
 * SNDPLATFORM_setpitch (pitch), SNDPLATFORM_setpan (azimuth), SNDPLATFORM_setfxlevel (send, 0), and SNDPLATFORM_timemult,
 * SNDDRV_setClipLevel, SNDPLATFORM_lowpass and SNDPLATFORM_highpass with the four option values; finally MIX_play starts each
 * channel. The packet handle is unused.
 *
 * @param pktChan  the packet player handle (unused)
 * @param idx  the voice
 * @param timeMult  the time multiplier (play options +0xE)
 * @param filterAmount  the play options' filteramount (+0x12), the clip level for SNDDRV_setClipLevel
 * @param lowpassCutoff  the low-pass cutoff (play options +0x14)
 * @param highpassCutoff  the high-pass cutoff (play options +0x16)
 * @param sampleFormat  the sample format
 * @param sampleAttr  the sample attributes
 * @return 0
 */
int SNDPLATFORM_packetplay(int pktChan, int idx, int timeMult, int filterAmount, int lowpassCutoff, int highpassCutoff,
                           SNDSAMPLEFORMAT *sampleFormat, SNDSAMPLEATTR *sampleAttr) {
    CHANPUB *chanEntry;
    int i;

    chanEntry = &sndgs.chan[idx];
    if (!(chanEntry->rendermode & 8)) {
    if (chanEntry->rendermode & 4) {
    for (i = 0; i < chanEntry->numchan; i++) {
        MIX_playinit_E1B0(chanEntry->voices[i] - (sndgs.sso.set.voicesspu + sndgs.sso.set.voicesiopcpu),
                          sampleFormat->samplerep, 0, 0, 0xFFFFFFFF, sampleAttr->ptsdata[i], chanEntry->numchan,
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
// From peak3project's fork (github.com/peak3project/ssx3).




/**
 * Returns the packet player whose voice is a given channel, or -1.
 *
 * Scans the packet player slots (sndpps.ppc, sndgs's maxstreams of them) for a live one whose voice handle (shandle)
 * resolves through SNDVOICEI_get to @p key.
 *
 * @param key  the channel (a master voice from SNDDRV_getmastervoice)
 * @return the packet player handle, -1 if none
 */
int SNDPKTPLAYI_voicetopackethandle(int key) {
    int i;
    for (i = 0; i < sndgs.sso.set.maxstreams; i++) {
        SNDPACKETCHAN *pktChan = sndpps.ppc[i];
        if (pktChan != 0 && SNDVOICEI_get(pktChan->shandle) == key) return i;
    }
    return -1;
}
#endif
