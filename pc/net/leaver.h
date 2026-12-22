// pc/net/leaver.h: an online event doesn't wait for a player who left (round DR1; docs/online/MODES_ONLINE.md 30), and
// the riders still out have a clock once one is home (round DR2, the finish clock: 31).
// Host build only.
#ifndef PC_NET_LEAVER_H
#define PC_NET_LEAVER_H

struct cGame;
struct PcRaceDesc;

#ifdef __cplusplus
extern "C" {
#endif

/** The race's rules from descriptor @p d ("leavers 1", "finish_clock ..."; off in a Free Ride and an online career), at
 *  the race's load. */
void PcNetLeaverLoad(const struct PcRaceDesc* d);
/** A heat's (re)start: every rider is out on the course again. */
void PcNetLeaverHeat(void);
/**
 * Each race tick, before the riders: ends the event when only riders whose player is gone are left on the course, or
 * when the finish clock has run out. @param pads bit k: slot k's pad is off neutral in this tick
 */
void PcNetLeaverTick(struct cGame* game, int tick, int pads);
/**
 * Whether the event ended with slot @p slot's rider still on the course, its player gone (simulation state).
 * @return 1 when it did
 */
int PcNetLeaverOut(int slot);
/** Round DR2: whether the finish clock ran out in this heat (simulation state): the riders out then did not finish. */
int PcNetFinishClockOver(void);
/** Round DR2, for hook net_sound_clock (cSSXAudio::UpdateTimedEvent): @p secsLeft from the finish clock's countdown
 *  while it shows, as the seconds the game beeps at. */
void PcNetFinishClockSound(int* secsLeft);

/**
 * pc/net/netgame.cpp: whether slot @p slot's player was away in race tick @p tick's closed frame: the server's bot
 * rode it with no packet from its client for half a second, after its goodbye, or with no client ever (kNetSlotAuto
 * and kNetSlotAbsent; a player who is back, loading or catching up is not away). The server's frame, a client's
 * confirmed one, or a re-run log's.
 * @return 1 away, 0 not, -1 when this machine doesn't hold the frame (or has no session)
 */
int PcNetSlotAway(int slot, int tick);

#ifdef __cplusplus
}
#endif

#endif // PC_NET_LEAVER_H
