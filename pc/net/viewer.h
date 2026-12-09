// pc/net/viewer.h: what one machine shows in an online race (round MW; docs/online/MODES_ONLINE.md section 18.6).
// Host build only; inert outside a descriptor race. Presentation only: the simulation never reads it.
#ifndef PC_NET_VIEWER_H
#define PC_NET_VIEWER_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * The rider this machine shows (cAI::Riders index): the watched one while spectating (pc/net/spectate.cpp), else the
 * local slot's; -1 outside a descriptor race and on a machine with no rider of its own (the dedicated server).
 */
int PcNetViewRider(void);

#ifdef __cplusplus
}
#endif
#endif // PC_NET_VIEWER_H
