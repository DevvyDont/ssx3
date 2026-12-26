#include "common.h"
#include "ealib/sst.h"
#include "ealib/pathlib.h"

#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at the one selected by PATHI_selectPlayer. Layout
   from every use in this unit; field names are their offsets. */
struct sPathVoice {                 /* 0x110, sPath.f58[] */
    char pad00;
    unsigned char f01;
    unsigned char f02;
    unsigned char f03;
    signed char f04;
    char pad05[0x8 - 0x5];
    int f08;
    signed char f0C;
    signed char f0D;
    signed char f0E;
    char pad0F;
    int f10;
    signed char f14;
    signed char f15;
    signed char f16;
    char pad17;
    int f18;
    signed char f1C;
    signed char f1D;
    signed char f1E;
    char pad1F;
    int lo : 4;
    int ch : 5;
    unsigned int hi : 23;
    int f24;
    char pad28[0x2C - 0x28];
    short f2C;
    char pad2E;
    unsigned char f2F;
    unsigned int *f30;
    signed char f34;
    char pad35;
    short f36;
    char pad38[0x48 - 0x38];
    unsigned int f48;
    unsigned int f4C;
    char pad50[0x54 - 0x50];
    int f54;
    char pad58[0x110 - 0x58];
};

struct sPathEvent {                 /* sPath.f0DC[] */
    unsigned int f00;
    unsigned int f04;
    unsigned int f08;
    union {
        unsigned int w;
        struct {
            unsigned int pad : 16;
            unsigned int end : 6;   /* number of 16-byte items after the header */
            unsigned int start : 6;
            unsigned int rest : 4;
        } b;
    } f0C;
};

struct sPathRamp { int dur; unsigned int mode; };

struct sPath {                      /* 0x928 */
    int f00;
    unsigned int f04;
    unsigned int f08;
    unsigned int f0C;
    unsigned int f10;
    struct sPathRamp f14[3];
    char pad2C[0x30 - 0x2C];
    unsigned int pathId;            /* (name ours) the player's id, class and group bits: PATHI_selectPlayerById finds the
                                       player whose pathId equals an id, the others test it against a mask; the
                                       per-function views of PATHI_players below use the same two names */
    unsigned int *pathData;         /* (name ours) the loaded path data (32-bit words); nonzero = player in use */
    short *f38;                     /* word offsets of its nodes */
    short *f3C;
    short *f40;
    short *f44;
    int *f48;
    int *f4C;
    char *f50;
    unsigned int *f54;
    struct sPathVoice *f58[24];
    int fB8;
    char padBC[0xDC - 0xBC];
    struct sPathEvent *f0DC[16];
    char buf[0x91C - 0x11C];
    int f91C;
    char pad920[0x924 - 0x920];
    int *f924;
};

extern struct sPath *PATHI_selectedPlayer;
extern unsigned int PATHI_tick;
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_setLevel);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Same walk as PATH_setPaused: clamps val to 0..100 and applies it to every voice
// in mask through PATHI_setVoiceLevel.
struct G_5508 { char pad[0x58]; void *list[24]; };
struct T_5508 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern unsigned char PATHI_initializedFlag_5508 __asm__("PATHI_initializedFlag");
extern signed char D_0044F42E_5508 __asm__("D_0044F42E");
extern int PATHI_selectedId_5508 __asm__("PATHI_selectedId");
extern struct G_5508 *PATHI_selectedPlayer_5508 __asm__("PATHI_selectedPlayer");
extern struct T_5508 PATHI_players_5508[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_5508(int) __asm__("PATHI_selectPlayer");

static inline unsigned int has_5508(unsigned int a, unsigned int b) { return a & b; }

/**
 * Sets a level (0..100) on the voices a path id mask selects, through PATHI_setVoiceLevel.
 *
 * Does nothing unless the path system is up and idle. @p val is clamped to 0..100; a mask of -1 also stores it as the
 * global level D_0044F42E. For each player in use sharing class and group bits with @p mask, every voice whose bit is
 * set gets PATHI_setVoiceLevel(voice, val). Clears the selection at the end. The music monitor calls it for 0x11000002.
 *
 * @param mask  the path id mask
 * @param val  the level, clamped to 0..100
 */
void PATH_setLevel(unsigned int mask, signed char val) {
    int i, j;
    if (PATHI_initializedFlag_5508 == 0) return;
    if (PATHI_selectedId_5508 != 0) return;
    if (PATHI_selectPlayer_5508(-1) == 0) return;
    if (val > 100) val = 100;
    if (val < 0) val = 0;
    if (mask == 0xFFFFFFFF) D_0044F42E_5508 = val;
    for (i = 0; i < 4; i++) {
        unsigned int playerMask;
        if (PATHI_players_5508[i].pathData == 0) continue;
        playerMask = PATHI_players_5508[i].pathId;
        if (has_5508(playerMask & 0xF0000000, mask) == 0) continue;
        if (has_5508(playerMask & 0x0F000000, mask) == 0) continue;
        if (PATHI_selectPlayer_5508(i) == 0) continue;
        for (j = 0; j < 24; j++) {
            void *pathVoice = PATHI_selectedPlayer_5508->list[j];
            if (pathVoice != 0 && (((mask >> j) ^ 1) & 1) == 0) {
                PATHI_setVoiceLevel(pathVoice, val);
            }
        }
    }
    PATHI_selectedId_5508 = 0;
    PATHI_selectedPlayer_5508 = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_fadeVolume);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct G_5698 { char pad[0x18]; int f18; char pad2[0x58 - 0x1C]; void *list[24]; };
struct T_5698 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern unsigned char PATHI_initializedFlag_5698 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_5698 __asm__("PATHI_selectedId");
extern struct G_5698 *PATHI_selectedPlayer_5698 __asm__("PATHI_selectedPlayer");
extern struct T_5698 PATHI_players_5698[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_5698(int) __asm__("PATHI_selectPlayer");
extern void PATHI_startVolumeFade_5698(void *, int, int, int) __asm__("PATHI_startVolumeFade");

static inline unsigned int has_5698(unsigned int a, unsigned int b) { return a & b; }

/**
 * Fades the voices a path id mask selects to a volume over a time (PATHI_startVolumeFade on each).
 *
 * Does nothing unless the path system is up and idle. For each player in use sharing class and group bits with
 * @p mask, every voice whose bit is set gets PATHI_startVolumeFade(voice, @p targetVol, @p fadeMs, player +0x18) (the fourth value is
 * ignored there). Clears the selection at the end.
 *
 * @param mask  the path id mask
 * @param targetVol  the target volume (0..127)
 * @param fadeMs  the fade time in ms
 */
void PATH_fadeVolume(unsigned int mask, int targetVol, int fadeMs) {
    int i, j;
    if (PATHI_initializedFlag_5698 == 0) return;
    if (PATHI_selectedId_5698 != 0) return;
    if (PATHI_selectPlayer_5698(-1) == 0) return;
    for (i = 0; i < 4; i++) {
        unsigned int playerMask;
        if (PATHI_players_5698[i].pathData == 0) continue;
        playerMask = PATHI_players_5698[i].pathId;
        if (has_5698(playerMask & 0xF0000000, mask) == 0) continue;
        if (has_5698(playerMask & 0x0F000000, mask) == 0) continue;
        if (PATHI_selectPlayer_5698(i) == 0) continue;
        for (j = 0; j < 24; j++) {
            void *pathVoice = PATHI_selectedPlayer_5698->list[j];
            if (pathVoice != 0 && (((mask >> j) ^ 1) & 1) == 0) {
                PATHI_startVolumeFade_5698(pathVoice, targetVol, fadeMs, PATHI_selectedPlayer_5698->f18);
            }
        }
    }
    PATHI_selectedId_5698 = 0;
    PATHI_selectedPlayer_5698 = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_setSendTarget);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct G_5800 { char pad[0x18]; int f18; char pad2[0x58 - 0x1C]; void *list[24]; };
struct T_5800 { char pad[0x30]; unsigned int pathId; int pathData; char pad2[0x928 - 0x38]; };
extern unsigned char PATHI_initializedFlag_5800 __asm__("PATHI_initializedFlag");
extern int PATHI_selectedId_5800 __asm__("PATHI_selectedId");
extern struct G_5800 *PATHI_selectedPlayer_5800 __asm__("PATHI_selectedPlayer");
extern struct T_5800 PATHI_players_5800[] __asm__("PATHI_players");
extern int PATHI_selectPlayer_5800(int) __asm__("PATHI_selectPlayer");

static inline unsigned int has_5800(unsigned int a, unsigned int b) { return a & b; }

/**
 * Sets the effect-send target of the voices a path id mask selects (PATHI_setVoiceSendTarget on each).
 *
 * Does nothing unless the path system is up and idle. Each selected voice gets PATHI_setVoiceSendTarget(voice, @p sendTarget, @p b, player
 * +0x18): the send target +0x16 = @p sendTarget and, when the player's +0x18 is not negative, +0x15 = that value;
 * @p b is not used. Clears the selection at the end.
 *
 * @param mask  the path id mask
 * @param sendTarget  the send target
 * @param b  unused by the callee
 */
void PATH_setSendTarget(unsigned int mask, int sendTarget, int b) {
    int i, j;
    if (PATHI_initializedFlag_5800 == 0) return;
    if (PATHI_selectedId_5800 != 0) return;
    if (PATHI_selectPlayer_5800(-1) == 0) return;
    for (i = 0; i < 4; i++) {
        unsigned int playerMask;
        if (PATHI_players_5800[i].pathData == 0) continue;
        playerMask = PATHI_players_5800[i].pathId;
        if (has_5800(playerMask & 0xF0000000, mask) == 0) continue;
        if (has_5800(playerMask & 0x0F000000, mask) == 0) continue;
        if (PATHI_selectPlayer_5800(i) == 0) continue;
        for (j = 0; j < 24; j++) {
            void *pathVoice = PATHI_selectedPlayer_5800->list[j];
            if (pathVoice != 0 && (((mask >> j) ^ 1) & 1) == 0) {
                PATHI_setVoiceSendTarget(pathVoice, sendTarget, b, PATHI_selectedPlayer_5800->f18);
            }
        }
    }
    PATHI_selectedId_5800 = 0;
    PATHI_selectedPlayer_5800 = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_settleFades);
#ifdef SKIP_ASM
extern int PATHI_selectedPlayer_5968[] __asm__("PATHI_selectedPlayer");

/**
 * Settles the volume fades of the selected path player's voices in a mask, stopping voices that faded to silence.
 *
 * For each voice whose bit is set and that has a node (+0x36 >= 0): when it has a fade target (+0xE >= 0) scaled by its
 * level (+0x4, percent) equal to the monitor's current volume (pathxSND_getVolume), a target of 0 stops the voice
 * (pathxSND_stop, node -1) and any other target applies the node volume (+0x34 scaled by +0x4) with pathxSND_setVolume; a
 * voice without a target gets the node volume directly (when not negative). The target is then cleared (-1). A fade
 * still in progress is left alone.
 *
 * @param mask  the voice bits
 */
void PATHI_settleFades(unsigned int mask) {
    int i;
    for (i = 0; i < 0x18; i++) {
        char *pathVoice = *(char **)((char *)PATHI_selectedPlayer_5968[0] + (i << 2) + 0x58);
        if (pathVoice != 0 && !(((mask >> i) ^ 1) & 1) && *(short *)(pathVoice + 0x36) >= 0) {
            int nodeVol = *(signed char *)(pathVoice + 0x34) * *(signed char *)(pathVoice + 4) / 100;
            signed char fadeTarget = *(signed char *)(pathVoice + 0xE);
            if (fadeTarget >= 0) {
                int scaledTarget = fadeTarget * *(signed char *)(pathVoice + 4) / 100;
                if (scaledTarget == pathxSND_getVolume(*(int *)(pathVoice + 0x54))) {
                    if (*(signed char *)(pathVoice + 0xE) == 0) {
                        pathxSND_stop(*(int *)(pathVoice + 0x54));
                        *(short *)(pathVoice + 0x36) = -1;
                    } else {
                        goto b8;
                    }
                    goto b10;
                }
            } else {
b8:
                if (nodeVol >= 0) {
                    pathxSND_setVolume(*(int *)(pathVoice + 0x54), nodeVol);
                }
b10:
                *(signed char *)(pathVoice + 0xE) = -1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_stepVolumeRamp);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at the one selected by PATHI_selectPlayer. Layout
   from every use in this unit; field names are their offsets. */



/**
 * Steps a path voice's volume ramp: sets the volume along the curve, or the node volume once the ramp has run out.
 *
 * The ramp goes from +0xC to +0xE starting at tick +0x8; its length and curve come from the selected player's first
 * ramp setting (+0x14 duration, +0x18 mode). With t the elapsed fraction: when t >= 1 the volume becomes the node
 * volume +0x34 (pathxSND_setVolume on the monitor +0x54) and the ramp and +0x34 are cleared to -1. Otherwise the curve value
 * (mode 1: 1 - t, 2: 1 - t^2, 3: 1 / t / 25; t is mirrored for a rising ramp) gives min(start, end) + |end - start| *
 * value, applied only when the value is within 0..1.
 *
 * @param pathVoice  the path voice
 */
void PATHI_stepVolumeRamp(struct sPathVoice *pathVoice) {
    struct {
        unsigned mode : 7;
        int neg : 1;
        unsigned mid : 8;
        unsigned dur : 16;
    } rampSetting;
    float curve = -1.0f;
    float diff;
    float elapsed;
    float lowLevel;
    int pos;
    int none;
    unsigned sel;
    diff = (float)pathVoice->f0E - (float)pathVoice->f0C;
    rampSetting.dur = PATHI_selectedPlayer->f14[0].dur;
    rampSetting.mode = PATHI_selectedPlayer->f14[0].mode;
    pos = 1;
    if (diff < 0.0f) {
        pos = 0;
    }
    rampSetting.neg = pos;
    elapsed = (float)(unsigned)(PATHI_tick - pathVoice->f08) / (float)rampSetting.dur;
    if (elapsed >= 1.0f) {
        pathxSND_setVolume(pathVoice->f54, pathVoice->f34);
        none = -1;
        pathVoice->f0C = none;
        sel = none;
        pathVoice->f0D = pathVoice->f0E = sel;
        pathVoice->f08 = 0;
        pathVoice->f34 = sel;
        return;
    }
    if (rampSetting.neg) {
        elapsed = 1.0f - elapsed;
    }
    sel = rampSetting.mode;
    switch (sel) {
    case 1:
        curve = 1.0f - elapsed;
        break;
    case 2:
        curve = 1.0f - elapsed * elapsed;
        break;
    case 3:
        curve = 1.0f / elapsed / 25.0f;
        break;
    }
    lowLevel = pathVoice->f0C;
    if (pathVoice->f0E < pathVoice->f0C) {
        lowLevel = pathVoice->f0E;
    }
    if (diff < 0.0f) {
        diff = -diff;
    }
    if (curve >= 0.0f && curve <= 1.0f) {
        curve = lowLevel + diff * curve;
        pathxSND_setVolume(pathVoice->f54, (int)curve);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_stepSendRamp);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at the one selected by PATHI_selectPlayer. Layout
   from every use in this unit; field names are their offsets. */



/**
 * Steps a path voice's effect-send ramp: the same curve as PATHI_stepVolumeRamp on +0x14 -> +0x16 from tick +0x10, with the
 * player's second ramp setting (+0x1C, +0x20), applied with pathxSND_setFxLevel (bus 0).
 *
 * When the ramp has run out the target +0x16 is applied and +0x14..+0x16 are cleared to -1, +0x10 to 0.
 *
 * @param pathVoice  the path voice
 */
void PATHI_stepSendRamp(struct sPathVoice *pathVoice) {
    struct {
        unsigned mode : 7;
        int neg : 1;
        unsigned mid : 8;
        unsigned dur : 16;
    } rampSetting;
    float curve = -1.0f;
    float diff;
    float elapsed;
    float lowLevel;
    int pos;
    int none;
    unsigned sel;
    diff = (float)pathVoice->f16 - (float)pathVoice->f14;
    rampSetting.dur = PATHI_selectedPlayer->f14[1].dur;
    rampSetting.mode = PATHI_selectedPlayer->f14[1].mode;
    pos = 1;
    if (diff < 0.0f) {
        pos = 0;
    }
    rampSetting.neg = pos;
    elapsed = (float)(unsigned)(PATHI_tick - pathVoice->f10) / (float)rampSetting.dur;
    if (elapsed >= 1.0f) {
        pathxSND_setFxLevel(pathVoice->f54, 0, pathVoice->f16);
        none = -1;
        pathVoice->f14 = none;
        pathVoice->f15 = pathVoice->f16 = none;
        pathVoice->f10 = 0;
        return;
    }
    if (rampSetting.neg) {
        elapsed = 1.0f - elapsed;
    }
    sel = rampSetting.mode;
    switch (sel) {
    case 1:
        curve = 1.0f - elapsed;
        break;
    case 2:
        curve = 1.0f - elapsed * elapsed;
        break;
    case 3:
        curve = 1.0f / elapsed / 25.0f;
        break;
    }
    lowLevel = pathVoice->f14;
    if (pathVoice->f16 < pathVoice->f14) {
        lowLevel = pathVoice->f16;
    }
    if (diff < 0.0f) {
        diff = -diff;
    }
    if (curve >= 0.0f && curve <= 1.0f) {
        curve = lowLevel + diff * curve;
        pathxSND_setFxLevel(pathVoice->f54, 0, (int)curve);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_stepDryRamp);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* PATHI players: PATHI_players[4] (0x928 each), PATHI_selectedPlayer points at the one selected by PATHI_selectPlayer. Layout
   from every use in this unit; field names are their offsets. */



/**
 * Steps a path voice's dry-level ramp: the same curve as PATHI_stepVolumeRamp on +0x1C -> +0x1E from tick +0x18, with the
 * player's third ramp setting (+0x24, +0x28), applied with pathxSND_setDryLevel.
 *
 * When the ramp has run out the target +0x1E is applied and +0x1C..+0x1E are cleared to -1, +0x18 to 0.
 *
 * @param pathVoice  the path voice
 */
void PATHI_stepDryRamp(struct sPathVoice *pathVoice) {
    struct {
        unsigned mode : 7;
        int neg : 1;
        unsigned mid : 8;
        unsigned dur : 16;
    } rampSetting;
    float curve = -1.0f;
    float diff;
    float elapsed;
    float lowLevel;
    int pos;
    int none;
    unsigned sel;
    diff = (float)pathVoice->f1E - (float)pathVoice->f1C;
    rampSetting.dur = PATHI_selectedPlayer->f14[2].dur;
    rampSetting.mode = PATHI_selectedPlayer->f14[2].mode;
    pos = 1;
    if (diff < 0.0f) {
        pos = 0;
    }
    rampSetting.neg = pos;
    elapsed = (float)(unsigned)(PATHI_tick - pathVoice->f18) / (float)rampSetting.dur;
    if (elapsed >= 1.0f) {
        pathxSND_setDryLevel(pathVoice->f54, pathVoice->f1E);
        none = -1;
        pathVoice->f1C = none;
        pathVoice->f1D = pathVoice->f1E = none;
        pathVoice->f18 = 0;
        return;
    }
    if (rampSetting.neg) {
        elapsed = 1.0f - elapsed;
    }
    sel = rampSetting.mode;
    switch (sel) {
    case 1:
        curve = 1.0f - elapsed;
        break;
    case 2:
        curve = 1.0f - elapsed * elapsed;
        break;
    case 3:
        curve = 1.0f / elapsed / 25.0f;
        break;
    }
    lowLevel = pathVoice->f1C;
    if (pathVoice->f1E < pathVoice->f1C) {
        lowLevel = pathVoice->f1E;
    }
    if (diff < 0.0f) {
        diff = -diff;
    }
    if (curve >= 0.0f && curve <= 1.0f) {
        curve = lowLevel + diff * curve;
        pathxSND_setDryLevel(pathVoice->f54, (int)curve);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_setRampDuration);
#ifdef SKIP_ASM
struct P_6108 { char pad[0x30]; int m_a; int m_b; char pad2[0x928 - 0x38]; };
extern int f5450_6108(int) __asm__("PATHI_selectPlayer");
extern int D_f420_6108[] __asm__("PATHI_selectedPlayer");
extern unsigned char D_f42C_6108[] __asm__("PATHI_initializedFlag");
extern int D_f430_6108[] __asm__("PATHI_selectedId");
extern struct P_6108 D_7610_6108[4] __asm__("PATHI_players");

/**
 * Sets the volume-ramp duration (+0x14) of every path player in use whose group bits overlap @p mask.
 *
 * Does nothing unless the path system is up and idle; clears the selection at the end.
 *
 * @param mask  the path id mask (only the group bits count)
 * @param value  the ramp duration in ticks
 */
void PATH_setRampDuration(int mask, int value) {
    int i;
    if (D_f42C_6108[0] != 0 && D_f430_6108[0] == 0 && f5450_6108(-1) != 0) {
        mask &= 0x0F000000;
        for (i = 0; i < 4; i++) {
            if (D_7610_6108[i].m_b != 0 && (D_7610_6108[i].m_a & mask) && f5450_6108(i & 0xFF) != 0) {
                *(int *)(D_f420_6108[0] + 0x14) = value;
            }
        }
        D_f430_6108[0] = 0;
        D_f420_6108[0] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_setRampCurve);
#ifdef SKIP_ASM
struct P_61E8 { char pad[0x30]; int m_a; int m_b; char pad2[0x928 - 0x38]; };
extern int f5450_61E8(int) __asm__("PATHI_selectPlayer");
extern int D_f420_61E8[] __asm__("PATHI_selectedPlayer");
extern unsigned char D_f42C_61E8[] __asm__("PATHI_initializedFlag");
extern int D_f430_61E8[] __asm__("PATHI_selectedId");
extern struct P_61E8 D_7610_61E8[4] __asm__("PATHI_players");

/**
 * Sets the volume-ramp curve mode (+0x18) of every path player in use whose group bits overlap @p mask.
 *
 * Does nothing unless the path system is up and idle; clears the selection at the end.
 *
 * @param mask  the path id mask (only the group bits count)
 * @param value  the curve mode (1 linear, 2 quadratic, 3 inverse)
 */
void PATH_setRampCurve(int mask, int value) {
    int i;
    if (D_f42C_61E8[0] != 0 && D_f430_61E8[0] == 0 && f5450_61E8(-1) != 0) {
        mask &= 0x0F000000;
        for (i = 0; i < 4; i++) {
            if (D_7610_61E8[i].m_b != 0 && (D_7610_61E8[i].m_a & mask) && f5450_61E8(i & 0xFF) != 0) {
                *(int *)(D_f420_61E8[0] + 0x18) = value;
            }
        }
        D_f430_61E8[0] = 0;
        D_f420_61E8[0] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_setVoiceLevel);
#ifdef SKIP_ASM
/**
 * Sets a path voice's level (+0x4, percent) and, when no fade target is pending (+0xE < 0), applies node volume +0x34
 * times the level / 100 with pathxSND_setVolume.
 *
 * @param channel  the path voice
 * @param volume  the level, 0..100
 */
void PATHI_setVoiceLevel(void *channel, signed char volume) {
    (*(signed char *)((char*)(channel) + 4)) = volume;
    if ((*(signed char *)((char*)(channel) + 0xE)) < 0) {
        pathxSND_setVolume((*(int *)((char*)(channel) + 0x54)), (int) ((*(signed char *)((char*)(channel) + 0x34)) * volume) / 100);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_startVolumeFade);
#ifdef SKIP_ASM
/**
 * Starts a volume fade on a path voice: target +0xE = @p level, +0xD = 0, and pathxSND_fadeVolume fades the monitor to
 * @p level times the voice level (+0x4) / 100 over @p w ms.
 *
 * @param level  the target volume
 * @param w  the fade time in ms
 */
void PATHI_startVolumeFade(char *self, int level, int w) {
    int x;
    self[0xE] = level;
    x = (level * self[4]) / 100;
    self[0xD] = 0;
    pathxSND_fadeVolume(*(int *)(self + 0x54), x, w, 1);
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_setVoiceSendTarget);
#ifdef SKIP_ASM
/**
 * Sets a path voice's effect-send target (+0x16) to @p sendTarget and, when @p rampFlag is not negative, +0x15 to @p rampFlag.
 *
 * @param channel  the path voice
 * @param sendTarget  the send target
 * @param arg2  unused
 * @param rampFlag  the value for +0x15, ignored when negative (PATH_setSendTarget passes the player's +0x18)
 */
void PATHI_setVoiceSendTarget(void *channel, int sendTarget, int arg2, int rampFlag) {
    *(signed char *)((char *)channel + 0x16) = sendTarget;
    if (rampFlag >= 0) {
        *(signed char *)((char *)channel + 0x15) = rampFlag;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_startVolumeRamp);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: the dead `q = a / 0x7F;` (q is never used), which keeps retail's divide-by-zero trap check (`li 0x7F; beqzl; break 7`) after the divide itself is deleted; plain form 38.71%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern int pathxSND_getVolume(int);

/**
 * Starts a volume ramp on a path voice from its current volume to @p targetVol.
 *
 * Stamps the start tick (+0x8 = PATHI_tick), stores @p rampFlag at +0xD, the current volume (pathxSND_getVolume) at +0xC and
 * @p targetVol as the target (+0xE) and node volume (+0x34). PATHI_stepVolumeRamp then steps it.
 *
 * @param targetVol  the target volume
 * @param rampFlag  the ramp flag kept at +0xD
 */
void PATHI_startVolumeRamp(char *self, int targetVol, int rampFlag) {
    int curVol;
    int q;
    *(int *)(self + 8) = PATHI_tick;
    self[0xD] = rampFlag;
    curVol = pathxSND_getVolume(*(int *)(self + 0x54));
    self[0xC] = (int)(float)curVol;
    self[0xE] = targetVol;
    self[0x34] = (int)(float)targetVol;
    q = targetVol / 0x7F;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_startSendRamp);
#ifdef SKIP_ASM
extern int PATHI_tick_63F8[] __asm__("PATHI_tick");

/**
 * Starts an effect-send ramp on a path voice from its current send level (pathxSND_getFxLevel) to @p targetLevel.
 *
 * Stamps the start tick (+0x10), stores @p rampFlag at +0x15, the current level at +0x14 and the target at +0x16;
 * PATHI_stepSendRamp steps it.
 *
 * @param targetLevel  the target send level
 * @param rampFlag  the ramp flag kept at +0x15
 */
void PATHI_startSendRamp(char *self, int targetLevel, int rampFlag) {
    signed char curLevel;
    *(int *)(self + 0x10) = PATHI_tick_63F8[0];
    self[0x15] = rampFlag;
    curLevel = pathxSND_getFxLevel(*(int *)(self + 0x54));
    self[0x16] = targetLevel;
    self[0x14] = curLevel;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_startDryRamp);
#ifdef SKIP_ASM
extern int PATHI_tick_6448[] __asm__("PATHI_tick");

/**
 * Starts a dry-level ramp on a path voice from its current dry level (pathxSND_getDryLevel) to @p targetLevel.
 *
 * Stamps the start tick (+0x18), stores @p rampFlag at +0x1D, the current level at +0x1C and the target at +0x1E;
 * PATHI_stepDryRamp steps it.
 *
 * @param targetLevel  the target dry level
 * @param rampFlag  the ramp flag kept at +0x1D
 */
void PATHI_startDryRamp(char *self, int targetLevel, int rampFlag) {
    signed char curLevel;
    *(int *)(self + 0x18) = PATHI_tick_6448[0];
    self[0x1D] = rampFlag;
    curLevel = pathxSND_getDryLevel(*(int *)(self + 0x54));
    self[0x1E] = targetLevel;
    self[0x1C] = curLevel;
}
#endif
