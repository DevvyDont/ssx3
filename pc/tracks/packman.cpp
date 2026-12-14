// pc/tracks/packman.cpp: the Track Packs manager (round TP; packman.h has the design, docs/tracks/PACKAGING.md the
// player's view). Host build only.
//
// Threads: the menu (the game's thread) calls everything; a worker thread finds the converter's version and the
// images once (Search); a reader thread per conversion reads the converter's lines and waits for its exit (Reader).
// They share gLock's fields; only the game's thread touches the overlay, the registry and the pack folders' state.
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

#include "../../host/plat/discid.h"
#include "../../host/plat/discini.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/logfile.h"
#include "../../host/plat/overlay.h"
#include "../../host/plat/savefs.h"
#include "../../host/plat/window.h"
#include "packman.h"
#include "packs.h"
#include "thumbs.h"
#include "../ui/ui.h"

namespace {

/** A pack the menu converts: as tools/tracks/convert_pack.py's PACKS (the same ids, serials and courses). */
struct Pack {
    const char* id;             // the pack id: the folder, the JSONs' "pack"
    const char* name;           // the player's name for the game
    const char* serial;         // its NTSC-U disc's boot file
    const char* serialShown;    // as the box prints it
    const char* iniKey;         // disc.ini's key for its image
    int game;                   // discid.h's kPlatDisc*
    const char* prefix;         // the engine names' prefix
    const char* codes[12];      // its courses (the importer's names), 0-terminated
    unsigned int approxMb;      // its converted size, for the menu's "about N MB" (round TP, measured)
};

const Pack kPacks[kPcPackCount] = {
    {"ssx", "SSX (2000)", "SLUS_200.95", "SLUS-20095", "ssx_path", kPlatDiscSsx, "OG_",
     {"WARMUP", "SNOW", "ELYSIUM", "MESA", "MERQUERY", "MEGAPLEX", "PIPE", "ALOHA", "UNTRACK", 0}, 210},
    {"tricky", "SSX Tricky", "SLUS_203.26", "SLUS-20326", "tricky_path", kPlatDiscTricky, "TRK_",
     {"GARI", "SNOW", "ELYSIUM", "MESA", "MERQUER", "MEGAPLE", "ALOHA", "ALASKA", "UNTRACK", "PIPE", "TRICK", 0}, 400},
    {0, 0, 0, 0, 0, 0, 0, {0}, 0},
};
const char* const kTrackFiles[] = {".JSON", ".SSH", "_F.BIG", "_R.BIG", "_S.BIG"};
/** How long a cancelled converter has to exit on its own before its job is ended (ns). */
const unsigned long long kCancelGraceNs = 5000000000ull;

/** A child process (the converter): its handles, its stdin and stdout pipes. */
struct Child {
#ifdef _WIN32
    HANDLE process, job, in, out;
#else
    pid_t pid;
    int in, out;
#endif
    int running;
};

/** A pack's run of the converter, written by its reader thread (under gLock). */
struct Run {
    Child child;
    int active;                 // started, the reader not finished
    int exited, code;           // the converter ended, and its exit code
    int done, total, failed;
    char current[32];
    char failure[200];          // the first course that failed
    char error[200];            // the converter's fatal line ("error ...")
    int cancel;                 // the player cancelled
    unsigned long long cancelAt;
    pthread_t reader;
};

/** A pack's state (the game's thread, but scan results under gLock). */
struct PackState {
    Run run;
    int known;                  // the manifest was read
    int have, missing;
    char converter[72];
    unsigned int megabytes;
    char image[1024];           // the image to convert from: remembered or found
    int imageFound, imageGone;
    char message[200];
    int error;
    int picking;
};

pthread_mutex_t gLock = PTHREAD_MUTEX_INITIALIZER;
PackState gPack[kPcPackCount];
int gStarted;
volatile int gSearchDone;   // the search's results are in (gLock)
char gVersion[72];              // the converter's (Search)
unsigned int gGen = 1;
int gAvailable = -1;
char gPython[1024], gScript[1024], gRoot[1024];
int gPickPack = -1;
int gThumbsTried;               // round TH: the thumbnails were checked since the packs last changed
char gScrub[kPcPackCount][2][1024];     // the images' paths the search saw, for the log's scrub (the game's thread)
int gScrubbed;

void Lock()
{
    pthread_mutex_lock(&gLock);
}

void Unlock()
{
    pthread_mutex_unlock(&gLock);
}

void Bump()
{
    __sync_fetch_and_add(&gGen, 1);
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

/** Reads pack @p pack's manifest.json and folder size into its state. */
void ReadManifest(int pack)
{
    PackState* s = &gPack[pack];
    char path[1100];
    unsigned char* data = 0;
    unsigned int size = 0;
    s->known = 1;
    s->have = s->missing = 0;
    s->converter[0] = 0;
    s->megabytes = 0;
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
    // the folder's size: its worlds and pictures
    struct Sum {
        unsigned long long bytes;
        static void Add(const SaveFsInfo* e, void* ctx) { ((Sum*)ctx)->bytes += e->isDir ? 0 : e->size; }
    } sum = {0};
    PackDir(pack, path, sizeof path, SAVEFS_SEP "DATA" SAVEFS_SEP "WORLDS");
    SaveFsList(path, Sum::Add, &sum);
    s->megabytes = (unsigned int)((sum.bytes + (1u << 19)) >> 20);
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
    li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;     // the game's end ends the converter
    if (c->job)
        SetInformationJobObject(c->job, JobObjectExtendedLimitInformation, &li, sizeof li);
    HANDLE inherit[2] = {inRead, outWrite};
    SIZE_T attrSize = 0;
    InitializeProcThreadAttributeList(0, 1, 0, &attrSize);
    char attrBuf[256];
    LPPROC_THREAD_ATTRIBUTE_LIST attrs = attrSize <= sizeof attrBuf ? (LPPROC_THREAD_ATTRIBUTE_LIST)attrBuf : 0;
    int ok = attrs && InitializeProcThreadAttributeList(attrs, 1, 0, &attrSize)
             && UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit, sizeof inherit, 0, 0);
    STARTUPINFOEXW si;
    memset(&si, 0, sizeof si);
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = inRead;
    si.StartupInfo.hStdOutput = outWrite;
    si.StartupInfo.hStdError = outWrite;
    si.lpAttributeList = attrs;
    PROCESS_INFORMATION pi;
    memset(&pi, 0, sizeof pi);
    ok = ok && CreateProcessW(0, cmd, 0, 0, TRUE,
                              CREATE_SUSPENDED | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT
                                  | (env ? CREATE_UNICODE_ENVIRONMENT : 0),
                              env ? EnvBlock(env) : 0, 0, &si.StartupInfo, &pi);
    if (attrs)
        DeleteProcThreadAttributeList(attrs);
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
    if (c->job && !AssignProcessToJobObject(c->job, pi.hProcess))
        HostLog("packs", "the converter is not in the game's job (it may outlive a crash)");
    ResumeThread(pi.hThread);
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

/** Closes the child's stdin: the converter cancels (--cancel-on-eof). */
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

/** The converter's argv: the interpreter, -I, the script, then @p args (0-terminated) into @p argv (32 slots). */
void ConverterArgv(const char** argv, const char* const* args)
{
    int n = 0;
    argv[n++] = gPython;
    argv[n++] = "-I";
    argv[n++] = gScript;
    for (int i = 0; args[i] && n < 31; i++)
        argv[n++] = args[i];
    argv[n] = 0;
}

// ---- the search: the converter's version, the images -------------------------------------------------------------

/** 1 when @p name ends in a disc image's extension. */
int ImageName(const char* name)
{
    const char* dot = strrchr(name, '.');
    static const char* const kExt[] = {".iso", ".bin", ".cue", ".img"};
    if (!dot)
        return 0;
    for (unsigned i = 0; i < sizeof kExt / sizeof kExt[0]; i++) {
        const char* e = kExt[i];
        size_t k = 0;
        while (e[k] && (dot[k] | 0x20) == e[k])
            k++;
        if (!e[k] && !dot[k])
            return 1;
    }
    return 0;
}

struct Found {
    char path[kPcPackCount][1024];
};

/** Identifies @p path; a pack's disc that none was found for yet is kept in @p f. */
void Consider(const char* path, Found* f)
{
    PlatDiscId id;
    char why[200];
    if (!PlatDiscIdentify(path, &id, why, sizeof why))
        return;
    for (int p = 0; p < kPcPackCount; p++) {
        if (!Managed(p) || strcmp(id.serial, kPacks[p].serial) || f->path[p][0])
            continue;
        if (p == kPcPackTricky && id.sector != 2048)
            continue;                   // the Tricky importer reads .iso images only
        char bin[1024];
        PlatDiscCueImage(path, bin, sizeof bin);        // a .cue: remember its .bin
        snprintf(f->path[p], sizeof f->path[p], "%s", bin);
    }
}

struct DirWalk {
    const char* dir;
    Found* found;
    int depth;
    char sub[16][1024];
    int nsub;
};

void WalkEntry(const SaveFsInfo* e, void* ctx)
{
    DirWalk* w = (DirWalk*)ctx;
    char path[1100];
    if (e->name[0] == '.')
        return;
    snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s", w->dir, e->name);
    if (e->isDir) {
        if (w->depth == 0 && w->nsub < 16)
            snprintf(w->sub[w->nsub++], sizeof w->sub[0], "%s", path);
        return;
    }
    if (ImageName(e->name) && e->size >= 64 * 2048u)
        Consider(path, w->found);
}

/** The worker: the converter's version, then the images (remembered, else beside the SSX 3 image). */
void* Search(void*)
{
    char line[256] = "";
    const char* args[] = {"--version", 0};
    const char* argv[32];
    Child c;
    ConverterArgv(argv, args);
    if (ChildStart(&c, argv)) {
        ChildCloseIn(&c);
        char got[256];
        while (ChildLine(&c, got, sizeof got))
            if (strlen(got) == 64)
                snprintf(line, sizeof line, "%s", got);
        int code = ChildWait(&c);
        if (code != 0 || !line[0])
            HostLog("packs", "the converter's version is unknown (exit %d)", code);
    } else {
        HostLog("packs", "the converter does not start");
    }
    Found found;
    memset(&found, 0, sizeof found);
    char remembered[kPcPackCount][1024];
    int gone[kPcPackCount] = {0};
    for (int p = 0; p < kPcPackCount; p++) {
        remembered[p][0] = 0;
        if (!Managed(p) || !PlatDiscIniGet(kPacks[p].iniKey, remembered[p], sizeof remembered[p]))
            continue;
        snprintf(gScrub[p][0], sizeof gScrub[p][0], "%s", remembered[p]);
        Found one;
        memset(&one, 0, sizeof one);
        Consider(remembered[p], &one);
        if (one.path[p][0])
            snprintf(found.path[p], sizeof found.path[p], "%s", one.path[p]);
        else
            gone[p] = 1;
    }
    const char* iso = getenv("SSX3_ISO");
    int foundBeside[kPcPackCount] = {0};
    if (iso && *iso && (!found.path[kPcPackSsx][0] || !found.path[kPcPackTricky][0])) {
        char dir[1024];
        snprintf(dir, sizeof dir, "%s", iso);
        char* slash = strrchr(dir, '/');
#ifdef _WIN32
        char* back = strrchr(dir, '\\');
        if (!slash || (back && back > slash))
            slash = back;
#endif
        if (slash) {
            *slash = 0;
            Found before = found;
            DirWalk w;
            memset(&w, 0, sizeof w);
            w.dir = dir;
            w.found = &found;
            SaveFsList(dir, WalkEntry, &w);
            for (int i = 0; i < w.nsub; i++) {
                DirWalk sub;
                memset(&sub, 0, sizeof sub);
                sub.dir = w.sub[i];
                sub.found = &found;
                sub.depth = 1;
                SaveFsList(w.sub[i], WalkEntry, &sub);
            }
            for (int p = 0; p < kPcPackCount; p++)
                foundBeside[p] = found.path[p][0] && !before.path[p][0];
        }
    }
    Lock();
    snprintf(gVersion, sizeof gVersion, "%s", line);
    for (int p = 0; p < kPcPackCount; p++) {
        if (!Managed(p))
            continue;
        PackState* s = &gPack[p];
        if (found.path[p][0] && !s->image[0]) {
            snprintf(s->image, sizeof s->image, "%s", found.path[p]);
            snprintf(gScrub[p][1], sizeof gScrub[p][1], "%s", found.path[p]);
        }
        s->imageFound = foundBeside[p];
        s->imageGone = gone[p] && !found.path[p][0];
    }
    gSearchDone = 1;
    Unlock();
    HostLog("packs", "converter %.16s; images: SSX (2000) %s, SSX Tricky %s", line[0] ? line : "(unknown)",
            found.path[kPcPackSsx][0] ? (foundBeside[kPcPackSsx] ? "found beside SSX 3's" : "remembered") : "none",
            found.path[kPcPackTricky][0] ? (foundBeside[kPcPackTricky] ? "found beside SSX 3's" : "remembered")
                                         : "none");
    Bump();
    return 0;
}

// ---- a conversion -------------------------------------------------------------------------------------------------

struct ReaderArg {
    int pack;
};
ReaderArg gReaderArg[kPcPackCount];

/** The reader thread: the converter's progress lines into the pack's run, then its exit code. */
void* Reader(void* arg)
{
    int pack = ((ReaderArg*)arg)->pack;
    Run* r = &gPack[pack].run;
    char line[512];
    while (ChildLine(&r->child, line, sizeof line)) {
        int i = 0, n = 0;
        char engine[32] = "", rest[256] = "";
        Lock();
        if (sscanf(line, "pack %*s %d", &n) == 1) {
            r->total = n;
        } else if (sscanf(line, "course %d %d %31s %255[^\n]", &i, &n, engine, rest) >= 3) {
            snprintf(r->current, sizeof r->current, "%s", rest[0] ? rest : engine);
            r->total = n;
        } else if (sscanf(line, "done %d %d", &i, &n) == 2 || sscanf(line, "skip %d %d", &i, &n) == 2) {
            r->done = i;
            r->current[0] = 0;
        } else if (sscanf(line, "failed %d %d %31s %255[^\n]", &i, &n, engine, rest) >= 3) {
            r->done = i;
            r->failed++;
            if (!r->failure[0])         // the reason is in the log (the panel holds 4 short lines)
                snprintf(r->failure, sizeof r->failure, "%s failed", r->current[0] ? r->current : engine);
            r->current[0] = 0;
        } else if (!strncmp(line, "error ", 6)) {
            snprintf(r->error, sizeof r->error, "%s", line + 6);
        }
        Unlock();
        HostLog("packs", "converter: %s", line);
        Bump();
    }
    int code = ChildWait(&r->child);
    Lock();
    r->exited = 1;
    r->code = code;
    Unlock();
    Bump();
    return 0;
}

void StopThumbRun();                    // (the thumbnails' run, below)

/** Starts converting pack @p pack from @p image. @return 1, or 0 with the message set */
int StartConvert(int pack, const char* image)
{
    PackState* s = &gPack[pack];
    char out[1100], log[1100];
    if (s->run.active)
        return 0;
    PackDir(pack, out, sizeof out, "");
    PackDir(pack, log, sizeof log, ".log");
    SaveFsMkdirs(gRoot);
    // the thumbnails' run (another process) has the packs' files open too: Windows refuses to delete them (WinError
    // 32 in the converter's place_course); it ends first and runs again after the conversion (PcPackmanThumbs)
    StopThumbRun();
    // the pack's files leave the overlay while they are rewritten (open handles closed; the menu hides its courses)
    if (PlatOverlayUnfill(out) > 0)
        PcPacksRescan();
    const char* args[] = {"--pack", kPacks[pack].id, "--image", image, "--out", out, "--log", log, "--progress",
                          "--cancel-on-eof", 0};
    const char* argv[32];
    ConverterArgv(argv, args);
    Run* r = &s->run;
    memset(r, 0, sizeof *r);
    r->total = 0;
    s->message[0] = 0;
    s->error = 0;
    if (!ChildStart(&r->child, argv)) {
        snprintf(s->message, sizeof s->message, "The converter did not start: the game's converter folder is "
                 "missing or damaged. Unzip the game again.");
        s->error = 1;
        if (Exists(out, 1))
            PlatOverlayFill(out), PcPacksRescan();
        Bump();
        return 0;
    }
    r->active = 1;
    gReaderArg[pack].pack = pack;
    if (pthread_create(&r->reader, 0, Reader, &gReaderArg[pack]) != 0) {
        ChildKill(&r->child);
        ChildWait(&r->child);
        r->active = 0;
        snprintf(s->message, sizeof s->message, "The converter could not be followed (no thread).");
        s->error = 1;
        Bump();
        return 0;
    }
    pthread_detach(r->reader);
    HostLog("packs", "converting %s from %s into %s", kPacks[pack].name,
            pack == kPcPackTricky ? "<tricky disc>" : "<ssx disc>", out);
    Bump();
    return 1;
}

/** The end of pack @p pack's conversion (the game's thread): its outcome, the overlay and the registry. */
void FinishConvert(int pack)
{
    PackState* s = &gPack[pack];
    Run r;
    char out[1100];
    Lock();
    r = s->run;
    s->run.active = 0;
    Unlock();
    PackDir(pack, out, sizeof out, "");
    ReadManifest(pack);
    if (Exists(out, 1) && s->have > 0) {
        PlatOverlayFill(out);
        PcPacksRescan();
        gThumbsTried = 0;               // round TH: the new courses' thumbnails (PcPackmanThumbs)
    }
    const Pack* p = &kPacks[pack];
    s->error = 0;
    if (r.cancel || r.code == 3) {
        int n = 0;
        while (p->codes[n])
            n++;
        snprintf(s->message, sizeof s->message, "Cancelled: %d of %d courses are here. Add the rest any time.",
                 s->have, n);
    } else if (r.code == 2 || (r.error[0] && !s->have)) {
        snprintf(s->message, sizeof s->message, "%s", r.error[0] ? r.error : "The disc image was not converted.");
        s->error = 1;
    } else if (r.code == 0) {
        snprintf(s->message, sizeof s->message, "%d %s courses added (%u MB).", s->have, p->name, s->megabytes);
    } else {                            // the menu's help line shows the log's path (error 2)
        char more[24] = "";
        int n = 0;
        while (p->codes[n])
            n++;
        if (r.failed > 1)
            snprintf(more, sizeof more, " (and %d more)", r.failed - 1);
        snprintf(s->message, sizeof s->message, "%s%s; %d of %d courses are here. The log's path is below.",
                 r.failure[0] ? r.failure : r.code < 0 ? "The converter stopped" : "The converter failed", more,
                 s->have, n);
        s->error = 2;
    }
    HostLog("packs", "%s: converter exit %d (%d done, %d failed%s): %d courses in place", p->name, r.code, r.done,
            r.failed, r.cancel ? ", cancelled" : "", s->have);
    Bump();
}

/** Checks @p path as pack @p pack's disc. @return 1, or 0 with a sentence for the player in @p why */
int CheckDisc(int pack, const char* path, char* why, int cap)
{
    PlatDiscId id;
    const Pack* p = &kPacks[pack];
    char reason[200];
    if (!PlatDiscIdentify(path, &id, reason, sizeof reason)) {
        snprintf(why, cap, "%s", reason);
        return 0;
    }
    if (!strcmp(id.serial, p->serial)) {
        if (pack == kPcPackTricky && id.sector != 2048) {
            snprintf(why, cap, "This SSX Tricky image is a raw .bin: save the disc as an .iso instead.");
            return 0;
        }
        return 1;
    }
    if (!strcmp(id.serial, "SLUS_207.72"))
        snprintf(why, cap, "That is SSX 3's own disc, not %s. Choose your %s disc image.", p->name, p->name);
    else if (!strcmp(id.serial, kPacks[pack ^ 1].serial))
        snprintf(why, cap, "That is %s, not %s. Add it in the %s tab.", kPacks[pack ^ 1].name, p->name,
                 pack == kPcPackTricky ? "SSX 2000" : "Tricky");
    else if (id.game == p->game)
        snprintf(why, cap, "That is %s for another region (%s). Only the USA disc (%s) works for now.", p->name,
                 id.serial, p->serialShown);
    else
        snprintf(why, cap, "That disc (%s) is not %s.", id.serial, p->name);
    return 0;
}

/** The file dialog's (or SSX3_PACK_PICK's) answer for pack @p pack: check it, remember it, convert. */
void Picked(int pack, const char* path)
{
    PackState* s = &gPack[pack];
    char why[240], image[1024];
    s->picking = 0;
    PlatDiscCueImage(path, image, sizeof image);
    PlatLogScrubAdd(image, pack == kPcPackTricky ? "<tricky disc>" : "<ssx disc>");
    PlatLogScrubAdd(path, pack == kPcPackTricky ? "<tricky disc>" : "<ssx disc>");
    if (!CheckDisc(pack, path, why, sizeof why)) {
        snprintf(s->message, sizeof s->message, "%s", why);
        s->error = 1;
        HostLog("packs", "%s: the picked image is refused: %s", kPacks[pack].name, why);
        Bump();
        return;
    }
    Lock();
    snprintf(s->image, sizeof s->image, "%s", image);
    s->imageFound = s->imageGone = 0;
    Unlock();
    PlatDiscIniSet(kPacks[pack].iniKey, image);
    StartConvert(pack, image);
}

} // namespace

// ---- round TH: the thumbnails' run (pc/tracks/thumbs.h; docs/tracks/THUMBNAILS.md section 4) ----------------------

namespace {

/** How long the thumbnails' run may take before it is ended (ns): 20 courses take about 4 minutes. */
const unsigned long long kThumbRunNs = 15ull * 60 * 1000000000ull;
/** Round TL: how long a conversion or a removal waits for the run's end after ending it (ns; it takes < 1 s). */
const unsigned long long kThumbStopNs = 5000000000ull;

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

/**
 * Round TL: ends the thumbnails' run, if one runs, before a conversion or a removal replaces the packs' files: its
 * process has them open, and Windows refuses to delete a file another process has open (WinError 32 in the
 * converter's place_course). Waits for its end on the game's thread (at most kThumbStopNs). The thumbnails made so
 * far stay; the courses still lacking theirs get them at the next run (gThumbsTried cleared: PcPackmanThumbs starts it
 * once no conversion runs: after the conversion, or at once after a removal).
 */
void StopThumbRun()
{
    ThumbRun* r = &gThumbRun;
    if (!r->active)
        return;
    const unsigned long long t0 = HostMonotonicNs();
    ThumbKill();
    int exited = 0;
    for (;;) {
        Lock();
        exited = r->exited;
        Unlock();
        if (exited || HostMonotonicNs() - t0 > kThumbStopNs)
            break;
        HostSleepNs(10000000ull);
    }
    HostLog("thumbs", "the thumbnails' run stopped for the packs' files (%d made): %s after %u ms", r->made,
            exited ? "ended" : "still ending", (unsigned)((HostMonotonicNs() - t0) / 1000000ull));
    if (exited)
        r->active = 0;
    PcUiThumbReload(0);
    gThumbsTried = 0;
}

/** A pack's conversion runs: the thumbnails' run waits for its end (it would hold the files being replaced). */
int AnyConvertActive()
{
    int any = 0;
    Lock();
    for (int p = 0; p < kPcPackCount; p++)
        any |= gPack[p].run.active;
    Unlock();
    return any;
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
    if (gThumbsTried || getenv("SSX3_THUMBS") || getenv("SSX3_DEDICATED") || AnyConvertActive())
        return 0;
    gThumbsTried = 1;
    const char* off = getenv("SSX3_THUMBS_RUN");    // 0: never (tests)
    if (off && *off == '0')
        return 0;
    int stale = StaleThumbs();
    return stale > 0 && StartThumbRun(stale);
}

extern "C" int PcPackmanAvailable(void)
{
    if (gAvailable >= 0)
        return gAvailable;
    gAvailable = 0;
    if (getenv("SSX3_MOUNTS"))
        return 0;
    const char* script = getenv("SSX3_CONVERTER");
    const char* python = getenv("SSX3_PYTHON");
#ifdef _WIN32
    char dir[1024];
#endif
    if (script && *script) {
        snprintf(gScript, sizeof gScript, "%s", script);
#ifdef _WIN32
        if (!python && ExeDir(dir, sizeof dir))
            snprintf(gPython, sizeof gPython, "%sconverter\\python\\python.exe", dir);
#else
        snprintf(gPython, sizeof gPython, "%s", python && *python ? python : "python3");
#endif
    } else {
#ifdef _WIN32
        if (!ExeDir(dir, sizeof dir))
            return 0;
        snprintf(gScript, sizeof gScript, "%sconverter\\tools\\tracks\\convert_pack.py", dir);
        snprintf(gPython, sizeof gPython, "%sconverter\\python\\python.exe", dir);
#else
        return 0;                       // Linux: SSX3_CONVERTER only (the race server and tests)
#endif
    }
    if (python && *python)
        snprintf(gPython, sizeof gPython, "%s", python);
    if (!Exists(gScript, 0))
        return 0;
#ifdef _WIN32
    if (!Exists(gPython, 0))
        return 0;
#endif
    FindRoot();
    gAvailable = 1;
    HostLog("packs", "the Track Packs converter is here (packs in %s)", gRoot);
    return 1;
}

extern "C" void PcPackmanStart(void)
{
    if (gStarted || !PcPackmanAvailable())
        return;
    gStarted = 1;
    for (int p = 0; p < kPcPackCount; p++)
        if (Managed(p))
            ReadManifest(p);
    pthread_t t;
    if (pthread_create(&t, 0, Search, 0) == 0)
        pthread_detach(t);
    else
        gSearchDone = 1;
    Bump();
}

extern "C" void PcPackmanPoll(void)
{
    if (!gStarted)
        return;
    if (gSearchDone && !gScrubbed) {    // the log never names the images (host/plat/logfile.h)
        gScrubbed = 1;
        for (int p = 0; p < kPcPackCount; p++)
            for (int k = 0; k < 2; k++)
                if (gScrub[p][k][0])
                    PlatLogScrubAdd(gScrub[p][k], p == kPcPackTricky ? "<tricky disc>" : "<ssx disc>");
    }
    for (int p = 0; p < kPcPackCount; p++) {
        if (!Managed(p))
            continue;
        Run* r = &gPack[p].run;
        Lock();
        int finished = r->active && r->exited;
        int stuck = r->active && !r->exited && r->cancel && HostMonotonicNs() - r->cancelAt > kCancelGraceNs;
        Unlock();
        if (stuck) {
            HostLog("packs", "%s: the converter did not stop on its own: ended", kPacks[p].name);
            ChildKill(&r->child);
            Lock();
            r->cancelAt = HostMonotonicNs();
            Unlock();
        }
        if (finished)
            FinishConvert(p);
    }
    if (gPickPack >= 0) {
        char path[1024];
        int st = PlatWindowPickResult(path, sizeof path);
        if (st) {
            int pack = gPickPack;
            gPickPack = -1;
            if (st > 0) {
                Picked(pack, path);
            } else {
                gPack[pack].picking = 0;
                Bump();
            }
        }
    }
}

extern "C" unsigned int PcPackmanGeneration(void)
{
    return gGen;
}

extern "C" void PcPackmanGet(int pack, PcPackmanInfo* out)
{
    memset(out, 0, sizeof *out);
    if (!Managed(pack))
        return;
    PackState* s = &gPack[pack];
    const Pack* p = &kPacks[pack];
    while (out->courses < 12 && p->codes[out->courses])
        out->courses++;
    if (!s->known)
        ReadManifest(pack);
    Lock();
    out->have = s->have;
    out->megabytes = s->megabytes;
    out->image = s->image[0] != 0;
    out->imageFound = s->imageFound;
    out->imageGone = s->imageGone;
    const char* base = s->image;
    for (const char* c = s->image; *c; c++)
        if (*c == '/' || *c == '\\')
            base = c + 1;
    snprintf(out->imageName, sizeof out->imageName, "%s", base);
    snprintf(out->message, sizeof out->message, "%s", s->message);
    out->error = s->error;
    out->picking = s->picking;
    out->scanning = !gSearchDone;
    if (s->run.active) {
        out->state = kPcPackmanConverting;
        out->done = s->run.done;
        out->total = s->run.total ? s->run.total : out->courses;
        snprintf(out->current, sizeof out->current, "%s", s->run.current);
    } else if (!s->have) {
        out->state = kPcPackmanNone;
    } else if (gVersion[0] && strcmp(gVersion, s->converter)) {
        out->state = kPcPackmanOutdated;
    } else if (s->missing || s->have < out->courses) {
        out->state = kPcPackmanPartial;
    } else {
        out->state = kPcPackmanReady;
    }
    Unlock();
}

extern "C" int PcPackmanAdd(int pack)
{
    if (!Managed(pack) || !PcPackmanAvailable())
        return 0;
    char image[1024];
    Lock();
    snprintf(image, sizeof image, "%s", gPack[pack].image);
    Unlock();
    if (!image[0])
        return 0;
    char why[240];
    if (!CheckDisc(pack, image, why, sizeof why)) {     // moved or changed since it was found
        PackState* s = &gPack[pack];
        snprintf(s->message, sizeof s->message, "%s", why);
        s->error = 1;
        Lock();
        s->image[0] = 0;
        s->imageGone = 1;
        s->imageFound = 0;
        Unlock();
        Bump();
        return 0;
    }
    PlatDiscIniSet(kPacks[pack].iniKey, image);
    return StartConvert(pack, image);
}

extern "C" int PcPackmanPick(int pack)
{
    if (!Managed(pack) || !PcPackmanAvailable() || gPack[pack].run.active || gPickPack >= 0)
        return 0;
    const char* test = getenv("SSX3_PACK_PICK");
    static int sAnswered;
    if (test && !sAnswered) {           // tests: answers the dialog once ("cancel": the player cancels)
        sAnswered = 1;
        HostLog("packs", "SSX3_PACK_PICK answers the file dialog");
        if (strcmp(test, "cancel"))
            Picked(pack, test);
        return 1;
    }
    char title[96], folder[1024] = "";
    snprintf(title, sizeof title, "Choose your %s disc image (USA)", kPacks[pack].name);
    const char* iso = getenv("SSX3_ISO");
    if (iso) {
        snprintf(folder, sizeof folder, "%s", iso);
        char* cut = strrchr(folder, SAVEFS_SEP[0]);
        if (cut)
            cut[1] = 0;
        else
            folder[0] = 0;
    }
    if (!PlatWindowPickFile(title, folder[0] ? folder : 0)) {
        PackState* s = &gPack[pack];
        snprintf(s->message, sizeof s->message, "No file dialog here (a hidden run). Set SSX3_PACK_PICK.");
        s->error = 1;
        Bump();
        return 0;
    }
    gPickPack = pack;
    gPack[pack].picking = 1;
    Bump();
    return 1;
}

extern "C" void PcPackmanCancel(int pack)
{
    if (!Managed(pack))
        return;
    Run* r = &gPack[pack].run;
    Lock();
    int go = r->active && !r->exited && !r->cancel;
    if (go) {
        r->cancel = 1;
        r->cancelAt = HostMonotonicNs();
    }
    Unlock();
    if (go) {
        ChildCloseIn(&r->child);
        HostLog("packs", "%s: cancel asked", kPacks[pack].name);
        Bump();
    }
}

extern "C" int PcPackmanRemove(int pack)
{
    if (!Managed(pack) || gPack[pack].run.active)
        return 0;
    char out[1100], work[1100], log[1100];
    PackDir(pack, out, sizeof out, "");
    PackDir(pack, work, sizeof work, ".work");
    PackDir(pack, log, sizeof log, ".log");
    StopThumbRun();                     // (its process has the pack's files open: StartConvert)
    PlatOverlayUnfill(out);
    PcPacksRescan();
    int ok = !Exists(out, 1) || SaveFsRemoveTree(out) == 0;
    if (Exists(work, 1))
        SaveFsRemoveTree(work);
    SaveFsRemove(log);
    PackState* s = &gPack[pack];
    ReadManifest(pack);
    if (ok)
        snprintf(s->message, sizeof s->message, "%s's courses were removed. Your disc image stays where it is.",
                 kPacks[pack].name);
    else
        snprintf(s->message, sizeof s->message, "Not every file could be removed: %s", SaveFsError());
    s->error = !ok;
    HostLog("packs", "%s removed%s", kPacks[pack].name, ok ? "" : " (in part)");
    Bump();
    return ok;
}

extern "C" const char* PcPackmanConverterVersion(void)
{
    return gVersion;
}

extern "C" const char* PcPackmanLogShown(int pack)
{
    static char shown[kPcPackCount][160];
    if (!Managed(pack))
        return "";
    const char* env = getenv("SSX3_PACKS_DIR");
    if (!env && !getenv("SSX3_SAVE_DIR")) {
#ifdef _WIN32
        snprintf(shown[pack], sizeof shown[pack], "%%LOCALAPPDATA%%\\SSX3\\TrackPacks\\%s.log", kPacks[pack].id);
        return shown[pack];
#endif
    }
    snprintf(shown[pack], sizeof shown[pack], "TrackPacks" SAVEFS_SEP "%s.log", kPacks[pack].id);
    return shown[pack];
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

extern "C" void PcPackmanReservations(void (*reserve)(const char* path))
{
    if (!PcPackmanAvailable())
        return;
    for (int p = 0; p < kPcPackCount; p++)
        for (int c = 0; Managed(p) && kPacks[p].codes[c]; c++)
            for (unsigned e = 0; e < sizeof kTrackFiles / sizeof kTrackFiles[0]; e++) {
                char path[64];
                snprintf(path, sizeof path, "/DATA/WORLDS/%s%s%s", kPacks[p].prefix, kPacks[p].codes[c],
                         kTrackFiles[e]);
                reserve(path);
            }
}
