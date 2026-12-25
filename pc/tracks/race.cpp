// pc/tracks/race.cpp: race logic for imported tracks that SSX 3 has no native form for (track import round T3A;
// docs/tracks/COMPILER.md 8, PLAN.md 4.3 and 4.5). Host build only.
//
// 1. Reset volumes. A compiled world may carry a behaviour member, data/worlds/<world>.beh (tools/tracks/compile.py),
//    next to its .sdb / .ssb. It lists oriented boxes: a rider whose position is inside one resets, as SSX 3's own
//    reset surfaces do (cRider::checkForReset, here with eAR_Scripted: the scripts' reset kind). Only what has no
//    native form comes here: a reset patch is the patch flag 0x02 (m_sSurfaceFlags, the game's own), but SSX 3's
//    surface table has no reset surface (IsResetSurface is 0 in all its rows) for a collision object to use, and a
//    trigger with no collision (Tricky's ResetZone planes) needs a world script. So Tricky's reset objects (the
//    ResetZones, the rivers, the reset crowd stands: COMPILER.md 8) are volumes.
//    - Version 16 (round T5F15; TRICKY.md 42, COMPILER.md 38): a mesh or box object's volume carries Tricky's own test
//      (TrickyTouches): Tricky's rider body (TrickyBodyOf: its bounding sphere and 18 joint spheres in SSX 3's
//      skeleton) against the object's triangles (one- or two-sided) or box, with the joints Tricky's update of the
//      rider's motion state tests (TrickyJoints: all in the air and on the ground, the back and head on a rail, the
//      wipeout's set). A rider grinding a crowd stand's rail is not reset; a sphere body (the rivers) keeps the
//      position test.
//    - It is part of the simulation. It keeps no state: every AI tick (hook tick_input, before cAI::update, also on
//      a tick rollback re-simulates) it reads the riders' positions and motion states, and a rider already resetting
//      (motion state 3) or past the finish line is left alone. The test is float32 dot products only.
//    - The member is read once, when the dev selector picks the world (PcTracksDevGameStart); a world without one
//      (retail, T0-T2 worlds) has no volumes and the tick does nothing.
// 2. Behaviours (round T5A; COMPILER.md 11, TRICKY.md 13): the member's version 2 adds Tricky's object behaviours.
//    - Forces (the boost nodes): a rider a force acts on gains dir * (target - v . dir) * rate / 60 a tick when that
//      gap is positive (cm/s; Tricky's 60 Hz frame = SSX 3's AI tick, so the rate needs no scaling). Which riders a
//      force acts on is Tricky's test (member version 8, round R2E; TRICKY.md 23): the rider's body box overlaps the
//      object's world box (LapBoost: that alone), and its sphere reaches the object's own box or mesh (Boost, ZBoost,
//      TubeEndBoost). A ZBoost keeps a rider it caught (a bit per rider and ZBoost) until it reaches the target height:
//      it ends a wipeout first, stops the horizontal motion, and within `snap` of the target the rider is moved up to
//      it. The catches and
//      LapBoost's state live in a per-tick ring (LapTick), so a rollback's re-simulation reads its tick's state.
//    - Toggles (the doors): a rider inside a trigger box hides the door and turns its collision off, by clearing the
//      state bits of its instance records (m_iFlags: 3 drawn, 0x20 / 0x40 collides). Those records are the state: they
//      are game memory (the rollback set), and cWorld::resetMap restores them on a restart.
//    - The lap gate: the finish line counts on the last of `passes` passes. A rider's distance left (hooks
//      track_path_init and track_path_dist, in cRider::initPath and cRider_checkTrackPathEvents) carries the laps it
//      has still to ride; the count is recomputed every tick from the lowest distance left so far (MinDistanceLeft, a
//      rider field) and the distance just measured, so the race position, the AI's catch-up and the results'
//      estimates count laps, and the path events (the finish) fire on the last lap only, where the offset is 0.
// 3. Rider rules (round T5B; COMPILER.md 12): the member's version 3 adds a word of the source game's take-off rules.
//    - kRuleNoTakeoffDamping (manifest rider_rules.early_takeoff_damping false): hook takeoff_damping skips
//      cRider::applyJumpPop's early take-off damping (x 0.694 within 0.54 s of a landing), which SSX 3 applies off its
//      superpipes and Tricky never does (RECON_U.md 1.4). The vertical take-off loss is world data instead: the
//      compiler sets SSX 3's own patch flag 0x20 on every patch of such a world.
//    - kRuleResetAhead (manifest rider_rules.reset_in_place false; round R4, TRICKY.md 27): a reset lands ahead along
//      the rider's AI path by its speed x 0.8 s, by Tricky's reset path choice and reset point (pc/tracks/aipath.cpp).
//    - kRulePathWeights (manifest rider_rules.path_scoring false; round R4): the AI path switch scores by distance and
//      the path's weight, Tricky's (pc/tracks/aipath.cpp).
//    - kRulePowerUpTopSpeed (manifest rider_rules.powerup_keeps_top_speed false; round R5, TRICKY.md 28): hook
//      track_powerup_speed: while a speed power-up runs, cRider::updateTerminalVelocity takes a full boost's row.
//    - kRuleCatchup (manifest catch_up; round R4C, TRICKY.md 29): the computers' time warp by Tricky's rivals,
//      thresholds and warp instead of SSX 3's rubber band; version 13 adds the course's two values
//      (pc/tracks/catchup.cpp).
//    - kRuleRailBoardSpheres (manifest rider_rules.rail_body_spheres false; round R4D, TRICKY.md 30): hook
//      track_rail_spheres: cRailslideMotion::resolve tests world objects with the rider's sphere mask 3, the board
//      spheres its terrain test uses, as Tricky's rail step does for both tests (0x10c000), not SSX 3's 22
//      (version 14).
//    - Fixed for the race: the member is read when the world is picked, so prediction and re-simulation agree.
// 4. Start lanes in the air (round T5B): hook track_start, after cRider::initPath put a rider at its start lane
//    (cRider::putAt drops it onto the ground below). A lane of an imported track whose stored start lies more than
//    kAirStart above that ground is put back at its own height (putAt with no drop), as the source game holds its
//    riders at the lanes during the countdown (Tricky's Alaska: the floating gate, RECON_U.md 2.5). The gate holds it
//    there (MS_Static) until it opens; the gate launch then finds no ground and leaves in natural air (cGateControl::
//    doGateLaunch). Placement only: deterministic, at the race's load.
// 5. The development autopilot, SSX3_TRACK_AUTOPILOT=1 (a test switch, not a setting; COMPILER.md 8): the local human's
//    pad comes from pc/net's input bot (PcNetGlueBot: the stick toward the AI path ahead, tuck, a jump when slow) in a
//    descriptor race (SSX3_RACE: the bot's values become the device pad that pc/net/race.cpp samples). Off by default;
//    it never runs in a retail path. It lets go of the pad once the rider has finished, the race is over or a replay
//    plays (round FR1), so a pad script (or no input) drives the results and their replay. Round AP1: online the
//    client's session takes the autopilot's pad at the frame's top, where it samples a device pad
//    (PcTracksAutopilotPad, pc/net/netgame.cpp), so the client sends it, the server logs it and the rider steers; the
//    tick itself then writes nothing. A release build (SSX3_RELEASE_BUILD: --clean, --build-id) ignores the switch,
//    so a player's exe never rides a bot's run onto the boards.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "be/be.h"
#include "be/beintcharacter.h"
#include "be/beinterface.h"
#include "be/beintnewrace.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "input/inputpad.h"
#include "intersect/riderspheretree.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "object/instancenode.h"
#include "object/movenode.h"
#include "object/objnode.h"
#include "object/transformmodifier.h"
#include "path/basepath.h"
#include "path/pathsys.h"
#include "path/trackpath.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldrecords.h"
#include "world/worldcache.h"
#include "world/worldview.h"
#include "wscript/wscriptman.h"
#include "fe/ovstatehud.h"
#include "render/graphicsman.h"
#include "ui/uistate.h"
#include "ui/uithing.h"

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../net/format.h"
#include "../net/freeride.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "sim.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* malloc(unsigned long size);
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v);   // pc/net/netglue.cpp
extern "C" int PcNetSessionOn(void);                                    // pc/net/netgame.cpp (round AP1)
extern "C" void cAirPredictor_startLaunchIntoAir(void* self, void* pos, void* vel, float gravity)
    __asm__("startLaunchIntoAir__13cAirPredictorRC8t4VectorT1f");
int GetHashValue32(const char* s) __asm__("GetHashValue32__FPc");
extern cGraphicsMan* sTrkGrMan __asm__("GrMan");
extern sDrawState sTrkDefaultDrawState __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix sTrkIdentity __asm__("t4mat_Identity");
extern "C" int cRenderToggles_m_DisableHUD;
extern char gPaths[];                       // the race's cPathSys (path/pathsys): its checkpoints
extern "C" void* cPathSys_getStartpoint(void* paths, int type, int index);  // path/pathsys: a start point by type
extern "C" void cRider_flagEventPathCheckpoint(cRider* self, int* checkpoint);  // ai/riderevent
// path/basepath: the distance along @p path nearest @p pos (as aipath.cpp declares it)
extern "C" float cPath_intersectPath1(void* path, void* pos, void* out, void* dist, void* hint, int flat);
extern cWScriptMan* sRaceWScriptMan __asm__("cWScriptMan_TheWScriptMan");   // the class static TheWScriptMan
extern tHUDDef D_004768B0[];    // the HUD's element tables: one view, split screen (cOVStateHUD1P::onRender2D)
extern tHUDDef D_004773F0[];

namespace {

/** An oriented box: centre and three half-extent vectors (cm, world space); a mesh volume's triangles. */
struct ResetVolume {
    float centre[3];
    float axis[3][3];
    float axisLen2[3];      ///< axis[k] . axis[k]: the point is inside when |d . axis[k]| <= this for all k
    unsigned int group;     ///< a reset volume: the toggle group whose opening turns it off (a door's), or kNoGroup
    float reach2;           ///< a mesh volume (version 4): the squared reach of its triangles; 0: the box alone
    int tri0, ntri;         ///< a mesh volume: its triangles in sTri
    int test;               ///< version 16: kTestPosition, or Tricky's kTestSphereBox / kTestSphereMesh (the box above
                            ///< is then the object's world box, Tricky's pairing box)
    int sided;              ///< kTestSphereMesh: 1 one-sided (the front: (b - a) x (c - a)), 2 two-sided
    float obCentre[3];      ///< kTestSphereBox: the object's box, its centre,
    float obAxis[3][3];     ///< its unit axes
    float obHalf[3];        ///< and its half extents (cm; a plane's may be 0)
};

/**
 * A force (a boost node): where it acts (its test), a unit direction, the target speed along it, the rate, a ZBoost's
 * height. Version 8 (round R2E) carries Tricky's test: the object's own box (`box`: the collision box through the
 * instance matrix) or its triangles (`box`.tri0 / ntri), and its world box; before it, `box` is the object's box grown
 * by 150 cm (the importer's stand-in for the rider's sphere), tested against the rider's position (kTestPosition).
 */
struct Force {
    ResetVolume box;
    float axisLen[3];       ///< |box.axis[k]|: the box's half extents (cm), for the sphere test
    float world[6];         ///< version 8: the object's world box, min then max (cm): Tricky's sweep-and-prune bounds
    unsigned int test;      ///< kTestPosition, kTestSphereBox, kTestSphereMesh, kTestBounds
    unsigned int catchBit;  ///< a version-8 ZBoost's bit in LapRider::caught (in the force order), else 0
    float dir[3];
    float target;           ///< cm/s along dir
    float rate;             ///< 1/s: the share of the gap closed per second
    unsigned int flags;     ///< kForceFlat, kForceSnap, kForceLap, kForceTubeEnd
    float zTarget;          ///< kForceSnap: the height it lifts to (world z, cm)
    float snap;             ///< kForceSnap: within this below zTarget the rider is moved to it (cm)
    /** kForceLap: the box's bottom (z), centre x / y, side axis x / y; kForceTubeEnd: three exit directions (9) and
     *  speeds (3, cm/s); kForceRandom: the second direction (3) */
    float extra[12];
};

/**
 * A toggle's trigger box and its group (and the group's delayed slot, or -1); a toggle target: an instance handle, its
 * group and actions, and (version 18) the delay from the group's first hit to the actions.
 */
struct Trigger {
    ResetVolume box;
    unsigned int group;
    int slot;               ///< the group's DelayTick::hit entry (a delayed or rearmed group), or -1 (at once)
    int rearm;              ///< version 24: AI ticks from the group's start until a hit starts it again (0: once)
    float speedMin;         ///< version 19: the hitting rider's least |velocity| (cm/s; SSX 2000's speed test), or 0
    float speedMax;         ///< version 19: its greatest |velocity| (cm/s), or 0: none
};
/** A countdown step (version 24; round OM): the world script run while the countdown shows its ticks left. */
struct Step {
    int left;               ///< the AI's CountdownTicksLeft from which it holds (180, 120, 60, 0: 3, 2, 1, the gate);
                            ///< version 26 (OM2): below 0, the race ticks after the gate from which it holds
    unsigned int script;    ///< the world script (unbound; its calls name their instances), index << 8 | section 0
    unsigned int handle;    ///< the instance record it runs on (the lights)
};
struct Target {
    unsigned int handle;    ///< index << 8 | section, as the world cache's tables are indexed
    unsigned int group;
    unsigned int actions;   ///< kActHide, kActNoCollision; or kActAnim alone
    float delay;            ///< version 18: s from the group's first hit to the actions (0: at once)
    unsigned int script;    ///< version 18: the world script run once when the group starts (its id), or kNoScript
    int ticks;              ///< the delay in AI ticks, by SSX 2000's countdown (DelayTicks)
    int rearm;              ///< version 24: the group's rearm in AI ticks (DelayTicks of f32 s; 0: once)
    int slot;               ///< the group's DelayTick::hit entry, or -1
};
/**
 * A pickup (version 6, round T5F): Tricky's trick-multiplier gem (effect record 14, 0x11e660; FREESTYLE.md 2). Its
 * instance record is its state (game memory): a gem not yet dead can be taken (Live). Version 11 (round R2G;
 * TRICKY.md 25.3) carries Tricky's test, a force's sphere-against-box (Acts): the gem's own collision box and its world
 * box; before it, the box grown by 150 cm and the rider's position in it (kTestPosition).
 */
struct Pickup {
    Force where;            ///< where a rider takes it: `box`, `axisLen`, `world` and `test` (the force fields unused)
    int part;               ///< version 15: the model node whose live matrix carries the box while it turns, or -1
    float partBox[6];       ///< version 15: that node's box (min, max) in its own frame (cm)
    float spinBox[6];       ///< version 15: the cube Tricky pairs riders with while the part turns (world min, max)
    unsigned int handle;    ///< the gem's drawn instance
    float value;            ///< the multiplier: 2, 3 or 5; a boost's time in s (kPickupSpeed, kPickupTrick)
    unsigned int flags;     ///< kPickupDead: its chain then makes it dead (hidden, no collision); kPickupSpeed or
                            ///< kPickupTrick (version 12, round R5): Tricky's speed or trick boost, not a gem
};

enum {
    kMaxVolumes = 512,      ///< more than any Tricky world's reset objects (Elysium 256)
    kMaxForces = 128,       ///< Megaplex 42
    kMaxTriggers = 512,     ///< Megaplex 16; SSX 2000's Mesa 45 (its fences and breakables: T7D)
    kMaxTargets = 512,      ///< Megaplex 12 (6 doors, each drawn + its collision carrier); SSX 2000's Mesa 90
    kMaxTris = 4096,        ///< mesh reset volumes' triangles (COMPILER.md 13 lists each world's count)
    kMaxPickups = 256,      ///< the gems of one world (Garibaldi 79, Pipedream 62)
    kNoScript = -1,         ///< a target with no start script (version 18)
    kMaxDelayed = 256,      ///< delayed toggle groups (version 18): SSX 2000's Elysium 1 (its finish iris), Mesa 138
    kBehVersion = 27,       ///< 1 (T3A): reset volumes only; 2 (T5A): no rules word; 3 (T5B): box volumes, v2 forces;
                            ///< 4 (T5C): mesh volumes, LapBoost data; 5 (R2B): Cracked panes (pc/tracks/hits.cpp);
                            ///< 6 (T5F): pickups, Showoff's clock; 7 (T5F4): Showoff's medal thresholds; 8 (R2E): the
                            ///< forces' Tricky test; 9, 10: round R4's; 11 (R2G): the pickups' Tricky test; 12
                            ///< (R5): the speed and trick boosts as pickups (kPickupSpeed / kPickupTrick), the rules
                            ///< word's kRulePowerUpTopSpeed; 13 (R4C): the catch-up's course values, the rules
                            ///< word's kRuleCatchup (pc/tracks/catchup.cpp); 14 (R4D): the rules word's
                            ///< kRuleRailBoardSpheres; 15 (T5F6): a pickup's animated part (SpinBox); 16
                            ///< (T5F15): a reset volume's Tricky test (TrickyTouches); 17 (T7D): a force's
                            ///< kForceRandom, the rules word's kRuleResetOwnPath; 18 (T7F): a toggle target's delay
                            ///< and start script; 19 (T7H): a toggle trigger's speed test (kTriggerSize19); 20
                            ///< (T7Q): 19's layout, the rules word's kRuleHitScriptFirst; 21 (T7T): 19's layout, the
                            ///< rules word's kRulePassCheckpoints; 22 (TF): 19's layout, the rules word's
                            ///< kRuleStillGround; 23 (TS): 19's layout, the rules word's kRuleStartCentred and
                            ///< kRuleMovingGroundNoFx; 24 (OM): a toggle target's rearm (kTargetSize24), the
                            ///< countdown's steps (Countdown); 25 (TK): kRuleRollerPasses (24's layout); 26
                            ///< (OM2): a countdown step after the gate; 27 (OM5): a target's rearm -1 (armed again
                            ///< by an op), the effect nodes' trailer (pc/tracks/machines.cpp)
    kMachinesMax = 12 + 52 * 48 + 24 * 256 + 12 * 64,  ///< version 27: the largest effect nodes' trailer
    kTriggerSize19 = 60,    ///< a version-19 toggle trigger: its box (12 f32), u32 group, f32 speed min, max (cm/s)
    kTargetSize18 = 20,     ///< a version-18 toggle target: u32 handle, group, actions, f32 delay (s), u32 script
    kTargetSize24 = 24,     ///< a version-24 toggle target: version 18's, f32 rearm (s; 0 once)
    kStepSize = 12,         ///< a version-24 countdown step: i32 ticks left, u32 script, u32 the instance's handle
    kMaxSteps = 8,          ///< countdown steps (SSX 2000's Megaplex: 5)
    kAfterMax = 600,        ///< version 26: the latest step after the gate (race ticks; SSX 2000's lights off: 270)
    kVolumeSize16 = 128,    ///< a version-16 reset volume: version 4's 60 bytes, u32 test, u32 sides, f32 box[15]
    kBehHeader2 = 32,
    kBehHeader3 = 36,
    kBehHeader4 = 44,
    kBehHeader5 = 48,
    kBehHeader6 = 56,
    kBehHeader = 68,
    kBehHeader13 = 76,      ///< version 13: f32 the catch-up's early distance and offset (cm) after the medals
    kPickupSize = 60,       ///< a pickup: its box (12 f32), u32 drawn handle, f32 multiplier, u32 flags
    kPickupSize11 = 88,     ///< a version-11 pickup: version 6's 60 bytes, f32 world box[6], u32 test
    kPickupSize15 = 140,    ///< a version-15 pickup: version 11's 88 bytes, i32 part, f32 part box[6], spin box[6]
    kPickupDead = 1,
    kPickupSpeed = 2,       ///< version 12: Tricky's speed boost (record 17), the value its time in s
    kPickupTrick = 4,       ///< version 12: Tricky's trick boost (record 18), the value its time in s
    kCrackedSize = 16,      ///< a Cracked pane: u32 drawn handle, u32 hit handle, u32 cover handle, f32 strength
    kRuleNoTakeoffDamping = 1,  ///< the rules word: no early take-off damping (hook takeoff_damping)
    kRuleResetAhead = 2,        ///< the rules word: Tricky's reset placement (hooks track_reset_begin / _path)
    kRulePathWeights = 4,       ///< the rules word: Tricky's path switch (hook track_path_switch)
    kRulePowerUpTopSpeed = 8,   ///< the rules word: a speed power-up rides at a full boost's top speed (version 12;
                                ///< hook track_powerup_speed)
    kRuleCatchup = 16,          ///< the rules word: Tricky's catch-up (hook track_warp; version 13's course values)
    kRuleResetOwnPath = 1 << 18,        ///< the rules word: SSX 2000's reset placement, the rider's own AI path at
                                        ///< its own position (version 17; hook track_reset_path, aipath.cpp)
    kRuleResetMoving = 1 << 19,         ///< the rules word: SSX 2000's reset start, 833.33 cm/s along the AI path
                                        ///< (version 17, round T7E; hook track_reset_end, aipath.cpp)
    kRuleRailBoardSpheres = 1 << 17,    ///< the rules word: a railslide's object test with the board spheres (version
                                        ///< 14; hook track_rail_spheres)
    kRuleHitScriptFirst = 1 << 20,      ///< the rules word: SSX 2000's (and Tricky's) object contact, the collide
                                        ///< script before the response, a soft contact's reaction its rebound's
                                        ///< (version 20; hook object_hit)
    kRulePassCheckpoints = 1 << 21,     ///< the rules word: the path file holds one pass's checkpoints, which count on
                                        ///< every pass of the lap gate (version 21, round T7T; PassCheckpoints)
    kRuleStillGround = 1 << 22,         ///< the rules word: a ground hit on an animated mesh carries none of its motion
                                        ///< (version 22, round TF; hook anim_ground_still)
    kRuleStartCentred = 1 << 23,        ///< the rules word: rider i of n starts on the type-1 start point
                                        ///< i + (6 - n) / 2 (version 23, round TS; PcTracksStartLane)
    kRuleMovingGroundNoFx = 1 << 24,    ///< the rules word: a ground contact with a ride surface on an animated mesh
                                        ///< lays no board trail, wake or spray (version 23, round TS; hook
                                        ///< board_fx_off)
    kRuleRollerPasses = 1 << 25,        ///< the rules word: a rolling object (a collide script's AddRoller) leaves the
                                        ///< riders' collision once rolling (Tricky's 0x13d6c0, 0x125290; version 25,
                                        ///< round TK; hook object_hit)
    kRailObjectMask = 3,        ///< Tricky's rail sphere mask for its object and terrain tests (0x10c000: rider +1172)
    kFullBoostRow = 3,          ///< cRider::updateTerminalVelocity's boost row for mBoostStrength >= 0.8 (a full bar)
    kNoGroup = -1,
    kRiderResetting = 3,    ///< cRider motion state 3: the reset (cRider::checkForReset sets it)
    kForceFlat = 1,
    kForceSnap = 2,
    kForceLap = 4,          ///< Tricky's LapBoost (0x140b90; version 3's flag 4 was the port's stand-in, read as this)
    kForceTubeEnd = 8,      ///< Tricky's TubeEndBoost (0x1418a8): the exit LapBoost picked
    kForceRandom = 16,      ///< version 17: SSX 2000's RandomBoost (0x127f80): a direction drawn between `dir` and
                            ///< extra[0..2] at a rider's first contact
    kTestPosition = 0,      ///< a member before version 8: the rider's position inside the (grown) box
    kTestSphereBox = 1,     ///< the world boxes overlap and the rider's sphere reaches the object's box (0x23b6e8)
    kTestSphereMesh = 2,    ///< the world boxes overlap and the rider's sphere reaches one of its triangles
    kTestBounds = 3,        ///< the world boxes overlap (LapBoost: the sweep-and-prune pairs alone)
    kForceSize8 = 160,      ///< a version-8 force: version 4's 128 bytes, f32 world box[6], u32 test, u32 triangles
    kActHide = 1,
    kActNoCollision = 2,
    kActAnim = 4,           ///< IR 1.7: a scripted door (no trigger boxes): open while its animation node runs
    kInstDrawn = 3,         ///< m_iFlags: both bits set = drawn (cSSXApp's visOk)
    kInstCollides = 0x60,   ///< m_iFlags: a static box (0x20) or an active node (0x40) (terrainIntersect)
    kLapTextTicks = 150,    ///< how long a lap text stays: Tricky's HUD message 13, 2.5 s (0x155ca0)
    kExits = 3              ///< TubeEndBoost's exits
};
/** LapBoost's rules (0x140b90; RECON_MEGAPLEX.md 1.2): its horizontal damping a frame while lifting, the damping of a
 *  rider in a wipeout (Tricky's motion state 5), its entry radius and its one-time nudge (cm). */
const float kLapDamp = 0.92f;
const float kLapWipeoutDamp = 0.95f;
const float kLapRadius = 1000.0f;
const float kLapNudge = 20.0f;
const float kLapNudgeUp = 10.0f;
const float kLapLowExit = 1000.0f;  ///< exit 0 when the rider is at most this above the box's bottom
/**
 * A start lane more than this (cm) above the ground putAt found starts in the air: SSX 3's own reach of the ground
 * below a rider, the 100 cm below its position that cGroundMotion::setupGroundVectors probes. A rider standing higher
 * has no ground in SSX 3's sense, as at the source game's lanes (COMPILER.md 12.3 lists the imported lanes' heights).
 */
const float kAirStart = 100.0f;

/**
 * Tricky's rider sphere: the radius of the sphere its rider body is built with (0x236050: 100 x the character's model
 * scale, the race setup's +96 = the character table's +36: 0.7 to 1.0 m), the radius Boost and ZBoost test.
 */
const float kRiderSphere = 100.0f;

/** SSX 2000's RandomBoost (0x127f80): an axis whose half difference is at most this is not drawn on (gp-29880). */
const float kRandomFlat = 0.005f;

/** SSX 2000's frame time (gp-29984, f32 1/60): what its effect player's wait loses a frame (0x122f48). */
const float kOgFrame = 1.0f / 60.0f;

/**
 * The AI ticks SSX 2000's effect player sleeps in a wait of @p seconds (record 3 stores the f32 at the player's +64,
 * 0x12320c; each frame's update, 0x122f48, takes kOgFrame off it and runs the next record on the frame the result
 * falls below 0): 121 for 2.0 s. The f32 arithmetic is the game's, so every machine gets the same count.
 */
int DelayTicks(float seconds)
{
    volatile float w = seconds;     // float32 steps (no wider intermediate), as the game's sub.s
    int n = 0;
    do {
        n++;
        w = w - kOgFrame;
    } while (w >= 0.0f && n < 600 * 60 + 2);
    return n;
}

/**
 * The forces' per-rider state: LapBoost's, Tricky's node +100[k] (lifting) and its exit table (0x31d338, read by
 * TubeEndBoost); each ZBoost's catch (its node +100[k], 0x141cd8), a bit per force.
 */
struct LapRider {
    unsigned char lifting;
    unsigned char exit;
    unsigned char randForce;    ///< 1 + the RandomBoost whose drawn direction randDir holds, 0 none (SSX 2000's node
                                ///< keeps one per rider, +288[k]; one per rider here: a track has one RandomBoost)
    unsigned int caught;    ///< the ZBoosts holding the rider (Force::catchBit; at most 32 per world)
    float randDir[3];
};
/**
 * The state of AI tick `tick` (after its forces), in the track's simulation page (pc/tracks/sim.h, round TN: the
 * rollback set restores it with the game's memory, the state hash covers it). An entry of another tick than the one
 * before (a race's first tick, a restart) reads as the start state (not lifting, exit 0: Tricky's table starts at 0
 * and is written only by LapBoost).
 */
struct LapTick {
    int tick;
    LapRider rider[6];
};

/**
 * The delayed toggle groups' state as of AI tick `tick` (version 18; SSX 2000's effect player sleeping in a wait,
 * 0x12320c / 0x122f48): each group's first-hit AI tick, or -1 not hit. In the simulation page as LapTick; an entry of
 * another tick than the one before (a race's first tick, a restart) reads as no group hit.
 */
struct DelayTick {
    int tick;
    int hit[kMaxDelayed];
};

/** Round TN: this file's part of the track's simulation page (pc/tracks/sim.h). */
struct RaceSim {
    LapTick lap;
    DelayTick delay;
};
typedef char RaceSimFits[sizeof(RaceSim) <= kPcTracksSimRaceBytes ? 1 : -1];   // (the page's layout: sim.h)

RaceSim& Sim()
{
    return *static_cast<RaceSim*>(PcTracksSimPart(kPcTracksSimRace));
}

/** A lap text on a rider's HUD panel (presentation only): Tricky's text and the AI tick it was posted at. */
struct LapText {
    int tick;               ///< 0: none
    char text[24];
};

struct RaceState {
    int count;
    ResetVolume* vol;       ///< kMaxVolumes, on the heap (with the tables over 64 KB: R2I)
    int nTris;
    float (*tri)[9];        ///< kMaxTris triangles (world cm), on the heap (over 64 KB; Tables)
    int nForces, nTriggers, nTargets;
    Force force[kMaxForces];
    Trigger trigger[kMaxTriggers];
    Target target[kMaxTargets];
    Step step[kMaxSteps];   ///< version 24: the countdown's steps (Countdown)
    int nSteps;
    int nPickups;
    Pickup* pickup;         ///< kMaxPickups, on the heap (over 64 KB; Tables)
    int showoffClock;       ///< Showoff's clock of the world (version 6): 1/100 s, 0 none (PcTracksShowoffClock)
    unsigned int medals[3]; ///< Showoff's medals' least scores, gold, silver, bronze (version 7); 0 0 0 none
    int taken;              ///< the log only: pickups taken since the world was picked
    int pickupsChecked;     ///< the log only: the pickups' instances were counted (once a world)
    int lapPasses;          ///< 0: no lap gate
    float lapMarker;        ///< the lap marker's distance left on its line (cm; version 4), where the counter drops
    unsigned int rules;     ///< kRuleNoTakeoffDamping (version 3)
    float catchEarly;       ///< kRuleCatchup: the course's early distance (cm; version 13)
    float catchOffset;      ///< kRuleCatchup: the course's threshold offset (cm; version 13)
    int airStarts;          ///< the log only: lanes started in the air since the world was picked
    float lapLength;        ///< cm a lap adds to the distance left
    int resets;             ///< resets the volumes started since the world was picked (the log line)
    int sphereVolumes;      ///< reset volumes with Tricky's test (version 16): the riders' bodies are built
    int snaps, unwipes, opened; ///< the log lines: ZBoost moves and wipeouts ended, door instances changed
    int lapShown[6];        ///< presentation only: Tricky's lap counter each rider was last logged at
    LapText lapText[6];     ///< presentation only: each rider's lap text (its HUD panel shows it)
    int lapLifts, lapSkips; ///< the log line: LapBoost lifts started, finished riders it let through
    int nDelayed;           ///< delayed toggle groups (version 18)
    int delayStarts;        ///< the log line: delayed groups started by a first hit
    int autopilot;          ///< SSX3_TRACK_AUTOPILOT, read once
    int autopilotRead;
    int autopilotHeld;      ///< the log only: 1 while the autopilot holds the pad (its takes and let-gos are logged)
} sRace;

/** Round TS: Tricky's contact type 2 (a ride surface on a moving object), per rider, and the start lanes' log. */
enum { kMaxRaceRiders = 6 };                // a race's riders (Tricky's lane rule centres n of them on 6 lanes)
static const tIntersectInfo* sAnimGroundHit;  ///< the hit anim_ground_still last saw (an animated mesh's)
static bool sMovingGround[kMaxRaceRiders];    ///< the rider's last ground hit was a ride surface on a moving object
static int sStartLaneN[kMaxRaceRiders];       ///< the race's rider count each rider's start lane was picked for
static int sStartLaneAgain;                   ///< 1 while PcTracksStartLane places the riders placed earlier again

unsigned int Be32(const unsigned char* p)
{
    return (unsigned int)p[0] << 24 | (unsigned int)p[1] << 16 | (unsigned int)p[2] << 8 | p[3];
}

unsigned int Le32(const unsigned char* p)
{
    return (unsigned int)p[0] | (unsigned int)p[1] << 8 | (unsigned int)p[2] << 16 | (unsigned int)p[3] << 24;
}

float LeF(const unsigned char* p)
{
    unsigned int u = Le32(p);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

int SameName(const char* a, const char* b)
{
    for (; *a && *b; a++, b++) {
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a, y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/**
 * Finds member @p want in the BIGF big @p path (through the overlay): its offset and size. @return 1 when found.
 */
int FindMember(const char* path, const char* want, unsigned int* off, unsigned int* len)
{
    static unsigned char dir[0x800];
    unsigned int size = 0;
    if (PlatOverlayReadPath(path, 0, dir, 16, &size) != 16 || memcmp(dir, "BIGF", 4) != 0)
        return 0;
    unsigned int count = Be32(dir + 8), hsize = Be32(dir + 12);
    if (hsize < 16 || hsize > sizeof dir || PlatOverlayReadPath(path, 0, dir, hsize, 0) != (long)hsize)
        return 0;
    for (unsigned int i = 0, o = 16; i < count && o + 8 < hsize; i++) {
        unsigned int at = o + 8, end = at;
        while (end < hsize && dir[end])
            end++;
        if (end >= hsize)
            return 0;
        if (SameName((const char*)dir + at, want)) {
            *off = Be32(dir + o);
            *len = Be32(dir + o + 4);
            return *off <= size && *len <= size - *off;
        }
        o = end + 1;
    }
    return 0;
}

/** Reads an oriented box (12 f32) at @p p into @p v. */
void ReadBox(const unsigned char* p, ResetVolume& v)
{
    for (int k = 0; k < 3; k++)
        v.centre[k] = LeF(p + 4 * k);
    for (int a = 0; a < 3; a++) {
        for (int k = 0; k < 3; k++)
            v.axis[a][k] = LeF(p + 12 + 12 * a + 4 * k);
        v.axisLen2[a] = v.axis[a][0] * v.axis[a][0] + v.axis[a][1] * v.axis[a][1] + v.axis[a][2] * v.axis[a][2];
    }
}

} // namespace

namespace {

/** The tables over 64 KB (the triangles, the pickups, the reset volumes) on the heap, allocated at the first load. */
void Tables(void)
{
    if (!sRace.vol && !(sRace.vol = (ResetVolume*)malloc(sizeof(ResetVolume) * kMaxVolumes)))
        HostFatal("tracks", "no memory for %d reset volumes", (int)kMaxVolumes);
    if (!sRace.tri && !(sRace.tri = (float (*)[9])malloc(sizeof(float[9]) * kMaxTris)))
        HostFatal("tracks", "no memory for %d triangles", (int)kMaxTris);
    if (!sRace.pickup && !(sRace.pickup = (Pickup*)malloc(sizeof(Pickup) * kMaxPickups)))
        HostFatal("tracks", "no memory for %d pickups", (int)kMaxPickups);
}

} // namespace

/**
 * Reads world @p world's behaviour member from the big at overlay path @p path (PcTracksDevGameStart, once the world
 * is picked). A world without one has no volumes; a malformed one stops the game (HostFatal), as the selector does.
 * Layout (little-endian; COMPILER.md 8, 11-13): version 1: "PCTB", u32 1, u32 volume count, the volumes (f32 centre[3],
 * f32 axis[3][3], half extents in cm). Version 2: "PCTB", u32 2, u32 counts of the reset volumes, forces, toggle
 * triggers and toggle targets, u32 lap passes, f32 lap length; then the volumes (a box, u32 toggle group); the forces
 * (a box, f32 dir[3], target, rate, u32 flags, f32 zTarget, snap); the triggers (a box, u32 group); the targets (u32
 * handle, group, actions). Version 3: version 2's header and a u32 of rider rules (kRuleNoTakeoffDamping), then the
 * same records. Version 4: version 3's header, f32 the lap marker's distance left, u32 the triangle count; a volume
 * adds f32 its reach and u32 its triangle count, a force 12 f32 (Force::extra); the triangles (9 f32) come last.
 * Version 5 adds the Cracked panes, version 6 the pickups and Showoff's clock. Version 8 (R2E): a force adds f32 its
 * world box[6], u32 its test (kTestSphereBox, kTestSphereMesh, kTestBounds) and u32 its triangle count; a mesh
 * force's triangles follow the volumes' in the triangle block.
 */
extern "C" void PcTracksRaceLoad(const char* world, const char* path)
{
    char want[48];
    unsigned int off = 0, len = 0;
    PcTracksRaceClear();
    PcTracksSoundsLoad(world, path);    // Tricky's course sounds (pc/tracks/sounds.cpp): their own members
    PcTracksMusicLoad(world);           // round MI5: its music markers, from the song folders (pc/tracks/music.cpp)
    snprintf(want, sizeof want, "data/worlds/%s.beh", world);
    if (!FindMember(path, want, &off, &len)) {
        HostLog("tracks", "%s: no behaviour member (no reset volumes)", world);
        return;
    }
    const unsigned int kBufSize = kBehHeader13 + kMaxVolumes * kVolumeSize16 + kMaxForces * kForceSize8 +
                                  kMaxTriggers * kTriggerSize19 + kMaxTargets * kTargetSize24 + kMaxTris * 36 +
                                  kCrackedSize * 64 + kPickupSize15 * kMaxPickups + 4 + kStepSize * kMaxSteps +
                                  kMachinesMax;
    static unsigned char* buf;          // the member (over 64 KB): on the heap, at the first load
    Tables();
    if (!buf && !(buf = (unsigned char*)malloc(kBufSize)))
        HostFatal("tracks", "%s: no memory for the behaviour member", world);
    unsigned int ver = 0;
    if (len < 12 || len > kBufSize || PlatOverlayReadPath(path, off, buf, len, 0) != (long)len ||
        memcmp(buf, "PCTB", 4) != 0 || (ver = Le32(buf + 4)) < 1 || ver > kBehVersion ||
        (ver == 2 && len < kBehHeader2) || (ver == 3 && len < kBehHeader3) || (ver == 4 && len < kBehHeader4) ||
        (ver == 5 && len < kBehHeader5) || (ver == 6 && len < kBehHeader6) || (ver >= 7 && len < kBehHeader) ||
        (ver >= 13 && len < kBehHeader13))
        HostFatal("tracks", "%s: %s is not a version-1 to -%d behaviour member: recompile the track "
                  "(tools/tracks/compile.py)",
                  world, want, kBehVersion);
    unsigned int n = Le32(buf + 8), nf = 0, nt = 0, ng = 0, passes = 0, rules = 0, ntri = 0, ncr = 0, npk = 0;
    unsigned int clock = 0, medals[3] = {0, 0, 0};
    float lap = 0.0f, marker = 0.0f, early = 0.0f, offset = 0.0f;
    const unsigned char* p = buf + 12;
    unsigned int vsize = 48, fsize = 80;
    if (ver >= 2) {
        vsize = 52;
        nf = Le32(buf + 12);
        nt = Le32(buf + 16);
        ng = Le32(buf + 20);
        passes = Le32(buf + 24);
        lap = LeF(buf + 28);
        p = buf + kBehHeader2;
    }
    if (ver >= 3) {
        rules = Le32(buf + 32);
        p = buf + kBehHeader3;
    }
    if (ver >= 4) {
        marker = LeF(buf + 36);
        ntri = Le32(buf + 40);
        vsize = 60;
        fsize = 128;
        p = buf + kBehHeader4;
    }
    if (ver >= 5) {
        ncr = Le32(buf + 44);
        p = buf + kBehHeader5;
    }
    if (ver >= 6) {
        npk = Le32(buf + 48);
        clock = Le32(buf + 52);
        p = buf + kBehHeader6;
    }
    if (ver >= 7) {
        for (int k = 0; k < 3; k++)
            medals[k] = Le32(buf + 56 + 4 * k);
        p = buf + kBehHeader;
    }
    if (ver >= 13) {
        early = LeF(buf + 68);
        offset = LeF(buf + 72);
        p = buf + kBehHeader13;
    }
    if (ver >= 8)
        fsize = kForceSize8;
    if (ver >= 16)
        vsize = kVolumeSize16;
    const unsigned int psize = ver >= 15 ? kPickupSize15 : ver >= 11 ? kPickupSize11 : kPickupSize;
    const unsigned int gsize = ver >= 24 ? kTargetSize24 : ver >= 18 ? kTargetSize18 : 12;
    const unsigned int tsize = ver >= 19 ? kTriggerSize19 : 52;
    if (rules & ~(unsigned int)(kRuleNoTakeoffDamping | kRuleResetAhead | kRulePathWeights | kRulePowerUpTopSpeed |
                                kRuleCatchup | kRuleRailBoardSpheres | kRuleResetOwnPath | kRuleResetMoving |
                                kRuleHitScriptFirst | kRulePassCheckpoints | kRuleStillGround | kRuleStartCentred |
                                kRuleMovingGroundNoFx | kRuleRollerPasses) ||
        (ver < 12 && (rules & kRulePowerUpTopSpeed)) || (ver < 13 && (rules & kRuleCatchup)) ||
        (ver < 14 && (rules & kRuleRailBoardSpheres)) ||
        (ver < 17 && (rules & (kRuleResetOwnPath | kRuleResetMoving))) || (ver < 20 && (rules & kRuleHitScriptFirst)) ||
        (ver < 21 && (rules & kRulePassCheckpoints)) || ((rules & kRulePassCheckpoints) && passes < 2) ||
        (ver < 22 && (rules & kRuleStillGround)) ||
        (ver < 23 && (rules & (kRuleStartCentred | kRuleMovingGroundNoFx))) ||
        (ver < 25 && (rules & kRuleRollerPasses)) ||
        ((rules & kRuleResetOwnPath) && (rules & kRuleResetAhead)))
        HostFatal("tracks", "%s: %s: unknown rider rules %#x", world, want, rules);
    const unsigned int stepsAt = (unsigned int)(p - buf) + vsize * n + fsize * nf + tsize * nt + gsize * ng +
                                 36 * ntri + kCrackedSize * ncr + psize * npk;     // version 24: the countdown's steps
    const unsigned int nsteps = ver >= 24 && len >= stepsAt + 4 ? Le32(buf + stepsAt) : 0;
    const unsigned int machinesAt = stepsAt + (ver >= 24 ? 4 + kStepSize * nsteps : 0);   // version 27's trailer
    if (n > kMaxVolumes || nf > kMaxForces || nt > kMaxTriggers || ng > kMaxTargets || passes > 16 ||
        nsteps > kMaxSteps ||
        ntri > kMaxTris || (passes && !(lap > 0.0f)) ||
        ncr > (unsigned int)PcTracksHitsMax() || npk > kMaxPickups || clock > 360000 ||
        (medals[0] && !(medals[2] > 0 && medals[2] <= medals[1] && medals[1] <= medals[0])) ||
        (ver >= 27 ? len < machinesAt + 12 : len != machinesAt))
        HostFatal("tracks", "%s: %s: %u volumes, %u forces, %u triggers, %u targets, %u passes, %u triangles in %u "
                  "bytes", world, want, n, nf, nt, ng, passes, ntri, len);
    unsigned int tri = 0, catches = 0;
    for (unsigned int i = 0; i < n; i++, p += vsize) {
        ResetVolume& v = sRace.vol[i];
        ReadBox(p, v);
        v.group = vsize >= 52 ? Le32(p + 48) : (unsigned int)kNoGroup;
        float reach = vsize >= 60 ? LeF(p + 52) : 0.0f;
        unsigned int k = vsize >= 60 ? Le32(p + 56) : 0;
        v.test = vsize >= kVolumeSize16 ? (int)Le32(p + 60) : kTestPosition;
        v.sided = vsize >= kVolumeSize16 ? (int)Le32(p + 64) : 0;
        for (int a = 0; a < 3; a++) {
            v.obCentre[a] = vsize >= kVolumeSize16 ? LeF(p + 68 + 4 * a) : 0.0f;
            for (int c = 0; c < 3; c++)
                v.obAxis[a][c] = vsize >= kVolumeSize16 ? LeF(p + 80 + 12 * a + 4 * c) : 0.0f;
            v.obHalf[a] = vsize >= kVolumeSize16 ? LeF(p + 116 + 4 * a) : 0.0f;
        }
        const int mesh = v.test == kTestSphereMesh, box = v.test == kTestSphereBox;
        if ((v.test == kTestPosition && (k != 0) != (reach > 0.0f)) || k > ntri - tri ||
            (v.test != kTestPosition && !mesh && !box) || (mesh && (!k || reach != 0.0f || v.sided < 1 ||
            v.sided > 2)) || (box && (k || reach != 0.0f || !(v.obHalf[0] >= 0.0f && v.obHalf[1] >= 0.0f &&
            v.obHalf[2] >= 0.0f))))
            HostFatal("tracks", "%s: %s: volume %u: test %d, %u triangles, reach %g", world, want, i, v.test, k,
                      (double)reach);
        v.reach2 = reach * reach;
        sRace.sphereVolumes += v.test != kTestPosition;
        v.tri0 = (int)tri;
        v.ntri = (int)k;
        tri += k;
    }
    for (unsigned int i = 0; i < nf; i++, p += fsize) {
        Force& f = sRace.force[i];
        ReadBox(p, f.box);
        for (int k = 0; k < 3; k++)
            f.dir[k] = LeF(p + 48 + 4 * k);
        f.target = LeF(p + 60);
        f.rate = LeF(p + 64);
        f.flags = Le32(p + 68);
        f.zTarget = LeF(p + 72);
        f.snap = LeF(p + 76);
        for (int k = 0; k < 12; k++)
            f.extra[k] = fsize > 80 ? LeF(p + 80 + 4 * k) : 0.0f;
        if (fsize == 80 && (f.flags & kForceLap)) {     // version 3's stand-in flag: LapBoost from its box
            const ResetVolume& b = f.box;
            f.extra[0] = b.centre[2] - (AbsF(b.axis[0][2]) + AbsF(b.axis[1][2]) + AbsF(b.axis[2][2]));
            f.extra[1] = f.box.centre[0];
            f.extra[2] = f.box.centre[1];
            f.extra[3] = 1.0f;
        }
        for (int k = 0; k < 3; k++)
            f.axisLen[k] = __builtin_sqrtf(f.box.axisLen2[k]);
        for (int j = 0; j < 6; j++)
            f.world[j] = fsize >= kForceSize8 ? LeF(p + 128 + 4 * j) : 0.0f;
        f.test = fsize >= kForceSize8 ? Le32(p + 152) : (unsigned int)kTestPosition;
        unsigned int k = fsize >= kForceSize8 ? Le32(p + 156) : 0;
        if (f.test > kTestBounds || (k != 0) != (f.test == kTestSphereMesh) || k > ntri - tri ||
            ((f.flags & kForceRandom) && (ver < 17 || (f.flags & (kForceLap | kForceTubeEnd | kForceSnap)))))
            HostFatal("tracks", "%s: %s: force %u: test %u, %u triangles, flags %#x", world, want, i, f.test, k,
                      f.flags);
        f.box.tri0 = (int)tri;
        f.box.ntri = (int)k;
        tri += k;
        f.catchBit = 0;
        if ((f.flags & kForceSnap) && f.test != kTestPosition) {
            if (catches >= 32)
                HostFatal("tracks", "%s: %s: more than 32 ZBoosts", world, want);
            f.catchBit = 1u << catches++;
        }
    }
    if (tri != ntri)
        HostFatal("tracks", "%s: %s: %u triangles, %u of them used", world, want, ntri, tri);
    for (unsigned int i = 0; i < nt; i++, p += tsize) {
        Trigger& tr = sRace.trigger[i];
        ReadBox(p, tr.box);
        tr.group = Le32(p + 48);
        tr.slot = -1;
        tr.rearm = 0;
        tr.speedMin = tsize >= kTriggerSize19 ? LeF(p + 52) : 0.0f;
        tr.speedMax = tsize >= kTriggerSize19 ? LeF(p + 56) : 0.0f;
        if (!(tr.speedMin >= 0.0f && tr.speedMin < 1e5f) || !(tr.speedMax >= 0.0f && tr.speedMax < 1e5f))
            HostFatal("tracks", "%s: %s: toggle trigger %u: speed test %g / %g cm/s", world, want, i,
                      (double)tr.speedMin, (double)tr.speedMax);
    }
    int nDelayed = 0;
    unsigned int delayedGroup[kMaxDelayed];
    for (unsigned int i = 0; i < ng; i++, p += gsize) {
        Target& g = sRace.target[i];
        g.handle = Le32(p);
        g.group = Le32(p + 4);
        g.actions = Le32(p + 8);
        g.delay = gsize >= kTargetSize18 ? LeF(p + 12) : 0.0f;
        g.script = gsize >= kTargetSize18 ? Le32(p + 16) : (unsigned int)kNoScript;
        const float rearm = gsize >= kTargetSize24 ? LeF(p + 20) : 0.0f;
        const int byOp = ver >= 27 && rearm == -1.0f;  // version 27: armed again only by an op (machines.cpp)
        g.ticks = 0;
        g.rearm = byOp ? -1 : rearm > 0.0f ? DelayTicks(rearm) : 0;
        g.slot = -1;
        if (!(g.delay >= 0.0f && g.delay <= 600.0f) || (g.delay > 0.0f && (g.actions & kActAnim)) ||
            !((rearm >= 0.0f && rearm <= 600.0f) || byOp) ||
            (rearm != 0.0f && (g.delay > 0.0f || (g.actions & kActAnim))))
            HostFatal("tracks", "%s: %s: target %u: delay %g, rearm %g, actions %#x", world, want, i,
                      (double)g.delay, (double)rearm, g.actions);
        if (g.delay > 0.0f || g.rearm != 0) {
            g.ticks = DelayTicks(g.delay);
            for (int k = 0; k < nDelayed && g.slot < 0; k++)
                if (delayedGroup[k] == g.group)
                    g.slot = k;
            if (g.slot < 0) {
                if (nDelayed >= kMaxDelayed)
                    HostFatal("tracks", "%s: %s: more than %d delayed toggle groups", world, want, (int)kMaxDelayed);
                delayedGroup[nDelayed] = g.group;
                g.slot = nDelayed++;
            }
        }
    }
    for (unsigned int i = 0; i < ng; i++)   // a group is delayed as a whole: every target, one delay
        for (unsigned int j = 0; j < ng; j++)
            if (sRace.target[i].group == sRace.target[j].group && (sRace.target[i].delay != sRace.target[j].delay ||
                                                                   sRace.target[i].script != sRace.target[j].script ||
                                                                   sRace.target[i].rearm != sRace.target[j].rearm))
                HostFatal("tracks", "%s: %s: targets %u and %u of toggle group %u: delays %g and %g, scripts %#x and "
                          "%#x", world, want, i, j, sRace.target[i].group, (double)sRace.target[i].delay,
                          (double)sRace.target[j].delay, sRace.target[i].script, sRace.target[j].script);
    for (unsigned int i = 0; i < nt; i++)
        for (int k = 0; k < nDelayed; k++)
            if (delayedGroup[k] == sRace.trigger[i].group)
                sRace.trigger[i].slot = k;
    for (unsigned int i = 0; i < nt; i++)
        for (unsigned int j = 0; j < ng; j++)
            if (sRace.target[j].group == sRace.trigger[i].group)
                sRace.trigger[i].rearm = sRace.target[j].rearm;
    PcTracksSimClear(kPcTracksSimRace);     // round TN: LapBoost's and the delayed groups' state (the page)
    sRace.nDelayed = nDelayed;
    for (unsigned int i = 0; i < ntri; i++, p += 36)
        for (int k = 0; k < 9; k++)
            sRace.tri[i][k] = LeF(p + 4 * k);
    for (unsigned int i = 0; i < ncr; i++, p += kCrackedSize)
        PcTracksHitsAdd(Le32(p), Le32(p + 4), Le32(p + 8), LeF(p + 12));
    for (unsigned int i = 0; i < npk; i++, p += psize) {
        Pickup& k = sRace.pickup[i];
        memset(&k.where, 0, sizeof k.where);
        ReadBox(p, k.where.box);
        for (int a = 0; a < 3; a++)
            k.where.axisLen[a] = __builtin_sqrtf(k.where.box.axisLen2[a]);
        k.handle = Le32(p + 48);
        k.value = LeF(p + 52);
        k.flags = Le32(p + 56);
        for (int j = 0; j < 6; j++)
            k.where.world[j] = psize >= kPickupSize11 ? LeF(p + 60 + 4 * j) : 0.0f;
        k.where.test = psize >= kPickupSize11 ? Le32(p + 84) : (unsigned int)kTestPosition;
        k.part = psize >= kPickupSize15 ? (int)Le32(p + 88) : -1;
        for (int j = 0; j < 6; j++) {
            k.partBox[j] = k.part >= 0 ? LeF(p + 92 + 4 * j) : 0.0f;
            k.spinBox[j] = k.part >= 0 ? LeF(p + 116 + 4 * j) : 0.0f;
        }
        if (k.part < -1 || k.part >= 64 || (k.part >= 0 && k.where.test != kTestSphereBox))
            HostFatal("tracks", "%s: %s: pickup %u: part %d with test %u", world, want, i, k.part, k.where.test);
        if (k.where.test != kTestPosition && k.where.test != kTestSphereBox)
            HostFatal("tracks", "%s: %s: pickup %u: test %u", world, want, i, k.where.test);
        const unsigned int known = ver >= 12 ? kPickupDead | kPickupSpeed | kPickupTrick : kPickupDead;
        if ((k.flags & ~known) || (k.flags & kPickupSpeed && k.flags & kPickupTrick) || !(k.value > 0.0f))
            HostFatal("tracks", "%s: %s: pickup %u: flags %#x, value %g", world, want, i, k.flags, (double)k.value);
    }
    sRace.nPickups = (int)npk;
    p = buf + stepsAt + 4;
    for (unsigned int i = 0; i < nsteps; i++, p += kStepSize) {
        Step& st = sRace.step[i];
        st.left = (int)Le32(p);
        st.script = Le32(p + 4);
        st.handle = Le32(p + 8);
        if (st.left < (ver >= 26 ? -kAfterMax : 0) || st.left > 180)
            HostFatal("tracks", "%s: %s: countdown step %u: %d ticks left", world, want, i, st.left);
    }
    sRace.nSteps = (int)nsteps;
    unsigned int groups = 0;
    for (unsigned int i = 0; i < ng; i++)
        if (sRace.target[i].group >= groups)
            groups = sRace.target[i].group + 1;
    if (ver >= 27 && PcTracksMachinesLoad(buf + machinesAt, len - machinesAt, (int)nf, groups) != len - machinesAt)
        HostFatal("tracks", "%s: %s: the effect nodes' trailer (%u bytes at %u) does not read", world, want,
                  len - machinesAt, machinesAt);
    sRace.showoffClock = (int)clock;
    memcpy(sRace.medals, medals, sizeof sRace.medals);
    sRace.count = (int)n;
    sRace.nForces = (int)nf;
    sRace.nTriggers = (int)nt;
    sRace.nTargets = (int)ng;
    sRace.nTris = (int)ntri;
    sRace.lapPasses = (int)passes;
    sRace.lapLength = lap;
    sRace.lapMarker = marker;
    sRace.rules = rules;
    sRace.catchEarly = early;
    sRace.catchOffset = offset;
    if (rules & kRuleCatchup)
        HostLog("tracks", "%s: Tricky's catch-up, early distance %.1f cm, offset %.1f cm", world, early, offset);
    HostLog("tracks", "%s: %d reset volume(s) (%d triangle(s)), %d force(s), %d toggle trigger(s) for %d instance(s), "
            "lap gate %d pass(es) of %.0f cm, marker %.0f cm, rider rules %#x", world, sRace.count, sRace.nTris,
            sRace.nForces, sRace.nTriggers, sRace.nTargets, sRace.lapPasses, sRace.lapLength, sRace.lapMarker,
            sRace.rules);
    for (int k = 0; k < sRace.nTargets; k++)
        if (sRace.target[k].slot >= 0 || sRace.target[k].script != (unsigned int)kNoScript)
            HostLog("tracks", "%s: toggle group %u (target %d, instance %u/%u): its actions %.3f s (%d AI ticks) after "
                    "its first hit, start script %#x", world, sRace.target[k].group, k, sRace.target[k].handle >> 8,
                    sRace.target[k].handle & 0xFF, (double)sRace.target[k].delay, sRace.target[k].ticks,
                    sRace.target[k].script);
    if (sRace.nPickups || sRace.showoffClock)
        HostLog("tracks", "%s: %d pickup(s), Showoff's clock %d.%02d s", world, sRace.nPickups,
                sRace.showoffClock / 100, sRace.showoffClock % 100);
    if (sRace.medals[0])
        HostLog("tracks", "%s: Showoff's medals at %u / %u / %u points", world, sRace.medals[0], sRace.medals[1],
                sRace.medals[2]);
}

/** Leaving the track (PcTracksLeave): no volumes until the next world is picked. */
extern "C" void PcTracksRaceClear(void)
{
    PcTracksHitsClear();
    PcTracksSoundsClear();
    PcTracksMusicClear();
    PcTracksResetClear();
    PcTracksCatchupClear();
    PcTracksTubeCamClear();
    if (sRace.count || sRace.resets || sRace.nForces || sRace.nTargets || sRace.rules || sRace.airStarts)
        HostLog("tracks", "behaviours: %d reset(s), %d ZBoost move(s), %d wipeout(s) ended by ZBoost, %d LapBoost "
                "lift(s), %d finished rider(s) let through, %d door instance(s) opened, %d delayed toggle(s) started, "
                "%d lane(s) started in the air this visit", sRace.resets, sRace.snaps, sRace.unwipes, sRace.lapLifts,
                sRace.lapSkips, sRace.opened, sRace.delayStarts, sRace.airStarts);
    if (sRace.nPickups)
        HostLog("tracks", "pickups: %d of %d taken this visit", sRace.taken, sRace.nPickups);
    sRace.count = sRace.nForces = sRace.nTriggers = sRace.nTargets = sRace.lapPasses = sRace.nTris = 0;
    sRace.sphereVolumes = 0;
    sRace.nPickups = sRace.showoffClock = sRace.taken = sRace.pickupsChecked = 0;
    memset(sRace.medals, 0, sizeof sRace.medals);
    sRace.lapLength = sRace.lapMarker = 0.0f;
    sRace.rules = 0;
    sRace.catchEarly = sRace.catchOffset = 0.0f;
    sRace.resets = sRace.snaps = sRace.unwipes = sRace.opened = sRace.airStarts = sRace.lapLifts = sRace.lapSkips = 0;
    sRace.nDelayed = sRace.delayStarts = 0;
    sAnimGroundHit = 0;                       // round TS: the moving-ground marks and the start lanes' log
    memset(sMovingGround, 0, sizeof sMovingGround);
    memset(sStartLaneN, 0, sizeof sStartLaneN);
    PcTracksSimClear(kPcTracksSimRace);
    PcTracksMachinesClear();                // round OM5: SSX 2000's effect nodes (machines.cpp)
    memset(sRace.lapText, 0, sizeof sRace.lapText);
}

namespace {

/** Whether position @p p (cm) is inside volume @p v. */
int Inside(const ResetVolume& v, const float* p)
{
    float d[3] = {p[0] - v.centre[0], p[1] - v.centre[1], p[2] - v.centre[2]};
    for (int a = 0; a < 3; a++) {
        float t = d[0] * v.axis[a][0] + d[1] * v.axis[a][1] + d[2] * v.axis[a][2];
        if (t > v.axisLen2[a] || -t > v.axisLen2[a])
            return 0;
    }
    return 1;
}

/** The autopilot's pad of one AI tick, as its first run drove it (round T5F2). */
struct AutopilotTick {
    int tick;               ///< the AI tick it is for (-1: none)
    int held;               ///< 1 when the autopilot drove the pad in that tick
    float v[24];            ///< the pad values it wrote (cInputPad order)
};

const int kAutopilotRing = 256;                 ///< ticks kept (deeper than any rollback: checked each tick)
AutopilotTick sAutopilotRing[kAutopilotRing];

/**
 * Whether the autopilot is on: SSX3_TRACK_AUTOPILOT=1, read once (with the ring's reset). Round AP1: a release build
 * (SSX3_RELEASE_BUILD, host_build.py --clean or --build-id) ignores it: the switch is a development build's.
 */
int AutopilotOn()
{
    if (!sRace.autopilotRead) {
        const char* e = getenv("SSX3_TRACK_AUTOPILOT");
        sRace.autopilotRead = 1;
        for (int k = 0; k < kAutopilotRing; k++)
            sAutopilotRing[k].tick = -1;
#ifdef SSX3_RELEASE_BUILD
        sRace.autopilot = 0;
        if (e && *e)
            HostLog("tracks", "SSX3_TRACK_AUTOPILOT: ignored (a release build; the test switch is a development "
                    "build's)");
#else
        sRace.autopilot = e && !strcmp(e, "1");
        if (sRace.autopilot)
            HostLog("tracks", "SSX3_TRACK_AUTOPILOT: the input bot drives player 1 (a test switch)");
#endif
    }
    return sRace.autopilot;
}

/**
 * The autopilot's pad for slot @p slot's rider (game->AI->Players[slot], present) from the state as it is: the input
 * bot's values while the race is live; none once the rider has finished (the bot releases it), the race is over
 * (AIS_EndRace, cAI::isRaceFinished) or a replay plays or has played (cReplay::State 1-9, 13, 14: the results'
 * background replay), so the device pad (a pad script, or no input) drives the results (round FR1). The replay plays
 * its recorded input either way (it leaves the race's path with or without the autopilot: docs/online/RACE.md,
 * section 12). Its takes and let-gos are logged.
 * @return 1 when it holds the pad (@p v: its 24 values), 0 when it lets go
 */
int AutopilotDrive(cGame* game, int slot, float* v)
{
    const int replay = game->Replay ? game->Replay->State : 0;
    const bool replayed = (replay > 0 && replay < 10) || replay == 13 || replay == 14;
    if (replayed || game->AI->CurrentAIState == AIS_EndRace || game->AI->isRaceFinished() ||
        !PcNetGlueBot(game, static_cast<cRider*>(game->AI->Players[slot])->mAIIndex, v)) {
        if (sRace.autopilotHeld)
            HostLog("tracks", "autopilot: lets go of the pad at AI tick %d (AI state %d, replay state %d)",
                    game->AI->AITick, game->AI->CurrentAIState, replay);
        sRace.autopilotHeld = 0;
        return 0;
    }
    if (!sRace.autopilotHeld)
        HostLog("tracks", "autopilot: holds the pad from AI tick %d (replay state %d)", game->AI->AITick, replay);
    sRace.autopilotHeld = 1;
    return 1;
}

/**
 * The autopilot offline (hook tick_input): the local human's pad from the input bot, as the device pad
 * (SSX3_TRACK_AUTOPILOT=1), which pc/net/race.cpp samples next (AutopilotDrive says when it holds it). Round AP1:
 * with a net session (a client, a server, a replay viewer) the tick writes nothing: a client's session took the
 * autopilot's pad at the frame's top (PcTracksAutopilotPad) and its tick runs on that input, as on the server and in
 * the log's re-run; a re-simulated tick takes it from the race's input timeline.
 */
void Autopilot(cGame* game)
{
    if (!AutopilotOn() || PcNetSessionOn())
        return;
    cInputPad* dev = SSXApp ? SSXApp->InputPads[0] : 0;
    // round MR2: the local slot's player (SSX3_RACE_SLOT); Players[0] is slot 0's: it steered another slot's rider
    const int local = PcRaceLocalSlot() > 0 && game->AI && PcRaceLocalSlot() < game->AI->NumberOfPlayersAllocated
                          ? PcRaceLocalSlot() : 0;
    if (!dev || !game->AI || !game->AI->Players[local])
        return;
    // The input bot keeps counters of its own (pc/net/netglue.cpp: the server's, which never rolls back), so a
    // re-simulated tick replays the pad its first run drove, as a recorded human pad is replayed; computed again,
    // the bot's two-seconds-slow jump fired in another tick of the re-simulation (FREESTYLE.md 6.2).
    if (PcRollbackRingTicks() >= kAutopilotRing)
        HostFatal("tracks", "rollback depth %d ticks: the autopilot keeps %d", PcRollbackRingTicks(), kAutopilotRing);
    const int tick = game->AI->AITick;
    AutopilotTick& rec = sAutopilotRing[(unsigned int)tick % kAutopilotRing];
    if (PcRollbackResimulating() && rec.tick == tick) {
        for (int k = 0; rec.held && k < 24 && k < dev->NumButtons; k++)
            dev->Buttons[k].Value = rec.v[k];
        return;
    }
    rec.tick = tick;
    rec.held = 0;
    float v[24];
    if (!AutopilotDrive(game, local, v))
        return;
    rec.held = 1;
    for (int k = 0; k < 24; k++)
        rec.v[k] = v[k];
    for (int k = 0; k < 24 && k < dev->NumButtons; k++)
        dev->Buttons[k].Value = v[k];
}

/** The instance record of handle @p handle (index << 8 | section) in the loaded world, or 0 (not resident). */
tInstanceRecord* InstanceOf(cGame* game, unsigned int handle)
{
    cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    if (!wc || !wc->mp_DataHeader || !wc->m_pSectionCacheTable || (handle & 0xFF) >= wc->mp_DataHeader->m_uiNumSections)
        return 0;
    cWorldCacheTable* t = wc->m_pSectionCacheTable[handle & 0xFF];
    if (!t)
        return 0;
    const tWorldCacheDataTable& d = t->m_pCacheTable[kBxStreamData_Instance];
    if (!d.m_pDataTag || (handle >> 8) >= d.m_uiNumTag || !d.m_pDataTag[handle >> 8].m_bfuiMemLoc)
        return 0;
    return (tInstanceRecord*)(unsigned long)(d.m_pDataTag[handle >> 8].m_bfuiMemLoc << 2);
}

/**
 * Whether @p rec plays an animation its world script started (IR 1.7, COMPILER.md 15): its active node is an
 * AnimObject, AnimDelta or AnimCombo (SSX 3's own nodes, in the rollback set) that has not completed.
 */
static int Animating(const tInstanceRecord* rec)
{
    cInstanceNode* n = rec ? rec->m_pActiveNode : 0;
    return n && (n->isType(ATYPE_ANIMOBJECT) || n->isType(ATYPE_ANIMDELTA) || n->isType(ATYPE_ANIMCOMBO)) &&
           !n->isComplete();
}

/**
 * Whether toggle group @p group is open: every target's action bits are clear (the instance records are the state);
 * a kActAnim target is open while it animates (Animating).
 */
int GroupOpen(cGame* game, unsigned int group)
{
    int any = 0;
    for (int k = 0; k < sRace.nTargets; k++) {
        const Target& g = sRace.target[k];
        if (g.group != group)
            continue;
        const tInstanceRecord* rec = InstanceOf(game, g.handle);
        if (g.actions & kActAnim) {
            if (!Animating(rec))
                return 0;
            any = 1;
            continue;
        }
        int mask = ((g.actions & kActHide) ? kInstDrawn : 0) | ((g.actions & kActNoCollision) ? kInstCollides : 0);
        if (rec && (rec->m_iFlags & mask))
            return 0;
        any = 1;
    }
    return any;
}

/**
 * Applies toggle group @p group's actions to its instance records (trigger @p t, rider @p who: the log's).
 * @return the instance records it changed (0: the group was already applied)
 */
int ApplyGroup(cGame* game, unsigned int group, int t, int who)
{
    int changed = 0;
    for (int k = 0; k < sRace.nTargets; k++) {
        const Target& g = sRace.target[k];
        tInstanceRecord* rec = g.group == group ? InstanceOf(game, g.handle) : 0;
        int mask = ((g.actions & kActHide) ? kInstDrawn : 0) | ((g.actions & kActNoCollision) ? kInstCollides : 0);
        if (!rec || !(rec->m_iFlags & mask))
            continue;
        rec->m_iFlags &= ~mask;
        changed++;
        if (!PcRollbackResimulating()) {
            sRace.opened++;
            HostLog("tracks", "trigger %d (rider %d): instance %u/%u: flags &= ~0x%x (toggle group %u)", t, who,
                    g.handle >> 8, g.handle & 0xFF, mask, g.group);
        }
    }
    return changed;
}

/**
 * Toggle group @p group starts (its first hit; version 18): its start script runs once, as SSX 2000's apply record
 * (0x123304) runs the applied effect at once on its instance (Elysium's iris: AnimDelta and its signal, opening it).
 * The script is the world's own (unbound; its calls name their instances), run through cWScriptMan::runScript1 on
 * the group's first target, so the nodes it makes are game memory (the rollback set); a re-simulated tick runs it
 * again from the restored memory.
 *
 * Its MakeMeshAnim (a breakable's debris, round T7G) reads the hit's contact from cWScriptMan::CollideInfo, as a
 * collide script's does (doOnCollideScript): SSX 2000's effect player copies the hitting rider's 64-byte contact
 * (0x122ca8: +80, the same tCollideInfo) and its cMeshAnim throws the twin along the contact's direction x |speed| x
 * 0.8 (0x12d68c). The trigger box gives no surface, so the contact is rider @p r's motion: its position, its
 * velocity's direction, the reflection back along it and its speed as the closing speed [I: a head-on contact].
 * The pointers are restored after the script (retail's point at the rider's own, which outlives the call).
 *
 * Its AddRoller (round T7Q: Mesa's rolling pipes, OG's Roller behind its speed test) reads the hit from
 * cWScriptMan::IntersectInfo as well, as a collide script's does: the instance and the sphere tree of the mesh hit
 * (cRollerModifier's constructor copies the tree, its centre of mass and inertia). The trigger names no mesh, so
 * the intersect is mesh 0's tree of the instance's own collision (a sphere-tree record, method 3: the tree
 * intersect_instanceIntersect would report), as cRollerModifier's replay constructor takes it; with no such record
 * IntersectInfo stays the caller's (0), and the compiler gives every AddRoller target its own sphere trees.
 */
void StartGroup(cGame* game, unsigned int group, int t, int who, const cRider* r)
{
    PcTracksMachinesGroup(game, group);     // round OM5: the group's effect node ops (machines.cpp)
    for (int k = 0; k < sRace.nTargets; k++) {
        const Target& g = sRace.target[k];
        if (g.group != group || g.script == (unsigned int)kNoScript)
            continue;
        tInstanceRecord* rec = InstanceOf(game, g.handle);
        if (!rec || !sRaceWScriptMan)
            return;
        int id = (int)g.script;
        tCollideInfo contact;
        memset((void*)&contact, 0, sizeof(contact));
        tCollideInfo* savedContact = sRaceWScriptMan->CollideInfo;
        if (r) {
            const t4Vector& v = r->mVelocity;
            float sp = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
            float inv = sp > 0.0f ? 1.0f / sp : 0.0f;
            contact.Pos = r->mPosition;
            contact.Direct.x = v.x * inv;
            contact.Direct.y = v.y * inv;
            contact.Direct.z = v.z * inv;
            contact.Reflect.x = -contact.Direct.x;
            contact.Reflect.y = -contact.Direct.y;
            contact.Reflect.z = -contact.Direct.z;
            contact.Vel = sp;
            sRaceWScriptMan->CollideInfo = &contact;
        }
        tIntersectInfo hit;
        memset((void*)&hit, 0, sizeof(hit));
        tIntersectInfo* savedHit = sRaceWScriptMan->IntersectInfo;
        const tCollideRecord* cr = rec->m_pCollideRecord;
        tSphTreeList* trees = cr && cr->Method == CR_SphereTree && game->World ?
                              (tSphTreeList*)(unsigned long)game->World->getPolyModelInfo(rec) : 0;
        if (trees && trees->NumMesh > 0) {
            hit.Ipos = contact.Pos;
            hit.Inorm = contact.Reflect;
            hit.HitType = 1;
            hit.SphTree = (bxSphereTree*)trees->getMeshTree(0);
            hit.Stype = -1;
            hit.Inst = rec;
            sRaceWScriptMan->IntersectInfo = &hit;
        }
        sRaceWScriptMan->runScript1(&id, rec);
        sRaceWScriptMan->CollideInfo = savedContact;
        sRaceWScriptMan->IntersectInfo = savedHit;
        if (!PcRollbackResimulating())
            HostLog("tracks", "trigger %d (rider %d): toggle group %u starts: script %#x on instance %u/%u", t, who,
                    group, g.script, g.handle >> 8, g.handle & 0xFF);
        return;
    }
}

/**
 * The delayed groups' state of AI tick @p tick (DelayTick): the last tick's carried on, or no group hit when the entry
 * is of another tick (the race's first tick, a restart).
 */
DelayTick* DelayState(int tick)
{
    DelayTick& cur = Sim().delay;
    if (!(cur.tick == tick - 1 && tick > 0))
        for (int k = 0; k < kMaxDelayed; k++)
            cur.hit[k] = -1;
    cur.tick = tick;
    return &cur;
}

/**
 * Whether rider @p r passes trigger @p tr's speed test (version 19; SSX 2000's record 4, 0x12321c: the rider's +224,
 * the length of its velocity +208, against the least / greatest speed; an untested trigger passes).
 */
int SpeedOk(const Trigger& tr, const cRider* r)
{
    if (tr.speedMin <= 0.0f && tr.speedMax <= 0.0f)
        return 1;
    const t4Vector& v = r->mVelocity;
    const float sp = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    return !(tr.speedMin > 0.0f && sp < tr.speedMin) && !(tr.speedMax > 0.0f && tr.speedMax < sp);
}

/**
 * The toggles: a rider inside a trigger box (and passing its speed test, version 19) applies its group's actions to
 * the group's instance records. A delayed group (version 18) only records the AI tick of its first hit; its actions
 * apply on the tick its delay ends (SSX 2000's effect player waking from its wait: DelayTicks after the hit), whoever
 * is where then.
 */
void Toggles(cGame* game, cAI* ai)
{
    DelayTick* dt = sRace.nDelayed ? DelayState(ai->AITick) : 0;
    for (int t = 0; t < sRace.nTriggers; t++) {
        const Trigger& tr = sRace.trigger[t];
        if (tr.slot >= 0 && (!dt || (dt->hit[tr.slot] >= 0 &&
                                     !(tr.rearm > 0 && ai->AITick - dt->hit[tr.slot] >= tr.rearm))))
            continue;               // a delayed group already started: later hits do nothing (its trigger is dead);
                                    // a rearmed one (version 24: SSX 2000's button, its Debounce) until its rearm
                                    // has passed
        int who = -1;
        for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6 && who < 0; i++) {
            const cRider* r = ai->Riders[i];
            const float p[3] = {r ? r->mPosition.x : 0.0f, r ? r->mPosition.y : 0.0f, r ? r->mPosition.z : 0.0f};
            if (r && Inside(tr.box, p) && SpeedOk(tr, r))
                who = i;
        }
        if (who < 0)
            continue;
        if (tr.slot < 0) {
            if (ApplyGroup(game, tr.group, t, who))
                StartGroup(game, tr.group, t, who, ai->Riders[who]);
            continue;
        }
        dt->hit[tr.slot] = ai->AITick;
        StartGroup(game, tr.group, t, who, ai->Riders[who]);
        if (!PcRollbackResimulating()) {
            sRace.delayStarts++;
            HostLog("tracks", "trigger %d (rider %d): toggle group %u starts at AI tick %d (its actions on its delay)",
                    t, who, tr.group, ai->AITick);
        }
    }
    for (int k = 0; dt && k < sRace.nTargets; k++) {
        const Target& g = sRace.target[k];
        if (g.slot >= 0 && dt->hit[g.slot] >= 0 && ai->AITick >= dt->hit[g.slot] + g.ticks)
            ApplyGroup(game, g.group, -1, -1);
    }
}

/**
 * The countdown's steps (version 24; round OM, SSX 2000's start lights: OG.md 29.4): while the AI counts down
 * (AIS_Countdown, its OnGainState run: the tick the state is set, CountdownTicksLeft is still 0), the step of the least
 * ticks left at or over the countdown's (CountdownTicksLeft, read before this tick's cAI::update: 179 .. 1,
 * OnGainState's 180 less its first OnUpdate; 0 on the tick the gate opens, AIS_Race before its OnGainState) runs its
 * world script, every tick (its Signal 301 sets the lights' frame: running it
 * again changes nothing, so a re-simulated tick and a late join show the same frame). Runs as StartGroup's script
 * does (cWScriptMan::runScript1 on the step's instance record); the nodes it touches are game memory.
 * Version 26 (round OM2, OG.md 31.5): after the gate's tick, while the AI races (AIS_Race), the step of the greatest
 * ticks after the gate at or under the race clock (EventTimerTick: cRaceHandler::OnUpdate counts it from the pre-race's
 * 0, one a race tick; game memory, in the rollback set) runs every tick the same way: SSX 2000's TexFlip ends 4.5 s
 * after the lights' last frame and the lights go off (frame 0) for the rest of the race.
 */
void Countdown(cGame* game, cAI* ai)
{
    int left;
    if (ai->CurrentAIState == AIS_Countdown && ai->PreviousAIState == AIS_Countdown)
        left = ai->CountdownTicksLeft;
    else if (ai->CurrentAIState == AIS_Race && ai->PreviousAIState == AIS_Countdown)
        left = 0;                   // the gate opened (cGFGateState::update's next state set AIS_Race this tick)
    else if (ai->CurrentAIState == AIS_Race)
        left = -(ai->EventTimerTick > 0 ? ai->EventTimerTick : 0) - 1;     // after the gate: below every step at 0
    else
        return;
    if (!sRace.nSteps || !sRaceWScriptMan)
        return;
    const Step* best = 0;
    for (int k = 0; k < sRace.nSteps; k++) {
        const Step& st = sRace.step[k];
        if (left >= 0 ? st.left >= left && (!best || st.left < best->left)
                      : st.left < 0 && -st.left <= -left - 1 && (!best || st.left < best->left))
            best = &st;
    }
    tInstanceRecord* rec = best ? InstanceOf(game, best->handle) : 0;
    if (!rec)
        return;
    int id = (int)best->script;
    sRaceWScriptMan->runScript1(&id, rec);
    if (!PcRollbackResimulating() && (left == best->left || (left + 1 == best->left && left % 60 == 59) ||
                                      (left < 0 && -left - 1 == -best->left)))
        HostLog("tracks", "countdown %d: script %#x on instance %u/%u", best->left, best->script, best->handle >> 8,
                best->handle & 0xFF);
}

int LapsOn(void);

/**
 * Tricky's lap counter (rider +276) of rider @p r: the laps still to ride plus one, dropping by one at each pass of
 * the lap marker. Read from the lowest distance left so far (track_path_dist adds the laps still to ride), a rider
 * field in the rollback set, as of the last AI tick. @return 0 .. the passes; 0 after the last pass of the marker
 */
int TrickyCounter(const cRider* r)
{
    const int c = (int)__builtin_floorf((r->MinDistanceLeft - sRace.lapMarker) / sRace.lapLength) + 1;
    return c < 0 ? 0 : c > sRace.lapPasses ? sRace.lapPasses : c;
}

/** The squared distance from @p p to triangle @p t (9 floats): the closest point by its Voronoi region (float32). */
float TriDist2(const float* p, const float* t)
{
    const float ab[3] = {t[3] - t[0], t[4] - t[1], t[5] - t[2]};
    const float ac[3] = {t[6] - t[0], t[7] - t[1], t[8] - t[2]};
    const float ap[3] = {p[0] - t[0], p[1] - t[1], p[2] - t[2]};
    const float bp[3] = {p[0] - t[3], p[1] - t[4], p[2] - t[5]};
    const float cp[3] = {p[0] - t[6], p[1] - t[7], p[2] - t[8]};
    const float d1 = ab[0] * ap[0] + ab[1] * ap[1] + ab[2] * ap[2], d2 = ac[0] * ap[0] + ac[1] * ap[1] + ac[2] * ap[2];
    const float d3 = ab[0] * bp[0] + ab[1] * bp[1] + ab[2] * bp[2], d4 = ac[0] * bp[0] + ac[1] * bp[1] + ac[2] * bp[2];
    const float d5 = ab[0] * cp[0] + ab[1] * cp[1] + ab[2] * cp[2], d6 = ac[0] * cp[0] + ac[1] * cp[1] + ac[2] * cp[2];
    const float vc = d1 * d4 - d3 * d2, vb = d5 * d2 - d1 * d6, va = d3 * d6 - d5 * d4;
    float q[3];
    if (d1 <= 0.0f && d2 <= 0.0f) {
        q[0] = t[0], q[1] = t[1], q[2] = t[2];
    } else if (d3 >= 0.0f && d4 <= d3) {
        q[0] = t[3], q[1] = t[4], q[2] = t[5];
    } else if (d6 >= 0.0f && d5 <= d6) {
        q[0] = t[6], q[1] = t[7], q[2] = t[8];
    } else if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        const float k = d1 / (d1 - d3);
        q[0] = t[0] + k * ab[0], q[1] = t[1] + k * ab[1], q[2] = t[2] + k * ab[2];
    } else if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        const float k = d2 / (d2 - d6);
        q[0] = t[0] + k * ac[0], q[1] = t[1] + k * ac[1], q[2] = t[2] + k * ac[2];
    } else if (va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f) {
        const float k = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        q[0] = t[3] + k * (t[6] - t[3]), q[1] = t[4] + k * (t[7] - t[4]), q[2] = t[5] + k * (t[8] - t[5]);
    } else {
        const float den = va + vb + vc;
        if (den == 0.0f) {                  // a degenerate triangle: its nearest corner
            const float* c[3] = {ap, bp, cp};
            float best = -1.0f;
            for (int k = 0; k < 3; k++) {
                const float e = c[k][0] * c[k][0] + c[k][1] * c[k][1] + c[k][2] * c[k][2];
                best = best < 0.0f || e < best ? e : best;
            }
            return best;
        }
        const float v = vb / den, w = vc / den;
        q[0] = t[0] + ab[0] * v + ac[0] * w, q[1] = t[1] + ab[1] * v + ac[1] * w, q[2] = t[2] + ab[2] * v + ac[2] * w;
    }
    const float e[3] = {p[0] - q[0], p[1] - q[1], p[2] - q[2]};
    return e[0] * e[0] + e[1] * e[1] + e[2] * e[2];
}

/** Whether position @p p touches reset volume @p v: inside its box and, for a mesh volume, within its reach of one of
 *  its triangles (Tricky tests the rider against the mesh: RECON_MEGAPLEX.md 1.1). */
int Touches(const ResetVolume& v, const float* p)
{
    if (!Inside(v, p))
        return 0;
    if (!v.ntri)
        return 1;
    for (int k = 0; k < v.ntri; k++)
        if (TriDist2(p, sRace.tri[v.tri0 + k]) <= v.reach2)
            return 1;
    return 0;
}

/**
 * Tricky's rider body as its static-object query tests it (round T5F15; TRICKY.md 42): the bounding sphere and the 18
 * joint spheres 0x236050 / 0x2361b0 build on rider +1136, in SSX 3's skeleton. The bounding sphere is centred midway
 * between the thighs (joint spheres 8 and 9), radius kRiderSphere x the character's scale. The joints, by Tricky's
 * index: 0 the upper back (25 cm), 1 the head (20), 2 / 3 the biceps, 4 / 5 the forearms (15), 6 / 7 the hands (10),
 * 8 / 9 the thighs (25), 10 / 11 the calves (20), 12 / 13 the feet (30), 14-17 the board (20): the feet's midpoint
 * +- 70 and +- 45 cm along the line between the feet. SSX 3's sphere tree (cRiderSphereTree, the same class) holds the
 * spine, head, arms, thighs and shins with Tricky's radii (cRider::loadRider: lowerspine 25, head 20, the arms 15,
 * the thighs 25, the shins 20); the hands and feet are the rider's own skeleton indices (LHandSkelIndex,
 * RHandSkelIndex, the legs' FootSkelIndex) in the same bone poses.
 */
struct TrickyBody {
    float c[3];             ///< the bounding sphere's centre (world cm)
    float r;                ///< its radius (cm)
    float s[18][4];         ///< the joint spheres: centre (world cm), radius
    float lo[3], hi[3];     ///< the body box (0x236758): the centre grown by every joint sphere
};

enum {
    kJointsAll = 0x3FFFF,   ///< Tricky's mask -1 (motion states 1 / 2, the air and the ground: 0x108378, 0x10a0d8)
    kJointsRail = 0x3,      ///< mask 3 (motion state 3, a rail: 0x10c000): the upper back and the head
    kJointsWipeout = 0xFC3, ///< mask 0x31d310 (motion state 5, a wipeout: 0x10c7d8): back, head, hands, thighs, calves
};

/** The sphere tree's sphere @p k (SSX 3's index) as Tricky's joint @p j of @p b, radius @p rad. */
int TreeJoint(TrickyBody& b, int j, const cRiderSphereTree* t, int k, float rad)
{
    if (k >= t->listLen)
        return 0;
    const tSphereList& sp = t->sphList[k];
    b.s[j][0] = sp.cen.x, b.s[j][1] = sp.cen.y, b.s[j][2] = sp.cen.z, b.s[j][3] = rad;
    return 1;
}

/** The bone pose @p bone of tree @p t as Tricky's joint @p j of @p b, radius @p rad. */
int BoneJoint(TrickyBody& b, int j, const cRiderSphereTree* t, int bone, float rad)
{
    if (bone < 0 || !t->bonePoses)
        return 0;
    const t4Vector& p = t->bonePoses[bone].P;
    b.s[j][0] = p.x, b.s[j][1] = p.y, b.s[j][2] = p.z, b.s[j][3] = rad;
    return 1;
}

/** Rider @p r's Tricky body @p b as it stands after its last update. @return 0 without a tree or its bones */
int TrickyBodyOf(cRider* r, TrickyBody& b)
{
    const cRiderSphereTree* t = r->mSphereTree;
    if (!t)
        return 0;
    // SSX 3's tree order (cRider::loadRider): lowerspine, head, bicepleft, forearmleft, bicepright, forearmright,
    // thighleft, shinleft, thighright, shinright
    if (!TreeJoint(b, 0, t, 0, 25.0f) || !TreeJoint(b, 1, t, 1, 20.0f) || !TreeJoint(b, 2, t, 2, 15.0f) ||
        !TreeJoint(b, 3, t, 4, 15.0f) || !TreeJoint(b, 4, t, 3, 15.0f) || !TreeJoint(b, 5, t, 5, 15.0f) ||
        !TreeJoint(b, 8, t, 6, 25.0f) || !TreeJoint(b, 9, t, 8, 25.0f) || !TreeJoint(b, 10, t, 7, 20.0f) ||
        !TreeJoint(b, 11, t, 9, 20.0f) || !BoneJoint(b, 6, t, r->LHandSkelIndex, 10.0f) ||
        !BoneJoint(b, 7, t, r->RHandSkelIndex, 10.0f) || !BoneJoint(b, 12, t, r->LeftLeg.FootSkelIndex, 30.0f) ||
        !BoneJoint(b, 13, t, r->RightLeg.FootSkelIndex, 30.0f))
        return 0;
    float mid[3], d[3];
    for (int k = 0; k < 3; k++) {
        mid[k] = (b.s[12][k] + b.s[13][k]) * 0.5f;
        d[k] = b.s[12][k] - b.s[13][k];
    }
    const float len = __builtin_sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    const float off[4] = {70.0f, -70.0f, 45.0f, -45.0f};
    for (int j = 0; j < 4; j++) {
        for (int k = 0; k < 3; k++)
            b.s[14 + j][k] = mid[k] + (len > 0.0f ? d[k] / len : 0.0f) * off[j];
        b.s[14 + j][3] = 20.0f;
    }
    cBECharacterInterface* ch = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    b.r = kRiderSphere * ch->getScale(r->mAIIndex);
    for (int k = 0; k < 3; k++)
        b.c[k] = b.lo[k] = b.hi[k] = (b.s[8][k] + b.s[9][k]) * 0.5f;
    for (int j = 0; j < 18; j++)
        for (int k = 0; k < 3; k++) {
            if (b.s[j][k] - b.s[j][3] < b.lo[k])
                b.lo[k] = b.s[j][k] - b.s[j][3];
            if (b.s[j][k] + b.s[j][3] > b.hi[k])
                b.hi[k] = b.s[j][k] + b.s[j][3];
        }
    return 1;
}

/** Tricky's joints for SSX 3 motion state @p ms (TRICKY.md 42): 0 for a state whose update makes no object test. */
unsigned int TrickyJoints(int ms)
{
    switch (ms) {
    case MS_Ground:
    case MS_Air:
        return kJointsAll;
    case MS_Railslide:
    case MS_Handplant:      // [I] no Tricky counterpart: SSX 3's handplant starts on a rail or a lip, as the rail's
        return kJointsRail;
    case MS_Wipeout:
        return kJointsWipeout;
    default:
        return 0;           // MS_Static: the reset itself
    }
}

/** Whether point @p q (on the plane of triangle @p t with normal @p n) lies inside the triangle (0x23b6b0). */
int InTri(const float* q, const float* t, const float* n)
{
    for (int e = 0; e < 3; e++) {
        const float* a = t + 3 * e;
        const float* b = t + 3 * ((e + 1) % 3);
        const float u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
        const float w[3] = {q[0] - a[0], q[1] - a[1], q[2] - a[2]};
        const float x[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
        if (x[0] * n[0] + x[1] * n[1] + x[2] * n[2] < 0.0f)
            return 0;
    }
    return 1;
}

/**
 * Tricky's sphere-tree triangle test (one-sided 0x237480, two-sided 0x237d50) for body @p b with joints @p joints:
 * the bounding sphere's centre lies in front of the plane (either side when @p sided is 2: the normal is then turned
 * to it) within its radius, and the sphere reaches the triangle; then one of the joint spheres in the mask lies less
 * than its radius in front of the plane (any depth behind it) and its projection is inside the triangle or the sphere
 * reaches an edge or a corner.
 */
int TriHit(const TrickyBody& b, unsigned int joints, const float* t, int sided)
{
    const float u[3] = {t[3] - t[0], t[4] - t[1], t[5] - t[2]};
    const float w[3] = {t[6] - t[0], t[7] - t[1], t[8] - t[2]};
    float n[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
    const float len = __builtin_sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (!(len > 0.0f))
        return 0;
    for (int k = 0; k < 3; k++)
        n[k] /= len;
    float d = (b.c[0] - t[0]) * n[0] + (b.c[1] - t[1]) * n[1] + (b.c[2] - t[2]) * n[2];
    if (sided == 2 && d < 0.0f) {
        d = -d;
        n[0] = -n[0], n[1] = -n[1], n[2] = -n[2];
    }
    if (d < 0.0f || d > b.r || TriDist2(b.c, t) > b.r * b.r)
        return 0;
    for (int j = 0; j < 18; j++) {
        if (!(joints & (1u << j)))
            continue;
        const float* s = b.s[j];
        const float dj = (s[0] - t[0]) * n[0] + (s[1] - t[1]) * n[1] + (s[2] - t[2]) * n[2];
        if (!(dj < s[3]))
            continue;
        const float q[3] = {s[0] - n[0] * dj, s[1] - n[1] * dj, s[2] - n[2] * dj};
        if (InTri(q, t, n) || TriDist2(s, t) < s[3] * s[3])
            return 1;
    }
    return 0;
}

/**
 * Tricky's box test for the static query (0x238640 -> 0x23b6e8): the bounding sphere alone (the joint loop repeats
 * it), through a face of volume @p v's object box: inside the box on two axes (inclusive) and within the radius of
 * the third's faces. A plane's zero half extent is a face like any other.
 */
int BoxHit(const ResetVolume& v, const TrickyBody& b)
{
    const float d[3] = {b.c[0] - v.obCentre[0], b.c[1] - v.obCentre[1], b.c[2] - v.obCentre[2]};
    int out = -1;
    float s[3];
    for (int a = 0; a < 3; a++) {
        s[a] = AbsF(d[0] * v.obAxis[a][0] + d[1] * v.obAxis[a][1] + d[2] * v.obAxis[a][2]);
        if (s[a] > v.obHalf[a]) {
            if (out >= 0)
                return 0;   // beyond an edge or a corner: no pass hits
            out = a;
        }
    }
    return out < 0 || s[out] <= v.obHalf[out] + b.r;
}

/**
 * Whether rider body @p b with joints @p joints reaches reset volume @p v by Tricky's static-object query (0x125088 ->
 * 0x25b878 -> 0x25bf48): the body box overlaps the object's world box (strict), then its box or triangles.
 */
int TrickyTouches(const ResetVolume& v, const TrickyBody& b, unsigned int joints)
{
    if (!joints)
        return 0;
    for (int k = 0; k < 3; k++) {
        const float half = AbsF(v.axis[k][k]);
        if (!(b.hi[k] > v.centre[k] - half && b.lo[k] < v.centre[k] + half))
            return 0;
    }
    if (v.test == kTestSphereBox)
        return BoxHit(v, b);
    for (int k = 0; k < v.ntri; k++)
        if (TriHit(b, joints, sRace.tri[v.tri0 + k], v.sided))
            return 1;
    return 0;
}

/**
 * Tricky's rider body as the forces see it (round R2E; TRICKY.md 23): the sphere Boost and ZBoost test, and the box
 * the sweep-and-prune pairs it by. Tricky builds its rider body (rider +1136) from 18 joint spheres: the sphere's
 * centre is a midpoint of two body joints (0x2361b0), its radius kRiderSphere x the character's scale (0x236050), and
 * the box grows from that centre by every joint sphere (0x236758). SSX 3's rider sphere tree (cRiderSphereTree, the
 * same class grown to 20 spheres) gives the port's rider the same: its bound centre (a body bone) and its spheres;
 * the scale is the character's (cBECharacterInterface::getScale, which also sizes its model).
 */
struct RiderBody {
    float c[3];             ///< the sphere's centre (world cm)
    float r;                ///< its radius (cm)
    float lo[3], hi[3];     ///< the body box (world cm)
};

/** Rider @p r's body (@p b) from its sphere tree, as it stands after its last update. @return 0 without a tree */
int Body(cRider* r, RiderBody& b)
{
    const cRiderSphereTree* t = r->mSphereTree;
    if (!t)
        return 0;
    const float c[3] = {t->boundCen.x, t->boundCen.y, t->boundCen.z};
    cBECharacterInterface* ch = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    b.r = kRiderSphere * ch->getScale(r->mAIIndex);
    for (int k = 0; k < 3; k++)
        b.c[k] = b.lo[k] = b.hi[k] = c[k];
    for (int i = 0; i < t->listLen && i < 20; i++) {
        const tSphereList& sp = t->sphList[i];
        const float q[3] = {sp.cen.x, sp.cen.y, sp.cen.z};
        for (int k = 0; k < 3; k++) {
            if (q[k] - sp.rad < b.lo[k])
                b.lo[k] = q[k] - sp.rad;
            if (q[k] + sp.rad > b.hi[k])
                b.hi[k] = q[k] + sp.rad;
        }
    }
    return 1;
}

/**
 * Tricky's sphere against an object's box (0x23b6e8, in the box's own frame): the sphere reaches it through a face
 * only, the centre within the box on the other two axes and within the radius of the face (depth > 0); a centre beyond
 * an edge or a corner misses (the box is not rounded). @return 1 when sphere @p b reaches force @p f's box
 */
int SphereBox(const Force& f, const RiderBody& b)
{
    const float d[3] = {b.c[0] - f.box.centre[0], b.c[1] - f.box.centre[1], b.c[2] - f.box.centre[2]};
    float s[3];
    int out = -1;           // the one axis the centre is outside the box on, -1 none
    for (int a = 0; a < 3; a++) {
        if (!(f.axisLen[a] > 0.0f))
            return 0;
        s[a] = AbsF(d[0] * f.box.axis[a][0] + d[1] * f.box.axis[a][1] + d[2] * f.box.axis[a][2]) / f.axisLen[a];
        if (s[a] > f.axisLen[a]) {
            if (out >= 0)
                return 0;   // beyond an edge or a corner
            out = a;
        }
    }
    return out < 0 || s[out] < f.axisLen[out] + b.r;
}

/** The sphere against a mesh force's triangles (0x25d3d8 / 0x236bb8: within the radius of one). */
int SphereMesh(const Force& f, const RiderBody& b)
{
    const float r2 = b.r * b.r;
    for (int k = 0; k < f.box.ntri; k++)
        if (TriDist2(b.c, sRace.tri[f.box.tri0 + k]) < r2)
            return 1;
    return 0;
}

/**
 * Whether force @p f acts on a rider at @p p with body @p b (@p body 0: none read): Tricky's sweep-and-prune pairs the
 * body box with the object's world box (each node's list, node +112); LapBoost takes the pairs, Boost and ZBoost then
 * test the sphere against the object (0x13aad0: depth > 0). A member before version 8: the position in the box.
 */
int Acts(const Force& f, const float* p, const RiderBody& b, int body)
{
    if (f.test == kTestPosition)
        return Inside(f.box, p);
    if (!body)
        return 0;
    for (int k = 0; k < 3; k++)
        if (b.hi[k] < f.world[k] || b.lo[k] > f.world[3 + k])
            return 0;
    if (f.test == kTestBounds)
        return 1;
    return f.test == kTestSphereBox ? SphereBox(f, b) : SphereMesh(f, b);
}

/**
 * Pickup @p g's box while its part turns (round T5F6; TRICKY.md 32). Tricky's per-object test (0x25bf48) moves the
 * rider into each model object's matrix; while the object's node is an animation (node type bit 8: a gem's
 * AnimObject spin) an animated object's matrix is its live part matrix (0x1998d0), so the box turns with the
 * snowflake, and the pairing (0x25b878) then uses a cube around the instance's position instead of its rest box. In
 * the port the spin is SSX 3's cAnimObjectNode, whose animation matrices (cAnimNode::getAnimMat: the part's world
 * matrix at the node's time, as SSX 3 draws and collides it) give the part's frame. @p out gets the box and cube.
 * @return 1 when the part turns (@p out set), 0 for the rest pose (g.where)
 */
int SpinWhere(const Pickup& g, tInstanceRecord* rec, Force* out)
{
    cInstanceNode* node = rec ? rec->m_pActiveNode : 0;
    const tModelRecord* model = rec ? rec->m_Model : 0;
    if (g.part < 0 || !node || !model || g.part >= model->m_iNumMeshes || !node->hasAnimMats())
        return 0;
    const t4Matrix* m = node->getAnimMat(g.part);
    if (!m)
        return 0;
    *out = g.where;
    float c[3], half[3];
    for (int a = 0; a < 3; a++) {
        c[a] = (g.partBox[a] + g.partBox[3 + a]) * 0.5f;
        half[a] = (g.partBox[3 + a] - g.partBox[a]) * 0.5f;
    }
    const float* row[4] = {&m->row[0].x, &m->row[1].x, &m->row[2].x, &m->row[3].x};
    for (int j = 0; j < 3; j++)
        out->box.centre[j] = row[3][j] + c[0] * row[0][j] + c[1] * row[1][j] + c[2] * row[2][j];
    for (int a = 0; a < 3; a++) {
        for (int j = 0; j < 3; j++)
            out->box.axis[a][j] = row[a][j] * half[a];
        out->box.axisLen2[a] = out->box.axis[a][0] * out->box.axis[a][0] + out->box.axis[a][1] * out->box.axis[a][1] +
                               out->box.axis[a][2] * out->box.axis[a][2];
        out->axisLen[a] = __builtin_sqrtf(out->box.axisLen2[a]);
    }
    for (int j = 0; j < 6; j++)
        out->world[j] = g.spinBox[j];
    return 1;
}

/**
 * Whether gem record @p rec is not yet dead: drawn (m_iFlags bit 0) and either drawn by the world (bit 1) or by its
 * active node (bit 2), which is not a dead node. Tricky's static-object test (0x25b878) skips an object whose collide
 * flag its dead node cleared; a gem's spin (the AnimObject node its start entry makes, TRICKY.md 17) clears bit 1 and
 * sets bit 2, as any SSX 3 node does, so the drawn bits alone (visOk's 3) would never let a spinning gem be taken.
 */
int Live(const tInstanceRecord* rec)
{
    if (!rec || !(rec->m_iFlags & 1))
        return 0;
    if (rec->m_iFlags & 2)
        return 1;
    return (rec->m_iFlags & 4) && rec->m_pActiveNode && !rec->m_pActiveNode->isType(ATYPE_DEAD);
}

/**
 * Whether Tricky's rider-versus-static-objects test runs for @p r (round R5; TRICKY.md 28.4): Tricky calls it
 * (0x125088) from the updates of its motion states 1, 2 and 3 only (0x108378, 0x10a0d8, 0x10b0d0: the air, the
 * ground, a rail: SSX 3's MS_Air, MS_Ground, MS_Railslide), so a rider in a wipeout or a reset takes nothing; nor does
 * one in SSX 3's own handplant (no Tricky state) or past the finish line (the port's rule since T5F).
 */
int TakesPickups(cRider* r)
{
    const int ms = r->getMotionState();
    return (ms == MS_Ground || ms == MS_Air || ms == MS_Railslide) && r->mFinishTime < 0.0f;
}

/** @p r's speed (cm/s), for the log. */
float Speed(cRider* r)
{
    const float x = r->mVelocity.x, y = r->mVelocity.y, z = r->mVelocity.z;
    return __builtin_sqrtf(x * x + y * y + z * z);
}

/**
 * Tricky's speed boost (effect record 17, 0x11e910) on @p r: its speed power-up timer (rider +308, counted down by
 * 1/60 a frame at 0x117914) becomes max(itself, @p t) s. It is SSX 3's mPowerUpBoostTimer, which SSX 3 reads by
 * Tricky's rules: the ground push of cGroundMotion::getBoostForce (Tricky's 0x109950: max(the boost, 5.5 x the path
 * factor)), cRider::updateBoost's countdown, the boost trail; the top speed is the rider rule kRulePowerUpTopSpeed
 * (hook track_powerup_speed). SSX 3's own event, cRider::flagEventSpeedBoost, adds the time and plays the icon sound
 * and the announcer (Tricky: its HUD message, 0x2340b8); it is called with what Tricky's max adds, then the timer is
 * stored as the max itself (an add can round).
 */
void SpeedBoost(cRider* r, float t)
{
    const float was = r->mPowerUpBoostTimer;
    r->flagEventSpeedBoost(was < t ? t - was : 0.0f);
    r->mPowerUpBoostTimer = was < t ? t : was;
}

/**
 * Tricky's trick boost (effect record 18, 0x11e930) on @p r: its trick power-up timer (rider +312) becomes max(itself,
 * @p t) s and its glow flag (+316) is set. It is SSX 3's mPowerUpTrickTimer (its glow, cTrickBoostFX, reads the timer
 * itself): SSX 3's spin control turns faster while it runs (Tricky: x 1.6 on a jump's spin rates, 0x100598; SSX 3:
 * x 2, cSpinControl::update), and a landing ends it (Tricky: leaving the air, 0x108368; SSX 3: a landing that earns
 * boost, cRider::flagEventLand). SSX 3's event, cRider::flagEventTrickBoost, plays its sounds (Tricky: HUD message,
 * 0x234308), as SpeedBoost.
 */
void TrickBoost(cRider* r, float t)
{
    const float was = r->mPowerUpTrickTimer;
    r->flagEventTrickBoost(was < t ? t - was : 0.0f);
    r->mPowerUpTrickTimer = was < t ? t : was;
}

/**
 * The pickups (round T5F; FREESTYLE.md 2): a rider that hits a live pickup takes it, as Tricky's hit chain does.
 *  - A gem (0x11e660, then State 2): SSX 3's cRider::flagEventTrickMultiplier (Tricky's rule: in the air or on a rail,
 *    the current trick's multiplier rises to the gem's; the HUD shows it, the multiplier sound plays).
 *  - A speed or trick boost (version 12, round R5; TRICKY.md 28: records 17 / 18, nine particle records, State 2):
 *    SpeedBoost, TrickBoost.
 * Then it is dead (hidden, no collision) for the rest of the run, and its particle rows fire (presentation; not in a
 * re-simulation). The hit is Tricky's rider-versus-static-objects test (round R2G; TRICKY.md 25.3: 0x125088 ->
 * 0x25b878, the body as the forces' Acts), for a rider TakesPickups allows: the rider's body box overlaps the
 * pickup's world box and its sphere reaches the pickup's box through a face. The boosts' hit is the same test (R2H's
 * second, presented-tick test in pc/tracks/particles.cpp is gone). A death is Tricky's State 2: the factory deletes the
 * object's node (a gem's spin) and makes the dead node (0x13c5d0), which is SSX 3's cInstanceNode::makeThisDead (a
 * cDeadNode for the record); the drawn and collide bits are cleared as before. The instance records and nodes are the
 * state (game memory, in the rollback set; cWorld::resetMap restores them on a restart), as are the riders' power-up
 * timers; riders in the AI's order, one rider per pickup.
 */
/**
 * Round OM1b: a Jam's pickups (docs/online/MODES_ONLINE.md section 11): each rider's own. A rider that hits a live
 * pickup it has not taken in this heat takes it (Pickups' effects); the pickup stays live for the others (never dead
 * here), and the rider's taken bit (pc/net/format.cpp, in the rollback set) stops it taking that one again. The burst
 * fires for every take; the shown rider's taken pickups are not drawn (PcTracksPickupHidden: presentation only).
 */
void PickupsPerRider(cGame* game, cAI* ai)
{
    for (int k = 0; k < sRace.nPickups; k++) {
        const Pickup& g = sRace.pickup[k];
        tInstanceRecord* rec = InstanceOf(game, g.handle);
        if (!Live(rec))
            continue;
        Force spin;
        const int spun = SpinWhere(g, rec, &spin);
        for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++) {
            cRider* r = ai->Riders[i];
            if (!r || !TakesPickups(r) || PcNetFormatPickupTaken(r->mAIIndex, k))
                continue;
            const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
            RiderBody b;
            const int body = g.where.test != kTestPosition && Body(r, b);
            if (!Acts(spun ? spin : g.where, p, b, body))
                continue;
            PcNetFormatPickupTake(r->mAIIndex, k);
            if (g.flags & kPickupSpeed)
                SpeedBoost(r, g.value);
            else if (g.flags & kPickupTrick)
                TrickBoost(r, g.value);
            else
                r->flagEventTrickMultiplier(g.value);
            if (!PcRollbackResimulating()) {
                PcTracksParticlesFire(g.handle, PCTRACKS_PARTICLE_PICKUP);
                sRace.taken++;
                HostLog("tracks", "rider %d took pickup %d (%s %g; its own: a Jam) at AI tick %d", r->mAIIndex, k,
                        g.flags & kPickupSpeed ? "speed boost" : g.flags & kPickupTrick ? "trick boost" : "x",
                        (double)g.value, ai->AITick);
            }
        }
    }
}

void Pickups(cGame* game, cAI* ai)
{
    if (sRace.nPickups && !sRace.pickupsChecked) {     // the log only: how many pickups the world's tables hold
        int live = 0;
        for (int k = 0; k < sRace.nPickups; k++)
            live += Live(InstanceOf(game, sRace.pickup[k].handle));
        sRace.pickupsChecked = 1;
        HostLog("tracks", "pickups: %d of %d live at AI tick %d", live, sRace.nPickups, ai->AITick);
    }
    if (PcNetFormatPickupsPerRider()) {             // round OM1b: a Jam: each rider's own pickups
        PickupsPerRider(game, ai);
        return;
    }
    for (int k = 0; k < sRace.nPickups; k++) {
        const Pickup& g = sRace.pickup[k];
        tInstanceRecord* rec = InstanceOf(game, g.handle);
        if (!Live(rec))
            continue;
        Force spin;
        const int spun = SpinWhere(g, rec, &spin);     // a gem's spin: its box turns with the snowflake
        cRider* who = 0;
        for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6 && !who; i++) {
            cRider* r = ai->Riders[i];
            if (!r || !TakesPickups(r))
                continue;
            const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
            RiderBody b;
            const int body = g.where.test != kTestPosition && Body(r, b);
            if (Acts(spun ? spin : g.where, p, b, body))
                who = r;
        }
        if (!who)
            continue;
        const int state = who->getMotionState();
        if (g.flags & kPickupSpeed)
            SpeedBoost(who, g.value);
        else if (g.flags & kPickupTrick)
            TrickBoost(who, g.value);
        else
            who->flagEventTrickMultiplier(g.value);
        if (g.flags & kPickupDead) {
            if (rec->m_pActiveNode)
                rec->m_pActiveNode->makeThisDead();     // a gem's spin node goes, a cDeadNode takes the record
            rec->m_iFlags &= ~(kInstDrawn | kInstCollides);
        }
        if (!PcRollbackResimulating()) {
            PcTracksParticlesFire(g.handle, PCTRACKS_PARTICLE_PICKUP);    // its burst (presentation only)
            sRace.taken++;
            if (g.flags & (kPickupSpeed | kPickupTrick))
                HostLog("tracks", "rider %d took pickup %d (%s boost %g s) in motion state %d at AI tick %d: speed "
                        "%g cm/s, timers %g / %g s", who->mAIIndex, k, g.flags & kPickupSpeed ? "speed" : "trick",
                        (double)g.value, state, ai->AITick, (double)Speed(who), (double)who->mPowerUpBoostTimer,
                        (double)who->mPowerUpTrickTimer);
            else
                HostLog("tracks", "rider %d took pickup %d (x%g) in motion state %d at AI tick %d: trick multiplier %g"
                        "%s", who->mAIIndex, k, (double)g.value, state, ai->AITick,
                        who->mMetrix ? (double)who->mMetrix->CurTrickPointMult : 0.0, spun ? " (spinning box)" : "");
        }
    }
}

/** LapBoost's state for this tick (@p cur, from the previous tick's entry) and where to store it (@p tick). */
LapTick* LapState(cAI* ai)
{
    const int tick = ai->AITick;
    LapTick& cur = Sim().lap;
    if (!(cur.tick == tick - 1 && tick > 0))
        memset(cur.rider, 0, sizeof cur.rider);
    cur.tick = tick;
    return &cur;
}

/**
 * A force's velocity for rider @p r in a wipeout (round MX; TRICKY.md 45.1). Tricky's LapBoost copies a wiped-out
 * rider's damped velocity into its wipeout body every frame (0x140e98 .. 0x140edc: rider +23264's +1456 / +1488)
 * before the lift adds to the velocity, so the lift carries a tumbling rider up the tube. SSX 3's wipeout in the air
 * (cWipeoutMotion, kWMS_Air) flies its air predictor's arc and leaves cRider::mVelocity to it: a velocity change there
 * is lost at the next step (cWipeoutMotion::stepAirMotion), and the rider hovered over the tube's bottom. The
 * predictor is launched again from the rider's position and velocity, as cWipeoutMotion::throwRider does in the air
 * (cRider::applyBoost does it in MS_Air alone); on the ground (kWMS_Ground) the wipeout's step integrates the
 * velocity itself. Every force's velocity change and ZBoost's snap (a new position) go through here, so the tube's
 * end pushes a tumbling rider out at the top as it does a riding one.
 */
void WipeoutBody(cRider* r)
{
    if (r->getMotionState() == MS_Wipeout && r->mRiderHandler &&
        r->mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)
        cAirPredictor_startLaunchIntoAir(r->mAirPredictor, &r->mPosition, &r->mVelocity, 3333.33349609375f);
}

/**
 * cRider::applyBoost with @p imp when it is not zero (it relaunches the air predictor of a rider in the air; a rider
 * in a wipeout in the air: WipeoutBody).
 */
void Impulse(cRider* r, t4Vector* imp)
{
    if (imp->x != 0.0f || imp->y != 0.0f || imp->z != 0.0f) {
        r->applyBoost(*imp);
        WipeoutBody(r);
    }
}

/**
 * Tricky's 0x11cae8 as ZBoost calls it (0x141e6c) for a caught rider in a wipeout, before the boost: the rider put
 * back at its own position with its own velocity, upright, in the air (with no drop height: Tricky's motion state 2
 * and control state 3, the pair its ground motion sets when the rider leaves the ground, 0x10d2bc). SSX 3's own
 * sequence for that: cRider::putAt with no drop (anim 5, as the game's own putAt calls), facing the rider's heading,
 * then cRider::initAlways's drop-off (MS_Air, CS_NaturalAir, cRiderMetrix::evTakeoff); the velocity is kept and the
 * air predictor relaunched from it (cRider::applyBoost with no impulse). Not ported: 0x11cae8's ground probe (+/- 2 m:
 * a rider that near the ground is put on it, still in the air state).
 */
void Unwipe(cRider* r)
{
    const t4Vector pos = r->mPosition;
    const t4Vector vel = r->mVelocity;
    const t4Vector dir = r->mMatrix.row[1];
    r->putAt(pos, dir, -1.0f, 5);
    r->mVelocity = vel;
    r->setMotionState(MS_Air);
    r->setControlState(CS_NaturalAir);
    r->mMetrix->evTakeoff(false, false);
    t4Vector none(0.0f, 0.0f, 0.0f, 0.0f);
    r->applyBoost(none);
    if (!PcRollbackResimulating()) {
        sRace.unwipes++;
        HostLog("tracks", "rider %d: ZBoost takes it out of its wipeout at (%.0f, %.0f, %.0f)", r->mAIIndex, pos.x,
                pos.y, pos.z);
    }
}

/**
 * Tricky's LapBoost (0x140b90; RECON_MEGAPLEX.md 1.2) on rider @p r inside force @p f's box, its state @p st:
 *  1. the lap gate: Tricky skips a rider whose lap counter is 0 (TrickyCounter: after the last pass of the lap marker,
 *     10 m before the tube's axis; the finish line lies 26 m past the axis): it rides through to the finish;
 *  2. until it lifts: the exit for TubeEndBoost, 0 when at most 10 m above the box's bottom, else 1 / 2 by the side
 *     of the box's centre along the object's x axis;
 *  3. a rider in a wipeout (Tricky's motion state 5: SSX 3's MS_Wipeout) has its horizontal velocity x 0.95 first
 *     (its wipeout motion takes the velocity: Impulse);
 *  4. no lift starts farther than 10 m from the box's vertical axis; the first lifted tick nudges it 20 cm towards the
 *     axis and 10 cm up;
 *  5. lifting: the horizontal velocity x 0.92 a tick and the boost rule along dir.
 * Tricky's motion state 6 (0x105bc0: control state 18, set with the "RaceStarted2" event) has no SSX 3 counterpart
 * identified: not applied. @return 1 when the position changed (the nudge)
 */
int LapBoost(cRider* r, const Force& f, LapRider& st)
{
    if (LapsOn() && (sRace.lapMarker > 0.0f ? TrickyCounter(r) == 0 : r->mFinishTime >= 0.0f)) {
        if (!PcRollbackResimulating() && st.lifting != 2) {
            sRace.lapSkips++;
            HostLog("tracks", "rider %d: Tricky's lap counter 0: LapBoost lets it through", r->mAIIndex);
        }
        st.lifting = 2;     // the log's mark only: a rider on its last pass is not lifted
        return 0;
    }
    const float dx = f.extra[1] - r->mPosition.x, dy = f.extra[2] - r->mPosition.y;
    if (!st.lifting)
        st.exit = (unsigned char)(r->mPosition.z - f.extra[0] <= kLapLowExit ? 0
                                  : (-dx * f.extra[3] - dy * f.extra[4] < 0.0f ? 1 : 2));
    t4Vector imp(0.0f, 0.0f, 0.0f, 0.0f);
    float vx = r->mVelocity.x, vy = r->mVelocity.y;
    if (r->getMotionState() == MS_Wipeout) {
        vx *= kLapWipeoutDamp;
        vy *= kLapWipeoutDamp;
    }
    const float d2 = dx * dx + dy * dy;
    int moved = 0;
    if (!st.lifting) {
        if (d2 > kLapRadius * kLapRadius) {
            imp.x = vx - r->mVelocity.x;
            imp.y = vy - r->mVelocity.y;
            Impulse(r, &imp);
            return 0;
        }
        if (d2 > 0.0f) {
            const float k = kLapNudge / __builtin_sqrtf(d2);
            r->mPosition.x += dx * k;
            r->mPosition.y += dy * k;
        }
        r->mPosition.z += kLapNudgeUp;
        r->mMatrix.row[3].x = r->mPosition.x;
        r->mMatrix.row[3].y = r->mPosition.y;
        r->mMatrix.row[3].z = r->mPosition.z;
        moved = 1;
        if (!PcRollbackResimulating()) {
            sRace.lapLifts++;
            HostLog("tracks", "rider %d: LapBoost lifts it, %.0f cm from the axis, %.0f cm above the bottom: exit %d",
                    r->mAIIndex, __builtin_sqrtf(d2), r->mPosition.z - kLapNudgeUp - f.extra[0], st.exit);
        }
    }
    st.lifting = 1;
    vx *= kLapDamp;
    vy *= kLapDamp;
    const float gap = f.target - (vx * f.dir[0] + vy * f.dir[1] + r->mVelocity.z * f.dir[2]);
    imp.x = vx - r->mVelocity.x;
    imp.y = vy - r->mVelocity.y;
    if (gap > 0.0f) {
        const float a = gap * f.rate * (1.0f / 60.0f);
        imp.x += f.dir[0] * a;
        imp.y += f.dir[1] * a;
        imp.z += f.dir[2] * a;
    }
    Impulse(r, &imp);
    return moved;
}

/**
 * A uniform draw in [-1, 1) from AI tick @p tick, rider @p rider, force @p k and axis @p axis: the port's stand-in for
 * SSX 2000's random 0x210a00 (its game generator), a pure function of game state so every peer and every rollback
 * re-simulation draws the same (a 32-bit integer hash).
 */
float RandomUnit(int tick, int rider, int k, int axis)
{
    unsigned int h = (unsigned int)tick * 0x9E3779B1u ^ (unsigned int)(rider * 4 + axis) * 0x85EBCA77u ^
                     (unsigned int)k * 0xC2B2AE3Du;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return (float)(h >> 8) * (2.0f / 16777216.0f) - 1.0f;
}

/**
 * SSX 2000's RandomBoost's draw (0x127f80) for force @p f: the mid-point of its two directions plus, on each axis whose
 * half difference is over 0.005 (gp-29880, kRandomFlat), a uniform term within it; normalised (vrsqrt).
 */
void RandomDir(const Force& f, int tick, int rider, int k, float* out)
{
    float n2 = 0.0f;
    for (int a = 0; a < 3; a++) {
        const float h = AbsF(f.dir[a] - f.extra[a]) * 0.5f;
        out[a] = (f.dir[a] + f.extra[a]) * 0.5f + (h > kRandomFlat ? RandomUnit(tick, rider, k, a) * h : 0.0f);
        n2 += out[a] * out[a];
    }
    const float inv = n2 > 0.0f ? 1.0f / __builtin_sqrtf(n2) : 0.0f;
    for (int a = 0; a < 3; a++)
        out[a] *= inv;
}

/**
 * The forces on rider @p r (not resetting), its state @p st at AI tick @p tick: each force that acts on it (Acts)
 * acts once a tick, in the box order; a rider no LapBoost acts on is not lifting (0x141144).
 * - ZBoost (0x141cd8): a rider it acts on is caught (its bit in @p st); a caught rider at or above the target height
 *   is let go; within `snap` below it, it is put at the target; else a rider in a wipeout is put back in the air
 *   (Unwipe), the boost applies (the gap from the whole velocity) and then the horizontal velocity is zeroed. The
 *   catch holds outside the box (a member before version 8: no catch, no Unwipe, the box acts while the rider is in
 *   it, below the target).
 * - LapBoost, TubeEndBoost and Boost act while it acts on the rider (Boost's update 0x140688, mode 1).
 */
void Forces(cRider* r, LapRider& st, int tick)
{
    const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
    RiderBody b;
    const int body = Body(r, b);
    int inLap = 0;
    for (int k = 0; k < sRace.nForces; k++) {
        if (!PcTracksMachinesForceOn(k))
            continue;                               // round OM5: its Boost node is not there or paused (machines.cpp)
        const Force& f = sRace.force[k];
        const int acts = Acts(f, p, b, body);
        if (f.flags & kForceSnap) {
            const unsigned int bit = f.catchBit;    // 0: a member before version 8 (no catch)
            if (!(acts || (st.caught & bit)))
                continue;
            st.caught |= bit;
            PcTracksTubeCamHold(r->mAIIndex);               // the chase camera's jump swoop ends (tubecam.cpp)
            if (r->mPosition.z >= f.zTarget) {
                st.caught &= ~bit;                  // let go at the target height
                continue;
            }
            if (f.zTarget - r->mPosition.z < f.snap) {
                // ZBoost (0x141cd8): z alone is set to the target; x, y, the velocity and the motion state stay, and
                // no camera is told (Tricky's camera eases its eye after the rider: tubecam.cpp draws that). In the
                // air, cRider::applyBoost with no impulse relaunches the air predictor from the new position, as for
                // any velocity change; a wipeout in the air relaunches its own (WipeoutBody, round MX), else its
                // next step put it back below.
                r->mPosition.z = f.zTarget;
                r->mMatrix.row[3].z = f.zTarget;
                t4Vector none(0.0f, 0.0f, 0.0f, 0.0f);
                r->applyBoost(none);
                WipeoutBody(r);
                if (!PcRollbackResimulating()) {
                    PcTracksTubeCamSnap(r->mAIIndex, f.zTarget - p[2]);
                    sRace.snaps++;
                    HostLog("tracks", "rider %d: force %d moves it from z %.0f to %.0f", r->mAIIndex, k, p[2],
                            f.zTarget);
                }
                return;                             // its position changed: the other boxes act next tick
            }
            if (f.test != kTestPosition && r->getMotionState() == MS_Wipeout)
                Unwipe(r);                          // 0x141e60: Tricky's motion state 5
        } else if (!acts) {
            if ((f.flags & kForceRandom) && st.randForce == k + 1)
                st.randForce = 0;                   // 0x1281b8: a tick without contact forgets the draw
            continue;
        }
        PcTracksMachinesTouched(k);                 // round OM5: a touch keeps its Boost node (0x127440)
        if (f.flags & kForceLap) {
            inLap = 1;
            const int moved = LapBoost(r, f, st);
            if (st.lifting == 1)
                PcTracksTubeCamHold(r->mAIIndex);
            if (moved)
                return;                             // its position changed: the other boxes act next tick
            continue;
        }
        // the change goes through cRider::applyBoost (the game's own impulse: it relaunches the air predictor of a
        // rider in the air, whose motion a plain velocity write would not change)
        t4Vector v = r->mVelocity;
        t4Vector imp(0.0f, 0.0f, 0.0f, 0.0f);
        const float* dir = f.dir;
        float target = f.target;
        if (f.flags & kForceTubeEnd) {              // TubeEndBoost (0x1418a8): the exit LapBoost picked
            PcTracksTubeCamHold(r->mAIIndex);
            const int e = st.exit < kExits ? st.exit : 0;
            dir = f.extra + 3 * e;
            target = f.extra[9 + e];
        } else if (f.flags & kForceRandom) {        // RandomBoost (0x127f80): drawn at the first contact, then held
            if (st.randForce != k + 1) {
                RandomDir(f, tick, r->mAIIndex, k, st.randDir);
                st.randForce = (unsigned char)(k + 1);
                if (!PcRollbackResimulating())
                    HostLog("tracks", "rider %d: RandomBoost %d draws (%.3f, %.3f, %.3f)", r->mAIIndex, k,
                            st.randDir[0], st.randDir[1], st.randDir[2]);
            }
            dir = st.randDir;
        }
        const int flat = (f.flags & kForceSnap) && (f.flags & kForceFlat);
        if (flat && f.test == kTestPosition) {      // a member before version 8: the horizontal motion stops first
            imp.x = -v.x;
            imp.y = -v.y;
            v.x = v.y = 0.0f;
        }
        float gap = target - (v.x * dir[0] + v.y * dir[1] + v.z * dir[2]);
        if (gap > 0.0f) {
            float a = gap * f.rate * (1.0f / 60.0f);
            imp.x += dir[0] * a;
            imp.y += dir[1] * a;
            imp.z += dir[2] * a;
        }
        if (flat && f.test != kTestPosition) {      // ZBoost: the boost, then the horizontal velocity zeroed
            imp.x = -v.x;
            imp.y = -v.y;
        }
        Impulse(r, &imp);
    }
    if (!inLap)
        st.lifting = 0;
}

/**
 * The boost volumes' hit sounds (round MX2; TRICKY.md 46.1): Tricky's rider object test (0x125088 -> 0x25b878) takes a
 * boost volume as any object with collide flag 0x20, and its hit handler (0x13bd40) plays the volume's hit sound
 * (0x216c50; Megaplex's conveyor boosts patch 51, its tube boosts 83). The test runs in the motion states whose update
 * makes it (TrickyJoints); a volume reaches the rider by the force's own test (Acts: Tricky's query pairs the same
 * body box and sphere; its depth >= 0 against the boost's > 0). [I] Tricky's query hands the handler only the first
 * object it reaches (an object listed before the volume would take that tick's sound). Presentation only: sounds.cpp
 * plays nothing in a re-simulation and keeps the play history; nothing here is game state.
 */
void ForceSounds(cRider* r)
{
    const int n = PcTracksSoundsForceHits();
    if (!n || PcRollbackResimulating() || !TrickyJoints(r->getMotionState()))
        return;
    const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
    RiderBody b;
    const int body = Body(r, b);
    for (int i = 0; i < n; i++) {
        const int k = PcTracksSoundsForceIndex(i);
        if (k >= 0 && k < sRace.nForces && PcTracksMachinesForceOn(k) && Acts(sRace.force[k], p, b, body))
            PcTracksSoundsForce(r, i);
    }
}

/**
 * A reset ends the ZBoosts' catches of rider @p r (round MX; TRICKY.md 45.2). Tricky's ZBoost lifts a caught rider
 * whatever it does (0x141cd8's second pass tests the catch byte and motion state 5 alone) and lets go of it at the
 * target height; its reset fades for 0.8 s with the rider's motion running (0x118f10, control state 21), so the lift
 * goes on through the fade and lets go of it before the rider is moved. SSX 3's reset (motion state 3) holds the rider
 * where it was and the forces leave it alone, so the catch outlived the reset: a rider reset out of an air shaft
 * (Megaplex's twinAirShaft ZBoosts: snap 0, the target height -120 m) was pushed straight up with no horizontal speed
 * from wherever it was put until it reached that height, for good under a roof. A resetting rider is caught by none.
 * Simulation state (the track page): the same on every machine and in a re-simulation.
 */
void EndCatches(cRider* r, LapRider& st)
{
    if (!st.caught)
        return;
    if (!PcRollbackResimulating())
        HostLog("tracks", "rider %d: its reset ends its ZBoost catch(es) %#x", r->mAIIndex, st.caught);
    st.caught = 0;
}

/**
 * Whether the lap gate runs: an imported track's race, Slopestyle (a standalone Freestyle, PcFreestyleStandalone,
 * round T5F, or a Jam's: round T7T, SSX 2000's Megaplex), Freestyle Jam (PcFreestyleJam) or standalone free ride
 * (PcFreeRideStandalone), with a gate: Tricky's Showoff runs the laps too (FREERIDE.md 6), and SSX 2000's Showoff
 * adds a gate's seconds on every pass (OG.md 14.2).
 * Tricky runs its laps in free ride as in a race: the lap counter's start value tests the course alone (4 on
 * Megaplex: 0x116fac .. 0x117008), and the race-line events (0x11a348: the marker, the finish at counter 0) step
 * aside only for the tutorial (its object at the race manager's +52; FREERIDE.md 5). So does the online Free Ride
 * (PcNetFreeRideOn, round MX; TRICKY.md 45.3): without the gate its finish line counted on the first pass, 17 m before
 * the tube, and the course's next run (pc/net/freeride.cpp Respawn) put the rider back on the gate 3 s later.
 */
int LapsOn(void)
{
    return sRace.lapPasses > 1 && PcTracksActive() &&
           (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_RACE ||
            cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_SLOPESTYLE || PcFreeRideStandalone() ||
            PcFreestyleJam() || PcNetFreeRideOn());
}

/**
 * Round MI5 (pc/tracks/music.cpp, presentation): the passes the course is ridden while the laps are on (LapsOn), else
 * 1, and the lap's length in @p lapLength (cm). Read only.
 */
extern "C" int PcTracksLapPasses(float* lapLength)
{
    *lapLength = sRace.lapLength;
    return LapsOn() ? sRace.lapPasses : 1;
}

/**
 * Presentation only: Tricky's lap counter of rider @p r is now @p count (it drops by one at each pass of the lap
 * marker: 0x11a40c). The pass is logged, and when the counter was at least 2 the rider's HUD panel shows Tricky's text
 * for 2.5 s (0x155ca0, 0x1a58e4: "FINAL LAP" at 2, else "%d LAPS TO GO" with the counter - 1), through the HUD's
 * pop-out (PcTracksHudRender).
 */
void LapCallout(cRider* r, int count)
{
    const int i = r->mAIIndex;
    if (i < 0 || i >= 6 || count >= sRace.lapShown[i] || PcRollbackResimulating())
        return;
    const int was = sRace.lapShown[i];
    sRace.lapShown[i] = count;
    HostLog("tracks", "rider %d: lap marker, Tricky's counter %d -> %d (%.0f cm left)", i, was, count,
            r->mDistToFinish);
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (was != count + 1 || was < 2 || !game || !game->AI)
        return;
    LapText& t = sRace.lapText[i];
    if (was == 2)
        snprintf(t.text, sizeof t.text, "FINAL LAP");
    else
        snprintf(t.text, sizeof t.text, "%d LAPS TO GO", was - 1);
    t.tick = game->AI->AITick ? game->AI->AITick : 1;
}

} // namespace

/** A host-side respawn put rider @p rider somewhere new: its forces' state ends (tracks.h; round MX). */
extern "C" void PcTracksRiderPlaced(int rider)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!PcTracksActive() || rider < 0 || rider >= 6 || !game || !game->AI || !game->AI->Riders[rider])
        return;
    LapRider& st = Sim().lap.rider[rider];
    EndCatches(game->AI->Riders[rider], st);
    memset(&st, 0, sizeof st);
}

/**
 * Hook track_path_init (cRider::initPath, the rider's distance left just set at its start): on a lap track the laps
 * after the first pass of the finish line are added to the distance left and to the lowest distance left so far.
 * @param r the rider placed on its start's paths
 */
extern "C" void PcHook_track_path_init(cRider* r)
{
    if (!r || !LapsOn())
        return;
    // The start on the track path the first tick rides (round TF, OG.md 27.2): initPath measures the start on its
    // startpoint's path, and SSX 2000 starts every rider on the header's race line (0x19c374), line 0 on Megaplex,
    // while its riders stand by line 1, 22 m off line 0: the measure meets line 0's first node (142,349 cm left). The
    // first tick's cRider::updateTrackPath then switches to line 1 (more than 500 cm off the path:
    // checkTrackPathSwitch(0)) and measures 20,062 there, a lap less, which drops that lap from the lowest distance
    // left and passes its gates and events at the start (+180 s on a Jam rider's clock). The same switch and measure
    // run here, as updateTrackPath runs them (the hint reset, the search hintless), before any distance is counted.
    tPathIntersectInfo hint = *r->mTrackPathHint;
    t4Vector at;
    float xy = 0.0f;
    cPath_intersectPath1(r->TrackPath, &r->mPosition, &at, &xy, &hint, 1);     // a copy: only the distance off it
    cTrackPath* const was = r->TrackPath;
    if (xy > 500.0f)
        r->checkTrackPathSwitch(false);
    if (r->TrackPath != was) {
        r->mTrackPathHint->NodeID = -1;
        float res = cPath_intersectPath1(r->TrackPath, &r->mPosition, &at, &xy, r->mTrackPathHint, 1);
        if (r->TrackPath->BaseDistanceLeft < res)
            res = 0.0f;
        r->mDistToFinish = r->MinDistanceLeft = r->TrackPath->BaseDistanceLeft - res;
    }
    float add = (float)(sRace.lapPasses - 1) * sRace.lapLength;
    r->mDistToFinish += add;
    r->MinDistanceLeft += add;
    if (r->mAIIndex >= 0 && r->mAIIndex < 6) {
        // Tricky's counter at the start (0x117008: the passes), less the marker a start in the lap's tail (past the
        // marker) stands beyond, as track_path_dist counts it: no lap callout at the start
        sRace.lapShown[r->mAIIndex] =
            sRace.lapPasses - (sRace.lapMarker > 0.0f && r->mDistToFinish - add < sRace.lapMarker ? 1 : 0);
        sRace.lapText[r->mAIIndex].tick = 0;
    }
}

/**
 * Version 21 (round T7T, rule kRulePassCheckpoints): the time gates of the passes before the last. A Slopestyle world
 * whose gates pass more often than cPathSys::CheckpointList holds (6: Tokyo Megaplex's 2 gates on each of 4 passes;
 * SSX 2000's race-line code 12 adds its seconds on every pass, OG.md 14.2) carries the last pass's in its path file,
 * which cRider_checkTrackPathEvents counts as before; this counts the same gates a lap length further on for every
 * other pass, as that loop does: a gate the distance left @p dist (laps included) has reached and the rider's lowest
 * distance so far had not, through cRider_flagEventPathCheckpoint, in the list's order (the greatest distance first).
 * @param r the rider
 * @param dist its distance left this tick (cm, the laps still to ride added)
 */
static void PassCheckpoints(cRider* r, float dist)
{
    if (!(dist < r->MinDistanceLeft))
        return;
    const cPathSys* paths = reinterpret_cast<const cPathSys*>(gPaths);
    for (int pass = sRace.lapPasses - 1; pass >= 1; pass--) {
        for (int i = 0; i < 6; i++) {
            const tPathCheckpoint& cp = paths->CheckpointList[i];
            if (cp.DistanceLeft == 0.0f)
                break;
            tPathCheckpoint at = cp;
            at.DistanceLeft = cp.DistanceLeft + (float)pass * sRace.lapLength;
            if (at.DistanceLeft >= dist && at.DistanceLeft < r->MinDistanceLeft)
                cRider_flagEventPathCheckpoint(r, reinterpret_cast<int*>(&at));
        }
    }
}

/**
 * Hook track_path_dist (cRider_checkTrackPathEvents, the distance left just measured on the rider's track path, before
 * it is stored): on a lap track the laps still to ride are added. Their count is the whole number of laps nearest to
 * (MinDistanceLeft - the measured distance) / the lap length, between 0 and passes - 1: the course wraps (the tube's
 * end to the top) where the measured distance jumps by one lap, and the count drops by one there. Tricky's own lap
 * counter is that count, plus one before the lap's marker (the measured distance at least the marker's): it drops at
 * the marker, which LapCallout shows.
 * @param r the rider
 * @param distLeft the distance left on its track path (cm), in and out
 */
extern "C" void PcHook_track_path_dist(cRider* r, float* distLeft)
{
    if (!r || !distLeft || !LapsOn())
        return;
    float x = (r->MinDistanceLeft - *distLeft) / sRace.lapLength + 0.5f;
    int left = x > 0.0f ? (int)x : 0;
    if (left > sRace.lapPasses - 1)
        left = sRace.lapPasses - 1;
    const float measured = *distLeft;
    *distLeft += (float)left * sRace.lapLength;
    LapCallout(r, left + (sRace.lapMarker > 0.0f && measured >= sRace.lapMarker ? 1 : 0));
    if (sRace.rules & kRulePassCheckpoints)
        PassCheckpoints(r, *distLeft);
}

/**
 * Round OM5 (pc/tracks/machines.cpp): toggle group @p group's triggers armed again (SSX 2000's State 0 on a trigger
 * deletes its Debounce: 0x122488), the group's DelayTick entry cleared (the simulation page).
 */
extern "C" void PcTracksRaceArm(unsigned int group)
{
    for (int k = 0; k < sRace.nTargets; k++)
        if (sRace.target[k].group == group && sRace.target[k].slot >= 0)
            Sim().delay.hit[sRace.target[k].slot] = -1;
}

/**
 * Round OM5: compiled world script @p script (index << 8) run on instance @p handle as StartGroup's and the
 * countdown's are (cWScriptMan::runScript1; the nodes it makes are game memory).
 */
extern "C" void PcTracksRaceScript(struct cGame* game, unsigned int script, unsigned int handle)
{
    tInstanceRecord* rec = InstanceOf(game, handle);
    if (!rec || !sRaceWScriptMan)
        return;
    int id = (int)script;
    sRaceWScriptMan->runScript1(&id, rec);
    if (!PcRollbackResimulating())
        HostLog("tracks", "machines: script %#x on instance %u/%u", script, handle >> 8, handle & 0xFF);
}

/** Round OM5: DelayTicks for machines.cpp's waits (SSX 2000's countdown of a wait record, 0x12320c). */
extern "C" int PcTracksDelayTicks(float seconds)
{
    return DelayTicks(seconds);
}

/**
 * Hook tick_input (cGame::update, each AI tick before cAI::update; pc/hooks.cpp runs it first): the autopilot, the
 * toggles and the countdown's steps, then per rider (in the AI's order) the forces and the reset volumes.
 */
extern "C" void PcTracksTickInput(struct cGame* game)
{
    if (!game)
        return;
    PcTracksStatsTick(game);
    PcFreeRideTick(game);
    PcFreestyleTick(game);
    Autopilot(game);
    cAI* ai = game->AI;
    if (!ai || !PcTracksActive())
        return;
    PcTracksMachinesBegin(game, ai->AITick);    // round OM5: the effect nodes' state of this tick (machines.cpp)
    Toggles(game, ai);
    Countdown(game, ai);
    PcTracksMachinesTick(game);     // the effect nodes' updates (their ops: toggles armed, looks, Boosts)
    Pickups(game, ai);
    PcTracksCatchupTick(ai);    // Tricky's rivals and thresholds every 6th tick (pc/tracks/catchup.cpp)
    PcTracksHitsTick(ai);       // Cracked panes (pc/tracks/hits.cpp): this tick's state from the last one
    LapTick* lap = sRace.nForces ? LapState(ai) : 0;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++) {
        cRider* r = ai->Riders[i];
        if (r && lap && r->getMotionState() == kRiderResetting)
            EndCatches(r, lap->rider[i]);
        if (!r || r->getMotionState() == kRiderResetting)
            continue;
        if (lap) {
            ForceSounds(r);         // the boost volumes' hit sounds (presentation), at the forces' own position
            Forces(r, lap->rider[i], lap->tick);
        }
        if (r->mFinishTime >= 0.0f)
            continue;
        const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
        const int ms = r->getMotionState();     // the state the test ran in (the log's; a reset changes it)
        TrickyBody tb;
        const unsigned int joints = sRace.sphereVolumes && TrickyBodyOf(r, tb) ? TrickyJoints(ms) : 0;
        for (int k = 0; k < sRace.count; k++) {
            const ResetVolume& v = sRace.vol[k];
            if (!(v.test == kTestPosition ? Touches(v, p) : TrickyTouches(v, tb, joints)) ||
                (sRace.vol[k].group != (unsigned int)kNoGroup && GroupOpen(game, sRace.vol[k].group)))
                continue;           // an opened door's reset (Megaplex's pinball doors reset on contact) is off
            if (r->checkForReset(0, eAR_Scripted) && !PcRollbackResimulating()) {
                sRace.resets++;     // the log only: a re-simulated tick resets again, silently
                HostLog("tracks", "rider %d in reset volume %d at (%.0f, %.0f, %.0f): reset (motion state %d)",
                        r->mAIIndex, k, p[0], p[1], p[2], ms);
            }
            break;
        }
    }
    PcTracksMachinesForcesDone(game);   // round OM5: a Boost node no rider touched and out of time dies
}

extern "C" int PcTracksAutopilotPad(struct cGame* game, int slot, float* v)
{
    if (!AutopilotOn() || !game || !game->AI || slot < 0 || slot >= game->AI->NumberOfPlayersAllocated
        || !game->AI->Players[slot])
        return 0;
    return AutopilotDrive(game, slot, v);
}

/**
 * Hook takeoff_damping (cRider::applyJumpPop, before the early take-off damping): an imported track whose source game
 * has no such damping (the rules word's kRuleNoTakeoffDamping: Tricky, RECON_U.md 1.4) skips it, on every take-off.
 * @return 1 (skip the damping) while such a track holds location 22, else 0 (SSX 3's rule)
 */
extern "C" int PcHook_takeoff_damping(cRider* rider)
{
    (void)rider;
    return PcTracksActive() && (sRace.rules & kRuleNoTakeoffDamping) != 0;
}

/**
 * Hook anim_ground_still (cAnimNode::updateIntersectInfo, before an animated mesh's velocity and spin are added to a
 * hit): SSX 2000's ground contact carries no motion (its contact record, 0x21f528..0x21f5d0: type, normal, point,
 * instance, surface, id), so a world whose rules word has kRuleStillGround leaves a ground hit (a part with a ride
 * surface) on an animated mesh without it. SSX 3 rides a rider relative to its ground's velocity
 * (cGroundMotion::setupGroundVectors), and Mesa's bridge deck, swinging 1.5 m each way every 2.7 s, carried every
 * rider off its edge (OG.md 27.1). A contact with a solid object (no ride surface) keeps SSX 3's.
 * @param hit the contact
 * @return 1 (no motion) on such a world's ground hit, else 0 (SSX 3's rule)
 */
extern "C" int PcHook_anim_ground_still(tIntersectInfo* hit)
{
    if (!PcTracksActive())
        return 0;
    sAnimGroundHit = hit;                           // round TS: the hit is on an animated mesh (track_ground_fx)
    return (sRace.rules & kRuleStillGround) != 0 && hit && hit->Stype != -1;
}

/**
 * Hook track_ground_fx (the ground probes of cRider (handplantcontrol.cpp), the rider's surface just taken from its
 * ground hit): records whether rider @p rider stands on a moving object as Tricky's contact type 2 reads it (0x25c5a0:
 * a contact with a ride surface on an animated object of a model, its object entry's +16). The hit's animated node
 * passed it through anim_ground_still just before (cAnimNode::updateIntersectInfo, a mesh hit): every mesh of an
 * animated model, so a still part of one counts too (Tricky's own test is per object). Presentation only: the
 * surface, the physics and the sound are unchanged; board_fx_off reads the mark.
 * @param rider the rider
 * @param hit its ground hit
 */
extern "C" void PcHook_track_ground_fx(cRider* rider, tIntersectInfo* hit)
{
    const tIntersectInfo* anim = sAnimGroundHit;
    sAnimGroundHit = 0;
    if (!rider || rider->mAIIndex < 0 || rider->mAIIndex >= kMaxRaceRiders)
        return;
    const bool moving = PcTracksActive() && (sRace.rules & kRuleMovingGroundNoFx) != 0 && hit && hit == anim &&
                        hit->Stype != -1;
    if (moving != sMovingGround[rider->mAIIndex] && !PcRollbackResimulating())
        HostLog("tracks", "rider %d: %s a moving object (surface %d): board effects %s", rider->mAIIndex,
                moving ? "onto" : "off", hit ? hit->Stype : -1, moving ? "off" : "on");
    sMovingGround[rider->mAIIndex] = moving;
}

/**
 * Hook board_fx_off (cBoardTrailFX::shouldPlow, cBoardWakeFX::update, cDynamicSprayFX::update: whether the rider's
 * board lays its trail, wake and spray this frame): Tricky's board spray (0x132704) and its two board effect steps
 * (0x12e040, 0x12e138) are off in contact type 2, a ride surface on a moving object (Tokyo Megaplex's fan ramp and
 * ramp entrances, Aloha Ice Jam's animated kicker, Elysium Alps' event kickers and door). A world whose rules word
 * has kRuleMovingGroundNoFx (Tricky) does the same while the rider's last ground hit was one (track_ground_fx).
 * @return 1 (no board trail, wake or spray) on such a contact, else 0 (SSX 3's rule: the surface decides)
 */
extern "C" int PcHook_board_fx_off(cRider* rider)
{
    if (!rider || rider->mAIIndex < 0 || rider->mAIIndex >= kMaxRaceRiders || !PcTracksActive())
        return 0;
    return (sRace.rules & kRuleMovingGroundNoFx) != 0 && sMovingGround[rider->mAIIndex];
}

/**
 * Tricky's start lanes (round TS; hook freeroam_spawn, pc/net/freeride.cpp, calls it first): Tricky's race start
 * (0x1112f4) gives rider i of n (humans, then computers) the lane i + (6 - n) / 2 of its start list (0x197ef8), with
 * that lane's paths and start point: a 1v1 rides lanes 2 and 3, a race of 6 lanes 0-5. SSX 3's cRider::initPath gives
 * rider i start point i, so on Pipedream, whose lanes 0 and 1 share one spot, a 1v1 started on one spot. A world whose
 * rules word has kRuleStartCentred takes Tricky's lane: the type-1 start point i + (6 - n) / 2 (the compiled lanes in
 * the start list's order), n the race's riders (cBENewRaceInterface_newRace's iNumberRiders). The humans are placed
 * before a race's computers are added, so once every rider exists those placed for another count are placed again.
 * Round BC1: on a world without the rule (SSX 2000's: rider i on lane i) an event of game mode 5 or 6 (a backcountry
 * course's rival race and trick event) needs its lanes named too: cRider::initAlways places those modes' riders again,
 * each on its own type-1 point at SSX 3's backcountry only (locations 14-16) and all on one point anywhere else.
 * @return 1 when *start was replaced
 */
extern "C" int PcTracksStartLane(cRider* rider, tPathStartpoint** start)
{
    if (!PcTracksActive() || !rider || !start)
        return 0;
    if ((sRace.rules & kRuleStartCentred) == 0) {
        const int mode = cBENewRaceInterface_newRace.cGameMode;
        if (mode != kGAMEMODE_TIMECHALLENGE && mode != kGAMEMODE_PNTSCHALLENGE)
            return 0;
        tPathStartpoint* own = (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, rider->mAIIndex);
        if (own)
            *start = own;
        return own != 0;
    }
    const int n = cBENewRaceInterface_newRace.iNumberRiders;
    const int idx = rider->mAIIndex;
    if (n < 1 || n > kMaxRaceRiders || idx < 0 || idx >= n)
        return 0;
    const int lane = idx + (kMaxRaceRiders - n) / 2;
    tPathStartpoint* p = (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, lane);
    if (!p)
        return 0;
    *start = p;
    if (sStartLaneN[idx] != n && !PcRollbackResimulating())
        HostLog("tracks", "rider %d of %d: Tricky's start lane %d at (%.0f, %.0f, %.0f)", idx, n, lane,
                (double)p->Pos.x, (double)p->Pos.y, (double)p->Pos.z);
    sStartLaneN[idx] = n;
    // The humans are placed before the race's computers are added (the race then counts the humans only): once
    // every rider exists, the riders placed for another count take their lane again (Tricky lays them out at once).
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (sStartLaneAgain || !ai || ai->NumberOfRidersAllocated < n)
        return 1;
    sStartLaneAgain = 1;
    for (int k = 0; k < n; k++) {
        cRider* other = ai->Riders[k];
        if (k != idx && other && other->mAIIndex == k && sStartLaneN[k] && sStartLaneN[k] != n)
            other->initPath(true);
    }
    sStartLaneAgain = 0;
    return 1;
}

extern "C" int PcTracksPairLane(int idx)
{
    return PcTracksActive() && (sRace.rules & kRuleStartCentred) != 0 ? idx + (kMaxRaceRiders - 2) / 2 : idx;
}

/**
 * Hook track_powerup_speed (cRider::updateTerminalVelocity, the boost row of its top-speed table just picked from
 * mBoostStrength): Tricky caps a rider on the ground at 3347.22 cm/s while its speed boost's timer runs (0x1179a4),
 * the cap of a boost with the meter above 2/3, against 2788.84 unboosted; SSX 3's top speed ignores its power-up timer.
 * A world whose rules word has kRulePowerUpTopSpeed (Tricky) takes SSX 3's row for that boost (3: mBoostStrength 1.0,
 * the bar above 2/3) while the rider's mPowerUpBoostTimer runs. SSX 3's smoothing (0.9, 0.97 down), its air limit and
 * its fakie rule stay.
 */
extern "C" void PcHook_track_powerup_speed(cRider* rider, int* boostRow)
{
    if (PcTracksActive() && (sRace.rules & kRulePowerUpTopSpeed) != 0 && rider->mPowerUpBoostTimer > 0.0f)
        *boostRow = kFullBoostRow;
}

/**
 * Hook track_rail_spheres (cRailslideMotion::resolve, the sphere mask just set to 22 for cRider_checkObjectCollisions,
 * outside an uber grind): Tricky's rail step (0x10b0d0, its tail 0x10c000) sets the rider's sphere mask to 3 for both
 * its object test (0x125088) and its terrain test (0x126250); SSX 3 tests objects with 22, the body spheres, and the
 * terrain with 3. A world whose rules word has kRuleRailBoardSpheres (Tricky) takes 3 for the object test too.
 * @param rider the railsliding rider
 */
extern "C" void PcHook_track_rail_spheres(cRider* rider)
{
    if (!PcTracksActive() || (sRace.rules & kRuleRailBoardSpheres) == 0 || !rider)
        return;
    cRiderSphereTree* tree = rider->mSphereTree;
    if (tree)
        tree->sphMask = kRailObjectMask;
}

/** Whether the picked world takes SSX 2000's reset placement (the rules word's kRuleResetOwnPath; aipath.cpp). */
extern "C" int PcTracksResetOwnPath(void)
{
    return PcTracksActive() && (sRace.rules & kRuleResetOwnPath) != 0;
}

/** Whether the picked world starts a reset rider moving, SSX 2000's way (the rules word's kRuleResetMoving). */
extern "C" int PcTracksResetMoving(void)
{
    return PcTracksActive() && (sRace.rules & kRuleResetMoving) != 0;
}

/**
 * Whether instance @p inst rolls: its active node is a move node whose transform modifier is a cRollerModifier (a
 * collide script's AddRoller; cTransformModifier::getTransformType kTransform_Roller).
 */
static bool Rolling(tInstanceRecord* inst)
{
    cInstanceNode* n = inst->m_pActiveNode;
    if (!n || !n->isMoveNode())
        return false;
    const cTransformModifier* tm = (const cTransformModifier*)static_cast<cMoveNode*>(n)->getTransformModifier();
    return tm && tm->getTransformType() == cTransformModifier::kTransform_Roller;
}

/**
 * object_hit (cRider_checkObjectCollisions, once the contact is kept as the rider's collide info and before the
 * response, cRider::doObjectCollision): SSX 2000's order and reaction, on a world whose rules word has
 * kRuleHitScriptFirst (response_before_hit_script false; OG.md 24.3), and SSX Tricky's, whose rider-object test
 * (0x125088) and soft branch (0x125b70) are the same (TRICKY.md 47). SSX 3's own worlds take SSX 3's path unchanged.
 *  - OG's rider-object test (0x10f6cc) runs the hit chain (0x122e10) before the solid response (0x10fe48). Here: when
 *    the contact is the one the rider keeps for its collide event (CollideIntersectInfo) and its object has no node
 *    yet, the collide script runs now with the same arguments cRider::updateSplit10 gives it later in the tick; that
 *    call then finds the node and sends it onCollide, as on any later contact (a Roller's kick sets its velocity: the
 *    same kick twice). A Roller's first contact so meets its node, and SSX 3's soft branch (no push-out), as OG's does.
 *  - OG's soft branch (0x10ffc4) gives the reaction (0x110cb0) its rebound sqrt(max(0, (vn k)^2 - (1 - grip) k)) -
 *    vn k, never above 0, where SSX 3's cRider::reactToCollision takes the closing speed: a Roller hit at speed wiped
 *    the rider out (OG's wipeout needs the rebound past 833.33 x facing + 1,944.4 cm/s). A contact with Bounce, a node
 *    and shouldRebound false gets info->Vel = 0: reactToCollision then bumps (cRider::doBump). The node's kick reads
 *    the rider's own copy of the collide info, taken before, with the closing speed.
 *  - Tricky's Roller (kRuleRollerPasses, version 25, round TK; TRICKY.md 47.1): its init (0x13d6c0) takes the instance
 *    out of the static collision (flags &= ~0x22, |= 0x45) and the rider-object test meets a rolling one through its
 *    own path (0x125290: an impulse on the object, never a write to the rider). Here: once the object rolls (Rolling)
 *    its collision bits (kInstCollides) are cleared, after this first contact took its response: a rolling bag goes
 *    its way and the riders pass it (SSX 3 pushed the rider out of it every tick: a wipeout, then a reset).
 * Game memory only (the script man, the node, the rider, the instance's flags): rollback re-simulates it.
 * @param rider  the rider
 * @param hit    the contact (tIntersectInfo)
 * @param info   the response's collide info (tCollideInfo), already copied into the rider's CollideInfo
 */
extern "C" void PcHook_object_hit(cRider* rider, tIntersectInfo* hit, tCollideInfo* info)
{
    if (!PcTracksActive() || !(sRace.rules & kRuleHitScriptFirst) || !hit->Inst || !sRaceWScriptMan)
        return;
    tInstanceRecord* inst = hit->Inst;
    if (!inst->m_pActiveNode && rider->CollideIntersectInfo.Inst == inst)
        sRaceWScriptMan->doOnCollideScript(&rider->CollideInfo, &rider->CollideIntersectInfo, rider);
    const tCollideRecord* cr = inst->m_pCollideRecord;
    if (inst->m_pActiveNode && cr && cr->Surfaces[hit->Mesh].Bounce != 0.0f && !inst->m_pActiveNode->shouldRebound())
        info->Vel = 0.0f;
    if ((sRace.rules & kRuleRollerPasses) && Rolling(inst))
        inst->m_iFlags &= ~kInstCollides;   // this contact still takes its response; the next ones pass (Tricky's)
}

/** Whether the picked world takes Tricky's reset placement (the rules word's kRuleResetAhead; pc/tracks/aipath.cpp). */
extern "C" int PcTracksResetAhead(void)
{
    return PcTracksActive() && (sRace.rules & kRuleResetAhead) != 0;
}

/** Whether the picked world takes Tricky's path switch (the rules word's kRulePathWeights; pc/tracks/aipath.cpp). */
extern "C" int PcTracksPathWeights(void)
{
    return PcTracksActive() && (sRace.rules & kRulePathWeights) != 0;
}

/** Whether the picked world takes Tricky's catch-up (the rules word's kRuleCatchup; pc/tracks/catchup.cpp). */
extern "C" int PcTracksCatchup(void)
{
    return PcTracksActive() && (sRace.rules & kRuleCatchup) != 0;
}

/** The catch-up's early distance (cm): the human's best progress under it changes the thresholds (0x115100). */
extern "C" float PcTracksCatchupEarly(void)
{
    return sRace.catchEarly;
}

/** The catch-up's course offset (cm), added to the thresholds times a difficulty factor (0x115100). */
extern "C" float PcTracksCatchupOffset(void)
{
    return sRace.catchOffset;
}

/**
 * Hook track_start (cRider::initPath, the rider just put at its start lane): while a track holds location 22, a lane
 * whose start @p pos lies more than kAirStart above the ground putAt dropped the rider to starts at its own height
 * (cRider::putAt with no drop: upright, the same anim), held by the gate until it opens.
 * @param rider  the rider just placed
 * @param pos    the lane's start (moved by the start gate's offset), as initPath passed it to putAt
 * @param dir    the lane's direction
 */
extern "C" void PcHook_track_start(cRider* rider, t4Vector* pos, t4Vector* dir)
{
    if (!PcTracksActive() || !rider)
        return;
    const float above = pos->z - rider->mPosition.z;
    const int air = above > kAirStart;
    if (air)
        rider->putAt(*pos, *dir, -1.0f, 5);
    if (!PcRollbackResimulating()) {
        sRace.airStarts += air;
        HostLog("tracks", "rider %d: lane start %.0f cm above the ground%s", rider->mAIIndex, above,
                air ? ": starts in the air" : "");
    }
}

/**
 * Called by host/gfx's cUIStateStack::render2D (the host's traversal, uigroups.cpp) after each state's onRender2D,
 * while the draws are still noted as that state's (they anchor as the HUD's): after the HUD's ("hud", cOVStateHUD1P),
 * each of its panels whose rider has a lap text (LapCallout) shows it with the pop-out of the HUD's mission text
 * (onRender2D's event state 0x3A, "MISSION SUCCESS": HUD element 0x3A, scale 0.4 to 1, the alpha fading over the last
 * 0.4 of its time), stretched over Tricky's 2.5 s. That state cannot take the text itself: its string is a fixed one
 * (.rodata 0x46EC18), one state serves both split-screen panels, and the rider metrix's HUD FX 27 starts it. The draw
 * state is set as onRender2D sets its own (its 640 x 480 view); the text goes through the HUD's renderText, a panel's
 * index reflecting it as the HUD does player 2's. Presentation only: the lap texts' ages are AI ticks.
 * @param state  the state just drawn
 */
extern "C" void PcTracksHudRender(struct cUIState* state)
{
    static int hud;
    if (!hud)
        hud = GetHashValue32("hud");
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!state || state->mHashName != hud || !PcTracksActive() || !game || !game->AI || !game->ViewMan ||
        cRenderToggles_m_DisableHUD || !sTrkGrMan)
        return;
    cOVStateHUD1P* h = (cOVStateHUD1P*)state;
    int any = 0;
    for (int k = 0; k < 2; k++) {
        const int a = h->mRiderInfo[k].rider;
        any |= a >= 0 && a < 6 && sRace.lapText[a].tick != 0;
    }
    if (!any)
        return;
    tHUDDef* defs = game->ViewMan->m_uiNumView == 1 ? D_004768B0 : D_004773F0;
    cGraphicsMan* gm = sTrkGrMan;
    sDrawState*& top = gm->m_pCurrentDrawState;
    top[1] = top[0];
    top++;
    gm->PushViewport();
    gm->PushView();
    *top = sTrkDefaultDrawState;
    // onRender2D's draw state (its bit-field view of m_bitGroups[1]: 2 at bit 23, 0 at 20, 0x14 at 12, 5 at 2) and
    // the element's layer (m_bitGroups[2] bits 5-9, as its setDrawLayer)
    top->m_bitGroups[1] = (top->m_bitGroups[1] & ~(3u << 23 | 3u << 20 | 0xFFu << 12 | 0x1Fu << 2)) |
                          2u << 23 | 0x14u << 12 | 5u << 2;
    top->m_bitGroups[2] = (top->m_bitGroups[2] & ~0x3E0u) | (((unsigned int)defs[0x3A].layer << 5) & 0x3E0u);
    gm->SetView1(sTrkIdentity);
    gm->SetViewportWindow(0.0f, 0.0f, (float)gm->GetScreenWidth(), (float)gm->GetScreenHeight(), 1);
    gm->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    for (int k = 0; k < 2; k++) {
        const int a = h->mRiderInfo[k].rider;
        if (a < 0 || a >= 6 || !sRace.lapText[a].tick)
            continue;
        LapText& t = sRace.lapText[a];
        const int age = game->AI->AITick - t.tick;
        if (age >= kLapTextTicks || age < 0) {
            if (age >= kLapTextTicks)
                t.tick = 0;
            continue;
        }
        const float u = (float)age / (float)kLapTextTicks;
        float scale[2] = {u * 0.6f + 0.4f, u * 0.6f + 0.4f};
        tARGB colour;
        defs[0x3A].getColour(colour);
        if (u > 0.6f)
            colour.A *= 1.0f - (u - 0.6f) * 1.6666666269302368f;
        h->renderText(h->mpHUDFont, defs, 0x3A, t.text, k, scale, 0, &colour, 0, cOVStateHUD1P::kPivotFromDef,
                      cOVStateHUD1P::kPivotFromDef);
    }
    top--;
    gm->PopViewport();
    gm->PopView();
}

/** Showoff's clock of the picked world (round T5F; its behaviour member, version 6): 1/100 s; 0 none. */
extern "C" int PcTracksShowoffClock(void)
{
    return sRace.showoffClock;
}

/** Showoff's medals of the picked world (round T5F4; its behaviour member, version 7). */
extern "C" int PcTracksShowoffMedals(unsigned int least[3])
{
    for (int k = 0; k < 3; k++)
        least[k] = sRace.medals[k];
    return sRace.medals[0] != 0;
}

/**
 * Round OM1b (host/gfx's RenderModel): whether @p inst is an imported course's pickup that the shown rider has taken
 * in a Jam (each rider's own pickups: it stays live for the others, but not drawn for this one). Presentation only.
 */
extern "C" int PcTracksPickupHidden(const tInstanceRecord* inst)
{
    if (!sRace.nPickups || !inst || !PcNetFormatPickupsPerRider() || !SSXApp || !SSXApp->Game)
        return 0;
    for (int w = 0; w < 8 && 32 * w < sRace.nPickups; w++) {
        unsigned int bits = (unsigned int)PcNetFormatPickupViewWord(w);
        while (bits) {
            const int k = 32 * w + __builtin_ctz(bits);
            bits &= bits - 1;
            if (k < sRace.nPickups && InstanceOf(SSXApp->Game, sRace.pickup[k].handle) == inst)
                return 1;
        }
    }
    return 0;
}
