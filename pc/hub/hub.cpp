// pc/hub/hub.cpp: the online hub's client (round H1; pc/hub/hub.h). Host build only.
//
// One client per process: the back end the setting online_hub names (made at the first call: fake, or round H2's
// http with online_service and online_name), the model the events update, a queue of events for the pages, the Riders
// list and the player's hub choices in <save folder>/pc/hub.txt. Round H2: the last race's results and the Race Again
// vote in the model; PcHubUpdate also drives the race hand-off (pc/hub/hubrace.cpp). Round H5: the sign-in in the model
// (PcHubAuth), the device code's poll timer and expiry, the rider name's rules, the test driver's sign-in steps.
// Round LB3: the records the Records view reads (the boards, your bests, the last few boards read; each read's state).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "hub.h"
#include "hubach.h"
#include "hubstore.h"
#include "hubui.h"
#include "../tracks/packs.h"
#include "../ui/ui.h"
#include "../classic.h"
#include "../net/race.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "../../host/plat/savefs.h"
#include "../../host/plat/settings.h"

extern signed char cFEStateCharSelect_characterOrder[];    // character select's order: index -> character id
void PcHubRaceReady(const PcHubRace& r);                    // pc/hub/hubrace.cpp: a race.ready (the hand-off)
void PcHubRaceOver(const PcHubLastRace& r);                 // and a race.results (round H6: ends a waiting hand-off)
void PcHubRaceFrame(void);                                  // and its frame (after each pump)
int PcHubRacesBack(void);                                   // and the races this process came back from
extern const char kPcHubCodeChars[];                        // pc/hub/hubpage.cpp: the codes' alphabet

void PcHubCtmInviteSet(const char* from);    // round K12: career.invite's rider (below)

namespace {

enum { kQueueMax = 32 };

const char* const kNames[kPcHubCharacters] = {"Moby", "Kaori", "Allegra", "Mac", "Zoe",
                                              "Griff", "Elise", "Nate", "Psymon", "Viggo"};
/** Character select's order (fe/festatecharselect: characterOrder), used when the game's table reads out of range. */
const signed char kOrder[kPcHubCharacters] = {4, 0, 8, 5, 9, 6, 7, 3, 2, 1};

const char* const kErrors[kPcHubErrorCount] = {
    "",
    "Can't reach SSX 3 Online. Check your connection.",
    "SSX 3 Online is down for maintenance.",
    "You are signed out. Sign in again.",
    "This account is banned.",
    "This version of the game is too old for SSX 3 Online. Update needed.",
    "Your game data differs from the server's. Check your disc and Track Packs.",
    "That lobby is full.",
    "No lobby has that code.",
    "Only the host can do that.",
    "No game server is free. Still waiting.",
    "That name is taken. Try another.",
    "That name is not allowed. Try another.",
    "The code expired. Start again for a new one.",
    "Sign-in was declined.",
    "The records are off right now.",
    "Ranked opens at a higher level.",
    "You left matches today: matchmaking opens again soon.",   // (round URC: any cooldown, RANKED.md 19.3)
    "There is no separate ranked queue: every match of 2 or more riders is rated.",    // (round URC)
    "Your duo partner can't search ranked now.",
    "That invite has expired.",
    "Friends are off right now.",
    "Too many requests. Try again in a moment.",
    "Your party leader decides that.",
    "No replay with that code.",                // round RP3
    "The replay is still being saved.",
    "You have 20 saved replays. Remove one first.",
    "Only the match's riders can save it.",
    "Replays are off right now.",
};

enum { kBoardSlots = 8 };           ///< round LB3: the boards the client keeps (the last ones read)

/** Round LB3: a board the client keeps: its last page and its read's state. */
struct BoardSlot {
    PcHubBoard b;                   ///< b.id names the slot ("": free)
    PcHubReadState st;
    unsigned int used;              ///< the slot clock at its last use (the least recently used goes first)
};

enum { kProfileSlots = 3 };         ///< round R3: the profiles the client keeps (slot 0 yours, then the last two)

/** Round R3: a profile the client keeps: its last answer and its read's state. */
struct ProfileSlot {
    char name[kPcHubNameMax];       ///< the rider ("" in slot 0: yours; "" elsewhere: free)
    PcHubProfile p;
    PcHubReadState st;
    unsigned int used;              ///< the slot clock at its last use
    unsigned int cooldownEnds;      ///< slot 0: PcHubNowMs when the ranked cooldown ends (0: none)
};

enum { kReplaySlots = 8 };          ///< round RP3: the replays' infos the client keeps (the last ones read)

/** Round RP3: a replay's info the client keeps: its last answer and its read's state. */
struct ReplaySlot {
    PcHubReplay r;                  ///< r.code names the slot ("": free)
    PcHubReadState st;
    unsigned int used;
};

enum { kToastsMax = 12 };           ///< round R3: the toast queue's room

/** Round R3: a toast waiting (PcHubToast). */
unsigned int gBannerAt = 0u - 100000u;     ///< round S3: when the Play tab last drew (its invite banner)
bool gInLobby;                              ///< round S3: a lobby screen is up (an invite's toast: "Answer in the hub")

struct Toast {
    char text[120];
    char key[24];
    int kind, tone;
    unsigned int at, ttl;           ///< queued at (PcHubNowMs), dropped once older than ttl
};

/** The client: the model and the event queue (the back end's sink). */
struct Client : public PcHubSink {
    PcHubBackend* backend;
    int nextId, seq;
    PcHubEvent events[kQueueMax];
    int head, count;
    PcHubStatus status_;
    PcHubMe me_;
    PcHubQueue queue_;
    PcHubLobby lobby_;
    char lobbyNext_[192];           ///< round HL2: the next match as last logged ("" outside a lobby)
    char lobbyRiders_[512];         ///< round PT (fork issue #54): the lobby's riders as last logged
    char lobbyNeeds_[256];          ///< round TO: who lacks the lobby's Track Packs track, as last logged
    PcHubMatch match_;
    int backSent_;                  ///< round TV2: the match lobby's event whose `back` was sent (PcHubLobbyBack)
    int lateNote_;                  ///< round TV2: the late rider's note waits (PcHubTakeLateNote)
    char lateText_[kPcHubTextMax];  ///< round ML: its words, the hub's (the next event started, or the lobby closed)
    char lobbyWhere_[256];          ///< round TV2: the match lobby's riders and their places, as last logged
    bool leavingMatch_;             ///< round TV2: your Leave of the match lobby was sent (its answer: no popup)
    PcHubRace race_;
    PcHubLastRace last_;
    PcHubVote vote_;
    PcHubAuth auth_;                ///< round H5: the sign-in
    bool pollBusy;                  ///< a device-code poll is under way
    bool expiring;                  ///< the code's expiry was sent (the back end signs out)
    unsigned int nextPoll;          ///< when the next poll goes (PcHubNowMs)
    int spectWant;                  ///< round SV2: your own Spectate / Ride under way: 1 + the place asked (0: none)
    int testReq;                    ///< SSX3_HUB_TEST: the request a step waits for, and its reply's error
    int testError;
    bool testReplied;
    PcHubBoards boards_;            ///< round LB3: the records (PcHubRecordsFetch)
    PcHubBests bests_;
    char tracksSent[kPcHubInstalledMax];    ///< round TO: the Track Packs list last sent (PUT /v1/me/tracks)
    int tracksSentFor;              ///< ... for this account (0: none sent since the sign-in)
    PcHubReadState boardsSt_, bestsSt_;
    BoardSlot slots_[kBoardSlots];
    unsigned int slotClock;
    ProfileSlot profiles_[kProfileSlots];   ///< round R3: yours (slot 0) and the last two others'
    Toast toasts_[kToastsMax];      ///< round R3: the toast queue (PcHubToast)
    int toastCount;
    int socialFolded;               ///< social toasts folded into one "N more" line (S3)
    Toast shown_;                   ///< round S3: the queue's toast showing last (PcHubToastNow puts it back)
    unsigned int shownAt;
    PcHubSocial social_;            ///< round S3: the social snapshot (latest wins), your party, Recent riders
    PcHubParty party_;
    PcHubRecent recent_;
    bool socialOn_;                 ///< the service's `features` has "social" (its last readable status)
    bool socialSeen_;               ///< a snapshot came since the sign-in (the first one raises one summary toast)
    char instance_[20];             ///< the hub's instance at the last status (a change ends the party: a restart)
    int busy_;                      ///< the busy flag last sent (-1: none sent since the sign-in)
    bool leaving_;                  ///< round S3: your own Leave party was sent (its party.updated: no "ended" toast)
    PcHubReplays replays_;          ///< round RP3: your recent and saved replays (PcHubReplaysFetch)
    PcHubReadState replaysSt_;
    ReplaySlot replaySlots_[kReplaySlots];  ///< round RP3: the replays' infos (PcHubReplayFetch)
    struct ReplayAnswer {
        int req, error;
        char text[kPcHubTextMax];
    } answers_[4];                  ///< round RP3: the newest log downloads' and saves' answers (PcHubReplayAnswer)
    int answerAt_;
    PcHubCareer career_;            ///< round K5: the online career (GET /v1/me/career)
    PcHubCtm ctm_;                  ///< round K5: the CTM session as last heard (its token: the hand-off's copy only)

    /** Round RP3: replay @p code's slot; @p make: the least recently used one becomes its. @return it, or 0 */
    ReplaySlot* replaySlot(const char* code, bool make)
    {
        ReplaySlot* lru = &replaySlots_[0];
        for (int i = 0; code && code[0] && i < kReplaySlots; i++) {
            if (!strcmp(replaySlots_[i].r.code, code)) {
                replaySlots_[i].used = ++slotClock;
                return &replaySlots_[i];
            }
            if (replaySlots_[i].used < lru->used)
                lru = &replaySlots_[i];
        }
        if (!make || !code || !code[0])
            return 0;
        memset(lru, 0, sizeof *lru);
        snprintf(lru->r.code, sizeof lru->r.code, "%s", code);
        lru->used = ++slotClock;
        return lru;
    }
    /** Round RP3: a replay call's reply: the read's state (its data came just before, through the sink). */
    void replayReply(const PcHubRequest& req, int error, const char* text)
    {
        if (req.kind == kPcHubReqReplays) {
            replaysSt_.busy = false;
            replaysSt_.error = error;
            replaysSt_.at = PcHubNowMs();
            snprintf(replaysSt_.text, sizeof replaysSt_.text, "%s",
                     error ? (text && text[0] ? text : PcHubErrorText(error)) : "");
            add(kPcHubReplaysChanged, req.id, req.kind, error, "");
            return;
        }
        if (req.kind == kPcHubReqReplayLog || req.kind == kPcHubReqReplaySave) {
            ReplayAnswer& a = answers_[answerAt_++ % 4];
            a.req = req.id;
            a.error = error;
            snprintf(a.text, sizeof a.text, "%s", error ? (text && text[0] ? text : PcHubErrorText(error)) : "");
        }
        ReplaySlot* s = replaySlot(req.replay, false);
        if (req.kind == kPcHubReqReplay && s) {
            s->st.busy = false;
            s->st.error = error;
            s->st.at = PcHubNowMs();
            snprintf(s->st.text, sizeof s->st.text, "%s", error ? (text && text[0] ? text : PcHubErrorText(error))
                                                                : "");
            if (error == kPcHubReplayGone)
                s->r.known = false;         // (gone since: removed or expired)
        }
        if (req.kind == kPcHubReqReplaySave && !error) {
            for (int k = 0; k < 2; k++) {   // the lists' rows follow at once (the read after it brings the rest)
                PcHubReplayRow* rows = k ? replays_.saved : replays_.recent;
                int n = k ? replays_.savedCount : replays_.recentCount;
                for (int i = 0; i < n; i++)
                    if (!strcmp(rows[i].code, req.replay))
                        rows[i].saved = req.flag != 0;
            }
            replaysSt_.at = PcHubNowMs() - 60000u;  // the saved list again at the next fetch
        }
        add(kPcHubReplayChanged, req.id, req.kind, error, req.replay);
    }

    /** Round R3: @p name is you (0, "", or your rider name, case-blind). */
    bool isMe(const char* name) const
    {
        return !name || !name[0] || (me_.name[0] && !strcasecmp(name, me_.name));
    }
    /** Round R3: profile @p name's slot; @p make: the least recently used other one becomes its. @return it, or 0 */
    ProfileSlot* profileSlot(const char* name, bool make)
    {
        if (isMe(name))
            return &profiles_[0];
        ProfileSlot* lru = &profiles_[1];
        for (int i = 1; i < kProfileSlots; i++) {
            if (profiles_[i].name[0] && !strcasecmp(profiles_[i].name, name)) {
                profiles_[i].used = ++slotClock;
                return &profiles_[i];
            }
            if (profiles_[i].used < lru->used)
                lru = &profiles_[i];
        }
        if (!make)
            return 0;
        memset(lru, 0, sizeof *lru);
        snprintf(lru->name, sizeof lru->name, "%s", name);
        lru->used = ++slotClock;
        return lru;
    }

    /** Round LB3: board @p id's slot; @p make: the least recently used one becomes its. @return it, or 0 */
    BoardSlot* slot(const char* id, bool make)
    {
        BoardSlot* lru = &slots_[0];
        for (int i = 0; id && id[0] && i < kBoardSlots; i++) {
            if (!strcmp(slots_[i].b.id, id)) {
                slots_[i].used = ++slotClock;
                return &slots_[i];
            }
            if (slots_[i].used < lru->used)
                lru = &slots_[i];
        }
        if (!make || !id || !id[0])
            return 0;
        memset(lru, 0, sizeof *lru);
        snprintf(lru->b.id, sizeof lru->b.id, "%s", id);
        lru->used = ++slotClock;
        return lru;
    }

    /** Round LB3: a records read's reply: its state (the data came just before, through the sink). */
    void recordsReply(const PcHubRequest& req, int error, const char* text)
    {
        BoardSlot* s = req.kind == kPcHubReqBoard ? slot(req.board, false) : 0;
        PcHubReadState* st = req.kind == kPcHubReqRecords ? &boardsSt_ : req.kind == kPcHubReqBests ? &bestsSt_
                             : s ? &s->st : 0;
        if (!st)
            return;
        st->busy = false;
        st->error = error;
        st->at = PcHubNowMs();
        snprintf(st->text, sizeof st->text, "%s", error ? (text && text[0] ? text : PcHubErrorText(error)) : "");
        add(kPcHubRecordsChanged, req.id, req.kind, error, req.kind == kPcHubReqBoard ? req.board : "");
    }

    /** Round LB3: a read's data is due again at the next fetch (a race just put a run on that board). */
    static void Due(PcHubReadState* st)
    {
        if (st->known && !st->busy)
            st->at = PcHubNowMs() - kPcHubRecordsMaxAgeMs;
    }

    void add(int type, int request, int kind, int error, const char* text)
    {
        if (type == kPcHubSocialChanged || type == kPcHubPartyChanged || type == kPcHubRecentChanged)
            for (int i = 0; i < count; i++)     // round S3: one waiting at most (never a race's results pushed out)
                if (events[(head + i) % kQueueMax].type == type)
                    return;
        if (count == kQueueMax) {           // the pages poll every frame; a full queue drops the oldest
            head = (head + 1) % kQueueMax;
            count--;
        }
        PcHubEvent& e = events[(head + count++) % kQueueMax];
        memset(&e, 0, sizeof e);
        e.type = type;
        e.seq = ++seq;
        e.request = request;
        e.kind = kind;
        e.error = error;
        snprintf(e.text, sizeof e.text, "%s", text ? text : "");
    }

    virtual void reply(const PcHubRequest& req, int error, const char* text)
    {
        if (error)
            HostLog("hub", "request %d (kind %d): error %d %s", req.id, req.kind, error, text ? text : "");
        if (req.kind == kPcHubReqSignInPoll) {  // round H5: the next poll after the service's interval
            pollBusy = false;
            nextPoll = PcHubNowMs() + (unsigned int)(auth_.intervalMs > 0 ? auth_.intervalMs : 5000);
        }
        if (req.id == testReq)
            testReplied = true, testError = error;
        PcHubCtmReply(req, error);      // round K5: the CTM hand-off's calls (pc/hub/hubctm.cpp)
        if (req.kind == kPcHubReqLobbySpectate && req.member <= 0 && error)
            spectWant = 0;              // round SV2: your own switch refused: nothing asked
        bool over = req.kind == kPcHubReqRejoin && (error == kPcHubNotAllowed || error == kPcHubLobbyNotFound);
        if (over && me_.activeRace == req.race) {
            me_.activeRace = 0;         // round H6: the service refused the rejoin (the race is over): the tile goes
            add(kPcHubMeChanged, 0, 0, 0, me_.name);
        }
        if (req.kind == kPcHubReqRecords || req.kind == kPcHubReqBoard || req.kind == kPcHubReqBests)
            recordsReply(req, error, text);
        if (req.kind == kPcHubReqProfile) {     // round R3: a profile read's state (its data came just before)
            ProfileSlot* s = profileSlot(req.name, false);
            if (s) {
                s->st.busy = false;
                s->st.error = error;
                s->st.at = PcHubNowMs();
                snprintf(s->st.text, sizeof s->st.text, "%s",
                         error ? (text && text[0] ? text : PcHubErrorText(error)) : "");
                add(kPcHubProfileChanged, req.id, req.kind, error, req.name);
            }
        }
        if (req.kind >= kPcHubReqReplay && req.kind <= kPcHubReqReplays)
            replayReply(req, error, text);      // round RP3
        if (req.kind == kPcHubReqProfilePrefs && !error)
            PcHubProfileFetch(0, true);         // round R3: your profile as the change left it
        if (req.kind == kPcHubReqQueue && error == kPcHubRankedCooldown)
            PcHubProfileFetch(0, true);         // round R3: the cooldown's end (round URC: Quick Match's too)
        if (req.kind >= kPcHubReqFriendAdd && req.kind <= kPcHubReqPartyPromote && req.kind != kPcHubReqRecent
            && req.kind != kPcHubReqParty && req.id != testReq)
            socialReply(req, error, text);      // round S3: the call's result as a toast
        add(kPcHubReply, req.id, req.kind, error, text && text[0] ? text : PcHubErrorText(error));
        if (over)
            PcHubRequestMe();           // and the account's own state again
    }
    /** Round S3: a social call's answer in words (a refusal in the service's, a done call in a short line). */
    void socialReply(const PcHubRequest& req, int error, const char* text)
    {
        char line[120] = "";
        if (error) {
            snprintf(line, sizeof line, "%s", text && text[0] ? text : PcHubErrorText(error));
            PcHubToast(line, kPcHubToastError, kPcUiToneBad, 0, "social");
            return;
        }
        switch (req.kind) {
        case kPcHubReqFriendAdd:
            if (!PcHubFriendOf(req.name))
                snprintf(line, sizeof line, "Friend request sent to %s", req.name);
            break;
        case kPcHubReqFriendAccept: snprintf(line, sizeof line, "You and %s are friends now", req.name); break;
        case kPcHubReqFriendRemove: snprintf(line, sizeof line, "%s removed from your friends", req.name); break;
        case kPcHubReqBlock: snprintf(line, sizeof line, "%s is blocked", req.name); break;
        case kPcHubReqUnblock: snprintf(line, sizeof line, "%s is unblocked", req.name); break;
        case kPcHubReqPartyInvite: snprintf(line, sizeof line, "Invited %s to your party", req.name); break;
        case kPcHubReqLobbyInvite: snprintf(line, sizeof line, "Invited %s to the lobby", req.name); break;
        default: break;
        }
        if (line[0])
            PcHubToast(line, kPcHubToastResult, kPcUiToneInfo, 0, "social");
    }
    virtual void status(const PcHubStatus& s)
    {
        status_ = s;
        status_.known = true;
        bool read = s.error != kPcHubUnreachable && s.error != kPcHubOldBuild && s.error != kPcHubDataMismatch;
        if (read && s.social != socialOn_) {    // round S3: the features gate (SOCIAL.md 7.7)
            HostLog("hub", "social: the service %s social", s.social ? "offers" : "does not offer");
            socialOn_ = s.social;
            if (!s.social)
                clearSocial();
        }
        if (read && s.instance[0]) {            // round S3 (7.7): a new instance: the hub restarted, parties gone
            if (instance_[0] && strcmp(instance_, s.instance) && party_.in && party_.count >= 2) {
                HostLog("hub", "social: the hub restarted (instance %s -> %s): the party ended", instance_,
                        s.instance);
                memset(&party_, 0, sizeof party_);
                party_.known = true;
                PcHubToast("The party ended: the service restarted", kPcHubToastSocial, kPcUiToneNet, 0, "party");
                add(kPcHubPartyChanged, 0, 0, 0, "");
            }
            snprintf(instance_, sizeof instance_, "%s", s.instance);
        }
        add(kPcHubStatusChanged, 0, 0, s.error, s.message);
    }
    /** Round S3: the social model dropped (signed out, or the service turned social off). */
    void clearSocial()
    {
        memset(&social_, 0, sizeof social_);
        memset(&party_, 0, sizeof party_);
        memset(&recent_, 0, sizeof recent_);
        socialSeen_ = false;
        busy_ = -1;
        add(kPcHubSocialChanged, 0, 0, 0, "");
    }
    /** Round S3: the waiting toast keyed @p key (if any) goes unshown. */
    void toastDrop(const char* key)
    {
        for (int i = 0; i < toastCount; i++)
            if (!strcmp(toasts_[i].key, key)) {
                HostLog("hub", "ui: toast dropped (its matter is gone): %s", toasts_[i].text);
                memmove(&toasts_[i], &toasts_[i + 1], sizeof(Toast) * (toastCount - i - 1));
                toastCount--;
                return;
            }
    }
    /** Round S3: @p name is in @p rows (@p n of them, each @p stride bytes from @p first's name), case-blind. */
    static bool Has(const char* first, int n, int stride, const char* name)
    {
        for (int i = 0; i < n; i++)
            if (!strcasecmp(first + i * stride, name))
                return true;
        return false;
    }
    virtual void social(const PcHubSocial& s)
    {
        PcHubSocial& o = social_;               // the toasts from what changed (SOCIAL.md 5.3)
        char text[120], key[24];
        if (!socialSeen_) {                     // the first snapshot since the sign-in: one summary
            int req = 0;
            for (int i = 0; i < s.inCount; i++)
                req += !s.in[i].quiet;
            if (req || s.inviteCount) {
                int k = 0;
                if (req)
                    k = snprintf(text, sizeof text, "%d friend request%s", req, req == 1 ? "" : "s");
                if (s.inviteCount)
                    snprintf(text + k, sizeof text - k, "%s%d invite%s", req ? " and " : "", s.inviteCount,
                             s.inviteCount == 1 ? "" : "s");
                PcHubToast(text, kPcHubToastSocial, kPcUiToneInfo, 0, "social:summary");
            }
        } else {
            for (int i = 0; i < s.inCount; i++)
                if (!s.in[i].quiet && !Has(o.in[0].name, o.inCount, sizeof o.in[0], s.in[i].name)) {
                    snprintf(text, sizeof text, "%s sent you a friend request", s.in[i].name);
                    snprintf(key, sizeof key, "rq:%s", s.in[i].name);
                    PcHubToast(text, kPcHubToastSocial, kPcUiToneInfo, 0, key);
                }
            for (int i = 0; i < s.friendCount; i++)
                if (!Has(o.friends[0].name, o.friendCount, sizeof o.friends[0], s.friends[i].name)
                    && Has(o.out[0].name, o.outCount, sizeof o.out[0], s.friends[i].name)) {
                    snprintf(text, sizeof text, "%s accepted your friend request", s.friends[i].name);
                    PcHubToast(text, kPcHubToastSocial, kPcUiToneInfo, 0, 0);
                }
            bool banner = PcHubNowMs() - gBannerAt < 400;  // the Play tab's banner shows invites itself (6.3)
            for (int i = 0; i < s.inviteCount && !banner; i++) {
                bool had = false;
                for (int j = 0; j < o.inviteCount && !had; j++)
                    had = !strcmp(o.invites[j].id, s.invites[i].id);
                if (!had) {
                    char what[100];
                    PcHubInviteText(s.invites[i], what, sizeof what);
                    snprintf(text, sizeof text, "%s%s", what, gInLobby ? ". Answer in the hub" : "");
                    PcHubToast(text, kPcHubToastSocial, kPcUiToneInfo, 0, s.invites[i].id);
                }
            }
        }
        // a toast still waiting whose matter is gone (answered, expired) goes unshown
        for (int i = 0; i < o.inCount; i++)
            if (!Has(s.in[0].name, s.inCount, sizeof s.in[0], o.in[i].name)) {
                snprintf(key, sizeof key, "rq:%s", o.in[i].name);
                toastDrop(key);
            }
        for (int i = 0; i < o.inviteCount; i++) {
            bool still = false;
            for (int j = 0; j < s.inviteCount && !still; j++)
                still = !strcmp(o.invites[i].id, s.invites[j].id);
            if (!still)
                toastDrop(o.invites[i].id);
        }
        if (!s.inCount && !s.inviteCount)
            toastDrop("social:summary");
        HostLog("hub", "social: %d friend%s (%d online), %d request%s in, %d out, %d invite%s, %d blocked%s",
                s.friendCount, s.friendCount == 1 ? "" : "s", Online(s), s.inCount, s.inCount == 1 ? "" : "s",
                s.outCount, s.inviteCount, s.inviteCount == 1 ? "" : "s", s.blockedCount,
                s.appearOffline ? "; appear offline" : "");
        social_ = s;
        socialSeen_ = true;
        add(kPcHubSocialChanged, 0, 0, 0, "");
    }
    static int Online(const PcHubSocial& s)
    {
        int n = 0;
        for (int i = 0; i < s.friendCount; i++)
            n += s.friends[i].presence.state != kPcHubPresOffline;
        return n;
    }
    virtual void party(const PcHubParty& p)
    {
        bool was = party_.in && party_.count >= 2, is = p.in && p.count >= 2;
        if (p.reason[0])                        // the service's words: "kaori_s joined the party" ...
            PcHubToast(p.reason, kPcHubToastSocial, kPcUiToneInfo, 0, 0);
        else if (was && !is && !p.in && !leaving_)
            PcHubToast("The party ended", kPcHubToastSocial, kPcUiToneInfo, 0, "party");
        if (!p.in)
            leaving_ = false;
        char who[160] = "";
        for (int i = 0, k = 0; i < p.count && k < (int)sizeof who; i++)
            k += snprintf(who + k, sizeof who - k, "%s%s%s%s", i ? ", " : "", p.members[i].name,
                          p.members[i].leader ? " (leads)" : "", p.members[i].busy[0] ? " (customizing)" : "");
        HostLog("hub", "party: %s%s%s%s%s", p.in ? who : "none",
                p.in ? (p.open ? "; friends can join" : "; invite only")
                : "", p.reason[0] ? " (" : "", p.reason, p.reason[0] ? ")" : "");
        party_ = p;
        add(kPcHubPartyChanged, 0, 0, 0, p.reason);
    }
    virtual void replay(const PcHubReplay& r)
    {
        ReplaySlot* s = replaySlot(r.code, true);
        bool busy = s->st.busy;
        s->r = r;
        s->r.known = true;
        s->st.known = true;
        s->st.busy = busy;
        HostLog("hub", "replay %.4s-%.4s: %s, %s, %d rider(s), %s%s%s, %s, made on %s%s", r.code, r.code + 4,
                r.track.title, r.event, r.count, r.plays == kPcHubPlaysYes ? "plays" : r.plays == kPcHubPlaysNo
                ? "changed in " : "not checked", r.plays == kPcHubPlaysNo ? r.changedIn : "",
                r.trackHash[0] ? ", a Track Packs course" : "", r.ready ? "ready" : "preparing", r.build,
                r.saved ? ", saved" : "");
    }
    virtual void replays(const PcHubReplays& r)
    {
        replays_ = r;
        replays_.known = true;
        replaysSt_.known = true;
        HostLog("hub", "replays: %d recent, %d saved of %d", r.recentCount, r.savedCount, r.savedMax);
    }
    virtual void recent(const PcHubRecent& r)
    {
        recent_ = r;
        HostLog("hub", "social: Recent riders: %d (error %d)", r.count, r.error);
        add(kPcHubRecentChanged, 0, 0, r.error, "");
    }
    virtual void me(const PcHubMe& m)
    {
        bool packs = m.packsKnown;
        PcHubMe keep;
        if (!packs) {                   // round TO: an answer without the hub's Track Packs tracks keeps the last
            keep.packsKnown = me_.packsKnown, keep.packCount = me_.packCount;
            memcpy(keep.packs, me_.packs, sizeof keep.packs);
        }
        me_ = m;
        if (!packs) {
            me_.packsKnown = keep.packsKnown, me_.packCount = keep.packCount;
            memcpy(me_.packs, keep.packs, sizeof me_.packs);
        } else {
            PcHubSetPacks(me_.packs, me_.packCount);    // the track browser's rows past SSX 3's
            HostLog("hub", "me: the hub's Track Packs tracks: %d", me_.packCount);
        }
        me_.known = true;
        if (me_.activeRace > 0 && last_.known && last_.raceId == me_.activeRace) {
            // round H6: an answer the service gave before the race's results (both cross on the way): it is over
            HostLog("hub", "me: race %d is over (its results are in): no Rejoin", me_.activeRace);
            me_.activeRace = 0;
        }
        if (m.notice[0]) {              // round K7: a one-time notice (the looks' migration): shown, then gone
            HostLog("hub", "me: a notice from the hub: %s", m.notice);
            PcHubToastNow(m.notice, kPcUiToneInfo);
            PcHubNoticeSeen();
        }
        add(kPcHubMeChanged, 0, 0, 0, m.name);
    }
    virtual void queue(const PcHubQueue& q)
    {
        if (q.ranked && (q.state != queue_.state || q.found != queue_.found || !queue_.ranked))
            HostLog("hub", "queue: ranked %s: %s, %d of %d found, window %d RP, early start %d ms%s%s",
                    PcHubLadderKey(q.ladder),
                    q.state == kPcHubQueueSearching ? "searching" : q.state == kPcHubQueueFound ? "found" : "idle",
                    q.found, q.needed, q.windowRp, q.earlyStartInMs, q.duo ? ", a duo" : "",
                    q.unrankedOffer ? ", the unranked offer" : "");
        if (q.state == kPcHubQueueIdle && q.reason[0]) {   // round R3: a duo's partner left: the search ended
            HostLog("hub", "queue: idle (%s): %s", q.reason, q.message);
            PcHubToast(q.message[0] ? q.message : "The search ended.", kPcHubToastError, kPcUiToneBad, 0, "queue");
        }
        queue_ = q;
        add(kPcHubQueueChanged, 0, 0, 0, 0);
    }
    virtual void match(const PcHubMatch& m)
    {
        match_ = m;
        match_.known = true;
        match_.pick = queue_.matchedKnown && !queue_.matched.ranked ? queue_.matched.format : -1;  // (round MM)
        stampMatch();
        HostLog("hub", "match.found %d: %s, %d riders, from %s%s%s", m.id, m.ballot.known && !m.track.title[0]
                ? "(the vote)" : m.track.title, m.count, m.fromLobby ? "a lobby" : m.ranked ? "the ranked queue"
                : m.matchmade ? "matchmaking" : "quick match", m.rated ? ", rated " : "",
                m.rated ? PcHubLadderKey(m.ratedLadder) : "");
        for (int i = 0; i < m.count; i++)
            HostLog("hub", "  %d %-12s order %d -> %s", i, m.riders[i].id < 0 ? "(AI)" : m.riders[i].name,
                    m.riders[i].order, m.riders[i].id > 0 ? PcHubCharacterName(m.riders[i].assigned) : "AI rider");
        logBallot("match.found");
        add(kPcHubMatchFound, 0, 0, 0, m.track.title);
    }
    /** Round TV2: match_'s client-clock times (Loading's start, the vote's end) from the event's "in" times. */
    void stampMatch()
    {
        unsigned int now = PcHubNowMs();
        match_.startsAt = now + (unsigned int)(match_.startsInMs > 0 ? match_.startsInMs : 0);
        match_.ballot.endsAt = now + (unsigned int)(match_.ballot.endsInMs > 0 ? match_.ballot.endsInMs : 0);
    }
    /** Round TV2: the ballot in the log ("vote 41: voting, 11 s left, 3 humans, 3 open: The Throne 1 | ..."). */
    void logBallot(const char* why)
    {
        const PcHubBallot& b = match_.ballot;
        if (!b.known)
            return;
        char line[256];
        int k = 0, humans = 0;
        for (int i = 0; i < match_.count; i++)
            humans += match_.riders[i].id > 0;
        for (int i = 0; i < b.count && k < (int)sizeof line - 1; i++)
            k += snprintf(line + k, sizeof line - k, "%s%s%s %d%s", i ? " | " : "",
                          b.options[i].random ? "Random" : b.options[i].track.title,
                          b.options[i].marathon ? " (Marathon)" : "", b.options[i].count,
                          b.mine == b.options[i].option ? " (yours)" : "");
        if (b.decided)
            HostLog("hub", "%s: vote %d decided: %s; the winner %d (%s)%s: %s", why, b.id, line, b.winner,
                    b.drawn == 1 ? "a tie drawn" : b.drawn == 2 ? "no votes: drawn" : "a majority",
                    b.winner >= 0 && b.winner < b.count && b.options[b.winner].random ? ", Random" : "",
                    b.drawnTrack.title);
        else
            HostLog("hub", "%s: vote %d: %s%s, %d ms left, %d humans, %d open: %s", why, b.id,
                    PcHubFormatName(b.format)[0] ? PcHubFormatName(b.format) : "Race", match_.fromLobby
                    ? " (the match lobby's)" : "", b.endsInMs, humans, b.openSlots, line);
    }
    /** Round TV2: match.vote (@p kind kPcHubMatchVoted, also a vote call's answer) or match.decided. */
    virtual void matchVote(const PcHubMatch& m, int kind)
    {
        if (match_.known && m.id != match_.id) {
            HostLog("hub", "match.vote %d: not the match shown (%d): dropped", m.id, match_.id);
            return;
        }
        int pick = match_.pick;
        match_ = m;
        match_.known = true;
        match_.pick = pick;
        stampMatch();
        logBallot(kind == kPcHubMatchDecided ? "match.decided" : "match.vote");
        add(kind, 0, 0, 0, m.track.title);
    }
    virtual void matchCancelled(int matchId, const char* why)
    {
        HostLog("hub", "match.cancelled %d: %s", matchId, why ? why : "");
        if (match_.known && match_.id == matchId)
            match_.ballot.known = false;        // (no vote to show: the screen goes back)
        add(kPcHubMatchCancelled, 0, 0, 0, why);
    }
    /** Round K5: GET /v1/me/career answered. */
    virtual void career(const PcHubCareer& c)
    {
        if (!career_.known || career_.has != c.has || strcmp(career_.hash, c.hash))
            HostLog("hub", "career: %s", c.has ? c.hash : "none yet");
        if (c.equipId && (c.equipId != career_.equipId || c.equipState != career_.equipState)) {
            HostLog("hub", "career: equip order %d %s%s%s", c.equipId, c.equipState == kPcHubCtmOrderRunning
                    ? "running" : c.equipState == kPcHubCtmOrderDone ? "done" : "refused",
                    c.equipWhy[0] ? ": " : "", c.equipWhy);     // round K7
            if (career_.known && c.equipId == career_.equipId && c.equipState != kPcHubCtmOrderRunning)
                PcHubToastNow(c.equipState == kPcHubCtmOrderDone ? "Customize saved." : "Customize not saved.",
                              c.equipState == kPcHubCtmOrderDone ? kPcUiToneInfo : kPcUiToneBad);
        }
        for (int ch = 0; c.wonKnown && ch < kPcHubCharacters; ch++)     // round K19: the medals won, as they change
            if (memcmp(&career_.won[ch], &c.won[ch], sizeof c.won[ch])) {
                char line[200] = "";
                for (int i = 0, n = 0; i < kPcHubMedalKinds; i++)
                    n += snprintf(line + n, sizeof line - n, "%s%d/%d/%d/%d", i ? ", " : "", c.won[ch].n[i][0],
                                  c.won[ch].n[i][1], c.won[ch].n[i][2], c.won[ch].n[i][3]);
                HostLog("hub", "career: medals won by %s (race, freestyle, rivals, peak runs): %s",
                        PcHubCharacterName(ch), line);
            }
        career_ = c;
        add(kPcHubCareerChanged, 0, 0, 0, "");
    }
    virtual void careerOrder()          // round K7: career.order, or an equip order's answer: the career again
    {
        HostLog("hub", "career: an order's news: the career asked again");
        PcHubCareerFetch();
    }
    virtual void careerInvite(const char* from)     // round K12: career.invite: a toast; the career page's Join
    {
        char line[96];
        PcHubCtmInviteSet(from);
        HostLog("hub", "career: %s", from && from[0] ? "an invite to ride together" : "the invite was taken back");
        if (!from || !from[0])
            return;                                 // (round K15: the partner stopped waiting)
        snprintf(line, sizeof line, "%s: Conquer the Mountain together?", from);
        PcHubToast(line, kPcHubToastSocial, kPcUiToneInfo, 0, "career");
    }
    /** Round K5: the CTM session (career.segment, career.session, a call's answer); a live segment to the hand-off. */
    virtual void ctm(const PcHubCtm& s)
    {
        static const char* const kStates[] = {"none", "waiting", "starting", "running", "ending", "parked", "ended"};
        char line[200];
        snprintf(line, sizeof line, "session %d %s, segment %d (%s at %d, start %d)%s%s%s%s", s.id,
                 kStates[s.state >= 0 && s.state <= kPcHubCtmEnded ? s.state : 0], s.number,
                 s.kind == kPcHubCtmEvent ? "event" : "world", s.location, s.start, s.live ? ", live" : "",
                 s.boundary[0] ? ", ended: " : "", s.boundary, s.why[0] ? "; parked or ended: why given" : "");
        static char sLast[200];
        if (strcmp(line, sLast)) {
            snprintf(sLast, sizeof sLast, "%s", line);
            HostLog("hub", "career: %s%s%s", line, s.why[0] ? ": " : "", s.why);
        }
        PcHubCtmHeard(s);               // (the hand-off keeps the token: pc/hub/hubctm.cpp)
        ctm_ = s;
        ctm_.known = true;
        if (s.state >= kPcHubCtmWaiting && s.state <= kPcHubCtmParked)
            PcHubCtmInviteSet("");      // (round K15: a session on: the invite is answered)
        memset(ctm_.token, 0, sizeof ctm_.token);
        ctm_.tokenBytes = 0;
        add(kPcHubCtmChanged, 0, 0, 0, s.why);
    }
    virtual void race(const PcHubRace& r)
    {
        race_ = r;
        race_.known = true;
        HostLog("hub", "race.ready: race %d, slot %d, server %s, %s", r.raceId, r.slot, r.server,
                r.tokenBytes ? "a connect token: the hand-off to pc/net" : "no connect token (the Fake): no race");
        add(kPcHubRaceReady, 0, 0, 0, r.server);
        if (r.tokenBytes == kPcHubTokenBytes)
            PcHubRaceReady(race_);
    }
    virtual void results(const PcHubLastRace& r)
    {
        last_ = r;
        last_.known = true;
        // round URC: every rated match has race.results' `ranked` now (RANKED.md 19); the separate ranked queue's
        // (no Race Again, Search ranked again) is the one its match.found said
        last_.rankedQueue = r.ranked && !r.fromLobby && match_.known && match_.ranked;
        HostLog("hub", "race.results: race %d, %d riders%s%s", r.raceId, r.count, r.matchmade ? ", matchmade" : "",
                r.format != kPcHubFormatShowoff ? "" : r.matchResult == kPcHubMatchDraw ? ", Showoff: a draw"
                : r.matchResult == kPcHubMatchWin ? ", Showoff: a win" : ", Showoff");
        for (int i = 0; i < r.count; i++) {
            char board[48] = "";        // round LB1: the leaderboard's rank and best (race.results' rank / best)
            if (r.riders[i].boardRank > 0)
                snprintf(board, sizeof board, " (board #%d, best %d%s)", r.riders[i].boardRank, r.riders[i].boardBest,
                         r.riders[i].newBest ? ", NEW BEST" : "");
            HostLog("hub", "  %d %-12s %s%s%s%s%s", r.riders[i].place, r.riders[i].id < 0 ? "(AI)" : r.riders[i].name,
                    PcHubCharacterName(r.riders[i].character), r.riders[i].finished ? "" : " (did not finish)",
                    r.riders[i].autoRode ? " AUTO" : "", r.riders[i].scoreFrozen ? " (score frozen)" : "", board);
        }
        rankedResults(r);               // round R3: the rank lines, your XP, and their toasts
        add(kPcHubResultsChanged, 0, 0, 0, r.track.title);
        if (r.board[0]) {               // round LB3: its board, your bests and the index: read again when next shown
            BoardSlot* s = slot(r.board, false);
            if (s)
                Due(&s->st);
            Due(&bestsSt_);
            Due(&boardsSt_);
        }
        if (r.outcome != kPcHubRaceFinished)
            HostLog("hub", "race.results: race %d was %s", r.raceId,
                    r.outcome == kPcHubRaceCalledOff ? "called off (nobody joined in time)"
                    : r.outcome == kPcHubRaceCrashed ? "ended by its server's crash (no standings)"
                    : r.outcome == kPcHubRaceEnded   ? "ended by the host"     // round OL1b
                                                     : "not run (no server)");
        if (me_.activeRace > 0 && me_.activeRace == r.raceId) {
            me_.activeRace = 0;         // round H6: the race this account could rejoin is over (Rejoin Race goes)
            add(kPcHubMeChanged, 0, 0, 0, me_.name);
        }
        PcHubRaceOver(last_);           // round H6: a hand-off still waiting for this race ends (the popup's words)
    }
    /** Round R3: race.results' rank lines and XP in the log, your profile due, the toasts queued (RANKED.md 6.3). */
    void rankedResults(const PcHubLastRace& r)
    {
        const PcHubStanding* mine = 0;
        for (int i = 0; i < r.count; i++) {
            const PcHubLadderLine& l = r.riders[i].ladder;
            if (r.riders[i].you)
                mine = &r.riders[i];
            if (!l.known)
                continue;
            char line[96];
            if (l.noShow)
                snprintf(line, sizeof line, "a no-show%s", l.change != kPcHubNoChange ? " (RP lost)" : "");
            else if (l.label[0])
                snprintf(line, sizeof line, "%s %d RP (%+d: place %+d, catch-up %+d)%s%s%s", l.label, l.rp,
                         l.change != kPcHubNoChange ? l.change : 0, l.place != kPcHubNoChange ? l.place : 0,
                         l.catchUp != kPcHubNoChange ? l.catchUp : 0, l.promoted ? ", promoted" : "",
                         l.demoted ? ", demoted" : "", l.placedNow ? ", placed now" : "");
            else
                snprintf(line, sizeof line, "placement %d/%d", l.played, l.of);
            HostLog("hub", "race.results: ranked: %s level %d: %s", r.riders[i].name, r.riders[i].level, line);
        }
        if (r.ranked)       // (round URC: any rated match; ranked_check.sh reads "race.results: ranked LADDER: rated")
            HostLog("hub", "race.results: ranked %s: %s%s", PcHubLadderKey(r.ladder),
                    r.rated ? "rated" : r.why[0] ? r.why : "not rated", last_.rankedQueue ? " (the ranked queue)" : "");
        const PcHubXpGain& x = r.xp;
        if (x.known) {
            char lines[160] = "";
            int k = 0;
            for (int i = 0; i < x.lineCount && k < (int)sizeof lines - 1; i++)
                k += snprintf(lines + k, sizeof lines - k, "%s%s %d", i ? ", " : "", x.lines[i].why, x.lines[i].xp);
            HostLog("hub", "race.results: your XP +%d (%s): level %d%s, %d / %d", x.gained, lines, x.level,
                    x.levelUp ? " (up)" : "", x.intoLevel, x.levelXp);
        }
        if (x.known || r.ranked) {
            Due(&profiles_[0].st);      // your level and ranks again when next shown
            for (int i = 1; i < kProfileSlots; i++)
                Due(&profiles_[i].st);
        }
        // the toasts, most important first (RANKED.md 6.3): they wait while you race
        char text[96];
        if (x.known && x.levelUp) {
            snprintf(text, sizeof text, "Level %d", x.level);
            PcHubToast(text, kPcHubToastResult, kPcUiToneInfo, 0, 0);
        }
        for (int i = 0; x.known && i < x.unlockCount; i++) {
            const PcHubUnlock& u = x.unlocked[i];
            const int kind = PcHubRewardKindOf(u.kind);
            if (PcHubAchTells(kind, u.name))
                continue;                       // round ACGAME: its achievement's message says it
            snprintf(text, sizeof text, "%s unlocked: %s", kind >= 0 ? PcHubRewardKindName(kind) : "Reward", u.name);
            PcHubToast(text, kPcHubToastResult, kPcUiToneInfo, 0, 0);
        }
        // round URC (RANKED.md 19): the rank toasts name the rating ("Promoted: Platinum III (Freestyle)"), and wait
        // behind Show ranks (off: none); a no-show's is the cooldown's, always shown
        const PcHubLadderLine* l = mine ? &mine->ladder : 0;
        if (l && l->known && l->noShow) {
            PcHubToast(last_.rankedQueue ? "You missed the start: ranked opens again after a cooldown."
                                         : "You missed the start: it counts as a leave.", kPcHubToastError,
                       kPcUiToneBad, 0, 0);
            PcHubProfileFetch(0, true);
        } else if (l && l->known && l->placedNow && l->label[0] && PcHubShowRanks()) {
            snprintf(text, sizeof text, "Placed: %s (%s)", l->label, PcHubLadderName(r.ladder));
            PcHubToast(text, kPcHubToastResult, kPcUiToneInfo, 0, 0);
        } else if (l && l->known && l->promoted && l->label[0] && PcHubShowRanks()) {
            snprintf(text, sizeof text, "Promoted: %s (%s)", l->label, PcHubLadderName(r.ladder));
            PcHubToast(text, kPcHubToastResult, kPcUiToneInfo, 0, 0);
        }
        if (last_.rankedQueue && r.outcome == kPcHubRaceCalledOff && !(l && l->noShow))
            PcHubToast("The ranked match was called off: back in the search.", kPcHubToastResult, kPcUiToneNet, 0,
                       "queue");
    }
    virtual void achNews(const PcHubAchNews& n)
    {
        HostLog("hub", "achievements: %d new%s", n.count, n.history ? " (from the history)" : "");
        PcHubAchNewsAdd(n);
        if (n.count)
            PcHubProfileFetch(0, true);
    }
    virtual void profile(const PcHubProfile& p)
    {
        ProfileSlot* s = profileSlot(p.you ? "" : p.name, true);
        bool busy = s->st.busy;
        s->p = p;
        s->st.known = true;
        s->st.busy = busy;
        if (s == &profiles_[0])
            s->cooldownEnds = p.cooldownS > 0 ? PcHubNowMs() + 1000u * (unsigned int)p.cooldownS : 0;
        HostLog("hub", "profile: %s%s: level %d, race %s, freestyle %s, %s, %d course(s), %d match(es)%s", p.name,
                p.you ? " (you)" : "", p.level, p.ranks[0].label[0] ? p.ranks[0].label : p.ranks[0].of ? "placement"
                : p.ranks[0].state == kPcHubRankLocked ? "locked" : "unranked", p.ranks[1].label[0] ? p.ranks[1].label
                : p.ranks[1].of ? "placement" : p.ranks[1].state == kPcHubRankLocked ? "locked" : "unranked",
                p.hidden ? "hidden" : "shown", p.courseCount, p.matchCount,
                p.cooldownS > 0 ? ", a cooldown" : "");
    }
    virtual void vote(const PcHubVote& v, const int* yesIds, int yesCount)
    {
        vote_ = v;
        for (int i = 0; i < match_.count; i++) {        // the riders' votes, for the post-race roster
            match_.riders[i].again = false;
            for (int k = 0; k < yesCount; k++)
                match_.riders[i].again = match_.riders[i].again || (match_.riders[i].id > 0
                                                                    && match_.riders[i].id == yesIds[k]);
        }
        HostLog("hub", "vote: %s, %d / %d yes of %d, %d ms left%s", v.open ? "open" : "closed", v.yes, v.needed,
                v.voters, v.leftMs, v.mine ? ", yours yes" : "");
        add(kPcHubVoteChanged, 0, 0, 0, 0);
    }
    virtual void lobby(const PcHubLobby& l)
    {
        // round HL2: every member logs the next match as the lobby changes it (the host's track and rules, live)
        char now[192];
        int event = PcHubTrackEvent(l.settings.track), n;
        n = snprintf(now, sizeof now, "%s, %s; rules: ", l.settings.track.title, PcHubEventName(event));
        PcHubRulesLines(l.settings.rules, event, now + n, (int)sizeof now - n);
        if (l.state != kPcHubLobbyNone && (strcmp(now, lobbyNext_) != 0 || strcmp(l.code, lobby_.code) != 0))
            HostLog("hub", "lobby %s: the next match: %s", l.code, now);
        snprintf(lobbyNext_, sizeof lobbyNext_, "%s", l.state != kPcHubLobbyNone ? now : "");
        // round PT (fork issue #54): the riders as the Riders panel shows them (the service's assignment), each change
        // logged (tools/online/hub_check.sh check_panel: the last one before a match.found is its line-up)
        char riders[sizeof lobbyRiders_];
        int k = 0;
        riders[0] = 0;
        for (int i = 0; i < l.count && i < kPcHubSlots && l.state != kPcHubLobbyNone; i++) {
            const PcHubMember& m = l.members[i];
            if (m.id <= 0 || k >= (int)sizeof riders - 1)
                continue;
            if (m.ready)
                k += snprintf(riders + k, sizeof riders - k, "%s%s %s, ready %d", k ? "; " : "", m.name,
                              PcHubCharacterName(m.assigned), m.order);
            else
                k += snprintf(riders + k, sizeof riders - k, "%s%s %s, not ready", k ? "; " : "", m.name,
                              PcHubCharacterName(m.assigned));
        }
        if (riders[0] && strcmp(riders, lobbyRiders_) != 0)
            HostLog("hub", "lobby %s: riders: %s", l.code, riders);
        snprintf(lobbyRiders_, sizeof lobbyRiders_, "%s", riders);
        // round TO: who lacks the lobby's Track Packs track (the Riders panel's marks), each change logged
        char needs[sizeof lobbyNeeds_];
        k = 0;
        needs[0] = 0;
        for (int i = 0; i < l.count && i < kPcHubSlots && l.state != kPcHubLobbyNone; i++) {
            const PcHubMember& m = l.members[i];
            if (m.id > 0 && m.needs && k < (int)sizeof needs - 1)
                k += snprintf(needs + k, sizeof needs - k, "%s%s %s", k ? "; " : "", m.name,
                              m.needs == kPcHubNeedsPack ? "needs the pack" : "needs updating");
        }
        if (strcmp(needs, lobbyNeeds_) != 0 && l.state != kPcHubLobbyNone)
            HostLog("hub", "lobby %s: Track Packs: %s", l.code, needs[0] ? needs : "everyone has the track");
        snprintf(lobbyNeeds_, sizeof lobbyNeeds_, "%s", needs);
        if (l.matchmade)
            matchLobby(l);
        lobby_ = l;
        if (l.matchmade)
            lobby_.nextAt = l.nextInMs >= 0 ? PcHubNowMs() + (unsigned int)l.nextInMs : 0;
        add(kPcHubLobbyChanged, 0, 0, 0, l.code);
    }
    virtual void auth(const PcHubAuth& a)
    {
        bool waiting = a.state == kPcHubAuthWaiting && auth_.state != kPcHubAuthWaiting;
        auth_ = a;
        if (a.state == kPcHubAuthWaiting && a.expiresInMs > 0)
            auth_.expiresAt = PcHubNowMs() + (unsigned int)a.expiresInMs;
        if (waiting) {
            pollBusy = expiring = false;
            nextPoll = PcHubNowMs() + (unsigned int)(a.intervalMs > 0 ? a.intervalMs : 5000);
        }
        if (a.state == kPcHubAuthSignedOut && !PcHubRacing()) {
            memset(&me_, 0, sizeof me_);        // another account may sign in next: its own model
            tracksSentFor = 0;                  // round TO: its Track Packs tracks go again, the hub's are its
            PcHubSetPacks(0, 0);
            memset(&queue_, 0, sizeof queue_);
            memset(&lobby_, 0, sizeof lobby_);
            memset(&bests_, 0, sizeof bests_);  // round LB3: the records marked for this account (the index stays)
            memset(&bestsSt_, 0, sizeof bestsSt_);
            memset(slots_, 0, sizeof slots_);
            memset(profiles_, 0, sizeof profiles_);     // round R3: the profiles read as this account
            memset(&replays_, 0, sizeof replays_);      // round RP3: this account's replays and saves
            memset(&replaysSt_, 0, sizeof replaysSt_);
            memset(replaySlots_, 0, sizeof replaySlots_);
            clearSocial();                      // round S3: friends and party are this account's
            PcHubAchNewsClear();                // round ACGAME
            instance_[0] = 0;
        }
        add(kPcHubAuthChanged, 0, 0, 0, a.text);
    }
    virtual void boards(const PcHubBoards& b)
    {
        boards_ = b;
        boards_.known = boardsSt_.known = true;
        HostLog("hub", "records: %d boards (epoch %s, \"%s\")", b.count, b.epoch, b.epochLabel);
    }
    virtual void board(const PcHubBoard& b)
    {
        BoardSlot* s = slot(b.id, true);
        bool busy = s->st.busy;
        s->b = b;
        s->st.known = true;
        s->st.busy = busy;
        char you[24] = "no row of yours";
        if (b.hasYou)
            snprintf(you, sizeof you, "you #%d", b.you.rank);
        HostLog("hub", "records: board %s: %d of %d rows, %d around you, %s", b.id, b.count, b.total, b.aroundCount,
                you);
    }
    virtual void bests(const PcHubBests& b)
    {
        bests_ = b;
        bests_.known = bestsSt_.known = true;
        HostLog("hub", "records: your bests on %d board(s)", b.count);
    }
    virtual void lobbyGone(int type, const char* why)
    {
        // round TV2 (HUB.md 63.4): a match lobby whose next event started while you were on the results: the late
        // rider's note on the Play tab, not a toast; your own Leave: no event at all. Round ML (TRACKVOTE.md 14): a
        // rider back in the lobby goes into the next vote (match.found), so the note is the results' riders' (an older
        // hub's back riders' too); it says the hub's words: the next event started, or the match lobby closed (too
        // few riders back for a next event)
        const PcHubMember* you = 0;
        for (int i = 0; i < lobby_.count; i++)
            if (lobby_.members[i].you)
                you = &lobby_.members[i];
        bool late = type == kPcHubLobbyLeft && lobby_.matchmade && you
                    && (you->where == kPcHubWhereResults || you->where == kPcHubWhereBack
                        || you->where == kPcHubWhereWatching)       // (round ML: left out while watching the replay)
                    && (!why || !why[0] || strstr(why, "next") || strstr(why, "lobby closed"));  // (not a time-out's)
        // your own Leave's answer ({lobby: {state: none}}), or a lobby already gone here (a vote left, Go again's
        // answer after its lobby.left): nothing to tell
        bool mine = type == kPcHubLobbyClosed && (leavingMatch_ || (lobby_.state == kPcHubLobbyNone
                                                                    && !(why && why[0])));
        if (type == kPcHubLobbyClosed)
            leavingMatch_ = false;
        memset(&lobby_, 0, sizeof lobby_);
        HostLog("hub", "lobby %s: %s%s", type == kPcHubLobbyKicked ? "kicked" : type == kPcHubLobbyLeft ? "left"
                : "closed", why ? why : "", late ? " (the late rider's note)" : mine ? " (your leave)" : "");
        if (mine)
            return;
        if (late) {
            lateNote_ = 1;
            snprintf(lateText_, sizeof lateText_, "%s", why && why[0] ? why : "Your group started the next event.");
        } else if (type == kPcHubLobbyLeft) {   // round S3: a party move or a time-out: a toast, not a dialog (6.4)
            PcHubToast(why && why[0] ? why : "You left the lobby", kPcHubToastSocial, kPcUiToneInfo, 0, "left");
        }
        add(type, 0, 0, 0, why);
    }
    /** Round TV2: a match lobby's update in the log: each rider's place as it changes, the next vote's timer. */
    void matchLobby(const PcHubLobby& l)
    {
        static const char* const kWhere[] = {"-", "results", "back", "go again", "left", "watching"};
        char line[256];
        int k = 0;
        line[0] = 0;
        for (int i = 0; i < l.count && k < (int)sizeof line - 1; i++)
            k += snprintf(line + k, sizeof line - k, "%s%s %s", i ? "; " : "", l.members[i].name,
                          kWhere[l.members[i].where >= 0 && l.members[i].where <= 5 ? l.members[i].where : 0]);
        if (strcmp(line, lobbyWhere_) != 0 || l.state != lobby_.state || l.lastRace != lobby_.lastRace)
            HostLog("hub", "lobby %s: the match lobby (%s, after event %d, %s): %s; the next vote %s", l.code,
                    l.format ? PcHubFormatName(l.format) : "Race", l.lastRace, l.state == kPcHubLobbyOpen ? "open"
                    : l.state == kPcHubLobbyStarting ? "starting" : "racing", line, l.nextInMs < 0 ? "not timed yet"
                    : l.nextInMs == 0 ? "now" : "timed");
        snprintf(lobbyWhere_, sizeof lobbyWhere_, "%s", line);
    }
};

Client gClient;
bool gMade;

Client& Get()
{
    if (!gMade) {
        gMade = true;
        const char* kind = PlatSetting("online_hub");
        const char* script = PlatSetting("online_fake");
        if (kind && !strcmp(kind, "http")) {
            const char* at = PlatSetting("online_service");
            gClient.backend = PcHubNewHttp(at, PlatSetting("online_name"));
            HostLog("hub", "back end: %s (the service at %s)", gClient.backend->name(), at);
        } else {
            if (kind && strcmp(kind, "fake") != 0)
                HostLog("hub", "online_hub = \"%s\": not a back end (fake, http); the fake", kind);
            gClient.backend = PcHubNewFake(script ? script : "");
            HostLog("hub", "back end: %s (script \"%s\")", gClient.backend->name(), script ? script : "");
        }
        gClient.backend->startAuth(&gClient.auth_);     // round H5: signed out at once when nothing is stored
    }
    return gClient;
}

int Send(PcHubRequest& r)
{
    Client& c = Get();
    r.id = ++c.nextId;
    r.riders = PcHubGetRiders();
    PcHubLooksFill(&r.riders);          // round H4: each rider's career look goes with the list
    PcHubUbersFill(&r.riders, r.ubers); // round DS: and its career uber tricks
    c.backend->send(r);
    return r.id;
}

int Simple(int kind)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kind;
    return Send(r);
}

/** Round S3: a social call of @p kind on rider @p name (or, for the invite calls, invite id @p name). */
int SocialCall(int kind, const char* name)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kind;
    if (kind == kPcHubReqInviteAccept || kind == kPcHubReqInviteDecline)
        snprintf(r.invite, sizeof r.invite, "%s", name ? name : "");
    else
        snprintf(r.name, sizeof r.name, "%s", name ? name : "");
    HostLog("hub", "social: call %d %s", kind, name ? name : "");
    if (kind == kPcHubReqPartyLeave)
        Get().leaving_ = true;
    return Send(r);
}

/** Round S3: a test step's call made once its condition (@p ready) holds, its reply waited for and logged. */
bool StepCall(Client& c, const char* step, bool ready, int kind, const char* arg)
{
    if (c.testReq && c.testReplied) {
        HostLog("hub", "SSX3_HUB_TEST: %s: %s", step, c.testError ? PcHubErrorText(c.testError) : "done");
        c.testReq = 0;
        return true;
    }
    if (!c.testReq && ready) {
        c.testReplied = false;
        c.testReq = SocialCall(kind, arg);
    }
    return false;
}

// ---- round H2's test driver: SSX3_HUB_TEST ----

/**
 * SSX3_HUB_TEST (tests only: the hub's gates with hidden clients): comma-separated steps run in order by
 * PcHubUpdate, each through the PcHub calls the pages make, once its condition holds: quick (Quick Match), create
 * (a lobby), join:CODE (retried every 2 s until in a lobby), ready (in a lobby, not racing), start:N (the host: N
 * members, all ready), again (Race Again, once the vote is open), raced:N (round H3: N races came back to the front
 * end), rejoin (Rejoin Race, once the service names a race this account is still in), kick (the host removes
 * another member), sleep:S (the next step waits S seconds). The pages are not driven: they follow the events.
 * Round H5: signin / signin:email (the device flow, once signed out; the stub approves the code: --auto-approve or its
 * --ctl file), name:NAME (sets the rider name once one is wanted; a refusal is logged and the next step goes on),
 * signout, signedin (waits for it). Every other step waits until the client is signed in.
 * Round H4: riders:C.C.C.C.C.C (the Riders list by character id), outfit:SEED (random gear on those riders in the
 * test client's career profile; the looks go to the service). Round H4C: focus:ID (pc/ui's focus to item ID, as the
 * pad or the mouse would move it: the lobby's roster rows are m0 .. m5, its Ready / Start button cta).
 * Round TB: press:ACTION (pc/ui's action, as the pad or the keys press it: confirm, back, alt, option, tabprev,
 * tabnext, up, down, left, right, view; the track browser's gate drives it this way).
 * Round TV2: voting (waits until matchmaking's track vote is open; its cards are v0 .. v2: focus:v1,press:confirm
 * votes the second), matchlobby (waits until in a match lobby, open: press:alt is its Go again, press:back its Leave).
 * Round OL1b: rules:K=V/K=V... (the host, in an open lobby: the rules sheet's call, PcHubLobbySetSettings; keys
 * loc (an SSX 3 location: the event follows; round EV: event, after loc, the backcountry's: race, bcjam, freeride;
 * round TB: mode, after loc, one of the track's modes: race, jam, showoff, freeride),
 * format (jam, showoff), heats (1-3), score (best, total, points, time),
 * contact (0, 1), ai (0, 1: a race's AI riders; round PM), start (a start point), session (seconds), finish (0, 1); a
 * refusal is logged and the next step goes
 * on), end (the host's End match, once the lobby's race is under way: the lobby's button's call; the step also runs
 * while this client races), open:rules / open:tracks (the lobby opens that sheet: frame dumps), quickmode:E.F (Quick
 * Match's event and format: PcHubEventKind, PcHubFormat). Round UX2: open:code (the hub's Play tab opens Join lobby's
 * keyboard: frame dumps). Round HL2: open:lobby / open:last (a private lobby after a match: its lobby view or the last
 * match's, as Select switches them). Round HL: open:gaps / open:times (the last match's results compared with the
 * leader, or each rider's own score or time: the results' toggle). Round TO: packs:N (waits until the hub's Track
 * Packs catalogue lists N tracks or more), and rules' key pack=ENGINE (the hub's Track Packs track TRK_GARI, OG_SNOW:
 * its first mode; mode= after it picks another).
 * Round S3 (SOCIAL.md 6.6): friend:NAME (a friend request, once the snapshot came), accept:NAME (once NAME's request
 * waits), invite:NAME (once NAME is an online friend: to your lobby when in one, else to your party), acceptinvite
 * (the newest invite, once one waits), joinfriend:NAME (once NAME's presence is joinable), block:NAME, unblock:NAME,
 * leaveparty (once in a party), friends:N / party:N (wait for N friends / a party of N), busy:1 / busy:0; each call's
 * reply is waited for and logged (a refusal too) and the next step goes on.
 * Round MM (HUB.md 57): picks:C.E.R (Matchmaking's remembered picks: C casual bits Race 1, Jam 2, Showoff 4; E trick
 * events Slopestyle 1, Big Air 2, Super Pipe 4; R ranked bits Race 1, Showoff 2), search (the remembered picks, as
 * the Play tab's Square), search:casual / search:ranked (the casual picks at once, or the ranked ones: the separate
 * ranked queue's, a hub with --ranked-queue; the reply waited for and logged); open:matchmaking (the sheet: frames).
 * Round RP3 (REPLAYS.md 14): open:replays (the Replays tab), then on it open:replay:CODE (the code, as typed),
 * open:saved (the Saved list), open:codekb (Enter code's keyboard), open:watch (Watch the replay shown).
 * Round SV2 (SPECTATORS.md 4.2): spectate / ride (yourself, in an open lobby; the reply waited for and logged, a
 * refusal too); ready passes for a spectator (nothing to ready); a Showoff's spectator rows are sp0 .. sp1, the
 * Spectators strip's chips sp0 .. sp3, the toggle spect.
 */
struct TestDriver {
    char steps[1024];                ///< (round TB: 1024, the track browser's steps)
    char* at;
    bool read;
    unsigned int nextTry;
};
TestDriver gTest;
char gTestOpen[40];                 ///< round OL1b: open:NAME, for the lobby (PcHubTestOpen); R3: open:NAME:ARG

} // namespace

/** Round K15 (pc/testctl.cpp): @p steps after the steps still waiting (SSX3_HUB_TEST's form). */
extern "C" void PcHubTestSteps(const char* steps)
{
    static char next[sizeof gTest.steps];
    if (!gTest.read) {
        const char* e = getenv("SSX3_HUB_TEST");
        snprintf(gTest.steps, sizeof gTest.steps, "%s", e ? e : "");
        gTest.at = gTest.steps[0] ? gTest.steps : 0;
        gTest.read = true;
    }
    snprintf(next, sizeof next, "%s%s%s", gTest.at ? gTest.at : "", gTest.at ? "," : "", steps);
    memcpy(gTest.steps, next, sizeof gTest.steps);
    gTest.at = gTest.steps[0] ? gTest.steps : 0;
}

int PcHubTestNaming(void)
{
    return gTest.at && strstr(gTest.at, "name:") != 0;
}

int PcHubTestOpen(const char* name)
{
    if (strcmp(gTestOpen, name) != 0)
        return 0;
    gTestOpen[0] = 0;
    HostLog("hub", "SSX3_HUB_TEST: open:%s", name);
    return 1;
}

int PcHubTestOpenArg(const char* name, char* arg, int size)
{
    int n = (int)strlen(name);
    if (strncmp(gTestOpen, name, n) != 0 || gTestOpen[n] != ':')
        return 0;
    snprintf(arg, size, "%s", gTestOpen + n + 1);
    HostLog("hub", "SSX3_HUB_TEST: open:%s", gTestOpen);
    gTestOpen[0] = 0;
    return 1;
}

namespace {

/** Round OL1b: rules:K=V/K=V... into @p s (TestStep). */
void TestRules(const char* text, PcHubLobbySettings* s)
{
    char key[16], val[16];
    int used = 0;
    bool aiSet = false;
    for (const char* q = text; sscanf(q, "%15[^=]=%15[^/]%n", key, val, &used) == 2; q += used + (q[used] == '/')) {
        int v = atoi(val);
        if (!strcmp(key, "loc")) {
            int row = -1;                   // round TB: the location's first row of the track table, its default mode
            for (int i = 0; i < PcHubCourseCount() && row < 0; i++)
                row = PcHubCourseAt(i)->location == v ? i : -1;
            if (row >= 0 && PcHubCourseDefaultMode(row) >= 0) {
                PcHubCourseTrack(row, PcHubCourseDefaultMode(row), &s->track);
            } else {                        // a location the table lacks (the service refuses it: a test of that)
                memset(&s->track, 0, sizeof s->track);
                s->track.pack = -1;
                s->track.location = v;
                snprintf(s->track.title, sizeof s->track.title, "%s", PcHubLocationName(v));
            }
            PcHubRulesDefault(&s->rules, PcHubTrackEvent(s->track), s->rules.format);
        } else if (!strcmp(key, "event") || !strcmp(key, "mode")) {
            // round EV: event (after loc): the backcountry's race, bcjam, freeride; round TB: mode (after loc): the
            // track's race, jam, showoff, freeride (its track table row's)
            int row = PcHubCourseIndex(s->track);
            for (int i = 0; key[0] == 'e' && s->track.pack < 0 && i < PcHubCourseCount(); i++) {
                // round MR2: the location's row that runs the event (a Marathon run's own: loc=15/event=peakrace),
                // as the stub's preset_settings; the location's first row took Free Ride for a Marathon event
                const PcHubCourse* c = PcHubCourseAt(i);
                int runs = 0;
                for (int m = 0; c->location == s->track.location && m < kPcHubModeCount; m++)
                    runs |= (c->modes & (1u << m)) && PcHubModeEvent(c->type, m) >= 0
                            && !strcmp(val, PcHubEventKey(PcHubModeEvent(c->type, m)));
                if (runs) {
                    row = i;
                    break;
                }
            }
            int type = row >= 0 ? PcHubCourseAt(row)->type : kPcHubTypeRace;
            for (int m = 0; m < kPcHubModeCount; m++) {
                int e = PcHubModeEvent(type, m);
                bool hit = key[0] == 'e' ? e >= 0 && !strcmp(val, PcHubEventKey(e)) && m != kPcHubModeShowoff
                                         : !strcmp(val, PcHubModeKey(m));
                if (hit && row >= 0) {
                    PcHubCourseTrack(row, m, &s->track);
                    PcHubRulesDefault(&s->rules, PcHubTrackEvent(s->track),
                                      m == kPcHubModeShowoff ? kPcHubFormatShowoff : s->rules.format);
                    break;
                }
            }
        } else if (!strcmp(key, "pack")) {  // round TO: pack=ENGINE, the hub's Track Packs track (its first mode)
            for (int i = 0; i < PcHubCourseCount(); i++) {
                const PcHubPackTrack* p = PcHubCoursePack(i);
                if (p && !strcmp(p->engine, val) && PcHubCourseDefaultMode(i) >= 0) {
                    PcHubCourseTrack(i, PcHubCourseDefaultMode(i), &s->track);
                    PcHubRulesDefault(&s->rules, PcHubTrackEvent(s->track), s->rules.format);
                    break;
                }
            }
        } else if (!strcmp(key, "format")) {
            s->rules.format = !strcmp(val, "showoff") ? kPcHubFormatShowoff : kPcHubFormatJam;
        } else if (!strcmp(key, "heats")) {
            s->rules.heats = v;
        } else if (!strcmp(key, "score")) {
            s->rules.heatScore = !strcmp(val, "total") ? kPcHubHeatTotal : kPcHubHeatBest;
            s->rules.raceScore = !strcmp(val, "time") ? kPcHubRaceTime : kPcHubRacePoints;
        } else if (!strcmp(key, "contact")) {
            s->rules.contact = v;
        } else if (!strcmp(key, "ai")) {          // round PM (fork issue #49): AI riders in the open slots
            s->rules.ai = v;
            aiSet = true;
        } else if (!strcmp(key, "start")) {
            s->rules.start = v;
        } else if (!strcmp(key, "session")) {
            s->rules.session = v;
        } else if (!strcmp(key, "finish")) {
            s->rules.finish = v;
        }
    }
    if (aiSet)                              // round HUI (fork issue #83): ai= is the host's choice (the Rules row's)
        PcHubLobbySetAiChoice(s->rules.ai);
    else                                    // else the lobby's: that choice, or the track's default
        s->rules.ai = PcHubLobbyAi(s->track);
    PcHubRulesFit(&s->rules, PcHubTrackEvent(s->track), s->track.location);
}

/**
 * Round K5: SSX3_HUB_TEST's ctm: steps (HUB.md 74), once the service offers CTM: ctm:open (the career page opens from
 * the hub's Play tab: its entry's Confirm), ctm:start[:C] (a session with character C, default 4; the reply waited
 * for and logged), ctm:continue[:LOC] (at location LOC, else the session's own place), ctm:end (likewise; it also
 * runs while a segment's hand-off is under way: the hub is not pumped during the segment itself), ctm:wait:STATE
 * (until the session's state is STATE: none, waiting, starting, running, ending, parked or ended; none matches ended
 * too), ctm:segments:N (until N segments came back to the front end in this process), ctm:save (the offline saves'
 * dump, SSX3_CTM_SAVE_TEST); round K6: ctm:lodge (the career page's Enter the lodge, at a lodge's door; its steps:
 * SSX3_CTM_LODGE_TEST), ctm:order:STATE (until the lodge's last order is none, running, done or refused).
 * @return true when done
 */
bool CtmStep(Client& c, const char* step)
{
    static const char* const kStates[] = {"none", "waiting", "starting", "running", "ending", "parked", "ended"};
    const PcHubCtm& s = c.ctm_;
    if (!PcHubCtmOffered())
        return false;
    if (!strcmp(step, "ctm:open"))
        return PcHubCtmTestOpen();
    if (!strncmp(step, "ctm:wait:", 9)) {
        int st = s.known ? s.state : 0;
        return !strcmp(step + 9, kStates[st >= 0 && st <= kPcHubCtmEnded ? st : 0])
               || (!strcmp(step + 9, "none") && st == kPcHubCtmEnded);
    }
    if (!strncmp(step, "ctm:segments:", 13))
        return PcHubCtmSegmentsBack() >= atoi(step + 13);
    if (!strcmp(step, "ctm:save"))
        return PcHubCtmSaveDump("SSX3_HUB_TEST"), true;
    if (!strcmp(step, "ctm:lodge"))                 // round K6: the career page's Enter the lodge
        return PcHubLodgeTestOpen();
    if (!strncmp(step, "ctm:order:", 10)) {         // round K6: until the lodge's last order is STATE
        static const char* const kOrder[] = {"none", "running", "done", "refused"};
        int st = s.known && s.orderState >= 0 && s.orderState <= kPcHubCtmOrderRefused ? s.orderState : 0;
        return !strcmp(step + 10, kOrder[st]);
    }
    if (c.testReq && c.testReplied) {
        HostLog("hub", "SSX3_HUB_TEST: %s: %s", step, c.testError ? PcHubErrorText(c.testError) : "done");
        c.testReq = 0;
        return true;
    }
    if (c.testReq)
        return false;
    c.testReplied = false;
    if (!strncmp(step, "ctm:start", 9))
        c.testReq = PcHubCtmStart(step[9] == ':' ? atoi(step + 10) : 4);
    else if (!strncmp(step, "ctm:continue", 12))
        c.testReq = step[12] == ':' ? PcHubCtmContinueAt(atoi(step + 13)) : PcHubCtmContinue();
    else if (!strncmp(step, "ctm:rider:", 10))      // round K18: at a lodge's door
        c.testReq = PcHubCtmSwitchRider(atoi(step + 10));
    else if (!strcmp(step, "ctm:end"))
        c.testReq = PcHubCtmEnd();
    else
        return HostLog("hub", "SSX3_HUB_TEST: %s: no such step", step), true;
    return false;
}

void TestStep()
{
    if (!gTest.read) {
        gTest.read = true;
        const char* e = getenv("SSX3_HUB_TEST");
        snprintf(gTest.steps, sizeof gTest.steps, "%s", e ? e : "");
        gTest.at = gTest.steps[0] ? gTest.steps : 0;
        if (gTest.at)
            HostLog("hub", "SSX3_HUB_TEST: %s", gTest.steps);
    }
    if (!gTest.at || PcHubNowMs() < gTest.nextTry)
        return;
    if (PcHubRacing() && strncmp(gTest.at, "end", 3) != 0 && strncmp(gTest.at, "ctm:end", 7) != 0)
        return;                             // round OL1b: only End match runs during a race's hand-off (K5: ctm:end)
    char step[96];
    const char* comma = strchr(gTest.at, ',');
    int len = comma ? (int)(comma - gTest.at) : (int)strlen(gTest.at);
    snprintf(step, sizeof step, "%.*s", len, gTest.at);
    const PcHubLobby& l = PcHubGetLobby();
    const PcHubMember* you = PcHubLobbyYou();
    const PcHubAuth& a = PcHubGetAuth();
    Client& c = Get();
    bool done = false;
    bool authStep = !strncmp(step, "signin", 6) || !strncmp(step, "name:", 5) || !strcmp(step, "signout")
                    || !strcmp(step, "signedin") || !strncmp(step, "sleep:", 6) || !strncmp(step, "raced:", 6);
    if (!authStep && a.state != kPcHubAuthSignedIn)
        return;                             // round H5: the hub's steps wait for the sign-in
    gTest.nextTry = PcHubNowMs() + 500;
    if (!strncmp(step, "signin", 6)) {
        // round H5: signin[:email]: the device flow from the sign-in screen (the code is approved by the stub)
        if (a.state == kPcHubAuthSignedOut)
            PcHubSignIn(!strcmp(step, "signin:email") ? kPcHubEmail : kPcHubDiscord), done = true;
        done = done || a.state == kPcHubAuthSignedIn || a.state == kPcHubAuthNeedName;
    } else if (!strncmp(step, "name:", 5)) {
        // name:NAME: once a name is wanted, set it and wait for the reply (a refusal moves on: the next step can try
        // another); done at once when the account already has one
        if (c.testReq && c.testReplied) {
            HostLog("hub", "SSX3_HUB_TEST: %s: %s", step, c.testError ? PcHubErrorText(c.testError) : "set");
            c.testReq = 0;
            done = true;
        } else if (!c.testReq && a.state == kPcHubAuthNeedName) {
            c.testReplied = false;
            c.testReq = PcHubSetName(step + 5);
        } else if (!c.testReq && a.state == kPcHubAuthSignedIn) {
            done = true;
        }
    } else if (!strcmp(step, "signout")) {
        if (a.state == kPcHubAuthSignedIn)
            PcHubSignOut(), done = true;
    } else if (!strcmp(step, "signedin")) {
        done = a.state == kPcHubAuthSignedIn;
    } else if (!strcmp(step, "quick")) {
        PcHubQueueStart(PcHubGetQueueChoices());
        done = true;
    } else if (!strcmp(step, "voting")) {          // round TV2: waits until a track vote is open (Match found's)
        done = c.match_.known && c.match_.ballot.known && !c.match_.ballot.decided;
    } else if (!strcmp(step, "matchlobby")) {      // round TV2: waits until in a match lobby, open
        done = l.state == kPcHubLobbyOpen && l.matchmade;
    } else if (!strcmp(step, "create")) {
        PcHubLobbyCreate(PcHubGetLobbyChoices());
        done = true;
    } else if (!strncmp(step, "join:", 5)) {
        done = l.state != kPcHubLobbyNone;
        if (!done)
            PcHubLobbyJoin(step + 5), gTest.nextTry = PcHubNowMs() + 2000;
    } else if (!strcmp(step, "ready")) {     // (round LU, fork issue #74: the host is ready already)
        if (you && l.state == kPcHubLobbyOpen && !you->ready && !you->host && !you->spectator)
            PcHubLobbyReady(true);
        done = you && (you->ready || you->host || you->spectator);     // (round SV2: a spectator readies nothing)
    } else if (!strcmp(step, "spectate") || !strcmp(step, "ride")) {
        // round SV2: spectate / ride: yourself, once the lobby says so (a refusal: logged, and on)
        bool on = step[0] == 's';
        if (c.testReq && c.testReplied) {
            HostLog("hub", "SSX3_HUB_TEST: %s: %s", step, c.testError ? PcHubErrorText(c.testError) : "done");
            c.testReq = 0;
            done = true;
        } else if (!c.testReq && you && l.state == kPcHubLobbyOpen) {
            c.testReplied = false;
            c.testReq = PcHubLobbySpectate(0, on);
        }
    } else if (!strncmp(step, "start:", 6)) {
        bool all = l.count >= atoi(step + 6);
        for (int i = 0; i < l.count; i++)
            all = all && (l.members[i].ready || l.members[i].host);
        if (you && you->host && all && l.state == kPcHubLobbyOpen) {
            PcHubLobbyStart();
            done = true;
        }
    } else if (!strncmp(step, "rules:", 6)) {
        if (c.testReq && c.testReplied) {
            HostLog("hub", "SSX3_HUB_TEST: %s: %s", step, c.testError ? PcHubErrorText(c.testError) : "set");
            c.testReq = 0;
            done = true;
        } else if (!c.testReq && you && you->host && l.state == kPcHubLobbyOpen) {
            PcHubLobbySettings s = l.settings;
            TestRules(step + 6, &s);
            c.testReplied = false;
            c.testReq = PcHubLobbySetSettings(s);
        }
    } else if (!strcmp(step, "end")) {
        if (you && you->host && (l.state == kPcHubLobbyRacing || l.state == kPcHubLobbyStarting)) {
            HostLog("hub", "SSX3_HUB_TEST: end: the host ends the match");
            PcHubLobbyEnd();
            done = true;
        }
    } else if (!strncmp(step, "open:", 5)) {
        snprintf(gTestOpen, sizeof gTestOpen, "%s", step + 5);
        done = true;
    } else if (!strncmp(step, "quickmode:", 10)) {
        PcHubQueueRequest q = PcHubGetQueueChoices();
        if (sscanf(step + 10, "%d.%d", &q.mode, &q.format) >= 1)
            PcHubSetQueueChoices(q);
        done = true;
    } else if (!strncmp(step, "raced:", 6)) {
        done = PcHubRacesBack() >= atoi(step + 6);
    } else if (!strncmp(step, "packs:", 6)) {   // round TO: the hub's Track Packs catalogue has N tracks or more
        done = PcHubPackCount() >= atoi(step + 6);
        if (done)
            HostLog("hub", "SSX3_HUB_TEST: %s: the hub lists %d Track Packs tracks", step, PcHubPackCount());
    } else if (!strncmp(step, "sleep:", 6)) {
        gTest.nextTry = PcHubNowMs() + 1000u * (unsigned int)atoi(step + 6);  // round H3: the next step waits
        done = true;
    } else if (!strcmp(step, "kick")) {
        for (int i = 0; i < l.count && !done; i++) {     // round H3: the host removes the first other member
            if (you && you->host && l.members[i].id > 0 && &l.members[i] != you) {
                PcHubLobbyKick(l.members[i].id);
                done = true;
            }
        }
    } else if (!strncmp(step, "riders:", 7)) {
        // round H4: riders:C.C.C.C.C.C sets the Riders list (character ids by rank, dot-separated)
        PcHubRiders r = PcHubGetRiders();
        const char* q = step + 7;
        for (int k = 0; k < kPcHubSlots && *q; k++) {
            r.rank[k].character = (signed char)atoi(q);
            while (*q && *q != '.')
                q++;
            if (*q == '.')
                q++;
        }
        PcHubSetRiders(r);
        done = true;
    } else if (!strncmp(step, "outfit:", 7) || !strncmp(step, "rawoutfit:", 10)) {
        // round H4: outfit:SEED shows random gear on the six riders in this (test) client's career profile, then
        // sends the list with its looks; rawoutfit:SEED (H4B) also keeps gear whose texture files are missing
        bool raw = step[0] == 'r';
        HostLog("hub", "SSX3_HUB_TEST: %s: %d bolts changed", step, PcHubTestOutfit(atoi(step + (raw ? 10 : 7)), !raw));
        PcHubSetRiders(PcHubGetRiders());
        done = true;
    } else if (!strncmp(step, "focus:", 6)) {
        PcUiFocus(step + 6);                        // round H4C: the scene's camera follows the roster's focus
        done = true;
    } else if (!strncmp(step, "press:", 6)) {
        // round TB: press:ACTION, the pad's or the keys' press of pc/ui's action (confirm, back, alt, option,
        // tabprev, tabnext, up, down, left, right, view) on the screen showing: its own code takes it (the track
        // browser's filters, cards and pop-out); a step every 0.5 s at most
        static const char* const kActions[] = {"confirm", "back", "alt", "option", "tabprev", "tabnext",
                                               "up", "down", "left", "right", "view"};
        int a = 0;
        while (a < (int)(sizeof kActions / sizeof kActions[0]) && strcmp(step + 6, kActions[a]) != 0)
            a++;
        if (a < (int)(sizeof kActions / sizeof kActions[0]))
            PcUiPushAction(a);
        else
            HostLog("hub", "SSX3_HUB_TEST: %s: no such action", step);
        done = true;
    } else if (!strncmp(step, "ranked:", 7)) {
        // round R3: ranked:race / ranked:freestyle (round LM; ranked:trick, ranked:showoff too: the separate ranked
        // queue's search), ranked:race:NAME (a duo's, --test-duos); waits for the reply, logs it (a refusal too) and
        // goes on
        if (c.testReq && c.testReplied) {
            HostLog("hub", "SSX3_HUB_TEST: %s: %s", step, c.testError ? PcHubErrorText(c.testError) : "searching");
            c.testReq = 0;
            done = true;
        } else if (!c.testReq) {
            char lad[16] = "", duo[kPcHubNameMax] = "";
            sscanf(step + 7, "%15[a-z]:%12s", lad, duo);
            c.testReplied = false;
            c.testReq = PcHubRankedStart(PcHubLadderOf(lad) == kPcHubLadderFreestyle ? kPcHubLadderFreestyle
                                                                                      : kPcHubLadderRace, duo);
        }
    } else if (!strncmp(step, "picks:", 6)) {
        // round MM: picks:CASUAL.EVENTS.RANKED (bits: Race 1, Jam 2, Showoff 4; Slopestyle 1, Big Air 2, Super Pipe
        // 4; Race 1, Showoff 2) the Matchmaking sheet's remembered picks, as a player's ticks leave them
        PcHubQueueRequest q = PcHubGetQueueChoices();
        if (sscanf(step + 6, "%d.%d.%d", &q.picks, &q.events, &q.ranked) == 3)
            PcHubSetQueueChoices(q);
        done = true;
    } else if (!strncmp(step, "search", 6) && (!step[6] || step[6] == ':')) {
        // round MM: search (the remembered picks: the Play tab's Square), search:casual, search:ranked; waits for the
        // reply, logs it (a refusal too) and goes on
        if (c.testReq && c.testReplied) {
            HostLog("hub", "SSX3_HUB_TEST: %s: %s", step, c.testError ? PcHubErrorText(c.testError) : "searching");
            c.testReq = 0;
            done = true;
        } else if (!c.testReq) {
            c.testReplied = false;
            c.testReq = !step[6] ? PcHubSearchLast()
                        : PcHubSearch(PcHubGetQueueChoices(), !strcmp(step + 7, "ranked"));
            done = !c.testReq;
        }
    } else if (!strcmp(step, "unranked")) {         // round R3: the unranked offer, once the queue makes it
        if (PcHubGetQueue().unrankedOffer) {
            PcHubRankedUnranked();
            done = true;
        }
    } else if (!strncmp(step, "profile:", 8)) {     // round R3: profile:NAME (me: yours) read, its answer waited for
        const char* who = strcmp(step + 8, "me") ? step + 8 : "";
        const PcHubReadState& st = PcHubProfileState(who);
        if ((st.known || st.error) && !st.busy) {
            const PcHubProfile* p = PcHubGetProfile(who);
            HostLog("hub", "SSX3_HUB_TEST: %s: %s", step, p ? (p->hidden ? "hidden" : "shown") : st.text);
            done = true;
        } else if (!st.busy) {
            PcHubProfileFetch(who, true);
        }
    } else if (!strncmp(step, "hide:", 5)) {        // round R3: hide:1 / hide:0, "Hide my stats"
        PcHubProfileHide(atoi(step + 5) != 0);
        done = true;
    } else if (!strncmp(step, "wear:", 5)) {        // round ACGAME: wear:KIND:ID (no ID: taken off)
        char kind[16] = "";
        const char* id = strchr(step + 5, ':');
        snprintf(kind, sizeof kind, "%.*s", (int)(id ? id - step - 5 : (long)strlen(step + 5)), step + 5);
        if (PcHubRewardKindOf(kind) >= 0)
            PcHubProfileWear(PcHubRewardKindOf(kind), id ? id + 1 : "");
        done = true;
    } else if (!strncmp(step, "ranks:", 6)) {       // round URC: ranks:1 / ranks:0, "Show ranks"
        PcHubSetShowRanks(atoi(step + 6) != 0);
        done = true;
    } else if (!strncmp(step, "friend:", 7)) {      // round S3: the social steps (above)
        done = StepCall(c, step, c.social_.known, kPcHubReqFriendAdd, step + 7);
    } else if (!strncmp(step, "accept:", 7)) {
        done = StepCall(c, step, Client::Has(c.social_.in[0].name, c.social_.inCount, sizeof c.social_.in[0], step + 7),
                        kPcHubReqFriendAccept, step + 7);
    } else if (!strncmp(step, "invite:", 7)) {
        const PcHubFriend* f = PcHubFriendOf(step + 7);
        done = StepCall(c, step, f && f->presence.state != kPcHubPresOffline,
                        c.lobby_.state != kPcHubLobbyNone ? kPcHubReqLobbyInvite : kPcHubReqPartyInvite, step + 7);
    } else if (!strcmp(step, "acceptinvite")) {
        done = StepCall(c, step, c.social_.inviteCount > 0, kPcHubReqInviteAccept, c.social_.invites[0].id);
    } else if (!strncmp(step, "joinfriend:", 11)) {
        const PcHubFriend* f = PcHubFriendOf(step + 11);
        done = StepCall(c, step, f && f->presence.joinable, kPcHubReqFriendJoin, step + 11);
    } else if (!strncmp(step, "block:", 6)) {
        done = StepCall(c, step, c.social_.known, kPcHubReqBlock, step + 6);
    } else if (!strncmp(step, "unblock:", 8)) {
        done = StepCall(c, step, c.social_.known, kPcHubReqUnblock, step + 8);
    } else if (!strcmp(step, "leaveparty")) {
        done = StepCall(c, step, c.party_.in, kPcHubReqPartyLeave, "");
    } else if (!strncmp(step, "friends:", 8)) {
        done = c.social_.known && c.social_.friendCount >= atoi(step + 8);
    } else if (!strncmp(step, "party:", 6)) {
        done = c.party_.in && c.party_.count == atoi(step + 6);
    } else if (!strncmp(step, "busy:", 5)) {
        PcHubSetBusy(atoi(step + 5) != 0);
        done = true;
    } else if (!strcmp(step, "toasts")) {           // round R3: waits until the toast queue is empty
        done = PcHubToastsWaiting() == 0 && !PcUiToastShowing(0);
    } else if (!strcmp(step, "rejoin")) {
        done = PcHubGetMe().known && PcHubGetMe().activeRace > 0 && PcHubRejoin() > 0;
    } else if (!strcmp(step, "again")) {
        if (PcHubGetVote().open) {
            PcHubRaceAgain(true);
            done = true;
        }
    } else if (!strncmp(step, "ctm:", 4)) {         // round K5: online Conquer the Mountain (HUB.md 74)
        done = CtmStep(c, step);
    } else {
        HostLog("hub", "SSX3_HUB_TEST: unknown step \"%s\"", step);
        done = true;
    }
    if (done) {
        HostLog("hub", "SSX3_HUB_TEST: %s", step);
        gTest.at = comma ? (char*)comma + 1 : 0;
    }
}

// ---- the PC save: pc/hub.txt ----

bool gLoaded;
PcHubRiders gRiders;
PcHubQueueRequest gQueueChoices;
PcHubLobbySettings gLobbyChoices;
int gCodeHidden;                ///< round H7: the lobby code hidden (Show / Hide)
int gShowRanks = 1;             ///< round URC: "Show ranks" (RANKED.md 19.4; on by default)
/** Round HUI (fork issue #83): the host's AI riders choice and the lobby it was made in (id 0: none); not saved. */
struct {
    int lobby;
    char code[kPcHubCodeLen + 1];
    int ai;
} gAiChoice;

void Path(char* path, unsigned int n)
{
    snprintf(path, n, "%s/pc/hub.txt", SaveFsRoot());
}

void DefaultTrack(PcHubTrack* t)
{
    memset(t, 0, sizeof *t);
    t->pack = -1;
    t->location = 0;
    snprintf(t->title, sizeof t->title, "Snow Jam");
    t->mode = 0;
}

void Load()
{
    if (gLoaded)
        return;
    gLoaded = true;
    PcHubDefaultRiders(&gRiders);
    memset(&gQueueChoices, 0, sizeof gQueueChoices);
    gQueueChoices.picks = kPcHubPickRace;       // round MM: the first time ever, casual Race (Quick Match's default)
    gQueueChoices.events = kPcHubEventsAll;
    gQueueChoices.ranked = 1 << kPcHubLadderRace;
    memset(&gLobbyChoices, 0, sizeof gLobbyChoices);
    DefaultTrack(&gLobbyChoices.track);
    gLobbyChoices.visibility = 1;               // round S3 (Q-S3): new lobbies: Friends can join
    gQueueChoices.format = kPcHubFormatJam;     // round OL1b: a trick event's format, Jam until the player picks
    PcHubRulesDefault(&gLobbyChoices.rules, PcHubTrackEvent(gLobbyChoices.track), kPcHubFormatJam);
    bool rules = false, typed = false, picked = false;
    char path[512];
    Path(path, sizeof path);
    unsigned char* data = 0;
    unsigned int size = 0;
    if (SaveFsReadAll(path, &data, &size) != 0 || !data) {
        HostLog("hub", "%s: none yet; the default Riders list", path);
        return;
    }
    PcHubRiders r = gRiders;
    char* p = (char*)data;
    char* end = p + size;
    int ranks = 0;
    while (p < end) {
        char* nl = (char*)memchr(p, '\n', end - p);
        char line[256];
        unsigned int len = (unsigned int)((nl ? nl : end) - p);
        if (len >= sizeof line)
            len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        p = nl ? nl + 1 : end;
        int rank, ch, a, b, c, k, v = 0, used = 0;
        PcHubRules ru = gLobbyChoices.rules;    // round HUI: the fields the line lacks (ai) are the defaults
        char engine[16], title[40];
        if (sscanf(line, "rider %d %d%n", &rank, &ch, &used) == 2 && rank >= 1 && rank <= kPcHubSlots) {
            r.rank[rank - 1].character = (signed char)ch;
            memset(r.rank[rank - 1].items, 0, sizeof r.rank[rank - 1].items);
            const char* q = line + used;    // the look's items (round H4: up to kPcHubLookItems; H1-H5 wrote 8)
            for (int k = 0, it, m; k < kPcHubLookItems && sscanf(q, "%d%n", &it, &m) == 1; k++, q += m)
                r.rank[rank - 1].items[k] = (unsigned short)it;
            ranks++;
        } else if (sscanf(line, "quick_match %d %d %d", &a, &b, &c) == 3) {
            gQueueChoices.mode = a, gQueueChoices.pool = b, gQueueChoices.region = c;
        } else if (sscanf(line, "quick_format %d", &a) == 1) {     // round OL1b
            gQueueChoices.format = a;
        } else if (sscanf(line, "matchmaking %d %d %d", &a, &b, &c) == 3) {    // round MM (HUB.md 57)
            gQueueChoices.picks = a & kPcHubPicksAll, gQueueChoices.events = b & kPcHubEventsAll;
            gQueueChoices.ranked = c & ((1 << kPcHubLadders) - 1);
            picked = true;
        } else if (sscanf(line, "lobby_rules %d %d %d %d %d %d %d %d", &ru.format, &ru.heats, &ru.heatScore,
                          &ru.raceScore, &ru.contact, &ru.start, &ru.session, &ru.finish) == 8) {
            gLobbyChoices.rules = ru;               // round OL1b: the host's last rules (fitted to the track below)
            rules = true;
        } else if (sscanf(line, "code_hidden %d", &a) == 1) {
            gCodeHidden = a != 0;
        } else if (sscanf(line, "show_ranks %d", &a) == 1) {       // round URC
            gShowRanks = a != 0;
        } else if ((k = sscanf(line, "lobby %d %d %d %d", &a, &b, &c, &v)) >= 3) {
            // round S3 (SOCIAL.md 4.5): the line's version (4th); one saved before 0.9.0 reads as Friends can join
            gLobbyChoices.emptySlots = a, gLobbyChoices.visibility = k == 4 && v >= 1 ? b : 1, gLobbyChoices.region = c;
        } else if (sscanf(line, "lobby_track %d %d %d %15s %39[^\n]", &a, &b, &c, engine, title) == 5) {
            PcHubTrack& t = gLobbyChoices.track;
            t.pack = a, t.location = b, t.mode = c;
            snprintf(t.engine, sizeof t.engine, "%s", strcmp(engine, "-") ? engine : "");
            snprintf(t.title, sizeof t.title, "%s", title);
        } else if (sscanf(line, "lobby_track_type %15s", engine) == 1) {     // round TB: after lobby_track
            gLobbyChoices.track.type = PcHubTypeOfKey(engine) < 0 ? kPcHubTypeRace : PcHubTypeOfKey(engine);
            typed = true;
        }
    }
    free(data);
    PcHubTrack& lt = gLobbyChoices.track;   // round TB: a save before the track's type: its location's first row
    if (!typed && lt.pack < 0 && PcHubCourseIndex(lt) >= 0)
        lt.type = PcHubCourseAt(PcHubCourseIndex(lt))->type;
    int event = PcHubTrackEvent(gLobbyChoices.track);   // round OL1b: the rules fit the track (the defaults if none)
    if (!rules)
        PcHubRulesDefault(&gLobbyChoices.rules, event, kPcHubFormatJam);
    PcHubRulesFit(&gLobbyChoices.rules, event, gLobbyChoices.track.location);
    if ((!PcHubEventTrick(gQueueChoices.mode) && gQueueChoices.mode != kPcHubEventRace)
        || gQueueChoices.mode > kPcHubEventSuperPipe)
        gQueueChoices.mode = kPcHubEventRace;   // Quick Match: races and the trick events (not Free Ride, round EV's)
    if (gQueueChoices.format != kPcHubFormatShowoff)
        gQueueChoices.format = kPcHubFormatJam;
    if (!picked) {      // round MM: a save before Matchmaking: its Quick Match choice (a trick event's alone), casual
        bool trick = PcHubEventTrick(gQueueChoices.mode) != 0;
        gQueueChoices.picks = !trick ? kPcHubPickRace
                              : gQueueChoices.format == kPcHubFormatShowoff ? kPcHubPickShowoff : kPcHubPickJam;
        gQueueChoices.events = trick ? 1 << (gQueueChoices.mode - 1) : kPcHubEventsAll;
        gQueueChoices.ranked = 1 << kPcHubLadderRace;
    }
    if (!gQueueChoices.events)
        gQueueChoices.events = kPcHubEventsAll;     // (at least one trick event stays on)
    if (ranks == kPcHubSlots && PcHubRidersValid(r))
        gRiders = r;
    else
        HostLog("hub", "%s: the Riders list is not six distinct riders; the default list", path);
    HostLog("hub", "%s: riders %s %s %s %s %s %s", path, PcHubCharacterName(gRiders.rank[0].character),
            PcHubCharacterName(gRiders.rank[1].character), PcHubCharacterName(gRiders.rank[2].character),
            PcHubCharacterName(gRiders.rank[3].character), PcHubCharacterName(gRiders.rank[4].character),
            PcHubCharacterName(gRiders.rank[5].character));
}

void Save()
{
    char text[2048], path[512], dir[512];
    int n = snprintf(text, sizeof text, "# SSX 3 PC: the online hub's Riders list and choices (pc/hub/hub.cpp)\n"
                     "version 1\n");
    for (int i = 0; i < kPcHubSlots; i++) {
        const PcHubLook& l = gRiders.rank[i];
        n += snprintf(text + n, sizeof text - n, "rider %d %d", i + 1, l.character);
        for (int k = 0; k < kPcHubLookItems; k++)
            n += snprintf(text + n, sizeof text - n, " %u", l.items[k]);
        n += snprintf(text + n, sizeof text - n, "\n");
    }
    n += snprintf(text + n, sizeof text - n, "quick_match %d %d %d\nlobby %d %d %d 1\n", gQueueChoices.mode,
                  gQueueChoices.pool, gQueueChoices.region, gLobbyChoices.emptySlots, gLobbyChoices.visibility,
                  gLobbyChoices.region);
    const PcHubTrack& t = gLobbyChoices.track;
    n += snprintf(text + n, sizeof text - n, "lobby_track %d %d %d %s %s\nlobby_track_type %s\n", t.pack, t.location,
                  t.mode, t.engine[0] ? t.engine : "-", t.title, PcHubTypeKey(t.type));
    const PcHubRules& ru = gLobbyChoices.rules;
    n += snprintf(text + n, sizeof text - n, "quick_format %d\nlobby_rules %d %d %d %d %d %d %d %d\n",
                  gQueueChoices.format, ru.format, ru.heats, ru.heatScore, ru.raceScore, ru.contact, ru.start,
                  ru.session, ru.finish);
    n += snprintf(text + n, sizeof text - n, "code_hidden %d\nmatchmaking %d %d %d\nshow_ranks %d\n", gCodeHidden,
                  gQueueChoices.picks, gQueueChoices.events, gQueueChoices.ranked, gShowRanks);
    snprintf(dir, sizeof dir, "%s/pc", SaveFsRoot());
    SaveFsMkdirs(dir);
    Path(path, sizeof path);
    if (SaveFsWriteAtomic(path, text, (unsigned int)n) != 0)
        HostLog("hub", "%s: not written (%s)", path, SaveFsError());
}

} // namespace

int PcHubCodeHidden(void)
{
    Load();
    return gCodeHidden;
}

void PcHubSetCodeHidden(int hidden)
{
    Load();
    gCodeHidden = hidden != 0;
    Save();
}

int PcHubEnabled(void)
{
    return atoi(PcSettingOr("online", "0")) != 0;
}

unsigned int PcHubNowMs(void)
{
    // the game's frames, not the host clock: the front end runs one frame per 59.94 Hz tick in real time and in
    // lockstep alike, so a scripted run sees the Fake's timers at the same frames every time
    int frame = PlatInputFrame();
    return frame < 0 ? 0u : (unsigned int)((unsigned long long)frame * 1001ull / 60ull);
}

/**
 * Round TO (alpha A7): this PC's Track Packs tracks to the hub (PUT /v1/me/tracks: PcHubInstalledTracks) once the
 * account is known, and again whenever they change (a pack added, updated or removed); its answer carries the hub's
 * own tracks (me.tracks: the track browser's rows).
 */
void TracksSend(Client& c)
{
    if (!c.me_.known || c.me_.id <= 0 || !c.me_.nameSet)
        return;
    int n = 0;
    const char* now = PcHubInstalledTracks(&n);
    if (c.tracksSentFor == c.me_.id && !strcmp(now, c.tracksSent))
        return;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqTracks;
    snprintf(r.tracks, sizeof r.tracks, "%s", now);
    snprintf(c.tracksSent, sizeof c.tracksSent, "%s", now);
    c.tracksSentFor = c.me_.id;
    HostLog("hub", "tracks: %d Track Packs tracks sent to the hub", n);
    Send(r);
}

namespace {
void ToastPump(Client& c);        // round R3: the toast queue (below, with its API)
}

void PcHubUpdate(void)
{
    Client& c = Get();
    c.backend->pump(PcHubNowMs(), c);
    if (c.auth_.state == kPcHubAuthWaiting) {
        // round H5: the code's poll every interval, until it is confirmed, declined, or expires (then dropped)
        unsigned int now = PcHubNowMs();
        if ((int)(now - c.auth_.expiresAt) >= 0 && !c.expiring) {
            c.expiring = true;
            PcHubRequest r;
            memset(&r, 0, sizeof r);
            r.kind = kPcHubReqSignInCancel;
            r.flag = kPcHubWhyCodeExpired;
            Send(r);
        } else if (!c.pollBusy && !c.expiring && (int)(now - c.nextPoll) >= 0) {
            c.pollBusy = true;
            Simple(kPcHubReqSignInPoll);
        }
    }
    PcHubCtmFrame();                        // round K5: the CTM hand-off (a live segment into the race hand-off)
    PcHubRaceFrame();                       // round H2: the hand-off to pc/net, while one runs
    PcHubWatchFrame();                      // round RP3: a replay's watch (the download, the view's start)
    TracksSend(c);
    if (PcHubAchRideTold())                 // round ACLIVE: steps told in a ride since: the profile has them
        PcHubProfileFetch(0, true);
    ToastPump(c);                           // round R3: the toast queue
    TestStep();
}

void PcHubListen(void)
{
    Client& c = Get();
    c.backend->pump(PcHubNowMs(), c);
}

int PcHubPoll(PcHubEvent* ev)
{
    Client& c = Get();
    if (c.count == 0)
        return 0;
    *ev = c.events[c.head];
    c.head = (c.head + 1) % kQueueMax;
    c.count--;
    return 1;
}

void PcHubFlush(void)
{
    Client& c = Get();
    c.head = c.count = 0;
}

int PcHubRequestStatus(void) { return Simple(kPcHubReqStatus); }

// ---- round K5: online Conquer the Mountain's model and calls (the hand-off and the page: pc/hub/hubctm.cpp) ----
int PcHubCtmOffered(void)
{
    const PcHubStatus& s = Get().status_;
    return s.known && s.error == kPcHubOk && s.ctm;
}
const PcHubCareer& PcHubGetCareer(void) { return Get().career_; }
const PcHubCtm& PcHubGetCtm(void) { return Get().ctm_; }
void PcHubCareerFetch(void)
{
    Simple(kPcHubReqCareer);
    Simple(kPcHubReqCtmSession);
}
int PcHubCtmStart(int character)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqCtmStart;
    r.flag = character;
    HostLog("hub", "career: start a session with %s", PcHubCharacterName(character));
    return Send(r);
}
int PcHubCtmStartTogether(int character)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqCtmStart;
    r.flag = (character & 0xFF) | 0x100;
    HostLog("hub", "career: ride together with %s", PcHubCharacterName(character));
    return Send(r);
}
static char sCtmInvite[kPcHubNameMax];  // round K12: career.invite's rider
const char* PcHubCtmInviteFrom(void) { return sCtmInvite; }
void PcHubCtmInviteSet(const char* from) { snprintf(sCtmInvite, sizeof sCtmInvite, "%s", from ? from : ""); }
int PcHubCtmContinue(void) { return PcHubCtmContinueAt(-1); }
int PcHubCtmContinueAt(int location)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqCtmContinue;
    r.flag = location;
    return Send(r);
}
int PcHubCtmSwitchRider(int character)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqCtmRider;
    r.flag = character;
    HostLog("hub", "career: %s rides on from the lodge", PcHubCharacterName(character));
    return Send(r);
}
int PcHubCtmReadySend(int segment)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqCtmReady;
    r.flag = segment;
    return Send(r);
}
int PcHubCtmLodgeSend(int menu, int ready, int alone)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqCtmLodge;
    r.flag = menu | (ready ? 0x100 : 0) | (alone ? 0x200 : 0);
    return Send(r);
}
int PcHubCtmEnd(void) { return Simple(kPcHubReqCtmEnd); }
int PcHubCtmOrder(const char* json)
{
    static PcHubRequest r;                      // (2 KB of body: not on the stack)
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqCtmOrder;
    if (!json || strlen(json) >= sizeof r.order)
        return 0;
    snprintf(r.order, sizeof r.order, "%s", json);
    return Send(r);
}
int PcHubCtmActive(void)
{
    const PcHubCtm& s = Get().ctm_;
    return s.known && s.state >= kPcHubCtmWaiting && s.state <= kPcHubCtmParked;
}
/** Round K5: the career file download (kPcHubReqCareerFile) of hash @p hash into @p file. @return the request id */
int PcHubCareerFileGet(const char* hash, const char* file)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqCareerFile;
    snprintf(r.career, sizeof r.career, "%s", hash);
    snprintf(r.file, sizeof r.file, "%s", file);
    return Send(r);
}
int PcHubRequestMe(void) { return Simple(kPcHubReqMe); }
int PcHubQueueCancel(void) { return Simple(kPcHubReqQueueCancel); }
int PcHubLobbyLeave(void) { return Simple(kPcHubReqLobbyLeave); }
int PcHubLobbyStart(void) { return Simple(kPcHubReqLobbyStart); }

int PcHubLobbyEnd(void) { return Simple(kPcHubReqLobbyEnd); }

int PcHubQueueStart(const PcHubQueueRequest& q)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqQueue;
    r.queue = q;
    return Send(r);
}

int PcHubLobbyCreate(const PcHubLobbySettings& s)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyCreate;
    r.settings = s;
    // round HUI (fork issue #83): a new lobby has no AI riders choice yet: its track's default (the last lobby's
    // choice was for that lobby; a backcountry Race starts with its open slots empty)
    r.settings.rules.ai = PcHubRulesAiDefault(s.track);
    return Send(r);
}

int PcHubLobbyJoin(const char* code)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyJoin;
    snprintf(r.code, sizeof r.code, "%s", code ? code : "");
    return Send(r);
}

int PcHubLobbyReady(bool ready)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyReady;
    r.flag = ready ? 1 : 0;
    return Send(r);
}

int PcHubLobbySetSettings(const PcHubLobbySettings& s)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbySettings;
    r.settings = s;
    return Send(r);
}

int PcHubRaceAgain(bool yes)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqVote;
    r.flag = yes ? 1 : 0;
    return Send(r);
}

// ---- round TV2: the track vote and the match lobby (HUB.md 63) ----

int PcHubMatchVote(int option)
{
    Client& c = Get();
    if (!c.match_.known || !c.match_.ballot.known || c.match_.ballot.decided)
        return 0;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqMatchVote;
    r.race = c.match_.id;
    r.flag = option;
    HostLog("hub", "vote %d: yours: option %d", c.match_.id, option);
    return Send(r);
}

int PcHubMatchLeave(void)
{
    Client& c = Get();
    if (!c.match_.known || !c.match_.ballot.known)
        return 0;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqMatchLeave;
    r.race = c.match_.id;
    HostLog("hub", "vote %d: you leave it%s", c.match_.id, c.lobby_.matchmade ? " (and the match lobby)" : "");
    if (c.lobby_.matchmade)
        memset(&c.lobby_, 0, sizeof c.lobby_);  // (the hub takes you out of the lobby too, with no event)
    c.match_.ballot.known = false;
    return Send(r);
}

int PcHubLobbyBack(void)
{
    Client& c = Get();
    if (!c.lobby_.matchmade || c.backSent_ == c.lobby_.lastRace)
        return 0;
    c.backSent_ = c.lobby_.lastRace;
    HostLog("hub", "lobby %s: back from event %d (the lobby screen)", c.lobby_.code, c.lobby_.lastRace);
    return Simple(kPcHubReqLobbyBack);
}

int PcHubLobbyWatch(bool watching)
{
    Client& c = Get();
    PcHubMember* you = 0;
    for (int i = 0; i < c.lobby_.count; i++)
        if (c.lobby_.members[i].you)
            you = &c.lobby_.members[i];
    if (!c.lobby_.matchmade || c.lobby_.state != kPcHubLobbyOpen || !you
        || (you->where == kPcHubWhereWatching) == watching)
        return 0;
    you->where = (signed char)(watching ? kPcHubWhereWatching : kPcHubWhereBack);  // (as the hub's update will say)
    HostLog("hub", "lobby %s: %s", c.lobby_.code, watching ? "watching the replay (the hub: watching)"
            : "back from the replay (the hub: back)");
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyBack;
    r.flag = watching ? 1 : 0;
    return Send(r);
}

int PcHubLobbyAgain(bool yes)
{
    Client& c = Get();
    if (!c.lobby_.matchmade)
        return 0;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyAgain;
    r.flag = yes ? 1 : 0;
    HostLog("hub", "lobby %s: %s", c.lobby_.code, yes ? "Go again" : "Leave");
    c.leavingMatch_ = c.leavingMatch_ || !yes;  // (its answer, the lobby gone, then brings no popup)
    return Send(r);
}

int PcHubInMatchLobby(void)
{
    const PcHubLobby& l = Get().lobby_;
    return l.state != kPcHubLobbyNone && l.matchmade ? 1 : 0;
}

int PcHubTakeLateNote(char* text, int size)
{
    Client& c = Get();
    int was = c.lateNote_;
    c.lateNote_ = 0;
    if (was && text && size > 0)
        snprintf(text, size, "%s", c.lateText_);
    return was;
}

int PcHubRejoin(void)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqRejoin;
    r.race = PcHubGetMe().activeRace;
    return r.race > 0 ? Send(r) : 0;
}

int PcHubLobbyKick(int member)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyKick;
    r.member = member;
    return Send(r);
}

int PcHubLobbySpectate(int member, bool on)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbySpectate;
    r.member = member;
    r.flag = on ? 1 : 0;
    if (member <= 0)
        Get().spectWant = on ? 2 : 1;
    return Send(r);
}

bool PcHubSpectateAsked(bool spectating)
{
    Client& c = Get();
    bool asked = c.spectWant == (spectating ? 2 : 1);
    c.spectWant = 0;
    return asked;
}

int PcHubSpectateOn(void)
{
    const Client& c = Get();
    return c.status_.spectate && c.lobby_.state != kPcHubLobbyNone && !c.lobby_.matchmade
           && c.lobby_.spectatorPlaces > 0;
}

const PcHubStatus& PcHubGetStatus(void) { return Get().status_; }
const PcHubMe& PcHubGetMe(void) { return Get().me_; }
const PcHubQueue& PcHubGetQueue(void) { return Get().queue_; }
const PcHubLobby& PcHubGetLobby(void) { return Get().lobby_; }
const PcHubMatch& PcHubGetMatch(void) { return Get().match_; }
const PcHubRace& PcHubGetRace(void) { return Get().race_; }
const PcHubLastRace& PcHubGetLastRace(void) { return Get().last_; }

// ---- round LB3: the records ----

int PcHubRecordsFetch(int what, const char* board, bool force)
{
    Client& c = Get();
    PcHubReadState* st = &c.boardsSt_;
    if (what == kPcHubReadBests)
        st = &c.bestsSt_;
    else if (what == kPcHubReadBoard) {
        BoardSlot* s = c.slot(board, true);
        if (!s)
            return 0;
        st = &s->st;
    }
    bool answered = st->known || st->error;
    if (st->busy || (!force && answered && PcHubNowMs() - st->at < (unsigned int)kPcHubRecordsMaxAgeMs))
        return 0;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = what == kPcHubReadBests ? kPcHubReqBests : what == kPcHubReadBoard ? kPcHubReqBoard : kPcHubReqRecords;
    r.flag = what == kPcHubReadBoards && c.boards_.known;  // the index held: an unchanged one may answer 304
    if (what == kPcHubReadBoard)
        snprintf(r.board, sizeof r.board, "%s", board);
    st->busy = true;
    return Send(r);
}

namespace {
PcHubReadState gNoRead;             ///< round LB3: a board never asked for
} // namespace

const PcHubReadState& PcHubRecordsState(int what, const char* board)
{
    Client& c = Get();
    if (what == kPcHubReadBoards)
        return c.boardsSt_;
    if (what == kPcHubReadBests)
        return c.bestsSt_;
    BoardSlot* s = c.slot(board, false);
    return s ? s->st : gNoRead;
}

const PcHubBoards& PcHubGetBoards(void) { return Get().boards_; }
const PcHubBests& PcHubGetBests(void) { return Get().bests_; }

const PcHubBoard* PcHubGetBoard(const char* id)
{
    BoardSlot* s = Get().slot(id, false);
    return s && s->st.known ? &s->b : 0;
}

const PcHubBoardInfo* PcHubBoardInfoOf(const char* id)
{
    const PcHubBoards& b = Get().boards_;
    for (int i = 0; id && i < b.count; i++)
        if (!strcmp(b.boards[i].id, id))
            return &b.boards[i];
    return 0;
}

const PcHubBest* PcHubBestOf(const char* id)
{
    const PcHubBests& b = Get().bests_;
    for (int i = 0; id && i < b.count; i++)
        if (!strcmp(b.bests[i].board, id))
            return &b.bests[i];
    return 0;
}

// ---- round R3: profiles and ranked (HUB.md section 53) ----

namespace {
PcHubReadState gNoProfile;          ///< a profile never asked for
} // namespace

int PcHubProfileFetch(const char* name, bool force)
{
    Client& c = Get();
    if (!c.isMe(name) && !PcHubNameValid(name, 0, 0))
        return 0;                       // (names keep to [A-Za-z0-9_-]: the path needs no escaping)
    ProfileSlot* s = c.profileSlot(name, true);
    PcHubReadState* st = &s->st;
    bool answered = st->known || st->error;
    if (st->busy || (!force && answered && PcHubNowMs() - st->at < (unsigned int)kPcHubRecordsMaxAgeMs))
        return 0;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqProfile;
    snprintf(r.name, sizeof r.name, "%s", c.isMe(name) ? "" : name);
    st->busy = true;
    return Send(r);
}

const PcHubReadState& PcHubProfileState(const char* name)
{
    ProfileSlot* s = Get().profileSlot(name, false);
    return s ? s->st : gNoProfile;
}

const PcHubProfile* PcHubGetProfile(const char* name)
{
    ProfileSlot* s = Get().profileSlot(name, false);
    return s && s->st.known ? &s->p : 0;
}

// ---- round RP3: replays (REPLAYS.md 8, 13) ----

namespace {
PcHubReadState gNoReplay;           ///< a replay never asked for
} // namespace

const PcHubReplays& PcHubGetReplays(void)
{
    return Get().replays_;
}

const PcHubReadState& PcHubReplaysState(void)
{
    return Get().replaysSt_;
}

int PcHubReplaysFetch(bool force)
{
    Client& c = Get();
    PcHubReadState* st = &c.replaysSt_;
    bool answered = st->known || st->error;
    if (st->busy || (!force && answered && PcHubNowMs() - st->at < (unsigned int)kPcHubRecordsMaxAgeMs))
        return 0;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqReplays;
    st->busy = true;
    return Send(r);
}

const PcHubReplay* PcHubGetReplay(const char* code)
{
    ReplaySlot* s = Get().replaySlot(code, false);
    return s && s->r.known ? &s->r : 0;
}

const PcHubReadState& PcHubReplayState(const char* code)
{
    ReplaySlot* s = Get().replaySlot(code, false);
    return s ? s->st : gNoReplay;
}

int PcHubReplayFetch(const char* code, unsigned int maxAgeMs)
{
    char c8[kPcHubReplayCodeLen + 1];
    if (!PcHubReplayCodeFrom(code, c8))
        return 0;
    ReplaySlot* s = Get().replaySlot(c8, true);
    bool answered = s->st.known || s->st.error;
    if (s->st.busy || (answered && PcHubNowMs() - s->st.at < maxAgeMs))
        return 0;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqReplay;
    snprintf(r.replay, sizeof r.replay, "%s", c8);
    s->st.busy = true;
    return Send(r);
}

int PcHubReplaySave(const char* code, bool on)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    if (!PcHubReplayCodeFrom(code, r.replay))
        return 0;
    r.kind = kPcHubReqReplaySave;
    r.flag = on ? 1 : 0;
    HostLog("hub", "replays: %s %.4s-%.4s", on ? "save" : "unsave", r.replay, r.replay + 4);
    return Send(r);
}

int PcHubReplayDownload(const char* code, const char* file)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    if (!PcHubReplayCodeFrom(code, r.replay) || !file || !file[0] || strlen(file) >= sizeof r.file)
        return 0;
    r.kind = kPcHubReqReplayLog;
    snprintf(r.file, sizeof r.file, "%s", file);
    return Send(r);
}

int PcHubReplayAnswer(int req, char* text, int size)
{
    Client& c = Get();
    for (int i = 0; req > 0 && i < 4; i++)
        if (c.answers_[i].req == req) {
            snprintf(text, size, "%s", c.answers_[i].text);
            return c.answers_[i].error;
        }
    return -1;
}

int PcHubReplayCodeFrom(const char* text, char* code)
{
    int n = 0;
    for (const char* p = text ? text : ""; *p; p++) {
        char ch = *p >= 'a' && *p <= 'z' ? (char)(*p - 'a' + 'A') : *p;
        if (ch == '-' || ch == ' ')
            continue;
        if (n >= kPcHubReplayCodeLen || !strchr(kPcHubCodeChars, ch) || !ch)
            return 0;
        code[n++] = ch;
    }
    code[n] = 0;
    return n == kPcHubReplayCodeLen;
}

const char* PcHubReplayCodeShown(const char* code, char* out)
{
    if (code && strlen(code) == kPcHubReplayCodeLen)
        snprintf(out, 10, "%.4s-%.4s", code, code + 4);
    else
        snprintf(out, 10, "%s", code ? code : "");
    return out;
}

namespace {
/** Round ACGAME: a prefs call that changes nothing yet. */
void PrefsRequest(PcHubRequest& r)
{
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqProfilePrefs;
    r.flag = r.rewardKind = r.achCount = -1;
}
} // namespace

int PcHubProfileHide(bool hidden)
{
    PcHubRequest r;
    PrefsRequest(r);
    r.flag = hidden;
    HostLog("hub", "profile: prefs: hidden %d", hidden);
    return Send(r);
}

int PcHubProfileWear(int kind, const char* id)
{
    PcHubRequest r;
    PrefsRequest(r);
    r.rewardKind = kind;
    snprintf(r.rewardId, sizeof r.rewardId, "%s", id ? id : "");
    HostLog("hub", "profile: prefs: %s %s", PcHubRewardKey(kind), r.rewardId[0] ? r.rewardId : "off");
    return Send(r);
}

int PcHubProfileShowAch(const int* ach, int count)
{
    PcHubRequest r;
    PrefsRequest(r);
    r.achCount = count < 0 ? 0 : count > kPcHubAchShownMax ? kPcHubAchShownMax : count;
    for (int i = 0; i < r.achCount; i++)
        r.ach[i].ach = (short)ach[i];
    HostLog("hub", "profile: prefs: %d achievement(s) shown", r.achCount);
    return Send(r);
}

bool PcHubAchRideNews(PcHubAchNews* out)
{
    return gMade && Get().backend->achRide(out);     // (a race without the hub starts none)
}

int PcHubAchSeen(const PcHubAchItem* items, int count)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqAchSeen;
    r.achCount = count < kPcHubAchNewsMax ? count : (int)kPcHubAchNewsMax;
    memcpy(r.ach, items, sizeof r.ach[0] * (size_t)r.achCount);
    HostLog("hub", "achievements: %d told", r.achCount);
    return Send(r);
}

int PcHubRankedStart(int ladder, const char* duo)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqQueue;
    r.queue = PcHubGetQueueChoices();
    r.ranked = 1 + (ladder == kPcHubLadderFreestyle ? kPcHubLadderFreestyle : kPcHubLadderRace);
    if (duo && duo[0] && PcHubNameValid(duo, 0, 0))
        snprintf(r.name, sizeof r.name, "%s", duo);
    HostLog("hub", "queue: ranked %s search%s%s", PcHubLadderKey(ladder),
            r.name[0] ? " as a duo with " : "", r.name);
    return Send(r);
}

int PcHubPicksOf(const PcHubQueueRequest& q, bool ranked, PcHubQueuePick* out, int max)
{
    int n = 0;
    PcHubQueuePick p;
    memset(&p, 0, sizeof p);
    p.aiFillInMs = p.earlyStartInMs = p.windowRp = -1;
    if (ranked) {
        for (int l = 0; l < kPcHubLadders && n < max; l++) {
            if (q.ranked >> l & 1) {
                out[n] = p;
                out[n].ranked = true;
                out[n++].ladder = l;
            }
        }
        return n;
    }
    int events = q.events & kPcHubEventsAll ? q.events & kPcHubEventsAll : kPcHubEventsAll;
    if (q.picks & kPcHubPickRace && n < max) {
        out[n] = p;
        out[n].mode = kPcHubEventRace;
        out[n++].format = kPcHubFormatNone;
    }
    static const int kFormats[2] = {kPcHubFormatJam, kPcHubFormatShowoff};
    static const int kBits[2] = {kPcHubPickJam, kPcHubPickShowoff};
    for (int f = 0; f < 2; f++) {
        for (int e = kPcHubEventSlopestyle; e <= kPcHubEventSuperPipe && q.picks & kBits[f]; e++) {
            if (events >> (e - 1) & 1 && n < max) {
                out[n] = p;
                out[n].mode = e;
                out[n++].format = kFormats[f];
            }
        }
    }
    return n;
}

PcHubQueueRequest PcHubPartyPicks(const PcHubQueueRequest& q)
{
    PcHubQueueRequest c = q;
    int party = PcHubSocialOn() && PcHubInParty() ? PcHubPartySize() : 1;
    if (party >= 2) {
        c.picks &= ~kPcHubPickShowoff;
        c.ranked &= party == 2 ? 1 << kPcHubLadderRace : 0;
    }
    return c;
}

int PcHubSearch(const PcHubQueueRequest& q, bool ranked)
{
    PcHubQueueRequest c = q;
    if (!c.events)
        c.events = kPcHubEventsAll;
    PcHubSetQueueChoices(c);                    // remembered: the picks last searched (a party's Showoff too)
    PcHubQueueRequest p = PcHubPartyPicks(c);   // round SP: sent: only what the party can play
    PcHubQueuePick picks[kPcHubPicksMax];
    int n = PcHubPicksOf(p, ranked, picks, kPcHubPicksMax);
    HostLog("hub", "queue: search %s: picks %d (casual %d, events %d, ranked %d)%s", ranked ? "ranked" : "casual", n,
            p.picks, p.events, p.ranked, p.picks != c.picks || p.ranked != c.ranked ? ", the party's" : "");
    if (!n)
        return 0;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqQueue;
    r.queue = p;
    r.search = ranked ? 2 : 1;
    return Send(r);
}

int PcHubSearchLast(void)
{
    return PcHubSearch(PcHubGetQueueChoices(), false);
}

bool PcHubShowRanks(void)
{
    Load();
    return gShowRanks != 0;
}

void PcHubSetShowRanks(bool on)
{
    Load();
    if ((gShowRanks != 0) == on)
        return;
    gShowRanks = on;
    Save();
    HostLog("hub", "show ranks: %s", on ? "on" : "off");
}

int PcHubLadderOf(const char* word)
{
    if (!word || !word[0])
        return -1;
    // round LM: `freestyle`; an older hub's `trick` (0.9.0) and `showoff` (before round UR), one release
    if (!strcmp(word, "freestyle") || !strcmp(word, "trick") || !strcmp(word, "showoff"))
        return kPcHubLadderFreestyle;
    return !strcmp(word, "race") ? kPcHubLadderRace : -1;
}

const char* PcHubLadderKey(int ladder)
{
    return ladder == kPcHubLadderFreestyle ? "freestyle" : "race";
}

const char* PcHubLadderName(int ladder)
{
    return ladder == kPcHubLadderFreestyle ? "Freestyle" : "Race";
}

int PcHubRankedUnranked(void)
{
    HostLog("hub", "queue: the unranked offer taken");
    return Simple(kPcHubReqQueueUnranked);
}

int PcHubRankedCooldownS(void)
{
    const ProfileSlot& s = Get().profiles_[0];
    if (!s.st.known || !s.cooldownEnds)
        return 0;
    int left = (int)(s.cooldownEnds - PcHubNowMs());
    return left > 0 ? (left + 999) / 1000 : 0;
}

int PcHubLevelXp(int level)
{
    int need = 400 + 100 * (level - 1);
    return need > 2500 ? 2500 : need < 400 ? 400 : need;
}

int PcHubXpTo(int level, int intoLevel, int levelXp, int target)
{
    if (level >= target)
        return 0;
    int left = (levelXp > 0 ? levelXp : PcHubLevelXp(level)) - intoLevel;
    for (int l = level + 1; l < target; l++)
        left += PcHubLevelXp(l);
    return left > 0 ? left : 0;
}

// ---- round R3: the toast queue (SOCIAL.md 6.x: R3 builds it, the social step S3 adds its toasts) ----

void PcHubToast(const char* text, int kind, int tone, unsigned int ttlMs, const char* key)
{
    Client& c = Get();
    kind = kind < 0 ? 0 : kind >= kPcHubToastKinds ? kPcHubToastKinds - 1 : kind;
    static const unsigned int kTtl[kPcHubToastKinds] = {10000u, 60000u, 30000u};
    Toast* t = 0;
    for (int i = 0; key && key[0] && i < c.toastCount && !t; i++)
        if (!strcmp(c.toasts_[i].key, key))
            t = &c.toasts_[i];      // the same key: replaced in its place
    if (!t && kind == kPcHubToastSocial) {
        int social = 0;
        for (int i = 0; i < c.toastCount; i++)
            social += c.toasts_[i].kind == kPcHubToastSocial;
        if (social >= 3) {          // three wait at most: the rest fold into one line, shown after them
            c.socialFolded++;
            HostLog("hub", "ui: toast folded (%d more): %s", c.socialFolded, text);
            return;
        }
    }
    if (!t && c.toastCount == kToastsMax) {     // full: the least important, oldest one goes
        int drop = 0;
        for (int i = 1; i < c.toastCount; i++)
            if (c.toasts_[i].kind > c.toasts_[drop].kind)
                drop = i;
        if (c.toasts_[drop].kind < kind) {
            HostLog("hub", "ui: toast dropped (the queue is full): %s", text);
            return;
        }
        HostLog("hub", "ui: toast dropped (the queue is full): %s", c.toasts_[drop].text);
        memmove(&c.toasts_[drop], &c.toasts_[drop + 1], sizeof(Toast) * (c.toastCount - drop - 1));
        c.toastCount--;
    }
    if (!t)
        t = &c.toasts_[c.toastCount++];
    snprintf(t->text, sizeof t->text, "%s", text ? text : "");
    snprintf(t->key, sizeof t->key, "%s", key ? key : "");
    t->kind = kind;
    t->tone = tone;
    t->at = PcHubNowMs();
    t->ttl = ttlMs ? ttlMs : kTtl[kind];
}

int PcHubToastsWaiting(void)
{
    Client& c = Get();
    return c.toastCount + (c.socialFolded > 0);
}

void PcHubToastNow(const char* text, int tone)
{
    Client& c = Get();
    if (c.shown_.text[0] && PcUiToastShowing(0) && PcHubNowMs() - c.shownAt < 1500u
        && c.shown_.kind != kPcHubToastError && c.toastCount < kToastsMax) {
        memmove(&c.toasts_[1], &c.toasts_[0], sizeof(Toast) * c.toastCount);   // back to the queue's front
        c.toasts_[0] = c.shown_;
        c.toasts_[0].at = PcHubNowMs();
        c.toastCount++;
        HostLog("hub", "ui: toast put back (a screen's own came): %s", c.shown_.text);
    }
    c.shown_.text[0] = 0;
    PcUiToast(text, tone);
}

// ---- round S3: friends, parties and invites ----

namespace {
/** Round S3: event key @p key ("race", "slopestyle" ...) as the player reads it ("" for none). */
const char* EventWords(const char* key)
{
    for (int e = 0; key && key[0] && e < kPcHubEventCount; e++)
        if (!strcmp(PcHubEventKey(e), key))
            return PcHubEventName(e);
    return "";
}
} // namespace

int PcHubSocialOn(void)
{
    return Get().socialOn_ ? 1 : 0;
}

const PcHubSocial& PcHubGetSocial(void)
{
    return Get().social_;
}

const PcHubParty& PcHubGetParty(void)
{
    return Get().party_;
}

const PcHubRecent& PcHubGetRecent(void)
{
    return Get().recent_;
}

bool PcHubInParty(void)
{
    const PcHubParty& p = Get().party_;
    return p.in && p.count >= 2;
}

bool PcHubPartyLeader(void)
{
    const PcHubParty& p = Get().party_;
    for (int i = 0; PcHubInParty() && i < p.count; i++)
        if (p.members[i].you)
            return p.members[i].leader;
    return false;
}

int PcHubPartySize(void)
{
    return PcHubInParty() ? Get().party_.count : 1;
}

const PcHubFriend* PcHubFriendOf(const char* name)
{
    const PcHubSocial& s = Get().social_;
    for (int i = 0; name && name[0] && i < s.friendCount; i++)
        if (!strcasecmp(s.friends[i].name, name))
            return &s.friends[i];
    return 0;
}

int PcHubRelationOf(const char* name)
{
    Client& c = Get();
    const PcHubSocial& s = c.social_;
    if (c.isMe(name))
        return kPcHubRelYou;
    if (Client::Has(s.blocked[0].name, s.blockedCount, sizeof s.blocked[0], name))
        return kPcHubRelBlocked;
    if (PcHubFriendOf(name))
        return kPcHubRelFriend;
    if (Client::Has(s.in[0].name, s.inCount, sizeof s.in[0], name))
        return kPcHubRelWantsYou;
    if (Client::Has(s.out[0].name, s.outCount, sizeof s.out[0], name))
        return kPcHubRelSent;
    return kPcHubRelNone;
}

const char* PcHubPresenceText(const PcHubPresence& p, char* out, int size)
{
    const char* ev = EventWords(p.event);
    bool showoff = !strcmp(p.format, "showoff");
    switch (p.state) {
    case kPcHubPresHub:
        if (p.party >= 2)
            snprintf(out, size, "Online, in a party of %d", p.party);
        else
            snprintf(out, size, "Online");
        break;
    case kPcHubPresSearching:           // (a ranked search reads just "Searching": RANKED.md 3.6)
        snprintf(out, size, "%s%s%s", ev[0] ? "Searching: " : "Searching", showoff ? "Showoff " : "", ev);
        break;
    case kPcHubPresLobby:
        snprintf(out, size, "In a lobby: %s%s%s%s, %d of %d", p.course, p.course[0] ? ", " : "", ev,
                 showoff ? " Showoff" : !strcmp(p.format, "jam") ? " Jam" : "", p.riders, p.of);
        break;
    case kPcHubPresRacing:
        if (p.spectating)               // round SV2: a lobby spectator
            snprintf(out, size, "Spectating: %s", p.course[0] ? p.course : ev);
        else if (p.ranked)
            snprintf(out, size, "Ranked %s: %s", showoff ? "Showoff" : "Race", p.course);
        else if (showoff)
            snprintf(out, size, "Showoff: %s", p.course[0] ? p.course : ev);
        else if (!strcmp(p.event, "freeride"))
            snprintf(out, size, "Free Ride: %s", p.course);
        else if (!strcmp(p.event, "race") || !ev[0])
            snprintf(out, size, "Racing: %s", p.course);
        else                            // round MF: a trick event's course type and its format ("Big Air Jam")
            snprintf(out, size, "%s%s: %s", ev, !strcmp(p.format, "jam") ? " Jam" : "", p.course);
        break;
    default:
        snprintf(out, size, "Offline");
        break;
    }
    return out;
}

const char* PcHubInviteText(const PcHubInvite& v, char* out, int size)
{
    if (v.kind == kPcHubInviteLobby) {
        const char* ev = EventWords(v.event);
        snprintf(out, size, "%s invites you to %s (%s%s, %d of 6)", v.from, v.course[0] ? v.course : "their lobby",
                 ev[0] ? ev : "Race", !strcmp(v.format, "showoff") ? " Showoff" : "", v.riders);
    } else {
        snprintf(out, size, "%s invites you to their party", v.from);
    }
    return out;
}

int PcHubInviteLeftS(const PcHubInvite& v)
{
    int left = (int)(v.expiresAt - PcHubNowMs());
    return left > 0 ? (left + 999) / 1000 : 0;
}

int PcHubFriendsFetch(void)
{
    return Simple(kPcHubReqFriends);
}

int PcHubPartyFetch(void)
{
    return Simple(kPcHubReqParty);
}

int PcHubRecentFetch(void)
{
    return Simple(kPcHubReqRecent);
}

int PcHubFriendAdd(const char* name)
{
    return SocialCall(kPcHubReqFriendAdd, name);
}

int PcHubFriendAccept(const char* name)
{
    return SocialCall(kPcHubReqFriendAccept, name);
}

int PcHubFriendDecline(const char* name)
{
    return SocialCall(kPcHubReqFriendDecline, name);
}

int PcHubFriendCancel(const char* name)
{
    return SocialCall(kPcHubReqFriendCancel, name);
}

int PcHubFriendRemove(const char* name)
{
    return SocialCall(kPcHubReqFriendRemove, name);
}

int PcHubFriendJoin(const char* name)
{
    return SocialCall(kPcHubReqFriendJoin, name);
}

int PcHubBlock(const char* name)
{
    return SocialCall(kPcHubReqBlock, name);
}

int PcHubUnblock(const char* name)
{
    return SocialCall(kPcHubReqUnblock, name);
}

int PcHubSocialPrefs(int requests, int appearOffline, int partyOpen)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqSocialPrefs;
    r.prefs[0] = requests, r.prefs[1] = appearOffline, r.prefs[2] = partyOpen;
    HostLog("hub", "social: prefs requests %d appear_offline %d party_open %d", requests, appearOffline, partyOpen);
    return Send(r);
}

int PcHubPartyInvite(const char* name)
{
    return SocialCall(kPcHubReqPartyInvite, name);
}

int PcHubLobbyInvite(const char* name)
{
    return SocialCall(kPcHubReqLobbyInvite, name);
}

int PcHubInviteAccept(const char* id)
{
    return SocialCall(kPcHubReqInviteAccept, id);
}

int PcHubInviteDecline(const char* id)
{
    return SocialCall(kPcHubReqInviteDecline, id);
}

int PcHubPartyLeave(void)
{
    return SocialCall(kPcHubReqPartyLeave, "");
}

int PcHubPartyKick(const char* name)
{
    return SocialCall(kPcHubReqPartyKick, name);
}

int PcHubPartyPromote(const char* name)
{
    return SocialCall(kPcHubReqPartyPromote, name);
}

void PcHubSetBusy(bool busy)
{
    Client& c = Get();
    if (!c.socialOn_ || c.auth_.state != kPcHubAuthSignedIn || c.busy_ == (int)busy)
        return;
    c.busy_ = busy;
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqBusy;
    r.flag = busy;
    HostLog("hub", "social: busy %s", busy ? "customizing" : "(none)");
    Send(r);
}

void PcHubSocialPlayShown(void)
{
    gBannerAt = PcHubNowMs();
}

void PcHubSocialInLobby(bool in)
{
    gInLobby = in;
}

namespace {

/** Round R3: the next toast to pc/ui once it shows none, and not while racing (PcHubUpdate, each frame). */
void ToastPump(Client& c)
{
    unsigned int now = PcHubNowMs();
    for (int i = 0; i < c.toastCount;) {        // the stale ones go unshown
        if (now - c.toasts_[i].at > c.toasts_[i].ttl) {
            HostLog("hub", "ui: toast expired unshown: %s", c.toasts_[i].text);
            memmove(&c.toasts_[i], &c.toasts_[i + 1], sizeof(Toast) * (c.toastCount - i - 1));
            c.toastCount--;
        } else {
            i++;
        }
    }
    if (PcHubRacing() || PcUiToastShowing(0))
        return;
    int best = -1;
    for (int i = 0; i < c.toastCount; i++)
        if (best < 0 || c.toasts_[i].kind < c.toasts_[best].kind)
            best = i;
    bool socialLeft = false;
    for (int i = 0; i < c.toastCount; i++)
        socialLeft = socialLeft || (i != best && c.toasts_[i].kind == kPcHubToastSocial);
    if (best < 0 && c.socialFolded > 0) {
        char text[64];
        snprintf(text, sizeof text, "%d more from your friends", c.socialFolded);
        c.socialFolded = 0;
        PcUiToast(text, kPcUiToneInfo);
        HostLog("hub", "ui: toast: %s", text);
        return;
    }
    if (best < 0)
        return;
    Toast t = c.toasts_[best];
    memmove(&c.toasts_[best], &c.toasts_[best + 1], sizeof(Toast) * (c.toastCount - best - 1));
    c.toastCount--;
    (void)socialLeft;
    PcUiToast(t.text, t.tone);
    HostLog("hub", "ui: toast: %s", t.text);
    c.shown_ = t;                               // round S3: PcHubToastNow may put it back
    c.shownAt = now;
}


} // namespace

const char* PcHubRecordValue(int value, bool time, char* buf, int size)
{
    if (time)       // the game's clock: m:ss.cc, as the results show a time
        snprintf(buf, size, "%d:%02d.%02d", value / 60000, value / 1000 % 60, value / 10 % 100);
    else
        snprintf(buf, size, "%d pts", value);
    return buf;
}

void PcHubSearchOver(void)
{
    Client& c = Get();
    if (c.queue_.state != kPcHubQueueFound)
        return;
    memset(&c.queue_, 0, sizeof c.queue_);
    c.queue_.state = kPcHubQueueIdle;
    c.add(kPcHubQueueChanged, 0, 0, 0, 0);
}

bool PcHubLastRaceShown(void)
{
    const PcHubLastRace& r = Get().last_;
    return r.known && r.count > 0;
}

void PcHubRaceFailureText(int kind, const char* why, bool rejoin, char* title, int titleSize, char* body,
                          int bodySize)
{
    if (kind == kPcHubFailCalledOff) {
        snprintf(title, titleSize, "Event called off");      // round HUI (fork issue #85): every event's words
        snprintf(body, bodySize, "The event was called off: nobody joined in time. No result counts.");
    } else if (kind == kPcHubFailNotRun) {
        // round SJ: the service's reason when it gave one (race.results' `reason`: the race server refused the race)
        const PcHubLastRace& lr = Get().last_;
        snprintf(title, titleSize, "Event did not start");
        if (lr.known && lr.outcome == kPcHubRaceFailed && lr.reason[0])
            snprintf(body, bodySize, "%s No result counts.", lr.reason);
        else
            snprintf(body, bodySize, "The game server did not start. No result counts. Try again.");
    } else if (kind == kPcHubFailOver) {
        snprintf(title, titleSize, "Event over");
        snprintf(body, bodySize, "That event ended before you got back in.");
    } else if (kind == kPcHubFailCrashed) {
        snprintf(title, titleSize, "Game server crashed");
        snprintf(body, bodySize, "The game server crashed, so the event ended for everyone. No result counts.");
    } else if (kind == kPcHubFailEnded) {     // round OL1b (the lobby shows a toast instead)
        snprintf(title, titleSize, "Match ended");
        snprintf(body, bodySize, "The host ended the match. The results so far stand.");
    } else if (kind == kPcHubFailLost) {
        snprintf(title, titleSize, "Lost the game server");
        snprintf(body, bodySize, "The game server stopped answering, so you are back in the hub. No result counts."
                 "\n(%s)", why ? why : "");
    } else if (PcHubRaceFailSpectating() || Get().me_.activeSpectate) {    // round SV2: a spectator's (no AUTO)
        snprintf(title, titleSize, "Could not reach the game server");
        snprintf(body, bodySize, "%s when your connection is back.\n(%s)",
                 rejoin ? "Try Watch again" : "Choose Watch again on the hub", why ? why : "");
    } else {
        snprintf(title, titleSize, "Could not reach the game server");
        snprintf(body, bodySize, "AUTO rides for you meanwhile. %s when your connection is back.\n(%s)",
                 rejoin ? "Try Rejoin event again" : "Choose Rejoin event on the hub", why ? why : "");
    }
}
const PcHubVote& PcHubGetVote(void) { return Get().vote_; }
const PcHubAuth& PcHubGetAuth(void) { return Get().auth_; }

int PcHubSignIn(int provider)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqSignIn;
    r.flag = provider == kPcHubEmail ? kPcHubEmail : kPcHubDiscord;
    return Send(r);
}

void PcHubSignInCancel(void)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqSignInCancel;
    r.flag = kPcHubWhyCancelled;
    Send(r);
}

int PcHubOpenSignInPage(void)
{
    const PcHubAuth& a = Get().auth_;
    return a.state == kPcHubAuthWaiting && PcHubStoreOpenUrl(a.verifyUrl);
}

int PcHubCheckName(const char* name)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqNameCheck;
    snprintf(r.name, sizeof r.name, "%s", name ? name : "");
    return Send(r);
}

int PcHubSetName(const char* name)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqSetName;
    snprintf(r.name, sizeof r.name, "%s", name ? name : "");
    return Send(r);
}

int PcHubSignOut(void)
{
    return Simple(kPcHubReqSignOut);
}

int PcHubNameValid(const char* name, char* why, int size)
{
    const char* rule = 0;
    int n = name ? (int)strlen(name) : 0;
    if (n < 3 || n > kPcHubNameMax - 1)
        rule = "Names are 3 to 12 characters.";
    for (int i = 0; !rule && i < n; i++) {
        char ch = name[i];
        bool alnum = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9');
        if (!alnum && ch != '-' && ch != '_')
            rule = "Use letters, digits, - and _ only.";
        else if (i == 0 && !alnum)
            rule = "Start with a letter or a digit.";
    }
    if (why && size > 0)
        snprintf(why, size, "%s", rule ? rule : "");
    return rule == 0;
}

const PcHubMember* PcHubLobbyYou(void)
{
    const PcHubLobby& l = Get().lobby_;
    for (int i = 0; l.state != kPcHubLobbyNone && i < l.count; i++)
        if (l.members[i].you)
            return &l.members[i];
    for (int i = 0; l.state != kPcHubLobbyNone && i < l.spectatorCount; i++)    // round SV2: or its spectators
        if (l.spectators[i].you)
            return &l.spectators[i];
    return 0;
}

const PcHubRiders& PcHubGetRiders(void)
{
    Load();
    return gRiders;
}

void PcHubSetRiders(const PcHubRiders& r)
{
    Load();
    if (!PcHubRidersValid(r)) {
        HostLog("hub", "Riders list refused: not six distinct riders");
        return;
    }
    gRiders = r;
    Save();
    HostLog("hub", "riders saved: %s %s %s %s %s %s", PcHubCharacterName(r.rank[0].character),
            PcHubCharacterName(r.rank[1].character), PcHubCharacterName(r.rank[2].character),
            PcHubCharacterName(r.rank[3].character), PcHubCharacterName(r.rank[4].character),
            PcHubCharacterName(r.rank[5].character));
    Simple(kPcHubReqRiders);                // PUT /v1/me/riders (Send attaches the list)
}

void PcHubLooksFill(PcHubRiders* r)
{
    for (int i = 0; i < kPcHubSlots; i++)
        PcHubLookOf(r->rank[i].character, r->rank[i].items);
}

void PcHubUbersFill(const PcHubRiders* r, unsigned char out[kPcHubSlots][kPcHubUberGrabs])
{
    for (int i = 0; i < kPcHubSlots; i++) {
        if (PcHubCtmLooksOnline())          // round K7: the online career's (none yet: the defaults)
            PcHubCtmUbersOf(r->rank[i].character, out[i]);
        else
            PcRaceOwnUbers(r->rank[i].character, out[i]);
    }
}
int PcHubCtmCareerMake(void) { return Simple(kPcHubReqCareerMake); }
int PcHubNoticeSeen(void) { return Simple(kPcHubReqNoticeSeen); }

void PcHubDefaultRiders(PcHubRiders* r)
{
    memset(r, 0, sizeof *r);
    for (int i = 0; i < kPcHubSlots; i++)
        r->rank[i].character = (signed char)PcHubCharacterAt(i);
}

int PcHubRidersValid(const PcHubRiders& r)
{
    unsigned int seen = 0;
    for (int i = 0; i < kPcHubSlots; i++) {
        int c = r.rank[i].character;
        if (c < 0 || c >= kPcHubCharacters || (seen >> c & 1))
            return 0;
        seen |= 1u << c;
    }
    return 1;
}

const PcHubQueueRequest& PcHubGetQueueChoices(void)
{
    Load();
    return gQueueChoices;
}

void PcHubSetQueueChoices(const PcHubQueueRequest& q)
{
    Load();
    gQueueChoices = q;
    Save();
}

const PcHubLobbySettings& PcHubGetLobbyChoices(void)
{
    Load();
    return gLobbyChoices;
}

void PcHubSetLobbyChoices(const PcHubLobbySettings& s)
{
    Load();
    gLobbyChoices = s;
    Save();
}

int PcHubLobbyAi(const PcHubTrack& t)
{
    const PcHubLobby& l = PcHubGetLobby();
    bool chosen = gAiChoice.lobby && gAiChoice.lobby == l.id && !strcmp(gAiChoice.code, l.code);
    return PcHubEventTakesAi(PcHubTrackEvent(t)) ? (chosen ? gAiChoice.ai : PcHubRulesAiDefault(t)) : 0;
}

void PcHubLobbySetAiChoice(int ai)
{
    const PcHubLobby& l = PcHubGetLobby();
    gAiChoice.lobby = l.id;
    snprintf(gAiChoice.code, sizeof gAiChoice.code, "%s", l.code);
    gAiChoice.ai = ai ? 1 : 0;
    HostLog("hub", "lobby %s: the host's AI riders choice: %s (held for this lobby)", l.code, ai ? "on" : "off");
}

namespace {

/**
 * The priority rule's pick for @p r: the highest-ranked character of the list not in @p taken (a bit per character),
 * else (only with a list that is not six distinct) the first free one in character select's order.
 */
signed char FirstFree(const PcHubRiders& r, unsigned int taken)
{
    for (int k = 0; k < kPcHubSlots; k++) {
        int c = r.rank[k].character;
        if (c >= 0 && c < kPcHubCharacters && !(taken >> c & 1))
            return (signed char)c;
    }
    for (int c = 0; c < kPcHubCharacters; c++)
        if (!(taken >> PcHubCharacterAt(c) & 1))
            return (signed char)PcHubCharacterAt(c);
    return -1;
}

} // namespace

void PcHubAssign(PcHubMember* m, int n)
{
    int idx[kPcHubSlots], ordered = 0;
    for (int i = 0; i < n && i < kPcHubSlots; i++) {
        m[i].assigned = -1;
        if (m[i].id > 0 && m[i].order > 0)
            idx[ordered++] = i;
    }
    for (int a = 1; a < ordered; a++)       // by order, then account id (insertion sort: six at most)
        for (int b = a; b > 0; b--) {
            const PcHubMember& x = m[idx[b - 1]];
            const PcHubMember& y = m[idx[b]];
            if (x.order < y.order || (x.order == y.order && x.id <= y.id))
                break;
            int t = idx[b - 1];
            idx[b - 1] = idx[b];
            idx[b] = t;
        }
    unsigned int taken = 0;
    for (int h = 0; h < ordered; h++) {
        PcHubMember& p = m[idx[h]];
        p.assigned = FirstFree(p.riders, taken);
        if (p.assigned >= 0)
            taken |= 1u << p.assigned;
    }
    for (int i = 0; i < n && i < kPcHubSlots; i++)  // fork issue #54: not ready yet: what readying now would give
        if (m[i].id > 0 && m[i].order <= 0)
            m[i].assigned = FirstFree(m[i].riders, taken);
}

const char* PcHubCharacterName(int character)
{
    return character >= 0 && character < kPcHubCharacters ? kNames[character] : "?";
}

int PcHubCharacterAt(int index)
{
    if (index < 0 || index >= kPcHubCharacters)
        return -1;
    int c = cFEStateCharSelect_characterOrder[index];
    return c >= 0 && c < kPcHubCharacters ? c : kOrder[index];
}

const char* PcHubErrorText(int error)
{
    return error > 0 && error < kPcHubErrorCount ? kErrors[error] : "";
}

char* PcHubUpdateText(const char* need, char* out, int size)
{
    char want[kPcHubBuildMax];
    if (need && need[0])
        HostBuildLabelOf(need, want, (int)sizeof want);
    snprintf(out, (size_t)size, "You have %s; the server needs %s.", HostBuildLabel(),
             need && need[0] ? want : "a newer version");
    return out;
}
