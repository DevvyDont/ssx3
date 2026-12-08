// pc/net/smooth.h: online smoothing (DESIGN.md §4.5; notes/online/PLAYTEST.md): after a rollback, each rider is drawn
// where it was drawn before, plus an offset that decays to zero; presentation only. Host build only. Round SM: the
// offset is the root's (the hips bone: translation and rotation, so the air's spin too) and each bone's pose, each a
// critically damped spring (the drawn position and its velocity stay continuous through a correction every tick).
#ifndef PC_NET_SMOOTH_H
#define PC_NET_SMOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/**
 * Called by an online rollback (pc/net/rollback.cpp OnlineRollback): phase 0 before the restore (the riders as drawn
 * last), phase 1 after the re-simulation (the corrected riders at the same tick). Phase 1 turns each rider's change
 * into a visual offset that decays over SSX3_NET_SMOOTH ms (the root) and SSX3_NET_SMOOTH_POSE ms (the bones).
 * @param game the game module being rolled back
 * @param phase 0 before, 1 after
 */
void PcSmoothRollback(struct cGame* game, int phase);
/**
 * Round N3H: rider @p rider's drawn offset now (where it is drawn minus where it is simulated, at its mPosition: the
 * root's offset there, its rotation included; round SM).
 * @param d receives it (zeros without one) @return 1 when it has one
 */
int PcSmoothDrawnOffset(int rider, float d[3]);

#ifdef __cplusplus
}
#endif

#endif
