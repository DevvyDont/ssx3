// Host platform layer: the log file (round HD, 2026-12-08): stderr teed into a scrubbed file (logfile.h). Never
// compiled by the PS2 build.
#include "logfile.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#define LF_READ _read
#define LF_WRITE _write
#else
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#define LF_READ read
#define LF_WRITE write
#endif

enum {
    kLogKeep = 5,                   ///< log files kept (the new one included)
    kLogList = 64,                  ///< old ones looked at
    kLineMax = 4096,                ///< a line longer than this is cut into pieces
    kTailLines = 200,               ///< lines the crash report gets
    kTailLen = 256,                 ///< a tail line's room (longer ones cut)
    kNeedles = 8,
    kNeedleLen = 520
};

static int gOn;                     // the tee runs
static int gStarted;                // PlatLogFileStart ran
static int gOrigFd = -1;            // stderr before the tee (the console)
#ifdef _WIN32
static int gErrFd = 2;              // the descriptor the stderr stream writes to (ErrFd), which the tee takes
#endif
static int gReadFd = -1;            // the pipe's reading end (the thread's)
static FILE* gFile;
static char gShownPath[600];        // the file's path, scrubbed
static volatile int gDone;          // the thread read the pipe to its end and wrote it all
static pthread_t gThread;
static pthread_mutex_t gMu = PTHREAD_MUTEX_INITIALIZER;     // the tail
static pthread_mutex_t gNeedleMu = PTHREAD_MUTEX_INITIALIZER;   // the needles
static struct {
    char text[kNeedleLen];
    char as[24];
    int len;
} gNeedle[kNeedles];
static int gNeedles;
static char gTail[kTailLines][kTailLen];
static int gTailNext, gTailCount;

/** Locks @p mu, waiting at most about 50 ms (a crash's report: its holder may be the thread that crashed). */
static int LockSoon(pthread_mutex_t* mu)
{
    for (int k = 0; pthread_mutex_trylock(mu) != 0; k++) {
        if (k == 50)
            return 0;
#ifdef _WIN32
        Sleep(1);
#else
        usleep(1000);
#endif
    }
    return 1;
}

static int SameChar(char a, char b)
{
#ifdef _WIN32
    if (a >= 'A' && a <= 'Z')
        a = (char)(a - 'A' + 'a');
    if (b >= 'A' && b <= 'Z')
        b = (char)(b - 'A' + 'a');
    if (a == '/')
        a = '\\';
    if (b == '/')
        b = '\\';
#endif
    return a == b;
}

static void AddNeedle(const char* text, const char* as)
{
    int i, n = text ? (int)strlen(text) : 0;
    while (n > 1 && (text[n - 1] == '\\' || text[n - 1] == '/'))
        n--;                        // (a folder: its slash is the line's own)
    if (n < 3 || n >= kNeedleLen)
        return;
    pthread_mutex_lock(&gNeedleMu);
    for (i = 0; i < gNeedles; i++)
        if (gNeedle[i].len == n && !strncmp(gNeedle[i].text, text, (size_t)n))
            break;
    if (i == gNeedles && gNeedles < kNeedles) {
        memcpy(gNeedle[i].text, text, (size_t)n);
        gNeedle[i].text[n] = 0;
        gNeedle[i].len = n;
        snprintf(gNeedle[i].as, sizeof gNeedle[i].as, "%s", as);
        // the longer first: a disc image inside the profile folder is <disc>, not %USERPROFILE%\...
        for (; i > 0 && gNeedle[i - 1].len < gNeedle[i].len; i--) {
            char tmp[sizeof gNeedle[0]];
            memcpy(tmp, &gNeedle[i - 1], sizeof tmp);
            memcpy(&gNeedle[i - 1], &gNeedle[i], sizeof tmp);
            memcpy(&gNeedle[i], tmp, sizeof tmp);
        }
        gNeedles++;
    }
    pthread_mutex_unlock(&gNeedleMu);
}

void PlatLogScrubAdd(const char* text, const char* as)
{
    AddNeedle(text, as);
}

int PlatLogScrub(const char* in, char* out, int size)
{
    int o = 0, i, k;
    if (size <= 0)
        return 0;
    if (!LockSoon(&gNeedleMu)) {
        snprintf(out, (size_t)size, "(a line not shown: the scrubbing was busy)");
        return (int)strlen(out);
    }
    for (i = 0; in[i] && o < size - 1;) {
        for (k = 0; k < gNeedles; k++) {
            int j = 0;
            while (j < gNeedle[k].len && in[i + j] && SameChar(in[i + j], gNeedle[k].text[j]))
                j++;
            if (j == gNeedle[k].len)
                break;
        }
        if (k < gNeedles) {
            int a = (int)strlen(gNeedle[k].as);
            if (o + a >= size - 1)
                break;
            memcpy(out + o, gNeedle[k].as, (size_t)a);
            o += a;
            i += gNeedle[k].len;
        } else {
            out[o++] = in[i++];
        }
    }
    pthread_mutex_unlock(&gNeedleMu);
    out[o] = 0;
    return o;
}

/** One line of stderr (without its newline): scrubbed into the file and the tail. */
static void PutLine(const char* line)
{
    static char clean[kLineMax + 512];
    int n = PlatLogScrub(line, clean, (int)sizeof clean);
    if (gFile) {
        fwrite(clean, 1, (size_t)n, gFile);
#ifdef _WIN32
        fputs("\r\n", gFile);         // (Notepad's own line ends)
#else
        fputc('\n', gFile);
#endif
        fflush(gFile);
    }
    pthread_mutex_lock(&gMu);
    snprintf(gTail[gTailNext], kTailLen, "%s", clean);
    gTailNext = (gTailNext + 1) % kTailLines;
    if (gTailCount < kTailLines)
        gTailCount++;
    pthread_mutex_unlock(&gMu);
}

static void* Drain(void* arg)
{
    static char buf[4096], line[kLineMax + 1];
    int len = 0;
    (void)arg;
    for (;;) {
        int n = (int)LF_READ(gReadFd, buf, sizeof buf);
        if (n <= 0)
            break;                  // the writing end closed (the process ends)
        if (gOrigFd >= 0)
            (void)!LF_WRITE(gOrigFd, buf, (unsigned int)n);     // the console as before
        for (int i = 0; i < n; i++) {
            if (buf[i] == '\r')
                continue;
            if (buf[i] != '\n' && len < kLineMax) {
                line[len++] = buf[i];
                continue;
            }
            line[len] = 0;
            PutLine(line);
            len = 0;
            if (buf[i] != '\n')
                line[len++] = buf[i];
        }
    }
    if (len) {
        line[len] = 0;
        PutLine(line);
    }
    gDone = 1;
    return NULL;
}

void PlatLogFileDrain(void)
{
    static int drained;
    if (!gOn || drained)
        return;
    drained = 1;
    fflush(stderr);
    // stderr back on the console: the pipe's only writing end closes, so the thread reads it to its end
#ifdef _WIN32
    _dup2(gOrigFd, gErrFd);
    SetStdHandle(STD_ERROR_HANDLE, (HANDLE)_get_osfhandle(gErrFd));
#else
    dup2(gOrigFd, 2);
#endif
    for (int i = 0; i < 50 && !gDone; i++) {
#ifdef _WIN32
        Sleep(10);
#else
        usleep(10000);
#endif
    }
}

static void AtExit(void)
{
    PlatLogFileDrain();
}

int PlatLogFileTail(char* out, int size)
{
    int o = 0, k;
    if (size <= 0)
        return 0;
    if (!LockSoon(&gMu)) {
        out[0] = 0;
        return 0;
    }
    for (k = 0; k < gTailCount; k++) {
        const char* l = gTail[(gTailNext - gTailCount + k + kTailLines) % kTailLines];
        int n = (int)strlen(l);
        if (o + n + 2 > size)
            break;
        memcpy(out + o, l, (size_t)n);
        o += n;
        out[o++] = '\n';
    }
    pthread_mutex_unlock(&gMu);
    out[o] = 0;
    return o;
}

const char* PlatLogFilePath(void)
{
    return gShownPath;
}

/** The old files: "ssx3-YYYYMMDD-HHMMSS.log" sort by time; the oldest go until kLogKeep - 1 are left (OpenIn). */
static int ByName(const void* a, const void* b)
{
    return strcmp((const char*)a, (const char*)b);
}

#ifdef _WIN32
static int ByNameW(const void* a, const void* b)
{
    return wcscmp((const wchar_t*)a, (const wchar_t*)b);
}

/** Opens the file in folder @p dir (wide); its shown path is @p shownDir's, scrubbed. @return the FILE, or NULL */
static FILE* OpenIn(const wchar_t* dir, const char* shownDir)
{
    static wchar_t names[kLogList][64];
    wchar_t pat[MAX_PATH + 16], path[MAX_PATH + 64], wname[64];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    int n = 0, i;
    char name[64], shown[sizeof gShownPath];
    time_t now = time(NULL);
    struct tm tmv = *localtime(&now);

    swprintf(pat, MAX_PATH + 16, L"%ls\\ssx3-*.log", dir);
    h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (n < kLogList && wcslen(fd.cFileName) < 60)
                wcscpy(names[n++], fd.cFileName);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    qsort(names, (size_t)n, sizeof names[0], ByNameW);
    for (i = 0; i + kLogKeep - 1 < n; i++) {
        swprintf(path, MAX_PATH + 64, L"%ls\\%ls", dir, names[i]);
        DeleteFileW(path);
    }
    strftime(name, sizeof name, "ssx3-%Y%m%d-%H%M%S.log", &tmv);
    MultiByteToWideChar(CP_ACP, 0, name, -1, wname, 64);
    swprintf(path, MAX_PATH + 64, L"%ls\\%ls", dir, wname);
    snprintf(shown, sizeof shown, "%s\\%s", shownDir, name);
    PlatLogScrub(shown, gShownPath, (int)sizeof gShownPath);
    return _wfopen(path, L"wb");
}
#else
static FILE* OpenIn(const char* dir)
{
    static char names[kLogList][64];
    char path[1024], name[64];
    DIR* d = opendir(dir);
    struct dirent* e;
    int n = 0, i;
    time_t now = time(NULL);
    struct tm tmv;

    localtime_r(&now, &tmv);
    while (d && (e = readdir(d)) != NULL)
        if (n < kLogList && !strncmp(e->d_name, "ssx3-", 5) && strlen(e->d_name) < 60
            && strstr(e->d_name, ".log"))
            snprintf(names[n++], 64, "%s", e->d_name);
    if (d)
        closedir(d);
    qsort(names, (size_t)n, sizeof names[0], ByName);
    for (i = 0; i + kLogKeep - 1 < n; i++) {
        snprintf(path, sizeof path, "%s/%s", dir, names[i]);
        unlink(path);
    }
    strftime(name, sizeof name, "ssx3-%Y%m%d-%H%M%S.log", &tmv);
    snprintf(path, sizeof path, "%s/%s", dir, name);
    PlatLogScrub(path, gShownPath, (int)sizeof gShownPath);
    return fopen(path, "w");
}

/** mkdir -p @p path (a writable copy). */
static void MakeDirs(char* path)
{
    for (char* p = path + 1; *p; p++)
        if (*p == '/') {
            *p = 0;
            mkdir(path, 0700);
            *p = '/';
        }
    mkdir(path, 0700);
}
#endif

/**
 * True when the log file is due: SSX3_LOG_FILE, else stderr is a console, or (Windows) there is no stderr at all: round
 * AV2, a release is a GUI program, and one started with no standard handles (by the SSX3+ launcher, from Explorer)
 * logs as the console program did in its hidden console.
 */
static int Due(void)
{
    const char* e = getenv("SSX3_LOG_FILE");
    if (e && *e)
        return atoi(e) != 0;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
    DWORD type = h && h != INVALID_HANDLE_VALUE ? GetFileType(h) : FILE_TYPE_UNKNOWN;
    return type == FILE_TYPE_CHAR || type == FILE_TYPE_UNKNOWN;
#else
    return isatty(2);
#endif
}

#ifdef _WIN32
/**
 * Round AV2 (docs/port/ANTIVIRUS.md 3): the descriptor the stderr stream writes to, into gErrFd. A GUI program started
 * with no standard handles has a stderr stream with no descriptor (the UCRT's -2: its writes are dropped), and a
 * _dup2 onto fd 2 afterwards does not give the stream one, so the stream is reopened on NUL first and the tee takes
 * that descriptor. A console program's (a development build's) is fd 2, as before. @return 1, or 0 with none
 */
static int ErrFd(void)
{
    int fd = _fileno(stderr);
    if (fd < 0 || (fd <= 2 && _get_osfhandle(fd) < 0)) {      // (0-2 are always open in the UCRT's table)
        if (!freopen("NUL", "w", stderr))
            return 0;
        fd = _fileno(stderr);
        if (fd < 0)
            return 0;
    }
    gErrFd = fd;
    return 1;
}
#endif

void PlatLogFileStart(void)
{
    int fds[2];
    const char* dirEnv = getenv("SSX3_LOG_DIR");
    if (gStarted)
        return;
    gStarted = 1;
#ifdef _WIN32
    {
        const char* prof = getenv("USERPROFILE");
        if (prof && *prof)
            AddNeedle(prof, "%USERPROFILE%");   // (any slashes: SameChar; the crash report's too, file or not)
    }
#else
    {
        const char* home = getenv("HOME");
        if (home && *home)
            AddNeedle(home, "~");
    }
#endif
    if (!Due())
        return;
#ifdef _WIN32
    {
        wchar_t dir[MAX_PATH + 32];
        char shown[MAX_PATH + 32];
        if (dirEnv && *dirEnv) {
            MultiByteToWideChar(CP_ACP, 0, dirEnv, -1, dir, MAX_PATH);
            snprintf(shown, sizeof shown, "%s", dirEnv);
        } else {
            const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
            if (!local || !*local)
                return;
            swprintf(dir, MAX_PATH + 32, L"%ls\\SSX3", local);
            CreateDirectoryW(dir, NULL);
            swprintf(dir, MAX_PATH + 32, L"%ls\\SSX3\\logs", local);
            snprintf(shown, sizeof shown, "%%LOCALAPPDATA%%\\SSX3\\logs");
        }
        CreateDirectoryW(dir, NULL);
        gFile = OpenIn(dir, shown);
    }
    if (!gFile || !ErrFd() || _pipe(fds, 65536, _O_BINARY | _O_NOINHERIT) != 0) {
        if (gFile)
            fclose(gFile);
        gFile = NULL;
        gShownPath[0] = 0;
        return;
    }
    gOrigFd = _dup(gErrFd);
    fflush(stderr);
    if (gOrigFd < 0 || _dup2(fds[1], gErrFd) != 0) {
        _close(fds[0]);
        _close(fds[1]);
        fclose(gFile);
        gFile = NULL;
        gShownPath[0] = 0;
        return;
    }
    _close(fds[1]);
    SetStdHandle(STD_ERROR_HANDLE, (HANDLE)_get_osfhandle(gErrFd));
#else
    {
        const char* home = getenv("HOME");
        char dir[900];
        if (dirEnv && *dirEnv)
            snprintf(dir, sizeof dir, "%s", dirEnv);
        else if (home && *home)
            snprintf(dir, sizeof dir, "%s/.local/state/ssx3/logs", home);
        else
            return;
        MakeDirs(dir);
        gFile = OpenIn(dir);
    }
    if (!gFile || pipe(fds) != 0) {
        if (gFile)
            fclose(gFile);
        gFile = NULL;
        gShownPath[0] = 0;
        return;
    }
    fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    gOrigFd = fcntl(2, F_DUPFD_CLOEXEC, 3);
    fflush(stderr);
    if (dup2(fds[1], 2) < 0) {
        close(fds[0]);
        close(fds[1]);
        fclose(gFile);
        gFile = NULL;
        gShownPath[0] = 0;
        return;
    }
    close(fds[1]);
#endif
    gReadFd = fds[0];
    setvbuf(stderr, NULL, _IONBF, 0);
    if (pthread_create(&gThread, NULL, Drain, NULL) != 0) {
        // (no thread: stderr back to the console, no file)
#ifdef _WIN32
        _dup2(gOrigFd, gErrFd);
        SetStdHandle(STD_ERROR_HANDLE, (HANDLE)_get_osfhandle(gErrFd));
#else
        dup2(gOrigFd, 2);
#endif
        fclose(gFile);
        gFile = NULL;
        gShownPath[0] = 0;
        return;
    }
    gOn = 1;
    atexit(AtExit);
}
