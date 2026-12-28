// pc/net/race.h: a race started from a descriptor, the same on every machine from its load barrier on (online N1,
// docs/online/RACE.md, DESIGN.md §4.4, §5, §6 changes 11-13). Host build only.
//
// The flow (one machine; the net session, round N1B, drives it, or SSX3_RACE at boot):
//   PcRaceLoad(desc, slot)  the debug front end's next frame writes the descriptor into the back end and loads the
//                           race with no front end; the race seeds its random streams from the descriptor;
//   PcRaceAtBarrier() == 1  the load barrier: the race is loaded and has entered its pre-race (PreEvent) and the game
//                           holds every frame there (no simulation) until
//   PcRaceStart()           leaves the barrier: tick 0 of the shared numbering (PcRaceTick) is the next simulated tick;
//                           with desc.intro 1 the intro ends at once (no tick runs in it), the countdown follows;
//   PcRaceSetInput(...)     every human slot's pad, tick by tick (the local slot's own samples are taken from the pad
//                           at each tick and can be read back with PcRaceGetInput);
//   PcRaceFinished() == 1   the race is over: the game flow has left the finish line (Finishline, where every human's
//                           input is neutral, as the 2003 game's stopSyncInput) for the results.
#ifndef PC_NET_RACE_H
#define PC_NET_RACE_H

#include "freeride.h"
#include "match.h"
#include "../ctm/ctm.h"
#include "../ctm/event.h"
#include "../ctm/world.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcRaceSlots = 6,           ///< riders in a race (cAI::Riders)
    kPcPadValues = 24,          ///< values of a pad sample (cInputPad::Buttons, cInputSync_PadSample)
    kPcRaceDescVersion = 1,     ///< the descriptor format's version
    kPcRaceTextMax = 4096,      ///< PcRaceFormat's longest text, the NUL included (every field at its widest; round
                                ///< N8: the looks too, 6 x 64 ids of 5 digits)
    kPcRaceLookItems = 64,      ///< round N8: a look's most bolts (pc/hub/hub.h kPcHubLookItems)
    kPcRaceUberGrabs = 6,       ///< round DS: the grabs with uber tricks (L2, L1, R1, R2, L2 + L1, R1 + R2)
};

/** One tick of one pad: the 24 values cInputPad::update takes (host/plat/input.c StateToValues' order). */
typedef struct PcPadSample {
    float v[kPcPadValues];
} PcPadSample;

/** Round DR2: the finish clock's numbers, in its line's order (PcRaceDesc::finishClock; pc/net/leaver.cpp). */
enum PcFinishClockNumber {
    kPcFinishPercent,           ///< the riders still out have this % of the winner's time after the winner's finish ...
    kPcFinishLeast,             ///< ... and at least this many seconds (a very short course)
    kPcFinishCountdown,         ///< seconds: the countdown the stopwatch turns into, the last ones of that time ...
    kPcFinishStill,             ///< ... or, seconds without input or without progress, from when no rider out is riding
    kPcFinishStep,              ///< metres down the course that count as progress
    kPcFinishRaceEnd,           ///< seconds after GO a Race ends at the latest
    kPcFinishClockNumbers
};

/** One rider slot of a race (the back end's cBEPlayerDB record for it). */
typedef struct PcRaceSlot {
    int controller;             ///< cBEPlayerDB::iControllerID: the pad of a human (>= 0), -1 for a computer rider
    int character;              ///< cCharacterID (eBECharacterID)
    int cheatCharacter;         ///< cCheatCharacterID (-1 none)
    int controlMap;             ///< cControlMap: the shipped input map (whitelisted by the server)
    int flags;                  ///< the record's flag byte (bit 0 human id, 1 dual shock, 2 mission man, 3 help done)
    int camera;                 ///< iCamera
    int aux;                    ///< unk_018
    char name[12];              ///< strUserName (not NUL-terminated when 12 long)
} PcRaceSlot;

/**
 * Round TN: the race's imported track (location 22; pc/net/track.h). Text: "track <pack> <engine> <mode> <hash>", e.g.
 * "track tricky TRK_GARI race 3f...": the pack's id and the engine name as the track's JSON gives them, the world it
 * rides (race, freestyle or freeride: <engine>_R, _S or _F) and its content hash (64 hex digits, PcNetTrackHash).
 */
typedef struct PcRaceTrack {
    int on;                     ///< 1: the race rides an imported track (its location is 22)
    char pack[8];               ///< "tricky", "ssx" or "custom" (the JSON's "pack")
    char engine[16];            ///< the JSON's "engine": its worlds are <engine>_F, _R, _S (1-11 of A-Z 0-9 _)
    int mode;                   ///< the world it rides: pc/tracks/packs.h kPcModeRace, kPcModeFreestyle or
                                ///< kPcModeFreeRide
    unsigned char hash[32];     ///< its content hash (BLAKE2b-256)
} PcRaceTrack;

/** A race: what every machine loads (the back end's race and rider records), its seed and its pre-race. */
typedef struct PcRaceDesc {
    int version;                ///< kPcRaceDescVersion
    int location;               ///< cBERaceDB::iLocationIdx (eBELocationID: 0 ARA1 Snow Jam .. 22 debug)
    int gamePath;               ///< cGamePath (0 world circuit, 1 quick play, 2 multiplayer)
    int gameMode;               ///< cGameMode (eBEGameMode: 0 race ...)
    int gameEvent;              ///< cGameEvent
    int difficulty;             ///< cDifficultyLevel
    int raceTime;               ///< iRaceTime
    int bamLocation;            ///< cBENewRaceInterface_bIsBamLocation
    int humans;                 ///< iNumberHumans: slots 0 .. humans - 1
    int mission;                ///< iNumberMissionRiders
    int ai;                     ///< iNumberAI
    int riders;                 ///< iNumberRiders
    int playerGate[kPcRaceSlots];   ///< cBERaceDB::playerID (the gate of each player)
    int gatePlayer[kPcRaceSlots];   ///< cBERaceDB::riderID
    unsigned int seed;          ///< the race seed: the game's, the AI's and the per-rider random streams
    int intro;                  ///< 1: the pre-race intro is skipped at the release (online); 0: it plays (tests)
    int riderStreams;           ///< 1: per-rider AIrand streams (DESIGN §4.4); 0: the one shared stream
    int statsMax;               ///< 1: every rider at its character's maximum attributes (round N3F, HUB.md
                                ///< section 13; the default); 0: the boot profiles' own (online career, later)
    PcRaceSlot slot[kPcRaceSlots];
    /**
     * Round N8: each slot's look, the bolts its rider shows (bolt id + 1, 0-terminated, at most kPcRaceLookItems), as
     * the hub's lobby showed them (pc/hub/hub.h PcHubLook::items); all 0: the boot profile's gear (the AI riders, and
     * descriptors without "look" lines). Text: "look <slot> <id> <id> ..." (the bolt ids themselves).
     */
    unsigned short look[kPcRaceSlots][kPcRaceLookItems];
    /**
     * Round DS: each human slot's uber tricks, the second-tier variant of each grab with ubers (kPcRaceUberGrabs, in
     * the order of PcRaceUberGrab), as the player's own career holds them (the uber-trick store's choice: the second
     * byte of the grab's entry in cBEBAGTInterface_stagedTricks, which cBEBAGTInterface::chooseUberVar reads from uber
     * level 5); all 0: the character's defaults (the boot profiles'), on every machine. Text: "ubers <slot> <v> x 6".
     */
    unsigned char ubers[kPcRaceSlots][kPcRaceUberGrabs];
    PcFreeRideDesc fr;          ///< round OF1: the multi-rider free ride's settings (pc/net/freeride.h; off: all 0)
    int format;                 ///< round OM1a: the trick events' format (pc/net/format.h PcRaceFormat; text: "format
                                ///< showoff"; 0: none, the event's own rules)
    PcMatchDesc match;          ///< round OL1a: a private lobby's match rules (pc/net/match.h: heats, heat_score,
                                ///< race_score, contact, host; absent: one heat, the format's contact)
    PcRaceTrack track;          ///< round TN: the imported track of a race at location 22 (off: all 0)
    int dropIn;                 ///< round HB (fork issue #82, an experiment): 1: a backcountry Race's 3-2-1 runs
                                ///< during the helicopter's drop and the riders drop in at its end (pc/net/dropin.cpp;
                                ///< text "dropin 1", written only when on); 0: the gate's start (the default). Round
                                ///< HB4: 2: also every later heat of the Race (held in the air through the gate's
                                ///< 3-2-1) and a Marathon run's start ("dropin 2"; a build before HB4 refuses it).
                                ///< Round DT: 3: also the backcountry's trick event (Jam, Showoff), every heat
                                ///< ("dropin 3"; a build before DT refuses it)
    int minHumans;              ///< round R2 (RANKED.md 3.6): a ranked match's fewest players at the go (text
                                ///< "min_humans N", 1 .. humans, written only when set; a build before R2 refuses
                                ///< it): fewer connected then, the race server logs each missing slot as a no-show and
                                ///< calls the race off (pc/net/session.cpp); 0: none (every unranked race)
    int sitStart;               ///< round GS1b: 1: the starts of round GS1 (pc/sitstart.cpp: every Free Ride sits until
                                ///< its player pushes up; Tricky's Untracked and Trick Tutorial and SSX (2000)'s
                                ///< Untracked sit through a countdown, held through the get-up, pushed off at GO).
                                ///< Round GS1c: 2: the same, but the countdown's riders are pushed off at their get-up's
                                ///< halfway (as Free Ride's get-up pushes), roll on, and take their controls at GO.
                                ///< Text "sit_start N", written only when on: the machine making the descriptor adds
                                ///< it (PcRaceSitStartEnv; a build before GS1b refuses it, one before GS1c refuses 2);
                                ///< 0 (absent: a log made before): the old starts, so each log re-runs the race it
                                ///< recorded
    int leavers;                ///< round DR1: 1: the event doesn't wait for a rider whose player is gone (pc/net/
                                ///< leaver.cpp). Text "leavers 1", written only when on: the race server adds it, as
                                ///< sit_start (PcRaceLeaversEnv; a build before DR1 refuses it); 0 (absent: a log made
                                ///< before): the event waits for the bot, so each log re-runs the race it recorded
    int resetLoops;             ///< round DR1: 1: on an imported course a reset that leads back to itself lands ahead
                                ///< (pc/tracks/aipath.cpp). Text "reset_loops 1", added and refused as leavers; 0
                                ///< (absent: a log made before): every reset in place
    int finishClock[kPcFinishClockNumbers];     ///< round DR2: the finish clock (PcFinishClockNumber): the time the
                                ///< riders still out have once one is home (pc/net/leaver.cpp). Text "finish_clock
                                ///< 75 60 30 15 10 903", written only when on, added and refused as leavers; all 0
                                ///< (absent: a log made before): no clock
    PcCtmDesc ctm;             ///< round K1: an online career segment (pc/ctm/ctm.h: "career 1", "career_rec", written
                                ///< only when on; a build before K1 refuses them); off: all 0
} PcRaceDesc;

/**
 * Fills @p d from the race the back end holds now (cBENewRaceInterface's newRace and tempPlayers, which the load
 * reads: the offline selection), with seed 1, intro 1, per-rider streams on and maxed stats. For tests:
 * SSX3_RACE_DUMP=file writes the descriptor of every race the game loads.
 * @return 1
 */
int PcRaceDescribe(PcRaceDesc* d);

/**
 * Parses the text form of a descriptor (RACE.md "The descriptor"). Unknown keys fail. Round N3J: a line
 * "name <slot> <text>" gives that slot's player name as text (the rest of the line, at most 12 characters; play.sh's
 * ssx3_online.bat writes them), over the slot line's hex name field.
 * @param text  the descriptor file's contents
 * @param d     receives the race
 * @param err   receives the first error (may be null)
 * @return 1 on success, 0 on an error
 */
int PcRaceParse(const char* text, PcRaceDesc* d, char* err, int errSize);

/** Writes @p d's text form into @p buf. @return the length it needs (as snprintf). */
int PcRaceFormat(const PcRaceDesc* d, char* buf, int size);

/** Round DS: the kGrabDB index of uber grab @p g (0 .. kPcRaceUberGrabs - 1: L2, L1, R1, R2, L2 + L1, R1 + R2). */
int PcRaceUberGrab(int g);

/**
 * Round DS: the player's own uber tricks for @p character (the second-tier variants, PcRaceDesc::ubers' form), as
 * this machine's career holds them (profile 0's staged trick record; the player's own copy while a descriptor race
 * runs on the race's): what the hub is told, so every machine of an online race rides the player's choice.
 * @return 1, or 0 (@p out all 0) for a character out of range or a record with an invalid variant
 */
int PcRaceOwnUbers(int character, unsigned char out[kPcRaceUberGrabs]);

/**
 * Asks for the race @p d with the human of slot @p localSlot on this machine (-1: none, the server). The debug front
 * end's next frame starts the load (the race loads with no front end); PcRaceAtBarrier() then reports the load
 * barrier. The load runs on the game's own threads, so the call never blocks: a session polls PcRaceAtBarrier.
 * @return 1 when accepted, 0 when a race is already loading or running, or the descriptor is invalid
 */
int PcRaceLoad(const PcRaceDesc* d, int localSlot);

/**
 * Abandons the running race (online N1C, a client's resync after a desync): its next frame goes back to the front end,
 * where PcRaceLoad loads it again. Round N10: a race still loading is left at its barrier (the load runs to its end
 * first). Nothing happens without a race loading or running.
 */
void PcRaceAbort(void);

/**
 * Round N10, a test fault (SESSION.md section 25): SSX3_NET_SERVER_CRASH=load|end|T makes the race's server (with
 * SSX3_DEDICATED) crash, as a fault would, at point @p point: "load" (its barrier, with a player connected and
 * loading), "end" (the race's end, before the standings: the players are in their results) or "tick" at race tick
 * @p tick = T. A write to address 8: the platform's crash report (and on Windows its minidump), then the exit.
 */
void PcRaceCrashTest(const char* point, int tick);

/** Round N3E: leaves the running race for the menus at once (the online pause menu's Quit; @p why for the log). */
void PcRaceLeave(const char* why);

/**
 * Round OF2 (pc/net/freeride.cpp): a session with no finish line is over on this machine (a free ride's timer or every
 * rider's finish): the race ends as a finished one does (a dedicated server, or SSX3_RACE_EXIT, exits; else the
 * results' time-out, then the menus).
 */
void PcRaceSessionOver(const char* why);

/** 1 while the race waits at its load barrier (loaded, in its pre-race, not simulating), else 0. */
int PcRaceAtBarrier(void);

/**
 * The races SSX3_RACE boots wait at their barrier for PcRaceStart (the net session's go) instead of leaving it at
 * once; call before the first front-end frame (a static constructor). PcRaceLoad's races always wait.
 */
void PcRaceManualStart(void);

/** Leaves the load barrier: the next simulated tick is PcRaceTick 0. A call before the barrier takes effect at it. */
void PcRaceStart(void);

/** The local human's slot (0 .. kPcRaceSlots - 1), -1 for none (the server), or -1 with no descriptor race. */
int PcRaceLocalSlot(void);

/**
 * Round SV1 (docs/online/SPECTATORS.md): after PcRaceLoad, the race is a live spectator's: the local slot is only
 * presented (the camera, the HUD and the sounds start on it; its inputs come from the server's frames, as every
 * slot's), no rider is this machine's own: no rumble (the pad is routed nowhere), no own row in the results. Kept to
 * the next load.
 * @param on 1: a spectator
 */
void PcRaceSetSpectator(int on);
/** Round SV1: 1 when this machine's race is a live spectator's (PcRaceSetSpectator), else 0. */
int PcRaceSpectator(void);
/**
 * Round RM1 (pc/net/spectate.cpp): the pad's rumble follows the rider shown: @p slot's port (a human watched), -1 none
 * (a computer watched: no pad), -2 the local rider's again. A live spectator's pad never rumbles (unchanged).
 */
void PcRaceRouteRumble(int slot);
/** Round SV1: the slot this machine rides: PcRaceLocalSlot, but -1 for a live spectator (its slot only presented). */
int PcRaceOwnSlot(void);

/**
 * The shared race tick: the tick being simulated (inside the simulation of a tick) or the last one simulated, counted
 * from the barrier (0: the first tick after PcRaceStart); -1 before it. It follows the game's own clocks (cAI::AITick
 * and its reset at the countdown), so a re-simulated tick has the same number as its first run.
 */
int PcRaceTick(void);

/** 1 from PcRaceLoad until the next race's load, else 0 (no descriptor race: the game is offline, classic). */
int PcRaceActive(void);

/**
 * Round MU: 1 while a descriptor race (or a match's next heat) has not reached its countdown: its load, its opening
 * (the pre-race), the barrier; else 0.
 */
int PcRaceBeforeCountdown(void);

/**
 * 1 once the race is over: its game flow reached the finish line (Finishline: the finish tick is simulated; from there
 * every human's input is neutral, so no pad picks a menu choice) and has left it (the results), else 0. The game then
 * shows its results (round N3D: PostEvent's, the network game's one choice; SSX3_RACE_RESULTS seconds at most, default
 * 30, 0 none) and goes back to the menus (Multi Play's own flow would restart the race at the gate); PcRaceLoad can ask
 * for the next race from there. (SSX3_DEDICATED or SSX3_RACE_EXIT: the process exits at the race's end instead.)
 */
int PcRaceFinished(void);

/**
 * Round N5: 1 once the game flow has reached the finish line (Finishline: the local rider has finished, the results
 * gate has let the flow in, and the rollback ring ends there), until the next race's load; else 0.
 */
int PcRaceAtFinishLine(void);

/**
 * Sets slot @p slot's pad for race tick @p tick (a remote human's confirmed or predicted input; N1B fills it from
 * the server's frames). A tick with no sample repeats the slot's newest earlier one (the prediction).
 */
void PcRaceSetInput(int slot, int tick, const PcPadSample* s);

/**
 * Reads slot @p slot's pad of race tick @p tick as the simulation used it (the local slot's own samples, to send).
 * @return 1 when the tick is known (within the last 256 ticks), else 0
 */
int PcRaceGetInput(int slot, int tick, PcPadSample* s);

/**
 * Round K11: slot @p slot's pad of race tick @p tick as the simulation feeds it (its own sample, the file's, else the
 * prediction: the newest earlier one), into @p s. Simulation state may be decided from it (a re-run reads the same).
 * @return 1, or 0 for a bad slot or tick
 */
int PcRaceSampleAt(int slot, int tick, PcPadSample* s);

/**
 * The AI tick (cAI::AITick before the tick's update) race tick @p raceTick ran at, the countdown's reset of the AI tick
 * taken into account; -1 for a tick not simulated yet (or before the barrier).
 */
int PcRaceAiTick(int raceTick);

/**
 * Sets a function the race calls once per game frame while a descriptor race is active: at cGame::update's entry
 * (also while held at the load barrier) and, with game null, at every debug front-end frame (with or without a race
 * asked for: a client waits there for its descriptor). For the net session's poll
 * (the barrier's ready / start). @param fn the function, or null
 */
void PcRaceSetFrameHook(void (*fn)(struct cGame* game));

/**
 * From the frame hook, during a race: this frame's update is skipped whole (no tick, no ring point, no game-flow step),
 * as at the load barrier; its picture is drawn from the state as it is (online N1F: a client waiting for the server
 * keeps drawing, with its notice, instead of freezing inside the hook). Counted on the race's cost line.
 */
void PcRaceSkipFrame(void);

/**
 * Round N3H: slot @p slot's player name (the descriptor's, NUL-terminated, at most @p size - 1 characters; empty
 * without one). @return 1 for a human slot of the running race, else 0
 */
int PcRaceSlotName(int slot, char* buf, int size);

/**
 * Round UX4 (the online loading screen, pc/hub/hubload.cpp): a copy of the running race's descriptor in @p out (read
 * only; nothing changes). @return 1 from PcRaceLoad until the race is over for this process (PcRaceActive), else 0
 */
int PcRaceGetDesc(PcRaceDesc* out);

/**
 * Round HB (fork issue #82, an experiment; pc/net/dropin.cpp): the drop-in start. PcRaceDropInEnv: SSX3_NET_DROPIN=1
 * (the machine making the descriptor adds "dropin 1": an offline run's, a race server's; round HB4: 2, "dropin 2").
 * PcRaceDropInWanted: the loaded race asks for it and can have it (its descriptor's dropin, a Race on the backcountry,
 * 14-16, with the helicopter's opening, its first heat; round HB4: with dropin 2 a Marathon run too).
 * PcRaceDropInBase: the race tick of the barrier's release when this heat starts with the drop-in, else -1.
 * Round HB4: PcRaceDropInLaterWanted: the heat just begun (2 or later) of a Race on the backcountry with dropin 2;
 * PcRaceDropInLater: this heat is such a later heat's drop-in (from its restart: no helicopter, the riders held in the
 * air until the gate's opening, the barrier's release + kPcDropInCountdown, as in the first heat).
 * Round DT: "dropin 3" gives the backcountry's trick event (the Backcountry Jam and Showoff: path 2, mode 6, event 5 on
 * 14-16) the drop-in too, every heat; PcRaceDropInTrick: the loaded race is that event with "dropin 3" (any heat).
 */
enum { kPcDropInCountdown = 180 };      ///< the drop-in's GO, race ticks after the barrier's release (3 s)
int PcRaceDropInEnv(void);
int PcRaceDropInWanted(void);
int PcRaceDropInLaterWanted(void);
int PcRaceDropInBase(void);
int PcRaceDropInLater(void);
int PcRaceDropInTrick(void);
/** pc/net/dropin.cpp's part: the barrier, each tick's countdown and hold, each frame's beeps, the digits, the held
 * frames' render, a reset. */
int PcNetDropInBarrier(struct cGame* game);
void PcNetDropInTick(struct cGame* game, int tick);
void PcNetDropInTickEnd(struct cGame* game);
void PcNetDropInFrame(struct cGame* game, int tick);
void PcNetDropInDraw(struct cGame* game);
void PcNetDropInRenderViews(struct cGame* game);
void PcNetDropInRenderTop(struct cGame* game);
void PcNetDropInReset(void);

/**
 * Round GS1b (docs/port/RIDER.md "The sit-down start"): the sit-down start rides on the descriptor, so a log re-runs
 * the start it recorded. PcRaceSitStartEnv: the sit_start a descriptor made on this machine without one gets (the
 * race server's text, which its clients and its input log take: netgame.cpp ReadDescriptor; an SSX3_RACE run's load):
 * kPcSitStartVersion, or 0 for a kept log's re-run (SSX3_NET_REPLAY: the log's own descriptor decides) and with
 * SSX3_SIT_START=0, 1 with SSX3_SIT_START=1 (test switches; 1: round GS1's held get-up). PcRaceSitStartAppend: adds
 * that line to descriptor text @p text (room for @p size bytes) when it has no sit_start line; @return 1 when added,
 * 0 when not wanted, -1 with no room. PcRaceSitStart: the loaded race's sit_start (0: the old starts; 1: round GS1's,
 * the countdown's riders held through the get-up; 2: round GS1c's, pushed off at its halfway), 0 with no descriptor
 * race.
 */
enum { kPcSitStartVersion = 2 };
int PcRaceSitStartEnv(void);
int PcRaceSitStartAppend(char* text, int size);
int PcRaceSitStart(void);

/**
 * Round DR1 (pc/net/leaver.cpp): the descriptor's "leavers 1", as sit_start above: PcRaceLeaversEnv: 1, or 0 for a kept
 * log's re-run and with SSX3_LEAVERS=0 (a test switch); PcRaceLeaversAppend adds the line to a descriptor text without
 * one (never a Free Ride's or an online career's). PcRaceRollLeavers: the rule's word in the rollback set (the race's
 * page); PcRaceLeaversClear: a load or a heat's (re)start.
 */
int PcRaceLeaversEnv(void);
int PcRaceLeaversAppend(char* text, int size);
int* PcRaceRollLeavers(void);
void PcRaceLeaversClear(void);
/** Round DR1 (pc/tracks/aipath.cpp): "reset_loops 1" the same way, on a race with a "track" line (SSX3_RESET_LOOPS=0:
 *  a test switch). PcRaceResetLoops: whether the rule is on: the loaded race's, and always with no descriptor race. */
int PcRaceResetLoopsEnv(void);
int PcRaceResetLoopsAppend(char* text, int size);
int PcRaceResetLoops(void);
/**
 * Round DR2 (pc/net/leaver.cpp): "finish_clock P L C I D M" the same way (SSX3_FINISH_CLOCK=0: off; =P:L:C:I:D:M: other
 * numbers, tests), on a Race or a Marathon Race that is not a Free Ride's or an online career's. PcRaceFinishClockEnv:
 * the numbers into @p c, 1 when wanted. PcRaceRollFinishClock: the clock's state in the rollback set (the race's page;
 * PcRaceLeaversClear clears it). Times are ticks of the race's clock (cAI::EventTimerTick).
 */
typedef struct PcFinishClock {
    int zero;                   ///< when the riders still out run out of time (0: nobody is home; -1: they have)
    int stillZero;              ///< the same while nobody out is riding (0: somebody is)
    int left;                   ///< the countdown's ticks left while it shows, else 0
    int inputAt[kPcRaceSlots];  ///< by the slot: its pad's last tick off neutral
    int movedAt[kPcRaceSlots];  ///< and its rider's last tick with progress down the course
    float mark[kPcRaceSlots];   ///< the distance to the finish that progress counts from
} PcFinishClock;
int PcRaceFinishClockEnv(int* c);
int PcRaceFinishClockAppend(char* text, int size);
PcFinishClock* PcRaceRollFinishClock(void);
/** Round DR2: rider @p rider's own result as the event's handler stored it at its finish: a time (1/60 s), or points
 *  in a trick event (@p points); @p dnf its did-not-finish. @return 0 with no such rider or no race */
int PcRaceRiderResult(int rider, unsigned int* value, int* points, int* dnf);
/** Round DR2: whether rider @p rider is a computer in the loaded online Race (not a career's). */
int PcRaceHasComputer(int rider);

/** Round N3H: the number of the race loaded last (1 for the process's first; a reload keeps it), 0 before any. */
int PcRaceNumber(void);

/** Round LS: one rider's result at the race's end (PcRaceLastResults; the return screen's card). */
typedef struct PcRaceResultRow {
    int rider;          ///< the rider: its descriptor slot
    int place;          ///< 1-6, as the results screen ranks it
    int score;          ///< races: the time in 1/60 s; trick events: points; over heats: the match's total
    int dnf;            ///< did not finish (over heats: finished no heat)
    int autoRode;       ///< the server's bot rode it (AUTO)
    int character;      ///< the character ridden (-1: not known)
    char guest[16];     ///< round K15: a computer rider that is a cheat character (a career's): its name ("Marty",
                        ///< `character` is the one it is built on), else ""
    int cheat;          ///< round K16: its cheat character's id (PcUiFace's), else 0
} PcRaceResultRow;

/**
 * Round AF (fork issue #25; hook net_event_finish, after the event's handler stored rider @p rider's result): an online
 * Race's places once every human has crossed: a rider who never crossed the finish line is placed after every rider
 * who did (its estimate when that is later than every crossing, else a did-not-finish). Nothing outside a descriptor
 * race's Race (cGMMPRaceHandler), nor when the game's places already hold.
 */
void PcRaceEventFinish(int rider);

/**
 * Round AF (a test fault, fork issue #25): SSX3_RACE_MISS_TEST=R makes race rider R (cRider::mAIIndex) of a descriptor
 * race miss the finish line: its track path's finish event does not count (hook freeroam_finish), so it rides on past
 * the line and the game estimates its time at the race's end. It changes the simulation: set it on every machine.
 * @return 1 when rider @p rider's finish line does not count
 */
int PcRaceMissTest(int rider);

/**
 * Round LS (the online return screen, pc/hub/hubreturn.cpp): the standings of the race that ended last on this machine
 * (simulation state at its end, read when the race's standings are logged; a match's are its totals), by rider.
 * @param race   out: its PcRaceNumber
 * @param local  out: the local human's slot in it (-1: none, the server)
 * @param desc   out: its descriptor
 * @return the rows (0: no race has ended yet)
 */
int PcRaceLastResults(PcRaceResultRow* rows, int maxRows, int* race, int* local, PcRaceDesc* desc);

/**
 * Round PO (the podium online, pc/net/podium.cpp): the running race's standings now, by rider, as the race's end logs
 * them (PcRaceLastResults' rows: the game's tables, a format's result, a match's totals; simulation state).
 * @return the rows (0 outside a descriptor race)
 */
int PcRaceStandingsNow(PcRaceResultRow* rows, int maxRows);

/** pc/hooks.cpp's tick_input, before the rollback's: every human slot's pad from the race's input timeline. */
struct cGame;
void PcRaceTickInput(struct cGame* game);

/** pc/hooks.cpp's tick_end: the tick's cost (from cGame::update's entry), for the server's p99. */
void PcRaceTickEnd(struct cGame* game);

/**
 * Round N3G: pc/hooks.cpp's tick_end, first (re-simulated ticks too): puts back this machine's device pads
 * (cSSXApp::InputPads) that PcRaceTickInput rebuilt as a slot's pad for the tick, so the menus (the online pause, the
 * results) read the device's own presses and repeats, not a fresh press every frame.
 */
void PcRaceTickPadsBack(void);

/**
 * Round RP1: pc/hooks.cpp's tick_end, after the state hashes (and rollback.cpp's update_end): a results tick's tables
 * (round G2's race profiles and attributes) give way to the player's own, the race's set keeping the tick's changes.
 */
void PcRaceTickTablesOut(void);

/**
 * Round CF: rollback.cpp's update_end (cGame::update's end), first runs: a leave asked inside the frame (the results'
 * choice, the online pause menu's Quit, the host's end, a free ride's end) is made now, between the game's frames.
 * @param game the game module
 */
void PcRaceFrameEnd(struct cGame* game);

/**
 * The per-rider stream state the rollback must restore with the game (pc/net/rollback.cpp's set): one page-aligned
 * block. @param lo receives its first byte's address, @p hi the address after its last.
 */
void PcRaceRollRange(unsigned int* lo, unsigned int* hi);

/** Round N4: the bytes PcRaceSnapGet needs (every human slot's rebuilt pad of one tick). */
enum { kPcRaceSnapBytes = 4096 };

/**
 * Round N4 (pc/net/rollback.cpp's snapshots): the pads PcRaceTickInput rebuilt for race tick @p tick, every human
 * slot's (the next tick's pads build on them), into @p buf (@p size: kPcRaceSnapBytes).
 * The race tick's numbering then (the countdown's AI tick reset seen or not) goes with them.
 * @return 1, or 0 when the ring no longer holds them
 */
int PcRaceSnapGet(int tick, void* buf, int size);

/**
 * Round N4: a snapshot of the state after race tick @p tick was put back: its pads (@p buf, PcRaceSnapGet's) are the
 * previous tick's again for the next tick, PcRaceTick() is @p tick until that tick runs, and the race tick's
 * numbering and whether the game flow had reached the finish line are the snapshot's again.
 */
void PcRaceSnapPut(int tick, const void* buf, int size);

/**
 * Round N6: the hash of the race tables every descriptor race starts from (the boot's character profiles, less each
 * record's pointer, and My Rules), copied before a save's load (SESSION.md section 21). Two machines whose hashes
 * differ would race different AI riders: the server refuses the connect (kNetRejectTables). Copies the tables first
 * when nothing has yet (@p where names the moment in the log).
 */
unsigned int PcRaceTablesHash(const char* where);
/** Round K5 (a test): FNV-1a of every table a race pins and puts back, as they are now (pc/net/race.cpp). */
unsigned int PcRaceOwnTablesHashNow(void);
/** Round LODGE1: profile @p p's attributes and uber tricks as its records have them now (a running race's). */
void PcRaceProfileTables(int p);
/** The seven attributes (0-55 each) the race reads for profile @p p's character @p c, now (cBEStatInterface). */
void PcRaceAttributes(int p, int c, int out[7]);

#ifdef __cplusplus
}
#endif

#endif // PC_NET_RACE_H
