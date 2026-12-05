// Host platform layer: function seams at link time (online rollback's sound seam, notes/online/ROLLBACK.md §6). The
// host link wraps chosen game functions (i386 cdecl; tools/port/host_build.py, --wrap) so that, once a seam is
// installed, every call asks a decision function first: run the function as usual, run it with its result reported,
// or return a given result without running it. Not installed, a call costs one test and a jump. Host builds only.
#ifndef HOST_PLAT_SEAM_H
#define HOST_PLAT_SEAM_H

#ifdef __cplusplus
extern "C" {
#endif

/** A seamed call's result: the integer registers, and the x87 top when the function returned a float. */
typedef struct sPlatSeamResult {
    unsigned int eax, edx;
    unsigned char st0[10];          ///< the 80-bit x87 value (exact), when hasFloat
    unsigned char pad[2];
    int hasFloat;
} sPlatSeamResult;

enum {
    kPlatSeamRun = 0,               ///< run the function, nothing reported
    kPlatSeamReport = 1,            ///< run it; the done callback gets its result
    kPlatSeamReplay = 2,            ///< do not run it: return the result the decide callback filled in
};

/**
 * Decides a call on the main EE thread (on other threads every call runs).
 * @param id     the function's index in the installed list
 * @param args   the call's arguments on the stack (cdecl: the first at args[0])
 * @param depth  reported calls in progress on the main thread (a call made from inside another seamed call: >= 1)
 * @param replay receives the result to return (kPlatSeamReplay)
 * @return kPlatSeamRun, kPlatSeamReport or kPlatSeamReplay
 */
typedef int (*tPlatSeamDecide)(int id, const unsigned int* args, int depth, sPlatSeamResult* replay);
/** A reported call returned (main EE thread): @p id, its result. */
typedef void (*tPlatSeamDone)(int id, const sPlatSeamResult* result);

#ifdef _WIN32
#define PLAT_SEAM_PREFIX "_"
#else
#define PLAT_SEAM_PREFIX ""
#endif

/**
 * The --wrap stub of seamed function @p sym, index @p i (top-level assembly, i386): straight to the function
 * (__real_sym) while no seam is installed, else through PlatSeamEntry.
 */
#define PLAT_SEAM_WRAPPER(i, sym)                                                                                    \
    __asm__(".text\n.globl " PLAT_SEAM_PREFIX "__wrap_" #sym "\n" PLAT_SEAM_PREFIX "__wrap_" #sym ":\n"             \
            "  cmpl $0, " PLAT_SEAM_PREFIX "gPlatSeamOn\n  je " PLAT_SEAM_PREFIX "__real_" #sym "\n"                   \
            "  pushl $" #i "\n  jmp " PLAT_SEAM_PREFIX "PlatSeamEntry\n");

/**
 * Installs the seam: from now on the wrapped functions' calls are decided.
 * @param funcs  the functions (their __real_ names), in the stubs' index order
 * @param n      how many
 * @param decide the decision for each main-thread call
 * @param done   the report of each kPlatSeamReport call
 * @return @p n
 */
int PlatSeamInstall(void* const* funcs, int n, tPlatSeamDecide decide, tPlatSeamDone done);

/** Seamed calls in progress on the calling thread (0 outside any); the presentation pool reads it. */
int PlatSeamDepth(void);

#ifdef __cplusplus
}
#endif

#endif // HOST_PLAT_SEAM_H
