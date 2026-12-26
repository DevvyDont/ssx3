#include "common.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/real.h"
#include "ealib/system.h"
#include "ealib/threads.h"
#include "ealib/timer.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDREAL_systemtask);
#ifdef SKIP_ASM
// Runs the sound system's per-frame clients (a SYNCTASK body).
int SNDREAL_systemtask(int mode, int late) {
    SNDSYS_service();
    return 0;
}
#endif

// Does nothing; installed as a hook by System_VectorToReal5.
void SNDREAL_abortmsg(void) {
}

//100%
INCLUDE_ASM("ealib/snd/sserver", System_VectorToReal5);
#ifdef SKIP_ASM
// Hooks the EA sound system into the game's frame and timer services.
int System_VectorToReal5(void) {
    sndgs.sso.vec.abortmsg = SNDREAL_abortmsg;
    if (systaskadded[0] == 0) {
        SYNCTASK_add(SNDREAL_systemtask, 0, 1);
        systaskadded[0] = 1;
    }
    REAL_addexit(SNDREAL_exithandler);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYSI_variabletimerservice);
#ifdef SKIP_ASM
// Runs the registered notify callbacks when the change counter has moved.
void SNDSYSI_variabletimerservice(void) {
    SNDTIMERCLIENT *n;
    SNDGLOBALSTATE *sndState = &sndgs;

    if (sndState->updatetick != lastTick) {
        n = sndState->variabletimerclients;
        lastTick = sndState->updatetick;
        if (n != 0) {
            do {
                n->func(n->arg);
                n = n->next;
            } while (n != 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYSI_timerservice);
#ifdef SKIP_ASM
// Catches the 100 Hz sound server up with a timer that runs at the given rate.
void SNDSYSI_timerservice(unsigned timerHertz) {
    unsigned lim;
    if (sndgs.installed != 0) {
        if ((int)timerHertz != (short)sndgs.currenttimerhz) {
            sndgs.currenttimerhz = timerHertz;
            sndgs.audiotick = 0;
            sndgs.servertick = 0;
        }
        sndgs.servertick++;
        lim = sndgs.servertick * 100 / timerHertz;
        while (lim >= sndgs.audiotick) {
            SNDSYSI_100hzserver();
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYSI_100hzserver);
#ifdef SKIP_ASM
// Runs one 100 Hz sound tick: clients, then per-channel modulation, fades and envelopes.
void SNDSYSI_100hzserver(void) {
    int i;
    int dirty;
    struct CHANPUB *channel;
    struct ENVELOPE *envStep;

    sndgs.audiotick++;
    iSNDserve();
    for (i = 0; i < sndgs.numserverclients100hz; i++) {
        sndgs.serverclient100hz[i]();
    }
    for (i = 0; i < sndgs.voicestotal; i++) {
        channel = &sndgs.chan[i];
        if (channel->status != 1 || channel->handle < 0) {
            continue;
        }
        if (channel->ppitchlfo != 0) {
            if (++channel->curpitchlfoentry >= channel->pitchlfolength) {
                channel->curpitchlfoentry = 0;
            }
            channel->detunepitch = 0;
            iSNDcalcpitch(i);
            SNDPLATFORM_setpitch(i);
        }
        dirty = 0;
        if (channel->pvollfo != 0) {
            dirty = 1;
            if (++channel->curvollfoentry >= channel->vollfolength) {
                channel->curvollfoentry = 0;
            }
        }
        if (channel->fadePer100Hz != 0) {
            channel->programmedVol += channel->fadePer100Hz;
            dirty = 1;
            if (channel->fadePer100Hz < 0) {
                if (channel->programmedVol <= channel->fadeTargetVol) {
                    channel->programmedVol = channel->fadeTargetVol;
                    channel->fadePer100Hz = 0;
                }
            } else if (channel->programmedVol >= channel->fadeTargetVol) {
                channel->programmedVol = channel->fadeTargetVol;
                channel->fadePer100Hz = 0;
            }
            if (channel->programmedVol < 0) {
                SNDstop(channel->handle);
                continue;
            }
        }
        channel->envduration--;
        if (channel->envpertick != 0) {
            channel->envvol += channel->envpertick;
            dirty = 1;
        }
        if (channel->envduration == 0) {
            if (++channel->curenvelope >= channel->numenvelopes) {
                SNDstop(channel->handle);
                continue;
            }
            envStep = &channel->paenvelope[channel->curenvelope];
            channel->envduration = envStep->duration;
            if (channel->envduration < 0) {
                channel->envduration = 0x7FFFFFFF;
            }
            channel->envpertick = ((envStep->targetvol << 16) - channel->envvol) / channel->envduration;
        }
        if (dirty) {
            iSNDcalcvol(i);
            if (channel->handle >= 0) {
                SNDDRV_applyVolume(i);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", DefaultMutexLockFn);
#ifdef SKIP_ASM
// Locks the sound system's mutex (default lock function).
void DefaultMutexLockFn(void) {
    SNDI_mutexlock();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", DefaultMutexUnlockFn);
#ifdef SKIP_ASM
// Unlocks the sound system's mutex (default unlock function).
void DefaultMutexUnlockFn(void) {
    SNDI_mutexunlock();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_entercritical);
#ifdef SKIP_ASM
// Enters the sound system's critical section.
void SNDSYS_entercritical(void) {
    gMutexLockFn();
    sndgs.incritical++;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_leavecritical);
#ifdef SKIP_ASM
// Leaves the sound system's critical section.
void SNDSYS_leavecritical(void) {
    sndgs.incritical--;
    gMutexUnlockFn();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_add100hzclient);
#ifdef SKIP_ASM
// Adds a client to the sound system's 100 Hz client list.
void SNDSYS_add100hzclient(void (*client)(void)) {
    if (sndgs.installed != 0) {
        sndgs.serverclient100hz[sndgs.numserverclients100hz] = client;
        sndgs.numserverclients100hz++;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_remove100hzclient);
#ifdef SKIP_ASM
// Removes a client from the sound system's 100 Hz client list.
void SNDSYS_remove100hzclient(void (*client)(void)) {
    int i;
    if (sndgs.installed) {
        SNDSYS_entercritical();
        for (i = 0; i < sndgs.numserverclients100hz; i++) {
            if (sndgs.serverclient100hz[i] == client) {
                sndgs.numserverclients100hz--;
                for (; i < sndgs.numserverclients100hz; i++) {
                    sndgs.serverclient100hz[i] = sndgs.serverclient100hz[i + 1];
                }
                break;
            }
        }
        SNDSYS_leavecritical();
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_adduserdataclient);
#ifdef SKIP_ASM
// Adds a callback to the sound system's user-data client list.
void SNDSYS_adduserdataclient(void (*client)(void *)) {
    if (sndgs.installed != 0) {
        sndgs.userdataclient[sndgs.numuserdataclients] = client;
        sndgs.numuserdataclients++;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_removeuserdataclient);
#ifdef SKIP_ASM
// Removes a callback from the sound system's user-data client list.
void SNDSYS_removeuserdataclient(void (*client)(void*)) {
    int i;
    SNDSYS_entercritical();
    for (i = 0; i < sndgs.numuserdataclients; i++) {
        if (sndgs.userdataclient[i] == client) {
            sndgs.numuserdataclients--;
            if (i < sndgs.numuserdataclients) {
                do {
                    sndgs.userdataclient[i] = sndgs.userdataclient[i + 1];
                    i++;
                } while (i < sndgs.numuserdataclients);
            }
            break;
        }
    }
    SNDSYS_leavecritical();
}
#endif
