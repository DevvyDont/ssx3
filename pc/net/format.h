/**
 * @file format.h
 * @brief The online trick events' formats (round OM1a; docs/online/MODES_ONLINE.md sections 6.1 and 9): a descriptor
 *        race's "format" line beside its event. **Showoff** is the 1v1: exactly two humans and no AI on Slopestyle,
 *        Big Air or Super Pipe, contact on, run by SSX 3's own two-player rules (cGMMPSlopeHandler: one shared clock,
 *        the leader extends it at a checkpoint, the pickups and the world shared); a dropped rider's score frozen at
 *        the drop (AUTO) while the server's bot rides it ghosted, unfrozen on a rejoin; the result a win or a draw.
 *        **Jam** (round OM1b, section 11): 2-6 humans on the same handler, ghosts of each other (no contact, drawn
 *        transparent), each with its own clock, checkpoints, score and pickups; every rider ranked by score, the top
 *        three medalled. No format: nothing changes (a trick event with 3-6 riders gets the game's own rules over
 *        the whole field: O1's L1 and L2).
 */
#ifndef PC_NET_FORMAT_H
#define PC_NET_FORMAT_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct cUIState;
struct PcRaceDesc;

/** A descriptor's format (its "format" line; PcRaceDesc::format). */
enum PcRaceFormat {
    kPcRaceFormatNone = 0,      ///< no line: the event's own rules (races, offline-style trick events)
    kPcRaceFormatShowoff = 1,   ///< "format showoff": the 1v1 trick format
    kPcRaceFormatJam = 2        ///< "format jam": the 1-6 human ghosted trick format (round OM1b; SJ: 1-6)
};

/**
 * The descriptor parser's "format" key (pc/net/race.cpp).
 * @param value  the line's value ("showoff", "jam" or "none")
 * @param format receives a PcRaceFormat
 * @return 1 when the value names a format, 0 otherwise
 */
int PcNetFormatParse(const char* value, int* format);

/** The format's name as the descriptor writes it ("showoff", "jam"; "none" for none). */
const char* PcNetFormatName(int format);

/**
 * The format's rules on a parsed descriptor: Showoff takes a trick event on path 2 (Slopestyle 2 / 1 / 1, Big Air
 * 2 / 2 / 3, Super Pipe 2 / 3 / 2) at one of that event's locations (or the imported track's location 22), exactly
 * two humans, no AI, no mission riders and no free ride; Jam the same events and locations with 1-6 humans, no AI and
 * contact off (`contact 1` refused). Round SJ: the line-ups are one table, format.cpp's kLineups (the hub's LINEUPS
 * has the same rows).
 * @param err     receives the reason when refused (may be null)
 * @return 1 when the descriptor may run, 0 when refused
 */
int PcNetFormatCheck(const struct PcRaceDesc* d, char* err, int errSize);

/**
 * Round HL2 (docs/online/HUB.md section 31): an online descriptor's event runs only on its own courses. For path 2
 * (Multi Play, every online race) and a free ride (`freeride 1`): `mode` and `event` must be one event's (the game's
 * cBENewRaceInterface::getDefaultGameMode: Race 0 / 0, Slopestyle 1 / 1, Super Pipe 3 / 2, Big Air 2 / 3, Free Ride
 * 4 / 12), and `location` that event's course (getLocationDefaultGameEvent: 0-4 races, 5-7 Slopestyle, 8-10 Big
 * Air, 11-13 Super Pipe, 14-21 Free Ride), or 22 (an imported track), or 0 under SSX3_DEV_TRACK (the dev selector's
 * imported course). Other paths (the career's, Single Event's: the game's own front end sets them) are not checked.
 * Both the race server and every client run it (PcRaceParse): a server refuses such a race, a client never loads one.
 * @param err     receives the reason when refused (may be null)
 * @return 1 when the descriptor may run, 0 when refused
 */
int PcNetCourseCheck(const struct PcRaceDesc* d, char* err, int errSize);

/** A descriptor race is about to load (PcRaceLoad): takes its format and clears the format's state. */
void PcNetFormatLoad(const struct PcRaceDesc* d);

/** True while the loaded descriptor race is a Showoff. */
int PcNetFormatShowoff(void);

/** True while the loaded descriptor race is a Jam (round OM1b). */
int PcNetFormatJam(void);

struct cRider;
struct tPathStartpoint;
/**
 * Round OM1b (freeroam_spawn, pc/net/freeride.cpp): a Jam's riders split evenly across the gate's two spots (riders
 * 0, 2, 4 and 1, 3, 5). @return 1 when *start was replaced
 */
int PcNetFormatJamSpawn(struct cRider* rider, struct tPathStartpoint** start);

/**
 * Round EV (freeroam_spawn, pc/net/freeride.cpp): a backcountry event of 3-6 riders with contact (a Race at
 * Happiness, Ruthless or The Throne; the backcountry Jam with no format): riders 2-5 in a row beside the start's two
 * spots, which the game's 1v1 events use. @return 1 when *start was replaced
 */
int PcNetGateSpawn(struct cRider* rider, struct tPathStartpoint** start);

/**
 * Round BC1: whether the race @p d is on a backcountry course: Happiness, Ruthless or The Throne (locations 14-16), or
 * an imported course of that kind (both games' Untracked: pc/tracks/packs.h PcPacksCourseKind). The one test the
 * backcountry's rules ask that are not its helicopter's (the drop-in and the opening stay 14-16's own).
 */
int PcNetBackcountry(const PcRaceDesc* d);

/**
 * Round BC1: an imported backcountry course's start for 3-6 riders (hook freeroam_spawn, before Tricky's own start
 * lanes): riders 0 and 1 on the course's two 1v1 spots (PcTracksPairLane), riders 2-5 on the gate's row beside them, as
 * PcNetGateSpawn's on 14-16: Untracked's six lanes stand as little as 21 cm apart (its freestyle lanes: three on one
 * point; SSX (2000)'s face each other). A Jam's too (its ghosts sit side by side at the start).
 * @return 1 when *start was replaced
 */
int PcNetPackRowSpawn(struct cRider* rider, struct tPathStartpoint** start);

/**
 * Round FC: rider @p idx's (2-5) place on the gate's line beside the start's two spots (the type-1 points 0 and 1 of
 * the loaded path system), as PcNetGateSpawn places it: beside spot idx & 1, outward, 250 cm x (idx / 2) across its
 * direction. A course's Free Ride uses it where the course has fewer spots than riders (pc/net/freeride.cpp).
 * @param out  the place (the spot's copy, moved), written when it returns 1
 * @return 1 when written; 0 for riders 0 and 1 or when the path system has not two spots
 */
int PcNetGateRow(int idx, struct tPathStartpoint* out);

/**
 * Round EV: nonzero in a descriptor event with no countdown (the backcountry Jam, game mode 6: cGFGateState
 * skips the countdown for modes 4-6, so the AI goes from AIS_PreRace straight to AIS_Race): its pre-race ticks are
 * race frames for the rollback ring (pc/net/rollback.cpp Eligible), so a correction to the race's first ticks (a slot
 * on AUTO from the start) is in the ring.
 */
int PcNetFormatNoCountdown(void);

/**
 * Round OM1b: the opacity of the character part host/gfx's DrawCharModel draws, @p cam the camera's world position:
 * 1 for a solid rider; a Jam's ghost (rider_draw) fades from its opacity far away to a quarter of it near the camera.
 */
float PcNetFormatGhostAlpha(const float cam[3]);

/** Round OM1b: 1 while an imported course's pickups are each rider's own (a Jam; pc/tracks/race.cpp's Pickups). */
int PcNetFormatPickupsPerRider(void);

/** Whether rider index @p rider has taken pickup @p pickup (0-255) in this heat (a Jam; simulation state). */
int PcNetFormatPickupTaken(int rider, int pickup);

/** Rider index @p rider takes pickup @p pickup (a Jam: the others still can). */
void PcNetFormatPickupTake(int rider, int pickup);

/** Word @p word (pickups 32 word .. 32 word + 31) of the shown rider's taken pickups (presentation: not drawn). */
int PcNetFormatPickupViewWord(int word);

/**
 * The net session's input for @p slot at race tick @p tick came from the server's bot (kNetSlotAuto) or not: the
 * server's frame flag, a client's confirmed frame or its prediction (pc/net/netgame.cpp, beside each Feed). Inert
 * outside a Showoff.
 */
void PcNetFormatSetAuto(int slot, int tick, int on);

/**
 * True when the net session must re-simulate a tick whose confirmed frame's AUTO flag differs from the one used (a
 * Showoff: the flag is simulation input). pc/net/session.cpp asks it through PcNetClientAutoMatters.
 */
int PcNetFormatAutoMatters(void);

/**
 * PcRaceTickInput (each simulated tick's start, re-simulated ones too; a Showoff or a Jam): each slot's AUTO state
 * for the tick; a new AUTO spell freezes the rider's score, a handover unfreezes it; a frozen score is held.
 */
void PcNetFormatTickBegin(struct cGame* game);

/** tick_end (pc/hooks.cpp): a frozen score is held through the tick's end; the first simulation logs the events. */
void PcNetFormatTickEnd(struct cGame* game);

/** The simulation state the rollback keeps (pc/net/rollback.cpp's set): one page in a Showoff, none otherwise. */
void PcNetFormatRollRange(unsigned int* lo, unsigned int* hi);

/**
 * Round OL1a (pc/net/match.cpp): heat @p heat of a match restarts at race tick @p base. A slot still on AUTO stays
 * frozen, at the new heat's starting score (0), and ghosted; each slot's finish and the result are the new heat's.
 */
void PcNetFormatHeatRestart(int heat, int base);

/**
 * Round LS (the return screen's cards, pc/hub/hubreturn.cpp): a Showoff's or a Jam's result for human @p slot at the
 * race's end: its score, its place (1-based: a Jam's, a Showoff's winner 1 and the other 2, a draw 1 for both), did
 * not finish, and AUTO (away at the event's end: finished or timed out under the server's bot, or still on it when
 * the event ended unfinished; a rider who came back and finished is not AUTO: round VF, fork issue #8).
 * @return 1 in a Showoff or a Jam, else 0
 */
int PcNetFormatSlotResult(int slot, int* score, int* place, int* dnf, int* autoRode);

/** True while @p slot's rider rides under the server's bot with its score frozen (the nametags' AUTO mark). */
int PcNetFormatSlotAuto(int slot);
/**
 * Round OL4 (pc/net/netgame.cpp): true while the server's bot rides human @p slot in any event (late at the go, a
 * drop, a reconnect), as this client's newest tick says: the nametags' AUTO mark. Presentation only.
 */
int PcNetSlotOnAuto(int slot);

/**
 * Round R1 (pc/net/netgame.cpp; docs/online/RANKED.md 5.2): the race server's riding line for the heat under way,
 * once per heat: "[net] server: heat H riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick T,
 * WHY: 0: R, B, I, A; ...", each human slot's ms the player drove, the server's bot drove and idle, until its rider
 * crossed the finish line (a Free Ride: to its end), and A 1 when the bot drove the slot's last tick counted.
 * Logging only (the hub's XP); nothing on a client. @param why what ended the heat (the log's words)
 */
void PcNetRideLog(const char* why);

/**
 * The race's end (pc/net/race.cpp's standings, every machine): a Showoff's result line, the server's results to the
 * hub (format, event, outcome, winner; each slot's score, did-not-finish, AUTO and bot ticks).
 */
void PcNetFormatLogResults(const struct cGame* game, int race);

/**
 * net_results_rows (the final standings, the rows' count just chosen; round RS, fork issue #10): a Jam's or a 3-6 rider
 * trick event's results list every rider (the game lists two in a two-player trick event). A Showoff keeps its two.
 * @param count the rows the screen lists (raised)
 */
void PcNetFormatResultsRows(int* count);

/**
 * net_results_medals (the final standings, its medals set): a Showoff's medals by place for both riders (none for a
 * did-not-finish) and its one-line outcome ("NAME wins", "Draw") in the screen's help line. A Jam and (round RS) a 3-6
 * rider event without a format: each human in the first three its place's medal (none for a did-not-finish), the line
 * "NAME wins" or "A tie for first", and every did-not-finish row "DNF". Round SJ: a Jam of one (the line "A solo run"
 * or "Did not finish").
 * @return 1 when the format handled the medals (the caller's rule is skipped), 0 otherwise
 */
int PcNetFormatResultsScreen(struct cUIState* state);

/** A results row's name (net_results_name): a rider who finished under the bot reads "NAME AUTO". */
void PcNetFormatRowName(int rider, char* name, int size);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_FORMAT_H */
