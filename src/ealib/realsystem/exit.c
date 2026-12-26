#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/filesys.h"
#include "ealib/real.h"
#include "ealib/system.h"

//100%
INCLUDE_ASM("ealib/realsystem/exit", REAL_restore);
#ifdef SKIP_ASM
/**
 * Runs and clears every registered exit handler.
 *
 * Walks the 64-slot handler table (exitfunctions, filled by REAL_addexit) from the last slot to the first,
 * calling each non-null entry and then clearing its slot. REAL_exit() calls it before trapping.
 */
void REAL_restore(void) {
    int i;
    for (i = 0x3F; i >= 0; i--) {
        void (*fn)(void) = exitfunctions[i];
        if (fn != 0) {
            fn();
        }
        exitfunctions[i] = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/exit", REAL_exit);
#ifdef SKIP_ASM
/**
 * Calls REAL_restore() and then stops at a break trap (code 0xFFFF) instead of returning.
 */
void REAL_exit(void) {
    REAL_restore();
#if EE_INLINE_ASM
    __asm__ volatile("break 0xFFFF");  // PORT: trap
#else
    PlatBreak(0xFFFF);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/exit", REAL_addexit);
#ifdef SKIP_ASM
extern int exitfunctions_4A30[] __asm__("exitfunctions");

/**
 * Registers a routine to run at exit, once.
 *
 * Does nothing when @p exitFunc is already in the 64-entry exit table exitfunctions (the routines REAL_restore runs); otherwise
 * stores it in the first empty slot, and drops it silently when the table is full. The timer setup TIMER_init
 * registers its teardown TIMER_restore here; the sound library (System_VectorToReal5) registers one too.
 *
 * @param exitFunc  the routine to call at exit
 */
void REAL_addexit(int exitFunc) {
    int i;
    for (i = 0; i < 0x40; i++) {
        if (exitfunctions_4A30[i] == exitFunc) return;
    }
    i = 0;
    while (i < 0x40) {
        if (exitfunctions_4A30[i] == 0) {
            exitfunctions_4A30[i] = exitFunc;
            break;
        }
        i++;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/exit", REAL_removeexit);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Removes a routine from the exit table.
 *
 * Clears the first slot of the 64-entry table exitfunctions (the routines REAL_restore runs) that holds @p exitFunc; does nothing
 * when it isn't there. The counterpart of REAL_addexit. Nothing in the build calls it.
 *
 * @param exitFunc  the routine to remove
 */
void REAL_removeexit(void (*exitFunc)(void)) {
    int i;
    for (i = 0; i < 0x40; i++) {
        if (exitfunctions[i] == exitFunc) {
            exitfunctions[i] = 0;
            break;
        }
    }
}
#endif
