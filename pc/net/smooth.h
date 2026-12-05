// pc/net/smooth.h: online smoothing (DESIGN.md §4.5; notes/online/PLAYTEST.md): after a rollback, each rider is drawn
// where it was drawn before, plus an offset that decays to zero; presentation only. Host build only.
#ifndef PC_NET_SMOOTH_H
#define PC_NET_SMOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/**
 * Called by an online rollback (pc/net/rollback.cpp OnlineRollback): phase 0 before the restore (the riders as drawn
 * last), phase 1 after the re-simulation (the corrected riders at the same tick). Phase 1 turns each rider's change
 * into a visual offset that decays over SSX3_NET_SMOOTH ms.
 * @param game the game module being rolled back
 * @param phase 0 before, 1 after
 */
void PcSmoothRollback(struct cGame* game, int phase);

#ifdef __cplusplus
}
#endif

#endif
