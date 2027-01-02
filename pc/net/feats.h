/**
 * @file feats.h
 * @brief The race server's counters for the achievements (round ACLOG; docs/online/SESSION.md section 45):
 *        what each human slot's player did in the heat under way, as the server's "[feat]" log lines. Counting only: it
 *        reads the simulated tick and writes nothing the simulation reads. Inert on a client and in the replay viewer.
 */
#ifndef PC_NET_FEATS_H
#define PC_NET_FEATS_H

#include "protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;
struct cRider;

/**
 * One simulated race tick of human slot @p slot, first runs only, ticks ascending (the server never re-simulates).
 * @param rider  the slot's rider index (cAI::Riders' mAIIndex)
 * @param pad    the slot's input of the tick
 * @param bot    the server's bot drove it (kNetSlotAuto): nothing of the tick is the player's
 * @param over   the slot's rider has crossed the heat's line: nothing of the tick counts
 */
void PcNetFeatSlot(struct cGame* game, int slot, int rider, const PcNetPad* pad, int bot, int over);

/** The tick's end, after its slots: the way down in a Free Ride; the slots' lines, once a minute and within a second of
 *  something an achievement may hang on. @p t the race tick. */
void PcNetFeatTick(int slots, int t);

/** A heat (the line's @p heat, 1 on) begins: every count from zero. Before its first PcNetFeatSlot. */
void PcNetFeatHeat(int heat);

/** The heat's lines now, with its counts so far; @p last: no more of it counts (its end). */
void PcNetFeatLog(int slots, int last);

/**
 * The snd_player hook (pc/net/watchsound.cpp): the game has just named rider @p rider's trick a monster trick
 * (cRiderMetrix::checkForMonsterTrick, then cSSXAudio::LandedMonsterCombo), its trick still in progress.
 */
void PcNetFeatMonster(struct cRider* rider);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_FEATS_H */
