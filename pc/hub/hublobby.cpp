// pc/hub/hublobby.cpp: the online lobby, its track sheet, Match found and the lobby after a race on pc/ui (round UX4;
// docs/online/UX1.md sections 2.2, 8.6 and 11). Host build only.
//
// Each screen is a thin front-end state as the hub's (pc/hub/hubplay.cpp): the FE keeps its backdrop, transitions and
// sounds; the state's own screen ("11my_rules") is loaded for the FE's plumbing and never drawn; onRender2D builds
// the pc/ui frame from the client's model (PcHub) every frame. What they show, after the prototype:
//   - **Lobby:** the title plate and the code chip; the race card on the left (the course picture, the track, the
//     mode and pack, the open-slot rule, Change track for the host); the roster on the right (six rows: the level
//     slot, the name, the rider the service assigns as members join and ready (its name alone: round H7 dropped the
//     pick numbers; fork issue #54: one not ready "NAME if ready now"), Ready / Waiting, the host's HOST tag in its
//     place: round LU, fork issue #74, the host is always ready) and its button: Ready (Square anywhere), or the
//     host's Start once everyone is ready. The host's Cross on a member asks to kick them (a dialog, Stay first).
//     Back asks to leave (Stay first). Round SV2 (SPECTATORS.md 3.6, 4.5): a private lobby's spectators sit outside
//     the six rows (the rider scene keeps its riders): a Spectators strip under the button (a Showoff's spare rows
//     list them instead), Spectate / Ride beside Ready, the host's Make spectator / Make rider on the action sheet,
//     Watch again in place of Rejoin event.
//   - **The track browser** (the host's Circle or Change track; round TB, fork issue #26): game tabs SSX 3 and each
//     Track Pack on L1 / R1, the Peak and Mode filters, the track table's tracks (pc/hub/hubtracks.cpp) grouped by
//     type, and the mode pop-out out of the picked card (HUB.md section 37).
//   - **Match found:** a panel over the backdrop with one orange wipe: the track, the server and ping, the line-up
//     (each rider's name; an AI rider by the character the service picked, round HL), the countdown ("Loading in 3"),
//     then Race ready (round H2 hands over to pc/net from there).
//   - **After a race** (UX1.md 8.6): the game's own results screen comes first; the lobby then shows the last race's
//     standings where the race card sits (place, name, rider, AUTO / AI, each rider's time or score; round HL: Show
//     gaps, Circle or the button, compares them with the leader's, the riders behind in red) and, after a quick
//     match, the Race Again vote (Square or the button; a majority within 20 s starts Match found on a new track).
//     PcHub's last-race model and vote are round H2's (PcHubGetLastRace, PcHubGetVote, PcHubRaceAgain).
#include <stdio.h>
#include <string.h>
#define HOST 1
#include "hubpage.h"
#include "hubui.h"
#include "hubach.h"
#include "../ui/uibrowser.h"
#include "fe/fecustom.h"
#include "fe/festate.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"
#include "util/list.h"
#include "../net/colours.h"
#include "../tracks/packs.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/textinput.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cListNode_isSentinel(cListNode*) __asm__("isSentinel__9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag) __asm__("playFrame__9cUIScreenUsi");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

// ---- shared drawing ----

void PcHubUiPlate(const char* text, float in)
{
    const float top = 54.0f, h = 96.0f, slide = (1.0f - in) * -120.0f;
    PcUiRect safe = PcUiSafe();
    float tw = PcUiTextWidth(54.0f, text);
    float plateR = safe.x + tw + 74.0f + slide;
    PcUiRect plate = {slide - 40.0f, top, plateR - 50.0f + 40.0f - slide, h};
    PcUiShadow(plate, 0x40000000u, 0.0f, 14.0f);
    PcUiBox(plate, 0xFF3886FFu, 0xFF0F53E9u, true, 0.0f, 0, 0.0f);
    PcUiRect tip = {plateR - 125.0f, top, 100.0f, h};
    PcUiSlantBox(tip, 0xFF3886FFu, 0xFF0F53E9u, 50.0f / h);
    PcUiText(safe.x + slide, top + 0.5f * h - 0.5f * 54.0f + 2.0f, 54.0f, kPcUiWhite, text, kPcUiShadow);
}

unsigned int PcHubUiSlotColour(int slot, float a)
{
    unsigned char rgb[3];
    PcNetSlotColour(slot, rgb);
    unsigned int alpha = (unsigned int)(a < 0.0f ? 0.0f : a > 1.0f ? 255.0f : a * 255.0f + 0.5f);
    return (alpha << 24) | ((unsigned int)rgb[2] << 16) | ((unsigned int)rgb[1] << 8) | rgb[0];
}

void PcHubUiPortrait(const PcUiRect& r, int character, bool grey, float a)
{
    float uv[4];
    if (character >= 0 && PcUiPortrait(character, uv)) {
        PcUiImage(r, uv, PcUiAlpha(kPcUiWhite, a), 0.0f, grey);
        return;
    }
    // no portrait (an AI rider, a guest, or none on the disc): an ice panel in the portraits' style
    unsigned int top = grey ? 0xFF8A7A6Au : 0xFFE8C890u, bottom = grey ? 0xFF5A4A3Au : 0xFFB07840u;
    PcUiBox(r, PcUiAlpha(top, a), PcUiAlpha(bottom, a), true, 0.0f, PcUiAlpha(0xFFFFFFFFu, a), 3.0f);
    const char* label = character < 0 ? "AI" : PcHubCharacterName(character);
    float s = r.h * (character < 0 ? 0.42f : 0.24f);
    PcUiText(r.x + 0.5f * r.w, r.y + 0.5f * r.h - 0.55f * s, s, PcUiAlpha(0xFF50350Bu, a * 0.8f), label,
             kPcUiAlignCentre | kPcUiBold);
}

void PcHubUiLevel(float cx, float cy, float radius, int level, float a)
{
    PcHubUiLevelFrame(cx, cy, radius, level, "plain", a);     // round R5A: the plain frame's art
}

int PcHubUiCoursePicture(int location, const char* engine, float uv[4])
{
    if (engine && engine[0])
        return PcUiThumbImage(engine, uv, 1);
    return location >= 0 && location <= 16 && PcUiCoursePicture(location, uv);
}

float PcHubUiFitWord(const char* text, float size, float width)
{
    char word[64];
    for (const char* p = text; p && *p;) {
        const size_t n = strcspn(p, " ");
        snprintf(word, sizeof word, "%.*s", (int)(n < sizeof word ? n : sizeof word - 1), p);
        while (size > 16.0f && PcUiTextWidth(size, word) > width)
            size -= 1.0f;
        p += n + (p[n] == ' ');
    }
    return size;
}

float PcHubUiBadge(float x, float cy, const char* text, unsigned int fill, unsigned int ink, float a)
{
    float w = PcUiTextWidth(16.0f, text) + 18.0f;
    PcUiRect r = {x, cy - 13.0f, w, 26.0f};
    PcUiBox(r, PcUiAlpha(fill, a), PcUiAlpha(fill, a), false, 4.0f, 0, 0.0f);
    PcUiText(x + 9.0f, cy - 9.0f, 16.0f, PcUiAlpha(ink, a), text, kPcUiBold);
    return w;
}

PcUiItemState PcHubUiButton(const char* id, const PcUiRect& r, const char* text, int flags, const char* help,
                            bool primary, float a)
{
    PcUiItemState st = PcUiItem(id, r, flags, help);
    bool dis = (flags & kPcUiDisabled) != 0;
    float al = a * (dis ? 0.5f : 1.0f);
    PcUiRect shown = {r.x + 6.0f * st.focus, r.y, r.w, r.h};
    if (primary && !dis)
        PcUiBox(shown, PcUiAlpha(0xFF3886FFu, al), PcUiAlpha(0xFF0F53E9u, al), true, -14.0f, 0, 0.0f);
    else
        PcUiPanel(shown, al);
    PcUiFocusBox(shown, st.focus * a, st.shine, dis);
    PcUiText(shown.x + 0.5f * r.w, shown.y + 0.5f * r.h - 15.0f, 28.0f, PcUiAlpha(kPcUiWhite, al), text,
             kPcUiAlignCentre | kPcUiBold);
    return st;
}

namespace {

/** The page id: the PS2's online menu, as the hub's (cFECustom::getPrevState(9) builds the main menu). */
const int kPageId = 9;
/** Round TB: the track browser's sheet (top and bottom, canvas units); its cards and lines: pc/ui/uibrowser.h. */
const float kSheetTop = 112.0f, kSheetBottom = 948.0f;

/**
 * Round MR: track table row @p row is its location's first row with Free Ride (a Marathon run's Free Ride is the
 * backcountry's at the same location: the Rules' Location row lists each location once).
 */
bool FirstFreeRide(int row)
{
    for (int i = 0; i < row; i++)
        if (PcHubCourseAt(i)->location == PcHubCourseAt(row)->location
            && PcHubCourseAt(i)->modes & (1u << kPcHubModeFreeRide))
            return false;
    return true;
}

/** "m:ss" of @p ms. */
void Clock(char* buf, int size, int ms)
{
    int s = ms < 0 ? 0 : (ms + 999) / 1000;
    snprintf(buf, size, "%d:%02d", s / 60, s % 60);
}

/**
 * Round PT (fork issue #54): the riders of @p m (@p count members) as the service assigned them (HUB.md section 12.2:
 * the race's rule and order; in a lobby, one not ready has what readying now gives). A service before round PT sent
 * none (-1 for every human): the rule is applied here then (PcHubAssign, the Fake's copy of it).
 */
void Assigned(PcHubMember* m, int count)
{
    for (int i = 0; i < count; i++)
        if (m[i].id > 0 && m[i].assigned >= 0)
            return;
    PcHubAssign(m, count);
}

/** The rank (1 .. 6) member @p p's assigned rider has in their list, or 0. */
int Pick(const PcHubMember& p)
{
    for (int k = 0; k < kPcHubSlots; k++)
        if (p.riders.rank[k].character == p.assigned)
            return k + 1;
    return 0;
}

/**
 * Round LU (fork issue #74): lobby member @p p is ready: pressed Ready, or hosts (the host starts the race, so is
 * always ready: the service counts them ready; HUB.md section 12.2).
 */
bool Ready(const PcHubMember& p)
{
    return p.ready || p.host;
}

/**
 * Round H4: the scene riders of @p m (@p count members, assigned): each human's assigned rider in that rider's look,
 * the tag's name and @p sub's line (the member's status); AI riders and open slots stand empty. @return how many
 */
int SceneRiders(const PcHubMember* m, int count, PcHubSceneRider* out, char (*sub)[48], bool lineUp)
{
    int n = 0;
    for (int i = 0; i < count && i < kPcHubSlots; i++) {
        const PcHubMember& p = m[i];
        if (p.id <= 0 || p.assigned < 0 || p.where == kPcHubWhereLeft)    // (round TV2: gone from the match)
            continue;
        PcHubSceneRider& r = out[n++];
        memset(&r, 0, sizeof r);
        r.character = p.assigned;
        int k = Pick(p);
        r.items = k > 0 ? p.riders.rank[k - 1].items : 0;
        r.name = p.name;
        if (lineUp)
            snprintf(sub[i], sizeof sub[i], "%s", PcHubCharacterName(p.assigned));
        else if (p.where)               // round TV2: a match lobby's rider: where they are
            snprintf(sub[i], sizeof sub[i], "%s  -  %s", PcHubCharacterName(p.assigned),
                     p.where == kPcHubWhereAgain ? "Go again" : p.where == kPcHubWhereBack ? "Back"
                     : p.where == kPcHubWhereWatching ? "Watching" : "Results");
        else
            snprintf(sub[i], sizeof sub[i], "%s  -  %s", PcHubCharacterName(p.assigned),
                     p.host ? "Host" : p.ready ? "Ready" : "Not ready");     // (round LU: the host is ready)
        r.sub = sub[i];
        r.level = p.level;
        r.slot = i;
        r.you = p.you;
    }
    for (int i = 1; i < n; i++)                 // you first: the front of the arc
        if (out[i].you) {
            PcHubSceneRider t = out[i];
            memmove(&out[1], &out[0], sizeof out[0] * i);
            out[0] = t;
        }
    return n;
}

/** A pc/ui screen of the online menus: the state's plumbing hubplay.cpp's hub has, for the screens below. */
struct cPCHubUiScreen : public cFEState {
    cPCHubUiScreen(cUIEngine* engine, const char* logName)
        : cFEState(engine), mLog(logName), mLeaving(false), mSelectHeld(false), mFrames(0), mLeaveFrame(0),
          mOpenMs(0)
    {
        mHashName = kPageId;
    }

    virtual void onCreateScreen()
    {
        mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
        if (mpScreen)
            cUIScreen_playFrame(mpScreen, 0, 0);
        PcUiReset();
        PcHubFlush();
        mOpenMs = PcHubNowMs();
        HostLog("hub", "ui: %s opens (pc/ui)", mLog);
        opened();
    }

    virtual void onUpdate()
    {
        cFEState::onUpdate();
        mFrames++;
        if (mLeaving)
            return;
        PcHubUpdate();
        PcHubEvent ev;
        while (!mLeaving && PcHubPoll(&ev))
            onHubEvent(ev);
        if (!mLeaving && !PcHubRacing() && PcHubNeedsSignIn()) {
            HostLog("hub", "ui: %s: signed out: the sign-in screen", mLog);   // round H5: expired or revoked
            go(PcHubNewSignIn(mpEngine));
        }
    }

    virtual void onLoseFocus(cUIState* next)
    {
        PcHubSceneHide();                       // round H4: the next screen shows its own scene, or none
        cFEState::onLoseFocus(next);
    }

    virtual bool onInputBegin(cUIInput* input)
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
        bool select = input->isSelect();    // round HL2: Select (Tab) switches the lobby's view; once a press
        if (select && !mSelectHeld)
            PcUiPushAction(kPcUiView);
        mSelectHeld = select;
        return true;
    }

    virtual void onRender2D()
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
        PcHubAchNewsDraw(true);     // round ACGAME: what was earned
        PcHubReturnTop();   // round LS: back from a race, its results dissolving over the page's first frames
        PcUiEnd();
    }

  protected:
    virtual void opened() {}
    virtual void build() = 0;
    virtual void onHubEvent(const PcHubEvent& ev) = 0;

    void sound(int which)
    {
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(which);
    }

    void go(cUIState* next)
    {
        if (!next || mLeaving)
            return;
        mLeaving = true;
        mLeaveFrame = mFrames;
        PcUiCostReport(mLog);
        PcHubGo(this, next);
    }

    /** ms since the screen opened (the client's clock). */
    int age() const { return (int)(PcHubNowMs() - mOpenMs); }

    const char* mLog;
    bool mLeaving;
    bool mSelectHeld;               ///< round HL2: Select was down at the last input (one View action a press)
    int mFrames, mLeaveFrame;
    unsigned int mOpenMs;
};

// ======== Lobby ========

enum { kDlgNone, kDlgLeave, kDlgKick, kDlgGone, kDlgFail, kDlgEnd, kDlgRider };

/**
 * Round HL2: the private lobby's two views after a match: the lobby itself (the race card with its rules, Change track
 * and Rules) and the last match's results. Select (Tab) or a click on the prompt switches them.
 */
enum { kViewLobby = 0, kViewLast = 1 };
int gViewRace = -1;                 ///< round HL2: the race whose results last opened the Last match view
// round SV2: your place as the lobby screen last saw it (the toasts when it changes without your own switch)
int gSpectLobby;                    ///< the lobby it belongs to
int gSpectWas = -1;                 ///< 1 spectating, 0 riding, -1 not known yet
/** Round HL (fork issue #18): the last match's results compare each rider with the leader (the gaps, the riders
 *  behind in red) for this race id; any other race's open on each rider's own score or time. */
int gCompareRace = -1;
bool gCompareShown;                 ///< round HL: the results' toggle is on screen this frame (Option is its key)

const float kRosterH = 16.0f + 46.0f + kPcHubSlots * (80.0f + 6.0f) + 10.0f;   ///< the roster panel's height
const float kRulesW = 660.0f;           ///< the rules sheet's width (round OL1b)
const float kHeroFeet = 905.0f;         ///< the hero frame's foot (PcHubSceneHeroFrame)

struct cPCHubLobbyUi : public cPCHubUiScreen {
    explicit cPCHubLobbyUi(cUIEngine* engine)
        : cPCHubUiScreen(engine, "the lobby"), mSheet(0), mSheetTab(0), mPeak(0), mModeFilter(-1), mFirstLine(0),
          mPickRow(-1), mDialog(kDlgNone), mKick(0),
          mReadyReq(0), mStartReq(0), mRejoinReq(0), mSpectReq(0), mRejoinShown(0), mFocusRow(-1), mView(kViewLobby)
    {
        mKickName[0] = mGoneBody[0] = mGoneTitle[0] = 0;
        mKickCan = false;
        mMatch = false;
        memset(&mRules, 0, sizeof mRules);
        memset(&mRulesTrack, 0, sizeof mRulesTrack);
        memset(&mPickRect, 0, sizeof mPickRect);
    }

  private:
    enum { kSheetClosed = 0, kSheetTracks = 1, kSheetModes = 2, kSheetRules = 3, kSheetRecords = 4 };

    bool host() const
    {
        const PcHubMember* you = PcHubLobbyYou();
        return you && you->host;
    }

    bool allReady() const
    {
        const PcHubLobby& l = PcHubGetLobby();
        for (int i = 0; i < l.count; i++)
            if (!Ready(l.members[i]))
                return false;
        return l.count > 0;
    }

    /** The first member not ready (for "waiting for ..."), or 0 (round LU: never the host, always ready). */
    const PcHubMember* firstWaiting() const
    {
        const PcHubLobby& l = PcHubGetLobby();
        for (int i = 0; i < l.count; i++)
            if (!Ready(l.members[i]))
                return &l.members[i];
        return 0;
    }

    bool quickAfter() const
    {
        return PcHubGetLobby().state == kPcHubLobbyNone && PcHubLastRaceShown() && !PcHubGetLastRace().fromLobby
               && !mMatch;
    }

    /**
     * Round TV2 (TRACKVOTE.md 7): a match lobby (after a voted match): the private lobby's screen without a host: the
     * Last match card with Go again and Leave, each rider's state, the next vote's time.
     */
    bool matchLobby() const
    {
        return mMatch || PcHubInMatchLobby() != 0;
    }

    /** Round TV2: you picked Go again (in the match lobby). */
    bool goingAgain() const
    {
        const PcHubMember* you = PcHubLobbyYou();
        return you && you->where == kPcHubWhereAgain;
    }

    /** Round TV2: the match lobby's Go again (once; Leave is the other way out). */
    void goAgain(const char* why)
    {
        if (goingAgain() || PcHubGetLobby().state != kPcHubLobbyOpen || PcHubWatching()) {
            sound(cUISoundInterface::kMenuError);   // (round ML: not while a watch of the replay opens)
            return;
        }
        PcHubLobbyAgain(true);
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: match lobby: Go again (%s)", why);
    }

    /** Round TV2: the match lobby's Leave: out at once (no penalty, no question), to the Play tab. */
    void leaveMatch(const char* why)
    {
        PcHubLobbyAgain(false);
        sound(cUISoundInterface::kMenuCancel);
        HostLog("hub", "ui: match lobby: leave (%s)", why);
        go(PcHubNewHub(mpEngine, 0));
    }

    /**
     * Round R3: after the separate ranked queue's match (no Race Again vote: RANKED.md 3.6): its ladder, else -1.
     * Round URC: only that queue's (the hub's --ranked-queue); a rated Quick Match keeps its vote (RANKED.md 19).
     */
    int rankedAfter() const
    {
        const PcHubLastRace& lr = PcHubGetLastRace();
        return quickAfter() && lr.rankedQueue ? lr.ladder : -1;
    }

    /** Round R3: after a ranked match, a new search on its ladder, from the hub (the Play tile shows it). */
    void searchAgain()
    {
        int lad = rankedAfter();
        sound(cUISoundInterface::kMenuSelect);
        if (PcHubGetQueue().state != kPcHubQueueSearching)
            PcHubRankedStart(lad, 0);
        HostLog("hub", "ui: lobby: search ranked %s again", PcHubLadderKey(lad));
        go(PcHubNewHub(mpEngine, 0));
    }

    /** Round HL2: a private lobby with a last match to show: the two views (the lobby, the last match). */
    bool twoViews() const
    {
        return !quickAfter() && PcHubGetLobby().state != kPcHubLobbyNone && PcHubLastRaceShown() && !matchLobby();
    }

    /** Round HL2: the card shows the last match's results (a Quick Match's always; a lobby's in its Last view). */
    bool showLast() const
    {
        return quickAfter() || matchLobby() || (twoViews() && mView == kViewLast);    // (TV2: always, a match's)
    }

    /**
     * Round HL2: the view @p view (the lobby or the last match), for @p why (logged). A new match's results open the
     * Last match view; anything a member does in the lobby (Ready, Change track, Rules) goes back to the lobby.
     */
    void setView(int view, const char* why)
    {
        if (view == mView || !twoViews())
            return;
        mView = view;
        HostLog("hub", "ui: lobby: view: %s (%s)", view == kViewLast ? "the last match" : "the lobby", why);
    }

    /** Round HL2: a new match's results (race id) open the Last match view, once; a lobby made after one does not. */
    void followLastRace()
    {
        const PcHubLastRace& lr = PcHubGetLastRace();
        if (!twoViews() || lr.raceId == gViewRace)
            return;
        gViewRace = lr.raceId;
        mView = kViewLobby;
        if (lr.fromLobby)
            setView(kViewLast, "the match's results");
    }

    void toggleReady()
    {
        const PcHubMember* you = PcHubLobbyYou();
        if (!you || you->host || you->spectator || PcHubGetLobby().state != kPcHubLobbyOpen)
            return;                 // (round LU, fork issue #74: the host does not ready: Start is theirs; SV2: nor a
                                    // spectator)
        mReadyReq = PcHubLobbyReady(!you->ready);
        setView(kViewLobby, "ready");
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: lobby: %s", you->ready ? "unready" : "ready");
    }

    void onHubEvent(const PcHubEvent& ev)
    {
        switch (ev.type) {
        case kPcHubLobbyLeft:           // round S3: a party move or a time-out: the toast says why (SOCIAL.md 6.4)
            PcHubSocialClose();
            PcHubSocialInLobby(false);
            HostLog("hub", "ui: lobby left: %s", ev.text);
            go(PcHubNewHub(mpEngine, 0));
            break;
        case kPcHubLobbyClosed:
        case kPcHubLobbyKicked:
            mDialog = kDlgGone;
            mSheet = kSheetClosed;
            snprintf(mGoneBody, sizeof mGoneBody, "%s", ev.text[0] ? ev.text
                     : ev.type == kPcHubLobbyKicked ? "The host removed you from the lobby." : "The lobby closed.");
            snprintf(mGoneTitle, sizeof mGoneTitle, "%s", ev.type == kPcHubLobbyKicked ? "Removed" : "Lobby closed");
            sound(cUISoundInterface::kMenuError);
            HostLog("hub", "ui: lobby gone: %s", mGoneBody);
            break;
        case kPcHubMatchFound:
            HostLog("hub", "ui: lobby: match found");
            go(PcHubNewFoundUi(mpEngine));
            break;
        case kPcHubReply:
            // (round SJ: any refused start says why: the service's words, as "Showoff is a 1v1: exactly 2 riders.")
            if (ev.error && (ev.request == mReadyReq || ev.request == mStartReq || ev.kind == kPcHubReqLobbySettings
                             || ev.kind == kPcHubReqLobbyKick || ev.kind == kPcHubReqLobbyStart
                             || ev.kind == kPcHubReqLobbySpectate)) {     // (round SV2: a full side, an old game)
                PcHubToastNow(ev.text[0] ? ev.text : PcHubErrorText(ev.error), kPcUiToneBad);
                if (ev.kind == kPcHubReqLobbyStart)
                    HostLog("hub", "ui: lobby: start refused: %s", ev.text[0] ? ev.text : PcHubErrorText(ev.error));
            }
            if (ev.error && ev.kind == kPcHubReqLobbySettings && mSheet == kSheetRules) {
                mRulesTrack = PcHubGetLobby().settings.track;      // round TB: refused: the lobby's, as they stand
                mRules = PcHubGetLobby().settings.rules;
            }
            if (ev.request == mReadyReq)
                mReadyReq = 0;
            if (ev.request == mSpectReq)
                mSpectReq = 0;              // round SV2 (a refused switch: its words above)
            if (ev.request == mStartReq)
                mStartReq = 0;
            if (ev.request == mRejoinReq && mRejoinReq) {
                mRejoinReq = 0;             // round H6: a refused rejoin (the race is over): its words
                if (ev.error)
                    PcHubToastNow(ev.text[0] ? ev.text : "That event is over.", kPcUiToneBad);
            }
            break;
        default:
            break;
        }
    }

    /**
     * The code chip beside the plate, and round H7's two buttons beside it (HUB.md 22.6): Copy (the code to the
     * clipboard, shown or hidden; L1) and Show / Hide (a streamer's guard; the choice
     * is saved in pc/hub.txt and holds for every lobby after, across restarts; R1). Hidden, the code is six dots.
     */
    void codeChip(float in)
    {
        const PcHubLobby& l = PcHubGetLobby();
        if (!l.code[0])
            return;
        char code[16];
        snprintf(code, sizeof code, "%.3s-%s", l.code, l.code + (strlen(l.code) > 3 ? 3 : strlen(l.code)));
        bool hidden = PcHubCodeHidden() != 0;
        const char* const kHidden = "***-***";
        float x = PcUiSafe().x + PcUiTextWidth(54.0f, "Lobby") + 74.0f + 24.0f;
        float cw = PcUiTextWidth(30.0f, code), hw = PcUiTextWidth(30.0f, kHidden);
        float w = (cw > hw ? cw : hw) + PcUiTextWidth(17.0f, "CODE") + 54.0f;     // one width, shown or hidden
        PcUiRect chip = {x, 74.0f, w, 56.0f};
        PcUiPanel(chip, in);
        PcUiText(chip.x + 18.0f, chip.y + 19.0f, 17.0f, PcUiAlpha(kPcUiSmall, in), "CODE", kPcUiBold);
        float tx = chip.x + 30.0f + PcUiTextWidth(17.0f, "CODE");
        if (!hidden) {
            PcUiText(tx, chip.y + 11.0f, 30.0f, PcUiAlpha(kPcUiWhite, in), code, kPcUiBold);
        } else {                    // six dots and the dash, the code's width (the font has no dot of its own)
            float step = hw / 7.0f;
            for (int i = 0; i < 7; i++) {
                float cx = tx + (i + 0.5f) * step;
                if (i == 3)
                    PcUiText(cx, chip.y + 11.0f, 30.0f, PcUiAlpha(kPcUiWhite, in), "-", kPcUiAlignCentre | kPcUiBold);
                else
                    PcUiCircle(cx, chip.y + 29.0f, 5.5f, PcUiAlpha(kPcUiWhite, in), 0, 0.0f);
            }
        }
        float bx = chip.x + chip.w + 12.0f;
        bool free = !mDialog && !mSheet;
        if (codeButton("ccopy", &bx, kPcUiTabPrev, "Copy", "Copy the code to the clipboard.", in)
            || (free && PcUiTake(kPcUiTabPrev))) {
            bool ok = PlatClipboardSet(code) != 0;
            sound(ok ? cUISoundInterface::kMenuSelect : cUISoundInterface::kMenuError);
            PcHubToastNow(ok ? "Code copied" : "The clipboard is not available here.",
                          ok ? kPcUiToneInfo : kPcUiToneBad);
            HostLog("hub", "ui: lobby: the code %s", ok ? "copied" : "not copied (no clipboard)");
        }
        if (codeButton("chide", &bx, kPcUiTabNext, hidden ? "Show" : "Hide",
                       hidden ? "Show the code." : "Hide the code: it stays hidden in every lobby until shown.", in)
            || (free && PcUiTake(kPcUiTabNext))) {
            PcHubSetCodeHidden(!hidden);
            sound(cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: lobby: the code %s (saved)", hidden ? "shown" : "hidden");
        }
        if (PcHubSocialOn() && host()) {    // round S3 (SOCIAL.md 4.5, 6.4): the host's visibility row
            bool friends = l.settings.visibility != 0;
            if (codeButton("cvis", &bx, kPcUiConfirm, friends ? "Friends can join" : "Code only",
                           friends ? "Your friends can join from Friends; anyone with the code too. Select: code only."
                                   : "Only riders with the code (or an invite) can join. Select: friends can join.",
                           in) && free) {
                PcHubLobbySettings s = l.settings;
                s.visibility = friends ? 0 : 1;
                PcHubLobbySetSettings(s);
                PcHubSetLobbyChoices(s);    // (saved: pc/hub.txt's lobby line)
                sound(cUISoundInterface::kMenuSelect);
                HostLog("hub", "ui: lobby: visibility %s", friends ? "code only" : "friends can join");
            }
        }
    }

    /** One of the code chip's buttons at *@p x (moved past it): @p action's glyph and @p label. @return activated */
    bool codeButton(const char* id, float* x, int action, const char* label, const char* help, float in)
    {
        const float h = 44.0f, gh = 28.0f, ts = 22.0f;
        float gw = PcUiGlyphWidth(gh, action), w = 14.0f + gw + 8.0f + PcUiTextWidth(ts, label) + 16.0f;
        PcUiRect r = {*x, 80.0f, w, h};
        *x += w + 8.0f;
        PcUiItemState st = PcUiItem(id, r, 0, help);
        PcUiPanel(r, in);
        PcUiFocusBox(r, st.focus * in, st.shine, false);
        PcUiGlyph(r.x + 14.0f, r.y + 0.5f * h, gh, action, in);
        PcUiText(r.x + 14.0f + gw + 8.0f, r.y + 0.5f * h - 0.5f * ts - 1.0f, ts, PcUiAlpha(kPcUiWhite, in), label,
                 kPcUiBold);
        return st.activated;
    }

    /** The race card (the next race) at @p r. */
    void raceCard(const PcUiRect& r, float in)
    {
        const PcHubLobby& l = PcHubGetLobby();
        const PcHubTrack& t = mSheet == kSheetRules ? mRulesTrack : l.settings.track;   // (TB: the host's edit too)
        PcUiPanel(r, in);
        float art = 236.0f, x = r.x + 22.0f, y = r.y + 22.0f, uv[4];
        PcUiRect ar = {x, y, art, art};
        if (PcHubUiCoursePicture(t.location, t.pack >= 0 ? t.engine : 0, uv))   // (round LU: a pack's thumbnail)
            PcUiImage(ar, uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
        else
            PcUiBox(ar, PcUiAlpha(0xFFB0805Au, in), PcUiAlpha(0xFF50301Au, in), true, 0.0f,
                    PcUiAlpha(0xFFFEFBF4u, in), 3.0f);
        float tx = x + art + 22.0f, tw = r.x + r.w - 22.0f - tx, ty = y;
        int event = PcHubTrackEvent(t);
        const PcHubRules& ru = mSheet == kSheetRules ? mRules : l.settings.rules;   // the host's edit, as it goes
        PcUiText(tx, ty, 18.0f, PcUiAlpha(kPcUiSmall, in), event == kPcHubEventRace ? "NEXT RACE" : "NEXT EVENT",
                 kPcUiBold);
        ty += 30.0f;
        ty += PcUiTextWrap(tx, ty, tw, 40.0f, PcUiAlpha(kPcUiWhite, in), t.title[0] ? t.title : "Snow Jam", 0) + 6.0f;
        char line[96], r1[64], r2[64];
        char label[48];                 // round OL1b: the event and its format ("Big Air  -  Jam"); round MF (fork
        PcHubTrackLabel(t, ru.format, label, sizeof label);     // issue #104): the backcountry's race says so too
        snprintf(line, sizeof line, "%s  -  %s", label, t.pack < 0 ? "SSX 3" : PcPacksName(t.pack));
        ty += PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(0xFFF2E6CFu, in), line, kPcUiBold) + 4.0f;
        PcHubRulesText(ru, event, t.location, r1, sizeof r1, r2, sizeof r2);   // the rules, for everyone to read
        ty += PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(0xFFF2E6CFu, in), r1, 0) + 4.0f;
        ty += PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(0xFFF2E6CFu, in), r2, 0) + 4.0f;
        const char* slots = event != kPcHubEventRace ? (ru.format == kPcHubFormatShowoff ? "A 1v1: two riders"
                                                                                         : "Riders only, no AI")
                            : !ru.ai ? "Open slots stay empty" : "AI riders fill open slots";   // (round PM)
        snprintf(line, sizeof line, "%s  -  maxed stats", slots);
        const PcHubMember* me = PcHubLobbyYou();
        if (me && me->needs && t.pack >= 0) {  // round TO: this PC lacks the lobby's Track Packs track: how to fix it
            PcHubNeedsFix(me->needs, t, line, sizeof line);
            PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(kPcUiAmber, in), line, kPcUiBold);
        } else {
            PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
        }
        // the host's buttons along the card's foot: Change track and Rules; while the match runs, End match
        bool h = host();
        bool running = l.state == kPcHubLobbyStarting || l.state == kPcHubLobbyRacing;
        float bw = (r.w - 44.0f - 12.0f) * 0.5f;
        PcUiRect b = {x, r.y + r.h - 22.0f - 54.0f, bw, 54.0f};
        PcUiItemState st = PcHubUiButton("tk", b, "Change track", h && !running ? 0 : kPcUiDisabled,
                                         !h ? "The host picks the track." : running ? "The match is under way."
                                                                                     : "Pick the track and its mode.",
                                         false, in);
        if (st.activated)
            openSheet();
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        b.x += bw + 12.0f;
        if (h && running) {
            st = PcHubUiButton("end", b, "End match", 0, "End the match for everyone: back to the lobby.", false, in);
            if (st.activated) {
                mDialog = kDlgEnd;
                sound(cUISoundInterface::kMenuSelect);
            }
        } else {
            st = PcHubUiButton("rk", b, "Rules", h ? 0 : kPcUiDisabled,
                               h ? "Set the rules: the mode, heats, contact." : "The host sets the rules.", false,
                               in);
            if (st.activated)
                openRules();
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
    }

    /**
     * Round LM (RANKED.md 21): the Last match card's value columns. One match: one column (TIME, SCORE); a match
     * over heats: what it was scored by (TOTAL TIME, POINTS, TOTAL; BEST HEAT for a trick event by its best heat),
     * then each rider's BEST HEAT unless the first already is. A board place's stamp goes on the best heat's value.
     */
    struct LastCols {
        int count;                  ///< 0 (Free Ride), 1 or 2
        const char* head[2];
        bool points[2];             ///< the column's values are points (else times)
        bool best;                  ///< column 2 is each rider's best heat
        int stamp;                  ///< the column a board place's stamp goes on
        float w[2];                 ///< the columns' widths (the widest value or header)
    };

    /** @p lr's columns (LastCols); the widths come later (lastValue). */
    static LastCols lastCols(const PcHubLastRace& lr, int event)
    {
        LastCols c;
        memset(&c, 0, sizeof c);
        if (event == kPcHubEventFreeRide)
            return c;
        const bool trick = PcHubEventTrick(event) || lr.format != kPcHubFormatNone;
        // a match over heats: totals on every row and more than one heat played (an older hub's trick format sent
        // no `played`: its totals say heats)
        const bool heats = lr.matchTotals && lr.heatsPlayed != 1;
        bool bests = false;
        for (int i = 0; i < lr.count; i++)
            bests = bests || lr.riders[i].bestHeat >= 0;
        c.count = 1;
        c.points[0] = trick || (lr.matchTotals && !lr.matchTime);
        if (!heats)
            c.head[0] = trick ? "SCORE" : "TIME";
        else if (lr.matchTime)
            c.head[0] = "TOTAL TIME";
        else if (!trick)
            c.head[0] = "POINTS";
        else if (lr.scoring == kPcHubScoringBest)
            c.head[0] = "BEST HEAT";
        else
            c.head[0] = lr.scoring == kPcHubScoringTotal ? "TOTAL" : "SCORE";
        if (heats && bests && !(trick && lr.scoring == kPcHubScoringBest)) {
            c.count = 2;
            c.head[1] = "BEST HEAT";
            c.points[1] = trick;
            c.best = true;
        }
        c.stamp = c.count - 1;
        return c;
    }

    /** Rider @p s's value in column @p col of @p c ("" none); compared, the gap to the winner @p win. @return red */
    static bool lastValue(const PcHubLastRace& lr, const LastCols& c, int col, const PcHubStanding& s, int win,
                          bool compare, char* out, int size)
    {
        out[0] = 0;
        if (col >= c.count)
            return false;
        const PcHubStanding* w = win >= 0 ? &lr.riders[win] : 0;
        if (col == 1 && c.best) {               // the best heat (compared: none; the gaps are the first column's)
            if (s.bestHeat < 0)
                snprintf(out, size, "%s", c.points[1] ? "-" : "DNF");
            else
                PcHubRecordValue(s.bestHeat, !c.points[1], out, size);
            return false;
        }
        const bool behind = compare && w && w != &s;
        const int event = PcHubTrackEvent(lr.track);
        if (lr.matchTotals && !lr.matchTime) {  // round LU (fork issue #73): a match's points or score over its heats
            snprintf(out, size, behind ? "-%d pts" : "%d pts", behind ? w->matchTotal - s.matchTotal : s.matchTotal);
        } else if (s.score >= 0 && (PcHubEventTrick(event) || lr.format != kPcHubFormatNone)) {
            snprintf(out, size, behind ? "%s-%d pts" : "%s%d pts", !s.finished ? "DNF  " : "",
                     behind ? w->score - s.score : s.score);    // round OL1b
        } else if (!s.finished || s.timeMs < 0) {
            snprintf(out, size, "DNF");
            return false;
        } else if (!behind || w->timeMs < 0) {
            snprintf(out, size, "%d:%02d.%02d", s.timeMs / 60000, s.timeMs / 1000 % 60, s.timeMs / 10 % 100);
            return false;
        } else {                                // round MH (fork issue #38): past a minute as the times
            int gap = s.timeMs - w->timeMs;
            if (gap >= 60000)
                snprintf(out, size, "+%d:%02d.%02d", gap / 60000, gap / 1000 % 60, gap / 10 % 100);
            else
                snprintf(out, size, "+%d.%02d", gap / 1000, gap / 10 % 100);
        }
        return behind;
    }

    /** A board place's stamp ("#2 Record", or "#2" where @p full is false) at its right edge @p right, top @p top. */
    static float lastStamp(float right, float top, int rank, bool full, bool draw, float in)
    {
        char t[24];
        snprintf(t, sizeof t, full ? "#%d Record" : "#%d", rank);
        const float ts = 13.0f, h = 19.0f, w = PcUiTextWidth(ts, t) + 16.0f;
        if (draw) {
            // a slanted yellow plate in a pale rim, dark ink: a stamp pressed onto the corner of the value
            PcUiRect rim = {right - w - 2.0f, top - 2.0f, w + 4.0f, h + 4.0f}, face = {right - w, top, w, h};
            PcUiShadow(face, PcUiAlpha(0x60000000u, in), 3.0f, 6.0f);
            PcUiSlantBox(rim, PcUiAlpha(0xFFC2F4FFu, in), PcUiAlpha(0xFFC2F4FFu, in), 0.18f);
            PcUiSlantBox(face, PcUiAlpha(0xFF18C5F5u, in), PcUiAlpha(0xFF0FAEE0u, in), 0.18f);
            PcUiText(right - 0.5f * w, top + 0.5f * (h - ts) - 1.0f, ts, PcUiAlpha(0xFF001D2Bu, in), t,
                     kPcUiAlignCentre | kPcUiBold);
        }
        return w;
    }

    /**
     * The last race's standings where the race card sits (UX1.md 8.6; round LM: the user's mockup, RANKED.md 21).
     * Round RP3: the match's replay band at the card's foot (pc/hub/hubreplays.cpp: its code, Copy, Save, Watch).
     */
    void lastRace(const PcUiRect& full, float in)
    {
        const PcHubLastRace& lr = PcHubGetLastRace();
        PcUiPanel(full, in);
        const float band = PcHubReplayBandHeight(lr.replay);
        if (band > 0.0f) {
            PcUiRect b = {full.x, full.y + full.h - band - 6.0f, full.w, band};
            PcHubReplayBand(b, lr.replay, in, mSheet || mDialog || PcHubProfileSheetShown());
        }
        const PcUiRect r = {full.x, full.y, full.w, full.h - band};     // (the card's rows and foot above the band)
        float x = r.x + 22.0f, y = r.y + 18.0f, w = r.w - 44.0f;
        float hw = PcUiText(x, y, 28.0f, PcUiAlpha(kPcUiWhite, in), "Last match", kPcUiBold);   // HL2: was "Last race"
        int event = PcHubTrackEvent(lr.track);
        const bool ride = event == kPcHubEventFreeRide;     // round OF2: no objective: who rode, no places
        const bool trick = PcHubEventTrick(event) || lr.format != kPcHubFormatNone;
        if (lr.outcome == kPcHubRaceEnded)      // round OL1b: the standings when the host ended it
            PcUiText(x + hw + 14.0f, y + 6.0f, 20.0f, PcUiAlpha(kPcUiAmber, in), "Ended by the host", kPcUiBold);
        else if (ride)
            PcUiText(x + hw + 14.0f, y + 6.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), "Session over", kPcUiBold);
        // round LM: "TRACK  -  MODE" (Race, Jam, Showoff; a Marathon's run as the 2003 game names it, "Peak 2 Race"),
        // then a short line only where it says something: the heats, a trick format's event ("Big Air, 2 heats")
        char line[96], sub[48] = "";
        const int played = lr.matchTotals && lr.heatsPlayed != 1 ? lr.heatsPlayed : 0;
        if (PcHubEventMarathon(event))          // round MR2
            snprintf(line, sizeof line, "%s %s", lr.track.title, event == kPcHubEventMarathonRace ? "Race" : "Jam");
        else if (trick)
            snprintf(line, sizeof line, "%s  -  %s", lr.track.title,
                     lr.format == kPcHubFormatShowoff ? "Showoff" : "Jam");
        else
            snprintf(line, sizeof line, "%s  -  %s", lr.track.title, PcHubEventName(event));
        // round MF (fork issue #104): the backcountry's race names its course type too ("Happiness  -  Race",
        // "Backcountry"), as a trick event's does ("Happiness  -  Jam", "Backcountry")
        const bool bcRace = event == kPcHubEventRace && PcHubBackcountry(lr.track);
        const char* type = trick && !PcHubEventMarathon(event) ? PcHubEventName(event) : bcRace ? "Backcountry" : "";
        if (type[0] && played > 1)
            snprintf(sub, sizeof sub, "%s, %d heats", type, played);
        else if (type[0])
            snprintf(sub, sizeof sub, "%s", type);
        else if (played > 1)
            snprintf(sub, sizeof sub, "%d heats", played);
        float subTW = sub[0] ? PcUiTextWidth(17.0f, sub) : 0.0f, subW = sub[0] ? 26.0f + subTW : 0.0f;
        float lineW = PcUiTextWidth(20.0f, line);
        if (lineW + subW > w - hw - 24.0f)      // (a long Track Packs title: the short line goes first)
            subW = 0.0f;
        PcUiText(x + w - subW, y + 6.0f, 20.0f, PcUiAlpha(0xFFE0C9A9u, in), line, kPcUiAlignRight | kPcUiBold);
        if (subW > 0.0f) {                     // a dot between them (the font has no middle dot)
            PcUiRect dot = {x + w - subTW - 16.0f, y + 14.0f, 6.0f, 6.0f};
            PcUiBox(dot, PcUiAlpha(0xFFBDA37Fu, in), PcUiAlpha(0xFFBDA37Fu, in), false, 3.0f, 0, 0.0f);
            PcUiText(x + w, y + 8.0f, 17.0f, PcUiAlpha(0xFFBDA37Fu, in), sub, kPcUiAlignRight);
        }
        if (lr.ranked && !lr.rated && PcHubShowRanks() && lr.outcome != kPcHubRaceEnded && !ride) {
            // round URC: why a match that counts was not rated, the long form only where it fits beside the course
            float room = w - hw - 14.0f - lineW - subW - 18.0f;
            const char* note = !strcmp(lr.why, "the day's limit") ? "Not rated: the day's limit" : "Not rated";
            note = PcUiTextWidth(20.0f, note) <= room ? note : "Not rated";
            if (PcUiTextWidth(20.0f, note) <= room)
                PcUiText(x + hw + 14.0f, y + 6.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), note, kPcUiBold);
        }
        y += 48.0f;
        int win = -1;
        for (int i = 0; i < lr.count; i++)
            if (lr.riders[i].place == 1)
                win = i;
        const bool compare = gCompareRace == lr.raceId;    // round HL (fork issue #18)
        // round LM: the columns, sized to their widest value or header; the rank column (each human's badge and RP
        // change, or the placement's; none with Show ranks off), sized to its widest
        LastCols c = lastCols(lr, event);
        float rankW = 0.0f;
        for (int i = 0; i < lr.count; i++) {
            const PcHubStanding& s = lr.riders[i];
            char v[24];
            for (int k = 0; k < c.count; k++) {
                lastValue(lr, c, k, s, win, compare, v, sizeof v);
                float vw = PcUiTextWidth(k ? 22.0f : 23.0f, v);
                c.w[k] = c.w[k] > vw ? c.w[k] : vw;
            }
            if (s.ladder.known && s.id > 0 && PcHubShowRanks()) {
                float mw = PcHubUiRankMark(0.0f, 0.0f, s.ladder, 0.0f, false);
                rankW = rankW > mw ? rankW : mw;
            }
        }
        const float colGap = 30.0f, hs = 15.0f;
        for (int k = 0; k < c.count; k++) {
            float hw2 = PcUiTextWidth(hs, c.head[k]);
            c.w[k] = (c.w[k] > hw2 ? c.w[k] : hw2) + 6.0f;
        }
        float colRight[2] = {x + w - (c.count == 2 ? c.w[1] + colGap : 0.0f), x + w};
        float valuesLeft = c.count ? colRight[0] - c.w[0] : x + w;
        const float nx = x + 50.0f + (rankW > 0.0f ? rankW + 14.0f : 0.0f);
        if (c.count) {                          // the columns' headers over the rows
            for (int k = 0; k < c.count; k++)
                PcUiText(colRight[k], y - 2.0f, hs, PcUiAlpha(kPcUiSmall, in), c.head[k], kPcUiAlignRight | kPcUiBold);
            y += 30.0f;                         // (room for the first row's stamp under them)
        }
        for (int p = 1; p <= kPcHubSlots; p++)
            for (int i = 0; i < lr.count; i++) {
                const PcHubStanding& s = lr.riders[i];
                if (s.place != p)
                    continue;
                PcUiRect row = {x - 8.0f, y, w + 16.0f, 40.0f};
                if (s.you)
                    PcUiBox(row, PcUiAlpha(0x40226AFFu, in), PcUiAlpha(0x10226AFFu, in), false, 0.0f,
                            PcUiAlpha(kPcUiOrange, in), 2.0f);
                if (s.id > 0)
                    PcHubUiNameplate(s.name, row, in);      // round ACGAME
                // round LM: a board place this match set (its run is the rider's best there: `new_best`) as a stamp
                // on the top-right of the value that set it; a run the bot rode enters no board
                const bool stamped = s.boardRank > 0 && s.newBest && !s.autoRode && s.id >= 0 && c.count > 0;
                char v[24];
                float stampW = 0.0f, stampRight = 0.0f, stampTop = y;
                bool full = true;
                if (stamped) {
                    lastValue(lr, c, c.stamp, s, win, compare, v, sizeof v);
                    stampRight = colRight[c.stamp] + 8.0f;
                    // (above the value's digits: the first column's bold 23 px stand 1 px higher than the second's)
                    stampTop = y - (c.stamp ? 10.0f : 13.0f);
                    stampW = lastStamp(stampRight, stampTop, s.boardRank, true, false, in);
                    full = stampW <= c.w[c.stamp] + 8.0f;     // "#2 Record" over the column; else "#2"
                    stampW = lastStamp(stampRight, stampTop, s.boardRank, full, false, in);
                }
                if (s.id > 0 && !mSheet && !PcHubProfileSheetShown()) {
                    // round R3: a human's row opens their profile (RANKED.md 6.4: the Last match card's riders);
                    // round LM: your stamp opens the board ("lrk"), the row the rest
                    char id[8];
                    snprintf(id, sizeof id, "lr%d", i);
                    float hx = x - 8.0f, hr = s.you && stamped && lr.board[0] ? stampRight - stampW - 6.0f
                                                                              : x + w + 8.0f;
                    PcUiRect hit = {hx, y, hr - hx, 40.0f};
                    PcUiItemState st = PcUiItem(id, hit, 0, "Select: this rider's profile.");
                    PcUiFocusBox(hit, st.focus * in, st.shine, false);
                    if (st.activated) {
                        PcHubProfileSheetOpen(s.you ? 0 : s.name, "the Last match card");
                        sound(cUISoundInterface::kMenuSelect);
                    }
                }
                char pl[8];
                snprintf(pl, sizeof pl, "%d", s.place);
                if (ride)
                    snprintf(pl, sizeof pl, "-");     // round OF2: no places
                PcUiText(x + 14.0f, y + 4.0f, 30.0f, PcUiAlpha(kPcUiWhite, in), pl, kPcUiAlignCentre | kPcUiBold);
                PcUiRect bar = {x + 34.0f, y + 8.0f, 5.0f, 24.0f};
                PcUiBox(bar, PcHubUiSlotColour(s.slot, in), PcHubUiSlotColour(s.slot, in), false, 0.0f, 0, 0.0f);
                // round LM: the rank's badge and RP change (or the placement's) after the colour bar, no rank words
                if (rankW > 0.0f && s.ladder.known && s.id > 0 && PcHubShowRanks())
                    PcHubUiRankMark(x + 50.0f, y + 20.0f, s.ladder, in, true);
                // the values, right-aligned in their columns (round HL, fork issue #18: compared, the gaps to the
                // leader, the riders behind in red)
                for (int k = 0; k < c.count; k++) {
                    bool red = lastValue(lr, c, k, s, win, compare, v, sizeof v);
                    unsigned int ink = red ? kPcUiRed : k ? 0xFFEEE0CFu : kPcUiWhite;
                    PcUiText(colRight[k], y + (k ? 8.0f : 7.0f), k ? 22.0f : 23.0f, PcUiAlpha(ink, in), v,
                             kPcUiAlignRight | (k ? 0 : kPcUiBold));
                }
                // the name, then the AI / AUTO tag and the character where they fit
                const char* nm = s.id < 0 ? "AI rider" : s.name;
                const char* tag = s.autoRode ? "AUTO" : s.id < 0 ? "AI" : 0;
                float tagW = tag ? PcUiTextWidth(16.0f, tag) + 18.0f : 0.0f;
                float ns = 23.0f;
                const float markW = s.id > 0 ? PcHubUiMarkWidth(s.name, 22.0f) : 0.0f;
                const float room = valuesLeft - 16.0f - nx - (tag ? tagW + 10.0f : 0.0f) - markW;
                while (ns > 17.0f && PcUiTextWidth(ns, nm) > room)
                    ns -= 1.0f;
                float nw = PcUiText(nx, y + 7.0f + (23.0f - ns) * 0.5f, ns, PcUiAlpha(kPcUiWhite, in), nm, kPcUiBold);
                if (markW > 0.0f)
                    PcHubUiMark(s.name, nx + nw, y + 20.0f, 22.0f, in);
                float tx = nx + nw + markW + 10.0f;
                const char* ch = PcHubCharacterName(s.character);
                if (PcUiTextWidth(18.0f, ch) + 10.0f <= room - nw - 10.0f) {
                    tx += 10.0f + PcUiText(tx, y + 10.0f, 18.0f, PcUiAlpha(kPcUiMuted, in), ch, 0);
                }
                if (tag)
                    PcHubUiBadge(tx, y + 20.0f, tag, s.autoRode ? 0xFFFF8CB1u : 0xFFF2E6CFu,
                                 s.autoRode ? 0xFF330F1Au : 0xFF50350Bu, in);
                if (stamped) {
                    lastStamp(stampRight, stampTop, s.boardRank, full, true, in);
                    if (s.you && lr.board[0] && !mSheet && !PcHubProfileSheetShown()) {
                        // round LB3: your board place opens that board (the Records view, as a sheet over the lobby)
                        PcUiRect hit = {stampRight - stampW - 4.0f, stampTop - 3.0f, stampW + 8.0f, 26.0f};
                        PcUiItemState st = PcUiItem("lrk", hit, 0, "Your place on this board: opens the board.");
                        PcUiFocusBox(hit, st.focus * in, st.shine, false);
                        if (st.activated)
                            openRecords(lr.board, "the stamp");
                    }
                }
                y += 44.0f;
            }
        if (lr.xp.known)        // round R3: your XP bar at the card's foot, filling to the new value (RANKED.md 6.3)
            xpBar(lr.xp, x, r.y + r.h - 22.0f - 54.0f - (quickAfter() || matchLobby() ? 0.0f : 40.0f) - 50.0f, w, in);
        float tx = x;                               // the toggle's place on the card's foot
        if (matchLobby())
            tx += 230.0f + 12.0f + 160.0f + 12.0f;  // (round TV2: after Go again and Leave)
        else if (!quickAfter())
            tx += 300.0f + 12.0f;                   // (after Back to the lobby)
        if (!ride && win >= 0)
            compareButton(lr, tx, r.y + r.h - 22.0f - 54.0f, in);
        if (quickAfter())
            return;
        if (matchLobby()) {             // round TV2: the match lobby's two ways on: Go again (the default) and Leave
            bool again = goingAgain();
            PcUiRect ga = {x, r.y + r.h - 22.0f - 54.0f, 230.0f, 54.0f}, lv = {x + 242.0f, ga.y, 160.0f, 54.0f};
            PcUiItemState st = PcHubUiButton("ga", ga, again ? "Going again" : "Go again",
                                             kPcUiDefault | (again ? kPcUiDisabled : 0),
                                             again ? "You go again: the next vote opens soon." : "Ride the next event "
                                             "with this group.", !again, in);
            if (st.activated)
                goAgain("the button");
            st = PcHubUiButton("lm", lv, "Leave", 0, "Back to the Play tab.", false, in);
            if (st.activated)
                leaveMatch("the button");
            return;
        }
        // round HL2: the next match as the lobby has it (the event and its format too), and the way back to the lobby
        const PcHubLobby& l = PcHubGetLobby();
        const PcHubTrack& t = l.settings.track;
        int next = PcHubTrackEvent(t);
        y = r.y + r.h - 22.0f - 54.0f - 40.0f;
        char label[48];                 // (round MF: the course type and the mode: "Backcountry  -  Race")
        PcHubEventLabel(next, l.settings.rules.format, PcHubBackcountry(t), label, sizeof label);
        snprintf(line, sizeof line, "Next: %s  -  %s", t.title, label);
        PcUiText(x, y, 21.0f, PcUiAlpha(0xFFCCE0FFu, in), line, 0);
        PcUiRect b = {x, r.y + r.h - 22.0f - 54.0f, 300.0f, 54.0f};
        PcUiItemState st = PcHubUiButton("lv", b, "Back to the lobby", 0,
                                         host() ? "The lobby: the next match's track, rules and Start."
                                                : "The lobby: the next match's track and rules, and Ready.",
                                         false, in);
        if (st.activated) {
            setView(kViewLobby, "the button");
            sound(cUISoundInterface::kMenuSelect);
        }
    }

    /**
     * Round R3: your level and XP bar at (@p x, @p y), @p w wide; round LM (the user's notes): the match's XP is
     * part of the bar, the gained part in lime growing from where you were, "+N XP" after it, then your XP into the
     * level ("LEVEL UP" after the level when it rose: the gained part is then all of the fill).
     */
    void xpBar(const PcHubXpGain& xp, float x, float y, float w, float in)
    {
        float t = PcUiAppear("lr-xp", 1200.0f);
        t = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        const PcHubProfile* me = PcHubGetProfile(0);
        PcHubUiLevelFrame(x + 20.0f, y + 20.0f, 19.0f, xp.level, me ? me->frame : "plain", in);
        char line[48], gain[24];
        snprintf(line, sizeof line, "Level %d", xp.level);
        float lw = PcUiText(x + 50.0f, y + 8.0f, 22.0f, PcUiAlpha(kPcUiInk, in), line, kPcUiBold);
        float bx = x + 50.0f + lw + 16.0f;
        if (xp.levelUp)
            bx += 8.0f + PcHubUiBadge(bx - 6.0f, y + 20.0f, "LEVEL UP", kPcUiAmber, 0xFF14334Au, in);
        snprintf(gain, sizeof gain, "+%d XP", xp.gained);
        snprintf(line, sizeof line, "%d / %d XP", xp.intoLevel, xp.levelXp);
        float gw = PcUiTextWidth(21.0f, gain), vw = PcUiTextWidth(20.0f, line);
        float bw = x + w - bx - 14.0f - gw - 14.0f - vw;
        float to = xp.levelXp > 0 ? (float)xp.intoLevel / xp.levelXp : 0.0f;
        float from = xp.levelUp || xp.levelXp <= 0 ? 0.0f : (float)(xp.intoLevel - xp.gained) / xp.levelXp;
        from = from < 0.0f ? 0.0f : from > 1.0f ? 1.0f : from;
        to = to < from ? from : to > 1.0f ? 1.0f : to;
        float q = from + (to - from) * t;
        if (bw > 40.0f) {
            PcUiRect track = {bx, y + 15.0f, bw, 10.0f};
            PcUiBox(track, PcUiAlpha(0x33FFFFFFu, in), PcUiAlpha(0x33FFFFFFu, in), false, 5.0f, 0, 0.0f);
            if (q > 0.0f) {                     // the gained part first (lime, to q), the part you had over it
                PcUiRect gained = {bx, y + 15.0f, bw * q, 10.0f};
                PcUiBox(gained, PcUiAlpha(kPcUiLime, in), PcUiAlpha(kPcUiLime, in), false, 5.0f, 0, 0.0f);
            }
            if (from > 0.0f) {
                PcUiRect had = {bx, y + 15.0f, bw * from, 10.0f};
                PcUiBox(had, PcUiAlpha(kPcUiOrange, in), PcUiAlpha(kPcUiAmber, in), false, 5.0f, 0, 0.0f);
            }
            PcUiText(bx + bw + 14.0f, y + 8.0f, 21.0f, PcUiAlpha(kPcUiLime, in), gain, kPcUiBold);
            PcUiText(x + w, y + 9.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
        } else {
            PcUiText(x + w, y + 8.0f, 21.0f, PcUiAlpha(kPcUiLime, in), gain, kPcUiAlignRight | kPcUiBold);
        }
    }

    /**
     * Round HL (fork issue #18): the last match's toggle at (@p x, @p y): each rider's score or time (white), or the
     * gaps to the leader (the riders behind in red). Its label says what it switches to.
     */
    void compareButton(const PcHubLastRace& lr, float x, float y, float in)
    {
        const bool compare = gCompareRace == lr.raceId;
        const char* label = compareLabel(lr);
        const float h = 54.0f, gh = 34.0f, ts = 26.0f;  // the code chip's buttons' look: the key's glyph, the label
        float gw = PcUiGlyphWidth(gh, kPcUiOption), w = 16.0f + gw + 10.0f + PcUiTextWidth(ts, label) + 20.0f;
        PcUiRect b = {x, y, w, h};
        PcUiItemState st = PcUiItem("cmp", b, 0, compare ? "Each rider's own result."
                                                         : "Each rider against the leader: the riders behind in red.");
        PcUiPanel(b, in);
        PcUiFocusBox(b, st.focus * in, st.shine, false);
        PcUiGlyph(b.x + 16.0f, b.y + 0.5f * h, gh, kPcUiOption, in);
        PcUiText(b.x + 16.0f + gw + 10.0f, b.y + 0.5f * h - 0.5f * ts - 1.0f, ts, PcUiAlpha(kPcUiWhite, in), label,
                 kPcUiBold);
        gCompareShown = true;
        if (st.activated)
            setCompare(lr, !compare, "the button");
    }

    /** Round HL: the results' toggle's label (the view it switches to) for @p lr. */
    static const char* compareLabel(const PcHubLastRace& lr)
    {
        if (gCompareRace != lr.raceId)
            return "Show gaps";
        return PcHubEventTrick(PcHubTrackEvent(lr.track)) || lr.format != kPcHubFormatNone
               || (lr.matchTotals && !lr.matchTime) ? "Show scores" : "Show times";   // (LU: a points match)
    }

    /** Round HL (fork issue #18): the last match's results compared with the leader (@p on) or not, for @p why. */
    void setCompare(const PcHubLastRace& lr, bool on, const char* why)
    {
        if (on == (gCompareRace == lr.raceId))
            return;
        gCompareRace = on ? lr.raceId : -1;
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: lobby: results: %s (%s)", on ? "the gaps to the leader" : "each rider's score or time",
                why);
    }

    /**
     * Round TV2: a match lobby's roster row @p i (@p row, @p rowH high): the level, the name, the rider, and the state
     * chip (Go again, Back, Results with its dots, Left: dimmed); Select opens the rider's profile or action sheet.
     */
    void matchRow(const PcHubMember& p, int i, const PcUiRect& row, float rowH, float in)
    {
        char id[8];
        snprintf(id, sizeof id, "m%d", i);
        PcUiItemState st = PcUiItem(id, row, 0, p.you ? "Select: your profile." : "Select: their profile.");
        if (st.focused)
            mFocusRow = i;
        float a = p.where == kPcHubWhereLeft ? in * 0.5f : in;
        PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
        if (p.you)
            PcUiBox(shown, PcUiAlpha(0x30226AFFu, a), PcUiAlpha(0x08226AFFu, a), false, 0.0f,
                    PcUiAlpha(kPcUiOrange, a), 2.0f);
        PcUiFocusBox(shown, st.focus * in, st.shine, false);
        PcUiRect bar = {shown.x + 4.0f, shown.y + 12.0f, 5.0f, rowH - 24.0f};
        PcUiBox(bar, PcHubUiSlotColour(i, a), PcHubUiSlotColour(i, a), false, 0.0f, 0, 0.0f);
        PcHubUiNameplate(p.name, shown, a * (1.0f - 0.6f * st.focus));      // round ACGAME: what the rider wears
        PcHubUiRiderLevel(shown.x + 36.0f, shown.y + 0.5f * rowH, 17.0f, p.level, p.name, a);
        float chipW = PcHubUiWhereChip(shown.x + shown.w - 16.0f, shown.y + 0.5f * rowH, p.where, a);
        float nx = shown.x + 66.0f, ns = 27.0f;
        const float room = shown.w - 66.0f - 16.0f - chipW - 12.0f - PcHubUiMarkWidth(p.name, 26.0f);
        while (ns > 19.0f && PcUiTextWidth(ns, p.name) > room)
            ns -= 1.0f;
        const float nw = PcUiText(nx, shown.y + 10.0f + (27.0f - ns) * 0.5f, ns, PcUiAlpha(kPcUiWhite, a), p.name,
                                  kPcUiBold);
        PcHubUiMark(p.name, nx + nw, shown.y + 26.0f, 26.0f, a);
        PcUiText(nx, shown.y + 44.0f, 20.0f, PcUiAlpha(kPcUiMuted, a),
                 p.assigned >= 0 ? PcHubCharacterName(p.assigned) : "", 0);
        if (st.activated && p.you) {
            PcHubProfileSheetOpen(0, "the match lobby's roster");
            sound(cUISoundInterface::kMenuSelect);
        } else if (st.activated) {
            mKick = p.id;
            mKickCan = false;
            snprintf(mKickName, sizeof mKickName, "%s", p.name);
            sound(cUISoundInterface::kMenuSelect);
            if (PcHubSocialOn())
                PcHubSocialActions(p.name, 1u << kPcHubActProfile, true);
            else
                mDialog = kDlgRider;
        }
    }

    /**
     * Round SV2: a toast when your place changes without your own switch: a join that came in as a spectator (the
     * rider places full, or the event under way), the host's moves. The state outlives the screen (back from events).
     */
    void spectateNotes(const PcHubMember* me)
    {
        const PcHubLobby& l = PcHubGetLobby();
        int now = me ? (me->spectator ? 1 : 0) : -1;
        if (l.id != gSpectLobby)
            gSpectLobby = l.id, gSpectWas = -1;
        if (now < 0 || now == gSpectWas)
            return;
        bool asked = PcHubSpectateAsked(now != 0);
        const char* note = gSpectWas < 0 ? (now ? "Joined as a spectator." : 0)
                           : asked ? 0 : now ? "The host made you a spectator." : "The host made you a rider.";
        if (note) {
            PcHubToastNow(note, kPcUiToneInfo);
            HostLog("hub", "ui: lobby: %s", note);
        }
        gSpectWas = now;
    }

    /** The roster's rows and the button under it, at @p r (the panel). */
    void roster(const PcUiRect& r, float in)
    {
        const PcHubLobby& l = PcHubGetLobby();
        bool quick = quickAfter();
        PcHubMember m[kPcHubSlots];
        int count = l.count;
        memcpy(m, l.members, sizeof m);
        if (quick) {                                // round H2: after a quick match, its riders and their votes
            const PcHubMatch& qm = PcHubGetMatch();
            count = 0;
            for (int i = 0; i < qm.count; i++)
                if (qm.riders[i].id > 0)
                    m[count++] = qm.riders[i];
        }
        Assigned(m, count);                         // the live assignment: who would ride whom right now
        float x = r.x + 20.0f, y = r.y + 16.0f, w = r.w - 40.0f;
        float rowH = 80.0f, panelH = kRosterH;
        PcUiRect pr = {r.x, r.y, r.w, panelH};
        PcUiPanel(pr, in);
        char line[96];
        PcUiText(x, y, 28.0f, PcUiAlpha(kPcUiWhite, in), "Riders", kPcUiBold);
        bool showoff = !quick ? l.settings.rules.format == kPcHubFormatShowoff     // round OL1b: a 1v1's two
                              : PcHubGetLastRace().format == kPcHubFormatShowoff;   // R3b: after a quick 1v1 too
        const bool match = matchLobby();
        showoff = match ? l.format == kPcHubFormatShowoff : showoff;
        if (match && l.nextAt) {        // round TV2: the next vote at the latest (every rider's Go again: sooner)
            int left = (int)(l.nextAt - PcHubNowMs());
            Clock(line, sizeof line, left < 0 ? 0 : left);
            float cw = PcUiText(x + w, y - 1.0f, 30.0f, PcUiAlpha(kPcUiAmber, in), line, kPcUiAlignRight | kPcUiBold);
            PcUiText(x + w - cw - 10.0f, y + 8.0f, 19.0f, PcUiAlpha(kPcUiMuted, in), "Next vote", kPcUiAlignRight);
        } else if (match && l.state != kPcHubLobbyOpen) {
            PcUiText(x + w, y + 6.0f, 21.0f, PcUiAlpha(kPcUiAmber, in), "Voting", kPcUiAlignRight | kPcUiBold);
        } else {
            snprintf(line, sizeof line, "%d of %d", count, showoff ? (int)kPcHubShowoffRiders : (int)kPcHubSlots);
            PcUiText(x + w, y + 6.0f, 21.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
        }
        y += 46.0f;
        bool h = host();
        mFocusRow = -1;
        for (int i = 0; i < kPcHubSlots; i++) {
            PcUiRect row = {x - 6.0f, y, w + 12.0f, rowH};
            char id[8];
            snprintf(id, sizeof id, "m%d", i);
            if (i < count && match) {
                matchRow(m[i], i, row, rowH, in);   // round TV2: a match lobby's rider and where they are
            } else if (i < count) {
                const PcHubMember& p = m[i];
                // round R3 (SOCIAL.md 6.4): Select opens a small action sheet: Profile (and Remove for the host)
                const char* help = p.you ? "Select: your profile."
                                   : h && !quick ? "Select: their profile, or remove them from the lobby."
                                                 : "Select: their profile.";
                char fix[160];
                if (p.you && p.needs && !quick) {   // round TO: the fix for this PC's missing Track Packs track
                    PcHubNeedsFix(p.needs, l.settings.track, fix, sizeof fix);
                    help = fix;
                }
                PcUiItemState st = PcUiItem(id, row, 0, help);
                if (st.focused)
                    mFocusRow = i;                  // round H4C: the scene's camera frames this member's rider
                PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
                if (p.you)
                    PcUiBox(shown, PcUiAlpha(0x30226AFFu, in), PcUiAlpha(0x08226AFFu, in), false, 0.0f,
                            PcUiAlpha(kPcUiOrange, in), 2.0f);
                PcUiFocusBox(shown, st.focus * in, st.shine, false);
                PcUiRect bar = {shown.x + 4.0f, shown.y + 12.0f, 5.0f, rowH - 24.0f};
                PcUiBox(bar, PcHubUiSlotColour(i, in), PcHubUiSlotColour(i, in), false, 0.0f, 0, 0.0f);
                // round ACGAME: what the rider wears: the nameplate, the level's frame (round R3), the mark
                PcHubUiNameplate(p.name, shown, in * (1.0f - 0.6f * st.focus));
                PcHubUiRiderLevel(shown.x + 36.0f, shown.y + 0.5f * rowH, 17.0f, p.level, p.name, in);
                float nx = shown.x + 66.0f;
                float nw = PcUiText(nx, shown.y + 10.0f, 27.0f, PcUiAlpha(kPcUiWhite, in), p.name, kPcUiBold);
                nw += PcHubUiMark(p.name, nx + nw, shown.y + 26.0f, 26.0f, in);
                if (p.host && quick)
                    PcHubUiBadge(nx + nw + 10.0f, shown.y + 10.0f + 15.0f, "HOST", 0xFF3DC2FFu, 0xFF14334Au, in);
                if (quick && rankedAfter() >= 0 && !PcHubShowRanks()) {     // round URC: no ranks: the rider
                    snprintf(line, sizeof line, "%s", PcHubCharacterName(p.assigned));
                } else if (quick && rankedAfter() >= 0) {   // round R3: no vote after a ranked match: their rank
                    snprintf(line, sizeof line, "%s", p.rank[0] ? p.rank : "Ranked");
                    const PcHubLastRace& lr = PcHubGetLastRace();
                    for (int k = 0; k < lr.count; k++) {    // round R3b: as the match left it (the card's chip)
                        const PcHubLadderLine& l = lr.riders[k].ladder;
                        if (lr.riders[k].id != p.id || !l.known)
                            continue;
                        if (l.noShow)
                            snprintf(line, sizeof line, "No-show");
                        else if (l.label[0])
                            snprintf(line, sizeof line, "%s", l.label);
                        else
                            snprintf(line, sizeof line, "Placement %d/%d", l.played, l.of);
                    }
                } else if (quick) {
                    snprintf(line, sizeof line, "%s", p.again ? "Votes to go again" : "Deciding");
                } else if (p.needs) {               // round TO: they lack the lobby's Track Packs track
                    const PcHubTrack& lt = l.settings.track;
                    if (p.needs == kPcHubNeedsPack)
                        snprintf(line, sizeof line, "Needs %s", lt.pack >= 0 ? PcPacksName(lt.pack) : "the pack");
                    else
                        snprintf(line, sizeof line, "Needs updating");
                } else {                            // round H7: the rider alone (Ready / Waiting is on the right)
                    snprintf(line, sizeof line, "%s%s", PcHubCharacterName(p.assigned),
                             Ready(p) ? "" : " if ready now");
                }
                PcUiText(nx, shown.y + 44.0f, 20.0f, PcUiAlpha(!quick && p.needs ? kPcUiAmber : kPcUiMuted, in), line,
                         !quick && p.needs ? kPcUiBold : 0);
                bool ok = p.ready;
                if (quick)
                    ok = p.again;
                const char* em = quick ? (rankedAfter() >= 0 ? "" : ok ? "Again" : "Deciding")
                                       : ok ? "Ready" : "Waiting";
                if (p.host && !quick) {     // round LU (fork issue #74): the host's tag in place of Ready / Waiting
                    float bw = PcUiTextWidth(16.0f, "HOST") + 18.0f;
                    PcHubUiBadge(shown.x + shown.w - 16.0f - bw, shown.y + 37.0f, "HOST", 0xFF3DC2FFu, 0xFF14334Au,
                                 in);
                } else {
                    PcUiText(shown.x + shown.w - 16.0f, shown.y + 24.0f, 26.0f,
                             PcUiAlpha(ok ? kPcUiLime : kPcUiSoft, in), em, kPcUiAlignRight | kPcUiBold);
                }
                if (st.activated)                   // round R3: your profile, or the action sheet (SOCIAL.md 6.4)
                    memberSheet(p, quick);
            } else if (showoff && i >= kPcHubShowoffRiders && !quick && !match
                       && i - kPcHubShowoffRiders < l.spectatorCount) {
                // round SV2: a Showoff's spare rows list its spectators (no strip)
                spectatorItem(l.spectators[i - kPcHubShowoffRiders], i - kPcHubShowoffRiders, row, in, quick);
            } else if (showoff && i >= kPcHubShowoffRiders) {
                int shown = quick || match ? 0 : l.spectatorCount;
                PcUiText(row.x + 66.0f, row.y + 24.0f, 22.0f, PcUiAlpha(0x60F5D678u, in),
                         i == kPcHubShowoffRiders + shown ? "Showoff is a 1v1" : "", 0);    // the slots it doesn't use
            } else if (match && l.format == kPcHubFormatNone) {    // round TV2: a Race's free places: AI riders
                PcUiRect bar = {row.x + 4.0f, row.y + 12.0f, 5.0f, rowH - 24.0f};
                PcUiBox(bar, PcHubUiSlotColour(i, in * 0.6f), PcHubUiSlotColour(i, in * 0.6f), false, 0.0f, 0, 0.0f);
                PcUiText(row.x + 66.0f, row.y + 24.0f, 27.0f, PcUiAlpha(kPcUiSoft, in), "AI rider", kPcUiBold);
                PcHubUiWhereChip(row.x + row.w - 16.0f, row.y + 0.5f * rowH, -1, in);
            } else if (match) {             // a Jam's: matchmaking may fill them at the next vote
                PcUiBox(row, 0, 0, false, 0.0f, PcUiAlpha(0x30F5D678u, in), 2.0f);
                PcUiText(row.x + 36.0f, row.y + 22.0f, 30.0f, PcUiAlpha(0x80F5D678u, in), "+",
                         kPcUiAlignCentre | kPcUiBold);
                PcUiText(row.x + 66.0f, row.y + 24.0f, 27.0f, PcUiAlpha(kPcUiSoft, in), "Open slot", kPcUiBold);
            } else {
                PcUiRect shown = row;
                if (PcHubSocialOn() && !quick) {    // round S3 (SOCIAL.md 6.4): an open slot invites a friend
                    char sid[8];
                    snprintf(sid, sizeof sid, "os%d", i);
                    PcUiItemState os = PcUiItem(sid, row, 0, "Select: invite a friend to this lobby.");
                    shown.x += 6.0f * os.focus;
                    PcUiFocusBox(shown, os.focus * in, os.shine, false);
                    PcHubUiBadge(shown.x + shown.w - 16.0f - PcUiTextWidth(17.0f, "Invite a friend") - 24.0f,
                                 shown.y + 0.5f * rowH, "Invite a friend", 0x40FFFFFFu, kPcUiWhite, in);
                    if (os.activated) {
                        sound(cUISoundInterface::kMenuSelect);
                        PcHubInviteSheetOpen();
                    }
                }
                PcUiBox(shown, 0, 0, false, 0.0f, PcUiAlpha(0x30F5D678u, in), 2.0f);
                PcUiText(shown.x + 36.0f, shown.y + 22.0f, 30.0f, PcUiAlpha(0x80F5D678u, in), "+",
                         kPcUiAlignCentre | kPcUiBold);
                PcUiText(shown.x + 66.0f, shown.y + 10.0f, 27.0f, PcUiAlpha(kPcUiSoft, in), "Open slot", kPcUiBold);
                PcUiText(shown.x + 66.0f, shown.y + 44.0f, 20.0f, PcUiAlpha(kPcUiMuted, in),
                         !l.settings.rules.ai || !PcHubEventTakesAi(PcHubTrackEvent(l.settings.track))
                             ? "Stays empty" : "AI rider at the start", 0);        // (round PM: the rules' AI riders)
            }
            y += rowH + 6.0f;
        }
        // the button: Ready, the host's Start, or the vote
        PcUiRect b = {r.x, r.y + panelH + 16.0f, r.w, 76.0f};
        const PcHubMember* you = PcHubLobbyYou();
        const PcHubMember* wait = firstWaiting();
        PcUiItemState st;
        memset(&st, 0, sizeof st);
        // round H6: a race this client left before its end (a desync's leave) is still on: Rejoin Race in the button
        bool rejoin = !quick && PcHubGetMe().activeRace > 0 && !PcHubRacing() && l.state != kPcHubLobbyOpen;
        if (match && !rejoin)
            return;                         // round TV2: Go again and Leave are on the Last match card
        // round SV2: Spectate / Ride beside Ready (or Start); a spectator's own button is Ride
        const bool spectating = you && you->spectator;
        const bool toggle = PcHubSpectateOn() && !quick && !match && !rejoin && you && l.state == kPcHubLobbyOpen;
        PcUiRect tb = b;
        if (toggle && (h || !spectating)) {
            b.w -= 214.0f;
            tb.x = b.x + b.w + 14.0f, tb.w = 200.0f;
        }
        const bool narrow = b.w < r.w;
        if (rejoin) {
            bool watch = PcHubGetMe().activeSpectate;   // round SV2: a spectator's Watch again
            if (mRejoinShown != PcHubGetMe().activeRace) {
                mRejoinShown = PcHubGetMe().activeRace;
                HostLog("hub", "ui: lobby: %s shown (race %d is still on)", watch ? "Watch again" : "Rejoin Race",
                        mRejoinShown);
            }
            // round HUI (fork issue #85): the event's words, not a race's (a Jam, Free Ride rejoin the same way)
            st = PcHubUiButton("cta", b, watch ? "Watch again" : "Rejoin event", kPcUiDefault,
                               watch ? "The event is still on: watch it."
                                     : "Your event is still on and AUTO rides for you: it loads, catches up, and you "
                                       "take over.", true, in);
            if (st.activated && !mRejoinReq) {
                mRejoinReq = PcHubRejoin();
                sound(cUISoundInterface::kMenuSelect);
                HostLog("hub", "ui: lobby: rejoin race %d: request %d", PcHubGetMe().activeRace, mRejoinReq);
            }
        } else if (quick && rankedAfter() >= 0) {  // round R3: no Race Again after a ranked match: search again
            bool on = PcHubGetQueue().state == kPcHubQueueSearching;
            st = PcHubUiButton("cta", b, on ? "Back to the search" : "Search ranked again", kPcUiDefault,
                               on ? "You are back in the ranked search (the match was called off)."
                                  : "Back to the hub with a new ranked search on this ladder.", true, in);
            if (st.activated)
                searchAgain();
        } else if (quick) {
            const PcHubVote& v = PcHubGetVote();
            char clock[16];
            Clock(clock, sizeof clock, v.leftMs);
            snprintf(line, sizeof line, "Go again  (%d of %d, needs %d, %s)", v.yes, v.voters, v.needed, clock);
            st = PcHubUiButton("cta", b, line, kPcUiDefault | (v.open ? 0 : kPcUiDisabled),
                               v.mine ? "Your vote is in. Select takes it back." : "Same riders, a new track.", !v.mine,
                               in);
            if (st.activated)
                PcHubRaceAgain(!v.mine);
        } else if (spectating && !h) {      // round SV2: the toggle below is the whole button (none: a label)
            if (!toggle)
                PcHubUiButton("cta", b, l.state == kPcHubLobbyStarting ? "Starting..." : "Spectating", kPcUiDisabled,
                              "You are spectating.", false, in);
        } else if (you && !Ready(*you)) {
            st = PcHubUiButton("cta", b, "Ready", kPcUiDefault, "Tell the host you are set to ride.",
                               true, in);
            if (st.activated)
                toggleReady();
        } else if (h) {
            bool pair = !showoff || l.count == kPcHubShowoffRiders;
            bool canStart = allReady() && l.state == kPcHubLobbyOpen && pair;
            if (!pair)          // (round SV2: beside the toggle, the short words)
                snprintf(line, sizeof line, narrow ? "Needs 2 riders" : "Start  (Showoff needs 2 riders)");
            else if (wait)      // round HUI (fork issue #85): every event's start, not "Start race"
                snprintf(line, sizeof line, narrow ? "Waiting for %s" : "Start event  (waiting for %s)", wait->name);
            else
                snprintf(line, sizeof line, "Start event");
            st = PcHubUiButton("cta", b, line, kPcUiDefault | (canStart ? 0 : kPcUiDisabled),
                               canStart ? "Everyone is ready."
                               : !pair  ? "Showoff is a 1v1: exactly two riders." : "Start needs every rider ready.",
                               canStart, in);
            if (st.activated && !mStartReq) {
                mStartReq = PcHubLobbyStart();
                sound(cUISoundInterface::kMenuSelect);
                HostLog("hub", "ui: lobby: start");
            }
            if (st.refused)
                sound(cUISoundInterface::kMenuError);
            if (st.refused && !pair) {      // round SJ: why, in words (the button's label says it too)
                PcHubToastNow("Showoff is a 1v1: it needs 2 riders. Pick Jam to ride alone.", kPcUiToneBad);
                HostLog("hub", "ui: lobby: start refused: Showoff needs 2 riders (the lobby has %d)", l.count);
            }
        } else {
            if (l.state == kPcHubLobbyStarting)
                snprintf(line, sizeof line, "Starting...");
            else if (narrow)
                snprintf(line, sizeof line, "Unready");
            else if (wait)
                snprintf(line, sizeof line, "Unready  (waiting for %s)", wait->name);
            else
                snprintf(line, sizeof line, "Unready  (the host starts soon)");
            st = PcHubUiButton("cta", b, line, kPcUiDefault, "Select again to unready.", false, in);
            if (st.activated)
                toggleReady();
        }
        if (toggle)
            spectateToggle(tb, spectating, !h && spectating, showoff, in);
        if (strip()) {                      // round SV2: the Spectators strip (a Showoff lists them in its rows)
            PcUiRect sp = {r.x, b.y + b.h + 12.0f, r.w, 120.0f};
            PcUiPanel(sp, in);
            PcUiText(sp.x + 20.0f, sp.y + 8.0f, 22.0f, PcUiAlpha(kPcUiWhite, in), "Spectators", kPcUiBold);
            snprintf(line, sizeof line, "%d of %d", l.spectatorCount, l.spectatorPlaces);
            PcUiText(sp.x + sp.w - 20.0f, sp.y + 11.0f, 19.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
            float cw = (sp.w - 48.0f) * 0.5f;
            for (int k = 0; k < l.spectatorCount; k++) {
                PcUiRect c = {sp.x + 20.0f + (k % 2) * (cw + 8.0f), sp.y + 40.0f + (k / 2) * 38.0f, cw, 34.0f};
                spectatorItem(l.spectators[k], k, c, in, false);
            }
        }
    }

    /** Round SV2: the Spectators strip shows (spectators in a private lobby that isn't a Showoff). */
    bool strip() const
    {
        const PcHubLobby& l = PcHubGetLobby();
        return l.spectatorCount > 0 && !quickAfter() && !matchLobby() && l.settings.rules.format != kPcHubFormatShowoff;
    }

    /**
     * Round SV2: the Spectate / Ride toggle at @p r (@p spectating: you spectate; @p whole: it is your only button, a
     * spectator who doesn't host). A full side greys it with the reason.
     */
    void spectateToggle(const PcUiRect& r, bool spectating, bool whole, bool showoff, float in)
    {
        const PcHubLobby& l = PcHubGetLobby();
        bool full = spectating ? l.count >= (showoff ? (int)kPcHubShowoffRiders : (int)kPcHubSlots)
                               : l.spectatorCount >= l.spectatorPlaces;
        const char* label = !spectating ? "Spectate" : full && whole ? "Spectating" : "Ride";
        const char* help = full ? (spectating ? "The rider places are full." : "The spectator places are full.")
                                : spectating ? "Take a rider place." : "Watch the events without riding.";
        PcUiItemState ts = PcHubUiButton("spect", r, label, (whole ? kPcUiDefault : 0) | (full ? kPcUiDisabled : 0),
                                         help, whole && !full, in);
        if (ts.activated && !full && !mSpectReq) {
            mSpectReq = PcHubLobbySpectate(0, !spectating);
            sound(cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: lobby: %s", spectating ? "ride" : "spectate");
        }
        if (ts.refused)
            sound(cUISoundInterface::kMenuError);
    }

    /**
     * Round R3 / SV2: member @p p's row was selected: yours opens your profile; another's the action sheet (Profile;
     * the host's Make spectator or Make rider, and Remove, in a private lobby; social's items).
     */
    void memberSheet(const PcHubMember& p, bool quick)
    {
        if (p.you) {                        // round R3: your row opens your profile at once
            PcHubProfileSheetOpen(0, "the lobby's roster");
            sound(cUISoundInterface::kMenuSelect);
            return;
        }
        mKick = p.id;
        mKickCan = host() && !quick;
        snprintf(mKickName, sizeof mKickName, "%s", p.name);
        sound(cUISoundInterface::kMenuSelect);
        unsigned int acts = 1u << kPcHubActProfile | (mKickCan ? 1u << kPcHubActRemoveLobby : 0u);
        bool move = mKickCan && PcHubSpectateOn() && PcHubGetLobby().state == kPcHubLobbyOpen;
        if (move)
            acts |= 1u << (p.spectator ? kPcHubActMakeRider : kPcHubActMakeSpectator);
        HostLog("hub", "ui: lobby: the action sheet of %s (%s)", p.name, !mKickCan ? "Profile" : !move
                ? "Profile, Remove" : p.spectator ? "Profile, Make rider, Remove" : "Profile, Make spectator, Remove");
        if (PcHubSocialOn() || move)    // round S3: with Invite to party and Add friend (pc/hub/hubsocial.cpp; SV2:
            PcHubSocialActions(p.name, acts, PcHubSocialOn() != 0);    // the sheet for the host's move without them)
        else
            mDialog = kDlgRider;
    }

    /**
     * Round SV2: spectator @p p (the @p k th) in @p row: a Showoff's spare roster row (80 high: the name and
     * "Spectator") or a chip of the Spectators strip (the name); the level, HOST; Select as a rider's row.
     */
    void spectatorItem(const PcHubMember& p, int k, const PcUiRect& row, float in, bool quick)
    {
        char id[8];
        snprintf(id, sizeof id, "sp%d", k);
        const bool big = row.h > 50.0f;
        PcUiItemState st = PcUiItem(id, row, 0, p.you ? "Select: your profile." : host() && !quick
                                    ? "Select: their profile, make them a rider, or remove them."
                                    : "Select: their profile.");
        PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
        if (p.you)
            PcUiBox(shown, PcUiAlpha(0x30226AFFu, in), PcUiAlpha(0x08226AFFu, in), false, 0.0f,
                    PcUiAlpha(kPcUiOrange, in), 2.0f);
        else
            PcUiBox(shown, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x14FFFFFFu, in), false, 0.0f, 0, 0.0f);
        PcUiFocusBox(shown, st.focus * in, st.shine, false);
        PcHubUiLevel(shown.x + (big ? 36.0f : 22.0f), shown.y + 0.5f * row.h, big ? 17.0f : 11.0f, p.level, in);
        float nx = shown.x + (big ? 66.0f : 42.0f), ns = big ? 27.0f : 19.0f;
        float ny = big ? shown.y + 10.0f : shown.y + 0.5f * row.h - 0.5f * ns - 1.0f;
        float nw = PcUiText(nx, ny, ns, PcUiAlpha(kPcUiWhite, in), p.name, kPcUiBold);
        if (p.host)
            PcHubUiBadge(nx + nw + 10.0f, ny + 0.5f * ns + 1.0f, "HOST", 0xFF3DC2FFu, 0xFF14334Au, in);
        if (big)
            PcUiText(nx, shown.y + 44.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), "Spectator", 0);
        if (st.activated)
            memberSheet(p, quick);
    }

    // ---- round TB (fork issue #26): the track browser (HUB.md section 37) ----
    // The host's Change track: game tabs on L1 / R1 (SSX 3, each Track Pack); a row of two filters (Peak, SSX 3 only,
    // and Mode), each switched with left / right, both on All when it opens; the grid of the track table's rows
    // (pc/hub/hubtracks.cpp) that pass them, grouped under headings by track type, groups flowing along lines (a
    // group that fits beside the one before shares its line), lines scrolled whole. Picking a card opens the mode
    // pop-out (a panel grown out of the card: the track's modes, a mode the lobby can't play greyed with its reason);
    // with the Mode filter set, the pick plays that mode at once. Tracks that can't be played online are not listed.

    enum { kGridMax = kPcUiGridMax };
    /** The browser's grid: its cards (track table rows) and headings, placed along lines (x within the grid). */
    typedef PcUiGrid Grid;      ///< round FE3: pc/ui/uibrowser.h's (item: the track table's row; group: its type)

    /** Opens the track browser: the lobby's game tab, the filters on All, the lobby's track in focus. */
    /** Round LB3: board @p board on the Records view, as a sheet over the lobby (Back closes it). */
    void openRecords(const char* board, const char* why)
    {
        mSheet = kSheetRecords;
        PcHubRecordsOpen(board, false);
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: lobby: the board %s (%s)", board, why);
    }

    /** Round LB3: the Records sheet: the board alone (the hub's Records tab has the picker). */
    void recordsSheet(float in)
    {
        PcUiPushLayer("records");
        float w = PcUiWidth(), sw = w < 1600.0f ? 1180.0f : 1240.0f;      // (the track browser's dim)
        PcUiRect dim = {0.0f, 0.0f, w, 1080.0f};
        PcUiBox(dim, PcUiAlpha(0xD00A0703u, in), PcUiAlpha(0xD00A0703u, in), false, 0.0f, 0, 0.0f);
        PcUiRect r = {0.5f * (w - sw), kSheetTop + (1.0f - in) * 60.0f, sw, kSheetBottom - kSheetTop};
        PcHubRecordsBuild(r, in, false);
        if (!PcHubProfileSheetShown() && (PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption))) {     // (R3: a row's sheet)
            mSheet = kSheetClosed;
            sound(cUISoundInterface::kMenuCancel);
            HostLog("hub", "ui: lobby: the board closed");
        }
        PcUiPopLayer();
    }

    void openSheet()
    {
        if (!host() || quickAfter())
            return;
        mSheet = kSheetTracks;
        setView(kViewLobby, "change track");
        const PcHubTrack& t = PcHubGetLobby().settings.track;
        mSheetTab = t.pack < 0 ? 0 : t.pack + 1;
        mPeak = 0, mModeFilter = -1, mFirstLine = 0, mPickRow = -1;
        PcPacksScan();
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: lobby: the track browser (%s)", tabName(mSheetTab));
    }

    const char* tabName(int tab) const
    {
        return tab == 0 ? "SSX 3" : PcPacksName(tab - 1);
    }

    /**
     * Whether track table row @p row is listed on tab @p tab: the lobby offers a mode on it, it is the tab's game's
     * (round TO: the hub's Track Packs tracks under their pack's tab), and it passes the filters (the Peak filter:
     * SSX 3's only).
     */
    bool listed(int row, int tab) const
    {
        const PcHubCourse* c = PcHubCourseAt(row);
        const PcHubPackTrack* p = PcHubCoursePack(row);
        if (!c || !c->modes || (p ? p->pack + 1 : 0) != tab)
            return false;
        return (tab != 0 || mPeak == 0 || c->peak == mPeak) && (mModeFilter < 0 || (c->modes & (1u << mModeFilter)));
    }

    /**
     * Lays out tab @p tab's grid @p width wide: each type's listed rows under its heading, a group beside the one
     * before when it fits, else on the next line. Round TO: a Track Packs tab lists the hub's tracks of that pack
     * (the Track Packs menu's order); round BC1: its race courses first ("Track Packs"), then the courses of another
     * kind under theirs (Big Air, Backcountry).
     */
    void layout(int tab, float width, Grid* g) const
    {
        typedef char PackTypeLast[(int)kPcHubTypePack == (int)kPcHubTypeCount - 1 ? 1 : -1];
        int rows[kGridMax], types[kGridMax], n = 0;     // the listed rows, by type (round FE3: PcUiGridLayout)
        for (int g = 0; g < kPcHubTypeCount; g++) {
            const int type = tab == 0 ? g : g == 0 ? (int)kPcHubTypePack : g - 1;   // (PackTypeLast)
            for (int i = 0, k = 0; i < PcHubCourseCount() && k < kGridMax && n < kGridMax; i++)
                if (PcHubCourseAt(i)->type == type && listed(i, tab))
                    rows[n] = i, types[n++] = type, k++;
        }
        PcUiGridLayout(rows, types, n, width, g);
    }

    /**
     * Applies row @p row of the track table in mode @p mode (PcHubMode): the track and its event, the mode's format.
     * Another event takes its own default rules (round OL1b); the same event keeps the host's rules, with the mode's
     * format and its contact default when the mode changes (Jam off, Showoff on: as the Rules' Format row did). Round
     * HUI (fork issue #83): the AI riders rule is the host's choice in this lobby, else the track's default (off on
     * the backcountry's Race). @p from names the place for the log.
     */
    void pick(int row, int mode, const char* from)
    {
        PcHubLobbySettings s = PcHubGetLobby().settings;
        int before = PcHubTrackEvent(s.track), beforeMode = PcHubLobbyMode(s.track, s.rules);
        PcHubCourseTrack(row, mode, &s.track);
        int event = PcHubTrackEvent(s.track);
        int format = mode == kPcHubModeShowoff ? kPcHubFormatShowoff : kPcHubFormatJam;
        if (event != before) {
            PcHubRulesDefault(&s.rules, event, format);
        } else if (mode != beforeMode) {
            s.rules.format = format;
            s.rules.contact = format == kPcHubFormatShowoff ? 1 : 0;
        }
        s.rules.ai = PcHubLobbyAi(s.track);     // round HUI (fork issue #83): the host's choice, else the track's
        PcHubRulesFit(&s.rules, event, s.track.location);
        PcHubLobbySetSettings(s);
        PcHubSetLobbyChoices(s);
        mRulesTrack = s.track;          // (the Rules sheet's view of them, when it is the one that changed them)
        mRules = s.rules;
        char toast[96], label[48];      // round HL2: the track with its event; round MF: its course type and mode
        snprintf(toast, sizeof toast, "%s  -  %s", s.track.title,      // ("Much-2-Much  -  Big Air  -  Showoff")
                 PcHubTrackLabel(s.track, s.rules.format, label, sizeof label));
        PcHubToastNow(toast, kPcUiToneInfo);
        char lines[160];
        PcHubRulesLines(s.rules, event, lines, sizeof lines);
        HostLog("hub", "ui: lobby: track %s, %s, mode %s (%s); rules: %s", s.track.title, PcHubEventName(event),
                PcHubModeName(mode), from, lines);
    }

    /** A filter of the browser's row (round FE3: pc/ui/uibrowser.h's). @return the step */
    int filter(const char* id, const PcUiRect& r, const char* label, const char* value, const char* help, float in)
    {
        return PcUiFilter(id, r, label, value, help, in);
    }

    /** The track browser over the lobby (its own layer; the mode pop-out over it). */
    void sheet(float in)
    {
        PcUiPushLayer("tracks");
        const PcHubLobby& lobby = PcHubGetLobby();
        float w = PcUiWidth(), sw = w < 1600.0f ? 1180.0f : 1400.0f;
        PcUiRect dim = {0.0f, 0.0f, w, 1080.0f};
        PcUiBox(dim, 0xD00A0703u, 0xD00A0703u, false, 0.0f, 0, 0.0f);
        PcUiRect r = {0.5f * (w - sw), kSheetTop + (1.0f - in) * 60.0f, sw, kSheetBottom - kSheetTop};
        PcUiPanel(r, in);
        float x = r.x + 30.0f, y = r.y + 22.0f;
        PcUiText(x, y, 36.0f, PcUiAlpha(kPcUiWhite, in), "Change track", 0);
        // the game tabs (L1 / R1; a click)
        const char* names[1 + kPcPackCount];
        for (int t = 0; t < 1 + kPcPackCount; t++)
            names[t] = tabName(t);
        int clicked = PcUiTabs(x + 330.0f, y, names, 1 + kPcPackCount, mSheetTab, in);
        if (clicked >= 0 && mSheet == kSheetTracks)
            setTab(clicked, "a click");
        // the filters: Peak (SSX 3 only) and Mode, each on All by default
        y = r.y + 82.0f;
        float fx = x;
        char value[32], help[96];
        if (mSheetTab == 0) {
            PcUiRect pr = {fx, y, 250.0f, 52.0f};
            snprintf(value, sizeof value, mPeak ? "Peak %d" : "All", mPeak);
            int f = filter("fpk", pr, "Peak", value, "Only one peak's tracks (left / right).", in);
            if (f) {
                mPeak = (mPeak + 4 + f) % 4;
                filtered("peak");
            }
            fx += pr.w + 14.0f;
        }
        PcUiRect mr = {fx, y, 310.0f, 52.0f};
        char why[96];                   // a mode the lobby can't play (Showoff with 3 riders): its reason
        bool filterOk = mModeFilter < 0 || PcHubModePlayable(mModeFilter, lobby.count, why, sizeof why);
        snprintf(value, sizeof value, "%s", mModeFilter < 0 ? "All" : PcHubModeName(mModeFilter));
        snprintf(help, sizeof help, "%s", mModeFilter < 0 ? "Only the tracks with one mode (left / right)."
                                          : filterOk      ? "Picking a track plays this mode at once."
                                                          : why);
        int f = filter("fmd", mr, "Mode", value, help, in);
        if (f) {
            mModeFilter = (mModeFilter + 1 + kPcHubModeCount + 1 + f) % (kPcHubModeCount + 1) - 1;
            filtered("mode");
        }
        // the grid
        Grid g;
        float gx = x, gy = r.y + 150.0f, gw = sw - 60.0f, gh = kSheetBottom - 14.0f - (kSheetTop + 150.0f);
        layout(mSheetTab, gw, &g);
        const float lineH = kPcUiGridLineH;
        int vis = PcUiGridView(g, gh, &mFirstLine);
        int maxFirst = g.lines > vis ? g.lines - vis : 0;
        if (g.n == 0) {
            if (mSheetTab != 0 && mModeFilter >= 0)
                snprintf(help, sizeof help, "No %s track has that mode.", tabName(mSheetTab));
            else if (mSheetTab != 0)        // round TO: the hub lists the Track Packs its race servers have
                snprintf(help, sizeof help, "%s's tracks aren't on this hub.", tabName(mSheetTab));
            else
                snprintf(help, sizeof help, "No track has that peak and mode.");
            PcUiText(gx, gy + 20.0f, 26.0f, PcUiAlpha(kPcUiMuted, in), help, 0);
        }
        const char* typeNames[kPcHubTypeCount];
        for (int type = 0; type < kPcHubTypeCount; type++)
            typeNames[type] = PcHubTypeName(type);
        PcUiGridHeads(g, gx, gy, mFirstLine, vis, typeNames, in);
        const PcHubTrack& cur = lobby.settings.track;
        int curRow = PcHubCourseIndex(cur);         // (round TO: a Track Packs track's row too)
        int focusLine = -1;
        filterOk = mModeFilter < 0 || PcHubModePlayable(mModeFilter, lobby.count, why, sizeof why);   // (flipped now?)
        for (int i = 0; i < g.n; i++) {
            const PcHubCourse* c = PcHubCourseAt(g.item[i]);
            int ln = g.line[i] - mFirstLine;
            bool seen = ln >= 0 && ln < vis;
            PcUiRect cr = {gx + g.x[i], gy + ln * lineH + kPcUiHeadH, kPcUiCardW, kPcUiCardH};
            char id[8];
            snprintf(id, sizeof id, "c%d", g.item[i]);
            PcHubTrack t;
            PcHubCourseTrack(g.item[i], 0, &t);
            char modes[64];
            modes[0] = 0;
            for (int m = 0, k = 0; m < kPcHubModeCount; m++)
                if (c->modes & (1u << m))
                    snprintf(modes + strlen(modes), sizeof modes - strlen(modes), "%s%s", k++ ? ", " : "",
                             PcHubModeName(m));
            const PcHubPackTrack* pk = PcHubCoursePack(g.item[i]);      // round TO: a Track Packs track
            char where[48];
            if (pk)
                snprintf(where, sizeof where, "%s", PcPacksName(pk->pack));
            else
                snprintf(where, sizeof where, "Peak %d", c->peak);
            char lack[160];                 // round TO: this PC lacks it (no pack, another conversion): greyed
            lack[0] = 0;
            if (pk && pk->needs)
                PcHubNeedsFix(pk->needs, t, lack, sizeof lack);
            if (lack[0])
                snprintf(help, sizeof help, "%s", lack);
            else if (mModeFilter < 0)
                snprintf(help, sizeof help, "%s, %s: %s.", t.title, where, modes);
            else if (filterOk)
                snprintf(help, sizeof help, "%s, %s: plays %s.", t.title, where,
                         PcHubModeLabel(c->type, mModeFilter, value, sizeof value));
            else
                snprintf(help, sizeof help, "%s", why);
            bool cardOk = filterOk && !lack[0];
            int flags = (g.item[i] == curRow ? kPcUiDefault : 0) | (seen ? 0 : kPcUiNoPointer)
                        | (cardOk ? 0 : kPcUiDisabled);
            PcUiItemState st = PcUiItem(id, cr, flags, help);
            if (st.focused)
                focusLine = g.line[i];
            if (st.activated && mSheet == kSheetTracks) {
                if (mModeFilter >= 0) {         // the Mode filter set: that mode at once, no pop-out
                    pick(g.item[i], mModeFilter, "the browser, its Mode filter");
                    mSheet = kSheetClosed;
                    sound(cUISoundInterface::kMenuSelect);
                } else {
                    mSheet = kSheetModes;
                    mPickRow = g.item[i], mPickRect = cr;
                    sound(cUISoundInterface::kMenuSelect);
                    HostLog("hub", "ui: lobby: the mode pop-out: %s", t.title);
                }
            }
            if (st.refused) {
                sound(cUISoundInterface::kMenuError);
                PcHubToastNow(lack[0] ? lack : why, kPcUiToneBad);
                HostLog("hub", "ui: lobby: the track browser: %s refused: %s", t.title, lack[0] ? lack : why);
            }
            if (!seen)
                continue;
            PcUiCard card;
            memset(&card, 0, sizeof card);
            card.title = t.title;
            if (pk && pk->needs)            // round TO: what this PC lacks, in place of the type
                card.sub = pk->needs == kPcHubNeedsPack ? "Not added" : "Needs updating", card.subColour = kPcUiAmber;
            else
                card.sub = pk ? PcPacksName(pk->pack) : PcHubTypeName(c->type), card.subColour = kPcUiLime;
            card.subDims = !(pk && pk->needs);
            // round TH: a Track Packs course's thumbnail (made on this PC from its camera: pc/tracks/thumbs.h)
            card.picture = (!pk && PcUiCourseThumb(c->location, card.uv)) || (pk && PcUiThumbImage(pk->engine,
                                                                                                    card.uv, 0));
            card.ok = cardOk;
            card.picked = mSheet == kSheetModes && g.item[i] == mPickRow;
            PcUiRect pic = PcUiCardDraw(cr, st, card, in);
            if (g.item[i] == curRow)             // the lobby's track: a badge on its picture
                PcHubUiBadge(pic.x + 6.0f, pic.y + 20.0f, "NOW", kPcUiLime, 0xFF1A2A08u, in);
        }
        // the lines out of view: a hint (a click moves the focus a line: the grid follows)
        PcUiGridHints(r.x + sw - 30.0f, y + 8.0f, kSheetBottom - 40.0f, mFirstLine, maxFirst, mSheet == kSheetTracks,
                      in);
        // the focused card's line in view (the pad, the keys, the wheel)
        mFirstLine = PcUiGridFollow(mFirstLine, vis, focusLine);
        if (mSheet == kSheetModes) {
            popOut(r, in);
        } else {
            if (PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption)) {
                mSheet = kSheetClosed;
                sound(cUISoundInterface::kMenuCancel);
                HostLog("hub", "ui: lobby: the track browser closed");
            }
            if (PcUiTake(kPcUiTabPrev))
                setTab((mSheetTab + kPcPackCount) % (1 + kPcPackCount), "L1");
            if (PcUiTake(kPcUiTabNext))
                setTab((mSheetTab + 1) % (1 + kPcPackCount), "R1");
        }
        PcUiPopLayer();
    }

    /** The browser's game tab @p tab (@p why logged). */
    void setTab(int tab, const char* why)
    {
        mSheetTab = tab, mFirstLine = 0;
        sound(cUISoundInterface::kMenuNavHorizontal);
        HostLog("hub", "ui: lobby: the track browser: %s (%s)", tabName(tab), why);
    }

    /** A filter changed (@p which): the grid from its top; logged with the filters. */
    void filtered(const char* which)
    {
        mFirstLine = 0;
        sound(cUISoundInterface::kMenuNavHorizontal);
        HostLog("hub", "ui: lobby: the track browser: %s filter: peak %s, mode %s", which,
                mPeak ? (mPeak == 1 ? "1" : mPeak == 2 ? "2" : "3") : "all",
                mModeFilter < 0 ? "all" : PcHubModeKey(mModeFilter));
    }

    /**
     * The mode pop-out over the browser @p sheetRect (its own layer): a panel grown out of the picked card (180 ms)
     * with the track's modes; the lobby's mode in focus when the track has it; a mode the lobby can't play greyed, its
     * reason on the help line. Back or Option (Circle / Escape) closes it back to the grid.
     */
    void popOut(const PcUiRect& sheetRect, float in)
    {
        const PcHubCourse* c = PcHubCourseAt(mPickRow);
        if (!c) {
            mSheet = kSheetTracks;
            return;
        }
        const PcHubLobby& lobby = PcHubGetLobby();
        PcHubTrack t;
        PcHubCourseTrack(mPickRow, 0, &t);
        int modes[kPcHubModeCount], n = 0;
        for (int m = 0; m < kPcHubModeCount; m++)
            if (c->modes & (1u << m))
                modes[n++] = m;
        int now = PcHubLobbyMode(lobby.settings.track, lobby.settings.rules), def = -1;
        for (int k = 0; k < n; k++)
            def = modes[k] == now ? k : def;
        for (int k = 0; k < n && def < 0; k++)
            def = PcHubModePlayable(modes[k], lobby.count, 0, 0) ? k : def;
        char labels[kPcHubModeCount][48];
        const char* names[kPcHubModeCount];
        for (int k = 0; k < n; k++)
            names[k] = PcHubModeLabel(c->type, modes[k], labels[k], sizeof labels[k]);
        char line[64];
        if (const PcHubPackTrack* pk = PcHubCoursePack(mPickRow))   // round BC1: a pack's (it read "Peak 0")
            snprintf(line, sizeof line, "%s  -  %s", PcHubTypeName(c->type), PcPacksName(pk->pack));
        else
            snprintf(line, sizeof line, "%s  -  Peak %d", PcHubTypeName(c->type), c->peak);
        // round FE3: pc/ui/uibrowser.h's pop-out (as wide as its longest mode and the title, grown out of the card)
        PcUiPopOut po = PcUiPopOutBegin(mPickRect, PcUiPopOutWidth(330.0f, t.title, names, n), PcUiPopOutHeight(n),
                                        sheetRect, kSheetBottom, t.title, line, in);
        float a = po.a;
        for (int k = 0; k < n; k++) {
            int m = modes[k];
            char why[96], id[8], label[48];
            snprintf(id, sizeof id, "pm%d", m);
            bool ok = PcHubModePlayable(m, lobby.count, why, sizeof why) != 0;
            const char* help = !ok ? why : ModeHelp(c->type, m);
            PcUiRect b = PcUiPopOutRow(po, k);
            PcUiItemState st = PcHubUiButton(id, b, PcHubModeLabel(c->type, m, label, sizeof label),
                                             (k == def ? kPcUiDefault : 0) | (ok ? 0 : kPcUiDisabled), help, false, a);
            if (st.activated) {
                pick(mPickRow, m, "the browser's pop-out");
                mSheet = kSheetClosed;
                sound(cUISoundInterface::kMenuSelect);
            }
            if (st.refused) {
                sound(cUISoundInterface::kMenuError);
                PcHubToastNow(why, kPcUiToneBad);
                HostLog("hub", "ui: lobby: the mode pop-out: %s refused: %s", PcHubModeName(m), why);
            }
        }
        if (mSheet == kSheetModes && (PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption))) {
            mSheet = kSheetTracks;
            sound(cUISoundInterface::kMenuCancel);
            HostLog("hub", "ui: lobby: the mode pop-out closed");
        }
        PcUiPopLayer();
    }

    /** A mode's help line on a track of type @p type (the pop-out's, the Rules' Mode row's). */
    static const char* ModeHelp(int type, int mode)
    {
        bool bc = type == kPcHubTypeBackcountry;
        switch (mode) {
        case kPcHubModeJam:
            return bc ? "Jam: 1 to 6 riders, 5 minutes down the run, each on their own clock. Riders are ghosts."
                      : "Jam: 1 to 6 riders, each on their own clock with their own pickups. Riders are ghosts.";
        case kPcHubModeShowoff:
            return bc ? "Showoff: two riders, 5 minutes to the bottom; the best score wins. Contact is on."
                      : "Showoff: two riders on one shared clock, with checkpoints and pickups. Contact is on.";
        case kPcHubModeFreeRide:
            return "Free Ride: explore together; the Rules set the start, the timer and the finish zones.";
        default:                // round HUI (fork issue #83): as the AI riders rule's default on the track
            if (bc)
                return "Race: up to six riders, first to the bottom; AI riders only if the host turns them on.";
            if (type == kPcHubTypeMarathon)
                return "Race: up to six riders, from the peak's top to the bottom; no AI riders.";
            return "Race: up to six riders, first to the bottom; AI riders fill open slots.";
        }
    }

    /** Round OL1b: opens the rules sheet on the lobby's rules (the host only; not after a quick match). */
    void openRules()
    {
        if (!host() || quickAfter() || PcHubGetLobby().state != kPcHubLobbyOpen)
            return;
        const PcHubLobbySettings& s = PcHubGetLobby().settings;
        mRules = s.rules;
        mRulesTrack = s.track;          // round TB: the Mode row changes the track's event
        PcHubRulesFit(&mRules, PcHubTrackEvent(s.track), s.track.location);
        mSheet = kSheetRules;
        setView(kViewLobby, "rules");
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: lobby: the rules sheet");
    }

    /** Round OL1b: sends the rules being edited (every member sees them at once: lobby.updated). */
    void applyRules(const char* what)
    {
        PcHubLobbySettings s = PcHubGetLobby().settings;
        s.track = mRulesTrack;          // round TB: the sheet's track (its Mode row's last change, sent already)
        int event = PcHubTrackEvent(s.track);
        PcHubRulesFit(&mRules, event, s.track.location);
        s.rules = mRules;
        PcHubLobbySetSettings(s);
        PcHubSetLobbyChoices(s);
        char lines[160];
        PcHubRulesLines(mRules, event, lines, sizeof lines);
        HostLog("hub", "ui: lobby: rules: %s: %s", what, lines);
    }

    /**
     * Round OL1b: the rules sheet (the host's; a layer from the right, as the hub's Match options): the game's option
     * rows (the name on the left, the value between < and > on the right; left / right, Cross or a click change it),
     * only the rows of the course's event: a race's heats, how they add up, contact and AI riders (round PM); a trick
     * event's format, heats, how they add up and contact (Showoff's: round PM, a Jam has none, its riders are
     * ghosts); Free Ride's location, start point, timer and finish zones. Each change goes to the
     * service at once (lobby.updated shows it on every member's race card). Showoff is refused while the lobby holds
     * more than two riders. Round TB: the first row is the Mode (Race, Jam, Showoff, Free Ride: the modes the track
     * table offers on the track; it was the Format row, Jam or Showoff); a mode of another event changes the track's
     * event and takes its rules' defaults, as the browser's pick does.
     */
    void rulesSheet(const PcUiRect& safe)
    {
        const PcHubLobby& l = PcHubGetLobby();
        const PcHubTrack& t = mRulesTrack;
        int event = PcHubTrackEvent(t);
        int at = PcHubCourseIndex(t), mode = PcHubLobbyMode(t, mRules);     // the track's row of the track table
        const PcHubCourse* course = PcHubCourseAt(at);
        int offered = 0;
        for (int m = 0; course && m < kPcHubModeCount; m++)
            offered += (course->modes >> m) & 1;
        float in = PcUiAppear("rules", 220.0f);
        float ease = 1.0f - (1.0f - in) * (1.0f - in) * (1.0f - in);
        float w = kRulesW, x = safe.x + safe.w - w + (1.0f - ease) * (w + 80.0f);
        PcUiRect r = {x, 150.0f, w, (float)1080 - 128.0f - 150.0f};
        PcUiPushLayer("rules");
        PcUiShadow(r, 0x60000000u, 0.0f, 30.0f);
        PcUiBox(r, 0xF8604610u, 0xFA30200Eu, true, -20.0f, 0x52F5D678u, 2.0f);
        PcUiText(x + 34.0f, r.y + 30.0f, 40.0f, kPcUiWhite, "Rules", 0);
        char sub[128], label[48];       // (round MF: the event's course type and mode)
        snprintf(sub, sizeof sub, "%s  -  %s. Every rider sees these in the lobby.",
                 PcHubTrackLabel(t, mRules.format, label, sizeof label),
                 t.title[0] ? t.title : PcHubLocationName(t.location));
        PcUiTextWrap(x + 34.0f, r.y + 82.0f, w - 68.0f, 23.0f, kPcUiMuted, sub, 0);
        enum { kRowMode, kRowHeats, kRowScore, kRowContact, kRowPlace, kRowStart, kRowTimer, kRowFinish, kRowAi };
        int rows[9], n = 0;
        if (course)                     // round TB: the mode, as the track table offers it on the track
            rows[n++] = kRowMode;
        if (event == kPcHubEventFreeRide) {
            rows[n++] = kRowPlace, rows[n++] = kRowStart, rows[n++] = kRowTimer, rows[n++] = kRowFinish;
        } else {
            if (!PcHubEventMarathon(event))     // round MR: a Marathon run is one run (one heat)
                rows[n++] = kRowHeats;
            if (mRules.heats > 1)       // hidden, not greyed, when it does not apply (main's rule)
                rows[n++] = kRowScore;
            if (PcHubRulesHaveContact(mRules, event))   // round PM (fork issue #50): a Jam's riders are ghosts
                rows[n++] = kRowContact;
            if (PcHubEventTakesAi(event))               // round PM (fork issue #49): a race's open slots
                rows[n++] = kRowAi;
        }
        float y = r.y + 140.0f;
        char value[48];
        for (int k = 0; k < n; k++) {
            const char* label = "";
            const char* help = "";
            switch (rows[k]) {
            case kRowMode:                  // round TB: was the Format row (Jam, Showoff)
                label = "Mode";
                snprintf(value, sizeof value, "%s", PcHubModeName(mode));
                help = course ? ModeHelp(course->type, mode) : ModeHelp(kPcHubTypeRace, mode);   // (UX2's words)
                break;
            case kRowHeats:
                label = "Heats";
                snprintf(value, sizeof value, "%d", mRules.heats);
                help = "How many runs of the course the match has, one after another (1 to 3).";
                break;
            case kRowScore:
                label = "Scoring";              // round UX2: was "Heats count"
                snprintf(value, sizeof value, "%s", PcHubScoreName(mRules, event));
                if (PcHubEventTrick(event))
                    help = mRules.heatScore == kPcHubHeatTotal ? "Every heat's score is added up: the most wins."
                                                               : "Each rider's best heat counts: the best score wins.";
                else
                    help = mRules.raceScore == kPcHubRaceTime ? "Every heat's time is added up: the lowest wins."
                                                              : "Each heat gives points by place: the most wins.";
                break;
            case kRowContact:
                label = "Contact";
                snprintf(value, sizeof value, "%s", mRules.contact ? "On" : "Off");
                help = mRules.contact ? "Riders collide and can knock each other down."
                                      : "Riders ride through each other.";
                break;
            case kRowAi:                    // round PM (fork issue #49)
                label = "AI riders";
                snprintf(value, sizeof value, "%s", mRules.ai ? "On" : "Off");
                help = mRules.ai ? "Computer riders fill the open slots at the start: six riders in all."
                                 : "The open slots stay empty: only the lobby's riders ride.";
                break;
            case kRowPlace:
                label = "Location";
                snprintf(value, sizeof value, "%s", PcHubLocationName(t.location));
                help = "Change track picks Free Ride's location.";
                break;
            case kRowStart:
                label = "Start point";
                snprintf(value, sizeof value, "%s", PcHubStartName(t.location, mRules.start));
                help = "Where every rider starts.";
                break;
            case kRowTimer:
                label = "Timer";
                PcHubTimerName(mRules.session, value, sizeof value);
                help = "How long the session lasts. With no limit, the host ends it.";
                break;
            case kRowFinish:
                label = "Finish zones";
                snprintf(value, sizeof value, "%s", mRules.finish ? "On" : "Off");
                // round FZ (fork issue #80): every course (SSX 3's, Track Packs'); a finish line offers a reset
                help = mRules.finish ? "At a finish line, the reset button takes you back to the start, or ride on."
                                     : "Finish lines are ignored: ride where you like.";
                break;
            }
            char id[8];
            snprintf(id, sizeof id, "ru%d", rows[k]);
            PcUiRect row = {x + 34.0f, y, w - 68.0f, 70.0f};
            int places = 0;                 // round TB: Free Ride's locations: the track table's rows with it
            for (int i = 0; i < PcHubCourseCount(); i++)
                places += (PcHubCourseAt(i)->modes >> kPcHubModeFreeRide) & 1;
            bool fixed = (rows[k] == kRowPlace && places < 2) || (rows[k] == kRowMode && offered < 2)
                         || (rows[k] == kRowStart && PcHubStartPoints(t.location) < 2);   // (a course: its gate)
            PcUiItemState st = PcUiItem(id, row, kPcUiFlip | (k == 0 ? kPcUiDefault : 0), help);
            PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
            PcUiBox(shown, 0x10FFFFFFu, 0x10FFFFFFu, false, -20.0f, 0, 0.0f);
            PcUiFocusBox(shown, st.focus, st.shine, false);
            PcUiText(shown.x + 22.0f, shown.y + 22.0f, 26.0f, kPcUiInk, label, kPcUiBold);
            float vx = shown.x + shown.w - 22.0f;
            PcUiText(vx, shown.y + 22.0f, 26.0f, fixed ? 0x50FFFFFFu : 0xCCFFFFFFu, ">", kPcUiAlignRight);
            vx -= 24.0f;
            float vw = PcUiText(vx, shown.y + 22.0f, 26.0f, kPcUiWhite, value, kPcUiAlignRight | kPcUiBold);
            PcUiText(vx - vw - 10.0f, shown.y + 22.0f, 26.0f, fixed ? 0x50FFFFFFu : 0xCCFFFFFFu, "<", kPcUiAlignRight);
            int flip = st.flip ? st.flip : st.activated ? 1 : 0;
            y += 78.0f;
            if (!flip)
                continue;
            if (fixed) {
                sound(cUISoundInterface::kMenuError);
                continue;
            }
            const char* what = label;
            switch (rows[k]) {
            case kRowMode: {                // round TB: the next mode the track offers (one the lobby can't play
                int next = mode;            // is passed, its reason shown)
                char why[96];
                why[0] = 0;
                for (int step = 0; step < kPcHubModeCount; step++) {
                    next = (next + kPcHubModeCount + flip) % kPcHubModeCount;
                    if (!(course->modes & (1u << next)))
                        continue;
                    if (PcHubModePlayable(next, l.count, why, sizeof why))
                        break;
                    PcHubToastNow(why, kPcUiToneBad);
                }
                if (next == mode) {
                    sound(cUISoundInterface::kMenuError);
                    continue;
                }
                pick(at, next, "the Rules' Mode row");
                sound(cUISoundInterface::kMenuNavHorizontal);
                continue;
            }
            case kRowHeats:
                mRules.heats = (mRules.heats - 1 + kPcHubHeatsMax + flip) % kPcHubHeatsMax + 1;
                break;
            case kRowScore:
                mRules.heatScore = !mRules.heatScore;
                mRules.raceScore = !mRules.raceScore;
                break;
            case kRowContact:
                mRules.contact = !mRules.contact;
                break;
            case kRowAi:
                mRules.ai = !mRules.ai;
                PcHubLobbySetAiChoice(mRules.ai);   // round HUI (fork issue #83): held over this lobby's tracks
                break;
            case kRowPlace: {               // round TB: the next track table row with Free Ride
                int next = at;
                for (int step = 0; step < PcHubCourseCount(); step++) {
                    next = (next + PcHubCourseCount() + flip) % PcHubCourseCount();
                    if (PcHubCourseAt(next)->modes & (1u << kPcHubModeFreeRide) && FirstFreeRide(next))
                        break;
                }
                pick(next, kPcHubModeFreeRide, "the Rules' Location row");
                if (PcHubStartPoints(PcHubCourseAt(next)->location) > 0 && mRules.start != 0) {
                    mRules.start = 0;       // the new location's first start point (a course has its gate: -1)
                    applyRules("Start point");
                }
                sound(cUISoundInterface::kMenuNavHorizontal);
                continue;
            }
            case kRowStart:
                mRules.start = PcHubStartStep(t.location, mRules.start, flip);     // round OF2: top down
                break;
            case kRowTimer:
                mRules.session = PcHubTimerStep(mRules.session, flip);
                break;
            case kRowFinish:
                mRules.finish = !mRules.finish;
                break;
            }
            sound(cUISoundInterface::kMenuNavHorizontal);
            applyRules(what);
        }
        PcUiRect done = {x + 34.0f, y + 16.0f, w - 68.0f, 64.0f};
        PcUiItemState st = PcUiItem("rd", done, 0, "Close the rules.");
        PcUiRect shown = {done.x + 6.0f * st.focus, done.y, done.w, done.h};
        PcUiBox(shown, 0x10FFFFFFu, 0x10FFFFFFu, false, -20.0f, kPcUiOrange, 3.0f);
        PcUiFocusBox(shown, st.focus, st.shine, false);
        PcUiText(shown.x + 22.0f, shown.y + 18.0f, 28.0f, kPcUiWhite, "Done", kPcUiBold);
        if (st.activated || PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption) || l.state != kPcHubLobbyOpen) {
            mSheet = kSheetClosed;
            sound(st.activated ? cUISoundInterface::kMenuSelect : cUISoundInterface::kMenuCancel);
        }
        PcUiPopLayer();
    }

    /**
     * Round H4C: the lobby's riders, the hero shot: the focused rider (you, or the roster row in focus: the pad, the
     * keys or the mouse) full body between the race card (@p cardW wide) and the roster (@p rosterW), the others
     * around, behind the panels where they fall (HUB.md section 19).
     */
    /**
     * The hero shot behind the panels (PcHubSceneHero). Round UX2: @p card and @p rost (the roster with its button)
     * keep the tags off them; @p narrow (4:3) frames the rider under the card, smaller (HUB.md 28.4).
     */
    void scene(const PcUiRect& safe, float rosterW, float cardW, const PcUiRect& card, const PcUiRect& rost,
               bool narrow, float in)
    {
        if (mLeaving)
            return;
        const PcHubLobby& l = PcHubGetLobby();
        PcHubMember m[kPcHubSlots];
        int count = l.count;
        memcpy(m, l.members, sizeof m);
        if (quickAfter()) {
            const PcHubMatch& qm = PcHubGetMatch();
            count = 0;
            for (int i = 0; i < qm.count; i++)
                if (qm.riders[i].id > 0)
                    m[count++] = qm.riders[i];
        }
        Assigned(m, count);
        PcHubSceneRider sr[kPcHubSlots];
        char sub[kPcHubSlots][48];
        int n = SceneRiders(m, count, sr, sub, false);
        PcUiRect frame = PcHubSceneHeroFrame(safe.x + cardW + 24.0f, safe.x + safe.w - rosterW - 24.0f);
        float tagTop = 140.0f;          // the tags below the header row (round H7)
        if (narrow) {                   // round UX2: 4:3, the rider under the card, clear of it and the roster
            frame.x = safe.x, frame.w = cardW;
            frame.y = card.y + card.h + 56.0f;
            frame.h = kHeroFeet - frame.y;
            tagTop = card.y + card.h + 10.0f;
        }
        // the panels in front: a tag that would show under one, cut, is not drawn (round UX2)
        PcUiRect avoid[3] = {card, rost, {safe.x + safe.w - kRulesW, 150.0f, kRulesW, 1080.0f - 128.0f - 150.0f}};
        // the row the roster had in focus last frame (it builds later)
        PcHubSceneHero(sr, n, frame, mFocusRow, in, tagTop, avoid, mSheet == kSheetRules ? 3 : 2);
    }

    void build()
    {
        float in = age() / 300.0f;
        in = in > 1.0f ? 1.0f : in;
        mMatch = mMatch || PcHubInMatchLobby() != 0;   // (round TV2: kept while the screen leaves a match lobby)
        if (mMatch && mLeaving && !PcHubInMatchLobby()) {  // round TV2: the match lobby gone as the screen leaves
            PcHubUiPlate("Matchmaking", in);    // (Leave, too few to go again, the next event without you): its
            return;                             // panels go at once
        }
        bool quick = quickAfter();
        followLastRace();               // round HL2: a new match's results open the Last match view
        if (PcHubLobbyTakeOpenLast())   // round RP3: back from the last match's replay: its view again
            setView(kViewLast, "back from its replay");
        bool last = showLast();
        gCompareShown = false;          // (lastRace sets it: the results' toggle drawn)
        PcUiRect safe = PcUiSafe();
        bool narrow = PcUiWidth() < 1600.0f;
        float rosterW = narrow ? 560.0f : 600.0f, cardW = narrow ? 640.0f : 720.0f;
        if (last) {     // round LM: the Last match card wider (its columns), the Riders panel narrower at 16:9 (the
            cardW += narrow ? 64.0f : 40.0f;        // hero's frame between them keeps its width; at 4:3 the card
            rosterW -= narrow ? 0.0f : 40.0f;       // takes the gap the hero's rider stands under)
        }
        // round R3: the Last match card grows by the XP bar's band when the results carry your XP
        float cardH = last ? (PcHubGetLastRace().xp.known ? 522.0f : 470.0f) : 420.0f;
        cardH += last && !quick && !matchLobby() ? 24.0f : 0.0f;  // round LM: a lobby's card: the Next line
        cardH += last ? PcHubReplayBandHeight(PcHubGetLastRace().replay) : 0.0f;  // round RP3: the replay band
        PcUiRect card = {safe.x + (1.0f - in) * -60.0f, 186.0f, cardW, cardH};
        PcUiRect still = {safe.x, card.y, cardW, card.h}, rostAll = {safe.x + safe.w - rosterW, 150.0f, rosterW,
                                                                     kRosterH + 16.0f + 76.0f
                                                                     + (strip() ? 132.0f : 0.0f)};    // (round SV2)
        // first: the title plate and the code chip cover the tags behind them too
        scene(safe, rosterW, cardW, still, rostAll, narrow, in);
        bool match = matchLobby();      // round TV2: a match lobby (no code, no host)
        PcHubUiPlate(quick || match ? "Matchmaking" : "Lobby", in);       // (round MM: was Quick Match)
        if (!quick && !match)
            codeChip(in);
        const PcHubMember* me = PcHubLobbyYou();
        spectateNotes(me);              // round SV2: a join as a spectator, the host's moves
        if (match && me && me->where == kPcHubWhereResults && !mLeaving)
            PcHubLobbyBack();           // round TV2: the screen is up after the event (once an event: PcHubLobbyBack)
        if (match && me && me->where == kPcHubWhereWatching && !PcHubWatching() && !mLeaving)
            PcHubLobbyWatch(false);     // round ML: the replay's watch ended (or never opened), the screen up again
        if (last)                       // round H6: not a called-off race's (no standings); HL2: the lobby's view
            lastRace(card, in);
        else
            raceCard(card, in);
        PcUiRect rost = {safe.x + safe.w - rosterW + (1.0f - in) * 60.0f, 150.0f, rosterW, 0.0f};
        if (mSheet != kSheetRules)     // round OL1b: the rules sheet covers the roster (its rows would show through)
            roster(rost, in);
        if (!mDialog && !mSheet && PcHubTestOpen("rules"))     // round OL1b: SSX3_HUB_TEST's open:rules (frames)
            openRules();
        if (!mDialog && !mSheet && PcHubTestOpen("tracks"))
            openSheet();
        if (!mDialog && !mSheet && PcHubTestOpen("lobby"))     // round HL2: SSX3_HUB_TEST's open:lobby / open:last
            setView(kViewLobby, "SSX3_HUB_TEST");
        if (!mDialog && !mSheet && PcHubTestOpen("last"))
            setView(kViewLast, "SSX3_HUB_TEST");
        if (!mDialog && !mSheet && PcHubTestOpen("customize"))     // round K7: open:customize from here too
            go(PcHubCustomize(mpEngine, 0, kPcHubFromRidersTab, 0));
        char rider[24];                 // round R3: SSX3_HUB_TEST's open:rider:NAME (me: yours), the profile sheet
        if (!mDialog && !mSheet && !PcHubProfileSheetShown() && PcHubTestOpenArg("rider", rider, sizeof rider))
            PcHubProfileSheetOpen(strcmp(rider, "me") ? rider : 0, "SSX3_HUB_TEST");
        if (!mDialog && !mSheet && PcHubTestOpen("gaps"))      // round HL (fork issue #18): the results' two views
            setCompare(PcHubGetLastRace(), true, "SSX3_HUB_TEST");
        if (!mDialog && !mSheet && PcHubTestOpen("times"))
            setCompare(PcHubGetLastRace(), false, "SSX3_HUB_TEST");
        if (!mDialog && !mSheet && PcHubTestOpen("records") && PcHubGetLastRace().board[0])
            openRecords(PcHubGetLastRace().board, "SSX3_HUB_TEST");        // round LB3: the last match's board
        if (mSheet == kSheetRecords)
            recordsSheet(PcUiAppear("records", 220.0f));
        else if (mSheet == kSheetRules)
            rulesSheet(safe);
        else if (mSheet)
            sheet(in);
        PcHubProfileSheetBuild();       // round R3: a rider's profile (the roster's sheet, the results, a board)
        PcHubSocialOverlays();          // round S3: the social sheets and dialogs (the action sheet, Invite a friend)
        PcHubSocialInLobby(true);
        int taken = PcHubSocialTaken();
        if (taken == kPcHubActRemoveLobby && !mDialog) {
            mDialog = kDlgKick;         // round S3: the action sheet's Remove: UX4's Remove dialog, as before
            sound(cUISoundInterface::kMenuSelect);
        } else if (taken == kPcHubActMakeSpectator || taken == kPcHubActMakeRider) {
            PcHubLobbySpectate(mKick, taken == kPcHubActMakeSpectator);    // round SV2: the host's move
            HostLog("hub", "ui: lobby: the host makes %s a %s", mKickName,
                    taken == kPcHubActMakeSpectator ? "spectator" : "rider");
        }
        if (!mDialog && !mSheet && !PcHubSocialOverlayShown() && PcHubTestOpenArg("social", rider, sizeof rider))
            PcHubSocialTestOpen(rider); // round S3: open:social:WHAT (frames)
        // the dialogs
        if (mDialog == kDlgLeave) {
            static const char* const kB[] = {"Stay", "Leave"};
            int c = PcUiDialog("Leave the lobby?", host() ? "You host it: the longest-present rider becomes the host."
                                                         : "You can join again with the code.",
                               kB, 2, 0, kPcUiToneInfo);
            if (c == 1) {
                PcHubLobbyLeave();
                HostLog("hub", "ui: lobby: leave");
                go(PcHubNewHub(mpEngine, 0));
            }
            if (c >= 0)
                mDialog = kDlgNone;
        } else if (mDialog == kDlgRider) {         // round R3: a rider's action sheet (SOCIAL.md 6.4)
            static const char* const kHost[] = {"Close", "Remove", "Profile"};
            static const char* const kAll[] = {"Close", "Profile"};
            int n = mKickCan ? 3 : 2;
            int c = PcUiDialog(mKickName, mKickCan ? "Their profile (level, ranks, records), or remove them from the "
                               "lobby." : "Their profile: level, ranks and records.",
                               mKickCan ? kHost : kAll, n, n - 1, kPcUiToneInfo);
            if (c >= 0)
                mDialog = kDlgNone;
            if (c == n - 1) {
                PcHubProfileSheetOpen(mKickName, "the lobby's action sheet");
            } else if (c == 1 && mKickCan) {
                mDialog = kDlgKick;                 // round UX4's Remove dialog, as before
                sound(cUISoundInterface::kMenuSelect);
            }
        } else if (mDialog == kDlgKick) {
            static const char* const kB[] = {"Stay", "Remove"};
            char body[96];
            snprintf(body, sizeof body, "%s leaves the lobby and can join again with the code.", mKickName);
            char title[48];
            snprintf(title, sizeof title, "Remove %s?", mKickName);
            int c = PcUiDialog(title, body, kB, 2, 0, kPcUiToneBad);
            if (c == 1) {
                PcHubLobbyKick(mKick);
                HostLog("hub", "ui: lobby: kick %s", mKickName);
            }
            if (c >= 0)
                mDialog = kDlgNone;
        } else if (mDialog == kDlgGone) {
            static const char* const kB[] = {"OK"};
            if (PcUiDialog(mGoneTitle, mGoneBody, kB, 1, 0, kPcUiToneBad) >= 0) {
                mDialog = kDlgNone;
                go(PcHubNewHub(mpEngine, 0));
            }
        } else if (mDialog == kDlgEnd) {
            static const char* const kB[] = {"Keep riding", "End match"};    // round OL1b: the host's End match
            int c = PcUiDialog("End the match?", "Every rider comes back to the lobby. The results so far stand.",
                               kB, 2, 0, kPcUiToneInfo);
            if (c == 1) {
                PcHubLobbyEnd();
                HostLog("hub", "ui: lobby: end match");
            }
            if (c >= 0)
                mDialog = kDlgNone;
        } else if (mDialog == kDlgFail) {
            static const char* const kB[] = {"OK"};     // round H6: a rejoin's hand-off failed: the lobby stays
            if (PcUiDialog(mGoneTitle, mGoneBody, kB, 1, 0, kPcUiToneBad) >= 0)
                mDialog = kDlgNone;
        }
        char why[200];
        int kind = 0;
        if (!mDialog && (kind = PcHubTakeRaceFailure(why, sizeof why)) == kPcHubFailEnded) {
            PcHubToastNow("The host ended the match.", kPcUiToneInfo);  // round OL1b: no error: back in the lobby
            HostLog("hub", "ui: lobby: back after the host ended the match (%s)", why);
        } else if (kind) {
            PcHubRaceFailureText(kind, why, true, mGoneTitle, sizeof mGoneTitle, mGoneBody, sizeof mGoneBody);
            mDialog = kDlgFail;
            mSheet = kSheetClosed;
            sound(cUISoundInterface::kMenuError);
            HostLog("hub", "ui: dialog: %s: %s", mGoneTitle, mGoneBody);
        }
        // the screen's own actions
        if (!mDialog && !mSheet && !PcHubProfileSheetShown() && !PcHubSocialOverlayShown()) {
            if (PcUiTake(kPcUiView)) {     // round HL2: the lobby <-> the last match
                if (twoViews()) {
                    setView(mView == kViewLast ? kViewLobby : kViewLast, "Select");
                    sound(cUISoundInterface::kMenuNavHorizontal);
                } else {
                    sound(cUISoundInterface::kMenuError);
                }
            }
            if (PcUiTake(kPcUiAlt)) {
                if (match)
                    goAgain("its key");             // round TV2
                else if (quick && rankedAfter() >= 0)
                    searchAgain();                  // round R3
                else if (quick)
                    PcHubRaceAgain(!PcHubGetVote().mine);
                else
                    toggleReady();
            }
            if (PcUiTake(kPcUiOption)) {
                if (gCompareShown)          // round HL (fork issue #18): the results' toggle (the lobby view's
                    setCompare(PcHubGetLastRace(), gCompareRace != PcHubGetLastRace().raceId, "its key");  // sheet)
                else if (host() && !quick)
                    openSheet();
                else
                    sound(cUISoundInterface::kMenuError);
            }
            if (PcUiTake(kPcUiBack)) {
                if (match) {
                    leaveMatch("its key");          // round TV2
                } else if (quick) {
                    go(PcHubNewHub(mpEngine, 0));
                } else {
                    mDialog = kDlgLeave;
                    sound(cUISoundInterface::kMenuCancel);
                }
            }
        }
        // the prompt bar
        const PcHubMember* you = PcHubLobbyYou();
        int actions[6];
        const char* labels[6];
        int n = 0;
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
        if (mDialog) {                  // round R5B: Back is a dialog's first button (the lobby's prompts showed)
            actions[n] = kPcUiBack, labels[n++] = mDialog == kDlgRider ? "Close" : mDialog == kDlgEnd ? "Keep riding"
                                                  : mDialog == kDlgLeave || mDialog == kDlgKick ? "Stay" : "OK";
        } else if (PcHubSocialOverlayShown()) {        // round S3
            n = PcHubSocialOverlayPrompts(actions, labels, 6);
        } else if (PcHubProfileSheetShown()) {                // round R3
            n = PcHubProfileSheetPrompts(actions, labels, 6);
        } else if (mSheet == kSheetRecords) {  // round LB3: the board (Try again its only item)
            n = 0;
            actions[n] = kPcUiBack, labels[n++] = "Close";
        } else if (mSheet == kSheetRules) { // (left / right change a row: the d-pad has no prompt; Match options' way)
            actions[n] = kPcUiBack, labels[n++] = "Done";
        } else if (mSheet) {            // round TB: the browser; Circle steps back (so do Triangle and Escape)
            labels[0] = mSheet == kSheetModes ? "Select" : "Pick";
            actions[n] = kPcUiOption, labels[n++] = mSheet == kSheetModes ? "Tracks" : "Close";
        } else if (match) {             // round TV2: the match lobby
            if (!goingAgain())
                actions[n] = kPcUiAlt, labels[n++] = "Go again";
            if (gCompareShown)
                actions[n] = kPcUiOption, labels[n++] = compareLabel(PcHubGetLastRace());
            actions[n] = kPcUiBack, labels[n++] = "Leave";
        } else if (quick) {
            actions[n] = kPcUiAlt, labels[n++] = rankedAfter() >= 0 ? "Search again"      // round R3
                                                 : PcHubGetVote().mine ? "Take back" : "Go again";
            if (gCompareShown)          // round HL: the results' toggle
                actions[n] = kPcUiOption, labels[n++] = compareLabel(PcHubGetLastRace());
            actions[n] = kPcUiBack, labels[n++] = "Hub";
        } else {
            if (!host() && !(you && you->spectator))    // round LU (fork issue #74): the host has no Ready (SV2: nor a
                actions[n] = kPcUiAlt, labels[n++] = you && you->ready ? "Unready" : "Ready";  // spectator)
            if (gCompareShown)          // round HL: the results' toggle (the last match's view)
                actions[n] = kPcUiOption, labels[n++] = compareLabel(PcHubGetLastRace());
            else if (host())
                actions[n] = kPcUiOption, labels[n++] = "Change track";
            if (twoViews())             // round HL2: the other view
                actions[n] = kPcUiView, labels[n++] = mView == kViewLast ? "Lobby" : "Last match";
            actions[n] = kPcUiBack, labels[n++] = "Leave lobby";
        }
        const char* help = PcUiHelp();
        if (!help[0] && !match)
            help = host() ? "You host this lobby. Start needs every rider ready."
                   : you && you->spectator ? "You are spectating. The host starts the event."    // (round SV2)
                                           : "The host picks the track and starts the event.";
        PcUiPromptBar(mDialog ? "" : help, actions, labels, n);    // (a dialog says it all: the Play tab's way)
    }

    int mSheet, mSheetTab;
    int mPeak;                      ///< round TB: the browser's Peak filter (0 All, 1-3)
    int mModeFilter;                ///< round TB: the browser's Mode filter (-1 All, else PcHubMode)
    int mFirstLine;                 ///< round TB: the grid's first line in view
    int mPickRow;                   ///< round TB: the pop-out's track (a row of the track table)
    PcUiRect mPickRect;             ///< round TB: its card (the pop-out grows out of it)
    PcHubRules mRules;              ///< round OL1b: the rules sheet's rules (sent at each change)
    PcHubTrack mRulesTrack;         ///< round TB: the rules sheet's track (its Mode row changes it; sent at once)
    int mDialog;
    int mKick;
    char mKickName[kPcHubNameMax];
    bool mKickCan;                  ///< round R3: the action sheet offers Remove (the host's, in a private lobby)
    bool mMatch;                    ///< round TV2: this screen showed a match lobby (kept while it leaves)
    char mGoneTitle[48];
    char mGoneBody[320];            ///< the lobby gone (or round H6: a hand-off failure) popup
    int mReadyReq, mStartReq;
    int mRejoinReq;                 ///< round H6: the Rejoin Race request under way
    int mSpectReq;                  ///< round SV2: your Spectate / Ride request under way
    int mRejoinShown;               ///< round H6: the race whose Rejoin Race button was last logged as shown
    int mFocusRow;                  ///< round H4C: the roster row in focus (its member's slot), -1 for none
    int mView;                      ///< round HL2: kViewLobby or kViewLast (a private lobby after a match)
};

// ======== Match found ========

namespace {

const int kLateGraceMs = 500;   ///< round TV2p: race.ready this late past the countdown still reads as on time

/**
 * Round TV2p (TRACKVOTE.md 15): Match found's countdown line, right-aligned at @p right, @p y, in @p colour, and the
 * bar under it at @p barY (@p barColour): "Loading in N" (never 0) with the bar draining until the hub's deadline
 * (match.found's starts_in_ms: when race.ready goes), then, if race.ready is later than that by kLateGraceMs (a race
 * server slower than the hub's estimate), "Starting server" with a bar that sweeps (no number it can't know).
 * @return 1 when it says "Starting server"
 */
int LoadingLine(const PcHubMatch& m, unsigned int now, float right, float y, float barY, unsigned int colour,
                unsigned int barColour, float in)
{
    int left = (int)(m.startsAt - now);
    bool late = left < -kLateGraceMs;
    char load[32];
    if (late)
        snprintf(load, sizeof load, "Starting server");
    else
        snprintf(load, sizeof load, "Loading in %d", left > 1000 ? (left + 999) / 1000 : 1);
    float lw = PcUiTextWidth(30.0f, load);
    PcUiText(right, y, 30.0f, PcUiAlpha(colour, in), load, kPcUiAlignRight | kPcUiBold);
    PcUiRect track = {right - lw, barY, lw, 6.0f};
    PcUiBox(track, PcUiAlpha(0x33FFFFFFu, in), PcUiAlpha(0x33FFFFFFu, in), false, 3.0f, 0, 0.0f);
    if (late) {                         // a segment a third of the track wide, across it every 1.2 s
        float seg = lw / 3.0f, ph = (float)(now % 1200u) / 1200.0f, x0 = track.x - seg + (lw + seg) * ph;
        float a = x0 < track.x ? track.x : x0, b = x0 + seg > track.x + lw ? track.x + lw : x0 + seg;
        PcUiRect fill = {a, barY, b - a, 6.0f};
        if (fill.w > 0.5f)
            PcUiBox(fill, PcUiAlpha(barColour, in), PcUiAlpha(barColour, in), false, 3.0f, 0, 0.0f);
    } else {
        float q = m.startsInMs > 0 && left > 0 ? (float)left / m.startsInMs : 0.0f;
        PcUiRect fill = {right - lw, barY, lw * (q > 1.0f ? 1.0f : q), 6.0f};
        if (q > 0.0f)
            PcUiBox(fill, PcUiAlpha(barColour, in), PcUiAlpha(barColour, in), false, 3.0f, 0, 0.0f);
    }
    return late;
}

} // namespace

struct cPCHubFoundUi : public cPCHubUiScreen {
    explicit cPCHubFoundUi(cUIEngine* engine)
        : cPCHubUiScreen(engine, "match found"), mReady(false), mFail(false), mFailKind(0), mStartCount(0),
          mSeenCount(0), mDecidedAt(0), mLateShown(false), mVoted(-1), mVote(false)
    {
        mFailBody[0] = mFailTitle[0] = 0;
    }

  private:
    void opened()
    {
        const PcHubMatch& m = PcHubGetMatch();
        HostLog("hub", "ui: match found: %s, %d riders, server %s", m.ballot.known && !m.ballot.decided
                ? "(the track vote)" : m.track.title, m.count, m.server);
        // round TV2: the riders in it as it opens (a rider added later is a joiner: JOINED)
        for (int i = 0; i < m.count && i < kPcHubSlots; i++)
            mStartIds[mStartCount++] = mSeenIds[mSeenCount++] = m.riders[i].id;
        if (m.ballot.known)
            logBallot("opens");
    }

    /** Round TV2: rider @p id joined the vote after this screen opened. */
    bool joined(int id) const
    {
        for (int i = 0; i < mStartCount; i++)
            if (mStartIds[i] == id)
                return false;
        return id > 0;
    }

    /** Round TV2: the ballot in the log ("ui: vote: Race, 3 cards: The Throne 1 | Peak 1 0 | Random 0; yours 0"). */
    void logBallot(const char* why) const
    {
        const PcHubBallot& b = PcHubGetMatch().ballot;
        char line[200];
        int k = 0;
        line[0] = 0;
        for (int i = 0; i < b.count && k < (int)sizeof line - 1; i++)
            k += snprintf(line + k, sizeof line - k, "%s%s %d", i ? " | " : "", b.options[i].random ? "Random"
                          : b.options[i].track.title, b.options[i].count);
        HostLog("hub", "ui: vote %s: %s, %d cards: %s; yours %d; %d riders", why,
                b.format ? PcHubFormatName(b.format) : "Race", b.count, line, b.mine, PcHubGetMatch().count);
    }

    void onHubEvent(const PcHubEvent& ev)
    {
        const PcHubMatch& vm = PcHubGetMatch();
        if (ev.type == kPcHubMatchVoted && vm.ballot.known) {      // round TV2: a vote, a joiner, a leaver
            if (mVoted >= 0 && vm.ballot.mine == mVoted)
                mVoted = -1;
            for (int i = 0; i < vm.count; i++) {
                bool seen = false;
                for (int k = 0; k < mSeenCount; k++)
                    seen = seen || mSeenIds[k] == vm.riders[i].id;
                if (!seen && mSeenCount < kPcHubSlots * 2) {
                    mSeenIds[mSeenCount++] = vm.riders[i].id;
                    HostLog("hub", "ui: vote: %s joined (%d riders)", vm.riders[i].name, vm.count);
                    sound(cUISoundInterface::kMenuNavHorizontal);
                }
            }
            logBallot("update");
        }
        if ((ev.type == kPcHubMatchDecided || ev.type == kPcHubMatchFound) && vm.ballot.known && vm.ballot.decided
            && !mDecidedAt) {
            mDecidedAt = PcHubNowMs();
            mVoted = -1;
            sound(cUISoundInterface::kMenuSelect);
            const PcHubBallot& b = vm.ballot;
            bool random = b.winner >= 0 && b.winner < b.count && b.options[b.winner].random;
            HostLog("hub", "ui: vote decided: card %d%s: %s%s", b.winner, random ? " (Random)" : "",
                    b.drawnTrack.title[0] ? b.drawnTrack.title : vm.track.title,
                    b.drawn == 1 ? " (a tie, drawn)" : b.drawn == 2 ? " (no votes, drawn)" : "");
        }
        if (ev.type == kPcHubMatchCancelled && !mReady) {
            PcHubToastNow(ev.text[0] ? ev.text : "The vote closed.", kPcUiToneInfo);
            HostLog("hub", "ui: vote cancelled: %s", ev.text);
            go(PcHubNewHub(mpEngine, 0));
            return;
        }
        if (ev.type == kPcHubReply && ev.kind == kPcHubReqMatchVote && ev.error) {
            mVoted = -1;
            PcHubToastNow(ev.text[0] ? ev.text : PcHubErrorText(ev.error), kPcUiToneBad);
        }
        if (ev.type == kPcHubRaceReady) {
            mReady = true;
            sound(cUISoundInterface::kMenuSelect);
            // round TV2p: when it came against Match found's countdown (its end: the hub's deadline)
            int off = (int)(PcHubNowMs() - PcHubGetMatch().startsAt);
            HostLog("hub", "ui: race ready: race %d, slot %d, server %s (the hand-off to pc/net: round H2); %d ms %s "
                    "the countdown's end%s", PcHubGetRace().raceId, PcHubGetRace().slot, PcHubGetRace().server,
                    off < 0 ? -off : off, off < 0 ? "before" : "after", mLateShown ? " (Starting server shown)" : "");
        }
        const PcHubLastRace& lr = PcHubGetLastRace();
        if ((ev.type == kPcHubResultsChanged || ev.type == kPcHubQueueChanged) && lr.rankedQueue
            && lr.outcome == kPcHubRaceCalledOff && !mFail
            && (lr.raceId == PcHubGetMatch().id || lr.raceId == PcHubGetRace().raceId)
            && PcHubGetQueue().state == kPcHubQueueSearching) {
            // round R3b: a ranked match called off puts you back in its search (the hub's toast says so): back to
            // the Play tab, where the Ranked tile shows that search, not "Ready" over a match that is gone
            HostLog("hub", "ui: match found: race %d called off: back to the ranked search", lr.raceId);
            go(PcHubNewHub(mpEngine, 0));
            return;
        }
        if (ev.type == kPcHubResultsChanged && !mReady && !mFail && lr.raceId == PcHubGetMatch().id
            && lr.outcome != kPcHubRaceFinished) {
            // round H6: the race ended before its race.ready (its server never started, or it was called off)
            char why[96];
            snprintf(why, sizeof why, "race %d ended before race.ready", lr.raceId);
            fail(lr.outcome == kPcHubRaceCalledOff ? kPcHubFailCalledOff
                 : lr.outcome == kPcHubRaceEnded ? kPcHubFailEnded : kPcHubFailNotRun, why);   // OL1b: the host's end
        }
    }

    /**
     * Round TV2 (TRACKVOTE.md 4, 5): Match found's track vote in panel @p p: the header (the format, Match found, the
     * server, the timer ring; decided: "Loading in N", then Ready), the line-up in two columns (YOU, JOINED, AI, open
     * slots), the three cards (Left / Right and Select vote; a vote changes until the end), the reveal (the winner lit,
     * the others dimmed, Random's flip to its drawn track), the failure popup, Back (leaves the vote) and the prompts.
     */
    void vote(const PcUiRect& p, float t, float in)
    {
        const PcHubMatch& m = PcHubGetMatch();
        const PcHubBallot& b = m.ballot;
        unsigned int now = PcHubNowMs();
        if (b.decided && !mDecidedAt)
            mDecidedAt = now;
        float x = p.x + 34.0f, y = p.y + 24.0f, iw = p.w - 68.0f;
        char line[96], kicker[48];
        snprintf(kicker, sizeof kicker, "%s", b.format == kPcHubFormatShowoff ? "SHOWOFF" : b.format == kPcHubFormatJam
                                              ? "JAM" : "RACE");
        if (b.decided) {                // round MF (fork issue #104): the winner's course type and mode
            const PcHubTrack& won = b.drawnTrack.title[0] ? b.drawnTrack : m.track.title[0] ? m.track
                                    : b.winner >= 0 && b.winner < b.count ? b.options[b.winner].track : m.track;
            PcHubTrackLabel(won, b.format, kicker, sizeof kicker);
            for (char* c = kicker; *c; c++)
                *c = *c >= 'a' && *c <= 'z' ? (char)(*c - 'a' + 'A') : *c;
        }
        PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiSmall, in), kicker, kPcUiBold);
        PcUiText(x, y + 28.0f, 52.0f, PcUiAlpha(kPcUiWhite, in), "Match found", 0);
        // the header's right: the timer ring while it votes; decided, Loading's countdown, then Ready
        float rr = 44.0f, rcx = p.x + p.w - 34.0f - rr, rcy = y + rr;
        const PcHubStatus& hs = PcHubGetStatus();
        snprintf(line, sizeof line, "%s server", hs.known && hs.region[0] ? hs.region : m.server[0] ? m.server
                                                                                                  : "Online");
        if (!b.decided) {
            int left = (int)(b.endsAt - now);
            left = left < 0 ? 0 : left;
            float frac = b.seconds > 0 ? (float)left / (b.seconds * 1000.0f) : 0.0f;
            char secs[8];
            snprintf(secs, sizeof secs, "%d", (left + 999) / 1000);
            PcHubUiVoteRing(rcx, rcy, rr, frac > 1.0f ? 1.0f : frac, secs, in);
            PcUiText(rcx - rr - 20.0f, y + 10.0f, 22.0f, PcUiAlpha(kPcUiLime, in), line, kPcUiAlignRight | kPcUiBold);
            if (b.openSlots > 0 && !b.full) {
                snprintf(line, sizeof line, "%d open", b.openSlots);
                PcUiText(rcx - rr - 20.0f, y + 42.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
            }
        } else if (mReady) {
            if (PcHubGetRace().spectate)    // round SV1: a spectator's slot is 0xFF (was shown "slot 256")
                snprintf(line, sizeof line, "Ready  -  spectating");
            else
                snprintf(line, sizeof line, "Ready  -  slot %d", PcHubGetRace().slot + 1);
            PcUiText(p.x + p.w - 34.0f, y + 6.0f, 30.0f, PcUiAlpha(kPcUiLime, in), line, kPcUiAlignRight | kPcUiBold);
            snprintf(line, sizeof line, "%s server", hs.known && hs.region[0] ? hs.region : "Online");
            PcUiText(p.x + p.w - 34.0f, y + 44.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
        } else {                        // round TV2p: until the hub's race.ready deadline, then "Starting server"
            float right = p.x + p.w - 34.0f;
            noteLate(LoadingLine(m, now, right, y + 6.0f, y + 48.0f, kPcUiAmber, kPcUiAmber, in));
            PcUiText(right, y + 64.0f, 20.0f, PcUiAlpha(kPcUiLime, in), line, kPcUiAlignRight | kPcUiBold);
        }
        // the line-up: two columns of three (a Showoff's one row); humans, then AI riders or open slots
        const bool showoff = b.format == kPcHubFormatShowoff;
        const int slots = showoff ? (int)kPcHubShowoffRiders : (int)kPcHubSlots, rows = (slots + 1) / 2;
        float ly = p.y + 128.0f, colW = 0.5f * (iw - 16.0f), rowH = 46.0f;
        for (int i = 0; i < slots; i++) {
            float a = (t - 0.3f - 0.05f * i) / 0.25f;
            a = (a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a) * in;
            PcUiRect row = {x + (i % 2) * (colW + 16.0f), ly + (i / 2) * (rowH + 6.0f), colW, rowH};
            const PcHubMember* r = i < m.count ? &m.riders[i] : 0;
            if (!r || r->id <= 0) {
                bool ai = r || (!showoff && b.format == kPcHubFormatNone);  // a Race's empty places: AI riders
                if (!ai) {
                    PcUiBox(row, 0, 0, false, 0.0f, PcUiAlpha(0x30F5D678u, a), 2.0f);
                    PcUiText(row.x + 22.0f, row.y + 11.0f, 22.0f, PcUiAlpha(kPcUiSoft, a * 0.7f), "Open slot",
                             kPcUiBold);
                    continue;
                }
                PcUiRect bar = {row.x + 4.0f, row.y + 9.0f, 5.0f, rowH - 18.0f};
                PcUiBox(bar, PcHubUiSlotColour(i, a * 0.6f), PcHubUiSlotColour(i, a * 0.6f), false, 0.0f, 0, 0.0f);
                PcUiText(row.x + 22.0f, row.y + 10.0f, 23.0f, PcUiAlpha(kPcUiSoft, a), "AI rider", kPcUiBold);
                float bw = PcUiTextWidth(16.0f, "AI") + 18.0f;
                PcHubUiBadge(row.x + row.w - 10.0f - bw, row.y + 0.5f * rowH, "AI", 0xFFD64B6Cu, kPcUiWhite, a);
                continue;
            }
            if (r->you)
                PcUiBox(row, PcUiAlpha(0x30226AFFu, a), PcUiAlpha(0x08226AFFu, a), false, 0.0f,
                        PcUiAlpha(kPcUiOrange, a), 2.0f);
            PcUiRect bar = {row.x + 4.0f, row.y + 9.0f, 5.0f, rowH - 18.0f};
            PcUiBox(bar, PcHubUiSlotColour(i, a), PcHubUiSlotColour(i, a), false, 0.0f, 0, 0.0f);
            PcHubUiLevel(row.x + 32.0f, row.y + 0.5f * rowH, 14.0f, r->level, a);
            const char* tag = r->you ? "YOU" : joined(r->id) ? "JOINED" : 0;
            float tagW = tag ? PcUiTextWidth(16.0f, tag) + 18.0f : 0.0f;
            float room = row.w - 56.0f - 12.0f - (tag ? tagW + 10.0f : 0.0f);
            float ns = 23.0f;
            while (ns > 17.0f && PcUiTextWidth(ns, r->name) > room)
                ns -= 1.0f;
            float nw = PcUiText(row.x + 56.0f, row.y + 10.0f + (23.0f - ns) * 0.5f, ns, PcUiAlpha(kPcUiWhite, a),
                                r->name, kPcUiBold);
            const char* ch = r->assigned >= 0 ? PcHubCharacterName(r->assigned) : "";
            if (ch[0] && PcUiTextWidth(18.0f, ch) + 10.0f <= room - nw)
                PcUiText(row.x + 56.0f + nw + 10.0f, row.y + 14.0f, 18.0f, PcUiAlpha(kPcUiMuted, a), ch, 0);
            if (tag)
                PcHubUiBadge(row.x + row.w - 10.0f - tagW, row.y + 0.5f * rowH, tag,
                             r->you ? kPcUiWhite : 0xFF4AE09Fu, r->you ? 0xFF0C41C2u : 0xFF0C2E1Au, a);
        }
        // the cards
        float cy = ly + rows * (rowH + 6.0f) + 12.0f, gap = 20.0f;
        float cw = (iw - 2.0f * gap) / 3.0f, ch = p.y + p.h - 26.0f - cy;
        float d = mDecidedAt ? (now - mDecidedAt) / 1000.0f : -1.0f;
        int mine = mVoted >= 0 ? mVoted : b.mine;
        int focusAt = mine >= 0 ? mine : 0;
        for (int i = 0; i < b.count; i++) {
            const PcHubBallotOption& o = b.options[i];
            float a = (t - 0.45f - 0.08f * i) / 0.3f;
            a = (a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a) * in;
            PcUiRect r = {x + i * (cw + gap), cy, cw, ch};
            PcHubVoteCard c;
            memset(&c, 0, sizeof c);
            c.option = &o;
            c.format = b.format;
            c.mine = o.option == mine;
            c.dim = 1.0f;
            c.flip = -1.0f;
            if (b.decided) {
                bool won = o.option == b.winner;
                float k = d < 0.0f ? 0.0f : d / 0.3f > 1.0f ? 1.0f : d / 0.3f;
                c.winner = won;
                c.dim = won ? 1.0f : 1.0f - 0.55f * k;
                if (won && o.random) {
                    c.drawn = b.drawnTrack.title[0] ? &b.drawnTrack : &m.track;
                    float f = (d - 0.2f) / 0.5f;
                    c.flip = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
                }
            }
            for (int v = 0; v < o.voterCount && c.voters < kPcHubSlots; v++)
                for (int k = 0; k < m.count; k++)
                    if (m.riders[k].id == o.voters[v]) {
                        c.voterNames[c.voters] = m.riders[k].name;
                        c.voterSlots[c.voters] = k;
                        c.voterYou[c.voters++] = m.riders[k].you;
                    }
            if (!b.decided) {
                char id[4] = {'v', (char)('0' + i), 0, 0};
                PcUiItemState st = PcUiItem(id, r, i == focusAt ? kPcUiDefault : 0, 0);
                c.focus = st.focus, c.shine = st.shine;
                if (st.activated && o.option != mine) {
                    mVoted = o.option;
                    PcHubMatchVote(o.option);
                    sound(cUISoundInterface::kMenuSelect);
                    HostLog("hub", "ui: vote: card %d (%s)", o.option, o.random ? "Random" : o.track.title);
                } else if (st.activated) {
                    sound(cUISoundInterface::kMenuNavHorizontal);
                }
            }
            PcHubUiVoteCard(r, c, a);
        }
        char why[200];
        int kind;
        if (!mFail && (kind = PcHubTakeRaceFailure(why, sizeof why)) != 0)
            fail(kind, why);
        if (mFail) {
            static const char* const kOk[] = {"OK"};
            if (PcUiDialog(mFailTitle, mFailBody, kOk, 1, 0, kPcUiToneBad) >= 0) {
                mFail = false;
                go(back());
            }
            return;
        }
        if (PcUiTake(kPcUiBack)) {
            sound(cUISoundInterface::kMenuCancel);
            if (!b.decided) {               // out of the vote, no penalty (a match lobby's vote: out of it too)
                PcHubMatchLeave();
                HostLog("hub", "ui: vote: leave");
                go(PcHubNewHub(mpEngine, 0));
            } else {
                go(back());
            }
        }
        int actions[2];
        const char* labels[2];
        int n = 0;
        if (!b.decided)
            actions[n] = kPcUiConfirm, labels[n++] = "Vote";
        actions[n] = kPcUiBack, labels[n++] = mReady ? (m.fromLobby ? "Lobby" : "Hub") : "Leave";
        PcUiPromptBar("", actions, labels, n);
    }

    /** Round TV2p: Match found's countdown said "Starting server" (@p late): logged once. */
    void noteLate(int late)
    {
        if (late && !mLateShown) {
            mLateShown = true;
            HostLog("hub", "ui: match found: the countdown ended before race.ready: Starting server");
        }
    }

    /** The failure popup (round H3; H6: the words by the failure's kind). */
    void fail(int kind, const char* why)
    {
        mFail = true;
        mFailKind = kind;
        PcHubRaceFailureText(kind, why, false, mFailTitle, sizeof mFailTitle, mFailBody, sizeof mFailBody);
        sound(cUISoundInterface::kMenuError);
        HostLog("hub", "ui: dialog: %s: %s", mFailTitle, mFailBody);
    }

    cUIState* back()
    {
        if (PcHubGetMatch().fromLobby && PcHubGetLobby().state != kPcHubLobbyNone)
            return PcHubNewLobbyUi(mpEngine);
        // round H2: a quick match whose results are in (the Fake's race:S): the lobby screen's post-race view
        const PcHubLastRace& lr = PcHubGetLastRace();
        if (PcHubLastRaceShown() && !lr.fromLobby && lr.raceId == PcHubGetRace().raceId)
            return PcHubNewLobbyUi(mpEngine);
        return PcHubNewHub(mpEngine, 0);
    }

    void build()
    {
        const PcHubMatch& m = PcHubGetMatch();
        float t = age() / 1000.0f, in = t / 0.3f > 1.0f ? 1.0f : t / 0.3f, w = PcUiWidth();
        // the orange wipe across the screen on arrival
        if (t < 0.7f) {
            float x = (t / 0.7f) * (w + 900.0f) - 700.0f;
            PcUiRect wipe = {x, 0.0f, 700.0f, 1080.0f};
            PcUiSlantBox(wipe, 0xE0226AFFu, 0xE00F53E9u, 0.35f);
        }
        PcHubUiPlate(m.fromLobby && !m.matchmade ? "Lobby" : "Matchmaking", in);
        float pw = w < 1600.0f ? 900.0f : 1000.0f;
        mVote = mVote || m.ballot.known;        // round TV2: the track vote (a mixed match's has none); kept while
        const bool voting = mVote;              // the screen leaves a vote that closed or that you left
        if (!mLeaving) {                        // round H4: the line-up's riders either side of the panel
            PcHubMember lm[kPcHubSlots];
            int count = m.count < kPcHubSlots ? m.count : kPcHubSlots;
            memcpy(lm, m.riders, sizeof lm);
            PcHubSceneRider sr[kPcHubSlots];
            char sub[kPcHubSlots][48];
            int n = SceneRiders(lm, count, sr, sub, true);
            for (int i = 0; voting && i < count; i++)   // round TV2: a joiner's tag says so
                if (joined(lm[i].id) && !lm[i].you)
                    snprintf(sub[i] + strlen(sub[i]), sizeof sub[i] - strlen(sub[i]), "  -  Joined");
            PcUiRect safe = PcUiSafe();
            float side = 0.5f * (w - pw) - 24.0f - safe.x, tall = side * 1.5f < 560.0f ? side * 1.5f : 560.0f;
            PcUiRect st[2] = {{safe.x, 930.0f - tall, side, tall}, {w - safe.x - side, 930.0f - tall, side, tall}};
            // round TV2: in the vote each stage keeps its places (a joiner steps into the next; nobody moves)
            PcHubScene(sr, n, st, 2, in, voting ? (m.ballot.format == kPcHubFormatShowoff ? 1 : 3) : 0);
        }
        PcUiRect p = {0.5f * (w - pw), 170.0f + (1.0f - in) * 40.0f, pw, 760.0f};
        PcUiPanel(p, in);
        if (voting) {
            vote(p, t, in);
            return;
        }
        float x = p.x + 34.0f, y = p.y + 24.0f;
        // round R3: a ranked match's words (RANKED.md 6.3); round MM: a casual search's pick that matched (HUB.md 57)
        const char* pick = m.pick < 0 ? "QUICK MATCH" : m.pick == kPcHubFormatShowoff ? "SHOWOFF"
                           : m.pick == kPcHubFormatJam ? "JAM" : "RACE";
        PcUiText(x, y, 20.0f, PcUiAlpha(m.ranked ? kPcUiAmber : kPcUiSmall, in), m.fromLobby ? "PRIVATE LOBBY"
                 : m.ranked ? (m.ladder == kPcHubLadderFreestyle ? "RANKED SHOWOFF" : "RANKED RACE") : pick, kPcUiBold);
        PcUiText(x, y + 28.0f, 52.0f, PcUiAlpha(kPcUiWhite, in), "Match found", 0);
        // the track
        float uv[4], art = 150.0f;
        PcUiRect ar = {p.x + p.w - 34.0f - art, y, art, art};
        if (PcHubUiCoursePicture(m.track.location, m.track.pack >= 0 ? m.track.engine : 0, uv))   // (LU: a pack's)
            PcUiImage(ar, uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
        char line[96];
        PcUiText(ar.x - 20.0f, y + 6.0f, 32.0f, PcUiAlpha(kPcUiWhite, in), m.track.title, kPcUiAlignRight | kPcUiBold);
        const char* pack = m.track.pack < 0 ? "SSX 3" : PcPacksName(m.track.pack);
        char label[48];                 // round MF (fork issue #104): the course type and the mode
        int fmt = m.format != kPcHubFormatNone ? m.format : m.pick == kPcHubFormatShowoff ? kPcHubFormatShowoff
                                                                                         : kPcHubFormatJam;
        snprintf(line, sizeof line, "%s  -  %s", PcHubTrackLabel(m.track, fmt, label, sizeof label), pack);
        PcUiText(ar.x - 20.0f, y + 48.0f, 22.0f, PcUiAlpha(0xFFF2E6CFu, in), line, kPcUiAlignRight);
        // round LS: the region as the hub's status names it ("Alpha"); the race server's ping is measured only once
        // the race connects (the loading screen shows it), the match's ping_ms is a placeholder
        const PcHubStatus& hs = PcHubGetStatus();
        const char* region = hs.known && hs.region[0] ? hs.region : m.server[0] ? m.server : "Online";
        snprintf(line, sizeof line, "%s server", region);
        PcUiText(ar.x - 20.0f, y + 80.0f, 22.0f, PcUiAlpha(kPcUiLime, in), line, kPcUiAlignRight | kPcUiBold);
        y += art + 24.0f;
        // the line-up
        const PcHubMember* me = 0;
        for (int i = 0; i < m.count && i < kPcHubSlots; i++) {
            const PcHubMember& r = m.riders[i];
            float a = (t - 0.3f - 0.06f * i) / 0.25f;
            a = (a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a) * in;
            PcUiRect row = {x, y + i * 62.0f, p.w - 68.0f, 56.0f};
            if (r.you) {
                me = &r;
                PcUiBox(row, PcUiAlpha(0x30226AFFu, a), PcUiAlpha(0x08226AFFu, a), false, 0.0f,
                        PcUiAlpha(kPcUiOrange, a), 2.0f);
            }
            PcUiRect bar = {row.x + 4.0f, row.y + 10.0f, 5.0f, 36.0f};
            PcUiBox(bar, PcHubUiSlotColour(i, a), PcHubUiSlotColour(i, a), false, 0.0f, 0, 0.0f);
            PcUiRect pic = {row.x + 18.0f, row.y + 2.0f, 104.0f, 52.0f};
            PcHubUiPortrait(pic, r.id > 0 ? r.assigned : -1, false, a);
            PcHubUiLevel(row.x + 150.0f, row.y + 28.0f, 15.0f, r.level, a);
            float nw = PcUiText(row.x + 178.0f, row.y + 12.0f, 27.0f, PcUiAlpha(kPcUiWhite, a),
                                r.id > 0 ? r.name : "AI rider", kPcUiBold);
            if (r.you)
                PcHubUiBadge(row.x + 178.0f + nw + 12.0f, row.y + 28.0f, "YOU", kPcUiWhite, 0xFF0C41C2u, a);
            snprintf(line, sizeof line, "%s", r.assigned >= 0 ? PcHubCharacterName(r.assigned) : "AI");
            float cw = PcUiText(row.x + row.w - 14.0f, row.y + 15.0f, 22.0f, PcUiAlpha(kPcUiMuted, a), line,
                                kPcUiAlignRight);
            if ((m.ranked || m.rated) && r.id > 0 && r.rank[0] && PcHubShowRanks()) {  // R3: each human's rank
                // (round URC: in every rated match's line-up; none with Show ranks off)
                float rw = PcHubUiRankChipWidth(r.rank, kPcHubNoChange);
                PcHubUiRankChip(row.x + row.w - 14.0f - cw - 16.0f - rw, row.y + 28.0f, r.rank, kPcHubNoChange, a);
            }
        }
        y += kPcHubSlots * 62.0f + 6.0f;
        // the countdown, then Race ready
        float cx = p.x + p.w - 34.0f - 40.0f, cy = p.y + p.h - 34.0f - 40.0f;
        if (mReady) {
            PcUiCircle(cx, cy, 40.0f, 0, PcUiAlpha(kPcUiLime, in), 6.0f);
            const PcHubRace& r = PcHubGetRace();
            // round LS: every event's (not "Race ready" in a Jam), and the server's region, not its address
            if (r.spectate)                 // round SV1: a spectator's slot is 0xFF (was shown "slot 256")
                snprintf(line, sizeof line, "Ready  -  spectating");
            else
                snprintf(line, sizeof line, "Ready  -  slot %d", r.slot + 1);
            PcUiText(cx - 60.0f, cy - 34.0f, 30.0f, PcUiAlpha(kPcUiLime, in), line, kPcUiAlignRight | kPcUiBold);
            const PcHubStatus& st = PcHubGetStatus();
            snprintf(line, sizeof line, "%s server", st.known && st.region[0] ? st.region : "Online");
            PcUiText(cx - 60.0f, cy + 4.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
        } else {
            // round H7 (HUB.md 22.8): "Loading in N" as one line in one font, right-aligned to the panel's edge,
            // and a thin bar under it that drains with the time left (the ring shrank into the number); round TV2p:
            // to the hub's race.ready deadline (match.found's, kept on the client's clock), then "Starting server"
            noteLate(LoadingLine(m, PcHubNowMs(), cx + 40.0f, cy - 26.0f, cy + 16.0f, kPcUiWhite, kPcUiOrange, in));
        }
        char why[200];
        int kind;
        if (!mFail && (kind = PcHubTakeRaceFailure(why, sizeof why)) != 0)
            fail(kind, why);    // round H3: the hand-off failed (HUB.md 2.7's popup); H6: or its race ended first
        if (mFail) {
            static const char* const kOk[] = {"OK"};
            if (PcUiDialog(mFailTitle, mFailBody, kOk, 1, 0, mFailKind == kPcHubFailEnded ? kPcUiToneInfo
                                                                                          : kPcUiToneBad) >= 0) {
                mFail = false;
                go(back());
            }
            return;
        }
        if (PcUiTake(kPcUiBack)) {
            if (!mReady && !m.fromLobby && PcHubGetQueue().state != kPcHubQueueIdle)
                PcHubQueueCancel();
            sound(cUISoundInterface::kMenuCancel);
            go(back());
        }
        int actions[1] = {kPcUiBack};
        const char* labels[1] = {mReady ? (m.fromLobby ? "Lobby" : "Hub") : "Leave"};
        PcUiPromptBar(mReady ? "Ready: the game server takes it from here."
                             : "No accept step: the event loads by itself. AUTO rides for anyone not in after 20 s.",
                      actions, labels, 1);
    }

    bool mReady;
    bool mFail;                     ///< round H3: the hand-off's failure popup is up
    int mFailKind;                  ///< round OL1b: its kind (the host's end: not an error's tone)
    char mFailTitle[48];
    char mFailBody[320];
    int mStartIds[kPcHubSlots];     ///< round TV2: the riders when the screen opened (the others joined)
    int mStartCount;
    int mSeenIds[kPcHubSlots * 2];  ///< round TV2: every rider seen in the vote (a joiner logged once)
    int mSeenCount;
    unsigned int mDecidedAt;        ///< round TV2: when the vote's decision showed (the reveal's clock; 0: not yet)
    bool mLateShown;                ///< round TV2p: "Starting server" shown (race.ready later than the countdown)
    int mVoted;                     ///< round TV2: your vote sent, not yet in the match's (-1: none)
    bool mVote;                     ///< round TV2: this screen showed a track vote (kept while it leaves)
};

} // namespace

cUIState* PcHubNewLobbyUi(cUIEngine* engine)
{
    return new ("cPCHubLobbyUi", 0, 0) cPCHubLobbyUi(engine);
}

cUIState* PcHubNewFoundUi(cUIEngine* engine)
{
    return new ("cPCHubFoundUi", 0, 0) cPCHubFoundUi(engine);
}
