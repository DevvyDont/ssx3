// pc/net/intro.cpp: the online events' in-engine openings (round IS, 2026-12-10; fork issue #48;
// docs/online/MODES_ONLINE.md section 20). Host build only; nothing changes outside a descriptor race (PcRaceActive).
//
// What the game has (the disc's script filter tables, data/scripts/scdat.big|scfilter<location>.dat: each location's
// NIS scripts by category, include/scripter/nislist.h eSSXScriptCategory):
//  - the race courses (0-4): establish (2), entrance (3, eight approaches), gate (4: ra_sgb_var1 / var2, the quick
//    event's fly-by past the riders at the gate) and frame (5: the start's held shot);
//  - the trick courses (5-13): establish (the course's own shot: ss_sga_ass1, ba_sga_cba2, hp_sga_ehp3 ...), entrance
//    (sga_approach1-4 and their fast variants) and frame (sgb_static); no gate script;
//  - the backcountry (14-16): no event start scripts; the helicopter's arrival (16 helibcarrive: <loc>_heli_arr) and
//    the drop of Player0's character from it (17 helibcunload: heli_arrb_<character>), and at Peak 1 the first visit's
//    pair (0 / 1: abc1_heli_arr_midway, heli_arrb_<character>_midwayabc1).
// The game queues an event's opening from kpFlyInScriptSequenceTable[game path] (cSSXScriptEngine::
// AppendStartSequence): the career's establish, entrance, frame; Single Event's and Multi Play's gate, frame; the 2003
// network game's gate. So online (path 2) a race shows its fly-by, a trick course only its start frame (no gate
// script), the backcountry nothing; the career's first visit to a peak (and so every Marathon run and Free Ride on
// 14-16, path 0) plays the helicopter's arrival in the track start (cGFTrackStartState::preloadInit / preloadUpdate:
// mPlayFirstTimeBCVideo, NIS list 1).
//
// Here (hooks start_sequence and track_intro):
//  - a trick course's first start (Slopestyle, Big Air, Super Pipe: Jam, Showoff, any number of riders) queues the
//    career's opening: the course's establishing shot, the approach, the start frame (the career's list with the
//    establishing shot skippable too, so the game's "Press X to skip" shows from the first shot);
//  - an event on the backcountry (14-16: Race, Backcountry Jam / Showoff on path 2; the Marathon on path 0) opens
//    with the helicopter's arrival, whatever the machine's profile says of the peak (the boot profile has never been
//    there, so path 0 already did: now every machine plays it, by the descriptor alone). A free ride keeps round FR's
//    start (round FR's fix of fork issue #12: the helicopter runs unseen; MODES_ONLINE.md 20.4). The events above
//    restart at their gate after the drop.
// Races keep the quick event's fly-by (the user's rule: the career's race intros are not wanted); heats after the
// first keep the game's own restart (the start frame), and an imported track (22) keeps its own.
//
// Determinism: an opening is part of the pre-race, which runs on every machine before the load barrier with the pads
// held neutral (pc/net/race.cpp): the same scripts (the cast from the race's own stream, the play counts reset at each
// load), the same ticks. The skip (pc/net/prerace.cpp: Cross, then the rest unseen at up to 32 times real time) is
// presentation only. SSX3_NET_INTRO=0 (tests): the game's own openings, as before this round.
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include "../../host/plat/hostlog.h"
#include "race.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's

namespace {

/**
 * A trick course's opening: the career's fly-in list (kpFlyInScriptSequenceTable[0], D_00481E48: {category, control
 * bits} pairs, -1 ends) with the establishing shot's control bits those of the approach (bit 0: skippable, the game's
 * prompt shows; bit 1: a skip passes it). Online the game never sees the skip's press (the pads are neutral in the
 * pre-race): the race layer's skip runs the rest unseen.
 */
int sTrickOpening[] = {2, 3, 3, 3, 5, 0, -1, 0};

enum {
    kFirstTrick = 5,                ///< ASS1: the trick courses are 5-13 (Slopestyle 5-7, Big Air 8-10, pipes 11-13)
    kLastTrick = 13,
    kFirstBackcountry = 14,         ///< ABC1, DBC2, EBC3
    kLastBackcountry = 16,
    kPathMulti = 2                  ///< cGamePath: Multi Play (every online event but Free Ride and the Marathon)
};

/** SSX3_NET_INTRO (default 1): 0 leaves the game's own openings (tests). */
bool On()
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_NET_INTRO");
        on = !(e && *e == '0');
    }
    return on != 0;
}

/** The running descriptor race's, while it loads (before its first tick) and the openings are on. */
bool Desc(PcRaceDesc* d)
{
    return PcRaceActive() && PcRaceTick() < 0 && On() && PcRaceGetDesc(d);
}

} // namespace

/**
 * Hook start_sequence (cSSXScriptEngine::AppendStartSequence, keNISStartSituation_InitEvent: an event's first start;
 * the game path's list chosen): online, a trick course's opening is the career's.
 * @param table the fly-in list the game is about to queue, in and out
 */
extern "C" void PcHook_start_sequence(int** table)
{
    PcRaceDesc d;
    if (!table || !Desc(&d) || d.gamePath != kPathMulti || d.location < kFirstTrick || d.location > kLastTrick)
        return;
    *table = sTrickOpening;
    HostLog("race", "opening: location %d's trick course opens as the career's (establishing shot, approach, start)",
            d.location);
}

/**
 * Hook track_intro (cGFTrackStartState::preloadInit, at its end): online, an event on the backcountry opens with the
 * helicopter's arrival (preloadUpdate queues NIS list 1 when mPlayFirstTimeBCVideo is set: script categories 0 and 1 at
 * Peak 1, 16 and 17 at Peaks 2 and 3; hook story_movie keeps the career's video out). Every machine the same.
 * @param first cGFTrackStartState::mPlayFirstTimeBCVideo, in and out
 */
extern "C" void PcHook_track_intro(int* first)
{
    PcRaceDesc d;
    if (!first || !Desc(&d) || d.location < kFirstBackcountry || d.location > kLastBackcountry)
        return;
    if (d.fr.on)
        return;     // a free ride keeps round FR's start: its opening runs unseen (MODES_ONLINE.md 20.4)
    HostLog("race", "opening: location %d (path %d) opens with the helicopter's arrival (%s)", d.location, d.gamePath,
            *first ? "the career's first visit" : "the online event's");
    *first = 1;
}

