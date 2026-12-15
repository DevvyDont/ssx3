// pc/tracks/packlock.h: round L1B (fork issue #89; notes/launcher/DESIGN.md 1.2, 1.3): the game's side of the SSX3+
// launcher's Track Packs work. Host build only.
//
// - The readers' locks (DESIGN.md 1.3): a process that mounts a pack is a reader, the launcher converting it the
//   writer, and each side takes TrackPacks/<pack>.lock (an empty file beside <pack>.log, never deleted) before it
//   touches the folder. The game takes the readers at its boot mounts (PcPackmanBootMounts) and keeps them for its
//   life: Windows, the file opened for reading and sharing only reading (the launcher's writer opens it for writing,
//   sharing nothing: each refuses the other); Linux, flock(LOCK_SH) (the writer's LOCK_EX). A refused reader is tried
//   again for 2 s (a scanner may hold the file); then the game starts without that pack and logs it. The handles are
//   never inherited by the game's children (the converter, the thumbnails' run).
// - The thumbnails' run's switch (docs/tracks/THUMBNAILS.md 4): `ssx3.exe --thumbs-run` sets, before anything reads
//   them, the variables the run needs (kThumbsRunEnv: its own save folder beside the packs, hidden, no sound or
//   movies, the developer's test variables off). The game's menus and the launcher start the run the same way, so the
//   list is only here.
#ifndef PC_TRACKS_PACKLOCK_H
#define PC_TRACKS_PACKLOCK_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * The Track Packs folder as the environment names it now: SSX3_PACKS_DIR, else SSX3_SAVE_DIR's TrackPacks, else
 * %LOCALAPPDATA%\SSX3\TrackPacks (Windows) or the save folder's TrackPacks (Linux). Reads no cache (the thumbnails'
 * run computes it before it sets its own save folder). @return 1 with it in @p out, or 0
 */
int PcPackRoot(char* out, int cap);

/**
 * Takes pack folder @p dir's reader lock (@p dir ".lock"), tried for 2 s while the writer holds it, and keeps it for
 * the process's life. @p pack: PcPack. @return 1 (held, or no lock could be made: the pack is mounted as before), or
 * 0 when the writer (the launcher converting it) holds it: the pack is not mounted (PcPackHeld then says 1)
 */
int PcPackReadLock(int pack, const char* dir);

/** 1 when pack @p pack was left unmounted at boot because the launcher was converting it ("Being updated"). */
int PcPackHeld(int pack);

/** 1 in the thumbnails' run (`--thumbs-run`, or SSX3_THUMBS set by an older game). */
int PcThumbsRun(void);

#ifdef __cplusplus
}
#endif
#endif /* PC_TRACKS_PACKLOCK_H */
