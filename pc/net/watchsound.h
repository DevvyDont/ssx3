// pc/net/watchsound.h: the watched rider's own sounds while spectating and in the replay viewer (round SS, fork issue
// #105; docs/online/RACE.md section 17). Host build only; inert outside a descriptor race's spectating.
#ifndef PC_NET_WATCHSOUND_H
#define PC_NET_WATCHSOUND_H
#ifdef __cplusplus
extern "C" {
#endif
struct cGame;
struct cRider;

/**
 * pc/hooks.cpp's tick_input, after the spectate choice (PcNetSpectateTick): on a tick's first run whose choice differs
 * from the one the player's sounds follow, the handover: the old player's 2D loops stop and the new player's state is
 * taken up (pc/net/watchsound.cpp).
 */
void PcNetWatchSoundTick(struct cGame* game);

/**
 * pc/net/race.cpp's boost_bar_rider (cSSXAudio::UpdateBoostBar's riders): while this machine watches another rider,
 * view 0's is that rider when it has a HUD boost bar (a human's: a computer's cRiderMetrix has no HUD effects), else
 * none (0); view 1's none.
 * @param view  the game's view (0, 1)
 * @param rider in / out: the rider the boost bar's sounds follow (0: none)
 */
void PcNetWatchSoundBoostBar(int view, struct cRider** rider);

struct cSSXAudio;
/**
 * Round RM1, hook audio_world_painter (pc/net/netglue.cpp; cSSXAudio::UpdateAudioWorldPainter for the local rider's
 * view 0): while the view is on another rider W and the local rider rides, the world painter's music triggers, mix
 * presets and ambience regions are queried at W's place. @return 1 when done here (the game's own query left out)
 */
int PcNetWatchSoundPainter(struct cSSXAudio* audio, struct cRider* rider);

#ifdef __cplusplus
}
#endif
#endif
