// pc/hub/hubach.h: the achievements and the rewards on the client (round ACGAME; HUB.md section 97). Host build only.
//
//   - pc/hub/hubach.cpp: the list (pc/hub/achievements.inc, made from the hub's by tools/online/gen_achievements.py),
//     its words and numbers, and what each rider wears, by name, for every screen that lists riders.
//   - pc/hub/hubachpage.cpp: the Profile tab's pages Achievements and Rewards.
//   - pc/hub/achnews.cpp: the message when something was earned.
#ifndef PC_HUB_HUBACH_H
#define PC_HUB_HUBACH_H

#include "hub.h"
#include "../ui/ui.h"

// ---- the list ----

enum PcHubAchGroup {
    kPcHubAchGroupMountain = 0,
    kPcHubAchGroupRaces,
    kPcHubAchGroupTricks,
    kPcHubAchGroupFreeride,
    kPcHubAchGroupOthers,
    kPcHubAchGroupHaul,
    kPcHubAchGroupPacks,
    kPcHubAchGroups
};
enum PcHubAchBar { kPcHubAchBarMain = 0, kPcHubAchBarTricky, kPcHubAchBarSsx };
enum PcHubAchUnit {
    kPcHubAchUnitNone = 0,      ///< done or not: no numbers
    kPcHubAchUnitCount,
    kPcHubAchUnitCm,            ///< rails (shown in km)
    kPcHubAchUnitMs,            ///< air, Free Ride (shown in minutes and hours)
    kPcHubAchUnitSpeed,         ///< cm/s (shown in km/h)
    kPcHubAchUnitM,
    kPcHubAchUnitPercent
};
/** The trail signs: how hard a step is, and its XP. */
enum PcHubSign { kPcHubSignGreen = 0, kPcHubSignBlue, kPcHubSignBlack, kPcHubSignDouble };

struct PcHubAchStep {
    int at;                     ///< its goal in its unit (0: open, the rider's PcHubAchState::of)
    int unit, sign;
    bool later;                 ///< can't be earned yet ("Coming later")
    const char* text;           ///< what to do for this step
};
struct PcHubAch {
    const char* id;
    const char* name;
    int group;
    int bar;                    ///< PcHubAchBar (-1: in none)
    int first, steps;           ///< its steps: PcHubAchStepAt(i, 1) on
};
struct PcHubAchSpecial {
    const char* id;
    const char* name;
    const char* text;
    bool later;
};
/** Where a reward comes from. */
enum PcHubRewardFrom {
    kPcHubFromLevel = 0,        ///< arg: the level
    kPcHubFromAch,              ///< arg: the achievement's number, step: 1 on
    kPcHubFromSpecial,          ///< arg: the special one's index
    kPcHubFromBar,              ///< a whole Track Packs bar: earn says it
    kPcHubFromOld               ///< no longer given: shown only to who has it
};
struct PcHubReward {
    int kind;                   ///< PcHubRewardKind
    const char* id;
    const char* name;
    int from, arg, step;
    const char* earn;
    bool later;
};

int PcHubAchCount(void);
const PcHubAch& PcHubAchAt(int i);
/** Achievement @p i's step @p step (1 on). */
const PcHubAchStep& PcHubAchStepAt(int i, int step);
int PcHubAchSpecialCount(void);
const PcHubAchSpecial& PcHubAchSpecialAt(int i);
/** The number of the achievement called @p id (kPcHubAchMax + i: a special one), -1 for none. Any thread. */
int PcHubAchOf(const char* id);
/** Its id and its name ("" for no such number). */
const char* PcHubAchId(int ach);
const char* PcHubAchName(int ach);
/** A group's name ("The mountain"). */
const char* PcHubAchGroupName(int group);
/** A sign's word in the art ("green") and its XP. */
const char* PcHubSignKey(int sign);
int PcHubSignXp(int sign);

int PcHubRewardCount(void);
const PcHubReward& PcHubRewardAt(int i);
/** The reward @p id of @p kind, or 0. */
const PcHubReward* PcHubRewardOf(int kind, const char* id);
/** A kind's word in the hub ("nameplate"; any thread), its name ("Nameplate") and its page's ("Nameplates"). */
const char* PcHubRewardKey(int kind);
const char* PcHubRewardKindName(int kind);
const char* PcHubRewardPageName(int kind);
/** The kind the hub calls @p key, -1 for none. */
int PcHubRewardKindOf(const char* key);
/** A reward's name from its id alone ("gold-racer": "Gold Racer" for one this list doesn't have). @return buf */
const char* PcHubRewardName(int kind, const char* id, char* buf, int size);

/** @p n of unit @p unit for the player ("3.2 km", "1 h 20 min", "1,250"). @return buf */
const char* PcHubAchNumber(int n, int unit, char* buf, int size);

// ---- what riders wear ----

/** The hub said rider @p name wears @p w (a row's `look`). Any thread. */
void PcHubWornHeard(const char* name, const PcHubWorn& w);
/** What rider @p name wears, as last heard (all "" when never). @return 1 when it was heard */
int PcHubWornOf(const char* name, PcHubWorn* out);

/**
 * Rider @p name's nameplate round the row or card @p r (drawn over the row, under its text). @return 1 when there is one
 */
int PcHubUiNameplate(const char* name, const PcUiRect& r, float a);
/** Rider @p name's mark after their name, which ends at @p x; @p cy its middle, @p size square. @return the width it
 *  takes with its gap (0: none) */
float PcHubUiMark(const char* name, float x, float cy, float size, float a);
/** The width PcHubUiMark takes. */
float PcHubUiMarkWidth(const char* name, float size);
/** Rider @p name's level in the frame they wear (the plain one's as PcHubUiLevel). */
void PcHubUiRiderLevel(float cx, float cy, float radius, int level, const char* name, float a);
/** The mark's id for the name over a rider in an event (pc/net/spectate.cpp), "" for none. The main thread's. */
extern "C" const char* PcHubMarkOver(const char* name);
/** Your loading card's border round the place's picture @p r, and where the picture goes (@p r without one). */
PcUiRect PcHubUiCardInner(const PcUiRect& r);
void PcHubUiCard(const PcUiRect& r, float a);

// ---- the pages (pc/hub/hubachpage.cpp) ----

/** Their state (the tab's, the sheet's). */
struct PcHubAchPage {
    int group;                  ///< the group or the kind shown
    int first;                  ///< the list's first row in view
    int row;                    ///< the focused row
    bool inGroups;              ///< the focus was in the groups' list in the last frame
};
/** Achievements in @p r: @p p yours (@p own) or another rider's. */
void PcHubAchBuild(PcHubAchPage& v, const PcHubProfile& p, const PcUiRect& r, bool own, float in);
/** Rewards in @p r (yours). */
void PcHubRewardsBuild(PcHubAchPage& v, const PcHubProfile& p, const PcUiRect& r, float in);
/** The achievements a rider picked for the profile, @p w wide at (@p x, @p y). @return the height (0: none picked) */
float PcHubAchShown(const PcHubProfile& p, float x, float y, float w, float in);

// ---- the message (pc/hub/achnews.cpp) ----

/**
 * Round ACLIVE: what was earned in the ride under way, in the ride (pc/net/spectate.cpp, once a frame, main thread).
 * @return 1 when a small message waits or is up: PcHubAchRideDraw then draws it between PcUiBegin and PcUiEnd, its
 *         left edge the HUD's (@p left). What no frame could show comes with the next screen's message.
 */
extern "C" int PcHubAchRideWaits(void);
extern "C" void PcHubAchRideDraw(float left);
/** 1 once after a ride told a step. */
bool PcHubAchRideTold(void);
/** achievements.new came (the client, main thread). */
void PcHubAchNewsAdd(const PcHubAchNews& n);
/** Signed out, or another account: nothing waits. */
void PcHubAchNewsClear(void);
/**
 * Draws the message when one waits, over the screen (before PcUiEnd, last). Called by the hub's pages and the loading
 * screens: never in a ride. The steps are marked seen once it has been up long enough to read.
 * @param frontEnd the menus are up (their sounds are loaded)
 */
void PcHubAchNewsDraw(bool frontEnd);
/** 1 when reward @p name of @p kind is an achievement's: the message tells it, no toast. */
int PcHubAchTells(int kind, const char* name);

#endif // PC_HUB_HUBACH_H
