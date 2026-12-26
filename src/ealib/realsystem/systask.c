#include "common.h"
#include "ealib/file.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "ealib/printstr.h"
#include "ealib/timer.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realsystem/systask", SYNCTASK_init);
#ifdef SKIP_ASM
// Clears the synchronous task table.
void SYNCTASK_init(void) {
    MEM_fill(systemtasksubs, 0, sizeof(systemtasksubs));
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/systask", SYNCTASK_add);
#ifdef SKIP_ASM
extern volatile int libticks;

// Has a function called every period ticks, or changes when it is. period 0: every tick; -1: at every call of
// SYNCTASK_run.
void SYNCTASK_add(int (*fn)(int, int), int period, int delay) {
    int i;
    int idx;
    int skip;

    idx = -1;
    if (period == -1) {
        period = 0;
    } else if (period == 0) {
        period = 1;
    }
    skip = reentry++;
    for (i = 0; i < 16; i++) {
        if (systemtasksubs[i].fn == fn) {
            idx = i;
        } else if (systemtasksubs[i].fn == 0 && idx == -1) {
            if (skip != 0) {
                skip--;
            } else {
                idx = i;
            }
        }
    }
    if (idx != -1) {
        systemtasksubs[idx].fn = fn;
        systemtasksubs[idx].period = period;
        systemtasksubs[idx].due = libticks + delay;
        systemtasksubs[idx].running = 0;
    }
    reentry--;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/systask", SYNCTASK_del);
#ifdef SKIP_ASM
// Removes a function from the synchronous task table.
void SYNCTASK_del(int (*fn)(int, int)) {
    int i = 0;

    while (i < 16 && systemtasksubs[i].fn != fn) i++;
    if (i < 16 && systemtasksubs[i].fn == fn) systemtasksubs[i].fn = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/systask", SYNCTASK_run);
#ifdef SKIP_ASM
// Runs every synchronous task that is due.
int SYNCTASK_run(int mode) {
    int i;
    int result = 0;

    SYNCTASK_runTick = libticks;
    for (i = 0; i < 16; i++) {
        int (*fn)(int, int) = systemtasksubs[i].fn;
        if (fn != 0 && libticks >= systemtasksubs[i].due && systemtasksubs[i].running == 0) {
            systemtasksubs[i].running = 1;
            result |= fn(mode, libticks - systemtasksubs[i].due);
            systemtasksubs[i].running = 0;
            systemtasksubs[i].due = libticks + systemtasksubs[i].period;
        }
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/systask", abortablewait);
#ifdef SKIP_ASM
// Runs the sync tasks for up to a number of ticks or until one reports something. Nothing calls it.
int abortablewait(int ticks) {
    int deadline;
    int result;

    result = 0;
    deadline = TIMER_gettick() + ticks;
    while (TIMER_gettick() < deadline && result == 0) {
        result = SYNCTASK_run(0);
    }
    return result;
}
#endif
