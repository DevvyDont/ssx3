#include "common.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"

#ifdef SKIP_ASM
int SNDVOICEI_get(int soundHandle);
int iSNDpatchkey(int chanIndex, int *pos);
extern unsigned int SNDIrandseed_C5C8[6] __asm__("SNDIrandseed");
unsigned int iSNDrandom(void);
struct P_2440 { int v; int pad; };

struct Q_2440 { int v; int pad[3]; };

struct V_2440 { char pad[0x20]; struct P_2440 a[0x30]; };

struct V2_2440 { char pad[0x1A0]; struct Q_2440 a[0x30]; };

struct H_2440 { char pad[0xCB0]; struct V_2440 *m; };

extern struct H_2440 SNDDRV_state_2440 __asm__("SNDDRV_state");
extern void f_A550_2440(int) __asm__("SNDVOICEI_free");
int SNDPLATFORM_stop(int idx);
#endif

//100%
INCLUDE_ASM("ealib/snd/sgettag", SNDrelease);
#ifdef SKIP_ASM
/**
 * Releases a sound: moves each of its voices into the release part of its volume envelope.
 *
 * Looks the sound up (SNDVOICEI_get) and walks its voices with iSNDpatchkey. A voice whose release
 * segment (releaseenvelope) is negative is stopped (SNDPLATFORM_stop); otherwise, if it has not reached that segment
 * yet (curenvelope), it jumps there: the segment's duration goes to envduration and the slope from the current level
 * (envvol) to the segment's target to envpertick. Called by SNDI_midiparsenoteoff.
 *
 * @param soundHandle  the sound handle
 * @return the voice found, or a negative value when the sound is gone
 */
int SNDrelease(int soundHandle) {
    int setVoice;
    int voice = SNDVOICEI_get(soundHandle);
    if (voice >= 0) {
        SNDGLOBALSTATE *sndGlobals;
        setVoice = -1;
        sndGlobals = &sndgs;
        while (iSNDpatchkey(voice, &setVoice) != 0) {
            CHANPUB *channel = &sndGlobals->chan[setVoice];
            signed char nextSegment = channel->releaseenvelope;
            if (nextSegment < 0) {
                SNDPLATFORM_stop(setVoice);
            } else if (channel->curenvelope < nextSegment) {
                int duration;
                channel->curenvelope = (unsigned char)channel->releaseenvelope;
                duration = channel->paenvelope[nextSegment].duration;
                channel->envduration = duration;
                channel->envpertick = ((channel->paenvelope[nextSegment].targetvol << 16) - channel->envvol) / duration;
            }
        }
    }
    return voice;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sgettag", SND_attrsetdef);
#ifdef SKIP_ASM
/**
 * Fills sample attributes with their defaults.
 *
 * vol = 0x7F, pan = 0x40, rendermode = 8, the other bytes and detune zero; clears the four puserdata /
 * userdatasize entries and the six azimuth / ptsdata entries. Called by SNDI_patchtohdr and SNDI_patchtohdrgen.
 *
 * @param sampleAttr  the attributes
 * @return 0
 */
int SND_attrsetdef(struct SNDSAMPLEATTR *sampleAttr) {
    int i;
    sampleAttr->vol = 0x7F;
    sampleAttr->pan = 0x40;
    sampleAttr->rendermode = 8;
    sampleAttr->priority = 0;
    sampleAttr->detune = 0;
    sampleAttr->fxlevel0 = 0;
    sampleAttr->bendrange = 0;
    sampleAttr->platformver = 0;
    for (i = 0; i < 4; i++) {
        sampleAttr->puserdata[i] = 0;
        sampleAttr->userdatasize[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        sampleAttr->azimuth[i] = 0;
        sampleAttr->ptsdata[i] = 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sgettag", randrange);
#ifdef SKIP_ASM
/**
 * Returns a random value between -range and +range.
 *
 * The range is clamped to 0..0x10000; the result is ((iSNDrandom() & 0x7FFF) - 0x4000) * range >> 14. Called by
 * SNDBANKI_playtimbre and SNDBANKI_playpatch.
 *
 * @param range  the largest magnitude
 * @return the random offset
 */
int randrange(int range) {
    if (range > 0x10000) {
        range = 0x10000;
    } else {
        range = (range <= -1) ? 0 : range;
    }
    return (int)(((iSNDrandom() & 0x7FFF) - 0x4000) * range) >> 0xE;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sgettag", SNDI_getb);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Reads an n-byte big-endian value from p and sign-extends it for 1, 2 or 3 bytes.
int SNDI_getb_impl(unsigned char *p, int n) __asm__("SNDI_getb");
/**
 * Reads a big-endian integer of 1 to 4 bytes; 1-, 2- and 3-byte values are sign-extended.
 *
 * Used by the tag parser SNDI_gettag and the effect and decoder set-up code (SNDDRV_setupIopEffect, SNDMIXI_runFx,
 * SNDMIXI_buildFxGraph, MIX_startSoftwareFx).
 *
 * @param bytes  the first byte
 * @param n  the number of bytes
 * @return the value
 */
int SNDI_getb_impl(unsigned char *bytes, int n) {
    int value = 0;
    int i = n;
    while (i--)
        value = (value << 8) + *bytes++;
    if (n == 1 && value >= 0x80)
        value -= 0x100;
    else if (n == 2 && value > 0x7FFF)
        value -= 0x10000;
    else if (n == 3 && value > 0x7FFFFF)
        value -= 0x1000000;
    return value;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sgettag", SNDI_gettag);
#ifdef SKIP_ASM
extern unsigned SNDI_getb_7388(unsigned char *, unsigned) __asm__("SNDI_getb");

/**
 * Reads the next tag of a patch's tag stream and advances past it.
 *
 * Skips 0xFC padding bytes and stores the tag byte (+0x04). 0xFF ends the stream; 0xFD and 0xFE are tags without data.
 * Other tags have a length byte (0xFF: a 4-byte length follows), then the data: +0x0C points to it, +0x10 holds the
 * length and, for data under 5 bytes, +0x08 its value (SNDI_getb). Called by SNDI_parsetimbre, SNDI_patchtohdr and
 * SNDI_patchtohdrgen.
 *
 * @param tagInfo  the tag reader: +0x00 the stream position, then the fields above
 * @return 1 when a tag was read, 0 at the end of the stream
 */
int SNDI_gettag(struct SNDTAGINFO *tagInfo) {
    unsigned char *cursor = tagInfo->ptag;
    unsigned char *prevByte, *tagStart;
    unsigned cur, len;
    if (*cursor == 0xFC) {
        do {
            prevByte = cursor;
            tagInfo->ptag = prevByte + 1;
            cursor = prevByte + 1;
        } while (prevByte[1] == 0xFC);
    }
    tagStart = tagInfo->ptag;
    cur = *tagStart;
    tagInfo->tagtype = cur;
    if (cur == 0xFF) {
        return 0;
    }
    tagInfo->ptag = tagStart + 1;
    if (cur == 253) {
        return 1;
    }
    if (cur == 0xFE) {
        return 1;
    }
    len = tagStart[1];
    tagInfo->tagsize = len;
    if (len == 0xFF) {
        tagInfo->tagsize = SNDI_getb_7388(tagStart + 2, 4);
        tagInfo->ptag = tagInfo->ptag + 4;
    }
    tagInfo->ptag = tagInfo->ptag + 1;
    (tagInfo->tagptr) = tagInfo->ptag;
    if (tagInfo->tagsize < 5) {
        tagInfo->tagval = SNDI_getb_7388(tagInfo->ptag, tagInfo->tagsize);
    }
    tagInfo->ptag = tagInfo->ptag + tagInfo->tagsize;
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sgettag", SNDI_setDefaultSpeakerLayouts);
#ifdef SKIP_ASM
struct S24_7480 { int w[6]; };
struct S16_7480 { int w[4]; };
struct T_7480 { struct S24_7480 a, b, c, d, e; struct S16_7480 f; int pad[2]; struct S16_7480 g; };
extern struct T_7480 D_0050AB20_7480 __asm__("D_0050AB20");
extern struct S24_7480 D_0044E1C8_7480 __asm__("D_0044E1C8");
extern struct S24_7480 D_0044E1E0_7480 __asm__("D_0044E1E0");
extern struct S24_7480 D_0044E1F8_7480 __asm__("D_0044E1F8");
extern struct S24_7480 D_0044E210_7480 __asm__("D_0044E210");
extern struct S24_7480 D_0044E228_7480 __asm__("D_0044E228");
extern struct S16_7480 D_0044E240_7480 __asm__("D_0044E240");
extern struct S16_7480 D_0044E250_7480 __asm__("D_0044E250");

/**
 * Restores the default speaker layouts.
 *
 * Copies the seven tables D_0044E1C8 .. D_0044E250 (five of six speakers, two of four; each word a 16-bit angle and a
 * 16-bit gain of 0x7FFF) into D_0050AB20 (+0x238 of sndgs), the layouts SNDPLATFORM_setpan pans with. Called by
 * SNDPLATFORM_init at start-up.
 */
void SNDI_setDefaultSpeakerLayouts(void) {
    D_0050AB20_7480.a = D_0044E1C8_7480;
    D_0050AB20_7480.b = D_0044E1E0_7480;
    D_0050AB20_7480.c = D_0044E1F8_7480;
    D_0050AB20_7480.d = D_0044E210_7480;
    D_0050AB20_7480.e = D_0044E228_7480;
    D_0050AB20_7480.f = D_0044E240_7480;
    D_0050AB20_7480.g = D_0044E250_7480;
}
#endif
