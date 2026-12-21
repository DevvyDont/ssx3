// Host platform layer, Windows only: starting a child process inside a job (round DF; docs/port/WIN32.md, "Child
// processes").
//
// The game starts one child, in development builds only: the DLSS helper (ssx3_dlss.exe, host/gfx/dlssbridge.cpp).
// Round TPC moved the Track Packs converter to the SSX3+ launcher and round AV2 (docs/port/ANTIVIRUS.md) the
// thumbnails' run (`ssx3.exe --thumbs-run`); a release ships no DLSS helper (round AV), so a release build compiles
// nothing here and imports no CreateProcessW or *ProcThreadAttribute*. The child lives in a job object of the game's
// with JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE, so the game's end (a crash included) ends it. Until round DF each child was
// created suspended (CREATE_SUSPENDED), put in its job with AssignProcessToJobObject and resumed (ResumeThread): the
// order a job given after creation needs, and also the shape antivirus heuristics associate with process hollowing (a
// child created suspended, then resumed). The job is now given at creation (PROC_THREAD_ATTRIBUTE_JOB_LIST, Windows
// 10 and later; the game needs Windows 10): the child is in it from its first instruction, so nothing is suspended or
// resumed, and the kill-on-close and the job's limits hold as before.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/); on Linux and in a Windows release
// (SSX3_RELEASE_BUILD) it is empty.
#if defined(_WIN32) && !defined(SSX3_RELEASE_BUILD)

#include "winchild.h"

#include <stdlib.h>

// winbase.h defines it from _WIN32_WINNT 0x0A00 only (the build's default is 0x0601): its value, attribute 13
#ifndef PROC_THREAD_ATTRIBUTE_JOB_LIST
#define PROC_THREAD_ATTRIBUTE_JOB_LIST ProcThreadAttributeValue(13, FALSE, TRUE, FALSE)
#endif

int PlatWinStartChild(const wchar_t* exe, wchar_t* cmd, DWORD flags, void* env, const STARTUPINFOW* si, HANDLE job,
                      const HANDLE* inherit, int ninherit, PROCESS_INFORMATION* pi)
{
    int nattr = (job ? 1 : 0) + (ninherit > 0 ? 1 : 0);
    SIZE_T size = 0;
    LPPROC_THREAD_ATTRIBUTE_LIST attrs = 0;
    STARTUPINFOEXW six;
    int ok = 1;
    DWORD err = 0;

    ZeroMemory(&six, sizeof six);
    six.StartupInfo = *si;
    six.StartupInfo.cb = sizeof six;
    ZeroMemory(pi, sizeof *pi);
    if (nattr) {
        InitializeProcThreadAttributeList(0, (DWORD)nattr, 0, &size);
        attrs = (LPPROC_THREAD_ATTRIBUTE_LIST)malloc(size);
        ok = attrs && InitializeProcThreadAttributeList(attrs, (DWORD)nattr, 0, &size);
        if (!ok) {
            free(attrs);
            attrs = 0;
        }
        // the attribute list keeps pointers to the values: inherit's array and the job handle live past the call
        ok = ok && (ninherit <= 0 || UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                                               (PVOID)inherit, ninherit * sizeof(HANDLE), 0, 0));
        ok = ok && (!job || UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_JOB_LIST, &job, sizeof job, 0,
                                                      0));
        six.lpAttributeList = attrs;
    }
    ok = ok && CreateProcessW(exe, cmd, 0, 0, ninherit > 0, flags | EXTENDED_STARTUPINFO_PRESENT, env, 0,
                              &six.StartupInfo, pi);
    if (!ok)
        err = GetLastError();
    if (attrs) {
        DeleteProcThreadAttributeList(attrs);
        free(attrs);
    }
    if (!ok)
        SetLastError(err ? err : ERROR_INVALID_PARAMETER);
    return ok;
}

#endif
