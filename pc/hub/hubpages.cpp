// pc/hub/hubpages.cpp: the online hub's pages on PcHub (round H1; docs/online/HUB.md sections 2, 3 and 12). Host
// build only.
//
// The main menu's fifth row, "Online" (misc data 49), is live while the setting `online` is 1 (hook
// main_menu_online), and Cross on it opens the hub (hook main_menu_select) instead of the PS2's network chain. The
// pages (each a cPCHubPage, pc/hub/hubpage.h):
//   Online (S4)      tabs Play / Friends / Records: Quick Match, Create Lobby, Join Lobby (the game's keyboard for
//                    the code), Riders (pc/hub/hubriders.cpp), Rejoin Race (greyed: H3); the panel shows you (the
//                    level / progress slot empty), the region, ping, the service's counts and news. Back: the main
//                    menu.
//   Quick Match (S5) tracks (any, SSX 3 only, Track Packs), your riders, region, Find Match.
//   Searching (S6)   the riders found, the time, the AI fill countdown; back cancels the search.
//   Match Found (S7) the line-up with each human's assigned rider (the priority rule, PcHubAssign) and the AI slots,
//                    the track, the server, the countdown to race.ready, where the hand-off to pc/net (H3) begins.
//   Lobby (S8, S9)   Riders: the members and their status, the open slots (AI rider / empty), Ready, Start Race (the
//                    host, everyone ready), Leave; Race Settings: the track (the picker), mode, empty slots,
//                    visibility, region (the host's; read only for the others). Back asks before leaving the lobby.
//   Lobby Track (S10) SSX 3 and the Track Packs (pc/tracks/packs.h) in two steps, as the Track Packs browser: a
//                    track, then its mode (Race first online).
#include <stdio.h>
#include <string.h>

#define HOST 1
#include "pc_hook.h"
#include "hubpage.h"
#include "hubui.h"
#include "../ui/ui.h"

#include "fe/fecustom.h"
#include "fe/festatemainmenu.h"
#include "fe/festatetransition.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"

#include "../../host/plat/hostlog.h"
#include "../launcher.h"
#include "hubstore.h"
#include "../tracks/packs.h"
#include "../controls/players.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag) __asm__("playFrame__9cUIScreenUsi");
int cUIScreen_getFrameByLabel(cUIScreen* self, int hash) __asm__("getFrameByLabel__9cUIScreenUi");
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

/** The main menu's Online row (cFEStateMainMenu::onWidgetCreate: "5online", misc data 49). */
const int kOnlineRow = 49;

/** Questions (cPCHubPage::ask). */
enum { kAskRetry = 1, kAskInfo, kAskInfoBack, kAskUpdate, kAskJoinAgain, kAskLeave, kAskKick, kAskGone };

const char* const kHubTabs[] = {"Play", "Friends", "Records"};
const char* const kQmTabs[] = {"Race", "Slopestyle"};
const char* const kSearchTabs[] = {"Searching"};
const char* const kFoundTabs[] = {"Line-up"};
const char* const kLobbyTabs[] = {"Riders", "Event Settings"};
const char* const kPickTabs[] = {"SSX 3", "SSX 2000", "Tricky", "Custom"};

const char* const kPools[] = {"Any track", "SSX 3 only", "Track Packs"};
const char* const kEmpty[] = {"AI riders", "Empty"};
const char* const kVisibility[] = {"Invite only", "Friends"};

/** SSX 3's tracks for online races in H1 (location ids, cBERaceDB::iLocationIdx); H6 adds the rest. */
const struct {
    int location;
    const char* title;
} kSsx3Tracks[] = {{0, "Snow Jam"}};
const int kNumSsx3 = sizeof kSsx3Tracks / sizeof kSsx3Tracks[0];

/** "m:ss" of @p ms into @p buf. */
const char* Clock(int ms, char* buf, int size)
{
    int s = ms < 0 ? 0 : ms / 1000;
    snprintf(buf, size, "%d:%02d", s / 60, s % 60);
    return buf;
}

/** Splits @p text into lines of at most @p width characters at spaces, into @p lines from @p n; @return the count */
int Wrap(const char* text, char (*lines)[cPCHubPage::kLineMax], int n, int max, int width)
{
    while (*text && n < max) {
        while (*text == ' ')
            text++;
        int len = (int)strlen(text), cut = len;
        if (len > width) {
            cut = width;
            while (cut > 0 && text[cut] != ' ')
                cut--;
            if (cut == 0)
                cut = width;
        }
        snprintf(lines[n++], cPCHubPage::kLineMax, "%.*s", cut, text);
        text += cut;
    }
    return n;
}

/** The priority rule in the panel's words (HUB.md section 12). */
int RuleLines(char (*lines)[cPCHubPage::kLineMax], int n, int max, bool lobby)
{
    if (n < max)
        snprintf(lines[n++], cPCHubPage::kLineMax, "#Who rides whom");
    return Wrap(lobby ? "In the order riders got ready, each gets their highest-ranked rider still free."
                      : "In queue order, each rider gets their highest-ranked rider still free.",
                lines, n, max, 30);
}

/** The status line of a lobby member. */
const char* MemberStatus(const PcHubMember& m)
{
    if (m.host)
        return m.ready ? "Host, ready" : "Host";
    return m.ready ? "Ready" : "Not ready";
}

// ======== Online (S4) ========

struct cPCHubHome : public cPCHubPage {
    enum { kRowQuick, kRowCreate, kRowJoin, kRowRiders, kRowRejoin, kPlayRows };

    cPCHubHome(cUIEngine* engine, int focus)
        : cPCHubPage(engine, "Online", "hub", kHubTabs, 3), mCreateReq(0), mJoinReq(0), mStatusReq(0)
    {
        focusAfterIntro(focus);
    }

    bool live() const
    {
        const PcHubStatus& s = PcHubGetStatus();
        return s.known && s.error == kPcHubOk;
    }
    virtual bool badge() { return true; }
    virtual int rowCount(int tab) { return tab == 0 ? kPlayRows : 1; }
    virtual const char* rowLabel(int tab, int row)
    {
        static const char* const kPlay[kPlayRows] = {"Quick Match", "Create Lobby", "Join Lobby", "Riders",
                                                     "Rejoin Event"};
        if (tab != 0)
            return "Coming later";
        return row < kPlayRows ? kPlay[row] : "";
    }
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
    {
        char buf[32];
        buf[0] = 0;
        if (tab == 0 && row == kRowQuick && live())
            snprintf(buf, sizeof buf, "%d searching", PcHubGetStatus().searching);
        else if (tab == 0 && row == kRowRiders)
            snprintf(buf, sizeof buf, "%s first", PcHubCharacterName(PcHubGetRiders().rank[0].character));
        else if (tab == 0 && row == kRowRejoin)
            snprintf(buf, sizeof buf, "None");
        return value(out, max, current, buf);
    }
    virtual bool rowActive(int tab, int row)
    {
        if (tab != 0)
            return false;
        if (row == kRowRiders)
            return true;
        if (row == kRowRejoin)
            return false;
        return live() && !mCreateReq && !mJoinReq;
    }
    virtual bool rowSelectable(int tab, int row) { return rowActive(tab, row); }
    virtual void selectRow(int tab, int row)
    {
        (void)tab;
        switch (row) {
        case kRowQuick:
            go(PcHubNewQuickMatch(mpEngine));
            break;
        case kRowCreate:
            mCreateReq = PcHubLobbyCreate(PcHubGetLobbyChoices());
            log("create lobby: request %d", mCreateReq);
            break;
        case kRowJoin:
            typeCode();
            break;
        case kRowRiders:
            go(PcHubNewRiders(mpEngine, 0));
            break;
        }
    }
    virtual void rowHelp(int tab, int row, char* buf, int size)
    {
        static const char* const kHelp[kPlayRows] = {
            "Find riders online. AI riders fill the empty spots after a minute.",
            "A private lobby: friends join with its code; you pick the track and the rules.",
            "Join a friend's lobby with its code.",
            "Rank your six riders: online, you get the highest one still free.",
            "No event to rejoin.",
        };
        if (tab == 1)
            snprintf(buf, size, "Friends, presence and parties come in a later update.");
        else if (tab == 2)
            snprintf(buf, size, "Your best online times come in a later update.");
        else if (mCreateReq)
            snprintf(buf, size, "Creating a lobby...");
        else if (mJoinReq)
            snprintf(buf, size, "Joining the lobby...");
        else if (!live() && row != kRowRiders && row != kRowRejoin)
            snprintf(buf, size, "%s", PcHubGetStatus().known ? PcHubErrorText(PcHubGetStatus().error) :
                                                              "Connecting to SSX 3 Online...");
        else
            snprintf(buf, size, "%s", row < kPlayRows ? kHelp[row] : "");
    }
    virtual int panel(char* heading, char (*lines)[kLineMax])
    {
        const PcHubMe& me = PcHubGetMe();
        const PcHubStatus& s = PcHubGetStatus();
        snprintf(heading, kLineMax, "%s", me.known ? me.name : "Signing in...");
        int n = 0;
        if (tab() == 0 && focusedRow() == kRowRiders) {
            snprintf(lines[n++], kLineMax, "#Your riders");
            for (int i = 0; i < kPcHubSlots; i++)
                snprintf(lines[n++], kLineMax, "%d  %s", i + 1, PcHubCharacterName(PcHubGetRiders().rank[i].character));
            return n;
        }
        if (!s.known) {
            snprintf(lines[n++], kLineMax, "Connecting...");
            return n;
        }
        snprintf(lines[n++], kLineMax, "Region: %s", s.region[0] ? s.region : "-");
        if (s.pingMs > 0)
            snprintf(lines[n++], kLineMax, "Ping: %d ms", s.pingMs);
        lines[n++][0] = 0;
        if (s.error == kPcHubOk || s.error == kPcHubMaintenance)
            snprintf(lines[n++], kLineMax, "Online: %d riders, %d events", s.ridersOnline, s.racesRunning);
        snprintf(lines[n++], kLineMax, "Party: just you");
        lines[n++][0] = 0;
        snprintf(lines[n++], kLineMax, "#News");
        return Wrap(s.error && s.error != kPcHubMaintenance ? PcHubErrorText(s.error) : s.message, lines, n,
                    kMaxLines, 30);
    }
    virtual void onCreateScreen()
    {
        cPCHubPage::onCreateScreen();
        if (!mpScreen)
            return;
        const PcHubStatus& s = PcHubGetStatus();
        if (!s.known || s.error)
            mStatusReq = PcHubRequestStatus();
        if (!PcHubGetMe().known)
            PcHubRequestMe();
    }
    virtual void onHubEvent(const PcHubEvent& ev)
    {
        if (ev.type == kPcHubStatusChanged || ev.type == kPcHubMeChanged) {
            refresh();
            return;
        }
        if (ev.type != kPcHubReply)
            return;
        if (ev.kind == kPcHubReqStatus && ev.request == mStatusReq) {
            mStatusReq = 0;
            refresh();
            if (ev.error == kPcHubUnreachable)
                ask(kAskRetry, "Can't reach SSX 3 Online. Check your connection. Try again?");
            else if (ev.error == kPcHubOldBuild) {
                char body[kPcHubTextMax + 32];      // round VS: ev.text names both versions (PcHubUpdateText)
                snprintf(body, sizeof body, "%s %s", ev.text, PcLauncherStarted() ? "Close SSX 3 and update?"
                                                                                  : "Open the download page?");
                ask(kAskUpdate, body);
            }
        } else if (ev.kind == kPcHubReqMe && ev.error) {
            ask(kAskInfo, ev.text);
        } else if (ev.request && (ev.request == mCreateReq || ev.request == mJoinReq)) {     // (K15: 0: none of ours)
            bool join = ev.request == mJoinReq;
            mCreateReq = mJoinReq = 0;
            refresh();
            if (ev.error == kPcHubOk)
                go(PcHubNewLobby(mpEngine, 0));
            else if (join && (ev.error == kPcHubLobbyFull || ev.error == kPcHubLobbyNotFound))
                ask(kAskJoinAgain, ev.error == kPcHubLobbyFull ? "That lobby is full. Try another code?" :
                                                                 "No lobby has that code. Try again?");
            else
                ask(kAskInfo, ev.text);
        }
    }
    virtual void onAnswer(int id, bool yes)
    {
        if (id == kAskRetry && yes)
            mStatusReq = PcHubRequestStatus();
        else if (id == kAskRetry)
            leaveBack();
        else if (id == kAskUpdate && yes)
            updateYes();
        else if (id == kAskJoinAgain && yes)
            typeCode();
    }
    /**
     * Round L1B (notes/launcher/DESIGN.md 5.1): Update needed's Yes. Started by the SSX3+ launcher: the game closes
     * with exit code 20 and the launcher updates it; started by hand: the website's download page (/get).
     */
    void updateYes()
    {
        char url[256];
        if (PcLauncherStarted())
            PcLauncherExitForUpdate();
        if (PcLauncherSitePage("/get", url, (int)sizeof url) && PcHubStoreOpenUrl(url))
            log("update: the download page opens in the browser");
        else
            log("update: the download page could not be opened");
    }
    virtual void onTyped(const char* text)
    {
        if (!text)
            return;
        char code[kPcHubCodeLen + 1];
        if (!PcHubCodeFrom(text, code)) {
            ask(kAskJoinAgain, "A lobby code has 6 letters and digits. Try again?");
            return;
        }
        mJoinReq = PcHubLobbyJoin(code);
        log("join lobby %s: request %d", code, mJoinReq);
        refresh();
    }

    int mCreateReq, mJoinReq, mStatusReq;
};

// ======== Quick Match (S5) ========

struct cPCHubQuick : public cPCHubPage {
    enum { kRowTracks, kRowRiders, kRowRegion, kRowFind, kRows };

    explicit cPCHubQuick(cUIEngine* engine) : cPCHubPage(engine, "Quick Match", "quick match", kQmTabs, 2) {}

    virtual int rowCount(int tab) { return tab == 0 ? kRows : 1; }
    virtual const char* rowLabel(int tab, int row)
    {
        static const char* const kLabels[kRows] = {"Tracks", "Riders", "Region", "Find Match"};
        return tab != 0 ? "Coming later" : row < kRows ? kLabels[row] : "";
    }
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
    {
        if (tab != 0)
            return 0;
        if (row == kRowTracks) {
            int n = 0;
            for (; n < 3 && n < max; n++) {
                snprintf(out[n].value, sizeof out[n].value, "%d", n);
                snprintf(out[n].label, sizeof out[n].label, "%s", kPools[n]);
            }
            *current = PcHubGetQueueChoices().pool;
            return n;
        }
        char buf[32];
        buf[0] = 0;
        if (row == kRowRiders)
            snprintf(buf, sizeof buf, "%s first", PcHubCharacterName(PcHubGetRiders().rank[0].character));
        else if (row == kRowRegion)
            snprintf(buf, sizeof buf, "Auto");
        return value(out, max, current, buf);
    }
    virtual void changeRow(int tab, int row, const sPlatChoice& to)
    {
        if (tab != 0 || row != kRowTracks)
            return;
        PcHubQueueRequest q = PcHubGetQueueChoices();
        q.pool = to.value[0] - '0';
        PcHubSetQueueChoices(q);
        log("tracks: %s", kPools[q.pool]);
    }
    virtual bool rowActive(int tab, int row) { return tab == 0 && row < kRows; }
    virtual bool rowSelectable(int tab, int row) { return tab == 0 && (row == kRowFind || row == kRowRiders); }
    virtual void selectRow(int tab, int row)
    {
        (void)tab;
        if (row == kRowRiders) {
            go(PcHubNewRiders(mpEngine, 1));
            return;
        }
        PcHubQueueStart(PcHubGetQueueChoices());
        go(PcHubNewSearching(mpEngine));
    }
    virtual void rowHelp(int tab, int row, char* buf, int size)
    {
        static const char* const kHelp[kRows] = {
            "Which tracks the match may pick: any that all six riders have, SSX 3's, or Track Packs.",
            "Your ranked riders: you get the highest one no one ahead of you has. Cross: Riders.",
            "Auto picks the region with the best ping.",
            "Start searching for riders.",
        };
        if (tab != 0)
            snprintf(buf, size, "Slopestyle online comes after Race.");
        else
            snprintf(buf, size, "%s", row < kRows ? kHelp[row] : "");
    }
    virtual int panel(char* heading, char (*lines)[kLineMax])
    {
        snprintf(heading, kLineMax, "Race - %s", kPools[PcHubGetQueueChoices().pool % 3]);
        int n = Wrap("6 riders, first to the bottom. AI riders fill the empty spots after a minute of searching.",
                     lines, 0, kMaxLines, 30);
        lines[n++][0] = 0;
        n = Wrap("Online, every rider has the default stats.", lines, n, kMaxLines, 30);
        lines[n++][0] = 0;
        return RuleLines(lines, n, kMaxLines, false);
    }
    virtual cUIState* backState() { return PcHubNewHub(mpEngine, 0); }
};

// ======== Searching (S6) ========

struct cPCHubSearching : public cPCHubPage {
    enum { kRowCancel = kPcHubSlots, kRows };

    explicit cPCHubSearching(cUIEngine* engine)
        : cPCHubPage(engine, "Quick Match", "searching", kSearchTabs, 1), mCancelled(false)
    {
        focusAfterIntro(kRowCancel);
    }

    virtual int rowCount(int) { return kRows; }
    virtual const char* rowLabel(int, int row)
    {
        const PcHubQueue& q = PcHubGetQueue();
        char* b = label(row);
        if (row == kRowCancel)
            snprintf(b, kLineMax, "Cancel");
        else if (row < q.count)
            snprintf(b, kLineMax, "%s", q.members[row].name);
        else
            snprintf(b, kLineMax, "Open spot");
        return b;
    }
    virtual int rowChoices(int, int row, sPlatChoice* out, int max, int* current)
    {
        const PcHubQueue& q = PcHubGetQueue();
        if (row == kRowCancel)
            return 0;
        return value(out, max, current, row < q.count ? (q.members[row].you ? "You" : "Found") : "Searching");
    }
    virtual bool rowActive(int, int row) { return row == kRowCancel || row < PcHubGetQueue().count; }
    virtual bool rowSelectable(int, int row) { return row == kRowCancel; }
    virtual void selectRow(int, int)
    {
        cancel();
        leaveBack();
    }
    virtual void rowHelp(int, int row, char* buf, int size)
    {
        snprintf(buf, size, "%s", row == kRowCancel ? "Stop searching." : "Riders found so far.");
    }
    virtual int panel(char* heading, char (*lines)[kLineMax])
    {
        const PcHubQueue& q = PcHubGetQueue();
        char t[16];
        snprintf(heading, kLineMax, "Searching %s", Clock(q.elapsedMs, t, sizeof t));
        int n = 0;
        snprintf(lines[n++], kLineMax, "Found %d of %d riders", q.found, q.needed ? q.needed : kPcHubSlots);
        if (q.waitingServer) {
            snprintf(lines[n++], kLineMax, "Waiting for a server...");
        } else if (q.aiFillInMs >= 0 && q.state == kPcHubQueueSearching) {
            snprintf(lines[n++], kLineMax, "AI riders fill the rest");
            snprintf(lines[n++], kLineMax, "in %s", Clock(q.aiFillInMs, t, sizeof t));
        }
        lines[n++][0] = 0;
        return RuleLines(lines, n, kMaxLines, false);
    }
    void cancel()
    {
        if (!mCancelled && PcHubGetQueue().state != kPcHubQueueIdle)
            PcHubQueueCancel();
        mCancelled = true;
    }
    virtual bool onBack()
    {
        cancel();
        return false;                       // and leave for Quick Match
    }
    virtual void onHubEvent(const PcHubEvent& ev)
    {
        if (ev.type == kPcHubQueueChanged) {
            refresh();
        } else if (ev.type == kPcHubMatchFound) {
            go(PcHubNewMatchFound(mpEngine));
        } else if (ev.type == kPcHubReply && ev.kind == kPcHubReqQueue && ev.error) {
            mCancelled = true;
            ask(kAskInfoBack, ev.text);
        }
    }
    virtual void onAnswer(int id, bool)
    {
        if (id == kAskInfoBack)
            leaveBack();
    }
    virtual cUIState* backState() { return PcHubNewQuickMatch(mpEngine); }

    bool mCancelled;
};

// ======== Match Found (S7) ========

struct cPCHubFound : public cPCHubPage {
    enum { kRowBack = kPcHubSlots, kRows };

    explicit cPCHubFound(cUIEngine* engine)
        : cPCHubPage(engine, "Match Found", "match found", kFoundTabs, 1), mMatchId(PcHubGetMatch().id),
          mReady(false)
    {
        focusAfterIntro(kRowBack);
    }

    virtual int rowCount(int) { return kRows; }
    virtual const char* rowLabel(int, int row)
    {
        const PcHubMatch& m = PcHubGetMatch();
        char* b = label(row);
        if (row == kRowBack)
            snprintf(b, kLineMax, "%s", mReady ? "Back to Online" : "Leave");
        else if (row < m.count)
            snprintf(b, kLineMax, "%s%s", m.riders[row].id < 0 ? "AI rider" : m.riders[row].name,
                     m.riders[row].you ? " (you)" : "");
        else
            b[0] = 0;
        return b;
    }
    virtual int rowChoices(int, int row, sPlatChoice* out, int max, int* current)
    {
        const PcHubMatch& m = PcHubGetMatch();
        if (row >= m.count || row == kRowBack)
            return 0;
        return value(out, max, current, m.riders[row].id < 0 ? "AI" : PcHubCharacterName(m.riders[row].assigned));
    }
    virtual bool rowActive(int, int row) { return row == kRowBack || row < PcHubGetMatch().count; }
    virtual bool rowSelectable(int, int row) { return row == kRowBack; }
    virtual void selectRow(int, int)
    {
        onBack();
        leaveBack();
    }
    virtual void rowHelp(int, int row, char* buf, int size)
    {
        const PcHubMatch& m = PcHubGetMatch();
        if (row == kRowBack)
            snprintf(buf, size, "%s", mReady ? "The event starts from here in a later update." : "Leave the match.");
        else if (row < m.count && m.riders[row].id < 0)
            snprintf(buf, size, "The game picks the AI riders from the riders left.");
        else if (row < m.count)
            snprintf(buf, size, "%s rides %s: rank %d in their list.", m.riders[row].name,
                     PcHubCharacterName(m.riders[row].assigned), rank(m.riders[row]));
    }
    static int rank(const PcHubMember& p)
    {
        for (int k = 0; k < kPcHubSlots; k++)
            if (p.riders.rank[k].character == p.assigned)
                return k + 1;
        return 0;
    }
    virtual int panel(char* heading, char (*lines)[kLineMax])
    {
        const PcHubMatch& m = PcHubGetMatch();
        snprintf(heading, kLineMax, "%s", m.track.title);
        int n = 0;
        snprintf(lines[n++], kLineMax, "%s", PcPacksModeName(m.track.mode));
        snprintf(lines[n++], kLineMax, "Server: %s, %d ms", m.server, m.pingMs);
        lines[n++][0] = 0;
        if (mReady) {
            snprintf(lines[n++], kLineMax, "#Event ready");
            snprintf(lines[n++], kLineMax, "Slot %d, %s", PcHubGetRace().slot + 1, PcHubGetRace().server);
        } else {                        // round TV2p: to the hub's race.ready deadline (pc/hub/hublobby.cpp's line)
            int left = (int)(m.startsAt - PcHubNowMs());
            if (left < -500)
                snprintf(lines[n++], kLineMax, "#Starting server");
            else
                snprintf(lines[n++], kLineMax, "#Loading in %d", left > 1000 ? (left + 999) / 1000 : 1);
        }
        lines[n++][0] = 0;
        return RuleLines(lines, n, kMaxLines, m.fromLobby);
    }
    virtual bool onBack()
    {
        if (!mReady && !PcHubGetMatch().fromLobby && PcHubGetQueue().state != kPcHubQueueIdle)
            PcHubQueueCancel();
        return false;
    }
    virtual void onHubEvent(const PcHubEvent& ev)
    {
        if (ev.type == kPcHubRaceReady) {
            mReady = true;
            log("race ready: race %d, slot %d (the hand-off to pc/net is H3)", PcHubGetRace().raceId,
                PcHubGetRace().slot);
            refresh();
        }
    }
    virtual cUIState* backState()
    {
        if (PcHubGetMatch().fromLobby && PcHubGetLobby().state != kPcHubLobbyNone)
            return PcHubNewLobby(mpEngine, 0);
        return PcHubNewHub(mpEngine, 0);
    }

    int mMatchId;
    bool mReady;
};

// ======== Lobby (S8, S9) ========

struct cPCHubLobby : public cPCHubPage {
    enum { kRowReady = kPcHubSlots, kRowStart, kRowLeave, kRiderRows };
    // round PM (fork issue #49): the Empty Slots row is gone: the Rules sheet's AI riders (PcHubRules::ai) is the one
    // control (kSetEmpty matches no row; the lobby's emptySlots stays 0)
    enum { kSetTrack, kSetMode, kSetVisibility, kSetRegion, kSetRows, kSetEmpty = -1 };

    cPCHubLobby(cUIEngine* engine, int tab)
        : cPCHubPage(engine, "Lobby", "lobby", kLobbyTabs, 2), mStartTab(tab), mKick(0)
    {
        focusAfterIntro(tab == 0 ? (int)kRowReady : -1);
    }

    static bool host()
    {
        const PcHubMember* you = PcHubLobbyYou();
        return you && you->host;
    }
    static bool allReady()
    {
        const PcHubLobby& l = PcHubGetLobby();
        for (int i = 0; i < l.count; i++)
            if (!l.members[i].ready)
                return false;
        return l.count > 0;
    }
    virtual int rowCount(int tab) { return tab == 0 ? kRiderRows : kSetRows; }
    virtual const char* rowLabel(int tab, int row)
    {
        const PcHubLobby& l = PcHubGetLobby();
        char* b = label(row);
        if (tab == 1) {
            static const char* const kLabels[kSetRows] = {"Track", "Mode", "Lobby", "Region"};
            return row < kSetRows ? kLabels[row] : "";
        }
        if (row < l.count)
            snprintf(b, kLineMax, "%s%s", l.members[row].name, l.members[row].you ? " (you)" : "");
        else if (row < kPcHubSlots)
            snprintf(b, kLineMax, "Open");
        else if (row == kRowReady)
            snprintf(b, kLineMax, "Ready");
        else if (row == kRowStart)
            snprintf(b, kLineMax, "Start Event");     // round HUI (fork issue #85)
        else
            snprintf(b, kLineMax, "Leave Lobby");
        return b;
    }
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
    {
        const PcHubLobby& l = PcHubGetLobby();
        if (tab == 1) {
            const char* const* list = row == kSetEmpty ? kEmpty : row == kSetVisibility ? kVisibility : 0;
            if (list && host()) {
                int n = 0;
                for (; n < 2 && n < max; n++) {
                    snprintf(out[n].value, sizeof out[n].value, "%d", n);
                    snprintf(out[n].label, sizeof out[n].label, "%s", list[n]);
                }
                *current = row == kSetEmpty ? l.settings.emptySlots & 1 : l.settings.visibility & 1;
                return n;
            }
            const char* v = row == kSetTrack ? l.settings.track.title
                          : row == kSetMode ? PcPacksModeName(l.settings.track.mode)
                          : row == kSetEmpty ? kEmpty[l.settings.emptySlots & 1]
                          : row == kSetVisibility ? kVisibility[l.settings.visibility & 1] : "Auto";
            return value(out, max, current, v);
        }
        if (row < l.count)
            return value(out, max, current, MemberStatus(l.members[row]));
        if (row < kPcHubSlots)
            return value(out, max, current, l.settings.emptySlots ? "Empty" : "AI rider");
        if (row == kRowReady) {
            const PcHubMember* you = PcHubLobbyYou();
            return value(out, max, current, you && you->ready ? "Yes" : "No");
        }
        return 0;
    }
    virtual void changeRow(int tab, int row, const sPlatChoice& to)
    {
        if (tab != 1 || !host())
            return;
        PcHubLobbySettings s = PcHubGetLobby().settings;
        if (row == kSetEmpty)
            s.emptySlots = to.value[0] - '0';
        else if (row == kSetVisibility)
            s.visibility = to.value[0] - '0';
        else
            return;
        PcHubLobbySetSettings(s);
        PcHubSetLobbyChoices(s);
    }
    virtual bool rowActive(int tab, int row)
    {
        const PcHubLobby& l = PcHubGetLobby();
        if (tab == 1)
            return row == kSetTrack || host();
        if (row < l.count)
            return true;
        if (row < kPcHubSlots)
            return false;
        if (row == kRowStart)
            return host() && allReady() && l.state == kPcHubLobbyOpen;
        return true;
    }
    virtual bool rowSelectable(int tab, int row)
    {
        const PcHubLobby& l = PcHubGetLobby();
        if (tab == 1)
            return row == kSetTrack && host();
        if (row < l.count)
            return host() && !l.members[row].you;
        return rowActive(tab, row) && row >= kPcHubSlots;
    }
    virtual void selectRow(int tab, int row)
    {
        const PcHubLobby& l = PcHubGetLobby();
        if (tab == 1) {
            go(PcHubNewTrackPicker(mpEngine));
            return;
        }
        if (row < l.count) {
            char q[64];
            mKick = l.members[row].id;
            snprintf(q, sizeof q, "Remove %s from the lobby?", l.members[row].name);
            ask(kAskKick, q);
        } else if (row == kRowReady) {
            const PcHubMember* you = PcHubLobbyYou();
            PcHubLobbyReady(!(you && you->ready));
        } else if (row == kRowStart) {
            PcHubLobbyStart();
        } else if (row == kRowLeave) {
            ask(kAskLeave, "Leave the lobby?");
        }
    }
    virtual void rowHelp(int tab, int row, char* buf, int size)
    {
        const PcHubLobby& l = PcHubGetLobby();
        if (tab == 1) {
            if (!host())
                snprintf(buf, size, "Only the host changes the event settings.");
            else if (row == kSetTrack)
                snprintf(buf, size, "Choose the track, then its mode.");
            else if (row == kSetMode)
                snprintf(buf, size, "The mode comes with the track: Race first online.");
            else if (row == kSetEmpty)
                snprintf(buf, size, "AI riders fill the open slots at the start, or they stay empty.");
            else if (row == kSetVisibility)
                snprintf(buf, size, "Invite only: riders join with the code. Friends: your friends see it too.");
            else
                snprintf(buf, size, "Auto picks the region with the best ping for everyone.");
            return;
        }
        if (row < l.count)
            snprintf(buf, size, "%s", host() && !l.members[row].you ? "Cross: remove this rider." :
                                     "Ready riders are given their riders first.");
        else if (row < kPcHubSlots)
            snprintf(buf, size, "An open slot: share the code %s.", PcHubCodeHidden() ? "******" : l.code);
        else if (row == kRowReady)
            snprintf(buf, size, "Cross: ready or not. The earlier you are ready, the higher your pick.");
        else if (row == kRowStart)
            snprintf(buf, size, "%s", !host() ? "The host starts the event." : allReady() ? "Start the event." :
                                                                                "Everyone must be ready.");
        else
            snprintf(buf, size, "Leave the lobby and go back to Online.");
    }
    virtual int panel(char* heading, char (*lines)[kLineMax])
    {
        const PcHubLobby& l = PcHubGetLobby();
        snprintf(heading, kLineMax, "%s", l.settings.track.title);
        int n = 0;
        if (l.state == kPcHubLobbyNone) {
            snprintf(lines[n++], kLineMax, "Joining...");
            return n;
        }
        snprintf(lines[n++], kLineMax, "%s", PcPacksModeName(l.settings.track.mode));
        snprintf(lines[n++], kLineMax, "Code: %s", PcHubCodeHidden() ? "****** (hidden)" : l.code);   // round H7
        snprintf(lines[n++], kLineMax, "%s, region Auto", kVisibility[l.settings.visibility & 1]);
        const int ai = !l.settings.emptySlots && l.settings.rules.ai     // round PM: the AI riders rule (races only)
                       && PcHubEventTakesAi(PcHubTrackEvent(l.settings.track));
        snprintf(lines[n++], kLineMax, "Open slots: %s", kEmpty[!ai]);
        snprintf(lines[n++], kLineMax, "%s", l.state == kPcHubLobbyStarting ? "Starting..." : "");
        return RuleLines(lines, n, kMaxLines, true);
    }
    virtual void onCreateScreen()
    {
        cPCHubPage::onCreateScreen();
        if (mpScreen && mStartTab > 0)
            setTab(mStartTab);
    }
    virtual bool onBack()
    {
        ask(kAskLeave, "Leave the lobby?");
        return true;
    }
    virtual void onAnswer(int id, bool yes)
    {
        if (id == kAskLeave && yes) {
            PcHubLobbyLeave();
            leaveBack();
        } else if (id == kAskKick && yes) {
            PcHubLobbyKick(mKick);
        } else if (id == kAskGone) {
            leaveBack();
        }
    }
    virtual void onHubEvent(const PcHubEvent& ev)
    {
        switch (ev.type) {
        case kPcHubLobbyChanged:
            refresh();
            break;
        case kPcHubLobbyClosed:
        case kPcHubLobbyKicked: {
            char q[kPcHubTextMax + 32];
            snprintf(q, sizeof q, "%s Back to Online?", ev.text);
            ask(kAskGone, q);
            break;
        }
        case kPcHubMatchFound:
            go(PcHubNewMatchFound(mpEngine));
            break;
        case kPcHubReply:
            if (ev.error && ev.kind != kPcHubReqRiders && ev.kind != kPcHubReqTracks)  // (round TO: the latter's
                ask(kAskInfo, ev.text);                                                   // its own log line)
            break;
        }
    }
    virtual cUIState* backState() { return PcHubNewHub(mpEngine, 0); }

    int mStartTab;
    int mKick;
};

// ======== Lobby Track (S10) ========

struct cPCHubPicker : public cPCHubPage {
    enum { kStepTracks = 1, kStepModes = 2 };

    explicit cPCHubPicker(cUIEngine* engine)
        : cPCHubPage(engine, "Lobby Track", "lobby track", kPickTabs, 4), mStep(kStepTracks), mTrack(0)
    {
    }

    /** The tab's tracks: SSX 3's (tab 0) or the pack's. */
    static int count(int tab) { return tab == 0 ? kNumSsx3 : PcPacksCount(tab - 1); }
    static const char* title(int tab, int i)
    {
        if (tab == 0)
            return i < kNumSsx3 ? kSsx3Tracks[i].title : "";
        const PcPackTrack* t = PcPacksTrack(tab - 1, i);
        return t ? t->title : "";
    }
    /** The modes of track @p i of tab @p tab into @p out. @return the count */
    static int modes(int tab, int i, int* out)
    {
        if (tab == 0) {
            out[0] = kPcModeRace;
            return 1;
        }
        const PcPackTrack* t = PcPacksTrack(tab - 1, i);
        int n = 0;
        for (int k = 0; t && k < kPcModeCount; k++)
            if (t->modes >> k & 1)
                out[n++] = k;
        return n;
    }
    int shownTrack() { return mStep == kStepModes ? mTrack : focusedRow(); }

    virtual int rowCount(int tab)
    {
        int m[kPcModeCount];
        if (mStep == kStepModes)
            return modes(tab, mTrack, m);
        return count(tab) > 0 ? count(tab) : 1;
    }
    virtual const char* rowLabel(int tab, int row)
    {
        if (mStep == kStepModes)
            return row == 0 ? title(tab, mTrack) : "";
        return count(tab) == 0 ? "No tracks yet" : title(tab, row);
    }
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
    {
        if (mStep != kStepModes)
            return 0;
        int m[kPcModeCount];
        int n = modes(tab, mTrack, m);
        return row < n ? value(out, max, current, PcPacksModeName(m[row])) : 0;
    }
    virtual bool rowActive(int tab, int row)
    {
        if (mStep == kStepTracks)
            return row < count(tab);
        int m[kPcModeCount];
        return row < modes(tab, mTrack, m) && m[row] == kPcModeRace;
    }
    virtual bool rowSelectable(int tab, int row) { return rowActive(tab, row); }
    virtual void selectRow(int tab, int row)
    {
        if (mStep == kStepTracks) {
            mTrack = row;
            mStep = kStepModes;
            reopen(0);
            return;
        }
        int m[kPcModeCount];
        modes(tab, mTrack, m);
        PcHubLobbySettings s = PcHubGetLobby().settings;
        memset(&s.track, 0, sizeof s.track);
        s.track.pack = tab - 1;
        s.track.mode = m[row];
        snprintf(s.track.title, sizeof s.track.title, "%s", title(tab, mTrack));
        if (tab == 0)
            s.track.location = kSsx3Tracks[mTrack].location;
        else
            snprintf(s.track.engine, sizeof s.track.engine, "%s", PcPacksTrack(tab - 1, mTrack)->engine);
        PcHubLobbySetSettings(s);
        PcHubSetLobbyChoices(s);
        log("track: %s, %s", s.track.title, PcPacksModeName(s.track.mode));
        leaveBack();
    }
    virtual void rowHelp(int tab, int row, char* buf, int size)
    {
        if (mStep == kStepModes) {
            int m[kPcModeCount];
            int n = modes(tab, mTrack, m);
            snprintf(buf, size, "%s", row < n && m[row] == kPcModeRace ? "Race on this track." :
                                      "Race comes first online; this mode comes later.");
        } else if (count(tab) == 0) {
            snprintf(buf, size, "No tracks in this pack yet.");
        } else {
            snprintf(buf, size, "Choose %s, then its mode.%s", title(tab, row),
                     tab == 0 ? " More SSX 3 tracks come later." : "");
        }
    }
    virtual int panel(char* heading, char (*lines)[kLineMax])
    {
        int t = shownTrack();
        snprintf(heading, kLineMax, "%s", count(tab()) > 0 ? title(tab(), t) : kPickTabs[tab()]);
        int n = 0;
        if (tab() > 0 && t < count(tab()) && PcPacksTrack(tab() - 1, t))
            n = Wrap(PcPacksTrack(tab() - 1, t)->description, lines, 0, 5, 30);
        if (n < kMaxLines)
            lines[n++][0] = 0;
        snprintf(lines[n++], kLineMax, "#Modes");
        int m[kPcModeCount];
        int k = count(tab()) > 0 ? modes(tab(), t, m) : 0;
        for (int i = 0; i < k && n < kMaxLines; i++)
            snprintf(lines[n++], kLineMax, "- %s", PcPacksModeName(m[i]));
        return n;
    }
    virtual void onCreateScreen()
    {
        PcPacksScan();
        cPCHubPage::onCreateScreen();
    }
    virtual bool onInputBegin(cUIInput* input)
    {
        if (mStep == kStepModes && input && (input->isLShift1() || input->isRShift1()))
            return true;                    // the pack stays while a track is chosen
        if (input && input->isNext() && !rowSelectable(tab(), focusedRow())) {
            if (mpEngine->mpSound)
                mpEngine->mpSound->playSound(cUISoundInterface::kMenuError);
            return true;
        }
        return cPCHubPage::onInputBegin(input);
    }
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event)
    {
        if (event == cUIState::kONGAINFOCUS && mStep == kStepTracks)
            refresh();                      // the panel follows the focused track
        cPCHubPage::onWidgetEvent(widget, event);
    }
    virtual bool onBack()
    {
        if (mStep != kStepModes)
            return false;
        mStep = kStepTracks;
        reopen(mTrack);
        return true;
    }
    virtual cUIState* backState() { return PcHubNewLobby(mpEngine, 1); }

    int mStep;
    int mTrack;
};

/** Leaves the main menu for @p next as its own accept does (the wipe, "TransitionOut", the push). */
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

} // namespace

void PcHubGo(cUIState* from, cUIState* next)
{
    Go(from, next);
}

cUIState* PcHubNewHub(cUIEngine* engine, int focus)
{
    if (PcHubNeedsSignIn())
        return PcHubNewSignIn(engine);              // round H5: not signed in (H6: online_ui = h1 as well)
    if (PcHubNewUi())
        return PcHubNewPlay(engine, focus);         // round UX2: the hub on pc/ui (online_ui = new)
    return new ("cPCHubHome", 0, 0) cPCHubHome(engine, focus == kPcHubFocusReplays ? 0 : focus);  // (RP3: no tab)
}

cUIState* PcHubNewQuickMatch(cUIEngine* engine)
{
    return new ("cPCHubQuick", 0, 0) cPCHubQuick(engine);
}

cUIState* PcHubNewSearching(cUIEngine* engine)
{
    return new ("cPCHubSearching", 0, 0) cPCHubSearching(engine);
}

cUIState* PcHubNewMatchFound(cUIEngine* engine)
{
    if (PcHubNewUi())
        return PcHubNewFoundUi(engine);             // round UX4: Match found on pc/ui (online_ui = new)
    return new ("cPCHubFound", 0, 0) cPCHubFound(engine);
}

cUIState* PcHubNewLobby(cUIEngine* engine, int tab)
{
    if (PcHubNewUi())
        return PcHubNewLobbyUi(engine);             // round UX4: the lobby on pc/ui (online_ui = new)
    return new ("cPCHubLobby", 0, 0) cPCHubLobby(engine, tab);
}

cUIState* PcHubNewTrackPicker(cUIEngine* engine)
{
    return new ("cPCHubPicker", 0, 0) cPCHubPicker(engine);
}

/**
 * main_menu_online (cFEStateMainMenu::onPreRender2D, every frame): nonzero keeps the Online row live (the PS2 greys
 * it while EnableOnline is 0, which it always is in the port).
 */
extern "C" int PcHook_main_menu_online(struct cFEStateMainMenu* state)
{
    PcControlsMainMenu(state);  // round C5: the main menu up, no row chosen: Multi Play left (pc/controls/players.cpp)
    if (!PcHubEnabled())
        return 0;
    PcUiWarm();                 // round UX3: the hub's atlas and shaders (H6: the sign-in's with online_ui = h1 too)
    return 1;
}

/** main_menu_select (cFEStateMainMenu::onWidgetEvent's kONNEXT): Cross on the Online row opens the hub. */
extern "C" int PcHook_main_menu_select(struct cFEStateMainMenu* state, struct cUIThing* widget)
{
    PcControlsMainMenuSelect(state, widget);    // round C5: Multi Play entered or left (pc/controls/players.cpp)
    if (!widget || widget->mMiscData != kOnlineRow || !PcHubEnabled())
        return 0;
    cUIState* from = state; // a cFEState, so a cUIState by its class (no retail-layout view)
    // round H7 (HUB.md 22.2): no sound of its own: the main menu's cUIMenu plays the row's select sound after this
    // event, as for every row (a second one here played it twice, louder than any other confirm)
    Go(from, PcHubNewHub(from->mpEngine, 0));
    HostLog("hub", "the Online row: the hub opens");
    return 1;
}
