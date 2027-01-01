// pc/trails.h: the coloured trails behind the board (round ACTRAIL; ACHIEVEMENTS.md (private notes) 6 and 14). Host build
// only. Drawing only: nothing here touches the race, a hash or the game's own ribbon data.
//
// A trail is a reward a player picks on the hub; its id travels as `"look": {"trail": ID}` in the hub's rows of riders.
// Everyone in the event sees it in place of the two white ribbons the game draws from an airborne board's ends.
#ifndef PC_TRAILS_H
#define PC_TRAILS_H

struct PcUiRect;

/** The trails, in the reward list's order. */
enum PcTrail {
    kPcTrailNone = 0,           ///< the game's white ribbon
    kPcTrailPowder,
    kPcTrailEmber,
    kPcTrailRedLine,
    kPcTrailUltraviolet,
    kPcTrailNorthernLights,
    kPcTrailPlatinum,
    kPcTrailGold,
    kPcTrailPrism,
    kPcTrails
};

/** The trail the hub calls @p id ("red-line"); none for an unknown one or "". */
int PcTrailOf(const char* id);
/** Trail @p trail's id ("" for none). */
const char* PcTrailId(int trail);
/** Trail @p trail's name ("Red Line"; "" for none). */
const char* PcTrailName(int trail);

/** The hub said rider @p name shows the trail called @p id ("" none). Any thread (the hub's reading threads). */
void PcTrailHeard(const char* name, const char* id);
/** The trail rider @p name shows, as last heard. */
int PcTrailOfRider(const char* name);

/** The trail of race slot @p slot (0-5) as it is drawn now: none with the setting off, in the classic mode, for a slot
 *  without a human. */
int PcTrailOfSlot(int slot);

/**
 * A moving picture of trail @p trail in @p r with pc/ui (the Rewards page; no 3D scene), its head at the right; call it
 * each frame between PcUiBegin and PcUiEnd. About one shape a 5 units of width and lane (@p r 300 wide: 250 to 400 of
 * pc/ui's 4096). It shows the trail whatever the setting says. @p alpha its opacity, 0 .. 1.
 */
void PcTrailPreview(const PcUiRect& r, int trail, float alpha);

/** Tests (development builds): SSX3_TRAIL_PREVIEW=1 draws all the previews over a race (game_render_top). */
void PcTrailTestDraw(void);

#endif // PC_TRAILS_H
