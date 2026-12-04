// Host platform layer: the boot log (hostlog.h) and the hit-array guard's report. Never compiled by the PS2 build.
#include "hostlog.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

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
