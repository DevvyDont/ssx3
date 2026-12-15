// pc/tracks/packman.cpp: the Track Packs on the player's PC, the game's side (round TP; round TPC, fork issue #87: the
// game only reads the packs, the SSX3+ launcher writes them; packman.h has the design, docs/tracks/PACKAGING.md the
// player's view). Host build only.
//
// Threads: the game's thread calls everything; a reader thread follows the thumbnails' run (ThumbReader). They share
// gLock's fields.
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"
#include "../../host/plat/winchild.h"
#include "packman.h"
#include "packs.h"
#include "thumbs.h"
#include "../ui/ui.h"

namespace {

/** A pack the game mounts: as tools/tracks/convert_pack.py's PACKS (the same ids and courses). */
struct Pack {
    const char* id;             // the pack id: the folder, the JSONs' "pack"
    const char* name;           // the player's name for the game
    const char* prefix;         // the engine names' prefix
    const char* codes[12];      // its courses (the importer's names), 0-terminated
};

const Pack kPacks[kPcPackCount] = {
    {"ssx", "SSX (2000)", "OG_",
     {"WARMUP", "SNOW", "ELYSIUM", "MESA", "MERQUERY", "MEGAPLEX", "PIPE", "ALOHA", "UNTRACK", 0}},
    {"tricky", "SSX Tricky", "TRK_",
     {"GARI", "SNOW", "ELYSIUM", "MESA", "MERQUER", "MEGAPLE", "ALOHA", "ALASKA", "UNTRACK", "PIPE", "TRICK", 0}},
    {0, 0, 0, {0}},
};

/** A child process (the thumbnails' run): its handles, its stdin and stdout pipes. */
struct Child {
#ifdef _WIN32
    HANDLE process, job, in, out;
#else
    pid_t pid;
    int in, out;
#endif
    int running;
};

/** A pack's state from its manifest (the game's thread). */
struct PackState {
    int known;                  // the manifest was read
    int have, missing;
    char converter[72];         // the manifest's "converter"
};

pthread_mutex_t gLock = PTHREAD_MUTEX_INITIALIZER;
PackState gPack[kPcPackCount];
unsigned int gGen = 1;
char gRoot[1024];
char gRelease[72];              // this version's converter (release.txt beside the exe), "" when unknown
int gReleaseRead;
int gThumbsTried;               // round TH: the thumbnails were checked this run

void Lock()
{
    pthread_mutex_lock(&gLock);
}

void Unlock()
{
    pthread_mutex_unlock(&gLock);
}

int Exists(const char* path, int dir)
{
    SaveFsInfo i;
    return SaveFsStat(path, &i) && i.isDir == dir;
}

/** The game's folder (the .exe's), with a trailing separator, into @p out. @return 1, or 0 */
int ExeDir(char* out, int cap)
{
#ifdef _WIN32
    wchar_t w[MAX_PATH + 1];
    DWORD n = GetModuleFileNameW(0, w, MAX_PATH);
    if (!n || n >= MAX_PATH || WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, 0, 0) <= 0)
        return 0;
#else
    ssize_t n = readlink("/proc/self/exe", out, cap - 1);
    if (n <= 0)
        return 0;
    out[n] = 0;
#endif
    char* slash = strrchr(out, SAVEFS_SEP[0]);
    if (!slash)
        return 0;
    slash[1] = 0;
    return 1;
}

/** The Track Packs folder (packman.h) into gRoot. */
void FindRoot()
{
    const char* env = getenv("SSX3_PACKS_DIR");
    if (env && *env) {
        snprintf(gRoot, sizeof gRoot, "%s", env);
        return;
    }
    env = getenv("SSX3_SAVE_DIR");
    if (env && *env) {                  // a test's save folder: its packs beside it, never the player's
        snprintf(gRoot, sizeof gRoot, "%s" SAVEFS_SEP "TrackPacks", SaveFsRoot());
        return;
    }
#ifdef _WIN32
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    char base[900];
    if (local && *local && WideCharToMultiByte(CP_UTF8, 0, local, -1, base, sizeof base, 0, 0) > 0) {
        snprintf(gRoot, sizeof gRoot, "%s\\SSX3\\TrackPacks", base);
        return;
    }
#endif
    snprintf(gRoot, sizeof gRoot, "%s" SAVEFS_SEP "TrackPacks", SaveFsRoot());     // Linux: the save folder's
}

void PackDir(int pack, char* out, int cap, const char* suffix)
{
    if (!gRoot[0])
        FindRoot();
    snprintf(out, cap, "%s" SAVEFS_SEP "%s%s", gRoot, kPacks[pack].id, suffix);
}

int Managed(int pack)
{
    return pack == kPcPackSsx || pack == kPcPackTricky;
}

// ---- the manifest -------------------------------------------------------------------------------------------------

/** The number of "<prefix>X": keys inside the "tracks" object of manifest text @p m (a flat scan, our own writer's). */
int CountTracks(const char* m, const char* prefix)
{
    const char* t = strstr(m, "\"tracks\"");
    const char* miss = strstr(m, "\"missing\"");
    int n = 0;
    char want[16];
    snprintf(want, sizeof want, "\"%s", prefix);
    for (const char* p = t ? strstr(t, want) : 0; p; p = strstr(p + 1, want)) {
        const char* q = p + 1 + strcspn(p + 1, "\"");
        if (miss && p > miss && t < miss)
            break;
        const char* c = q + 1;
        while (*c == ' ')
            c++;
        if (*q == '"' && *c == ':' && c[1] == ' ' && c[2] == '{')
            n++;
    }
    return n;
}

/** Reads pack @p pack's manifest.json into its state. */
void ReadManifest(int pack)
{
    PackState* s = &gPack[pack];
    char path[1100];
    unsigned char* data = 0;
    unsigned int size = 0;
    s->known = 1;
    s->have = s->missing = 0;
    s->converter[0] = 0;
    PackDir(pack, path, sizeof path, SAVEFS_SEP "manifest.json");
    if (SaveFsReadAll(path, &data, &size) || !data)
        return free(data);
    char* m = (char*)malloc(size + 1);
    memcpy(m, data, size);
    m[size] = 0;
    free(data);
    const char* v = strstr(m, "\"converter\": \"");
    if (v)
        snprintf(s->converter, sizeof s->converter, "%.*s", (int)strcspn(v + 14, "\""), v + 14);
    s->have = CountTracks(m, kPacks[pack].prefix);
    const char* miss = strstr(m, "\"missing\"");
    if (miss) {
        const char* end = strchr(miss, ']');
        for (const char* p = strchr(miss, '['); p && end && p < end; p = strchr(p + 1, '"'))
            if (p[0] == '"')
                s->missing++, p = strchr(p + 1, '"');
    }
    free(m);
}

// ---- child processes ----------------------------------------------------------------------------------------------

#ifdef _WIN32
/** Appends @p arg to the command line @p cmd, quoted as CommandLineToArgvW reads it. */
void QuoteArg(wchar_t* cmd, size_t cap, const char* arg)
{
    wchar_t w[2048];
    size_t n = wcslen(cmd);
    MultiByteToWideChar(CP_UTF8, 0, arg, -1, w, 2048);
    if (n && n + 1 < cap)
        cmd[n++] = L' ';
    if (n + 1 < cap)
        cmd[n++] = L'"';
    for (const wchar_t* p = w; *p && n + 4 < cap; p++) {
        int slashes = 0;
        while (*p == L'\\')
            slashes++, p++;
        if (!*p || *p == L'"') {        // backslashes before a quote or the closing quote are doubled
            for (int i = 0; i < slashes * 2 && n + 2 < cap; i++)
                cmd[n++] = L'\\';
            if (!*p)
                break;
            cmd[n++] = L'\\';
            cmd[n++] = L'"';
        } else {
            for (int i = 0; i < slashes && n + 2 < cap; i++)
                cmd[n++] = L'\\';
            cmd[n++] = *p;
        }
    }
    if (n + 1 < cap)
        cmd[n++] = L'"';
    cmd[n] = 0;
}
#endif

#ifdef _WIN32
/**
 * Round TH: the environment block of a child (UTF-16, double-0 ended): this process's, with @p env's "NAME=value"
 * entries in place of their names' (case ignored, as Windows does; "NAME=" removes NAME). @return it (static; one
 * child at a time)
 */
wchar_t* EnvBlock(const char* const* env)
{
    static wchar_t block[32768];
    size_t n = 0;
    wchar_t* own = GetEnvironmentStringsW();
    for (const wchar_t* e = own; e && *e; e += wcslen(e) + 1) {
        int replaced = 0;
        for (int i = 0; env[i] && !replaced; i++) {
            const char* eq = strchr(env[i], '=');
            size_t k = eq ? (size_t)(eq - env[i]) : 0, j = 0;
            for (; j < k && e[j]; j++) {        // (the names are ASCII)
                wchar_t a = e[j] >= L'a' && e[j] <= L'z' ? (wchar_t)(e[j] - 32) : e[j];
                char b = env[i][j] >= 'a' && env[i][j] <= 'z' ? (char)(env[i][j] - 32) : env[i][j];
                if (a != (wchar_t)(unsigned char)b)
                    break;
            }
            replaced = k && j == k && e[k] == L'=';
        }
        size_t len = wcslen(e) + 1;
        if (!replaced && n + len < sizeof block / sizeof block[0] - 1)
            memcpy(block + n, e, len * sizeof(wchar_t)), n += len;
    }
    if (own)
        FreeEnvironmentStringsW(own);
    for (int i = 0; env[i]; i++) {
        const char* eq = strchr(env[i], '=');
        if (!eq || !eq[1])                  // "NAME=": not passed on
            continue;
        int len = MultiByteToWideChar(CP_UTF8, 0, env[i], -1, block + n, (int)(sizeof block / sizeof block[0] - n - 1));
        if (len > 0)
            n += (size_t)len;
    }
    block[n] = 0;
    return block;
}
#else
/** Round TH: a child's environment: this process's, @p env's "NAME=value" in place of NAME ("NAME=" removes it). */
char** EnvBlock(const char* const* env)
{
    static char* block[1024];
    int n = 0;
    for (char** e = environ; *e && n < 1000; e++) {
        int replaced = 0;
        for (int i = 0; env[i] && !replaced; i++) {
            const char* eq = strchr(env[i], '=');
            replaced = eq && !strncmp(*e, env[i], (size_t)(eq - env[i]) + 1);
        }
        if (!replaced)
            block[n++] = *e;
    }
    for (int i = 0; env[i] && n < 1022; i++)
        if (strchr(env[i], '=') && strchr(env[i], '=')[1])  // "NAME=": not passed on
            block[n++] = (char*)env[i];
    block[n] = 0;
    return block;
}
#endif

/**
 * Starts @p argv (UTF-8, 0-terminated) hidden, its stdin and stdout piped; @p env (round TH; "NAME=value",
 * 0-terminated, or 0): variables set for it. @return 1, or 0
 */
int ChildStart(Child* c, const char* const* argv, const char* const* env = 0)
{
    memset(c, 0, sizeof *c);
#ifdef _WIN32
    static wchar_t cmd[16384];
    cmd[0] = 0;
    for (int i = 0; argv[i]; i++)
        QuoteArg(cmd, sizeof cmd / sizeof cmd[0], argv[i]);
    SECURITY_ATTRIBUTES sa = {sizeof sa, 0, TRUE};
    HANDLE inRead = 0, inWrite = 0, outRead = 0, outWrite = 0;
    if (!CreatePipe(&inRead, &inWrite, &sa, 0) || !CreatePipe(&outRead, &outWrite, &sa, 0))
        return 0;
    SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
    c->job = CreateJobObjectW(0, 0);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION li;
    memset(&li, 0, sizeof li);
    li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;     // the game's end ends the child
    if (c->job)
        SetInformationJobObject(c->job, JobObjectExtendedLimitInformation, &li, sizeof li);
    // round DF: the child starts in the job (host/plat/winchild.c), never suspended; only the pipe ends inherited
    HANDLE inherit[2] = {inRead, outWrite};
    STARTUPINFOW si;
    memset(&si, 0, sizeof si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = inRead;
    si.hStdOutput = outWrite;
    si.hStdError = outWrite;
    PROCESS_INFORMATION pi;
    DWORD flags = CREATE_NO_WINDOW | (env ? CREATE_UNICODE_ENVIRONMENT : 0);      // both children are console programs
    int ok = PlatWinStartChild(0, cmd, flags, env ? EnvBlock(env) : 0, &si, c->job, inherit, 2, &pi);
    if (!ok && c->job) {        // a system that refuses the job at creation: outside it, as when it was assigned after
        ok = PlatWinStartChild(0, cmd, flags, env ? EnvBlock(env) : 0, &si, 0, inherit, 2, &pi);
        if (ok)
            HostLog("packs", "the child is not in the game's job (it may outlive a crash)");
    }
    CloseHandle(inRead);
    CloseHandle(outWrite);
    if (!ok) {
        CloseHandle(inWrite);
        CloseHandle(outRead);
        if (c->job)
            CloseHandle(c->job);
        c->job = 0;
        return 0;
    }
    CloseHandle(pi.hThread);
    c->process = pi.hProcess;
    c->in = inWrite;
    c->out = outRead;
#else
    int in[2], out[2];
    if (pipe(in) || pipe(out))
        return 0;
    fcntl(in[1], F_SETFD, FD_CLOEXEC);
    fcntl(out[0], F_SETFD, FD_CLOEXEC);
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, in[0], 0);
    posix_spawn_file_actions_adddup2(&fa, out[1], 1);
    posix_spawn_file_actions_adddup2(&fa, out[1], 2);
    int rc = posix_spawnp(&c->pid, argv[0], &fa, 0, (char* const*)argv, env ? EnvBlock(env) : environ);
    posix_spawn_file_actions_destroy(&fa);
    close(in[0]);
    close(out[1]);
    if (rc) {
        close(in[1]);
        close(out[0]);
        return 0;
    }
    c->in = in[1];
    c->out = out[0];
#endif
    c->running = 1;
    return 1;
}

/** Reads one line of the child's stdout into @p line (blocking). @return 1, or 0 at its end */
int ChildLine(Child* c, char* line, int cap)
{
    int n = 0, any = 0;
    for (;;) {
        char ch;
#ifdef _WIN32
        DWORD got = 0;
        if (!ReadFile(c->out, &ch, 1, &got, 0) || got == 0)
            break;
#else
        if (read(c->out, &ch, 1) != 1)
            break;
#endif
        any = 1;
        if (ch == '\n')
            break;
        if (ch != '\r' && n + 1 < cap)
            line[n++] = ch;
    }
    line[n] = 0;
    return any;
}

/** Closes the child's stdin (the thumbnails' run reads none). */
void ChildCloseIn(Child* c)
{
#ifdef _WIN32
    if (c->in)
        CloseHandle(c->in);
    c->in = 0;
#else
    if (c->in > 0)
        close(c->in);
    c->in = -1;
#endif
}

void ChildKill(Child* c)
{
#ifdef _WIN32
    if (c->job)
        TerminateJobObject(c->job, 9);
    else if (c->process)
        TerminateProcess(c->process, 9);
#else
    if (c->pid > 0)
        kill(c->pid, SIGKILL);
#endif
}

/** Waits for the child's end. @return its exit code (-1 when unknown) */
int ChildWait(Child* c)
{
    int code = -1;
#ifdef _WIN32
    DWORD x = 0;
    WaitForSingleObject(c->process, INFINITE);
    if (GetExitCodeProcess(c->process, &x))
        code = (int)x;
    CloseHandle(c->process);
    CloseHandle(c->out);
    ChildCloseIn(c);
    if (c->job)
        CloseHandle(c->job);
    c->process = c->out = c->job = 0;
#else
    int st = 0;
    if (waitpid(c->pid, &st, 0) == c->pid && WIFEXITED(st))
        code = WEXITSTATUS(st);
    close(c->out);
    ChildCloseIn(c);
#endif
    c->running = 0;
    return code;
}

/**
 * This version's converter (release.txt beside the exe: "converter=<64 hex digits>", tools/pc/release.sh; the
 * launcher reads the same line) into gRelease, once; "" when there is none (a development build).
 */
void ReadRelease()
{
    char path[1100];
    unsigned char* data = 0;
    unsigned int size = 0;
    if (gReleaseRead)
        return;
    gReleaseRead = 1;
    if (!ExeDir(path, 1024))
        return;
    snprintf(path + strlen(path), sizeof path - strlen(path), "release.txt");
    if (SaveFsReadAll(path, &data, &size) || !data)
        return free(data);
    for (unsigned int i = 0; i + 10 < size; i++) {
        if ((i && data[i - 1] != '\n') || memcmp(data + i, "converter=", 10))
            continue;
        unsigned int n = 0;
        while (i + 10 + n < size && n < 64 && ((data[i + 10 + n] >= '0' && data[i + 10 + n] <= '9') ||
                                                (data[i + 10 + n] >= 'a' && data[i + 10 + n] <= 'f')))
            n++;
        if (n == 64)
            snprintf(gRelease, sizeof gRelease, "%.64s", (const char*)data + i + 10);
        break;
    }
    free(data);
    HostLog("packs", "this version's converter: %.16s", gRelease[0] ? gRelease : "unknown (no release.txt)");
}

} // namespace

// ---- round TH: the thumbnails' run (pc/tracks/thumbs.h; docs/tracks/THUMBNAILS.md section 4) ----------------------

namespace {

/** How long the thumbnails' run may take before it is ended (ns): 20 courses take about 4 minutes. */
const unsigned long long kThumbRunNs = 15ull * 60 * 1000000000ull;

struct ThumbRun {
    Child child;
    int active;                 // started, the reader not finished
    int exited, code;
    int reaping;                // round TL: the reader waits for its end (ChildWait closes its handles): no kill
    int made, failed, total;
    int reload;                 // a thumbnail was written: the atlas reads them again
    unsigned long long startNs;
    pthread_t reader;
} gThumbRun;

/** The reader thread: the run's lines ("thumb", "done", "failed", "finished") into gThumbRun, then its exit code. */
void* ThumbReader(void*)
{
    ThumbRun* r = &gThumbRun;
    char line[512];
    while (ChildLine(&r->child, line, sizeof line)) {
        int i = 0, n = 0;
        Lock();
        if (sscanf(line, "done %d %d", &i, &n) == 2)
            r->made++, r->reload = 1, r->total = n;
        else if (sscanf(line, "failed %d %d", &i, &n) == 2)
            r->failed++, r->total = n;
        Unlock();
        if (!strncmp(line, "thumb ", 6) || !strncmp(line, "done ", 5) || !strncmp(line, "failed ", 7)
            || !strncmp(line, "finished ", 9))
            HostLog("thumbs", "the thumbnails' run: %s", line);
    }
    Lock();
    r->reaping = 1;
    Unlock();
    int code = ChildWait(&r->child);
    Lock();
    r->exited = 1;
    r->code = code;
    Unlock();
    return 0;
}

/** Ends the run's process, unless its reader is reaping it already (its handles closed or closing). */
void ThumbKill()
{
    Lock();
    if (!gThumbRun.reaping)
        ChildKill(&gThumbRun.child);
    Unlock();
}

/** The courses whose thumbnail is missing or stale (they have a camera or a picture). */
int StaleThumbs()
{
    int n = 0;
    for (int p = 0; p < kPcPackCount; p++)
        for (int i = 0; i < PcPacksCount(p); i++)
            n += PcThumbStale(PcPacksTrack(p, i)->engine);
    return n;
}

/**
 * Starts the thumbnails' run: this game again, hidden, with no sound or movies and its own save folder (beside the
 * packs: the player's settings, memory cards and sign-in untouched), the same disc and packs; it renders the stale
 * thumbnails (SSX3_THUMBS=stale) and exits. @return 1
 */
int StartThumbRun(int stale)
{
    char exe[1024], save[1100], packs[1100], settings[1200];
#ifdef _WIN32
    wchar_t w[MAX_PATH + 1];
    DWORD wn = GetModuleFileNameW(0, w, MAX_PATH);
    if (!wn || wn >= MAX_PATH || WideCharToMultiByte(CP_UTF8, 0, w, -1, exe, sizeof exe, 0, 0) <= 0)
        return 0;
#else
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n <= 0)
        return 0;
    exe[n] = 0;
#endif
    if (!gRoot[0])
        FindRoot();
    snprintf(save, sizeof save, "SSX3_SAVE_DIR=%s" SAVEFS_SEP "thumbrun", gRoot);
    snprintf(settings, sizeof settings, "SSX3_SETTINGS=%s" SAVEFS_SEP "thumbrun" SAVEFS_SEP "settings.ini", gRoot);
    snprintf(packs, sizeof packs, "SSX3_PACKS_DIR=%s", gRoot);
    SaveFsMkdirs(save + 14);
    // (a developer's SSX3_MOUNTS goes to the run as it is; else the packs' folder, found as this process found it)
    // (a developer's test variables stay with this process: its frame dumps, pad script, web pictures)
    const char* env[] = {"SSX3_THUMBS=stale", "SSX3_DEBUGFE=1", "SSX3_HIDDEN=1", "SSX3_AUDIO=null", "SSX3_MOVIES=0",
                         "SSX3_INTRO_MOVIES=0", "SSX3_FRAME_DIR=", "SSX3_FRAME_WINDOW=", "SSX3_PAD_SCRIPT=",
                         "SSX3_PAD_SCRIPT_FILE=", "SSX3_THUMBS_WEB=", "SSX3_THUMBS_SPAWN=", save, settings,
                         getenv("SSX3_MOUNTS") ? 0 : packs, 0};
    const char* argv[] = {exe, 0};
    ThumbRun* r = &gThumbRun;
    memset(r, 0, sizeof *r);
    if (!ChildStart(&r->child, argv, env)) {
        HostLog("thumbs", "the thumbnails' run did not start");
        return 0;
    }
    ChildCloseIn(&r->child);
    r->active = 1;
    r->startNs = HostMonotonicNs();
    if (pthread_create(&r->reader, 0, ThumbReader, 0) != 0) {
        ChildKill(&r->child);
        ChildWait(&r->child);
        r->active = 0;
        return 0;
    }
    pthread_detach(r->reader);
    HostLog("thumbs", "the thumbnails' run started: %d courses lack theirs", stale);
    return 1;
}

} // namespace

extern "C" int PcPackmanThumbs(void)
{
    ThumbRun* r = &gThumbRun;
    if (r->active) {
        Lock();
        int reload = r->reload, exited = r->exited;
        r->reload = 0;
        Unlock();
        if (reload)
            PcUiThumbReload(0);
        if (!exited && HostMonotonicNs() - r->startNs > kThumbRunNs) {
            HostLog("thumbs", "the thumbnails' run took too long: ended");
            ThumbKill();
            r->startNs = HostMonotonicNs();
        }
        if (exited) {
            r->active = 0;
            PcUiThumbReload(0);
            HostLog("thumbs", "the thumbnails' run ended (exit %d): %d made, %d failed", r->code, r->made, r->failed);
        }
        return 1;
    }
    if (gThumbsTried || getenv("SSX3_THUMBS") || getenv("SSX3_DEDICATED"))
        return 0;
    gThumbsTried = 1;
    const char* off = getenv("SSX3_THUMBS_RUN");    // 0: never (tests)
    if (off && *off == '0')
        return 0;
    int stale = StaleThumbs();
    return stale > 0 && StartThumbRun(stale);
}

extern "C" unsigned int PcPackmanGeneration(void)
{
    return gGen;
}

extern "C" int PcPackmanGet(int pack, PcPackmanInfo* out)
{
    memset(out, 0, sizeof *out);
    if (!Managed(pack) || getenv("SSX3_MOUNTS"))
        return 0;
    PackState* s = &gPack[pack];
    const Pack* p = &kPacks[pack];
    while (out->courses < 12 && p->codes[out->courses])
        out->courses++;
    if (!s->known) {
        ReadManifest(pack);
        ReadRelease();
        HostLog("packs", "%s: %d of %d courses, converter %.16s", p->name, s->have, out->courses,
                s->converter[0] ? s->converter : "-");
    }
    out->have = s->have;
    if (!s->have)
        out->state = kPcPackmanNone;
    else if (gRelease[0] && strcmp(gRelease, s->converter))
        out->state = kPcPackmanOutdated;
    else if (s->missing || s->have < out->courses)
        out->state = kPcPackmanPartial;
    else
        out->state = kPcPackmanReady;
    return 1;
}

extern "C" void PcPackmanBootMounts(void (*mount)(const char* dir))
{
    for (int p = 0; p < kPcPackCount; p++) {
        char dir[1100], manifest[1200];
        if (!Managed(p))
            continue;
        PackDir(p, dir, sizeof dir, "");
        snprintf(manifest, sizeof manifest, "%s" SAVEFS_SEP "manifest.json", dir);
        if (Exists(manifest, 0))
            mount(dir);
    }
}
