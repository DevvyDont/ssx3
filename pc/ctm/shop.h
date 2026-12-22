// pc/ctm/shop.h: online Conquer the Mountain, the lodge (round K6, 2026-12-21; docs/online/CTM3_TECH.md 5.5, 11).
// Host build only. The lodge sits between segments: the client shops on the game's own screens over a scratch copy of
// the online record (pc/hub/hublodge.cpp), sends what changed as an order, and the hub's shop job (this file: the
// release's server binary with SSX3_CTM_SHOP) applies the order to the stored career through the game's own functions
// with the store screen's own checks re-applied, or refuses it whole.
#ifndef PC_CTM_SHOP_H
#define PC_CTM_SHOP_H

#include "record.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcCtmKindShop = 3,             ///< the career file's kind (record.h's PcCtmKind) of a shop job's result
    kPcCtmShopBuyMax = 600,         ///< an order's items bought (a character has 262-320 buyable items)
    kPcCtmShopWornMax = 128,        ///< an order's worn set
    kPcCtmShopPointsMax = 50        ///< an order's points of one attribute (5 to 55)
};

/**
 * An order (the hub writes it for the job; the client's lodge derives it from its scratch copy), the job's text
 * format ("ssx3shop 1" first, then a line each, any order; unknown keys refused):
 *   base <hex64>                   the career it was made on (the job refuses another)
 *   character <c>                  the record shopped for (0-9: the session's rider)
 *   attribute <a> <n>              n points of attribute a (eBEAttributes 0-6, tBEStatDB's order), 1-50
 *   buy <id>                       an item bought from the lodge's store (in the order bought)
 *   worn <id> <id> ...             the gear worn afterwards, the whole set (absent: unchanged)
 *   station <loc>                  the lodge (17-21: where the session parked; the record's last hub must be it)
 *   buyuber <g> <v>                round K7: uber variant v of uber grab g (0-5: L2, L1, R1, R2, L2 + L1, R1 + R2)
 *                                  bought at the lodge (the uber-trick screen's buy: offered, for sale, its price)
 *   uber <g> <v>                   round K7: uber grab g's chosen second-tier variant (owned, or unchanged)
 *   cheat <c>                      round K7: the rider's chosen cheat character (0 none, or one it owns: 10-33)
 * An order with no attribute, buy or buyuber line is an equip order (round K7: Customize on the online record): no
 * station and none of the lodge's checks; worn, uber and cheat only change what the record already owns.
 */
typedef struct PcCtmOrder {
    unsigned char base[kPcCtmHashBytes];
    int character;
    int points[7];
    int numBuy;
    int buy[kPcCtmShopBuyMax];
    int wornSet;                    ///< a worn line was given
    int numWorn;
    int worn[kPcCtmShopWornMax];
    int station;                    ///< the lodge's location (the hub's: where the session parked; -1: not given)
    int numBuyUber;                 ///< round K7: uber tricks bought (grab, variant)
    int buyUber[6 * 16][2];
    int uberSet[6];                 ///< round K7: an uber line for grab g was given
    int uber[6];
    int cheatSet;                   ///< round K7: a cheat line was given
    int cheat;
} PcCtmOrder;

/** Round K7: an order that buys nothing (no attribute, buy or buyuber line): an equip order, no lodge. */
int PcCtmOrderEquipOnly(const PcCtmOrder* o);
/** Round K7: the kGrabDB index of uber grab @p g (0-5), -1 when out of range. */
int PcCtmUberGrab(int g);
/** Round K7: record @p record (a cBECharProfileDB's bytes) owns cheat character @p c (cBERewardInterface's rule). */
int PcCtmCheatOwned(const void* record, int c);

/** Parses order text @p text into @p o. @return 1, or 0 with @p err set */
int PcCtmOrderParse(const char* text, PcCtmOrder* o, char* err, int errSize);

/**
 * Round K6, the hub's shop job (CTM3_TECH.md 5.5): with SSX3_CTM_SHOP=ORDER, at the boot's profile copy (pc/net/race.cpp
 * PinBootProfiles: the back end's tables are loaded, no course), the order's base career (SSX3_CAREER_DIR/<hex>.ssx3car)
 * is pinned into profile 0 as a segment pins it, then each step goes through the game's own functions behind the store
 * screen's checks (PcCtmShopApply), and the result is written to SSX3_CAREER_OUT/shop-<hex12>.ssx3car (a career file
 * of kind kPcCtmKindShop, its base the order's). Logs "[ctm] shop ok base B hash H file F ..." and exits 0, or "[ctm]
 * shop refused: <why>" and exits 4 (nothing written). Nothing without the variable.
 * @param profile0 the boot's profile 0 (ten records as copied)
 */
void PcCtmShopJob(const unsigned char* profile0);

/**
 * Applies order @p o to profile 0's record of o->character (pinned), the whole order or nothing: the attributes
 * through cBEEconInterface::buyAttribute (which checks money and the cap itself), each item through
 * cBEBoltInterface::buyBolt behind the store screen's checks (cFEStateCharEquip::buildItemList's list test: the
 * character's item, a named item for sale, the lodge's store by the record's last hub, not owned; onWidgetEvent's
 * price test), the worn set through cBEBoltInterface::trySetBoltVisible (the equip screen's own call; owned items only,
 * the polygon budget). On a refusal the record is put back as it was. @return 1, or 0 with @p why set
 */
int PcCtmShopApply(const PcCtmOrder* o, char* why, int whySize);

/** The lodge's store (1-3) for last hub @p lastHub, as cFEStateCharEquip's constructor picks it. */
int PcCtmShopStore(int lastHub);
/** Round K15 (a test's): the first item for sale at record @p r's lodge that its money buys, or -1. */
int PcCtmShopFirst(struct cBECharProfileDB* r, int c);

#ifdef __cplusplus
}
#endif

#endif /* PC_CTM_SHOP_H */
