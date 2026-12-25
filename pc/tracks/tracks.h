// pc/tracks: imported tracks (docs/tracks/PLAN.md). Rounds T0a (the development track selector), T0b (the virtual
// location 22, results kept out of the retail save), T0b2 (collect pools, the menus that leave the world) and T0c
// (the world cache's pools). Host build only.
#ifndef PC_TRACKS_TRACKS_H
#define PC_TRACKS_TRACKS_H
#ifdef __cplusplus
extern "C" {
#endif

struct cGame;

/** The virtual location: EA's debug slot, filled by pc/tracks while an imported track is selected (PLAN.md 2.3). */
enum { kPcTracksLocation = 22 };

/** What pc/tracks writes into location 22 for one track (PLAN.md 2.3: the record, the map row, the mode map entry). */
typedef struct PcTrackLocation {
    char engine[16];        /**< the engine name: bigfileName, the world big (1-15 of [A-Za-z0-9_]) */
    char file[16];          /**< fileName: the event data's name (scripts, filter table, avalanche, cameras); the
                                 engine name, or a retail location's name as a diagnostic (SSX3_DEV_TRACK_FILE) */
    char title[32];         /**< locationName (the loading hints, the pause screen) */
    char shortName[16];     /**< shortName */
    int peak;               /**< segmentID: 0-2 (the IRR bank, ambience, the default sky) */
    int type;               /**< 0 track, 1 hub */
    int scriptID;           /**< the scripts' location id (-1: none, as the debug track) */
    int difficulty;         /**< 0-2 */
    int mode;               /**< eSectionManMode: 1 free ride, 2 race, 3 slopestyle, ... */
    int numSections;        /**< course sections, 1-6 */
    int sections[6];        /**< their BE section ids, bound by name to the world's sections (49: "dbg") */
    int sky;                /**< a SKY-type BE id (44-48) whose name the world's sky section carries; -1: none */
    int transport;          /**< the transport section (43), or -1 */
} PcTrackLocation;

/**
 * The file overlay has listed the disc and its mounts (host/plat/overlay.c, at boot): pc/tracks may now check that
 * mounted worlds exist (SSX3_DEV_TRACK, pc/tracks/devtrack.cpp).
 */
void PcTracksOnFileList(void);

/**
 * Fills location 22 from @p t (saving its retail record, map row and mode entry) and points the race
 * (cBENewRaceInterface_newRace, cBELibrary_raceDB) at it when it is at @p hostLocation. @return 1, or 0 (nothing done)
 */
int PcTracksEnter(const PcTrackLocation* t, int hostLocation);

/** Restores location 22 and the race's location, if a track holds it. */
void PcTracksLeave(void);

/** 1 while a track holds location 22. */
int PcTracksActive(void);
/** Tricky's AI path rules (round R4, pc/tracks/aipath.cpp): whether the picked world takes its reset placement and its
 * path switch (the rules word), and the reset leads dropped when the race's behaviours are (PcTracksRaceClear). */
int PcTracksResetAhead(void);
int PcTracksResetOwnPath(void);
int PcTracksResetMoving(void);
/** Round TS: Tricky's start lanes (the rules word's kRuleStartCentred): rider i of n on the type-1 start point
 * i + (6 - n) / 2. Hook freeroam_spawn (pc/net/freeride.cpp) calls it first. @return 1 when *start was replaced */
struct cRider;
struct tPathStartpoint;
int PcTracksStartLane(struct cRider* rider, struct tPathStartpoint** start);
/** Round BC1: the type-1 start point of rider @p idx in a 1v1 on the picked world: Tricky's centred lane (2 or 3) on a
 *  world with that rule (PcTracksStartLane's), else @p idx itself: the two spots a backcountry course's gate has. */
int PcTracksPairLane(int idx);
int PcTracksPathWeights(void);
/** Round TF2: 1 while the input bot holds the jump for a jump zone of rider @p r's AI path (an imported track only). */
int PcTracksBotJump(struct cRider* r);
void PcTracksResetClear(void);
/** Tricky's catch-up (round R4C, pc/tracks/catchup.cpp): whether the picked world takes it (the rules word), its
 * course values (the behaviour member's version 13), the rivals and thresholds every 6th tick (tick_input) and
 * dropped when the race's behaviours are (PcTracksRaceClear). */
int PcTracksCatchup(void);
float PcTracksCatchupEarly(void);
float PcTracksCatchupOffset(void);
struct cAI;
void PcTracksCatchupTick(struct cAI* ai);
void PcTracksCatchupClear(void);

/** The chase camera through a snap box (round T5F14, pc/tracks/tubecam.cpp; presentation only): race.cpp's Forces
 * reports a snap's move (first runs only) and the ticks a tube force holds a rider; hook tick_end ends the held riders'
 * jump swoops (PcTracksCameraTick); hooks game_render_views / game_render_top draw the eye's catch-up after a snap
 * (PcTracksCameraRender, PcTracksCameraRestore); PcTracksRaceClear drops both. */
void PcTracksTubeCamSnap(int rider, float dz);
void PcTracksTubeCamHold(int rider);
void PcTracksTubeCamClear(void);
void PcTracksCameraTick(struct cGame* game);
void PcTracksCameraRender(struct cGame* game);
void PcTracksCameraRestore(void);

/** The event's own location while a track holds location 22 (the host event it was entered from), else -1. */
int PcTracksHostLocation(void);

struct cSSXAudio;
/** Round MI5 (pc/tracks/music.cpp): world @p world's music markers, from the packs' song folders (MARKERS.INF). */
void PcTracksMusicLoad(const char* world);
/** Round MI5: no music markers (the track left). */
void PcTracksMusicClear(void);
/**
 * Round MI5: the music markers against the focus rider, each audio update in game (hook music_ramp); @p pack 1 when the
 * song playing is a pack's.
 */
void PcTracksMusicTick(struct cSSXAudio* audio, int pack);
/**
 * Round MI5: the passes a lap course is ridden (1 on other courses) and, in @p lapLength, its lap's length (cm): the
 * distance left carries the laps still to ride (hook track_path_dist).
 */
int PcTracksLapPasses(float* lapLength);

/** The dev selector at the game module's start (hook game_start): enters location 22 for the host event. */
void PcTracksDevGameStart(void);

/**
 * Race logic for imported tracks (pc/tracks/race.cpp, round T3A): world @p world's behaviour member (its reset
 * volumes), read from the big at overlay path @p path once the dev selector picks the world.
 */
void PcTracksRaceLoad(const char* world, const char* path);

/** Leaving the track: no reset volumes until the next world is picked (PcTracksLeave). */
void PcTracksRaceClear(void);

/**
 * SSX 2000's effect nodes (pc/tracks/machines.cpp, round OM5; OG.md 34, COMPILER.md 60): Megaplex's conveyors.
 * PcTracksMachinesLoad: the behaviour member's version-27 trailer at @p p (@p len bytes), its Boosts' forces below
 * @p nForces and its toggle groups below @p nGroups; @return @p len, or 0 (it does not read); PcTracksMachinesClear:
 * none (a world picked or left). Each AI tick (PcTracksTickInput): PcTracksMachinesBegin (the state of tick @p tick:
 * a restart's is the start state), PcTracksMachinesGroup from a toggle group's start (its ops),
 * PcTracksMachinesTick after the toggles (the nodes' updates), PcTracksMachinesForceOn / PcTracksMachinesTouched in
 * the forces (a force whose Boost node is not there or paused pushes no one; a touch keeps it), and
 * PcTracksMachinesForcesDone after them (a Boost out of time that no rider touched dies).
 */
unsigned int PcTracksMachinesLoad(const unsigned char* p, unsigned int len, int nForces, unsigned int nGroups);
void PcTracksMachinesClear(void);
struct cGame;
void PcTracksMachinesBegin(struct cGame* game, int tick);
void PcTracksMachinesGroup(struct cGame* game, unsigned int group);
void PcTracksMachinesTick(struct cGame* game);
int PcTracksMachinesForceOn(int force);
void PcTracksMachinesTouched(int force);
void PcTracksMachinesForcesDone(struct cGame* game);
/** race.cpp's, for machines.cpp: toggle group @p group's triggers armed again; a compiled world script run on an
 *  instance; SSX 2000's wait countdown (DelayTicks). */
void PcTracksRaceArm(unsigned int group);
void PcTracksRaceScript(struct cGame* game, unsigned int script, unsigned int handle);
int PcTracksDelayTicks(float seconds);

/**
 * Tricky's Cracked panes (pc/tracks/hits.cpp, round R2B; COMPILER.md 17, TRICKY.md 20): the behaviour member's
 * version-5 entries. PcTracksHitsAdd: a pane by its drawn instance's handle, the handle of the instance that takes its
 * hits (its collision carrier), its cover's (the solid instance over it whose landings reach it; 0xFFFFFFFF none) and
 * its strength (km/h of impact); PcTracksHitsClear: none (a world picked or left);
 * PcTracksHitsMax: how many it keeps; PcTracksHitsTick (hook tick_input, through PcTracksTickInput): this AI tick's
 * state from the last one's (cooldowns), as a rollback re-simulation needs.
 */
void PcTracksHitsAdd(unsigned int drawn, unsigned int hit, unsigned int cover, float strength);
void PcTracksHitsClear(void);
int PcTracksHitsMax(void);
struct cAI;
void PcTracksHitsTick(struct cAI* ai);

/**
 * Tricky's course sounds (pc/tracks/sounds.cpp, round R2C; docs/tracks/TRICKY.md 22). PcTracksSoundsLoad: world
 * @p world's .snd / .bnk members from the big at @p path (from PcTracksRaceLoad); PcTracksSoundsClear: none (the bank
 * detached); PcTracksSoundsTick (hook tick_end): the delayed script sounds; PcTracksSoundsHits (hook
 * track_object_hits, from hits.cpp): the hit sounds of rider @p r's @p n object hits.
 */
void PcTracksSoundsLoad(const char* world, const char* path);
void PcTracksSoundsClear(void);
/** The game module's teardown (hook game_purge): the voices stopped, the banks detached (sounds.cpp). */
void PcTracksSoundsPurge(void);
void PcTracksSoundsTick(struct cGame* game);
struct tIntersectInfo;
void PcTracksSoundsHits(struct cRider* r, struct tIntersectInfo* hits, int n);
/**
 * Tricky's boost volumes' hit sounds (sounds.cpp, round MX2; TRICKY.md 46.1): PcTracksSoundsForceHits: how many (the
 * .snd's version 4; 0 none); PcTracksSoundsForceIndex: hit @p i's force (its index in the behaviour member);
 * PcTracksSoundsForce (from race.cpp): hit @p i's volume reaches rider @p r, which plays it by the object hits' rule.
 */
int PcTracksSoundsForceHits(void);
int PcTracksSoundsForceIndex(int i);
void PcTracksSoundsForce(struct cRider* r, int i);

/**
 * The crowd system's current cheer on view @p view (sounds.cpp, round R2I): 0 none, intensity + 1 a trick or
 * anticipation cheer, ~intensity a fall's; the crowds' reaction (crowds.cpp).
 */
int PcTracksSoundsCheer(int view);

/**
 * A box row's sound (round T7T; particles.cpp's version-5 member): the course bank's @p patch now at world place
 * @p at (cm), the way a script's world sound plays (positional, the world falloff and play history); sounds.cpp.
 */
void PcTracksSoundsAt(int patch, const float at[3]);

/** Member @p want of the BIGF big at overlay path @p path: its offset and size; 0 when absent (sounds.cpp). */
int PcTracksBigMember(const char* path, const char* want, unsigned int* off, unsigned int* len);

/**
 * Tricky's crowds (pc/tracks/crowds.cpp, round R2D; docs/tracks/TRICKY.md 22.6). PcTracksCrowdsLoad: world
 * @p world's .crw member (from PcTracksSoundsLoad); PcTracksCrowdsClear: none; PcTracksCrowdsTick (from
 * PcTracksSoundsTick, presented ticks only): the cells' animation; PcTracksCrowdMaterial (the renderer's RenderModel):
 * the material block a crowd instance is drawn with.
 */
void PcTracksCrowdsLoad(const char* world, const char* path);
void PcTracksCrowdsClear(void);
void PcTracksCrowdsTick(struct cGame* game);
/**
 * SSX (2000)'s crowd stands and leader-following car (pc/tracks/ogcrowds.cpp, rounds OM3, OM4; docs/tracks/OG.md 32,
 * 33). PcTracksOgCrowdsLoad: world @p world's .ogc member (from PcTracksSoundsLoad); PcTracksOgCrowdsClear: none;
 * PcTracksOgCrowdsTick (from PcTracksSoundsTick, presented ticks only): the entries' step, the car's distance and
 * cycles. The draw is hook track_models_render.
 */
void PcTracksOgCrowdsLoad(const char* world, const char* path);
void PcTracksOgCrowdsClear(void);
void PcTracksOgCrowdsTick(struct cGame* game);
const struct tMaterialBlockRecord* PcTracksCrowdMaterial(const struct tInstanceRecord* inst,
                                                         const struct tMaterialBlockRecord* material);
/**
 * How the renderer (RenderModel) draws an imported track's sorted translucent pieces (pc/tracks/look.cpp, round
 * T5F13; setting track_translucency): while an imported track holds location 22, @p aref receives the alpha a pixel
 * must pass to write depth and @p keep 1 when a failing pixel is not drawn at all (AFAIL KEEP; 0: drawn without
 * depth). Any thread. @return 1, or 0 (no imported track: SSX 3's 0x40000 state, nothing written)
 */
int PcTracksTranslucentState(int* aref, int* keep);
/**
 * Tricky's particle emitters (pc/tracks/particles.cpp, round R2F; docs/tracks/TRICKY.md 24). PcTracksParticlesLoad:
 * world @p world's .ptc member (from PcTracksSoundsLoad); PcTracksParticlesClear: none; PcTracksParticlesTick (from
 * PcTracksSoundsTick, presented ticks only): the delayed fires, the emitters' steps; PcTracksParticlesScript (the
 * world-sound hook): a script's PlayAudio fire, nonzero when @p sound was one; PcTracksParticlesFire: instance
 * @p handle's rows of @p event (PCTRACKS_PARTICLE_PICKUP: a gem taken, pc/tracks/race.cpp); PcTracksParticlesHits
 * (hook track_object_hits): a rider's object hits. Presentation only.
 */
enum { PCTRACKS_PARTICLE_PICKUP = 1 };
void PcTracksParticlesLoad(const char* world, const char* path);
void PcTracksParticlesClear(void);
void PcTracksParticlesTick(struct cGame* game);
int PcTracksParticlesScript(struct tInstanceRecord* inst, int sound);
void PcTracksParticlesFire(unsigned int handle, int event);
void PcTracksParticlesHits(struct cRider* r, struct tIntersectInfo* hits, int n);

/**
 * Tricky's waving flags and jumbotron screens (pc/tracks/screens.cpp, round R2H; docs/tracks/TRICKY.md 26).
 * PcTracksScreensLoad: world @p world's .scn member (from PcTracksSoundsLoad); PcTracksScreensClear: none;
 * PcTracksScreensTick (from PcTracksSoundsTick, presented ticks only): the flags' waves, the video's frame. The
 * renderer's RenderModel draws a flag's grid (PcTracksFlagMesh) and a screen's video (PcTracksMovieMaterial).
 * Presentation only.
 */
void PcTracksScreensLoad(const char* world, const char* path);
void PcTracksScreensClear(void);
void PcTracksScreensTick(struct cGame* game);

/**
 * Tricky's per-light lens effect (pc/tracks/lens.cpp, round R2K; docs/tracks/TRICKY.md 38). PcTracksLensLoad: world
 * @p world's .lfx member (from PcTracksSoundsLoad); PcTracksLensClear: none. Hook track_lens_render (cGame::render,
 * per view) draws it. Presentation only.
 */
void PcTracksLensLoad(const char* world, const char* path);
void PcTracksLensClear(void);

/**
 * The sky (pc/tracks/sky.cpp, round R4): world @p world's sky member (the source game's frame clear colour), read from
 * the big at overlay path @p path once the dev selector picks the world; hook track_clear_colour applies it.
 */
void PcTracksSkyLoad(const char* world, const char* path);
/**
 * The sun (pc/tracks/sun.cpp, round SUN; docs/tracks/SUN.md): world @p world's sun setting (its JSON's "sun", else the
 * built-in table, else SSX 3's defaults), picked from PcTracksSkyLoad; hook track_sun writes it into the sun record.
 * PcTracksSunCommand: the console's `sun`.
 */
void PcTracksSunLoad(const char* world);
void PcTracksSunCommand(int argc, char** argv);

/**
 * Hook tick_input, each AI tick before cAI::update (pc/hooks.cpp, first): the development autopilot offline
 * (SSX3_TRACK_AUTOPILOT=1) and the reset volumes (a rider inside one resets: cRider::checkForReset, eAR_Scripted).
 */
void PcTracksTickInput(struct cGame* game);

/**
 * Round AP1: the development autopilot's pad for an online client (pc/net/netgame.cpp, at the frame's top where it
 * samples a device pad; once a tick): the input bot's values for slot @p slot's rider while the race is live, so the
 * client sends them and its tick, the server and the log's re-run ride them. Offline the autopilot writes the device
 * pad at tick_input instead (PcTracksTickInput); with a session it writes nothing there.
 * @return 1 when the autopilot holds the pad (@p v: its 24 values), 0 when it is off (a release build ignores
 *         SSX3_TRACK_AUTOPILOT) or lets go (the rider finished, the race over, a replay)
 */
int PcTracksAutopilotPad(struct cGame* game, int slot, float* v);

/**
 * Rider @p rider was put somewhere new by a host-side respawn (pc/net/freeride.cpp's next run from the gate): the
 * forces' state of that rider ends (its ZBoost catches, a LapBoost lift and exit, a RandomBoost draw), as a reset
 * ends it (round MX; TRICKY.md 45.2). Simulation state: called at a tick's end on every machine.
 */
void PcTracksRiderPlaced(int rider);

/**
 * Race statistics (pc/tracks/stats.cpp; test switches SSX3_TRACK_RACE_STATS=1 and SSX3_TRACK_AI_DIFFICULTY=0..2):
 * the difficulty override at each game load (hook game_start), the per-tick counters (hook tick_input, first) and the
 * race's summaries.
 */
void PcTracksStatsGameStart(void);
void PcTracksStatsTick(struct cGame* game);

/** The retail save writes hook track_save guards (its first argument, a literal at each site in src/). */
enum {
    kPcTrackSaveBests = 0,      /**< be/beintscore.cpp cBEScoreInterface::processRiderBest: the rider bests */
    kPcTrackSaveScores = 1,     /**< processEventRiderStats: the top-5 tables, the score stats */
    kPcTrackSaveRanking = 2,    /**< processRiderRanking: medals, rewards */
    kPcTrackSaveVisited = 3,    /**< main/gamestate.cpp cGFTrackStartState::loseFocus: the visited bit */
    kPcTrackSaveCollect = 4,    /**< wscript/wscriptman.cpp cCollectPool::collect: a collect pool's bit (mCollectibles
                                     [location + pool], past the 23 entries for location 22 and pool ids above 0) */
    kPcTrackSaveSites = 5
};

/**
 * The world cache's pools (pc/tracks/pools.cpp): at boot, before any world loads, the host's block counts go into
 * cWorldMemoryMan_m_BlockMemType (D14).
 */
void PcTracksPoolsInit(void);

/** Clears the pools' counters (hook game_start: a new game module, a new world). */
void PcTracksPoolsReset(void);

/** Logs the pools' counters, if a track held location 22 or SSX3_WORLD_POOLS=1 (hook fe_start; at exit). */
void PcTracksPoolsReport(void);

/** A retail save write (@p site, kPcTrackSave*) was skipped for the track in location 22 (counted; logged once). */
void PcTracksNoteSkippedSave(int site);

/* Free Ride as a standalone single event (round FR1; pc/tracks/freeride.cpp, docs/tracks/FREERIDE.md). */
/** 1 while the race is a standalone free ride: kGAMEMODE_FREERIDE off the career's path, from a Track Packs pick. */
int PcFreeRideStandalone(void);
/**
 * At cGameModeMan::raceFinish (hook track_finish): in a standalone free ride, rider @p rider's points become its final
 * score (cGameModeMan::uiFinalScores, and @p score) and its place the first; the run's time is kept for the results.
 * @return 1 when it did, else 0 (@p score untouched)
 */
int PcFreeRideFinish(int rider, unsigned int* score);
/**
 * Each AI tick (hook tick_input): while a Track Packs pick is in play (any mode), logs the music state when it changes
 * (the log only: round FR1's music check compares a race's and a free ride's).
 */
void PcFreeRideTick(struct cGame* game);

/* Freestyle (Tricky's Showoff) as a standalone single event (round T5F; pc/tracks/freestyle.cpp, FREESTYLE.md). */
/** 1 while the race is a standalone Freestyle: kGAMEMODE_SLOPESTYLE off the career's path, from a Track Packs pick. */
int PcFreestyleStandalone(void);
/** 1 while the race is a Track Packs Freestyle run as SSX 3's Happiness Jam (a course with no Showoff clock). */
int PcFreestyleJam(void);
/** Showoff's clock of the picked world (its behaviour member, version 6): 1/100 s; 0 none (pc/tracks/race.cpp). */
int PcTracksShowoffClock(void);
/**
 * Round BC1: the clock of game event @p gameEvent (eBEGameEvent) on the picked world, 1/100 s; 0 none. Slopestyle: the
 * world's own Showoff clock. The backcountry's trick event and Big Air: SSX 3's own, from its simDB (getTimeLimit's
 * table), whose three backcountry rows (locations 14-16) all hold 300 s and whose three Big Air rows (8-10) all 60 s:
 * neither source game runs those events, so neither has a clock for them (pc/tracks/freestyle.cpp).
 */
int PcTracksEventClock(int gameEvent);
/**
 * Showoff's medals of the picked world (its behaviour member, version 7; round T5F4): @p least gets the least score
 * of gold, silver and bronze (Tricky's points). @return 1, or 0 when the world has none (0 0 0)
 */
int PcTracksShowoffMedals(unsigned int least[3]);
/** Each AI tick (hook tick_input): the log only, a standalone Freestyle's time limit changes (its checkpoints). */
void PcFreestyleTick(struct cGame* game);
/**
 * The replay frames' time limits (round T5F5; hooks replay_frame_save / replay_frame_restore, from
 * pc/net/race.cpp): in a standalone Freestyle the limit is kept with each replay frame saved and put back with it.
 */
void PcFreestyleFrameSave(const void* frame);
void PcFreestyleFrameRestore(const void* frame);

#ifdef __cplusplus
}
#endif
#endif /* PC_TRACKS_TRACKS_H */
