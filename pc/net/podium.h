// pc/net/podium.h: the career's podium after an online event (round PO; fork issue #76; docs/online/MODES_ONLINE.md
// section 25). Host build only; inert outside a descriptor race. The queue (hook net_podium) is the simulation's flow
// on every machine; the podium itself is each client's presentation after the race.
#ifndef PC_NET_PODIUM_H
#define PC_NET_PODIUM_H
#ifdef __cplusplus
extern "C" {
#endif
struct cGame;

/**
 * pc/net/race.cpp's race_hold, each frame after the race (PcRaceFinished) while the results would run: the podium's
 * frame (its start logged; a client whose session ended with a desync not recovered skips it; the cap).
 * @return 1 while the podium plays (the results' time-out starts after it), else 0
 */
int PcNetPodiumFrame(struct cGame* game);

/** 1 while this race's podium plays (the game flow at kGFSM_Podium): pc/net/spectate.cpp's nametags over its cast. */
int PcNetPodiumOn(void);

#ifdef __cplusplus
}
#endif
#endif
