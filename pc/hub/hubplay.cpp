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
//   - round MM (HUB.md section 57): one Play tile (Confirm opens Matchmaking; it shows the last picks; Square
//     anywhere on the tab searches them again) in the place of Quick Match, the Ranked tile and Match options; the
//     Matchmaking sheet (one list, casual and ranked merged: tick Race, Jam or Showoff, each with your rank in its
//     rating; the trick events Jam and Showoff draw; Search: every pick at once, the first match found wins; a ranked
//     search, the separate ranked queue's, still shows on the tile); while searching the tile is the search (a row per
//     pick, Cancel, Change picks) and the other tabs show a strip under the tab row; Create lobby and Join lobby as
//     two smaller tiles, then the party line (alone; a party's card stays on the right);
//   - round URC (RANKED.md 19): the chips' Freestyle rating (Jam and Showoff; round LM: was Trick), none with Show
//     ranks off
//     (PcHubShowRanks); a Quick Match cooldown's refusal in its own words; the lobby tiles without their subtitles
//     (the user's trimmed mockup: the help line says what each does);
//   - round SP (HUB.md section 68): a party's search and its Play tile's chips hold only what the party can play
//     (PcHubPartyPicks: no Showoff); the rider's own Showoff tick stays for when they are alone again;
//   - Back (Triangle / Y / Esc): closes the sheet, else Play from the other tabs, else the main menu (a search is
//     cancelled; UX3's dialog will ask first).
// Match found, Create lobby and Join lobby open round UX4's pc/ui screens (pc/hub/hublobby.cpp).
#include <stdio.h>
#include <string.h>
#define HOST 1
#include "hubpage.h"
#include "../textentry.h"
#include "hubui.h"
#include "hubach.h"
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
int cListNode_isSentinel(cListNode*) __asm__("isSentinel__9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag) __asm__("playFrame__9cUIScreenUsi");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
int cUIScreen_getFrameByLabel(cUIScreen* self, int hash) __asm__("getFrameByLabel__9cUIScreenUi");
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

/** The page's id: the PS2's online menu (cFECustom::getPrevState(9) builds the main menu offline), as H1's hub. */
const int kPageId = 9;
const char* const kTabs[] = {"Play", "Riders", "Records", "Replays", "Friends", "Profile"};
/** The tabs (round S3: Friends, with social on; round RP3: Replays). */
enum { kTabPlay, kTabRiders, kTabRecords, kTabReplays, kTabFriends, kTabProfile, kTabCount };
/** The dialog up (PcUiDialog). */
enum { kDlgNone, kDlgLeave, kDlgError, kDlgSignOut, kDlgUnranked, kDlgLate };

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
/** Round MM: a search's rows (one per pick; a casual Jam or Showoff once for all its trick events). */
struct SearchRow {
    bool ranked;
    int kind;                   ///< ranked: PcHubLadder; casual: 0 Race, 1 Jam, 2 Showoff
    int found, needed;
    int earlyStartInMs;
    bool matched;               ///< a found search's pick that matched
};
const char* const kCasualNames[3] = {"Race", "Jam", "Showoff"};
const char* const kCasualTags[3] = {"6 riders", "2-6 riders", "1v1"};
const int kCasualBits[3] = {kPcHubPickRace, kPcHubPickJam, kPcHubPickShowoff};
const char* const kEventNames[3] = {"Slopestyle", "Big Air", "Super Pipe"};

/** Round MM: "A", a dot, "B" at @p size (a line's two parts; B may be 0 or empty). @return its width */
float DotWidth(float size, const char* a, const char* b)
{
    return PcUiTextWidth(size, a) + (b && *b ? size * 0.9f + PcUiTextWidth(size, b) : 0.0f);
}

/** Round MM: draws DotWidth's line at (@p x, @p y), A in @p ca, the dot and B in @p cb. @return its width */
float DotText(float x, float y, float size, unsigned int ca, unsigned int cb, const char* a, const char* b, int flags)
{
    float w = PcUiText(x, y, size, ca, a, flags);
    if (!b || !*b)
        return w;
    PcUiCircle(x + w + size * 0.45f, y + size * 0.56f, size * 0.1f, cb, 0, 0.0f);
    return w + size * 0.9f + PcUiText(x + w + size * 0.9f, y, size, cb, b, flags);
}

/** Round MM: a casual pick's row kind (0 Race, 1 Jam, 2 Showoff). */
int CasualKind(const PcHubQueuePick& p)
{
    return p.format == kPcHubFormatShowoff ? 2 : p.format == kPcHubFormatJam ? 1 : 0;
}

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
        : cFEState(engine), mTab(focus == 3 ? kTabRiders : focus == kPcHubFocusReplays ? kTabReplays : kTabPlay),
          mKeyboard(0), mKeyboardFriend(false), mKeyboardReplay(false), mRefocus(false),
          mLeaving(false), mLeaveFrame(0), mFrames(0), mCreateReq(0), mJoinReq(0), mStatusReq(0), mDialog(kDlgNone),
          mGrab(-1), mFocused(0), mFocusRank(-1), mSwapRank(-1), mSwapFrame(0), mMatch(false),
          mTabsX(0.0f), mWasSearching(false), mFocusPlay(false), mFocusChange(false), mFocusCancel(false),
          mFocusSearch(false), mMatchCanTick(false), mMatchCanSearch(false)
    {
        mHashName = kPageId;
        mCode[0] = 0;
        mDlgTitle[0] = mDlgBody[0] = mLateText[0] = 0;
        mShownStatus = kPcHubOk;
        mRejoinReq = 0;
        mRejoinShown = 0;
        mColumnLogged = 0;          // round R3
        mSearchReq = 0;
        mSearchRanked = false;
        mOfferTicket = 0;
        mPlayLogged[0] = mMatchLogged[0] = 0;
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
                          : mKeyboardReplay ? "Type a replay code. Ctrl+V pastes it."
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
        if (mKeyboardReplay) {                      // round RP3: a replay's code (the Replays tab)
            mKeyboardReplay = false;
            if (kb && event == cUIState::kONKEYBOARDEND && kb->mbAcceptText)
                PcHubReplaysTyped(kb->mszEditString);
            HostLog("hub", "ui: replays: the code's keyboard %s", kb && kb->mbAcceptText ? "done" : "cancelled");
            return;
        }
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
                  "uses. Matchmaking and lobbies are off until it matches.");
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
        } else if (ev.request && (ev.request == mCreateReq || ev.request == mJoinReq)) {
            // (round K15: request 0 is the service's own, the event stream's GET /v1/me as it connects: with a status
            // call on its way it passed for a lobby made, and an empty lobby opened)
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
        } else if (ev.kind == kPcHubReqQueue && ev.error && ((ev.request == mSearchReq && mSearchRanked)
                   || ev.error == kPcHubRankedLocked || ev.error == kPcHubRankedCooldown
                   || ev.error == kPcHubRankedOff || ev.error == kPcHubDuoRefused)) {
            // round URC (RANKED.md 19.3): a Quick Match search's cooldown (a second leave in a day) is matchmaking's
            bool ranked = ev.request == mSearchReq && mSearchRanked;
            mSearchReq = 0;                             // round R3: a ranked search refused, in ranked's words
            char why[kPcHubTextMax];                    // round R3b: the level it opens at, and yours
            snprintf(why, sizeof why, "%s", ev.text);
            if (ev.error == kPcHubRankedLocked && MyLevel() > 0 && MyLevel() < kPcHubRankedGate)
                snprintf(why, sizeof why, "Ranked opens at level %d. You are level %d: every online event earns XP.",
                         kPcHubRankedGate, MyLevel());
            error(ev.error == kPcHubRankedLocked ? "Ranked is locked" : ev.error == kPcHubRankedCooldown
                  ? (ranked ? "Ranked cooldown" : "Matchmaking cooldown") : ev.error == kPcHubDuoRefused
                  ? "Duo search refused" : ev.error == kPcHubRankedOff ? "Ranked is off" : "Ranked search stopped",
                  why);
        } else if (ev.kind == kPcHubReqQueue && ev.error && ev.error != kPcHubOldBuild
                   && ev.error != kPcHubDataMismatch) {
            mSearchReq = 0;
            error("Search stopped", ev.text);           // round H3: Update / S17 are statusPopup's
        } else if (ev.kind == kPcHubReqLobbyJoin && ev.error && !mDialog) {
            // round H3: a join from elsewhere (SSX3_HUB_TEST's join:CODE) refused: the same popup as the code sheet's
            error("Can't join", ev.error == kPcHubLobbyNotFound ? "No lobby has that code. Check it and try again."
                                                               : ev.text);
        }
    }

    /** Round MM: Square on the Play tab: the last picks' search, or the search's cancel (any search). */
    void searchOrCancel()
    {
        if (PcHubGetQueue().state == kPcHubQueueSearching) {
            PcHubQueueCancel();
            PcHubToastNow("Search cancelled", kPcUiToneInfo);
            HostLog("hub", "ui: %s cancelled", PcHubGetQueue().ranked ? "ranked search" : "quick match");
            return;
        }
        mSearchRanked = false;
        mSearchReq = PcHubSearchLast();
        if (!mSearchReq) {                          // (round SP: a party's Showoff alone: its row's words)
            bool showoff = PcHubGetQueueChoices().picks && !PcHubPartyPicks(PcHubGetQueueChoices()).picks;
            sound(cUISoundInterface::kMenuError);
            PcHubToastNow(showoff ? "A party plays Showoff in a lobby." : "Pick a match first.", kPcUiToneInfo);
            openMatch();
        }
        HostLog("hub", "ui: play: search the last picks: request %d", mSearchReq);
    }

    /** Round MM: a search's rows from queue.status's picks (an old hub's one search: its fields). @return the count */
    static int SearchRows(SearchRow* out)
    {
        const PcHubQueue& q = PcHubGetQueue();
        int n = 0;
        if (!q.pickCount) {
            memset(&out[0], 0, sizeof out[0]);
            out[0].ranked = q.ranked;
            out[0].kind = q.ranked ? q.ladder : q.needed == 2 ? 2 : 0;
            out[0].found = q.found, out[0].needed = q.needed, out[0].earlyStartInMs = q.earlyStartInMs;
            out[0].matched = q.state == kPcHubQueueFound;
            return 1;
        }
        for (int order = 0; order < 3; order++) {   // ranked Race, Showoff; casual Race, Jam, Showoff
            for (int i = 0; i < q.pickCount; i++) {
                const PcHubQueuePick& p = q.picks[i];
                if ((p.ranked ? p.ladder : CasualKind(p)) != order)
                    continue;
                bool hit = q.state == kPcHubQueueFound && q.matchedKnown && q.matched.ranked == p.ranked
                           && (p.ranked ? q.matched.ladder == p.ladder : CasualKind(q.matched) == order);
                SearchRow* r = 0;
                for (int k = 0; k < n && !r; k++)
                    r = out[k].ranked == p.ranked && out[k].kind == order ? &out[k] : 0;
                if (!r) {
                    r = &out[n++];
                    memset(r, 0, sizeof *r);
                    r->ranked = p.ranked, r->kind = order, r->earlyStartInMs = -1;
                }
                if (p.found >= r->found)
                    r->found = p.found, r->needed = p.needed;
                if (p.earlyStartInMs >= 0)
                    r->earlyStartInMs = p.earlyStartInMs;
                r->matched = r->matched || hit || (q.state == kPcHubQueueFound && !q.matchedKnown);
            }
        }
        return n;
    }

    /** Round MM: a row's name ("Race", "Jam"; ranked "Ranked Race", "Ranked Freestyle", or "Race" with @p bare). */
    static const char* RowName(const SearchRow& r, bool bare)
    {
        if (!r.ranked)
            return kCasualNames[r.kind % 3];
        return r.kind == kPcHubLadderFreestyle ? (bare ? "Freestyle" : "Ranked Freestyle")   // (round LM: was Showoff)
                                               : bare ? "Race" : "Ranked Race";
    }

    /** Round MM: a row's state ("2 of 6 found", "Starts in 0:12", "Searching", "Found"). */
    static void RowState(const SearchRow& r, char* out, int size)
    {
        char clock[16];
        if (r.matched)
            snprintf(out, size, "Found");
        else if (r.ranked && r.earlyStartInMs >= 0)
            Clock(clock, sizeof clock, r.earlyStartInMs), snprintf(out, size, "Starts in %s", clock);
        else if (r.ranked)
            snprintf(out, size, "%d of %d found", r.found, r.needed);
        else
            snprintf(out, size, "Searching");
    }

    /** Round MM: the search in one line ("Ranked Race + Freestyle", "Race + Jam"). */
    static void SearchLine(char* out, int size)
    {
        SearchRow rows[kPcHubPicksMax];
        int n = SearchRows(rows), k = 0;
        out[0] = 0;
        for (int i = 0; i < n; i++)
            k += snprintf(out + k, size - k, "%s%s", i ? " + " : "", RowName(rows[i], i > 0));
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
        mTabsX = x;                                 // round MM: the search's strip starts under the tabs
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
        // five tabs at 4:3: the row's font and gaps shrink until it clears the ping chip (down to 80 %; round RP3: six
        // tabs with Replays and Friends, down to 60 %)
        float fit = (PingLeft(safe) - 16.0f - x) / tabsW;
        fit = fit > 1.0f ? 1.0f : fit < 0.6f ? 0.6f : fit;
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
        mMatch = false;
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
        bool alone = !small && !pips && !(lines && lines[0] && lines[0][0]);
        float ty = alone ? y + 0.5f * (h - 40.0f * 1.1f) : y + 20.0f;     // (round URC: a title alone, centred)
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

    /**
     * Round MM: your rank in the rating pick @p kind counts for (0 Race, 1 Jam, 2 Showoff; the user's merge of
     * 2026-12-16: every match of 2+ humans rated, Race's rating and the Freestyle rating Jam and Showoff share; round
     * URC: the profile's `trick`, round LM's `freestyle`). @return the rank to show (0: none: Show ranks off, no
     * profile, or an older hub's locked)
     */
    static const PcHubRank* RatingOf(const PcHubProfile* me, int kind)
    {
        if (!PcHubShowRanks() || !me || !me->ranksKnown)
            return 0;
        const PcHubRank* r = &me->ranks[kind == 0 ? kPcHubLadderRace : kPcHubLadderFreestyle];
        return r->state == kPcHubRankLocked ? 0 : r;
    }

    /** Round MM: rank @p r as a chip's words ("Gold II"; before it places, "Placement 3 / 5"). */
    static void RatingText(const PcHubRank* r, char* out, int size)
    {
        if (r->state == kPcHubRankRanked && r->label[0])
            snprintf(out, size, "%s", r->label);
        else
            snprintf(out, size, "Placement %d / %d", r->state == kPcHubRankPlacement ? r->played : 0,
                     r->of > 0 ? r->of : 5);
    }

    /** Round MM: a chip of the Play tile's last picks ("Ranked Race", a dot, "Gold I"): white on the tile, its ink
     *  the tile's. @return its width */
    static float Chip(float x, float y, float size, const char* a, const char* b, float al)
    {
        float w = DotWidth(size, a, b) + 24.0f;
        PcUiRect r = {x, y, w, 36.0f};
        PcUiBox(r, PcUiAlpha(kPcUiWhite, al), PcUiAlpha(kPcUiWhite, al), false, 0.0f, 0, 0.0f);
        DotText(x + 12.0f, y + 18.0f - 0.55f * size, size, PcUiAlpha(0xFF0C3B8Au, al), PcUiAlpha(0xFF0C3B8Au, al), a, b,
                kPcUiBold);
        return w;
    }

    /** Round MM: a tick in box @p b (a check mark of dots: down from the left, up to the right). */
    static void Tick(const PcUiRect& b, float a)
    {
        static const float kPts[3][2] = {{0.22f, 0.52f}, {0.42f, 0.74f}, {0.80f, 0.27f}};
        for (int s = 0; s < 2; s++) {
            for (int k = 0; k <= 8; k++) {
                float t = k / 8.0f;
                float cx = b.x + b.w * (kPts[s][0] + (kPts[s + 1][0] - kPts[s][0]) * t);
                float cy = b.y + b.h * (kPts[s][1] + (kPts[s + 1][1] - kPts[s][1]) * t);
                PcUiCircle(cx, cy, 3.4f, PcUiAlpha(kPcUiWhite, a), 0, 0.0f);
            }
        }
    }

    /** Round MM: the remembered picks as the Play tile's chips (each with your rank in its rating: RatingOf); round
     *  SP: a party's, only what it can play (PcHubPartyPicks: no Showoff). @return the count */
    static int PickChips(char (*out)[2][32], int max)
    {
        const PcHubQueueRequest q = PcHubPartyPicks(PcHubGetQueueChoices());
        const PcHubProfile* me = PcHubGetProfile(0);
        int n = 0;
        for (int k = 0; k < 3 && n < max; k++) {
            if (q.picks & kCasualBits[k]) {
                const PcHubRank* rk = RatingOf(me, k);
                snprintf(out[n][0], 32, "%s", kCasualNames[k]);
                out[n][1][0] = 0;
                if (rk)
                    RatingText(rk, out[n][1], 32);
                n++;
            }
        }
        return n;
    }

    /**
     * Round MM: the Play tile (no search): "Play" and the last picks as chips; Confirm opens Matchmaking (a party
     * member's: read only). @return its height
     */
    float playTile(float x, float y, float w, bool down, bool member, float in)
    {
        char chips[4][2][32];
        if (PcHubShowRanks() && !member)
            PcHubProfileFetch(0, false);            // your ranks for the chips (then once a minute)
        int n = member ? 1 : PickChips(chips, 4);
        if (member)
            snprintf(chips[0][0], 32, "Party"), snprintf(chips[0][1], 32, "leader picks");
        int rows = 1;                               // the chips in a row; a second when they don't fit (4:3, ranks)
        float room = w - 34.0f - 24.0f, used = 0.0f;
        for (int i = 0; i < n; i++) {
            float cw = DotWidth(21.0f, chips[i][0], chips[i][1]) + 24.0f;
            if (used > 0.0f && used + cw > room)
                rows++, used = 0.0f;
            used += cw + 10.0f;
        }
        rows = rows > 2 ? 2 : rows;
        const float h = 190.0f + (rows - 1) * 46.0f;
        PcUiRect r = {x, y, w, h};
        PcUiItemState st = PcUiItem("play", r, kPcUiDefault | (down ? kPcUiDisabled : 0),
                                    down ? "Not available right now." : "Find a match.");
        mFocusPlay = st.focused;
        float a = in * (down ? 0.45f : 1.0f);
        PcUiRect shown = {x + 6.0f * st.focus, y, w, h};
        PcUiShadow(shown, PcUiAlpha(0x40000000u, a), 0.0f, 14.0f);
        PcUiBox(shown, PcUiAlpha(0xFF3886FFu, a), PcUiAlpha(0xFF0F53E9u, a), true, -20.0f, PcUiAlpha(0xFF7AB2FFu, a),
                3.0f);
        if (st.focus > 0.0f)                        // (the hub's orange focus edge would vanish on the orange tile)
            PcUiBox(shown, 0, 0, false, -20.0f, PcUiAlpha(kPcUiWhite, st.focus * in), 4.0f);
        PcUiText(shown.x + 34.0f, shown.y + 16.0f, 88.0f, PcUiAlpha(kPcUiWhite, a), "Play", kPcUiBold | kPcUiShadow);
        PcUiText(shown.x + w - 36.0f, shown.y + 30.0f, 64.0f, PcUiAlpha(kPcUiWhite, a), ">",
                 kPcUiAlignRight | kPcUiBold);
        float cx = shown.x + 34.0f, cy = shown.y + 124.0f;
        for (int i = 0, row = 1; i < n; i++) {
            float cw = DotWidth(21.0f, chips[i][0], chips[i][1]) + 24.0f;
            if (cx > shown.x + 34.0f && cx + cw > shown.x + w - 24.0f) {
                if (++row > rows)
                    break;
                cx = shown.x + 34.0f, cy += 46.0f;
            }
            cx += Chip(cx, cy, 21.0f, chips[i][0], chips[i][1], a) + 10.0f;
        }
        if (!n)
            PcUiText(cx, cy + 7.0f, 21.0f, PcUiAlpha(kPcUiWhite, a), "Nothing picked", kPcUiBold);
        if (st.activated)
            openMatch();
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        char logLine[200];
        int k = snprintf(logLine, sizeof logLine, "idle:");
        for (int i = 0; i < n; i++)
            k += snprintf(logLine + k, sizeof logLine - k, "%s %s%s%s", i ? "," : "", chips[i][0],
                          chips[i][1][0] ? " " : "", chips[i][1]);
        logTile(logLine);
        return h;
    }

    /** Round MM: the Play tile's state for the logs (once per change): "ui: play: play tile: STATE". */
    void logTile(const char* line)
    {
        if (!strcmp(line, mPlayLogged))
            return;
        snprintf(mPlayLogged, sizeof mPlayLogged, "%s", line);
        HostLog("hub", "ui: play: play tile: %s", line);
    }

    /**
     * Round MM: the Play tile while searching: the time, a row per pick (ranked: riders found, counts never names;
     * casual: searching), Cancel (Square anywhere on the tab too) and Change picks (Matchmaking again: other picks
     * search anew). @return its height
     */
    float searchTile(float x, float y, float w, bool member, float in)
    {
        const PcHubQueue& q = PcHubGetQueue();
        SearchRow rows[kPcHubPicksMax];
        int n = SearchRows(rows);
        const float rowH = 54.0f, rowGap = 8.0f;
        float h = 20.0f + 50.0f + 12.0f + n * (rowH + rowGap) + 8.0f + 60.0f + 22.0f;
        PcUiRect r = {x, y, w, h};
        PcUiShadow(r, PcUiAlpha(0x40000000u, in), 0.0f, 14.0f);
        PcUiPanel(r, in);
        PcUiBox(r, 0, 0, false, -20.0f, PcUiAlpha(kPcUiOrange, in), 3.0f);
        char clock[16], line[48];
        Clock(clock, sizeof clock, q.elapsedMs);
        bool found = q.state == kPcHubQueueFound;
        PcUiSpinner(x + 30.0f + 11.0f, y + 20.0f + 25.0f, 11.0f);
        PcUiText(x + 30.0f + 34.0f, y + 20.0f + 13.0f, 23.0f, PcUiAlpha(0xFF6BA4F7u, in), found ? "FOUND" : "SEARCHING",
                 kPcUiBold);
        PcUiText(x + w - 30.0f, y + 16.0f, 52.0f, PcUiAlpha(kPcUiWhite, in), clock, kPcUiAlignRight | kPcUiBold);
        float ry = y + 20.0f + 50.0f + 12.0f;
        char logLine[200];
        int k = snprintf(logLine, sizeof logLine, "%s,", found ? "found" : "searching");
        for (int i = 0; i < n; i++) {
            PcUiRect row = {x + 26.0f, ry, w - 52.0f, rowH};
            PcUiBox(row, PcUiAlpha(0x46000000u, in), PcUiAlpha(0x46000000u, in), false, 0.0f, 0, 0.0f);
            PcUiRect bar = {row.x, row.y, 5.0f, row.h};
            PcUiBox(bar, PcUiAlpha(kPcUiOrange, in), PcUiAlpha(kPcUiOrange, in), false, 0.0f, 0, 0.0f);
            PcUiText(row.x + 22.0f, row.y + 12.0f, 28.0f, PcUiAlpha(kPcUiWhite, in), RowName(rows[i], false),
                     kPcUiBold);
            RowState(rows[i], line, sizeof line);
            bool lime = rows[i].matched || (rows[i].ranked && rows[i].found > 1);
            PcUiText(row.x + row.w - 18.0f, row.y + 15.0f, 23.0f, PcUiAlpha(lime ? kPcUiLime : kPcUiSoft, in), line,
                     kPcUiAlignRight | kPcUiBold);
            char low[24];
            snprintf(low, sizeof low, "%s", RowName(rows[i], false));
            for (char* c = low; *c; c++)
                *c = *c >= 'A' && *c <= 'Z' ? (char)(*c - 'A' + 'a') : *c;
            k += snprintf(logLine + k, sizeof logLine - k, "%s %s %s", i ? "," : "", low, line);
            ry += rowH + rowGap;
        }
        ry += 8.0f;
        float bw = 0.5f * (w - 52.0f - 14.0f);
        PcUiRect bc = {x + 26.0f, ry, bw, 60.0f}, bp = {x + 26.0f + bw + 14.0f, ry, bw, 60.0f};
        PcUiItemState c = PcUiItem("pcan", bc, found ? kPcUiDisabled : 0,
                                   found ? "Found: starting." : "Stop searching.");
        float ca = in * (found ? 0.45f : 1.0f);
        PcUiRect cs = {bc.x + 6.0f * c.focus, bc.y, bc.w, bc.h};
        PcUiBox(cs, PcUiAlpha(0xFF3886FFu, ca), PcUiAlpha(0xFF0F53E9u, ca), true, -14.0f, 0, 0.0f);
        if (c.focus > 0.0f)
            PcUiBox(cs, 0, 0, false, -14.0f, PcUiAlpha(kPcUiWhite, c.focus * in), 3.0f);
        float gw = PcUiGlyphWidth(30.0f, kPcUiAlt), tw = PcUiTextWidth(26.0f, "Cancel");
        float gx = cs.x + 0.5f * (cs.w - gw - 10.0f - tw);
        PcUiGlyph(gx, cs.y + 30.0f, 30.0f, kPcUiAlt, ca);
        PcUiText(gx + gw + 10.0f, cs.y + 16.0f, 26.0f, PcUiAlpha(kPcUiWhite, ca), "Cancel", kPcUiBold);
        PcUiItemState p = PcUiItem("pchg", bp, kPcUiDefault | (member || found ? kPcUiDisabled : 0),
                                   member ? "Your party leader picks." : found ? "Found: starting."
                                          : "Pick again: a new search.");
        float pa = in * (member || found ? 0.45f : 1.0f);
        PcUiRect ps = {bp.x + 6.0f * p.focus, bp.y, bp.w, bp.h};
        PcUiBox(ps, 0, 0, false, -14.0f, PcUiAlpha(0xFF936F3Cu, pa), 3.0f);
        PcUiFocusBox(ps, p.focus * in, p.shine, member || found);
        PcUiText(ps.x + 0.5f * ps.w, ps.y + 16.0f, 26.0f, PcUiAlpha(kPcUiWhite, pa), "Change picks",
                 kPcUiAlignCentre | kPcUiBold);
        mFocusChange = p.focused;
        mFocusCancel = c.focused;
        if (c.activated) {
            sound(cUISoundInterface::kMenuSelect);
            searchOrCancel();
        }
        if (p.activated)
            openMatch();
        if (c.refused || p.refused)
            sound(cUISoundInterface::kMenuError);
        logTile(logLine);
        const PcHubQueue& qq = PcHubGetQueue();     // "Race unranked with them?" once per search (RANKED.md 4.1)
        if (qq.ranked && qq.unrankedOffer && qq.state == kPcHubQueueSearching && mOfferTicket != qq.ticket
            && !mDialog) {
            mOfferTicket = qq.ticket;
            mDialog = kDlgUnranked;
            sound(cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: dialog: Ride unranked?");
        }
        return h;
    }

    /** Round MM: opens Matchmaking. */
    void openMatch()
    {
        if (mMatch)
            return;
        mMatch = true;
        sound(cUISoundInterface::kMenuSelect);
        PcUiFocus("mp0");
        HostLog("hub", "ui: matchmaking: open");
    }

    /** Round MM: a box of the sheet's options column: a caption and a value. @return its height */
    static float OptionBox(float x, float y, float w, const char* caption, const char* value, const char* more,
                           float in)
    {
        PcUiRect r = {x, y, w, 98.0f};
        PcUiBox(r, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x14FFFFFFu, in), false, -16.0f, PcUiAlpha(0x40FFFFFFu, in),
                2.0f);
        PcUiText(x + 22.0f, y + 14.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), caption, 0);
        float size = 28.0f;                         // (shrunk to the box at 4:3)
        while (size > 20.0f && DotWidth(size, value, more) > w - 44.0f)
            size -= 1.0f;
        DotText(x + 22.0f, y + 46.0f + (28.0f - size) * 0.5f, size, PcUiAlpha(kPcUiWhite, in),
                PcUiAlpha(kPcUiSoft, in), value, more, kPcUiBold);
        return r.h;
    }

    /**
     * Round MM (HUB.md section 57): the Matchmaking sheet, one list (the user's merge of casual and ranked,
     * 2026-12-16: every match of 2+ humans is rated): Race, Jam and Showoff, each with your rank in its rating (Race's;
     * Jam and Showoff share the Freestyle rating's; hidden with Show ranks off), the trick events Jam and Showoff draw,
     * the party. Confirm ticks, Square or the button searches every pick at once (the first match found wins), Back
     * closes. The picks are remembered (pc/hub.txt). A party member reads the party's search, ticks nothing.
     */
    void matchSheet(const PcUiRect& safe, bool down)
    {
        PcUiPushLayer("match");
        float in = PcUiAppear("match-sheet", 200.0f), sw = PcUiWidth();
        PcUiRect dim = {0.0f, 0.0f, sw, 1080.0f};
        PcUiBox(dim, PcUiAlpha(0xB00A0703u, in), PcUiAlpha(0xB00A0703u, in), false, 0.0f, 0, 0.0f);
        const PcHubQueue& q = PcHubGetQueue();
        PcHubQueueRequest c = PcHubGetQueueChoices();
        if (PcHubShowRanks())
            PcHubProfileFetch(0, false);            // your ranks for the chips (then once a minute)
        const PcHubProfile* me = PcHubGetProfile(0);
        int party = PcHubSocialOn() && PcHubInParty() ? PcHubPartySize() : 1;
        bool member = party >= 2 && !PcHubPartyLeader();
        bool searching = q.state == kPcHubQueueSearching;
        int on3 = c.picks;
        if (member) {                               // read only: the party's search (the leader's picks)
            on3 = 0;
            for (int i = 0; searching && i < q.pickCount; i++)
                on3 |= q.picks[i].ranked ? 0 : kCasualBits[CasualKind(q.picks[i])];
        }
        float pw = safe.w < 1560.0f ? safe.w : 1560.0f;
        float px = safe.x + 0.5f * (safe.w - pw), py = 140.0f + (1.0f - in) * 40.0f;
        const float pad = 44.0f, rowH = 104.0f, rowGap = 14.0f;
        float lw = (pw - 2.0f * pad - 36.0f) * 0.6f, rx = px + pad + lw + 36.0f, rw = px + pw - pad - rx;
        float bodyTop = py + 132.0f, rowsEnd = bodyTop + 3.0f * (rowH + rowGap) - rowGap;
        float optEnd = bodyTop + 36.0f + 136.0f + 14.0f + 98.0f;
        float footTop = (rowsEnd > optEnd ? rowsEnd : optEnd) + 32.0f;
        PcUiRect panel = {px, py, pw, footTop + 116.0f - py};
        PcUiShadow(panel, PcUiAlpha(0x60000000u, in), 0.0f, 30.0f);
        PcUiPanel(panel, in);
        PcUiText(px + pad, py + 36.0f, 56.0f, PcUiAlpha(kPcUiWhite, in), "Matchmaking", 0);
        int ticked = 0;
        for (int i = 0; i < 3; i++) {
            char id[8], chip[40] = "";
            snprintf(id, sizeof id, "mp%d", i);
            PcUiRect row = {px + pad, bodyTop + i * (rowH + rowGap), lw, rowH};
            bool solo = i == 2 && party >= 2, on = (on3 & kCasualBits[i]) != 0, off = member || solo;
            const char* why = member ? "Your party leader picks." : solo ? "A party plays Showoff in a lobby." : 0;
            const PcHubRank* rk = RatingOf(me, i);
            if (solo)
                snprintf(chip, sizeof chip, "Solo only");
            else if (rk)
                RatingText(rk, chip, sizeof chip);
            on = on && (member || !off);
            ticked += on && !off;
            PcUiItemState st = PcUiItem(id, row, (i == 0 ? kPcUiDefault : 0) | (off ? kPcUiDisabled : 0),
                                        why ? why : on ? "Confirm unticks it." : "Confirm ticks it.");
            float a = in * (off ? 0.45f : 1.0f);
            PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
            PcUiBox(shown, PcUiAlpha(on ? 0x2CFFFFFFu : 0x12FFFFFFu, a), PcUiAlpha(on ? 0x2CFFFFFFu : 0x12FFFFFFu, a),
                    false, -18.0f, PcUiAlpha(on ? kPcUiOrange : 0x40FFFFFFu, a), on ? 3.0f : 2.0f);
            PcUiFocusBox(shown, st.focus * in, st.shine, off);
            PcUiRect box = {shown.x + 26.0f, shown.y + 0.5f * rowH - 20.0f, 40.0f, 40.0f};
            PcUiBox(box, on ? PcUiAlpha(kPcUiOrange, a) : 0, on ? PcUiAlpha(kPcUiOrange, a) : 0, false, 4.0f,
                    PcUiAlpha(0xFFDCC39Fu, a), 3.0f);
            if (on)
                Tick(box, a);
            float tx = box.x + box.w + 24.0f, ty = shown.y + 0.5f * rowH - 23.0f;
            float tw = PcUiText(tx, ty, 42.0f, PcUiAlpha(kPcUiWhite, a), kCasualNames[i], kPcUiBold);
            PcUiText(tx + tw + 16.0f, ty + 16.0f, 23.0f, PcUiAlpha(kPcUiMuted, a), kCasualTags[i], kPcUiBold);
            if (solo) {
                float cw = PcUiTextWidth(21.0f, chip) + 24.0f;
                PcUiRect cr = {shown.x + shown.w - 24.0f - cw, shown.y + 0.5f * rowH - 19.0f, cw, 38.0f};
                PcUiBox(cr, PcUiAlpha(0xC0201403u, in), PcUiAlpha(0xC0201403u, in), false, 0.0f,
                        PcUiAlpha(0xFF936F3Cu, in), 2.0f);
                PcUiText(cr.x + 12.0f, cr.y + 8.0f, 21.0f, PcUiAlpha(0xFF7AB2FFu, in), chip, kPcUiBold);
            } else if (chip[0]) {                   // your rank, and the division's bar as a number ("72 / 100")
                float cw = PcHubUiRankChipWidth(chip, kPcHubNoChange), cx = shown.x + shown.w - 24.0f - cw;
                PcHubUiRankChip(cx, shown.y + 0.5f * rowH, chip, kPcHubNoChange, a);
                if (rk->state == kPcHubRankRanked && strncmp(rk->label, "Champion", 8) != 0) {
                    char bar[16];
                    snprintf(bar, sizeof bar, "%d / 100", rk->inDivision);
                    PcUiText(cx - 12.0f, shown.y + 0.5f * rowH - 11.0f, 20.0f, PcUiAlpha(kPcUiSoft, a), bar,
                             kPcUiAlignRight | kPcUiBold);
                }
            }
            if (st.activated) {
                c.picks ^= kCasualBits[i];
                PcHubSetQueueChoices(c);
                sound(cUISoundInterface::kMenuNavHorizontal);
                HostLog("hub", "ui: matchmaking: %s %s", kCasualNames[i], on ? "unticked" : "ticked");
            }
            if (st.refused)
                sound(cUISoundInterface::kMenuError);
        }
        // the options column: the trick events, then the party
        float oy = bodyTop;
        PcUiText(rx, oy, 20.0f, PcUiAlpha(kPcUiMuted, in), "OPTIONS", kPcUiBold);
        oy += 36.0f;
        {                                           // which events Jam and Showoff may draw (at least one stays on)
            PcUiRect r = {rx, oy, rw, 136.0f};
            PcUiBox(r, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x14FFFFFFu, in), false, -16.0f,
                    PcUiAlpha(0x40FFFFFFu, in), 2.0f);
            // (round LM: Freestyle, the trick events' name; was "Trick events")
            PcUiText(rx + 22.0f, oy + 14.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), "Freestyle events", 0);
            float ex = rx + 22.0f, ey = oy + 54.0f, gap = 10.0f, ew[3], total = 0.0f;
            for (int e = 0; e < 3; e++)
                total += (ew[e] = PcUiTextWidth(22.0f, kEventNames[e]) + 32.0f);
            float fit = (rw - 44.0f - 2.0f * gap) / total;  // three in a row: they shrink at 4:3 rather than wrap
            fit = fit > 1.0f ? 1.0f : fit;
            for (int e = 0; e < 3; e++) {
                char id[8];
                snprintf(id, sizeof id, "me%d", e);
                bool on = (c.events >> e & 1) != 0;
                PcUiRect er = {ex, ey, ew[e] * fit, 56.0f};
                PcUiItemState st = PcUiItem(id, er, member ? kPcUiDisabled : 0,
                                            member ? "Your party leader picks."
                                            : "Jam and Showoff draw from these. One stays on.");
                float a = in * (member ? 0.45f : 1.0f);
                PcUiRect shown = {er.x, er.y - 3.0f * st.focus, er.w, er.h};
                PcUiBox(shown, PcUiAlpha(on ? 0x2CFFFFFFu : 0, a), PcUiAlpha(on ? 0x2CFFFFFFu : 0, a), false, 0.0f,
                        PcUiAlpha(on ? kPcUiOrange : 0x60FFFFFFu, a), on ? 3.0f : 2.0f);
                PcUiFocusBox(shown, st.focus * in, st.shine, member);
                PcUiText(shown.x + 0.5f * shown.w, shown.y + 16.0f, 22.0f * (fit < 0.9f ? 0.9f : fit),
                         PcUiAlpha(on ? kPcUiWhite : kPcUiMuted, a), kEventNames[e], kPcUiAlignCentre | kPcUiBold);
                if (st.activated) {
                    if (on && !(c.events & ~(1 << e))) {
                        sound(cUISoundInterface::kMenuError);   // the last one on stays on
                    } else {
                        c.events ^= 1 << e;
                        PcHubSetQueueChoices(c);
                        sound(cUISoundInterface::kMenuNavHorizontal);
                        HostLog("hub", "ui: matchmaking: trick event %s %s", kEventNames[e], on ? "off" : "on");
                    }
                }
                if (st.refused)
                    sound(cUISoundInterface::kMenuError);
                ex += er.w + gap;
            }
            oy += 136.0f + 14.0f;
        }
        char partyLine[48];
        if (party >= 2)
            snprintf(partyLine, sizeof partyLine, "Party of %d", party);
        else
            snprintf(partyLine, sizeof partyLine, "Solo");
        OptionBox(rx, oy, rw, "Party", partyLine, party >= 2 ? "leader picks" : 0, in);
        // the foot: the rule in four words, and Search (every pick at once)
        PcUiRect line = {px + pad, footTop, pw - 2.0f * pad, 2.0f};
        PcUiBox(line, PcUiAlpha(0x40FFFFFFu, in), PcUiAlpha(0x40FFFFFFu, in), false, 0.0f, 0, 0.0f);
        PcUiText(px + pad, footTop + 44.0f, 25.0f, PcUiAlpha(kPcUiMuted, in), "First match found wins.", 0);
        char label[40], more[24] = "";
        snprintf(label, sizeof label, "%s", !ticked && !member ? "Tick at least one" : "Search");
        if (ticked > 1)
            snprintf(more, sizeof more, "%d at once", ticked);
        bool can = ticked > 0 && !member && !down;
        float bw = DotWidth(28.0f, label, more) + 90.0f;
        bw = bw < 320.0f ? 320.0f : bw;
        PcUiRect sb = {px + pw - pad - bw, footTop + 24.0f, bw, 72.0f};
        PcUiItemState st = PcHubUiButton("ms", sb, "", can ? 0 : kPcUiDisabled,
                                         member ? "Your party leader starts the search." : down
                                         ? "Not available right now." : !ticked ? "Tick at least one." : "All at once.",
                                         true, in);
        float la = in * (can ? 1.0f : 0.5f), lx = sb.x + 6.0f * st.focus + 0.5f * (bw - DotWidth(28.0f, label, more));
        DotText(lx, sb.y + 0.5f * sb.h - 15.0f, 28.0f, PcUiAlpha(kPcUiWhite, la), PcUiAlpha(kPcUiWhite, la), label,
                more, kPcUiBold);
        mFocusSearch = st.focused;
        mMatchCanTick = !member;
        mMatchCanSearch = can;
        bool go = st.activated;
        if (PcUiTake(kPcUiAlt)) {                   // Square: Search
            if (can)
                go = true;
            else
                sound(cUISoundInterface::kMenuError);
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        if (go) {
            mMatch = false;
            mSearchRanked = false;
            mSearchReq = PcHubSearch(c, false);
            sound(cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: matchmaking: search, %d at once: request %d", ticked, mSearchReq);
        }
        if (PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption)) {
            mMatch = false;
            sound(cUISoundInterface::kMenuCancel);
            HostLog("hub", "ui: matchmaking: closed");
        }
        char logLine[160];
        int n = 0;
        n += snprintf(logLine + n, sizeof logLine - n, "picks %d, events %d, %s", on3, c.events,
                      member ? "member" : party >= 2 ? "leader" : "solo");
        for (int i = 0; i < 3 && n < (int)sizeof logLine; i++) {    // the rank chips (Show ranks on)
            const PcHubRank* rk = RatingOf(me, i);
            char chip[40];
            if (rk && !(i == 2 && party >= 2)) {
                RatingText(rk, chip, sizeof chip);
                n += snprintf(logLine + n, sizeof logLine - n, ", %s %s", kCasualNames[i], chip);
            }
        }
        if (strcmp(logLine, mMatchLogged)) {
            snprintf(mMatchLogged, sizeof mMatchLogged, "%s", logLine);
            HostLog("hub", "ui: matchmaking: %s", logLine);
        }
        PcUiPopLayer();
    }

    /** Round MM: the search on the other tabs: a strip under the tab row ("Searching: Race + Jam  1:24"); a click
     *  goes back to Play. */
    void strip(const PcUiRect& safe)
    {
        const PcHubQueue& q = PcHubGetQueue();
        if (q.state != kPcHubQueueSearching)
            return;
        char text[112], what[72], clock[16];
        SearchLine(what, sizeof what);
        Clock(clock, sizeof clock, q.elapsedMs);
        snprintf(text, sizeof text, "Searching: %s   %s", what, clock);
        float in = PcUiAppear("strip", 220.0f);
        float w = PcUiTextWidth(22.0f, text) + 44.0f + 24.0f;
        float x = mTabsX > safe.x ? mTabsX : safe.x;
        if (x + w > safe.x + safe.w)
            x = safe.x + safe.w - w;
        PcUiRect r = {x, 138.0f - (1.0f - in) * 10.0f, w, 46.0f};
        PcUiBox(r, PcUiAlpha(0xEB402A0Fu, in), PcUiAlpha(0xEB402A0Fu, in), false, 0.0f, PcUiAlpha(kPcUiOrange, in),
                2.0f);
        PcUiCircle(r.x + 24.0f, r.y + 23.0f, 7.0f, PcUiAlpha(kPcUiLime, in), 0, 0.0f);
        PcUiText(r.x + 44.0f, r.y + 11.0f, 22.0f, PcUiAlpha(kPcUiWhite, in), text, kPcUiBold);
        if (PcUiClicked(r))
            setTab(kTabPlay);
    }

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
            if (n == 2) {       // round K16: a party of two stands in the free space as a pair: the second rider (one
                const float kHalfPair = 180.0f, kRiderW = 225.0f;   // spot to the left) stood behind the tiles
                float room = 0.5f * (frame.w - kRiderW);
                frame.x += room > kHalfPair ? kHalfPair : room > 0.0f ? room : 0.0f;
            }
            PcHubSceneHero(party, n, frame, -1, tags, tagTop, avoid, 2);
            return;
        }
        PcHubSceneHero(&sr, 1, frame, -1, tags, tagTop);
    }

    /** The Play tab (round MM: the Play tile, the lobbies, the party line; Online now on the right). */
    void play(const PcUiRect& safe, float in)
    {
        const PcHubStatus& s = PcHubGetStatus();
        const PcHubQueue& q = PcHubGetQueue();
        bool searching = q.state == kPcHubQueueSearching || q.state == kPcHubQueueFound;
        bool down = s.known && s.error != kPcHubOk;
        float x = safe.x + (1.0f - in) * -60.0f, y = 186.0f, w = 600.0f;
        // round URC2: the whole tab fades under the Matchmaking sheet, as round MM's side panel did (the tiles'
        // titles showed through the sheet's rows)
        const float slideIn = in;
        if (mMatch)
            in *= 1.0f - PcUiAppear("match-over", 150.0f);
        char body[128];
        PcUiItemState st;
        mFocusPlay = mFocusChange = mFocusCancel = false;
        if (down) {                                 // the service's trouble as a banner
            PcUiRect ban = {x, y, w, 120.0f};
            PcUiPanel(ban, in);
            PcUiBox(ban, 0, 0, false, -20.0f, PcUiAlpha(kPcUiAmber, in), 3.0f);
            PcUiText(ban.x + 26.0f, ban.y + 18.0f, 26.0f, PcUiAlpha(kPcUiAmber, in), PcHubErrorText(s.error),
                     kPcUiBold);
            PcUiTextWrap(ban.x + 26.0f, ban.y + 54.0f, w - 52.0f, 22.0f, PcUiAlpha(kPcUiInk, in),
                         s.message[0] ? s.message : "Matchmaking and lobbies are paused.", 0);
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
        if (!mDialog && PcHubTakeLateNote(mLateText, sizeof mLateText)) {  // round TV2: the match lobby went on
            mDialog = kDlgLate;                                                // without you (HUB.md 63.4)
            sound(cUISoundInterface::kMenuError);
            HostLog("hub", "ui: the late rider's note: %s", mLateText);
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
            // round HUI (fork issue #85): the event's words (any event rejoins), not a race's or its number; round SV2:
            // a lobby spectator's Watch again
            bool watch = PcHubGetMe().activeSpectate;
            snprintf(body, sizeof body, watch ? "The event is still on" : "Your event is still on: AUTO rides for you");
            float rh = tile("rj", x, y, w, 0, watch ? "Watch again" : "Rejoin event", 40.0f, body, kPcUiDefault,
                            watch ? "Back to watching the event."
                                  : "Back into your event: it loads, catches up, and you take over from AUTO.",
                            &st, in);
            if (st.activated && !mRejoinReq) {
                sound(cUISoundInterface::kMenuSelect);
                mRejoinReq = PcHubRejoin();
                HostLog("hub", "ui: rejoin race %d: request %d", PcHubGetMe().activeRace, mRejoinReq);
            }
            y += rh + 14.0f;
        }
        // round MM (HUB.md 57): the Play tile, or the search on it; a search's start or end moves the focus there
        // (the tile it had is gone)
        bool member = PcHubSocialOn() && PcHubInParty() && !PcHubPartyLeader();
        bool over = mMatch || mKeyboard || mDialog || PcHubProfileSheetShown() || PcHubSocialOverlayShown();
        if (searching != mWasSearching && !over)
            PcUiFocus(searching ? (member ? "pcan" : "pchg") : "play");
        mWasSearching = searching;
        y += (searching ? searchTile(x, y, w, member, in) : playTile(x, y, w, down, member, in)) + 14.0f;
        if (PcHubSocialOn()) {          // round S3: the invite banner (SOCIAL.md 6.3: the newest, 70 high)
            float bh = PcHubInviteBanner(x, y, w, in, over);
            if (bh > 0.0f)
                y += bh + 14.0f;
        }
        // round URC: the user's trimmed mockup: the titles alone (the help line says what each does)
        const float half = 0.5f * (w - 14.0f), lobbyH = 84.0f;
        bool busy = down || searching || member;
        const char* why = down ? "Not available right now." : searching ? "Cancel the search first."
                          : "Your party leader makes the lobby.";
        halfTile("cl", x, y, half, lobbyH, 0, "Create lobby", 0, busy ? kPcUiDisabled : 0,
                 busy ? why : "Host a private lobby.", &st, in, 0, 0);
        if (st.activated && !mCreateReq) {
            sound(cUISoundInterface::kMenuSelect);
            mCreateReq = PcHubLobbyCreate(PcHubGetLobbyChoices());
            HostLog("hub", "ui: create lobby: request %d", mCreateReq);
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        halfTile("jl", x + half + 14.0f, y, half, lobbyH, 0, "Join lobby", 0, busy ? kPcUiDisabled : 0,
                 member && !down && !searching ? "Leave your party to join another lobby." : busy ? why
                 : "Join with a 6-character code.", &st, in, 0, 0);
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
        if (PcHubCtmOffered() || PcHubCtmActive()) {
            // round K5 (HUB.md 74): online Conquer the Mountain, only when the hub says so (/v1/status's features)
            const PcHubCtm& cs = PcHubGetCtm();
            static const char* const kParked[2] = {"Paused", 0};
            static const char* const kOn[2] = {"In progress", 0};
            // round K15: a party's member opens it too (its partner's "Ride with" waits for this rider's Join), and an
            // invite waiting shows on the tile (its toast is gone after a few seconds)
            const bool off = down || searching;
            static char asks[kPcHubNameMax + 16];
            const char* const kAsks[2] = {asks, 0};
            const bool asked = !PcHubCtmActive() && PcHubInParty() && PcHubCtmInviteFrom()[0];
            const bool away = PcHubCtmActive() && cs.away[0] && cs.partner[0];      // (dropped, or in the lodge)
            snprintf(asks, sizeof asks, away ? "%s rides on" : "%s is waiting",
                     away ? cs.partner : PcHubCtmInviteFrom());
            const char* const* lines = away ? kAsks : PcHubCtmActive() ? (cs.state == kPcHubCtmParked ? kParked : kOn)
                                       : asked ? kAsks : 0;
            const float h = lines ? lobbyH + 28.0f : lobbyH;    // (round K15: the line under the title inside it)
            halfTile("ctm", x, y, w, h, 0, "Conquer the Mountain", lines,
                     off ? kPcUiDisabled : 0, off ? why : "Your online career.", &st, in, 0, 0);
            if ((st.activated || (!off && !over && PcHubCtmTakeTestOpen())) && !mLeaving) {
                sound(cUISoundInterface::kMenuSelect);
                HostLog("hub", "ui: Conquer the Mountain");
                go(PcHubNewCareer(mpEngine));
            }
            if (st.refused)
                sound(cUISoundInterface::kMenuError);
            y += h + 14.0f;
        }
        if (PcHubSocialOn() && !PcHubInParty()) {   // round MM: alone, the party as one line (Invite: Friends)
            PcUiRect r = {x, y, w, 64.0f};
            PcUiItemState p = PcUiItem("pinv", r, 0, "Invite a friend: your online friends are in the Friends tab.");
            PcUiRect shown = {r.x + 6.0f * p.focus, r.y, r.w, r.h};
            PcUiBox(shown, PcUiAlpha(0x8C4A3214u, in), PcUiAlpha(0x8C4A3214u, in), false, -14.0f,
                    PcUiAlpha(0x8086622Fu, in), 2.0f);
            PcUiFocusBox(shown, p.focus * in, p.shine, false);
            PcUiText(shown.x + 26.0f, shown.y + 17.0f, 26.0f, PcUiAlpha(kPcUiWhite, in), "Party", 0);
            PcUiText(shown.x + shown.w - 26.0f, shown.y + 19.0f, 23.0f, PcUiAlpha(kPcUiOrange, in), "Invite  >",
                     kPcUiAlignRight | kPcUiBold);
            if (p.activated) {
                sound(cUISoundInterface::kMenuSelect);
                setTab(kTabFriends);
            }
            y += 64.0f + 14.0f;
        }
        if (mColumnLogged != (int)y) {      // round R3: the column's foot, for the frame dumps' checks
            mColumnLogged = (int)y;
            HostLog("hub", "ui: play: the column ends at y %d (the toasts' foot: 948)", mColumnLogged);
        }
        // Online now
        float sx = safe.x + safe.w - 400.0f + (1.0f - slideIn) * 60.0f;
        float sideIn = in;
        char line[64];
        PcUiRect side = {sx, 140.0f, 400.0f, 0.0f};
        if (PcHubSocialOn() && PcHubInParty()) {    // round S3: a party's card on top of the right column
            float ph = PcHubPartyCard(sx, side.y, 400.0f, sideIn, over);
            side.y += (ph < 0.0f ? -ph : ph) + 14.0f;
        }
        float ty = side.y + 20.0f;
        const char* news = s.known ? (s.message[0] ? s.message : "Track Packs tracks are playable in lobbies when "
                                                                  "every rider has them.") : "Connecting...";
        if (s.known && !s.error)
            snprintf(line, sizeof line, "%d riders  -  %d events", s.ridersOnline, s.racesRunning);
        else
            line[0] = 0;
        float newsH = PcUiTextHeight(400.0f - 52.0f, 22.0f, news);
        side.h = 20.0f + 30.0f + (line[0] ? 30.0f : 0.0f) + 8.0f + newsH + 20.0f;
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
        if (!down && PcUiTake(kPcUiAlt)) {          // Square anywhere on the tab: the last picks (or the cancel)
            sound(cUISoundInterface::kMenuSelect);
            searchOrCancel();
        }
        if (!down && !searching && (PcHubTestOpen("matchmaking") || PcHubTestOpenArg("matchmaking", body, sizeof body)))
            openMatch();                            // round MM: open:matchmaking (the frames)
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
            static const char* const kButtons[2] = {"Keep searching", "Ride unranked"};
            int b = PcUiDialog("Ride unranked?", "Only one other rider is searching this ladder. Play them now, "
                               "unranked (no RP), or keep searching.", kButtons, 2, 0, kPcUiToneInfo);
            if (b >= 0) {
                mDialog = kDlgNone;
                sound(b ? cUISoundInterface::kMenuSelect : cUISoundInterface::kMenuCancel);
                if (b == 1 && PcHubGetQueue().unrankedOffer)
                    PcHubRankedUnranked();
                HostLog("hub", "ui: the unranked offer: %s", b ? "taken" : "kept searching");
            }
        } else if (mDialog == kDlgLate) {          // round TV2: OK, or Search again (the last picks)
            int again = 0;
            int b = PcHubLateNote(mLateText, &again);
            if (b >= 0) {
                mDialog = kDlgNone;
                sound(again ? cUISoundInterface::kMenuSelect : cUISoundInterface::kMenuCancel);
                HostLog("hub", "ui: the late rider's note: %s", again ? "search again" : "OK");
                if (again && PcHubGetQueue().state != kPcHubQueueSearching)
                    searchOrCancel();
            }
        } else if (mDialog == kDlgError) {
            static const char* const kOk[1] = {"OK"};
            if (PcUiDialog(mDlgTitle, mDlgBody, kOk, 1, 0, kPcUiToneBad) >= 0) {
                mDialog = kDlgNone;
                sound(cUISoundInterface::kMenuSelect);
            }
        }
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
        // social sheet (their headers cover the tags' row, and a tag showed through as a ghost line); URC2: nor
        // under the Matchmaking sheet
        if (mTab == kTabPlay && !mLeaving)
            scene(safe, in, mMatch || PcHubProfileSheetShown() || PcHubSocialOverlayShown() ? 0.0f : in);
        else if (!mLeaving)
            PcHubSceneHide();                       // (leaving: the next screen shows its own scene, or onLoseFocus)
        chrome(safe, in);
        PcHubSocialInLobby(false);                  // round S3: an invite's toast needs no "Answer in the hub" here
        bool over = mMatch || mDialog || PcHubProfileSheetShown() || PcHubSocialOverlayShown();
        if (mTab == kTabFriends && !PcHubSocialOn())
            setTab(kTabPlay);                       // round S3: the service turned social off (the features gate)
        if (PcHubSocialTakeOpenFriends() && PcHubSocialOn())
            setTab(kTabFriends);                    // the party card's Invite
        if (mTab == kTabPlay)
            play(safe, in);
        else if (mTab == kTabRiders)
            riders(safe, in), strip(safe);
        else if (mTab == kTabRecords) {             // round LB3: clear of the search's strip (y 138 .. 184)
            PcUiRect area = {safe.x + (1.0f - in) * -60.0f, 198.0f, safe.w, 1080.0f - 128.0f - 12.0f - 198.0f};
            PcHubRecordsBuild(area, in, true);
            strip(safe);
        } else if (mTab == kTabReplays) {           // round RP3: the Replays tab (pc/hub/hubreplays.cpp)
            PcUiRect area = {safe.x + (1.0f - in) * -60.0f, 198.0f, safe.w, 1080.0f - 128.0f - 12.0f - 198.0f};
            if (PcHubReplaysTab(area, in, over) == kPcHubReplaysKeyboard && !mKeyboard) {
                mKeyboard = PcHubReplayKeyboard(this, "");  // Enter code: a replay code on the game's keyboard
                mKeyboardReplay = true;
            }
            strip(safe);
        } else if (mTab == kTabFriends) {           // round S3: the Friends tab (pc/hub/hubsocial.cpp)
            PcUiRect area = {safe.x + (1.0f - in) * -60.0f, 198.0f, safe.w, 1080.0f - 128.0f - 12.0f - 198.0f};
            if (PcHubFriendsTab(area, in, over) == kPcHubFriendsKeyboard && !mKeyboard) {
                mKeyboard = PcHubNameKeyboard(this, "");    // Add friend: a rider name on the game's keyboard
                mKeyboardFriend = true;
            }
            strip(safe);
        } else {                                    // round R3: the Profile view (pc/hub/hubprofile.cpp)
            PcUiRect area = {safe.x + (1.0f - in) * -60.0f, 198.0f, safe.w, 1080.0f - 128.0f - 12.0f - 198.0f};
            if (PcHubProfileTab(area, in, over) == kPcHubProfileSignOut && !mDialog) {
                mDialog = kDlgSignOut;              // round H5: asks first (UX1.md 2.2: the safe button first)
                sound(cUISoundInterface::kMenuSelect);
            }
            strip(safe);
        }
        char arg[24];
        if (!over && PcHubTestOpenArg("rider", arg, sizeof arg))   // round R3: open:rider:NAME (me: yours)
            PcHubProfileSheetOpen(strcmp(arg, "me") ? arg : 0, "SSX3_HUB_TEST");
        if (!over && PcHubTestOpen("ranked") && mTab == kTabPlay)
            openMatch();                            // round R3: open:ranked (round MM: Matchmaking)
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
        if (!over && PcHubTestOpen("replays"))      // round RP3: SSX3_HUB_TEST's open:replays (frames)
            setTab(kTabReplays);
        if (!over && PcHubTestOpen("customize"))    // round K7: open:customize (your first rider's Customize)
            go(PcHubCustomize(mpEngine, 0, kPcHubFromRidersTab, mCtrlBits));
        if (mMatch && mTab == kTabPlay)
            matchSheet(safe, PcHubGetStatus().known && PcHubGetStatus().error != kPcHubOk);    // round MM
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
        int actions[6];
        const char* labels[6];
        int n = 0;
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
        bool member = PcHubSocialOn() && PcHubInParty() && !PcHubPartyLeader();
        if (mDialog) {
            actions[n] = kPcUiBack, labels[n++] = mDialog == kDlgLeave || mDialog == kDlgSignOut ? "Stay"
                                                  : mDialog == kDlgUnranked ? "Keep searching" : "OK";
        } else if (PcHubSocialOverlayShown()) {    // round S3
            n = PcHubSocialOverlayPrompts(actions, labels, 5);
        } else if (PcHubProfileSheetShown()) {     // round R3
            n = PcHubProfileSheetPrompts(actions, labels, 5);
        } else if (mMatch) {                       // round MM: Matchmaking (a member: read only)
            n = mMatchCanTick || (mFocusSearch && mMatchCanSearch) ? 1 : 0;
            labels[0] = mFocusSearch ? "Search" : "Tick";
            if (mMatchCanSearch)
                actions[n] = kPcUiAlt, labels[n++] = "Search";
            actions[n] = kPcUiBack, labels[n++] = "Back";
        } else if (mTab == kTabPlay) {              // round MM: the Play tile's words, the last picks on Square
            if (searching)
                labels[0] = mFocusCancel ? "Cancel" : mFocusChange ? "Change picks" : "Select";
            else
                labels[0] = mFocusPlay ? "Play" : "Select";
            if (searching || !member)
                actions[n] = kPcUiAlt, labels[n++] = searching ? "Cancel search" : "Search again";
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
        } else if (mTab == kTabReplays) {           // round RP3
            n = PcHubReplaysPrompts(actions, labels, 4);
            actions[n] = kPcUiBack, labels[n++] = "Play";
        } else if (mTab == kTabFriends) {           // round S3
            n = PcHubFriendsPrompts(actions, labels, 4);
            actions[n] = kPcUiBack, labels[n++] = "Play";
        } else {                                    // round R3: the Profile tab's (Select, Order, Matches)
            n = PcHubProfileTabPrompts(actions, labels, 4);
            if (!PcHubProfileTabBack())
                actions[n] = kPcUiBack, labels[n++] = "Play";
        }
        if (!mDialog && mTab == kTabPlay && !mMatch && !PcHubSocialOverlayShown() && !PcHubProfileSheetShown())
            PcUiPromptBar(searching ? "Searching." : mFocusPlay ? "Find a match." : PcUiHelp(), actions, labels, n);
        else
            PcUiPromptBar(mDialog ? "" : PcUiHelp(), actions, labels, n);
        PcHubAchNewsDraw(true);     // round ACGAME: what was earned
        PcHubReturnTop();   // round LS: back from a race, its results dissolving over the page's first frames
        PcUiEnd();
    }

    int mTab;
    cKeyboardPopup* mKeyboard;      ///< round H7: the game's keyboard up for a lobby code (0: none)
    bool mKeyboardFriend;           ///< round S3: the keyboard is Add friend's (a rider name)
    bool mKeyboardReplay;           ///< round RP3: the keyboard is the Replays tab's (a replay code)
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
    int mSearchReq;                 ///< round MM: the search's request under way (0: none)
    bool mSearchRanked;             ///< round MM: ... a ranked one (its refusals in ranked's words)
    int mOfferTicket;               ///< round R3: the search whose unranked offer was shown
    char mPlayLogged[200];          ///< round MM: the Play tile's state as last logged
    char mMatchLogged[160];         ///< round MM: Matchmaking's state as last logged
    bool mMatch;                    ///< round MM: the Matchmaking sheet is up
    float mTabsX;                   ///< round MM: where the tab row starts (the search's strip under it)
    bool mWasSearching;             ///< round MM: a search was on at the last frame (its start or end moves focus)
    bool mFocusPlay, mFocusChange, mFocusCancel, mFocusSearch;  ///< round MM: the focus, for the prompt bar
    bool mMatchCanTick, mMatchCanSearch;    ///< round MM: Matchmaking's Tick and Search work (the prompt bar)
    char mDlgTitle[64];
    char mDlgBody[kPcHubTextMax];
    char mLateText[kPcHubTextMax];  ///< round ML: the late rider's note's words (the hub's)
    char mCode[kPcHubCodeLen + 2];  ///< the code typed last (with its dash; kept for the next try)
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
