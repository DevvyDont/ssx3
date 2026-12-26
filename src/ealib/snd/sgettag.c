#include "common.h"
#include "ealib/snddrv.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"

// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/sgettag", SNDrelease);
#ifdef SKIP_ASM
// Releases a sound: moves each of its voices into the release part of its volume envelope.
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
// Fills sample attributes with their defaults. vol = 0x7F, pan = 0x40, rendermode = 8, the other bytes and detune
// zero; clears the four puserdata / userdatasize entries and the six azimuth / ptsdata entries.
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
// Returns a random value between -range and +range.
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
// Reads a big-endian integer of 1 to 4 bytes; 1-, 2- and 3-byte values are sign-extended.
int SNDI_getb(const void *data, int n) {
    const unsigned char *bytes = data;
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
// Reads the next tag of a patch's tag stream and advances past it.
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
        tagInfo->tagsize = SNDI_getb(tagStart + 2, 4);
        tagInfo->ptag = tagInfo->ptag + 4;
    }
    tagInfo->ptag = tagInfo->ptag + 1;
    (tagInfo->tagptr) = tagInfo->ptag;
    if (tagInfo->tagsize < 5) {
        tagInfo->tagval = SNDI_getb(tagInfo->ptag, tagInfo->tagsize);
    }
    tagInfo->ptag = tagInfo->ptag + tagInfo->tagsize;
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sgettag", SNDI_setDefaultSpeakerLayouts);
#ifdef SKIP_ASM
struct LAYOUT24 { int w[6]; };
struct LAYOUT16 { int w[4]; };
struct LAYOUTS { struct LAYOUT24 a, b, c, d, e; struct LAYOUT16 f; int unk_88[2]; struct LAYOUT16 g; };
extern struct LAYOUTS D_0050AB20;       // sndgs.unk_238
extern struct LAYOUT24 D_0044E1C8;
extern struct LAYOUT24 D_0044E1E0;
extern struct LAYOUT24 D_0044E1F8;
extern struct LAYOUT24 D_0044E210;
extern struct LAYOUT24 D_0044E228;
extern struct LAYOUT16 D_0044E240;
extern struct LAYOUT16 D_0044E250;

// Restores the default speaker layouts.
void SNDI_setDefaultSpeakerLayouts(void) {
    D_0050AB20.a = D_0044E1C8;
    D_0050AB20.b = D_0044E1E0;
    D_0050AB20.c = D_0044E1F8;
    D_0050AB20.d = D_0044E210;
    D_0050AB20.e = D_0044E228;
    D_0050AB20.f = D_0044E240;
    D_0050AB20.g = D_0044E250;
}
#endif
