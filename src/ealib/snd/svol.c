#include "common.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/svol", SNDautovol);
#ifdef SKIP_ASM
// Fades a sound's volume to a target over a number of 100 Hz ticks.
int SNDautovol(int soundHandle, int n, int targetVol) {
    int chanIndex = SNDVOICEI_get(soundHandle);
    int setChan;
    if (chanIndex >= 0) {
        if (n <= 0) n = 1;
        setChan = -1;
        targetVol <<= 16;
        while (iSNDpatchkey(chanIndex, &setChan)) {
            CHANPUB* channel = &sndgs.chan[setChan];
            channel->fadeTargetVol = targetVol;
            channel->fadePer100Hz = (targetVol - channel->programmedVol) / n;
        }
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDvol);
#ifdef SKIP_ASM
// Sets a sound's volume immediately, cancelling any fade.
int SNDvol(int soundHandle, int volume) {
    int setChan;
    int chanIndex;
    struct CHANPUB *channel;

    chanIndex = SNDVOICEI_get(soundHandle);
    if (chanIndex >= 0) {
        setChan = -1;
        while (iSNDpatchkey(chanIndex, &setChan) != 0) {
            channel = &sndgs.chan[setChan];
            channel->fadePer100Hz = 0;
            if (channel->programmedVol == volume << 16) return 0;
            channel->programmedVol = volume << 16;
            iSNDcalcvol(setChan);
            SNDDRV_applyVolume(setChan);
            if (channel->fxsend[0] > 0) SNDPLATFORM_setfxlevel(channel->voices[0], 0);
        }
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SND_getVolume);
#ifdef SKIP_ASM
// Returns a sound's current volume.
short SND_getVolume(int soundHandle) {
    int i = SNDVOICEI_get(soundHandle);
    if (i < 0) {
        return -8;
    }
    return *(short *)((char*)&sndgs.chan[i] + 0x3A);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SND_setDryLevel);
#ifdef SKIP_ASM
// Sets a sound's dry level.
int SND_setDryLevel(int soundHandle, int dryLevel) {
    int setChan;
    int chanIndex;

    chanIndex = SNDVOICEI_get(soundHandle);
    if (chanIndex >= 0) {
        setChan = -1;
        while (iSNDpatchkey(chanIndex, &setChan) != 0) {
            
            sndgs.chan[setChan].drylevel = dryLevel;
            SNDDRV_applyDryLevel(setChan);
        }
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDpitchmult);
#ifdef SKIP_ASM
void iSNDcalcpitch_2(int idx, int unused) __asm__("iSNDcalcpitch");      // EA passes one too many here

// Sets a sound's pitch multiplier and recomputes its pitch.
int SNDpitchmult(int soundHandle, int pitchMult) {
    int setChan;
    int chanIndex;
    CHANPUB *channel;
    SNDGLOBALSTATE *sndState;
    int i;
    chanIndex = SNDVOICEI_get(soundHandle);
    if (chanIndex >= 0) {
        setChan = -1;
        sndState = &sndgs;
        while (iSNDpatchkey(chanIndex, &setChan) != 0) {
            i = setChan;
            channel = &sndState->chan[i];
            if (channel->progpitch == pitchMult) {
                return 0;
            }
            channel->progpitch = pitchMult;
            iSNDcalcpitch_2(i, i);
            SNDPLATFORM_setpitch(setChan);
        }
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDCTRL_timemult);
#ifdef SKIP_ASM
// Sets a sound's time multiplier.
int SNDCTRL_timemult(int soundHandle, int timeMult) {
    int setChan;
    int chanIndex;

    chanIndex = SNDVOICEI_get(soundHandle);
    if (chanIndex >= 0) {
        setChan = -1;
        while (iSNDpatchkey(chanIndex, &setChan) != 0) {
            int i = setChan;
            sndgs.chan[i].timemult = timeMult;
            SNDPLATFORM_timemult(i, timeMult);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SND_setFxLevel);
#ifdef SKIP_ASM
// Sets a sound's send level to one effect bus.
int SND_setFxLevel(int soundHandle, int busIndex, int fxLevel) {
    int setChan;
    int chanIndex;
    chanIndex = SNDVOICEI_get(soundHandle);
    if (chanIndex >= 0) {
        setChan = -1;
        while (iSNDpatchkey(chanIndex, &setChan) != 0) {
            sndgs.chan[setChan].fxsendlevel[busIndex] = fxLevel;
            SNDI_updateFxSend(busIndex, setChan);
            SNDPLATFORM_setfxlevel(setChan, busIndex);
        }
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SND_setLowPass);
#ifdef SKIP_ASM
// Sets a sound's low-pass cutoff on each of its voices (SNDPLATFORM_lowpass).
int SND_setLowPass(int soundHandle, int lowPassCutoff) {
    int setVoice;
    int voice;

    voice = SNDVOICEI_get(soundHandle);
    if (voice >= 0) {
        setVoice = -1;
        while (iSNDpatchkey(voice, &setVoice) != 0) {
            SNDPLATFORM_lowpass(setVoice, lowPassCutoff);
        }
    }
    return voice;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDstop);
#ifdef SKIP_ASM
// Stops a sound: every voice of its patch-key group.
int SNDstop(int soundHandle) {
    int setVoice;
    int temp_2;

    temp_2 = SNDVOICEI_get(soundHandle);
    if (temp_2 >= 0) {
        setVoice = -1;
        while (iSNDpatchkey(temp_2, &setVoice) != 0) {
            SNDPLATFORM_stop(setVoice);
        }
    }
    return temp_2;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SND_stopAll);
#ifdef SKIP_ASM
// Stops every sound (SNDstop on each channel's handle) inside the critical section.
void SND_stopAll(void) {
    int i = 0;
    SNDSYS_entercritical();
    for (; i < sndgs.voicestotal; i++) SNDstop(sndgs.chan[i].handle);
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDover);
#ifdef SKIP_ASM
// Tells whether a sound has ended (its handle no longer names a live channel, SNDVOICEI_get).
unsigned int SNDover(int soundHandle) {
    return (unsigned int)SNDVOICEI_get(soundHandle) >> 0x1F;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDtimeremaining);
#ifdef SKIP_ASM
// Returns how long a sound still plays, in 1/100 s.
int SNDtimeremaining(int soundHandle) {
    int best = -7;
    int chanIndex = SNDVOICEI_get(soundHandle);
    int setChan;
    if (chanIndex >= 0) {
        setChan = -1;
        while (iSNDpatchkey(chanIndex, &setChan) != 0) {
            struct CHANPUB *channel = &sndgs.chan[setChan];
            int curFrame;
            if (channel->sustainend > 0) {
                curFrame = -7;
            } else {
                curFrame = SNDPLATFORM_getcurframe(setChan);
            }
            if (curFrame >= 0) {
                int remaining = (((int)channel->frames) - curFrame) * 100 / channel->samplerate;
                if (channel->finalpitch > 0x10) {
                    remaining = ((remaining << 12) / channel->finalpitch << 12) / channel->timemult;
                } else {
                    remaining = 0x7FFFFFFF;
                }
                if (best < remaining) {
                    best = remaining;
                }
            }
        }
    }
    return best;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SND3dpos);
#ifdef SKIP_ASM
// Sets a sound's 3D position: azimuth relative to its built-in pan, and elevation.
int SND3dpos(int soundHandle, int azimuth, int elevation) {
    int chanIndex;
    int setChan;
    if (elevation >= 0x4000) {
        elevation = 0x3FFF;
    } else if (elevation < -0x4000) {
        elevation = -0x4000;
    }
    chanIndex = SNDVOICEI_get(soundHandle);
    if (chanIndex >= 0) {
        setChan = -1;
        while (iSNDpatchkey(chanIndex, &setChan)) {
            struct CHANPUB *channel = &sndgs.chan[setChan];
            channel->azimuth = channel->builtinazimuth + azimuth;
            channel->elevation = elevation;
            SNDPLATFORM_setpan(setChan);
        }
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDCTRL_filteradd);
#ifdef SKIP_ASM
// Applies a setting to each voice of a sound through SNDPLATFORM_filteradd.
int SNDCTRL_filteradd(int soundHandle, SNDFILTERDEF *filterDesc) {
    int setVoice;
    int voice;

    voice = SNDVOICEI_get(soundHandle);
    if (voice >= 0) {
        setVoice = -1;
        while (iSNDpatchkey(voice, &setVoice) != 0) {
            SNDPLATFORM_filteradd(setVoice, filterDesc);
        }
    }
    return voice;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDCTRL_filterremove);
#ifdef SKIP_ASM
// Applies a setting to each voice of a sound through SNDPLATFORM_filterremove.
int SNDCTRL_filterremove(int soundHandle, int priority) {
    int setVoice;
    int voice;

    voice = SNDVOICEI_get(soundHandle);
    if (voice >= 0) {
        setVoice = -1;
        while (iSNDpatchkey(voice, &setVoice) != 0) {
            SNDPLATFORM_filterremove(setVoice, priority);
        }
    }
    return voice;
}
#endif
