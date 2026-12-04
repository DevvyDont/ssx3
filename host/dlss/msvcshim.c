// ssx3_dlss.exe (round D2, notes/port/AA.md): the Microsoft C / C++ runtime entries that NVIDIA's NGX static library
// (nvsdk_ngx_s.lib, built with MSVC) refers to and the mingw-w64 runtime does not have. Never compiled by the PS2
// build, nor into the game. host_build.py also hands the linker empty LIBCMT / OLDNAMES / libcpmt archives for the
// library's /DEFAULTLIB directives (everything else it needs is in the UCRT and kernel32 / advapi32 / user32).
//
// - operator new / delete (MSVC's mangled names): malloc / free; std::_Xbad_alloc / _Xlength_error abort.
// - C++ exceptions: NGX's library throws none on its paths here; _CxxThrowException aborts. The frame handlers are
//   reached only while an exception unwinds through NGX's frames: they let it pass (continue the search).
// - /GS: __security_cookie (MSVC's default x64 value; a check only compares it) and __security_check_cookie.
// - Thread-safe statics (_Init_thread_*): one critical section around each first initialisation.
// - _fltused: the marker MSVC objects reference when they use floating point.
#include <stdlib.h>
#include <windows.h>

void* MsvcNew(size_t n) __asm__("??2@YAPEAX_K@Z");
void MsvcDelete(void* p) __asm__("??3@YAXPEAX@Z");
void MsvcXBadAlloc(void) __asm__("?_Xbad_alloc@std@@YAXXZ");
void MsvcXLengthError(const char* what) __asm__("?_Xlength_error@std@@YAXPEBD@Z");
void _CxxThrowException(void* object, void* type);
EXCEPTION_DISPOSITION __CxxFrameHandler3(void* record, void* frame, void* context, void* dispatch);
EXCEPTION_DISPOSITION __GSHandlerCheck(void* record, void* frame, void* context, void* dispatch);
EXCEPTION_DISPOSITION __GSHandlerCheck_EH(void* record, void* frame, void* context, void* dispatch);
void __security_check_cookie(unsigned long long cookie);
void _Init_thread_header(int* once);
void _Init_thread_footer(int* once);

void* MsvcNew(size_t n)
{
    void* p = malloc(n ? n : 1);
    if (!p)
        abort();
    return p;
}

void MsvcDelete(void* p)
{
    free(p);
}

void MsvcXBadAlloc(void)
{
    abort();
}

void MsvcXLengthError(const char* what)
{
    (void)what;
    abort();
}

void _CxxThrowException(void* object, void* type)
{
    (void)object, (void)type;
    abort();
}

EXCEPTION_DISPOSITION __CxxFrameHandler3(void* record, void* frame, void* context, void* dispatch)
{
    (void)record, (void)frame, (void)context, (void)dispatch;
    return ExceptionContinueSearch;
}

EXCEPTION_DISPOSITION __GSHandlerCheck(void* record, void* frame, void* context, void* dispatch)
{
    (void)record, (void)frame, (void)context, (void)dispatch;
    return ExceptionContinueSearch;
}

EXCEPTION_DISPOSITION __GSHandlerCheck_EH(void* record, void* frame, void* context, void* dispatch)
{
    (void)record, (void)frame, (void)context, (void)dispatch;
    return ExceptionContinueSearch;
}

unsigned long long __security_cookie = 0x00002B992DDFA232ULL;

void __security_check_cookie(unsigned long long cookie)
{
    if (cookie != __security_cookie)
        abort();
}

int _fltused = 0x9875;
int _Init_thread_epoch = 0;
static INIT_ONCE sInitOnce = INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION sInitLock;

static BOOL CALLBACK InitLock(PINIT_ONCE once, PVOID param, PVOID* context)
{
    (void)once, (void)param, (void)context;
    InitializeCriticalSection(&sInitLock);
    return TRUE;
}

/** Before a function-local static's first initialisation: *once 0 = not yet (this thread does it, holding the lock),
 *  else done. */
void _Init_thread_header(int* once)
{
    InitOnceExecuteOnce(&sInitOnce, InitLock, 0, 0);
    EnterCriticalSection(&sInitLock);
    if (*once == 0)
        *once = -1;                     // this thread initialises; _Init_thread_footer unlocks
    else
        LeaveCriticalSection(&sInitLock);
}

void _Init_thread_footer(int* once)
{
    *once = ++_Init_thread_epoch;
    LeaveCriticalSection(&sInitLock);
}
