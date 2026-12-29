// Host platform layer, Windows only: process setup and the crash report (docs/port/WIN32.md).
//
// The Linux host reports crashes with an LD_PRELOAD handler (BOOT.md, scratch boot/segv3.so); Windows has no
// preload, so the image reports its own: an unhandled exception (a development build's hwmap.c watch declined it) prints
// the exception, the registers and an EBP-chain backtrace of the return addresses inside the image to stderr, then
// the trap counts, and the process ends with the exception's code. Symbolize the addresses with
// `llvm-symbolizer --obj=ssx3_host.exe` (DWARF in the image). No error dialogs: the run is headless.
// Round C2: the report names the build (round VS: its version and id, hostlog.h HostBuildLabel / HostBuildRev) and
// the executable's path, and a minidump (dbghelp's MiniDumpWriteDump: every thread's stack and registers, the memory
// their stacks point at, the modules) and a copy of the report go next to the executable, named after it:
// <exe name>.crash-<date>-<time>.dmp and .txt (SSX3_CRASH_DIR: another folder). play.sh names each build's .exe by
// its version and commit and keeps the ones with a crash beside them, so a report and its dump always have their
// executable: `llvm-symbolizer --obj=<that exe> ADDR`, or `lldb <that exe> --core <dump>` (llvm-mingw's lldb: the
// stacks with source lines and locals). Round AV3 (docs/port/ANTIVIRUS.md 8): a release writes the text report only
// (no MiniDumpWriteDump, no dbghelp import: credential dumpers write minidumps with it); the report lists the process's
// modules (base, size, path) as the dump did, and stays readable with releases/<id>/symbols (OPS.md). Development
// builds keep the minidump.
//
// Also: 1 ms timer resolution for the EE kernel's sleeps (the default 15.6 ms tick would stretch the vblank waits),
// and a sampling profiler for stalls (the Linux scratch prof.so's twin): SSX3_PROF=START,SECONDS samples every thread
// of the process each millisecond from START for SECONDS (SuspendThread + GetThreadContext: EIP and two EBP frames
// in the image), then prints the 20 commonest stacks per thread to stderr. And entry breakpoints for tracing:
// SSX3_BREAK=ADDR[,ADDR...] (hex, from llvm-nm) puts an int3 on each address and logs each hit (the first 40 per
// address) with the return address and the first four stack words (cdecl: `this` first); a vectored handler steps
// over the original byte and re-arms it. SSX3_PEEK=ADDR adds the eight words at ADDR to each hit's line. Round DF:
// the profiler and the tracer are development aids: a release (host_build.py --build-id, SSX3_RELEASE_BUILD) leaves
// them out, and dbghelp.dll is linked (it was loaded at start-up: LoadLibrary with GetProcAddress weighs with
// antivirus heuristics; docs/port/WIN32.md, "Imports").
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/); on Linux it is empty.
#ifdef _WIN32

#include "hostlog.h"
#include "logfile.h"
#include "hwmap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <timeapi.h>
#include <tlhelp32.h>
#include <psapi.h>
#ifndef SSX3_RELEASE_BUILD
#include <dbghelp.h>
#endif

#if _WIN32_WINNT < 0x0602   // round AV: declared from Windows 8's _WIN32_WINNT (the build's default is 0x0601)
WINBASEAPI WINBOOL WINAPI SetProcessInformation(HANDLE, PROCESS_INFORMATION_CLASS, LPVOID, DWORD);
#endif

static unsigned int gImageLo, gImageHi;     // the image's .text

static char gExePath[MAX_PATH];             // this executable
static char gDumpBase[MAX_PATH];            // the dump's path without the "-<date>-<time>.dmp" suffix
static char gCrashBase[MAX_PATH + 32];      // this crash's: gDumpBase-<date>-<time> (OnCrash)
static HANDLE gReport = INVALID_HANDLE_VALUE;   // the report's copy (OnCrash)

/** Writes @p s to stderr and the report's copy, scrubbed as the log file is (round HD: logfile.h PlatLogScrub). */
static void Say(const char* s)
{
    static char clean[2048];
    DWORD n;
    int len = PlatLogScrub(s, clean, (int)sizeof clean);
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), clean, (DWORD)len, &n, NULL);
    if (gReport != INVALID_HANDLE_VALUE)
        WriteFile(gReport, clean, (DWORD)len, &n, NULL);
}

/** Round HD: the log's last lines (logfile.h, scrubbed) at the end of the report's copy (not on stderr again). */
static void ReportTail(void)
{
    static char tail[200 * 258];
    DWORD n;
    const char* head = "[crash] the log's last lines (logfile.h; the user's folder and the disc's path removed):\n";
    int len;
    if (gReport == INVALID_HANDLE_VALUE)
        return;
    len = PlatLogFileTail(tail, (int)sizeof tail);
    if (!len) {
        head = "[crash] no log lines kept (no log file this run: stderr was not a console, or SSX3_LOG_FILE=0)\n";
    }
    WriteFile(gReport, head, (DWORD)strlen(head), &n, NULL);
    WriteFile(gReport, tail, (DWORD)len, &n, NULL);
}

static int InImage(unsigned int a)
{
    return a >= gImageLo && a < gImageHi;
}

static int Readable(unsigned int a)
{
    MEMORY_BASIC_INFORMATION mi;
    return a && VirtualQuery((void*)(unsigned long)a, &mi, sizeof mi) && mi.State == MEM_COMMIT &&
           !(mi.Protect & (PAGE_NOACCESS | PAGE_GUARD));
}

/** Names this crash's files (gCrashBase: gDumpBase + the local time) and opens the report's copy (gReport). */
static void OpenReport(void)
{
    SYSTEMTIME st;
    char path[MAX_PATH + 40];

    if (!gDumpBase[0])
        return;
    GetLocalTime(&st);
    snprintf(gCrashBase, sizeof gCrashBase, "%s-%04u%02u%02u-%02u%02u%02u", gDumpBase, st.wYear, st.wMonth, st.wDay,
             st.wHour, st.wMinute, st.wSecond);
    snprintf(path, sizeof path, "%s.txt", gCrashBase);
    gReport = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

/** Round AV3: the process's modules in the report (each one's base, size and path, scrubbed): what the minidump
 *  listed. */
static void ReportModules(void)
{
    static HMODULE mods[512];
    char line[MAX_PATH + 64], path[MAX_PATH], shown[MAX_PATH + 16];
    DWORD need = 0, n, i;

    if (!K32EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &need))
        return;
    n = need / sizeof mods[0];
    if (n > sizeof mods / sizeof mods[0])
        n = sizeof mods / sizeof mods[0];
    Say("[crash] modules (base, size, path):\n");
    for (i = 0; i < n; i++) {
        unsigned int b = (unsigned int)(unsigned long)mods[i], size = 0;
        if (Readable(b) && Readable(b + 0x3C)) {
            unsigned int pe = b + (unsigned int)((IMAGE_DOS_HEADER*)(unsigned long)b)->e_lfanew;
            IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(unsigned long)pe;
            if (Readable((unsigned int)(unsigned long)nt))
                size = nt->OptionalHeader.SizeOfImage;
        }
        if (!GetModuleFileNameA(mods[i], path, sizeof path))
            snprintf(path, sizeof path, "?");
        PlatLogScrub(path, shown, (int)sizeof shown);     // the user's folder as %USERPROFILE%, as the log's lines
        snprintf(line, sizeof line, "[crash]   %08X %08X %s\n", b, size, shown);
        Say(line);
    }
}

#ifndef SSX3_RELEASE_BUILD
/** Writes the crash's minidump (gCrashBase.dmp) and names it in the report (development builds: round AV3). */
static void WriteDump(EXCEPTION_POINTERS* ep)
{
    MINIDUMP_EXCEPTION_INFORMATION mei;
    char path[MAX_PATH + 40];
    HANDLE f;
    BOOL ok;

    if (!gCrashBase[0]) {
        Say("[crash] no minidump: no folder for it\n");
        return;
    }
    snprintf(path, sizeof path, "%s.dmp", gCrashBase);
    f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        snprintf(path, sizeof path, "[crash] no minidump: cannot create the file (error %lu)\n",
                 (unsigned long)GetLastError());
        Say(path);
        return;
    }
    mei.ThreadId = GetCurrentThreadId();
    mei.ExceptionPointers = ep;
    mei.ClientPointers = FALSE;
    // the stacks and what they point at; not the image's data (the game's data from the disc) or the whole arena
    ok = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), f, (MINIDUMP_TYPE)(MiniDumpNormal |
                    MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules),
                    &mei, NULL, NULL);
    CloseHandle(f);
    Say(ok ? "[crash] minidump: " : "[crash] minidump failed: ");
    Say(path);
    Say("\n");
}
#endif


/** At start-up: the report's (and a development build's dump's) folder and name (dbghelp.dll is linked in development
 *  builds: round DF; round AV3). */
static void DumpSetup(void)
{
    const char* dir = getenv("SSX3_CRASH_DIR");
    const char* name;
    char* dot;

    if (!GetModuleFileNameA(NULL, gExePath, sizeof gExePath) || GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
        gExePath[0] = 0;
        return;
    }
    name = strrchr(gExePath, '\\');
    name = name ? name + 1 : gExePath;
    if (dir && *dir)
        snprintf(gDumpBase, sizeof gDumpBase, "%s\\%s", dir, name);
    else
        snprintf(gDumpBase, sizeof gDumpBase, "%s", gExePath);
    dot = strrchr(gDumpBase, '.');
    if (dot && !strchr(dot, '\\'))
        *dot = 0;                   // "ssx3_host-<commit>-<sum>" + ".crash-<date>-<time>.dmp"
    strncat(gDumpBase, ".crash", sizeof gDumpBase - strlen(gDumpBase) - 1);
}

static LONG WINAPI OnCrash(EXCEPTION_POINTERS* ep)
{
    EXCEPTION_RECORD* er = ep->ExceptionRecord;
    CONTEXT* cx = ep->ContextRecord;
    char line[160], what[160];
    unsigned int fp = (unsigned int)cx->Ebp, sp = (unsigned int)cx->Esp;
    int n;

    OpenReport();

    snprintf(line, sizeof line, "[crash] exception 0x%08lX at 0x%08lX", (unsigned long)er->ExceptionCode,
             (unsigned long)cx->Eip);
    Say(line);
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
        snprintf(line, sizeof line, " (%s 0x%08lX)", er->ExceptionInformation[0] == 1 ? "write" :
                 er->ExceptionInformation[0] == 8 ? "execute" : "read", (unsigned long)er->ExceptionInformation[1]);
        Say(line);
        if (HwDescribe((unsigned int)er->ExceptionInformation[1], what, (int)sizeof what)) {
            Say(": ");
            Say(what);
        }
    }
    snprintf(line, sizeof line, "\n[crash] eax %08lX ebx %08lX ecx %08lX edx %08lX esi %08lX edi %08lX ebp %08lX "
             "esp %08lX\n[crash] backtrace (EBP chain):", (unsigned long)cx->Eax, (unsigned long)cx->Ebx,
             (unsigned long)cx->Ecx, (unsigned long)cx->Edx, (unsigned long)cx->Esi, (unsigned long)cx->Edi,
             (unsigned long)cx->Ebp, (unsigned long)cx->Esp);
    Say(line);
    snprintf(line, sizeof line, " 0x%08lX", (unsigned long)cx->Eip);
    Say(line);
    for (n = 0; n < 48 && Readable(fp) && Readable(fp + 4); n++) {
        unsigned int ret = ((unsigned int*)(unsigned long)fp)[1], next = ((unsigned int*)(unsigned long)fp)[0];
        if (!InImage(ret))
            break;
        snprintf(line, sizeof line, " 0x%08X", ret);
        Say(line);
        if (next <= fp)
            break;
        fp = next;
    }
    Say("\n[crash] image return addresses on the stack:");
    for (n = 0; n < 256 && Readable(sp); n++, sp += 4) {
        unsigned int w = *(unsigned int*)(unsigned long)sp;
        if (InImage(w)) {
            snprintf(line, sizeof line, " 0x%08X", w);
            Say(line);
        }
    }
    snprintf(line, sizeof line, "\n[crash] build: %s, build id %s, ", HostBuildLabel(), HostBuildRev());
    Say(line);
    Say(gExePath);
    Say("\n");
    ReportModules();
    HwDumpCounts();
#ifndef SSX3_RELEASE_BUILD
    WriteDump(ep);
#endif
    ReportTail();
    if (gReport != INVALID_HANDLE_VALUE) {
        CloseHandle(gReport);
        gReport = INVALID_HANDLE_VALUE;
    }
    PlatLogFileDrain();             // round HD: the report's lines into the log file before the process ends
    return EXCEPTION_EXECUTE_HANDLER;
}

/**
 * Round H3: a heap corruption (STATUS_HEAP_CORRUPTION, 0xC0000374) is raised by the heap and then ends the process
 * as a fail-fast: the unhandled-exception filter never sees it. A vectored handler (first in line) does: the same
 * report and minidump as OnCrash, then the heap's own termination goes on.
 */
static LONG WINAPI OnHeapCorruption(EXCEPTION_POINTERS* ep)
{
    if (ep->ExceptionRecord->ExceptionCode != 0xC0000374u)
        return EXCEPTION_CONTINUE_SEARCH;
    Say("[crash] the heap reports a corruption (0xC0000374): the report and dump, then the heap's termination\n");
    OnCrash(ep);
    return EXCEPTION_CONTINUE_SEARCH;
}

#ifndef SSX3_RELEASE_BUILD
// The development aids (SSX3_PROF, SSX3_BREAK): never in a release (round DF; docs/port/WIN32.md, "Imports"). The
// profiler enumerates the threads, suspends each and reads its context; the tracer writes int3 into the code and
// flushes the instruction cache: neither is needed to play, and both read as injection to antivirus heuristics.
#define PROF_SLOTS 4096

typedef struct ProfRow {
    unsigned int tid, pc[3], n;
} ProfRow;

static ProfRow gProf[PROF_SLOTS];

static void ProfAdd(unsigned int tid, const unsigned int* pc)
{
    unsigned int h = (tid * 31u + pc[0] * 7u + pc[1] * 3u + pc[2]) % PROF_SLOTS, k;
    for (k = 0; k < PROF_SLOTS; k++, h = (h + 1) % PROF_SLOTS) {
        ProfRow* r = &gProf[h];
        if (!r->n) {
            r->tid = tid;
            memcpy(r->pc, pc, sizeof r->pc);
        }
        if (r->tid == tid && !memcmp(r->pc, pc, sizeof r->pc)) {
            r->n++;
            return;
        }
    }
}

static void ProfSample(DWORD self)
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 te;
    te.dwSize = sizeof te;
    if (snap == INVALID_HANDLE_VALUE)
        return;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        HANDLE th;
        CONTEXT cx;
        unsigned int pc[3] = { 0, 0, 0 }, fp;
        int i;
        if (te.th32OwnerProcessID != GetCurrentProcessId() || te.th32ThreadID == self)
            continue;
        th = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, te.th32ThreadID);
        if (!th)
            continue;
        if (SuspendThread(th) != (DWORD)-1) {
            cx.ContextFlags = CONTEXT_CONTROL;
            if (GetThreadContext(th, &cx)) {
                pc[0] = (unsigned int)cx.Eip;
                fp = (unsigned int)cx.Ebp;
                for (i = 1; i < 3 && Readable(fp) && Readable(fp + 4); i++) {
                    pc[i] = ((unsigned int*)(unsigned long)fp)[1];
                    fp = ((unsigned int*)(unsigned long)fp)[0];
                }
                ProfAdd(te.th32ThreadID, pc);
            }
            ResumeThread(th);
        }
        CloseHandle(th);
    }
    CloseHandle(snap);
}

static int ProfCmp(const void* a, const void* b)
{
    const ProfRow* x = a;
    const ProfRow* y = b;
    return x->tid != y->tid ? (x->tid < y->tid ? -1 : 1) : (int)y->n - (int)x->n;
}

static DWORD WINAPI ProfThread(void* arg)
{
    const char* spec = arg;
    unsigned int start = (unsigned int)atoi(spec), secs = 5, i, shown = 0, last = 0;
    const char* c = strchr(spec, ',');
    char line[160];
    DWORD self = GetCurrentThreadId(), until;
    if (c)
        secs = (unsigned int)atoi(c + 1);
    Sleep(start * 1000);
    until = GetTickCount() + secs * 1000;
    while ((int)(until - GetTickCount()) > 0) {
        ProfSample(self);
        Sleep(1);
    }
    qsort(gProf, PROF_SLOTS, sizeof gProf[0], ProfCmp);
    Say("[prof] samples per thread and stack (EIP < caller < caller):\n");
    for (i = 0; i < PROF_SLOTS; i++) {
        if (!gProf[i].n)
            continue;
        if (gProf[i].tid != last) {
            last = gProf[i].tid;
            shown = 0;
        }
        if (shown++ >= 20)
            continue;
        snprintf(line, sizeof line, "[prof] tid %5u %6u  0x%08X < 0x%08X < 0x%08X\n", gProf[i].tid, gProf[i].n,
                 gProf[i].pc[0], gProf[i].pc[1], gProf[i].pc[2]);
        Say(line);
    }
    return 0;
}

#define MAX_BREAKS 16

typedef struct Break {
    unsigned char* at;
    unsigned char orig;
    unsigned int hits;
} Break;

static Break gBreaks[MAX_BREAKS];
static int gNumBreaks;
static __thread Break* tRearm;      // the breakpoint this thread is stepping over
static unsigned int gPeek;          // SSX3_PEEK

static void Poke(unsigned char* at, unsigned char v)
{
    DWORD old;
    VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &old);
    *at = v;
    VirtualProtect(at, 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 1);
}

static LONG WINAPI OnBreak(EXCEPTION_POINTERS* ep)
{
    CONTEXT* cx = ep->ContextRecord;
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    int i;
    if (code == EXCEPTION_SINGLE_STEP && tRearm) {
        Poke(tRearm->at, 0xCC);
        tRearm = NULL;
        cx->EFlags &= ~0x100u;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code != EXCEPTION_BREAKPOINT)
        return EXCEPTION_CONTINUE_SEARCH;
    for (i = 0; i < gNumBreaks; i++) {
        Break* b = &gBreaks[i];
        if ((unsigned long)b->at != cx->Eip)
            continue;
        if (b->hits++ < 40) {
            const unsigned int* sp = (const unsigned int*)(unsigned long)cx->Esp;
            char line[160];
            snprintf(line, sizeof line, "[bp] 0x%08lX hit %u from 0x%08X: %08X %08X %08X %08X\n",
                     (unsigned long)cx->Eip, b->hits, sp[0], sp[1], sp[2], sp[3], sp[4]);
            Say(line);
            if (gPeek && Readable(gPeek)) {
                const unsigned int* w = (const unsigned int*)(unsigned long)gPeek;
                snprintf(line, sizeof line, "[bp]   at 0x%08X: %08X %08X %08X %08X %08X %08X %08X %08X\n", gPeek,
                         w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
                Say(line);
            }
        }
        Poke(b->at, b->orig);
        tRearm = b;
        cx->EFlags |= 0x100u;       // trap flag: one instruction, then OnBreak re-arms
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void SetBreaks(const char* list)
{
    while (*list && gNumBreaks < MAX_BREAKS) {
        char* end;
        unsigned long a = strtoul(list, &end, 16);
        if (end == list)
            break;
        if (InImage((unsigned int)a)) {
            gBreaks[gNumBreaks].at = (unsigned char*)a;
            gBreaks[gNumBreaks].orig = *(unsigned char*)a;
            Poke((unsigned char*)a, 0xCC);
            gNumBreaks++;
        }
        list = *end == ',' ? end + 1 : end;
    }
    if (getenv("SSX3_PEEK"))
        gPeek = (unsigned int)strtoul(getenv("SSX3_PEEK"), NULL, 16);
    if (gNumBreaks)
        AddVectoredExceptionHandler(1, OnBreak);
}
#endif /* SSX3_RELEASE_BUILD */

__attribute__((constructor(101))) static void WinSetup(void)
{
    unsigned char* base = (unsigned char*)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    gImageLo = (unsigned int)(unsigned long)base + nt->OptionalHeader.BaseOfCode;
    gImageHi = gImageLo + nt->OptionalHeader.SizeOfCode;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    // round AV2 (docs/port/ANTIVIRUS.md 3): a release is a GUI program, whose C runtime would show an assertion's or a
    // runtime error's message in a message box; on stderr (the log) instead, as in a console program
    _set_error_mode(_OUT_TO_STDERR);
    DumpSetup();
    SetUnhandledExceptionFilter(OnCrash);
    AddVectoredExceptionHandler(1, OnHeapCorruption);
    timeBeginPeriod(1);
    {
        // round F1: Windows 11 drops the 1 ms timer resolution of a process with no visible window (SSX3_HIDDEN, a
        // minimized or occluded one): the kernel's vblank waits then round to 15.6 ms, so the 59.94 Hz tick comes in
        // 15.6 / 31.2 ms steps. Keep the resolution asked for.
        PROCESS_POWER_THROTTLING_STATE pt;
        memset(&pt, 0, sizeof pt);
        pt.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
        pt.ControlMask = PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;
        pt.StateMask = 0;
        // round AV: called directly (Windows 8 and later; the game needs Windows 10), no GetProcAddress
        SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &pt, sizeof pt);
    }
#ifndef SSX3_RELEASE_BUILD
    if (getenv("SSX3_BREAK"))
        SetBreaks(getenv("SSX3_BREAK"));
    if (getenv("SSX3_PROF"))
        CloseHandle(CreateThread(NULL, 0, ProfThread, (void*)getenv("SSX3_PROF"), 0, NULL));
#else
    if (getenv("SSX3_BREAK") || getenv("SSX3_PROF"))
        Say("[crash] SSX3_PROF / SSX3_BREAK: development builds only (tools/pc/host_build.py without --build-id)\n");
#endif
}

#else
typedef int HostWinCrashUnused;     // Linux: nothing here
#endif
