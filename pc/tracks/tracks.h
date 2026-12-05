// pc/tracks: imported tracks (notes/tracks/PLAN.md). Round T0a: the development track selector. Host build only.
#ifndef PC_TRACKS_TRACKS_H
#define PC_TRACKS_TRACKS_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * The file overlay has listed the disc and its mounts (host/plat/overlay.c, at boot): pc/tracks may now point the
 * game's records at mounted worlds (round T0a: SSX3_DEV_TRACK, pc/tracks/devtrack.cpp).
 */
void PcTracksOnFileList(void);

#ifdef __cplusplus
}
#endif
#endif /* PC_TRACKS_TRACKS_H */
