// pc/launcher.cpp: round L1B: the game's side of the SSX3+ launcher (launcher.h has the design). Host build only.
#ifdef _WIN32
#include <windows.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"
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

} // namespace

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
