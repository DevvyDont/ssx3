// pc/hub/lodgeduo.h: online Conquer the Mountain in co-op: the partner in the lodge both riders share (round COLODGE,
// 2026-12-31; docs/online/CTM3_TECH.md 5.5). Host build only; presentation and this player's choices, no simulation.
//
// pc/hub/hublodge.cpp keeps the lodge (the scratch career, its orders, the hub's calls) and fills PcLodgeView; here are
// its two pictures: the panel beside the game's shop menus, and the page of both riders side by side with Ready.
#ifndef PC_HUB_LODGEDUO_H
#define PC_HUB_LODGEDUO_H

#include "hub.h"

struct cUIEngine;
struct cUIState;

enum { kPcLodgeItems = 5 };     ///< the names of new items kept (more are counted)

/** One rider in the lodge. */
struct PcLodgeSide {
    char name[32];
    int character;              ///< -1: not known
    PcHubCtmRider was, now;     ///< as it came in, and now
    bool haveWas, haveNow;
    char item[kPcLodgeItems][64];   ///< bought since it came in ("Hair Styles: Skint")
    int items;                  ///< ... how many (more than the names kept)
    int menu;                   ///< PcHubLodgeMenu (-1: not said)
    bool ready;
};

/** What this player asked for; done once what it bought is stored. */
enum PcLodgeGoal {
    kPcLodgeShop = 0,           ///< nothing: it shops
    kPcLodgeReady,              ///< back to the mountain with the partner (alone in the session: at once)
    kPcLodgeAlone,              ///< on without the partner
    kPcLodgeRider,              ///< another rider
    kPcLodgeEnd                 ///< out of the session
};

struct PcLodgeView {
    PcLodgeSide side[2];        ///< [0] this player, [1] the partner
    int slot;                   ///< this player's slot (its team's colour)
    bool partner;               ///< a partner is in the session
    bool here;                  ///< ... and in the lodge, its game there
    bool riding;                ///< ... it went on alone
    bool saving;                ///< an order is on its way or checked
    int goal;                   ///< PcLodgeGoal
    int readyS;                 ///< this player has been ready for so many seconds
    char note[160];             ///< an order refused: why ("": none)
};

const PcLodgeView& PcLodgeNow(void);
/** This player's choice (@p arg: the character for kPcLodgeRider). */
void PcLodgeWant(int goal, int arg);
/** From the page of both riders (@p from) back to the shop's menu. */
void PcLodgeBackToShop(struct cUIState* from);

/** The panel beside the shop's menus, a pc/ui frame of its own (pc/hub/coopload.cpp's fe_render). */
void PcLodgePanelFrame(void);
/** The page of both riders. */
cUIState* PcLodgeNewPage(cUIEngine* engine);
/** 1 while that page draws (the panel leaves the picture to it). */
/** The colours of slot @p slot's team as slot @p local sees it: [0] the colour, [1] its light form (names, a bar's
 *  tip). */
void PcDuoColours(int slot, int local, unsigned int out[2]);
int PcLodgePageUp(void);

#endif /* PC_HUB_LODGEDUO_H */
