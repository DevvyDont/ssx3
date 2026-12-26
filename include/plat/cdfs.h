#ifndef PLAT_CDFS_H
#define PLAT_CDFS_H
// PORT: the disc file system's platform seams (track import T0a, docs/tracks/T0.md). RealCore's CDVD_ code lists the
// disc once at boot and looks files up in its own hashed file table; the host's file overlay (host/plat/overlay.c)
// adds mounted host files to that list as extents past the image's end, which host/plat/cdvd.c serves by sector.
// Declared here only, for the host-only lines in src/ealib/realfile/cdvdfs.c; the PS2 build never calls them.

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Adds the overlay's mounted files to the disc's file list (CDVD_initFileSystem, after its ISO 9660 walk). The list
 * holds 264-byte entries: the path (256 bytes, "/DATA/WORLDS/BAM.BIG"), the start sector, the size. A mounted file
 * with a disc file's path takes over that entry's extent; any other is appended while the list holds fewer than
 * @p capacity entries.
 *
 * @param list  the file list
 * @param count  its entries
 * @param capacity  the most it may hold (the file table's size)
 * @return the new count (@p count with no mounts)
 */
unsigned int PlatOverlayList(void* list, unsigned int count, unsigned int capacity);

/**
 * The file-access log's lookup line (SSX3_FILE_LOG): CDVD_findFileNumber looked @p path up in the file table.
 *
 * @param path  the normalised path (a leading '/', upper case)
 * @param found  1 when the table has it
 */
void PlatFileLogLookup(const char* path, int found);

#ifdef __cplusplus
}
#endif

#endif /* PLAT_CDFS_H */
