/**
 * @file format.h
 * @brief The online trick events' formats (round OM1a; notes/online/MODES_ONLINE.md sections 6.1 and 9): a descriptor
 *        race's "format" line beside its event. **Showoff** is the 1v1: exactly two humans and no AI on Slopestyle,
 *        Big Air or Super Pipe, contact on, run by SSX 3's own two-player rules (cGMMPSlopeHandler: one shared clock,
 *        the leader extends it at a checkpoint, the pickups and the world shared); a dropped rider's score frozen at
 *        the drop (AUTO) while the server's bot rides it ghosted, unfrozen on a rejoin; the result a win or a draw.
 *        **Jam** (2-6 humans, ghosted) is reserved for round OM1b: refused until then. No format: nothing changes.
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
    kPcRaceFormatJam = 2        ///< "format jam": reserved for round OM1b (the parser refuses it)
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
 * two humans, no AI, no mission riders and no free ride; Jam is refused (round OM1b).
 * @param err     receives the reason when refused (may be null)
 * @return 1 when the descriptor may run, 0 when refused
 */
int PcNetFormatCheck(const struct PcRaceDesc* d, char* err, int errSize);

/** A descriptor race is about to load (PcRaceLoad): takes its format and clears the format's state. */
void PcNetFormatLoad(const struct PcRaceDesc* d);

/** True while the loaded descriptor race is a Showoff. */
int PcNetFormatShowoff(void);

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
 * PcRaceTickInput (each simulated tick's start, re-simulated ones too): each slot's AUTO state for the tick; a new
 * AUTO spell freezes the rider's score, a handover unfreezes it; a frozen score is held.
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

/** True while @p slot's rider rides under the server's bot with its score frozen (the nametags' AUTO mark). */
int PcNetFormatSlotAuto(int slot);

/**
 * The race's end (pc/net/race.cpp's standings, every machine): a Showoff's result line, the server's results to the
 * hub (format, event, outcome, winner; each slot's score, did-not-finish, AUTO and bot ticks).
 */
void PcNetFormatLogResults(const struct cGame* game, int race);

/**
 * net_results_medals (the final standings, its medals set): a Showoff's medals by place for both riders (none for a
 * did-not-finish) and its one-line outcome ("NAME wins", "Draw") in the screen's help line.
 * @return 1 when the format handled the medals (the caller's rule is skipped), 0 otherwise
 */
int PcNetFormatResultsScreen(struct cUIState* state);

/** A results row's name (net_results_name): a rider who finished under the bot reads "NAME AUTO". */
void PcNetFormatRowName(int rider, char* name, int size);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_FORMAT_H */
