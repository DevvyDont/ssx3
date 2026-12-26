#include "common.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

#ifdef SKIP_ASM
/* sndgs: the sound driver's state block (layout worked out from every use in this unit; field names are
   their offsets). Some fields are also reached through their own splat symbols (declared below), which the
   functions that address them directly must keep using. */
struct sA8E8Node {                  /* +0x1B4 list */
    struct sA8E8Node *next;
    int f04;
    void (*fn)(int);
    int arg;
};

struct sA8E8HeapEnt { int key; int val; };

struct sA8E8Heap {                  /* +0x234 (also D_0050AB1C): block heap, entry table grows down from f04 */
    int f00;
    struct sA8E8HeapEnt *f04;
    int f08;
    unsigned int f0C;
    int f10;
    int f14;
};

struct sA8E8Pan { float l; float r; };

struct sA8E8Bus {                   /* 0x14, at +0x1F8 / +0x20C / +0x220, indexed by id */
    short f00;
    char f02;
    char pad03;
    int f04;
    int f08;
    struct sA8E8Pan f0C;
};

struct sA8E8 {
    struct SNDSYSOPTS setup;
    struct SNDSYSSET saved;
    signed char f174;               /* also D_0050AA5C */
    char f175;
    volatile unsigned char f176;    /* lock depth */
    signed char f177;
    signed char f178;
    signed char f179;
    unsigned char f17A;             /* also D_0050AA62 */
    char pad17B[0x17E - 0x17B];
    short f17E;                     /* number of channels (f1F0) */
    volatile unsigned int f180;     /* tick */
    void (*f184[6])(void);          /* f177 entries */
    void (*f19C[6])(void);          /* f178 entries */
    struct sA8E8Node *f1B4;
    char pad1B8[0x1C0 - 0x1B8];
    int f1C0;
    char pad1C4[0x1C8 - 0x1C4];
    void (*f1C8[4])(void *);        /* f179 entries */
    void (*f1D8)(void);
    void (*f1DC)(void);
    void (*f1E0)(void);
    void (*f1E4)(int);
    void (*f1E8)(void);
    void (*f1EC)(void);
    struct CHANPUB *f1F0;
    struct BANKLIST *f1F4;
    struct sA8E8Bus f1F8[1];        /* kind 4 */
    struct sA8E8Bus f20C[1];        /* kind 0x100 */
    struct sA8E8Bus f220[1];        /* kind 8 */
    struct sA8E8Heap *f234;
    char pad238[0x2E0 - 0x238];
    unsigned short f2E0[6][6];      /* also D_0050ABC8: row n - 1 = n channel angles */
    void (*f328)(void);             /* sound thread hooks: before / after a tick */
    void (*f32C)(void);
    volatile unsigned int f330;
    volatile unsigned short f334;
};

void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDmastervol);
#ifdef SKIP_ASM
/**
 * Sets the sound system's master volume and reapplies it to every playing channel.
 *
 * Stores the volume in sndgs.mastervol in the critical section, then recomputes each active
 * channel's volume (func_003BA7B0, SNDDRV_applyVolume). cSSXAudio's volume control passes out * 127.
 *
 * @param masterVol  the master volume (0..127)
 * @return 0
 */
int SNDmastervol(int masterVol) {
    int i;
    struct CHANPUB *channel;
    SNDSYS_entercritical();
    sndgs.mastervol = masterVol;
    for (i = 0; i < sndgs.voicestotal; i++) {
        channel = &sndgs.chan[i];
        if ((channel->status) == 1 && channel->handle >= 0) {
            func_003BA7B0(i);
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
extern char D_0050AAE0_8218[] __asm__("D_0050AAE0");

/**
 * Returns the effect bus record for a bus number and render kind.
 *
 * Kind 8 selects the table sndgs.unk_220, 4 D_0050AAE0 and 0x100 sndgs.unk_20C (0x14-byte records, the buses at +0x220,
 * +0x1F8 and +0x20C of the sound driver state sndgs); other kinds give 0.
 *
 * @param busIndex  the bus number
 * @param renderMode  the render mode (masked with 0x71C)
 * @return the bus record, or 0
 */
void *SNDFX_getBus(int busIndex, int renderMode) {
    switch (renderMode & 0x71C) {
    case 8:
        return (busIndex * 20) + sndgs.unk_220;
    case 4:
        return (busIndex * 20) + D_0050AAE0_8218;
    case 0x100:
        return (busIndex * 20) + sndgs.unk_20C;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDFX_flagsToRenderKinds);
#ifdef SKIP_ASM
/**
 * Converts bus selector flags into render-kind bits.
 *
 * 0x10 gives 4, 0x20 gives 0x100 and 0x40 gives 8.
 *
 * @param flags  the selector flags
 * @return the render-kind bits
 */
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
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct E_82B8 { short s0; short pad; int w4; int w8; };

/**
 * Configures the effect buses selected by the flags and sets their level.
 *
 * No selector bits (0x1F8) means all. For each selected kind it writes b, c and d into the bus record (SNDFX_getBus)
 * and applies it with SNDDRV_updateFxBus; then sets the level with SNDFX_setBusLevel, forcing 0 when b is 0.
 *
 * @param flags  bus number plus selector bits (0x10, 0x20, 0x40)
 * @param busLevel  the level
 * @param b  stored in the record's first halfword; 0 also zeroes the level
 * @param c  stored in the record's +4 word
 * @param d  stored in the record's +8 word
 * @return 0
 */
int SNDFX_configureBuses(int flags, int busLevel, int b, int c, int d) {
    int bits;
    int kindBit = 4;
    int base;
    struct E_82B8 *busRec;

    if (!(flags & 0x1F8)) flags |= 0x1F8;
    bits = SNDFX_flagsToRenderKinds(flags);
    base = flags & ~0x1F8;
    while (bits) {
        if (kindBit & bits) {
            busRec = SNDFX_getBus(base, kindBit);
            busRec->s0 = b;
            busRec->w4 = c;
            busRec->w8 = d;
            SNDDRV_updateFxBus(base, kindBit);
            bits &= ~kindBit;
        }
        kindBit <<= 1;
    }
    SNDFX_setBusLevel(flags, b ? busLevel : 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDFX_setBusLevel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndgs: the sound driver's state block (layout worked out from every use in this unit; field names are
   their offsets). Some fields are also reached through their own splat symbols (declared below), which the
   functions that address them directly must keep using. */
extern void f84E0_83Ab(int, int, int, struct sA8E8Pan *) __asm__("SNDFX_setBusPan");

extern struct sA8E8 sndgs_83A0 __asm__("sndgs");
/**
 * Sets the level of the effect buses selected by the flags and reapplies every channel's sends.
 *
 * No selector bits means all; 0x10, 0x20 and 0x40 set the level (+0x02) of the kind 4, 0x100 and 8 bus records. For
 * kind 8 it also sets both sides of the bus pan pair to level / 127 (SNDFX_setBusPan). Then, in the critical section,
 * every channel's send for the bus is recomputed through SND_setFxLevel.
 *
 * @param busFlags  bus number plus selector bits
 * @param busLevel  the level (0..127)
 * @return 0
 */
int SNDFX_setBusLevel(int busFlags, int busLevel) {
    int id = busFlags & ~0x1F8;
    int i;
    int selectsKind8;
    if ((busFlags & 0x1F8) == 0) {
        busFlags |= 0x1F8;
    }
    if (busFlags & 0x10) {
        sndgs_83A0.f1F8[id].f02 = busLevel;
    }
    if (busFlags & 0x20) {
        sndgs_83A0.f20C[id].f02 = busLevel;
    }
    selectsKind8 = busFlags & 0x40;
    if (selectsKind8) {
        sndgs_83A0.f220[id].f02 = busLevel;
    }
    SNDSYS_entercritical();
    if (selectsKind8) {
        struct sA8E8Pan panPair;
        panPair.r = panPair.l = (float)busLevel * (1.0f / 127.0f);
        f84E0_83Ab(id, 8, 0, &panPair);
    }
    for (i = 0; i < sndgs_83A0.f17E; i++) {
        struct CHANPUB *channel = &sndgs_83A0.f1F0[i];
        SND_setFxLevel(channel->handle, id, channel->fxsendlevel[id]);
    }
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfxbus", SNDFX_setBusPan);
#ifdef SKIP_ASM
struct V_84E0 { int a; int b; };
struct E_84E0 { struct V_84E0 v; char pad[0xC]; };
extern struct E_84E0 D_0050AB14_84E0[] __asm__("D_0050AB14");
extern void SNDDRV_setSpuReverbLevels_84E0(int, int, int, struct V_84E0 *) __asm__("SNDDRV_setSpuReverbLevels");

/**
 * Stores a kind-8 effect bus's pan pair and passes it to the platform.
 *
 * With flag 8 the pair goes to D_0050AB14[bus]; SNDDRV_setSpuReverbLevels then writes the scaled values to the output state.
 *
 * @param busIndex  the bus number
 * @param flags  render-kind flags
 * @param arg2  passed on to SNDDRV_setSpuReverbLevels
 * @param panPair  the left/right gains
 * @return 0
 */
int SNDFX_setBusPan(int busIndex, int flags, int arg2, struct V_84E0 *panPair) {
    if (flags & 8) {
        D_0050AB14_84E0[busIndex].v = *panPair;
    }
    SNDDRV_setSpuReverbLevels_84E0(busIndex, flags, arg2, panPair);
    return 0;
}
#endif
