// pc/ctm/coopstand.cpp: a co-op career event's standings by team (round DUOUI; pc/ctm/coopstand.h). The teams and their
// scoring are the event's own table (pc/net/teams.h), the numbers PcCtmEventCoopResult's, PcCtmTrickTable's and the
// game's places and times; the drawing is pc/net/teamui.cpp's.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "be/beintnewrace.h"
#include "fe/ovstate.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/teams.h"
#include "../net/teamui.h"
#include "../net/viewer.h"
#include "coopstand.h"
#include "event.h"
#include "event_trick.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PcNetIsServer(void);
extern "C" void cOVStateManager_triggerOverlay(int state);
extern "C" void cUIEngine_update(void* engine) __asm__("update__9cUIEngine");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
extern "C" void cUIIcon_setTextureByHashValue(void* self, int hash) __asm__("setTextureByHashValue__7cUIIconi");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
const char* PcHubCtmEventName(int location, int event);     // pc/hub/hubctm.cpp
extern int cGameModeMan_iRanking[];                         // main/gamemode: each rider's place (0-based)
extern tBELocationDB cBELibrary_locationDB[];               // be/beintnewrace: the locations

namespace {

enum {
    kHeatStandings = 10,            ///< cOVState_HEAT_STANDINGS
    kDnfTicks = 360000,             ///< the handlers' did-not-finish time
    kSettle = 90                    ///< UI updates at most to end an entrance before the next heat
};

struct End {
    int valid;                      ///< an event's end is kept
    PcCtmCoopResult r;
    PcTable t;
    int teamRow[kPcTeams];          ///< each team's first row
    int teamPlace[kPcTeams];        ///< each team's place
    int points;                     ///< the humans' team's
} sEnd;

cUIState* sOpen;                    ///< the standings between heats (ours, on the UI's stack)
int sFill;                          ///< they are being opened: their screen's hook fills them
int sLeft;                          ///< the seconds their row says
PcTable sHeat;
cUIState* sCard;                    ///< the place card adjusted last

/** Who sees them: race rider 0 or 1. */
int View()
{
    return PcNetViewRider() == 1 ? 1 : 0;
}

void Ordinal(int n, char* out, int size)
{
    snprintf(out, (size_t)size, "%d%s", n, n == 1 ? "st" : n == 2 ? "nd" : n == 3 ? "rd" : "th");
}

void TimeText(unsigned int ticks, char* out, int size)
{
    if (ticks >= kDnfTicks)
        snprintf(out, (size_t)size, "DNF");
    else
        snprintf(out, (size_t)size, "%02u:%02u", ticks / 3600u, ticks / 60u % 60u);
}

/** "DUO" on one's own row ("Your duo" in a sentence); a team of one is its rider. */
int OwnSize()
{
    const PcTeamTable* t = PcTeams();
    const int own = PcTeamOf(View());
    return t && own >= 0 ? t->team[own].riders : 1;
}

/** The teams in the order of @p place (from 1; equal ones in the table's order) into @p order. @return how many */
int Order(const int* place, int* order)
{
    const PcTeamTable* t = PcTeams();
    int n = 0;
    for (int p = 1; t && p <= t->teams; p++)
        for (int i = 0; i < t->teams; i++)
            if (place[i] == p)
                order[n++] = i;
    return n;
}

void Bar(PcTable* t, int team, int from, int rows)
{
    if (t->bars >= kPcTableRows)
        return;
    t->barTeam[t->bars] = team;
    t->barFrom[t->bars] = from;
    t->barRows[t->bars++] = rows;
}

/** A trick event's table: a row per team, one's own with its riders under it. @p fin: the final's one score. */
int TrickRows(PcTable* t, int fin, int* placeOf, int* rowOf, int* points)
{
    unsigned int score[1 + kPcCtmTrickBars][3], own[2][3];
    int heat, order[kPcTeams];
    if (!PcTeams() || !PcCtmTrickTable(score, own, &heat, 0))
        return 0;
    const int teams = PcTeams()->teams < 1 + kPcCtmTrickBars ? PcTeams()->teams : 1 + kPcCtmTrickBars;
    unsigned int total[1 + kPcCtmTrickBars];
    for (int i = 0; i < teams; i++)
        total[i] = score[i][0] + score[i][1] + score[i][2];
    for (int i = 0; i < teams; i++) {
        placeOf[i] = 1;
        for (int o = 0; o < teams; o++)     // (the sheet's are ordered already; as many points: the humans' ahead)
            placeOf[i] += o != i && (total[o] > total[i] || (total[o] == total[i] && o < i));
    }
    const int n = Order(placeOf, order);
    for (int i = 0; i < n && t->rows < kPcTableRows; i++) {
        const int team = order[i], mine = team == PcTeamOf(View());
        rowOf[team] = t->rows;
        for (int m = mine ? -1 : 0; m < (mine ? PcTeams()->team[team].riders : 1) && t->rows < kPcTableRows; m++) {
            PcTableRow& w = t->row[t->rows++];
            const int member = mine && m >= 0;
            const unsigned int* v = member ? own[m] : score[team];
            w.team = mine && !member ? team : -1;
            w.member = member;
            if (!member)
                snprintf(w.cell[0], sizeof w.cell[0], "%d", placeOf[team]);
            if (member)
                PcTeamsMemberName(team, m, w.cell[1], sizeof w.cell[1]);
            else
                PcTeamsLabel(team, View(), w.cell[1], sizeof w.cell[1]);
            if (fin) {
                snprintf(w.cell[2], sizeof w.cell[2], "%u", v[2]);
                continue;
            }
            snprintf(w.cell[2], sizeof w.cell[2], "%u", v[0]);
            if (heat >= 2) {
                snprintf(w.cell[3], sizeof w.cell[3], "%u", v[1]);
                snprintf(w.cell[4], sizeof w.cell[4], "%u", v[0] + v[1]);
            } else {
                snprintf(w.cell[3], sizeof w.cell[3], "- - -");
            }
        }
        if (mine)
            Bar(t, team, rowOf[team], t->rows - rowOf[team]);
    }
    *points = (int)total[0];
    return n;
}

/** The table of an event whose teams all ride: a row per rider, by team. */
int RiderRows(PcTable* t, int fin, int* placeOf, int* rowOf, int* points)
{
    const PcTeamTable* teams = PcTeams();
    int order[kPcTeams], pts[kPcTeams] = {0}, place[kPcTeamRiders];
    if (!teams)
        return 0;
    const int byPlace = teams->scoring == kPcTeamScorePlaces;
    const int time = cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_RACE
                     || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE;
    const unsigned int* f = cGameModeMan::uiFinalScores;
    for (int i = 0; i < kPcTeamRiders; i++)
        place[i] = PcTeamOf(i) >= 0 ? cGameModeMan_iRanking[i] : -1;
    if (byPlace) {
        PcTeamsPlaceScore(place, pts, placeOf);
    } else {
        for (int i = 0; i < teams->teams; i++)
            pts[i] = (int)PcTeamsSum(i, f, 0);
        for (int i = 0; i < teams->teams; i++) {
            placeOf[i] = 1;
            for (int o = 0; o < teams->teams; o++) {
                const int better = time ? pts[o] < pts[i] : pts[o] > pts[i];
                placeOf[i] += o != i && (better || (pts[o] == pts[i] && o < i));
            }
        }
    }
    const int n = Order(placeOf, order);
    for (int i = 0; i < n; i++) {
        const int team = order[i], riders = teams->team[team].riders;
        rowOf[team] = t->rows;
        int done[kPcTeamRiders] = {0};
        for (int k = 0; k < riders && t->rows < kPcTableRows; k++) {
            int best = -1;                                  // its riders by their own place
            for (int m = 0; m < riders; m++)
                if (!done[m] && (best < 0 || place[teams->team[team].rider[m].rider]
                                                 < place[teams->team[team].rider[best].rider]))
                    best = m;
            done[best] = 1;
            const int rider = teams->team[team].rider[best].rider, p = place[rider];
            PcTableRow& w = t->row[t->rows++];
            w.team = team;
            if (!k)
                snprintf(w.cell[0], sizeof w.cell[0], "%d", placeOf[team]);
            PcTeamsRiderName(rider, w.cell[1], sizeof w.cell[1]);
            char result[28], sum[28];
            if (time)
                TimeText(cGameModeMan::bDidNotFinish[rider] ? (unsigned int)kDnfTicks : f[rider], result, sizeof result);
            else
                snprintf(result, sizeof result, "%u", f[rider]);
            snprintf(sum, sizeof sum, "%d", pts[team]);
            if (fin) {
                snprintf(w.cell[2], sizeof w.cell[2], "%s", result);
                if (!k && riders > 1)
                    snprintf(w.cell[3], sizeof w.cell[3], "%s", sum);
                continue;
            }
            if (byPlace) {
                Ordinal(p + 1, w.cell[2], sizeof w.cell[2]);
                snprintf(w.cell[3], sizeof w.cell[3], "%d", p >= 0 && p < kPcTeamRiders ? teams->placePoints[p] : 0);
            } else {
                snprintf(w.cell[2], sizeof w.cell[2], "%s", result);
            }
            if (!k && riders > 1)
                snprintf(w.cell[4], sizeof w.cell[4], "%s", sum);
        }
        Bar(t, team, rowOf[team], t->rows - rowOf[team]);
    }
    *points = pts[0];
    return n;
}

const char* HeatWord(int heat)
{
    return heat >= 3 ? "Final" : heat == 2 ? "Heat 2" : "Heat 1";
}

/** The standings after the heat just over into sHeat. @return 1 */
int BuildHeat()
{
    PcCtmCoopResult r;
    PcTable& t = sHeat;
    memset(&t, 0, sizeof t);
    int place[kPcTeams] = {0}, row[kPcTeams] = {0}, points = 0;
    if (!PcCtmEventCoopResult(&r) || !r.over || r.last)
        return 0;
    const int trick = r.kind == kPcCtmCoopResultFreestyle, race = r.kind == kPcCtmCoopResultRace;
    const int again = r.next <= r.heat;
    if (trick) {
        t.wide = 1;
        snprintf(t.title, sizeof t.title, "%s Standings", HeatWord(r.heat));
        snprintf(t.head[0], sizeof t.head[0], "Heat 1");
        snprintf(t.head[1], sizeof t.head[1], "Heat 2");
        snprintf(t.head[2], sizeof t.head[2], "%s", r.heat >= 2 ? "Total" : "");
        if (!TrickRows(&t, 0, place, row, &points))
            return 0;
    } else {
        if (race)
            snprintf(t.title, sizeof t.title, "%s Results", HeatWord(r.heat));
        else
            snprintf(t.title, sizeof t.title, "Results");
        const int byPlace = PcTeams() && PcTeams()->scoring == kPcTeamScorePlaces;
        snprintf(t.head[0], sizeof t.head[0], "%s", byPlace ? "Place" : cBENewRaceInterface_newRace.cGameMode
                 == kGAMEMODE_TIMECHALLENGE ? "Time" : "Score");
        snprintf(t.head[1], sizeof t.head[1], "%s", byPlace ? "Points" : "");
        snprintf(t.head[2], sizeof t.head[2], "%s", OwnSize() > 1 ? "Duo" : "");
        t.wide = !byPlace;
        const int teams = RiderRows(&t, 0, place, row, &points);
        if (!teams)
            return 0;
        if (race && teams > 2)
            for (int i = 0; i < teams; i++)
                if (place[i] == teams)
                    t.line = row[i];                        // (all but the last team go on)
    }
    char nth[8];
    Ordinal(place[0], nth, sizeof nth);
    if (again && !race && !trick)
        snprintf(t.help, sizeof t.help, OwnSize() > 1 ? "Your duo didn't win." : "A tie.");
    else if (again)
        snprintf(t.help, sizeof t.help, "Your duo didn't qualify.");
    else if (r.next == 3)
        snprintf(t.help, sizeof t.help, "You've qualified for the final round.");
    else if (race)
        snprintf(t.help, sizeof t.help, "You've qualified for %s.", HeatWord(r.next));
    else
        snprintf(t.help, sizeof t.help, "You are currently in %s place.", nth);
    return 1;
}

/** The menu's row: what comes next, and when. */
void NextText(int seconds, char* out, int size)
{
    PcCtmCoopResult r;
    if (!PcCtmEventCoopResult(&r))
        r.next = r.heat = 1, r.kind = kPcCtmCoopResultRace;
    const int heats = r.kind == kPcCtmCoopResultRace || r.kind == kPcCtmCoopResultFreestyle;
    if (!heats)
        snprintf(out, (size_t)size, "Again in %d", seconds);
    else if (r.next <= r.heat)
        snprintf(out, (size_t)size, "%s again in %d", HeatWord(r.next), seconds);
    else if (r.next >= 3)
        snprintf(out, (size_t)size, "Final round in %d", seconds);
    else
        snprintf(out, (size_t)size, "%s in %d", HeatWord(r.next), seconds);
}

void EventLine(cUIState* state)
{
    static char kTrackEvent[] = "track_event";
    cUIThing* t = state->mpScreen ? cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(kTrackEvent)) : 0;
    const int loc = cBENewRaceInterface_newRace.iLocationIdx, ev = cBENewRaceInterface_newRace.cGameEvent;
    char line[80];
    snprintf(line, sizeof line, "%s - %s", loc >= 0 && loc <= 16 ? cBELibrary_locationDB[loc].locationName : "",
             PcHubCtmEventName(loc, ev));
    if (t)
        ((cUIText*)t)->setAsciiString(line);
}

int NoScreen()
{
    return PcNetIsServer() || getenv("SSX3_DEDICATED") != 0;
}

} // namespace

extern "C" void PcCtmStandFrame(struct cGame* game, int leftMs)
{
    if (NoScreen() || !game || !game->UI)
        return;
    const int left = (leftMs + 999) / 1000;
    if (!sOpen && !sFill) {
        cUIStateStack& stack = game->UI->mStateStack;
        static char kFinish[] = "finishov";
        if (cUIState* fin = (cUIState*)stack.findState(GetHashValue32(kFinish))) {
            fin->mAttrBits.mMode = cUIState::kLOSEFOCUS;    // the finish's panel goes (as pc/net/match.cpp's)
            fin->mAttrBits.mPendingDelete = 1;
            fin->mAttrBits.mEnabled = 1;
        }
        if (!BuildHeat())
            return;
        NextText(left, sHeat.menu, sizeof sHeat.menu);
        sLeft = left;
        sFill = 1;                                          // (before the push: its screen's hook reads it)
        cOVStateManager_triggerOverlay(kHeatStandings);
        cUIState* top = (cUIState*)stack.getTopState();
        if (!top || ((const cOVState*)top)->mOVID != kHeatStandings) {
            HostLog("ctm", "co-op: the heat's standings: not opened (the top state is not the overlay)");
            return;                                         // (sFill stays: not tried again this heat)
        }
        sOpen = top;
    }
    if (!sOpen)
        return;
    if (left != sLeft && sOpen->mpScreen) {
        char text[32];
        sLeft = left;
        NextText(left, text, sizeof text);
        PcTableHeatMenu(sOpen, text);
    }
    cUIEngine_update(game->UI);                             // the overlay's entrance and pulses (no tick runs)
    PcTableFrame((cUIState*)game->UI->mStateStack.getCurrentState());
}

extern "C" void PcCtmStandClose(struct cGame* game)
{
    if (sOpen && game && game->UI) {
        // its entrance ended first: a state still entering stays the current one under the next heat's pre-event
        // overlay, which then never opens (pc/net/match.cpp StandingsSettle, round DT2)
        int n = 0;
        while (sOpen->mAttrBits.mMode < cUIState::kUPDATE && n++ < kSettle)
            cUIEngine_update(game->UI);
        sOpen->mAttrBits.mMode = cUIState::kLOSEFOCUS;
        sOpen->mAttrBits.mPendingDelete = 1;
        sOpen->mAttrBits.mEnabled = 1;
        cUIEngine_update(game->UI);
        PcTableFrame(0);
        HostLog("ctm", "co-op: the heat's standings closed (%d more UI updates): the next heat starts", n);
    }
    sOpen = 0;
    sFill = 0;
}

extern "C" int PcCtmStandScreen(struct cUIState* state)
{
    if (!sFill || !state)
        return 0;
    EventLine(state);
    PcTableHeatFill(state, &sHeat);
    return 1;
}

extern "C" int PcCtmStandFocus(struct cUIState* state)
{
    PcCtmCoopResult r;
    if (!sFill || !state)
        return 0;
    PcUiSoundOnce(kPcUiPanel, 0x50000000 | (PcCtmEventCoopResult(&r) ? r.run : 0), sHeat.title);
    return 1;
}

extern "C" void PcCtmStandKeepEnd(void)
{
    PcCtmCoopResult r;
    if (sEnd.valid || !PcCtmEventCoopResult(&r) || !r.last || !r.over || r.kind == kPcCtmCoopResultRun || !PcTeams())
        return;
    memset(&sEnd, 0, sizeof sEnd);
    sEnd.r = r;
    PcTable& t = sEnd.t;
    const int trick = r.kind == kPcCtmCoopResultFreestyle, byPlace = PcTeams()->scoring == kPcTeamScorePlaces;
    const int time = r.kind == kPcCtmCoopResultRace || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE;
    snprintf(t.title, sizeof t.title, "Final Results");
    snprintf(t.head[0], sizeof t.head[0], "%s", time ? "Time" : "Score");
    if (!trick && OwnSize() > 1)
        snprintf(t.head[1], sizeof t.head[1], "%s", byPlace ? "Points" : "Duo");
    if (!(trick ? TrickRows(&t, 1, sEnd.teamPlace, sEnd.teamRow, &sEnd.points)
                : RiderRows(&t, 1, sEnd.teamPlace, sEnd.teamRow, &sEnd.points)))
        return;
    if (r.kind == kPcCtmCoopResultDuel) {
        char name[24];
        PcTeamsRiderName(r.duo == 2 ? 1 : 0, name, sizeof name);
        if (r.duo == View() + 1)
            snprintf(t.help, sizeof t.help, "You won!");
        else
            snprintf(t.help, sizeof t.help, "%s won.", name);
    } else {
        const int medal = r.medal[View()];
        snprintf(t.help, sizeof t.help, "%s", medal == 0 ? "Your duo won! Platinum." : r.duoMedal == 0 ? "Your duo won!"
                 : r.duoMedal == 1 ? "Your duo won silver." : r.duoMedal == 2 ? "Your duo won bronze."
                 : "Your duo didn't win a medal.");
    }
    snprintf(t.menu, sizeof t.menu, "Continue");
    sEnd.valid = 1;
}

extern "C" int PcCtmStandFinal(struct cUIState* state)
{
    if (!sEnd.valid || !state || !state->mpScreen)
        return 0;
    const PcTeamTable* teams = PcTeams();
    EventLine(state);
    PcTableFinalFill(state, &sEnd.t);
    PcUiSoundOnce(kPcUiSilent, 0x51000000, sEnd.t.title);  // (its focus plays the panel's sound: the game's)
    int row[3] = {-1, -1, -1};
    const int kind = sEnd.r.kind;
    const int medals = kind == kPcCtmCoopResultRival ? 1 : kind == kPcCtmCoopResultDuel ? 2 : 3;
    for (int i = 0; teams && i < teams->teams; i++) {
        const int p = sEnd.teamPlace[i];
        if (p < 1 || p > medals)
            continue;
        if (i == 0 && kind == kPcCtmCoopResultRace && sEnd.r.duoMedal > 2)
            continue;                                       // (third without a rider in the first three: no medal)
        row[p - 1] = sEnd.teamRow[i];
    }
    for (int m = 0; m < 3; m++)
        PcTableMedal(state, m, row[m]);
    static char kGold[] = "gold", kPlatinum[] = "platinum";
    const int own = PcTeamOf(View());
    cUIThing* gold = cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(kGold));
    if (gold && own >= 0 && row[0] == sEnd.teamRow[own] && sEnd.r.medal[View()] == 0)
        cUIIcon_setTextureByHashValue(gold, GetHashValue32(kPlatinum));
    PcTableFrame(state);
    return 1;
}

extern "C" void PcCtmStandFinishCard(struct cUIState* top)
{
    static char kPoints[] = "pointstotal", kPlace1[] = "place1";
    if (!sEnd.valid || !top || top == sCard || !top->mpScreen || sEnd.r.kind == kPcCtmCoopResultDuel)
        return;
    cUIThing* points = cUIScreen_getObjectByHashName(top->mpScreen, GetHashValue32(kPoints));
    if (!points || !cUIScreen_getObjectByHashName(top->mpScreen, GetHashValue32(kPlace1)))
        return;
    sCard = top;
    char name[16];
    for (int i = 1; i <= 6; i++) {                          // the duo's place, as its medal's: not the rider's own
        snprintf(name, sizeof name, "place%d", i);
        if (cUIThing* t = cUIScreen_getObjectByHashName(top->mpScreen, GetHashValue32(name)))
            t->setVisible(i == sEnd.teamPlace[0]);
    }
    char text[32];
    snprintf(text, sizeof text, "%d points", sEnd.points);
    ((cUIText*)points)->setAsciiString(text);
    HostLog("ctm", "co-op: the place card: the duo %d, %s", sEnd.teamPlace[0], text);
}

extern "C" void PcCtmStandReset(void)
{
    memset(&sEnd, 0, sizeof sEnd);
    sOpen = 0;
    sFill = 0;
    sCard = 0;
}
