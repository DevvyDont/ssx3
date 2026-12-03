// Host platform layer: plat/gfx, the renderer slot counters (see gfxslots.h). Never compiled by the PS2 build.
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "gfxslots.h"
#include "../plat/hostlog.h"

static sGfxSlot* gSlots;            // the slots called so far, in first-call order
static int gSlotLog = -1;           // SSX3_GFX_LOG: -1 not read yet
#ifndef _WIN32
static struct sigaction gOldTerm, gOldInt, gOldUsr1;
#endif

static char* Dec(char* p, unsigned int v)
{
    char tmp[12];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = tmp[--n];
    return p;
}

/** Prints every called slot with its count (only write(2): it also runs in a signal handler). */
static void GfxDumpSlots(void)
{
    static const char head[] = "[gfx] renderer slots called (name, calls):\n";
    if (write(2, head, sizeof head - 1) < 0)
        return;
    for (sGfxSlot* s = gSlots; s; s = s->mNext) {
        char line[96], *p = line;
        size_t n = strlen(s->mName);
        memcpy(p, "[gfx]   ", 8);
        p += 8;
        memcpy(p, s->mName, n > 40 ? 40 : n);
        p += n > 40 ? 40 : n;
        *p++ = ' ';
        p = Dec(p, s->mCalls);
        *p++ = '\n';
        if (write(2, line, (size_t)(p - line)) < 0)
            return;
    }
}

#ifndef _WIN32
static void Chain(struct sigaction* old, int sig, siginfo_t* si, void* uc)
{
    if (old->sa_flags & SA_SIGINFO) {
        old->sa_sigaction(sig, si, uc);
    } else if (old->sa_handler != SIG_IGN && old->sa_handler != SIG_DFL) {
        old->sa_handler(sig);
    } else if (old->sa_handler == SIG_DFL && sig != SIGUSR1) {
        signal(sig, SIG_DFL);
        raise(sig);
    }
}

static void OnSignal(int sig, siginfo_t* si, void* uc)
{
    GfxDumpSlots();
    Chain(sig == SIGTERM ? &gOldTerm : sig == SIGINT ? &gOldInt : &gOldUsr1, sig, si, uc);
}

#endif

static int SlotLogOn(void)
{
    if (gSlotLog < 0) {
        const char* env = getenv("SSX3_GFX_LOG");
        gSlotLog = env && *env && *env != '0';
        if (gSlotLog) {
#ifndef _WIN32
            struct sigaction sa;
            memset(&sa, 0, sizeof sa);
            sa.sa_sigaction = OnSignal;
            sa.sa_flags = SA_SIGINFO | SA_RESTART;
            sigaction(SIGTERM, &sa, &gOldTerm);     // before hwmap's trap table (installed earlier, chained)
            sigaction(SIGINT, &sa, &gOldInt);
            sigaction(SIGUSR1, &sa, &gOldUsr1);
#endif
            atexit(GfxDumpSlots);           // Windows: at exit only (SSX3_CTL "exit" ends the run through exit())
        }
    }
    return gSlotLog;
}

void GfxSlotCalled(sGfxSlot* slot, const char* fmt, ...)
{
    if (slot->mCalls++ != 0)
        return;
    slot->mNext = 0;
    sGfxSlot** tail = &gSlots;
    while (*tail)
        tail = &(*tail)->mNext;
    *tail = slot;
    if (!SlotLogOn())
        return;
    char args[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(args, sizeof args, fmt, ap);
    va_end(ap);
    HostLog("gfx", "first call: %s(%s)", slot->mName, args);
}

