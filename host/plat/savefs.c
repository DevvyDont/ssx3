// Host platform layer: plat/save's file system helpers (savefs.h; notes/port/SAVE.md).
//
// Windows: every path goes through the UTF-16 ("W") APIs, so a save folder under a non-ASCII user name works; a
// replacing rename is MoveFileExW(REPLACE_EXISTING | WRITE_THROUGH) after FlushFileBuffers. POSIX: fsync the
// temporary file, rename(2) over the target (atomic), then fsync the directory so the rename itself is on the disk.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64

#include "savefs.h"
#include "hostlog.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static char sRoot[kSaveFsPathMax];

#ifdef _WIN32
static DWORD sLastError;

/** Converts UTF-8 @p path to a malloc'd UTF-16 string (0 on failure). */
static wchar_t* Wide(const char* path)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    wchar_t* w;
    if (n <= 0)
        return NULL;
    w = malloc(n * sizeof *w);
    if (w && MultiByteToWideChar(CP_UTF8, 0, path, -1, w, n) != n) {
        free(w);
        w = NULL;
    }
    return w;
}

/** Converts UTF-16 @p w to UTF-8 in @p out (@p cap bytes); returns 0, or -1 when it does not fit. */
static int Narrow(const wchar_t* w, char* out, int cap)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, NULL, NULL);
    return n > 0 ? 0 : -1;
}

/** FILETIME (100 ns since 1601) to seconds since 1970. */
static long long UnixTime(FILETIME ft)
{
    unsigned long long t = ((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    return (long long)(t / 10000000ULL) - 11644473600LL;
}

/** Records the failed call's error for SaveFsError and returns -1. */
static int Fail(void)
{
    sLastError = GetLastError();
    return -1;
}
#endif

const char* SaveFsRoot(void)
{
    if (sRoot[0])
        return sRoot;
#ifdef _WIN32
    {
        const wchar_t* w = _wgetenv(L"SSX3_SAVE_DIR");
        if (w && *w) {
            if (Narrow(w, sRoot, sizeof sRoot) < 0)
                HostFatal("save", "SSX3_SAVE_DIR is too long");
            return sRoot;
        }
        w = _wgetenv(L"APPDATA");
        if (!w || !*w || Narrow(w, sRoot, sizeof sRoot - 8) < 0)
            HostFatal("save", "no save folder: set SSX3_SAVE_DIR (APPDATA is not set)");
        strcat(sRoot, "\\SSX3");
    }
#else
    {
        const char* base = getenv("SSX3_SAVE_DIR");
        if (base && *base) {
            if (strlen(base) >= sizeof sRoot)
                HostFatal("save", "SSX3_SAVE_DIR is too long");
            strcpy(sRoot, base);
            return sRoot;
        }
        base = getenv("XDG_DATA_HOME");
        if (base && *base && snprintf(sRoot, sizeof sRoot, "%s/ssx3", base) < (int)sizeof sRoot)
            return sRoot;
        base = getenv("HOME");
        if (!base || !*base || snprintf(sRoot, sizeof sRoot, "%s/.local/share/ssx3", base) >= (int)sizeof sRoot)
            HostFatal("save", "no save folder: set SSX3_SAVE_DIR (HOME is not set)");
    }
#endif
    return sRoot;
}

int SaveFsStat(const char* path, SaveFsInfo* info)
{
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA a;
    wchar_t* w = Wide(path);
    BOOL ok = w && GetFileAttributesExW(w, GetFileExInfoStandard, &a);
    free(w);
    if (!ok)
        return 0;
    info->isDir = (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    info->size = info->isDir ? 0 : a.nFileSizeLow;
    info->mtime = UnixTime(a.ftLastWriteTime);
#else
    // statx, not stat: the host builds with -malign-double, which moves glibc's i386 struct stat fields (st_size
    // read 4 bytes off); struct statx pads its 64-bit fields explicitly, so its layout does not change
    struct statx st;
    if (statx(AT_FDCWD, path, 0, STATX_TYPE | STATX_SIZE | STATX_MTIME, &st) != 0)
        return 0;
    info->isDir = S_ISDIR(st.stx_mode);
    info->size = info->isDir ? 0 : (unsigned int)st.stx_size;
    info->mtime = (long long)st.stx_mtime.tv_sec;
#endif
    info->name[0] = 0;
    return 1;
}

int SaveFsList(const char* dir, void (*fn)(const SaveFsInfo* entry, void* ctx), void* ctx)
{
    SaveFsInfo e;
#ifdef _WIN32
    WIN32_FIND_DATAW fd;
    HANDLE h;
    char pattern[kSaveFsPathMax + 4];
    wchar_t* w;
    snprintf(pattern, sizeof pattern, "%s\\*", dir);
    w = Wide(pattern);
    h = w ? FindFirstFileW(w, &fd) : INVALID_HANDLE_VALUE;
    free(w);
    if (h == INVALID_HANDLE_VALUE)
        return Fail();
    do {
        if (Narrow(fd.cFileName, e.name, sizeof e.name) < 0 || !strcmp(e.name, ".") || !strcmp(e.name, ".."))
            continue;
        e.isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        e.size = e.isDir ? 0 : fd.nFileSizeLow;
        e.mtime = UnixTime(fd.ftLastWriteTime);
        fn(&e, ctx);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
#else
    DIR* d = opendir(dir);
    struct dirent* de;
    if (!d)
        return -1;
    while ((de = readdir(d)) != NULL) {
        char path[kSaveFsPathMax];
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..") || strlen(de->d_name) >= sizeof e.name)
            continue;
        if (snprintf(path, sizeof path, "%s/%s", dir, de->d_name) >= (int)sizeof path || !SaveFsStat(path, &e))
            continue;
        strcpy(e.name, de->d_name);
        fn(&e, ctx);
    }
    closedir(d);
#endif
    return 0;
}

int SaveFsMkdir(const char* path)
{
#ifdef _WIN32
    wchar_t* w = Wide(path);
    BOOL ok = w && CreateDirectoryW(w, NULL);
    free(w);
    return ok ? 0 : Fail();
#else
    return mkdir(path, 0777) == 0 ? 0 : -1;
#endif
}

int SaveFsMkdirs(const char* path)
{
    char buf[kSaveFsPathMax];
    SaveFsInfo info;
    size_t i, n = strlen(path), start = 1;
    if (n == 0 || n >= sizeof buf)
        return -1;
    strcpy(buf, path);
#ifdef _WIN32
    if (n >= 2 && buf[1] == ':') {
        start = 3;                                      // "C:\"
    } else if (buf[0] == '\\' && buf[1] == '\\') {
        int seps = 0;                                   // "\\server\share\": both exist or cannot be made
        for (start = 2; start < n && seps < 2; start++)
            seps += buf[start] == '\\' || buf[start] == '/';
    }
#endif
    for (i = start; i <= n; i++) {
        char c = buf[i];
        if (c != '/' && c != '\\' && c != 0)
            continue;
        buf[i] = 0;
        if (!SaveFsStat(buf, &info) && SaveFsMkdir(buf) != 0 && !SaveFsStat(buf, &info))
            return -1;
        buf[i] = c;
    }
    return SaveFsStat(path, &info) && info.isDir ? 0 : -1;
}

int SaveFsRemove(const char* path)
{
#ifdef _WIN32
    wchar_t* w = Wide(path);
    BOOL ok = w && DeleteFileW(w);
    free(w);
    return ok ? 0 : Fail();
#else
    return unlink(path) == 0 ? 0 : -1;
#endif
}

int SaveFsRmdir(const char* path)
{
#ifdef _WIN32
    wchar_t* w = Wide(path);
    BOOL ok = w && RemoveDirectoryW(w);
    free(w);
    return ok ? 0 : Fail();
#else
    return rmdir(path) == 0 ? 0 : -1;
#endif
}

int SaveFsRename(const char* from, const char* to)
{
#ifdef _WIN32
    wchar_t* wf = Wide(from);
    wchar_t* wt = Wide(to);
    BOOL ok = wf && wt && MoveFileExW(wf, wt, MOVEFILE_WRITE_THROUGH);
    free(wf);
    free(wt);
    return ok ? 0 : Fail();
#else
    return rename(from, to) == 0 ? 0 : -1;
#endif
}

/** SaveFsList callback for SaveFsRemoveTree: deletes one entry of the directory @p arg (a path). */
static void RemoveTreeEntry(const SaveFsInfo* e, void* arg)
{
    char path[kSaveFsPathMax];
    if (snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s", (const char*)arg, e->name) < (int)sizeof path)
        SaveFsRemoveTree(path);
}

int SaveFsRemoveTree(const char* path)
{
    SaveFsInfo info;
    if (!SaveFsStat(path, &info))
        return 0;
    if (!info.isDir)
        return SaveFsRemove(path);
    SaveFsList(path, RemoveTreeEntry, (void*)path);
    return SaveFsRmdir(path);
}

void* SaveFsOpen(const char* path, const char* mode)
{
#ifdef _WIN32
    wchar_t* w = Wide(path);
    wchar_t* wm = Wide(mode);
    FILE* f = w && wm ? _wfopen(w, wm) : NULL;
    free(w);
    free(wm);
    return f;
#else
    return fopen(path, mode);
#endif
}

int SaveFsReadAll(const char* path, unsigned char** data, unsigned int* size)
{
    SaveFsInfo info;
    FILE* f;
    unsigned char* buf = NULL;
#ifdef _WIN32
    wchar_t* w = Wide(path);
    f = w ? _wfopen(w, L"rb") : NULL;
    free(w);
#else
    f = fopen(path, "rb");
#endif
    *data = NULL;
    *size = 0;
    if (!f)
        return -1;
    if (!SaveFsStat(path, &info) || info.isDir)
        goto fail;
    if (info.size) {
        buf = malloc(info.size);
        if (!buf || fread(buf, 1, info.size, f) != info.size)
            goto fail;
    }
    fclose(f);
    *data = buf;
    *size = info.size;
    return 0;
fail:
    free(buf);
    fclose(f);
    return -1;
}

int SaveFsWriteAtomic(const char* path, const void* data, unsigned int size)
{
    char tmp[kSaveFsPathMax + sizeof SAVEFS_TMP_SUFFIX];
    FILE* f;
    int ok;
    snprintf(tmp, sizeof tmp, "%s%s", path, SAVEFS_TMP_SUFFIX);
#ifdef _WIN32
    {
        wchar_t* wt = Wide(tmp);
        wchar_t* wp = Wide(path);
        f = wt && wp ? _wfopen(wt, L"wb") : NULL;
        ok = f != NULL;
        if (ok)
            ok = (size == 0 || fwrite(data, 1, size, f) == size) && fflush(f) == 0
                 && FlushFileBuffers((HANDLE)_get_osfhandle(_fileno(f)));
        if (!ok)
            Fail();
        if (f && fclose(f) != 0 && ok)
            ok = Fail() + 1;                            // 0
        if (ok && !MoveFileExW(wt, wp, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            ok = Fail() + 1;                            // 0
        if (!ok && f)
            DeleteFileW(wt);
        free(wt);
        free(wp);
        return ok ? 0 : -1;
    }
#else
    f = fopen(tmp, "wb");
    if (!f)
        return -1;
    ok = (size == 0 || fwrite(data, 1, size, f) == size) && fflush(f) == 0 && fsync(fileno(f)) == 0;
    if (fclose(f) != 0)
        ok = 0;
    if (ok && rename(tmp, path) != 0)
        ok = 0;
    if (!ok) {
        int e = errno;
        unlink(tmp);
        errno = e;
        return -1;
    }
    {
        // the rename lives in the directory: flush it too (best effort; some file systems refuse a directory fsync)
        char dir[kSaveFsPathMax];
        char* slash;
        int fd;
        strcpy(dir, path);
        slash = strrchr(dir, '/');
        if (slash) {
            *slash = 0;
            fd = open(dir[0] ? dir : "/", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
            if (fd >= 0) {
                fsync(fd);
                close(fd);
            }
        }
    }
    return 0;
#endif
}

const char* SaveFsError(void)
{
#ifdef _WIN32
    static char buf[32];
    snprintf(buf, sizeof buf, "Windows error %lu", (unsigned long)sLastError);
    return buf;
#else
    return strerror(errno);
#endif
}
