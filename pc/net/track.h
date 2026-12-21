// pc/net/track.h: an online race on an imported track (round TN; docs/online/SESSION.md section 38). Host build only.
//
// A descriptor's "track" line names the race's imported track (location 22): its pack, its engine name, the world it
// rides and its content hash. Every machine checks it has that track with that hash before it loads the race (the
// race server at its start, a client at the server's accept) and loads it as the Track Packs menu does.
#ifndef PC_NET_TRACK_H
#define PC_NET_TRACK_H

#include "race.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcTrackHashBytes = 32,     ///< the content hash: BLAKE2b-256
    kPcTrackFilesMax = 5        ///< a track's files: its JSON, its picture (.SSH), its worlds (_F, _R, _S)
};

/**
 * The text of a "track" line after its key, "<pack> <engine> <mode> <hash>" (pack: tricky, ssx or custom; mode: race,
 * freestyle or freeride; hash: 64 hex digits), into @p t. @return 1 when well-formed
 */
int PcNetTrackParse(const char* a, PcRaceTrack* t);

/** Appends @p t's "track" line (nothing when it is off) to @p buf at @p n. @return the new length (as snprintf) */
int PcNetTrackFormat(const PcRaceTrack* t, char* buf, int size, int n);

/**
 * The descriptor's rules for its track: location 22 has a track and a track has location 22; the track's world fits
 * the event (race: Race; freestyle: Slopestyle; freeride: a Free Ride); bam 1. @return 1, or 0 with @p err
 */
int PcNetTrackCheck(const PcRaceDesc* d, char* err, int errSize);

/**
 * Whether this machine has track @p t: the mounts serve it (pc/tracks/packs.h), its world for the mode, and its
 * content hash is @p t's (hashed at each call: about 50 MB). @return 1 (or @p t off), or 0 with the reason in @p why
 * (a sentence the hub can show)
 */
int PcNetTrackReady(const PcRaceTrack* t, char* why, int whySize);

/**
 * Round RH1 (a replay of an earlier conversion; docs/online/REPLAYS.md 18): when this machine's conversion of @p t's
 * course is another than @p t's hash but re-runs that conversion's races identically (its pack manifest's "replays"
 * lists @p t's hash: tools/tracks/convert_pack.py REPLAYS_KEPT, each line proven by compare_runs) and its files are
 * the manifest's (their content hash its "hash"), @p t's hash becomes this conversion's, so the race loads it. A kept
 * board ("board") proves nothing of the kind (the user may keep a board though the ride changed): it opens no replay.
 * For a replay only: the game's viewer and the race server's re-run of a kept log. @return 1 with a log line in
 * @p note, else 0 (@p t unchanged)
 */
int PcNetTrackReplayKept(PcRaceTrack* t, char* note, int noteSize);

/**
 * Round RH1: whether the pack manifest beside track @p engine's files lists the content hash @p hex (64 lowercase hex
 * digits) in the track's "replays" (manifest.json read at each call). @p own (65 bytes, may be null) receives the
 * track's "hash" there ("" without one). @return 1 listed, 0 not listed, -1 no manifest or no such track in it
 */
int PcNetTrackReplaysListed(const char* engine, const char* hex, char* own);

/**
 * Before a descriptor race is written into the back end (pc/net/race.cpp's Submit): a Track Packs pick left over is
 * dropped and location 22 left (a descriptor race is never a pick: the standalone rules of Track Packs' single-player
 * events must not run in it).
 */
void PcNetTrackLeave(void);

/**
 * The descriptor's track into location 22 (pc/net/race.cpp's Submit, the race just written at the host location 0):
 * its world's behaviours and sky loaded and location 22 entered, as the Track Packs menu's pick does. @return 1 (or no
 * track), 0 when it could not be entered (logged)
 */
int PcNetTrackEnter(const PcRaceDesc* d);

/**
 * Round RW: the name the menus give @p t's course (its pack's title: "Garibaldi"), for a replay's or a race's screens
 * that know only the descriptor. @return the title, or 0 when the course is not installed here
 */
const char* PcNetTrackTitle(const PcRaceTrack* t);

/**
 * The content hash of the track whose engine name is @p engine (round TP's manifest.json writes the same): BLAKE2b-256
 * over its files in /DATA/WORLDS/ the mounts serve: <engine>.JSON, <engine>.SSH (its picture), <engine>_F.BIG,
 * <engine>_R.BIG and <engine>_S.BIG, those there, in the byte order of their names (those file names), each as its
 * name in UTF-8 and a 0 byte, its size as 8 bytes little-endian, then its bytes.
 * @param out    receives the hash
 * @param bytes  receives the bytes hashed (may be null)
 * @param files  receives the files hashed (may be null)
 * @return 1, or 0 when a file cannot be read, none is there, or the build has no BLAKE2b (no Monocypher)
 */
int PcNetTrackHash(const char* engine, unsigned char out[kPcTrackHashBytes], unsigned long long* bytes, int* files);

#ifdef __cplusplus
}
#endif
#endif /* PC_NET_TRACK_H */
