/**
 * @file match.h
 * @brief A private lobby's match rules on the game and server side (round OL1a; docs/online/MODES_ONLINE.md section
 *        10): **heats** for every event (the descriptor's `heats N`, `heat_score best|total` for the trick events,
 *        `race_score points|time` for races), **contact** (`contact 0|1`: 0 ghosts every pair of riders) and the
 *        **host's end** (a server command, the host's pause menu's "End match", the descriptor's `end T` for tests)
 *        that ends the match for everyone at a shared tick and returns them to the lobby. Without these lines nothing
 *        changes (one heat, the format's contact, no end).
 */
#ifndef PC_NET_MATCH_H
#define PC_NET_MATCH_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct cRider;
struct cUIState;
struct PcRaceDesc;

/** The descriptor's match lines (PcRaceDesc::match; all -1 / 0: absent, the format's and the event's own rules). */
typedef struct PcMatchDesc {
    int heats;          ///< `heats N` (1-3); 0: absent (one heat)
    int heatScore;      ///< `heat_score best|total` (trick events): PcMatchHeatScore; -1: absent (best)
    int raceScore;      ///< `race_score points|time` (races): PcMatchRaceScore; -1: absent (points)
    int contact;        ///< `contact 0|1`; -1: absent (the format's default: races 1, showoff 1, jam 0)
    int host;           ///< `host S`: the private lobby's host's slot (its pause menu's End match); -1: none
} PcMatchDesc;

/** `heat_score`: how a trick event's heats add up. */
enum PcMatchHeatScore { kPcMatchBest = 0, kPcMatchTotal = 1 };

/** `race_score`: how a race's heats add up. */
enum PcMatchRaceScore { kPcMatchPoints = 0, kPcMatchTime = 1 };

enum {
    kPcMatchMaxHeats = 3,       ///< heats a match may have
    kPcMatchCommitTicks = 32    ///< the host's end: this many ticks after the server's newest closed tick
};

/** A descriptor with no match lines (the parser's start). */
void PcNetMatchDescInit(PcMatchDesc* m);

/**
 * The descriptor parser's match keys (pc/net/race.cpp): heats, heat_score, race_score, contact, host.
 * @return 1 when parsed, 0 when the key's value is bad, -1 when the key is not a match key
 */
int PcNetMatchParseKey(const char* key, const char* value, PcMatchDesc* m);

/** Appends @p m's lines (none when absent) to @p buf at @p n. @return the new length */
int PcNetMatchFormat(const PcMatchDesc* m, char* buf, int size, int n);

/**
 * The match lines' rules on a parsed descriptor: heats 1-3 (none in a free ride), heat_score only on a trick event,
 * race_score only on a race, host a human slot.
 * @return 1 when the descriptor may run, 0 when refused (@p err: why)
 */
int PcNetMatchCheck(const struct PcRaceDesc* d, char* err, int errSize);

/** A descriptor race is about to load (PcRaceLoad): takes its match rules and clears the match's state. */
void PcNetMatchLoad(const struct PcRaceDesc* d);

/** The heats of the loaded race (1 without a `heats` line, 0 outside a descriptor race). */
int PcNetMatchHeats(void);

/** The heat under way (1-based; 0 outside a descriptor race). */
int PcNetMatchHeat(void);

/** The local machine's slot is the private lobby's host (its pause menu shows End match). */
int PcNetMatchIsHost(int slot);

/** The slot of the private lobby's host (-1: none). */
int PcNetMatchHostSlot(void);

/**
 * tick_end (every simulated tick, re-simulated ones too): a heat's end (the first tick the game flow is at the
 * finish line: the same tick on every machine, the results gate's) records each rider's heat result; the final
 * heat's end puts the match's standings into the game's tables (the results screen shows them); the host's end at
 * its tick.
 */
void PcNetMatchTickEnd(struct cGame* game);

/**
 * race_hold (each frame's entry, after the frame hook): while a heat other than the last is over, this machine
 * simulates nothing more: it waits (an online client until the heat's end is confirmed), fades the between-heats card
 * in (round HT1: kCardInMs, by the clock), then restarts the event for the next heat under it.
 * @return 1 to skip the frame (drawn, not simulated)
 */
int PcNetMatchHold(struct cGame* game);

/**
 * Round HT1: the between-heats card's shortest showing ends at this PlatNetNowNs time (0: no card): the next heat's
 * START (the server) and an offline race's release from the barrier are not earlier.
 */
unsigned long long PcNetMatchCardDueNs(void);

/** Round HT1: the between-heats card is up (pc/net/prerace.cpp leaves its WAITING FOR PLAYERS to the card). */
int PcNetMatchCardShown(void);

/** The race tick a heat other than the first starts at (the previous heat's end E + 2); 0 in the first heat. */
int PcNetMatchHeatBase(void);

/**
 * True while the heats' gap runs: the previous heat is over (its end E, the first Finishline tick, and one tick more,
 * E + 1, simulated) and the next has not started (no tick is closed).
 */
int PcNetMatchBetweenHeats(void);

/**
 * An online client's lockstep tick (-1: none): once a heat other than the last is over at E, the heat's last tick
 * E + 1 begins only when confirmed, so its frame takes every correction (the rollback) and the state the next heat
 * restarts from is the server's.
 */
int PcNetMatchLockFrom(void);

/** The heat whose barrier is next (the online session's ready and start), 0 when none. */
int PcNetMatchNextHeat(void);

/**
 * The online session's host's end: the match ends for everyone at race tick @p tick (the server's frames carry it).
 * In the gap between heats (@p tick < 0) it ends at once.
 * @param why the log's reason
 */
void PcNetMatchEndAt(int tick, const char* why);

/** True when the match has ended by the host (the race was left, or is being left). */
int PcNetMatchEnded(void);

/** The descriptor's end (the test stand-in for the host's command) or the session's: the race tick, -1 none. */
int PcNetMatchEndTick(void);

/** net_contact_off's rule (cRider::checkOpponentCollisions, each pair): 1 when contact is off for every pair. */
int PcNetMatchContactOff(void);

/**
 * A slot's match score (trick events: best or total of its heats' scores; races: points, or total time in 1/60 s)
 * and whether it finished any heat (races by time: every heat). For Showoff's result (pc/net/format.cpp).
 * @return 1 when the match has more than one heat (the values are set), 0 otherwise
 */
int PcNetMatchSlotTotal(int slot, int* score, int* finished);

/**
 * Round UX2 (the HUD's live standings, MODES_ONLINE.md L5): rider index @p rider's match score so far in a trick
 * event, @p heatScore its score in the heat under way: over heats the earlier heats' best or total with it, else
 * @p heatScore itself. Reads only.
 */
int PcNetMatchLiveScore(int rider, int heatScore);

/** The results screen (net_results_medals): a match's rows read its totals. @return 1 when the rows were set */
int PcNetMatchResultsScreen(struct cUIState* state);

/** The race's end (every machine): the match's lines for the hub (each heat's results and the standings). */
void PcNetMatchLogResults(int race);

/**
 * game_render_top: the between-heats card (round HT1): over a dark backdrop, "HEAT h OF N", the match's standings
 * after it (place, name, the heat's result, the match's total; the local rider in yellow) and the next heat with what
 * it waits for; from the heat's confirmed end through the restart's load and the barrier to the next countdown.
 */
void PcNetMatchRenderTop(struct cGame* game);
/**
 * Round HS: a frame of the next heat's load (@p loading 1) or barrier (0) after a heat's end with the transition on
 * (pc/net/race.cpp): the heat standings stay up and count down (docs/online/MODES_ONLINE.md section 24).
 */
void PcNetMatchGapFrame(struct cGame* game, int loading);

/** The simulation state the rollback keeps (one page while a match has heats, an end or contact rules). */
void PcNetMatchRollRange(unsigned int* lo, unsigned int* hi);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_MATCH_H */
