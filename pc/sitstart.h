/* pc/sitstart.h: the sit-down start (round GS1; pc/sitstart.cpp, docs/port/RIDER.md "The sit-down start"). */
#ifndef PC_SITSTART_H
#define PC_SITSTART_H

#ifdef __cplusplus
extern "C" {
#endif

struct cRider;

/** rider_reset's part (pc/hooks.cpp dispatches the hook): a race rider just reset sits down at its start. */
void PcSitStartRiderReset(struct cRider* rider);

/**
 * 1 while @p rider sits at a Free Ride's sit-down start, waiting for its player's push up (the input bot then pushes
 * up: pc/net/netglue.cpp PcNetGlueBot), else 0. Reads the simulation's state only.
 */
int PcSitStartWaiting(const struct cRider* rider);

struct cGame;

/** tick_end's part (pc/hooks.cpp): SSX3_SIT_TRACE=1's per-tick log of a countdown start's riders (round GS1c; read only). */
void PcSitStartTickEnd(struct cGame* game);

#ifdef __cplusplus
}
#endif

#endif
