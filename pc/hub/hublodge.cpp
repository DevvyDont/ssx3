// pc/hub/hublodge.cpp: online Conquer the Mountain's lodge in the client (round K6, 2026-12-21; docs/online/HUB.md
// 75, CTM3_TECH.md 5.5). Host build only.
//
// A session parked at a lodge's door (the world scripts' UserSelect 4) offers "Enter the lodge" on the career page.
// The lodge is the game's own (cFEStateLodge, "28lodge": Equip Gear, Buy Gear, Buy Attributes and their screens), run
// on a scratch copy of the online record: player 1's offline profile (profile 0's ten records and the working
// attributes) is put aside byte for byte, the career's records are pinned in its place (PcCtmPinRecords, as a
// segment pins them) and player 1 rides the session's rider. Leaving (hook ctm_lodge on the lodge's options): Return
// to Game sends what changed as an order (POST /v1/career/orders: the attribute points bought, the items newly
// owned, the worn set when it changed), Quit sends nothing; both put the offline profile back exactly and return to
// the career page. The client never uploads a record: the hub's shop job re-applies the order on the stored career
// behind the store's rules (pc/ctm/shop.cpp) or refuses it whole. Rider Details, Music and Save Game are hidden here
// (hook ctm_lodge_item): the first two come with later rounds, and a save must never write the online record to the
// card.
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "hub.h"
#include "hubpage.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beinterface.h"
#include "be/beintbolt.h"
#include "fe/fecustom.h"
#include "fe/fereal.h"
#include "fe/feridermanager.h"
#include "fe/festatelodge.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"
#include "../ctm/ctm.h"
#include "../ctm/record.h"
#include "../ctm/shop.h"
#include "../../host/plat/hostlog.h"

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewPlayerInterface_setPlayerCtrlID(void* iface, int rider, int idx);
extern "C" void cBENewPlayerInterface_setPlayerCharID(void* iface, int rider, int id);
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");
extern "C" int cBENewPlayerInterface_getPlayerCtrlID(void* iface, int rider);
extern "C" signed char cBENewPlayerInterface_getPlayerCheatCharID(void* iface, int rider);
extern "C" void cBENewPlayerInterface_setPlayerCheatCharID(void* iface, int rider, int id);
extern "C" void cFERiderManager_setHumanCharacter(void* self, int idx, int a2, int a3);
extern "C" void cFECustom_setPlayerCtrlMask(void* self, int rider, unsigned char mask);
extern "C" unsigned char cFECustom_getPlayerCtrlMask(void* self, int a1);
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern cBECharProfileDB cBELibrary_profileLib[][10];
extern tBEStatDB cBEStatInterface_currentStat[][10];
extern int gInLodge;                        // main: the lodge's screens go back to the lodge while set
const PcCtmCareer* PcHubCtmCareerCached(const char* hash);     // pc/hub/hubctm.cpp

namespace {

enum {
    kOwned = 2,                 ///< tBEProfileBolt::flags: bought
    kWorn = 4,                  ///< ... worn (saved)
    kTestFrames = 90,           ///< SSX3_CTM_LODGE_TEST: the frames before its steps (the lodge's screen is up)
    kRecords = 10
};

struct Lodge {
    bool on;
    cUIEngine* engine;
    int character;
    char base[65];                          ///< the career the lodge opened on
    int stationLocation;
    int character0, ctrl0, cheat0;          ///< player 1 before
    unsigned char mask0;
    int inLodge0;
    /** The career's record as pinned (the order's "before"). Bytes, like the records put aside below: a
     *  cBECharProfileDB object here would free the live record's bolt map at exit (~cBECharProfileDB). */
    unsigned char start[kPcCtmRecordBytes] __attribute__((aligned(16)));
    int frames;
    int opens;                              ///< lodges opened in this process (SSX3_HUB_TEST's ctm:lodge)
    int sent;                               ///< the last order's request id (0: none)
    bool testAsked, testOpen;
    int testWant;
} gL;

unsigned char gSaved[kRecords][kPcCtmRecordBytes] __attribute__((aligned(16)));    ///< player 1's offline profile
                                                                                    ///< while the lodge is up
tBEStatDB gSavedStats[3][10];

void* NewPlayer() { return cBE_getInterface_Fv(cBE_getBE(), 1); }

const tBEBoltDef* Def(int c, int id)
{
    const int i = cBELibrary_boltDB.findBoltIndex(c, id);
    return i >= 0 ? &cBELibrary_boltDB.mpCharBolts[i] : 0;
}

/** Puts player 1's offline profile and choices back (byte for byte) and leaves the lodge's flags. */
void Restore()
{
    memcpy(cBELibrary_profileLib[0], gSaved, sizeof gSaved);
    memcpy(cBEStatInterface_currentStat, gSavedStats, sizeof gSavedStats);
    void* np = NewPlayer();
    cBENewPlayerInterface_setPlayerCtrlID(np, 0, gL.ctrl0);
    cBENewPlayerInterface_setPlayerCharID(np, 0, gL.character0);
    cBENewPlayerInterface_setPlayerCheatCharID(np, 0, gL.cheat0);
    cFECustom_setPlayerCtrlMask(gL.engine->mpCustom, 0, gL.mask0);
    gInLodge = gL.inLodge0;
    gL.on = false;
    const bool same = !memcmp(cBELibrary_profileLib[0], gSaved, sizeof gSaved)
                      && !memcmp(cBEStatInterface_currentStat, gSavedStats, sizeof gSavedStats);
    HostLog("hub", "lodge: the offline profile put back (%s)", same ? "byte for byte" : "DIFFERS");
}

/**
 * The order: what the scratch record @p now gained over the career's @p was (attribute points; items newly owned,
 * those a bought item brings along left out: the job's buyBolt brings them too; the worn set when it changed) as
 * the orders call's JSON into @p out, with @p extra (SSX3_CTM_LODGE_FORGE's test lines) added unapplied.
 * @return 1 when something was ordered, 0 nothing, -1 a change no lodge screen makes (nothing sent)
 */
/** Appends to @p out (@p size bytes) at @p *k; past the end, @p *k keeps counting and nothing more is written (the
 *  caller checks *k >= size). */
void Put(char* out, int size, int* k, const char* fmt, ...)
{
    va_list ap;
    const int at = *k < size ? *k : size - 1;
    va_start(ap, fmt);
    const int n = vsnprintf(out + at, (unsigned int)(size - at), fmt, ap);
    va_end(ap);
    *k += n > 0 ? n : 0;
}

int OrderJson(const cBECharProfileDB* was, const cBECharProfileDB* now, int c, const char* extra, char* out, int size)
{
    const signed char* a0 = &was->statDB.cSpeed;
    const signed char* a1 = &now->statDB.cSpeed;
    int k = 0;
    Put(out, size, &k, "{\"character\":%d,\"base\":\"%s\",\"attributes\":[", c, gL.base);
    int any = 0;
    for (int i = 0; i < 7; i++) {
        int d = a1[i] - a0[i];
        if (d < 0)
            return HostLog("hub", "lodge: attribute %d went down (%d): no order", i, d), -1;
        int f = 0;                          // (SSX3_CTM_LODGE_FORGE: fattr:A:N)
        char key[24];
        snprintf(key, sizeof key, "fattr:%d:", i);
        const char* q = extra ? strstr(extra, key) : 0;
        if (q)
            f = atoi(q + strlen(key));
        any |= d + f;
        Put(out, size, &k, "%s%d", i ? "," : "", d + f);
    }
    Put(out, size, &k, "],\"buy\":[");
    int nb = 0;
    for (int b = 0; b < now->mNumBolts && b < 525; b++) {
        const tBEProfileBolt& e = now->mBolts[b];
        if (!(e.flags & kOwned) || (was->mBolts[b].flags & kOwned))
            continue;
        const tBEBoltDef* d = Def(c, e.id);
        if (d && d->price < 0)              // (brought along by the item it belongs to)
            continue;
        Put(out, size, &k, "%s%d", nb++ ? "," : "", e.id);
    }
    for (const char* q = extra; q && (q = strstr(q, "fbuy:")) != 0; q += 5)
        Put(out, size, &k, "%s%d", nb++ ? "," : "", atoi(q + 5));
    Put(out, size, &k, "]");
    bool wornChanged = false;
    for (int b = 0; b < now->mNumBolts && b < 525; b++)
        wornChanged |= (now->mBolts[b].flags & kWorn) != (was->mBolts[b].flags & kWorn);
    if (wornChanged) {
        Put(out, size, &k, ",\"worn\":[");
        int nw = 0;
        for (int b = 0; b < now->mNumBolts && b < 525; b++)
            if (now->mBolts[b].flags & kWorn)
                Put(out, size, &k, "%s%d", nw++ ? "," : "", now->mBolts[b].id);
        Put(out, size, &k, "]");
    }
    Put(out, size, &k, "}");
    if (k >= size)
        return HostLog("hub", "lodge: the order is too large (%d bytes): no order", k), -1;
    return any || nb || wornChanged ? 1 : 0;
}

/** Leaves the lodge: @p send the order (Return to Game) or not (Quit); the career page next. */
void Leave(bool send)
{
    static char json[kPcHubOrderMax];      // (the request's own size: a larger order is refused here)
    const cBECharProfileDB* now = &cBELibrary_profileLib[0][gL.character];
    const char* forge = getenv("SSX3_CTM_LODGE_FORGE");
    int o = send ? OrderJson((const cBECharProfileDB*)gL.start, now, gL.character, forge, json, sizeof json) : 0;
    cUIEngine* engine = gL.engine;
    Restore();
    PcHubSetBusy(false);
    if (o > 0) {
        gL.sent = PcHubCtmOrder(json);
        HostLog("hub", "lodge: order sent (request %d, %d bytes)", gL.sent, (int)strlen(json));
        if (getenv("SSX3_CTM_LODGE_TEST"))  // (a test's log: ids and counts only)
            HostLog("hub", "lodge: order %s", json);
    } else {
        HostLog("hub", "lodge: %s", !send ? "left (Quit): nothing ordered" : o < 0 ? "left: no order (see above)"
                                                                               : "left: nothing bought");
    }
    engine->mStateStack.push(PcHubNewCareer(engine));
}

/**
 * SSX3_CTM_LODGE_TEST (a test): steps on the scratch record through the game's own calls behind the store's checks
 * (PcCtmShopApply, as the job applies them): "attr:A:N" N points of attribute A, "buy:ID", "wear:ID" (put on as the
 * equip screen does: what it replaces comes off), then Return to Game ("quit": Quit instead). Comma separated.
 */
void TestSteps(const char* t)
{
    static PcCtmOrder o;
    memset(&o, 0, sizeof o);
    o.character = gL.character;
    o.station = -1;
    bool quit = false;
    int wears[8], wear = 0;
    const cBECharProfileDB* r = &cBELibrary_profileLib[0][gL.character];
    for (const char* q = t; q && *q;) {
        int a = 0, n = 0;
        if (sscanf(q, "attr:%d:%d", &a, &n) == 2 && a >= 0 && a < 7 && n > 0)
            o.points[a] += n;
        else if (!strncmp(q, "buy:", 4) && o.numBuy < kPcCtmShopBuyMax)
            o.buy[o.numBuy++] = atoi(q + 4);
        else if (!strncmp(q, "wear:", 5) && wear < 8)
            wears[wear++] = atoi(q + 5);
        else if (!strncmp(q, "quit", 4))
            quit = true;
        q = strchr(q, ',');
        q = q ? q + 1 : 0;
    }
    char why[300] = "";
    const int money0 = r->mMoney;
    int ok = PcCtmShopApply(&o, why, sizeof why);
    // wear: the equip screen's own toggle (toggleSelectedItem: trySetBoltVisible, then storeVisibleFlags); the game's
    // rules take off what the item replaces
    cBEBoltInterface* bolts = (cBEBoltInterface*)cBE_getInterface_Fv(cBE_getBE(), 9);
    for (int i = 0; ok && i < wear; i++) {
        ok = bolts->trySetBoltVisible(0, gL.character, wears[i], 1) != 0;
        if (ok)
            bolts->storeVisibleFlags(0, gL.character);
        else
            snprintf(why, sizeof why, "item %d does not go on (the equip rules)", wears[i]);
    }
    HostLog("hub", "lodge: test steps \"%s\": %s%s (money $%d -> $%d)", t, ok ? "applied" : "refused: ", ok ? "" : why,
            money0, r->mMoney);
    Leave(!quit);
}

} // namespace

cUIState* PcHubLodgeOpen(cUIEngine* engine, char* why, int whySize)
{
    const PcHubCtm& s = PcHubGetCtm();
    char err[200];
    if (gL.on)
        return snprintf(why, whySize, "The lodge is open."), (cUIState*)0;
    if (!s.known || s.state != kPcHubCtmParked || s.stationLocation < 0 || s.stationArg != 4)
        return snprintf(why, whySize, "The lodge opens at a lodge's door."), (cUIState*)0;
    const PcCtmCareer* c = PcHubCtmCareerCached(s.career);
    if (!c)
        return snprintf(why, whySize, "Your career is still loading."), (cUIState*)0;
    memcpy(gSaved, cBELibrary_profileLib[0], sizeof gSaved);
    memcpy(gSavedStats, cBEStatInterface_currentStat, sizeof gSavedStats);
    if (!PcCtmPinRecords(0, c, err, sizeof err)) {
        memcpy(cBELibrary_profileLib[0], gSaved, sizeof gSaved);
        HostLog("hub", "lodge: the career does not fit this game's records (%s)", err);
        return snprintf(why, whySize, "Your career doesn't fit this game's records."), (cUIState*)0;
    }
    gL.on = true;
    gL.engine = engine;
    gL.character = s.character;
    snprintf(gL.base, sizeof gL.base, "%s", s.career);
    gL.stationLocation = s.stationLocation;
    memcpy(gL.start, &cBELibrary_profileLib[0][s.character], sizeof gL.start);
    void* np = NewPlayer();
    gL.character0 = cBENewPlayerInterface_getPlayerCharID(np, 0);
    gL.ctrl0 = cBENewPlayerInterface_getPlayerCtrlID(np, 0);
    gL.cheat0 = cBENewPlayerInterface_getPlayerCheatCharID(np, 0);
    gL.mask0 = cFECustom_getPlayerCtrlMask(engine->mpCustom, 0);
    gL.inLodge0 = gInLodge;
    gL.frames = 0;
    gL.opens++;
    // the lodge's screens read player 1: the session's rider, its pads (as Setup Character's opener)
    cFECustom_setPlayerCtrlMask(engine->mpCustom, 0, gL.mask0 ? gL.mask0 : (unsigned char)1);
    cBENewPlayerInterface_setPlayerCtrlID(np, 0, 0);
    cBENewPlayerInterface_setPlayerCharID(np, 0, s.character);
    cBENewPlayerInterface_setPlayerCheatCharID(np, 0, 0);
    cFERiderManager_setHumanCharacter(&SSXApp->RealFE->mRiderManager, 0, s.character, 0);
    gInLodge = 1;
    const cBECharProfileDB& r = cBELibrary_profileLib[0][s.character];
    HostLog("hub", "lodge: open for %s at location %d on career %.12s (money $%d, last station %d)",
            PcHubCharacterName(s.character), s.stationLocation, s.career, r.mMoney, r.locLastHub);
    PcHubSetBusy(true);
    return new ("cFEStateLodge", 0, 0) cFEStateLodge(engine);
}

int PcHubLodgeOn(void) { return gL.on; }

int PcHubLodgeTestOpen(void)
{
    if (!gL.testAsked) {
        gL.testAsked = true;
        gL.testWant = gL.opens + 1;
        gL.testOpen = true;
    }
    if (gL.opens >= gL.testWant) {
        gL.testAsked = false;
        return 1;
    }
    return 0;
}

int PcHubLodgeTakeTestOpen(void)
{
    if (!gL.testOpen)
        return 0;
    gL.testOpen = false;
    return 1;
}

void PcHubLodgeFrame(void)
{
    if (!gL.on)
        return;
    gL.frames++;
    const char* t = getenv("SSX3_CTM_LODGE_TEST");
    if (t && *t && gL.frames == kTestFrames)
        TestSteps(t);
}

/**
 * ctm_lodge (cFEStateLodge::onWidgetEvent, first): while the online lodge is up, Return to Game (0) sends the order
 * and Quit (6) leaves without one, both back to the career page; Rider Details (4), Music (5), the hidden 7 and Save
 * Game (8) do nothing. Equip Gear, Buy Gear and Buy Attributes stay the game's. @return 1 when handled
 */
extern "C" int PcHook_ctm_lodge(struct cFEStateLodge* state, struct cUIThing* widget, unsigned int event)
{
    if (!gL.on || !widget || event != cUIState::kONNEXT)
        return 0;
    (void)state;
    switch (widget->mMiscData) {
    case 0:
    case 6:
        HostLog("hub", "lodge: %s", widget->mMiscData == 0 ? "Return to Game" : "Quit");
        Leave(widget->mMiscData == 0);
        return 1;
    case 4:
    case 5:
    case 7:
    case 8:
        return 1;
    default:
        return 0;
    }
}

/** ctm_lodge_item (cFEStateLodge::onWidgetCreate, last): the online lodge hides Rider Details, Music and Save Game. */
extern "C" void PcHook_ctm_lodge_item(struct cFEStateLodge* state, struct cUIThing* widget)
{
    (void)state;
    if (!gL.on || !widget)
        return;
    const int h = widget->mHashName;
    if (h == GetHashValue32("option_4") || h == GetHashValue32("option_5") || h == GetHashValue32("option_5b")) {
        widget->setStatic(1);
        widget->setVisible(0);
    }
}
