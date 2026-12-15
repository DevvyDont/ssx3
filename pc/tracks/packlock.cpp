// pc/tracks/packlock.cpp: round L1B: the readers' locks of the Track Packs and the thumbnails' run's switch
// (packlock.h has the design; notes/launcher/DESIGN.md 1.3). Host build only.
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"
#include "packlock.h"
#include "packs.h"

namespace {

/** How long a refused reader's lock is tried again (ns): DESIGN.md 1.3 (R-18), a scanner may hold the file. */
const unsigned long long kLockRetryNs = 2000000000ull;

/**
 * The thumbnails' run (docs/tracks/THUMBNAILS.md 4): what `--thumbs-run` sets before anything reads it. "NAME=" takes
 * NAME away (a developer's frame dumps, pad script and web pictures stay with the process that started the run). The
 * save folder, the settings file and the packs' folder follow, computed from the packs' folder (ThumbsRunArgs).
 */
const char* const kThumbsRunEnv[] = {"SSX3_THUMBS=stale", "SSX3_DEBUGFE=1", "SSX3_HIDDEN=1", "SSX3_AUDIO=null",
                                     "SSX3_MOVIES=0", "SSX3_INTRO_MOVIES=0", "SSX3_FRAME_DIR=", "SSX3_FRAME_WINDOW=",
                                     "SSX3_PAD_SCRIPT=", "SSX3_PAD_SCRIPT_FILE=", "SSX3_THUMBS_WEB=",
                                     "SSX3_THUMBS_SPAWN=", 0};

int gHeld[kPcPackCount];
#ifdef _WIN32
HANDLE gLock[kPcPackCount];
#else
int gLock[kPcPackCount];
#endif
int gThumbsRun;

/** Sets "NAME=value" in this process's environment (the C library's and, on Windows, the process block too); "NAME="
 *  takes NAME away. */
void PutEnv(const char* entry)
{
    char name[64];
    const char* eq = strchr(entry, '=');
    if (!eq || eq - entry >= (int)sizeof name)
        return;
    snprintf(name, sizeof name, "%.*s", (int)(eq - entry), entry);
#ifdef _WIN32
    _putenv_s(name, eq + 1);            // "" removes it; the process block too (SetEnvironmentVariable)
#else
    if (eq[1])
        setenv(name, eq + 1, 1);
    else
        unsetenv(name);
#endif
}

/** 1 when the command line holds `--thumbs-run`. */
int HasThumbsRunArg(void)
{
#ifdef _WIN32
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    int found = 0;
    for (int i = 1; argv && i < argc && !found; i++)
        found = !wcscmp(argv[i], L"--thumbs-run");
    if (argv)
        LocalFree(argv);
    return found;
#else
    char buf[4096];
    FILE* f = fopen("/proc/self/cmdline", "rb");
    if (!f)
        return 0;
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    for (size_t at = strlen(buf) + 1; at < n; at += strlen(buf + at) + 1)
        if (!strcmp(buf + at, "--thumbs-run"))
            return 1;
    return 0;
#endif
}

/** The player's disc.ini (in @p from) copied into the run's save folder @p to, when there is one. */
void CopyDiscIni(const char* from, int haveFrom, const char* to)
{
    char src[1200], dst[1200];
    unsigned char* data = 0;
    unsigned int size = 0;
    if (!haveFrom || snprintf(src, sizeof src, "%s" SAVEFS_SEP "disc.ini", from) >= (int)sizeof src
        || snprintf(dst, sizeof dst, "%s" SAVEFS_SEP "disc.ini", to) >= (int)sizeof dst)
        return;
    if (!SaveFsReadAll(src, &data, &size) && SaveFsWriteAtomic(dst, data, size))
        HostLog("thumbs", "--thumbs-run: disc.ini not copied to the run's save folder: %s", SaveFsError());
    free(data);
}

/**
 * `--thumbs-run`: the run's variables (kThumbsRunEnv) and its folders, before any constructor that reads them (the
 * clean exe's disc check reads SSX3_HIDDEN at priority 103; the save folder is first read later). The packs' folder is
 * found as the starting process found it (the inherited SSX3_PACKS_DIR or SSX3_SAVE_DIR, else the player's), then
 * named for the run (unless a developer's SSX3_MOUNTS goes to it as it is).
 */
__attribute__((constructor(102))) void ThumbsRunArgs(void)
{
    if (!HasThumbsRunArg())
        return;
    gThumbsRun = 1;
    char root[1024], entry[1200], player[1100];
    int haveRoot = PcPackRoot(root, sizeof root);
    // the player's save folder before the run names its own: its disc.ini is copied in (the disc check reads the
    // save folder's; a game starting the run passes its own SSX3_ISO)
    int havePlayer = SaveFsRootNow(player, sizeof player) == 0;
    for (int i = 0; kThumbsRunEnv[i]; i++)
        PutEnv(kThumbsRunEnv[i]);
    if (haveRoot) {
        if (!getenv("SSX3_MOUNTS")) {
            snprintf(entry, sizeof entry, "SSX3_PACKS_DIR=%s", root);
            PutEnv(entry);
        }
        snprintf(entry, sizeof entry, "SSX3_SAVE_DIR=%s" SAVEFS_SEP "thumbrun", root);
        PutEnv(entry);
        SaveFsMkdirs(entry + 14);
        CopyDiscIni(player, havePlayer, entry + 14);
        snprintf(entry, sizeof entry, "SSX3_SETTINGS=%s" SAVEFS_SEP "thumbrun" SAVEFS_SEP "settings.ini", root);
        PutEnv(entry);
    }
    HostLog("thumbs", "--thumbs-run: the thumbnails' run (its own save folder beside the packs)%s",
            haveRoot ? "" : "; no packs' folder could be named");
}

} // namespace

extern "C" int PcPackRoot(char* out, int cap)
{
    const char* env = getenv("SSX3_PACKS_DIR");
    if (env && *env)
        return snprintf(out, cap, "%s", env) < cap;
    env = getenv("SSX3_SAVE_DIR");
    if (env && *env)                    // a test's save folder: its packs beside it, never the player's
        return snprintf(out, cap, "%s" SAVEFS_SEP "TrackPacks", env) < cap;
#ifdef _WIN32
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    char base[900];
    if (local && *local && WideCharToMultiByte(CP_UTF8, 0, local, -1, base, sizeof base, 0, 0) > 0)
        return snprintf(out, cap, "%s\\SSX3\\TrackPacks", base) < cap;
#endif
    char save[1024];
    if (SaveFsRootNow(save, sizeof save) < 0)
        return 0;
    return snprintf(out, cap, "%s" SAVEFS_SEP "TrackPacks", save) < cap;     // Linux: the save folder's
}

extern "C" int PcPackReadLock(int pack, const char* dir)
{
    if (pack < 0 || pack >= kPcPackCount)
        return 1;
    char path[1100];
    snprintf(path, sizeof path, "%s.lock", dir);
    const unsigned long long t0 = HostMonotonicNs();
    int tries = 0;
    for (;;) {
        tries++;
#ifdef _WIN32
        wchar_t w[1100];
        if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, (int)(sizeof w / sizeof w[0])))
            return 1;
        // a reader: reading, sharing reading only (the writer asks for writing and shares nothing); not inheritable
        HANDLE h = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (h != INVALID_HANDLE_VALUE) {
            gLock[pack] = h;
            return 1;
        }
        DWORD err = GetLastError();
        if (err != ERROR_SHARING_VIOLATION && err != ERROR_LOCK_VIOLATION) {
            HostLog("packs", "%s: no reader's lock (error %lu): mounted without it", dir, (unsigned long)err);
            return 1;
        }
#else
        int fd = open(path, O_RDONLY | O_CREAT | O_CLOEXEC, 0644);
        if (fd < 0) {
            HostLog("packs", "%s: no reader's lock (%s): mounted without it", dir, strerror(errno));
            return 1;
        }
        if (flock(fd, LOCK_SH | LOCK_NB) == 0) {
            gLock[pack] = fd;
            return 1;
        }
        int err = errno;
        close(fd);
        if (err != EWOULDBLOCK) {
            HostLog("packs", "%s: no reader's lock (%s): mounted without it", dir, strerror(err));
            return 1;
        }
#endif
        if (HostMonotonicNs() - t0 > kLockRetryNs)
            break;
        HostSleepNs(100000000ull);
    }
    gHeld[pack] = 1;
    HostLog("packs", "%s: the SSX3+ launcher is converting it (its lock held after %d tries over 2 s): not mounted",
            dir, tries);
    return 0;
}

extern "C" int PcPackHeld(int pack)
{
    return pack >= 0 && pack < kPcPackCount && gHeld[pack];
}

extern "C" int PcThumbsRun(void)
{
    return gThumbsRun || getenv("SSX3_THUMBS") != 0;
}
