#include "common.h"
#include "ealib/pathi.h"
#include "ealib/pathlib.h"

// Pathfinder's levels: a voice's volume, effect send and dry level, set or ramped. Matched in part in peak3project's
// (github.com/peak3project/ssx3) and candidtheartist's (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_setLevel);
#ifdef SKIP_ASM
static inline unsigned int has(unsigned int a, unsigned int b) {
    return a & b;
}

// Sets the level of the voices of a mask, 0..100 percent; -1 is all of them, and those that open later too.
void PATH_setLevel(unsigned int mask, signed char val) {
    int i, j;

    if (PATHI_initializedFlag == 0) return;
    if (PATHI_selectedId != 0) return;
    if (PATHI_selectPlayer(-1) == 0) return;
    if (val > 100) val = 100;
    if (val < 0) val = 0;
    if (mask == 0xFFFFFFFF) PATHI_masterLevel = val;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int id;
        if (PATHI_players[i].file == 0) continue;
        id = PATHI_players[i].id;
        if (has(PATHID_CLASS(id), mask) == 0) continue;
        if (has(PATHID_GROUP(id), mask) == 0) continue;
        if (PATHI_selectPlayer(i) == 0) continue;
        for (j = 0; j < kPATH_MAXVOICES; j++) {
            PATHVOICE *pathVoice = PATHI_selectedPlayer->voices[j];
            if (pathVoice != 0 && (((mask >> j) ^ 1) & 1) == 0) {
                PATHI_setVoiceLevel(pathVoice, val);
            }
        }
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_fadeVolume);
#ifdef SKIP_ASM
void PATH_fadeVolume(unsigned int mask, int targetVol, int fadeMs) {
    int i, j;

    if (PATHI_initializedFlag == 0) return;
    if (PATHI_selectedId != 0) return;
    if (PATHI_selectPlayer(-1) == 0) return;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int id;
        if (PATHI_players[i].file == 0) continue;
        id = PATHI_players[i].id;
        if (has(PATHID_CLASS(id), mask) == 0) continue;
        if (has(PATHID_GROUP(id), mask) == 0) continue;
        if (PATHI_selectPlayer(i) == 0) continue;
        for (j = 0; j < kPATH_MAXVOICES; j++) {
            PATHVOICE *pathVoice = PATHI_selectedPlayer->voices[j];
            if (pathVoice != 0 && (((mask >> j) ^ 1) & 1) == 0) {
                PATHI_startVolumeFade(pathVoice, targetVol, fadeMs, PATHI_selectedPlayer->volumeramp.curve);
            }
        }
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_setSendTarget);
#ifdef SKIP_ASM
// EA's slip: the ramp has no start, neither time nor level.
void PATH_setSendTarget(unsigned int mask, int sendTarget, int b) {
    int i, j;

    if (PATHI_initializedFlag == 0) return;
    if (PATHI_selectedId != 0) return;
    if (PATHI_selectPlayer(-1) == 0) return;
    for (i = 0; i < kPATH_MAXPLAYERS; i++) {
        unsigned int id;
        if (PATHI_players[i].file == 0) continue;
        id = PATHI_players[i].id;
        if (has(PATHID_CLASS(id), mask) == 0) continue;
        if (has(PATHID_GROUP(id), mask) == 0) continue;
        if (PATHI_selectPlayer(i) == 0) continue;
        for (j = 0; j < kPATH_MAXVOICES; j++) {
            PATHVOICE *pathVoice = PATHI_selectedPlayer->voices[j];
            if (pathVoice != 0 && (((mask >> j) ^ 1) & 1) == 0) {
                PATHI_setVoiceSendTarget(pathVoice, sendTarget, b, PATHI_selectedPlayer->volumeramp.curve);
            }
        }
    }
    PATHI_selectedId = 0;
    PATHI_selectedPlayer = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_settleFades);
#ifdef SKIP_ASM
// Ends the fades of the selected player's voices in a mask that have reached their target. A voice that faded to
// nothing stops; one that did not fade gets its node's volume.
void PATHI_settleFades(unsigned int mask) {
    int i;

    for (i = 0; i < kPATH_MAXVOICES; i++) {
        PATHVOICE *pathVoice = PATHI_selectedPlayer->voices[i];
        if (pathVoice != 0 && !(((mask >> i) ^ 1) & 1) && pathVoice->node >= 0) {
            int nodeVol = pathVoice->nodevolume * pathVoice->level / 100;
            signed char fadeTarget = pathVoice->volumeramp.to;
            if (fadeTarget >= 0) {
                int scaledTarget = fadeTarget * pathVoice->level / 100;
                if (scaledTarget == pathxSND_getVolume(pathVoice->player)) {
                    if (pathVoice->volumeramp.to == 0) {
                        pathxSND_stop(pathVoice->player);
                        pathVoice->node = -1;
                    } else {
                        goto setVolume;
                    }
                    goto clear;
                }
            } else {
setVolume:
                if (nodeVol >= 0) {
                    pathxSND_setVolume(pathVoice->player, nodeVol);
                }
clear:
                pathVoice->volumeramp.to = -1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_stepVolumeRamp);
#ifdef SKIP_ASM
// Where a ramp stands. These lines are the same in all three functions; as one function they do not match.
#define RAMPCURVE()                       \
    switch (sel) {                        \
    case 1:                               \
        curve = 1.0f - elapsed;           \
        break;                            \
    case 2:                               \
        curve = 1.0f - elapsed * elapsed; \
        break;                            \
    case 3:                               \
        curve = 1.0f / elapsed / 25.0f;   \
        break;                            \
    }

typedef struct RAMPSTATE {
    unsigned curve : 7;
    int up : 1;
    unsigned unk : 8;
    unsigned duration : 16;
} RAMPSTATE;

// Sets a voice's volume along its ramp. At the end it is the node's volume, which is then forgotten.
void PATHI_stepVolumeRamp(PATHVOICE *pathVoice) {
    RAMPSTATE ramp;
    float curve = -1.0f;
    float diff;
    float elapsed;
    float lowLevel;
    int up;
    int none;
    unsigned sel;

    diff = (float)pathVoice->volumeramp.to - (float)pathVoice->volumeramp.from;
    ramp.duration = PATHI_selectedPlayer->volumeramp.duration;
    ramp.curve = PATHI_selectedPlayer->volumeramp.curve;
    up = 1;
    if (diff < 0.0f) {
        up = 0;
    }
    ramp.up = up;
    elapsed = (float)(unsigned)(PATHI_tick - pathVoice->volumeramp.start) / (float)ramp.duration;
    if (elapsed >= 1.0f) {
        pathxSND_setVolume(pathVoice->player, pathVoice->nodevolume);
        none = -1;
        pathVoice->volumeramp.from = none;
        sel = none;
        pathVoice->volumeramp.active = pathVoice->volumeramp.to = sel;
        pathVoice->volumeramp.start = 0;
        pathVoice->nodevolume = sel;
        return;
    }
    if (ramp.up) {
        elapsed = 1.0f - elapsed;
    }
    sel = ramp.curve;
    RAMPCURVE()
    lowLevel = pathVoice->volumeramp.from;
    if (pathVoice->volumeramp.to < pathVoice->volumeramp.from) {
        lowLevel = pathVoice->volumeramp.to;
    }
    if (diff < 0.0f) {
        diff = -diff;
    }
    if (curve >= 0.0f && curve <= 1.0f) {
        curve = lowLevel + diff * curve;
        pathxSND_setVolume(pathVoice->player, (int)curve);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_stepSendRamp);
#ifdef SKIP_ASM
void PATHI_stepSendRamp(PATHVOICE *pathVoice) {
    RAMPSTATE ramp;
    float curve = -1.0f;
    float diff;
    float elapsed;
    float lowLevel;
    int up;
    int none;
    unsigned sel;

    diff = (float)pathVoice->fxramp.to - (float)pathVoice->fxramp.from;
    ramp.duration = PATHI_selectedPlayer->fxramp.duration;
    ramp.curve = PATHI_selectedPlayer->fxramp.curve;
    up = 1;
    if (diff < 0.0f) {
        up = 0;
    }
    ramp.up = up;
    elapsed = (float)(unsigned)(PATHI_tick - pathVoice->fxramp.start) / (float)ramp.duration;
    if (elapsed >= 1.0f) {
        pathxSND_setFxLevel(pathVoice->player, 0, pathVoice->fxramp.to);
        none = -1;
        pathVoice->fxramp.from = none;
        pathVoice->fxramp.active = pathVoice->fxramp.to = none;
        pathVoice->fxramp.start = 0;
        return;
    }
    if (ramp.up) {
        elapsed = 1.0f - elapsed;
    }
    sel = ramp.curve;
    RAMPCURVE()
    lowLevel = pathVoice->fxramp.from;
    if (pathVoice->fxramp.to < pathVoice->fxramp.from) {
        lowLevel = pathVoice->fxramp.to;
    }
    if (diff < 0.0f) {
        diff = -diff;
    }
    if (curve >= 0.0f && curve <= 1.0f) {
        curve = lowLevel + diff * curve;
        pathxSND_setFxLevel(pathVoice->player, 0, (int)curve);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_stepDryRamp);
#ifdef SKIP_ASM
void PATHI_stepDryRamp(PATHVOICE *pathVoice) {
    RAMPSTATE ramp;
    float curve = -1.0f;
    float diff;
    float elapsed;
    float lowLevel;
    int up;
    int none;
    unsigned sel;

    diff = (float)pathVoice->dryramp.to - (float)pathVoice->dryramp.from;
    ramp.duration = PATHI_selectedPlayer->dryramp.duration;
    ramp.curve = PATHI_selectedPlayer->dryramp.curve;
    up = 1;
    if (diff < 0.0f) {
        up = 0;
    }
    ramp.up = up;
    elapsed = (float)(unsigned)(PATHI_tick - pathVoice->dryramp.start) / (float)ramp.duration;
    if (elapsed >= 1.0f) {
        pathxSND_setDryLevel(pathVoice->player, pathVoice->dryramp.to);
        none = -1;
        pathVoice->dryramp.from = none;
        pathVoice->dryramp.active = pathVoice->dryramp.to = none;
        pathVoice->dryramp.start = 0;
        return;
    }
    if (ramp.up) {
        elapsed = 1.0f - elapsed;
    }
    sel = ramp.curve;
    RAMPCURVE()
    lowLevel = pathVoice->dryramp.from;
    if (pathVoice->dryramp.to < pathVoice->dryramp.from) {
        lowLevel = pathVoice->dryramp.to;
    }
    if (diff < 0.0f) {
        diff = -diff;
    }
    if (curve >= 0.0f && curve <= 1.0f) {
        curve = lowLevel + diff * curve;
        pathxSND_setDryLevel(pathVoice->player, (int)curve);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_setRampDuration);
#ifdef SKIP_ASM
// Milliseconds, for the volume ramps of a group's players.
void PATH_setRampDuration(int mask, int duration) {
    int i;

    if (PATHI_initializedFlag != 0 && PATHI_selectedId == 0 && PATHI_selectPlayer(-1) != 0) {
        mask &= 0x0F000000;
        for (i = 0; i < kPATH_MAXPLAYERS; i++) {
            if (PATHI_players[i].file != 0 && (PATHI_players[i].id & mask) && PATHI_selectPlayer(i & 0xFF) != 0) {
                PATHI_selectedPlayer->volumeramp.duration = duration;
            }
        }
        PATHI_selectedId = 0;
        PATHI_selectedPlayer = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATH_setRampCurve);
#ifdef SKIP_ASM
void PATH_setRampCurve(int mask, int curve) {
    int i;

    if (PATHI_initializedFlag != 0 && PATHI_selectedId == 0 && PATHI_selectPlayer(-1) != 0) {
        mask &= 0x0F000000;
        for (i = 0; i < kPATH_MAXPLAYERS; i++) {
            if (PATHI_players[i].file != 0 && (PATHI_players[i].id & mask) && PATHI_selectPlayer(i & 0xFF) != 0) {
                PATHI_selectedPlayer->volumeramp.curve = curve;
            }
        }
        PATHI_selectedId = 0;
        PATHI_selectedPlayer = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_setVoiceLevel);
#ifdef SKIP_ASM
void PATHI_setVoiceLevel(PATHVOICE *pathVoice, signed char level) {
    pathVoice->level = level;
    if (pathVoice->volumeramp.to < 0) {
        pathxSND_setVolume(pathVoice->player, pathVoice->nodevolume * level / 100);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_startVolumeFade);
#ifdef SKIP_ASM
// Lets the driver fade a voice.
void PATHI_startVolumeFade(PATHVOICE *pathVoice, int level, int fadeMs, int curve) {
    int volume;

    pathVoice->volumeramp.to = level;
    volume = (level * pathVoice->level) / 100;
    pathVoice->volumeramp.active = 0;
    pathxSND_fadeVolume(pathVoice->player, volume, fadeMs, 1);
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_setVoiceSendTarget);
#ifdef SKIP_ASM
void PATHI_setVoiceSendTarget(PATHVOICE *pathVoice, int sendTarget, int unused, int rampFlag) {
    pathVoice->fxramp.to = sendTarget;
    if (rampFlag >= 0) {
        pathVoice->fxramp.active = rampFlag;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_startVolumeRamp);
#ifdef SKIP_ASM
// Starts a ramp from the volume a voice has now, which PATHI_stepVolumeRamp takes on.
// FAKEMATCH: the dead `q = a / 0x7F;` (q is never used), which keeps retail's divide-by-zero trap check (`li 0x7F;
// beqzl; break 7`) after the divide itself is deleted; plain form 38.71%.
void PATHI_startVolumeRamp(PATHVOICE *pathVoice, int targetVol, int rampFlag) {
    int curVol;
    int q;

    pathVoice->volumeramp.start = PATHI_tick;
    pathVoice->volumeramp.active = rampFlag;
    curVol = pathxSND_getVolume(pathVoice->player);
    pathVoice->volumeramp.from = (int)(float)curVol;
    pathVoice->volumeramp.to = targetVol;
    pathVoice->nodevolume = (int)(float)targetVol;
    q = targetVol / 0x7F;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_startSendRamp);
#ifdef SKIP_ASM
void PATHI_startSendRamp(PATHVOICE *pathVoice, int targetLevel, int rampFlag) {
    signed char curLevel;

    pathVoice->fxramp.start = PATHI_tick;
    pathVoice->fxramp.active = rampFlag;
    curLevel = pathxSND_getFxLevel(pathVoice->player);
    pathVoice->fxramp.to = targetLevel;
    pathVoice->fxramp.from = curLevel;
}
#endif

//100%
INCLUDE_ASM("ealib/path/pathfade", PATHI_startDryRamp);
#ifdef SKIP_ASM
void PATHI_startDryRamp(PATHVOICE *pathVoice, int targetLevel, int rampFlag) {
    signed char curLevel;

    pathVoice->dryramp.start = PATHI_tick;
    pathVoice->dryramp.active = rampFlag;
    curLevel = pathxSND_getDryLevel(pathVoice->player);
    pathVoice->dryramp.to = targetLevel;
    pathVoice->dryramp.from = curLevel;
}
#endif
