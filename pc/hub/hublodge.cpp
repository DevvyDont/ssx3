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
//
// Round COLODGE: a co-op session's lodge is one for both riders. The career page opens it by itself; it stays up, over
// the same scratch copy, until both are ready (or one goes on alone), and meanwhile it is this file that listens to the
// hub: what is bought goes in as an order as soon as the player stops buying for a moment (Stored: a crash or a lost
// link later loses nothing; every order is made on the career the one before left, so none counts twice), the hub is
// told where this player is and whether it is ready, and the partner's side of PcLodgeView is kept. Return to Game opens
// the page of both riders (pc/hub/lodgeduo.cpp), which has Ready.
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "coopload.h"
#include "hub.h"
#include "hubpage.h"
#include "lodgeduo.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beinterface.h"
#include "be/beintbagt.h"
#include "be/beintbolt.h"
#include "be/beintecon.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintsavefile.h"
#include "be/beintstat.h"
#include "fe/fecustom.h"
#include "fe/fereal.h"
#include "fe/feridermanager.h"
#include "fe/festatebuyattrib.h"
#include "fe/festatecharequip.h"
#include "fe/festatelodge.h"
#include "fe/festateubertrick.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#include "ui/uithing.h"
#include "util/locale.h"
#include "../ctm/ctm.h"
#include "../ctm/record.h"
#include "../ctm/shop.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewPlayerInterface_setPlayerCtrlID(void* iface, int rider, int idx)
    __asm__("setPlayerCtrlID__21cBENewPlayerInterfaceii");
extern "C" void cBENewPlayerInterface_setPlayerCharID(void* iface, int rider, int id)
    __asm__("setPlayerCharID__21cBENewPlayerInterfaceii");
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("getPlayerCharID__C21cBENewPlayerInterfacei");
extern "C" int cBENewPlayerInterface_getPlayerCtrlID(void* iface, int rider)
    __asm__("getPlayerCtrlID__C21cBENewPlayerInterfacei");
extern "C" signed char cBENewPlayerInterface_getPlayerCheatCharID(void* iface, int rider)
    __asm__("getPlayerCheatCharID__C21cBENewPlayerInterfacei");
extern "C" void cBENewPlayerInterface_setPlayerCheatCharID(void* iface, int rider, int id)
    __asm__("setPlayerCheatCharID__21cBENewPlayerInterfaceii");
extern "C" void cBENewPlayerInterface_setPlayerName(void* self, int a1, const char* name)
    __asm__("setPlayerName__21cBENewPlayerInterfaceiPCc");
extern "C" char* cBENewPlayerInterface_getPlayerName(void* self, int a1)
    __asm__("getPlayerName__C21cBENewPlayerInterfacei");
extern "C" void cFERiderManager_setHumanCharacter(void* self, int idx, int a2, int a3)
    __asm__("setHumanCharacter__15cFERiderManageriii");
extern "C" void cFECustom_setPlayerCtrlMask(void* self, char rider, unsigned char mask)
    __asm__("setPlayerCtrlMask__9cFECustomcUc");
extern "C" unsigned char cFECustom_getPlayerCtrlMask(void* self, char a1) __asm__("getPlayerCtrlMask__C9cFECustomc");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern cBECharProfileDB cBELibrary_profileLib[][10];
extern tBEStatDB cBEStatInterface_currentStat[][10];
extern int gInLodge;                        // main: the lodge's screens go back to the lodge while set
extern unsigned char cBEBAGTInterface_stagedTricks[];   // be/beintbagt, [3][10] records of 0x1FE: the ubers' working
                                                        // copy (the uber-trick screen edits it, submit copies it out)
const PcCtmCareer* PcHubCtmCareerCached(const char* hash);     // pc/hub/hubctm.cpp
int PcHubCtmCheatOf(const PcCtmCareer* c, int character);       // (round K7)
int PcHubCtmCachePath(const char* hash, char* out, int size);

namespace {

enum {
    kOwned = 2,                 ///< tBEProfileBolt::flags: bought
    kWorn = 4,                  ///< ... worn (saved)
    kTestFrames = 90,           ///< SSX3_CTM_LODGE_TEST: the frames before its steps (the lodge's screen is up)
    kRecords = 10,
    // round COLODGE: the lodge both share
    kStillFrames = 75,          ///< nothing bought for so long: the order goes in
    kTopFrames = 20,            ///< a screen up for so long is not in its transition
    kAskMs = 4000,              ///< the session asked again, a call without an effect repeated
    kLostMs = 12000,            ///< an order without an answer or an effect: made again (on the same career: once)
    kNoteMs = 8000,
    kShopAttributes = 41,       ///< mHashName of the shop's screens that keep their own copy of the money
    kShopTricks = 18,           ///< ... (Buy / Equip Gear: kFESTATE_CHAREQUIP)
    kFiles = 6
};

enum { kModeLodge = 0, kModeCustomize = 1 };   ///< round K7: the lodge, or Customize on the online record
enum { kTrickBytes = 0x1FE, kTricksAll = 3 * 10 * kTrickBytes };

struct Lodge {
    bool on;
    int mode;                               ///< round K7: kModeLodge or kModeCustomize
    int gamePath0;                          ///< round K7: newRace.cGamePath before (the uber-trick screen's buy rule)
    int cheatStart;                         ///< round K7: the career's chosen cheat character as opened
    char name0[16];                         ///< round K7: player 1's name before (Rider Details can edit it)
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
    // round COLODGE
    bool shared;                            ///< a co-op session's: up until the session goes on
    bool shown;                             ///< its first screen is up (the loading screen goes)
    cUIState* top;                          ///< the front end's screen and how long it has been up
    int topFrames;
    int menu;                               ///< PcHubLodgeMenu
    int goal, goalArg, goalReq;             ///< PcLodgeGoal, its call
    unsigned int goalMs, readyMs, askMs, noteMs;
    int said;                               ///< what the hub was told last (menu | ready << 8; -1: nothing)
    unsigned int saidMs;
    bool sending;                           ///< an order is out or checked: `sentRec` becomes `start` once it is stored
    unsigned int sendMs;
    int orderId;                            ///< the session's order before it
    int sentCheat;
    char refusal[64];                       ///< ... its note
    bool repin;                             ///< refused: the record as the hub has it, once its file is here
    int still;                              ///< frames since the record last changed
    bool checked;                           ///< ... and it was looked at since
    char from[65];                          ///< the career as this player came in
} gL;

/** Round COLODGE: the record as last seen, and as the order out has it. */
unsigned char gSeen[kPcCtmRecordBytes] __attribute__((aligned(16)));
unsigned char gSentRec[kPcCtmRecordBytes] __attribute__((aligned(16)));
PcLodgeView gView;
struct { char hash[65]; unsigned int ms; } gFile[kFiles];   ///< the careers' files asked for
int gFiles;
char gWasKey[2][80], gNowKey[2][80];    ///< whose records gView has (the career, the rider)
unsigned char gWas[2][kPcCtmRecordBytes] __attribute__((aligned(16)));     ///< ... as they came in

unsigned char gSaved[kRecords][kPcCtmRecordBytes] __attribute__((aligned(16)));    ///< player 1's offline profile
                                                                                    ///< while the lodge is up
tBEStatDB gSavedStats[3][10];
unsigned char gSavedTricks[kTricksAll];    ///< round K7: the staged uber tricks, put back byte for byte
unsigned char gSavedPlayer0[sizeof(cBEPlayerDB)];  ///< round K7: player 1's player row (the profile save's name, flag)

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
    memcpy(cBEBAGTInterface_stagedTricks, gSavedTricks, sizeof gSavedTricks);     // round K7
    memcpy(&cBELibrary_playerDB[0], gSavedPlayer0, sizeof gSavedPlayer0);
    cBENewRaceInterface_newRace.cGamePath = (signed char)gL.gamePath0;
    void* np = NewPlayer();
    cBENewPlayerInterface_setPlayerCtrlID(np, 0, gL.ctrl0);
    cBENewPlayerInterface_setPlayerCharID(np, 0, gL.character0);
    cBENewPlayerInterface_setPlayerCheatCharID(np, 0, gL.cheat0);
    cBENewPlayerInterface_setPlayerName(np, 0, gL.name0);
    cFECustom_setPlayerCtrlMask(gL.engine->mpCustom, 0, gL.mask0);
    gInLodge = gL.inLodge0;
    gL.on = false;
    const bool same = !memcmp(cBELibrary_profileLib[0], gSaved, sizeof gSaved)
                      && !memcmp(cBEStatInterface_currentStat, gSavedStats, sizeof gSavedStats)
                      && !memcmp(cBEBAGTInterface_stagedTricks, gSavedTricks, sizeof gSavedTricks)
                      && !memcmp(&cBELibrary_playerDB[0], gSavedPlayer0, sizeof gSavedPlayer0);
    HostLog("hub", "%s: the offline profile put back (%s)", gL.mode == kModeCustomize ? "customize" : "lodge",
            same ? "byte for byte" : "DIFFERS");
}

/** Round K7: grab @p grab's trick entry of record @p r (mTrickChoices: first, second choice, for sale, offered). */
const unsigned char* Tricks(const cBECharProfileDB* r, int grab)
{
    return (const unsigned char*)r->mTrickChoices + grab * 6;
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
    // round K7: the uber tricks bought (an offered variant no longer for sale) and the chosen ones, the cheat character
    char ubers[160] = "";
    int nu = 0, ku = 0, uberChanged = 0;
    for (int g = 0; g < 6; g++) {
        const unsigned char* e0 = Tricks(was, PcCtmUberGrab(g));
        const unsigned char* e1 = Tricks(now, PcCtmUberGrab(g));
        const unsigned short sale0 = (unsigned short)(e0[2] | e0[3] << 8), sale1 = (unsigned short)(e1[2] | e1[3] << 8);
        for (int v = 2; v < 16; v++)
            if ((sale0 >> v & 1) && !(sale1 >> v & 1))
                ku += snprintf(ubers + ku, sizeof ubers - (size_t)ku, "%s[%d,%d]", nu++ ? "," : "", g, v);
        uberChanged |= e0[1] != e1[1];
    }
    // (the player table itself: Rider Details' cheat character select sets it and submits; an interface discard
    // meanwhile refreshes the staged copy from it)
    const int cheat = cBELibrary_playerDB[0].cCheatCharacterID;
    const bool cheatChanged = cheat != gL.cheatStart;
    if (gL.mode == kModeCustomize && nu)
        return HostLog("hub", "customize: an uber trick bought outside a lodge: no order"), -1;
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
    if (nu)
        Put(out, size, &k, ",\"buy_ubers\":[%s]", ubers);
    if (uberChanged || nu) {
        Put(out, size, &k, ",\"ubers\":[");
        for (int g = 0; g < 6; g++)
            Put(out, size, &k, "%s%d", g ? "," : "", Tricks(now, PcCtmUberGrab(g))[1]);
        Put(out, size, &k, "]");
    }
    if (cheatChanged)
        Put(out, size, &k, ",\"cheat\":%d", cheat);
    Put(out, size, &k, "}");
    if (k >= size)
        return HostLog("hub", "lodge: the order is too large (%d bytes): no order", k), -1;
    if (gL.mode == kModeCustomize && (any || nb))
        return HostLog("hub", "customize: attributes or gear bought outside a lodge: no order"), -1;
    return any || nb || wornChanged || nu || uberChanged || cheatChanged ? 1 : 0;
}

/** Leaves the lodge: @p send the order (Return to Game) or not (Quit); the career page next. */
void Leave(bool send)
{
    static char json[kPcHubOrderMax];      // (the request's own size: a larger order is refused here)
    const cBECharProfileDB* now = &cBELibrary_profileLib[0][gL.character];
    const char* forge = getenv("SSX3_CTM_LODGE_FORGE");
    int o = send ? OrderJson((const cBECharProfileDB*)gL.start, now, gL.character, forge, json, sizeof json) : 0;
    cUIEngine* engine = gL.engine;
    const int mode = gL.mode;
    const char* who = mode == kModeCustomize ? "customize" : "lodge";
    Restore();
    PcHubSetBusy(false);
    if (o > 0) {
        gL.sent = PcHubCtmOrder(json);
        HostLog("hub", "%s: order sent (request %d, %d bytes)", who, gL.sent, (int)strlen(json));
        if (getenv("SSX3_CTM_LODGE_TEST") || getenv("SSX3_CTM_CUSTOM_TEST"))   // (a test's log: ids and counts)
            HostLog("hub", "%s: order %s", who, json);
    } else {
        HostLog("hub", "%s: %s", who, !send ? "left (Quit): nothing ordered" : o < 0 ? "left: no order (see above)"
                                                                               : "left: nothing changed");
    }
    if (mode == kModeLodge)
        PcHubGo(static_cast<cUIState*>(engine->mStateStack.mStack.first()), PcHubNewCareer(engine));   // (from the
                                            // lodge's screen, its "TransitionOut" played: round K15)
}

/** Career @p c (hash @p base) pinned into profile 0, player 1 riding @p character on it. @return 1, or 0 (@p err) */
int PinCareer(const PcCtmCareer* c, const char* base, int character, char* err, int errSize)
{
    if (!PcCtmPinRecords(0, c, err, errSize))
        return 0;
    for (int k = 0; k < kRecords; k++)          // (cBEBAGTInterface::discard's copy, profile 0's records)
        memcpy(cBEBAGTInterface_stagedTricks + k * kTrickBytes, cBELibrary_profileLib[0][k].mTrickChoices,
               kTrickBytes);
    gL.character = character;
    snprintf(gL.base, sizeof gL.base, "%s", base);
    memcpy(gL.start, &cBELibrary_profileLib[0][character], sizeof gL.start);
    gL.cheatStart = PcHubCtmCheatOf(c, character);
    void* np = NewPlayer();
    cBENewPlayerInterface_setPlayerCtrlID(np, 0, 0);
    cBENewPlayerInterface_setPlayerCharID(np, 0, character);
    cBENewPlayerInterface_setPlayerCheatCharID(np, 0, gL.cheatStart);
    // The player table too: the interface only stages its copy, and the lodge's screens read the table. Buy Attributes
    // pays for and stores its points with cBELibrary_getCharacterID(0): with another offline rider in the table they
    // went to that rider's record, and the order found nothing changed. Restore puts the whole row back.
    cBELibrary_playerDB[0].iControllerID = 0;
    cBELibrary_playerDB[0].cCharacterID = (signed char)character;
    cBELibrary_playerDB[0].cCheatCharacterID = (signed char)gL.cheatStart;     // (see OrderJson)
    return 1;
}

/**
 * Round K7: the scratch copy of the online record for the lodge or Customize: player 1's offline profile (profile 0's
 * ten records, the working attributes, the staged uber tricks, player 1's rider, controller, cheat character, name
 * and pad mask, gInLodge, the game path) put aside byte for byte, career @p c pinned into profile 0 and its uber
 * tricks staged (the uber-trick screen reads the staged copy), player 1 riding @p character with the career's cheat
 * character. @return 1, or 0 with @p why
 */
int Pin(cUIEngine* engine, int mode, const PcCtmCareer* c, const char* base, int character, char* why, int whySize)
{
    char err[200];
    memcpy(gSaved, cBELibrary_profileLib[0], sizeof gSaved);
    memcpy(gSavedStats, cBEStatInterface_currentStat, sizeof gSavedStats);
    memcpy(gSavedTricks, cBEBAGTInterface_stagedTricks, sizeof gSavedTricks);
    memcpy(gSavedPlayer0, &cBELibrary_playerDB[0], sizeof gSavedPlayer0);
    void* np = NewPlayer();
    gL.character0 = cBENewPlayerInterface_getPlayerCharID(np, 0);
    gL.ctrl0 = cBENewPlayerInterface_getPlayerCtrlID(np, 0);
    gL.cheat0 = cBENewPlayerInterface_getPlayerCheatCharID(np, 0);
    const char* nm = cBENewPlayerInterface_getPlayerName(np, 0);
    snprintf(gL.name0, sizeof gL.name0, "%.12s", nm ? nm : "");
    if (!PinCareer(c, base, character, err, sizeof err)) {
        memcpy(cBELibrary_profileLib[0], gSaved, sizeof gSaved);
        HostLog("hub", "%s: the career does not fit this game's records (%s)", mode ? "customize" : "lodge", err);
        snprintf(why, whySize, "Your career doesn't fit this game's records.");
        return 0;
    }
    gL.on = true;
    gL.shared = false;
    gL.mode = mode;
    gL.engine = engine;
    gL.mask0 = cFECustom_getPlayerCtrlMask(engine->mpCustom, 0);
    gL.inLodge0 = gInLodge;
    gL.gamePath0 = cBENewRaceInterface_newRace.cGamePath;
    gL.frames = 0;
    // the lodge sells uber tricks on the career's path (0); Customize only equips them (on another path the uber-trick
    // screen's buy plays the error sound)
    cBENewRaceInterface_newRace.cGamePath = (signed char)(mode == kModeLodge ? kGAMEPATH_WORLDCIRCUIT
                                                                             : kGAMEPATH_SINGLEEVENT);
    return 1;
}

/**
 * SSX3_CTM_LODGE_TEST (a test): steps on the scratch record through the game's own calls behind the store's checks
 * (PcCtmShopApply, as the job applies them): "attr:A:N" N points of attribute A, "buy:ID", "wear:ID" (put on as the
 * equip screen does: what it replaces comes off), "first" (round K15: buy and wear the store's first item the money
 * buys), then Return to Game ("quit": Quit instead; round COLODGE, the lodge both share: nothing more, "ready":
 * Ready). Comma separated.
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
        else if (!strncmp(q, "first", 5)) {     // round K15: the first item the money buys, worn
            const int id = PcCtmShopFirst(&cBELibrary_profileLib[0][gL.character], gL.character);
            if (id >= 0 && wear < 8)
                o.buy[o.numBuy++] = wears[wear++] = id;
        } else if (!strncmp(q, "buy:", 4) && o.numBuy < kPcCtmShopBuyMax)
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
    if (!gL.shared)
        Leave(!quit);
    else if (strstr(t, "ready"))
        PcLodgeWant(kPcLodgeReady, 0);
}

// ---- round COLODGE: the lodge both riders share ----

cBECharProfileDB* Live() { return &cBELibrary_profileLib[0][gL.character]; }

void Note(const char* text)
{
    snprintf(gView.note, sizeof gView.note, "%s", text);
    gL.noteMs = PcHubNowMs();
    HostLog("hub", "lodge: note: %s", text);
}

/** Career @p hash's file: from the cache, else asked for (again after a while). @return it, or 0 */
const PcCtmCareer* File(const char* hash)
{
    if (strlen(hash) != 64)
        return 0;
    int k = 0;
    while (k < kFiles && strcmp(gFile[k].hash, hash))
        k++;
    const unsigned int now = PcHubNowMs();
    if (k < kFiles && now - gFile[k].ms < 500)  // (a file just asked for: not looked for each frame)
        return 0;
    if (const PcCtmCareer* c = PcHubCtmCareerCached(hash)) {
        if (k < kFiles)
            gFile[k].ms = now - 500;
        return c;
    }
    char path[kSaveFsPathMax + 80];
    if (k == kFiles) {
        k = gFiles++ % kFiles;
        snprintf(gFile[k].hash, sizeof gFile[k].hash, "%s", hash);
    } else if (now - gFile[k].ms < kAskMs) {
        return 0;
    }
    gFile[k].ms = now;
    if (PcHubCtmCachePath(hash, path, sizeof path))
        PcHubCareerFileGet(hash, path);
    return 0;
}

/** Item @p id of rider @p c as the shop lists it, its category first: "Hair Styles: Skint" (an item's name is plain
 *  text, a category's the id of a string in the game's language). */
void ItemName(int c, int id, char* out, int size)
{
    const tBEBoltDef* d = Def(c, id);
    const tBEBoltDef* kind = d;
    while (kind && !(kind->flags & tBEBoltDef::kFlag_Category))
        kind = kind->parentId != kind->id ? Def(c, kind->parentId) : 0;
    const unsigned short* t = kind && kind->name && SSXApp && SSXApp->FELocale
        ? SSXApp->FELocale->getStringByHash(GetHashValue32(kind->name)) : 0;
    int n = 0;
    for (; t && *t && n < size / 2; t++) {
        if (*t < 0x80)
            out[n++] = (char)*t;
        else if (*t < 0x800)
            out[n++] = (char)(0xC0 | *t >> 6), out[n++] = (char)(0x80 | (*t & 0x3F));
    }
    if (n > 1)                                  // (" ": no such text)
        out[n++] = ':', out[n++] = ' ';
    else
        n = 0;
    if (d && d->name && d->name[0])
        snprintf(out + n, size - n, "%s", d->name);
    else
        snprintf(out + n, size - n, "Item %d", id);
}

/** What record @p now owns and @p was did not, into side @p p (what an item brings along left out, as in the order). */
void Bought(const cBECharProfileDB* was, const cBECharProfileDB* now, int c, PcLodgeSide* p)
{
    p->items = 0;
    for (int b = 0; b < now->mNumBolts && b < 525; b++) {
        const tBEProfileBolt& e = now->mBolts[b];
        if (!(e.flags & kOwned) || (was->mBolts[b].flags & kOwned))
            continue;
        const tBEBoltDef* d = Def(c, e.id);
        if (!d || d->price < 0)
            continue;
        if (p->items < kPcLodgeItems)
            ItemName(c, e.id, p->item[p->items], sizeof p->item[0]);
        p->items++;
    }
}

/** Side @p i's records: rider @p c of career @p from as it came in, and now (@p now's; 0: @p record, the live one). */
void Records(int i, int c, const char* from, const char* now, const unsigned char* record)
{
    PcLodgeSide& p = gView.side[i];
    char key[80];
    if (c < 0 || c >= kRecords)
        return;
    p.character = c;
    snprintf(key, sizeof key, "%s %d", from, c);
    if (strcmp(key, gWasKey[i])) {
        p.haveWas = false;
        if (const PcCtmCareer* f = File(from)) {
            memcpy(gWas[i], f->records[c], sizeof gWas[i]);
            PcHubCtmRiderRead(gWas[i], c, &p.was);
            p.haveWas = true;
            snprintf(gWasKey[i], sizeof gWasKey[i], "%s", key);
            gNowKey[i][0] = 0;
        }
    }
    if (now) {
        snprintf(key, sizeof key, "%s %d", now, c);
        if (!strcmp(key, gNowKey[i]))
            return;
        const PcCtmCareer* f = File(now);
        if (!f)
            return;                             // (its last ones stay until the file is here)
        record = f->records[c];
        snprintf(gNowKey[i], sizeof gNowKey[i], "%s", key);
    }
    PcHubCtmRiderRead(record, c, &p.now);
    p.haveNow = true;
    if (p.haveWas)
        Bought((const cBECharProfileDB*)gWas[i], (const cBECharProfileDB*)record, c, &p);
}

/** The order out is stored: career @p hash is the one the next is made on. */
void OrderIn(const char* hash)
{
    HostLog("hub", "lodge: stored: the career is %.12s now (was %.12s)", hash, gL.base);
    snprintf(gL.base, sizeof gL.base, "%s", hash);
    memcpy(gL.start, gSentRec, sizeof gL.start);
    gL.cheatStart = gL.sentCheat;
    gL.sending = false;
    gL.checked = false;
}

/** The order is refused (@p error a PcHubError of its call, or 0; @p why the hub's or its shop job's words, for the
 *  log): said in plain words; the record and the shop's screen go back to the stored career (Repin). */
void Refused(int error, const char* why)
{
    static const struct { const char* in; const char* say; } kSay[] = {
        {"too little money", "Too little money."},
        {"at the maximum", "It is at the maximum."},
        {"owned already", "You own it already."},
        {"not for sale", "It isn't sold here."},
        {"sold in store", "It isn't sold here."},
        {"not offered", "It isn't sold here."},
        {"is locked", "This shop is still locked."},
        {"worn", "That gear doesn't go together."},
    };
    const char* say = error == kPcHubMaintenance ? "Try again in a minute." : "Try again.";
    for (unsigned i = 0; !error && why && i < sizeof kSay / sizeof kSay[0]; i++)
        if (strstr(why, kSay[i].in)) {
            say = kSay[i].say;
            break;
        }
    HostLog("hub", "lodge: order refused (error %d): %s", error, why && why[0] ? why : "no reason given");
    snprintf(gL.refusal, sizeof gL.refusal, "Not bought. %s", say);
    Note(gL.refusal);
    gL.sending = false;
    gL.repin = true;
    if (gL.goal != kPcLodgeShop)
        PcLodgeWant(kPcLodgeShop, 0);
}

/**
 * The record changed under shop screen @p top: what it shows is its own copy (taken when it opened: the money, the
 * attributes' points, the list of what is for sale, the equip points), so that is taken again and drawn as the screen
 * draws it after a purchase. The lodge's own menu and the riders' page read the record.
 */
void ShopAgain(cUIState* top)
{
    cBEStatInterface* stats = (cBEStatInterface*)cBEStatInterface::getThis();
    stats->discard();                           // (the working attributes: from the record)
    cBEEconInterface* econ = (cBEEconInterface*)cBE_getInterface_Fv(cBE_getBE(), kInt_Economy);
    if (top->mHashName == kShopAttributes) {
        cFEStateBuyAttrib* shop = static_cast<cFEStateBuyAttrib*>(top);
        for (int i = 0; i < 7; i++) {
            shop->mExperience[i] = stats->getStatFromProfile(0, cFEStateBuyAttrib::attributeOrder[i]);
            shop->mExperienceLevel[i] = shop->mExperience[i] / 5;
            shop->mPotentialExperience[i] = 0;
            char name[16];
            snprintf(name, sizeof name, "cost%d", i);
            if (cUIThing* cost = shop->mpAttribScreen->getObjectByHashName(GetHashValue32(name)))
                cost->setVisible(1);            // (updateCostPerLevel only hides it, at the top level)
        }
        shop->mTotalCost = 0;
        shop->mBank = econ->getMoney(0, gL.character);
        shop->updateTotalCost();
        shop->updateLevels();
        shop->updateCostPerLevel();
        shop->updateExperienceDisplay();
        shop->updateBank();
    } else if (top->mHashName == kFESTATE_CHAREQUIP) {
        cFEStateCharEquip* shop = static_cast<cFEStateCharEquip*>(top);
        shop->mMoneyAvailable = econ->getMoney(0, gL.character);
        shop->mCurrentPolyCount = ((cBEBoltInterface*)cBE_getInterface_Fv(cBE_getBE(), kInt_Bolt))
                                      ->getUsedEquipPoints(0, gL.character);
        shop->buildItemList(shop->mCategoryStack[shop->mCurrentStackPos]);
        shop->redrawRows(1, 1);
        shop->updateBankWidget();
        if (!shop->isInStore())
            shop->updatePolyBar();
        shop->updateCharacterModel();
    } else if (top->mHashName == kShopTricks) {
        cFEStateUberTrick* shop = static_cast<cFEStateUberTrick*>(top);
        if (shop->mpMainMenu && shop->mpMainMenu->mpSelected && shop->mpMainMenu->mpSelected->getMiscData() != -1) {
            shop->updateTrickMenu();
            if (shop->mpTrickMenu && shop->mpTrickMenu->mpSelected)
                shop->updateTrickMenuEntry();
        }
    }
}

/** After a refusal: the record as the hub has it, and the shop's screen with it. Not while a question of the shop's is
 *  up (its Yes buys from the list it was asked on) or a screen opens. @return true when done */
bool Repin(const PcHubCtm& s)
{
    char err[200];
    const PcCtmCareer* c = File(s.career);
    if (!c || !gL.top || gL.top->mAttrBits.mIsPopup || gL.topFrames <= kTopFrames)
        return false;
    gL.repin = false;
    if (memcmp(gSentRec, Live(), sizeof gSentRec))
        Note(gL.refusal);                       // (bought since: not that either)
    if (!PinCareer(c, s.career, gL.character, err, sizeof err))
        HostLog("hub", "lodge: the career did not pin again (%s)", err);
    ShopAgain(gL.top);
    HostLog("hub", "lodge: the record is the hub's again (career %.12s, $%d)", s.career, Live()->mMoney);
    return true;
}

/**
 * What this player bought and put on, stored: an order when it has stopped buying for a moment (or is not in a shop:
 * @p rest), one at a time, each made on the career the one before left. @return true when nothing is left to store
 */
bool Stored(const PcHubCtm& s, bool rest)
{
    const unsigned int now = PcHubNowMs();
    if (gL.repin && !Repin(s))
        return false;
    if (gL.sending) {
        if (strcmp(s.career, gL.base) && s.orderState != kPcHubCtmOrderRunning)
            OrderIn(s.career);
        else if (s.orderId != gL.orderId && s.orderState == kPcHubCtmOrderRefused)
            Refused(0, s.orderWhy);
        else if (s.orderState != kPcHubCtmOrderRunning && now - gL.sendMs > kLostMs) {
            HostLog("hub", "lodge: no word of the order: made again");
            gL.sending = false;
            gL.checked = false;
        }
        return false;
    }
    cBECharProfileDB* r = Live();
    if (memcmp(gSeen, r, sizeof gSeen)) {
        memcpy(gSeen, r, sizeof gSeen);
        gL.still = 0;
        gL.checked = false;
    } else {
        gL.still++;
    }
    const bool paid = r->mMoney != ((const cBECharProfileDB*)gL.start)->mMoney;
    if (!rest && (!paid || gL.still < kStillFrames))
        return !paid;
    if (gL.checked && !rest)
        return true;
    static char json[kPcHubOrderMax];
    const char* forge = getenv("SSX3_CTM_LODGE_FORGE");
    const int o = OrderJson((const cBECharProfileDB*)gL.start, r, gL.character, forge, json, sizeof json);
    gL.checked = true;
    if (o < 0) {
        memcpy(gSentRec, r, sizeof gSentRec);
        Refused(0, "a change no shop makes");
        return false;
    }
    if (!o)
        return true;
    memcpy(gSentRec, r, sizeof gSentRec);
    gL.sentCheat = cBELibrary_playerDB[0].cCheatCharacterID;
    gL.orderId = s.orderId;
    gL.sent = PcHubCtmOrder(json);
    gL.sending = true;
    gL.sendMs = gL.askMs = now;
    HostLog("hub", "lodge: order sent (request %d, %d bytes, money $%d)", gL.sent, (int)strlen(json), r->mMoney);
    if (getenv("SSX3_CTM_LODGE_TEST"))
        HostLog("hub", "lodge: order %s", json);
    return false;
}

/** The session went on (or ended): the offline profile back, the career page next, under the loading screen. */
void SharedOver(const PcHubCtm& s)
{
    cUIState* top = gL.top;
    HostLog("hub", "lodge: the session goes on (state %d)%s", s.state, gL.sending ? ", an order still out" : "");
    cUIEngine* engine = gL.engine;
    Restore();
    gL.shared = false;
    PcHubSetBusy(false);
    if (s.known && s.partner[0] && s.state != kPcHubCtmParked && s.state != kPcHubCtmEnded)
        PcCoopLoadPage(true);
    PcHubGo(top, PcHubNewCareer(engine));
}

/** What the player asked for (gL.goal), once what it bought is stored (@p clean). */
void Goal(const PcHubCtm& s, bool clean)
{
    const unsigned int now = PcHubNowMs();
    if (gL.goal == kPcLodgeRider && s.character == gL.goalArg) {
        const PcCtmCareer* c = File(s.career);
        char err[200];
        if (!c)
            return;
        if (!PinCareer(c, s.career, s.character, err, sizeof err))
            HostLog("hub", "lodge: the career did not pin again (%s)", err);
        cFERiderManager_setHumanCharacter(&SSXApp->RealFE->mRiderManager, 0, s.character, 0);
        HostLog("hub", "lodge: %s rides on (career %.12s, $%d)", PcHubCharacterName(s.character), s.career,
                Live()->mMoney);
        PcLodgeWant(kPcLodgeShop, 0);
        return;
    }
    if (gL.goal == kPcLodgeShop || !clean || (gL.goalReq && now - gL.goalMs < kAskMs))
        return;
    if (gL.goal == kPcLodgeReady && s.lodge.on)
        return;                                 // (Say's)
    gL.goalMs = now;
    gL.goalReq = gL.goal == kPcLodgeReady ? PcHubCtmContinue()
                 : gL.goal == kPcLodgeAlone ? s.lodge.on ? PcHubCtmLodgeSend(gL.menu, 1, 1) : PcHubCtmContinue()
                 : gL.goal == kPcLodgeRider ? PcHubCtmSwitchRider(gL.goalArg) : PcHubCtmEnd();
}

/** The hub told where this player is and whether it is ready, at a change and until the session says the same. */
void Say(const PcHubCtm& s, bool clean)
{
    const int ready = gL.goal == kPcLodgeReady && clean, what = gL.menu | ready << 8;
    if (!s.lodge.on || gL.goal == kPcLodgeAlone
        || (gL.menu == s.lodge.menu[0] && (ready != 0) == s.lodge.ready[0] && what == gL.said))
        return;
    if (what == gL.said && PcHubNowMs() - gL.saidMs < kAskMs)
        return;
    gL.said = what;
    gL.saidMs = PcHubNowMs();
    PcHubCtmLodgeSend(gL.menu, ready, 0);
}

/** A frame of the lodge both share. */
void SharedFrame()
{
    PcHubUpdate();
    PcHubEvent ev;
    while (PcHubPoll(&ev)) {
        if (ev.type != kPcHubReply || !ev.error || !ev.request)
            continue;
        const char* text = ev.text[0] ? ev.text : PcHubErrorText(ev.error);
        if (gL.sending && ev.request == gL.sent) {
            HostLog("hub", "lodge: the order's call: error %d", ev.error);
            if (ev.error != kPcHubUnreachable)  // (no answer: it may have gone in: the session says)
                Refused(ev.error, text);
        } else if (gL.goalReq && ev.request == gL.goalReq) {
            gL.goalReq = 0;
            HostLog("hub", "lodge: call for goal %d: error %d", gL.goal, ev.error);
            if (ev.error != kPcHubUnreachable) {
                Note(text);
                PcLodgeWant(kPcLodgeShop, 0);
            }
        }
    }
    const PcHubCtm& s = PcHubGetCtm();
    const unsigned int now = PcHubNowMs();
    if (now - gL.askMs > kAskMs) {              // (the event stream may have dropped)
        gL.askMs = now;
        PcHubCareerFetch();
    }
    cUIState* top = static_cast<cUIState*>(gL.engine->mStateStack.mStack.first());
    gL.topFrames = top == gL.top ? gL.topFrames + 1 : 0;
    gL.top = top;
    const bool settled = top && top->mpScreen && gL.topFrames > kTopFrames;
    if (settled)
        gL.shown = true;
    if (gL.shown)
        PcCoopLoadPage(false);
    if (PcLodgePageUp())
        gL.menu = kPcHubLodgeRiders;
    else if (settled && top->mHashName == 39)   // (cFEStateLodge)
        gL.menu = kPcHubLodgeMain;
    if (!s.known)
        return;
    if (s.state != kPcHubCtmParked || s.stationArg != 4) {
        if (settled)
            SharedOver(s);
        return;
    }
    const bool clean = Stored(s, gL.menu == kPcHubLodgeMain || gL.menu == kPcHubLodgeRiders);
    Say(s, clean);
    if (!(gL.goal == kPcLodgeReady && s.lodge.on && s.lodge.ready[0]))
        gL.readyMs = now;
    Goal(s, clean);
    // the two pictures' view
    PcLodgeView& v = gView;
    v.slot = s.coopSlot;
    if (v.partner && !s.partner[0]) {
        char line[64];
        snprintf(line, sizeof line, "%s left the session", v.side[1].name);
        Note(line);
    }
    v.partner = s.partner[0] != 0;
    v.here = s.lodge.on && s.lodge.partnerHere;
    v.riding = v.partner && !s.lodge.on;
    v.goal = gL.goal;
    v.saving = gL.sending || gL.repin;
    v.readyS = (int)((now - gL.readyMs) / 1000);
    if (v.note[0] && now - gL.noteMs > kNoteMs)
        v.note[0] = 0;
    const PcHubMe& me = PcHubGetMe();
    snprintf(v.side[0].name, sizeof v.side[0].name, "%s", me.known ? me.name : "You");
    v.side[0].menu = gL.menu;
    v.side[0].ready = gL.goal == kPcLodgeReady && s.lodge.on && s.lodge.ready[0];
    if (gL.frames % 10 == 0 || !v.side[0].haveNow)
        Records(0, gL.character,
                s.lodge.on ? s.lodge.from[0] : s.stationFrom[0] ? s.stationFrom : gL.from, 0,
                (const unsigned char*)Live());
    if (!v.partner)
        return;
    snprintf(v.side[1].name, sizeof v.side[1].name, "%s", s.partner);
    v.side[1].menu = s.lodge.on ? s.lodge.menu[1] : -1;
    v.side[1].ready = s.lodge.on && s.lodge.ready[1];
    if (s.lodge.on)
        Records(1, s.partnerCharacter, s.lodge.from[1], s.lodge.partnerCareer, 0);
    else if (s.partnerCharacter >= 0)
        v.side[1].character = s.partnerCharacter;
}

} // namespace

const PcLodgeView& PcLodgeNow(void) { return gView; }

void PcLodgeWant(int goal, int arg)
{
    gL.goal = goal;
    gL.goalArg = arg;
    gL.goalReq = 0;
    gL.readyMs = PcHubNowMs();
}

void PcLodgeBackToShop(cUIState* from)
{
    PcHubGo(from, new ("cFEStateLodge", 0, 0) cFEStateLodge(gL.engine));
}

int PcHubLodgeShared(void) { return gL.on && gL.shared; }

cUIState* PcHubLodgeOpen(cUIEngine* engine, char* why, int whySize)
{
    const PcHubCtm& s = PcHubGetCtm();
    if (gL.on)
        return snprintf(why, whySize, "The lodge is open."), (cUIState*)0;
    if (!s.known || s.state != kPcHubCtmParked || s.stationLocation < 0 || s.stationArg != 4)
        return snprintf(why, whySize, "The lodge opens at a lodge's door."), (cUIState*)0;
    const PcCtmCareer* c = PcHubCtmCareerCached(s.career);
    if (!c)
        return snprintf(why, whySize, "Your career is still loading."), (cUIState*)0;
    if (!Pin(engine, kModeLodge, c, s.career, s.character, why, whySize))
        return (cUIState*)0;
    gL.stationLocation = s.stationLocation;
    gL.opens++;
    // the lodge's screens read player 1: the session's rider, its pads (as Setup Character's opener)
    cFECustom_setPlayerCtrlMask(engine->mpCustom, 0, gL.mask0 ? gL.mask0 : (unsigned char)1);
    cFERiderManager_setHumanCharacter(&SSXApp->RealFE->mRiderManager, 0, s.character, 0);
    gInLodge = 1;
    const cBECharProfileDB& r = cBELibrary_profileLib[0][s.character];
    HostLog("hub", "lodge: open for %s at location %d on career %.12s (money $%d, last station %d)",
            PcHubCharacterName(s.character), s.stationLocation, s.career, r.mMoney, r.locLastHub);
    PcHubSetBusy(true);
    gL.shared = s.partner[0] != 0;              // round COLODGE
    if (gL.shared) {
        gL.shown = gL.sending = gL.repin = gL.checked = false;
        gL.top = 0;
        gL.topFrames = gL.still = gL.goalReq = 0;
        gL.menu = kPcHubLodgeMain;
        gL.said = -1;
        gL.askMs = PcHubNowMs();
        PcLodgeWant(kPcLodgeShop, 0);
        memset(&gView, 0, sizeof gView);
        gView.side[1].character = -1;
        gWasKey[0][0] = gWasKey[1][0] = gNowKey[0][0] = gNowKey[1][0] = 0;
        snprintf(gL.from, sizeof gL.from, "%s", s.career);
        memcpy(gSeen, Live(), sizeof gSeen);
    }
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
    if (gL.mode == kModeCustomize)          // round K7: Customize's own screens (its test: at the leave)
        return;
    if (gL.shared)
        SharedFrame();
    if (!gL.on)
        return;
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
    if (gL.mode != kModeLodge)
        return 0;
    if (gL.shared && widget->mMiscData == 0) {  // round COLODGE: the page of both riders, with Ready
        PcHubGo((cUIState*)state, PcLodgeNewPage(gL.engine));
        return 1;
    }
    if (gL.shared && widget->mMiscData >= 1 && widget->mMiscData <= 4)
        gL.menu = widget->mMiscData;            // (PcHubLodgeMenu's order)
    switch (widget->mMiscData) {
    case 0:
    case 6:
        HostLog("hub", "lodge: %s", widget->mMiscData == 0 ? "Return to Game" : "Quit");
        Leave(widget->mMiscData == 0);
        return 1;
    case 5:
    case 7:
    case 8:
        return 1;
    default:
        return 0;
    }
}

/** ctm_lodge_item (cFEStateLodge::onWidgetCreate, last): the online lodge hides Music, Save Game and Quit (round K7:
 *  Rider Details shows: its uber tricks and cheat characters go in the order). */
extern "C" void PcHook_ctm_lodge_item(struct cFEStateLodge* state, struct cUIThing* widget)
{
    (void)state;
    if (!gL.on || !widget)
        return;
    const int h = widget->mHashName;
    // round K15: Quit too ("Quit out to Title screen."): online it left without the order, so what was bought in this
    // visit was gone; Return to Game is the way out
    if (h == GetHashValue32("option_5") || h == GetHashValue32("option_5b") || h == GetHashValue32("option_6")) {
        widget->setStatic(1);
        widget->setVisible(0);
    }
}

// ---- round K7: Customize on the online record (HUB.md 76) ----

int PcHubOnlineCustomizeOpen(cUIEngine* engine, int character, char* why, int whySize)
{
    const PcHubCareer& k = PcHubGetCareer();
    if (gL.on)
        return snprintf(why, whySize, "Customize is open."), 0;
    if (!k.known || !k.has) {
        if (!k.making)
            PcHubCtmCareerMake();
        return snprintf(why, whySize, "Making your online career. Try again in a moment."), 0;
    }
    if (k.equipState == kPcHubCtmOrderRunning)
        return snprintf(why, whySize, "Your last change is still being saved."), 0;
    const PcCtmCareer* c = PcHubCtmCareerCached(k.hash);
    if (!c) {
        char path[kSaveFsPathMax + 80];
        if (PcHubCtmCachePath(k.hash, path, sizeof path))
            PcHubCareerFileGet(k.hash, path);
        return snprintf(why, whySize, "Your career is still loading. Try again in a moment."), 0;
    }
    if (!Pin(engine, kModeCustomize, c, k.hash, character, why, whySize))
        return 0;
    const cBECharProfileDB& r = cBELibrary_profileLib[0][character];
    HostLog("hub", "customize: %s on the online career %.12s (money $%d, cheat character %d)",
            PcHubCharacterName(character), k.hash, r.mMoney, gL.cheatStart);
    return 1;
}

int PcHubOnlineCustomizeOn(void) { return gL.on && gL.mode == kModeCustomize; }

int PcHubScratchOwn(const unsigned char** records, const unsigned char** player)
{
    if (!gL.on)
        return 0;
    *records = &gSaved[0][0];
    *player = gSavedPlayer0;
    return 1;
}

void PcHubOnlineCustomizeLeave(void)
{
    if (!PcHubOnlineCustomizeOn())
        return;
    const char* t = getenv("SSX3_CTM_CUSTOM_TEST");
    if (t && *t) {          // (a test: wear:ID, uber:G:V, cheat:C as the screens set them, at Setup Character's back)
        cBEBoltInterface* bolts = (cBEBoltInterface*)cBE_getInterface_Fv(cBE_getBE(), 9);
        for (const char* q = t; q && *q;) {
            int a = 0, b = 0;
            if (!strncmp(q, "wear:", 5) && bolts->trySetBoltVisible(0, gL.character, atoi(q + 5), 1))
                bolts->storeVisibleFlags(0, gL.character);
            else if (sscanf(q, "uber:%d:%d", &a, &b) == 2 && a >= 0 && a < 6)
                ((unsigned char*)cBELibrary_profileLib[0][gL.character].mTrickChoices)[PcCtmUberGrab(a) * 6 + 1] =
                    (unsigned char)b;
            else if (sscanf(q, "cheat:%d", &a) == 1) {    // (as Rider Details' select: the interface, submitted)
                cBENewPlayerInterface_setPlayerCheatCharID(NewPlayer(), 0, a);
                cBELibrary_playerDB[0].cCheatCharacterID = (signed char)a;
            }
            else if (!strncmp(q, "save", 4)) {  // the game's profile save meanwhile (Options' save): the own profile
                cBESaveInterface* sv = (cBESaveInterface*)cBE_getInterface_Fv(cBE_getBE(), 5);
                const unsigned char* b = sv ? (const unsigned char*)sv->generateSaveProfile(0) : 0;
                const bool own = b && !memcmp(b + 12, gSaved, sizeof gSaved);
                const bool online = b && !memcmp(b + 12, cBELibrary_profileLib[0], sizeof gSaved);
                HostLog("hub", "customize: test: the profile save holds %s", own && !online
                        ? "the player's own profile 0: ok" : online ? "THE ONLINE CAREER: FAILED" : "other bytes: FAILED");
            }
            q = strchr(q, ',');
            q = q ? q + 1 : 0;
        }
        HostLog("hub", "customize: test steps \"%s\" applied", t);
    }
    Leave(true);
}

int cListNode_isSentinel(cListNode*) __asm__("isSentinel__9cListNode");

/** Text @p t's characters as plain text into @p out. */
static void Plain(const cUIText* t, char* out, int size)
{
    const unsigned short* u = t ? t->getUnicodeString() : 0;
    int n = 0;
    for (; u && u[n] && n < size - 1; n++)
        out[n] = u[n] < 0x80 ? (char)u[n] : '?';
    out[n] = 0;
}

/** Round COLODGE (a test): what is new since this player came in, as the riders' page marks it; what the shop screen
 *  @p top shows, read from its texts: the money, and the attributes in the record's order. */
static void ShopShown(cUIState* top)
{
    if (!gL.on || !top)
        return;
    const PcLodgeSide& me = gView.side[0];
    if (gL.shared && me.haveWas && me.haveNow) {
        const int *was = me.was.attributes, *now = me.now.attributes;
        HostLog("test", "lodge: new since it came in: attributes %d %d %d %d %d %d %d, items %d", now[0] - was[0],
                now[1] - was[1], now[2] - was[2], now[3] - was[3], now[4] - was[4], now[5] - was[5], now[6] - was[6],
                me.items);
    }
    cUIScreen* screen = top->mHashName == kShopAttributes ? static_cast<cFEStateBuyAttrib*>(top)->mpAttribScreen
                                                          : static_cast<cUIScreen*>(top->mScreens.first());
    const char* money = top->mHashName == kShopAttributes ? "CurrentMoney"
                        : top->mHashName == kFESTATE_CHAREQUIP ? "1right"
                        : top->mHashName == kShopTricks ? "have_num" : 0;
    cUIText* t = screen && money ? (cUIText*)screen->getObjectByHashName(GetHashValue32(money)) : 0;
    if (!t)
        return;
    char shown[7][16] = {"", "", "", "", "", "", ""}, name[16], line[120] = "";
    for (int i = 0; top->mHashName == kShopAttributes && i < 7; i++) {
        snprintf(name, sizeof name, "lvl%d", i);
        cUIText* lvl = (cUIText*)screen->getObjectByHashName(GetHashValue32(name));
        const int a = cFEStateBuyAttrib::attributeOrder[i];
        if (lvl && a >= 0 && a < 7)
            Plain(lvl, shown[a], sizeof shown[a]);
    }
    char cash[24];
    Plain(t, cash, sizeof cash);
    for (int i = 0, n = 0; shown[0][0] && i < 7; i++)
        n += snprintf(line + n, sizeof line - n, " %s", shown[i]);
    HostLog("test", "shop %d shows %s%s", top->mHashName, cash, line);
}

/** Round K15 (pc/testctl.cpp's states): the front end's state stack, in the log. */
extern "C" void PcHubTestStates(void)
{
    cUIEngine* ui = SSXApp && SSXApp->RealFE ? SSXApp->RealFE->mpUI : 0;
    int k = 0;
    for (cListNode* n = ui ? ui->mStateStack.mStack.first() : 0; n && !cListNode_isSentinel(n); n = n->mpNext) {
        const cUIState* s = static_cast<const cUIState*>(n);
        HostLog("test", "state %d: hash %#x, mode %d, %s, %s, screen %s", k++, (unsigned)s->mHashName,
                (int)s->mAttrBits.mMode, s->mAttrBits.mEnabled ? "on" : "off",
                s->mAttrBits.mVisible ? "shown" : "hidden", s->mpScreen ? "yes" : "none");
    }
    ShopShown(ui ? static_cast<cUIState*>(ui->mStateStack.mStack.first()) : 0);
}

int PcHubLodgeOrderRequest(void)
{
    return gL.sent;
}
