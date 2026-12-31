// pc/net/teams.h: the teams of an event (round DUOUI, 2026-12-29; docs/online/CTM3_TECH.md 11). Host build only.
//
// One table, given with the event by whoever starts it (pc/ctm/event.cpp gives a co-op career's): any number of teams up
// to kPcTeams, one to six riders each, and how the event scores them. The rules, the HUD, the nametags and the standings
// all read it, so none of them has its own idea of who rides with whom. It is a setting of the event, the same on every
// machine and never changed while it runs: not simulation state (the scores it is applied to are). Without a table
// (every event but those that give one) each function here says so and nothing changes.
#ifndef PC_NET_TEAMS_H
#define PC_NET_TEAMS_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcTeams = 6,                   ///< the most teams
    kPcTeamRiders = 6               ///< the most riders of a race, and of a team
};

/** How an event scores its teams. */
enum PcTeamScoring {
    kPcTeamScoreNone = 0,           ///< not at all (a free ride: who belongs together, nothing more)
    kPcTeamScoreSum = 1,            ///< its riders' points added
    kPcTeamScorePlaces = 2          ///< the points of its riders' places (PcTeamTable::placePoints) added
};

/** A team's rider. */
struct PcTeamRider {
    int rider;                      ///< its race rider (cAI::Riders index), -1: on the score sheet only, not on the course
    int character;                  ///< a rider on the sheet: its character (0-9, a cheat character's own id from 10)
};

struct PcTeam {
    int riders;
    struct PcTeamRider rider[kPcTeamRiders];
};

struct PcTeamTable {
    int teams;
    int scoring;                    ///< PcTeamScoring
    int placePoints[kPcTeamRiders]; ///< kPcTeamScorePlaces: the points of the 1st, 2nd, ... place
    struct PcTeam team[kPcTeams];
};

/** Gives the event its teams (@p t copied; null: none, as before every other race). */
void PcTeamsSet(const struct PcTeamTable* t);
/** The event's teams, or null. They stay after its end (the results read them) until the next race's. */
const struct PcTeamTable* PcTeams(void);
/** The team of race rider @p rider, -1: none. */
int PcTeamOf(int rider);
/** 1 when race riders @p a and @p b ride for one team. */
int PcTeamsSame(int a, int b);

/**
 * The teams' points (@p pts) and places (@p teamPlace, from 1) from each race rider's place @p place (0-based) by the
 * table's place points. Teams with as many points: the one with the better single place is ahead. Pure.
 * @return the teams scored (0: no table, or not scored by places)
 */
int PcTeamsPlaceScore(const int place[kPcTeamRiders], int pts[kPcTeams], int teamPlace[kPcTeams]);
/** Team @p team's points of @p points (one per race rider) added, those of riders with @p in 0 left out (null: all). */
unsigned int PcTeamsSum(int team, const unsigned int points[kPcTeamRiders], const int* in);

/**
 * Team @p team's colour on the screen of race rider @p viewer (0..255 red, green, blue): one's own team blue, the
 * others orange, magenta, ... in the table's order. Always beside a text (a colour alone tells some players nothing).
 */
void PcTeamsColour(int team, int viewer, unsigned char rgb[3]);
/** Colour @p rgb lighter, for a text over the world (it reads on sky, snow and shadow; the tables keep their own). */
void PcTeamsLight(unsigned char rgb[3]);
/** Race rider @p rider's name: its player's, or its character's (a cheat character's own). */
void PcTeamsRiderName(int rider, char* out, int size);
/** The name of team @p team's rider @p k (one on the sheet: its character's). */
void PcTeamsMemberName(int team, int k, char* out, int size);
/** Team @p team's name on @p viewer's screen: one's own "Your duo" ("Your team"), another its riders' names
 *  ("Mac & Griff"; more than two: "Mac + 2"); a team of one its rider's name. */
void PcTeamsLabel(int team, int viewer, char* out, int size);

#ifdef __cplusplus
}
#endif
#endif // PC_NET_TEAMS_H
