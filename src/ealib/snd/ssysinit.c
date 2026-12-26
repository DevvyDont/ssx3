#include "common.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/ssysinit", SNDSYS_getopts);
#ifdef SKIP_ASM
extern int SNDSYS_getopts_ret;

// Copies the sound system's options into a caller's buffer, setting the defaults on first use.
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
// Two members of sndgs under their own addresses: the match needs them (config/undefined_syms.txt).
extern struct SNDSYSSET D_0050A908;     // sndgs.sso.set
extern struct SNDSYSVEC D_0050A9A8;     // sndgs.sso.vec

// Applies sound system options: copies them in, updates the driver and saves a copy.
int SNDSYS_setopts(SNDSYSOPTS *sysOpts) {
    __builtin_memcpy(&D_0050A908, &sysOpts->set, sizeof(struct SNDSYSSET));
    D_0050A9A8 = sysOpts->vec;
    SNDPLATFORM_outputset();
    // sndgs.prevset = sndgs.sso.set
    __builtin_memcpy((char *)&D_0050A9A8 + 0x14, (char *)&D_0050A9A8 - 0xA0, sizeof(struct SNDSYSSET));
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysinit", SNDSYSI_init);
#ifdef SKIP_ASM
extern char str_SNDAUTHOR_Rgerhards_Thursday_10_51AM_Aug;

// Starts the EA sound system in a heap: memory, options, channel and bank tables, platform.
int SNDSYSI_init(void *buf, int size, int headerVersion) {
    int result;
    str_SNDAUTHOR_Rgerhards_Thursday_10_51AM_Aug = 'S';
    if (sndgs.installed != 0) return 0;
    memset(buf, 0, size);
    SNDMEMI_init(buf, size);
    if (sndgs.voicestotal == 0) {
        result = SNDSYS_getopts(&sndgs.sso);
        if (result < 0) return result;
        SNDSYS_setopts(&sndgs.sso);
    }
    SNDI_randomseed(((int)sndgs.sso.set.randomseed));
    SNDI_mutexalloc();
    sndgs.installed = 1;
    SNDSYS_entercritical();
    sndgs.chan = SNDMEMI_alloc(sndgs.voicestotal * 140);
    sndgs.banklist = SNDMEMI_alloc(sndgs.sso.set.maxbanks << 4);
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
// Shuts the EA sound system down and releases its tables.
int SNDSYS_restore(void) {
    int memResult;
    if (SNDSYS_isInstalled() == 0) return -14;
    SNDFX_configureBuses(0, 0, 0, -1, -1);
    if (sndgs.restorehook1) sndgs.restorehook1();
    if (sndgs.restorehook2) sndgs.restorehook2();
    if (sndgs.restorehook3) sndgs.restorehook3();
    if (sndgs.streamrestore) sndgs.streamrestore();
    if (sndgs.midirestore) sndgs.midirestore();
    SNDI_freespkrtable();
    SND_stopAll();
    if (sndgs.bankremove) sndgs.bankremove(-1);
    SNDPLATFORM_restore();
    SNDSYS_entercritical();
    SNDMEMI_free(sndgs.chan);
    SNDMEMI_free(sndgs.banklist);
    SNDSYS_leavecritical();
    memResult = SNDMEMI_restore();
    sndgs.installed = 0;
    SNDI_mutexfree();
    return memResult;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysinit", SNDSYS_isInstalled);
#ifdef SKIP_ASM
// Returns whether the EA sound system is started.
signed char SNDSYS_isInstalled(void) {
    return sndgs.installed;
}
#endif
