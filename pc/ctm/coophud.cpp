// pc/ctm/coophud.cpp: online Conquer the Mountain, the co-op presentation (round K13, 2026-12-21; docs/online/
// CTM3_TECH.md 11; CTM3_DESIGN.md 6, 9). Host build only; behind the race descriptor's "career 2" (a co-op career
// segment): inert without it. Presentation only: it reads the simulation (the records, the world's parks and asks,
// the event's heats), never writes it; its queue is per machine, never rolled back, and the server draws nothing.
//
//  - One card for every prompt (round DUOUI: pc/net/teamui.cpp's, the game's radio box at the radio's place, never both:
//    a notice waits for the radio, a question takes its place): the questions (the gate's ask and the Transport vote:
//    world.cpp; a Big Challenge's offer and retry: coopmission.cpp), the connection (this player's, the partner's),
//    the wait at the finish, and the notices, one at a time: the partner's collectible (coop.cpp), Big Challenge
//    (coopmission.cpp) and park (world.cpp), and at a segment's start whether the partner joined, left or is back
//    (this process's previous segment: PcCtmCoopHudBegin). A notice's text is "HEAD|line|_dark line". Each shows once
//    its race tick has run and is confirmed online (a rollback may still undo it; a formatter drops one that no longer
//    holds). Each has one sound, played once a prompt on this machine (PcUiSoundOnce).
//  - The team HUD (PcCtmCoopHudBank): a Freestyle event's score list with the duo's row (the game's three scores to
//    beat, its rank and its OPPONENT line left out for the frame), the partner's score under one's own; in a Race the
//    partner's place and name under one's own place, in a peak run for points its score under the goal.
//  - The standings between heats, the final results and the place card: pc/ctm/coopstand.cpp.
//  - The partner's marker (pc/net/spectate.cpp's nametags pass asks PcCtmPartnerMarkRider; PcCtmDistanceText): beyond
//    the nametags' range or off the screen, the partner's name and distance in the game's units (its metric option).
//  - A test knob, SSX3_CTM_PREV=solo|coop|away (never in play): this process's previous segment before its first one
//    (a solo career's, a co-op one's with the partner riding, a co-op one's with the partner parked), for the
//    joined / left / back notices of a single run.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/ridermetrix.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "be/beintreward.h"
#include "be/beuserawards.h"
#include "fe/ovstatehud.h"
#include "fe/textpictline.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/promptsound.h"
#include "../net/race.h"
#include "../net/teams.h"
#include "../net/teamui.h"
#include "../net/viewer.h"
#include "coop.h"
#include "coopstand.h"
#include "coophud.h"
#include "ctm.h"
#include "coopmission.h"
#include "coopsign.h"
#include "event.h"
#include "event_peak.h"
#include "event_trick.h"
#include "world.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern "C" int PcNetIsServer(void);
extern "C" int cOVStateManager_pauseOverlayActive(void);
extern int cGameModeMan_iRanking[];                     // main/gamemode: each rider's place (0-based)
const char* PcHubCtmEventName(int location, int event); // pc/hub/hubctm.cpp (round K15)
extern "C" int PcNetConfirmedTick(void);                // an online client's confirmed tick (else INT_MAX)
extern "C" int PcNetCardBegin(cOVStateHUD1P* h);        // pc/net/notice.cpp: the HUD's 2D pass (its 640 x 480 view)
extern "C" void PcNetCardEnd(void);
extern "C" int cRenderToggles_m_DisableHUD;             // the debug menu's HUD toggle
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" int PcNetReconnectNotice(float* age);        // pc/net/netgame.cpp: 1 reconnecting, 2 reconnected
extern "C" int PcPreRaceWaitMs(void);                  // pc/net/prerace.cpp: this machine waits at the start
extern "C" int PcNetOwnLinkLost(void);
extern "C" unsigned long long HostMonotonicNs(void);
float PcUiWidth(void);                                  // pc/ui: its canvas' width (1080 high)
extern tBEOptionDB cBEOptionInterface_mOption;          // the game's options (iUseMetricUnits: the HUD's speed)

namespace {

enum {
    kNotices = 8,                   ///< notices queued on this machine
    kStartTick = 240,               ///< the segment's start notice: 4 s into the ride (the load screen's fade gone)
    kNoticeTicks = 180,             ///< a notice's time on the screen in race ticks (3 s)
    kFinishWaitMs = 700,            ///< the wait at the finish: across the line this long
    kStartWaitMs = 1000             ///< the wait at the start: at the barrier this long (both there: it is short)
};
const float kPausedX = 352.0f;      ///< round K16: the card beside the pause menu's rows (PausedDraw)
const float kPausedTop = 96.0f;

/** A notice waiting on this machine (never rolled back). */
struct Notice {
    int kind, key, tick;
    PcCtmNoticeText fmt;            ///< 0: text as given
    int a, b, c;
    char text[72];
    int shown;                      ///< shown since race tick shownTick
    int shownTick;
    int done;
};

/** A segment as this process saw it (the joined / left / back notices of the next one). */
struct Seg {
    int mode;                       ///< 0 none, 1 a solo career segment, 2 a co-op one
    int partnerAway;                ///< the partner parked at its end (co-op), or away since (solo after a park)
    char partner[32];               ///< the partner's name (co-op), or the away partner's (solo)
};

struct HCfg {
    Notice notice[kNotices];
    int notices;
    Seg prev, cur;
    int prevRead;                   ///< SSX3_CTM_PREV read
    int segNoticed;                 ///< this segment's start notice queued
    int logs;
    int salt;                       ///< the segment's share of its prompts' keys
} sH;
PcCtmCoopResult sEnd;           ///< the last co-op event's end on this machine (EndLines; PcCtmCoopEndSummary)
int sEndValid;                  ///< sEnd holds it (cleared at the next segment's load)
char sRunWhy[80];               ///< a co-op peak run without a medal: who missed the goal, and the goal ("" a medal)
int sRunMissed;                 ///< round K16: the event ended was a peak run without a medal: the run again
int sSoloMedal = -1;            ///< round K16: a solo career event's medal (the awards' list clears the game's)
tUserAwardsData sEndAwards;     ///< round K16: the partner's awards log then (the host's is the game's own)

/** The race tick (pc/net/race.cpp's). */
int Tick()
{
    return PcRaceTick();
}

/** This machine's shown rider in a co-op segment (0 or 1), else -1 (the server, a spectator, not co-op). */
int View()
{
    const int v = PcNetViewRider();
    return PcCtmOn() && PcCtmCoop() && v >= 0 && v <= 1 ? v : -1;
}

const char* MedalWord(int medal)                // the record's mLastEventMedal (0 platinum .. 3 bronze)
{
    static const char* const kName[] = {"Platinum", "Gold", "Silver", "Bronze"};
    return medal >= 0 && medal < 4 ? kName[medal] : 0;
}

/** Rider @p rider's name (its slot's player; "Player N" without one). */
void Name(int rider, char* out, int size)
{
    if (!PcRaceSlotName(rider, out, size) || !out[0])
        snprintf(out, size, "Player %d", rider + 1);
}

/** The duo's medal's word (0: none); round K15: a platinum in both careers reads so (it was "Gold" over the two). */
const char* DuoMedal(const PcCtmCoopResult& r)
{
    if (r.duoMedal < 0 || r.duoMedal > 2)
        return 0;
    return r.medal[0] == r.medal[1] && MedalWord(r.medal[0]) ? MedalWord(r.medal[0]) : MedalWord(r.duoMedal + 1);
}

/** A peak run's places in its end @p r by the two riders' times or points (it holds the medal's tier as each one's
 *  place: "2nd" for both with a silver). */
void RunOrder(PcCtmCoopResult* r)
{
    PcRaceDesc d;
    if (r->kind != kPcCtmCoopResultRun || !PcRaceGetDesc(&d))
        return;
    const unsigned int a = cGameModeMan::uiFinalScores[0], b = cGameModeMan::uiFinalScores[1];
    const int first = d.gameEvent <= kGAMEEVENT_TIME_PEAK3 ? a <= b : a >= b;
    r->place[0] = first ? 1 : 2;
    r->place[1] = first ? 2 : 1;
}

/** A peak run's end @p r without a medal: why, for the results' line (the first rider's 1st said nothing of it). */
void RunWhy(const PcCtmCoopResult& r)
{
    sRunWhy[0] = 0;
    unsigned int goal;
    int time, dnf;
    const int missed = r.kind == kPcCtmCoopResultRun ? PcCtmPeakRunMissed(&goal, &time, &dnf) : 0;
    if (!missed)
        return;
    const int view = PcNetViewRider() == 1 ? 1 : 0;
    char who[32], what[24];
    if (missed == 3)
        snprintf(who, sizeof who, "You both");
    else if (missed & 1 << view)
        snprintf(who, sizeof who, "You");
    else
        Name(1 - view, who, sizeof who);
    if (time)
        snprintf(what, sizeof what, "%u:%02u", goal / 3600u, goal / 60u % 60u);
    else
        snprintf(what, sizeof what, "%u", goal);
    if ((missed & dnf) == missed)
        snprintf(sRunWhy, sizeof sRunWhy, "%s didn't finish.", who);
    else
        snprintf(sRunWhy, sizeof sRunWhy, "%s missed the goal: %s.", who, what);
}

/** The event's end @p r kept for the results after it (the module's own is over with the segment). */
void KeepEnd(const PcCtmCoopResult& r)
{
    sEnd = r;
    RunOrder(&sEnd);
    RunWhy(r);
    sEndAwards = *PcCtmCoopAwardsLog();
    sEndValid = 1;
    PcCtmStandKeepEnd();                        // (its teams' table: the results', the place card's)
    const char* medal = DuoMedal(r);
    HostLog("ctm", "co-op: the event's end kept: the duo: %s; place %d / %d, medal %d / %d, $%u / $%u",
            r.kind == kPcCtmCoopResultDuel ? "a duel" : medal ? medal : "no medal", sEnd.place[0], sEnd.place[1],
            r.medal[0], r.medal[1], r.cash[0], r.cash[1]);
}

/** A new notice in the queue (0: none: no shown rider here, or one of this kind and key queued already). */
Notice* Add(int kind, int key, int tick)
{
    if (View() < 0 && !(PcCtmOn() && kind == kPcCtmNoticeSegment))
        return 0;
    if (key >= 0)
        for (int i = 0; i < sH.notices; i++)
            if (sH.notice[i].kind == kind && sH.notice[i].key == key)
                return 0;                       // (a re-run's post of one already queued)
    if (sH.notices >= kNotices) {
        memmove(&sH.notice[0], &sH.notice[1], (kNotices - 1) * sizeof(Notice));
        sH.notices--;
    }
    Notice& n = sH.notice[sH.notices++];
    memset(&n, 0, sizeof n);
    n.kind = kind;
    n.key = key;
    n.tick = tick;
    return &n;
}

/** Is the notice still true, and its text (a formatter's). */
int NoticeReady(Notice& n)
{
    if (!n.fmt)
        return 1;
    return n.fmt(n.text, (int)sizeof n.text, n.a, n.b, n.c);
}

/** Segment start's notice: the partner joined, left or is back (this process's previous segment). */
void SegmentNotice(int view)
{
    if (sH.segNoticed)
        return;
    sH.segNoticed = 1;
    char text[72] = "";
    if (sH.cur.mode == 2) {
        char partner[32];
        Name(1 - view, partner, sizeof partner);
        if ((sH.prev.mode == 2 && sH.prev.partnerAway) || (sH.prev.mode == 1 && sH.prev.partnerAway
                                                           && !strcmp(sH.prev.partner, partner)))
            snprintf(text, sizeof text, "DUO|%s is back", partner);
        else if (sH.prev.mode == 1)
            snprintf(text, sizeof text, "DUO|%s joined", partner);
        else if (sH.prev.mode == 0)
            snprintf(text, sizeof text, "DUO|Riding with %s", partner);
    } else if (sH.cur.mode == 1 && sH.prev.mode == 2 && !sH.prev.partnerAway && sH.prev.partner[0]) {
        snprintf(text, sizeof text, "DUO|%s left", sH.prev.partner);
    }
    if (text[0]) {
        HostLog("ctm", "co-op: the segment's notice on this screen: \"%s\" (the previous segment: %s%s)", text,
                sH.prev.mode == 2 ? "co-op" : sH.prev.mode == 1 ? "solo" : "none",
                sH.prev.partnerAway ? ", the partner away" : "");
        PcCtmNotice(kPcCtmNoticeSegment, 0, kStartTick, text);
    }
}

/** A prompt's key: one for its sound and its card (the segment, the kind, its tick or number). */
int Key(int kind, int n)
{
    return (int)(((unsigned int)sH.salt * 31u + (unsigned int)kind) * 0x01000193u ^ (unsigned int)n * 0x9E3779B1u) & 0x3FFFFFFF;
}

/** @p text "HEAD|line|_dark line" into @p c. */
void CardText(PcCard* c, const char* text)
{
    int part = 0, n = 0;
    c->head[0] = 0;
    c->dark = 0;
    for (int i = 0; i < kPcCardLines - 1; i++)
        c->line[i][0] = 0;
    for (const char* p = text; ; p++) {
        char* out = part ? c->line[part - 1] : c->head;
        const int size = part ? (int)sizeof c->line[0] : (int)sizeof c->head;
        if (!*p || *p == '|') {
            out[n] = 0;
            n = 0;
            if (!*p || ++part >= kPcCardLines)
                return;
        } else if (*p == '_' && part && !n) {
            c->dark |= 1 << (part - 1);
        } else if (n < size - 1) {
            out[n++] = *p;
        }
    }
}

/** The event under way's name in capitals ("RACE"). */
void EventHead(char* out, int size)
{
    snprintf(out, (size_t)size, "%s", PcHubCtmEventName(cBENewRaceInterface_newRace.iLocationIdx,
                                                       cBENewRaceInterface_newRace.cGameEvent));
    for (char* p = out; *p; p++)
        if (*p >= 'a' && *p <= 'z')
            *p -= 32;
}

/** The connection: this player's own (the picture stands still), or back. @return 1 with @p c */
int ConnectionCard(PcCard* c)
{
    static int was, n;
    float age = 0.0f;
    const int kind = PcNetReconnectNotice(&age);
    if (kind == 1 && was != 1)
        n++;
    was = kind;
    if (!kind)
        return 0;
    CardText(c, kind == 2 ? "CONNECTION|Reconnected" : PcNetOwnLinkLost() ? "CONNECTION|Your connection"
                                                                         : "CONNECTION|Reconnecting");
    c->key = Key(kind == 2 ? 41 : 40, n);
    c->sound = kind == 2 ? kPcUiNews : kPcUiRefused;
    return 1;
}

/** At the finish with the partner still riding. */
int FinishCard(int view, PcCard* c)
{
    static unsigned long long since;
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    const unsigned long long now = HostMonotonicNs();
    if (!PcCtmEventOn() || !ai || !ai->Players[view] || !ai->Players[1 - view] || PcCtmEventBetweenHeats()
        || !ai->Players[view]->isPastFinishLine() || ai->Players[1 - view]->isPastFinishLine()) {
        since = 0;
        return 0;
    }
    since = since ? since : now;
    if (now - since < (unsigned long long)kFinishWaitMs * 1000000ull)
        return 0;                               // (a rollback may take the finish back)
    char name[32], head[24], text[72];
    Name(1 - view, name, sizeof name);
    EventHead(head, sizeof head);
    snprintf(text, sizeof text, "%s|_Waiting for %s", head, name);
    CardText(c, text);
    c->key = Key(42, PcCtmEventNextHeat());
    c->sound = kPcUiNews;
    return 1;
}

/** At the start with the partner still loading, or still in the opening this player skipped (round COOPLOAD). */
int StartCard(int view, PcCard* c)
{
    static int n, was;
    const bool on = PcPreRaceWaitMs() > kStartWaitMs;
    n += on && !was;
    was = on;
    if (!on)
        return 0;
    char name[32], head[24], text[72];
    Name(1 - view, name, sizeof name);
    if (PcCtmEventOn())
        EventHead(head, sizeof head);
    else
        snprintf(head, sizeof head, "START");
    snprintf(text, sizeof text, "%s|_Waiting for %s", head, name);
    CardText(c, text);
    c->key = Key(44, n);
    c->sound = kPcUiNews;
    return 1;
}

/** The question (or its wait, its answer) this player has now. @return 1 with @p c */
int QuestionCard(int view, PcCard* c)
{
    memset(c, 0, sizeof *c);
    if (ConnectionCard(c))
        return 1;
    if (PcCtmGateCard(c) || PcCtmMissionCard(c)) {
        c->key = Key(c->key >> 24, c->key & 0xFFFFFF);
        return 1;
    }
    return StartCard(view, c) || FinishCard(view, c);
}

/** The notice to show now (null: none): one at a time, after the radio's own card. */
Notice* NoticeNow(bool radio)
{
    const bool online = PcNetSessionOn() && !PcNetIsServer();
    const int now = Tick();
    Notice* show = 0;
    for (int i = 0; i < sH.notices && !show; i++) {
        Notice& n = sH.notice[i];
        if (n.done)
            continue;
        if (!n.shown) {
            if (radio || now < n.tick || (online && PcNetConfirmedTick() < n.tick))
                continue;                       // (not yet; online not confirmed yet: a rollback may still undo it)
            if (!NoticeReady(n)) {
                n.done = 1;                     // (undone by a rollback)
                continue;
            }
            n.shown = 1;
            n.shownTick = now;
            if (sH.logs++ < 60)
                HostLog("ctm", "co-op: a notice on this screen (kind %d, race tick %d): \"%s\"", n.kind, n.tick,
                        n.text);
        }
        if (now - n.shownTick >= kNoticeTicks || now < n.shownTick) {
            n.done = 1;                         // (its time over, or the race's ticks started again)
            continue;
        }
        show = &n;
    }
    while (sH.notices && sH.notice[0].done && show != &sH.notice[0]) {
        memmove(&sH.notice[0], &sH.notice[1], (kNotices - 1) * sizeof(Notice));
        sH.notices--;
        show = show ? show - 1 : 0;
    }
    return show;
}

/**
 * Round K16: the pause menu stands over the HUD's left: the notices wait, and beside the rows stands what the player at
 * the menu should know: that the world stands still (both players paused; with one paused it runs on under the menu),
 * or what the partner asks (its answer is the pad's in the game, so without its buttons). Nothing over the map.
 */
void PausedDraw(cOVStateHUD1P* h, int view)
{
    static char kPauseMenu[] = "cOVTemplate_PauseMenu";
    static int holds, was;
    cUIEngine* ui = SSXApp && SSXApp->Game ? SSXApp->Game->UI : 0;
    const cUIState* top = ui ? (const cUIState*)ui->mStateStack.getCurrentState() : 0;
    if (!PcCtmCoop() || !top || top->mHashName != GetHashValue32(kPauseMenu))
        return;
    PcCard c;
    memset(&c, 0, sizeof c);
    const int hold = PcCtmPauseHolds();
    holds += hold && !was;
    was = hold;
    if (hold) {
        CardText(&c, "PAUSE|Both paused");
        c.key = Key(43, holds);
        c.sound = kPcUiNews;
    } else if (!QuestionCard(view, &c)) {
        return;
    }
    if (!PcNetCardBegin(h))
        return;
    PcCardAt(h, &c, kPausedX, kPausedTop);
    PcNetCardEnd();
}

// ---- the team HUD ------------------------------------------------------------------------------------------------

struct Bank {
    int on;                         ///< the flags are masked (between the two calls of a frame)
    unsigned int flags;             ///< the HUD's own
} sBank;

const float kWhite[4] = {1.0f, 1.0f, 1.0f, 1.0f};

/** One's own duo's colour for a text over the world. */
void OwnColour(int view, float argb[4])
{
    unsigned char rgb[3];
    PcTeamsColour(PcTeamOf(view), view, rgb);
    PcTeamsLight(rgb);
    argb[0] = 1.0f;
    for (int i = 0; i < 3; i++)
        argb[1 + i] = rgb[i] / 255.0f;
}

const char* Suffix(int place)
{
    return place == 1 ? "ST" : place == 2 ? "ND" : place == 3 ? "RD" : "TH";
}

/** A Freestyle event's list: four scores, the duo's row marked; the partner's own under this player's. */
void TrickList(cOVStateHUD1P* h, int view)
{
    const int kTeams = 1 + kPcCtmTrickBars;
    unsigned int score[1 + kPcCtmTrickBars][3], own[2][3], total[1 + kPcCtmTrickBars];
    int heat;
    if (!PcCtmTrickTable(score, own, &heat, 1))
        return;
    unsigned int most = 0;
    for (int i = 0; i < kTeams; i++) {
        total[i] = heat >= 3 ? score[i][2] : score[i][0] + score[i][1];
        most = total[i] > most ? total[i] : most;
    }
    // (clear of the places: a digit is about 20 wide)
    const float right = most >= 10000000 ? 251.0f : most >= 1000000 ? 231.0f : most >= 100000 ? 211.0f : 190.0f;
    float duo[4];
    OwnColour(view, duo);
    PcTeamGroup(20.0f, 20.0f);
    int used[1 + kPcCtmTrickBars] = {0};
    for (int row = 0; row < kTeams; row++) {
        int best = -1;
        for (int i = 0; i < kTeams; i++)
            if (!used[i] && (best < 0 || total[i] > total[best]))
                best = i;
        used[best] = 1;
        const float y = 20.0f + 22.0f * (float)row;
        char text[16];
        if (best == 0) {
            const float bar[4] = {0.31f, duo[1], duo[2], duo[3]};
            PcTeamQuad(h, 20.0f, y, right - 18.0f, 22.0f, bar, 9);
        }
        snprintf(text, sizeof text, "%d", row + 1);
        PcTeamText(h, 0, text, 20.0f, y, -1, 1.0f, best ? kWhite : duo, 10);
        PcTeamText(h, 0, Suffix(row + 1), row ? 42.0f : 34.0f, y + 2.0f, -1, 0.5f, best ? kWhite : duo, 10);
        snprintf(text, sizeof text, "%u", total[best]);
        PcTeamText(h, 0, text, right, y, 1, 1.0f, best ? kWhite : duo, 10);
    }
    char name[32], points[16];
    Name(1 - view, name, sizeof name);
    const int at = heat >= 3 ? 2 : heat == 2 ? 1 : 0;
    snprintf(points, sizeof points, "%u", own[1 - view][at]);
    PcTeamGroup(620.0f, 20.0f);
    const float kScale = 0.62f;
    PcTeamOutlined(h, points, 620.0f, 45.0f, 1, kScale, kWhite, 19);
    PcTeamOutlined(h, name, 610.0f - kScale * PcTeamWidth(h, points), 45.0f, 1, kScale, duo, 19);
}

/** The room right of the HUD's left edge at row @p y before the clock's parts in the middle (nearer at 4:3). */
float LeftRoom()
{
    const float half = 320.0f * PcUiWidth() / 1440.0f;                  // (pc/ui's canvas is 1080 high)
    return 192.0f + (half > 320.0f ? half - 320.0f : 0.0f);
}

/** The partner's name at (@p x, @p y) in @p room: a long one smaller, then cut. */
void PartnerName(cOVStateHUD1P* h, int view, float x, float y, float scale, float room)
{
    const float least = 0.8f * scale;
    char name[32];
    Name(1 - view, name, sizeof name);
    for (int len = (int)strlen(name); len > 0; len--) {
        const float wide = PcTeamWidth(h, name);
        if (wide * scale <= room)
            break;
        scale = room / wide;
        if (scale >= least)
            break;
        scale = least;
        snprintf(name + (len > 2 ? len - 2 : 0), 3, "..");
    }
    float duo[4];
    OwnColour(view, duo);
    PcTeamOutlined(h, name, x, y, -1, scale, duo, 10);
}

/** A Race's: the partner's place now and its name, under one's own. */
void PartnerPlace(cOVStateHUD1P* h, int view)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    const int own = PcTeamOf(view);
    cRider* r = ai && own >= 0 && PcTeamOf(1 - view) == own ? ai->getRider(1 - view) : 0;
    if (!r)
        return;
    const float kY = 70.0f, kNameX = 62.0f;
    char text[8];
    const int place = r->RaceRanking + 1;
    snprintf(text, sizeof text, "%d", place);
    PcTeamGroup(20.0f, 20.0f);
    PcTeamOutlined(h, text, 20.0f, kY, -1, 0.9f, kWhite, 10);
    PcTeamOutlined(h, Suffix(place), place == 1 ? 32.0f : 39.0f, kY + 1.0f, -1, 0.5f, kWhite, 10);
    PartnerName(h, view, kNameX, kY + 3.0f, 0.7f, LeftRoom() - (kNameX - 20.0f));
}

/** A peak run for points: the partner's score under the goal (the lower one is what the medal goes by), green once it
 *  has it. */
void PartnerPoints(cOVStateHUD1P* h, int view)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    cRider* r = ai ? ai->getRider(1 - view) : 0;
    if (!r || !r->mMetrix)
        return;
    const int points = r->mMetrix->Totals.TotalPoints;
    const float reached[4] = {1.0f, 0.45f, 1.0f, 0.35f};
    char text[16];
    snprintf(text, sizeof text, "%d", points);
    PcTeamGroup(20.0f, 20.0f);
    PartnerName(h, view, 20.0f, 46.0f, 0.7f, LeftRoom());
    const int has = points >= (int)SSXApp->GameModeMan->uiPointTarget;
    PcTeamOutlined(h, text, 20.0f, 64.0f, -1, 0.9f, has ? reached : kWhite, 10);
}

cOVStateHUD1P* Hud(cUIState* state)
{
    static int hash;
    if (!hash)
        hash = GetHashValue32("hud");
    return state && state->mHashName == hash ? (cOVStateHUD1P*)state : 0;
}

} // namespace

extern "C" void PcCtmNotice(int kind, int key, int tick, const char* text)
{
    if (kind == kPcCtmNoticeMission && text && strstr(text, "|_Complete"))
        return;                                 // (round COSCREEN: the challenge's sign says it: pc/ctm/coopsign.cpp)
    if (Notice* n = Add(kind, key, tick))
        snprintf(n->text, sizeof n->text, "%s", text ? text : "");
}

extern "C" void PcCtmNoticeFmt(int kind, int key, int tick, PcCtmNoticeText fmt, int a, int b, int c)
{
    if (Notice* n = Add(kind, key, tick)) {
        n->fmt = fmt;
        n->a = a, n->b = b, n->c = c;
    }
}

extern "C" int PcCtmCoopHudFlags(int* flags)
{
    if (!PcCtmOn() || !PcCtmCoop() || PcCtmPeakOn() != kPcCtmPeakRun || !SSXApp || !SSXApp->GameModeMan)
        return 0;
    const unsigned int kOpponent = 0x8000000;
    if (!(kGameEventHUDElem[cBENewRaceInterface_newRace.cGameEvent] & cOVStateHUD1P::kRenderFlag_Rank))
        *flags &= ~cOVStateHUD1P::kRenderFlag_Rank;
    *flags &= ~(int)kOpponent;
    if (SSXApp->GameModeMan->bHasPointTarget)
        *flags = (*flags | cOVStateHUD1P::kRenderFlag_PointTarget | 0x2) & ~0x100;
    return 1;
}

extern "C" void PcCtmPartnerName(int rider, char* out, int size)
{
    Name(rider, out, size);
}

extern "C" int PcCtmPartnerMarkRider(int* away)
{
    const int view = View();
    if (view < 0 || !PcCtmWorldOn())
        return -1;
    if (away)
        *away = PcCtmWorldRiderParked(1 - view);
    return 1 - view;
}

extern "C" int PcCtmCoopHudEnd(void)
{
    PcCtmCoopResult r;
    if (!sEndValid && PcCtmEventCoopResult(&r) && r.last && r.over)
        KeepEnd(r);
    return sEndValid;
}

extern "C" int PcCtmCoopEndSummary(char* duo, int duoSize, int place[2], char medal[2][16],
                                   unsigned int cash[2])
{
    if (!PcCtmCoopHudEnd())
        return 0;
    const PcCtmCoopResult& r = sEnd;
    const char* d = DuoMedal(r);
    snprintf(duo, (size_t)duoSize, "%s", r.kind == kPcCtmCoopResultDuel ? "Duel" : d ? d : "");  // round K11b
    for (int k = 0; k < 2; k++) {
        place[k] = r.place[k];
        const char* m = MedalWord(r.medal[k]);
        snprintf(medal[k], sizeof medal[k], "%s", m ? m : "");
        cash[k] = r.cash[k];
    }
    return 1;
}

// round K15: the game's results list (cOVState_FINAL_STANDINGS) after a co-op event's end; strings and calls the game's
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
extern "C" void cUIState_hideObjSafe(void* state, char* name) __asm__("hideObjSafe__8cUIStatePc");
extern "C" void cUIState_showObjSafe(void* state, char* name) __asm__("showObjSafe__8cUIStatePc");
extern "C" void cUIIcon_setTextureByHashValue(void* self, int hash) __asm__("setTextureByHashValue__7cUIIconi");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_gold[], str_silver[], str_bronze[], str_helptext_b[], str_title_b[], str_kT_OVRFinalResults[];
extern char str_kT_OVRHELPSorryLose[], str_kT_OVRCongratulationsPlatinum[];
extern char str_kT_OVRCongratulationsGold[], str_kT_OVRCongratulationsSilver[], str_kT_OVRCongratulationsBronze[];

// round K16: the awards an event gave (cOVState_REWARDS: the cash, a new jacket, a trophy, the Peak 2 pass), which the
// game lists before the results; online the list came only when no record was set, with both careers' awards in it
extern cBEUserAwards cBELibrary_userAwards;
extern "C" int cOVStateManager_getResultsOverlay(int currentGameEvent, int currentHeat);
extern "C" void PcCtmRunPlaces(void);                   // (below)
static int CareerRun(PcRaceDesc* d);

namespace {

/** This machine's rider's awards after a career's event: the log, the cash and the medal (its own in co-op). @return
 *  the log, or null (not a career's event) */
const cBEUserAwards* OwnAwards(int* cash, int* medal, int* rider)
{
    static cBEUserAwards partner;           // (the bit arrays its constructor points at are its own)
    PcRaceDesc d;
    if (!PcRaceGetDesc(&d) || !d.ctm.on || d.fr.on || !cBERewardInterface_instance)
        return 0;
    *rider = 0;
    *cash = (int)cBERewardInterface_instance->mLastEventCashReward;
    *medal = cBERewardInterface_instance->mLastEventMedal;
    if (d.ctm.on != 2)
        return &cBELibrary_userAwards;
    if (!PcCtmCoopHudEnd())
        return 0;
    *rider = PcNetViewRider() == 1 ? 1 : 0;
    *cash = (int)sEnd.cash[*rider];
    *medal = sEnd.medal[*rider];
    if (!*rider)
        return &cBELibrary_userAwards;
    partner.mAwards = sEndAwards;
    return &partner;
}

} // namespace

/**
 * career_rewards (cOVStateManager_gotoOverlay, an event's end; pc_hook.h): the overlay after an online career's event:
 * the awards' list when this rider was given anything, as offline (there the records screen comes first, which online
 * leaves out), else the results.
 */
extern "C" void PcHook_career_rewards(int kind, int heat, int* state)
{
    int cash, medal, rider;
    cBEUserAwards* log = const_cast<cBEUserAwards*>(OwnAwards(&cash, &medal, &rider));
    if (!log || PcNetIsServer())
        return;
    sSoloMedal = medal;
    PcRaceDesc d;
    sRunMissed = CareerRun(&d) && !MedalWord(medal);
    PcCtmRunPlaces();                       // (no podium came before: the results' places)
    const int n = log->getTotalNumAwards();
    *state = n > 0 || cash != 0 ? kOVSTATE_REWARDS : cOVStateManager_getResultsOverlay(kind, heat);
    HostLog("ctm", "results: %d award(s) and $%d for this rider: %s", n, cash, *state == kOVSTATE_REWARDS
            ? "the awards' list first" : "the results");
}

/** career_rewards_list (cOVState_REWARDS::checkRewardList; pc_hook.h): the list is this rider's. */
extern "C" void PcHook_career_rewards_list(void** log, int* cash, int* medal, int* rider)
{
    int c, m, r;
    const cBEUserAwards* own = OwnAwards(&c, &m, &r);
    if (!own)
        return;
    *log = const_cast<cBEUserAwards*>(own);
    *cash = c, *medal = m, *rider = r;
}

extern "C" int PcCtmRunMissed(void)
{
    return sRunMissed;
}

extern "C" int PcCtmCoopResultsDuo(void)
{
    return PcCtmCoopHudEnd() && sEnd.kind == kPcCtmCoopResultFreestyle;
}

extern "C" int PcCtmCoopResultsOwn(int rider, int* points, int* place)
{
    if (rider < 0 || rider > 1 || !PcCtmCoopResultsDuo())
        return 0;
    *points = sEnd.own[rider] > 0 ? sEnd.own[rider] : 0;
    *place = sEnd.place[rider];
    return 1;
}

extern "C" int PcCtmCoopResultsRows(int* count)
{
    PcRaceDesc d;
    if (CareerRun(&d) && d.ctm.on != 2) {       // round K16: a solo peak run lists its rider alone (the game lists
        *count = 1;                             // two riders at least: a second row without a name, "42107:31")
        return 1;
    }
    if (!PcCtmCoopHudEnd() || (sEnd.kind != kPcCtmCoopResultRival && sEnd.kind != kPcCtmCoopResultDuel))
        return 0;
    *count = sEnd.kind == kPcCtmCoopResultRival ? 4 : 2;    // (the game lists a rival event's two)
    return 1;
}

namespace {

/** The results list's line for medal @p medal (the record's; none: the game's for a loss). */
char* MedalLine(int medal)
{
    return medal == 0 ? str_kT_OVRCongratulationsPlatinum : medal == 1 ? str_kT_OVRCongratulationsGold
           : medal == 2 ? str_kT_OVRCongratulationsSilver : medal == 3 ? str_kT_OVRCongratulationsBronze
           : str_kT_OVRHELPSorryLose;
}

/** Round K16: the results list's medal icons ("gold", "silver", "bronze": one each, on the first three rows). */
struct ListIcons {
    cUIState* state;                ///< the list they were set for
    cUIThing* thing[3];
    int row[3];                     ///< the row each one goes to (0-based; its own: where the screen has it)
    float step;                     ///< a row's height (0: not known yet)
} sIcons;

/** Puts the icons that left their own rows on the rows they mark, by one that did not (every frame: the screen's
 *  "TransitionIn" moves the things it has). */
void PlaceListIcons()
{
    ListIcons& s = sIcons;
    int own = 0;
    while (own < 3 && s.row[own] != own)
        own++;
    for (int i = 0; i < 3 && own < 3; i++)
        if (s.row[i] != i) {
            s.thing[i]->mPosition.x = s.thing[own]->mPosition.x;
            s.thing[i]->mPosition.y = s.thing[own]->mPosition.y + s.step * (float)(s.row[i] - own);
        }
}

/**
 * Round K16: the rows @p place (1 .. ; @p n of them) of the results list @p state wear their career's medal @p medals: a
 * row among the first three by its own icon, another by one no player's row needs; the picture is the medal's (the
 * game's own by name, as it shows a platinum).
 */
void MedalIcons(cUIState* state, int n, const int* place, const int* medals)
{
    static char kPlatinum[] = "platinum";
    char* const icon[3] = {str_gold, str_silver, str_bronze};
    char* const texture[4] = {kPlatinum, str_gold, str_silver, str_bronze};     // (the record's medals, 0 platinum)
    ListIcons& s = sIcons;
    s.state = 0;
    int used[3] = {0, 0, 0};
    for (int i = 0; i < 3; i++) {
        cUIState_hideObjSafe(state, icon[i]);
        s.thing[i] = cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(icon[i]));
        s.row[i] = i;
        if (!s.thing[i])
            return;
    }
    s.step = s.thing[1]->mPosition.y - s.thing[0]->mPosition.y;
    for (int pass = 0; pass < 2; pass++)            // (the rows with an icon of their own first)
        for (int k = 0; k < n; k++) {
            const int row = place[k] - 1, medal = medals[k];
            if (medal < 0 || medal > 3 || row < 0 || (row < 3) != (pass == 0))
                continue;
            int i = row;
            if (pass)
                for (i = 2; i > 0 && used[i]; i--) {
                }
            used[i] = 1;
            s.row[i] = row;
            cUIIcon_setTextureByHashValue(s.thing[i], GetHashValue32(texture[medal]));
            cUIState_showObjSafe(state, icon[i]);
        }
    s.state = state;
    PlaceListIcons();
}

} // namespace

/** The career's peak run (events 6-11) this descriptor race is. @return 1 with its descriptor in @p d */
static int CareerRun(PcRaceDesc* d)
{
    return PcRaceGetDesc(d) && d->ctm.on && !d->fr.on && PcCtmPeakKindOf(d->gameEvent) == kPcCtmPeakRun;
}

/**
 * Round K16: a career's peak run ranks nobody (the handler grades each rider against the goal), so what lists its riders
 * after it (the podium, the results, the hub's screen) read places that were never set: their places by their time or
 * points, once the event is over (a client's presentation).
 */
extern "C" void PcCtmRunPlaces(void)
{
    PcRaceDesc d;
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (!CareerRun(&d) || !gm || PcNetIsServer())
        return;
    if (d.gameEvent <= kGAMEEVENT_TIME_PEAK3)
        gm->sortTimes(d.humans);
    else
        gm->sortScores(d.humans);
}

/**
 * Round K16: the results of a career's peak run (the final standings: the game's own peak screen offers Transport and
 * Restart, which online can't take): the run's name as the career has it, each player's row with its career's medal (it
 * went by place: the first gold, the second silver), and the line under it by this rider's medal.
 * @return 1 when it was one
 */
extern "C" int PcCtmRunResultsScreen(struct cUIState* state)
{
    static char kTrackEvent[] = "track_event";
    PcRaceDesc d;
    if (!state || !state->mpScreen || !CareerRun(&d))
        return 0;
    int place[2] = {1, 0}, medal[2] = {sSoloMedal, -1}, mine = sSoloMedal;
    if (d.ctm.on == 2) {
        if (!PcCtmCoopHudEnd())
            return 0;
        for (int k = 0; k < 2; k++)
            place[k] = cGameModeMan_iRanking[k] + 1, medal[k] = sEnd.medal[k];
        mine = medal[PcNetViewRider() == 1 ? 1 : 0];
    }
    MedalIcons(state, d.ctm.on == 2 ? 2 : 1, place, medal);
    cUIThing* ev = cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(kTrackEvent));
    if (ev)
        ((cUIText*)ev)->setAsciiString(PcHubCtmEventName(d.location, d.gameEvent));
    cUIThing* title = cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(str_title_b));
    if (title)                              // (a Marathon run's reads Multi Play Results)
        ((cUIText*)title)->setUnicodeStringByID(GetHashValue32(str_kT_OVRFinalResults));
    cUIText* text = (cUIText*)cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(str_helptext_b));
    if (text) {
        text->setVisible(1);
        text->setUnicodeStringByID(GetHashValue32(MedalLine(mine)));
        if (d.ctm.on == 2 && sRunWhy[0])
            text->setAsciiString(sRunWhy);
    }
    HostLog("ctm", "results: the run's list: this rider's medal %s; \"%s\"", MedalWord(mine) ? MedalWord(mine) : "none",
            d.ctm.on == 2 ? sRunWhy : "");
    return 1;
}

extern "C" int PcCtmCoopResultsRun(void)
{
    return PcCtmCoopHudEnd() && sEnd.kind == kPcCtmCoopResultRun;
}

extern "C" int PcCtmCoopTableUp(void)
{
    return PcTableUp() || sIcons.state != 0;
}

extern "C" void PcCtmCoopResultsFrame(const struct cUIState* top)
{
    PcTableFrame(const_cast<cUIState*>(top));
    PcCtmStandFinishCard(const_cast<cUIState*>(top));
    if (sIcons.state && top == sIcons.state) {
        PlaceListIcons();
        if (PcCtmCoopResultsRun())
            PcTableFinalDuo(const_cast<cUIState*>(top), PcTeamOf(PcNetViewRider()));
    } else
        sIcons.state = 0;                   // (the list is gone, its things with it)
}

namespace {

/** The results' wait for both players (drawn over the list in PcCtmCoopHudDraw). */
struct Wait {
    cUIState* state;
    char row[16], line[64], count[8];
} sWait;

/** The line under the menu's row, right-aligned in the panel. */
void WaitDraw(cOVStateHUD1P* h)
{
    PcTeamGroup(320.0f, 240.0f);
    const float kRight = 580.0f, y = 346.0f;    // (under the result's words: both may be long)
    if (sWait.count[0])
        PcTeamText(h, 1, sWait.count, kRight, y, 1, 0.6f, kWhite, 17);
    if (sWait.line[0])
        PcTeamText(h, 1, sWait.line, sWait.count[0] ? kRight - 50.0f : kRight, y, 1, 0.6f, kWhite, 17);
}

} // namespace

extern "C" void PcCtmCoopResultsWait(struct cUIState* state, int ready, int partner, int left)
{
    Wait w;
    memset(&w, 0, sizeof w);
    w.state = state;
    char name[32];
    PcCtmPartnerName(PcNetViewRider() == 1 ? 0 : 1, name, sizeof name);
    snprintf(w.row, sizeof w.row, "%s", ready ? "" : "Continue");
    if (ready) {
        snprintf(w.line, sizeof w.line, "Waiting for %s", name);
        PcCountText(left, w.count, sizeof w.count);
    } else if (partner) {
        snprintf(w.line, sizeof w.line, "%s is ready", name);
    }
    if (state)
        PcTableFinalMenu(state, w.row);         // (each frame: a press fills the table again)
    if (strncmp(w.line, sWait.line, 8))
        HostLog("ctm", "results: \"%s\", \"%s\"", w.row, w.line);
    sWait = w;
}

extern "C" int PcCtmCoopResultsScreen(struct cUIState* state)
{
    if (!state || !state->mpScreen || !PcCtmCoopHudEnd() || sEnd.kind == kPcCtmCoopResultRun)
        return 0;
    return PcCtmStandFinal(state);
}

extern "C" void PcCtmDistanceText(float units, char* out, int size)
{
    const float m = units / 100.0f;
    if (cBEOptionInterface_mOption.iUseMetricUnits) {
        if (m < 1000.0f)
            snprintf(out, size, "%d m", (int)(m / 10.0f + 0.5f) * 10);
        else
            snprintf(out, size, "%.1f km", m / 1000.0f);
    } else {
        const float ft = m * 3.28084f;
        if (ft < 1000.0f)
            snprintf(out, size, "%d ft", (int)(ft / 10.0f + 0.5f) * 10);
        else
            snprintf(out, size, "%.1f mi", ft / 5280.0f);
    }
}

extern "C" void PcCtmCoopHudBegin(const struct PcRaceDesc* d)
{
    sEndValid = 0;
    sRunMissed = 0;
    if (!sH.prevRead) {
        sH.prevRead = 1;
        const char* e = getenv("SSX3_CTM_PREV");
        if (e && *e) {
            sH.cur.mode = !strcmp(e, "solo") ? 1 : 2;
            sH.cur.partnerAway = !strcmp(e, "away");
            snprintf(sH.cur.partner, sizeof sH.cur.partner, "Player 2");
            HostLog("ctm", "SSX3_CTM_PREV=%s: this process's previous segment taken as %s (a test)", e,
                    sH.cur.mode == 1 ? "a solo career's" : sH.cur.partnerAway ? "a co-op one's, the partner parked"
                                                                               : "a co-op one's");
        }
    }
    sH.prev = sH.cur;
    if (sH.prev.mode == 1 && sH.prev.partnerAway == 0)
        sH.prev.partner[0] = 0;
    sH.notices = 0;
    sH.segNoticed = 0;
    sH.salt = d ? (int)(d->seed ^ (unsigned int)d->location << 8 ^ (unsigned int)d->gameEvent) : 0;
    PcCardReset();
    PcCtmSignReset();
    memset(&sWait, 0, sizeof sWait);
    PcCtmStandReset();
    if (d && d->ctm.on == 2)
        PcPromptSoundsLoad();
    const int mode = d && d->ctm.on ? (d->ctm.on == 2 ? 2 : 1) : 0;
    if (mode == 1 && sH.prev.mode >= 1 && sH.prev.partnerAway) {
        sH.cur.mode = 1;                        // (a solo segment while the partner is away: still away)
        return;
    }
    sH.cur.mode = mode;
    sH.cur.partnerAway = 0;
    sH.cur.partner[0] = 0;
    if (mode == 0)
        sH.prev.mode = 0;
}

/**
 * Around the HUD's own drawing (host/gfx/uigroups.cpp, @p on 1 before, 0 after): what a team event's HUD or a card
 * takes the place of is left out of this frame, by the HUD's flags, put back after it (the HUD itself never changes).
 */
extern "C" void PcCtmCoopHudBank(struct cUIState* state, int on)
{
    cOVStateHUD1P* h = Hud(state);
    if (!h || !PcCtmOn() || !PcCtmCoop())
        return;
    if (!on) {
        if (sBank.on)
            h->mRenderFlags = sBank.flags;
        sBank.on = 0;
        return;
    }
    const int view = View();
    if (view < 0)
        return;
    sBank.on = 1;
    sBank.flags = h->mRenderFlags;
    if (PcCardUp())
        h->mRenderFlags &= ~(unsigned int)(cOVStateHUD1P::kRenderFlag_BigRadio | 0x8000);   // (the speed)
    if (PcCtmTrickOn())
        h->mRenderFlags &= ~(unsigned int)(cOVStateHUD1P::kRenderFlag_ScoreTargets | cOVStateHUD1P::kRenderFlag_Rank
                                           | 0x8000000);                                    // (OPPONENT)
}

extern "C" int PcCtmCoopConnection(void)
{
    return View() >= 0;
}

extern "C" void PcCtmCoopHudDraw(struct cUIState* state)
{
    if (PcTableOn(state) || (state && state == sWait.state)) {      // the standings' own part of their panel
        cGame* game = SSXApp ? SSXApp->Game : 0;
        cOVStateHUD1P* hud = game && game->UI ? Hud((cUIState*)game->UI->mStateStack.findState(GetHashValue32("hud")))
                                              : 0;
        if (hud && PcNetCardBegin(hud)) {
            PcTableDraw(hud, state);
            if (state == sWait.state && state->mAttrBits.mMode == cUIState::kUPDATE)
                WaitDraw(hud);
            PcNetCardEnd();
        }
        return;
    }
    cOVStateHUD1P* h = Hud(state);
    if (!state || cRenderToggles_m_DisableHUD || !PcCtmOn())
        return;
    const int view = PcNetViewRider();
    if (!PcCtmCoop()) {
        if (h && view == 0 && sH.cur.mode == 1 && !sH.segNoticed)
            SegmentNotice(0);                   // (a solo segment after a co-op one: "NAME left")
        if (!h || view != 0 || (!sH.notices && !PcCardUp()))
            return;
    } else {
        if (view < 0 || view > 1)
            return;
        // this segment's partner and its park (the next segment's notices)
        Name(1 - view, sH.cur.partner, sizeof sH.cur.partner);
        sH.cur.partnerAway = PcCtmWorldRiderParked(1 - view) != 0;
        if (!h)
            return;
        SegmentNotice(view);
        PcCtmCoopHudEnd();
    }
    if (!h->mpFEFont)
        return;
    if (cOVStateManager_pauseOverlayActive()) {
        PausedDraw(h, view);
        return;
    }
    const bool radio = (h->mRenderFlags & cOVStateHUD1P::kRenderFlag_BigRadio) && h->mBigRadioAnimFrame > 0.0f;
    PcCard card;
    const PcCard* want = 0;
    if (PcCtmCoop() && QuestionCard(view, &card))
        want = &card;
    Notice* n = want ? 0 : NoticeNow(radio);
    if (n) {
        memset(&card, 0, sizeof card);
        CardText(&card, n->text);
        card.key = Key(50 + n->kind, n->tick * 64 + n->key);
        card.sound = kPcUiNews;
        want = &card;
    }
    if (!PcNetCardBegin(h))
        return;
    const int hudOn = !h->mbHideHUD && !h->mHideHUDOV;
    // (the collectible's counter takes the top left for a moment: what it takes off the HUD, ours goes with)
    const unsigned int flags = h->mRenderFlags & ~h->mRiderInfo[0].renderFilterMask;
    if (PcCtmCoop() && hudOn && PcCtmPeakOn() == kPcCtmPeakRun
        && flags & cOVStateHUD1P::kRenderFlag_PointTarget)
        PartnerPoints(h, view);
    if (PcCtmCoop() && PcCtmWorldOn())
        PcCtmSignFrame(h, view, hudOn);
    if (PcCtmCoop() && hudOn && flags & (cOVStateHUD1P::kRenderFlag_Rank | cOVStateHUD1P::kRenderFlag_ScoreTargets)) {
        if (PcCtmTrickOn())
            TrickList(h, view);
        else if (PcCtmEventOn())
            PartnerPlace(h, view);
    }
    PcCardFrame(h, want);
    PcNetCardEnd();
}
