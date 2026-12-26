#include "common.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/system.h"
#include "ealib/threads.h"
#include "ealib/timer.h"

#ifdef SKIP_ASM
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDREAL_systemtask);
#ifdef SKIP_ASM
/**
 * Runs the sound system's per-frame clients (a SYNCTASK body).
 *
 * Calls SNDSYS_service, which runs the client callbacks at the sound driver state sndgs +0x19C while the system is
 * started. System_VectorToReal5 registers it with SYNCTASK_add.
 *
 * @return 0
 */
int SNDREAL_systemtask(void) {
    SNDSYS_service();
    return 0;
}
#endif

/**
 * Does nothing; installed as a hook by System_VectorToReal5.
 *
 * System_VectorToReal5 stores it in D_0050A9B0, the function word at +0x08 of the options tail.
 */
void SNDREAL_abortmsg(void) {
}

//100%
INCLUDE_ASM("ealib/snd/sserver", System_VectorToReal5);
#ifdef SKIP_ASM
extern void SYNCTASK_add_5478(void *, int, int) __asm__("SYNCTASK_add");
extern void REAL_addexit_5478(void *) __asm__("REAL_addexit");

/**
 * Hooks the EA sound system into the game's frame and timer services.
 *
 * Stores SNDREAL_abortmsg in the options-tail hook sndgs.sso.vec.abortmsg, registers SNDREAL_systemtask once as a
 * SYNCTASK (SYNCTASK_add with 0, 1; systaskadded remembers it) and passes SNDREAL_exithandler to REAL_addexit. Called
 * by cPS2SoundManager::Init.
 *
 * @return 0
 */
int System_VectorToReal5(void) {
    sndgs.sso.vec.abortmsg = SNDREAL_abortmsg;
    if (systaskadded[0] == 0) {
        SYNCTASK_add_5478(SNDREAL_systemtask, 0, 1);
        systaskadded[0] = 1;
    }
    REAL_addexit_5478(SNDREAL_exithandler);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYSI_variabletimerservice);
#ifdef SKIP_ASM
/**
 * Runs the registered notify callbacks when the change counter has moved.
 *
 * Compares the counter sndgs.updatetick with the copy in lastTick; when they differ it updates the copy and calls
 * every node of sndgs.variabletimerclients as func(arg). Called by SNDDRV_thread.
 */
void SNDSYSI_variabletimerservice(void) {
    SNDTIMERCLIENT *n;
    SNDGLOBALSTATE *sndState = &sndgs;

    if (sndState->updatetick != lastTick[0]) {
        n = sndState->variabletimerclients;
        lastTick[0] = sndState->updatetick;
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
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Catches the 100 Hz sound server up with a timer that runs at the given rate.
 *
 * While started: a new rate resets the call count (+0x330) and the tick (+0x180); each call adds one and runs
 * SNDSYSI_100hzserver until the tick passes calls * 100 / rate. Called by SNDDRV_thread.
 *
 * @param timerHertz  the calling timer's rate in Hz
 */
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
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Runs one 100 Hz sound tick: clients, then per-channel modulation, fades and envelopes.
 *
 * Increments the tick (+0x180), calls iSNDserve and each 100 Hz client (+0x184, count +0x177). For every active
 * channel (+0x1F0, 0x8C bytes each, state +0x69 == 1): steps the +0x7C/+0x78 tables (iSNDcalcpitch, SNDPLATFORM_setpitch),
 * moves the volume fade (+0x38 toward +0x34 by +0x30; a fade below 0 stops the voice with SNDstop), the pitch
 * slide (+0x40 by +0x3C), and when the envelope step count (+0x44) runs out advances to the next envelope step (+0x6C,
 * count +0x5C; past the end stops the voice). Changed channels are recomputed with func_003BA7B0 and SNDDRV_applyVolume.
 */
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
            func_003BA7B0(i);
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
/**
 * Locks the sound system's mutex (default lock function).
 *
 * Calls SNDI_mutexlock. gMutexLockFn holds it as the lock function that SNDSYS_entercritical calls.
 */
void DefaultMutexLockFn(void) {
    SNDI_mutexlock();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", DefaultMutexUnlockFn);
#ifdef SKIP_ASM
/**
 * Unlocks the sound system's mutex (default unlock function).
 *
 * Calls SNDI_mutexunlock. gMutexUnlockFn holds it as the unlock function that SNDSYS_leavecritical calls.
 */
void DefaultMutexUnlockFn(void) {
    SNDI_mutexunlock();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_entercritical);
#ifdef SKIP_ASM
extern volatile char sndgs_58A0[] __asm__("sndgs");
/**
 * Enters the sound system's critical section.
 *
 * Calls the lock function in gMutexLockFn (DefaultMutexLockFn by default) and increments the lock depth (the sound driver
 * state sndgs +0x176). Paired with SNDSYS_leavecritical around every access to shared sound state, including the movie
 * player's audio calls.
 */
void SNDSYS_entercritical(void) {
    gMutexLockFn[0]();
    sndgs_58A0[0x176]++;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_leavecritical);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern void (*gMutexUnlockFn_58D8[])(void) __asm__("gMutexUnlockFn");

/**
 * Leaves the sound system's critical section.
 *
 * Decrements the lock depth (the sound driver state sndgs +0x176) and calls the unlock function in gMutexUnlockFn
 * (DefaultMutexUnlockFn by default).
 */
void SNDSYS_leavecritical(void) {
    sndgs.incritical--;
    gMutexUnlockFn_58D8[0]();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sserver", SNDSYS_add100hzclient);
#ifdef SKIP_ASM
/**
 * Adds a client to the sound system's 100 Hz client list.
 *
 * Only while started; appends to the sound driver state sndgs +0x184 and increments the count (+0x177) without a
 * bound check. SNDSYSI_100hzserver calls each client every tick. Used by cMonitor_MONITOR_BeginMonitoring__FPv, SNDmidiinit
 * and pathxSND_init.
 *
 * @param client  the client function
 */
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
struct S_5948 { char pad[0x174]; char on; char p1; char p2; signed char n; char pad2[12]; int arr[8]; };

extern struct S_5948 D_a8e8_5948 __asm__("sndgs");
/**
 * Removes a client from the sound system's 100 Hz client list.
 *
 * Only while started, inside the critical section; shifts the later entries down. Used by cMonitor__cMonitor,
 * SNDmidirestore and pathxSND_shutdown.
 *
 * @param client  the client function
 */
void SNDSYS_remove100hzclient(int client) {
    int i;
    if (D_a8e8_5948.on) {
        SNDSYS_entercritical();
        for (i = 0; i < D_a8e8_5948.n; i++) {
            if (D_a8e8_5948.arr[i] == client) {
                D_a8e8_5948.n--;
                for (; i < D_a8e8_5948.n; i++) D_a8e8_5948.arr[i] = D_a8e8_5948.arr[i + 1];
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
/**
 * Adds a callback to the sound system's user-data client list.
 *
 * Only while started; appends to the sound driver state sndgs +0x1C8 (count +0x179, room for 4) without a bound
 * check. The clients get user-data event records from SNDBANKI_userdatacallback and the stream parser SNDSTRMI_parseheader.
 * cSSXAudio_cSSXAudio registers cSSXAudio_HandleUserChunk with it.
 *
 * @param client  the callback, called with an event record
 */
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
struct G_5A60 { char pad[0x179]; signed char cnt; char pad2[0x4E]; void (*list[1])(void*); };

extern struct G_5A60 sndgs_5A60[] __asm__("sndgs");
/**
 * Removes a callback from the sound system's user-data client list.
 *
 * Inside the critical section; shifts the later entries down. cSSXAudio__cSSXAudio removes cSSXAudio_HandleUserChunk with it.
 *
 * @param client  the callback
 */
void SNDSYS_removeuserdataclient(void (*client)(void*)) {
    int i;
    SNDSYS_entercritical();
    for (i = 0; i < sndgs_5A60[0].cnt; i++) {
        if (sndgs_5A60[0].list[i] == client) {
            sndgs_5A60[0].cnt--;
            if (i < sndgs_5A60[0].cnt) {
                do {
                    sndgs_5A60[0].list[i] = sndgs_5A60[0].list[i + 1];
                    i++;
                } while (i < sndgs_5A60[0].cnt);
            }
            break;
        }
    }
    SNDSYS_leavecritical();
}
#endif
