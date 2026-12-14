// pc/fe/trackpacks.cpp: the "Track Packs" menu for imported tracks (rounds FE2, TP, FE3; docs/tracks/FE.md section 1).
// Host build only.
//
// Select Peak gets a 4th row, "Track Packs": the map template's spare "Mountain" row (FE.LUI), which setupPeakInfo
// hides at the front end's style. Hook track_packs_row shows and labels it after each setupPeakInfo (setupLayout's
// Select Peak case), at style 0 in the offline front end only: the online challenge's map, the in-game styles and the
// retail rows stay as they are. Accepting it (hook track_packs_select) opens the menu, cPCStateTrackPacks.
//
// Round FE3 (the user's design, approved on round TH's mockups): the menu is the online track browser's card grid
// (pc/ui/uibrowser.h, the pieces both share; HUB.md section 37) on pc/ui over the front end's backdrop, as the online
// screens draw (the game's "11my_rules" screen for its backdrop and transitions, state id 20 as My Rules):
//   - tabs SSX Tricky / SSX (2000) / Custom (L1 / R1, a click); it opens on the first pack with courses;
//   - the filters Mode (All, or one mode: a pick plays it at once, no pop-out; a course it cannot start there is
//     greyed with the reason on the help line) and Riders (All, With AI: Race and the Rival Challenge, Alone: the
//     others), both on All each time the menu opens;
//   - the courses' cards, grouped under their first mode's heading (Race, Slopestyle, Big Air, ... Free Ride), in the
//     pack's order: the course's thumbnail (pc/tracks/thumbs.h, made on this PC), else its loading picture from the
//     disc, else an empty box; the name shrunk to fit; the modes' count; whole lines scroll after the focus;
//   - a pick opens the mode pop-out (the course's modes; one the port cannot start yet greyed, its reason on the help
//     line, refused with the error sound), and the chosen mode starts as before (PcPacksStart: Snow Jam's event
//     through location 22), then the front end goes on as the map's event accept does: My Rules, or Bragging Rights
//     in Multi Play (cFECustom::getNextState for the map's state, 19); a Free Ride takes My Rules' own next state;
//   - round TP's pack actions in a bar at the sheet's foot on the SSX Tricky and SSX (2000) tabs when the converter is
//     there (pc/tracks/packman.h): "Add from disc", "Choose disc...", "Adding 3/11" (Confirm cancels; a progress line),
//     "Update courses", "Add the rest", "Remove courses" (twice: "Really remove?"), "Looking..." / "Waiting..."; the
//     bar's text is the pack's last outcome or problem, else what the focused action does; converted courses appear
//     at once;
//   - Back closes the pop-out, else goes to Select Peak (cFECustom::getPrevState for state 20); back from My Rules /
//     Bragging Rights (hook track_packs_back) and the end of a free ride or a Slopestyle (hook track_packs_return)
//     open the menu on that course's pop-out, that mode focused.
// The help line names the focused course, its game and its modes ("Garibaldi, SSX Tricky: Race, Slopestyle, Free
// Ride."); an empty tab says how its courses come (no course's line is left over from another tab).
#include <stdio.h>
#include <string.h>

#define HOST 1
#include "pc_hook.h"

#include "fe/fecustom.h"
#include "fe/festate.h"
#include "fe/festateload.h"
#include "fe/festatetransition.h"
#include "fe/uitemplatemap.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#include "ui/uithing.h"
#include "util/list.h"

#include "../../host/plat/hostlog.h"
#include "../hub/hubui.h"
#include "../tracks/packman.h"
#include "../tracks/packs.h"
#include "../ui/ui.h"
#include "../ui/uibrowser.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
int cUIScreen_getFrameByLabel(cUIScreen* self, int hash) __asm__("cUIScreen_getFrameByLabel__FP9cUIScreeni");
extern "C" void cUIState_showObjSafe(void* self, char* name);
extern "C" void cUIState_hideObjSafe(void* self, char* name);
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewPlayerInterface_getPlayerCtrlID(void* self, int player);
extern "C" void cFECustom_setPlayerCtrlMask(void* self, int player, unsigned char mask);
extern "C" void PcFeMenuMusic(const char* page);    // pc/hub/hubrace.cpp (round AU)
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern unsigned int cUITemplate_MAP_mMapStyle;
extern unsigned int cUITemplate_MAP_mMapState;
extern int cFEStateNet_fePath;

namespace {

/** The page's id: My Rules' (cFECustom::getPrevState(20) builds Select Peak's map, as My Rules' back does). */
const int kPageId = 20;
/** The map's state id: cFECustom::getNextState(19) gives My Rules, or Bragging Rights in Multi Play. */
const int kMapId = 19;
/** The map's spare peak row, its misc data 3 (cUITemplate_MAP::setupMenus). */
const char kRow[] = "Mountain";
const char kRowLabel[] = "Track Packs";
const char kRowHelp[] = "Imported tracks: SSX (2000), SSX Tricky and custom.";
/** The tabs in the user's order (round TH's mockups): the packs they show. */
const int kTabPack[kPcPackCount] = {kPcPackTricky, kPcPackSsx, kPcPackCustom};
/** The sheet (canvas units), as the online browser's; the pack bar at its foot. */
const float kTop = 112.0f, kBottom = 948.0f, kBarH = 100.0f;     // (the bar: its caption + 3 lines)

/** The Riders filter: who rides a mode with you. */
enum { kRidersAll = 0, kRidersAi = 1, kRidersAlone = 2, kRidersCount = 3 };
const char* const kRidersNames[kRidersCount] = {"All", "With AI", "Alone"};
const unsigned int kAllModes = (1u << kPcModeCount) - 1;
/** The modes the Riders filter @p riders keeps: With AI, a Race and the Rival Challenge (1v1); Alone, the others. */
unsigned int RidersMask(int riders)
{
    const unsigned int ai = 1u << kPcModeRace | 1u << kPcModeRival;
    return riders == kRidersAi ? ai : riders == kRidersAlone ? kAllModes & ~ai : kAllModes;
}

/**
 * The group (a heading) of course @p t: its first mode in the modes' order among those the filters show (@p shown),
 * else its first mode (Free Ride's when it lists none). Untracked under "With AI riders" is a Rival Challenge card.
 */
int GroupOf(const PcPackTrack* t, unsigned int shown)
{
    for (int m = 0; m < kPcModeCount; m++)
        if ((t->modes & shown) >> m & 1)
            return m;
    for (int m = 0; m < kPcModeCount; m++)
        if (t->modes >> m & 1)
            return m;
    return kPcModeFreeRide;
}

/** The modes of @p modes (a mask), in order, into @p out. @return the count */
int Modes(unsigned int modes, int* out)
{
    int n = 0;
    for (int k = 0; k < kPcModeCount; k++)
        if (modes >> k & 1)
            out[n++] = k;
    return n;
}

/** Round TP: a pack's action (the pack bar's buttons, when the Track Packs manager runs). */
enum Act {
    kActAdd,                        ///< convert from the known image
    kActPick,                       ///< the file dialog
    kActProgress,                   ///< the converter runs (Confirm cancels)
    kActUpdate,                     ///< converted by another version: convert again
    kActMissing,                    ///< some courses missing: convert the rest
    kActRemove,                     ///< delete the converted courses (Confirm twice)
    kActScan,                       ///< still looking for the images (not selectable)
    kActPicking                     ///< the file dialog is open (not selectable)
};
enum { kMaxActs = 4 };

/** The actions of pack @p pack into @p out (and the pack's state into @p info). @return their count */
int Actions(int pack, int* out, PcPackmanInfo* info)
{
    int n = 0;
    memset(info, 0, sizeof *info);
    if ((pack != kPcPackSsx && pack != kPcPackTricky) || !PcPackmanAvailable())
        return 0;
    PcPackmanGet(pack, info);
    if (info->state == kPcPackmanConverting) {
        out[n++] = kActProgress;
        return n;
    }
    if (info->picking) {
        out[n++] = kActPicking;
        return n;
    }
    bool image = info->image && !info->imageGone;
    if (info->state == kPcPackmanNone) {
        if (image)
            out[n++] = kActAdd;
        else if (info->scanning)
            out[n++] = kActScan;
        out[n++] = kActPick;
        return n;
    }
    if (info->state == kPcPackmanOutdated)
        out[n++] = image ? kActUpdate : kActPick;
    else if (info->state == kPcPackmanPartial)
        out[n++] = image ? kActMissing : kActPick;
    out[n++] = kActRemove;
    return n;
}

/**
 * What action @p act of pack @p pack does, or the pack's last outcome or problem (round TP's info panel; the pack bar's
 * text), into @p d.
 */
void Describe(int pack, int act, const PcPackmanInfo& info, char* d, int size)
{
    const char* name = PcPacksName(pack);
    if (info.message[0] && act != kActProgress && act != kActPicking) {
        snprintf(d, size, "%s", info.message);
        return;
    }
    d[0] = 0;
    switch (act) {
    case kActAdd:
        if (info.imageFound)
            snprintf(d, size, "Found %s next to your SSX 3 disc. Press X to add its %d courses (about %u MB, a few "
                     "minutes).", name, info.courses, pack == kPcPackTricky ? 400u : 210u);
        else
            snprintf(d, size, "Your %s disc image (%.40s). Press X to add its %d courses (about %u MB, a few "
                     "minutes).", name, info.imageName, info.courses, pack == kPcPackTricky ? 400u : 210u);
        break;
    case kActPick:
        if (info.imageGone)
            snprintf(d, size, "Your %s disc image is not where it was. Choose it again: an .iso, or a .bin with "
                     "its .cue.", name);
        else
            snprintf(d, size, "Choose your %s disc image (USA): an .iso, or a .bin with its .cue. It is only "
                     "read, never copied.", name);
        break;
    case kActProgress:
        if (info.current[0])
            snprintf(d, size, "Converting %s: %d of %d. Press X to cancel; the courses already done stay.",
                     info.current, info.done + 1 > info.total ? info.total : info.done + 1, info.total);
        else
            snprintf(d, size, "Converting: %d of %d done. Press X to cancel; the courses already done stay.",
                     info.done, info.total);
        break;
    case kActUpdate:
        snprintf(d, size, "These %d courses were converted by an older version of the game. Press X to convert "
                 "them again from your disc (a few minutes).", info.have);
        break;
    case kActMissing:
        snprintf(d, size, "%d of %d courses are here. Press X to convert the other %d from your disc.", info.have,
                 info.courses, info.courses - info.have);
        break;
    case kActRemove:
        snprintf(d, size, "%d courses, %u MB, converted from your disc. Remove deletes them from this PC; your disc "
                 "image stays.", info.have, info.megabytes);
        break;
    case kActScan:
        snprintf(d, size, "Looking for your %s disc image next to your SSX 3 disc...", name);
        break;
    case kActPicking:
        snprintf(d, size, "Choose your %s disc image in the file dialog.", name);
        break;
    }
}

/** Action @p act's button label (@p confirm: Remove waits for its second press), at most about 14 characters. */
const char* ActLabel(int act, const PcPackmanInfo& info, bool confirm)
{
    static char label[32];
    switch (act) {
    case kActAdd: return "Add from disc";
    case kActPick: return "Choose disc...";
    case kActProgress:              // the course being converted, as the bar's "Converting <course>: 5 of 11"
        if (info.total <= 0)
            return "Starting...";
        snprintf(label, sizeof label, "Adding %d/%d", info.done + 1 > info.total ? info.total : info.done + 1,
                 info.total);
        return label;
    case kActUpdate: return "Update courses";
    case kActMissing: return "Add the rest";
    case kActRemove: return confirm ? "Really remove?" : "Remove courses";
    case kActScan: return "Looking...";
    case kActPicking: return "Waiting...";
    }
    return "";
}

/** Action @p act's help line (round TP's), after a failed conversion the converter log's path. */
void ActHelp(int pack, int act, const PcPackmanInfo& info, bool confirm, char* buf, int size)
{
    if (info.error == 2 && act != kActProgress && act != kActScan && act != kActPicking) {
        snprintf(buf, size, "The converter's log: %s", PcPackmanLogShown(pack));     // a conversion failed
        return;
    }
    const char* name = PcPacksName(pack);
    switch (act) {
    case kActAdd:
        snprintf(buf, size, info.imageFound ? "Found %s next to your SSX 3 disc: press X to add it."
                                            : "Adds %s's courses from your disc.", name);
        break;
    case kActPick: snprintf(buf, size, "Pick your %s (USA) disc image: an .iso, a .bin or a .cue.", name); break;
    case kActProgress: snprintf(buf, size, "Press X to cancel. The courses already converted stay."); break;
    case kActUpdate: snprintf(buf, size, "Converts the courses again for this version of the game."); break;
    case kActMissing: snprintf(buf, size, "Converts the courses that are not here yet."); break;
    case kActRemove:
        snprintf(buf, size, "%s", confirm ? "Press X again to delete the converted courses."
                                          : "Deletes the converted courses. Your disc image stays.");
        break;
    case kActScan: snprintf(buf, size, "Looking for your disc..."); break;
    case kActPicking: snprintf(buf, size, "Choose the disc image in the file dialog."); break;
    }
}

cUIThing* Find(cUIScreen* screen, const char* name)
{
    return screen ? screen->getObjectByHashName(GetHashValue32(name)) : 0;
}

/**
 * Moves the front end from @p from to @p next as the map's own accept does: the transition's wipe, the screen's
 * "TransitionOut" animation, then the push (the stack swaps the states once the animation ends).
 */
void Go(cUIState* from, cUIState* next)
{
    cUIEngine* engine = from->mpEngine;
    cFEStateTransition* c = static_cast<cFECustom*>(engine->mpCustom)->mpTransitionState;
    if (c)
        c->handleEvent(1, 0);
    int frame = cUIScreen_getFrameByLabel(from->mpScreen, GetHashValue32("TransitionOut"));
    if (frame != 0xFFFF)
        cUIScreen_playFrame(from->mpScreen, (unsigned short)frame, 1);
    engine->mStateStack.push(next);
}

/** The Track Packs menu (see the file comment). */
struct cPCStateTrackPacks : public cFEState {
    /**
     * @param engine the UI engine
     * @param pack   the pack to open on (PcPack; -1: the first with courses)
     * @param track  a course of @p pack (its index) whose mode pop-out opens at once (the way back), or -1
     * @param mode   the pop-out's mode in focus (PcPackMode), or -1
     */
    cPCStateTrackPacks(cUIEngine* engine, int pack, int track, int mode)
        : cFEState(engine), mPack(pack), mModeFilter(-1), mRiders(kRidersAll), mFirstLine(0), mPop(false),
          mStartMode(mode), mStartPop(track >= 0), mRefocus(false), mConfirm(-1), mLeaving(false), mFrames(0),
          mLeaveFrame(0), mGen(0)
    {
        mHashName = kPageId;
        mPick[0] = mStart[0] = 0;
        memset(&mPickRect, 0, sizeof mPickRect);
        const PcPackTrack* t = track >= 0 ? PcPacksTrack(pack, track) : 0;
        if (t)
            snprintf(mStart, sizeof mStart, "%s", t->engine);
        mStartPop = t != 0;
    }

    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual bool onInputBegin(cUIInput* input);
    virtual void onRender2D();

  private:
    /** The pc/ui frame: the sheet, its grid, the pack bar, the pop-out and the prompts. */
    void build();
    /**
     * The pack bar of pack @p pack in @p r: its text and its actions' buttons (@p defaultFocus: the first takes the
     * focus as the tab opens). @return the action in focus, else -1
     */
    int packBar(int pack, const PcUiRect& r, bool defaultFocus, float in);
    /** The mode pop-out of the picked course over @p sheet. */
    void popOut(const PcUiRect& sheet, float in);
    /** Opens tab @p tab (@p why logged): the grid from its top. */
    void setTab(int tab, const char* why);
    /** A filter changed (@p which): the grid from its top; logged with the filters. */
    void filtered(const char* which);
    /** The modes the filters keep. */
    unsigned int mask() const { return (mModeFilter >= 0 ? 1u << mModeFilter : kAllModes) & RidersMask(mRiders); }
    /** Whether course @p t has a card with the filters as they are (every course when both are on All). */
    bool listed(const PcPackTrack* t) const { return mask() == kAllModes || (t->modes & mask()); }
    /** The course of the shown pack with engine name @p engine, or 0. */
    const PcPackTrack* find(const char* engine) const;
    /** Starts mode @p mode on @p t and goes on as the map does after an event. */
    void start(const PcPackTrack* t, int mode);
    /** Leaves for @p next (the transition, pc/ui fading out). */
    void go(cUIState* next);
    void sound(int which)
    {
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(which);
    }
    int pack() const { return kTabPack[mTab]; }

    int mPack;                      ///< the pack asked for (-1: the first with courses), until the screen opens
    int mTab;                       ///< the tab shown (kTabPack)
    int mModeFilter;                ///< -1 All, else the PcPackMode a pick plays at once
    int mRiders;                    ///< kRidersAll, kRidersAi, kRidersAlone
    int mFirstLine;                 ///< the grid's first line shown
    bool mPop;                      ///< the mode pop-out is open
    char mPick[16];                 ///< its course (the engine name: a rescan moves the registry's tracks)
    PcUiRect mPickRect;             ///< its card
    char mStart[16];                ///< the course to focus as the menu opens (its pop-out then opens), "" none
    int mStartMode;                 ///< the pop-out's mode to focus (-1: the first it can start)
    bool mStartPop;                 ///< the start course's pop-out is still to open
    bool mRefocus;                  ///< a tab opened: the focus to its first card (else its first pack action)
    int mConfirm;                   ///< round TP: the pack whose Remove waits for its second press (-1: none)
    bool mLeaving;
    int mFrames, mLeaveFrame;
    unsigned int mGen;              ///< round TP: the manager's generation last logged
};

const PcPackTrack* cPCStateTrackPacks::find(const char* engine) const
{
    for (int i = 0; engine[0] && i < PcPacksCount(pack()); i++)
        if (!strcmp(PcPacksTrack(pack(), i)->engine, engine))
            return PcPacksTrack(pack(), i);
    return 0;
}

void cPCStateTrackPacks::onCreateScreen()
{
    mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
    if (mpScreen)
        cUIScreen_playFrame(mpScreen, 0, 0);
    PcUiReset();
    PcPackmanStart();                       // round TP: the converter's version and the disc images, in the background
    PcPackmanPoll();
    PcPacksScan();
    mGen = PcPackmanGeneration();
    mTab = 0;
    for (int t = 0; t < kPcPackCount; t++)
        if (kTabPack[t] == mPack)
            mTab = t;
    for (int t = 0; mPack < 0 && t < kPcPackCount; t++)     // the first pack with courses (SSX Tricky's, else ...)
        if (PcPacksCount(kTabPack[t]) > 0)
            mTab = t, mPack = kTabPack[t];
    HostLog("pc", "track packs: the menu opens on %s (%d courses)%s%s", PcPacksName(pack()), PcPacksCount(pack()),
            mStart[0] ? ", the pop-out of " : "", mStart);
}

void cPCStateTrackPacks::onUpdate()
{
    cFEState::onUpdate();                   // the game's input reaches onInputBegin
    mFrames++;
}

/** The game's input as pc/ui's actions (the FE's own mapping: Cross next, Triangle previous ...). */
bool cPCStateTrackPacks::onInputBegin(cUIInput* input)
{
    if (!input || mLeaving)
        return true;
    if (input->isNext())
        PcUiPushAction(kPcUiConfirm);
    if (input->isPrevious())
        PcUiPushAction(kPcUiBack);
    if (input->isOption())
        PcUiPushAction(kPcUiAlt);
    if (input->isMisc())
        PcUiPushAction(kPcUiOption);
    if (input->isLShift1())
        PcUiPushAction(kPcUiTabPrev);
    if (input->isRShift1())
        PcUiPushAction(kPcUiTabNext);
    if (input->isUp())
        PcUiPushAction(kPcUiUp);
    if (input->isDown())
        PcUiPushAction(kPcUiDown);
    if (input->isLeft())
        PcUiPushAction(kPcUiLeft);
    if (input->isRight())
        PcUiPushAction(kPcUiRight);
    return true;                            // the screen's widgets never see it
}

/** The screen's backdrop only (the sky and the ice-mountain art, as the online screens keep), then the pc/ui frame. */
void cPCStateTrackPacks::onRender2D()
{
    if (mpScreen) {
        static const int kKeep[] = {0x00000687, 0x00006894, 0x08FD646E, 0x0832D0CE};  // bg, art, the ice art
        for (cListNode* n = mpScreen->mRootGroup.mList.first(); n && !cListNode_isSentinel(n); n = n->mpNext) {
            cUIThing* thing = static_cast<cUIThing*>(n);
            bool keep = false;
            for (unsigned i = 0; i < sizeof kKeep / sizeof kKeep[0]; i++)
                keep = keep || thing->mHashName == kKeep[i];
            thing->setVisible(keep);
        }
        cFEState::onRender2D();
    }
    if (!PcUiAssetsLoad())
        return;
    PcUiBegin();
    if (mLeaving) {
        float t = (mFrames - mLeaveFrame) / 12.0f;
        PcUiSetOpacity(t >= 1.0f ? 0.0f : 1.0f - t);
    }
    build();
    if (PcUiFocusMoved())
        sound(cUISoundInterface::kMenuNavVertical);
    PcUiEnd();
}

void cPCStateTrackPacks::go(cUIState* next)
{
    if (!next || mLeaving)
        return;
    mLeaving = true;
    mLeaveFrame = mFrames;
    PcUiCostReport("track packs");
    Go(this, next);
}

void cPCStateTrackPacks::setTab(int tab, const char* why)
{
    mTab = tab, mFirstLine = 0, mConfirm = -1;
    mRefocus = true;                        // (an empty tab's filter kept the focus: the new tab's first card takes it)
    sound(cUISoundInterface::kMenuNavHorizontal);
    HostLog("pc", "track packs: %s (%s): %d courses", PcPacksName(pack()), why, PcPacksCount(pack()));
}

void cPCStateTrackPacks::filtered(const char* which)
{
    mFirstLine = 0;
    sound(cUISoundInterface::kMenuNavHorizontal);
    HostLog("pc", "track packs: %s filter: mode %s, riders %s", which,
            mModeFilter < 0 ? "all" : PcPacksModeLabel(mModeFilter), kRidersNames[mRiders]);
}

void cPCStateTrackPacks::start(const PcPackTrack* t, int mode)
{
    if (!t || !PcPacksStart(t, mode)) {
        sound(cUISoundInterface::kMenuError);
        return;
    }
    sound(cUISoundInterface::kMenuSelect);
    HostLog("pc", "track packs: %s on \"%s\" (%s)", PcPacksModeLabel(mode), t->title, PcPacksName(t->pack));
    // the map's next state is My Rules (Bragging Rights in Multi Play); My Rules has rule lists for the race, freestyle
    // and rival events only (cFEStateRuleSelect::onCreateScreen), so free ride goes on as My Rules' own accept does:
    // the next state of page 20 sets the loading module (cFECustom::getNextState, cPreGameLoadScreen) and gives none
    bool rules = mode != kPcModeFreeRide;
    mHashName = rules ? kMapId : kPageId;
    cUIState* next = mpEngine->mpCustom->getNextState(this, 0);
    mHashName = kPageId;
    if (next)
        go(next);
    else if (rules)
        PcPacksCancel();
    else
        mLeaving = true, mLeaveFrame = mFrames;     // (the loading module takes over: the menu fades)
}

void cPCStateTrackPacks::build()
{
    PcPackmanPoll();                        // round TP: the converter's progress and end, the file dialog
    PcPackmanThumbs();                      // round TH: the courses' thumbnails made in the background when missing
    if (PcPackmanAvailable() && PcPackmanGeneration() != mGen) {
        mGen = PcPackmanGeneration();       // (the grid is drawn from the registry each frame: new courses show)
        HostLog("pc", "track packs: the packs changed: %s %d courses", PcPacksName(pack()), PcPacksCount(pack()));
    }
    float in = PcUiAppear("track packs", 220.0f);
    float w = PcUiWidth(), sw = w < 1600.0f ? 1180.0f : w < 2200.0f ? 1400.0f : 1860.0f;
    PcUiRect dim = {0.0f, 0.0f, w, 1080.0f};
    PcUiBox(dim, PcUiAlpha(0xB00A0703u, in), PcUiAlpha(0xB00A0703u, in), false, 0.0f, 0, 0.0f);
    PcUiRect r = {0.5f * (w - sw), kTop + (1.0f - in) * 60.0f, sw, kBottom - kTop};
    PcUiPanel(r, in);
    float x = r.x + 30.0f, y = r.y + 22.0f;
    PcUiText(x, y, 36.0f, PcUiAlpha(kPcUiWhite, in), kRowLabel, 0);
    // the game tabs (L1 / R1; a click)
    const char* names[kPcPackCount];
    for (int t = 0; t < kPcPackCount; t++)
        names[t] = PcPacksName(kTabPack[t]);
    int clicked = PcUiTabs(x + 330.0f, y, names, kPcPackCount, mTab, in);
    if (clicked >= 0 && !mPop)
        setTab(clicked, "a click");
    // the filters: Mode (a pick plays it at once) and Riders, each on All as the menu opens; none on a tab with no
    // courses (nothing to filter: its pack bar, or nothing, takes the focus)
    y = r.y + 82.0f;
    char value[32], help[200];
    const int pk = pack();
    const bool filters = PcPacksCount(pk) > 0;
    const char* modeValues[kPcModeCount + 1] = {"All"};
    for (int m = 0; m < kPcModeCount; m++)
        modeValues[m + 1] = PcPacksModeLabel(m);
    float most = 0.0f;
    for (int k = 0; k <= kPcModeCount; k++)
        most = PcUiTextWidth(24.0f, modeValues[k]) > most ? PcUiTextWidth(24.0f, modeValues[k]) : most;
    PcUiRect mr = {x, y, 0.0f, 52.0f};
    mr.w = 18.0f + PcUiTextWidth(24.0f, "Mode") + 40.0f + most + 70.0f;     // "Mode  < Rival Challenge >"
    mr.w = mr.w < 310.0f ? 310.0f : mr.w;
    snprintf(value, sizeof value, "%s", mModeFilter < 0 ? "All" : PcPacksModeLabel(mModeFilter));
    int f = !filters ? 0 : PcUiFilter("fmd", mr, "Mode", value, mModeFilter < 0
                                                                    ? "Only the courses with one mode (left / right)."
                                                                    : "Picking a course plays this mode at once.", in);
    if (f && !mPop) {
        mModeFilter = (mModeFilter + 1 + kPcModeCount + 1 + f) % (kPcModeCount + 1) - 1;
        filtered("mode");
    }
    PcUiRect rr = {mr.x + mr.w + 14.0f, y, 330.0f, 52.0f};
    f = !filters ? 0 : PcUiFilter("frd", rr, "Riders", kRidersNames[mRiders], "With AI riders (Race, Rival "
                                  "Challenge) or alone (the other modes): left / right.", in);
    if (f && !mPop) {
        mRiders = (mRiders + kRidersCount + f) % kRidersCount;
        filtered("riders");
    }
    // the pack bar (round TP's actions) at the sheet's foot, then the grid above it
    int acts[kMaxActs];
    PcPackmanInfo info;
    int nActs = Actions(pk, acts, &info);
    float barY = kBottom - 14.0f - kBarH, gridBottom = nActs ? barY - 12.0f : kBottom - 14.0f;
    int items[kPcUiGridMax], groups[kPcUiGridMax], n = 0;
    for (int g = 0; g < kPcModeCount; g++)
        for (int i = 0; i < PcPacksCount(pk) && n < kPcUiGridMax; i++) {
            const PcPackTrack* t = PcPacksTrack(pk, i);
            if (GroupOf(t, mask()) == g && listed(t))
                items[n] = i, groups[n++] = g;
        }
    PcUiGrid g;
    float gx = x, gy = r.y + 150.0f, gw = sw - 60.0f;
    PcUiGridLayout(items, groups, n, gw, &g);
    int vis = PcUiGridView(g, gridBottom - (kTop + 150.0f), &mFirstLine);
    int maxFirst = g.lines > vis ? g.lines - vis : 0;
    const char* groupNames[kPcModeCount];
    for (int m = 0; m < kPcModeCount; m++)
        groupNames[m] = PcPacksModeLabel(m);
    PcUiGridHeads(g, gx, gy, mFirstLine, vis, groupNames, in);
    char empty[160] = "";                   // the help line when nothing is focusable (an empty tab)
    if (g.n == 0) {
        char title[96];
        if (PcPacksCount(pk) > 0) {
            snprintf(title, sizeof title, "No %s course has that mode%s.", PcPacksName(pk),
                     mRiders != kRidersAll ? " with those riders" : "");
            snprintf(empty, sizeof empty, "Set the filters back to All to see every course.");
        } else {
            snprintf(title, sizeof title, "No %s courses yet.", pk == kPcPackCustom ? "custom" : PcPacksName(pk));
            snprintf(empty, sizeof empty, "%s", pk == kPcPackCustom ? "Custom tracks appear here once compiled and "
                                                                      "mounted."
                                                : pk == kPcPackSsx ? "SSX (2000) tracks appear here once imported "
                                                                     "from your disc."
                                                                   : "SSX Tricky tracks appear here once imported "
                                                                     "from your disc.");
        }
        PcUiText(gx, gy + 20.0f, 26.0f, PcUiAlpha(kPcUiMuted, in), title, 0);
        PcUiText(gx, gy + 60.0f, 22.0f, PcUiAlpha(kPcUiSoft, in), empty, 0);
    }
    unsigned int keep = RidersMask(mRiders);
    int focusLine = -1;
    bool startShown = false;                // the start course has a card (else the first card takes the focus)
    for (int i = 0; mStart[0] && i < g.n; i++)
        startShown = startShown || !strcmp(PcPacksTrack(pk, g.item[i])->engine, mStart);
    for (int i = 0; i < g.n; i++) {
        const PcPackTrack* t = PcPacksTrack(pk, g.item[i]);
        int ln = g.line[i] - mFirstLine;
        bool seen = ln >= 0 && ln < vis;
        PcUiRect cr = {gx + g.x[i], gy + ln * kPcUiGridLineH + kPcUiHeadH, kPcUiCardW, kPcUiCardH};
        char id[20], modes[96];
        snprintf(id, sizeof id, "c%s", t->engine);
        int list[kPcModeCount], k = Modes(t->modes & keep, list);
        modes[0] = 0;
        for (int j = 0; j < k; j++)
            snprintf(modes + strlen(modes), sizeof modes - strlen(modes), "%s%s", j ? ", " : "",
                     PcPacksModeLabel(list[j]));
        const char* why = 0;
        bool ok = mModeFilter < 0 || PcPacksModeReady(t, mModeFilter, &why);
        if (mModeFilter < 0)
            snprintf(help, sizeof help, "%s, %s: %s.", t->title, PcPacksName(pk), k ? modes : "no modes");
        else if (ok)
            snprintf(help, sizeof help, "%s, %s: plays %s.", t->title, PcPacksName(pk), PcPacksModeLabel(mModeFilter));
        else
            snprintf(help, sizeof help, "%s", why ? why : "");
        bool def = startShown ? !strcmp(mStart, t->engine) : i == 0;
        int flags = (def ? kPcUiDefault : 0) | (seen ? 0 : kPcUiNoPointer) | (ok ? 0 : kPcUiDisabled);
        PcUiItemState st = PcUiItem(id, cr, flags, help);
        if (st.focused)
            focusLine = g.line[i];
        if (st.focused && mStartPop && !strcmp(mStart, t->engine) && !mPop) {
            mPop = true;                    // the way back: this course's pop-out, its mode in focus
            snprintf(mPick, sizeof mPick, "%s", t->engine);
            mPickRect = cr;
            mStartPop = false;
            HostLog("pc", "track packs: the mode pop-out of \"%s\" (the way back)", t->title);
        }
        if (st.activated && !mPop) {
            mStartMode = -1;
            if (mModeFilter >= 0) {         // the Mode filter set: that mode at once, no pop-out
                start(t, mModeFilter);
            } else {
                mPop = true;
                snprintf(mPick, sizeof mPick, "%s", t->engine);
                mPickRect = cr;
                sound(cUISoundInterface::kMenuSelect);
                HostLog("pc", "track packs: the mode pop-out of \"%s\"", t->title);
            }
        }
        if (st.refused) {
            sound(cUISoundInterface::kMenuError);
            PcUiToast(why ? why : help, kPcUiToneBad);
            HostLog("pc", "track packs: \"%s\" refused: %s", t->title, why ? why : help);
        }
        if (!seen)
            continue;
        PcUiCard card;
        memset(&card, 0, sizeof card);
        char sub[32];
        card.title = t->title;
        if (mModeFilter >= 0)
            snprintf(sub, sizeof sub, "%s", PcPacksModeLabel(mModeFilter));
        else
            snprintf(sub, sizeof sub, k == 1 ? "1 mode" : "%d modes", k);
        card.sub = sub, card.subColour = kPcUiLime, card.subDims = true;
        // its thumbnail, else the disc's loading picture (round FE3), else the empty box
        card.picture = PcUiPackPicture(t->engine, t->picture, card.uv) > 0;
        card.ok = ok;
        card.picked = mPop && !strcmp(mPick, t->engine);
        PcUiCardDraw(cr, st, card, in);
    }
    if (mStartPop && !find(mStart))
        mStartPop = false;                  // (the course went: a pack removed while a pick was in play)
    PcUiGridHints(r.x + sw - 30.0f, y + 8.0f, gridBottom - 40.0f, mFirstLine, maxFirst, !mPop, in);
    mFirstLine = PcUiGridFollow(mFirstLine, vis, focusLine);
    if (mRefocus) {
        char id[20] = "";
        if (g.n > 0)
            snprintf(id, sizeof id, "c%s", PcPacksTrack(pk, g.item[0])->engine);
        else if (nActs)
            snprintf(id, sizeof id, "pa%d", acts[0]);
        if (id[0])
            PcUiFocus(id);
        mRefocus = false;
    }
    int barFocus = -1;
    if (nActs) {
        PcUiRect bar = {x, barY, sw - 60.0f, kBarH};
        barFocus = packBar(pk, bar, g.n == 0, in);
    }
    if (mPop) {
        popOut(r, in);
    } else if (!mLeaving) {
        if (PcUiTake(kPcUiBack)) {          // to Select Peak, as My Rules' back
            sound(cUISoundInterface::kMenuCancel);
            HostLog("pc", "track packs: back to Select Peak");
            go(mpEngine->mpCustom->getPrevState(this, 0));
        }
        if (PcUiTake(kPcUiTabPrev))
            setTab((mTab + kPcPackCount - 1) % kPcPackCount, "L1");
        if (PcUiTake(kPcUiTabNext))
            setTab((mTab + 1) % kPcPackCount, "R1");
    }
    // the prompt bar: the focused item's help; on an empty tab (a filter in focus) what brings its courses
    const char* line = g.n == 0 && barFocus < 0 ? empty : PcUiHelp();
    static const int kActions[] = {kPcUiConfirm, kPcUiBack};
    static const char* const kGrid[] = {"Pick", "Back"};
    static const char* const kBar[] = {"Select", "Back"};
    static const char* const kPop[] = {"Start", "Tracks"};
    bool none = g.n == 0 && !nActs && !filters;     // (an empty tab with nothing to press: Back alone)
    PcUiPromptBar(line ? line : "", kActions + none, (mPop ? kPop : barFocus >= 0 ? kBar : kGrid) + none, 2 - none);
}

int cPCStateTrackPacks::packBar(int pack, const PcUiRect& r, bool defaultFocus, float in)
{
    int acts[kMaxActs];
    PcPackmanInfo info;
    int n = Actions(pack, acts, &info);
    PcUiBox(r, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x08FFFFFFu, in), false, -14.0f, PcUiAlpha(0x30F5D678u, in),
            2.0f);
    // the buttons, right to left from the bar's right end
    float bx = r.x + r.w - 14.0f, bh = 52.0f, by = r.y + 0.5f * (r.h - bh);
    int focused = -1;
    float left = bx;
    for (int k = n - 1; k >= 0; k--) {
        int act = acts[k];
        bool confirm = act == kActRemove && mConfirm == pack;
        const char* label = ActLabel(act, info, confirm);
        float bw = PcUiTextWidth(28.0f, label) + 56.0f;
        bw = bw < 200.0f ? 200.0f : bw;
        PcUiRect b = {bx - bw, by, bw, bh};
        bx -= bw + 14.0f;
        left = b.x;
        char id[8], help[200];
        snprintf(id, sizeof id, "pa%d", act);
        ActHelp(pack, act, info, confirm, help, sizeof help);
        bool off = act == kActScan || act == kActPicking;
        int flags = (defaultFocus && k == 0 ? kPcUiDefault : 0) | (off ? kPcUiDisabled : 0);
        bool primary = act == kActAdd || act == kActUpdate || act == kActMissing;
        PcUiItemState st = PcHubUiButton(id, b, label, flags, help, primary, in);
        if (st.focused)
            focused = act;
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        if (!st.activated || mPop || mLeaving)
            continue;
        int next = -1;
        switch (act) {
        case kActAdd:
        case kActUpdate:
        case kActMissing: PcPackmanAdd(pack); break;
        case kActPick: PcPackmanPick(pack); break;
        case kActProgress: PcPackmanCancel(pack); break;
        case kActRemove:
            if (confirm)
                PcPackmanRemove(pack);
            else
                next = pack;
            break;
        }
        sound(cUISoundInterface::kMenuSelect);
        HostLog("pc", "track packs: %s: %s%s", PcPacksName(pack), label, next >= 0 ? " (press again to remove)" : "");
        mConfirm = next;
    }
    if (mConfirm == pack && focused != kActRemove)
        mConfirm = -1;                      // Remove's second press only right after the first
    // the pack's text: the focused action's, else the first's (its outcome or problem first)
    char text[256];
    Describe(pack, focused >= 0 ? focused : acts[0], info, text, sizeof text);
    float tx = r.x + 20.0f, tw = left - 24.0f - tx;
    char caption[64];
    snprintf(caption, sizeof caption, "Your %s courses", PcPacksName(pack));
    PcUiText(tx, r.y + 8.0f, 18.0f, PcUiAlpha(kPcUiSmall, in), caption, kPcUiBold);
    float size = 20.0f, th = PcUiTextHeight(tw, size, text);
    while (th > r.h - 34.0f && size > 15.0f)            // 3 lines at most (4:3's narrow bar: a smaller size)
        size -= 1.0f, th = PcUiTextHeight(tw, size, text);
    float ty = r.y + 32.0f + (th < 50.0f ? 0.5f * (60.0f - th) - 6.0f : 0.0f);      // 1 or 2 lines: lower
    PcUiTextWrap(tx, ty, tw, size, PcUiAlpha(info.error ? kPcUiAmber : kPcUiSoft, in), text, 0);
    if (info.state == kPcPackmanConverting && info.total > 0) {     // the conversion's progress along the bar's foot
        float done = (float)info.done / (float)info.total;
        PcUiRect track = {r.x + 14.0f, r.y + r.h - 8.0f, r.w - 28.0f, 4.0f};
        PcUiBox(track, PcUiAlpha(0x30FFFFFFu, in), PcUiAlpha(0x30FFFFFFu, in), false, 0.0f, 0, 0.0f);
        track.w *= done > 1.0f ? 1.0f : done;
        PcUiBox(track, PcUiAlpha(kPcUiOrange, in), PcUiAlpha(kPcUiOrange, in), false, 0.0f, 0, 0.0f);
    }
    return focused;
}

void cPCStateTrackPacks::popOut(const PcUiRect& sheet, float in)
{
    const PcPackTrack* t = find(mPick);
    int modes[kPcModeCount], n = t ? Modes(t->modes & RidersMask(mRiders), modes) : 0;
    if (!t || n == 0) {
        mPop = false;                       // (its course went: the packs changed under it)
        return;
    }
    int def = -1;
    for (int k = 0; k < n; k++)
        def = modes[k] == mStartMode ? k : def;
    for (int k = 0; k < n && def < 0; k++)
        def = PcPacksModeReady(t, modes[k], 0) ? k : def;
    const char* labels[kPcModeCount];
    for (int k = 0; k < n; k++)
        labels[k] = PcPacksModeLabel(modes[k]);
    char line[64];
    snprintf(line, sizeof line, "%s  -  %s", PcPacksModeLabel(GroupOf(t, mask())), PcPacksName(t->pack));
    PcUiPopOut po = PcUiPopOutBegin(mPickRect, PcUiPopOutWidth(330.0f, t->title, labels, n), PcUiPopOutHeight(n),
                                    sheet, kBottom, t->title, line, in);
    for (int k = 0; k < n; k++) {
        int m = modes[k];
        const char* why = 0;
        bool ok = PcPacksModeReady(t, m, &why) != 0;
        char id[8], help[160];
        snprintf(id, sizeof id, "pm%d", m);
        if (ok)
            snprintf(help, sizeof help, "Start %s on %s.", m == kPcModeRival ? "the Rival Challenge" : labels[k],
                     t->title);
        else
            snprintf(help, sizeof help, "%s", why ? why : "");
        PcUiItemState st = PcHubUiButton(id, PcUiPopOutRow(po, k), labels[k],
                                         (k == def ? kPcUiDefault : 0) | (ok ? 0 : kPcUiDisabled), help, false, po.a);
        if (st.activated && !mLeaving)
            start(t, m);
        if (st.refused) {
            sound(cUISoundInterface::kMenuError);
            PcUiToast(help, kPcUiToneBad);
            HostLog("pc", "track packs: the mode pop-out: %s refused: %s", labels[k], help);
        }
    }
    if (!mLeaving && (PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption))) {
        mPop = false;
        mStartMode = -1;
        sound(cUISoundInterface::kMenuCancel);
        HostLog("pc", "track packs: the mode pop-out closed");
    }
    PcUiPopLayer();
}

} // namespace

/**
 * A new Track Packs menu on @p pack's tab (-1: the first with courses); with @p track (its index in the pack) that
 * course's mode pop-out opens at once, @p mode in focus (round FE3: the way back from My Rules and after a free ride).
 */
cUIState* PcNewTrackPacks(cUIEngine* engine, int pack, int track, int mode)
{
    return new ("cPCStateTrackPacks", 0, 0) cPCStateTrackPacks(engine, pack, track, mode);
}

/** The map's "Mountain" row is ours: the front end's style, offline (the online challenge's map stays retail). */
static int RowOurs()
{
    return cUITemplate_MAP_mMapStyle == cUITemplate_MAP::kMAPSTYLE_FE_SELECTPEAKEVENT &&
           cFEStateNet_fePath != 1;         // cFEStateNet::kFEPathOnline
}

extern "C" void PcHook_track_packs_row(struct cUITemplate_MAP* map)
{
    if (!RowOurs() || !map->mpScreen)
        return;
    cUIText* row = (cUIText*)Find(map->mpScreen, kRow);
    if (!row)
        return;
    row->setStatic(0);
    row->setVisible(1);
    row->setAsciiString(kRowLabel);
    map->setWidgetUnHiliteColor(row, 1);
    cUIMenu* list = (cUIMenu*)Find(map->mpScreen, "SP_PeakList");
    if (!list || list->mScrollItemCurrent != 3)
        return;
    cUIState_hideObjSafe(map->mpUIState, (char*)"SP_GameInfo");
    cUIText* help = (cUIText*)Find(map->mpScreen, "HelpText");
    if (help) {
        help->setVisible(1);
        help->setAsciiString(kRowHelp);
    }
    static int sLogged;
    if (!sLogged++)
        HostLog("pc", "track packs: Select Peak's 4th row focused (row at %.1f, %.1f)", row->mPosition.x,
                row->mPosition.y);
}

extern "C" int PcHook_track_packs_select(struct cFEStateEventSelect* state, struct cUIThing* widget,
                                         unsigned int event)
{
    if (event != cUIState::kONNEXT || !widget || cUITemplate_MAP_mMapState != 0 || !RowOurs() ||
        widget->mHashName != GetHashValue32(kRow))
        return 0;
    cUIEngine* engine = state->mpEngine;
    if (engine->mpSound)
        engine->mpSound->playSound(cUISoundInterface::kMenuSelect);
    Go(state, PcNewTrackPacks(engine, -1, -1, -1));
    HostLog("pc", "track packs: opened from Select Peak");
    return 1;
}

extern "C" void PcHook_track_packs_back(struct cUIState* state, void** next)
{
    int mode = -1;
    const PcPackTrack* t = PcPacksPicked(&mode);
    if (!t)
        return;
    int index = -1;
    for (int i = 0; i < PcPacksCount(t->pack); i++)
        if (PcPacksTrack(t->pack, i) == t)
            index = i;
    PcPacksCancel();
    if (index < 0)
        return;
    if (*next)
        delete (cUIState*)*next;            // the map getPrevState built, never shown
    *next = PcNewTrackPacks(state->mpEngine, t->pack, index, mode);
    HostLog("pc", "track packs: back to \"%s\"'s modes", t->title);
}

/**
 * Hook track_packs_return (cRealFE::loadStartState, the title's case: the front end after a game module): after a
 * Track Packs free ride or Freestyle (round T5F) has ended (Quit from its results or pause menu), the browser opens on
 * that track's modes, that mode focused, in place of the title, so the next run is a Cross away; back leads on as from
 * the browser (step 1, then Select Peak). A race from Track Packs leaves to the title as retail's single events do.
 *
 * The front end is new after a game module: its player 1 controller mask (cFECustom +0x8) is 0 until the title's
 * Press Start sets it (cFEState::setControllerMask), and every retail state copies that mask into its mCtrlBits when
 * built, so My Rules (the next Freestyle's first retail screen) would take no input (round T5F3). The mask is set
 * from the back end's player 1 controller as the lodge, the other start state after a game, does
 * (cFEStateLodge::cFEStateLodge).
 * @param ui  the front end's UI engine
 * @return 1 when the browser was pushed (the title is not), else 0
 */
extern "C" int PcHook_track_packs_return(struct cUIEngine* ui)
{
    int mode = -1;
    const PcPackTrack* t = PcPacksEnded(&mode);
    if (!t || (mode != kPcModeFreeRide && mode != kPcModeFreestyle) || !ui)
        return 0;
    int index = -1;
    for (int i = 0; i < PcPacksCount(t->pack); i++)
        if (PcPacksTrack(t->pack, i) == t)
            index = i;
    if (index < 0)
        return 0;
    const int ctrl = cBENewPlayerInterface_getPlayerCtrlID(cBE_getInterface_Fv(cBE_getBE(), 1), 0);
    if (ui->mpCustom)
        cFECustom_setPlayerCtrlMask(ui->mpCustom, 0, (unsigned char)(1 << ctrl));
    ui->mStateStack.push(PcNewTrackPacks(ui, t->pack, index, mode));
    PcFeMenuMusic("Track Packs");   // round AU (fork issue #42)
    HostLog("pc", "track packs: back to \"%s\"'s modes after its %s (player 1 on controller %d)", t->title,
            mode == kPcModeFreestyle ? "Slopestyle" : "free ride", ctrl);
    return 1;
}
