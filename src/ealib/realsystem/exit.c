#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/filesys.h"
#include "ealib/real.h"
#include "ealib/system.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realsystem/exit", REAL_restore);
#ifdef SKIP_ASM
// Runs and clears every registered exit handler.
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
// Calls REAL_restore() and then stops at a break trap (code 0xFFFF) instead of returning.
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
// Registers a routine to run at exit, once.
void REAL_addexit(void (*exitFunc)(void)) {
    int i;
    for (i = 0; i < 0x40; i++) {
        if (exitfunctions[i] == exitFunc) return;
    }
    i = 0;
    while (i < 0x40) {
        if (exitfunctions[i] == 0) {
            exitfunctions[i] = exitFunc;
            break;
        }
        i++;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/exit", REAL_removeexit);
#ifdef SKIP_ASM
// Removes a routine from the exit table. Nothing calls it.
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
