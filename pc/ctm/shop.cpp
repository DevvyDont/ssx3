// pc/ctm/shop.cpp: online Conquer the Mountain, the lodge's shop job (round K6, 2026-12-21; docs/online/CTM3_TECH.md
// 5.5, 11). Host build only; nothing runs without SSX3_CTM_SHOP (the hub's job) or a caller (the client's lodge test).
//
// The lodge is between segments (CTM3_TECH.md 5.5): the client opens the game's own lodge screens on a scratch copy of
// the online record and sends what changed as an order (pc/hub/hublodge.cpp); the hub (tools/online/hub_stub.py, its
// orders call) runs the release's server binary as this job: the boot to the back end's tables (the bolt database and
// the prices, loaded at boot from the disc; no course), the order's base career pinned into profile 0 as a segment
// pins it, then each step through the game's own functions. Those check little (K0): cBEEconInterface::buyAttribute
// refuses short money and the cap itself, but cBEBoltInterface::buyBolt checks nothing (reduceMoney goes below 0; an
// id with no slot in the record is a null write): the store screen does, cFEStateCharEquip::buildItemList (what is
// for sale: the character's named items, the lodge's store by the record's last hub, not owned) and onWidgetEvent (the
// price covered). So the job re-applies those before each buyBolt, plus the store's peak (its pass). The worn set goes
// through cBEBoltInterface::trySetBoltVisible, the equip screen's own call, then its storeVisibleFlags; owned items
// only and the equip screen's polygon budget. The whole order or nothing: a refusal writes no file.
// Round K18: the career is the account's (record.h): the order pays from its one wallet, and what it bought is the
// ordering rider's own.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "be/beintbagt.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beintbolt.h"
#include "be/beintecon.h"
#include "be/beintnewrace.h"

#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"
#include "ctm.h"
#include "record.h"
#include "shop.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" unsigned long strtoul(const char* s, char** end, int base);
extern "C" long strtol(const char* s, char** end, int base);
extern "C" void exit(int code) __attribute__((noreturn));
extern "C" void* malloc(unsigned int n);
extern "C" void free(void* p);
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]
extern int kBolt_Num;                                   // be/belibrary: the bolt ids' count (the bolt maps' size)
extern int cFEStateCharEquip_polyLimit;                 // fe: the equip screen's polygon budget
extern tBEStatDB cBEStatInterface_currentStat[][10];    // be/beintplayer: the working attributes (buyAttribute's
                                                        // discard refreshes them)
extern "C" int PcCtmPinRecords(int p, const PcCtmCareer* c, char* err, int errSize);   // pc/ctm/ctm.cpp

namespace {

enum {
    kBoltInterface = 9,             ///< cBE_getInterface's bolt interface (the equip screen's)
    kEconInterface = 11,            ///< ... the economy interface (the attribute screen's)
    kItemFlag = 4,                  ///< tBEBoltDef::flags: an item (the store and inventory lists take only these)
    kCategoryFlag = 0x20,           ///< ... a category
    kOwned = 2,                     ///< tBEProfileBolt::flags: bought (cBECharProfileDB::setBoltBought)
    kWorn = 4,                      ///< ... worn (saved; storeVisibleFlags copies 0x10 into it)
    kShown = 0x10,                  ///< ... the working "visible" copy (trySetBoltVisible)
    kOrderMax = 16384,              ///< an order file's bytes
    kWornPasses = 3                 ///< the worn set's passes (equipping one item may take another off)
};

/** Record @p r's entry of item @p id (0: none: not this character's). */
tBEProfileBolt* Entry(cBECharProfileDB* r, int id)
{
    if (id < 0 || id >= kBolt_Num || !r->mpBoltsMap)
        return 0;
    const short k = r->mpBoltsMap[id];
    return k >= 0 && k < r->mNumBolts && k < 525 ? &r->mBolts[k] : 0;
}

/** Character @p c's definition of item @p id (0: none). */
const tBEBoltDef* Def(int c, int id)
{
    const int i = cBELibrary_boltDB.findBoltIndex(c, id);
    if (i < 0)
        return 0;
    const tBEBoltDef* d = &cBELibrary_boltDB.mpCharBolts[i];
    return d->id == id && d->charID == c ? d : 0;
}

int Points(const cBECharProfileDB* r)
{
    const tBEStatDB& v = r->statDB;
    return v.cSpeed + v.cAccel + v.cTrick + v.cEdging + v.cSpin + v.cToughness + v.cStability;
}

/** Record @p r's worn set (flag 4) has exactly the @p n ids of @p ids. */
bool WornIs(cBECharProfileDB* r, const int* ids, int n)
{
    int worn = 0;
    for (int b = 0; b < r->mNumBolts && b < 525; b++)
        if (r->mBolts[b].flags & kWorn) {
            bool in = false;
            for (int i = 0; i < n && !in; i++)
                in = ids[i] == r->mBolts[b].id;
            if (!in)
                return false;
            worn++;
        }
    return worn == n;
}

/** Appends printf output to @p why (a refusal's reason). @return 0 */
int Refuse(char* why, int size, const char* fmt, ...) __attribute__((format(printf, 3, 4)));
int Refuse(char* why, int size, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(why, (size_t)size, fmt, ap);
    va_end(ap);
    return 0;
}

/** SSX3_CTM_SHOP_LIST=1 (a test's log, local only): the lodge's store for character @p c of record @p r. */
void ListStore(cBECharProfileDB* r, int c, int store)
{
    const int n = cBELibrary_boltDB.getNumCharBolts(c);
    const tBEBoltDef* d = cBELibrary_boltDB.getCharBolts(c);
    int listed = 0;
    // round K18b: the items only a medal gives (cBERewardInterface's picks: flags 0x100 / 0x200 / 0x400 the peaks'
    // event medals, 0x800 the rivals' and the peak runs'), how many of each, owned, and also for sale somewhere
    int won[4] = {0}, had[4] = {0}, sold = 0;
    for (int i = 0; i < n; i++, d++) {
        tBEProfileBolt* e = Entry(r, d->id);
        for (int k = 0; k < 4; k++)
            if (d->flags & 0x100 << k) {
                won[k]++;
                had[k] += e && (e->flags & kOwned);
                sold += d->price > 0 && d->storeNum >= 1 && d->storeNum <= 3;
            }
        if (d->flags & kCategoryFlag)
            HostLog("ctm", "shop list: category bolt %d in %d: %.40s", d->id, d->categoryId, d->name ? d->name : "-");
        if (!(d->flags & kItemFlag) || (d->flags & kCategoryFlag) || !d->name || !e)
            continue;
        HostLog("ctm", "shop list: item %d category %d store %d price $%d points %d%s%s: %s (%s)", d->id, d->categoryId,
                d->storeNum, d->price > 0 ? d->price * 10 : d->price, d->equipPoints, e->flags & kOwned ? " owned" : "",
                e->flags & kWorn ? " worn" : "", d->name, d->pictureName ? d->pictureName : "-");
        listed += d->storeNum == store && !(e->flags & kOwned);
    }
    HostLog("ctm", "shop list: %d items for sale in store %d", listed, store);
    HostLog("ctm", "shop list: character %d's items won with medals: Peak 1's events %d (%d owned), Peak 2's %d (%d), "
            "Peak 3's %d (%d), the rivals and peak runs %d (%d); %d of them also sold", c, won[0], had[0], won[1],
            had[1], won[2], had[2], won[3], had[3], sold);
}

/** Round K7: grab @p grab's entry in record @p r's trick choices (mTrickChoices: {first, second, for sale, offered}). */
unsigned char* Tricks(cBECharProfileDB* r, int grab)
{
    return (unsigned char*)r->mTrickChoices + grab * 6;
}

unsigned short Mask(const unsigned char* e, int at)
{
    return (unsigned short)(e[at] | e[at + 1] << 8);
}

} // namespace

extern "C" int PcCtmUberGrab(int g)
{
    static const int kGrab[6] = {kGrabButtons_L2, kGrabButtons_L1, kGrabButtons_R1, kGrabButtons_R2,
                                 kGrabButtons_L2L1, kGrabButtons_R1R2};
    return g >= 0 && g < 6 ? kGrab[g] : -1;
}

extern "C" int PcCtmCheatOwned(const void* record, int c)
{
    const cBECharProfileDB* r = (const cBECharProfileDB*)record;
    const int bit = c - 10;                     // (cBERewardInterface::isCheatCharOwned: isRewardOwned(bit - 10))
    return bit >= 0 && bit < 24 && (r->mRewards.bCheatChars[bit / 8] >> (bit % 8) & 1);
}

extern "C" int PcCtmOrderEquipOnly(const PcCtmOrder* o)
{
    for (int a = 0; a < 7; a++)
        if (o->points[a])
            return 0;
    return !o->numBuy && !o->numBuyUber;
}

extern "C" int PcCtmShopStore(int lastHub)
{
    switch (lastHub) {                          // (cFEStateCharEquip's constructor)
    case kLOCATION_HUB_C:
    case kLOCATION_HUB_D:
        return 2;
    case kLOCATION_HUB_E:
        return 3;
    default:
        return 1;
    }
}

/** Round K15 (the lodge's test steps): the first item for sale in this lodge's store that record @p r's money buys.
 *  @return its id, or -1 */
extern "C" int PcCtmShopFirst(struct cBECharProfileDB* r, int c)
{
    const int n = cBELibrary_boltDB.getNumCharBolts(c), store = PcCtmShopStore(r->locLastHub);
    const tBEBoltDef* d = cBELibrary_boltDB.getCharBolts(c);
    for (int i = 0; i < n; i++, d++) {
        const tBEProfileBolt* e = Entry(r, d->id);
        if ((d->flags & kItemFlag) && !(d->flags & kCategoryFlag) && d->name && e && !(e->flags & kOwned)
            && d->storeNum == store && d->price > 0 && d->price * 10 <= r->mMoney)
            return d->id;
    }
    return -1;
}

extern "C" int PcCtmOrderParse(const char* text, PcCtmOrder* o, char* err, int errSize)
{
    memset(o, 0, sizeof *o);
    o->character = -1;
    o->station = -1;
    int line = 0, haveBase = 0;
    for (const char* p = text; p && *p;) {
        const char* e = strchr(p, '\n');
        char buf[1024];
        int len = e ? (int)(e - p) : (int)strlen(p);
        if (len >= (int)sizeof buf)
            return Refuse(err, errSize, "line %d: too long", line + 1);
        memcpy(buf, p, (size_t)len);
        buf[len] = 0;
        if (len && buf[len - 1] == '\r')
            buf[--len] = 0;
        p = e ? e + 1 : 0;
        line++;
        if (!len)
            continue;
        char key[16];
        int at = 0;
        if (sscanf(buf, "%15s %n", key, &at) != 1)
            return Refuse(err, errSize, "line %d: no key", line);
        const char* v = buf + at;
        if (line == 1) {
            if (strcmp(key, "ssx3shop") || strcmp(v, "1"))
                return Refuse(err, errSize, "not an order (\"ssx3shop 1\" first)");
            continue;
        }
        char* end = 0;
        if (!strcmp(key, "base")) {
            if (!PcCtmUnhex(v, o->base) || strlen(v) != 64)
                return Refuse(err, errSize, "line %d: base: 64 hex digits", line);
            haveBase = 1;
        } else if (!strcmp(key, "character")) {
            long c = strtol(v, &end, 10);
            if (end == v || *end || c < 0 || c >= kPcCtmRecords)
                return Refuse(err, errSize, "line %d: character 0-9", line);
            o->character = (int)c;
        } else if (!strcmp(key, "station")) {
            long l = strtol(v, &end, 10);
            if (end == v || *end || l < kLOCATION_HUB_A || l > kLOCATION_HUB_E)
                return Refuse(err, errSize, "line %d: station %d-%d", line, kLOCATION_HUB_A, kLOCATION_HUB_E);
            o->station = (int)l;
        } else if (!strcmp(key, "attribute")) {
            long a = strtol(v, &end, 10), n = end ? strtol(end, &end, 10) : -1;
            if (!end || *end || a < 0 || a > 6 || n < 1 || n > kPcCtmShopPointsMax || o->points[a])
                return Refuse(err, errSize, "line %d: attribute <0-6> <1-%d>, once each", line, kPcCtmShopPointsMax);
            o->points[a] = (int)n;
        } else if (!strcmp(key, "buy")) {
            long id = strtol(v, &end, 10);
            if (end == v || *end || id < 0 || id > 65535 || o->numBuy >= kPcCtmShopBuyMax)
                return Refuse(err, errSize, "line %d: buy <id> (at most %d)", line, kPcCtmShopBuyMax);
            o->buy[o->numBuy++] = (int)id;
        } else if (!strcmp(key, "uber") || !strcmp(key, "buyuber")) {      // round K7
            long g = strtol(v, &end, 10), u = end ? strtol(end, &end, 10) : -1;
            const bool buy = key[0] == 'b';
            if (!end || *end || g < 0 || g > 5 || u < 0 || u > 15 || (!buy && o->uberSet[g])
                || (buy && o->numBuyUber >= (int)(sizeof o->buyUber / sizeof o->buyUber[0])))
                return Refuse(err, errSize, "line %d: %s <0-5> <0-15>%s", line, key, buy ? "" : ", once each");
            if (buy) {
                o->buyUber[o->numBuyUber][0] = (int)g;
                o->buyUber[o->numBuyUber++][1] = (int)u;
            } else {
                o->uberSet[g] = 1;
                o->uber[g] = (int)u;
            }
        } else if (!strcmp(key, "cheat")) {                                 // round K7
            long c = strtol(v, &end, 10);
            if (end == v || *end || o->cheatSet || !(c == 0 || (c >= 10 && c < 34)))
                return Refuse(err, errSize, "line %d: cheat 0 or 10-33, once", line);
            o->cheatSet = 1;
            o->cheat = (int)c;
        } else if (!strcmp(key, "worn")) {
            if (o->wornSet)
                return Refuse(err, errSize, "line %d: one worn line", line);
            o->wornSet = 1;
            for (const char* q = v; *q;) {
                long id = strtol(q, &end, 10);
                if (end == q || id < 0 || id > 65535 || o->numWorn >= kPcCtmShopWornMax)
                    return Refuse(err, errSize, "line %d: worn <id> ... (at most %d)", line, kPcCtmShopWornMax);
                for (int i = 0; i < o->numWorn; i++)
                    if (o->worn[i] == id)
                        return Refuse(err, errSize, "line %d: item %ld worn twice", line, id);
                o->worn[o->numWorn++] = (int)id;
                q = end;
                while (*q == ' ')
                    q++;
            }
        } else {
            return Refuse(err, errSize, "line %d: unknown key %s", line, key);
        }
    }
    if (line < 1)
        return Refuse(err, errSize, "empty");
    if (!haveBase || o->character < 0)
        return Refuse(err, errSize, "base and character are needed");
    return 1;
}

extern "C" int PcCtmShopApply(const PcCtmOrder* o, char* why, int whySize)
{
    const int c = o->character;
    cBECharProfileDB* r = &cBELibrary_profileLib[0][c];
    cBEEconInterface* econ = (cBEEconInterface*)cBE_getInterface_Fv(cBE_getBE(), kEconInterface);
    cBEBoltInterface* bolts = (cBEBoltInterface*)cBE_getInterface_Fv(cBE_getBE(), kBoltInterface);
    if (!econ || !bolts || c < 0 || c >= kPcCtmRecords || r->mCharacterID != c)
        return Refuse(why, whySize, "no back end or no record for character %d", c);
    // (put back on a refusal; bytes: a cBECharProfileDB object would free the record's bolt map at exit)
    static unsigned char sBefore[kPcCtmRecordBytes] __attribute__((aligned(16)));
    static tBEStatDB sStats[3][10];
    memcpy(sBefore, r, sizeof sBefore);
    memcpy(sStats, cBEStatInterface_currentStat, sizeof sStats);
    int ok = 1;
    const int store = PcCtmShopStore(r->locLastHub);
    const bool lodge = !PcCtmOrderEquipOnly(o) || o->station >= 0;    // round K7: an equip order needs no lodge
    // the lodge: a station's (the session parks at one; the hub checks that), its store and the store's peak
    if (!lodge)
        ;
    else if (r->locLastHub < kLOCATION_HUB_A || r->locLastHub > kLOCATION_HUB_E)
        ok = Refuse(why, whySize, "the rider's last station is location %d, no lodge", r->locLastHub);
    else if (o->station >= 0 && o->station != r->locLastHub)
        ok = Refuse(why, whySize, "the rider's last station is location %d, the order's lodge %d", r->locLastHub,
                    o->station);
    else if ((store == 2 && r->bPeak2Locked) || (store == 3 && r->bPeak3Locked))
        ok = Refuse(why, whySize, "the lodge's store %d is locked (its peak is locked for this rider)", store);
    // the attributes (the attribute screen's buyExperience: buyAttribute a point at a time; it checks the money and
    // the cap itself)
    for (int a = 0; ok && a < 7; a++)
        for (int k = 0; k < o->points[a] && ok; k++)
            if (!econ->buyAttribute(0, c, (unsigned int)a)) {
                const signed char* lv = &r->statDB.cSpeed + a;
                ok = Refuse(why, whySize, "attribute %d's point %d of %d: %s (points %d, $%d)", a, k + 1,
                            o->points[a], *lv >= kAttribPointsMax ? "at the maximum" : "too little money", *lv,
                            r->mMoney);
            }
    // the items (the store screen's list test and price test, then its buySelectedItem: buyBolt)
    for (int i = 0; ok && i < o->numBuy; i++) {
        const int id = o->buy[i];
        tBEProfileBolt* e = Entry(r, id);
        const tBEBoltDef* d = e ? Def(c, id) : 0;
        if (!e || !d)
            ok = Refuse(why, whySize, "item %d: not this rider's gear", id);
        else if (!(d->flags & kItemFlag) || (d->flags & kCategoryFlag) || !d->name)
            ok = Refuse(why, whySize, "item %d: not for sale", id);
        else if (d->storeNum != store)
            ok = Refuse(why, whySize, "item %d: sold in store %d, not this lodge's (store %d)", id, d->storeNum, store);
        else if (e->flags & kOwned)
            ok = Refuse(why, whySize, "item %d: owned already", id);
        else {
            const int cost = d->price > 0 ? d->price * 10 : d->price;
            if (cost < 0)
                ok = Refuse(why, whySize, "item %d: not for sale (price %d)", id, cost);
            else if (r->mMoney < cost)
                ok = Refuse(why, whySize, "item %d: $%d, too little money ($%d)", id, cost, r->mMoney);
            else
                bolts->buyBolt(0, c, id, 1);
        }
    }
    // round K7: uber tricks bought (the uber-trick screen's buy, cFEStateUberTrick::onWidgetEvent / onPopupEvent: an
    // offered variant still for sale whose price the money covers; then reduceMoney and clearUberForSale with the
    // interface's submit: here on the record itself, the staged copy's source)
    for (int i = 0; ok && i < o->numBuyUber; i++) {
        const int g = o->buyUber[i][0], v = o->buyUber[i][1], grab = PcCtmUberGrab(g);
        unsigned char* e = Tricks(r, grab);
        if (v < 2 || v >= kGrabDB[grab].numUbers || !(Mask(e, 4) >> v & 1))
            ok = Refuse(why, whySize, "uber %d variant %d: not offered to this rider", g, v);
        else if (!(Mask(e, 2) >> v & 1))
            ok = Refuse(why, whySize, "uber %d variant %d: owned already", g, v);
        else if (r->mMoney < (int)kGrabDB[grab].ubers[v].cost)
            ok = Refuse(why, whySize, "uber %d variant %d: $%d, too little money ($%d)", g, v,
                        (int)kGrabDB[grab].ubers[v].cost, r->mMoney);
        else {
            econ->reduceMoney(0, c, (int)kGrabDB[grab].ubers[v].cost);
            const unsigned short m = (unsigned short)(Mask(e, 2) & ~(1 << v));
            e[2] = (unsigned char)m;
            e[3] = (unsigned char)(m >> 8);
        }
    }
    // round K7: the chosen uber tricks (the uber-trick screen's equip: an offered variant no longer for sale, through
    // setSuperUberVar and submit: the entry's second byte); the record's own choice may stay
    for (int g = 0; ok && g < 6; g++) {
        if (!o->uberSet[g])
            continue;
        const int grab = PcCtmUberGrab(g), v = o->uber[g];
        unsigned char* e = Tricks(r, grab);
        if (v == e[1])
            continue;
        if (v < 2 || v >= kGrabDB[grab].numUbers || !(Mask(e, 4) >> v & 1) || (Mask(e, 2) >> v & 1))
            ok = Refuse(why, whySize, "uber %d variant %d: not owned", g, v);
        else
            e[1] = (unsigned char)v;
    }
    // round K7: the chosen cheat character (Rider Details' cheat character list: the ones the record owns)
    if (ok && o->cheatSet && o->cheat && !PcCtmCheatOwned(r, o->cheat))
        ok = Refuse(why, whySize, "cheat character %d: not owned by this rider", o->cheat);
    // the worn set (the equip screen's toggleSelectedItem: trySetBoltVisible, then storeVisibleFlags)
    if (ok && o->wornSet) {
        for (int i = 0; ok && i < o->numWorn; i++) {
            tBEProfileBolt* e = Entry(r, o->worn[i]);
            if (!e || !Def(c, o->worn[i]))
                ok = Refuse(why, whySize, "worn item %d: not this rider's gear", o->worn[i]);
            else if (!(e->flags & kOwned))
                ok = Refuse(why, whySize, "worn item %d: not owned", o->worn[i]);
        }
        for (int pass = 0; ok && pass < kWornPasses && !WornIs(r, o->worn, o->numWorn); pass++) {
            for (int i = 0; i < o->numWorn; i++) {      // on first: an item may take another off its slot
                tBEProfileBolt* e = Entry(r, o->worn[i]);
                if (!(e->flags & kWorn) && bolts->trySetBoltVisible(0, c, o->worn[i], 1))
                    bolts->storeVisibleFlags(0, c);
            }
            for (int b = 0; b < r->mNumBolts && b < 525; b++) {
                if (!(r->mBolts[b].flags & kWorn))
                    continue;
                bool in = false;
                for (int i = 0; i < o->numWorn && !in; i++)
                    in = o->worn[i] == r->mBolts[b].id;
                if (!in && bolts->trySetBoltVisible(0, c, r->mBolts[b].id, 0))
                    bolts->storeVisibleFlags(0, c);
            }
        }
        if (ok && !WornIs(r, o->worn, o->numWorn))
            ok = Refuse(why, whySize, "the worn set breaks the game's equip rules");
        const int pts = ok ? bolts->getUsedEquipPoints(0, c) : 0;
        if (ok && pts > cFEStateCharEquip_polyLimit)
            ok = Refuse(why, whySize, "the worn set's points %d pass the budget %d", pts, cFEStateCharEquip_polyLimit);
    }
    if (!ok) {
        memcpy(r, sBefore, sizeof sBefore);
        memcpy(cBEStatInterface_currentStat, sStats, sizeof sStats);
    }
    return ok;
}

extern "C" void PcCtmShopJob(const unsigned char* profile0)
{
    const char* path = getenv("SSX3_CTM_SHOP");
    if (!path || !*path || !profile0)
        return;
    char why[300] = "", hex[65];
    unsigned char* text = 0;
    unsigned int n = 0;
    static PcCtmOrder sOrder;
    PcCtmCareer* c = (PcCtmCareer*)malloc(sizeof(PcCtmCareer));
    unsigned char* file = (unsigned char*)malloc(kPcCtmFileMax);
    int ok = c && file;
    if (!ok)
        snprintf(why, sizeof why, "out of memory");
    if (ok && (SaveFsReadAll(path, &text, &n) != 0 || n >= kOrderMax)) {
        snprintf(why, sizeof why, "the order %s does not read (%s)", path, n >= kOrderMax ? "too large" : SaveFsError());
        ok = 0;
    }
    if (ok) {
        char* t = (char*)malloc(n + 1);
        if (t) {
            memcpy(t, text, n);
            t[n] = 0;
        }
        ok = t && PcCtmOrderParse(t, &sOrder, why, sizeof why);
        free(t);
    }
    free(text);
    // the base career: its file, its hash, this disc's records (as a segment's pin)
    const char* dir = getenv("SSX3_CAREER_DIR");
    char cpath[kSaveFsPathMax + 80];
    PcCtmHex(sOrder.base, hex);
    snprintf(cpath, sizeof cpath, "%s" SAVEFS_SEP "%s.ssx3car", dir && *dir ? dir : SaveFsRoot(), hex);
    unsigned char* data = 0;
    if (ok && SaveFsReadAll(cpath, &data, &n) != 0) {
        snprintf(why, sizeof why, "no career file %s (%s)", cpath, SaveFsError());
        ok = 0;
    }
    PcCtmCommitInfo info;
    char err[256];
    if (ok && !PcCtmFileParse(data, n, c, &info, err, sizeof err)) {
        snprintf(why, sizeof why, "the career file %s: %s", cpath, err);
        ok = 0;
    }
    free(data);
    if (ok && memcmp(c->hash, sOrder.base, kPcCtmHashBytes)) {
        snprintf(why, sizeof why, "the career file %s holds another career", cpath);
        ok = 0;
    }
    if (ok && !PcCtmPinRecords(0, c, err, sizeof err)) {
        snprintf(why, sizeof why, "the career does not fit this disc's records (%s)", err);
        ok = 0;
    }
    const cBECharProfileDB* r = ok ? &cBELibrary_profileLib[0][sOrder.character] : 0;
    const int money0 = r ? r->mMoney : 0;
    const char* list = getenv("SSX3_CTM_SHOP_LIST");
    if (ok && list && *list == '1')
        ListStore(&cBELibrary_profileLib[0][sOrder.character], sOrder.character, PcCtmShopStore(r->locLastHub));
    if (ok)
        ok = PcCtmShopApply(&sOrder, why, sizeof why);
    if (!ok) {
        HostLog("ctm", "shop refused: %s", why);
        exit(4);
    }
    // the result: profile 0's records as a career (each +0x288 zero), the base's ext (round K7: with the chosen cheat
    // character in its "cheats": ten ids, 0 none)
    memcpy(c->records, cBELibrary_profileLib[0], sizeof c->records);
    for (int i = 0; i < kPcCtmRecords; i++)
        memset(c->records[i] + kPcCtmBoltsMapAt, 0, 4);
    PcCtmAccountShare(c, sOrder.character);     // round K18: the account's one wallet: what is left, in every record
    if (sOrder.cheatSet) {
        int ids[kPcCtmRecords] = {0}, len = 0;
        const char* had = PcCtmExtGet(c, "cheats", &len);
        char buf[96];
        if (had && len < (int)sizeof buf) {
            memcpy(buf, had, (size_t)len);
            buf[len] = 0;
            int k = 0;
            for (char* q = buf; k < kPcCtmRecords && *q; k++) {
                char* e = 0;
                long id = strtol(q, &e, 10);
                if (e == q)
                    break;
                ids[k] = id >= 10 && id < 34 ? (int)id : 0;
                q = e;
            }
        }
        ids[sOrder.character] = sOrder.cheat;
        int n = 0;
        for (int k = 0; k < kPcCtmRecords; k++)
            n += snprintf(buf + n, sizeof buf - (size_t)n, "%s%d", k ? " " : "", ids[k]);
        if (!PcCtmExtSet(c, "cheats", buf)) {
            HostLog("ctm", "shop refused: the career's ext is full");
            exit(4);
        }
    }
    PcCtmCareerHash(c);
    PcCtmCommitInfo out;
    memset(&out, 0, sizeof out);
    out.kind = kPcCtmKindShop;
    out.seq = 1;
    out.tick = -1;
    out.slot = -1;
    out.character = sOrder.character;
    memcpy(out.base, sOrder.base, kPcCtmHashBytes);
    const unsigned int size = PcCtmFileBuild(c, &out, file);
    const char* od = getenv("SSX3_CAREER_OUT");
    char opath[kSaveFsPathMax + 80], hash[65];
    PcCtmHex(c->hash, hash);
    snprintf(opath, sizeof opath, "%s" SAVEFS_SEP "shop-%.12s.ssx3car", od && *od ? od : SaveFsRoot(), hash);
    if (SaveFsWriteAtomic(opath, file, size) != 0) {
        HostLog("ctm", "shop refused: the result %s could not be written (%s)", opath, SaveFsError());
        exit(4);
    }
    int bought = sOrder.numBuy, pts = 0;
    for (int a = 0; a < 7; a++)
        pts += sOrder.points[a];
    // the hub's line (tools/online/ssx3hub/career.py reads it): the fields first, then the summary
    int ubers = 0;
    for (int g = 0; g < 6; g++)
        ubers += sOrder.uberSet[g];
    HostLog("ctm", "shop ok base %s hash %s file %s character %d; money $%d (%+d), attribute points %d (+%d), items "
            "bought %d, worn %s, uber tricks bought %d, chosen %s, cheat %s%s", hex, hash, opath, sOrder.character,
            r->mMoney, r->mMoney - money0, Points(r), pts, bought, sOrder.wornSet ? "set" : "unchanged",
            sOrder.numBuyUber, ubers ? "set" : "unchanged", sOrder.cheatSet ? "set" : "unchanged",
            PcCtmOrderEquipOnly(&sOrder) ? " (an equip order)" : "");
    exit(0);
}
