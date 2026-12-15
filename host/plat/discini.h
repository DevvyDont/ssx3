// Host platform layer: disc.ini, the disc images the game reads (round TP, docs/tracks/PACKAGING.md). Never compiled
// by the PS2 build.
//
// The save folder's disc.ini (SaveFsRoot()/disc.ini) holds "key = value" lines and ';' comments: iso_path, the SSX 3
// image a clean build reads its data from (host/clean/discdata.c), and since round TP tricky_path and ssx_path, the
// SSX Tricky and SSX (2000) images the Track Packs are converted from (round TPC: by the SSX3+ launcher, which reads
// and writes them as this file does; the game keeps them when it writes iso_path). Values are UTF-8 paths.
#ifndef HOST_PLAT_DISCINI_H
#define HOST_PLAT_DISCINI_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * The value of @p key in disc.ini into @p out (@p cap bytes).
 * @return 1, or 0 when there is none (or it is too long)
 */
int PlatDiscIniGet(const char* key, char* out, int cap);

/**
 * Sets @p key to @p value in disc.ini (crash-safe), keeping every other line; a missing file starts with a comment.
 * @return 1, or 0 when it cannot be written (logged)
 */
int PlatDiscIniSet(const char* key, const char* value);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_DISCINI_H */
