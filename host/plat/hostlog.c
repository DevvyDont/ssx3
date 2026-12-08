// Host platform layer: the boot log (hostlog.h), the build's name and the hit-array guard's report. Never compiled
// by the PS2 build.
#include "hostlog.h"
#include "logfile.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef SSX3_BUILD_REV
#define SSX3_BUILD_REV "unknown"    // compiled outside tools/pc/host_build.py
#endif
#ifndef SSX3_BUILD_COMMIT
#define SSX3_BUILD_COMMIT "unknown"
#endif

const char* HostBuildRev(void)
{
    return SSX3_BUILD_REV;
}

const char* HostBuildCommit(void)
{
    return SSX3_BUILD_COMMIT;
}

/** @return the length of a run of decimal digits at @p s (0: none; a leading 0 only alone, as SemVer has it) */
static int Digits(const char* s)
{
    int n = 0;
    while (s[n] >= '0' && s[n] <= '9')
        n++;
    return n > 1 && s[0] == '0' ? 0 : n;
}

char* HostBuildLabelOf(const char* id, char* out, int size)
{
    const char* s = id ? id : "";
    const char* plus = strchr(s, '+');
    int core = 0, tag = 0, tagLen = 0, dev = 0, local = 0;
    // MAJOR.MINOR.PATCH
    for (int part = 0; part < 3; part++) {
        int n = Digits(s + core);
        if (!n || (part < 2 && s[core + n] != '.'))
            goto raw;
        core += n + (part < 2);
    }
    if (s[core] == '-') {                           // -TAG, letters only, then .dev
        tag = core + 1;
        while (isalpha((unsigned char)s[tag + tagLen]))
            tagLen++;
        if (!tagLen)
            goto raw;
    }
    {
        const char* rest = s + (tag ? tag + tagLen : core);
        if (tagLen == 3 && !strncmp(s + tag, "dev", 3))
            dev = 1, tagLen = 0;                    // a version with no tag: 1.0.0-dev+...
        else if ((dev = !strncmp(rest, ".dev", 4)) != 0)
            rest += 4;
        if (rest != plus || !plus[1])
            goto raw;
        const char* commit = plus + 1;
        int commitLen = (int)strlen(commit);
        local = commitLen > 6 && !strcmp(commit + commitLen - 6, ".local");
        if (local)
            commitLen -= 6;
        char tagUp[16];
        int i = 0;
        for (; i < tagLen && i < (int)sizeof tagUp - 1; i++)
            tagUp[i] = (char)toupper((unsigned char)s[tag + i]);
        tagUp[i] = 0;
        snprintf(out, (size_t)size, "%s%s%.*s%s (%.*s%s)", tagUp, tagLen ? " " : "", core, s, dev ? " dev" : "",
                 commitLen, commit, local ? "+local" : "");
        return out;
    }
raw:
    snprintf(out, (size_t)size, "%s", s);
    return out;
}

const char* HostBuildLabel(void)
{
    static char label[64];
    if (!label[0])
        HostBuildLabelOf(SSX3_BUILD_REV, label, (int)sizeof label);
    return label;
}

static int gBuildLogged;             // HostLogBuild's line written (or under way)

void HostLog(const char* module, const char* fmt, ...)
{
    static int quiet = -1;
    va_list ap;

    if (!gBuildLogged)
        HostLogBuild();                 // round VS: the build's line first, whoever logs first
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

void HostLogBuild(void)
{
    if (gBuildLogged)
        return;
    gBuildLogged = 1;
    PlatLogFileStart();                 // round HD: the log file (logfile.h) from the first line on
    HostLog("build", "%s, build id %s", HostBuildLabel(), SSX3_BUILD_REV);
    if (*PlatLogFilePath())
        HostLog("log", "this run's log file: %s (the newest 5 kept; the Windows user's folder written as "
                "%%USERPROFILE%%, the disc image's path as <disc>)", PlatLogFilePath());
}

/** Round VS: the build's line even when nothing logs early (the first constructor the host allows). */
__attribute__((constructor(101))) static void HostLogBuildAtStart(void)
{
    HostLogBuild();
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
    PlatLogFileDrain();                 // round HD: the line in the log file before the abort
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
            "the array (round C2, docs/port/MODES.md); logged once", writer, cap);
}
