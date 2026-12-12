// Host platform layer: plat/fs's file overlay and file-access log (track import T0a; overlay.h has the design,
// docs/tracks/T0.md the evidence). Never compiled by the PS2 build.
//
// Mounts are read once, at the disc's listing (PlatOverlayList, from CDVD_initFileSystem): each mount's tree is walked
// in name order, its files get game paths (upper case, '/'), a later mount's file replaces an earlier one's, and the
// files are given extents in path order from PlatOverlayBase, so the sectors depend only on the mounts' contents.
//
// Round TP (docs/tracks/PACKAGING.md): the Track Packs the player converted in the game. Without SSX3_MOUNTS, the
// installed packs (pc/tracks/packman.cpp: PcPackmanBootMounts) are mounted first, below mounts.txt's, each only for
// its DATA/WORLDS files. Every file a pack can hold is reserved in the file table at boot (PcPackmanReservations): a
// path no mount serves gets a placeholder entry, size 0, which the overlay's own lookups (PlatOverlayMountOf,
// PlatOverlayReadPath, PlatOverlayPathAt) do not see. The game's file table is built once, sorted by hash, and an open
// disc file is its entry's number, so entries cannot be added later; a pack converted (or removed) while the game runs
// fills (or empties) its placeholders in place instead (PlatOverlayFill / PlatOverlayUnfill): new extents past the
// last one, the entries' sector and size rewritten, every number unchanged.
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hostlog.h"
#include "overlay.h"
#include "savefs.h"
#include "plat/cdfs.h"
#include "../../pc/tracks/packman.h"
#include "../../pc/tracks/tracks.h"

#define SECTOR 2048
#define BASE_MIN 0x00200000u        // the first overlay sector: 4 GB, past the SSX 3 image (1,467,488 sectors)
#define EXTENT_ALIGN 32u            // each extent starts on a 64 KB boundary (readable logs, no other reason)
#define MAX_MOUNTS 64
#define MAX_DEPTH 16
#define PATH_MAX_GAME 256           // the file list's path field (include/plat/cdfs.h)

/** The disc file list's entry (CDVD_initFileSystem's IsoEntry: 264 bytes). */
typedef struct ListEntry {
    char path[PATH_MAX_GAME];
    unsigned int lsn;
    unsigned int size;
} ListEntry;

typedef struct OverlayFile {
    char path[PATH_MAX_GAME];       // the game path: "/DATA/WORLDS/X.BIG"
    char* host;                     // the host file (0: a placeholder)
    unsigned int size, lsn, sectors;
    int mount;                      // 1-based (0: a placeholder)
    int listed;                     // in the game's file table
    int present;                    // round TP: a mounted file (0: a reserved placeholder, size 0, no extent)
    FILE* file;                     // opened on the first read
} OverlayFile;

static const char* gMountDirs[MAX_MOUNTS];
static int gMountPack[MAX_MOUNTS];  // round TP: a Track Pack's folder (only its DATA/WORLDS files are mounted)
static int gMountCount;
static OverlayFile* gFiles;
static int gFileCount, gFileCap;
static OverlayFile** gByLsn;        // round TP: the present files in sector order (FileAt)
static int gByLsnCount;
static unsigned int gBase = 0xFFFFFFFFu;
static unsigned int gNext;          // round TP: the first sector past every extent (a fill's next extent)
static unsigned int gTableCap;      // round TP: the game's file table's capacity (PlatOverlayList's)
static int gScanned;
static int gWalked;                 // files found by the current mount's walk


/** Upper-cases ASCII letters; 0 when @p s holds a byte the game's paths cannot (control or non-ASCII). */
static int GameName(char* s)
{
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c < 0x20 || c >= 0x7F || c == '\\' || c == '|' || c == ';')
            return 0;
        if (c >= 'a' && c <= 'z')
            *s = (char)(c - 0x20);
    }
    return 1;
}

static OverlayFile* FindFile(const char* path)
{
    for (int i = 0; i < gFileCount; i++)
        if (strcmp(gFiles[i].path, path) == 0)
            return &gFiles[i];
    return 0;
}

/** Adds (or, over an earlier mount's, replaces) a mounted file; reports overlaps. */
static void AddFile(int mount, const char* path, const char* host, unsigned int size)
{
    OverlayFile* f = FindFile(path);
    gWalked++;
    if (f) {
        HostLog("overlay", "conflict: %s: mount %d (%s) over mount %d (%s)", path, mount, gMountDirs[mount - 1],
                f->mount, gMountDirs[f->mount - 1]);
        free(f->host);
    } else {
        if (gFileCount == gFileCap) {
            gFileCap = gFileCap ? gFileCap * 2 : 64;
            gFiles = realloc(gFiles, (size_t)gFileCap * sizeof *gFiles);
            if (!gFiles)
                HostFatal("overlay", "out of memory");
        }
        f = &gFiles[gFileCount++];
        memset(f, 0, sizeof *f);
        snprintf(f->path, sizeof f->path, "%s", path);
    }
    f->host = strdup(host);
    f->size = size;
    f->mount = mount;
    f->present = 1;
}

/** Round TP: reserves @p path in the file table (PcPackmanReservations): a placeholder unless a mount serves it. */
static void Reserve(const char* path)
{
    char want[PATH_MAX_GAME];
    snprintf(want, sizeof want, "%s", path);
    if (!GameName(want) || FindFile(want))
        return;
    if (gFileCount == gFileCap) {
        gFileCap = gFileCap ? gFileCap * 2 : 64;
        gFiles = realloc(gFiles, (size_t)gFileCap * sizeof *gFiles);
        if (!gFiles)
            HostFatal("overlay", "out of memory");
    }
    OverlayFile* f = &gFiles[gFileCount++];
    memset(f, 0, sizeof *f);
    snprintf(f->path, sizeof f->path, "%s", want);
}

/** A file's extent in sectors: its sectors rounded up to EXTENT_ALIGN (at least one unit). */
static unsigned int Extent(const OverlayFile* f)
{
    return (f->sectors ? f->sectors + EXTENT_ALIGN - 1 : EXTENT_ALIGN) / EXTENT_ALIGN * EXTENT_ALIGN;
}

static int ByLsn(const void* a, const void* b)
{
    unsigned int x = (*(OverlayFile* const*)a)->lsn, y = (*(OverlayFile* const*)b)->lsn;
    return x < y ? -1 : x > y;
}

/** Round TP: the present files in sector order, again (after a scan, a fill or an unfill). */
static void IndexByLsn(void)
{
    gByLsn = realloc(gByLsn, (size_t)(gFileCount ? gFileCount : 1) * sizeof *gByLsn);
    if (!gByLsn)
        HostFatal("overlay", "out of memory");
    gByLsnCount = 0;
    for (int i = 0; i < gFileCount; i++)
        if (gFiles[i].present)
            gByLsn[gByLsnCount++] = &gFiles[i];
    qsort(gByLsn, (size_t)gByLsnCount, sizeof *gByLsn, ByLsn);
}

typedef struct DirList {
    SaveFsInfo* e;
    int n, cap;
} DirList;

static void Collect(const SaveFsInfo* entry, void* ctx)
{
    DirList* d = ctx;
    if (d->n == d->cap) {
        d->cap = d->cap ? d->cap * 2 : 32;
        d->e = realloc(d->e, (size_t)d->cap * sizeof *d->e);
        if (!d->e)
            HostFatal("overlay", "out of memory");
    }
    d->e[d->n++] = *entry;
}

static int ByName(const void* a, const void* b)
{
    return strcmp(((const SaveFsInfo*)a)->name, ((const SaveFsInfo*)b)->name);
}

/** Adds the files under host directory @p dir, whose game path is @p game ("/" or "/DATA/WORLDS/"). */
static void Walk(int mount, const char* dir, const char* game, int depth)
{
    DirList d = { 0, 0, 0 };
    if (depth > MAX_DEPTH || SaveFsList(dir, Collect, &d) < 0) {
        HostLog("overlay", "mount %d: cannot read %s", mount, dir);
        free(d.e);
        return;
    }
    qsort(d.e, (size_t)d.n, sizeof *d.e, ByName);
    for (int i = 0; i < d.n; i++) {
        char host[kSaveFsPathMax], path[PATH_MAX_GAME + 2], name[256];
        snprintf(name, sizeof name, "%s", d.e[i].name);
        snprintf(host, sizeof host, "%s" SAVEFS_SEP "%s", dir, d.e[i].name);
        if (!GameName(name) || strlen(game) + strlen(name) + 1 >= PATH_MAX_GAME) {
            HostLog("overlay", "mount %d: %s: not a name the game can look up, skipped", mount, host);
            continue;
        }
        snprintf(path, sizeof path, "%s%s%s", game, name, d.e[i].isDir ? "/" : "");
        if (d.e[i].isDir && gMountPack[mount - 1])
            continue;                   // round TP: a pack's DATA/WORLDS only
        if (d.e[i].isDir)
            Walk(mount, host, path, depth + 1);
        else
            AddFile(mount, path, host, d.e[i].size);
    }
    free(d.e);
}

static int ByPath(const void* a, const void* b)
{
    return strcmp(((const OverlayFile*)a)->path, ((const OverlayFile*)b)->path);
}

static int IsAbsolute(const char* p)
{
#ifdef _WIN32
    return p[0] == '\\' || p[0] == '/' || (p[0] && p[1] == ':');
#else
    return p[0] == '/';
#endif
}

/** Round TP: adds a Track Pack's folder as a mount (PcPackmanBootMounts' callback). */
static void AddPackMount(const char* dir)
{
    if (gMountCount == MAX_MOUNTS) {
        HostLog("overlay", "more than %d mounts: the pack %s is not mounted", MAX_MOUNTS, dir);
        return;
    }
    gMountPack[gMountCount] = 1;
    gMountDirs[gMountCount++] = strdup(dir);
}

/**
 * The mount list, lowest priority first: SSX3_MOUNTS (directories separated by ';'; set and empty: none), else the
 * installed Track Packs (round TP: pc/tracks/packman.cpp) and then the save folder's mounts.txt (one directory per
 * line, relative ones in the save folder; '#' starts a comment line).
 */
static void ReadMounts(void)
{
    static char text[16384];
    const char* env = getenv("SSX3_MOUNTS");
    char* p;
    const char* sep = ";";

    if (env) {
        snprintf(text, sizeof text, "%s", env);
    } else {
        char file[kSaveFsPathMax];
        PcPackmanBootMounts(AddPackMount);
        unsigned char* data = 0;
        unsigned int size = 0;
        snprintf(file, sizeof file, "%s" SAVEFS_SEP "mounts.txt", SaveFsRoot());
        if (SaveFsReadAll(file, &data, &size) < 0)
            return;
        snprintf(text, sizeof text, "%.*s", (int)size, data ? (const char*)data : "");
        free(data);
        sep = "\r\n";
        HostLog("overlay", "mounts from %s", file);
    }
    for (p = strtok(text, sep); p; p = strtok(0, sep)) {
        while (*p == ' ' || *p == '\t')
            p++;
        if (!*p || *p == '#')
            continue;
        if (gMountCount == MAX_MOUNTS) {
            HostLog("overlay", "more than %d mounts: %s and later ones ignored", MAX_MOUNTS, p);
            break;
        }
        if (env || IsAbsolute(p)) {
            gMountDirs[gMountCount++] = strdup(p);
        } else {                        // mounts.txt: a relative directory is in the save folder
            char dir[kSaveFsPathMax];
            snprintf(dir, sizeof dir, "%s" SAVEFS_SEP "%s", SaveFsRoot(), p);
            gMountDirs[gMountCount++] = strdup(dir);
        }
    }
}

/** Reads the mounts once and gives every mounted file its extent. */
static void Scan(void)
{
    unsigned int next;
    if (gScanned)
        return;
    gScanned = 1;
    ReadMounts();
    for (int m = 0; m < gMountCount; m++) {
        char dir[kSaveFsPathMax];
        gWalked = 0;
        if (gMountPack[m]) {            // round TP: a pack's DATA/WORLDS
            snprintf(dir, sizeof dir, "%s" SAVEFS_SEP "DATA" SAVEFS_SEP "WORLDS", gMountDirs[m]);
            Walk(m + 1, dir, "/DATA/WORLDS/", 0);
        } else {
            Walk(m + 1, gMountDirs[m], "/", 0);
        }
        HostLog("overlay", "mount %d: %s (%d files)", m + 1, gMountDirs[m], gWalked);
    }
    if (!getenv("SSX3_MOUNTS")) {       // round TP: the packs' files, placeholders where no mount serves one
        int had = gFileCount;
        PcPackmanReservations(Reserve);
        if (gFileCount > had)
            HostLog("overlay", "%d Track Pack files reserved (not converted yet)", gFileCount - had);
    }
    if (gFileCount == 0)
        return;
    qsort(gFiles, (size_t)gFileCount, sizeof *gFiles, ByPath);
    next = PlatCdImageSectors();
    next = next > BASE_MIN ? (next + 0xFFFFu) & ~0xFFFFu : BASE_MIN;
    gBase = next;
    for (int i = 0; i < gFileCount; i++) {
        OverlayFile* f = &gFiles[i];
        if (!f->present)
            continue;
        f->lsn = next;
        f->sectors = (f->size + SECTOR - 1) / SECTOR;
        next += Extent(f);
        if (next < f->lsn || next >= 0x7FFFFFFFu)
            HostFatal("overlay", "the mounted files pass the disc's sector range");
    }
    gNext = next;
    for (int i = 0; i < gFileCount; i++)
        if (!gFiles[i].present)
            gFiles[i].lsn = gNext;      // a placeholder: size 0 at the first free sector, never read
    IndexByLsn();
}

unsigned int PlatOverlayList(void* list, unsigned int count, unsigned int capacity)
{
    ListEntry* e = list;
    gTableCap = capacity;
    Scan();
    for (int i = 0; i < gFileCount; i++) {
        OverlayFile* f = &gFiles[i];
        unsigned int j;
        for (j = 0; j < count; j++)
            if (strcasecmp(e[j].path, f->path) == 0)
                break;
        if (j < count) {
            HostLog("overlay", "%s: mount %d replaces the disc's file", f->path, f->mount);
        } else if (count < capacity) {
            memset(&e[j], 0, sizeof e[j]);
            snprintf(e[j].path, sizeof e[j].path, "%s", f->path);
            count++;
        } else {
            HostLog("overlay", "%s: not mounted: the file table is full (%u files)", f->path, capacity);
            continue;
        }
        e[j].lsn = f->lsn;
        e[j].size = f->size;
        f->listed = 1;
    }
    if (gFileCount)
        HostLog("overlay", "%d mounted files, sectors from %u; the disc's list holds %u of %u", gFileCount, gBase,
                count, capacity);
    PcTracksOnFileList();
    return count;
}

unsigned int PlatOverlayBase(void)
{
    return gBase;
}

/** The overlay file whose extent holds sector @p lsn, or 0 (gByLsn: the present files in sector order). */
static OverlayFile* FileAt(unsigned int lsn)
{
    int lo = 0, hi = gByLsnCount - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        OverlayFile* f = gByLsn[mid];
        if (lsn < f->lsn)
            hi = mid - 1;
        else if (lsn >= f->lsn + Extent(f))
            lo = mid + 1;
        else
            return f->listed ? f : 0;
    }
    return 0;
}

/** Reads @p n bytes at byte @p at of host file @p f (positional: the trace and the reader may share it). */
static long HostRead(OverlayFile* f, void* buf, unsigned int n, unsigned long long at)
{
    if (!f->file) {
        f->file = SaveFsOpen(f->host, "rb");
        if (!f->file) {
            HostLog("overlay", "cannot open %s: %s", f->host, SaveFsError());
            return -1;
        }
    }
#ifdef _WIN32
    {
        OVERLAPPED ov;
        DWORD got = 0;
        memset(&ov, 0, sizeof ov);
        ov.Offset = (DWORD)at;
        ov.OffsetHigh = (DWORD)(at >> 32);
        if (!ReadFile((HANDLE)_get_osfhandle(_fileno(f->file)), buf, n, &got, &ov))
            return -1;
        return (long)got;
    }
#else
    return (long)pread(fileno(f->file), buf, n, (off_t)at);
#endif
}

long PlatOverlayRead(unsigned int lsn, unsigned int sectors, void* buf)
{
    unsigned char* out = buf;
    long total = 0;
    while (sectors > 0) {
        OverlayFile* f = FileAt(lsn);
        unsigned int end, n, from, want;
        if (!f)
            return -1;
        end = f->lsn + Extent(f);
        n = end - lsn < sectors ? end - lsn : sectors;
        from = (lsn - f->lsn) * SECTOR;
        want = from < f->size ? f->size - from : 0;
        if (want > n * SECTOR)
            want = n * SECTOR;
        if (want && HostRead(f, out, want, from) != (long)want)
            return -1;
        memset(out + want, 0, n * SECTOR - want);
        out += n * SECTOR;
        total += (long)n * SECTOR;
        lsn += n;
        sectors -= n;
    }
    return total;
}

const char* PlatOverlayName(unsigned int lsn, unsigned int* offset, int* mount)
{
    OverlayFile* f = lsn >= gBase ? FileAt(lsn) : 0;
    if (!f)
        return 0;
    *offset = lsn - f->lsn;
    *mount = f->mount;
    return f->path;
}

int PlatOverlayMountOf(const char* path)
{
    char want[PATH_MAX_GAME + 1];
    OverlayFile* f;
    snprintf(want, sizeof want, "%s%s", path[0] == '/' ? "" : "/", path);
    GameName(want);
    f = FindFile(want);
    return f && f->listed && f->present ? f->mount : 0;
}

long PlatOverlayReadPath(const char* path, unsigned int at, void* buf, unsigned int n, unsigned int* size)
{
    char want[PATH_MAX_GAME + 1];
    OverlayFile* f;
    snprintf(want, sizeof want, "%s%s", path[0] == '/' ? "" : "/", path);
    GameName(want);
    f = FindFile(want);
    if (!f || !f->listed || !f->present)
        return -1;
    if (size)
        *size = f->size;
    if (at >= f->size)
        return 0;
    if (n > f->size - at)
        n = f->size - at;
    return HostRead(f, buf, n, at);
}

const char* PlatOverlayMountDir(int mount)
{
    return mount >= 1 && mount <= gMountCount ? gMountDirs[mount - 1] : 0;
}

const char* PlatOverlayPathAt(int index, int* mount)
{
    for (int i = 0; i < gFileCount; i++) {
        if (!gFiles[i].listed || !gFiles[i].present || index-- > 0)
            continue;
        if (mount)
            *mount = gFiles[i].mount;
        return gFiles[i].path;
    }
    return 0;
}

// ---- round TP: Track Packs converted or removed while the game runs ----------------------------------------------

extern int CDVD_findFileEntry(char* path);      // src/ealib: the file table's entry for a path ({hash, sector, size})

/** The mount whose folder is @p dir, or 0. */
static int MountOfDir(const char* dir)
{
    for (int m = 0; m < gMountCount; m++)
        if (!strcmp(gMountDirs[m], dir))
            return m + 1;
    return 0;
}

/** Rewrites the game's file table entry of @p f: its sector and size (the entry's number stays). */
static void SetEntry(OverlayFile* f)
{
    int* e = (int*)(intptr_t)CDVD_findFileEntry(f->path);
    if (!e) {
        HostLog("overlay", "%s: not in the game's file table", f->path);
        return;
    }
    e[1] = (int)f->lsn;
    e[2] = (int)f->size;
}

/** Closes and forgets the host file of @p f, which becomes a placeholder again. */
static void Empty(OverlayFile* f)
{
    if (f->file)
        fclose(f->file);
    f->file = 0;
    free(f->host);
    f->host = 0;
    f->present = 0;
    f->size = f->sectors = 0;
    f->lsn = gNext;
}

typedef struct FillCtx {
    int mount, filled, skipped;
    const char* dir;
} FillCtx;

static void FillOne(const SaveFsInfo* entry, void* ctx)
{
    FillCtx* c = ctx;
    char name[256], path[PATH_MAX_GAME], host[kSaveFsPathMax];
    OverlayFile* f;
    if (entry->isDir)
        return;
    snprintf(name, sizeof name, "%s", entry->name);
    if (!GameName(name) || strlen(name) + 14 >= PATH_MAX_GAME)
        return;
    snprintf(path, sizeof path, "/DATA/WORLDS/%s", name);
    f = FindFile(path);
    if (!f || !f->listed || (f->present && f->mount != c->mount)) {
        HostLog("overlay", "%s: %s; not mounted", path, !f || !f->listed ? "not a reserved Track Pack file"
                                                                       : "another mount serves it");
        c->skipped++;
        return;
    }
    if (f->present)
        Empty(f);
    snprintf(host, sizeof host, "%s" SAVEFS_SEP "%s", c->dir, entry->name);
    f->host = strdup(host);
    f->size = entry->size;
    f->sectors = (f->size + SECTOR - 1) / SECTOR;
    f->mount = c->mount;
    f->present = 1;
    f->lsn = gNext;
    gNext += Extent(f);
    if (gNext < f->lsn || gNext >= 0x7FFFFFFFu)
        HostFatal("overlay", "the mounted files pass the disc's sector range");
    SetEntry(f);
    c->filled++;
}

int PlatOverlayFill(const char* dir)
{
    char worlds[kSaveFsPathMax];
    FillCtx c = { 0, 0, 0, worlds };
    if (!gScanned || gBase == 0xFFFFFFFFu) {
        HostLog("overlay", "fill %s: the disc is not listed yet", dir);
        return -1;
    }
    c.mount = MountOfDir(dir);
    if (!c.mount) {
        if (gMountCount == MAX_MOUNTS) {
            HostLog("overlay", "more than %d mounts: %s is not mounted", MAX_MOUNTS, dir);
            return -1;
        }
        gMountPack[gMountCount] = 1;
        gMountDirs[gMountCount++] = strdup(dir);
        c.mount = gMountCount;
    }
    PlatOverlayUnfill(dir);             // a converted-again pack: its old files first
    snprintf(worlds, sizeof worlds, "%s" SAVEFS_SEP "DATA" SAVEFS_SEP "WORLDS", dir);
    if (SaveFsList(worlds, FillOne, &c) < 0)
        HostLog("overlay", "fill: cannot read %s", worlds);
    IndexByLsn();
    HostLog("overlay", "mount %d: %s filled (%d files, %d skipped; sectors up to %u)", c.mount, dir, c.filled,
            c.skipped, gNext);
    return c.filled;
}

int PlatOverlayUnfill(const char* dir)
{
    int mount = MountOfDir(dir), n = 0;
    if (!mount)
        return 0;
    for (int i = 0; i < gFileCount; i++) {
        OverlayFile* f = &gFiles[i];
        if (!f->present || f->mount != mount)
            continue;
        Empty(f);
        if (f->listed)
            SetEntry(f);
        n++;
    }
    IndexByLsn();
    if (n)
        HostLog("overlay", "mount %d: %s emptied (%d files)", mount, dir, n);
    return n;
}

// ---- the file-access log ----------------------------------------------------------------------------------------

static FILE* LogFile(void)
{
    static int opened;
    static FILE* f;
    if (!opened) {
        const char* path = getenv("SSX3_FILE_LOG");
        opened = 1;
        if (path && *path) {
            f = SaveFsOpen(path, "wb");
            if (!f)
                HostLog("overlay", "cannot write the file-access log %s: %s", path, SaveFsError());
        }
    }
    return f;
}

int PlatFileLogOn(void)
{
    return LogFile() != 0;
}

void PlatFileLog(const char* fmt, ...)
{
    FILE* f = LogFile();
    va_list ap;
    if (!f)
        return;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fflush(f);
}

void PlatFileLogLookup(const char* path, int found)
{
    int mount;
    if (!PlatFileLogOn())
        return;
    mount = found ? PlatOverlayMountOf(path) : 0;
    if (mount)
        PlatFileLog("lookup %s: mount %d", path, mount);
    else
        PlatFileLog("lookup %s: %s", path, found ? "disc" : "none");
}
