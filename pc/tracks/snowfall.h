// pc/tracks/snowfall.h: SSX (2000)'s snowfall on an imported track (pc/tracks/snowfall.cpp, round T7P;
// notes/tracks/OG.md 22). Host build only.
#ifndef PC_TRACKS_SNOWFALL_H
#define PC_TRACKS_SNOWFALL_H

#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/** The .ptc member's snow block (tools/tracks/ptcmember.py SNOW, 72 bytes) of world @p world, or null: none. */
void PcTracksSnowfallLoad(const char* world, const unsigned char* block);
/** One presented tick: the flakes fall 1/60 s (from PcTracksParticlesTick; never in a re-simulation). */
void PcTracksSnowfallTick(void);
/** Draws the snow around the current view's camera with texture @p tex (from hook track_particles_render). */
void PcTracksSnowfallRender(struct cGame* game, int tex);
/** The image index the snow block names (-1: no snowfall). */
int PcTracksSnowfallImage(void);

#ifdef __cplusplus
}
#endif

#endif
