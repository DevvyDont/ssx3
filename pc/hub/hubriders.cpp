// pc/hub/hubriders.cpp: the Riders menu (round H1; the user's decision of 2026-12-05, docs/online/HUB.md sections
// 11 and 12). Host build only.
//
// "Selecting this will open a new menu that allows a player to pick their riders and rank them from 1-6. This
// determines their priority for which rider they get assigned when playing online. They can also customize their
// riders here." One page (cPCHubPage) in three steps, the two-step pickers of FE_PROPOSAL section 7:
//   1. the list: ranks 1-6, each its rider and its gear; the panel says what the rank means online;
//   2. a rank's actions: Change Rider, Move Up, Move Down, Customize;
//   3. Change Rider: the ten riders in character select's order, the ones already in the list marked with their
//      rank; picking one already in the list swaps the two ranks, so the list stays six distinct riders.
// Customize opens the game's own Setup Character ("09set_char": the outfit, board and equip screens) on that rider,
// as character select's accept does (the back end's player 1 rides it, the front end's rider 0 loads it); its back
// and its Continue return here (hook char_setup_event), and player 1's character is restored. The gear chosen there
// is player 1's offline profile's; round K7 (HUB.md 76): with a hub that offers CTM, Customize opens on a scratch copy
// of the online career instead and sends an equip order (pc/hub/hublodge.cpp).
// Every change is saved at once (PcHubSetRiders: pc/hub.txt in the PC save, and PUT /v1/me/riders). Back walks the
// steps back, then leaves for the hub (or Quick Match, when it opened the menu).
#include <stdio.h>
#include <string.h>

#define HOST 1
#define SKIP_ASM 1      // the game headers here (ssxapp.h) would include the PS2 build's asm labels
#include "hubpage.h"

#include "fe/fecustom.h"
#include "fe/fereal.h"
#include "fe/feridermanager.h"
#include "fe/festatecharselect.h"
#include "fe/festatecharsetup.h"
#include "fe/ferider.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uistatestack.h"
#include "ui/uiscreen.h"
#include "ui/uithing.h"
#include "util/list.h"
#include "be/bedbprofile.h"
#include "be/beinterface.h"
#include "../ui/ui.h"

#include "../../host/plat/hostlog.h"

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void* cBE_getBE();
extern "C" char* getenv(const char* name);
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewPlayerInterface_setPlayerCtrlID(void* iface, int rider, int idx)
    __asm__("setPlayerCtrlID__21cBENewPlayerInterfaceii");
extern "C" void cBENewPlayerInterface_setPlayerCharID(void* iface, int rider, int id)
    __asm__("setPlayerCharID__21cBENewPlayerInterfaceii");
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("getPlayerCharID__C21cBENewPlayerInterfacei");
extern "C" void cFERiderManager_setHumanCharacter(void* self, int idx, int a2, int a3)
    __asm__("setHumanCharacter__15cFERiderManageriii");
extern "C" void cFECustom_setPlayerCtrlMask(void* self, char rider, unsigned char mask)
    __asm__("setPlayerCtrlMask__9cFECustomcUc");
extern "C" unsigned char cFECustom_getPlayerCtrlMask(void* self, char a1) __asm__("getPlayerCtrlMask__C9cFECustomc");
extern "C" int cBENewPlayerInterface_getPlayerCtrlID(void* iface, int rider)
    __asm__("getPlayerCtrlID__C21cBENewPlayerInterfacei");
extern "C" signed char cBENewPlayerInterface_getPlayerCheatCharID(void* iface, int rider)
    __asm__("getPlayerCheatCharID__C21cBENewPlayerInterfacei");
extern "C" void cBENewPlayerInterface_setPlayerCheatCharID(void* iface, int rider, int id)
    __asm__("setPlayerCheatCharID__21cBENewPlayerInterfaceii");
extern "C" cFERider* cFERiderManager_getHuman1(void* self, int a1) __asm__("getHuman1__15cFERiderManageri");
extern "C" void cFERider_setVisible(void* self, int a1) __asm__("setVisible__8cFERideri");
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx) __asm__("setSelectedByIndex__7cUIMenuUc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
extern signed char cFEStateCharSelect_characterOrder[];
extern tBEStatDefault cBELibrary_statDefault[];             // be/belibrary: each character's start and maximum levels
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");

namespace {

const char* const kTabs[] = {"Priority"};
enum { kStepList = 1, kStepRank, kStepPick };
enum { kActChange, kActUp, kActDown, kActCustomize, kActCount };

/** A Customize in progress: Setup Character is up for rank @p rank's rider (char_setup_event brings it back). */
struct Customizing {
    bool on;
    int rank;                   ///< the rank the Riders menu returns to
    int from;                   ///< the Riders menu's parent (PcHubNewRiders)
    int character;              ///< the rider Setup Character shows
    int before;                 ///< player 1's character before (restored on the way back)
    unsigned char mask;         ///< player 1's controller mask before (restored)
} gCustom;
/** The rank a new Riders menu or Riders tab focuses (after a hand-off), or -1. */
int gFocusRank = -1;
/** The rank a Change rider's swap moved (the Riders tab shows it), or -1. */
int gSwapRank = -1;

/** Player 1's choices in the back end and the front end, saved before a hand-off and put back after it. */
struct Player1 {
    int character, ctrl, cheat;
    unsigned char mask;
};

void SavePlayer1(cUIEngine* engine, Player1* p)
{
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 1);     // the new-player interface, as character select
    p->character = cBENewPlayerInterface_getPlayerCharID(iface, 0);
    p->ctrl = cBENewPlayerInterface_getPlayerCtrlID(iface, 0);
    p->cheat = cBENewPlayerInterface_getPlayerCheatCharID(iface, 0);
    p->mask = cFECustom_getPlayerCtrlMask(engine->mpCustom, 0);
}

/** Puts @p p back; @p submit: also into the player table (character select submitted each rider it showed). */
void RestorePlayer1(cUIEngine* engine, const Player1& p, bool submit)
{
    cBEInterface* iface = cBE_getInterface_Fv(cBE_getBE(), 1);
    cBENewPlayerInterface_setPlayerCtrlID(iface, 0, p.ctrl);
    cBENewPlayerInterface_setPlayerCharID(iface, 0, p.character);
    cBENewPlayerInterface_setPlayerCheatCharID(iface, 0, p.cheat);
    if (submit)
        iface->submit();
    cFECustom_setPlayerCtrlMask(engine->mpCustom, 0, p.mask);
}

/** A Change rider in progress (character select is up for rank @p rank; the char_select_* hooks act while on). */
struct Changing {
    bool on;
    cFEStateCharSelect* state;  ///< the character select it opened (its overlay fades out with it), or 0
    int rank;
    int highlight;              ///< the character focused in the names menu
    int leaveFrame;             ///< pc/ui's clock when it left (-1: up)
    Player1 before;
} gChange = {false, 0, 0, 0, -1, {0, 0, 0, 0}};

const char* const kOrdinal[kPcHubSlots] = {"1st", "2nd", "3rd", "4th", "5th", "6th"};

/** 1 when look @p l wears only the character's default gear. */
bool DefaultGear(const PcHubLook& l)
{
    for (int k = 0; k < kPcHubLookItems; k++)
        if (l.items[k])
            return false;
    return true;
}

struct cPCHubRiders : public cPCHubPage {
    cPCHubRiders(cUIEngine* engine, int from)
        : cPCHubPage(engine, "Riders", "riders", kTabs, 1), mFrom(from), mStep(kStepList), mRank(0),
          mFocus(gFocusRank)
    {
        focusAfterIntro(mFocus >= 0 ? mFocus : 0);
        gFocusRank = -1;
    }

    const PcHubRiders& list() { return PcHubGetRiders(); }
    /** The rank of character @p c in the list, or -1. */
    int rankOf(int c)
    {
        for (int i = 0; i < kPcHubSlots; i++)
            if (list().rank[i].character == c)
                return i;
        return -1;
    }

    virtual int rowCount(int)
    {
        return mStep == kStepList ? kPcHubSlots : mStep == kStepRank ? kActCount : kPcHubCharacters;
    }
    virtual const char* rowLabel(int, int row)
    {
        char* b = label(row);
        static const char* const kActs[kActCount] = {"Change Rider", "Move Up", "Move Down", "Customize"};
        if (mStep == kStepList)
            snprintf(b, kLineMax, "%d   %s", row + 1, PcHubCharacterName(list().rank[row % kPcHubSlots].character));
        else if (mStep == kStepRank)
            snprintf(b, kLineMax, "%s", row < kActCount ? kActs[row] : "");
        else
            snprintf(b, kLineMax, "%s", PcHubCharacterName(PcHubCharacterAt(row)));
        return b;
    }
    virtual int rowChoices(int, int row, sPlatChoice* out, int max, int* current)
    {
        char buf[24];
        buf[0] = 0;
        if (mStep == kStepList) {
            snprintf(buf, sizeof buf, "%s", DefaultGear(list().rank[row % kPcHubSlots]) ? "Default gear" : "Custom");
        } else if (mStep == kStepRank) {
            if (row == kActChange)
                snprintf(buf, sizeof buf, "%s", PcHubCharacterName(list().rank[mRank].character));
        } else {
            int r = rankOf(PcHubCharacterAt(row));
            if (r >= 0)
                snprintf(buf, sizeof buf, "%s", kOrdinal[r]);
        }
        return value(out, max, current, buf);
    }
    virtual bool rowActive(int, int row)
    {
        if (mStep == kStepRank)
            return (row != kActUp || mRank > 0) && (row != kActDown || mRank < kPcHubSlots - 1);
        return true;
    }
    virtual bool rowSelectable(int tab, int row) { return rowActive(tab, row); }
    virtual void selectRow(int, int row)
    {
        if (mStep == kStepList) {
            mRank = row;
            step(kStepRank, 0);
        } else if (mStep == kStepRank) {
            if (row == kActChange)
                step(kStepPick, indexOf(list().rank[mRank].character));
            else if (row == kActUp || row == kActDown)
                move(row == kActUp ? -1 : 1);
            else
                customize();
        } else {
            pick(PcHubCharacterAt(row));
            step(kStepRank, kActChange);
        }
    }
    static int indexOf(int c)
    {
        for (int i = 0; i < kPcHubCharacters; i++)
            if (PcHubCharacterAt(i) == c)
                return i;
        return 0;
    }
    void step(int s, int focus)
    {
        mStep = s;
        reopen(focus);
        log("step %d, rank %d", s, mRank + 1);
    }
    /** Moves the rank shown @p delta places (swapping with its neighbour); the actions follow it. */
    void move(int delta)
    {
        int to = mRank + delta;
        if (to < 0 || to >= kPcHubSlots)
            return;
        PcHubRiders r = list();
        PcHubLook t = r.rank[mRank];
        r.rank[mRank] = r.rank[to];
        r.rank[to] = t;
        PcHubSetRiders(r);
        mRank = to;
        reopen(delta < 0 ? (mRank > 0 ? kActUp : kActDown) : (mRank < kPcHubSlots - 1 ? kActDown : kActUp));
    }
    /** Puts character @p c at the rank shown; a character already in the list swaps places with it. */
    void pick(int c) { PcHubRidersPut(mRank, c); }

    void customize()
    {
        go(PcHubCustomize(mpEngine, mRank, mFrom, mCtrlBits));
    }

    virtual void rowHelp(int, int row, char* buf, int size)
    {
        if (mStep == kStepList) {
            snprintf(buf, size, "Cross: change, move or customize your %s rider.", kOrdinal[row % kPcHubSlots]);
        } else if (mStep == kStepRank) {
            static const char* const kHelp[kActCount] = {"Pick another rider for this rank.",
                                                         "Swap with the rank above.", "Swap with the rank below.",
                                                         "Choose this rider's outfit and board."};
            snprintf(buf, size, "%s", row < kActCount ? kHelp[row] : "");
        } else {
            int c = PcHubCharacterAt(row), r = rankOf(c);
            if (r == mRank)
                snprintf(buf, size, "%s is your %s rider.", PcHubCharacterName(c), kOrdinal[mRank]);
            else if (r >= 0)
                snprintf(buf, size, "%s is your %s rider: picking swaps the two.", PcHubCharacterName(c),
                         kOrdinal[r]);
            else
                snprintf(buf, size, "Make %s your %s rider.", PcHubCharacterName(c), kOrdinal[mRank]);
        }
    }
    virtual int panel(char* heading, char (*lines)[kLineMax])
    {
        int n = 0;
        int rank = mStep == kStepList ? focusedRow() % kPcHubSlots : mRank;
        int c = mStep == kStepPick ? PcHubCharacterAt(focusedRow()) : list().rank[rank].character;
        snprintf(heading, kLineMax, "%s", PcHubCharacterName(c));
        if (mStep == kStepPick) {
            int r = rankOf(c);
            snprintf(lines[n++], kLineMax, r >= 0 ? "In your list: %s" : "Not in your list", r >= 0 ? kOrdinal[r] : "");
            lines[n++][0] = 0;
        } else {
            snprintf(lines[n++], kLineMax, "Your %s rider", kOrdinal[rank]);
            snprintf(lines[n++], kLineMax, "Gear: %s", DefaultGear(list().rank[rank]) ? "default" : "custom");
            lines[n++][0] = 0;
        }
        snprintf(lines[n++], kLineMax, "#Online");
        snprintf(lines[n++], kLineMax, "You get your highest-ranked");
        snprintf(lines[n++], kLineMax, "rider no one ahead of you");
        snprintf(lines[n++], kLineMax, "has: the riders ready first,");
        snprintf(lines[n++], kLineMax, "or queued first, pick first.");
        snprintf(lines[n++], kLineMax, "One of your six is always");
        snprintf(lines[n++], kLineMax, "free.");
        return n;
    }
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event)
    {
        if (event == cUIState::kONGAINFOCUS)
            refresh();                      // the panel follows the focused rank / rider
        cPCHubPage::onWidgetEvent(widget, event);
    }
    virtual bool onBack()
    {
        if (mStep == kStepList)
            return false;
        if (mStep == kStepPick)
            step(kStepRank, kActChange);
        else
            step(kStepList, mRank);
        return true;
    }
    virtual cUIState* backState() { return mFrom == 1 ? PcHubNewQuickMatch(mpEngine) : PcHubNewHub(mpEngine, 3); }

    int mFrom;
    int mStep;
    int mRank;
    int mFocus;                     ///< the rank focused once the intro has run (-1: the first)
};

} // namespace

cUIState* PcHubNewRiders(cUIEngine* engine, int from)
{
    return new ("cPCHubRiders", 0, 0) cPCHubRiders(engine, from);
}

cUIState* PcHubCustomize(cUIEngine* engine, int rank, int from, unsigned char ctrlBits)
{
    int c = PcHubGetRiders().rank[rank % kPcHubSlots].character;
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 1);         // the new-player interface, as character select
    const int before = cBENewPlayerInterface_getPlayerCharID(iface, 0);
    const unsigned char mask = cFECustom_getPlayerCtrlMask(engine->mpCustom, 0);
    if (PcHubCtmLooksOnline()) {
        // round K7 (HUB.md 76): online gear comes from the online career: Setup Character on a scratch copy of it
        // (pc/hub/hublodge.cpp), the changes sent as an equip order; the offline save is never written here
        char why[120];
        if (!PcHubOnlineCustomizeOpen(engine, c, why, sizeof why)) {
            HostLog("hub", "riders: customize %s: %s", PcHubCharacterName(c), why);
            PcHubToastNow(why, kPcUiToneInfo);
            return 0;
        }
    }
    gCustom.on = true;
    gCustom.rank = rank;
    gCustom.from = from;
    gCustom.character = c;
    gCustom.before = before;
    gCustom.mask = mask;
    // Setup Character takes the pads of player 1's mask (character select's accept sets it): the opener's
    cFECustom_setPlayerCtrlMask(engine->mpCustom, 0, ctrlBits ? ctrlBits : (unsigned char)1);
    cBENewPlayerInterface_setPlayerCtrlID(iface, 0, 0);
    cBENewPlayerInterface_setPlayerCharID(iface, 0, c);
    cFERiderManager_setHumanCharacter(&SSXApp->RealFE->mRiderManager, 0, c, 0);
    HostLog("hub", "riders: customize %s (rank %d): Setup Character; player 1 rode %d", PcHubCharacterName(c),
            rank + 1, gCustom.before);
    PcHubSetBusy(true);                 // round S3 (SOCIAL.md 4.8): the party sees "Customizing"
    return new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(engine, 0);
}

int PcHubRidersPut(int rank, int c)
{
    PcHubRiders r = PcHubGetRiders();
    int other = -1;
    for (int i = 0; i < kPcHubSlots; i++)
        if (r.rank[i].character == c)
            other = i;
    if (rank < 0 || rank >= kPcHubSlots || other == rank)
        return -2;
    if (other >= 0) {
        PcHubLook t = r.rank[rank];
        r.rank[rank] = r.rank[other];
        r.rank[other] = t;
    } else {
        memset(&r.rank[rank], 0, sizeof r.rank[rank]);
        r.rank[rank].character = (signed char)c;
    }
    PcHubSetRiders(r);
    return other;
}

int PcHubRidersReturn(int* rank, int* swapped)
{
    gChange.state = 0;                  // the hub is up: no character select of ours is left on screen
    PcHubSetBusy(false);                // round S3: back from Setup Character or character select
    *rank = gFocusRank, *swapped = gSwapRank;
    gFocusRank = gSwapRank = -1;
    return *rank >= 0;
}

cUIState* PcHubChangeRider(cUIEngine* engine, int rank)
{
    int c = PcHubGetRiders().rank[rank % kPcHubSlots].character;
    PcHubSetBusy(true);                 // round S3 (SOCIAL.md 4.8): the party sees "Customizing"
    gChange.on = true;
    gChange.state = 0;
    gChange.rank = rank % kPcHubSlots;
    gChange.highlight = c;
    gChange.leaveFrame = -1;
    SavePlayer1(engine, &gChange.before);
    // character select opens on player 1's character (its onGainFocus finds it in the names menu): this rank's
    cBENewPlayerInterface_setPlayerCharID(cBE_getInterface_Fv(cBE_getBE(), 1), 0, c);
    HostLog("hub", "riders: change rider for pick %d (%s): character select", rank + 1, PcHubCharacterName(c));
    return new ("cFEStateCharSelect", 0, 0) cFEStateCharSelect(engine, 0);
}

/**
 * char_setup_event (cFEStateCharSetup::onWidgetEvent): while a Customize is up, back and Continue (misc data 0)
 * return to the Riders menu or the hub's Riders tab on the customized rank, with player 1's character restored; the
 * equip screens stay the game's (their back builds Setup Character again, which comes here too).
 * @return 1 when handled
 */
extern "C" int PcHook_char_setup_event(struct cFEStateCharSetup* state, struct cUIThing* widget, unsigned int event)
{
    if (!gCustom.on || !(event == cUIState::kONPREV || (event == cUIState::kONNEXT && widget->mMiscData == 0)))
        return 0;
    gCustom.on = false;
    PcHubOnlineCustomizeLeave();            // round K7: the equip order, the offline profile put back
    cBENewPlayerInterface_setPlayerCharID(cBE_getInterface_Fv(cBE_getBE(), 1), 0, gCustom.before);
    cFECustom_setPlayerCtrlMask(state->mpEngine->mpCustom, 0, gCustom.mask);
    state->show3DCharacter(0);
    gFocusRank = gCustom.rank;
    gSwapRank = -1;
    HostLog("hub", "riders: back from Setup Character (%s, rank %d)", PcHubCharacterName(gCustom.character),
            gCustom.rank + 1);
    if (gCustom.from == kPcHubFromRidersTab)
        state->mpEngine->mStateStack.push(PcHubNewHub(state->mpEngine, 3));
    else
        state->mpEngine->mStateStack.push(PcHubNewRiders(state->mpEngine, gCustom.from));
    return 1;
}

namespace {

/**
 * Character select's pick and back: player 1 put back, the rider hidden, the Riders tab on @p rank. @p wipe: called
 * from pc/ui's frame (the mouse, the prompt bar), not the game's menu event, so the FE's wipe is started here too.
 */
void LeaveCharSelect(cFEStateCharSelect* state, int picked, bool wipe)
{
    gChange.on = false;
    gChange.leaveFrame = (int)PcUiNowMs();
    RestorePlayer1(state->mpEngine, gChange.before, true);
    cFERider_setVisible(cFERiderManager_getHuman1(&SSXApp->RealFE->mRiderManager, state->mUserNum), 0);
    state->mbDraw3D = 0;
    gFocusRank = gChange.rank;
    gSwapRank = -1;
    if (picked >= 0) {
        int before = PcHubGetRiders().rank[gChange.rank].character;
        int other = PcHubRidersPut(gChange.rank, picked);
        char line[96];
        if (other == -2)
            snprintf(line, sizeof line, "No change: %s stays your pick %d.", PcHubCharacterName(picked),
                     gChange.rank + 1);
        else if (other >= 0)
            snprintf(line, sizeof line, "%s is your pick %d; %s moves to pick %d.", PcHubCharacterName(picked),
                     gChange.rank + 1, PcHubCharacterName(before), other + 1);
        else
            snprintf(line, sizeof line, "%s is your pick %d.", PcHubCharacterName(picked), gChange.rank + 1);
        gSwapRank = other >= 0 ? other : -1;
        PcHubToastNow(line, kPcUiToneInfo);
        HostLog("hub", "riders: change rider: %s", line);
    } else {
        HostLog("hub", "riders: change rider cancelled (pick %d stays %s)", gChange.rank + 1,
                PcHubCharacterName(PcHubGetRiders().rank[gChange.rank].character));
    }
    if (wipe)
        PcHubGo(state, PcHubNewHub(state->mpEngine, 3));
    else
        state->mpEngine->mStateStack.push(PcHubNewHub(state->mpEngine, 3));
}

/** Logs character select's top-level widgets once (their hashes and places: which ones the overlay hides). */
void LogWidgets(cFEStateCharSelect* state)
{
    static bool done;
    if (done || !state->mpScreen || !getenv("SSX3_UI_WIDGETS"))
        return;
    done = true;
    cList& list = state->mpScreen->mRootGroup.mList;
    for (cListNode* n = list.first(); n && !cListNode_isSentinel(n); n = n->mpNext) {
        cUIThing* t = static_cast<cUIThing*>(n);
        HostLog("hub", "charselect widget 0x%08X at %.0f, %.0f, visible %d", (unsigned)t->mHashName,
                t->mPosition.x, t->mPosition.y, t->isVisible() ? 1 : 0);
    }
}

void LeaveCharSelect(cFEStateCharSelect* state, int picked, bool wipe);
void StepCharSelect(cFEStateCharSelect* state, int step);

/**
 * Change rider's pc/ui frame over character select (char_select_render): the pick panel and the prompt bar. @p rank
 * the pick being changed, @p highlight the character focused, @p leftAt pc/ui's clock when it left (-1: up).
 */
void CharSelectFrame(cFEStateCharSelect* state, int rank, int highlight, int leftAt)
{
    LogWidgets(state);
    PcUiBegin();
    float out = leftAt < 0 ? 1.0f : 1.0f - (float)(PcUiNowMs() - (unsigned)leftAt) / 200.0f;
    PcUiSetOpacity(out < 0.0f ? 0.0f : out);
    PcUiRect safe = PcUiSafe();
    float in = PcUiAppear("cs", 220.0f);
    in = 1.0f - (1.0f - in) * (1.0f - in);
    const PcHubRiders& list = PcHubGetRiders();
    int at = -1;
    for (int i = 0; i < kPcHubSlots; i++)
        if (list.rank[i].character == highlight)
            at = i;
    int preview[kPcHubSlots];
    for (int i = 0; i < kPcHubSlots; i++)
        preview[i] = list.rank[i].character;
    if (at >= 0) {
        preview[at] = preview[rank];
        preview[rank] = highlight;
    } else {
        preview[rank] = highlight;
    }
    char head[48], line[96], help[160];
    snprintf(head, sizeof head, "Pick %d", rank + 1);
    if (at == rank)
        snprintf(line, sizeof line, "%s is your pick %d: no change.", PcHubCharacterName(highlight), rank + 1);
    else if (at >= 0)
        snprintf(line, sizeof line, "%s swaps with your pick %d.", PcHubCharacterName(highlight), at + 1);
    else
        snprintf(line, sizeof line, "%s replaces %s.", PcHubCharacterName(highlight),
                 PcHubCharacterName(list.rank[rank].character));
    snprintf(help, sizeof help, "%s The right stick turns the rider.", line);
    // the game's bio line ("help text") and its button help ("btext" and its pictures) give way to the panel and the
    // prompt bar (Options and Load game do nothing online)
    static const int kHide[] = {0x03277174, 0x0069ACF4, 0x092566F3};
    for (cListNode* n = state->mpScreen ? state->mpScreen->mRootGroup.mList.first() : 0;
         n && !cListNode_isSentinel(n); n = n->mpNext) {
        cUIThing* t = static_cast<cUIThing*>(n);
        for (unsigned i = 0; i < sizeof kHide / sizeof kHide[0]; i++)
            if (t->mHashName == kHide[i])
                t->setVisible(0);
    }
    // the pick panel: bottom right, in the band the button help held, clear of the names row and the rider
    float w = safe.w * 0.42f > 700.0f ? 700.0f : safe.w * 0.42f, h = 106.0f;
    PcUiRect r = {safe.x + safe.w - w + (1.0f - in) * 60.0f, 1080.0f - 108.0f - 6.0f - h, w, h};
    PcUiShadow(r, PcUiAlpha(0x40000000u, in), 0.0f, 14.0f);
    PcUiPanel(r, in);
    float x = r.x + 20.0f, y = r.y + 10.0f;
    PcUiText(x, y, 30.0f, PcUiAlpha(kPcUiWhite, in), head, 0);
    float hx = x + PcUiTextWidth(30.0f, head) + 16.0f;
    float room = r.x + w - 20.0f - 2.0f * 46.0f - 10.0f - hx;
    float ls = PcUiTextWidth(21.0f, line) > room ? 21.0f * room / PcUiTextWidth(21.0f, line) : 21.0f;
    PcUiText(hx, y + 6.0f + 0.5f * (21.0f - ls), ls, PcUiAlpha(kPcUiMuted, in), line, 0);
    // the selector (the mouse: its arrows and the wheel step through the riders; the pad's left / right are the
    // game's); the prompt bar's Choose reaches it as Confirm
    PcUiRect sel = {r.x + w - 20.0f - 2.0f * 46.0f - 6.0f, y, 2.0f * 46.0f + 6.0f, 34.0f};
    PcUiItemState st = PcUiItem("cs-pick", sel, kPcUiFlip | kPcUiDefault, help);
    PcUiRect prev = {sel.x, sel.y, 46.0f, sel.h}, next = {sel.x + 52.0f, sel.y, 46.0f, sel.h};
    int clicked = PcUiClicked(prev) ? -1 : PcUiClicked(next) ? 1 : PcUiClicked(sel) ? 2 : 0;
    for (int k = 0; k < 2; k++) {
        PcUiRect b = k ? next : prev;
        PcUiBox(b, PcUiAlpha(0x18FFFFFFu, in), PcUiAlpha(0x18FFFFFFu, in), false, -8.0f,
                PcUiAlpha(0x52F5D678u, in), 2.0f);
        PcUiText(b.x + 0.5f * b.w, b.y + 3.0f, 26.0f, PcUiAlpha(kPcUiWhite, in), k ? ">" : "<",
                 kPcUiAlignCentre | kPcUiBold);
    }
    if (st.flip)
        StepCharSelect(state, st.flip);
    else if (st.activated && (clicked == -1 || clicked == 1))
        StepCharSelect(state, clicked);
    else if (st.activated && !clicked && leftAt < 0) {
        LeaveCharSelect(state, highlight, true);    // Choose on the prompt bar
        leftAt = (int)PcUiNowMs();
    }
    // the six picks as they would be: the new rider orange, a swap amber
    y += 42.0f;
    float cw = (w - 40.0f - 5.0f * 8.0f) / 6.0f;
    float ns = 19.0f;
    for (int i = 0; i < kPcHubSlots; i++) {
        float nw = PcUiTextWidth(19.0f, PcHubCharacterName(preview[i]));
        if (nw > cw - 14.0f && 19.0f * (cw - 14.0f) / nw < ns)
            ns = 19.0f * (cw - 14.0f) / nw;         // one size for all six: the longest name fits
    }
    for (int i = 0; i < kPcHubSlots; i++) {
        PcUiRect c = {x + i * (cw + 8.0f), y, cw, 46.0f};
        bool isNew = i == rank, isSwap = at >= 0 && at != rank && i == at;
        unsigned int edge = isNew ? kPcUiOrange : isSwap ? kPcUiAmber : 0x4DF5D678u;
        unsigned int fill = isNew ? 0x50226AFFu : isSwap ? 0x383DC2FFu : 0x14FFFFFFu;
        PcUiBox(c, PcUiAlpha(fill, in), PcUiAlpha(fill, in), false, -10.0f, PcUiAlpha(edge, in),
                isNew || isSwap ? 3.0f : 2.0f);
        char n[4];
        snprintf(n, sizeof n, "%d", i + 1);
        PcUiText(c.x + 7.0f, c.y + 3.0f, 17.0f, PcUiAlpha(kPcUiSmall, in), n, kPcUiBold);
        PcUiText(c.x + 0.5f * cw, c.y + 46.0f - 8.0f - ns, ns, PcUiAlpha(kPcUiWhite, in),
                 PcHubCharacterName(preview[i]), kPcUiAlignCentre | kPcUiBold);
    }
    if (leftAt < 0 && PcUiTake(kPcUiBack))
        LeaveCharSelect(state, -1, true);
    static const int kActions[2] = {kPcUiConfirm, kPcUiBack};
    static const char* const kLabels[2] = {"Choose", "Back"};
    PcUiPromptBar(PcUiHelp(), kActions, kLabels, 2);
    PcUiEnd();
}

/** The highlighted name in character select's names menu moves by @p step (the overlay's arrows, the wheel). */
void StepCharSelect(cFEStateCharSelect* state, int step)
{
    cUIThing* menu = cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32("Menu"));
    int at = 0;
    for (int i = 0; i < kPcHubCharacters; i++)
        if (cFEStateCharSelect_characterOrder[i] == gChange.highlight)
            at = i;
    if (menu)
        cUIMenu_setSelectedByIndex(menu, (unsigned char)((at + step + kPcHubCharacters) % kPcHubCharacters));
}

} // namespace

/**
 * char_select_event (cFEStateCharSelect::onWidgetEvent): while a Change rider is up, the pick (Cross on a name)
 * and back return to the hub's Riders tab; Options (Square) and Load game (Circle) do nothing; a name taking the
 * focus is noted for the pick panel, and the game shows it (its stats, the rider). @return 1 when handled
 */
extern "C" int PcHook_char_select_event(struct cFEStateCharSelect* state, struct cUIThing* widget, unsigned int event)
{
    if (!gChange.on)
        return 0;
    gChange.state = state;
    int index = widget->mMiscData;
    int c = index >= 0 && index < kPcHubCharacters ? cFEStateCharSelect_characterOrder[index] : -1;
    switch (event) {
    case cUIState::kONGAINFOCUS:
        if (c >= 0)
            gChange.highlight = c;
        return 0;
    case cUIState::kONNEXT:
        if (c >= 0)
            LeaveCharSelect(state, c, false);
        return 1;
    case cUIState::kONPREV:
        LeaveCharSelect(state, -1, false);
        return 1;
    case cUIState::kONOPTION:
    case cUIState::kONMISC:
        return 1;
    default:
        return 0;
    }
}

/**
 * char_select_stats (cFEStateCharSelect::updateWidget): while a Change rider is up, the stats panel shows the online
 * rule (HUB.md section 13): each attribute at the character's maximum (tBEStatDefault's levels, 5 points each).
 */
extern "C" void PcHook_char_select_stats(struct cFEStateCharSelect* state, int character, int* stats)
{
    (void)state;
    if (!gChange.on || character < 0 || character >= kPcHubCharacters)
        return;
    const tBEStatDefault& m = cBELibrary_statDefault[character];
    const signed char order[7] = {m.cMaxAccel, m.cMaxEdging, m.cMaxSpeed, m.cMaxSpin, m.cMaxStability,
                                  m.cMaxToughness, m.cMaxTrick};    // updateWidget's: NumAttr0 .. 6
    for (int i = 0; i < 7; i++)
        stats[i] = order[i] * 5;
}

/**
 * char_select_render (cFEStateCharSelect::onRender2D): Change rider's online frame over the game's screen: the
 * pick panel (the pick being changed, the six picks with the new rider in orange and a swap in amber, the online
 * stats rule) and the online prompt bar; the game's own help and description are hidden. Fades out as it leaves.
 */
extern "C" void PcHook_char_select_render(struct cFEStateCharSelect* state)
{
    if (!gChange.on && gChange.state != state)
        return;
    gChange.state = state;
    CharSelectFrame(state, gChange.rank, gChange.highlight, gChange.on ? -1 : gChange.leaveFrame);
}
