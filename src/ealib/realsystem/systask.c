#include "common.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "ealib/printstr.h"
#include "ealib/timer.h"

#ifdef SKIP_ASM
extern volatile int TIMER_ticks;
int TIMER_gettick(void);
#endif

//100%
INCLUDE_ASM("ealib/realsystem/systask", SYNCTASK_init);
#ifdef SKIP_ASM
extern char systemtasksubs_57D0[] __asm__("systemtasksubs");
void MEM_fill_57D0(char *, int, int) __asm__("MEM_fill");
/**
 * Clears the synchronous task table.
 *
 * Zeroes all 16 entries (256 bytes) of systemtasksubs, the tasks SYNCTASK_run() calls.
 */
void SYNCTASK_init(void) {
    MEM_fill_57D0(systemtasksubs_57D0, 0, 0x100);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/systask", SYNCTASK_add);
#ifdef SKIP_ASM
struct T_STA { int fn; int mode; int due; int fC; };
extern struct T_STA systemtasksubs_STA[16] __asm__("systemtasksubs");
extern volatile int libticks_STA __asm__("libticks");

void SYNCTASK_add_impl(int fn, int mode, int delay) __asm__("SYNCTASK_add");
/**
 * Schedules a function in the synchronous task table, or reschedules it if it is already there.
 *
 * Reuses the function's existing slot, otherwise takes a free one; a full table drops the request. A reentrant
 * call skips one free slot per nesting level, probably so nested adds don't pick the same slot. @p mode becomes
 * the period between runs, with -1 mapped to 0 and 0 mapped to 1.
 *
 * @param fn     task function, called as fn(arg, lateness) by SYNCTASK_run()
 * @param mode   period in library ticks (-1 means 0, 0 means 1)
 * @param delay  ticks from now until the first run
 */
void SYNCTASK_add_impl(int fn, int mode, int delay) {
    int i;
    int idx;
    int skip;

    idx = -1;
    if (mode == -1) {
        mode = 0;
    } else if (mode == 0) {
        mode = 1;
    }
    skip = reentry++;
    for (i = 0; i < 16; i++) {
        if (systemtasksubs_STA[i].fn == fn) {
            idx = i;
        } else if (systemtasksubs_STA[i].fn == 0 && idx == -1) {
            if (skip != 0) {
                skip--;
            } else {
                idx = i;
            }
        }
    }
    if (idx != -1) {
        systemtasksubs_STA[idx].fn = fn;
        systemtasksubs_STA[idx].mode = mode;
        systemtasksubs_STA[idx].due = libticks_STA + delay;
        systemtasksubs_STA[idx].fC = 0;
    }
    reentry--;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/systask", SYNCTASK_del);
#ifdef SKIP_ASM
typedef struct { int fn; int b; int c; int d; } STsk_5924;
extern STsk_5924 systemtasksubs_ED98[] __asm__("systemtasksubs");

/**
 * Removes a function from the synchronous task table.
 *
 * Clears the first of the 16 slots whose function is @p taskFunc; does nothing if none is.
 *
 * @param taskFunc  task function to remove
 */
void SYNCTASK_del(int taskFunc) {
    int i = 0;

    while (i < 16 && systemtasksubs_ED98[i].fn != taskFunc) i++;
    if (i < 16 && systemtasksubs_ED98[i].fn == taskFunc) systemtasksubs_ED98[i].fn = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/systask", SYNCTASK_run);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sSyncTask {                  /* 16 bytes, systemtasksubs[16]: a task SYNCTASK_run calls when it is due */
    int (*func)(int, int);
    int rate;                        /* period */
    int next;                        /* due time (libticks) */
    int exec;                        /* running */
};
extern struct sSyncTask systemtasksubs[16];

/**
 * Runs every synchronous task that is due.
 *
 * Records the current library tick in SYNCTASK_runTick. Each task whose due time has passed and that isn't
 * already running is marked running, called with (@p mode, ticks late), and rescheduled one period after now.
 *
 * @param mode  value passed to every task
 * @return the OR of the results of the tasks that ran
 */
int SYNCTASK_run(int mode) {
    int i;
    int result = 0;

    SYNCTASK_runTick = libticks_STA;
    for (i = 0; i < 16; i++) {
        int (*fn)(int, int) = systemtasksubs[i].func;
        if (fn != 0 && libticks_STA >= systemtasksubs[i].next && systemtasksubs[i].exec == 0) {
            systemtasksubs[i].exec = 1;
            result |= fn(mode, libticks_STA - systemtasksubs[i].next);
            systemtasksubs[i].exec = 0;
            systemtasksubs[i].next = libticks_STA + systemtasksubs[i].rate;
        }
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/systask", abortablewait);
#ifdef SKIP_ASM
/**
 * Runs the sync tasks for up to a number of ticks or until one reports something.
 *
 * Calls SYNCTASK_run(0) repeatedly while the tick counter (TIMER_gettick) is below the start plus @p ticks and the last
 * result was 0. Nothing in the build calls it.
 *
 * @param ticks  the time limit in ticks
 * @return the last SYNCTASK_run result (0 when the time ran out first)
 */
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
