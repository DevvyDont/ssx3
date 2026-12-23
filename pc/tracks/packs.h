// pc/tracks/packs.h: the Track Packs registry (round FE2; docs/tracks/FE.md). Host build only.
//
// The front end's Track Packs browser (pc/fe/trackpacks.cpp) lists the imported tracks the mounts serve, by pack (SSX
// (2000), SSX Tricky, Custom). Each track is described by a small JSON file next to its worlds in its mount,
// "/DATA/WORLDS/<engine>.JSON" (tools/pc/play.sh writes it with the worlds; FE.md "The files of a track"): its pack,
// title, description, modes, picture and map row. A mode is offered when the track's source game has it; the browser
// can start it when its world (<engine>_F, _R or _S) is mounted and the port runs that kind of event.
#ifndef PC_TRACKS_PACKS_H
#define PC_TRACKS_PACKS_H

#include "tracks.h"

#ifdef __cplusplus
extern "C" {
#endif

/** The packs: the browser's tabs, in order. */
enum PcPack {
    kPcPackSsx = 0,             /**< SSX (2000): "ssx" in a track's JSON */
    kPcPackTricky = 1,          /**< SSX Tricky: "tricky" */
    kPcPackCustom = 2,          /**< anything else: "custom" */
    kPcPackCount = 3
};

/** The modes a track can offer, in the browser's order. */
enum PcPackMode {
    kPcModeRace = 0,            /**< "race": a race (kGAMEMODE_RACE / kGAMEEVENT_RACE), world _R */
    kPcModeFreestyle = 1,       /**< "freestyle": slopestyle, solo (Tricky's Showoff), world _S */
    kPcModeBigAir = 2,          /**< "bigair": big air, world _S */
    kPcModeRival = 3,           /**< "rival": the 1v1 race of SSX 3's backcountry events (Rival Challenge), world _R */
    kPcModeFreeRide = 4,        /**< "freeride": free ride, world _F */
    kPcModeCount = 5
};

/**
 * Round BC1 (the user, 2026-12-22): what kind of SSX 3 course an imported course is: the events its trick mode and its
 * race run (docs/online/MODES_ONLINE.md section 29). One answer for the menus, the race and the hub's screens
 * (PcPacksCourseKind; the hub's twin: tools/online/ssx3hub/courses.py PACK_KINDS).
 */
enum PcCourseKind {
    kPcCourseStandard = 0,      /**< a race course: a Race, Slopestyle on its Showoff clock */
    kPcCourseBackcountry = 1,   /**< as Happiness, Ruthless and The Throne: the backcountry's race and trick event */
    kPcCourseBigAir = 2         /**< as Crow's Nest, Launch Time and Much-2-Much: Big Air, no race */
};

/** The longest description a track's JSON may give (bytes, with the end). */
enum { kPcPackDescMax = 200, kPcPackMaxTracks = 64 };

/** One track of a pack. */
typedef struct PcPackTrack {
    int pack;                       /**< PcPack */
    int order;                      /**< its place in the pack's list (the JSON's "order", then the title) */
    char engine[12];                /**< the engine name its worlds extend: <engine>_F / _R / _S (at most 13 chars) */
    char title[32];                 /**< the name the menus show (location 22's locationName) */
    char description[kPcPackDescMax];   /**< a line or two for the info panel */
    char picture[64];               /**< the picture's game path ("/DATA/WORLDS/X.SSH"), or "" */
    unsigned int modes;             /**< bit per PcPackMode: the modes its source game has on this track */
    unsigned int worlds;            /**< bit per PcPackMode: the mode's world is mounted */
    char unbuilt[72];               /**< why a listed mode's world is missing (JSON "unbuilt", round T7G), or "" */
    PcTrackLocation loc;            /**< location 22's record for it (the engine name is the world's at the pick) */
} PcPackTrack;

/** Lists the tracks the mounts serve (once; the file overlay's listing must be done). @return the count */
int PcPacksScan(void);

/** The number of tracks in pack @p pack. */
int PcPacksCount(int pack);

/** Track @p index of pack @p pack (in the pack's order), or 0. */
const PcPackTrack* PcPacksTrack(int pack, int index);

/**
 * Round BC1: the kind (PcCourseKind) of the imported course @p engine: an engine name, with its world's suffix or not
 * ("TRK_UNTRACK", "TRK_UNTRACK_R"). The one table (packs.cpp kCourseKinds).
 */
int PcPacksCourseKind(const char* engine);

/** Round BC1: PcPacksCourseKind of the imported course the race is on (location 22's world); standard for any other. */
int PcPacksRaceKind(void);

/** The pack's name as the tabs show it. */
const char* PcPacksName(int pack);

/** The mode's name: ASCII, or "@xxxxxxxx" for the game's own text with that string id. */
const char* PcPacksModeName(int mode);
/** Round FE3: the mode's name in ASCII for pc/ui ("Rival Challenge" for the game's kT_TITLERivalChallenge). */
const char* PcPacksModeLabel(int mode);
/** Round BC1: PcPacksModeLabel of mode @p mode on course @p t: a backcountry course's are "Backcountry Jam" and
 *  "Backcountry Race" (its Slopestyle and Rival Challenge). */
const char* PcPacksTrackModeLabel(const PcPackTrack* t, int mode);

/**
 * 1 when the browser can start mode @p mode on @p t: its world is mounted and the port runs that kind of event. Else
 * 0, and @p why (when not null) says why in a short line for the help text.
 */
int PcPacksModeReady(const PcPackTrack* t, int mode, const char** why);

/**
 * Starts mode @p mode on @p t, as the map's event accept does (round FE2): the race at Snow Jam (location 0, the host
 * event) with the mode's game mode and event, submitted, then location 22 entered with the mode's world. The caller
 * continues the front end's flow (My Rules, or Bragging Rights in Multi Play). @return 1, or 0 (nothing changed)
 */
int PcPacksStart(const PcPackTrack* t, int mode);

/** The pick in play (after PcPacksStart, until PcPacksCancel or the next front end): its track, or 0. */
const PcPackTrack* PcPacksPicked(int* mode);

/**
 * The pick whose game module has ended (a Quit from its event; not a pick dropped by PcPacksCancel), once: its track
 * and @p mode, then forgotten. 0 when there is none (round FR1: the front end opens Track Packs again after it).
 */
const PcPackTrack* PcPacksEnded(int* mode);
/** Drops the pick: leaves location 22 (the race back at the host event). */
void PcPacksCancel(void);

#ifdef __cplusplus
}
#endif
#endif /* PC_TRACKS_PACKS_H */
