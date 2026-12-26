#include "common.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

//100%
INCLUDE_ASM("ealib/snd/ssysinit", SNDSYS_getopts);
#ifdef SKIP_ASM
extern int SNDSYS_getopts_ret;


/**
 * Copies the sound system's options into a caller's buffer, setting the defaults on first use.
 *
 * The first call stores SNDPLATFORM_outputcaps's result (SNDSYS_getopts_ret) and sets 16 bank slots (+0x08 of the options at
 * D_0050A908), +0x2B to 90, +0x1C to 1, +0x14 to -1.0f, and saves a copy (sndgs +0xD4). Every call copies the
 * 0xD4-byte block at sndgs out. Called by SNDSYSI_init and the game's sound setup (System_SetRandomSeed ...
 * System_Init), which change fields and pass them to SNDSYS_setopts.
 *
 * @param out  receives the 0xD4-byte options (sndgs.sso)
 * @return SNDPLATFORM_outputcaps's result from the first call
 */
int SNDSYS_getopts(SNDSYSOPTS *out) {
    if (gotcaps == 0) {
        SNDSYS_getopts_ret = SNDPLATFORM_outputcaps();
        gotcaps = 1;
        sndgs.sso.set.maxbanks = 0x10;
        sndgs.sso.set.sndheapthreshold = 90;
        sndgs.sso.set.stealequalpriorityvoices = 1;
        sndgs.sso.set.updateperiod = -1.0f;
        sndgs.prevset = sndgs.sso.set;
    }
    *out = sndgs.sso;
    return SNDSYS_getopts_ret;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysinit", SNDSYS_setopts);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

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
extern struct SNDSYSSET D_0050A908;     /* sndgs.sso.set */
extern struct SNDSYSVEC D_0050A9A8;     /* sndgs.sso.vec */
int SNDSYS_setopts_impl(SNDSYSOPTS *p) __asm__("SNDSYS_setopts");
/**
 * Applies sound system options: copies them in, updates the driver and saves a copy.
 *
 * Copies the 0xA0-byte configuration (+0x20) to D_0050A908 and the 0x14-byte tail (+0xC0) to D_0050A9A8, calls
 * SNDPLATFORM_outputset, then copies the configuration into the saved block (sndgs +0xD4). The first 0x20 bytes of the
 * options are not applied.
 *
 * @param sysOpts  the options (as filled by SNDSYS_getopts)
 * @return 0
 */
int SNDSYS_setopts_impl(SNDSYSOPTS *sysOpts) {
    __builtin_memcpy(&D_0050A908, &sysOpts->set, sizeof(struct SNDSYSSET));
    D_0050A9A8 = sysOpts->vec;
    SNDPLATFORM_outputset();
    /* sndgs.prevset = sndgs.sso.set, addressed from D_0050A9A8 as in the target */
    __builtin_memcpy((char *)&D_0050A9A8 + 0x14, (char *)&D_0050A9A8 - 0xA0, sizeof(struct SNDSYSSET));
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysinit", SNDSYSI_init);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).

extern char str_SNDAUTHOR_Rgerhards_Thursday_10_51AM_Aug;
extern void memset_5158(void *, int, int) __asm__("memset");
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
extern void *SNDMEMI_alloc_5158(int) __asm__("SNDMEMI_alloc");


/**
 * Starts the EA sound system in a heap: memory, options, channel and bank tables, platform.
 *
 * Touches the "SNDAUTHOR" string, returns 0 at once when already started (sndgs +0x174). Clears the heap
 * (memset) and hands it to SNDMEMI_init; without channels configured it applies the default options
 * (SNDSYS_getopts, SNDSYS_setopts). Then SNDI_randomseed, SNDI_mutexalloc, marks itself started and, in a critical section
 * (SNDSYS_entercritical/SNDSYS_leavecritical), allocates 0x8C bytes per channel (+0x1F0) and 16 per bank slot (+0x1F4). On a
 * SNDPLATFORM_init failure it undoes the platform (SNDPLATFORM_restore, SNDI_mutexfree) and returns the error. Finally it fills
 * the speaker angle table (+0x2E0) for 2..6 outputs and calls SNDI_precalcaztospkrvol.
 *
 * Called by cPS2SoundManager::Init and System_Init.
 *
 * @param buf  the sound heap
 * @param size  its size
 * @param headerVersion  the snd.h header version the caller was built with (On Tour: headerversion;
 *              cPS2SoundManager::Init passes 0x80303, V8.03.03; System_Init passes its own argument); this build does
 *              not check it
 * @return 0, or a negative error
 */
int SNDSYSI_init(void *buf, int size, int headerVersion) {
    int result;
    str_SNDAUTHOR_Rgerhards_Thursday_10_51AM_Aug = 'S';
    if (sndgs.installed != 0) return 0;
    memset_5158(buf, 0, size);
    SNDMEMI_init(buf, size);
    if (sndgs.voicestotal == 0) {
        result = SNDSYS_getopts(&sndgs.sso);
        if (result < 0) return result;
        SNDSYS_setopts_impl(&sndgs.sso);
    }
    SNDI_randomseed(((int)sndgs.sso.set.randomseed));
    SNDI_mutexalloc();
    sndgs.installed = 1;
    SNDSYS_entercritical();
    sndgs.chan = SNDMEMI_alloc_5158(sndgs.voicestotal * 140);
    sndgs.banklist = SNDMEMI_alloc_5158(sndgs.sso.set.maxbanks << 4);
    SNDSYS_leavecritical();
    sndgs.servertick = 0;
    sndgs.mastervol = 0x7F;
    sndgs.audiotick = 0;
    sndgs.numuserdataclients = 0;
    sndgs.numserverclients100hz = 0;
    sndgs.numserverclients = 0;
    result = SNDPLATFORM_init();
    if (result < 0) {
        SNDPLATFORM_restore();
        SNDI_mutexfree();
        sndgs.installed = 0;
        return result;
    }
    if (sndgs.sso.set.outputchannels == 2) {
        sndgs.srcchancfg3d[1][0] = 0xC000;
        sndgs.srcchancfg3d[1][1] = 0x4000;
    } else {
        sndgs.srcchancfg3d[1][0] = 0xE000;
        sndgs.srcchancfg3d[1][1] = 0x2000;
    }
    sndgs.srcchancfg3d[2][0] = sndgs.sso.set.virtualspkrcfg3d[2][2];
    sndgs.srcchancfg3d[2][1] = sndgs.sso.set.virtualspkrcfg3d[2][0];
    sndgs.srcchancfg3d[2][2] = sndgs.sso.set.virtualspkrcfg3d[2][1];
    sndgs.srcchancfg3d[3][0] = 0xE000;
    sndgs.srcchancfg3d[3][1] = 0x2000;
    sndgs.srcchancfg3d[3][2] = 40960;
    sndgs.srcchancfg3d[3][3] = 0x6000;
    sndgs.srcchancfg3d[4][0] = 0xE000;
    sndgs.srcchancfg3d[4][1] = 0;
    sndgs.srcchancfg3d[4][2] = 0x2000;
    sndgs.srcchancfg3d[4][3] = 40960;
    sndgs.srcchancfg3d[4][4] = 0x6000;
    sndgs.srcchancfg3d[5][0] = 0xE000;
    sndgs.srcchancfg3d[5][1] = 0;
    sndgs.srcchancfg3d[5][2] = 0x2000;
    sndgs.srcchancfg3d[5][3] = 40960;
    sndgs.srcchancfg3d[5][4] = 0x6000;
    sndgs.srcchancfg3d[5][5] = 0;
    SNDI_precalcaztospkrvol();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysinit", SNDSYS_restore);
#ifdef SKIP_ASM
extern void SNDSYS_entercritical_5320() __asm__("SNDSYS_entercritical");
extern void SNDMEMI_free_5320(void *) __asm__("SNDMEMI_free");
extern void SNDSYS_leavecritical_5320() __asm__("SNDSYS_leavecritical");

/**
 * Shuts the EA sound system down and releases its tables.
 *
 * Returns -14 when it is not started. Stops everything (SNDFX_configureBuses(0, 0, 0, -1, -1)), runs the shutdown hooks
 * (restorehook1..3, streamrestore, midirestore), SNDI_freespkrtable, SND_stopAll, bankremove with -1,
 * SNDPLATFORM_restore, frees the channel and bank-slot tables with SNDMEMI_free in a critical section, restores memory
 * (SNDMEMI_restore), clears the started flag and calls SNDI_mutexfree. Called by cPS2SoundManager::Shutdown and
 * System_Restore.
 *
 * @return SNDMEMI_restore's result, or -14 when not started
 */
int SNDSYS_restore(void) {
    int memResult;
    if (SNDSYS_isInstalled() == 0) return -14;
    SNDFX_configureBuses(0, 0, 0, -1, -1);
    if (((void (*)(void))sndgs.restorehook1)) ((void (*)(void))sndgs.restorehook1)();
    if (((void (*)(void))sndgs.restorehook2)) ((void (*)(void))sndgs.restorehook2)();
    if (((void (*)(void))sndgs.restorehook3)) ((void (*)(void))sndgs.restorehook3)();
    if (((void (*)(void))sndgs.streamrestore)) ((void (*)(void))sndgs.streamrestore)();
    if (((void (*)(void))sndgs.midirestore)) ((void (*)(void))sndgs.midirestore)();
    SNDI_freespkrtable();
    SND_stopAll();
    if (sndgs.bankremove) sndgs.bankremove(-1);
    SNDPLATFORM_restore();
    SNDSYS_entercritical_5320();
    SNDMEMI_free_5320(sndgs.chan);
    SNDMEMI_free_5320(sndgs.banklist);
    SNDSYS_leavecritical_5320();
    memResult = SNDMEMI_restore();
    sndgs.installed = 0;
    SNDI_mutexfree();
    return memResult;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysinit", SNDSYS_isInstalled);
#ifdef SKIP_ASM
/**
 * Returns whether the EA sound system is started (D_0050AA5C).
 *
 * Called by SNDSYS_restore and, before using sound, the movie player (RCMP_AV_PLAYER::Init, RCMP_AV_AUDIO_AV_AUDIO).
 *
 * @return nonzero when started
 */
signed char SNDSYS_isInstalled(void) {
    return sndgs.installed;
}
#endif
