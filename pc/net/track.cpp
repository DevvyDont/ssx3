// pc/net/track.cpp: an online race on an imported track (round TN; pc/net/track.h, docs/online/SESSION.md section
// 38). Host build only.
//
// The descriptor's "track" line (PcRaceTrack) names the track by its pack and engine name (the track's JSON), the world
// the event rides and the track's content hash. The connect's data hash (pc/net/datahash.cpp) stays the retail files'
// alone, so the packs a machine has installed never matter to another race; the race's own track is checked by its
// content hash before anything loads:
//  - the race server at its start (pc/net/netgame.cpp Open, and PcRaceLoad): a server without the track, or with
//    another hash, stops with the reason (it would race another course than the one the hub offered);
//  - a client at the server's accept (netgame.cpp ClientFrame), before its load: the session fails with the reason,
//    which the hub shows (PcNetHubFailText).
// The load is the Track Packs menu's (pc/tracks/packs.cpp PcPacksStart) without its pick: the race is written at the
// host location (0, Snow Jam), the world's behaviours and sky are loaded and location 22 entered (PcTracksEnter
// points the race at 22). There is no pick, so the standalone rules of Track Packs' single-player events
// (PcFreestyleStandalone, PcFreeRideStandalone: solo, no AI) stay off: the online formats' own rules run.
#define _FILE_OFFSET_BITS 64

#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "be/beintnewrace.h"

#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../../host/plat/savefs.h"
#include "../tracks/packs.h"
#include "../tracks/tracks.h"
#include "freeride.h"
#include "track.h"

#ifndef HOST_MONOCYPHER
#define HOST_MONOCYPHER 0
#endif
#if HOST_MONOCYPHER
#include <monocypher.h>
#endif

// (no <stdlib.h>: its ulong clashes with the game headers' common.h, as in pc/tracks)
extern "C" void* malloc(size_t n);
extern "C" void free(void* p);
extern "C" void qsort(void* base, size_t n, size_t size, int (*cmp)(const void*, const void*));

namespace {

enum {
    kHost = 0,                  ///< the host location the race is written at (PcPacksStart's kHost: Snow Jam)
    kChunk = 1 << 20
};

/** The pack ids of the descriptor, in PcPack's order (the JSON's "pack"). */
const char* const kPackKey[kPcPackCount] = {"ssx", "tricky", "custom"};

/** The modes a descriptor's track may ride (PcPackMode), their keys and their worlds' suffixes. */
struct Mode {
    int mode;
    const char* key;
    char suffix;
};
const Mode kModes[] = {{kPcModeRace, "race", 'R'}, {kPcModeFreestyle, "freestyle", 'S'},
                       {kPcModeFreeRide, "freeride", 'F'}};

const Mode* ModeOf(int mode)
{
    for (size_t i = 0; i < sizeof kModes / sizeof kModes[0]; i++)
        if (kModes[i].mode == mode)
            return &kModes[i];
    return 0;
}

/** Whether @p name is an engine name a pack track may have: 1-11 of A-Z 0-9 _ (room for its "_R"). */
int EngineName(const char* name)
{
    int n = 0;
    for (; name[n]; n++)
        if (!((name[n] >= 'A' && name[n] <= 'Z') || (name[n] >= '0' && name[n] <= '9') || name[n] == '_'))
            return 0;
    return n >= 1 && n <= 11;
}

/** The first 4 bytes of @p h as 8 hex digits (the reasons' short form). */
const char* Short(const unsigned char* h, char out[9])
{
    snprintf(out, 9, "%02x%02x%02x%02x", h[0], h[1], h[2], h[3]);
    return out;
}

/** The pack's track @p t names, or 0. */
const PcPackTrack* Find(const PcRaceTrack* t)
{
    int pack = 0;
    while (pack < kPcPackCount && strcmp(kPackKey[pack], t->pack))
        pack++;
    for (int i = 0; pack < kPcPackCount && i < PcPacksCount(pack); i++) {
        const PcPackTrack* k = PcPacksTrack(pack, i);
        if (k && !strcmp(k->engine, t->engine))
            return k;
    }
    return 0;
}

/** One file of a track: its game path and its name in the hash (its file name). */
struct File {
    char path[64];
    char name[32];
};

int CompareFiles(const void* a, const void* b)
{
    return strcmp(((const File*)a)->name, ((const File*)b)->name);
}

} // namespace

extern "C" int PcNetTrackHash(const char* engine, unsigned char out[kPcTrackHashBytes], unsigned long long* bytes,
                              int* files)
{
    File f[kPcTrackFilesMax];
    int n = 0;
    static const char* const kSuffix[kPcTrackFilesMax] = {".JSON", ".SSH", "_F.BIG", "_R.BIG", "_S.BIG"};
    memset(out, 0, kPcTrackHashBytes);
    if (bytes)
        *bytes = 0;
    if (files)
        *files = 0;
    for (int k = 0; k < kPcTrackFilesMax; k++) {
        snprintf(f[n].name, sizeof f[n].name, "%s%s", engine, kSuffix[k]);
        snprintf(f[n].path, sizeof f[n].path, "/DATA/WORLDS/%s", f[n].name);
        if (PlatOverlayMountOf(f[n].path) > 0)
            n++;
    }
    qsort(f, (size_t)n, sizeof f[0], CompareFiles);
#if HOST_MONOCYPHER
    unsigned char* buf = (unsigned char*)malloc(kChunk);
    if (!buf || !n) {
        free(buf);
        return 0;
    }
    crypto_blake2b_ctx ctx;
    crypto_blake2b_init(&ctx, kPcTrackHashBytes);
    int ok = 1;
    for (int i = 0; i < n && ok; i++) {
        unsigned int size = 0, at = 0;
        ok = PlatOverlayReadPath(f[i].path, 0, buf, 0, &size) >= 0;
        unsigned char len[8];
        for (int k = 0; k < 8; k++)
            len[k] = (unsigned char)(k < 4 ? size >> (8 * k) : 0);
        crypto_blake2b_update(&ctx, (const unsigned char*)f[i].name, strlen(f[i].name) + 1);
        crypto_blake2b_update(&ctx, len, sizeof len);
        while (ok && at < size) {
            unsigned int c = size - at < (unsigned int)kChunk ? size - at : (unsigned int)kChunk;
            ok = PlatOverlayReadPath(f[i].path, at, buf, c, NULL) == (long)c;
            crypto_blake2b_update(&ctx, buf, c);
            at += c;
        }
        if (bytes)
            *bytes += at;
    }
    crypto_blake2b_final(&ctx, out);
    free(buf);
    if (files)
        *files = n;
    if (!ok)
        memset(out, 0, kPcTrackHashBytes);
    return ok;
#else
    (void)kChunk;
    return 0;
#endif
}

extern "C" int PcNetTrackParse(const char* a, PcRaceTrack* t)
{
    char pack[16], engine[24], mode[16], hex[80];
    memset(t, 0, sizeof *t);
    if (sscanf(a, "%15s %23s %15s %79s", pack, engine, mode, hex) != 4 || strlen(hex) != 2 * kPcTrackHashBytes)
        return 0;
    int p = 0;
    while (p < kPcPackCount && strcmp(kPackKey[p], pack))
        p++;
    const Mode* m = 0;
    for (size_t k = 0; k < sizeof kModes / sizeof kModes[0]; k++)
        if (!strcmp(kModes[k].key, mode))
            m = &kModes[k];
    if (p == kPcPackCount || !m || !EngineName(engine))
        return 0;
    for (int i = 0; i < kPcTrackHashBytes; i++) {
        unsigned int byte;
        if (sscanf(hex + 2 * i, "%2x", &byte) != 1)
            return 0;
        t->hash[i] = (unsigned char)byte;
    }
    snprintf(t->pack, sizeof t->pack, "%s", pack);
    snprintf(t->engine, sizeof t->engine, "%s", engine);
    t->mode = m->mode;
    t->on = 1;
    return 1;
}

extern "C" int PcNetTrackFormat(const PcRaceTrack* t, char* buf, int size, int n)
{
    const Mode* m = t->on ? ModeOf(t->mode) : 0;
    if (!m)
        return n;
    char hex[2 * kPcTrackHashBytes + 1];
    for (int i = 0; i < kPcTrackHashBytes; i++)
        snprintf(hex + 2 * i, 3, "%02x", t->hash[i]);
    int k = snprintf(buf && n < size ? buf + n : NULL, buf && n < size ? (size_t)(size - n) : 0,
                     "track %s %s %s %s\n", t->pack, t->engine, m->key, hex);
    return n + (k > 0 ? k : 0);
}

extern "C" int PcNetTrackCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const PcRaceTrack& t = d->track;
    if (!t.on && d->location != kPcTracksLocation)
        return 1;
    if (!t.on) {
        snprintf(err, (size_t)errSize, "location %d needs a \"track\" line: the race's imported track (pack, engine "
                 "name, mode, content hash)", kPcTracksLocation);
        return 0;
    }
    if (d->location != kPcTracksLocation) {
        snprintf(err, (size_t)errSize, "the race's imported track %s needs location %d, not %d", t.engine,
                 kPcTracksLocation, d->location);
        return 0;
    }
    const int race = d->gameMode == kGAMEMODE_RACE && d->gameEvent == kGAMEEVENT_RACE && !d->fr.on;
    const int slope = d->gameMode == kGAMEMODE_SLOPESTYLE && d->gameEvent == kGAMEEVENT_SLOPESTYLE && !d->fr.on;
    const int ride = d->gameMode == kGAMEMODE_FREERIDE && d->gameEvent == kGAMEEVENT_FREERIDE && d->fr.on;
    if (!(t.mode == kPcModeRace ? race : t.mode == kPcModeFreestyle ? slope : ride)) {
        snprintf(err, (size_t)errSize, "the race's imported track %s rides its %s world: a %s, not mode %d, event %d%s",
                 t.engine, ModeOf(t.mode) ? ModeOf(t.mode)->key : "?", t.mode == kPcModeRace ? "Race (mode 0, event "
                 "0)" : t.mode == kPcModeFreestyle ? "Slopestyle (mode 1, event 1)" : "Free Ride (mode 4, event 12, "
                 "freeride 1)", d->gameMode, d->gameEvent, d->fr.on ? " (freeride 1)" : "");
        return 0;
    }
    if (d->bamLocation != 1) {
        snprintf(err, (size_t)errSize, "the race's imported track %s needs bam 1 (bam %d)", t.engine, d->bamLocation);
        return 0;
    }
    return 1;
}

extern "C" int PcNetTrackReady(const PcRaceTrack* t, char* why, int whySize)
{
    char mine[9], theirs[9];
    if (!t->on)
        return 1;
    const PcPackTrack* k = Find(t);
    const Mode* m = ModeOf(t->mode);
    const char* packName = PcPacksName(!strcmp(t->pack, "ssx") ? kPcPackSsx : !strcmp(t->pack, "tricky")
                                       ? kPcPackTricky : kPcPackCustom);
    if (!k) {
        snprintf(why, (size_t)whySize, "the event's imported track (%s, %s) is not installed: add the %s track pack",
                 t->engine, packName, packName);
        return 0;
    }
    if (!m || !(k->worlds >> t->mode & 1)) {
        snprintf(why, (size_t)whySize, "the event's imported track (%s, %s) has no %s world here: convert its pack "
                 "again", k->title, packName, m ? m->key : "such");
        return 0;
    }
    // hashed at each check (a load; about 50 MB, 0.1 s): a pack converted again while the game runs counts at once
    unsigned char hash[kPcTrackHashBytes];
    unsigned long long bytes = 0, t0 = HostMonotonicNs();
    int files = 0;
    const int ok = PcNetTrackHash(k->engine, hash, &bytes, &files);
    HostLog("net", "the race's imported track %s (%s): %d files, %.1f MB hashed in %.0f ms: %s", k->engine, packName,
            files, bytes / 1048576.0, (HostMonotonicNs() - t0) / 1e6, ok ? Short(hash, mine) : "not read");
    if (!ok) {
        snprintf(why, (size_t)whySize, "the event's imported track (%s, %s) cannot be read here%s", k->title, packName,
                 HOST_MONOCYPHER ? "" : " (a build without Monocypher)");
        return 0;
    }
    if (memcmp(hash, t->hash, kPcTrackHashBytes)) {
        snprintf(why, (size_t)whySize, "the event's imported track (%s, %s) is another conversion here (%s, the "
                 "event's %s): convert its pack again", k->title, packName, Short(hash, mine), Short(t->hash, theirs));
        return 0;
    }
    return 1;
}

extern "C" int PcNetTrackBoardKept(PcRaceTrack* t, char* note, int noteSize)
{
    char path[64], hex[2 * kPcTrackHashBytes + 1], key[32];
    if (!t->on || !Find(t))
        return 0;
    for (int k = 0; k < kPcTrackHashBytes; k++)
        snprintf(hex + 2 * k, 3, "%02x", t->hash[k]);
    snprintf(path, sizeof path, "/DATA/WORLDS/%s.JSON", t->engine);
    const char* dir = PlatOverlayMountDir(PlatOverlayMountOf(path));
    char file[1100];
    unsigned char* data = 0;
    unsigned int size = 0;
    if (!dir || snprintf(file, sizeof file, "%s" SAVEFS_SEP "manifest.json", dir) >= (int)sizeof file
        || SaveFsReadAll(file, &data, &size) < 0 || !data)
        return 0;
    // the converter's own layout (json.dumps, sorted keys): "tracks": {"<ENGINE>": {"board": "<64 hex>", "clock": ..,
    // "files": {..}, "hash": "<64 hex>", ...}}: the track's "board", when it has one, comes before its "hash"
    char* text = (char*)malloc(size + 1);
    int kept = 0;
    if (text) {
        memcpy(text, data, size);
        text[size] = 0;
        snprintf(key, sizeof key, "\"%s\": {", t->engine);
        const char* at = strstr(text, key);
        const char* hash = at ? strstr(at, "\"hash\": \"") : 0;
        const char* board = at ? strstr(at, "\"board\": \"") : 0;
        kept = board && hash && board < hash && !strncmp(board + 10, hex, 2 * kPcTrackHashBytes)
               && board[10 + 2 * kPcTrackHashBytes] == '"';
    }
    free(text);
    free(data);
    unsigned char mine[kPcTrackHashBytes];
    if (!kept || !PcNetTrackHash(t->engine, mine, 0, 0))
        return 0;
    char was[9], now[9];
    snprintf(note, (size_t)noteSize, "the race's imported track %s: this conversion (%s) keeps the boards of the "
             "race's (%s): the race loads it (the hash check stops a replay where the ride differs)", t->engine,
             Short(mine, now), Short(t->hash, was));
    memcpy(t->hash, mine, kPcTrackHashBytes);
    return 1;
}

extern "C" void PcNetTrackLeave(void)
{
    if (PcPacksPicked(0)) {
        HostLog("net", "a descriptor race: the Track Packs pick left over is dropped");
        PcPacksCancel();
    }
    PcTracksLeave();
}

extern "C" int PcNetTrackEnter(const PcRaceDesc* d)
{
    if (!d->track.on)
        return 1;
    const PcPackTrack* k = Find(&d->track);
    const Mode* m = ModeOf(d->track.mode);
    if (!k || !m) {
        HostLog("net", "the race's imported track %s: not installed (no location %d)", d->track.engine,
                kPcTracksLocation);
        return 0;
    }
    PcTrackLocation loc = k->loc;
    snprintf(loc.engine, sizeof loc.engine, "%s_%c", k->engine, m->suffix);
    char path[64];
    snprintf(path, sizeof path, "/DATA/WORLDS/%s.BIG", loc.engine);
    PcTracksRaceLoad(loc.engine, path);
    PcTracksSkyLoad(loc.engine, path);
    if (!PcTracksEnter(&loc, kHost)) {
        HostLog("net", "the race's imported track %s: location %d not entered", loc.engine, kPcTracksLocation);
        return 0;
    }
    HostLog("net", "the race's imported track: %s \"%s\" (%s) loads %s at location %d", PcPacksName(k->pack), k->title,
            m->key, loc.engine, kPcTracksLocation);
    return 1;
}

extern "C" const char* PcNetTrackTitle(const PcRaceTrack* t)
{
    const PcPackTrack* k = t && t->on ? Find(t) : 0;
    return k && k->title[0] ? k->title : 0;
}
