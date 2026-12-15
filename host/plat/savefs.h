// Host platform layer: plat/save's file system helpers: the save folder and crash-safe file writes
// (docs/port/SAVE.md). Paths are UTF-8; the Windows side converts them to UTF-16. Never compiled by the PS2 build.
#ifndef HOST_PLAT_SAVEFS_H
#define HOST_PLAT_SAVEFS_H

#ifdef __cplusplus
extern "C" {
#endif

enum { kSaveFsPathMax = 1024 };

#ifdef _WIN32
#define SAVEFS_SEP "\\"
#else
#define SAVEFS_SEP "/"
#endif

/** What SaveFsStat and SaveFsList report about a host file or directory. */
typedef struct SaveFsInfo {
    char name[256];             // the last path component (SaveFsList only)
    int isDir;
    unsigned int size;          // bytes (files; 0 for directories)
    long long mtime;            // last write, seconds since 1970 UTC
} SaveFsInfo;

/** The save folder: SSX3_SAVE_DIR, else %APPDATA%\SSX3 (Windows) or $XDG_DATA_HOME/ssx3 / ~/.local/share/ssx3. */
const char* SaveFsRoot(void);
/**
 * Round L1B: the save folder as the environment names it now, without SaveFsRoot's cache (the thumbnails' run sets
 * its own SSX3_SAVE_DIR before anything reads it: pc/tracks/packlock.cpp). @return 0, or -1 when none can be named
 */
int SaveFsRootNow(char* out, int cap);

/** Fills @p info for @p path; returns 1 when it exists, 0 when it does not (or cannot be read). */
int SaveFsStat(const char* path, SaveFsInfo* info);

/** Calls @p fn for each entry of directory @p dir (not "." and ".."); returns 0, or -1 when @p dir cannot be read. */
int SaveFsList(const char* dir, void (*fn)(const SaveFsInfo* entry, void* ctx), void* ctx);

/** Creates directory @p path (one level); returns 0 or -1. */
int SaveFsMkdir(const char* path);

/** Creates directory @p path and any missing parents; returns 0 or -1. */
int SaveFsMkdirs(const char* path);

/** Deletes file @p path; returns 0 or -1. */
int SaveFsRemove(const char* path);

/** Deletes the empty directory @p path; returns 0 or -1. */
int SaveFsRmdir(const char* path);

/** Renames @p from to @p to (same directory; @p to must not exist); returns 0 or -1. */
int SaveFsRename(const char* from, const char* to);

/** Deletes @p path and, for a directory, everything in it; returns 0, or -1 when something stayed. */
int SaveFsRemoveTree(const char* path);

/**
 * Opens file @p path with fopen's @p mode ("rb", "wb", "ab" ...); the path is UTF-8 on every host (Windows: _wfopen).
 * Round N0d (pc/record/inputrecord.cpp: a file written in pieces). @return the FILE* (as void*), or 0
 */
void* SaveFsOpen(const char* path, const char* mode);
/** Reads all of file @p path into a malloc'd buffer (*@p data, may be 0 for an empty file); returns 0 or -1. */
int SaveFsReadAll(const char* path, unsigned char** data, unsigned int* size);

/**
 * Replaces file @p path with @p size bytes, crash-safe: writes "<path>" SAVEFS_TMP_SUFFIX, flushes it to the disk and
 * renames it over @p path, so the file holds either its old bytes or the new ones. Returns 0 or -1.
 */
int SaveFsWriteAtomic(const char* path, const void* data, unsigned int size);

/** The suffix of SaveFsWriteAtomic's temporary files; one left behind is an unfinished write. */
#define SAVEFS_TMP_SUFFIX ".ssx3tmp"

/** The last host error as text (errno / GetLastError), for logs. */
const char* SaveFsError(void);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_SAVEFS_H */
