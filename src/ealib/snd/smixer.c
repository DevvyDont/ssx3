#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"
#include "ealib/pathlib.h"
#include "ealib/threads.h"
#include "libc.h"
#include "sce/eekernel.h"

#ifdef SKIP_ASM
#include "ealib/sndftoi.h"
#endif



//100%
INCLUDE_ASM("ealib/snd/smixer", MIXI_interpolateto0);
#ifdef SKIP_ASM
/**
 * Fades a leftover level out over the first 16 samples of a buffer, then clears it.
 *
 * Adds level * (16 - i) / 17 to sample i. The level is what voices stopped since the last slice left on that output
 * (MIX_stop), so they end without a click. Called by MIX_audioslice for each output and the effect bus.
 *
 * @param amount  in/out: the level, cleared afterwards
 * @param buckets  the 16 float samples
 */
void MIXI_interpolateto0(float *amount, float *buckets) {
    buckets[0] = (float) (buckets[0] + (*amount * 0.9411765f));
    buckets[1] = (float) (buckets[1] + (*amount * 0.88235295f));
    buckets[2] = (float) (buckets[2] + (*amount * 0.8235294f));
    buckets[3] = (float) (buckets[3] + (*amount * 0.7647059f));
    buckets[4] = (float) (buckets[4] + (*amount * 0.7058824f));
    buckets[5] = (float) (buckets[5] + (*amount * 0.64705884f));
    buckets[6] = (float) (buckets[6] + (*amount * 0.5882353f));
    buckets[7] = (float) (buckets[7] + (*amount * 0.5294118f));
    buckets[8] = (float) (buckets[8] + (*amount * 0.47058824f));
    buckets[9] = (float) (buckets[9] + (*amount * 0.4117647f));
    buckets[10] = (float) (buckets[10] + (*amount * 0.3529412f));
    buckets[11] = (float) (buckets[11] + (*amount * 0.29411766f));
    buckets[12] = (float) (buckets[12] + (*amount * 0.23529412f));
    buckets[13] = (float) (buckets[13] + (*amount * 0.1764706f));
    buckets[14] = (float) (buckets[14] + (*amount * 0.11764706f));
    buckets[15] = (float) (buckets[15] + (*amount * 0.05882353f));
    *amount = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIXI_interpolatemix);
#ifdef SKIP_ASM
/**
 * Mixes 16 samples into a buffer while ramping the gain from one value to another.
 *
 * Sample i is added with the gain fparg0 + (fparg1 - fparg0) * (i + 1) / 17. Called by SNDMIXI_volramp when a voice's
 * gain changes.
 *
 * @param input  the 16 source samples
 * @param accum  the 16 destination samples
 * @param fparg0  the gain to start from
 * @param fparg1  the gain to ramp to
 */
void MIXI_interpolatemix(float *input, float *accum, float fparg0, float fparg1) {
    float temp_f13;

    temp_f13 = (fparg1 - fparg0) * 0.05882353f;
    accum[0] = (float) (accum[0] + (input[0] * (fparg0 + temp_f13)));
    accum[1] = (float) (accum[1] + (input[1] * (fparg0 + (2.0f * temp_f13))));
    accum[2] = (float) (accum[2] + (input[2] * (fparg0 + (temp_f13 * 3.0f))));
    accum[3] = (float) (accum[3] + (input[3] * (fparg0 + (temp_f13 * 4.0f))));
    accum[4] = (float) (accum[4] + (input[4] * (fparg0 + (temp_f13 * 5.0f))));
    accum[5] = (float) (accum[5] + (input[5] * (fparg0 + (temp_f13 * 6.0f))));
    accum[6] = (float) (accum[6] + (input[6] * (fparg0 + (temp_f13 * 7.0f))));
    accum[7] = (float) (accum[7] + (input[7] * (fparg0 + (temp_f13 * 8.0f))));
    accum[8] = (float) (accum[8] + (input[8] * (fparg0 + (temp_f13 * 9.0f))));
    accum[9] = (float) (accum[9] + (input[9] * (fparg0 + (temp_f13 * 10.0f))));
    accum[10] = (float) (accum[10] + (input[10] * (fparg0 + (temp_f13 * 11.0f))));
    accum[11] = (float) (accum[11] + (input[11] * (fparg0 + (temp_f13 * 12.0f))));
    accum[12] = (float) (accum[12] + (input[12] * (fparg0 + (temp_f13 * 13.0f))));
    accum[13] = (float) (accum[13] + (input[13] * (fparg0 + (temp_f13 * 14.0f))));
    accum[14] = (float) (accum[14] + (input[14] * (fparg0 + (temp_f13 * 15.0f))));
    accum[15] = (float) (accum[15] + (input[15] * (fparg0 + (temp_f13 * 16.0f))));
}
#endif

/**
 * Does nothing: an empty stub. MIX_destroy calls it with 2.0f at mixer shutdown.
 */
void SNDMIX_setmasterlowpass(void) {
}

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDMIXI_volramp);
#ifdef SKIP_ASM
struct Obj_7AB0 {
    int (*fn)(struct Obj_7AB0 *self, int a, float *b, void *c, int d);
};
struct Snd_7AB0 {
    char pad00[0x3C];
    float f3C;
};
struct S_7AB0 {
    char pad00[0x4];
    float cur[6];
    float want[6];
    float a[1];
    float b[1];
    float f3C;
    struct Obj_7AB0 *obj;
};
extern char MIX_fxSendBuffer_7AB0[] __asm__("MIX_fxSendBuffer");

/**
 * Plays the first 16 frames of a mixer voice while ramping its gains to their new values.
 *
 * Pulls 16 frames through the voice's filter chain (+0x40) into the mix buffer. If none come, the gains just snap to
 * their targets and 0 is returned. Otherwise it keeps the last sample (+0x3C) and, for the effect send and each output,
 * ramps from the current gain to the wanted one (MIXI_interpolatemix) or, when unchanged and non-zero, mixes at that gain
 * (the hook at +0x1E0 of sndmix). Called by MIX_audioslice.
 *
 * @param mixVoice  the voice's mixer state (current gains +0x04, wanted +0x1C, effect send +0x34 / +0x38)
 * @return the frames mixed: 16, or 0
 */
int SNDMIXI_volramp(struct S_7AB0 *mixVoice) {
    int i;

    if (mixVoice->obj->fn(mixVoice->obj, 0x10, sndmix.ptempbuf[0], ((struct Snd_7AB0*)sndmix.ptempbuf[1]), 0) <= 0) {
        for (i = 0; i < 1; i++) {
            mixVoice->a[i] = mixVoice->b[i];
        }
        for (i = 0; i < sndmix.mc.outputchannels; i++) {
            mixVoice->cur[i] = mixVoice->want[i];
        }
        return 0;
    }
    mixVoice->f3C = ((struct Snd_7AB0*)sndmix.ptempbuf[1])->f3C;
    // PC: an online catch-up out of sight leaves the effects' voices out of the gain ramp too (host/plat/audio.c)
    if (PC_HOOK_HANDLED(mix_voice_ramp, (struct SNDMIXVOICE*)mixVoice)) {
        return 0x10;
    }
    for (i = 0; i < 1; i++) {
        if (sndmix.unk_0F[i] != 0) {
            if (mixVoice->a[i] != mixVoice->b[i]) {
                MIXI_interpolatemix(
                        ((struct Snd_7AB0*)sndmix.ptempbuf[1]), MIX_fxSendBuffer_7AB0, mixVoice->a[i], mixVoice->b[i]);
                mixVoice->a[i] = mixVoice->b[i];
            } else if (mixVoice->b[i] != 0.0f) {
                ((void (*)(int, struct Snd_7AB0*, void*, float))sndmix.mix)(0x10, ((struct Snd_7AB0*)sndmix.ptempbuf[1]), MIX_fxSendBuffer_7AB0, mixVoice->b[i]);
            }
        }
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        if (mixVoice->cur[i] != mixVoice->want[i]) {
            MIXI_interpolatemix(
                    ((struct Snd_7AB0*)sndmix.ptempbuf[1]), sndmix.pmixbuf[i], mixVoice->cur[i], mixVoice->want[i]);
            mixVoice->cur[i] = mixVoice->want[i];
        } else if (mixVoice->want[i] != 0.0f) {
            ((void (*)(int, struct Snd_7AB0*, void*, float))sndmix.mix)(0x10, ((struct Snd_7AB0*)sndmix.ptempbuf[1]), sndmix.pmixbuf[i], mixVoice->want[i]);
        }
    }
    return 0x10;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDI_New);
#ifdef SKIP_ASM
extern void *SNDMEMI_alloc(int size);

/**
 * Allocates memory for the decoder library from the sound heap (SNDMEMI_alloc).
 *
 * MIX_create installs it as the allocator through CODASetNew.
 *
 * @param size  the size in bytes
 * @return the block
 */
void *SNDI_New(int size) {
    return SNDMEMI_alloc(size);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDI_Delete);
#ifdef SKIP_ASM
extern void SNDMEMI_free(void *address);

/**
 * Frees decoder library memory (SNDMEMI_free).
 *
 * MIX_create installs it as the deallocator through CODASetDelete.
 *
 * @param address  the block
 */
void SNDI_Delete(void *address) {
    SNDMEMI_free(address);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_create);
#ifdef SKIP_ASM
/* 28-byte mixer record handed to SFILTER_ft16init: word-aligned (int members), which keeps d[i].h at base+28*i+0x14C */
struct D_7D00 { int w[6]; short h; char b; char pad1B; };
struct S_7D00 {
    struct MIXCONFIG cfg;
    char padC[3];
    char clr[1];
    char pad10[0xA8 - 0x10];
    char *a1[2];
    char *a2[2];
    char *b1[6];
    char *b2[13];
    int c[12];
    struct D_7D00 d[4];
    char pad1A4[0x1DC - 0x1A4];
    char *p1DC;
    int pad1E0;
    unsigned int remain;
};
/* sndmix's free-pool counter: addressed as its own symbol, as in landed SNDPLATFORM_init */
extern unsigned int sndmixfastramleft_7D00 __asm__("sndmixfastramleft");
extern void SNDI_New_7D00() __asm__("SNDI_New");
extern void f_C918_7D00(void (*)()) __asm__("CODASetNew");
extern void f_C928_7D00(void (*)()) __asm__("CODASetDelete");
extern void f_58A0_7D00(void) __asm__("SNDSYS_entercritical");
extern void f_58D8_7D00(void) __asm__("SNDSYS_leavecritical");
extern char *f_5C60_7D00(int) __asm__("SNDMEMI_alloc");
extern void *memset_7D00(void *, int, int) __asm__("memset");

/* MIX_create (On Tour smixer.c, PSP debug 0x00354D18): allocation statements in On Tour's `a[i] = alloc(); b[i] = a[i];` form. */
extern struct S_7D00 sndmix_7D00 __asm__("sndmix");
/**
 * Creates the software mixer (sndmix) from a mixer configuration.
 *
 * Installs SNDI_New / SNDI_Delete as the decoder library's allocator (CODASetNew, CODASetDelete) and copies @p cfg
 * into sndmix. In a critical section it takes two 0x2058-byte mix buffers and one 0x840-byte buffer per output
 * channel from the fast-RAM pool (the sndgs options' fastramaddr / fastramsize; the bytes left are kept in
 * sndmixfastramleft), falling back to SNDMEMI_alloc once the pool is too small, and steps each buffer's working pointer up to
 * a 64-byte boundary; with input channels it also allocates and clears 0x60 bytes of voice state per input (+0x1DC).
 * Then it initialises the unpackers (MIXI_initunpack16, MIXI_initunpackxa, MIXI_initunpackmt), resets the mixer
 * (MIX_reset) and gives each output channel a fresh filter (SFILTER_ft16init, registered with SFILTER_add) and a
 * zeroed 0x800-byte output buffer. Called by SNDPLATFORM_init.
 *
 * @param cfg  the mixer configuration (input and output channel counts), copied into sndmix
 */
void MIX_create(struct MIXCONFIG *cfg) {
    int i;
    char *pool;

    f_C918_7D00(SNDI_New_7D00);
    f_C928_7D00(SNDI_Delete);
    for (i = 0; i < 1; i++) {
        sndmix_7D00.clr[i] = 0;
    }
    sndmix_7D00.cfg = *cfg;
    f_58A0_7D00();
    sndmixfastramleft_7D00 = (unsigned int)sndgs.sso.set.fastramsize;
    pool = (char*)sndgs.sso.set.fastramaddr;
    for (i = 0; i < 2; i++) {
        if (sndmixfastramleft_7D00 >= 8280) {
            sndmixfastramleft_7D00 -= 8280;
            sndmix_7D00.a1[i] = pool;
            sndmix_7D00.a2[i] = pool;
            pool += 0x2058;
        } else {
            sndmix_7D00.a1[i] = f_5C60_7D00(8280);
            sndmix_7D00.a2[i] = sndmix_7D00.a1[i];
        }
        while ((int)sndmix_7D00.a2[i] & 0x3F) {
            sndmix_7D00.a2[i] += 4;
        }
    }
    for (i = 0; i < sndmix_7D00.cfg.outputchannels; i++) {
        if (sndmixfastramleft_7D00 >= 2112) {
            sndmixfastramleft_7D00 -= 2112;
            sndmix_7D00.b1[i] = pool;
            sndmix_7D00.b2[i] = pool;
            pool += 0x840;
        } else {
            sndmix_7D00.b1[i] = f_5C60_7D00(2112);
            sndmix_7D00.b2[i] = sndmix_7D00.b1[i];
        }
        while ((int)sndmix_7D00.b2[i] & 0x3F) {
            sndmix_7D00.b2[i] += 4;
        }
    }
    if (sndmix_7D00.cfg.inputchannels != 0) {
        sndmix_7D00.p1DC = f_5C60_7D00(sndmix_7D00.cfg.inputchannels * 0x60);
        memset_7D00(sndmix_7D00.p1DC, 0, sndmix_7D00.cfg.inputchannels * 0x60);
    }
    f_58D8_7D00();
    MIXI_initunpack16();
    MIXI_initunpackxa();
    MIXI_initunpackmt();
    MIX_reset();
    for (i = 0; i < sndmix_7D00.cfg.outputchannels; i++) {
        sndmix_7D00.c[i] = 0;
        SFILTER_ft16init(&sndmix_7D00.d[i]);
        sndmix_7D00.d[i].h = 0;
        sndmix_7D00.d[i].b = 0;
        SFILTER_add(&sndmix_7D00.c[i], &sndmix_7D00.d[i]);
        memset_7D00(sndmix_7D00.b2[i], 0, 0x800);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_destroy);
#ifdef SKIP_ASM
extern void f_58A0_8018(void) __asm__("SNDSYS_entercritical");
extern void f_58D8_8018(void) __asm__("SNDSYS_leavecritical");
extern void f_5E98_8018(void *) __asm__("SNDMEMI_free");
extern void f_7AA8_8018(float) __asm__("SNDMIX_setmasterlowpass");
/**
 * Destroys the software mixer: frees its buffers.
 *
 * In a critical section, frees the voice states (+0x1DC), the two mix buffers and each output buffer of sndmix;
 * buffers in the scratchpad (0x70000000) are only forgotten. Then calls SNDMIX_setmasterlowpass with 2.0f. Called by
 * SNDPLATFORM_restore at shutdown.
 */
void MIX_destroy(void) {
    int i;
    float *buffer;
    f_58A0_8018();
    if (sndmix.smv != 0) {
        f_5E98_8018(sndmix.smv);
        sndmix.smv = 0;
    }
    for (i = 0; i < 2; i++) {
        buffer = sndmix.punalignedtempbuf[i];
        if (((unsigned int)buffer & 0x70000000) == 0x70000000) {
            sndmix.punalignedtempbuf[i] = 0;
        } else if (buffer != 0) {
            f_5E98_8018(buffer);
            sndmix.punalignedtempbuf[i] = 0;
        }
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        buffer = sndmix.punalignedmixbuf[i];
        if (((unsigned int)buffer & 0x70000000) == 0x70000000) {
            sndmix.punalignedmixbuf[i] = 0;
        } else if (buffer != 0) {
            f_5E98_8018(buffer);
            sndmix.punalignedmixbuf[i] = 0;
        }
    }
    f_7AA8_8018(2.0f);
    f_58D8_8018();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_reset);
#ifdef SKIP_ASM
typedef struct { char pad0[0xC]; short s; char pad1[0x1E0 - 0xE]; void (*f)(void); } C8128_S;
extern void MIXI_mixScaled_8128(void) __asm__("MIXI_mixScaled");

extern C8128_S sndmix_8128 __asm__("sndmix");
/**
 * Resets the mixer's output settings: the mix function (+0x1E0 of sndmix) to MIXI_mixScaled and the per-slice output
 * step (+0x0C) to 0x400 bytes.
 *
 * Called by MIX_create.
 */
void MIX_reset(void) {
    sndmix_8128.f = MIXI_mixScaled_8128;
    sndmix_8128.s = 0x400;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_setresamplequality);
#ifdef SKIP_ASM
/**
 * Sets the mixer's resampling quality (byte +0x0E of sndmix). Called by SNDPLATFORM_outputset.
 *
 * @param quality  the quality
 */
void MIX_setresamplequality(signed char quality) {
    sndmix.resamplequality = quality;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_playinit);
#ifdef SKIP_ASM
struct Obj_8158 { int pad0; int x4; char pad8[0x10]; short x18; signed char x1A; };
struct G_8158 {
    char pad[0x18];
    void (*fn[6][3])(struct Obj_8158 *, struct UNPACKINITPARAMS *);
    int size[6][3];
    char pad2[0x1DC - 0xA8];
    struct SNDMIXVOICE *ents;
};
extern unsigned char D_0050AA62_8158 __asm__("D_0050AA62");
extern struct Obj_8158 *f_5C60_8158(int) __asm__("SNDMEMI_alloc");
extern void f_B280_8158(struct Obj_8158 *, int, int) __asm__("SFILTER_timestretchinit");

extern struct G_8158 sndmix_8158 __asm__("sndmix");
/**
 * Sets up a mixer voice for playback: builds its decoder and, for time-stretched sounds, a stretch filter.
 *
 * Clears the voice's state (0x60-byte entry in the +0x1DC table of sndmix). The sample format picks the decoder
 * kind (8, 10, 4, 22, 16, 23 -> 0..5) and the play type a variant (0 -> 2; 1 -> 1 when f >= 1, else 0; others 0). When
 * that factory exists, its state is allocated (size table), given the init block (a, b, c, d, e, f, g, the voice and
 * byte D_0050AA62) with order 0xF0, and linked into the voice's filter chain (SFILTER_add). Stretch data adds a
 * 6184-byte node (order 200) set up by SFILTER_timestretchinit. Marks the voice set up (state 1). Called by SNDPLATFORM_playtimbre and
 * SNDPLATFORM_packetplay.
 *
 * @param id  the mixer voice
 * @param fmt  the sample format code
 * @param ch  the play type
 * @param sampleData  passed to the decoder
 * @param loopStart  passed to the decoder
 * @param strm  the time-stretch data, or 0
 * @param channelCount  passed to the decoder
 * @param totalFrames  passed to the decoder
 * @param sustainStart  passed to the decoder
 * @param sustainEnd  passed to the decoder; also picks the variant of play type 1
 * @param u10  unused
 * @param u11  unused
 * @param platformVersion  passed to the decoder
 * @param prio  stored in each node (+0x1A)
 */
void MIX_playinit(int id, int fmt, int ch, int sampleData, int loopStart, int strm, int channelCount, int totalFrames,
                   int sustainStart, int sustainEnd, int u10, int u11, int platformVersion, int prio) {
    struct UNPACKINITPARAMS initParams;
    struct SNDMIXVOICE *ent;
    int n, k;

    ent = &sndmix_8158.ents[id];
    ent->filterhead = 0;
    ent->pups = 0;
    ent->unk_50 = 0;
    ent->plps = 0;
    ent->phps = 0;
    ent->ptss = 0;
    initParams.bits16 = 1;
    initParams.unpackgetframe = 0;
    n = -1;
    if (fmt == 8) {
        n = 0;
    } else if (fmt == 10) {
        n = 1;
    } else if (fmt == 4) {
        n = 2;
    } else if (fmt == 22) {
        n = 3;
    } else if (fmt == 16) {
        n = 4;
    } else if (fmt == 23) {
        n = 5;
    }
    if (ch == 1) {
        k = 0;
        if (sustainEnd >= 1) {
            k = 1;
        }
    } else {
        k = 2;
        if (ch != 0) {
            k = 0;
        }
    }
    if (sndmix_8158.fn[n][k] != 0) {
        (ent->pups) = f_5C60_8158(sndmix_8158.size[n][k]);
        (*(int*)&initParams.psample) = sampleData;
        (*(int*)&initParams.ploopstart) = loopStart;
        initParams.numchan = channelCount;
        initParams.platformver = platformVersion;
        initParams.totalframes = totalFrames;
        initParams.sustainstart = sustainStart;
        initParams.sustainend = sustainEnd;
        initParams.cpu = D_0050AA62_8158;
        initParams.voice = id;
        ((struct Obj_8158*)ent->pups)->x4 = 0;
        ((struct Obj_8158*)ent->pups)->x18 = 0xF0;
        ((struct Obj_8158*)ent->pups)->x1A = prio;
        sndmix_8158.fn[n][k](((struct Obj_8158*)ent->pups), &initParams);
        (*(int*)&ent->unpackgetframe) = ((int)initParams.unpackgetframe);
        SFILTER_add(&(*(int*)&ent->filterhead), ((struct Obj_8158*)ent->pups));
    }
    if (strm != 0) {
        if (ch != 0) {
            id = -1;
        }
        (*(struct Obj_8158**)&ent->ptss) = f_5C60_8158(6184);
        ((struct Obj_8158*)ent->ptss)->x4 = 0;
        ((struct Obj_8158*)ent->ptss)->x18 = 200;
        ((struct Obj_8158*)ent->ptss)->x1A = prio;
        f_B280_8158(((struct Obj_8158*)ent->ptss), strm, id);
        SFILTER_add(&(*(int*)&ent->filterhead), ((struct Obj_8158*)ent->ptss));
    }
    ent->status = 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_play);
#ifdef SKIP_ASM
/**
 * Starts a mixer voice set up by MIX_playinit.
 *
 * Clears the last sample (+0x3C) and the changed flag (+0x01), makes the wanted effect send and channel gains current
 * and sets the state to 2 (playing). Called by SNDPLATFORM_playtimbre and SNDPLATFORM_packetplay.
 *
 * @param voice  the mixer voice
 */
void MIX_play(int voice) {
    int i;
    int j;
    SNDMIXVOICE* voiceState;
    float *sendGain;
    float *channelGain;
    i = 0;
    voiceState = &sndmix.smv[voice];
    voiceState->lastmixed = 0.0f;
    sendGain = (float *)(&voiceState->wetbusgainprev[0]);
    voiceState->gainchanged = 0;
    do {
        i -= 1;
        sendGain[0] = sendGain[1];
        sendGain++;
    } while (i >= 0);
    j = 0;
    if (sndmix.mc.outputchannels != 0) {
        channelGain = (float *)(&voiceState->drybusgainprev[0]);
        do {
            j += 1;
            channelGain[0] = channelGain[6];
            channelGain++;
        } while (j < sndmix.mc.outputchannels);
    }
    voiceState->status = 2;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIXI_stop);
#ifdef SKIP_ASM
/**
 * Stops a mixer voice whose decoder ran out (MIX_stop), then reports it through the hook at +0x08 of sndmix.
 *
 * Called by MIX_audioslice.
 *
 * @param voice  the mixer voice
 */
void MIXI_stop(int voice) {
    MIX_stop(voice);
    ((int (*)(int))sndmix.mc.chanovercallback)(voice);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_stop);
#ifdef SKIP_ASM
extern void SNDMEMI_free_8468(struct SFILTERNODE *) __asm__("SNDMEMI_free");

/**
 * Stops a mixer voice.
 *
 * Adds the voice's last sample (lastmixed) times its effect send and channel gains to the leftover levels of the mixer,
 * so MIXI_interpolateto0 fades them out; then runs each filter node's clean-up (restorefn), frees the node and sets the
 * state to 0.
 * Called by MIXI_stop and SNDPLATFORM_stop.
 *
 * @param idx  the mixer voice
 */
void MIX_stop(int idx) {
    struct SNDMIXVOICE *voiceState = &sndmix.smv[idx];
    int i;
    struct SFILTERNODE *nd;
    struct SFILTERNODE *next;
    for (i = 0; i < 1; i++) {
        sndmix.stoppedvoiceaccwet[i] += voiceState->wetbusgainprev[i] * voiceState->lastmixed;
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        sndmix.stoppedvoiceaccdry[i] += voiceState->drybusgainprev[i] * voiceState->lastmixed;
    }
    do {
        if (voiceState->filterhead->restorefn != 0) {
            voiceState->filterhead->restorefn(voiceState->filterhead);
        }
        nd = voiceState->filterhead;
        next = nd->pfnnext;
        SNDMEMI_free_8468(nd);
        voiceState->filterhead = next;
    } while (next != 0);
    voiceState->status = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDMIX_setdrygain);
#ifdef SKIP_ASM
/**
 * Sets a mixer voice's gain for one output channel (wanted gain +0x1C of its state) and flags the change (+0x01).
 *
 * MIX_audioslice ramps to it. Called by SNDDRV_applyVolume.
 *
 * @param idx  the mixer voice
 * @param k  the output channel
 * @param gain  the gain
 */
void SNDMIX_setdrygain(int idx, int k, float gain) {
    sndmix.smv[idx].drybusgain[k] = gain;
    sndmix.smv[idx].gainchanged = 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDMIX_setwetgain);
#ifdef SKIP_ASM
/**
 * Sets a mixer voice's effect-send gain (wanted gain +0x38 of its state) and flags the change (+0x01).
 *
 * Called by SNDPLATFORM_setfxlevel.
 *
 * @param idx  the mixer voice
 * @param k  the effect bus (only 0)
 * @param gain  the gain
 */
void SNDMIX_setwetgain(int idx, int k, float gain) {
    sndmix.smv[idx].wetbusgain[k] = gain;
    sndmix.smv[idx].gainchanged = 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_audioslice);
#ifdef SKIP_ASM
struct G_85D0 {
    char pad000[0x4];
    unsigned char cnt;
    unsigned char n;
    char pad006[0xF - 0x6];
    signed char on[1];
    void (*fn10)(int);
    char pad014[0xB0 - 0x14];
    int fB0;
    float *snd;
    char pad0B8[0xD0 - 0xB8];
    float *names[6];
    float f[6];
    float g[1];
    struct SFILTERNODE *objB[6];
    struct SFILTERNODE *objA[6];
    char pad134[0x1DC - 0x134];
    struct SNDMIXVOICE *tab;
    void (*set)(int a, float *snd, float *name, float v);
};
extern float MIX_fxSendBuffer_85D0[] __asm__("MIX_fxSendBuffer");
extern void f6210_85D0(void *, int, int) __asm__("memset");
extern int f7AB0_85D0(struct SNDMIXVOICE *) __asm__("SNDMIXI_volramp");

extern struct G_85D0 sndmix_85D0 __asm__("sndmix");
/**
 * Mixes one slice of the software mixer into the output buffers.
 *
 * Clears each output's mix buffer and fades out leftover levels (MIXI_interpolateto0). For each playing voice (state 2) it
 * first ramps changed gains over 16 frames (SNDMIXI_volramp), then pulls the rest of the frames through its filter chain;
 * a negative result stops the voice (MIXI_stop), otherwise the frames are mixed at the wanted gains into each
 * output and the effect bus (hook +0x1E0). Then the hook at +0x10 runs, and each output's filters (+0x11C / +0x104
 * tables) write the result into the caller's buffer. Called by MIX_audio.
 *
 * @param outs  one destination pointer per output
 * @param n  the number of frames (up to 512)
 */
void MIX_audioslice(int *outs, int n) {
    struct SNDMIXVOICE *voiceState;
    int i;
    int j;
    int k;
    int framesLeft;
    int framesMixed;

    for (i = 0; i < 1; i++) {
        if (sndmix_85D0.on[i] != 0 && sndmix_85D0.g[i] != 0.0f) {
            MIXI_interpolateto0(&sndmix_85D0.g[i], MIX_fxSendBuffer_85D0);
        }
    }
    for (i = 0; i < sndmix_85D0.n; i++) {
        f6210_85D0(sndmix_85D0.names[i], 0, n * 4);
        if (sndmix_85D0.f[i] != 0.0f) {
            MIXI_interpolateto0(&sndmix_85D0.f[i], sndmix_85D0.names[i]);
        }
    }
    for (j = 0; j < sndmix_85D0.cnt; j++) {
        voiceState = &sndmix_85D0.tab[j];
        if ((voiceState->status) == 2) {
            if (voiceState->gainchanged != 0) {
                k = f7AB0_85D0(voiceState);
                voiceState->gainchanged = 0;
                framesLeft = n - k;
            } else {
                k = 0;
                framesLeft = n;
            }
            if (framesLeft != 0) {
                framesMixed = ((int (*)(struct Obj_85D0*, int, int, float*, int))((struct SFILTERNODE*)voiceState->filterhead)->filterfn)(((struct SFILTERNODE*)voiceState->filterhead), framesLeft, sndmix_85D0.fB0, sndmix_85D0.snd, 0);
                if (framesMixed < 0) {
                    MIXI_stop(j);
                } else if (framesMixed != 0) {
                    voiceState->lastmixed = sndmix_85D0.snd[framesMixed - 1];
                    // PC: an online catch-up out of sight leaves the effects' voices out (host/plat/audio.c)
                    if (PC_HOOK_HANDLED(mix_voice_out, j, framesMixed, k)) {
                        continue;
                    }
                    for (i = 0; i < sndmix_85D0.n; i++) {
                        if (voiceState->drybusgain[i] != 0.0f) {
                            sndmix_85D0.set(framesMixed, sndmix_85D0.snd, sndmix_85D0.names[i] + k, voiceState->drybusgain[i]);
                        }
                    }
                    for (i = 0; i < 1; i++) {
                        if (sndmix_85D0.on[i] != 0 && voiceState->wetbusgain[i] != 0.0f) {
                            sndmix_85D0.set(framesMixed, sndmix_85D0.snd, MIX_fxSendBuffer_85D0 + k, voiceState->wetbusgain[i]);
                            *(int *)((char *)MIX_fxSendBuffer_85D0 + 0x1800) = 0;
                        }
                    }
                }
            }
        }
    }
    if (sndmix_85D0.fn10 != 0) {
        sndmix_85D0.fn10(n);
    }
    for (i = 0; i < sndmix_85D0.n; i++) {
        if (sndmix_85D0.objA[i] != 0) {
            ((int (*)(struct Obj_85D0*, int, int, float*, int))sndmix_85D0.objA[i]->filterfn)(sndmix_85D0.objA[i], n, (int)sndmix_85D0.names[i], (float *)sndmix_85D0.fB0, 0);
            ((int (*)(struct Obj_85D0*, int, int, float*, int))sndmix_85D0.objB[i]->filterfn)(sndmix_85D0.objB[i], n, sndmix_85D0.fB0, (float *)outs[i], 0);
        } else {
            ((int (*)(struct Obj_85D0*, int, int, float*, int))sndmix_85D0.objB[i]->filterfn)(sndmix_85D0.objB[i], n, (int)sndmix_85D0.names[i], (float *)outs[i], 0);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smixer", MIX_audio);
#ifdef SKIP_ASM
/**
 * Mixes a block of frames into the output buffers, 512 frames at a time.
 *
 * Copies the output pointers (one per output, +0x05 of sndmix) and calls MIX_audioslice for each slice, advancing
 * every pointer by the slice step (+0x0C). Called by SNDDRV_thread.
 *
 * @param src  one destination pointer per output
 * @param len  the number of frames
 */
void MIX_audio(int *src, int len) {
    int buf[8];
    int i, n;

    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        buf[i] = src[i];
    }
    while (len > 0) {
        MIX_audioslice(buf, len < 513 ? len : 0x200);
        for (i = 0; i < sndmix.mc.outputchannels; i++) {
            buf[i] += sndmix.outputframeincr;
        }
        len -= 0x200;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_getframe);
#ifdef SKIP_ASM
/**
 * Returns a mixer voice's play position in frames.
 *
 * Calls the get-frame function its decoder registered (+0x44 of the voice's state in D_00515D1C) on the decoder node
 * (+0x48). Called by SNDPLATFORM_getcurframe.
 *
 * @param idx  the mixer voice
 * @return the frame, or -1 when the voice has no decoder
 */
int MIX_getframe(int idx) {
    SNDMIXVOICE* voiceState = &sndmix.smv[idx];
    int (*fn)(void *) = (int (*)(void *))voiceState->unpackgetframe;
    if (fn != 0) {
        return fn(voiceState->pups);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_setpitch);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned char D_0050AA62;        /* sndgs.f17A */

/* sndmix: the software mixer (channel buffers, per-voice gain entries with their filter chains, the filter
   factories). Layout from every use in this unit; field names are their offsets. */
struct sB40Node {                   /* a filter in an entry's chain (allocated, size per kind) */
    int (*f00)(struct sB40Node *, int, int, float *, int);     /* process */
    void (*f04)(struct sB40Node *);                             /* release */
    struct sB40Node *f08;           /* next */
    struct sB40Node *f0C;
    struct sB40Node *f10;
    struct sB40Node *f14;
    unsigned short f18;             /* order in the chain */
    signed char f1A;
    unsigned char f1B;
};

struct sB40Ent {                    /* 0x60, sndmix_8A88.f1DC[] (one per mixer voice) */
    signed char f00;                /* state */
    signed char f01;                /* gains changed */
    char pad02[0x4 - 0x2];
    float f04[6];                   /* current channel gains */
    float f1C[6];                   /* wanted channel gains */
    float f34[1];                   /* current effect send */
    float f38[1];                   /* wanted effect send */
    float f3C;                      /* last sample */
    struct sB40Node *f40;           /* filter chain */
    int (*f44)(struct sB40Node *);
    struct sB40Node *f48;
    struct sB40Node *f4C;
    struct sB40Node *f50;
    struct sB40Node *f54;
    int f58;
    struct sB40Node *f5C;
};



extern struct sB40Node *SNDMEMI_alloc_8A88(int) __asm__("SNDMEMI_alloc");
extern void SFILTER_rsfinit_8A88(struct sB40Node *, int, int) __asm__("SFILTER_rsfinit");

/**
 * Sets a mixer voice's pitch, adding its resampling filter on first use.
 *
 * The pitch is capped at 0x20000 (a ratio of 2.0 in 16.16). The first call allocates a 0x38-byte filter node (order
 * 160) at +0x50 of the voice's state, sets it up with SFILTER_rsfinit (byte D_0050AA62, and whether the resampling
 * quality +0x0E is at least 50) and links it into the chain (SFILTER_add). Then SFILTER_rsfsetpitch stores the pitch in it.
 * Called by SNDPLATFORM_setpitch.
 *
 * @param idx  the mixer voice
 * @param n  the pitch (16.16)
 */
void MIX_setpitch(int idx, int n) {
    struct sB40Ent *voiceState;
    if (n > 0x20000) n = 0x20000;
    voiceState = (struct sB40Ent*)&(sndmix.smv)[idx];
    if (voiceState->f50 == 0) {
        int big;
        voiceState->f50 = SNDMEMI_alloc_8A88(0x38);
        big = sndmix.resamplequality >= 50;
        voiceState->f50->f04 = 0;
        voiceState->f50->f18 = 160;
        voiceState->f50->f1A = 0;
        SFILTER_rsfinit_8A88(voiceState->f50, D_0050AA62, big);
        SFILTER_add(&voiceState->f40, voiceState->f50);
    }
    SFILTER_rsfsetpitch(voiceState->f50, n);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_settimemult);
#ifdef SKIP_ASM
/**
 * Sets a mixer voice's time multiplier: passes it to the voice's time-stretch node (ptss), if it has one, through
 * SFILTER_timestretchsetratio.
 *
 * Called by SNDPLATFORM_timemult.
 *
 * @param voice  the mixer voice
 * @param timeMult  the time multiplier
 */
void MIX_settimemult(int voice, int timeMult) {
    TIMESTRETCHSTATE *stretcher;
    SNDMIXVOICE *mixVoice = &sndmix.smv[voice];

    stretcher = mixVoice->ptss;
    if (stretcher != 0) {
        SFILTER_timestretchsetratio(stretcher, timeMult);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_setClipFilter);
#ifdef SKIP_ASM
extern char *f_5C60_8B80(int) __asm__("SNDMEMI_alloc");
extern void f_5E98_8B80(void *) __asm__("SNDMEMI_free");
extern void f_8FB0_8B80(void *, void *) __asm__("SFILTER_remove");
struct E_8B80 { char pad[0x40]; char sub[0x14]; struct SFILTERNODE *q; char pad2[8]; };

/**
 * Adds, updates or removes a mixer voice's clipping filter.
 *
 * A positive value creates the filter on first use (an 80-byte node, order 0x78, at +0x54 of the voice's state; set up
 * by SFILTER_initClip and linked by SFILTER_add) and sets its clip level from the value (SFILTER_setClipLevel). Zero or less
 * unlinks the node (SFILTER_remove) and frees it. Called by SNDDRV_setClipLevel.
 *
 * @param voice  the mixer voice
 * @param level  the clip level (up to 0x8000), 0 or less to remove the filter
 */
void MIX_setClipFilter(int voice, int level) {
    struct E_8B80 *voiceState = (struct E_8B80*)sndmix.smv + voice;
    if (level > 0) {
        if (voiceState->q == 0) {
            struct SFILTERNODE *n = (struct SFILTERNODE *)f_5C60_8B80(80);
            voiceState->q = n;
            n->restorefn = 0;
            voiceState->q->priority = 0x78;
            SFILTER_initClip(voiceState->q);
            SFILTER_add(voiceState->sub, voiceState->q);
        }
        SFILTER_setClipLevel(voiceState->q, level);
        return;
    }
    if (voiceState->q != 0) {
        f_8FB0_8B80(voiceState->sub, voiceState->q);
        f_5E98_8B80(voiceState->q);
        voiceState->q = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_sethighpass);
#ifdef SKIP_ASM
extern void *SNDMEMI_alloc_8C30(int) __asm__("SNDMEMI_alloc");
extern void SNDMEMI_free_8C30(void *) __asm__("SNDMEMI_free");
extern void SFILTER_createHPFFIR8_8C30(void *) __asm__("SFILTER_createHPFFIR8");
extern void SFILTER_remove_8C30(void *, void *) __asm__("SFILTER_remove");
extern void SFILTER_modifyHPFFIR8_8C30(void *, int *) __asm__("SFILTER_modifyHPFFIR8");

/**
 * Sets a mixer voice's high-pass cutoff, adding or removing its high-pass filter.
 *
 * A positive cutoff creates the filter on first use (a 288-byte node, order 80, at +0x5C of the voice's state; set up
 * by SFILTER_createHPFFIR8 and linked by SFILTER_add) and passes {cutoff << 8, output rate (D_0050A912) << 8} to
 * SFILTER_modifyHPFFIR8. Zero or less unlinks (SFILTER_remove) and frees the filter. Called by SNDPLATFORM_highpass.
 *
 * @param voice  the mixer voice
 * @param cutoff  the cutoff in Hz, 0 or less to remove the filter
 */
void MIX_sethighpass(int voice, int cutoff) {
    int sp[2];
    SNDMIXVOICE* voiceState;
    char *buf;

    voiceState = &sndmix.smv[voice];
    if (cutoff > 0) {
        if ((char*)voiceState->phps == 0) {
            HPFSTATE *hpfState = (HPFSTATE *)SNDMEMI_alloc_8C30(288);
            voiceState->phps = hpfState;
            hpfState->sfn.restorefn = 0;
            voiceState->phps->sfn.priority = 80;
            voiceState->phps->sfn.requester = 0;
            SFILTER_createHPFFIR8_8C30((char*)voiceState->phps);
            SFILTER_add(&voiceState->filterhead, (char*)voiceState->phps);
        }
        sp[0] = cutoff << 8;
        sp[1] = sndgs.sso.set.outputrate << 8;
        SFILTER_modifyHPFFIR8_8C30((char*)voiceState->phps, sp);
        return;
    }
    buf = (char*)voiceState->phps;
    if (buf != 0) {
        SFILTER_remove_8C30(&voiceState->filterhead, buf);
        SNDMEMI_free_8C30((char*)voiceState->phps);
        voiceState->phps = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_setlowpass);
#ifdef SKIP_ASM
extern void *SNDMEMI_alloc_8D00(int) __asm__("SNDMEMI_alloc");
extern void SNDMEMI_free_8D00(void *) __asm__("SNDMEMI_free");
extern int SFILTER_createLPFRC_8D00(void *) __asm__("SFILTER_createLPFRC");
extern void SFILTER_modifyLPFRC_8D00(void *, int *) __asm__("SFILTER_modifyLPFRC");
extern void SFILTER_remove_8D00(void *, void *) __asm__("SFILTER_remove");
/* sndmix.smv, addressed as its own symbol in retail */
extern SNDMIXVOICE *sndmix_smv_8D00 __asm__("D_00515D1C");

/**
 * Sets a mixer voice's low-pass cutoff, adding or removing its low-pass filter (EA's MIX_setlowpass).
 *
 * A leakage below 1 creates the filter on first use (a one-pole LPFRCSTATE, order 40, at plps of the voice's state) and
 * passes the cutoff (leakage of the output rate), the output rate and 0x100 to SFILTER_modifyLPFRC. 1 or more unlinks
 * and frees the filter.
 *
 * @param voice  the mixer voice
 * @param leakage  the cutoff as a share of the output rate, 1 or more to remove the filter
 */
void MIX_setlowpass(int voice, float leakage) {
    int params[3];
    SNDMIXVOICE *voiceState = &sndmix_smv_8D00[voice];

    if (leakage < 1.0f) {
        if (voiceState->plps == 0) {
            voiceState->plps = (LPFRCSTATE *)SNDMEMI_alloc_8D00(sizeof(LPFRCSTATE));
            voiceState->plps->sfn.restorefn = 0;
            voiceState->plps->sfn.priority = 40;
            voiceState->plps->sfn.requester = 0;
            SFILTER_createLPFRC_8D00(voiceState->plps);
            SFILTER_add(&voiceState->filterhead, voiceState->plps);
        }
        params[1] = sndgs.sso.set.outputrate << 8;
        params[0] = SNDI_ftoiround(leakage * (float)sndgs.sso.set.outputrate) << 7;
        params[2] = 0x100;
        SFILTER_modifyLPFRC_8D00(voiceState->plps, params);
    } else if (voiceState->plps != 0) {
        SFILTER_remove_8D00(&voiceState->filterhead, voiceState->plps);
        SNDMEMI_free_8D00(voiceState->plps);
        voiceState->plps = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_filteradd);
#ifdef SKIP_ASM
extern void *SNDMEMI_alloc_8E28(int) __asm__("SNDMEMI_alloc");
extern void SFILTER_add_8E28(int, void *) __asm__("SFILTER_add");

/**
 * Builds a custom filter for a mixer voice from a descriptor and links it into the voice's chain.
 *
 * Allocates the state size (+0x04), calls the descriptor's init (+0x0C) with the state, its parameter (+0x00) and the
 * voice's channel index, then sets the node's order (+0x08), process (+0x10) and release (+0x14) functions and links it
 * (SFILTER_add). Called by SNDPLATFORM_filteradd.
 *
 * @param voice  the mixer voice
 * @param channelIndex  the voice's channel index within its sound
 * @param filterDesc  the filter descriptor
 */
void MIX_filteradd(int voice, int channelIndex, SNDFILTERDEF* filterDesc) {
    int voiceState;
    int temp_7;
    SFILTERNODE* temp_2;

    temp_7 = voice * 0x60;
    voiceState = (int)sndmix.smv + temp_7;
    temp_2 = (SFILTERNODE*)SNDMEMI_alloc_8E28(filterDesc->statesize);
    ((int (*)(void*, int, int))filterDesc->filterinit)(temp_2, filterDesc->id, channelIndex);
    temp_2->priority = (unsigned short) (*(unsigned short*)&filterDesc->priority);
    temp_2->filterfn = filterDesc->filter;
    temp_2->restorefn = filterDesc->filterrestore;
    (temp_2->requester) = 0;
    SFILTER_add_8E28(voiceState + 0x40, temp_2);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_filterremove);
#ifdef SKIP_ASM
extern void SFILTER_remove_8EC0(char *, char *) __asm__("SFILTER_remove");
extern void SNDMEMI_free_8EC0(char *) __asm__("SNDMEMI_free");

/**
 * Removes the filter with a given order from a mixer voice's chain: runs its release function, unlinks it
 * (SFILTER_remove) and frees it.
 *
 * Assumes the chain is not empty. Called by SNDPLATFORM_filterremove.
 *
 * @param voice  the mixer voice
 * @param filterOrder  the filter's order (+0x18 of the node)
 */
void MIX_filterremove(int voice, int filterOrder) {
    SNDMIXVOICE* rec = &sndmix.smv[voice];
    SFILTERNODE* node = (SFILTERNODE*)((char*)rec->filterhead);
    void (*fn)(char *);
    do {
        if (node->priority == filterOrder) {
            fn = (void (*)(char*))node->restorefn;
            if (fn != 0) {
                fn(((char*)node));
            }
            SFILTER_remove_8EC0((char*)&rec->filterhead, ((char*)node));
            SNDMEMI_free_8EC0(((char*)node));
            return;
        }
        node = (SFILTERNODE*)node->pfnnext;
    } while (((char*)node) != 0);
}
#endif
