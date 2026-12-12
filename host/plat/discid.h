// Host platform layer: which PS2 disc an image holds (round TP, notes/tracks/PACKAGING.md). Never compiled by the PS2
// build.
//
// The Track Packs manager (pc/tracks/packman.cpp) identifies the images the player gives it, or that it finds beside
// the SSX 3 image, by the boot file SYSTEM.CNF names (BOOT2 = cdrom0:\SLUS_203.26;1), never by the file's name. An
// image is an ISO 9660 volume of 2048-byte sectors (.iso), or a raw CD image of 2352-byte sectors (.bin: Mode 2 Form 1
// user data at +24, Mode 1 at +16); a .cue names its .bin. Read only: a few sectors of the image.
#ifndef HOST_PLAT_DISCID_H
#define HOST_PLAT_DISCID_H
#ifdef __cplusplus
extern "C" {
#endif

/** What an image holds (PlatDiscIdentify). */
typedef struct PlatDiscId {
    char serial[16];            ///< the boot file's name, "SLUS_203.26" ("" when unknown)
    int sector;                 ///< 2048 (.iso) or 2352 (raw .bin)
    int game;                   ///< kPlatDiscTricky / kPlatDiscSsx when the disc holds that game's files, else 0
} PlatDiscId;

enum {
    kPlatDiscTricky = 1,        ///< SSX Tricky's files (DATA/MODELS/GARI.BIG), any region
    kPlatDiscSsx = 2            ///< SSX (2000)'s (DATA/MODELS/WARMUP.BIG), any region
};

/**
 * Identifies the image at @p path (UTF-8; a .cue: its first FILE). @return 1 with @p out filled, or 0 with the reason
 * in @p why (a sentence for the player: not a disc image, a compressed one, incomplete, unreadable)
 */
int PlatDiscIdentify(const char* path, PlatDiscId* out, char* why, int cap);

/**
 * The image a .cue at @p cue names (its first FILE, beside it) into @p out. @return 1, or 0 when @p cue is not a .cue
 * or names none (@p out then holds @p cue)
 */
int PlatDiscCueImage(const char* cue, char* out, int cap);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_DISCID_H */
