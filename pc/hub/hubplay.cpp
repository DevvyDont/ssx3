// pc/hub/hubplay.cpp: the online hub on pc/ui: its frame and the Play tab (round UX2; docs/online/UX1.md sections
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
//   - Records (round LB3, fork issue #20): the leaderboards (pc/hub/hubrecords.cpp; HUB.md section 41);
//   - round R3 (RANKED.md 6.4, SOCIAL.md 6.3; HUB.md section 53): Quick Match and the Ranked tile share a row (two
//     tiles of 293), Match options under Quick Match, Create lobby and Join lobby share a row; the Ranked tile (the
//     ladder and your rank, the level gate's lock, the cooldown, a search's counts and window, the early start)
//     opens the ladder choice (Race or Showoff); the unranked offer's dialog; the Profile tab is the Profile view
//     (pc/hub/hubprofile.cpp), and open:rider:NAME (tests) another rider's profile sheet;
//   - round S3 (SOCIAL.md 6.1-6.3, 14; HUB.md section 55): the Friends tab (pc/hub/hubsocial.cpp), the invite banner
//     in R3b's place under the row (70 high), the party card above Online now, the tiles by party size (a member's
//     disabled with the words, a party of 2 the Ranked duo), the party in the hero shot;
//   - Back (Triangle / Y / Esc): closes the sheet, else Play from the other tabs, else the main menu (a search is
//     cancelled; UX3's dialog will ask first).
// Match found, Create lobby and Join lobby open round UX4's pc/ui screens (pc/hub/hublobby.cpp).
#include <stdio.h>
#include <string.h>
#define HOST 1
#include "hubpage.h"
#include "../textentry.h"
#include "hubui.h"
#include "fe/fecustom.h"
#include "fe/festate.h"
#include "fe/festatetransition.h"
#include "fe/keyboardpopup.h"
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
const char* const kTabs[] = {"Play", "Riders", "Records", "Friends", "Profile"};
enum { kTabPlay, kTabRiders, kTabRecords, kTabFriends, kTabProfile, kTabCount };   // round S3: Friends (social on)
/** The dialog up (PcUiDialog). */
enum { kDlgNone, kDlgLeave, kDlgError, kDlgSignOut, kDlgUnranked };

/**
 * Your level, for the header's chip, your name tag and the locked refusal: your profile's once it is read, else the
 * account's. Round R5B: the hub's GET /v1/me says level 0 ("none yet", HUB.md section 11), so on the real hub (the
 * first Windows run of hub_check.sh --ranked) your own slots were drawn empty, where the fake back end fills them.
 */
int MyLevel()
{
    const PcHubProfile* mine = PcHubGetProfile(0);
    return mine && mine->level > 0 ? mine->level : PcHubGetMe().level;
}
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
        : cFEState(engine), mTab(focus == 3 ? kTabRiders : kTabPlay), mSheet(false), mKeyboard(0),
          mKeyboardFriend(false), mRefocus(false),
          mLeaving(false), mLeaveFrame(0), mFrames(0), mCreateReq(0), mJoinReq(0), mStatusReq(0), mDialog(kDlgNone),
          mGrab(-1), mFocused(0), mFocusRank(-1), mSwapRank(-1), mSwapFrame(0)
    {
        mHashName = kPageId;
        mCode[0] = 0;
        mDlgTitle[0] = mDlgBody[0] = 0;
        mShownStatus = kPcHubOk;
        mRejoinReq = 0;
        mRejoinShown = 0;
        mColumnLogged = 0;          // round R3
        mRanked = false;
        mRankedReq = 0;
        mOfferTicket = 0;
        mRankedLogged[0] = 0;
        mRkSeen = false;            // round R3b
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

    /** Round LB3: the Records tab opens on board @p board (0: as it was left; "*": your bests). */
    void records(const char* board)
    {
        PcHubRecordsOpen(board && strcmp(board, "*") ? board : 0, board && !strcmp(board, "*"));
        if (mTab != kTabRecords)
            setTab(kTabRecords);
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
        if (!mKeyboard) {
            build();
        } else {            // round H7: under the game's keyboard only the prompt bar (pc/ui draws on top)
            PcUiBegin();
            static const int kPaste[] = {kPcUiAlt};
            static const char* const kPasteLabel[] = {"Paste"};
            PcUiPromptBar(mKeyboardFriend ? "Type the rider name of the friend to add. Ctrl+V pastes it."
                          : "On a keyboard, Ctrl+V pastes a code.", kPaste, kPasteLabel, 1);
            if (PcUiTake(kPcUiAlt))
                PlatTextPaste();                    // the bar's Paste clicked (a pad's Square: pc/textentry)
            PcUiEnd();
        }
    }

    /** Round H7: the lobby code's keyboard closed (HUB.md 22.5): a code joins; another text, the reason. */
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event)
    {
        if (event != cUIState::kONKEYBOARDEND && event != cUIState::kONKEYBOARDCANCEL) {
            cFEState::onWidgetEvent(widget, event);
            return;
        }
        cKeyboardPopup* kb = mKeyboard;
        PcTextEntryRulesEnd(kb);                    // round UX2: its rules end with it
        mKeyboard = 0;
        if (mKeyboardFriend) {                      // round S3: Add friend's rider name
            mKeyboardFriend = false;
            if (kb && event == cUIState::kONKEYBOARDEND && kb->mbAcceptText)
                PcHubFriendsTyped(kb->mszEditString);
            HostLog("hub", "ui: friends: add friend's keyboard %s", kb && kb->mbAcceptText ? "done" : "cancelled");
            return;
        }
        mRefocus = true;                            // back on Join lobby at the next build (pc/ui saw no items)
        if (!kb || event != cUIState::kONKEYBOARDEND || !kb->mbAcceptText) {
            HostLog("hub", "ui: the code's keyboard: cancelled");
            return;
        }
        char code[kPcHubCodeLen + 1];
        snprintf(mCode, sizeof mCode, "%s", kb->mszEditString);     // kept for the next try
        if (!PcHubCodeFrom(mCode, code)) {
            sound(cUISoundInterface::kMenuError);
            PcHubToastNow("A lobby code has six letters and digits.", kPcUiToneBad);
            HostLog("hub", "ui: the code's keyboard: not a code (%d characters)", (int)strlen(mCode));
            return;
        }
        snprintf(mCode, sizeof mCode, "%s", code);
        join();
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

    void join()
    {
        if ((int)strlen(mCode) != kPcHubCodeLen || mJoinReq)
            return;
        mJoinReq = PcHubLobbyJoin(mCode);           // (the keyboard's Accept played its sound)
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
        else if (e == kPcHubOldBuild) {
            char have[kPcHubTextMax], body[kPcHubTextMax + 40];     // round VS: both versions
            snprintf(body, sizeof body, "%s Update the game to play online.",
                     PcHubUpdateText(PcHubGetStatus().need, have, (int)sizeof have));
            error("Update needed", body);
        }
        else if (e == kPcHubDataMismatch)
            error("Game data differs", "Your game data (the disc, or a Track Pack's files) is not what SSX 3 Online "
                  "uses. Quick Match and lobbies are off until it matches.");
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
                error("Can't rejoin", ev.text[0] ? ev.text : "That event is over.");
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
        } else if (ev.kind == kPcHubReqQueue && ev.error && (ev.request == mRankedReq
                   || ev.error == kPcHubRankedLocked || ev.error == kPcHubRankedCooldown
                   || ev.error == kPcHubRankedOff || ev.error == kPcHubDuoRefused)) {
            mRankedReq = 0;                             // round R3: a ranked search refused, in ranked's words
            char why[kPcHubTextMax];                    // round R3b: the level it opens at, and yours
            snprintf(why, sizeof why, "%s", ev.text);
            if (ev.error == kPcHubRankedLocked && MyLevel() > 0 && MyLevel() < kPcHubRankedGate)
                snprintf(why, sizeof why, "Ranked opens at level %d. You are level %d: every online event earns XP.",
                         kPcHubRankedGate, MyLevel());
            error(ev.error == kPcHubRankedLocked ? "Ranked is locked" : ev.error == kPcHubRankedCooldown
                  ? "Ranked cooldown" : ev.error == kPcHubDuoRefused ? "Duo search refused"
                  : ev.error == kPcHubRankedOff ? "Ranked is off" : "Ranked search stopped", why);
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
        if (PcHubGetQueue().state == kPcHubQueueSearching) {    // (round R3: a ranked search's too)
            PcHubQueueCancel();
            PcHubToastNow("Search cancelled", kPcUiToneInfo);
            HostLog("hub", "ui: %s cancelled", PcHubGetQueue().ranked ? "ranked search" : "quick match");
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
        // round S3: the Friends tab (social on) with its count; where the count would reach the ping chip (4:3), a
        // dot in its place (SOCIAL.md 6.1)
        bool social = PcHubSocialOn() != 0;
        char friends[24];
        PcHubFriendsTabLabel(friends, sizeof friends, false);
        float tabsW = PcUiGlyphWidth(40.0f, kPcUiTabPrev) + 16.0f + PcUiGlyphWidth(40.0f, kPcUiTabNext);
        for (int i = 0; i < kTabCount; i++)
            if (i != kTabFriends || social)
                tabsW += PcUiTextWidth(34.0f, i == kTabFriends ? friends : kTabs[i]) + 26.0f;
        bool dot = social && PcHubFriendsWaiting() > 0 && x + tabsW > PingLeft(safe) - 16.0f;
        if (dot) {
            tabsW -= PcUiTextWidth(34.0f, friends) - PcUiTextWidth(34.0f, "Friends") - 18.0f;
            PcHubFriendsTabLabel(friends, sizeof friends, true);
        }
        // five tabs at 4:3: the row's font and gaps shrink until it clears the ping chip (down to 80 %)
        float fit = (PingLeft(safe) - 16.0f - x) / tabsW;
        fit = fit > 1.0f ? 1.0f : fit < 0.8f ? 0.8f : fit;
        const float ts = 34.0f * fit, gap = 26.0f * fit;
        x += PcUiGlyph(x, cy, 40.0f, kPcUiTabPrev, in) + 16.0f * fit;
        for (int i = 0; i < kTabCount; i++) {
            if (i == kTabFriends && !social)
                continue;
            const char* label = i == kTabFriends ? friends : kTabs[i];
            float w = PcUiTextWidth(ts, label);
            PcUiRect hit = {x - 6.0f, cy - 30.0f, w + 12.0f, 60.0f};
            if (PcUiClicked(hit) && i != mTab)
                setTab(i);
            unsigned int c = i == mTab ? kPcUiWhite : PcUiAlpha(0xFFFDF8EEu, 0.72f);
            PcUiText(x, cy - 0.5f * ts - 2.0f, ts, PcUiAlpha(c, in), label, kPcUiBold | kPcUiShadow);
            if (i == kTabFriends && dot)
                PcUiCircle(x + w + 7.0f, cy - 14.0f, 5.0f, PcUiAlpha(kPcUiOrange, in), 0, 0.0f);
            if (i == mTab) {
                PcUiRect line = {x, cy + 22.0f, w, 5.0f};
                PcUiBox(line, kPcUiOrange, kPcUiOrange, false, 0.0f, 0, 0.0f);
            }
            x += w + gap + (i == kTabFriends && dot ? 12.0f : 0.0f);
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
            const PcHubProfile* mine = PcHubGetProfile(0);    // round R5A: your level in your frame
            PcHubUiLevelFrame(chip.x + 20.0f + 14.0f, chip.y + 26.0f, 15.0f, MyLevel(), mine ? mine->frame : "plain",
                              in);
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

    /** Round S3: the ping chip's left edge (the tabs' room at 4:3), as chrome() places it. */
    static float PingLeft(const PcUiRect& safe)
    {
        const PcHubStatus& s = PcHubGetStatus();
        const PcHubMe& me = PcHubGetMe();
        float right = safe.x + safe.w;
        char ping[48];
        if (s.known && !s.error)
            snprintf(ping, sizeof ping, "%s, %d ms", s.region[0] ? s.region : "Auto", s.pingMs);
        else
            snprintf(ping, sizeof ping, "%s", s.known ? "Offline" : "Connecting");
        if (PcUiWidth() > 1500.0f && me.known)
            right -= PcUiTextWidth(23.0f, me.name) + 40.0f + 40.0f + 16.0f + 12.0f;
        return right - (PcUiTextWidth(23.0f, ping) + 40.0f + 22.0f + 12.0f);
    }

    void setTab(int tab)
    {
        if (tab == mTab || mGrab >= 0)
            return;
        if (((tab + kTabCount) % kTabCount) == kTabFriends && !PcHubSocialOn())
            tab += tab < mTab ? -1 : 1;             // round S3: no Friends tab without social (the features gate)
        mTab = (tab + kTabCount) % kTabCount;
        mSheet = false;
        sound(cUISoundInterface::kMenuNavHorizontal);
        HostLog("hub", "ui: tab %s", kTabs[mTab]);
        if (mTab == kTabRecords)
            PcHubRecordsOpen(0, false);             // round LB3: as it was left (its reads refresh when due)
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

    /** Round R3: @p size down to @p least until @p text fits @p width. */
    static float Fit(float size, float least, float width, const char* text)
    {
        while (size > least && PcUiTextWidth(size, text) > width)
            size -= 1.0f;
        return size;
    }

    /**
     * Round R3: a tile of the Play column's two-tile rows (SOCIAL.md 6.3), @p h high: the small line, the title and
     * up to two lines each shrunk to fit @p w; @p pips (0: none) slanted pips, @p found of them lime, before the first
     * line (a search's riders: counts, never names).
     */
    void halfTile(const char* id, float x, float y, float w, float h, const char* small, const char* title,
                  const char* const* lines, int flags, const char* help, PcUiItemState* out, float in, int pips,
                  int found)
    {
        const float padX = 24.0f, inner = w - 2.0f * padX;
        PcUiRect r = {x, y, w, h};
        PcUiItemState st = PcUiItem(id, r, flags, help);
        bool dis = (flags & kPcUiDisabled) != 0;
        float a = in * (dis ? 0.45f : 1.0f);
        PcUiRect shown = {x + 6.0f * st.focus, y, w, h};
        PcUiPanel(shown, a);
        PcUiFocusBox(shown, st.focus * in, st.shine, dis);
        float ty = y + 20.0f;
        unsigned int smallC = PcUiMix(kPcUiSmall, 0xFFEAF3FFu, st.focus);
        if (small) {
            PcUiText(shown.x + padX, ty, Fit(20.0f, 15.0f, inner, small), PcUiAlpha(smallC, a), small, kPcUiBold);
            ty += 28.0f;
        }
        float big = small ? 46.0f : 40.0f, ts = Fit(big, 28.0f, inner, title);
        PcUiText(shown.x + padX, ty + (big - ts) * 0.8f, ts, PcUiAlpha(kPcUiWhite, a), title, 0);
        ty += big * 1.1f + 4.0f;
        unsigned int bodyC = PcUiMix(kPcUiSoft, 0xFFEAF3FFu, st.focus);
        float bx = shown.x + padX;
        if (pips > 0) {
            float pw = pips > 2 ? 20.0f : 26.0f;
            for (int i = 0; i < pips; i++) {
                PcUiRect pip = {bx + i * pw, ty + 5.0f, pw - 6.0f, 16.0f};
                unsigned int c = i < found ? kPcUiLime : 0x38FFFFFFu;
                PcUiSlantBox(pip, PcUiAlpha(c, a), PcUiAlpha(c, a), 0.25f);
            }
            bx += pips * pw + 8.0f;
        }
        for (int i = 0; i < 2 && lines && lines[i]; i++) {
            if (!lines[i][0])
                continue;
            float room = inner - (bx - shown.x - padX);
            PcUiText(bx, ty, Fit(22.0f, 16.0f, room, lines[i]), PcUiAlpha(bodyC, a), lines[i], 0);
            ty += 26.0f;
            bx = shown.x + padX;
        }
        if (out)
            *out = st;
    }

    /** Round R3: your rank on @p ladder as a line ("Gold II", "Placement 3 / 5", "Unranked"). */
    static void RankText(const PcHubProfile* me, int ladder, char* out, int size)
    {
        const PcHubRank* r = me ? &me->ranks[ladder] : 0;
        if (r && r->state == kPcHubRankRanked && r->label[0])
            snprintf(out, size, "%s", r->label);
        else if (r && r->state == kPcHubRankPlacement)
            snprintf(out, size, "Placement %d / %d", r->played, r->of);
        else
            snprintf(out, size, "Unranked");
    }

    /**
     * Round R3: the Ranked tile (RANKED.md 4.1, 6.4): the ladder and your rank; the level gate's lock with the XP to
     * go; the cooldown; a search's ladder, time, riders found (counts, never names), the window and the early start.
     * Select opens the ladder choice, or cancels the ranked search.
     */
    void rankedTile(float x, float y, float w, float h, bool down, bool qmSearching, bool rkSearching, float in)
    {
        const PcHubQueue& q = PcHubGetQueue();
        PcHubProfileFetch(0, false);                // your level, ranks and cooldown (then once a minute)
        const PcHubProfile* me = PcHubGetProfile(0);
        // the season's gate as the service applies it (its "locked"; the alpha's level 5 when the ranks are unread)
        bool locked = me && (me->ranksKnown ? me->ranks[0].state == kPcHubRankLocked
                                            : me->level < kPcHubRankedGate);
        int cool = PcHubRankedCooldownS(), lad = rkSearching ? q.ladder : mRankedLadder;
        int party = PcHubSocialOn() ? PcHubPartySize() : 1;     // round S3: your party's size (1: solo)
        if (party == 2 && !rkSearching)
            lad = kPcHubLadderRace;                 // a duo rides Race only
        char small[64], l1[64], l2[64], clock[16], help[200], rank[32];
        const char* lines[2] = {l1, l2};
        l1[0] = l2[0] = 0;
        int flags = 0, pips = 0;
        const char* state = "idle";
        snprintf(help, sizeof help, "Ranked: Race (6 riders) or Showoff (1v1) on a ladder. Select picks one.");
        if (rkSearching) {
            Clock(clock, sizeof clock, q.elapsedMs);
            snprintf(small, sizeof small, "      %s  -  %s%s", lad ? "Showoff" : "Race", clock,
                     q.duo ? "  -  duo" : "");
            snprintf(l1, sizeof l1, "%d of %d", q.found, q.needed);
            pips = q.needed;
            if (q.state == kPcHubQueueFound)
                snprintf(l2, sizeof l2, "Found: starting");
            else if (q.earlyStartInMs >= 0)
                Clock(clock, sizeof clock, q.earlyStartInMs), snprintf(l2, sizeof l2, "Starts in %s", clock);
            else if (q.windowRp < 0)
                snprintf(l2, sizeof l2, "Any rank now");
            else
                snprintf(l2, sizeof l2, "Within %d RP of you", q.windowRp);
            snprintf(help, sizeof help, "Select cancels the ranked search. It shows how many riders it found, not "
                     "who.");
            state = "searching";
        } else if (party >= 3) {                    // round S3 (SOCIAL.md 6.2): ranked takes solos and duos
            snprintf(small, sizeof small, "PARTY OF %d", party);
            snprintf(l1, sizeof l1, "Ranked Race takes duos");
            snprintf(l2, sizeof l2, "Play Quick Match or a lobby");
            snprintf(help, sizeof help, "Ranked Race takes duos: parties of 3 or more play Quick Match and lobbies.");
            flags = kPcUiDisabled;
            state = "party";
        } else if (party == 2 && !PcHubPartyLeader()) {
            snprintf(small, sizeof small, "Race  -  duo");
            snprintf(l1, sizeof l1, "Your party leader");
            snprintf(l2, sizeof l2, "starts the search");
            snprintf(help, sizeof help, "Your party leader starts the search.");
            flags = kPcUiDisabled;
            state = "member";
        } else if (!me) {
            snprintf(small, sizeof small, "Race  -  Showoff");
            snprintf(l1, sizeof l1, "Reading your rank...");
            flags = kPcUiDisabled;
            snprintf(help, sizeof help, "Reading your level and ranks.");
            state = "loading";
        } else if (locked) {
            int toGo = PcHubXpTo(me->level, me->intoLevel, me->levelXp, kPcHubRankedGate);
            snprintf(small, sizeof small, "LOCKED");
            snprintf(l1, sizeof l1, "Opens at level %d", kPcHubRankedGate);
            snprintf(l2, sizeof l2, "%d XP to go", toGo);
            snprintf(help, sizeof help, "Ranked opens at level %d: %d XP to go. Every online match earns XP.",
                     kPcHubRankedGate, toGo);
            flags = kPcUiDisabled;
            state = "locked";
        } else if (cool > 0) {
            Clock(clock, sizeof clock, cool * 1000);
            snprintf(small, sizeof small, "COOLDOWN");
            snprintf(l1, sizeof l1, "Opens again in %s", clock);
            snprintf(l2, sizeof l2, "Both ladders");
            snprintf(help, sizeof help, "You left a ranked match (or missed its start): ranked opens again in %s.",
                     clock);
            flags = kPcUiDisabled;
            state = "cooldown";
        } else {
            RankText(me, lad, rank, sizeof rank);
            snprintf(small, sizeof small, "%s  -  %s", lad ? "Showoff" : "Race", rank);
            snprintf(l1, sizeof l1, "%s", party == 2 ? "Race with your duo" : "Race or Showoff");
            snprintf(l2, sizeof l2, "%s season", me->season[0] ? me->season : "This");
            if (party == 2)
                snprintf(help, sizeof help, "A ranked Race with a duo needs 4 riders in the queue. Select picks the "
                         "ladder.");
            if (down || qmSearching) {
                flags = kPcUiDisabled;
                snprintf(help, sizeof help, "%s", down ? "Not available right now." : "Cancel the search first.");
            }
        }
        PcUiItemState st;
        halfTile("rk", x, y, w, h, small, "Ranked", lines, flags, help, &st, in, pips, q.found);
        if (rkSearching)
            PcUiSpinner(x + 6.0f * st.focus + 24.0f + 11.0f, y + 20.0f + 11.0f, 11.0f);
        if (locked) {                               // a padlock at the tile's top right
            float lx = x + 6.0f * st.focus + w - 44.0f, ly = y + 22.0f;
            PcUiCircle(lx + 10.0f, ly + 6.0f, 8.0f, 0, PcUiAlpha(kPcUiMuted, in), 3.0f);
            PcUiRect body = {lx, ly + 8.0f, 20.0f, 16.0f};
            PcUiBox(body, PcUiAlpha(kPcUiMuted, in), PcUiAlpha(kPcUiMuted, in), false, 3.0f, 0, 0.0f);
        }
        if (st.activated) {
            sound(cUISoundInterface::kMenuSelect);
            if (rkSearching)
                startOrCancel();
            else
                openRanked();
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        char logLine[160];
        snprintf(logLine, sizeof logLine, "%s, %s%s%s", state, lad ? "showoff" : "race",
                 rkSearching ? ", " : "", rkSearching ? l1 : "");
        if (strcmp(logLine, mRankedLogged) != 0) {
            snprintf(mRankedLogged, sizeof mRankedLogged, "%s", logLine);
            HostLog("hub", "ui: play: ranked tile: %s  (%s; %s)", logLine, small, l2);
        }
        if (q.ranked && q.unrankedOffer && q.state == kPcHubQueueSearching && mOfferTicket != q.ticket
            && !mDialog) {
            mOfferTicket = q.ticket;                // "Race unranked with them?" once per search (RANKED.md 4.1)
            mDialog = kDlgUnranked;
            sound(cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: dialog: Race unranked?");
        }
    }

    void openRanked()
    {
        if (mRanked)
            return;
        mRanked = true;
        PcUiFocus(mRankedLadder ? "rl1" : "rl0");
        HostLog("hub", "ui: ranked: the ladder choice");
    }

    /** Round R3: the ladder choice (a sheet over the Play tab): Race or Showoff, your rank on each; Back closes. */
    void rankedSheet()
    {
        PcUiPushLayer("ranked");
        float in = PcUiAppear("ranked-sheet", 200.0f), w = PcUiWidth();
        PcUiRect dim = {0.0f, 0.0f, w, 1080.0f};
        PcUiBox(dim, PcUiAlpha(0xB00A0703u, in), PcUiAlpha(0xB00A0703u, in), false, 0.0f, 0, 0.0f);
        float pw = 780.0f;
        PcUiRect p = {0.5f * (w - pw), 236.0f + (1.0f - in) * 40.0f, pw, 500.0f};
        PcUiPanel(p, in);
        const PcHubProfile* me = PcHubGetProfile(0);
        PcUiText(p.x + 34.0f, p.y + 26.0f, 44.0f, PcUiAlpha(kPcUiWhite, in), "Ranked", 0);
        if (me && me->season[0])
            PcHubUiBadge(p.x + 34.0f + PcUiTextWidth(44.0f, "Ranked") + 16.0f, p.y + 52.0f, me->season, 0x40FFFFFFu,
                         kPcUiInk, in);
        PcUiTextWrap(p.x + 34.0f, p.y + 84.0f, pw - 68.0f, 20.0f, PcUiAlpha(kPcUiMuted, in),
                     "Pick a ladder. The search shows how many riders it found, not who. Leaving a ranked match "
                     "starts a cooldown on both ladders.", 0);
        static const char* const kNames[2] = {"Race", "Showoff"};
        static const char* const kSubs[2] = {"6 riders  -  an SSX 3 race course  -  AI fills in",
                                             "1v1  -  Slopestyle, Big Air or Super Pipe"};
        for (int l = 0; l < 2; l++) {
            char id[8], rank[32];
            snprintf(id, sizeof id, "rl%d", l);
            PcUiRect row = {p.x + 34.0f, p.y + 160.0f + l * 128.0f, pw - 68.0f, 114.0f};
            bool duo = PcHubSocialOn() && PcHubPartySize() == 2;    // round S3: a party of 2 rides Race as a duo
            int rowFlags = (l == mRankedLadder || (duo && !l) ? kPcUiDefault : 0) | (duo && l ? kPcUiDisabled : 0);
            PcUiItemState st = PcUiItem(id, row, rowFlags,
                                        duo && l ? "Ranked Showoff is solo."
                                        : duo ? "A ranked Race with a duo needs 4 riders in the queue."
                                        : l ? "Ranked Showoff: a 1v1 trick event." : "Ranked Race: six riders.");
            float ra = in * (duo && l ? 0.45f : 1.0f);
            PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
            PcUiBox(shown, PcUiAlpha(0x14FFFFFFu, ra), PcUiAlpha(0x08FFFFFFu, ra), false, -18.0f, 0, 0.0f);
            PcUiFocusBox(shown, st.focus * in, st.shine, duo && l);
            PcUiText(shown.x + 26.0f, shown.y + 18.0f, 36.0f, PcUiAlpha(kPcUiWhite, ra), kNames[l], kPcUiBold);
            PcUiText(shown.x + 26.0f, shown.y + 66.0f, 20.0f, PcUiAlpha(kPcUiSoft, ra), kSubs[l], 0);
            RankText(me, l, rank, sizeof rank);
            float cw = PcHubUiRankChipWidth(rank, kPcHubNoChange);
            PcHubUiRankChip(shown.x + shown.w - 26.0f - cw, shown.y + 34.0f, rank, kPcHubNoChange, ra);
            if (st.activated) {
                mRankedLadder = l;
                mRanked = false;
                sound(cUISoundInterface::kMenuSelect);
                // round S3: a party of 2's leader searches as a duo: the service takes the partner from the party
                mRankedReq = PcHubRankedStart(l, 0);
                HostLog("hub", "ui: ranked: searching %s%s: request %d", l ? "showoff" : "race",
                        duo ? " (a duo: the party)" : "", mRankedReq);
            }
        }
        PcUiText(p.x + 34.0f, p.y + p.h - 46.0f, 18.0f, PcUiAlpha(kPcUiMuted, in),
                 PcHubSocialOn() && PcHubPartySize() == 2 ? "With your party: a duo, two riders as one entry."
                 : PcHubSocialOn() ? "Duos: a party of two searches Ranked Race together."
                                   : "Duos (two riders as one entry) come with parties.", 0);
        if (PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption)) {
            mRanked = false;
            sound(cUISoundInterface::kMenuCancel);
        }
        PcUiPopLayer();
    }

    /** The Play tab. */
    /**
     * Round H4: the party's riders right of the Play column: today you, your first pick in your career gear. Round
     * H4C: the lobby's hero shot, you framed between the Play column and the Online now card. @p tags: the name tags'
     * opacity.
     */
    void scene(const PcUiRect& safe, float in, float tags)
    {
        const PcHubMe& me = PcHubGetMe();
        const PcHubRiders& r = PcHubGetRiders();
        PcHubSceneRider sr;
        memset(&sr, 0, sizeof sr);
        sr.character = r.rank[0].character;
        sr.name = me.known && me.name[0] ? me.name : "You";
        sr.sub = PcHubCharacterName(r.rank[0].character);
        sr.level = MyLevel();
        sr.slot = 0;
        sr.you = true;
        PcUiRect frame = PcHubSceneHeroFrame(safe.x + 640.0f + 24.0f, safe.x + safe.w - 400.0f - 24.0f);
        PcHubSceneRider party[kPcHubSlots];      // round S3: the party's riders around you (SOCIAL.md 6.2)
        char sub[kPcHubSlots][48];
        int n = PcHubSocialOn() ? PcHubPartyScene(party, sub, kPcHubSlots) : 0;
        // round R5A: every tag below the tab row (its underline ends at y 129), alone too: at 4:3 the hero stands
        // under the tabs, and your tag sat on "Records / Friends / Profile"
        const float tagTop = 140.0f;
        if (n >= 2) {                           // a tag that would show under the column or the right column: none
            PcUiRect avoid[2] = {{safe.x, 150.0f, 640.0f, 1080.0f - 278.0f},
                                 {safe.x + safe.w - 400.0f, 130.0f, 400.0f, 1080.0f - 258.0f}};
            PcHubSceneHero(party, n, frame, -1, tags, tagTop, avoid, 2);
            return;
        }
        PcHubSceneHero(&sr, 1, frame, -1, tags, tagTop);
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
            // round HUI (fork issue #85): the event's words (any event rejoins), not a race's or its number
            snprintf(body, sizeof body, "Your event is still on: AUTO rides for you");
            float rh = tile("rj", x, y, w, 0, "Rejoin event", 40.0f, body, kPcUiDefault,
                            "Back into your event: it loads, catches up, and you take over from AUTO.", &st, in);
            if (st.activated && !mRejoinReq) {
                sound(cUISoundInterface::kMenuSelect);
                mRejoinReq = PcHubRejoin();
                HostLog("hub", "ui: rejoin race %d: request %d", PcHubGetMe().activeRace, mRejoinReq);
            }
            y += rh + 14.0f;
        }
        // round R3 (SOCIAL.md 6.3's layout): Quick Match and Ranked as one row of two tiles, Match options under
        // Quick Match, Create lobby and Join lobby as one row: with Rejoin and S3's invite banner (70 high) the
        // column ends at about y 791, clear of the toasts' foot (948)
        const float half = 0.5f * (w - 14.0f), rowH = 172.8f, lobbyH = 127.2f;
        bool qmSearching = searching && !q.ranked, rkSearching = searching && q.ranked;
        // round S3 (SOCIAL.md 6.2): a party member's tiles wait for the leader (the search's Cancel still works)
        bool member = PcHubSocialOn() && PcHubInParty() && !PcHubPartyLeader();
        int qmFlags = kPcUiDefault | (down || rkSearching || (member && !qmSearching) ? kPcUiDisabled : 0);
        const char* qmHelp = down ? "Not available right now."
                             : member && !qmSearching ? "Your party leader starts the search."
                             : rkSearching ? "Cancel the ranked search first."
                             : qmSearching ? "Select cancels the search. You can keep browsing while it runs."
                             : !PcHubEventTrick(choice.mode)
                                 ? "Find five riders. AI riders fill the empty spots after a minute."
                             : choice.format == kPcHubFormatShowoff ? "Find a rival for a 1v1 (no AI in trick events)."
                                                                    : "Find 2-6 riders (no AI in trick events).";
        const char* lines[2] = {body, 0};
        if (qmSearching) {
            Clock(clock, sizeof clock, q.elapsedMs);
            if (q.state == kPcHubQueueFound) {
                snprintf(small, sizeof small, "      Found  -  %s", clock);
                snprintf(body, sizeof body, "%d of %d: starting", q.found, q.needed);
            } else if (q.aiFillInMs >= 0) {
                Clock(fill, sizeof fill, q.aiFillInMs);
                snprintf(small, sizeof small, "      %s  -  AI in %s", clock, fill);
                snprintf(body, sizeof body, "%d of %d", q.found, q.needed);
            } else {
                snprintf(small, sizeof small, "      Searching %s", clock);
                snprintf(body, sizeof body, "%d of %d", q.found, q.needed);
            }
        } else {
            if (PcHubEventTrick(choice.mode))   // round OL1b: the event and its format ("Big Air  -  Jam")
                snprintf(small, sizeof small, "%s  -  %s", PcHubEventName(choice.mode),
                         choice.format == kPcHubFormatShowoff ? "1v1" : "Jam");
            else
                snprintf(small, sizeof small, "Race  -  6 riders");
            snprintf(body, sizeof body, "%s  -  Auto", kPools[choice.pool % 3]);
            if (PcHubSocialOn() && PcHubInParty()) {    // round S3: the party's search (the leader's)
                snprintf(small, sizeof small, "Party of %d", PcHubPartySize());
                snprintf(body, sizeof body, "%s", member ? "The leader starts it" : "Find match");
            }
        }
        halfTile("qm", x, y, half, rowH, small, "Quick Match", lines, qmFlags, qmHelp, &st, in,
                 qmSearching ? q.needed : 0, q.found);
        if (qmSearching)
            PcUiSpinner(x + 6.0f * st.focus + 24.0f + 11.0f, y + 20.0f + 11.0f, 11.0f);
        if (st.activated) {
            sound(cUISoundInterface::kMenuSelect);
            startOrCancel();
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        // round R3b: a ranked search that starts while this tab is up (a party leader's, the tests') or that is on
        // when it opens (back from a called-off match) takes the focus to its tile, not the disabled Quick Match
        if (rkSearching && !mRkSeen && !mDialog && !mRanked && !mSheet && !PcHubProfileSheetShown())
            PcUiFocus("rk");
        mRkSeen = rkSearching;
        rankedTile(x + half + 14.0f, y, half, rowH, down, qmSearching, rkSearching, in);
        y += rowH + 14.0f;
        bool over = mSheet || mKeyboard || mDialog || mRanked || PcHubProfileSheetShown() || PcHubSocialOverlayShown();
        if (PcHubSocialOn()) {          // round S3: the invite banner (SOCIAL.md 6.3: the newest, 70 high)
            float bh = PcHubInviteBanner(x, y, w, in, over);
            if (bh > 0.0f)
                y += bh + 14.0f;
        }
        // Match options: a small button that opens the sheet
        {
            float bw = PcUiTextWidth(23.0f, "Match options") + 44.0f + 30.0f;
            PcUiRect r = {x, y, bw, 52.0f};
            PcUiItemState b = PcUiItem("mo", r, down || member ? kPcUiDisabled : 0,
                                       member ? "Your party leader picks the match options."
                                              : "Mode, track pool and region for Quick Match.");
            float a = in * (down || member ? 0.45f : 1.0f);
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
        bool busy = down || searching || member;
        const char* why = down ? "Not available right now." : searching ? "Cancel the search first."
                          : "Your party leader makes the lobby.";
        const char* clLines[2] = {"Private, with a code", 0};
        halfTile("cl", x, y, half, lobbyH, 0, "Create lobby", clLines, busy ? kPcUiDisabled : 0,
                 busy ? why : "Host a private lobby and pick the tracks.", &st, in, 0, 0);
        if (st.activated && !mCreateReq) {
            sound(cUISoundInterface::kMenuSelect);
            mCreateReq = PcHubLobbyCreate(PcHubGetLobbyChoices());
            HostLog("hub", "ui: create lobby: request %d", mCreateReq);
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        const char* jlLines[2] = {"A friend's code", 0};
        halfTile("jl", x + half + 14.0f, y, half, lobbyH, 0, "Join lobby", jlLines, busy ? kPcUiDisabled : 0,
                 member && !down && !searching ? "Leave your party to join another lobby." : busy ? why
                 : mCode[0] ? "Join with a 6-character code (yours is kept)."
                            : "Join with a 6-character code.",
                 &st, in, 0, 0);
        if (st.activated) {
            sound(cUISoundInterface::kMenuSelect);
            mKeyboard = PcHubCodeKeyboard(this, mCode);     // round H7: the game's keyboard (HUB.md 22.5)
            HostLog("hub", "ui: join with a code");
        } else if (!busy && !mKeyboard && PcHubTestOpen("code")) {
            mKeyboard = PcHubCodeKeyboard(this, mCode);     // round UX2: SSX3_HUB_TEST's open:code (frames)
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        y += lobbyH + 14.0f;
        if (mColumnLogged != (int)y) {      // round R3: the column's foot, for the frame dumps' checks
            mColumnLogged = (int)y;
            HostLog("hub", "ui: play: the column ends at y %d (the toasts' foot: 948)", mColumnLogged);
        }
        // Online now
        float sx = safe.x + safe.w - 400.0f + (1.0f - in) * 60.0f;
        float sideIn = mSheet ? in * (1.0f - PcUiAppear("sheet-over", 150.0f)) : in;
        char line[64];
        PcUiRect side = {sx, 140.0f, 400.0f, 0.0f};
        if (PcHubSocialOn()) {          // round S3: the party card on top of the right column (SOCIAL.md 6.2)
            float ph = PcHubPartyCard(sx, side.y, 400.0f, sideIn, over);
            if (ph < 0.0f) {            // the alone tile's Invite: the Friends tab's online friends
                ph = -ph;
                setTab(kTabFriends);
            }
            side.y += ph + 14.0f;
        }
        float ty = side.y + 20.0f;
        const char* news = s.known ? (s.message[0] ? s.message : "Track Packs tracks are in the Quick Match pool "
                                                                  "when all six riders have them.") : "Connecting...";
        if (s.known && !s.error)
            snprintf(line, sizeof line, "%d riders  -  %d events", s.ridersOnline, s.racesRunning);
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
        if (over)
            return;
        if (member && !searching && PcUiTake(kPcUiAlt)) {   // round S3: the leader starts the party's search
            sound(cUISoundInterface::kMenuError);
            PcHubToastNow("Your party leader starts the search.", kPcUiToneInfo);
        }
        if (!down && PcUiTake(kPcUiAlt)) {          // Square anywhere on the tab: Quick Match (or its cancel)
            sound(cUISoundInterface::kMenuSelect);
            startOrCancel();
        }
        if (!down && !member && PcUiTake(kPcUiOption))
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
        // round OL1b: the event (a race or a trick event; Free Ride is private lobbies' only) and a trick event's
        // format; Quick Match plays the defaults (PcHubRulesDefault: HUB.md section 25)
        bool trick = PcHubEventTrick(q.mode) != 0;
        char mode[48];
        if (trick)
            snprintf(mode, sizeof mode, "%s  -  %s", PcHubEventName(q.mode), PcHubFormatName(q.format));
        else
            snprintf(mode, sizeof mode, "%s", PcHubEventName(q.mode));
        const char* labels[4] = {"Mode", "Format", "Track pool", "Region"};
        const char* values[4] = {mode, PcHubFormatName(q.format), kPools[q.pool % 3], "Auto"};
        const char* helps[4] = {trick ? (q.mode == kPcHubEventSlopestyle ? "Slopestyle: one heat, the best score wins."
                                         : "Two heats; the best heat counts.")
                                      : "A race: one heat, six riders, contact on.",
                                q.format == kPcHubFormatShowoff ? "Showoff: a 1v1 with contact, one shared clock."
                                                                : "Jam: 2-6 riders, ghosted, each their own clock.",
                                kPoolHelp[q.pool % 3], "Auto picks the lowest ping."};
        const char* ids[4] = {"om", "of", "op", "or"};
        float y = r.y + 140.0f;
        for (int i = 0; i < 4; i++) {
            if (i == 1 && !trick)
                continue;                       // hidden when it does not apply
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
            if (flip && i == 0) {
                q.mode = (q.mode + 4 + flip) % 4;       // race, Slopestyle, Big Air, Super Pipe
                PcHubSetQueueChoices(q);
                sound(cUISoundInterface::kMenuNavHorizontal);
                HostLog("hub", "ui: quick match mode %s", PcHubEventName(q.mode));
            } else if (flip && i == 1) {
                q.format = q.format == kPcHubFormatShowoff ? kPcHubFormatJam : kPcHubFormatShowoff;
                PcHubSetQueueChoices(q);
                sound(cUISoundInterface::kMenuNavHorizontal);
                HostLog("hub", "ui: quick match format %s", PcHubFormatName(q.format));
            } else if (flip && i == 2) {
                q.pool = (q.pool + 3 + flip) % 3;
                PcHubSetQueueChoices(q);
                sound(cUISoundInterface::kMenuNavHorizontal);
                HostLog("hub", "ui: track pool %s", kPools[q.pool]);
            } else if (flip) {
                sound(cUISoundInterface::kMenuError);   // one region for now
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
            PcHubToastNow("Order saved", kPcUiToneInfo);
        }
        sound(cUISoundInterface::kMenuSelect);
    }

    /** The Riders tab: the rule in one line, the six picks as cards; pick up and move, Change rider, Customize. */
    void riders(const PcUiRect& safe, float in)
    {
        const PcHubRiders& rd = mGrab >= 0 ? mWork : PcHubGetRiders();
        float x = safe.x + (1.0f - in) * -60.0f, y = 186.0f;
        float iw = safe.w < 980.0f ? safe.w : 980.0f;
        const char* rule = "Your six riders, in order. Each online event gives you your highest pick that nobody "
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
            PcHubToastNow(alt ? "Cancel the search to change a rider." : "Cancel the search to customize.",
                      kPcUiToneInfo);
        } else if (alt) {
            sound(cUISoundInterface::kMenuSelect);
            go(PcHubChangeRider(mpEngine, mFocused));
        } else if (opt) {
            sound(cUISoundInterface::kMenuSelect);
            go(PcHubCustomize(mpEngine, mFocused, kPcHubFromRidersTab, mCtrlBits));
        }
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
                PcHubToastNow("Signed out", kPcUiToneInfo);
                HostLog("hub", "ui: sign out");
            }
        } else if (mDialog == kDlgUnranked) {      // round R3: the unranked offer (RANKED.md 4.1)
            static const char* const kButtons[2] = {"Keep searching", "Race unranked"};
            int b = PcUiDialog("Race unranked?", "Only one other rider is searching this ladder. Race them now, "
                               "unranked (no RP), or keep searching.", kButtons, 2, 0, kPcUiToneInfo);
            if (b >= 0) {
                mDialog = kDlgNone;
                sound(b ? cUISoundInterface::kMenuSelect : cUISoundInterface::kMenuCancel);
                if (b == 1 && PcHubGetQueue().unrankedOffer)
                    PcHubRankedUnranked();
                HostLog("hub", "ui: the unranked offer: %s", b ? "taken" : "kept searching");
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
        snprintf(text, sizeof text, "%s %s  -  %d of %d", q.ranked ? "Ranked" : "Searching", clock, q.found,
                 q.needed);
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
        if (mRefocus) {                             // round H7: after the code's keyboard, Join lobby keeps the focus
            PcUiFocus("jl");
            mRefocus = false;
        }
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
        // round H4: your rider on the backdrop (a party's, later); round R5B: no tags under a rider's sheet or a
        // social sheet (their headers cover the tags' row, and a tag showed through as a ghost line)
        if (mTab == kTabPlay && !mLeaving)
            scene(safe, in, PcHubProfileSheetShown() || PcHubSocialOverlayShown() ? 0.0f : in);
        else if (!mLeaving)
            PcHubSceneHide();                       // (leaving: the next screen shows its own scene, or onLoseFocus)
        chrome(safe, in);
        PcHubSocialInLobby(false);                  // round S3: an invite's toast needs no "Answer in the hub" here
        bool over = mSheet || mDialog || mRanked || PcHubProfileSheetShown() || PcHubSocialOverlayShown();
        if (mTab == kTabFriends && !PcHubSocialOn())
            setTab(kTabPlay);                       // round S3: the service turned social off (the features gate)
        if (PcHubSocialTakeOpenFriends() && PcHubSocialOn())
            setTab(kTabFriends);                    // the party card's Invite
        if (mTab == kTabPlay)
            play(safe, in);
        else if (mTab == kTabRiders)
            riders(safe, in), docked(safe);
        else if (mTab == kTabRecords) {             // round LB3: clear of the docked search (y 136 .. 188)
            PcUiRect area = {safe.x + (1.0f - in) * -60.0f, 198.0f, safe.w, 1080.0f - 128.0f - 12.0f - 198.0f};
            PcHubRecordsBuild(area, in, true);
            docked(safe);
        } else if (mTab == kTabFriends) {           // round S3: the Friends tab (pc/hub/hubsocial.cpp)
            PcUiRect area = {safe.x + (1.0f - in) * -60.0f, 198.0f, safe.w, 1080.0f - 128.0f - 12.0f - 198.0f};
            if (PcHubFriendsTab(area, in, over) == kPcHubFriendsKeyboard && !mKeyboard) {
                mKeyboard = PcHubNameKeyboard(this, "");    // Add friend: a rider name on the game's keyboard
                mKeyboardFriend = true;
            }
            docked(safe);
        } else {                                    // round R3: the Profile view (pc/hub/hubprofile.cpp)
            PcUiRect area = {safe.x + (1.0f - in) * -60.0f, 198.0f, safe.w, 1080.0f - 128.0f - 12.0f - 198.0f};
            if (PcHubProfileTab(area, in, over) == kPcHubProfileSignOut && !mDialog) {
                mDialog = kDlgSignOut;              // round H5: asks first (UX1.md 2.2: the safe button first)
                sound(cUISoundInterface::kMenuSelect);
            }
            docked(safe);
        }
        char arg[24];
        if (!over && PcHubTestOpenArg("rider", arg, sizeof arg))   // round R3: open:rider:NAME (me: yours)
            PcHubProfileSheetOpen(strcmp(arg, "me") ? arg : 0, "SSX3_HUB_TEST");
        if (!over && PcHubTestOpen("ranked") && mTab == kTabPlay)
            openRanked();                           // round R3: open:ranked, the ladder choice (frames)
        if (!over && PcHubTestOpen("profile"))
            setTab(kTabProfile);
        if (!over && PcHubTestOpen("friends"))      // round S3: open:friends, open:social:WHAT (frames)
            setTab(kTabFriends);
        if (!over && PcHubTestOpenArg("social", arg, sizeof arg))
            PcHubSocialTestOpen(arg);
        if (!over && PcHubTestOpen("records"))      // round LB3: SSX3_HUB_TEST's open:records / open:bests
            records(0);
        if (!over && PcHubTestOpen("bests"))
            records("*");
        if (mSheet)
            sheet(safe);
        if (mRanked)
            rankedSheet();                          // round R3
        PcHubProfileSheetBuild();                   // round R3: another rider's profile, when one is open
        PcHubSocialOverlays();                      // round S3: the social sheets and dialogs, over all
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
            actions[n] = kPcUiBack, labels[n++] = mDialog == kDlgLeave || mDialog == kDlgSignOut ? "Stay"
                                                  : mDialog == kDlgUnranked ? "Keep searching" : "OK";
        } else if (PcHubSocialOverlayShown()) {    // round S3
            n = PcHubSocialOverlayPrompts(actions, labels, 5);
        } else if (PcHubProfileSheetShown()) {     // round R3
            n = PcHubProfileSheetPrompts(actions, labels, 5);
        } else if (mSheet || mRanked) {
            actions[n] = kPcUiBack, labels[n++] = "Back";
        } else if (mTab == kTabPlay) {
            actions[n] = kPcUiAlt, labels[n++] = searching ? "Cancel search" : "Quick Match";   // (R3: any search)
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
        } else if (mTab == kTabRecords) {           // round LB3
            n = PcHubRecordsPrompts(actions, labels, 4);
            actions[n] = kPcUiBack, labels[n++] = "Play";
        } else if (mTab == kTabFriends) {           // round S3
            n = PcHubFriendsPrompts(actions, labels, 4);
            actions[n] = kPcUiBack, labels[n++] = "Play";
        } else {                                    // round R3: the Profile tab's (Select, Order, Matches)
            n = PcHubProfileTabPrompts(actions, labels, 4);
            if (!PcHubProfileTabBack())
                actions[n] = kPcUiBack, labels[n++] = "Play";
        }
        PcUiPromptBar(mDialog ? "" : PcUiHelp(), actions, labels, n);
        PcHubReturnTop();   // round LS: back from a race, its results dissolving over the page's first frames
        PcUiEnd();
    }

    int mTab;
    bool mSheet;
    cKeyboardPopup* mKeyboard;      ///< round H7: the game's keyboard up for a lobby code (0: none)
    bool mKeyboardFriend;           ///< round S3: the keyboard is Add friend's (a rider name)
    bool mRefocus;                  ///< round H7: the keyboard closed: the next build focuses Join lobby
    bool mLeaving;
    int mLeaveFrame;
    int mFrames;
    int mCreateReq, mJoinReq, mStatusReq;
    int mDialog;                    ///< kDlg*: the dialog up
    int mShownStatus;               ///< round H3: the status error whose popup was shown (statusPopup)
    int mRejoinReq;                 ///< round H3: the Rejoin Race request under way
    int mRejoinShown;               ///< round H6: the race whose Rejoin Race tile was last logged as shown
    int mColumnLogged;              ///< round R3: the Play column's foot as last logged
    bool mRanked;                   ///< round R3: the ladder choice is up
    int mRankedReq;                 ///< round R3: the ranked search's request under way
    int mOfferTicket;               ///< round R3: the search whose unranked offer was shown
    char mRankedLogged[160];        ///< round R3: the Ranked tile's state as last logged
    bool mRkSeen;                   ///< round R3b: a ranked search was on at the last frame (its start moves focus)
    static int mRankedLadder;       ///< round R3: the ladder last picked (kept between visits)
    char mDlgTitle[64];
    char mDlgBody[kPcHubTextMax];
    char mCode[kPcHubCodeLen + 2];  ///< the code typed last (with its dash; kept for the next try)
    int mGrab;                      ///< the Riders card picked up (-1: none)
    PcHubRiders mWork;              ///< the order while a card is picked up (saved when it drops)
    int mFocused;                   ///< the Riders card with the focus (Change rider and Customize act on it)
    int mFocusRank;                 ///< the card focused when the tab opens (back from a hand-off), or -1
    int mSwapRank;                  ///< the card a Change rider's swap moved (amber for a while), or -1
    int mSwapFrame;
};

int cPCHubPlay::mRankedLadder = kPcHubLadderRace;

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
