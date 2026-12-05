// Host platform layer: function seams at link time (seam.h; notes/online/ROLLBACK.md §6). Host builds only.
//
// tools/port/host_build.py links each seamed function with --wrap: every call goes to its __wrap_ stub
// (PLAT_SEAM_WRAPPER), which jumps straight to the function (__real_) while no seam is installed. Installed, the stub
// pushes the function's index and jumps to PlatSeamEntry (below), which asks the decide callback (main EE thread) and
// then:
//  - run: jumps to the function (the caller's return address untouched);
//  - report: saves the caller's return address, puts PlatSeamAfter in its place and jumps to the function.
//    PlatSeamAfter takes the result (eax, edx, and the x87 top when it holds a value: fxam), hands it to the done
//    callback and returns to the caller with the same registers;
//  - replay: returns the decided result at once (cdecl: the caller pops its arguments).
// Functions that return a structure through a hidden pointer pop it themselves (`ret $4`): the list must not hold
// them (a replay could not pop it). Other threads' outermost calls are reported to nobody: they only count for
// PlatSeamDepth.
#include "seam.h"
#include "hostlog.h"

#include <string.h>

#include "eekernel.h"

enum { kMaxSeams = 1024, kMaxDepth = 16 };

// read by PlatSeamEntry / PlatSeamAfter (global names: the assembly below refers to them)
int gPlatSeamOn;                            // a seam is installed (the stubs' first test)
void* gPlatSeamThunk[kMaxSeams];            // each seamed function (its __real_ name)
unsigned int gPlatSeamEax, gPlatSeamEdx;    // a replayed or reported result
unsigned char gPlatSeamSt0[12];             // its x87 value (10 bytes)
int gPlatSeamFloat;                         // the x87 value is there

static tPlatSeamDecide sDecide;
static tPlatSeamDone sDone;
static __thread int sDepth;                 // reported calls in progress on this thread
static __thread unsigned int sRet[kMaxDepth];   // their callers' return addresses
static __thread int sId[kMaxDepth];         // their seams; -1: not reported to the done callback (not main)
static int sCount;

#define SEAM_SYM(x) PLAT_SEAM_PREFIX #x

// [esp] = the seam's index, [esp + 4] = the caller's return address, [esp + 8] = the first argument. The C calls run on
// a 16-byte aligned stack.
__asm__(".text\n"
        ".globl " SEAM_SYM(PlatSeamEntry) "\n"
        SEAM_SYM(PlatSeamEntry) ":\n"
        "  pushl %ebp\n"
        "  movl %esp, %ebp\n"
        "  andl $-16, %esp\n"
        "  subl $8, %esp\n"
        "  leal 12(%ebp), %eax\n"
        "  pushl %eax\n"
        "  pushl 4(%ebp)\n"
        "  call " SEAM_SYM(PlatSeamDecideC) "\n"
        "  movl 4(%ebp), %ecx\n"
        "  movl %ebp, %esp\n"
        "  popl %ebp\n"
        "  addl $4, %esp\n"
        "  cmpl $2, %eax\n"
        "  je 2f\n"
        "  cmpl $1, %eax\n"
        "  jne 1f\n"
        "  movl $" SEAM_SYM(PlatSeamAfter) ", (%esp)\n"
        "1:\n"
        "  jmp *" SEAM_SYM(gPlatSeamThunk) "(,%ecx,4)\n"
        "2:\n"
        "  cmpl $0, " SEAM_SYM(gPlatSeamFloat) "\n"
        "  je 3f\n"
        "  fldt " SEAM_SYM(gPlatSeamSt0) "\n"
        "3:\n"
        "  movl " SEAM_SYM(gPlatSeamEax) ", %eax\n"
        "  movl " SEAM_SYM(gPlatSeamEdx) ", %edx\n"
        "  ret\n"
        // a reported call returned: esp = its first argument; eax / edx / st0 hold the result
        ".globl " SEAM_SYM(PlatSeamAfter) "\n"
        SEAM_SYM(PlatSeamAfter) ":\n"
        "  subl $4, %esp\n"
        "  pushl %edx\n"
        "  pushl %eax\n"
        "  fxam\n"
        "  fnstsw %ax\n"
        "  andl $0x4500, %eax\n"
        "  xorl %edx, %edx\n"
        "  cmpl $0x4100, %eax\n"
        "  je 4f\n"
        "  fstpt " SEAM_SYM(gPlatSeamSt0) "\n"
        "  movl $1, %edx\n"
        "4:\n"
        "  movl %esp, %ecx\n"
        "  pushl %ebp\n"
        "  movl %esp, %ebp\n"
        "  andl $-16, %esp\n"
        "  subl $8, %esp\n"
        "  pushl %edx\n"
        "  pushl %ecx\n"
        "  call " SEAM_SYM(PlatSeamDoneC) "\n"
        "  movl %ebp, %esp\n"
        "  popl %ebp\n"
        "  cmpl $0, " SEAM_SYM(gPlatSeamFloat) "\n"
        "  je 5f\n"
        "  fldt " SEAM_SYM(gPlatSeamSt0) "\n"
        "5:\n"
        "  popl %eax\n"
        "  popl %edx\n"
        "  ret\n");

void PlatSeamEntry(void);
void PlatSeamAfter(void);

/**
 * PlatSeamEntry's decision: the callback's on the main EE thread. On another thread an outermost call is reported to
 * nobody (it only counts for PlatSeamDepth), a nested one runs.
 */
int PlatSeamDecideC(int id, const unsigned int* args)
{
    sPlatSeamResult r;
    int mode = kPlatSeamReport, main = HostEeThreadSelf() == 1;
    memset(&r, 0, sizeof r);
    if (main)
        mode = sDecide(id, args, sDepth, &r);
    else if (sDepth > 0)
        mode = kPlatSeamRun;
    if (mode == kPlatSeamReport) {
        if (sDepth == kMaxDepth)
            return kPlatSeamRun;
        sRet[sDepth] = args[-1];
        sId[sDepth++] = main ? id : -1;
    } else if (mode == kPlatSeamReplay) {
        gPlatSeamEax = r.eax;
        gPlatSeamEdx = r.edx;
        memcpy(gPlatSeamSt0, r.st0, 10);
        gPlatSeamFloat = r.hasFloat;
    }
    return mode;
}

/** PlatSeamAfter's report: @p regs = {eax, edx, the slot for the caller's return address}; @p hasFloat: st0 saved. */
void PlatSeamDoneC(unsigned int* regs, int hasFloat)
{
    sPlatSeamResult r;
    sDepth--;
    regs[2] = sRet[sDepth];
    memset(&r, 0, sizeof r);
    r.eax = regs[0];
    r.edx = regs[1];
    r.hasFloat = hasFloat;
    if (hasFloat)
        memcpy(r.st0, gPlatSeamSt0, 10);
    if (sId[sDepth] >= 0)
        sDone(sId[sDepth], &r);
    gPlatSeamFloat = hasFloat;              // (the callback may not have run a seamed call: the value is still ours)
    if (hasFloat)
        memcpy(gPlatSeamSt0, r.st0, 10);
}

int PlatSeamDepth(void)
{
    return sDepth;
}

int PlatSeamInstall(void* const* funcs, int n, tPlatSeamDecide decide, tPlatSeamDone done)
{
    if (n > kMaxSeams || gPlatSeamOn)
        HostFatal("seam", "PlatSeamInstall: %d functions (at most %d, once)", n, kMaxSeams);
    memcpy(gPlatSeamThunk, funcs, (unsigned int)n * sizeof *funcs);
    sDecide = decide;
    sDone = done;
    sCount = n;
    gPlatSeamOn = 1;
    HostLog("seam", "%d functions seamed", n);
    return n;
}
