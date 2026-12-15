// pc/tracks/packman.h: the Track Packs on the player's PC, the game's side: SSX (2000) and SSX Tricky courses the
// player converted from their own discs (round TP; round TPC, fork issue #87: the game only reads them;
// docs/tracks/PACKAGING.md). Host build only.
//
// The SSX3+ launcher converts, updates and removes the packs (round L1b): it runs the converter shipped beside the game
// (converter/python/python.exe -I converter/tools/tracks/convert_pack.py) into the pack's folder, never while a game of
// its install runs. The game never writes a pack folder; it:
//   - mounts each installed pack at boot (PcPackmanBootMounts): TrackPacks/<pack> (%LOCALAPPDATA%\SSX3\TrackPacks;
//     SSX3_PACKS_DIR, else SSX3_SAVE_DIR/TrackPacks when that is set), a folder holding manifest.json, as a mount of
//     the file overlay (host/plat/overlay.c); the Track Packs menu lists its courses (pc/fe/trackpacks.cpp);
//   - reads each pack's manifest.json (convert_pack.py writes it) for its state (PcPackmanGet): whole, some courses
//     missing, or made by another converter than this version's (release.txt's "converter", beside the exe): the menu
//     then says to open the launcher;
//   - makes the courses' missing or stale thumbnails in the background (PcPackmanThumbs: this game again, hidden).
// With SSX3_MOUNTS set (the dev flow, tests) no pack is mounted and no state is known: the mounts are the developer's.
#ifndef PC_TRACKS_PACKMAN_H
#define PC_TRACKS_PACKMAN_H
#ifdef __cplusplus
extern "C" {
#endif

/** A pack's state (PcPackmanGet). */
enum PcPackmanState {
    kPcPackmanNone = 0,         /**< not converted */
    kPcPackmanReady = 1,        /**< every course in place (by this version's converter, when that is known) */
    kPcPackmanPartial = 2,      /**< some courses in place (a failed or cancelled conversion) */
    kPcPackmanOutdated = 3      /**< converted by another converter version: the launcher converts it again */
};

/** What the menu shows of a pack (PcPackmanGet). */
typedef struct PcPackmanInfo {
    int state;                  /**< PcPackmanState */
    int courses;                /**< the pack's courses (SSX Tricky 11, SSX (2000) 9) */
    int have;                   /**< the courses in place */
} PcPackmanInfo;

/**
 * Pack @p pack's state (PcPack: kPcPackSsx or kPcPackTricky) into @p out, from its manifest.json (read once: the
 * packs change only between runs). @return 1, or 0 when it is not known (SSX3_MOUNTS set, or another pack)
 */
int PcPackmanGet(int pack, PcPackmanInfo* out);
/**
 * Changes whenever the packs' tracks change. Since round TPC the game never converts or removes a pack while it runs,
 * so it stays the same for the run (pc/hub's installed tracks read it).
 */
unsigned int PcPackmanGeneration(void);

/**
 * Round TH (thumbs.h): the menus that show the courses' thumbnails (Track Packs, the online track browser), each
 * frame: once, when a mounted course's thumbnail is missing or stale, starts the thumbnails' run in the background
 * (this game again, hidden: it renders them from the player's disc and exits); the pictures are read again as they
 * come. SSX3_THUMBS_RUN=0: never. @return 1 while the run is going
 */
int PcPackmanThumbs(void);
/** The file overlay at boot (host/plat/overlay.c, no SSX3_MOUNTS): calls @p mount for each installed pack's folder. */
void PcPackmanBootMounts(void (*mount)(const char* dir));

#ifdef __cplusplus
}
#endif
#endif /* PC_TRACKS_PACKMAN_H */
