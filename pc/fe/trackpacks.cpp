// pc/fe/trackpacks.cpp: the "Track Packs" menu for imported tracks (round FE2; docs/tracks/FE.md, FE_PROPOSAL.md
// section 7, the user's design). Host build only.
//
// Select Peak gets a 4th row, "Track Packs": the map template's spare "Mountain" row (FE.LUI), which setupPeakInfo
// hides at the front end's style. Hook track_packs_row shows and labels it after each setupPeakInfo (setupLayout's
// Select Peak case), at style 0 in the offline front end only: the online challenge's map, the in-game styles and the
// retail rows stay as they are. Accepting it (hook track_packs_select) opens the browser, cPCStateTrackPacks, a page
// on the tabbed base of the PC's option pages (pc/optionsmenu.h: the Custom Rules screen's rows, tab strip, help line,
// button help, fonts and sounds) in two steps:
//   1. track select: L1 / R1 switch the packs (SSX 2000, Tricky, Custom); the names column lists the pack's tracks;
//      the values column, behind the screen's dashed divider, lists the focused track's modes greyed (a peek at step
//      2); the info panel on the right shows its picture in a frame, its name, its description and its modes.
//   2. mode select (cross on a track): the same page; the names column holds only the chosen track, the values
//      column its modes, active, the focus bar on the current one. A mode the port cannot start yet stays listed,
//      greyed, with its reason in the help line (PcPacksModeReady), and cross on it plays the error sound.
// Cross on a ready mode starts it (PcPacksStart: Snow Jam's event through location 22) and goes on as the map's
// event accept does: My Rules, or Bragging Rights in Multi Play (cFECustom::getNextState for the map's state, 19).
// Back from My Rules / Bragging Rights returns here, to step 2 (hook track_packs_back), and drops the pick; back from
// step 2 returns to step 1, and back from step 1 to Select Peak (cFECustom::getPrevState for My Rules' state, 20, as
// the page's id: the map again).
// Round TP (docs/tracks/PACKAGING.md): with the converter shipped beside the game (pc/tracks/packman.h), the SSX 2000
// and Tricky tabs end with the pack's own rows, the actions: "Add from disc" (an image remembered, or found beside the
// SSX 3 image), "Choose disc..." (the file dialog), "Adding 3/11" while the converter runs (cross cancels), "Update
// courses" / "Add the rest", "Remove courses" (cross twice). The info panel shows the pack's last outcome or problem,
// else what the focused action does; the help line says it in short (after a failure: the converter log's path). The
// page polls the manager each frame and fills the rows again when anything changed (a converted pack's courses
// appear).
#include <stdio.h>
#include <string.h>

extern "C" unsigned long strtoul(const char* s, char** end, int base);

#define HOST 1
#include "pc_hook.h"
#include "../optionsmenu.h"

#include "fe/fecustom.h"
#include "fe/festateload.h"
#include "fe/festatetransition.h"
#include "fe/feasyncmanager.h"
#include "fe/uitemplatemap.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiinput.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#include "ui/uivector.h"

#include "../../host/plat/hostlog.h"
#include "../tracks/packman.h"
#include "../tracks/packs.h"
#include "../tracks/thumbs.h"
#include "../ui/ui.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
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
extern tARGB gStaticColour;

namespace {

/** The page's id: My Rules' (cFECustom::getPrevState(20) builds Select Peak's map, as My Rules' back does). */
const int kPageId = 20;
/** The map's state id: cFECustom::getNextState(19) gives My Rules, or Bragging Rights in Multi Play. */
const int kMapId = 19;
/** The map's spare peak row, its misc data 3 (cUITemplate_MAP::setupMenus). */
const char kRow[] = "Mountain";
const char kRowLabel[] = "Track Packs";
const char kRowHelp[] = "Imported tracks: SSX (2000), SSX Tricky and custom.";
/** The tab names (the user's sketch). */
const char* const kTabs[kPcPackCount] = {"SSX 2000", "Tricky", "Custom"};
/** The rows past the tracks: up to the modes' count, so a short list still shows the focused track's modes. */
const int kMinRows = kPcModeCount;
/** A row of the screen and the icon record the pictures copy (pc/optionsmenu.cpp: the triangle icon). */
const unsigned int kTriangleIcon = 0x07769b89;
/**
 * The layout, in the screen's units (640 x 448; pc/optionsmenu.h's columns): the names and the values move left by
 * kShift (the values by half of it), the focus bar ends at kBarRight, and the info panel fills kPanelX .. kPanelX +
 * kPanelW from the first row down: the picture (4:3) in its frame, the name, the description, the modes.
 */
const float kShift = 193.0f, kBoxShift = 165.0f, kBarRight = 432.0f, kPanelX = 446.0f, kPanelW = 180.0f;
/** The description's lines at most. */
enum { kDescLines = 4 };
const float kFrame = 3.0f, kPicH = 120.0f, kGap = 6.0f, kNameScale = 0.55f, kTextScale = 0.4f, kLine = 11.0f;

enum { kStepTracks = 1, kStepModes = 2 };

cUIThing* Find(cUIScreen* screen, const char* name)
{
    return screen ? screen->getObjectByHashName(GetHashValue32(name)) : 0;
}

const char* RowName(int i, const char* suffix)
{
    static char buf[8];
    snprintf(buf, sizeof buf, "%c%s", i < 10 ? '0' + i : 'a' + i - 10, suffix);
    return buf;
}

/** The modes @p t offers, in the browser's order, into @p out. @return the count */
int Modes(const PcPackTrack* t, int* out)
{
    int n = 0;
    for (int k = 0; t && k < kPcModeCount; k++)
        if (t->modes >> k & 1)
            out[n++] = k;
    return n;
}

/** Round TP: a pack tab's action rows (after its tracks), when the Track Packs manager runs. */
enum Act {
    kActAdd,                        ///< convert from the known image
    kActPick,                       ///< the file dialog
    kActProgress,                   ///< the converter runs (cross cancels)
    kActUpdate,                     ///< converted by another version: convert again
    kActMissing,                    ///< some courses missing: convert the rest
    kActRemove,                     ///< delete the converted courses (cross twice)
    kActScan,                       ///< still looking for the images (not selectable)
    kActPicking                     ///< the file dialog is open (not selectable)
};
enum { kMaxActs = 4 };

/** The action rows of tab @p tab into @p out (and the pack's state into @p info). @return their count */
int Actions(int tab, int* out, PcPackmanInfo* info)
{
    int n = 0;
    if ((tab != kPcPackSsx && tab != kPcPackTricky) || !PcPackmanAvailable())
        return 0;
    PcPackmanGet(tab, info);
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

/** Sets @p text from a mode name or label: ASCII, or "@xxxxxxxx" (a game string id). */
void SetLabel(cUIText* text, const char* label)
{
    if (label[0] == '@')
        text->setUnicodeStringByID((int)strtoul(label + 1, 0, 16));
    else
        text->setAsciiString(label);
}

/** The Track Packs browser (see the file comment). */
struct cPCStateTrackPacks : public cPCStateTabbedMenu {
    /**
     * @param engine the UI engine
     * @param pack   the tab to open on (-1: the first pack with tracks)
     * @param track  step 2's track (its index in @p pack), or -1 for step 1
     * @param mode   step 2's focused mode (PcPackMode), or -1
     */
    cPCStateTrackPacks(cUIEngine* engine, int pack, int track, int mode)
        : cPCStateTabbedMenu(engine, kPageId, kRowLabel, "track packs", kTabs, kPcPackCount),
          mStep(track >= 0 ? kStepModes : kStepTracks), mTrack(track), mStartPack(pack), mStartMode(mode),
          mPendingFocus(-1), mName(0), mDesc(0), mPic(0), mFrame(0), mSlot(-1), mPicFor(0), mPicSet(false),
          mThumbTex(-1), mThumbFor(0), mThumbGen(-1), mThumbShown(false),
          mBarLeft(0.0f), mBarSaved(false), mGen(0), mConfirm(-1)
    {
        memset(&mInfo, 0, sizeof mInfo);
        for (int k = 0; k < kPcModeCount; k++)
            mList[k] = 0;
        for (int k = 0; k < kDescLines; k++)
            mDescLine[k] = 0;
        mDescFor = 0;
    }

    virtual void onCreateScreen();
    virtual bool onInputBegin(cUIInput* input);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual void onPreRender2D();
    virtual void onDestroyScreen();

  protected:
    virtual int rowCount(int tab);
    virtual const char* rowLabel(int tab, int row);
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current);
    virtual float valueShift() { return kShift; }
    virtual float valueBoxShift() { return kBoxShift; }
    virtual bool rowActive(int tab, int row);
    virtual bool rowStaged(int, int) { return false; }
    virtual void changeRow(int, int, const sPlatChoice&) {}
    virtual bool rowSelectable(int tab, int row);
    virtual void selectRow(int tab, int row);
    virtual void rowHelp(int tab, int row, char* buf, int size);
    virtual bool pending() { return false; }
    virtual void commit() {}
    virtual void discard() {}
    virtual void submit() {}

  private:
    /** The track the panel and the values column show: step 1's focused one, step 2's chosen one. */
    const PcPackTrack* shown();
    /** The mode the screen row @p row of step 2 is, or -1. */
    int modeAt(int row);
    /** Makes the info panel's objects. */
    void makePanel();
    /** Fills the info panel from the shown track; places it and greys the values column. Each frame. */
    void layoutPanel();
    /** Moves to step @p step (2: the focused track's modes; 1: back to the tracks, on the chosen one). */
    void setStep(int step, int focus);
    /** Starts step 2's mode @p mode and goes on as the map does after an event. */
    void start(int mode);
    /** Round TP: the action of row @p row of tab @p tab (step 1), or -1 (a track, or none). */
    int actionAt(int tab, int row, PcPackmanInfo* info);
    /** Round TP: the info panel's text for action @p act into mInfo (the pack's name, the outcome or the action). */
    void describe(int tab, int act, const PcPackmanInfo& info);
    /** Round TP: the manager's state changed: the rows, the panel and the picture again. */
    void packsChanged();

    int mStep;
    int mTrack;                     ///< step 2's track (index in the tab's pack)
    int mStartPack, mStartMode;
    int mPendingFocus;              ///< step 2's start focus, applied once the menu takes it (-1: none; round FR1)
    cUIText* mName;                 ///< the panel's track name
    cUIText* mDesc;                 ///< its description: the first line (mDescLine the others)
    cUIText* mDescLine[kDescLines]; ///< the description's lines (0 is mDesc), wrapped here at the panel's width
    const PcPackTrack* mDescFor;    ///< the track the lines show
    cUIText* mList[kPcModeCount];   ///< its modes, one per line
    cUIIcon* mPic;                  ///< its picture (none yet: the frame alone)
    cUIVector* mFrame;              ///< the picture's frame: a copy of the focus bar
    int mSlot;                      ///< the front end's picture loader's slot holding the picture (-1: none)
    const PcPackTrack* mPicFor;     ///< the track whose picture the slot holds
    bool mPicSet;                   ///< the picture's texture is on mPic
    int mThumbTex;                  ///< round TH: the track's thumbnail as a texture (-1: none)
    const PcPackTrack* mThumbFor;   ///< the track mThumbTex was made for
    int mThumbGen;                  ///< the thumbnails' generation it was made at (PcUiThumbGeneration)
    bool mThumbShown;               ///< mPic shows the thumbnail (square) rather than the disc's picture
    float mBarLeft;                 ///< the focus bar's left vertex x as the screen made it
    bool mBarSaved;
    unsigned int mGen;              ///< round TP: the manager's generation the rows show
    int mConfirm;                   ///< round TP: the Remove row waiting for its second cross (tab * 256 + row; -1)
    PcPackTrack mInfo;              ///< round TP: the info panel's text for a focused action row
    /** Loads the shown track's picture through the front end's picture loader (as the map's pictures). */
    void loadPicture(const PcPackTrack* t);
    void dropThumb();
};

const PcPackTrack* cPCStateTrackPacks::shown()
{
    if (mStep == kStepModes)
        return PcPacksTrack(tab(), mTrack);
    int row = focusedRow();
    PcPackmanInfo info;
    int act = actionAt(tab(), row, &info);
    if (act >= 0) {
        describe(tab(), act, info);
        return &mInfo;
    }
    return PcPacksTrack(tab(), row < PcPacksCount(tab()) ? row : 0);
}

int cPCStateTrackPacks::actionAt(int tab, int row, PcPackmanInfo* info)
{
    int acts[kMaxActs], n = Actions(tab, acts, info), k = row - PcPacksCount(tab);
    return k >= 0 && k < n ? acts[k] : -1;
}

void cPCStateTrackPacks::describe(int tab, int act, const PcPackmanInfo& info)
{
    const char* name = PcPacksName(tab);
    char* d = mInfo.description;
    const int size = sizeof mInfo.description;
    memset(&mInfo, 0, sizeof mInfo);
    mInfo.pack = tab;
    snprintf(mInfo.title, sizeof mInfo.title, "%s", name);
    if (info.message[0] && act != kActProgress && act != kActPicking) {
        snprintf(d, size, "%s", info.message);
        return;
    }
    switch (act) {
    case kActAdd:
        if (info.imageFound)
            snprintf(d, size, "Found %s next to your SSX 3 disc. Press X to add its %d courses (about %u MB, a few "
                     "minutes).", name, info.courses, tab == kPcPackTricky ? 400u : 210u);
        else
            snprintf(d, size, "Your %s disc image (%.40s). Press X to add its %d courses (about %u MB, a few "
                     "minutes).", name, info.imageName, info.courses, tab == kPcPackTricky ? 400u : 210u);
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

void cPCStateTrackPacks::packsChanged()
{
    mGen = PcPackmanGeneration();
    mDescFor = 0;                           // the registry may have moved its tracks: the panel's text and picture
    mPicFor = (const PcPackTrack*)&mGen;    // again (a pointer no track has)
    if (mStep == kStepTracks) {
        int row = focusedRow();
        reopen(row < rowCount(tab()) ? row : 0);
    } else {
        refresh();
    }
}

int cPCStateTrackPacks::modeAt(int row)
{
    int modes[kPcModeCount];
    int n = Modes(shown(), modes);
    return row >= 0 && row < n ? modes[row] : -1;
}

int cPCStateTrackPacks::rowCount(int tab)
{
    int modes[kPcModeCount];
    if (mStep == kStepModes)
        return Modes(PcPacksTrack(tab, mTrack), modes);
    PcPackmanInfo info;
    int acts[kMaxActs], n = PcPacksCount(tab) + Actions(tab, acts, &info);
    return n == 0 ? 1 : n < kMinRows ? kMinRows : n;
}

const char* cPCStateTrackPacks::rowLabel(int tab, int row)
{
    if (mStep == kStepModes)
        return row == 0 && PcPacksTrack(tab, mTrack) ? PcPacksTrack(tab, mTrack)->title : "";
    PcPackmanInfo info;
    int act = actionAt(tab, row, &info);
    if (act >= 0) {
        static char label[kScreenRows][32];
        char* l = label[row % kScreenRows];
        switch (act) {
        // at most about 14 characters: the focus bar's width (the longest track names', "Tokyo Megaplex")
        case kActAdd: return "Add from disc";
        case kActPick: return "Choose disc...";
        case kActProgress:          // the course being converted, as the panel's "Converting <course>: 5 of 11"
            if (info.total <= 0)
                return "Starting...";
            snprintf(l, sizeof label[0], "Adding %d/%d", info.done + 1 > info.total ? info.total : info.done + 1,
                     info.total);
            return l;
        case kActUpdate: return "Update courses";
        case kActMissing: return "Add the rest";
        case kActRemove: return mConfirm == tab * 256 + row ? "Really remove?" : "Remove courses";
        case kActScan: return "Looking...";
        case kActPicking: return "Waiting...";
        }
    }
    if (PcPacksCount(tab) == 0)
        return row == 0 ? "No tracks yet" : "";    // (with action rows, row 0 is one)
    const PcPackTrack* t = PcPacksTrack(tab, row);
    return t ? t->title : "";
}

int cPCStateTrackPacks::rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
{
    (void)tab;
    *current = 0;
    int mode = modeAt(mStep == kStepModes ? row : row - offset());
    if (mode < 0 || max < 1)
        return 0;
    snprintf(out[0].value, sizeof out[0].value, "%d", mode);
    snprintf(out[0].label, sizeof out[0].label, "%s", PcPacksModeName(mode));
    return 1;
}

bool cPCStateTrackPacks::rowActive(int tab, int row)
{
    return mStep == kStepModes || rowSelectable(tab, row);
}

bool cPCStateTrackPacks::rowSelectable(int tab, int row)
{
    if (mStep == kStepModes)
        return PcPacksModeReady(PcPacksTrack(tab, mTrack), modeAt(row), 0) != 0;
    PcPackmanInfo info;
    int act = actionAt(tab, row, &info);
    if (act >= 0)
        return act != kActScan && act != kActPicking;
    return row < PcPacksCount(tab);
}

void cPCStateTrackPacks::selectRow(int tab, int row)
{
    PcPackmanInfo info;
    int act = mStep == kStepTracks ? actionAt(tab, row, &info) : -1;
    if (act >= 0) {
        int confirm = -1;
        switch (act) {
        case kActAdd:
        case kActUpdate:
        case kActMissing: PcPackmanAdd(tab); break;
        case kActPick: PcPackmanPick(tab); break;
        case kActProgress: PcPackmanCancel(tab); break;
        case kActRemove:
            if (mConfirm == tab * 256 + row)
                PcPackmanRemove(tab);
            else
                confirm = tab * 256 + row;
            break;
        }
        log("%s: action %d (row %d)%s", PcPacksName(tab), act, row, confirm >= 0 ? ", confirm" : "");
        mConfirm = confirm;
        packsChanged();
        return;
    }
    if (mStep == kStepTracks) {
        mTrack = row;
        setStep(kStepModes, 0);
    } else {
        start(modeAt(row));
    }
}

void cPCStateTrackPacks::rowHelp(int tab, int row, char* buf, int size)
{
    const PcPackTrack* t = shown();
    if (mStep == kStepModes) {
        const char* why = 0;
        int mode = modeAt(row);
        if (PcPacksModeReady(t, mode, &why))
            snprintf(buf, size, "Start %s on %s.", mode == kPcModeRival ? "the Rival Challenge" :
                     PcPacksModeName(mode), t->title);
        else
            snprintf(buf, size, "%s", why ? why : "");
        return;
    }
    PcPackmanInfo info;
    int act = actionAt(tab, row, &info);
    if (act >= 0 && info.error == 2 && act != kActProgress && act != kActScan && act != kActPicking) {
        snprintf(buf, size, "The converter's log: %s", PcPackmanLogShown(tab));     // a conversion failed
        return;
    }
    if (act >= 0) {
        const char* name = PcPacksName(tab);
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
            snprintf(buf, size, "%s", mConfirm == tab * 256 + row ? "Press X again to delete the converted courses."
                                                      : "Deletes the converted courses. Your disc image stays.");
            break;
        case kActScan: snprintf(buf, size, "Looking for your disc..."); break;
        case kActPicking: snprintf(buf, size, "Choose the disc image in the file dialog."); break;
        }
        return;
    }
    if (PcPacksCount(tab) == 0) {
        snprintf(buf, size, "%s", tab == kPcPackCustom ? "Custom tracks appear here once compiled and mounted."
                                  : tab == kPcPackSsx ? "SSX (2000) tracks appear here once imported from your disc."
                                                      : "SSX Tricky tracks appear here once imported from your disc.");
        return;
    }
    if (row < PcPacksCount(tab) && t)
        snprintf(buf, size, "Choose %s and continue to select its mode.", t->title);
}

void cPCStateTrackPacks::setStep(int step, int focus)
{
    mStep = step;
    reopen(focus);
    log("step %d: %s", step, step == kStepModes ? shown()->title : PcPacksName(tab()));
}

/**
 * Moves the front end from @p from to @p next as the map's own accept does: the transition's wipe, the screen's
 * "TransitionOut" animation, then the push (the stack swaps the states once the animation ends).
 */
static void Go(cUIState* from, cUIState* next)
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

void cPCStateTrackPacks::start(int mode)
{
    const PcPackTrack* t = shown();
    if (!PcPacksStart(t, mode))
        return;
    // the map's next state is My Rules (Bragging Rights in Multi Play); My Rules has rule lists for the race, freestyle
    // and rival events only (cFEStateRuleSelect::onCreateScreen), so free ride goes on as My Rules' own accept does:
    // the next state of page 20 sets the loading module (cFECustom::getNextState, cPreGameLoadScreen) and gives none
    bool rules = mode != kPcModeFreeRide;
    mHashName = rules ? kMapId : kPageId;
    cUIState* next = mpEngine->mpCustom->getNextState(this, 0);
    mHashName = kPageId;
    if (next)
        Go(this, next);
    else if (rules)
        PcPacksCancel();
}

void cPCStateTrackPacks::onCreateScreen()
{
    PcPackmanStart();                       // round TP: the converter's version and the disc images, in the background
    PcPackmanPoll();
    PcPacksScan();
    mGen = PcPackmanGeneration();
    for (int p = 0; mStartPack < 0 && p < kPcPackCount; p++)     // the first pack with tracks (Tricky today)
        if (PcPacksCount(p) > 0)
            mStartPack = p;
    int step = mStep;
    mStep = kStepTracks;                    // the base fills the first tab's tracks; then the pack and the step
    cPCStateTabbedMenu::onCreateScreen();
    if (!mpScreen)
        return;
    makePanel();
    if (mStartPack > 0)
        setTab(mStartPack);
    if (step == kStepModes && PcPacksTrack(tab(), mTrack)) {
        int modes[kPcModeCount], n = Modes(PcPacksTrack(tab(), mTrack), modes), focus = 0;
        for (int i = 0; i < n; i++)
            if (modes[i] == mStartMode)
                focus = i;
        setStep(kStepModes, focus);
        mPendingFocus = focus > 0 ? focus : -1;   // cUIMenu::setSelectedByIndex only stores it before the screen is up
    }
}

bool cPCStateTrackPacks::onInputBegin(cUIInput* input)
{
    if (mStep == kStepModes && input) {
        if (input->isPrevious()) {          // back: to the tracks, on the chosen one
            if (mpEngine->mpSound)
                mpEngine->mpSound->playSound(cUISoundInterface::kMenuCancel);
            setStep(kStepTracks, mTrack);
            return true;
        }
        if (input->isLShift1() || input->isRShift1())
            return true;                    // the pack stays while a track is chosen
        if (input->isNext() && !rowSelectable(tab(), focusedRow())) {
            if (mpEngine->mpSound)
                mpEngine->mpSound->playSound(cUISoundInterface::kMenuError);
            return true;
        }
    }
    if (mStep == kStepTracks && input && input->isNext() && !rowSelectable(tab(), focusedRow()))
        return true;                        // an empty tab: nothing to choose
    return cPCStateTabbedMenu::onInputBegin(input);
}

void cPCStateTrackPacks::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (event == cUIState::kONGAINFOCUS && mStep == kStepTracks) {
        if (mConfirm >= 0 && mConfirm != tab() * 256 + focusedRow())
            mConfirm = -1;                  // round TP: Remove's second cross only right after the first
        mDescFor = 0;                       // round TP: two action rows share the panel's text (mInfo)
        refresh();                          // the values column and the panel follow the focused track
    }
    cPCStateTabbedMenu::onWidgetEvent(widget, event);
}

void cPCStateTrackPacks::makePanel()
{
    unsigned int text = GetHashValue32(RowName(0, "t"));
    mFrame = (cUIVector*)makeObject(GetHashValue32("hl"), "pc packs frame");
    if (mFrame && mFrame->mAttrVector.mNumVertices != 4)
        mFrame->setVisible(0), mFrame = 0;
    mPic = (cUIIcon*)makeObject(kTriangleIcon, "pc packs picture");
    if (mPic)
        mPic->setVisible(0);
    mName = (cUIText*)makeObject(text, "pc packs name");
    for (int k = 0; k < kDescLines; k++) {
        char name[24];
        snprintf(name, sizeof name, "pc packs desc %d", k);
        mDescLine[k] = (cUIText*)makeObject(text, name);
    }
    mDesc = mDescLine[0];
    for (int k = 0; k < kPcModeCount; k++) {
        char name[24];
        snprintf(name, sizeof name, "pc packs mode %d", k);
        mList[k] = (cUIText*)makeObject(text, name);
    }
    log("panel: frame %p picture %p name %p desc %p", (void*)mFrame, (void*)mPic, (void*)mName, (void*)mDesc);
}

/** The absolute position of @p thing (its parents' positions added). */
static void Absolute(cUIThing* thing, float* x, float* y)
{
    *x = *y = 0.0f;
    for (cUIThing* p = thing; p; p = p->mpParent)
        *x += p->mPosition.x, *y += p->mPosition.y;
}

/** A text of the panel at (@p x, @p y), scale @p scale, colour @p colour, top-left pivot. */
static void Place(cUIText* text, float x, float y, float scale, const tARGB& colour)
{
    text->mPosition.x = x;
    text->mPosition.y = y;
    text->mScale.x = text->mScale.y = scale;
    text->mAttr.mPivot = kPivotTopLeft;
    text->mColour = colour;
}

void cPCStateTrackPacks::dropThumb()
{
    PcThumbTextureFree(mThumbTex);
    mThumbTex = -1;
}

/**
 * The panel's picture of track @p t: round TH: its thumbnail (pc/tracks/thumbs.h: made on this PC from the course's
 * camera; square) when it has one, else the disc's loading picture through the front end's picture loader.
 */
void cPCStateTrackPacks::loadPicture(const PcPackTrack* t)
{
    cFEAsyncManager* mgr = SSXApp ? SSXApp->mFEAsyncManager : 0;
    if (!mgr || !mPic)
        return;
    if (t != mThumbFor || PcUiThumbGeneration() != mThumbGen) {
        mThumbFor = t;
        mThumbGen = PcUiThumbGeneration();
        dropThumb();
        mThumbTex = t && t != &mInfo && t->engine[0] ? PcThumbTexture(t->engine) : -1;
        if (mThumbTex >= 0)
            log("thumbnail of %s: texture %d", t->title, mThumbTex);
    }
    mThumbShown = mThumbTex >= 0;
    if (mThumbShown) {
        if (mSlot >= 0)
            mgr->UnloadFEAsyncFile(mSlot);
        mSlot = -1;
        mPicFor = (const PcPackTrack*)&mGen;    // the disc's picture again when the thumbnail goes
        mPic->mpTextureElem = 0;
        mPic->mTextureID = mThumbTex;
        mPicSet = true;
        return;
    }
    const PcPackTrack* want = t && t->picture[0] ? t : 0;
    if (want != mPicFor) {
        if (mSlot >= 0)
            mgr->UnloadFEAsyncFile(mSlot);
        mSlot = -1;
        mPicSet = false;
        mPic->setVisible(0);
        mPicFor = want;
        if (want && (mSlot = mgr->GetFreeAsyncFile()) >= 0) {
            // the game's path: "data/worlds/trk_gari.ssh" for "/DATA/WORLDS/TRK_GARI.SSH" (as the worlds' bigs)
            tFEAsyncFile* f = &mgr->fileList[mSlot];
            const char* from = want->picture[0] == '/' ? want->picture + 1 : want->picture;
            unsigned i = 0;
            for (; from[i] && i + 1 < sizeof f->fileName; i++)
                f->fileName[i] = from[i] >= 'A' && from[i] <= 'Z' ? (char)(from[i] + 32) : from[i];
            f->fileName[i] = 0;
            f->useAsync = 1;
            mgr->SetFileStatus(mSlot, kFileRequested);
        }
    }
    if (mSlot >= 0 && !mPicSet && mgr->GetFileStatus(mSlot) == kFileLoaded) {
        mPic->mpTextureElem = 0;
        mPic->mTextureID = mgr->fileList[mSlot].texID;
        mPicSet = true;
        log("picture of %s loaded (slot %d, texture %d)", mPicFor->title, mSlot, mPic->mTextureID);
    }
}

void cPCStateTrackPacks::onDestroyScreen()
{
    cFEAsyncManager* mgr = SSXApp ? SSXApp->mFEAsyncManager : 0;
    if (mgr && mSlot >= 0)
        mgr->UnloadFEAsyncFile(mSlot);
    mSlot = -1;
    dropThumb();                            // round TH
    mThumbFor = 0;
    cPCStateTabbedMenu::onDestroyScreen();
}

void cPCStateTrackPacks::layoutPanel()
{
    cUIThing* row0 = Find(mpScreen, RowName(0, "t"));
    cUIThing* help = Find(mpScreen, "rule help");
    cUIVector* bar = (cUIVector*)Find(mpScreen, "hl");
    cUIThing* column = mpScreen->getObjectByHashName(0x0e75f658);    // the dashed divider (optionsmenu.cpp)
    if (!row0 || !help || !bar || !mName || !mDesc || bar->mAttrVector.mNumVertices != 4)
        return;
    float alpha = help->mColour.A;          // the screen's fade (keyframed)
    // the panel's colours: the help line's dark body text, and the focus bar's orange for the name, in the help
    // text's units (the help renders (28, 4, 3) and the bar (154, 62, 2) out of 255)
    float unit = help->mColour.R > 0.0f ? help->mColour.R / 28.0f : 1.0f / 255.0f;
    tARGB body = tARGB(alpha, help->mColour.R, help->mColour.G, help->mColour.B);
    tARGB heading = tARGB(alpha, 154.0f * unit, 62.0f * unit, 2.0f * unit);
    float bx, by, rx, ry;
    Absolute(bar, &bx, &by);
    Absolute(row0, &rx, &ry);
    // the focus bar: from the names' left (step 1) or the divider (step 2) to kBarRight
    if (!mBarSaved)
        mBarLeft = bar->mpVertexPosition[0].x, mBarSaved = true;
    // the focus bar: on the track list up to the divider (step 1: the modes are only a peek), on the modes from the
    // divider to kBarRight (step 2)
    float left = bx + mBarLeft, right = kBarRight;
    if (column) {
        float cx, cy;
        Absolute(column, &cx, &cy);
        if (mStep == kStepModes)
            left = cx;
        else
            right = cx;
    }
    for (int v = 0; v < 4; v++)
        bar->mpVertexPosition[v].x = (v == 1 || v == 2 ? right : left) - bx;
    const PcPackTrack* t = shown();
    bool any = t && (PcPacksCount(tab()) > 0 || t == &mInfo);
    float picW = kPanelW - 2.0f * kFrame;
    loadPicture(any ? t : 0);
    bool framed = any && (t->picture[0] || mThumbShown);
    // round TH: the thumbnail is a square as high as the disc's picture, centred: the panel's text stays in place
    float frameW = mThumbShown ? kPicH + 2.0f * kFrame : kPanelW, frameX = kPanelX + (kPanelW - frameW) * 0.5f;
    float picH = kPicH;
    if (mThumbShown)
        picW = kPicH;
    // the frame: a box of the focus bar's colours around the picture
    float y = ry;
    if (mFrame) {
        mFrame->mPosition.x = frameX;
        mFrame->mPosition.y = y;
        const float corner[4][2] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
        for (int v = 0; v < 4; v++) {
            mFrame->mpVertexPosition[v].x = corner[v][0] * frameW;
            mFrame->mpVertexPosition[v].y = corner[v][1] * (picH + 2.0f * kFrame);
            mFrame->mpVertexColour[v] = tARGB(255.0f * alpha, 155.0f, 62.0f, 0.0f);
        }
        mFrame->setVisible(framed);
    }
    if (mPic) {
        mPic->mAttr.mPivot = kPivotTopLeft;
        mPic->mPosition.x = frameX + kFrame;
        mPic->mPosition.y = y + kFrame;
        mPic->mSize.x = picW;
        mPic->mSize.y = picH;
        mPic->mColour = tARGB(alpha, 1.0f, 1.0f, 1.0f);
        mPic->setVisible(framed && mPicSet);
    }
    if (framed)                             // a track without a picture starts with its name
        y += picH + 2.0f * kFrame + kGap;
    Place(mName, kPanelX, y, kNameScale, heading);
    mName->setAsciiString(any ? t->title : "");
    y += 20.0f * kNameScale / 0.6f + 2.0f;
    // the description: words wrapped at the panel's width, one text per line
    bool rewrap = mDescFor != (any ? t : 0);
    mDescFor = any ? t : 0;
    const char* rest = any ? t->description : "";
    int lines = 0;
    for (int k = 0; k < kDescLines; k++) {
        cUIText* line = mDescLine[k];
        if (!line)
            continue;
        Place(line, kPanelX, y + k * kLine, kTextScale, body);
        if (!rewrap) {
            lines += line->mStringID == 0 && line->mpString && line->mpString[0] ? 1 : 0;
            continue;
        }
        char buf[kPcPackDescMax];
        int fit = 0;
        while (*rest == ' ')
            rest++;
        for (int n = 0; rest[n];) {        // the most words that fit (at least one)
            int end = n;
            while (rest[end] == ' ')
                end++;
            while (rest[end] && rest[end] != ' ')
                end++;
            snprintf(buf, sizeof buf, "%.*s", end, rest);
            line->setAsciiString(buf);
            t3Vector extent;
            line->getTextExtent(&extent);
            if (fit && extent.x > kPanelW)
                break;
            fit = n = end;
        }
        if (k == kDescLines - 1 && rest[fit])
            snprintf(buf, sizeof buf, "%.*s...", fit, rest);
        else
            snprintf(buf, sizeof buf, "%.*s", fit, rest);
        line->setAsciiString(buf);
        rest += fit;
    }
    if (rewrap)
        for (int k = 0; k < kDescLines; k++)
            lines += mDescLine[k] && mDescLine[k]->mpString && mDescLine[k]->mpString[0] ? 1 : 0;
    y += lines * kLine + kGap;
    int modes[kPcModeCount];
    int n = any ? Modes(t, modes) : 0;
    for (int k = 0; k < kPcModeCount; k++) {
        if (!mList[k])
            continue;
        Place(mList[k], kPanelX + 6.0f, y + k * kLine, kTextScale, body);
        if (k >= n) {
            mList[k]->setAsciiString("");
            continue;
        }
        char line[48];
        const char* name = PcPacksModeName(modes[k]);
        if (name[0] == '@')
            SetLabel(mList[k], name);
        else
            snprintf(line, sizeof line, "- %s", name), mList[k]->setAsciiString(line);
    }
    // step 1: the values column greyed (a peek at step 2); step 2: the modes the port cannot start yet greyed
    for (int i = 0; i < kScreenRows; i++) {
        cUIListBox* box = (cUIListBox*)Find(mpScreen, RowName(i, "b"));
        if (!box)
            continue;
        bool grey = mStep == kStepTracks || !PcPacksModeReady(t, modeAt(offset() + i), 0);
        if (!grey)
            continue;
        box->setUseStaticColour(1);
        box->mStaticColour = gStaticColour;
        box->setStatic(1);
    }
    if (mStep == kStepModes) {              // the chosen track's name stays lit
        cUIText* name = (cUIText*)Find(mpScreen, RowName(0, "t"));
        if (name)
            name->mColour = tARGB(name->mColour.A, 1.0f, 1.0f, 1.0f);
    }
}

void cPCStateTrackPacks::onPreRender2D()
{
    if (mPendingFocus >= 0 && mpScreen) {   // step 2's start focus, once the menu is focused and the state enabled
        cUIMenu* m = (cUIMenu*)Find(mpScreen, "Menu");
        if (m && m->mAttr.isFocused() && ((tAttrState*)&mAttrState)->mEnabled) {
            reopen(mPendingFocus);
            mPendingFocus = -1;
        }
    }
    PcPackmanPoll();                        // round TP: the converter's progress and end, the file dialog
    PcPackmanThumbs();                      // round TH: the courses' thumbnails made in the background when missing
    if (mpScreen && PcPackmanAvailable() && PcPackmanGeneration() != mGen)
        packsChanged();
    cPCStateTabbedMenu::onPreRender2D();
    layoutPanel();
}

} // namespace

/** A new Track Packs browser: step 1 on @p pack (-1: the first with tracks), or step 2 of its @p track on @p mode. */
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
