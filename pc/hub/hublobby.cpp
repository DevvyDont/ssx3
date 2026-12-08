// pc/hub/hublobby.cpp: the online lobby, its track sheet, Match found and the lobby after a race on pc/ui (round UX4;
// docs/online/UX1.md sections 2.2, 8.6 and 11). Host build only.
//
// Each screen is a thin front-end state as the hub's (pc/hub/hubplay.cpp): the FE keeps its backdrop, transitions and
// sounds; the state's own screen ("11my_rules") is loaded for the FE's plumbing and never drawn; onRender2D builds
// the pc/ui frame from the client's model (PcHub) every frame. What they show, after the prototype:
//   - **Lobby:** the title plate and the code chip; the race card on the left (the course picture, the track, the
//     mode and pack, the open-slot rule, Change track for the host); the roster on the right (six rows: the level
//     slot, the name, the host's crown, the rider assigned from PcHubAssign as members join and ready (its name
//     alone: round H7 dropped the pick numbers), Ready / Waiting) and its button: Ready (Square anywhere), or the
//     host's Start once everyone is ready. The host's Cross on a member asks to kick them (a dialog, Stay first).
//     Back asks to leave (Stay first).
//   - **The track sheet** (the host's Circle or Change track): tabs SSX 3 and each Track Pack on L1 / R1, the tracks as
//     tiles with their pictures (every member is assumed to have every track until round H6), then the mode (Race).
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
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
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
    PcUiHexagon(cx, cy, radius, PcUiAlpha(0xFF7A4A12u, a), PcUiAlpha(0xFFF5D678u, a), 2.5f);
    if (level > 0) {
        char b[8];
        snprintf(b, sizeof b, "%d", level);
        PcUiText(cx, cy - 0.6f * radius, 1.2f * radius, PcUiAlpha(kPcUiWhite, a), b, kPcUiAlignCentre | kPcUiBold);
    }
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
/**
 * SSX 3's race tracks for online races (eBELocationID 0 .. 4: the five peaks' race events; round EV: and the
 * backcountry, 14 .. 16: Peak 1-3's backcountry runs, a track's mode Race).
 */
const int kSsx3Races[] = {0, 1, 2, 3, 4, 14, 15, 16};
const int kSsx3RaceCount = (int)(sizeof kSsx3Races / sizeof kSsx3Races[0]);

/** "m:ss" of @p ms. */
void Clock(char* buf, int size, int ms)
{
    int s = ms < 0 ? 0 : (ms + 999) / 1000;
    snprintf(buf, size, "%d:%02d", s / 60, s % 60);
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
 * Round H4: the scene riders of @p m (@p count members, assigned): each human's assigned rider in that rider's look,
 * the tag's name and @p sub's line (the member's status); AI riders and open slots stand empty. @return how many
 */
int SceneRiders(const PcHubMember* m, int count, PcHubSceneRider* out, char (*sub)[48], bool lineUp)
{
    int n = 0;
    for (int i = 0; i < count && i < kPcHubSlots; i++) {
        const PcHubMember& p = m[i];
        if (p.id <= 0 || p.assigned < 0)
            continue;
        PcHubSceneRider& r = out[n++];
        memset(&r, 0, sizeof r);
        r.character = p.assigned;
        int k = Pick(p);
        r.items = k > 0 ? p.riders.rank[k - 1].items : 0;
        r.name = p.name;
        if (lineUp)
            snprintf(sub[i], sizeof sub[i], "%s", PcHubCharacterName(p.assigned));
        else
            snprintf(sub[i], sizeof sub[i], "%s  -  %s", PcHubCharacterName(p.assigned),
                     p.ready ? "Ready" : "Not ready");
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

enum { kDlgNone, kDlgLeave, kDlgKick, kDlgGone, kDlgFail, kDlgEnd };

/**
 * Round HL2: the private lobby's two views after a match: the lobby itself (the race card with its rules, Change track
 * and Rules) and the last match's results. Select (Tab) or a click on the prompt switches them.
 */
enum { kViewLobby = 0, kViewLast = 1 };
int gViewRace = -1;                 ///< round HL2: the race whose results last opened the Last match view
/** Round HL (fork issue #18): the last match's results compare each rider with the leader (the gaps, the riders
 *  behind in red) for this race id; any other race's open on each rider's own score or time. */
int gCompareRace = -1;
bool gCompareShown;                 ///< round HL: the results' toggle is on screen this frame (Option is its key)

const float kRosterH = 16.0f + 46.0f + kPcHubSlots * (80.0f + 6.0f) + 10.0f;   ///< the roster panel's height
const float kRulesW = 660.0f;           ///< the rules sheet's width (round OL1b)
const float kHeroFeet = 905.0f;         ///< the hero frame's foot (PcHubSceneHeroFrame)

struct cPCHubLobbyUi : public cPCHubUiScreen {
    explicit cPCHubLobbyUi(cUIEngine* engine)
        : cPCHubUiScreen(engine, "the lobby"), mSheet(0), mSheetTab(0), mSheetTrack(0), mSheetEvent(0),
          mDialog(kDlgNone), mKick(0),
          mReadyReq(0), mStartReq(0), mRejoinReq(0), mRejoinShown(0), mFocusRow(-1), mView(kViewLobby)
    {
        mKickName[0] = mGoneBody[0] = mGoneTitle[0] = 0;
        memset(&mRules, 0, sizeof mRules);
    }

  private:
    enum { kSheetClosed = 0, kSheetTracks = 1, kSheetModes = 2, kSheetRules = 3 };

    bool host() const
    {
        const PcHubMember* you = PcHubLobbyYou();
        return you && you->host;
    }

    bool allReady() const
    {
        const PcHubLobby& l = PcHubGetLobby();
        for (int i = 0; i < l.count; i++)
            if (!l.members[i].ready)
                return false;
        return l.count > 0;
    }

    /** The first member not ready (for "waiting for ..."), or 0. */
    const PcHubMember* firstWaiting() const
    {
        const PcHubLobby& l = PcHubGetLobby();
        for (int i = 0; i < l.count; i++)
            if (!l.members[i].ready)
                return &l.members[i];
        return 0;
    }

    bool quickAfter() const
    {
        return PcHubGetLobby().state == kPcHubLobbyNone && PcHubLastRaceShown() && !PcHubGetLastRace().fromLobby;
    }

    /** Round HL2: a private lobby with a last match to show: the two views (the lobby, the last match). */
    bool twoViews() const
    {
        return !quickAfter() && PcHubGetLobby().state != kPcHubLobbyNone && PcHubLastRaceShown();
    }

    /** Round HL2: the card shows the last match's results (a Quick Match's always; a lobby's in its Last view). */
    bool showLast() const
    {
        return quickAfter() || (twoViews() && mView == kViewLast);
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
        if (!you || PcHubGetLobby().state != kPcHubLobbyOpen)
            return;
        mReadyReq = PcHubLobbyReady(!you->ready);
        setView(kViewLobby, "ready");
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: lobby: %s", you->ready ? "unready" : "ready");
    }

    void onHubEvent(const PcHubEvent& ev)
    {
        switch (ev.type) {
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
            if (ev.error && (ev.request == mReadyReq || ev.request == mStartReq || ev.kind == kPcHubReqLobbySettings
                             || ev.kind == kPcHubReqLobbyKick))
                PcUiToast(ev.text[0] ? ev.text : PcHubErrorText(ev.error), kPcUiToneBad);
            if (ev.request == mReadyReq)
                mReadyReq = 0;
            if (ev.request == mStartReq)
                mStartReq = 0;
            if (ev.request == mRejoinReq && mRejoinReq) {
                mRejoinReq = 0;             // round H6: a refused rejoin (the race is over): its words
                if (ev.error)
                    PcUiToast(ev.text[0] ? ev.text : "That race is over.", kPcUiToneBad);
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
            PcUiToast(ok ? "Code copied" : "The clipboard is not available here.", ok ? kPcUiToneInfo : kPcUiToneBad);
            HostLog("hub", "ui: lobby: the code %s", ok ? "copied" : "not copied (no clipboard)");
        }
        if (codeButton("chide", &bx, kPcUiTabNext, hidden ? "Show" : "Hide",
                       hidden ? "Show the code." : "Hide the code: it stays hidden in every lobby until shown.", in)
            || (free && PcUiTake(kPcUiTabNext))) {
            PcHubSetCodeHidden(!hidden);
            sound(cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: lobby: the code %s (saved)", hidden ? "shown" : "hidden");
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
        const PcHubTrack& t = l.settings.track;
        PcUiPanel(r, in);
        float art = 236.0f, x = r.x + 22.0f, y = r.y + 22.0f, uv[4];
        PcUiRect ar = {x, y, art, art};
        if (t.pack < 0 && PcUiCoursePicture(t.location, uv))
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
        if (PcHubEventTrick(event))     // round OL1b: the event and its format ("Big Air  -  Jam")
            snprintf(line, sizeof line, "%s  -  %s  -  %s", PcHubEventName(event), PcHubFormatName(ru.format),
                     t.pack < 0 ? "SSX 3" : PcPacksName(t.pack));
        else
            snprintf(line, sizeof line, "%s  -  %s", PcHubEventName(event), t.pack < 0 ? "SSX 3" : PcPacksName(t.pack));
        ty += PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(0xFFF2E6CFu, in), line, kPcUiBold) + 4.0f;
        PcHubRulesText(ru, event, t.location, r1, sizeof r1, r2, sizeof r2);   // the rules, for everyone to read
        ty += PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(0xFFF2E6CFu, in), r1, 0) + 4.0f;
        ty += PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(0xFFF2E6CFu, in), r2, 0) + 4.0f;
        const char* slots = event != kPcHubEventRace ? (ru.format == kPcHubFormatShowoff ? "A 1v1: two riders"
                                                                                         : "Riders only, no AI")
                            : l.settings.emptySlots ? "Open slots stay empty" : "AI riders fill open slots";
        snprintf(line, sizeof line, "%s  -  maxed stats", slots);
        PcUiTextWrap(tx, ty, tw, 22.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
        // the host's buttons along the card's foot: Change track and Rules; while the match runs, End match
        bool h = host();
        bool running = l.state == kPcHubLobbyStarting || l.state == kPcHubLobbyRacing;
        float bw = (r.w - 44.0f - 12.0f) * 0.5f;
        PcUiRect b = {x, r.y + r.h - 22.0f - 54.0f, bw, 54.0f};
        PcUiItemState st = PcHubUiButton("tk", b, "Change track", h && !running ? 0 : kPcUiDisabled,
                                         !h ? "The host picks the track." : running ? "The match is under way."
                                                                                     : "Pick the event and the track.",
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
                               h ? "Set the rules: the format, heats, contact." : "The host sets the rules.", false,
                               in);
            if (st.activated)
                openRules();
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
    }

    /** The last race's standings where the race card sits (UX1.md 8.6). */
    void lastRace(const PcUiRect& r, float in)
    {
        const PcHubLastRace& lr = PcHubGetLastRace();
        PcUiPanel(r, in);
        float x = r.x + 22.0f, y = r.y + 18.0f, w = r.w - 44.0f;
        float hw = PcUiText(x, y, 28.0f, PcUiAlpha(kPcUiWhite, in), "Last match", kPcUiBold);   // HL2: was "Last race"
        int event = PcHubTrackEvent(lr.track);
        const bool ride = event == kPcHubEventFreeRide;     // round OF2: no objective: who rode, no places
        if (lr.outcome == kPcHubRaceEnded)      // round OL1b: the standings when the host ended it
            PcUiText(x + hw + 14.0f, y + 6.0f, 20.0f, PcUiAlpha(kPcUiAmber, in), "Ended by the host", kPcUiBold);
        else if (ride)
            PcUiText(x + hw + 14.0f, y + 6.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), "Session over", kPcUiBold);
        char line[96];
        if (lr.format == kPcHubFormatShowoff)   // round OM1a's result, shown (round OL1b)
            snprintf(line, sizeof line, "%s  -  Showoff: %s", lr.track.title, lr.matchResult == kPcHubMatchDraw
                     ? "a draw" : lr.winnerSlot >= 0 ? "a win" : "over");
        else
            snprintf(line, sizeof line, "%s  -  %s", lr.track.title, PcHubEventName(event));
        PcUiText(x + w, y + 6.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
        y += 48.0f;
        int win = -1;
        for (int i = 0; i < lr.count; i++)
            if (lr.riders[i].place == 1)
                win = i;
        const bool compare = gCompareRace == lr.raceId;    // round HL (fork issue #18)
        for (int p = 1; p <= kPcHubSlots; p++)
            for (int i = 0; i < lr.count; i++) {
                const PcHubStanding& s = lr.riders[i];
                if (s.place != p)
                    continue;
                PcUiRect row = {x - 8.0f, y, w + 16.0f, 40.0f};
                if (s.you)
                    PcUiBox(row, PcUiAlpha(0x40226AFFu, in), PcUiAlpha(0x10226AFFu, in), false, 0.0f,
                            PcUiAlpha(kPcUiOrange, in), 2.0f);
                char pl[8];
                snprintf(pl, sizeof pl, "%d", s.place);
                if (ride)
                    snprintf(pl, sizeof pl, "-");     // round OF2: no places
                PcUiText(x + 14.0f, y + 4.0f, 30.0f, PcUiAlpha(kPcUiWhite, in), pl, kPcUiAlignCentre | kPcUiBold);
                PcUiRect bar = {x + 34.0f, y + 8.0f, 5.0f, 24.0f};
                PcUiBox(bar, PcHubUiSlotColour(s.slot, in), PcHubUiSlotColour(s.slot, in), false, 0.0f, 0, 0.0f);
                float nw = PcUiText(x + 50.0f, y + 7.0f, 23.0f, PcUiAlpha(kPcUiWhite, in),
                                    s.id < 0 ? "AI rider" : s.name,
                                    kPcUiBold);
                PcUiText(x + 50.0f + nw + 10.0f, y + 10.0f, 18.0f, PcUiAlpha(kPcUiMuted, in),
                         PcHubCharacterName(s.character), 0);
                float bx = x + w - 120.0f;
                if (s.autoRode)
                    PcHubUiBadge(bx - 70.0f, y + 20.0f, "AUTO", 0xFFFF8CB1u, 0xFF330F1Au, in);
                else if (s.id < 0)
                    PcHubUiBadge(bx - 50.0f, y + 20.0f, "AI", 0xFFF2E6CFu, 0xFF50350Bu, in);
                // round HL (fork issue #18): each rider's score or time in white; compared, the gaps to the leader
                // (today's view before the round), the riders behind the leader in red
                char tm[24];
                const bool behind = compare && win >= 0 && i != win;
                if (ride)
                    tm[0] = 0;                  // round OF2: a Free Ride rider has no score or time
                else if (s.score >= 0 && (PcHubEventTrick(event) || lr.format != kPcHubFormatNone))
                    snprintf(tm, sizeof tm, behind ? "%s-%d pts" : "%s%d pts", !s.finished ? "DNF  " : "",
                             behind ? lr.riders[win].score - s.score : s.score);   // round OL1b
                else if (!s.finished || s.timeMs < 0)
                    snprintf(tm, sizeof tm, "DNF");
                else if (!behind || lr.riders[win].timeMs < 0)
                    snprintf(tm, sizeof tm, "%d:%02d.%02d", s.timeMs / 60000, s.timeMs / 1000 % 60,
                             s.timeMs / 10 % 100);
                else {
                    int gap = s.timeMs - lr.riders[win].timeMs;
                    snprintf(tm, sizeof tm, "+%d.%02d", gap / 1000, gap / 10 % 100);
                }
                PcUiText(x + w, y + 7.0f, 23.0f, PcUiAlpha(behind ? kPcUiRed : kPcUiWhite, in), tm,
                         kPcUiAlignRight | kPcUiBold);
                y += 44.0f;
            }
        float tx = x;                               // the toggle's place on the card's foot
        if (!quickAfter())
            tx += 300.0f + 12.0f;                   // (after Back to the lobby)
        if (!ride && win >= 0)
            compareButton(lr, tx, r.y + r.h - 22.0f - 54.0f, in);
        if (quickAfter())
            return;
        // round HL2: the next match as the lobby has it (the event and its format too), and the way back to the lobby
        const PcHubLobby& l = PcHubGetLobby();
        const PcHubTrack& t = l.settings.track;
        int next = PcHubTrackEvent(t);
        y = r.y + r.h - 22.0f - 54.0f - 40.0f;
        if (PcHubEventTrick(next))
            snprintf(line, sizeof line, "Next: %s  -  %s  -  %s", t.title, PcHubEventName(next),
                     PcHubFormatName(l.settings.rules.format));
        else
            snprintf(line, sizeof line, "Next: %s  -  %s", t.title, PcHubEventName(next));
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
        return PcHubEventTrick(PcHubTrackEvent(lr.track)) || lr.format != kPcHubFormatNone ? "Show scores"
                                                                                          : "Show times";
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
        PcHubAssign(m, count);                      // the live assignment: who would ride whom right now
        float x = r.x + 20.0f, y = r.y + 16.0f, w = r.w - 40.0f;
        float rowH = 80.0f, panelH = kRosterH;
        PcUiRect pr = {r.x, r.y, r.w, panelH};
        PcUiPanel(pr, in);
        char line[96];
        PcUiText(x, y, 28.0f, PcUiAlpha(kPcUiWhite, in), "Riders", kPcUiBold);
        bool showoff = !quick && l.settings.rules.format == kPcHubFormatShowoff;   // round OL1b: a 1v1's two
        snprintf(line, sizeof line, "%d of %d", count, showoff ? (int)kPcHubShowoffRiders : (int)kPcHubSlots);
        PcUiText(x + w, y + 6.0f, 21.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
        y += 46.0f;
        bool h = host();
        mFocusRow = -1;
        for (int i = 0; i < kPcHubSlots; i++) {
            PcUiRect row = {x - 6.0f, y, w + 12.0f, rowH};
            char id[8];
            snprintf(id, sizeof id, "m%d", i);
            if (i < count) {
                const PcHubMember& p = m[i];
                const char* help = p.you ? "You." : h ? "Select to remove them from the lobby." : "";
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
                PcHubUiLevel(shown.x + 36.0f, shown.y + 0.5f * rowH, 17.0f, p.level, in);
                float nx = shown.x + 66.0f;
                float nw = PcUiText(nx, shown.y + 10.0f, 27.0f, PcUiAlpha(kPcUiWhite, in), p.name, kPcUiBold);
                if (p.host)
                    PcHubUiBadge(nx + nw + 10.0f, shown.y + 10.0f + 15.0f, "HOST", 0xFF3DC2FFu, 0xFF14334Au, in);
                if (quick) {
                    snprintf(line, sizeof line, "%s", p.again ? "Votes to race again" : "Deciding");
                } else {                            // round H7: the rider alone (Ready / Waiting is on the right)
                    snprintf(line, sizeof line, "%s", PcHubCharacterName(p.assigned));
                }
                PcUiText(nx, shown.y + 44.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
                bool ok = p.ready;
                if (quick)
                    ok = p.again;
                const char* em = quick ? (ok ? "Again" : "Deciding") : ok ? "Ready" : "Waiting";
                PcUiText(shown.x + shown.w - 16.0f, shown.y + 24.0f, 26.0f, PcUiAlpha(ok ? kPcUiLime : kPcUiSoft, in),
                         em, kPcUiAlignRight | kPcUiBold);
                if (st.activated && !p.you && h && !quick) {
                    mDialog = kDlgKick;
                    mKick = p.id;
                    snprintf(mKickName, sizeof mKickName, "%s", p.name);
                    sound(cUISoundInterface::kMenuSelect);
                }
            } else if (showoff && i >= kPcHubShowoffRiders) {
                PcUiText(row.x + 66.0f, row.y + 24.0f, 22.0f, PcUiAlpha(0x60F5D678u, in),
                         i == kPcHubShowoffRiders ? "Showoff is a 1v1" : "", 0);    // the slots a 1v1 does not use
            } else {
                PcUiRect shown = row;
                PcUiBox(shown, 0, 0, false, 0.0f, PcUiAlpha(0x30F5D678u, in), 2.0f);
                PcUiText(shown.x + 36.0f, shown.y + 22.0f, 30.0f, PcUiAlpha(0x80F5D678u, in), "+",
                         kPcUiAlignCentre | kPcUiBold);
                PcUiText(shown.x + 66.0f, shown.y + 10.0f, 27.0f, PcUiAlpha(kPcUiSoft, in), "Open slot", kPcUiBold);
                PcUiText(shown.x + 66.0f, shown.y + 44.0f, 20.0f, PcUiAlpha(kPcUiMuted, in),
                         l.settings.emptySlots || PcHubTrackEvent(l.settings.track) != kPcHubEventRace
                             ? "Stays empty" : "AI rider at the start", 0);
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
        if (rejoin) {
            if (mRejoinShown != PcHubGetMe().activeRace) {
                mRejoinShown = PcHubGetMe().activeRace;
                HostLog("hub", "ui: lobby: Rejoin Race shown (race %d is still on)", mRejoinShown);
            }
            st = PcHubUiButton("cta", b, "Rejoin race", kPcUiDefault,
                               "Your race is still on and AUTO rides for you: it loads, catches up, and you take "
                               "over.", true, in);
            if (st.activated && !mRejoinReq) {
                mRejoinReq = PcHubRejoin();
                sound(cUISoundInterface::kMenuSelect);
                HostLog("hub", "ui: lobby: rejoin race %d: request %d", PcHubGetMe().activeRace, mRejoinReq);
            }
        } else if (quick) {
            const PcHubVote& v = PcHubGetVote();
            char clock[16];
            Clock(clock, sizeof clock, v.leftMs);
            snprintf(line, sizeof line, "Race again  (%d of %d, needs %d, %s)", v.yes, v.voters, v.needed, clock);
            st = PcHubUiButton("cta", b, line, kPcUiDefault | (v.open ? 0 : kPcUiDisabled),
                               v.mine ? "Your vote is in. Select takes it back." : "Same riders, a new track.", !v.mine,
                               in);
            if (st.activated)
                PcHubRaceAgain(!v.mine);
        } else if (you && !you->ready) {
            st = PcHubUiButton("cta", b, "Ready", kPcUiDefault, "Tell the host you are set to race.",
                               true, in);
            if (st.activated)
                toggleReady();
        } else if (h) {
            bool pair = !showoff || l.count == kPcHubShowoffRiders;
            bool canStart = allReady() && l.state == kPcHubLobbyOpen && pair;
            if (!pair)
                snprintf(line, sizeof line, "Start  (Showoff needs 2 riders)");
            else if (wait)
                snprintf(line, sizeof line, "Start race  (waiting for %s)", wait->name);
            else
                snprintf(line, sizeof line, "Start race");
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
        } else {
            if (l.state == kPcHubLobbyStarting)
                snprintf(line, sizeof line, "Starting...");
            else if (wait)
                snprintf(line, sizeof line, "Unready  (waiting for %s)", wait->name);
            else
                snprintf(line, sizeof line, "Unready  (the host starts soon)");
            st = PcHubUiButton("cta", b, line, kPcUiDefault, "Select again to unready.", false, in);
            if (st.activated)
                toggleReady();
        }
    }

    void openSheet()
    {
        if (!host() || quickAfter())
            return;
        mSheet = kSheetTracks;
        setView(kViewLobby, "change track");
        const PcHubTrack& t = PcHubGetLobby().settings.track;
        mSheetTab = t.pack < 0 ? 0 : t.pack + 1;
        mSheetEvent = t.pack < 0 ? PcHubTrackEvent(t) : kPcHubEventRace;   // round OL1b: the event's tracks
        PcPacksScan();
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: lobby: the track sheet");
    }

    int tabCount(int tab) const
    {
        return tab == 0 ? Ssx3Count(mSheetEvent) : PcPacksCount(tab - 1);
    }

    const char* tabName(int tab) const
    {
        return tab == 0 ? "SSX 3" : PcPacksName(tab - 1);
    }

    const char* trackTitle(int tab, int i) const
    {
        if (tab == 0)
            return PcHubLocationName(Ssx3Location(mSheetEvent, i));
        const PcPackTrack* t = PcPacksTrack(tab - 1, i);
        return t ? t->title : "";
    }

    /**
     * Whether track @p i of tab @p tab can be picked. Round HL2: a Track Packs track cannot yet: the race descriptor
     * has no imported-track key (the service would race SSX 3's location 0, Snow Jam, under its name), so the
     * service refuses it too (tools/online/hub_stub.py `track_problem`).
     */
    bool trackRaces(int tab, int i) const
    {
        (void)i;
        return tab == 0;
    }

    /**
     * Applies track @p i of tab @p tab with mode @p mode. Round OL1b: an SSX 3 track's event is its course's; a new
     * event takes its own default rules (the format kept where it can: Showoff only with two riders or fewer).
     */
    void pick(int tab, int i, int mode)
    {
        PcHubLobbySettings s = PcHubGetLobby().settings;
        int before = PcHubTrackEvent(s.track);
        memset(&s.track, 0, sizeof s.track);
        s.track.pack = tab - 1;
        s.track.mode = mode;
        snprintf(s.track.title, sizeof s.track.title, "%s", trackTitle(tab, i));
        if (tab == 0)
            s.track.location = Ssx3Location(mSheetEvent, i);
        else
            snprintf(s.track.engine, sizeof s.track.engine, "%s", PcPacksTrack(tab - 1, i)->engine);
        int event = PcHubTrackEvent(s.track);
        if (event != before) {
            int format = s.rules.format == kPcHubFormatShowoff && PcHubGetLobby().count <= kPcHubShowoffRiders
                             ? kPcHubFormatShowoff : kPcHubFormatJam;
            PcHubRulesDefault(&s.rules, event, format);
        }
        PcHubRulesFit(&s.rules, event, s.track.location);
        PcHubLobbySetSettings(s);
        PcHubSetLobbyChoices(s);
        char toast[96];                 // round HL2: the event with the track ("Much-2-Much  -  Big Air")
        snprintf(toast, sizeof toast, "%s  -  %s", s.track.title, PcHubEventName(event));
        PcUiToast(toast, kPcUiToneInfo);
        char lines[160];
        PcHubRulesLines(s.rules, event, lines, sizeof lines);
        HostLog("hub", "ui: lobby: track %s, %s; rules: %s", s.track.title, PcHubEventName(event), lines);
    }

    /**
     * Round OL1b: SSX 3's tracks of event @p event (the race locations, the trick events', Free Ride's). Round EV:
     * the races' include the backcountry (14-16), and the backcountry Jam's are 14-16.
     */
    static int Ssx3Count(int event)
    {
        return event == kPcHubEventRace ? kSsx3RaceCount : event == kPcHubEventFreeRide ? PcHubFreeRideCount() : 3;
    }
    static int Ssx3Location(int event, int i)
    {
        if (event == kPcHubEventFreeRide)
            return PcHubFreeRideLocation(i);
        return event == kPcHubEventRace ? kSsx3Races[i] : event == kPcHubEventSlopestyle ? 5 + i
               : event == kPcHubEventBigAir ? 8 + i : event == kPcHubEventBackcountryJam ? 14 + i : 11 + i;
    }
    /**
     * The pack mode an SSX 3 event's track carries (PcHubTrack::mode). Round EV: on the backcountry (14-16) it names
     * the event: Race, Free Ride, or the backcountry Jam (kPcModeFreestyle; pc/hub/hubrules.cpp PcHubTrackEvent).
     */
    static int Ssx3Mode(int event)
    {
        return event == kPcHubEventFreeRide ? kPcModeFreeRide : event == kPcHubEventBigAir ? kPcModeBigAir
               : event == kPcHubEventRace ? kPcModeRace : kPcModeFreestyle;
    }

    /** The track sheet over the lobby (its own layer). */
    void sheet(float in)
    {
        PcUiPushLayer("tracks");
        float w = PcUiWidth(), sw = w < 1600.0f ? 1180.0f : 1400.0f;
        PcUiRect dim = {0.0f, 0.0f, w, 1080.0f};
        PcUiBox(dim, 0xD00A0703u, 0xD00A0703u, false, 0.0f, 0, 0.0f);
        PcUiRect r = {0.5f * (w - sw), 150.0f + (1.0f - in) * 60.0f, sw, 760.0f};
        PcUiPanel(r, in);
        float x = r.x + 30.0f, y = r.y + 24.0f;
        PcUiText(x, y, 36.0f, PcUiAlpha(kPcUiWhite, in), mSheet == kSheetTracks ? "Change track" : "Mode", 0);
        // the tabs
        int tabs = 1 + kPcPackCount;
        float tx = x + 360.0f;
        tx += PcUiGlyph(tx, y + 20.0f, 36.0f, kPcUiTabPrev, in) + 14.0f;
        for (int t = 0; t < tabs; t++) {
            float tw = PcUiTextWidth(26.0f, tabName(t));
            PcUiRect hit = {tx - 6.0f, y - 4.0f, tw + 12.0f, 48.0f};
            if (PcUiClicked(hit) && mSheet == kSheetTracks && t != mSheetTab)
                mSheetTab = t, mSheetTrack = 0;
            PcUiText(tx, y + 6.0f, 26.0f, PcUiAlpha(t == mSheetTab ? kPcUiWhite : kPcUiMuted, in), tabName(t),
                     kPcUiBold);
            if (t == mSheetTab) {
                PcUiRect line = {tx, y + 40.0f, tw, 4.0f};
                PcUiBox(line, kPcUiOrange, kPcUiOrange, false, 0.0f, 0, 0.0f);
            }
            tx += tw + 24.0f;
        }
        PcUiGlyph(tx - 8.0f, y + 20.0f, 36.0f, kPcUiTabNext, in);
        y += 76.0f;
        if (mSheet == kSheetTracks && mSheetTab == 0) {
            // round OL1b: SSX 3's events, one chip each: the focused chip's tracks show below (the event is the
            // course's: a trick event's format, the heats and the rest are the Rules sheet's)
            float cx = x;
            for (int e = 0; e < kPcHubEventCount; e++) {
                char id[8];
                snprintf(id, sizeof id, "ev%d", e);
                float cw = PcUiTextWidth(24.0f, PcHubEventName(e)) + 40.0f;
                PcUiRect chip = {cx, y, cw, 48.0f};
                PcUiItemState st = PcUiItem(id, chip, e == mSheetEvent && PcHubTrackEvent(
                                                PcHubGetLobby().settings.track) == e ? kPcUiDefault : 0,
                                            e == kPcHubEventFreeRide ? "Free Ride: explore the mountain together."
                                            : e == kPcHubEventRace   ? "Races: first to the bottom."
                                            : e == kPcHubEventBackcountryJam
                                                ? "Tricks down a backcountry run, 5 minutes: Jam (2-6 riders) or "
                                                  "Showoff (1v1). Backcountry races are under Race."
                                                : "A trick event: Jam (2-6 riders) or Showoff (1v1).");
                // round HL2: a chip shows its event's tracks when chosen (a click, Cross) or reached by the pad or
                // the keys, never when the pointer only passes over it on its way to a tile (a pass over Big Air
                // swapped the tiles under the pointer: the user's "race" on Much-2-Much was Big Air's third tile)
                if ((st.activated || (st.focused && PcUiFocusMoved())) && e != mSheetEvent) {
                    mSheetEvent = e, mSheetTrack = 0;
                    sound(cUISoundInterface::kMenuNavHorizontal);
                }
                bool on = e == mSheetEvent;
                PcUiBox(chip, PcUiAlpha(on ? 0x40226AFFu : 0x10FFFFFFu, in),
                        PcUiAlpha(on ? 0x20226AFFu : 0x10FFFFFFu, in), false, -12.0f,
                        PcUiAlpha(on ? kPcUiOrange : 0x30F5D678u, in), 2.0f);
                PcUiFocusBox(chip, st.focus * in, st.shine, false);
                PcUiText(chip.x + 20.0f, chip.y + 11.0f, 24.0f, PcUiAlpha(on ? kPcUiWhite : kPcUiSoft, in),
                         PcHubEventName(e), kPcUiBold);
                cx += cw + 12.0f;
            }
            y += 66.0f;
        }
        if (mSheet == kSheetTracks) {
            int n = tabCount(mSheetTab);
            if (n == 0)
                PcUiText(x, y + 20.0f, 26.0f, PcUiAlpha(kPcUiMuted, in), "No tracks in this pack yet.", 0);
            const float tile = mSheetTab == 0 ? 200.0f : 250.0f, gap = 20.0f;
            int perRow = (int)((sw - 60.0f + gap) / (tile + gap));
            const PcHubTrack& cur = PcHubGetLobby().settings.track;
            for (int i = 0; i < n && i < 2 * perRow; i++) {
                PcUiRect tr = {x + (i % perRow) * (tile + gap), y + (i / perRow) * (tile + 70.0f + gap), tile,
                               tile + 70.0f};
                char id[12];
                snprintf(id, sizeof id, "t%d", i);
                bool races = trackRaces(mSheetTab, i);
                bool here = (mSheetTab == 0 && cur.pack < 0 && cur.location == Ssx3Location(mSheetEvent, i)
                             && PcHubTrackEvent(cur) == mSheetEvent)       // round EV: the backcountry's 3 events
                            || (mSheetTab > 0 && cur.pack == mSheetTab - 1
                                && !strcmp(cur.engine, PcPacksTrack(mSheetTab - 1, i)->engine));
                PcUiItemState st = PcUiItem(id, tr, (races ? 0 : kPcUiDisabled) | (here ? kPcUiDefault : 0),
                                            races ? "Everyone has it (track checks come later)."
                                                  : "Track Packs tracks can't be raced online yet.");
                PcUiRect shown = {tr.x, tr.y - 6.0f * st.focus, tr.w, tr.h};
                PcUiPanel(shown, in * (races ? 1.0f : 0.5f));
                PcUiFocusBox(shown, st.focus * in, st.shine, !races);
                PcUiRect pic = {shown.x + 10.0f, shown.y + 10.0f, tile - 20.0f, tile - 20.0f};
                float uv[4];
                if (mSheetTab == 0 && PcUiCoursePicture(Ssx3Location(mSheetEvent, i), uv))
                    PcUiImage(pic, uv, PcUiAlpha(kPcUiWhite, in * (races ? 1.0f : 0.5f)), 0.0f, false);
                else
                    PcUiBox(pic, PcUiAlpha(0xFFB0805Au, in), PcUiAlpha(0xFF50301Au, in), true, 0.0f,
                            PcUiAlpha(0xFFFEFBF4u, in), 3.0f);
                PcUiText(shown.x + 14.0f, shown.y + tile - 4.0f, 24.0f, PcUiAlpha(kPcUiWhite, in),
                         trackTitle(mSheetTab, i), kPcUiBold);
                char cap[48];           // round HL2: an SSX 3 tile names its event ("Big Air", "Big Air  -  Now")
                snprintf(cap, sizeof cap, "%s%s", mSheetTab == 0 ? PcHubEventName(mSheetEvent) : "",
                         here ? (mSheetTab == 0 ? "  -  Now" : "Now") : mSheetTab == 0 ? "" : "Everyone has it");
                PcUiText(shown.x + 14.0f, shown.y + tile + 28.0f, 18.0f,
                         PcUiAlpha(races ? kPcUiLime : kPcUiRed, in), races ? cap : "Not online yet", kPcUiBold);
                if (st.activated && mSheetTab == 0) {     // round OL1b: SSX 3's event is the course's: no mode step
                    pick(0, i, Ssx3Mode(mSheetEvent));
                    mSheet = kSheetClosed;
                    sound(cUISoundInterface::kMenuSelect);
                } else if (st.activated) {
                    mSheetTrack = i;
                    mSheet = kSheetModes;
                    sound(cUISoundInterface::kMenuSelect);
                    PcUiFocus("md0");
                }
                if (st.refused)
                    sound(cUISoundInterface::kMenuError);
            }
        } else {
            PcUiText(x, y, 28.0f, PcUiAlpha(kPcUiWhite, in), trackTitle(mSheetTab, mSheetTrack), kPcUiBold);
            y += 54.0f;
            static const int kModes[] = {kPcModeRace};
            for (int k = 0; k < 1; k++) {
                char id[8];
                snprintf(id, sizeof id, "md%d", k);
                PcUiRect b = {x, y + k * 74.0f, 420.0f, 64.0f};
                PcUiItemState st = PcHubUiButton(id, b, PcPacksModeName(kModes[k]), kPcUiDefault,
                                                 "Race: six riders, first to the bottom.", false, in);
                if (st.activated) {
                    pick(mSheetTab, mSheetTrack, kModes[k]);
                    mSheet = kSheetClosed;
                    sound(cUISoundInterface::kMenuSelect);
                }
            }
            PcUiTextWrap(x, y + 90.0f, sw - 60.0f, 21.0f, PcUiAlpha(kPcUiMuted, in),
                         "Online races only for now; other modes come later.", 0);
        }
        if (PcUiTake(kPcUiBack)) {
            mSheet = mSheet == kSheetModes ? kSheetTracks : kSheetClosed;
            sound(cUISoundInterface::kMenuCancel);
        }
        if (mSheet == kSheetTracks) {
            if (PcUiTake(kPcUiTabPrev))
                mSheetTab = (mSheetTab + 1 + kPcPackCount - 1) % (1 + kPcPackCount), mSheetTrack = 0;
            if (PcUiTake(kPcUiTabNext))
                mSheetTab = (mSheetTab + 1) % (1 + kPcPackCount), mSheetTrack = 0;
        }
        PcUiPopLayer();
    }

    /** Round OL1b: opens the rules sheet on the lobby's rules (the host only; not after a quick match). */
    void openRules()
    {
        if (!host() || quickAfter() || PcHubGetLobby().state != kPcHubLobbyOpen)
            return;
        const PcHubLobbySettings& s = PcHubGetLobby().settings;
        mRules = s.rules;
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
     * only the rows of the course's event: a race's heats, how they add up and contact; a trick event's format, heats,
     * how they add up and contact; Free Ride's location, start point, timer and finish zones. Each change goes to the
     * service at once (lobby.updated shows it on every member's race card). Showoff is refused while the lobby holds
     * more than two riders.
     */
    void rulesSheet(const PcUiRect& safe)
    {
        const PcHubLobby& l = PcHubGetLobby();
        const PcHubTrack& t = l.settings.track;
        int event = PcHubTrackEvent(t);
        float in = PcUiAppear("rules", 220.0f);
        float ease = 1.0f - (1.0f - in) * (1.0f - in) * (1.0f - in);
        float w = kRulesW, x = safe.x + safe.w - w + (1.0f - ease) * (w + 80.0f);
        PcUiRect r = {x, 150.0f, w, (float)1080 - 128.0f - 150.0f};
        PcUiPushLayer("rules");
        PcUiShadow(r, 0x60000000u, 0.0f, 30.0f);
        PcUiBox(r, 0xF8604610u, 0xFA30200Eu, true, -20.0f, 0x52F5D678u, 2.0f);
        PcUiText(x + 34.0f, r.y + 30.0f, 40.0f, kPcUiWhite, "Rules", 0);
        char sub[96];
        snprintf(sub, sizeof sub, "%s  -  %s. Every rider sees these on the race card.", PcHubEventName(event),
                 t.title[0] ? t.title : PcHubLocationName(t.location));
        PcUiTextWrap(x + 34.0f, r.y + 82.0f, w - 68.0f, 23.0f, kPcUiMuted, sub, 0);
        enum { kRowFormat, kRowHeats, kRowScore, kRowContact, kRowPlace, kRowStart, kRowTimer, kRowFinish };
        int rows[6], n = 0;
        if (event == kPcHubEventFreeRide) {
            rows[n++] = kRowPlace, rows[n++] = kRowStart, rows[n++] = kRowTimer, rows[n++] = kRowFinish;
        } else {
            if (PcHubEventTrick(event))
                rows[n++] = kRowFormat;
            rows[n++] = kRowHeats;
            if (mRules.heats > 1)       // hidden, not greyed, when it does not apply (main's rule)
                rows[n++] = kRowScore;
            rows[n++] = kRowContact;
        }
        float y = r.y + 140.0f;
        char value[48];
        for (int k = 0; k < n; k++) {
            const char* label = "";
            const char* help = "";
            switch (rows[k]) {
            case kRowFormat:
                label = "Format";
                snprintf(value, sizeof value, "%s", PcHubFormatName(mRules.format));
                help = mRules.format == kPcHubFormatShowoff     // round UX2: plain English (HUB.md 28.5)
                           ? (event == kPcHubEventBackcountryJam    // round EV: 5 minutes, no checkpoints
                                  ? "Showoff: two riders, 5 minutes to the bottom; the best score wins. Contact is on."
                                  : "Showoff: two riders on one shared clock, with checkpoints and pickups. Contact "
                                    "is on.")
                           : "Jam: 2 to 6 riders, each on their own clock with their own pickups. Riders are ghosts.";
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
                help = mRules.finish ? "A finish line ends that rider's run; the session ends when all are in."
                                     : "Finish lines are ignored: ride where you like.";
                break;
            }
            char id[8];
            snprintf(id, sizeof id, "ru%d", rows[k]);
            PcUiRect row = {x + 34.0f, y, w - 68.0f, 70.0f};
            bool fixed = rows[k] == kRowPlace && PcHubFreeRideCount() < 2;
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
            case kRowFormat:
                if (mRules.format != kPcHubFormatShowoff && l.count > kPcHubShowoffRiders) {
                    char why[80];
                    snprintf(why, sizeof why, "Showoff is a 1v1: the lobby has %d riders.", l.count);
                    PcUiToast(why, kPcUiToneBad);
                    sound(cUISoundInterface::kMenuError);
                    continue;
                }
                mRules.format = mRules.format == kPcHubFormatShowoff ? kPcHubFormatJam : kPcHubFormatShowoff;
                mRules.contact = mRules.format == kPcHubFormatShowoff ? 1 : 0;   // the format's default (D7)
                break;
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
            case kRowPlace: {
                int i = 0;
                while (i < PcHubFreeRideCount() && PcHubFreeRideLocation(i) != t.location)
                    i++;
                i = (i + PcHubFreeRideCount() + flip) % PcHubFreeRideCount();
                mSheetEvent = kPcHubEventFreeRide;
                pick(0, i, kPcModeFreeRide);
                mRules.start = 0;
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
        PcHubAssign(m, count);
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
        bool quick = quickAfter();
        followLastRace();               // round HL2: a new match's results open the Last match view
        bool last = showLast();
        gCompareShown = false;          // (lastRace sets it: the results' toggle drawn)
        PcUiRect safe = PcUiSafe();
        bool narrow = PcUiWidth() < 1600.0f;
        float rosterW = narrow ? 560.0f : 600.0f, cardW = narrow ? 640.0f : 720.0f;
        PcUiRect card = {safe.x + (1.0f - in) * -60.0f, 186.0f, cardW, last ? 470.0f : 420.0f};
        PcUiRect still = {safe.x, card.y, cardW, card.h}, rostAll = {safe.x + safe.w - rosterW, 150.0f, rosterW,
                                                                     kRosterH + 16.0f + 76.0f};
        // first: the title plate and the code chip cover the tags behind them too
        scene(safe, rosterW, cardW, still, rostAll, narrow, in);
        PcHubUiPlate(quick ? "Quick Match" : "Lobby", in);
        if (!quick)
            codeChip(in);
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
        if (!mDialog && !mSheet && PcHubTestOpen("gaps"))      // round HL (fork issue #18): the results' two views
            setCompare(PcHubGetLastRace(), true, "SSX3_HUB_TEST");
        if (!mDialog && !mSheet && PcHubTestOpen("times"))
            setCompare(PcHubGetLastRace(), false, "SSX3_HUB_TEST");
        if (mSheet == kSheetRules)
            rulesSheet(safe);
        else if (mSheet)
            sheet(in);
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
            static const char* const kB[] = {"Keep racing", "End match"};    // round OL1b: the host's End match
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
            PcUiToast("The host ended the match.", kPcUiToneInfo);  // round OL1b: no error: back in the lobby
            HostLog("hub", "ui: lobby: back after the host ended the match (%s)", why);
        } else if (kind) {
            PcHubRaceFailureText(kind, why, true, mGoneTitle, sizeof mGoneTitle, mGoneBody, sizeof mGoneBody);
            mDialog = kDlgFail;
            mSheet = kSheetClosed;
            sound(cUISoundInterface::kMenuError);
            HostLog("hub", "ui: dialog: %s: %s", mGoneTitle, mGoneBody);
        }
        // the screen's own actions
        if (!mDialog && !mSheet) {
            if (PcUiTake(kPcUiView)) {     // round HL2: the lobby <-> the last match
                if (twoViews()) {
                    setView(mView == kViewLast ? kViewLobby : kViewLast, "Select");
                    sound(cUISoundInterface::kMenuNavHorizontal);
                } else {
                    sound(cUISoundInterface::kMenuError);
                }
            }
            if (PcUiTake(kPcUiAlt)) {
                if (quick)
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
                if (quick) {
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
        if (mSheet == kSheetRules) {    // (left / right change a row: the d-pad has no prompt; Match options' way)
            actions[n] = kPcUiBack, labels[n++] = "Done";
        } else if (mSheet) {
            actions[n] = kPcUiBack, labels[n++] = mSheet == kSheetModes ? "Tracks" : "Close";
        } else if (quick) {
            actions[n] = kPcUiAlt, labels[n++] = PcHubGetVote().mine ? "Take back" : "Race again";
            if (gCompareShown)          // round HL: the results' toggle
                actions[n] = kPcUiOption, labels[n++] = compareLabel(PcHubGetLastRace());
            actions[n] = kPcUiBack, labels[n++] = "Hub";
        } else {
            actions[n] = kPcUiAlt, labels[n++] = you && you->ready ? "Unready" : "Ready";
            if (gCompareShown)          // round HL: the results' toggle (the last match's view)
                actions[n] = kPcUiOption, labels[n++] = compareLabel(PcHubGetLastRace());
            else if (host())
                actions[n] = kPcUiOption, labels[n++] = "Change track";
            if (twoViews())             // round HL2: the other view
                actions[n] = kPcUiView, labels[n++] = mView == kViewLast ? "Lobby" : "Last match";
            actions[n] = kPcUiBack, labels[n++] = "Leave lobby";
        }
        const char* help = PcUiHelp();
        if (!help[0])
            help = host() ? "You host this lobby. Start needs every rider ready."
                          : "The host picks the track and starts the race.";
        PcUiPromptBar(help, actions, labels, n);
    }

    int mSheet, mSheetTab, mSheetTrack;
    int mSheetEvent;                ///< round OL1b: the track sheet's SSX 3 event (PcHubEventKind)
    PcHubRules mRules;              ///< round OL1b: the rules sheet's rules (sent at each change)
    int mDialog;
    int mKick;
    char mKickName[kPcHubNameMax];
    char mGoneTitle[48];
    char mGoneBody[320];            ///< the lobby gone (or round H6: a hand-off failure) popup
    int mReadyReq, mStartReq;
    int mRejoinReq;                 ///< round H6: the Rejoin Race request under way
    int mRejoinShown;               ///< round H6: the race whose Rejoin Race button was last logged as shown
    int mFocusRow;                  ///< round H4C: the roster row in focus (its member's slot), -1 for none
    int mView;                      ///< round HL2: kViewLobby or kViewLast (a private lobby after a match)
};

// ======== Match found ========

struct cPCHubFoundUi : public cPCHubUiScreen {
    explicit cPCHubFoundUi(cUIEngine* engine)
        : cPCHubUiScreen(engine, "match found"), mReady(false), mFail(false), mFailKind(0)
    {
        mFailBody[0] = mFailTitle[0] = 0;
    }

  private:
    void opened()
    {
        const PcHubMatch& m = PcHubGetMatch();
        HostLog("hub", "ui: match found: %s, %d riders, server %s", m.track.title, m.count, m.server);
    }

    void onHubEvent(const PcHubEvent& ev)
    {
        if (ev.type == kPcHubRaceReady) {
            mReady = true;
            sound(cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: race ready: race %d, slot %d, server %s (the hand-off to pc/net: round H2)",
                    PcHubGetRace().raceId, PcHubGetRace().slot, PcHubGetRace().server);
        }
        const PcHubLastRace& lr = PcHubGetLastRace();
        if (ev.type == kPcHubResultsChanged && !mReady && !mFail && lr.raceId == PcHubGetMatch().id
            && lr.outcome != kPcHubRaceFinished) {
            // round H6: the race ended before its race.ready (its server never started, or it was called off)
            char why[96];
            snprintf(why, sizeof why, "race %d ended before race.ready", lr.raceId);
            fail(lr.outcome == kPcHubRaceCalledOff ? kPcHubFailCalledOff
                 : lr.outcome == kPcHubRaceEnded ? kPcHubFailEnded : kPcHubFailNotRun, why);   // OL1b: the host's end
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
        PcHubUiPlate(m.fromLobby ? "Lobby" : "Quick Match", in);
        float pw = w < 1600.0f ? 900.0f : 1000.0f;
        if (!mLeaving) {                        // round H4: the line-up's riders either side of the panel
            PcHubMember lm[kPcHubSlots];
            int count = m.count < kPcHubSlots ? m.count : kPcHubSlots;
            memcpy(lm, m.riders, sizeof lm);
            PcHubSceneRider sr[kPcHubSlots];
            char sub[kPcHubSlots][48];
            int n = SceneRiders(lm, count, sr, sub, true);
            PcUiRect safe = PcUiSafe();
            float side = 0.5f * (w - pw) - 24.0f - safe.x, tall = side * 1.5f < 560.0f ? side * 1.5f : 560.0f;
            PcUiRect st[2] = {{safe.x, 930.0f - tall, side, tall}, {w - safe.x - side, 930.0f - tall, side, tall}};
            PcHubScene(sr, n, st, 2, in);
        }
        PcUiRect p = {0.5f * (w - pw), 170.0f + (1.0f - in) * 40.0f, pw, 760.0f};
        PcUiPanel(p, in);
        float x = p.x + 34.0f, y = p.y + 24.0f;
        PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiSmall, in), m.fromLobby ? "PRIVATE LOBBY" : "QUICK MATCH", kPcUiBold);
        PcUiText(x, y + 28.0f, 52.0f, PcUiAlpha(kPcUiWhite, in), "Match found", 0);
        // the track
        float uv[4], art = 150.0f;
        PcUiRect ar = {p.x + p.w - 34.0f - art, y, art, art};
        if (m.track.pack < 0 && PcUiCoursePicture(m.track.location, uv))
            PcUiImage(ar, uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
        char line[96];
        PcUiText(ar.x - 20.0f, y + 6.0f, 32.0f, PcUiAlpha(kPcUiWhite, in), m.track.title, kPcUiAlignRight | kPcUiBold);
        const char* pack = m.track.pack < 0 ? "SSX 3" : PcPacksName(m.track.pack);
        snprintf(line, sizeof line, "%s  -  %s", PcPacksModeName(m.track.mode), pack);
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
            PcUiText(row.x + row.w - 14.0f, row.y + 15.0f, 22.0f, PcUiAlpha(kPcUiMuted, a), line, kPcUiAlignRight);
        }
        y += kPcHubSlots * 62.0f + 6.0f;
        // the countdown, then Race ready
        float cx = p.x + p.w - 34.0f - 40.0f, cy = p.y + p.h - 34.0f - 40.0f;
        int left = m.startsInMs - age();
        if (mReady) {
            PcUiCircle(cx, cy, 40.0f, 0, PcUiAlpha(kPcUiLime, in), 6.0f);
            const PcHubRace& r = PcHubGetRace();
            // round LS: every event's (not "Race ready" in a Jam), and the server's region, not its address
            snprintf(line, sizeof line, "Ready  -  slot %d", r.slot + 1);
            PcUiText(cx - 60.0f, cy - 34.0f, 30.0f, PcUiAlpha(kPcUiLime, in), line, kPcUiAlignRight | kPcUiBold);
            const PcHubStatus& st = PcHubGetStatus();
            snprintf(line, sizeof line, "%s server", st.known && st.region[0] ? st.region : "Online");
            PcUiText(cx - 60.0f, cy + 4.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
        } else {
            // round H7 (HUB.md 22.8): "Loading in N" as one line in one font, right-aligned to the panel's edge,
            // and a thin bar under it that drains with the time left (the ring shrank into the number)
            float q = m.startsInMs > 0 ? (float)(left < 0 ? 0 : left) / m.startsInMs : 0.0f;
            float right = cx + 40.0f;
            snprintf(line, sizeof line, "Loading in %d", left > 0 ? (left + 999) / 1000 : 0);
            float w = PcUiTextWidth(30.0f, line);
            PcUiText(right, cy - 26.0f, 30.0f, PcUiAlpha(kPcUiWhite, in), line, kPcUiAlignRight | kPcUiBold);
            PcUiRect track = {right - w, cy + 16.0f, w, 6.0f}, fill = {right - w, cy + 16.0f, w * q, 6.0f};
            PcUiBox(track, PcUiAlpha(0x33FFFFFFu, in), PcUiAlpha(0x33FFFFFFu, in), false, 3.0f, 0, 0.0f);
            if (q > 0.0f)
                PcUiBox(fill, PcUiAlpha(kPcUiOrange, in), PcUiAlpha(kPcUiOrange, in), false, 3.0f, 0, 0.0f);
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
        PcUiPromptBar(mReady ? "Ready: the race server takes it from here."
                             : "No accept step: the race loads by itself. AUTO rides for anyone not in after 20 s.",
                      actions, labels, 1);
    }

    bool mReady;
    bool mFail;                     ///< round H3: the hand-off's failure popup is up
    int mFailKind;                  ///< round OL1b: its kind (the host's end: not an error's tone)
    char mFailTitle[48];
    char mFailBody[320];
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
