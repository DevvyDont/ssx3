/* pc/sitstart.h: the sit-down start (round GS1; pc/sitstart.cpp, docs/port/RIDER.md "The sit-down start"). */
#ifndef PC_SITSTART_H
#define PC_SITSTART_H

#ifdef __cplusplus
extern "C" {
#endif

struct cRider;
struct tPathStartpoint;

/** rider_reset's part (pc/hooks.cpp dispatches the hook): a race rider just reset sits down at its start. */
void PcSitStartRiderReset(struct cRider* rider);

/**
 * 1 while @p rider sits at a Free Ride's sit-down start, waiting for its player's push up (the input bot then pushes
 * up: pc/net/netglue.cpp PcNetGlueBot), else 0. Reads the simulation's state only.
 */
int PcSitStartWaiting(const struct cRider* rider);

/**
 * freeroam_spawn's part (round BC1b; pc/net/freeride.cpp): turns @p rider's start point (@p start, a copy) the way a
 * countdown course's riders face at their start, where that differs from the course's own (SSX (2000)'s Untracked).
 */
void PcSitStartFacing(struct cRider* rider, struct tPathStartpoint** start);

struct cGame;

/** tick_end's part (pc/hooks.cpp): SSX3_SIT_TRACE=1's per-tick log of a sit-down start's riders (round GS1c; reads
 *  only). */
void PcSitStartTickEnd(struct cGame* game);

#ifdef __cplusplus
}
#endif

#endif
