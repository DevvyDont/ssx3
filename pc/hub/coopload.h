// pc/hub/coopload.h: online Conquer the Mountain in co-op: the one loading screen between two parts of a session (round
// COOPLOAD, 2026-12-30; docs/online/CTM3_TECH.md 11). Host build only.
//
// A part's end takes the game through five modules (the way back's two load screens, the front end with the career page
// while the next part's server answers, the pre-game screen, the game load screen). Each had a picture of its own or
// none; in co-op this screen is drawn over all of them, from the first black frame to the next ride: the next part's
// name and place as soon as this game knows them, both riders with their attributes and a load bar each, and whom the
// load waits for. Presentation only: nothing here reaches a race. Solo careers and other online events never have it.
#ifndef PC_HUB_COOPLOAD_H
#define PC_HUB_COOPLOAD_H

struct cUIEngine;

/** What pc/hub/hubload.cpp knows of the next part's load (its two riders' slots). */
struct PcCoopLoadNow {
    int local;                  ///< this player's slot (0, 1)
    int percent;                ///< this game's own load, 0 .. 100
    int state[2];               ///< each slot's load: 0 .. 100, kPcHubLoad* (hubui.h); the local slot's is `percent`
    int deadlineMs;             ///< the server's deadline runs: the late rider starts on AUTO then (-1: none)
    bool syncing;               ///< every rider is loaded: the start's time is set
    int catchUp;                ///< the part runs already: 0 .. 99 its catch-up, -1 not known yet, -2 not one
};

/** A frame of the next part's load (hubload.cpp, in its own pc/ui frame). */
void PcCoopLoadGame(const PcCoopLoadNow& now);
/** The ride shows: the screen has gone. */
void PcCoopLoadDone(void);
/** 1 while the screen is up from an earlier module (its picture goes on: no fade in). */
int PcCoopLoadOn(void);

/** The way back (hubreturn.cpp's hooks): 1 when this screen takes the ended part's results screen's place. */
int PcCoopLoadLeaving(void);
/** A frame of it, a pc/ui frame of its own (@p frontEnd: the front end loads behind it). @return 1 drawn */
int PcCoopLoadFrame(bool frontEnd);
/** The front end came back without the career page (hub_return): the screen ends. */
void PcCoopLoadDrop(const char* why);

/** The career page's frame (its update): @p loading: it waits for a co-op part. */
void PcCoopLoadPage(bool loading);
/** ... in its pc/ui frame, last: the screen coming over the page, or going. */
void PcCoopLoadOver(void);

#endif /* PC_HUB_COOPLOAD_H */
