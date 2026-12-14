// pc/tracks/packman.h: the Track Packs manager, the player's side of SSX (2000) and SSX Tricky tracks (round TP;
// docs/tracks/PACKAGING.md). Host build only.
//
// The player converts a pack from their own disc in the Track Packs menu (pc/fe/trackpacks.cpp); nothing to type or
// edit. The manager:
//   - finds the disc images: the ones disc.ini remembers (tricky_path, ssx_path), else any image in the SSX 3 image's
//     folder or its direct subfolders (.iso, .bin, .cue, .img), each identified by its boot serial (host/plat/discid),
//     never by its name; else the player picks one in the system's file dialog (SDL's; SSX3_PACK_PICK answers it in
//     tests);
//   - runs the converter shipped beside the game (converter/python/python.exe -I converter/tools/tracks/
//     convert_pack.py: a pinned embeddable CPython and the fork's tools/tracks; SSX3_CONVERTER / SSX3_PYTHON override
//     both) as a hidden child process in a job object, reads its progress lines on a thread, and cancels it by closing
//     its stdin;
//   - converts into the pack's folder, TrackPacks/<pack> (%LOCALAPPDATA%\SSX3\TrackPacks; SSX3_PACKS_DIR, else
//     SSX3_SAVE_DIR/TrackPacks when that is set), a mount of the file overlay: mounted at boot (PcPackmanBootMounts)
//     and, after a conversion in the menu, at once (PlatOverlayFill into the entries PcPackmanReservations reserved),
//     then the registry is read again (PcPacksRescan): the courses appear with no restart;
//   - reads each pack's manifest.json (convert_pack.py writes it) for its state: whole, some courses missing, or made
//     by another converter version ("needs updating": converted again from the remembered image with one press);
//   - removes a pack's converted folder on request (never the disc image).
// With SSX3_MOUNTS set (the dev flow, tests), or without the converter, nothing of this runs: no reservations, no
// rows in the menu; installed packs are still mounted without SSX3_MOUNTS.
#ifndef PC_TRACKS_PACKMAN_H
#define PC_TRACKS_PACKMAN_H
#ifdef __cplusplus
extern "C" {
#endif

/** A pack's state in the menu. */
enum PcPackmanState {
    kPcPackmanNone = 0,         /**< not converted */
    kPcPackmanReady = 1,        /**< every course in place, by this converter */
    kPcPackmanPartial = 2,      /**< some courses in place (a failure or a cancel) */
    kPcPackmanOutdated = 3,     /**< converted by another converter version: needs updating */
    kPcPackmanConverting = 4    /**< the converter runs */
};

/** What the menu shows of a pack (PcPackmanGet). */
typedef struct PcPackmanInfo {
    int state;                  /**< PcPackmanState */
    int courses;                /**< the pack's courses (SSX Tricky 11, SSX (2000) 9) */
    int have;                   /**< the courses in place */
    int done, total;            /**< converting: the courses finished so far (converted, kept or failed), of total */
    char current[32];           /**< converting: the course being converted ("" between courses) */
    unsigned int megabytes;     /**< the pack folder's size (MB) */
    int image;                  /**< 1: a disc image of this pack is known (remembered or found) */
    int imageFound;             /**< 1: it was found beside the SSX 3 image (not picked) */
    int imageGone;              /**< 1: the remembered image is not there any more ("needs your disc again") */
    char imageName[64];         /**< the image's file name, no folder ("" none) */
    char message[200];          /**< the last outcome or problem, a sentence for the player ("" none) */
    int error;                  /**< 1: the message is a problem; 2: a conversion failed (its log: PcPackmanLogShown) */
    int picking;                /**< the file dialog is open */
    int scanning;               /**< the images are still being looked for */
} PcPackmanInfo;

/** 1 when the menu manages packs: the converter is there and SSX3_MOUNTS is unset. */
int PcPackmanAvailable(void);
/** Starts the background work once (the converter's version, the image search); the menu calls it as it opens. */
void PcPackmanStart(void);
/** The menu's update, each frame: the converter's progress, its end (mount, registry), the file dialog's answer. */
void PcPackmanPoll(void);
/** Changes whenever anything PcPackmanGet reports or the registry's tracks change. */
unsigned int PcPackmanGeneration(void);
/** Pack @p pack's state (PcPack: kPcPackSsx or kPcPackTricky) into @p out. */
void PcPackmanGet(int pack, PcPackmanInfo* out);
/** Converts pack @p pack from its known image (an update or the missing courses too). @return 1 when started */
int PcPackmanAdd(int pack);
/** Opens the file dialog for pack @p pack's image; a right one is remembered and converted. @return 1 when asked */
int PcPackmanPick(int pack);
/** Cancels pack @p pack's conversion: the courses already done stay. */
void PcPackmanCancel(int pack);
/** Deletes pack @p pack's converted folder (not the disc image). @return 1 when it was removed */
int PcPackmanRemove(int pack);
/** The converter's version (convert_pack.py --version: a hash of its sources), or "" until known. */
const char* PcPackmanConverterVersion(void);
/** The converter log's path as the menu shows it ("%LOCALAPPDATA%\SSX3\TrackPacks\tricky.log"). */
const char* PcPackmanLogShown(int pack);

/**
 * Round TH (thumbs.h): the menus that show the courses' thumbnails (Track Packs, the online track browser), each
 * frame: once after the packs change, when a mounted course's thumbnail is missing or stale, starts the thumbnails'
 * run in the background (this game again, hidden: it renders them from the player's disc and exits); the pictures
 * are read again as they come. SSX3_THUMBS_RUN=0: never. Round TL: none starts while a conversion runs, and a
 * conversion or a removal ends a run first (its process has the packs' files open: Windows cannot replace them); the
 * next run makes the rest. @return 1 while the run is going
 */
int PcPackmanThumbs(void);
/** The file overlay at boot (host/plat/overlay.c, no SSX3_MOUNTS): calls @p mount for each installed pack's folder. */
void PcPackmanBootMounts(void (*mount)(const char* dir));
/**
 * The file overlay at boot (no SSX3_MOUNTS): calls @p reserve for each game path a pack can hold
 * ("/DATA/WORLDS/TRK_GARI_R.BIG" ...), when the converter is there, so a pack converted later fills those entries.
 */
void PcPackmanReservations(void (*reserve)(const char* path));

#ifdef __cplusplus
}
#endif
#endif /* PC_TRACKS_PACKMAN_H */
