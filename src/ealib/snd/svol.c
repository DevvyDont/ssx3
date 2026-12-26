#include "common.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

#ifdef SKIP_ASM
int SND3dpos(int, int, int);
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDautovol);
#ifdef SKIP_ASM
/**
 * Fades a sound's volume to a target over a number of 100 Hz ticks.
 *
 * Resolves the handle with SNDVOICEI_get and, for every channel of its patch-key group
 * (iSNDpatchkey), sets the fade target (+0x34) and the per-tick step (+0x30) from the current volume (+0x38); the 100
 * Hz server SNDSYSI_100hzserver then moves the volume. A time of 0 or less counts as 1.
 *
 * @param soundHandle  the sound handle
 * @param n  the fade time in 100 Hz ticks
 * @param targetVol  the target volume (0..127)
 * @return the channel index, or -8 for a dead handle
 */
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
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

int SNDvol_impl(int a, int v) __asm__("SNDvol");
/**
 * Sets a sound's volume immediately, cancelling any fade.
 *
 * For each channel of the handle's patch-key group: clears the fade step (fadePer100Hz), stores the volume as 16.16 in
 * programmedVol, recomputes the volume (iSNDcalcvol, SNDDRV_applyVolume) and refreshes the send through
 * SNDPLATFORM_setfxlevel when fxsend[0] is positive. Quirk: a channel already at that volume makes it return 0 at once,
 * skipping the rest of the group.
 *
 * @param soundHandle  the sound handle
 * @param volume  the volume (0..127)
 * @return the channel index, -8 for a dead handle, or 0 when unchanged
 */
int SNDvol_impl(int soundHandle, int volume) {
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
/**
 * Returns a sound's current volume.
 *
 * Finds the channel with SNDVOICEI_get; the result is the integer part of the channel's 16.16 volume (+0x3A). Used
 * by SNDSTRM_getVolume and the game's bank monitor.
 *
 * @param soundHandle  the sound handle
 * @return the volume, or -8 for a dead handle
 */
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
/**
 * Sets a sound's dry level.
 *
 * Stores it in each grouped channel's +0x5F and applies it with SNDDRV_applyDryLevel.
 *
 * @param soundHandle  the sound handle
 * @param dryLevel  the dry level (0..127)
 * @return the channel index, or -8 for a dead handle
 */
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
extern void iSNDcalcpitch_8790(int, int) __asm__("iSNDcalcpitch");

/**
 * Sets a sound's pitch multiplier and recomputes its pitch.
 *
 * Stores it in each grouped channel's progpitch and recomputes with iSNDcalcpitch and SNDPLATFORM_setpitch. Quirk: a
 * channel already at that value makes it return 0 at once, skipping the rest of the group.
 *
 * @param soundHandle  the sound handle
 * @param pitchMult  the pitch multiplier (0x1000 = 1.0)
 * @return the channel index, -8 for a dead handle, or 0 when unchanged
 */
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
            iSNDcalcpitch_8790(i, i);
            SNDPLATFORM_setpitch(setChan);
        }
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDCTRL_timemult);
#ifdef SKIP_ASM
/**
 * Sets a sound's time multiplier.
 *
 * Stores it in each grouped channel's +0x6A (SNDtimeremaining divides the remaining time by it) and applies it with
 * SNDPLATFORM_timemult. Always returns 0, even for a dead handle.
 *
 * @param soundHandle  the sound handle
 * @param timeMult  the time multiplier (0x1000 = 1.0)
 * @return 0
 */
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
/**
 * Sets a sound's send level to one effect bus.
 *
 * Stores the level in each grouped channel's per-bus byte (fxsendlevel[bus]), recomputes the send with SNDI_updateFxSend
 * and applies it with SNDPLATFORM_setfxlevel.
 *
 * @param soundHandle  the sound handle
 * @param busIndex  the effect bus
 * @param fxLevel  the send level (0..127)
 * @return the channel index, or -8 for a dead handle
 */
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
/**
 * Sets a sound's low-pass cutoff on each of its voices (SNDPLATFORM_lowpass).
 *
 * @param soundHandle  the sound handle
 * @param lowPassCutoff  the cutoff
 * @return the channel index, or -8 for a dead handle
 */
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
/**
 * Stops a sound: every voice of its patch-key group.
 *
 * Resolves the handle with SNDVOICEI_get; each grouped channel (iSNDpatchkey) is stopped with SNDPLATFORM_stop.
 * Used by the 100 Hz server when a fade drops below 0, by the bank remover, the voice allocator when stealing, and the
 * MIDI code.
 *
 * @param soundHandle  the sound handle
 * @return the channel index, or -8 for a dead handle
 */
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
extern void SNDSYS_entercritical_8A38(void) __asm__("SNDSYS_entercritical");
extern void SNDSYS_leavecritical_8A38(void) __asm__("SNDSYS_leavecritical");
/**
 * Stops every sound (SNDstop on each channel's handle) inside the critical section.
 */
void SND_stopAll(void) {
    int i = 0;
    SNDSYS_entercritical_8A38();
    for (; i < sndgs.voicestotal; i++) SNDstop(sndgs.chan[i].handle);
    SNDSYS_leavecritical_8A38();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDover);
#ifdef SKIP_ASM
/**
 * Tells whether a sound has ended (its handle no longer names a live channel, SNDVOICEI_get).
 *
 * @param soundHandle  the sound handle
 * @return 1 when ended, 0 while playing
 */
unsigned int SNDover(int soundHandle) {
    return (unsigned int)SNDVOICEI_get(soundHandle) >> 0x1F;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/svol", SNDtimeremaining);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndgs: the sound driver's state block (layout worked out from every use in this unit; field names are
   their offsets). Some fields are also reached through their own splat symbols (declared below), which the
   functions that address them directly must keep using. */
/**
 * Returns how long a sound still plays, in 1/100 s.
 *
 * For each grouped channel of the handle: a looping channel (sustain end +0x18 > 0) counts as
 * -7; otherwise (frames +0x14 - current frame from SNDPLATFORM_getcurframe) * 100 / sample rate (+0x20), scaled by 4096 / pitch
 * (+0x8A) and 4096 / time multiplier (+0x6A), or 0x7FFFFFFF when the pitch is 0x10 or less. The largest value wins.
 * Used by the game's bank monitor.
 *
 * @param soundHandle  the sound handle
 * @return the remaining time, -7 when looping or unknown, or -8 for a dead handle
 */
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
/**
 * Sets a sound's 3D position: azimuth relative to its built-in pan, and elevation.
 *
 * The elevation is clamped to -0x4000..0x3FFF. For each grouped channel the azimuth (+0x1C) becomes the built-in
 * azimuth (+0x4C) plus the argument, the elevation goes to +0x1E, and SNDPLATFORM_setpan applies them.
 *
 * @param soundHandle  the sound handle
 * @param azimuth  the azimuth (0x10000 = full circle)
 * @param elevation  the elevation
 * @return the channel index, or -8 for a dead handle
 */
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
/**
 * Applies a setting to each voice of a sound through SNDPLATFORM_filteradd.
 *
 * SNDPLATFORM_filteradd acts only on render kind 4 channels. SNDSTRMI_startstream passes the stream's first track record.
 *
 * @param soundHandle  the sound handle
 * @param filterDesc  the filter definition (On Tour: SNDFILTERDEF* psfd), passed to SNDPLATFORM_filteradd
 * @return the channel index, or -8 for a dead handle
 */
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
/**
 * Applies a setting to each voice of a sound through SNDPLATFORM_filterremove.
 *
 * @param soundHandle  the sound handle
 * @param priority  the filter's priority (On Tour: priority), passed to SNDPLATFORM_filterremove
 * @return the channel index, or -8 for a dead handle
 */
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
