// pc/net/teams.cpp: the teams of an event (round DUOUI; pc/net/teams.h). Host build only.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintcharacter.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "race.h"
#include "teams.h"

namespace {

PcTeamTable sTable;                 ///< the event's teams (sOn), a setting: never simulation state
int sOn;

/** One's own team, then the others in the table's order (told apart by every common kind of colour blindness for the
 *  first three: round DUOPIX's check; none of the others near one's own blue). */
const unsigned char kColour[kPcTeams][3] = {
    {84, 172, 255},     // blue
    {255, 150, 0},      // orange
    {255, 60, 170},     // magenta
    {245, 230, 60},     // yellow
    {80, 224, 16},      // green
    {200, 200, 200},    // grey
};

/** Character @p c's short name (from 10: a cheat character's). */
void CharacterName(int c, char* out, int size)
{
    cBECharacterInterface* names = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    const char* n = c < 0 || !names ? 0 : c < 10 ? names->getShortNameByCharacter(c, 0)
                                                 : names->getShortNameByCharacter(0, c);
    snprintf(out, (size_t)size, "%s", n && n[0] ? n : "CPU");
}

} // namespace

extern "C" void PcTeamsSet(const struct PcTeamTable* t)
{
    sOn = t && t->teams > 0 && t->teams <= kPcTeams;
    if (!sOn)
        return;
    sTable = *t;
    char line[200];
    int n = 0;
    line[0] = 0;
    for (int i = 0; i < t->teams && n < (int)sizeof line - 40; i++) {
        n += snprintf(line + n, sizeof line - (size_t)n, "%s", i ? " | " : "");
        for (int k = 0; k < t->team[i].riders && n < (int)sizeof line - 40; k++) {
            const PcTeamRider& r = t->team[i].rider[k];
            n += snprintf(line + n, sizeof line - (size_t)n, r.rider >= 0 ? "%srider %d" : "%scharacter %d",
                          k ? ", " : "", r.rider >= 0 ? r.rider : r.character);
        }
    }
    HostLog("teams", "%d team(s), %s: %s", t->teams, t->scoring == kPcTeamScoreSum ? "points added"
            : t->scoring == kPcTeamScorePlaces ? "place points" : "not scored", line);
}

extern "C" const struct PcTeamTable* PcTeams(void)
{
    return sOn ? &sTable : 0;
}

extern "C" int PcTeamOf(int rider)
{
    for (int t = 0; sOn && rider >= 0 && t < sTable.teams; t++)
        for (int k = 0; k < sTable.team[t].riders; k++)
            if (sTable.team[t].rider[k].rider == rider)
                return t;
    return -1;
}

extern "C" int PcTeamsSame(int a, int b)
{
    const int t = PcTeamOf(a);
    return t >= 0 && t == PcTeamOf(b);
}

extern "C" int PcTeamsPlaceScore(const int place[kPcTeamRiders], int pts[kPcTeams], int teamPlace[kPcTeams])
{
    if (!sOn || sTable.scoring != kPcTeamScorePlaces)
        return 0;
    int best[kPcTeams];
    for (int t = 0; t < sTable.teams; t++) {
        pts[t] = 0;
        best[t] = 99;
        for (int k = 0; k < sTable.team[t].riders; k++) {
            const int r = sTable.team[t].rider[k].rider;
            const int p = r >= 0 && r < kPcTeamRiders ? place[r] : -1;
            if (p < 0)
                continue;
            pts[t] += p < kPcTeamRiders ? sTable.placePoints[p] : 0;
            best[t] = p < best[t] ? p : best[t];
        }
    }
    for (int t = 0; t < sTable.teams; t++) {
        teamPlace[t] = 1;
        for (int o = 0; o < sTable.teams; o++)
            teamPlace[t] += o != t && (pts[o] > pts[t] || (pts[o] == pts[t] && best[o] < best[t]));
    }
    return sTable.teams;
}

extern "C" unsigned int PcTeamsSum(int team, const unsigned int points[kPcTeamRiders], const int* in)
{
    unsigned int sum = 0;
    if (!sOn || team < 0 || team >= sTable.teams)
        return 0;
    for (int k = 0; k < sTable.team[team].riders; k++) {
        const int r = sTable.team[team].rider[k].rider;
        if (r >= 0 && r < kPcTeamRiders && (!in || in[r]))
            sum += points[r];
    }
    return sum;
}

extern "C" void PcTeamsColour(int team, int viewer, unsigned char rgb[3])
{
    const int own = PcTeamOf(viewer);
    const int i = team == own ? 0 : own < 0 || team < own ? team + 1 : team;    // (the others keep the table's order)
    memcpy(rgb, kColour[i < 0 ? 0 : i % kPcTeams], 3);
}

extern "C" void PcTeamsLight(unsigned char rgb[3])
{
    for (int i = 0; i < 3; i++)
        rgb[i] = (unsigned char)(rgb[i] + (255 - rgb[i]) * 65 / 100);
}

extern "C" void PcTeamsRiderName(int rider, char* out, int size)
{
    PcRaceDesc d;
    const int humans = PcRaceGetDesc(&d) ? d.humans : 0;    // (a race's humans are its first riders)
    if (rider >= 0 && rider < humans) {
        if (!PcRaceSlotName(rider, out, size) || !out[0])
            snprintf(out, (size_t)size, "P%d", rider + 1);
        return;
    }
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    int c = -1;
    if (gm && rider >= 0 && rider < 10)                     // the line-up's: a cheat character rides on another's record
        c = gm->iCheatCharacters[rider] >= 10 ? gm->iCheatCharacters[rider] : gm->iCharacters[rider];
    CharacterName(c, out, size);
}

extern "C" void PcTeamsMemberName(int team, int k, char* out, int size)
{
    out[0] = 0;
    if (!sOn || team < 0 || team >= sTable.teams || k < 0 || k >= sTable.team[team].riders)
        return;
    const PcTeamRider& r = sTable.team[team].rider[k];
    if (r.rider >= 0)
        PcTeamsRiderName(r.rider, out, size);
    else
        CharacterName(r.character, out, size);
}

extern "C" void PcTeamsLabel(int team, int viewer, char* out, int size)
{
    out[0] = 0;
    if (!sOn || team < 0 || team >= sTable.teams)
        return;
    const int n = sTable.team[team].riders;
    char a[24], b[24];
    if (n > 1 && team == PcTeamOf(viewer)) {
        snprintf(out, (size_t)size, "%s", n == 2 ? "Your duo" : "Your team");
        return;
    }
    PcTeamsMemberName(team, 0, a, sizeof a);
    PcTeamsMemberName(team, 1, b, sizeof b);
    if (n == 2)
        snprintf(out, (size_t)size, "%s & %s", a, b);
    else if (n > 2)
        snprintf(out, (size_t)size, "%s + %d", a, n - 1);
    else
        snprintf(out, (size_t)size, "%s", a);
}
