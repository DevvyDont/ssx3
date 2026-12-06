// pc/hub/hubplay.cpp: the online hub on pc/ui: its frame and the Play tab (round UX2; notes/online/UX1.md sections
// 2.2 and 5). Host build only.
//
// One thin front-end state (cPCHubPlay) on the game's state stack, as H1's pages: the FE keeps its backdrop, the
// transitions and the sounds; the state's own screen (Custom Rules, "11my_rules", loaded for the FE's focus and
// transition plumbing) is never drawn: onRender2D builds the pc/ui frame instead (the game's 2D for this state is
// suppressed by the override, no game hook). What it shows, after the prototype:
//   - the frame: the orange "Online" title plate, the tabs Play / Riders / Profile on L1 / R1 (clickable), the ping
//     and name chips at the top right, the prompt bar;
//   - Play: Quick Match (one press: Cross on it, or Square anywhere on the tab, starts the search with the saved
//     options; the tile turns into the running search: the time, the riders found as pips, the AI fill countdown;
//     again cancels), Match options (Circle: a sheet from the right: mode, track pool, region; applied and saved at
//     once, Back closes it), Create lobby and Join lobby (round UX4's lobby; the code on UX3's code sheet), the
//     Online now panel (the service's counts and news), the service's error
//     as a banner with Try again;
//   - Riders and Profile: placeholders until UX3 (Riders opens H1's Riders list); the search stays docked at the
//     top right while browsing them (click: back to Play);
//   - Back (Triangle / Y / Esc): closes the sheet, else Play from the other tabs, else the main menu (a search is
//     cancelled; UX3's dialog will ask first).
// Match found, Create lobby and Join lobby open round UX4's pc/ui screens (pc/hub/hublobby.cpp).
#include <stdio.h>
#include <string.h>
#define HOST 1
#include "hubpage.h"
#include "hubui.h"
#include "fe/fecustom.h"
#include "fe/festate.h"
#include "fe/festatetransition.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"
#include "ui/virtualkey.h"
#include "util/list.h"
#include "../ui/ui.h"
#include "../../host/gfx/prompts.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/settings.h"
#include "../../host/plat/textinput.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
int cUIScreen_getFrameByLabel(cUIScreen* self, int hash) __asm__("cUIScreen_getFrameByLabel__FP9cUIScreeni");
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

/** The page's id: the PS2's online menu (cFECustom::getPrevState(9) builds the main menu offline), as H1's hub. */
const int kPageId = 9;
const char* const kTabs[] = {"Play", "Riders", "Profile"};
enum { kTabPlay, kTabRiders, kTabProfile, kTabCount };
/** The dialog up (PcUiDialog). */
enum { kDlgNone, kDlgLeave, kDlgError, kDlgSignOut };
/** The code sheet's keys: no 0 O 1 I L (codes read aloud cleanly), then Del. */
const char kCodeKeys[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
const int kCodeKeyCount = (int)sizeof kCodeKeys - 1;
const char* const kPools[] = {"Any track", "SSX 3 only", "Track Packs"};
const char* const kPoolHelp[] = {"Any track all six riders have, SSX 3's and the Track Packs'.",
                                 "SSX 3's own tracks only.", "Track Packs tracks only (everyone needs the pack)."};

/** m:ss of @p ms. */
void Clock(char* buf, int size, int ms)
{
    int s = ms < 0 ? 0 : ms / 1000;
    snprintf(buf, size, "%d:%02d", s / 60, s % 60);
}

/** Leaves for @p next as the FE's own accept does (the wipe, "TransitionOut", the push). */
void Go(cUIState* from, cUIState* next)
{
    cFEStateTransition* c = static_cast<cFECustom*>(from->mpEngine->mpCustom)->mpTransitionState;
    if (c)
        c->handleEvent(1, 0);
    if (from->mpScreen) {
        int frame = cUIScreen_getFrameByLabel(from->mpScreen, GetHashValue32("TransitionOut"));
        if (frame != 0xFFFF)
            cUIScreen_playFrame(from->mpScreen, (unsigned short)frame, 1);
    }
    from->mpEngine->mStateStack.push(next);
}

/** The online hub on pc/ui (see the file comment). */
struct cPCHubPlay : public cFEState {
    cPCHubPlay(cUIEngine* engine, int focus)
        : cFEState(engine), mTab(focus == 3 ? kTabRiders : kTabPlay), mSheet(false), mCodeSheet(false),
          mLeaving(false), mLeaveFrame(0), mFrames(0), mCreateReq(0), mJoinReq(0), mStatusReq(0), mDialog(kDlgNone),
          mGrab(-1), mFocused(0), mFocusRank(-1), mSwapRank(-1), mSwapFrame(0)
    {
        mHashName = kPageId;
        mCode[0] = 0;
        mDlgTitle[0] = mDlgBody[0] = 0;
        mShownStatus = kPcHubOk;
        mRejoinReq = 0;
        mRejoinShown = 0;
    }

    virtual void onCreateScreen()
    {
        mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
        if (mpScreen)
            cUIScreen_playFrame(mpScreen, 0, 0);
        PcUiReset();
        int rank, swapped;
        if (PcHubRidersReturn(&rank, &swapped)) {       // back from Change rider or Customize: that pick focused
            mTab = kTabRiders;
            mFocusRank = mFocused = rank;
            mSwapRank = swapped;
        }
        PcHubFlush();
        const PcHubStatus& s = PcHubGetStatus();
        if (!s.known || s.error)
            mStatusReq = PcHubRequestStatus();
        if (!PcHubGetMe().known)
            PcHubRequestMe();
        HostLog("hub", "ui: the hub opens (pc/ui, tab %s)", kTabs[mTab]);
    }

    virtual void onUpdate()
    {
        cFEState::onUpdate();                       // the game's input reaches onInputBegin
        mFrames++;
        if (mLeaving)
            return;
        if (!mDialog && PcHubGetStatus().known)
            statusPopup();          // round H3: a status that changed before this page opened (once per change)
        if (mCodeSheet && !mDialog) {                // the PC keyboard types into the code sheet (plat/textinput)
            sPlatTextEntry entry;
            memset(&entry, 0, sizeof entry);
            entry.up = mpEngine->mStateStack.getTopState() == (void*)this;
            for (const char* k = kCodeKeys; *k; k++) {
                int c = *k, lower = c >= 'A' && c <= 'Z' ? c + 32 : c;
                entry.allowed[c >> 5] |= 1u << (c & 31);
                entry.allowed[lower >> 5] |= 1u << (lower & 31);
            }
            entry.length = entry.cursor = (int)strlen(mCode);
            entry.maxChars = kPcHubCodeLen;
            PlatTextEntryReport(&entry);
        }
        PcHubUpdate();
        PcHubEvent ev;
        while (!mLeaving && PcHubPoll(&ev))
            onHubEvent(ev);
        if (!mLeaving && !PcHubRacing() && PcHubNeedsSignIn()) {
            // round H5: the silent sign-in failed, the service ended the sign-in, or the player signed out
            HostLog("hub", "ui: the hub: not signed in: the sign-in screen");
            go(PcHubNewSignIn(mpEngine));
        }
    }

    virtual void onLoseFocus(cUIState* next)
    {
        PcHubSceneHide();                           // round H4: the next screen shows its own scene, or none
        cFEState::onLoseFocus(next);
    }

    /** The game's input as pc/ui's actions (the FE's own mapping: Cross next, Triangle previous ...). */
    virtual bool onInputBegin(cUIInput* input)
    {
        if (!input || mLeaving)
            return true;
        if (mCodeSheet && !mDialog && input->getKeyReady())
            typed(input->getAsciiKey(), input->getVKey());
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
        return true;                                // the screen's widgets never see it
    }

    /**
     * The screen's backdrop only (the sky "bg" and the ice-mountain art, as the FE's menus show them, with the host's
     * wide-picture rules), none of its widgets; then the pc/ui frame over it.
     */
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
        build();
    }

  private:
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
        PcUiCostReport("the hub leaves");
        Go(this, next);
    }

    void leave()
    {
        if (PcHubGetQueue().state == kPcHubQueueSearching)
            PcHubQueueCancel();
        HostLog("hub", "ui: back to the main menu");
        go(mpEngine->mpCustom->getPrevState(this, 0));
    }

    /** A key the PC keyboard typed into the code sheet: a code character, Backspace or Enter. */
    void typed(int ascii, int vkey)
    {
        int n = (int)strlen(mCode);
        if (ascii >= 'a' && ascii <= 'z')
            ascii -= 32;
        if (vkey == kVK_Back || vkey == kVK_Delete) {
            codeKey(-1);
        } else if (vkey == kVK_Return) {
            if (n == kPcHubCodeLen)
                join();
        } else if (ascii > 0 && strchr(kCodeKeys, ascii)) {
            codeKey(ascii);
        }
    }

    /** The code sheet's key @p c (-1: Del). */
    void codeKey(int c)
    {
        int n = (int)strlen(mCode);
        if (c < 0) {
            if (n > 0)
                mCode[n - 1] = 0;
        } else if (n < kPcHubCodeLen) {
            mCode[n] = (char)c, mCode[n + 1] = 0;
            if (n + 1 == kPcHubCodeLen)
                PcUiFocus("jn");                    // all six in: Join takes the focus
        } else {
            sound(cUISoundInterface::kMenuError);
            return;
        }
        sound(cUISoundInterface::kMenuNavHorizontal);
    }

    void join()
    {
        if ((int)strlen(mCode) != kPcHubCodeLen || mJoinReq)
            return;
        mJoinReq = PcHubLobbyJoin(mCode);
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: join lobby %s: request %d", mCode, mJoinReq);
    }

    /**
     * Round H3: HUB.md 2.7's popups for the service's state, once per kind as it changes (the banner stays): the
     * service unreachable, Update needed (an old build, S16), the game data differs (S17).
     */
    void statusPopup()
    {
        int e = PcHubGetStatus().error;
        if (e == mShownStatus)
            return;
        mShownStatus = e;
        if (e == kPcHubUnreachable)
            error("Can't reach SSX 3 Online", "Check your connection, then choose Try again.");
        else if (e == kPcHubOldBuild)
            error("Update needed", "This version of the game is older than SSX 3 Online accepts. Update the game to "
                  "race online.");
        else if (e == kPcHubDataMismatch)
            error("Game data differs", "Your game data (the disc, or a Track Pack's files) is not what SSX 3 Online "
                  "races with. Quick Match and lobbies are off until it matches.");
    }

    /** Opens the error dialog. */
    void error(const char* title, const char* body)
    {
        mDialog = kDlgError;
        snprintf(mDlgTitle, sizeof mDlgTitle, "%s", title);
        snprintf(mDlgBody, sizeof mDlgBody, "%s", body);
        sound(cUISoundInterface::kMenuError);
        HostLog("hub", "ui: dialog: %s: %s", title, body);
    }

    void onHubEvent(const PcHubEvent& ev)
    {
        if (ev.type == kPcHubStatusChanged)
            statusPopup();
        if ((ev.type == kPcHubLobbyKicked || ev.type == kPcHubLobbyClosed) && !mDialog) {
            // round H3: the lobby went while this page shows (UX4's lobby screen has its own popup)
            error(ev.type == kPcHubLobbyKicked ? "Removed" : "Lobby closed",
                  ev.text[0] ? ev.text : ev.type == kPcHubLobbyKicked ? "The host removed you from the lobby."
                                                                     : "The lobby closed.");
        }
        if (ev.type == kPcHubMatchFound) {
            HostLog("hub", "ui: match found");
            go(PcHubNewMatchFound(mpEngine));
            return;
        }
        if (ev.type == kPcHubLobbyChanged && PcHubGetLobby().state == kPcHubLobbyOpen && !mCreateReq && !mJoinReq
            && !mLeaving && !mDialog) {
            // round H4: a lobby made or joined from elsewhere (SSX3_HUB_TEST's create / join:CODE) opens its screen
            HostLog("hub", "ui: the lobby %s opened from elsewhere", PcHubGetLobby().code);
            go(PcHubNewLobby(mpEngine, 0));
            return;
        }
        if (ev.type != kPcHubReply)
            return;
        if (ev.request == mRejoinReq && mRejoinReq) {
            mRejoinReq = 0;
            if (ev.error)
                error("Can't rejoin", ev.text[0] ? ev.text : "That race is over.");
        } else if (ev.request == mStatusReq) {
            mStatusReq = 0;
        } else if (ev.request == mCreateReq || ev.request == mJoinReq) {
            bool joining = ev.request == mJoinReq;
            mCreateReq = mJoinReq = 0;
            if (ev.error == kPcHubOk) {
                mCode[0] = 0;
                go(PcHubNewLobby(mpEngine, 0));
            } else {
                error(joining ? "Can't join" : "Can't create a lobby",
                      joining && ev.error == kPcHubLobbyNotFound ? "No lobby has that code. Check it and try again."
                                                                : ev.text);
            }
        } else if (ev.kind == kPcHubReqQueue && ev.error && ev.error != kPcHubOldBuild
                   && ev.error != kPcHubDataMismatch) {
            error("Quick Match stopped", ev.text);      // round H3: Update / S17 are statusPopup's
        } else if (ev.kind == kPcHubReqLobbyJoin && ev.error && !mDialog) {
            // round H3: a join from elsewhere (SSX3_HUB_TEST's join:CODE) refused: the same popup as the code sheet's
            error("Can't join", ev.error == kPcHubLobbyNotFound ? "No lobby has that code. Check it and try again."
                                                               : ev.text);
        }
    }

    void startOrCancel()
    {
        if (PcHubGetQueue().state == kPcHubQueueSearching) {
            PcHubQueueCancel();
            PcUiToast("Search cancelled", kPcUiToneInfo);
            HostLog("hub", "ui: quick match cancelled");
        } else {
            PcHubQueueStart(PcHubGetQueueChoices());
            HostLog("hub", "ui: quick match: searching (%s)", kPools[PcHubGetQueueChoices().pool % 3]);
        }
    }

    /** The frame around every tab: the title plate, the tabs, the chips. */
    void chrome(const PcUiRect& safe, float in)
    {
        const float top = 54.0f, h = 96.0f, slide = (1.0f - in) * -120.0f;
        float tw = PcUiTextWidth(54.0f, "Online");
        float plateR = safe.x + tw + 74.0f + slide;
        PcUiRect plate = {slide - 40.0f, top, plateR - 50.0f + 40.0f - slide, h};
        PcUiShadow(plate, 0x40000000u, 0.0f, 14.0f);
        PcUiBox(plate, 0xFF3886FFu, 0xFF0F53E9u, true, 0.0f, 0, 0.0f);
        PcUiRect tip = {plateR - 125.0f, top, 100.0f, h};       // the slanted end: 50 units in at the bottom
        PcUiSlantBox(tip, 0xFF3886FFu, 0xFF0F53E9u, 50.0f / h);
        PcUiText(safe.x + slide, top + 0.5f * h - 0.5f * 54.0f + 2.0f, 54.0f, kPcUiWhite, "Online", kPcUiShadow);
        float x = plateR + 30.0f, cy = top + 0.5f * h;
        x += PcUiGlyph(x, cy, 40.0f, kPcUiTabPrev, in) + 16.0f;
        for (int i = 0; i < kTabCount; i++) {
            float w = PcUiTextWidth(34.0f, kTabs[i]);
            PcUiRect hit = {x - 6.0f, cy - 30.0f, w + 12.0f, 60.0f};
            if (PcUiClicked(hit) && i != mTab)
                setTab(i);
            unsigned int c = i == mTab ? kPcUiWhite : PcUiAlpha(0xFFFDF8EEu, 0.72f);
            PcUiText(x, cy - 0.5f * 34.0f - 2.0f, 34.0f, PcUiAlpha(c, in), kTabs[i], kPcUiBold | kPcUiShadow);
            if (i == mTab) {
                PcUiRect line = {x, cy + 22.0f, w, 5.0f};
                PcUiBox(line, kPcUiOrange, kPcUiOrange, false, 0.0f, 0, 0.0f);
            }
            x += w + 26.0f;
        }
        x += PcUiGlyph(x - 10.0f, cy, 40.0f, kPcUiTabNext, in);
        // the chips at the top right: the region and ping, and you (not at 4:3, as the prototype)
        const PcHubStatus& s = PcHubGetStatus();
        const PcHubMe& me = PcHubGetMe();
        float right = safe.x + safe.w;
        char ping[48];
        if (s.known && !s.error)
            snprintf(ping, sizeof ping, "%s, %d ms", s.region[0] ? s.region : "Auto", s.pingMs);
        else
            snprintf(ping, sizeof ping, "%s", s.known ? "Offline" : "Connecting");
        if (PcUiWidth() > 1500.0f && me.known) {
            float nw = PcUiTextWidth(23.0f, me.name) + 40.0f + 40.0f + 16.0f;
            PcUiRect chip = {right - nw, 64.0f, nw, 52.0f};
            PcUiPanel(chip, in);
            PcUiHexagon(chip.x + 20.0f + 14.0f, chip.y + 26.0f, 15.0f, 0xFF7A4A12u, 0xFFF5D678u, 2.5f);
            PcUiText(chip.x + 20.0f + 28.0f + 12.0f, chip.y + 26.0f - 13.0f, 23.0f, kPcUiWhite, me.name, kPcUiBold);
            right = chip.x - 12.0f;
        }
        float pw = PcUiTextWidth(23.0f, ping) + 40.0f + 22.0f + 12.0f;
        PcUiRect chip = {right - pw, 64.0f, pw, 52.0f};
        PcUiPanel(chip, in);
        int bars = !s.known || s.error ? 0 : s.pingMs < 60 ? 4 : s.pingMs < 120 ? 3 : 2;
        for (int b = 0; b < 4; b++) {
            float bh = 6.0f + 4.0f * b;
            PcUiRect bar = {chip.x + 20.0f + b * 6.0f, chip.y + 36.0f - bh, 4.0f, bh};
            unsigned int c = b < bars ? kPcUiLime : 0x50FFFFFFu;
            PcUiBox(bar, c, c, false, 0.0f, 0, 0.0f);
        }
        PcUiText(chip.x + 20.0f + 22.0f + 12.0f, chip.y + 26.0f - 13.0f, 23.0f, kPcUiWhite, ping, kPcUiBold);
    }

    void setTab(int tab)
    {
        if (tab == mTab || mGrab >= 0)
            return;
        mTab = (tab + kTabCount) % kTabCount;
        mSheet = false;
        sound(cUISoundInterface::kMenuNavHorizontal);
        HostLog("hub", "ui: tab %s", kTabs[mTab]);
    }

    /** A tile: a small caption, a title, a line; focusable. @return its height */
    float tile(const char* id, float x, float y, float w, const char* small, const char* title, float titleSize,
               const char* body, int flags, const char* help, PcUiItemState* out, float in, bool pips = false)
    {
        const float padX = 30.0f;
        float h = 22.0f + (small ? 28.0f : 0.0f) + titleSize * 1.1f + 6.0f + 24.0f * 1.3f + 24.0f;
        PcUiRect r = {x, y, w, h};
        PcUiItemState st = PcUiItem(id, r, flags, help);
        bool dis = (flags & kPcUiDisabled) != 0;
        float a = in * (dis ? 0.45f : 1.0f);
        PcUiRect shown = {x + 6.0f * st.focus, y, w, h};
        PcUiPanel(shown, a);
        PcUiFocusBox(shown, st.focus * in, st.shine, dis);
        float ty = y + 22.0f;
        unsigned int smallC = PcUiMix(kPcUiSmall, 0xFFEAF3FFu, st.focus);
        if (small) {
            PcUiText(shown.x + padX, ty, 20.0f, PcUiAlpha(smallC, a), small, kPcUiBold);
            ty += 28.0f;
        }
        PcUiText(shown.x + padX, ty, titleSize, PcUiAlpha(kPcUiWhite, a), title, 0);
        ty += titleSize * 1.1f + 6.0f;
        unsigned int bodyC = PcUiMix(kPcUiSoft, 0xFFEAF3FFu, st.focus);
        float bx = shown.x + padX;
        if (pips) {                                 // the search's riders: six slanted pips
            const PcHubQueue& q = PcHubGetQueue();
            for (int i = 0; i < kPcHubSlots; i++) {
                PcUiRect pip = {bx + i * 24.0f, ty + 6.0f, 18.0f, 18.0f};
                unsigned int c = i < q.found ? kPcUiLime : 0x38FFFFFFu;
                PcUiSlantBox(pip, PcUiAlpha(c, a), PcUiAlpha(c, a), 0.25f);
            }
            bx += kPcHubSlots * 24.0f + 8.0f;
        }
        if (body)
            PcUiText(bx, ty, 24.0f, PcUiAlpha(bodyC, a), body, 0);
        if (out)
            *out = st;
        return h;
    }

    /** The Play tab. */
    /**
     * Round H4: the party's riders right of the Play column: today you, your first pick in your career gear. Round
     * H4C: the lobby's hero shot, you framed between the Play column and the Online now card.
     */
    void scene(const PcUiRect& safe, float in)
    {
        const PcHubMe& me = PcHubGetMe();
        const PcHubRiders& r = PcHubGetRiders();
        PcHubSceneRider sr;
        memset(&sr, 0, sizeof sr);
        sr.character = r.rank[0].character;
        sr.name = me.known && me.name[0] ? me.name : "You";
        sr.sub = PcHubCharacterName(r.rank[0].character);
        sr.level = me.level;
        sr.slot = 0;
        sr.you = true;
        PcUiRect frame = PcHubSceneHeroFrame(safe.x + 640.0f + 24.0f, safe.x + safe.w - 400.0f - 24.0f);
        PcHubSceneHero(&sr, 1, frame, -1, in);
    }

    void play(const PcUiRect& safe, float in)
    {
        const PcHubStatus& s = PcHubGetStatus();
        const PcHubQueue& q = PcHubGetQueue();
        const PcHubQueueRequest& choice = PcHubGetQueueChoices();
        bool searching = q.state == kPcHubQueueSearching || q.state == kPcHubQueueFound;
        bool down = s.known && s.error != kPcHubOk;
        float x = safe.x + (1.0f - in) * -60.0f, y = 186.0f, w = 600.0f;
        char small[64], body[128], clock[16], fill[16];
        PcUiItemState st;
        if (down) {                                 // the service's trouble as a banner
            PcUiRect ban = {x, y, w, 120.0f};
            PcUiPanel(ban, in);
            PcUiBox(ban, 0, 0, false, -20.0f, PcUiAlpha(kPcUiAmber, in), 3.0f);
            PcUiText(ban.x + 26.0f, ban.y + 18.0f, 26.0f, PcUiAlpha(kPcUiAmber, in), PcHubErrorText(s.error),
                     kPcUiBold);
            PcUiTextWrap(ban.x + 26.0f, ban.y + 54.0f, w - 52.0f, 22.0f, PcUiAlpha(kPcUiInk, in),
                         s.message[0] ? s.message : "Quick Match and lobbies are paused.", 0);
            y += 134.0f;
            if (s.error == kPcHubUnreachable) {
                PcUiRect r = {x, y, 240.0f, 52.0f};
                st = PcUiItem("retry", r, kPcUiDefault, "Ask the service again.");
                PcUiRect shown = {r.x + 6.0f * st.focus, r.y, r.w, r.h};
                PcUiPanel(shown, in);
                PcUiFocusBox(shown, st.focus * in, st.shine, false);
                PcUiText(shown.x + 22.0f, shown.y + 12.0f, 23.0f, kPcUiWhite, "Try again", kPcUiBold);
                if (st.activated && !mStatusReq) {
                    mStatusReq = PcHubRequestStatus();
                    sound(cUISoundInterface::kMenuSelect);
                }
                y += 66.0f;
            }
        }
        char failWhy[200];
        int failKind;
        if (!mDialog && (failKind = PcHubTakeRaceFailure(failWhy, sizeof failWhy)) != 0) {
            char title2[48], body2[320];    // round H3: a Rejoin's hand-off failed (H6: or its race ended first)
            PcHubRaceFailureText(failKind, failWhy, true, title2, sizeof title2, body2, sizeof body2);
            error(title2, body2);
        }
        // round H3: Rejoin Race, while the service says this account is still in a race (S13)
        if (PcHubGetMe().activeRace > 0 && !PcHubRacing() && !down) {
            if (mRejoinShown != PcHubGetMe().activeRace) {
                mRejoinShown = PcHubGetMe().activeRace;     // round H6: once per race, for the tests' logs
                HostLog("hub", "ui: Rejoin Race shown (race %d is still on)", mRejoinShown);
            }
            snprintf(body, sizeof body, "Race %d is still on: AUTO rides for you", PcHubGetMe().activeRace);
            float rh = tile("rj", x, y, w, 0, "Rejoin race", 40.0f, body, kPcUiDefault,
                            "Back into your race: it loads, catches up, and you take over from AUTO.", &st, in);
            if (st.activated && !mRejoinReq) {
                sound(cUISoundInterface::kMenuSelect);
                mRejoinReq = PcHubRejoin();
                HostLog("hub", "ui: rejoin race %d: request %d", PcHubGetMe().activeRace, mRejoinReq);
            }
            y += rh + 14.0f;
        }
        // Quick Match: the hero tile
        int qmFlags = kPcUiDefault | (down ? kPcUiDisabled : 0);
        const char* qmHelp = down ? "Not available right now."
                             : searching ? "Select cancels the search. You can keep browsing while it runs."
                                         : "Find five riders. AI riders fill the empty spots after a minute.";
        if (searching) {
            Clock(clock, sizeof clock, q.elapsedMs);
            snprintf(small, sizeof small, "      Searching %s", clock);
            if (q.state == kPcHubQueueFound)
                snprintf(body, sizeof body, "%d of %d found. Starting...", q.found, q.needed);
            else if (q.aiFillInMs >= 0) {
                Clock(fill, sizeof fill, q.aiFillInMs);
                snprintf(body, sizeof body, "%d of %d found. AI fills in %s", q.found, q.needed, fill);
            } else
                snprintf(body, sizeof body, "%d of %d found.", q.found, q.needed);
        } else {
            snprintf(small, sizeof small, "Race  -  6 riders  -  maxed stats");
            snprintf(body, sizeof body, "%s  -  Auto region", kPools[choice.pool % 3]);
        }
        float h = tile("qm", x, y, w, small, "Quick Match", 56.0f, body, qmFlags, qmHelp, &st, in, searching);
        if (searching)
            PcUiSpinner(x + 6.0f * st.focus + 30.0f + 11.0f, y + 22.0f + 12.0f, 11.0f);
        if (st.activated) {
            sound(cUISoundInterface::kMenuSelect);
            startOrCancel();
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        y += h + 14.0f;
        // Match options: a small button that opens the sheet
        {
            float bw = PcUiTextWidth(23.0f, "Match options") + 44.0f + 30.0f;
            PcUiRect r = {x, y, bw, 52.0f};
            PcUiItemState b = PcUiItem("mo", r, down ? kPcUiDisabled : 0,
                                       "Mode, track pool and region for Quick Match.");
            float a = in * (down ? 0.45f : 1.0f);
            PcUiRect shown = {r.x + 6.0f * b.focus, r.y, r.w, r.h};
            PcUiPanel(shown, a);
            PcUiFocusBox(shown, b.focus * in, b.shine, down);
            PcUiCircle(shown.x + 22.0f + 10.0f, shown.y + 26.0f, 10.0f, 0, PcUiAlpha(kPcUiWhite, a), 3.0f);
            PcUiCircle(shown.x + 22.0f + 10.0f, shown.y + 26.0f, 3.5f, PcUiAlpha(kPcUiWhite, a), 0, 0.0f);
            PcUiText(shown.x + 22.0f + 30.0f, shown.y + 13.0f, 23.0f, PcUiAlpha(kPcUiWhite, a), "Match options",
                     kPcUiBold);
            if (b.activated)
                openSheet();
            y += 52.0f + 14.0f;
        }
        bool busy = down || searching;
        const char* why = down ? "Not available right now." : "Cancel the search first.";
        h = tile("cl", x, y, w, 0, "Create lobby", 40.0f, "Private, with a code to share", busy ? kPcUiDisabled : 0,
                 busy ? why : "Host a private lobby and pick the tracks.", &st, in);
        if (st.activated && !mCreateReq) {
            sound(cUISoundInterface::kMenuSelect);
            mCreateReq = PcHubLobbyCreate(PcHubGetLobbyChoices());
            HostLog("hub", "ui: create lobby: request %d", mCreateReq);
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        y += h + 14.0f;
        h = tile("jl", x, y, w, 0, "Join lobby", 40.0f, "Enter a friend's code", busy ? kPcUiDisabled : 0,
                 busy ? why
                 : mCode[0] ? "Join with a 6-character code (yours is kept)."
                            : "Join with a 6-character code.",
                 &st, in);
        if (st.activated) {
            sound(cUISoundInterface::kMenuSelect);
            mCodeSheet = true;
            HostLog("hub", "ui: join with a code");
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        y += h + 14.0f;
        // Online now
        float sx = safe.x + safe.w - 400.0f + (1.0f - in) * 60.0f;
        float sideIn = mSheet ? in * (1.0f - PcUiAppear("sheet-over", 150.0f)) : in;
        char line[64];
        PcUiRect side = {sx, 140.0f, 400.0f, 0.0f};
        float ty = side.y + 20.0f;
        const char* news = s.known ? (s.message[0] ? s.message : "Track Packs tracks are in the Quick Match pool "
                                                                  "when all six riders have them.") : "Connecting...";
        if (s.known && !s.error)
            snprintf(line, sizeof line, "%d riders  -  %d races", s.ridersOnline, s.racesRunning);
        else
            line[0] = 0;
        float newsH = PcUiTextHeight(400.0f - 52.0f, 22.0f, news);
        side.h = 20.0f + 30.0f + (line[0] ? 30.0f : 0.0f) + 8.0f + newsH + 20.0f;
        in = sideIn;                                // the panel fades under the options sheet
        PcUiPanel(side, in);
        PcUiText(sx + 26.0f, ty, 24.0f, PcUiAlpha(kPcUiWhite, in), "Online now", 0);
        ty += 30.0f;
        if (line[0]) {
            PcUiText(sx + 26.0f, ty, 22.0f, PcUiAlpha(kPcUiInk, in), line, 0);
            ty += 30.0f;
        }
        PcUiTextWrap(sx + 26.0f, ty + 8.0f, 400.0f - 52.0f, 22.0f, PcUiAlpha(kPcUiMuted, in), news, 0);
        if (mSheet || mCodeSheet || mDialog)
            return;
        if (!down && PcUiTake(kPcUiAlt)) {          // Square anywhere on the tab: Quick Match (or its cancel)
            sound(cUISoundInterface::kMenuSelect);
            startOrCancel();
        }
        if (!down && PcUiTake(kPcUiOption))
            openSheet();
    }

    void openSheet()
    {
        if (mSheet)
            return;
        mSheet = true;
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: match options");
    }

    /** The Match options sheet (a layer over the screen, from the right). */
    void sheet(const PcUiRect& safe)
    {
        float in = PcUiAppear("sheet", 220.0f);
        float ease = 1.0f - (1.0f - in) * (1.0f - in) * (1.0f - in);
        float w = 660.0f, x = safe.x + safe.w - w + (1.0f - ease) * (w + 80.0f);
        PcUiRect r = {x, 150.0f, w, (float)1080 - 128.0f - 150.0f};
        PcUiPushLayer("sheet");
        PcUiShadow(r, 0x60000000u, 0.0f, 30.0f);
        PcUiBox(r, 0xF8604610u, 0xFA30200Eu, true, -20.0f, 0x52F5D678u, 2.0f);
        PcUiText(x + 34.0f, r.y + 30.0f, 40.0f, kPcUiWhite, "Match options", 0);
        PcUiTextWrap(x + 34.0f, r.y + 82.0f, w - 68.0f, 23.0f, kPcUiMuted,
                     "For Quick Match. Changes apply to your next search.", 0);
        PcHubQueueRequest q = PcHubGetQueueChoices();
        const char* labels[3] = {"Mode", "Track pool", "Region"};
        const char* values[3] = {"Race", kPools[q.pool % 3], "Auto"};
        const char* helps[3] = {"Race first; more modes later.", kPoolHelp[q.pool % 3], "Auto picks the lowest ping."};
        const char* ids[3] = {"om", "op", "or"};
        float y = r.y + 140.0f;
        for (int i = 0; i < 3; i++) {
            PcUiRect row = {x + 34.0f, y, w - 68.0f, 70.0f};
            PcUiItemState st = PcUiItem(ids[i], row, kPcUiFlip | (i == 0 ? kPcUiDefault : 0), helps[i]);
            PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
            PcUiBox(shown, 0x10FFFFFFu, 0x10FFFFFFu, false, -20.0f, 0, 0.0f);
            PcUiFocusBox(shown, st.focus, st.shine, false);
            PcUiText(shown.x + 22.0f, shown.y + 22.0f, 26.0f, kPcUiInk, labels[i], kPcUiBold);
            float vx = shown.x + shown.w - 22.0f;
            PcUiText(vx, shown.y + 22.0f, 26.0f, 0xCCFFFFFFu, ">", kPcUiAlignRight);
            vx -= 24.0f;
            float vw = PcUiText(vx, shown.y + 22.0f, 26.0f, kPcUiWhite, values[i], kPcUiAlignRight | kPcUiBold);
            PcUiText(vx - vw - 10.0f, shown.y + 22.0f, 26.0f, 0xCCFFFFFFu, "<", kPcUiAlignRight);
            int flip = st.flip ? st.flip : st.activated ? 1 : 0;
            if (flip && i == 1) {
                q.pool = (q.pool + 3 + flip) % 3;
                PcHubSetQueueChoices(q);
                sound(cUISoundInterface::kMenuNavHorizontal);
                HostLog("hub", "ui: track pool %s", kPools[q.pool]);
            } else if (flip) {
                sound(cUISoundInterface::kMenuError);   // one mode and one region for now
            }
            y += 78.0f;
        }
        PcUiRect done = {x + 34.0f, y + 16.0f, w - 68.0f, 64.0f};
        PcUiItemState st = PcUiItem("od", done, 0, "Close the options.");
        PcUiRect shown = {done.x + 6.0f * st.focus, done.y, done.w, done.h};
        PcUiBox(shown, 0x10FFFFFFu, 0x10FFFFFFu, false, -20.0f, kPcUiOrange, 3.0f);
        PcUiFocusBox(shown, st.focus, st.shine, false);
        PcUiText(shown.x + 22.0f, shown.y + 18.0f, 28.0f, kPcUiWhite, "Done", kPcUiBold);
        if (st.activated || PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption)) {
            mSheet = false;
            sound(st.activated ? cUISoundInterface::kMenuSelect : cUISoundInterface::kMenuCancel);
        }
        PcUiPopLayer();
    }

    /** A card of the Riders tab's row: rank @p i's rider (the grabbed one lifted, a swap's in amber). */
    void card(int i, const PcUiRect& r, const PcHubLook& look, float in)
    {
        char id[8], help[160];
        snprintf(id, sizeof id, "r%d", i);
        bool grabbed = mGrab == i;
        int device = 0;
        bool kb = PcPromptFamily(-1, &device) == kGfxPromptKeyboard;
        if (grabbed)
            snprintf(help, sizeof help, "Left / right moves it; Select drops it here. Back puts it back.");
        else
            snprintf(help, sizeof help, "Select picks it up to reorder. %s changes the rider, %s customizes.",
                     kb ? "Space" : "Square / X", kb ? "F" : "Circle / B");
        int flags = (i == (mFocusRank >= 0 ? mFocusRank : 0) ? kPcUiDefault : 0) | (grabbed ? kPcUiFlip : 0);
        PcUiItemState st = PcUiItem(id, r, flags, help);
        if (st.focused)
            mFocused = i;
        float rise = PcUiAppear(id, 260.0f + 40.0f * i);
        rise = 1.0f - (1.0f - rise) * (1.0f - rise);
        PcUiRect shown = {r.x, r.y - (grabbed ? 22.0f : 6.0f * st.focus) + (1.0f - rise) * 60.0f, r.w, r.h};
        float a = in * rise;
        PcUiPanel(shown, a);
        PcUiFocusBox(shown, st.focus * a, st.shine, false);
        bool swapped = i == mSwapRank && mFrames - mSwapFrame < 150;
        if (grabbed || swapped)
            PcUiBox(shown, 0, 0, false, -20.0f, PcUiAlpha(grabbed ? kPcUiWhite : kPcUiAmber, a), 4.0f);
        char n[4];
        snprintf(n, sizeof n, "%d", i + 1);
        PcUiText(shown.x + 20.0f, shown.y + 10.0f, 66.0f, PcUiAlpha(kPcUiWhite, a), n, kPcUiBold | kPcUiShadow);
        if (grabbed)
            PcUiText(shown.x + shown.w - 18.0f, shown.y + 16.0f, 30.0f, PcUiAlpha(kPcUiWhite, a), "<  >",
                     kPcUiAlignRight | kPcUiBold);
        float ny = shown.y + shown.h - 18.0f - 24.0f - 6.0f - 34.0f;
        PcUiText(shown.x + 20.0f, ny, 34.0f, PcUiAlpha(kPcUiWhite, a), PcHubCharacterName(look.character), 0);
        bool custom = false;
        for (int k = 0; k < kPcHubLookItems; k++)
            custom = custom || look.items[k] != 0;
        PcUiText(shown.x + 20.0f, ny + 40.0f, 22.0f, PcUiAlpha(PcUiMix(kPcUiMuted, 0xFFEAF3FFu, st.focus), a),
                 custom ? "Custom gear" : "Default gear", 0);
        if (st.activated && mGrab < 0) {             // pick it up
            mGrab = i;
            mWork = PcHubGetRiders();
            mSwapRank = -1;
            sound(cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: riders: pick %d picked up", i + 1);
        } else if (st.activated) {                  // drop it: here, or (the mouse) where the click was
            for (int k = mGrab, d = i > mGrab ? 1 : -1; k != i; k += d) {
                PcHubLook t = mWork.rank[k];
                mWork.rank[k] = mWork.rank[k + d];
                mWork.rank[k + d] = t;
            }
            mGrab = i;
            drop();
        } else if (grabbed && st.flip) {            // move it
            int j = i + st.flip;
            if (j >= 0 && j < kPcHubSlots) {
                PcHubLook t = mWork.rank[i];
                mWork.rank[i] = mWork.rank[j];
                mWork.rank[j] = t;
                mGrab = j;
                snprintf(id, sizeof id, "r%d", j);
                PcUiFocus(id);
                sound(cUISoundInterface::kMenuNavHorizontal);
            } else {
                sound(cUISoundInterface::kMenuError);
            }
        }
    }

    /** Drops the grabbed card: the order is saved (pc/hub.txt) and sent. */
    void drop()
    {
        bool changed = memcmp(&mWork, &PcHubGetRiders(), sizeof mWork) != 0;
        HostLog("hub", "ui: riders: dropped at pick %d%s", mGrab + 1, changed ? ": order saved" : "");
        mGrab = -1;
        if (changed) {
            PcHubSetRiders(mWork);
            PcUiToast("Order saved", kPcUiToneInfo);
        }
        sound(cUISoundInterface::kMenuSelect);
    }

    /** The Riders tab: the rule in one line, the six picks as cards; pick up and move, Change rider, Customize. */
    void riders(const PcUiRect& safe, float in)
    {
        const PcHubRiders& rd = mGrab >= 0 ? mWork : PcHubGetRiders();
        float x = safe.x + (1.0f - in) * -60.0f, y = 186.0f;
        float iw = safe.w < 980.0f ? safe.w : 980.0f;
        const char* rule = "Your six riders, in order. Each online race gives you your highest pick that nobody "
                           "ahead of you took: first ready, first pick. Online stats are maxed for everyone; the look "
                           "is yours.";
        float th = PcUiTextHeight(iw - 52.0f, 23.0f, rule);
        PcUiRect info = {x, y, iw, th + 36.0f};
        PcUiPanel(info, in);
        PcUiTextWrap(info.x + 26.0f, info.y + 18.0f, iw - 52.0f, 23.0f, PcUiAlpha(kPcUiInk, in), rule, 0);
        const float gap = 16.0f, ch = 168.0f;
        float cw = (safe.w - 5.0f * gap) / kPcHubSlots;
        PcUiToastBottom(1080.0f - 128.0f - ch - 40.0f);    // the toasts above the cards
        for (int i = 0; i < kPcHubSlots; i++) {
            PcUiRect r = {safe.x + i * (cw + gap), 1080.0f - 128.0f - ch, cw, ch};
            card(i, r, rd.rank[i], in);
        }
        if (mGrab >= 0) {
            char id[8];
            snprintf(id, sizeof id, "r%d", mGrab);
            PcUiFocus(id);                          // the grabbed card keeps the focus (the mouse included)
            if (PcUiTake(kPcUiBack)) {
                mGrab = -1;
                sound(cUISoundInterface::kMenuCancel);
                HostLog("hub", "ui: riders: put back");
            }
            return;
        }
        mFocusRank = -1;
        bool alt = PcUiTake(kPcUiAlt), opt = !alt && PcUiTake(kPcUiOption);
        if ((alt || opt) && PcHubGetQueue().state == kPcHubQueueSearching) {
            sound(cUISoundInterface::kMenuError);
            PcUiToast(alt ? "Cancel the search to change a rider." : "Cancel the search to customize.",
                      kPcUiToneInfo);
        } else if (alt) {
            sound(cUISoundInterface::kMenuSelect);
            go(PcHubChangeRider(mpEngine, mFocused));
        } else if (opt) {
            sound(cUISoundInterface::kMenuSelect);
            go(PcHubCustomize(mpEngine, mFocused, kPcHubFromRidersTab, mCtrlBits));
        }
    }

    /** The Profile tab: the rider name, the account (round H5: how it signs in; Sign out), the level, the region. */
    void profile(const PcUiRect& safe, float in)
    {
        const PcHubMe& me = PcHubGetMe();
        const PcHubAuth& auth = PcHubGetAuth();
        bool canOut = auth.state == kPcHubAuthSignedIn && !auth.dev;
        float x = safe.x + (1.0f - in) * -60.0f, y = 186.0f, w = safe.w < 720.0f ? safe.w : 720.0f;
        const char* labels[5] = {"Rider name", "Account", "Online level", "Region", "Sign out"};
        const char* values[5] = {me.known ? me.name : "-",
                                 me.known && me.account[0] ? me.account
                                 : auth.state == kPcHubAuthSignedIn ? "Signed in" : "Signing in", "Later", "Auto", ""};
        const char* helps[5] = {"Your name on the name tags and in results. It changes once a month (later).",
                                auth.dev ? "This game signs in with a test name (the setting online_name)."
                                         : "How you sign in to SSX 3 Online. This PC keeps the sign-in for you.",
                                "A slot for your level and progress icon: online progression comes with online "
                                "Conquer the Mountain.",
                                "Left / right. Auto picks the lowest ping (one region for now).",
                                canOut ? "This PC forgets your sign-in; you sign in again next time."
                                       : "A test name (online_name) has nothing to sign out of."};
        const char* ids[5] = {"pn", "pa", "pl", "pr", "ps"};
        PcUiRect r = {x, y, w, 30.0f + 5.0f * 78.0f + 22.0f};
        PcUiPanel(r, in);
        float ry = y + 30.0f;
        for (int i = 0; i < 5; i++) {
            PcUiRect row = {x + 34.0f, ry, w - 68.0f, 70.0f};
            int flags = (i == 0 ? kPcUiDefault : 0) | (i == 3 ? kPcUiFlip : 0)
                        | (i == 4 && !canOut ? kPcUiDisabled : 0);
            PcUiItemState st = PcUiItem(ids[i], row, flags, helps[i]);
            float a = in * (i == 4 && !canOut ? 0.45f : 1.0f);
            PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
            PcUiBox(shown, PcUiAlpha(0x10FFFFFFu, a), PcUiAlpha(0x10FFFFFFu, a), false, -20.0f, 0, 0.0f);
            PcUiFocusBox(shown, st.focus * in, st.shine, i == 4 && !canOut);
            PcUiText(shown.x + 22.0f, shown.y + 22.0f, 26.0f, PcUiAlpha(kPcUiInk, a), labels[i], kPcUiBold);
            float vx = shown.x + shown.w - 22.0f;
            if (i == 3) {
                PcUiText(vx, shown.y + 22.0f, 26.0f, PcUiAlpha(0xCCFFFFFFu, a), ">", kPcUiAlignRight);
                vx -= 24.0f;
            }
            float vw = PcUiText(vx, shown.y + 22.0f, 26.0f, PcUiAlpha(kPcUiWhite, a), values[i],
                                kPcUiAlignRight | kPcUiBold);
            if (i == 3)
                PcUiText(vx - vw - 10.0f, shown.y + 22.0f, 26.0f, PcUiAlpha(0xCCFFFFFFu, a), "<", kPcUiAlignRight);
            if (i == 2)                             // the level / progress slot: empty until online progression
                PcUiHexagon(vx - vw - 30.0f, shown.y + 35.0f, 17.0f, PcUiAlpha(0xFF7A4A12u, a),
                            PcUiAlpha(0xFFF5D678u, a), 2.5f);
            if (st.flip || (st.activated && i == 3)) {
                sound(cUISoundInterface::kMenuError);
                PcUiToast("One region for now: Auto.", kPcUiToneInfo);
            } else if (st.activated && i == 0) {
                sound(cUISoundInterface::kMenuError);
                PcUiToast("Changing your name comes in a later update.", kPcUiToneInfo);
            } else if (st.activated && i == 4) {
                mDialog = kDlgSignOut;              // round H5: asks first (UX1.md 2.2: the safe button first)
                sound(cUISoundInterface::kMenuSelect);
            } else if (st.refused || (st.activated && (i == 1 || i == 2))) {
                sound(cUISoundInterface::kMenuError);
            }
            ry += 78.0f;
        }
    }

    /** The code sheet (join by code): six cells, the 31-key pad and Del, Join; the PC keyboard types into it. */
    void codeSheet(const PcUiRect& safe)
    {
        float in = PcUiAppear("code", 220.0f);
        float ease = 1.0f - (1.0f - in) * (1.0f - in) * (1.0f - in);
        float w = safe.w < 900.0f ? safe.w : 900.0f, pad = 34.0f;
        float keyW = (w - 2.0f * pad - 7.0f * 8.0f) / 8.0f, keyH = 64.0f;
        float h = 30.0f + 48.0f + 60.0f + 104.0f + 24.0f + 4.0f * (keyH + 8.0f) + 10.0f + 64.0f + 30.0f;
        PcUiRect r = {0.5f * (PcUiWidth() - w), 0.5f * (1080.0f - 108.0f - h) + 10.0f + (1.0f - ease) * 30.0f, w, h};
        PcUiPushLayer("code");
        PcUiShadow(r, 0x60000000u, 0.0f, 30.0f);
        PcUiBox(r, 0xF8604610u, 0xFA30200Eu, true, -20.0f, 0x52F5D678u, 2.0f);
        float y = r.y + 30.0f;
        PcUiText(r.x + pad, y, 40.0f, kPcUiWhite, "Join with a code", 0);
        y += 48.0f;
        PcUiTextWrap(r.x + pad, y, w - 2.0f * pad, 22.0f, kPcUiMuted,
                     "Six characters. Codes skip look-alikes (the digits 0 and 1, the letters I, L and O).", 0);
        y += 60.0f;
        int n = (int)strlen(mCode);
        float cellW = 84.0f, dash = 26.0f, gap = 10.0f;
        float total = 6.0f * cellW + 6.0f * gap + dash;
        float cx = r.x + 0.5f * (w - total);
        for (int i = 0; i < kPcHubCodeLen; i++) {
            if (i == 3) {
                PcUiText(cx + 0.5f * dash, y + 30.0f, 44.0f, kPcUiMuted, "-", kPcUiAlignCentre);
                cx += dash + gap;
            }
            PcUiRect c = {cx, y, cellW, 104.0f};
            PcUiBox(c, 0x14FFFFFFu, 0x14FFFFFFu, false, 0.0f, i == n ? kPcUiOrange : 0x66F5D678u,
                    i == n ? 3.0f : 2.0f);
            if (i < n) {
                char t[2] = {mCode[i], 0};
                PcUiText(c.x + 0.5f * cellW, c.y + 18.0f, 64.0f, kPcUiWhite, t, kPcUiAlignCentre | kPcUiBold);
            }
            cx += cellW + gap;
        }
        y += 104.0f + 24.0f;
        for (int k = 0; k <= kCodeKeyCount; k++) {
            char id[8], t[4];
            bool del = k == kCodeKeyCount;
            snprintf(id, sizeof id, del ? "kdel" : "k%c", del ? 0 : kCodeKeys[k]);
            snprintf(t, sizeof t, "%s", del ? "Del" : "");
            if (!del)
                t[0] = kCodeKeys[k], t[1] = 0;
            PcUiRect kr = {r.x + pad + (k % 8) * (keyW + 8.0f), y + (k / 8) * (keyH + 8.0f), keyW, keyH};
            PcUiItemState st = PcUiItem(id, kr, k == 0 && n < kPcHubCodeLen ? kPcUiDefault : 0,
                                        del ? "Delete the last character." : "On a keyboard, type the code.");
            PcUiRect shown = {kr.x, kr.y - 4.0f * st.focus, kr.w, kr.h};
            PcUiBox(shown, 0x14FFFFFFu, 0x14FFFFFFu, false, -12.0f, 0, 0.0f);
            PcUiFocusBox(shown, st.focus, st.shine, false);
            PcUiText(shown.x + 0.5f * keyW, shown.y + 0.5f * keyH - 16.0f, del ? 26.0f : 32.0f, kPcUiWhite, t,
                     kPcUiAlignCentre | kPcUiBold);
            if (st.activated)
                codeKey(del ? -1 : kCodeKeys[k]);
        }
        y += 4.0f * (keyH + 8.0f) + 10.0f;
        PcUiRect jr = {r.x + pad, y, w - 2.0f * pad, 64.0f};
        bool ready = n == kPcHubCodeLen;
        PcUiItemState st = PcUiItem("jn", jr, ready ? kPcUiDefault : kPcUiDisabled,
                                    ready ? "Join this lobby." : "Enter all six characters.");
        PcUiRect shown = {jr.x, jr.y - 4.0f * st.focus, jr.w, jr.h};
        float a = ready ? 1.0f : 0.45f;
        PcUiBox(shown, PcUiAlpha(0x10FFFFFFu, a), PcUiAlpha(0x10FFFFFFu, a), false, -20.0f, PcUiAlpha(kPcUiOrange, a),
                3.0f);
        PcUiFocusBox(shown, st.focus, st.shine, !ready);
        PcUiText(shown.x + 0.5f * jr.w, shown.y + 17.0f, 28.0f, PcUiAlpha(kPcUiWhite, a),
                 mJoinReq ? "Joining..." : "Join lobby", kPcUiAlignCentre | kPcUiBold);
        if (st.activated)
            join();
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        if (!mDialog && PcUiTake(kPcUiAlt))
            codeKey(-1);
        if (!mDialog && PcUiTake(kPcUiBack)) {      // closes; the code typed so far is kept (UX1.md 2.1)
            mCodeSheet = false;
            sound(cUISoundInterface::kMenuCancel);
        }
        PcUiPopLayer();
    }

    /** The dialog up (mDialog): leave Online (Stay first), or an error. */
    void dialog()
    {
        if (mDialog == kDlgLeave) {
            static const char* const kButtons[2] = {"Stay", "Leave"};
            bool searching = PcHubGetQueue().state == kPcHubQueueSearching;
            int b = PcUiDialog("Leave Online?",
                               searching ? "This cancels your search." : "Your riders and settings are kept.",
                               kButtons, 2, 0, kPcUiToneInfo);
            if (b == 0) {
                mDialog = kDlgNone;
                sound(cUISoundInterface::kMenuCancel);
            } else if (b == 1) {
                mDialog = kDlgNone;
                sound(cUISoundInterface::kMenuSelect);
                leave();
            }
        } else if (mDialog == kDlgSignOut) {
            static const char* const kButtons[2] = {"Stay", "Sign out"};
            bool searching = PcHubGetQueue().state == kPcHubQueueSearching;
            int b = PcUiDialog("Sign out?", searching ? "This cancels your search, and this PC forgets your sign-in."
                                                      : "This PC forgets your sign-in. Your Riders list stays.",
                               kButtons, 2, 0, kPcUiToneInfo);
            if (b == 0) {
                mDialog = kDlgNone;
                sound(cUISoundInterface::kMenuCancel);
            } else if (b == 1) {
                mDialog = kDlgNone;
                sound(cUISoundInterface::kMenuSelect);
                if (searching)
                    PcHubQueueCancel();
                PcHubSignOut();                     // the sign-in screen follows (onUpdate)
                PcUiToast("Signed out", kPcUiToneInfo);
                HostLog("hub", "ui: sign out");
            }
        } else if (mDialog == kDlgError) {
            static const char* const kOk[1] = {"OK"};
            if (PcUiDialog(mDlgTitle, mDlgBody, kOk, 1, 0, kPcUiToneBad) >= 0) {
                mDialog = kDlgNone;
                sound(cUISoundInterface::kMenuSelect);
            }
        }
    }

    /** The docked search (top right) while another tab is up; a click goes back to Play. */
    void docked(const PcUiRect& safe)
    {
        const PcHubQueue& q = PcHubGetQueue();
        if (q.state != kPcHubQueueSearching)
            return;
        char text[64], clock[16];
        Clock(clock, sizeof clock, q.elapsedMs);
        snprintf(text, sizeof text, "Searching %s  -  %d of %d", clock, q.found, q.needed);
        float w = PcUiTextWidth(23.0f, text) + 44.0f + 36.0f;
        PcUiRect r = {safe.x + safe.w - w, 136.0f, w, 52.0f};
        float in = PcUiAppear("pill", 220.0f);
        r.x += (1.0f - in) * 80.0f;
        PcUiPanel(r, in);
        PcUiSpinner(r.x + 22.0f + 12.0f, r.y + 26.0f, 12.0f);
        PcUiText(r.x + 22.0f + 36.0f, r.y + 13.0f, 23.0f, kPcUiWhite, text, kPcUiBold);
        if (PcUiClicked(r))
            setTab(kTabPlay);
    }

    void build()
    {
        PcUiBegin();
        PcUiRect safe = PcUiSafe();
        float in = PcUiAppear("hub", 300.0f);
        in = 1.0f - (1.0f - in) * (1.0f - in);
        if (mLeaving) {
            float out = 1.0f - (mFrames - mLeaveFrame) / 12.0f;
            PcUiSetOpacity(out);
        }
        if (mSwapRank >= 0 && !mSwapFrame)
            mSwapFrame = mFrames;                   // a Change rider's swap shows in amber for a while
        if (PcUiFocusMoved())
            sound(cUISoundInterface::kMenuNavVertical);
        if (mTab == kTabPlay && !mLeaving)
            scene(safe, in);                        // round H4: your rider on the backdrop (a party's, later)
        else if (!mLeaving)
            PcHubSceneHide();                       // (leaving: the next screen shows its own scene, or onLoseFocus)
        chrome(safe, in);
        bool over = mSheet || mCodeSheet || mDialog;
        if (mTab == kTabPlay)
            play(safe, in);
        else if (mTab == kTabRiders)
            riders(safe, in), docked(safe);
        else
            profile(safe, in), docked(safe);
        if (mSheet)
            sheet(safe);
        if (mCodeSheet)
            codeSheet(safe);
        if (mDialog)
            dialog();
        if (!over && PcUiTake(kPcUiTabPrev))
            setTab(mTab - 1);
        if (!over && PcUiTake(kPcUiTabNext))
            setTab(mTab + 1);
        if (!over && mGrab < 0 && PcUiTake(kPcUiBack)) {
            if (mTab != kTabPlay) {
                sound(cUISoundInterface::kMenuCancel);
                setTab(kTabPlay);
            } else {
                mDialog = kDlgLeave;                // Back from the hub asks first (UX1.md 2.1: Stay is the default)
                sound(cUISoundInterface::kMenuSelect);
            }
        }
        // the prompt bar: only what works here
        const PcHubQueue& q = PcHubGetQueue();
        bool searching = q.state == kPcHubQueueSearching;
        int actions[5];
        const char* labels[5];
        int n = 0;
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
        if (mDialog) {
            actions[n] = kPcUiBack, labels[n++] = mDialog == kDlgLeave || mDialog == kDlgSignOut ? "Stay" : "OK";
        } else if (mCodeSheet) {
            actions[n] = kPcUiAlt, labels[n++] = "Delete";
            actions[n] = kPcUiBack, labels[n++] = "Close";
        } else if (mSheet) {
            actions[n] = kPcUiBack, labels[n++] = "Back";
        } else if (mTab == kTabPlay) {
            actions[n] = kPcUiAlt, labels[n++] = searching ? "Cancel search" : "Quick Match";
            actions[n] = kPcUiOption, labels[n++] = "Match options";
            actions[n] = kPcUiBack, labels[n++] = "Main menu";
        } else if (mTab == kTabRiders && mGrab >= 0) {
            labels[0] = "Drop";
            actions[n] = kPcUiBack, labels[n++] = "Cancel";
        } else if (mTab == kTabRiders) {
            labels[0] = "Move";
            actions[n] = kPcUiAlt, labels[n++] = "Change rider";
            actions[n] = kPcUiOption, labels[n++] = "Customize";
            actions[n] = kPcUiBack, labels[n++] = "Play";
        } else {
            actions[n] = kPcUiBack, labels[n++] = "Play";
        }
        PcUiPromptBar(mDialog ? "" : mCodeSheet && !PcUiHelp()[0] ? "On a keyboard, type the code." : PcUiHelp(),
                      actions, labels, n);
        PcUiEnd();
    }

    int mTab;
    bool mSheet;
    bool mCodeSheet;                ///< the code sheet (join by code) is up
    bool mLeaving;
    int mLeaveFrame;
    int mFrames;
    int mCreateReq, mJoinReq, mStatusReq;
    int mDialog;                    ///< kDlg*: the dialog up
    int mShownStatus;               ///< round H3: the status error whose popup was shown (statusPopup)
    int mRejoinReq;                 ///< round H3: the Rejoin Race request under way
    int mRejoinShown;               ///< round H6: the race whose Rejoin Race tile was last logged as shown
    char mDlgTitle[64];
    char mDlgBody[kPcHubTextMax];
    char mCode[kPcHubCodeLen + 1];  ///< the code typed so far (kept when the sheet closes)
    int mGrab;                      ///< the Riders card picked up (-1: none)
    PcHubRiders mWork;              ///< the order while a card is picked up (saved when it drops)
    int mFocused;                   ///< the Riders card with the focus (Change rider and Customize act on it)
    int mFocusRank;                 ///< the card focused when the tab opens (back from a hand-off), or -1
    int mSwapRank;                  ///< the card a Change rider's swap moved (amber for a while), or -1
    int mSwapFrame;
};

} // namespace

/** 1 when the setting online_ui picks the pc/ui screens (new, the default); h1: H1's pages. */
int PcHubNewUi(void)
{
    const char* v = PlatSetting("online_ui");
    return !(v && strcmp(v, "h1") == 0);
}

cUIState* PcHubNewPlay(cUIEngine* engine, int focus)
{
    return new ("cPCHubPlay", 0, 0) cPCHubPlay(engine, focus);
}
