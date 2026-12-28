// pc/ctm/gear.h: online Conquer the Mountain, the clothes and board a co-op rider bought in its lodge, worn in the
// running world (round LODGE1; docs/online/CTM3_TECH.md 5.6). Host build only; presentation only: a second model of
// the rider, drawn in the place of the simulation's own, which keeps the shape the world was loaded with.
#ifndef PC_CTM_GEAR_H
#define PC_CTM_GEAR_H
#ifdef __cplusplus
extern "C" {
#endif

struct cRider;

/** A client's frame between two ticks (PcCtmFrame, first runs): the next step of loading a new look, if one waits. */
void PcCtmGearFrame(void);
/** Around the draw of @p rider 's model (rider_draw): the new look in, and the simulation's model back. */
void PcCtmGearDraw(struct cRider* rider, int begin);
/** The world's unload (marathon_paths_end, before the game frees the riders and the textures): the looks freed. */
void PcCtmGearEnd(void);

#ifdef __cplusplus
}
#endif
#endif /* PC_CTM_GEAR_H */
