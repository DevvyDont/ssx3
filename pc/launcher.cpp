// pc/launcher.cpp: round L1B: the game's side of the SSX3+ launcher (launcher.h has the design). Host build only.
#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <poll.h>
#include <unistd.h>
#endif
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"
#include "hub/hubstore.h"
#include "tracks/packlock.h"
#include "launcher.h"

namespace {

#ifdef _WIN32
HANDLE gMutex;

/**
 * The game's mutex (DESIGN.md 5.2), after the thumbnails' run's switch (priority 102) and the disc check (103): held
 * until the process ends (Windows closes it). Not inheritable: the converter and the thumbnails' run never hold it.
 */
__attribute__((constructor(104))) void GameMutex(void)
{
    if (PcThumbsRun())
        return;
    gMutex = CreateMutexW(0, FALSE, L"Local\\SSX3.Game");
    if (!gMutex)
        HostLog("launcher", "the game's mutex was not made (error %lu)", (unsigned long)GetLastError());
}
#endif

// ---- round AV3: the sign-in channel (launcher.h) --------------------------------------------------------------------

pthread_mutex_t gChanMu = PTHREAD_MUTEX_INITIALIZER;
bool gChanTried, gChanUp;
#ifdef _WIN32
HANDLE gChanIn, gChanOut;
#else
int gChanIn = -1, gChanOut = -1;
#endif
char gChanBuf[kPcLauncherLineMax];      ///< bytes read past the last line (the launcher writes one line per request)
int gChanHave;

/** SSX3_LAUNCHER_PIPE=READ,WRITE: the two pipe ends the launcher gave this process (cleared from the environment). */
void ChanOpen(void)
{
    gChanTried = true;
    const char* e = getenv("SSX3_LAUNCHER_PIPE");
    if (!e || !*e)
        return;
    char* end = 0;
    unsigned long r = strtoul(e, &end, 10), w = end && *end == ',' ? strtoul(end + 1, &end, 10) : 0;
    bool ok = end && !*end && r && w;
#ifdef _WIN32
    gChanIn = (HANDLE)(uintptr_t)r;
    gChanOut = (HANDLE)(uintptr_t)w;
    ok = ok && GetFileType(gChanIn) == FILE_TYPE_PIPE && GetFileType(gChanOut) == FILE_TYPE_PIPE;
    SetEnvironmentVariableA("SSX3_LAUNCHER_PIPE", NULL);
#else
    gChanIn = (int)r;
    gChanOut = (int)w;
    ok = ok && r < 65536 && w < 65536;
    unsetenv("SSX3_LAUNCHER_PIPE");
#endif
    gChanUp = ok;
    HostLog("launcher", ok ? "the launcher's sign-in channel is open" : "SSX3_LAUNCHER_PIPE is not a pair of pipes: "
            "no channel");
}

/** The channel broke or timed out: closed for good (the hub's sign-in then needs the launcher again). */
void ChanDown(const char* why)
{
    if (!gChanUp)
        return;
    gChanUp = false;
    gChanHave = 0;
#ifdef _WIN32
    CloseHandle(gChanIn);
    CloseHandle(gChanOut);
#else
    close(gChanIn);
    close(gChanOut);
#endif
    HostLog("launcher", "the launcher's sign-in channel is closed (%s)", why);
}

/** Writes @p s (@p n bytes). @return 1 when all of it went */
int ChanWrite(const char* s, int n)
{
    while (n > 0) {
#ifdef _WIN32
        DWORD k = 0;
        if (!WriteFile(gChanOut, s, (DWORD)n, &k, NULL) || !k)
            return 0;
#else
        ssize_t k = write(gChanOut, s, (size_t)n);
        if (k < 0 && errno == EINTR)
            continue;
        if (k <= 0)
            return 0;
#endif
        s += k;
        n -= (int)k;
    }
    return 1;
}

/** Reads into gChanBuf until a newline, for at most @p timeoutMs. @return the line's length (the newline at it), or
 *  -1 (broken, too long, or no answer in time) */
int ChanReadLine(int timeoutMs)
{
    for (int waited = 0;;) {
        char* nl = (char*)memchr(gChanBuf, '\n', gChanHave);
        if (nl)
            return (int)(nl - gChanBuf);
        if (gChanHave >= (int)sizeof gChanBuf - 1)
            return -1;
#ifdef _WIN32
        DWORD avail = 0;
        if (!PeekNamedPipe(gChanIn, NULL, 0, NULL, &avail, NULL))
            return -1;
        if (!avail) {
            if (waited >= timeoutMs)
                return -1;
            Sleep(10);
            waited += 10;
            continue;
        }
        DWORD k = 0, want = (DWORD)(sizeof gChanBuf - 1 - gChanHave);
        if (!ReadFile(gChanIn, gChanBuf + gChanHave, want < avail ? want : avail, &k, NULL) || !k)
            return -1;
#else
        struct pollfd p = {gChanIn, POLLIN, 0};
        int r = poll(&p, 1, 50);
        if (r < 0 && errno == EINTR)
            continue;
        if (r == 0) {
            waited += 50;
            if (waited >= timeoutMs)
                return -1;
            continue;
        }
        ssize_t k = read(gChanIn, gChanBuf + gChanHave, sizeof gChanBuf - 1 - gChanHave);
        if (k < 0 && errno == EINTR)
            continue;
        if (k <= 0)
            return -1;
#endif
        gChanHave += (int)k;
    }
}

/** One request and its answer line (under gChanMu) into @p out (@p cap bytes, NUL-terminated, no newline). @return 1,
 *  or 0 (the channel closed) */
int ChanRequest(const char* line, char* out, int cap, int timeoutMs)
{
    if (!gChanTried)
        ChanOpen();
    if (!gChanUp)
        return 0;
    char req[96];
    int n = snprintf(req, sizeof req, "%s\n", line);
    if (n <= 0 || n >= (int)sizeof req || !ChanWrite(req, n)) {
        ChanDown("the launcher is gone");
        return 0;
    }
    int len = ChanReadLine(timeoutMs);
    if (len < 0) {
        ChanDown("no answer from the launcher");
        return 0;
    }
    int keep = len < cap - 1 ? len : cap - 1;
    memcpy(out, gChanBuf, keep);
    out[keep] = 0;
    PcHubWipe(gChanBuf, len);
    memmove(gChanBuf, gChanBuf + len + 1, gChanHave - len - 1);
    gChanHave -= len + 1;
    return 1;
}

} // namespace

extern "C" int PcLauncherSignIn(char* service, int cap, int* signedIn)
{
    char line[256];
    *signedIn = 0;
    service[0] = 0;
    pthread_mutex_lock(&gChanMu);
    int ok = ChanRequest("hello 1", line, sizeof line, 5000);
    pthread_mutex_unlock(&gChanMu);
    if (!ok)
        return 0;
    char state[16] = "", svc[200] = "";
    if (sscanf(line, "hello 1 %15s %199s", state, svc) != 2) {
        HostLog("launcher", "the launcher's hello is not version 1: no channel");
        pthread_mutex_lock(&gChanMu);
        ChanDown("another version");
        pthread_mutex_unlock(&gChanMu);
        return 0;
    }
    *signedIn = !strcmp(state, "signed-in");
    snprintf(service, cap, "%s", svc);
    HostLog("launcher", "the launcher signs in to %s: %s", svc, *signedIn ? "signed in" : "signed out");
    return 1;
}

extern "C" int PcLauncherAsk(const char* line, char* body, int cap, int timeoutMs)
{
    char* reply = (char*)malloc(kPcLauncherLineMax);
    if (!reply)
        return -1;
    pthread_mutex_lock(&gChanMu);
    int ok = ChanRequest(line, reply, kPcLauncherLineMax, timeoutMs);
    pthread_mutex_unlock(&gChanMu);
    int st = -1, at = 0;
    if (ok && sscanf(reply, "reply %d %n", &st, &at) >= 1 && at > 0) {
        if (body && cap > 0)
            snprintf(body, cap, "%s", reply + at);
    } else {
        st = -1;
        if (body && cap > 0)
            body[0] = 0;
    }
    PcHubWipe(reply, kPcLauncherLineMax);
    free(reply);
    return st;
}

extern "C" int PcLauncherStarted(void)
{
    const char* v = getenv("SSX3_LAUNCHER");
    return v && *v;
}

extern "C" void PcLauncherExitForUpdate(void)
{
    HostLog("launcher", "the player chose Close and update: exit %d (the SSX3+ launcher %s updates)",
            kPcLauncherExitUpdate, getenv("SSX3_LAUNCHER") ? getenv("SSX3_LAUNCHER") : "?");
    exit(kPcLauncherExitUpdate);
}

extern "C" int PcLauncherSitePage(const char* path, char* out, int cap)
{
    // online_service: "https://host[:port]" (the website's origin: its Caddy sends /v1 to the hub) or "host:port"
    const char* s = PlatSetting("online_service");
    if (!s || !*s)
        return 0;
    const char* scheme = !strncmp(s, "https://", 8) ? "https://" : "http://";
    const char* host = !strncmp(s, "https://", 8) ? s + 8 : !strncmp(s, "http://", 7) ? s + 7 : s;
    int len = (int)strcspn(host, "/?#");
    if (!len)
        return 0;
    return snprintf(out, cap, "%s%.*s%s", scheme, len, host, path) < cap;
}
