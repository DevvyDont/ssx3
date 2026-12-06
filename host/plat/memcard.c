// Host platform layer: plat/save, the PS2 memory card library (libmc) over a folder (notes/port/SAVE.md).
//
// A folder memory card, as PCSX2 has: the game's own card code (cPS2MemCard, the save overlays, DirtySock's
// sharedlogin records) runs unchanged on top of libmc, and libmc's calls are served here from a host directory per
// port: <save dir>/mc0 (port 0, always inserted and formatted) and <save dir>/mc1 (port 1, only with SSX3_MC1=1;
// otherwise the port is empty). Card directories are host directories and card files are host files holding the
// PS2's bytes, so a save can move between the port, PCSX2 folder cards and real cards with a tool (SAVE.md).
// The save dir is SSX3_SAVE_DIR, else %APPDATA%\SSX3 (Windows) or $XDG_DATA_HOME/ssx3 / ~/.local/share/ssx3.
//
// libmc's calls are asynchronous: each starts one command (returning 0, or a negative code when it could not start:
// -200 another command still pending, -210 an empty path), and sceMcSync reports its result: 1 finished, 0 still
// running (only with SSX3_MC_DELAY_MS, a slow card for crash tests), -1 no command. Here the work itself is done
// when the call starts. The results follow mcman's: getinfo 0 / -1 (a card not reported before) / -10 (no card);
// open the descriptor (0..2); read / write the byte count; seek the new position; getdir the number of entries;
// -3 card full, -4 no such entry (also mkdir's "already exists"), -5 denied, -6 directory not empty, -7 no free
// descriptor.
//
// An open file lives in memory (read whole at open) and reaches the disk on sceMcFlush / sceMcClose through
// SaveFsWriteAtomic (a temporary file renamed over the old one), so a crash leaves each file old or new. A file
// that O_CREAT makes is created empty at once, as on the card, so the directory lists it while it is open.
// Free space: 8000 clusters of 1 KB on an empty card, less each file's clusters and each directory's entry table
// (512 bytes an entry, "." and ".." included), as mcman counts them.
// sceMcFormat, the continuation mode of sceMcGetDir and the calls the game never makes stay stubs that abort.
//
// SSX3_MC_LOG=1 logs every card call and the card's contents at boot and after each change.
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE
#ifdef _WIN32
#define _POSIX_THREAD_SAFE_FUNCTIONS 200112L   // mingw time.h: gmtime_r
#endif
#include "eekernel.h"
#include "hostlog.h"
#include "savefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum {
    // sceMcSync's command numbers (libmc_pendingCall, src/seg/seg_2FE810.c)
    kMcFuncGetInfo = 1, kMcFuncOpen = 2, kMcFuncClose = 3, kMcFuncSeek = 4, kMcFuncRead = 5, kMcFuncWrite = 6,
    kMcFuncFlush = 10, kMcFuncMkdir = 11, kMcFuncGetDir = 13, kMcFuncDelete = 15,
    // results (sceMcRes*), and libmc's own immediate errors
    kMcResSucceed = 0, kMcResChangedCard = -1, kMcResFullDevice = -3, kMcResNoEntry = -4, kMcResDeniedPermit = -5,
    kMcResNotEmpty = -6, kMcResUpLimitHandle = -7, kMcResNoCard = -10, kMcErrBusy = -200, kMcErrInvalidPath = -210,
    // sceMcOpen's mode bits (SCE_RDONLY / SCE_WRONLY / SCE_CREAT / SCE_TRUNC)
    kMcOpenRead = 1, kMcOpenWrite = 2, kMcOpenCreate = 0x200, kMcOpenTrunc = 0x400,
    // sceMcTblGetDir.AttrFile of a directory and of a file, as a PS2 card reports them
    kMcAttrDir = 0x8427, kMcAttrFile = 0x8497,
    kMcTypePs2 = 2,             // sceMcTypePS2
    kMcClusters = 8000,         // an empty formatted 8 MB card's free 1 KB clusters
    kMcClusterSize = 1024,
    kMcEntriesPerCluster = 2,   // directory entries are 512 bytes
    kMcMaxFiles = 3,            // open descriptors
    kMcNameMax = 31,            // an entry name's characters (sceMcTblGetDir.EntryName is 32 bytes)
    kMcMaxDepth = 8,            // path components
    kMcMaxEntries = 256         // directory entries one getdir sorts
};

/** sceMcStDateTime: a card timestamp, Japan time (UTC+9) like the PS2's clock. */
typedef struct McTime {
    unsigned char resv, sec, min, hour, day, month;
    unsigned short year;
} McTime;

/** sceMcTblGetDir: one sceMcGetDir result (tPS2MemCardDirEntry in include/util/bxps2memcard.h). */
typedef struct McDirEntry {
    McTime create, modify;
    unsigned int size;          // bytes; a directory's entry count
    unsigned short attr, reserve1;
    unsigned int reserve2, pdaAplNo;
    unsigned char name[32];
} McDirEntry;

_Static_assert(sizeof(McDirEntry) == 64, "sceMcTblGetDir is 64 bytes");

/** One port's card: its host directory. */
typedef struct McCard {
    int present;
    int reported;               // a getinfo has reported this card (later ones say "same card")
    char root[kSaveFsPathMax];
} McCard;

/** One open descriptor: the whole file in memory until it is flushed or closed. */
typedef struct McFile {
    int used;
    int port;
    int mode;                   // kMcOpenRead / kMcOpenWrite bits
    int dirty;
    unsigned char* data;
    unsigned int size, cap, pos;
    char host[kSaveFsPathMax];
    char card[kMcMaxDepth * (kMcNameMax + 1) + 8];      // "mc0:/dir/file", for logs
} McFile;

/** A card path split into its components, and its host path. */
typedef struct McPath {
    int n;
    char part[kMcMaxDepth][kMcNameMax + 1];
    char host[kSaveFsPathMax];  // the card root joined with the components
} McPath;

static McCard sCard[2];
static McFile sFile[kMcMaxFiles];
static int sInit;
static int sLog;                // SSX3_MC_LOG
static unsigned long long sDelayNs;     // SSX3_MC_DELAY_MS
static int sPendingCmd;         // 0: no command since the last sync
static int sPendingResult;
static unsigned long long sPendingDue;  // EE time the command "finishes"
static int sGetInfoLast[2] = { 1, 1 };  // the last getinfo result logged per port (1: none yet)
static int sFreeLast[2] = { -1, -1 };

/** Logs a call and its result with SSX3_MC_LOG. */
#define MC_LOG(...) do { if (sLog) HostLog("mc", __VA_ARGS__); } while (0)

// ---- names and paths ----------------------------------------------------------------------------------------------

/** A deleted entry kept until its replacement is complete (see "replacing a save"). */
#define MC_OLD_SUFFIX ".ssx3old"

/** Whether @p s ends with @p suffix (and has more before it). */
static int HasSuffix(const char* s, const char* suffix)
{
    size_t n = strlen(s), k = strlen(suffix);
    return n > k && !strcmp(s + n - k, suffix);
}

/** Whether @p s is a card entry name this host can hold (no wildcards). */
static int ValidName(const char* s)
{
    size_t n = strlen(s);
    const char* p;
    if (n == 0 || n > kMcNameMax || !strcmp(s, ".") || !strcmp(s, ".."))
        return 0;
    if (s[n - 1] == '.' || s[n - 1] == ' ')                 // Windows drops them
        return 0;
    if (HasSuffix(s, SAVEFS_TMP_SUFFIX) || HasSuffix(s, MC_OLD_SUFFIX))
        return 0;                                           // the host's own files: hidden from the card
    for (p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 0x20 || strchr("\\:\"<>|", c) || c == '*' || c == '?')
            return 0;
    }
    return 1;
}

/** The card in @p port / @p slot, or 0 when none is inserted. */
static McCard* Card(int port, int slot)
{
    if (port < 0 || port > 1 || slot != 0 || !sCard[port].present)
        return 0;
    return &sCard[port];
}

/** Joins the card root and the first @p n components of @p p into @p out. */
static void HostJoin(const McCard* card, const McPath* p, int n, char* out)
{
    int i;
    size_t len;
    strcpy(out, card->root);
    for (i = 0; i < n; i++) {
        len = strlen(out);
        snprintf(out + len, kSaveFsPathMax - len, SAVEFS_SEP "%s", p->part[i]);
    }
}

/**
 * Splits card path @p path ("/a/b" or "a/b", from the root: the game never changes directory) into @p out; "." and
 * ".." are resolved. The last component may hold wildcards when @p wild is set. Returns 0, or kMcResNoEntry for a
 * name the card or the host cannot hold.
 */
static int Split(const McCard* card, const char* path, int wild, McPath* out)
{
    const char* s = path;
    out->n = 0;
    while (*s) {
        const char* e = strchr(s, '/');
        size_t len = e ? (size_t)(e - s) : strlen(s);
        char name[kMcNameMax + 1];
        if (len > kMcNameMax)
            return kMcResNoEntry;
        memcpy(name, s, len);
        name[len] = 0;
        s += len + (e != 0);
        if (len == 0 || !strcmp(name, "."))
            continue;
        if (!strcmp(name, "..")) {
            if (out->n > 0)
                out->n--;
            continue;
        }
        // a getdir pattern's last component only has to match: any bytes (the game passes one it never filled)
        if (out->n == kMcMaxDepth || !(wild && *s == 0 ? 1 : ValidName(name)))
            return kMcResNoEntry;
        strcpy(out->part[out->n++], name);
    }
    HostJoin(card, out, out->n, out->host);
    return 0;
}

/** Formats "mc<port>:/a/b" for logs. */
static const char* CardName(int port, const McPath* p)
{
    static char buf[sizeof sFile[0].card];
    int i;
    size_t len;
    snprintf(buf, sizeof buf, "mc%d:", port);
    for (i = 0; i < p->n; i++) {
        len = strlen(buf);
        snprintf(buf + len, sizeof buf - len, "/%s", p->part[i]);
    }
    if (p->n == 0)
        strcat(buf, "/");
    return buf;
}

// ---- space ----------------------------------------------------------------------------------------------------------

/** Rounds @p n up to whole units of @p unit. */
static unsigned int Units(unsigned int n, unsigned int unit)
{
    return (n + unit - 1) / unit;
}

/** SaveFsList's context for Usage. */
typedef struct UsageCtx {
    const char* dir;
    unsigned int entries;
    unsigned int clusters;
} UsageCtx;

static unsigned int Usage(const char* dir, int isRoot);

/** SaveFsList callback: counts one visible entry and the clusters it holds. */
static void UsageEntry(const SaveFsInfo* e, void* arg)
{
    UsageCtx* c = arg;
    char path[kSaveFsPathMax];
    if (!ValidName(e->name))
        return;
    c->entries++;
    if (!e->isDir) {
        c->clusters += Units(e->size, kMcClusterSize);
    } else if (snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s", c->dir, e->name) < (int)sizeof path) {
        c->clusters += Usage(path, 0);
    }
}

/**
 * The clusters directory @p dir holds: its entry table ("." and ".." included; the root's first cluster belongs to
 * the empty card) and everything in it.
 */
static unsigned int Usage(const char* dir, int isRoot)
{
    UsageCtx c;
    unsigned int table;
    c.dir = dir;
    c.entries = 0;
    c.clusters = 0;
    SaveFsList(dir, UsageEntry, &c);
    table = Units(c.entries + 2, kMcEntriesPerCluster);
    return c.clusters + table - (isRoot ? 1 : 0);
}

/** The card's free 1 KB clusters. */
static int FreeClusters(const McCard* card)
{
    unsigned int used = Usage(card->root, 1);
    return used >= kMcClusters ? 0 : (int)(kMcClusters - used);
}

// ---- the card's contents (logs) -------------------------------------------------------------------------------------

/** SaveFsList's context for LogDir. */
typedef struct ListCtx {
    const char* dir;
    const char* card;
    int depth;
    int count;
} ListCtx;

static void LogDir(const char* dir, const char* cardDir, int depth);

/** SaveFsList callback: logs one entry, and a directory's contents below it. */
static void LogEntry(const SaveFsInfo* e, void* arg)
{
    ListCtx* c = arg;
    char host[kSaveFsPathMax], card[kSaveFsPathMax];
    SaveFsInfo icon;
    if (!ValidName(e->name)) {
        HostLog("mc", "  (host only, not on the card: %s" SAVEFS_SEP "%s)", c->dir, e->name);
        return;
    }
    c->count++;
    snprintf(host, sizeof host, "%s" SAVEFS_SEP "%s", c->dir, e->name);
    snprintf(card, sizeof card, "%s/%s", c->card, e->name);
    if (!e->isDir) {
        HostLog("mc", "  %-40s %8u bytes", card, e->size);
        return;
    }
    {
        char iconPath[kSaveFsPathMax];
        snprintf(iconPath, sizeof iconPath, "%s" SAVEFS_SEP "icon.sys", host);
        HostLog("mc", "  %-40s <dir> %s", card,
                c->depth == 0 ? (SaveFsStat(iconPath, &icon) && !icon.isDir ? "icon.sys present" : "no icon.sys") : "");
    }
    if (c->depth < kMcMaxDepth)
        LogDir(host, card, c->depth + 1);
}

/** Logs the card directory @p dir (card name @p cardDir) and everything below it. */
static void LogDir(const char* dir, const char* cardDir, int depth)
{
    ListCtx c;
    c.dir = dir;
    c.card = cardDir;
    c.depth = depth;
    c.count = 0;
    SaveFsList(dir, LogEntry, &c);
}

/** Logs a port's card: its folder, free space and every entry. */
static void LogCard(int port)
{
    char name[8];
    if (!sCard[port].present)
        return;
    snprintf(name, sizeof name, "mc%d:", port);
    HostLog("mc", "%s %s: %d of %d clusters free", name, sCard[port].root, FreeClusters(&sCard[port]), kMcClusters);
    LogDir(sCard[port].root, name, 0);
}

/** The entries of one host directory, collected before any is renamed or deleted. */
typedef struct NameList {
    int n;
    struct { char name[256]; int isDir; } e[kMcMaxEntries];
} NameList;

/** SaveFsList callback: collects one entry. */
static void CollectEntry(const SaveFsInfo* e, void* arg)
{
    NameList* l = arg;
    if (l->n < kMcMaxEntries) {
        strcpy(l->e[l->n].name, e->name);
        l->e[l->n++].isDir = e->isDir;
    }
}

/**
 * Boot recovery (sceMcInit), over the whole card: deletes the temporary files of interrupted writes and rolls back
 * an interrupted save replacement or deletion: a kept "<name>.ssx3old" comes back as <name>, in place of anything
 * written since (a directory), or is dropped when a newer complete <name> exists (a file: its writes are atomic).
 */
static void Recover(const char* dir)
{
    NameList* l = malloc(sizeof *l);
    int i;
    if (!l)
        return;
    l->n = 0;
    SaveFsList(dir, CollectEntry, l);
    for (i = 0; i < l->n; i++) {
        char path[kSaveFsPathMax], base[kSaveFsPathMax];
        SaveFsInfo info;
        const char* name = l->e[i].name;
        if (snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s", dir, name) >= (int)sizeof path)
            continue;
        if (HasSuffix(name, SAVEFS_TMP_SUFFIX)) {
            HostLog("mc", "removing an unfinished write: %s", path);
            SaveFsRemove(path);
            continue;
        }
        if (!HasSuffix(name, MC_OLD_SUFFIX)) {
            if (l->e[i].isDir)
                Recover(path);
            continue;
        }
        strcpy(base, path);
        base[strlen(base) - (sizeof MC_OLD_SUFFIX - 1)] = 0;
        if (!l->e[i].isDir && SaveFsStat(base, &info)) {
            SaveFsRemove(path);                     // deleted, then written again completely
            continue;
        }
        if (l->e[i].isDir && SaveFsStat(base, &info)) {
            HostLog("mc", "a save replacement did not finish: %s goes back to the old save", base);
            SaveFsRemoveTree(base);
        }
        HostLog("mc", "restoring %s (deleted while a save was being replaced)", base);
        if (SaveFsRename(path, base) != 0)
            HostLog("mc", "cannot restore %s: %s", base, SaveFsError());
        else if (l->e[i].isDir)
            Recover(base);
    }
    free(l);
}

// ---- replacing a save -----------------------------------------------------------------------------------------------
// cPS2MemCard overwrites a save by deleting its files and its directory (states 54-59), then making them again
// (36-51, 22-24); on a card a crash in between loses the old save. Here a deleted file or directory is renamed to a
// hidden "<name>.ssx3old" until the next card command shows what the deletion was for (getinfo polls aside, which the
// game runs in between): the mkdir of the same directory starts a replacement, which completes when the new
// directory holds every file the old one had, all closed; anything else makes the deletion final. Until a
// replacement completes, the old save stays on the disk and the next boot's Recover goes back to it, so a crash
// leaves the old save or the new one.

static char sTrashDir[kSaveFsPathMax];      // a deleted directory, kept as <path>.ssx3old ("" none)
static char sTrashFile[8][kSaveFsPathMax];  // deleted files, kept as <path>.ssx3old
static int sTrashFiles;
static unsigned long long sTrashTime;       // EE time of the last deletion
static char sReplacing[kSaveFsPathMax];     // a directory made again in place of <path>.ssx3old ("" none)

/** Formats "<path>.ssx3old" into @p out. */
static void OldName(const char* path, char* out)
{
    snprintf(out, kSaveFsPathMax, "%s%s", path, MC_OLD_SUFFIX);
}

/** Makes the pending deletions final. */
static void PurgeTrash(void)
{
    char old[kSaveFsPathMax];
    int i;
    for (i = 0; i < sTrashFiles; i++) {
        OldName(sTrashFile[i], old);
        SaveFsRemove(old);
    }
    sTrashFiles = 0;
    if (sTrashDir[0]) {
        OldName(sTrashDir, old);
        SaveFsRemoveTree(old);
        sTrashDir[0] = 0;
    }
}

/**
 * Called as each card command starts, before its work: decides what pending deletions were for. A mkdir of the
 * deleted directory (@p mkdirHost) starts a replacement; a further delete (@p isDelete) continues the sequence; any
 * other command makes them final. @p poll (getinfo) decides only once the deletion is older than 2 s of EE time.
 */
static void Settle(int isDelete, const char* mkdirHost, int poll)
{
    if (!sTrashDir[0] && !sTrashFiles)
        return;
    if (poll && HostEeNowNs() - sTrashTime < 2000000000ULL + 3 * sDelayNs)
        return;
    if (mkdirHost && sTrashDir[0] && !strcmp(mkdirHost, sTrashDir)) {
        if (sReplacing[0] && strcmp(sReplacing, sTrashDir) != 0) {
            char old[kSaveFsPathMax];
            OldName(sReplacing, old);
            SaveFsRemoveTree(old);              // an earlier replacement that never completed: keep the newest only
        }
        strcpy(sReplacing, sTrashDir);
        sTrashDir[0] = 0;
        sTrashFiles = 0;                        // they moved with the directory
        MC_LOG("  replacing %s", sReplacing);
        return;
    }
    if (!isDelete)
        PurgeTrash();
}

/** SaveFsList's context for CheckReplaced. */
typedef struct ReplaceCtx {
    const char* dir;
    int missing;
} ReplaceCtx;

/** SaveFsList callback: counts an old file the new directory does not have yet. */
static void ReplaceEntry(const SaveFsInfo* e, void* arg)
{
    ReplaceCtx* c = arg;
    char path[kSaveFsPathMax];
    SaveFsInfo info;
    snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s", c->dir, e->name);
    if (HasSuffix(path, MC_OLD_SUFFIX))
        path[strlen(path) - (sizeof MC_OLD_SUFFIX - 1)] = 0;
    if (!SaveFsStat(path, &info) || info.isDir != e->isDir)
        c->missing++;
}

/** After a close: completes the pending replacement once the new directory has every old file and none is open. */
static void CheckReplaced(void)
{
    char old[kSaveFsPathMax];
    size_t n = strlen(sReplacing);
    ReplaceCtx c;
    int i;
    if (!sReplacing[0])
        return;
    for (i = 0; i < kMcMaxFiles; i++)
        if (sFile[i].used && !strncmp(sFile[i].host, sReplacing, n))
            return;
    OldName(sReplacing, old);
    c.dir = sReplacing;
    c.missing = 0;
    SaveFsList(old, ReplaceEntry, &c);
    if (c.missing)
        return;
    SaveFsRemoveTree(old);
    MC_LOG("  replaced %s: the old save is gone", sReplacing);
    sReplacing[0] = 0;
}

// ---- commands -------------------------------------------------------------------------------------------------------

/**
 * Records the command libmc would now run on the IOP; sceMcSync reports @p result. A command that changes the card
 * (@p changes) stays "running" for SSX3_MC_DELAY_MS, a slow card for crash tests; reads stay instant, so the boot's
 * card check and the menus keep their timing. Returns 0 (the command started).
 */
static int Issue(int cmd, int result, int changes)
{
    sPendingCmd = cmd;
    sPendingResult = result;
    sPendingDue = sDelayNs && changes ? HostEeNowNs() + sDelayNs : 0;
    return 0;
}

/** Fills a card timestamp from host time @p t, in Japan time as the PS2's clock keeps it. */
static void CardTime(long long t, McTime* out)
{
    time_t jst = (time_t)(t + 9 * 3600);
    struct tm tm;
    memset(out, 0, sizeof *out);
    if (!gmtime_r(&jst, &tm))
        return;
    out->sec = tm.tm_sec;
    out->min = tm.tm_min;
    out->hour = tm.tm_hour;
    out->day = tm.tm_mday;
    out->month = tm.tm_mon + 1;
    out->year = tm.tm_year + 1900;
}

/**
 * Writes open file @p f to the disk if it changed (@p what names the step in the SSX3_MC_LOG line); returns 0, or
 * kMcResFullDevice when the host write failed.
 */
static int Commit(McFile* f, const char* what)
{
    if (!f->dirty)
        return 0;
    if (SaveFsWriteAtomic(f->host, f->data, f->size) != 0) {
        HostLog("mc", "cannot write %s (%s): %s", f->card, f->host, SaveFsError());
        return kMcResFullDevice;
    }
    f->dirty = 0;
    if (sLog)
        HostLog("mc", "  %s %s, %u bytes", what, f->card, f->size);
    return 0;
}

/** The open descriptor @p fd, or 0. */
static McFile* File(int fd)
{
    return fd >= 0 && fd < kMcMaxFiles && sFile[fd].used ? &sFile[fd] : 0;
}

/** Whether a descriptor has host file @p host open. */
static int IsOpen(const char* host)
{
    int i;
    for (i = 0; i < kMcMaxFiles; i++)
        if (sFile[i].used && !strcmp(sFile[i].host, host))
            return 1;
    return 0;
}

/** Whether the parent directory of @p p exists. */
static int ParentExists(const McCard* card, const McPath* p)
{
    char dir[kSaveFsPathMax];
    SaveFsInfo info;
    HostJoin(card, p, p->n - 1, dir);
    return SaveFsStat(dir, &info) && info.isDir;
}

/** sceMcOpen's work: opens (and with kMcOpenCreate creates) a file; returns the descriptor or an mcman error. */
static int Open(int port, int slot, const char* name, int mode)
{
    McCard* card = Card(port, slot);
    McPath p;
    SaveFsInfo info;
    McFile* f = 0;
    int i, exists;
    if (!card)
        return kMcResNoCard;
    if (Split(card, name, 0, &p) < 0 || p.n == 0 || !ParentExists(card, &p))
        return kMcResNoEntry;
    exists = SaveFsStat(p.host, &info);
    if (exists && info.isDir)
        return kMcResNoEntry;
    if (!exists && !(mode & kMcOpenCreate))
        return kMcResNoEntry;
    for (i = 0; i < kMcMaxFiles && !f; i++)
        if (!sFile[i].used)
            f = &sFile[i];
    if (!f)
        return kMcResUpLimitHandle;
    memset(f, 0, sizeof *f);
    strcpy(f->host, p.host);
    strcpy(f->card, CardName(port, &p));
    f->port = port;
    f->mode = mode & (kMcOpenRead | kMcOpenWrite);
    if (exists && !(mode & kMcOpenTrunc)) {
        if (SaveFsReadAll(p.host, &f->data, &f->size) != 0) {
            HostLog("mc", "cannot read %s (%s): %s", f->card, p.host, SaveFsError());
            return kMcResNoEntry;
        }
        f->cap = f->size;
    } else if (!exists || info.size != 0) {
        // a new (or truncated) file is on the card at once, empty; its entry may need a directory cluster
        if (!exists && FreeClusters(card) < 1)
            return kMcResFullDevice;
        f->dirty = 1;
        if (Commit(f, "created") != 0)
            return kMcResFullDevice;
    }
    f->used = 1;
    return (int)(f - sFile);
}

/** sceMcMkdir's work. */
static int Mkdir(int port, int slot, const char* name)
{
    McCard* card = Card(port, slot);
    McPath p;
    SaveFsInfo info;
    if (!card)
        return kMcResNoCard;
    if (Split(card, name, 0, &p) < 0 || p.n == 0 || !ParentExists(card, &p) || SaveFsStat(p.host, &info))
        return kMcResNoEntry;                       // mcman's answer to an existing entry too
    if (FreeClusters(card) < 1)
        return kMcResFullDevice;
    if (SaveFsMkdir(p.host) != 0) {
        HostLog("mc", "cannot make %s (%s): %s", CardName(port, &p), p.host, SaveFsError());
        return kMcResFullDevice;
    }
    return kMcResSucceed;
}

/** SaveFsList callback: counts a directory's visible entries. */
static void CountEntry(const SaveFsInfo* e, void* arg)
{
    if (ValidName(e->name))
        ++*(int*)arg;
}

/** sceMcDelete's work: a file, or an empty directory. */
static int Delete(int port, int slot, const char* name)
{
    McCard* card = Card(port, slot);
    McPath p;
    SaveFsInfo info;
    char old[kSaveFsPathMax];
    int n = 0;
    if (!card)
        return kMcResNoCard;
    if (Split(card, name, 0, &p) < 0 || p.n == 0 || !SaveFsStat(p.host, &info))
        return kMcResNoEntry;
    OldName(p.host, old);
    if (!info.isDir) {
        if (IsOpen(p.host))
            return kMcResDeniedPermit;
        SaveFsRemove(old);
        if (sTrashFiles == (int)(sizeof sTrashFile / sizeof sTrashFile[0]))
            PurgeTrash();
        if (SaveFsRename(p.host, old) != 0)
            goto fail;
        strcpy(sTrashFile[sTrashFiles++], p.host);
        sTrashTime = HostEeNowNs();
        return kMcResSucceed;
    }
    SaveFsList(p.host, CountEntry, &n);
    if (n)
        return kMcResNotEmpty;
    if (sTrashDir[0])
        PurgeTrash();
    for (n = 0; n < sTrashFiles; n++) {
        char f[kSaveFsPathMax];
        size_t k = strlen(p.host);
        if (strncmp(sTrashFile[n], p.host, k) != 0 || sTrashFile[n][k] != SAVEFS_SEP[0]) {
            OldName(sTrashFile[n], f);
            SaveFsRemove(f);                        // deleted elsewhere: final now
        }
    }
    if (!strcmp(p.host, sReplacing))
        sReplacing[0] = 0;                          // the replacement itself is going: its old copy too
    SaveFsRemoveTree(old);
    if (SaveFsRename(p.host, old) != 0)
        goto fail;
    strcpy(sTrashDir, p.host);
    sTrashFiles = 0;                                // the deleted files were in it (cPS2MemCard deletes them first)
    sTrashTime = HostEeNowNs();
    return kMcResSucceed;
fail:
    HostLog("mc", "cannot delete %s (%s): %s", CardName(port, &p), p.host, SaveFsError());
    return kMcResDeniedPermit;
}

/** Shell-style match of @p name against @p pat (* any run, ? one character). */
static int Match(const char* pat, const char* name)
{
    if (*pat == 0)
        return *name == 0;
    if (*pat == '*')
        return Match(pat + 1, name) || (*name && Match(pat, name + 1));
    if (*name && (*pat == '?' || *pat == *name))
        return Match(pat + 1, name + 1);
    return 0;
}

/** SaveFsList's context for GetDir. */
typedef struct DirCtx {
    const char* dir;
    int n;
    SaveFsInfo e[kMcMaxEntries];
} DirCtx;

/** SaveFsList callback: collects one visible entry. */
static void DirEntry(const SaveFsInfo* e, void* arg)
{
    DirCtx* c = arg;
    if (ValidName(e->name) && c->n < kMcMaxEntries)
        c->e[c->n++] = *e;
}

/** qsort order of directory entries: "." and ".." first, then by name (bytes), so every host lists alike. */
static int EntryOrder(const void* a, const void* b)
{
    return strcmp(((const SaveFsInfo*)a)->name, ((const SaveFsInfo*)b)->name);
}

/** sceMcGetDir's work: the entries of a directory that match the last component of @p pattern. */
static int GetDir(int port, int slot, const char* pattern, int maxEntries, McDirEntry* table)
{
    static DirCtx* sCtx;                            // 68 KB: on the heap, not in .bss (round B2)
    DirCtx* c;
    McCard* card = Card(port, slot);
    McPath p;
    SaveFsInfo dir;
    char last[kMcNameMax + 1];
    int i, found = 0;
    if (!card)
        return kMcResNoCard;
    if (Split(card, pattern, 1, &p) < 0)
        return kMcResNoEntry;
    if (p.n == 0)
        return 0;                                   // "/": the root has no entry of its own
    strcpy(last, p.part[p.n - 1]);
    HostJoin(card, &p, p.n - 1, p.host);
    if (!SaveFsStat(p.host, &dir) || !dir.isDir)
        return kMcResNoEntry;
    if (!sCtx && !(sCtx = malloc(sizeof *sCtx)))
        HostFatal("memcard", "sceMcGetDir: out of memory");
    c = sCtx;
    c->dir = p.host;
    c->n = 0;
    SaveFsList(p.host, DirEntry, c);
    qsort(c->e, c->n, sizeof c->e[0], EntryOrder);
    for (i = -2; i < c->n && found < maxEntries; i++) {
        SaveFsInfo e;
        McDirEntry* out = &table[found];
        if (i < 0) {
            e = dir;                                // "." and "..": directories, dated as this one
            strcpy(e.name, i == -2 ? "." : "..");
        } else {
            e = c->e[i];
        }
        if (!Match(last, e.name))
            continue;
        memset(out, 0, sizeof *out);
        CardTime(e.mtime, &out->create);
        out->modify = out->create;
        out->attr = e.isDir ? kMcAttrDir : kMcAttrFile;
        if (e.isDir) {
            int n = 0;
            char sub[kSaveFsPathMax];
            if (i >= 0 && snprintf(sub, sizeof sub, "%s" SAVEFS_SEP "%s", p.host, e.name) < (int)sizeof sub)
                SaveFsList(sub, CountEntry, &n);
            out->size = i == -1 ? 0 : (unsigned int)(i == -2 ? c->n : n) + 2;
        } else {
            out->size = e.size;
        }
        strcpy((char*)out->name, e.name);
        found++;
    }
    return found;
}

// ---- libmc ----------------------------------------------------------------------------------------------------------

/** sceMcInit: starts the memory card library: finds the save folder and the cards in it. */
int sceMcInit(void)
{
    const char* root = SaveFsRoot();
    const char* env;
    int port;
    if (sInit)
        return 0;
    sInit = 1;
    env = getenv("SSX3_MC_LOG");
    sLog = env && *env && strcmp(env, "0") != 0;
    env = getenv("SSX3_MC_DELAY_MS");
    sDelayNs = env && *env ? (unsigned long long)strtoul(env, 0, 10) * 1000000ULL : 0;
    env = getenv("SSX3_MC1");
    for (port = 0; port < 2; port++) {
        McCard* card = &sCard[port];
        if (port == 1 && !(env && *env && strcmp(env, "0") != 0))
            break;
        snprintf(card->root, sizeof card->root, "%s" SAVEFS_SEP "mc%d", root, port);
        if (SaveFsMkdirs(card->root) != 0)
            HostFatal("mc", "cannot make the memory card folder %s: %s (set SSX3_SAVE_DIR)", card->root, SaveFsError());
        card->present = 1;
        Recover(card->root);
    }
    HostLog("mc", "sceMcInit: memory card folders in %s: mc0 (port 0)%s", root,
            sCard[1].present ? ", mc1 (port 1)" : "; port 1 empty (SSX3_MC1=1 inserts mc1)");
    if (sLog) {
        LogCard(0);
        LogCard(1);
    }
    return 0;
}

/** sceMcGetInfo: the card type, free clusters and format of a port's card. */
int sceMcGetInfo(int port, int slot, int* type, int* freeClusters, int* format)
{
    McCard* card = Card(port, slot);
    int result = kMcResNoCard, nfree = 0;
    if (sPendingCmd)
        return kMcErrBusy;
    Settle(0, 0, 1);
    if (card) {
        result = card->reported ? kMcResSucceed : kMcResChangedCard;
        card->reported = 1;
        nfree = FreeClusters(card);
    }
    if (type)
        *type = card ? kMcTypePs2 : 0;
    if (freeClusters)
        *freeClusters = nfree;
    if (format)
        *format = card != 0;
    if (port >= 0 && port <= 1 && (result != sGetInfoLast[port] || nfree != sFreeLast[port])) {
        MC_LOG("getinfo port %d -> %d (%d clusters free)", port, result, nfree);
        sGetInfoLast[port] = result;
        sFreeLast[port] = nfree;
    }
    return Issue(kMcFuncGetInfo, result, 0);
}

/** sceMcGetDir: lists the entries of a directory matching the pattern's last component (wildcards * and ?). */
int sceMcGetDir(int port, int slot, const char* pattern, int mode, int maxEntries, void* table)
{
    int result;
    if (sPendingCmd)
        return kMcErrBusy;
    if (pattern == 0 || pattern[0] == 0)
        return kMcErrInvalidPath;
    if (mode != 0)
        HostFatal("mc", "sceMcGetDir %s: continuing a listing (mode %d) is not implemented", pattern, mode);
    Settle(0, 0, 0);
    result = GetDir(port, slot, pattern, maxEntries, (McDirEntry*)table);
    MC_LOG("getdir mc%d:%s max %d -> %d", port, pattern, maxEntries, result);
    return Issue(kMcFuncGetDir, result, 0);
}

/** sceMcOpen: opens a file (mode 1 read, 2 write, 3 both, | 0x200 create, | 0x400 truncate); result: the descriptor. */
int sceMcOpen(int port, int slot, const char* name, int mode)
{
    int result;
    if (sPendingCmd)
        return kMcErrBusy;
    if (name == 0 || name[0] == 0)
        return kMcErrInvalidPath;
    Settle(0, 0, 0);
    result = Open(port, slot, name, mode);
    MC_LOG("open mc%d:%s mode 0x%x -> %d", port, name, mode, result);
    return Issue(kMcFuncOpen, result, (mode & kMcOpenWrite) != 0);
}

/** sceMcMkdir: creates a directory; an existing entry gives -4, as on the card. */
int sceMcMkdir(int port, int slot, const char* name)
{
    int result;
    if (sPendingCmd)
        return kMcErrBusy;
    if (name == 0 || name[0] == 0)
        return kMcErrInvalidPath;
    {
        McCard* card = Card(port, slot);
        McPath p;
        Settle(0, card && Split(card, name, 0, &p) == 0 ? p.host : 0, 0);
    }
    result = Mkdir(port, slot, name);
    MC_LOG("mkdir mc%d:%s -> %d", port, name, result);
    if (sLog && result == 0)
        LogCard(port);
    return Issue(kMcFuncMkdir, result, 1);
}

/** sceMcDelete: deletes a file or an empty directory. */
int sceMcDelete(int port, int slot, const char* name)
{
    int result;
    if (sPendingCmd)
        return kMcErrBusy;
    if (name == 0 || name[0] == 0)
        return kMcErrInvalidPath;
    Settle(1, 0, 0);
    result = Delete(port, slot, name);
    MC_LOG("delete mc%d:%s -> %d", port, name, result);
    return Issue(kMcFuncDelete, result, 1);
}

/** sceMcRead: reads up to @p size bytes at the file position; the result is the byte count. */
int sceMcRead(int fd, void* buf, int size)
{
    McFile* f = File(fd);
    int result;
    if (sPendingCmd)
        return kMcErrBusy;
    Settle(0, 0, 0);
    if (!f)
        result = kMcResNoEntry;
    else if (!(f->mode & kMcOpenRead) || size < 0)
        result = kMcResDeniedPermit;
    else {
        unsigned int left = f->pos < f->size ? f->size - f->pos : 0;
        result = (unsigned int)size < left ? size : (int)left;
        if (result > 0)
            memcpy(buf, f->data + f->pos, result);
        f->pos += result;
    }
    MC_LOG("read %d %s, %d bytes -> %d", fd, f ? f->card : "?", size, result);
    return Issue(kMcFuncRead, result, 0);
}

/** sceMcWrite: writes @p size bytes at the file position (in memory until flush / close); the result is the count. */
int sceMcWrite(int fd, const void* buf, int size)
{
    McFile* f = File(fd);
    int result = size;
    if (sPendingCmd)
        return kMcErrBusy;
    Settle(0, 0, 0);
    if (!f)
        result = kMcResNoEntry;
    else if (!(f->mode & kMcOpenWrite) || size < 0)
        result = kMcResDeniedPermit;
    else if (size > 0) {
        unsigned int end = f->pos + size;
        McCard* card = &sCard[f->port];
        int grow = (int)Units(end, kMcClusterSize) - (int)Units(f->size, kMcClusterSize);
        if (end > f->size && grow > 0 && grow > FreeClusters(card)) {
            result = kMcResFullDevice;
        } else {
            if (end > f->cap) {
                unsigned char* d = realloc(f->data, end);
                if (!d)
                    HostFatal("mc", "out of memory writing %s", f->card);
                f->data = d;
                f->cap = end;
            }
            if (f->pos > f->size)
                memset(f->data + f->size, 0, f->pos - f->size);
            memcpy(f->data + f->pos, buf, size);
            f->pos = end;
            if (end > f->size)
                f->size = end;
            f->dirty = 1;
        }
    }
    MC_LOG("write %d %s, %d bytes -> %d", fd, f ? f->card : "?", size, result);
    return Issue(kMcFuncWrite, result, 1);
}

/** sceMcSeek: moves the file position (origin 0 start, 1 current, 2 end); the result is the new position. */
int sceMcSeek(int fd, int offset, int origin)
{
    McFile* f = File(fd);
    long long pos = 0;
    int result;
    if (sPendingCmd)
        return kMcErrBusy;
    Settle(0, 0, 0);
    if (f)
        pos = (origin == 1 ? (long long)f->pos : origin == 2 ? (long long)f->size : 0) + offset;
    if (!f)
        result = kMcResNoEntry;
    else if (origin < 0 || origin > 2 || pos < 0 || pos > 0x7FFFFFFF)
        result = kMcResDeniedPermit;
    else
        result = (int)(f->pos = (unsigned int)pos);
    MC_LOG("seek %d %s, %d from %d -> %d", fd, f ? f->card : "?", offset, origin, result);
    return Issue(kMcFuncSeek, result, 0);
}

/** sceMcFlush: writes an open file's changes to the card (crash-safe: the file is the old one or the new one). */
int sceMcFlush(int fd)
{
    McFile* f = File(fd);
    int result, wrote;
    if (sPendingCmd)
        return kMcErrBusy;
    Settle(0, 0, 0);
    wrote = f && f->dirty;
    result = f ? Commit(f, "wrote") : kMcResNoEntry;
    MC_LOG("flush %d %s -> %d", fd, f ? f->card : "?", result);
    return Issue(kMcFuncFlush, result, wrote);
}

/** sceMcClose: writes an open file's changes to the card and frees the descriptor. */
int sceMcClose(int fd)
{
    McFile* f = File(fd);
    int result, wrote;
    if (sPendingCmd)
        return kMcErrBusy;
    Settle(0, 0, 0);
    wrote = f && f->dirty;
    result = f ? Commit(f, "wrote") : kMcResNoEntry;
    MC_LOG("close %d %s -> %d", fd, f ? f->card : "?", result);
    if (f) {
        int port = f->port;
        free(f->data);
        memset(f, 0, sizeof *f);
        CheckReplaced();
        if (sLog)
            LogCard(port);
    }
    return Issue(kMcFuncClose, result, wrote);
}

/** sceMcSync: reports the pending command: 1 finished (its number and result), 0 still running, -1 none. */
int sceMcSync(int mode, int* cmd, int* result)
{
    if (sPendingCmd == 0)
        return -1;
    if (cmd)
        *cmd = sPendingCmd;
    if (sPendingDue) {
        if (mode != 0 && HostEeNowNs() < sPendingDue)
            return 0;
        while (HostEeNowNs() < sPendingDue)
            ;                                   // mode 0 waits (libmc sleeps between polls; nothing else runs here)
    }
    if (result)
        *result = sPendingResult;
    sPendingCmd = 0;
    sPendingDue = 0;
    return 1;
}
