// Host platform layer: the boot log (hostlog.h). Never compiled by the PS2 build.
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
