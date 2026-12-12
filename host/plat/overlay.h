// Host platform layer: plat/fs's file overlay and file-access log (track import T0a, docs/tracks/T0.md). Never
// compiled by the PS2 build.
//
// The overlay: host directories mounted over the disc, in order (SSX3_MOUNTS, else the installed Track Packs and the
// save folder's mounts.txt; round TP: packs converted while the game runs fill their reserved entries, overlay.c).
// Each mount mirrors the disc's tree (<mount>/DATA/WORLDS/X.BIG is the game's /DATA/WORLDS/X.BIG); a later mount wins
// over an earlier one and over the disc, and every such overlap is reported in the boot log ("[overlay] ..."). The
// game's own file table takes the mounted files (include/plat/cdfs.h: PlatOverlayList) as extents past the image's
// end, and host/plat/cdvd.c serves those sectors from the host files through the same sceCdRead, so reads complete
// as the disc's do. The game's lookups, existence checks and big-file opens see one disc.
//
// The file-access log (SSX3_FILE_LOG=<file>): one line per file-table lookup and per disc read, named by file, with no
// addresses or times, so two runs of the same input (lockstep) give the same bytes.
#ifndef HOST_PLAT_OVERLAY_H
#define HOST_PLAT_OVERLAY_H
#ifdef __cplusplus
extern "C" {
#endif

/** The first sector of the overlay's extents, or 0xFFFFFFFF when nothing is mounted. Valid once the disc is listed. */
unsigned int PlatOverlayBase(void);

/**
 * Reads @p sectors sectors from overlay sector @p lsn (>= PlatOverlayBase()) into @p buf: a file's bytes, then zeros
 * to its extent's end. @return the bytes read, or -1 when a sector is outside every extent or a host read fails
 */
long PlatOverlayRead(unsigned int lsn, unsigned int sectors, void* buf);

/**
 * The game path of the overlay file holding sector @p lsn ("/DATA/WORLDS/X.BIG"), and in @p offset the sector's
 * offset in it and in @p mount its mount (1-based). @return the path, or 0 when no overlay file holds it
 */
const char* PlatOverlayName(unsigned int lsn, unsigned int* offset, int* mount);

/**
 * The mount (1-based) that serves game path @p path, as listed in the file table (a leading '/', any case).
 * @return the mount, or 0 when the disc (or nothing) serves it
 */
int PlatOverlayMountOf(const char* path);
/**
 * Reads up to @p n bytes at byte @p at of the mounted file that serves game path @p path (as PlatOverlayMountOf finds
 * it), for host-side checks: no file-access log line, the game's file table untouched. @p size, when not null, gets
 * the file's size. @return the bytes read (fewer at the file's end), or -1 when no mount serves it or the read fails
 */
long PlatOverlayReadPath(const char* path, unsigned int at, void* buf, unsigned int n, unsigned int* size);
/**
 * Round TO: the host folder of mount @p mount (1-based, as PlatOverlayMountOf gives it): a Track Pack's folder holds
 * its manifest.json there (pc/hub's PUT /v1/me/tracks). @return the folder, or 0 for no such mount
 */
const char* PlatOverlayMountDir(int mount);
/**
 * The game path of the overlay's file @p index (0-based, in path order; round FE2: pc/tracks/packs.cpp lists the
 * tracks' descriptions), with its mount in @p mount when not null. Only files in the game's file table count.
 * @return the path ("/DATA/WORLDS/X.BIG"), or 0 past the last file
 */
const char* PlatOverlayPathAt(int index, int* mount);

/**
 * Round TP (docs/tracks/PACKAGING.md): mounts the Track Pack folder @p dir (its DATA/WORLDS files) while the game
 * runs, as a pack converted in the Track Packs menu: each file fills its path's reserved entry (PcPackmanReservations)
 * with a new extent past the last one; files of a pack mounted before are replaced. Files that are not reserved, or
 * that another mount serves, are skipped (logged). @return the files mounted, or -1 when the disc is not listed yet
 */
int PlatOverlayFill(const char* dir);
/**
 * Round TP: unmounts the Track Pack folder @p dir (before it is converted again or removed): its files are closed and
 * their entries become placeholders again (size 0). @return the files unmounted
 */
int PlatOverlayUnfill(const char* dir);

/** The disc image's size in sectors (host/plat/cdvd.c); the overlay's extents start past it. */
unsigned int PlatCdImageSectors(void);

/**
 * Round UX2 (pc/ui's assets): reads @p n bytes at byte @p at of the disc's file @p path ("DATA/UI/FE_1.SSH": the
 * image's own file, not a mounted one) into @p buf; @p n 0 only finds it. @p size (may be 0) receives the file's size.
 * @return the bytes read, or -1 when the file is missing or the read fails
 */
long PlatCdReadPath(const char* path, unsigned int at, void* buf, unsigned int n, unsigned int* size);

/** 1 when SSX3_FILE_LOG names a file-access log. */
int PlatFileLogOn(void);

/** Appends one line (printf format, no newline) to the file-access log, when it is on. */
void PlatFileLog(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_OVERLAY_H */
