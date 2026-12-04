// Host platform layer: the boot log (hostlog.h), the build's name and the hit-array guard's report. Never compiled
// by the PS2 build.
#include "hostlog.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef SSX3_BUILD_REV
#define SSX3_BUILD_REV "unknown"    // compiled outside tools/port/host_build.py
#endif

const char* HostBuildRev(void)
{
    return SSX3_BUILD_REV;
}

void HostLog(const char* module, const char* fmt, ...)
{
    static int quiet = -1;
    va_list ap;

    if (quiet < 0)
        quiet = getenv("SSX3_HOST_QUIET") != NULL;
    if (quiet)
        return;
    fprintf(stderr, "[%s] ", module);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

/** The first line of every log: which build this is, for symbolizing a crash report with that build's executable. */
__attribute__((constructor)) static void HostLogBuild(void)
{
    HostLog("build", "fork %s", SSX3_BUILD_REV);
}

void HostFatal(const char* module, const char* fmt, ...)
{
    va_list ap;

    fprintf(stderr, "[%s] FATAL: ", module);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    fflush(stderr);
    abort();
}

void HostHitArrayFull(const char* writer, int cap)
{
    enum { kWriters = 8 };
    static const char* seen[kWriters];
    int i;

    for (i = 0; i < kWriters && seen[i]; i++)
        if (seen[i] == writer)
            return;
    if (i < kWriters)
        seen[i] = writer;
    HostLog("guard", "%s: the hit array is full (%d records): its later hits are dropped, where the PS2 writes past "
            "the array (round C2, notes/port/MODES.md); logged once", writer, cap);
}
