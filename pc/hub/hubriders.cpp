// pc/hub/hubriders.cpp: the Riders menu (round H1; the user's decision of 2026-12-05, notes/online/HUB.md sections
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
// is player 1's offline profile's: what online gear still needs is in HUB.md section 12.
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
#include "fe/festatecharsetup.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"

#include "../../host/plat/hostlog.h"

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewPlayerInterface_setPlayerCtrlID(void* iface, int rider, int idx);
extern "C" void cBENewPlayerInterface_setPlayerCharID(void* iface, int rider, int id);
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");
extern "C" void cFERiderManager_setHumanCharacter(void* self, int idx, int a2, int a3);
extern "C" void cFECustom_setPlayerCtrlMask(void* self, int rider, unsigned char mask);
extern "C" unsigned char cFECustom_getPlayerCtrlMask(void* self, int a1);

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
/** The rank a new Riders menu focuses (after a Customize), or -1. */
int gFocusRank = -1;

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
    void pick(int c)
    {
        PcHubRiders r = list();
        int other = rankOf(c);
        if (other == mRank)
            return;
        if (other >= 0) {
            PcHubLook t = r.rank[mRank];
            r.rank[mRank] = r.rank[other];
            r.rank[other] = t;
        } else {
            memset(&r.rank[mRank], 0, sizeof r.rank[mRank]);
            r.rank[mRank].character = (signed char)c;
        }
        PcHubSetRiders(r);
    }
    void customize()
    {
        int c = list().rank[mRank].character;
        void* iface = cBE_getInterface_Fv(cBE_getBE(), 1);     // the new-player interface, as character select
        gCustom.on = true;
        gCustom.rank = mRank;
        gCustom.from = mFrom;
        gCustom.character = c;
        gCustom.before = cBENewPlayerInterface_getPlayerCharID(iface, 0);
        gCustom.mask = cFECustom_getPlayerCtrlMask(mpEngine->mpCustom, 0);
        // Setup Character takes the pads of player 1's mask (character select's accept sets it): this page's
        cFECustom_setPlayerCtrlMask(mpEngine->mpCustom, 0, mCtrlBits ? mCtrlBits : (unsigned char)1);
        cBENewPlayerInterface_setPlayerCtrlID(iface, 0, 0);
        cBENewPlayerInterface_setPlayerCharID(iface, 0, c);
        cFERiderManager_setHumanCharacter(&SSXApp->RealFE->mRiderManager, 0, c, 0);
        log("customize %s (rank %d): Setup Character; player 1 rode %d", PcHubCharacterName(c), mRank + 1,
            gCustom.before);
        go(new ("cFEStateCharSetup", 0, 0) cFEStateCharSetup(mpEngine, 0));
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

/**
 * char_setup_event (cFEStateCharSetup::onWidgetEvent): while a Customize is up, back and Continue (misc data 0)
 * return to the Riders menu on the customized rank, with player 1's character restored; the equip screens stay the
 * game's (their back builds Setup Character again, which comes here too). @return 1 when handled
 */
extern "C" int PcHook_char_setup_event(struct cFEStateCharSetup* state, struct cUIThing* widget, unsigned int event)
{
    if (!gCustom.on || !(event == cUIState::kONPREV || (event == cUIState::kONNEXT && widget->mMiscData == 0)))
        return 0;
    gCustom.on = false;
    cBENewPlayerInterface_setPlayerCharID(cBE_getInterface_Fv(cBE_getBE(), 1), 0, gCustom.before);
    cFECustom_setPlayerCtrlMask(state->mpEngine->mpCustom, 0, gCustom.mask);
    state->show3DCharacter(0);
    gFocusRank = gCustom.rank;
    HostLog("hub", "riders: back from Setup Character (%s, rank %d)", PcHubCharacterName(gCustom.character),
            gCustom.rank + 1);
    state->mpEngine->mStateStack.push(PcHubNewRiders(state->mpEngine, gCustom.from));
    return 1;
}
