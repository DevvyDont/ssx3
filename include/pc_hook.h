/**
 * @file pc_hook.h
 * @brief PC_HOOK: named hook points in the decomp (src/) for the PC port's pc/ layer (pc/README.md).
 *
 * `PC_HOOK(name, args...);` marks a place where a PC-only feature may act.
 * `PC_HOOK_HANDLED(name, args...)` is the expression form, for a place where a PC feature may take over: the literal
 *    0 in the PS2 build (the arguments dropped unevaluated: `if (PC_HOOK_HANDLED(...)) break;` folds away), and
 *    `PcHook_<name>(args...) != 0` on the host, whose hook returns int (nonzero: handled, skip the PS2 code). Such a
 *    hook is declared with PC_HOOK_DECL_INT.
 *  - The PS2 build (HOST not defined): `((void)0)`. The arguments are dropped unevaluated, so the unit compiles to the
 *    same object as without the hook (tools/full_check.sh: objdiff, elf_check byte-identical).
 *  - The host build (-DHOST): a call `PcHook_<name>(args...)` into pc/hooks.cpp, the dispatcher, which runs the
 *    features enabled for that hook (a setting, a game mode) and otherwise nothing: "classic", the PS2's behaviour.
 *
 * The contract (tools/pc/override_check.py checks 2 and 3):
 *  1. A statement: `PC_HOOK(name, a, b);`. It has no value; a hook that needs to change a value takes its address.
 *  2. No side effects in the arguments (`++`, `--`, assignments, calls that change state): the PS2 never evaluates
 *     them, so they would make the two builds behave differently. Pass variables, addresses, constants, `this`.
 *  3. Every hook is registered: one PC_HOOK_DECL line below (its C signature), its PcHook_<name> definition in
 *     pc/hooks.cpp, and a row in pc/hooks.tsv (name, src site, purpose, setting).
 *  4. With nothing enabled, a hook leaves the game's state as it found it: the classic determinism gate
 *     (tools/pc/classic_check.sh) compares a scripted race tick by tick.
 * Arguments are spelled for both builds (the PS2 preprocessor drops them, but they must still mean the same thing);
 * pointer parameters use incomplete `struct` types declared here, so the header needs no game header.
 */
#ifndef PC_HOOK_H
#define PC_HOOK_H

#ifdef HOST

#ifdef __cplusplus
#define PC_HOOK_DECL(name, params) extern "C" void PcHook_##name params
#define PC_HOOK_DECL_INT(name, params) extern "C" int PcHook_##name params
#else
#define PC_HOOK_DECL(name, params) extern void PcHook_##name params
#define PC_HOOK_DECL_INT(name, params) extern int PcHook_##name params
#endif
#define PC_HOOK(name, ...) PcHook_##name(__VA_ARGS__)
#define PC_HOOK_HANDLED(name, ...) (PcHook_##name(__VA_ARGS__) != 0)

/* ---- the registry: one PC_HOOK_DECL per row of pc/hooks.tsv, e.g. ----------------------------------------------
 * struct cRider;
 * PC_HOOK_DECL(race_tick, (struct cRider* rider, int tick)); */
struct cFEStateOptions;
struct cFEStateOptionsGame;
struct cUIThing;
/* The Options list: entry "1" is Graphics Options (pc/graphicsoptions.cpp), HUD Options leaves it (pc/options.cpp). */
PC_HOOK_DECL(options_screen, (struct cFEStateOptions* state));
PC_HOOK_DECL_INT(options_select, (struct cFEStateOptions* state, struct cUIThing* widget));
/* Game Options' entry "7" (Video Calibration, PS2-only) is the intro movies' toggle (pc/options.cpp). */
PC_HOOK_DECL(options_game_screen, (struct cFEStateOptionsGame* state));
PC_HOOK_DECL_INT(options_game_select, (struct cFEStateOptionsGame* state, struct cUIThing* widget));
/* Select Peak's 4th row, "Track Packs" (pc/fe/trackpacks.cpp, round FE2): the map template's spare "Mountain" row is
 * shown at style 0 in the offline front end (track_packs_row: cUITemplate_MAP::setupPeakInfo, after it hides the row,
 * and setupLayout's Select Peak case, after the peak info's help); accepting it opens the Track Packs browser
 * (track_packs_select, cFEStateEventSelect::onWidgetEvent, before the template: nonzero, handled); after a Track Packs
 * pick, back from My Rules or Bragging Rights returns to the browser's mode select instead of the map
 * (track_packs_back: *next, the state getPrevState built, may be replaced). */
struct cUITemplate_MAP;
struct cFEStateEventSelect;
struct cUIState;
PC_HOOK_DECL(track_packs_row, (struct cUITemplate_MAP* map));
PC_HOOK_DECL_INT(track_packs_select, (struct cFEStateEventSelect* state, struct cUIThing* widget, unsigned int event));
PC_HOOK_DECL(track_packs_back, (struct cUIState* state, void** next));
/* cRealFE::loadStartState's title case (the front end after a game module): when a Track Packs free ride has ended
 * (Quit from its results or its pause menu), the browser's mode select of that track opens instead of the title
 * (track_packs_return: nonzero, handled; @p ui the front end's UI engine; pc/fe/trackpacks.cpp, round FR1). */
struct cUIEngine;
PC_HOOK_DECL_INT(track_packs_return, (struct cUIEngine* ui));
/* The same place, after an online hub race (round H2, pc/hub/hubrace.cpp): the hub's lobby or first page opens
 * instead of the title (hub_return: nonzero, handled). */
PC_HOOK_DECL_INT(hub_return, (struct cUIEngine* ui));
/* The main menu's fifth row, "Online" (round H1, pc/hub/hubpages.cpp): live while the setting `online` is 1
 * (main_menu_online, cFEStateMainMenu::onPreRender2D: nonzero, the row is not greyed), and Cross on it opens the
 * online hub (main_menu_select, cFEStateMainMenu::onWidgetEvent's kONNEXT, before the PS2's paths: nonzero,
 * handled). */
struct cFEStateMainMenu;
PC_HOOK_DECL_INT(main_menu_online, (struct cFEStateMainMenu* state));
PC_HOOK_DECL_INT(main_menu_select, (struct cFEStateMainMenu* state, struct cUIThing* widget));
/* Setup Character opened by the online hub's Riders menu (round H1, Customize; pc/hub/hubriders.cpp): its back and
 * its Continue return to the Riders menu (char_setup_event, cFEStateCharSetup::onWidgetEvent, before the PS2's
 * events: nonzero, handled); its equip screens stay the game's. */
struct cFEStateCharSetup;
PC_HOOK_DECL_INT(char_setup_event, (struct cFEStateCharSetup* state, struct cUIThing* widget, unsigned int event));
/* Character select opened by the online hub's Riders tab (round UX3, Change rider; pc/hub/hubriders.cpp): its pick
 * and its back return to the Riders tab, Options and Load game do nothing (char_select_event,
 * cFEStateCharSelect::onWidgetEvent, before the PS2's events: nonzero, handled); the stats panel shows each rider's
 * maximum, the online rule (char_select_stats, cFEStateCharSelect::updateWidget, after the seven reads: @p stats may
 * be changed); pc/ui draws the pick panel and the prompt bar over the screen (char_select_render, onRender2D). */
struct cFEStateCharSelect;
PC_HOOK_DECL_INT(char_select_event, (struct cFEStateCharSelect* state, struct cUIThing* widget, unsigned int event));
PC_HOOK_DECL(char_select_stats, (struct cFEStateCharSelect* state, int character, int* stats));
PC_HOOK_DECL(char_select_render, (struct cFEStateCharSelect* state));
/* Round UX4: the game load screen (cGameLoadScreen, main/loadscreens) of an online (descriptor) race:
 * game_load_2d (render) draws pc/ui's loading screen (the riders' cards, the event panel; pc/hub/hubload.cpp) and
 * nonzero skips the screen's own 2D (cUIEngine::render2D); game_load_pictures (loadTexture) nonzero skips its two
 * CharaPics / the coursePics upload, which only that 2D shows. Both 0 offline and in classic. Round OL3: game_load_hold
 * (loseFocus, asked every frame once the game module has loaded) nonzero keeps the screen until the race server's go,
 * so every rider's intro starts together (pc/net PcNetLoadHold); 0 offline, in classic and without a client session. */
struct cGameLoadScreen;
PC_HOOK_DECL_INT(game_load_2d, (struct cGameLoadScreen* screen));
PC_HOOK_DECL_INT(game_load_pictures, (struct cGameLoadScreen* screen));
PC_HOOK_DECL_INT(game_load_hold, (struct cGameLoadScreen* screen));
/* Round LS: the way back from an online race to the menus (pc/hub/hubreturn.cpp). fe_preload_2d (cPreFELoadScreen::
 * render) and fe_load_2d (cFELoadScreen::render, when the fade does not cover the screen) draw pc/ui's results screen
 * and nonzero skip the load indicator / the front-end load screen's own 2D; fe_load_hold (cLoadScreen::loseFocus, once
 * the load is at 100%: every load screen's) nonzero keeps the screen up (the results' shortest showing). All 0 offline,
 * in classic and for any other load screen. */
struct cPreFELoadScreen;
struct cFELoadScreen;
struct cLoadScreen;
PC_HOOK_DECL_INT(fe_preload_2d, (struct cPreFELoadScreen* screen));
PC_HOOK_DECL_INT(fe_load_2d, (struct cFELoadScreen* screen));
PC_HOOK_DECL_INT(fe_load_hold, (struct cLoadScreen* screen));
/* Round COOPLOAD: co-op Conquer the Mountain's one loading screen between two parts (pc/hub/coopload.cpp), in the two
 * modules between the ones above that have no online screen: fe_render (cRealFE::render, before its fade) nonzero drew
 * the frame, closed; game_preload_2d (cPreGameLoadScreen::render) nonzero skips the load indicator. Else 0. */
struct cRealFE;
struct cPreGameLoadScreen;
PC_HOOK_DECL_INT(fe_render, (struct cRealFE* fe));
PC_HOOK_DECL_INT(game_preload_2d, (struct cPreGameLoadScreen* screen));
/* cGame::update's 30 fps lock (cAppMan::mLock30Fps: split screen, or a painted area), kept or lifted by the setting
 * ps2_30fps_lock (pc/framerate.cpp); @p views is the number of views (2: split screen). */
PC_HOOK_DECL(game_lock30fps, (int* lock, unsigned int views));
/* cFELocale::getStringByHash: the PC's wording for @p key in language @p lang (pc/text.cpp, setting pc_text); nonzero:
 * *text is the string to return. */
PC_HOOK_DECL_INT(locale_text, (int lang, unsigned int key, unsigned short** text));
/* cFEStateTitle::onUpdate, every frame on the title: any key, gamepad button or left click continues; the prompt
 * follows the device (pc/title.cpp, setting title_any_input). */
struct cFEStateTitle;
PC_HOOK_DECL(title_update, (struct cFEStateTitle* state));
/* cKeyboardPopup::onUpdate, every logic step the game's on-screen keyboard updates: the PC keyboard types into its box
 * (pc/textentry.cpp, host/plat/textinput.c; setting keyboard_typing). */
struct cKeyboardPopup;
PC_HOOK_DECL(keyboard_update, (struct cKeyboardPopup* kb));
/* cKeyboardPopup::onInputBegin, before the keyboard looks at the input: nonzero takes it (round H7, pc/textentry.cpp:
 * the pad's Paste on Square, L1 / R1 held back on a keyboard of capitals only; setting keyboard_typing). */
struct cUIInput;
PC_HOOK_DECL_INT(keyboard_input, (struct cKeyboardPopup* kb, struct cUIInput* input));
/* cGame::update, once per simulation tick, just before cAI::update: the riders' pads hold this tick's input (after
 * cSSXApp::preUpdate's cInputPad::update and, online, cInputSync::aiupdate). Round N0d: the per-tick input recorder
 * (pc/record/inputrecord.cpp, setting input_record); later the online client's input seam (docs/online/DESIGN.md). */
struct cGame;
PC_HOOK_DECL(tick_input, (struct cGame* game));
/* cGame::update, at the end of each simulation tick (after cAI::update, the world script, the crowds and the particles,
 * the AI bucket merged): the state the next tick starts from. Round N0b: the per-tick state hash and the scripted
 * runs' clean stop (pc/net/statehash.cpp, SSX3_STATE_HASH, SSX3_EXIT_TICK); later the rollback's tick boundary. */
PC_HOOK_DECL(tick_end, (struct cGame* game));
/* cSSXApp::preUpdate, for each of the two ports, just before cInputPad::update takes the consumed pad line (@p count
 * values at @p values, in the pad cache's ring; count 0: no device in the port): the controls' consume-time filters
 * (round C1, pc/controls/state.cpp; docs/port/CONTROLS.md 1.3): the menu layout, the keyboard's Spin layer and the
 * punch guard write the line in place, with the rider state after the last tick; none on, it passes through. */
PC_HOOK_DECL(pad_line, (int pad, int count, void* values));
/* cGame::update's entry, once per game frame (each update after cSSXApp::preUpdate fed the pads): online rollback's
 * frame boundary (pc/net/rollback.cpp, SSX3_ROLLBACK / SSX3_SYNCTEST): the frame's record, the snapshot, the sync
 * test's rollback and re-simulation. Off: returns at once. */
PC_HOOK_DECL(update_begin, (struct cGame* game));
/* cGame::update's end: online rollback closes the first-run frame's sound record (pc/net/sndseam.cpp). */
PC_HOOK_DECL(update_end, (struct cGame* game));
/* cWorldCache::update, after the world view's update: nonzero skips the hull-page work (updatePages, cStreamMan) in a
 * re-simulated tick (pc/net/rollback.cpp; docs/online/RESIDENCY.md H3). */
struct cWorldCache;
PC_HOOK_DECL_INT(world_pages, (struct cWorldCache* cache));
/* cWorldCache::addBxStreamDataTest, once a stream block's memory is taken (@p data; @p key its resource id): the world
 * pools' guard (a section resource bigger than its pool's block stops the game, naming it, instead of running past the
 * block) and their counters (pc/tracks/pools.cpp; docs/tracks/T0.md 8). */
PC_HOOK_DECL(world_alloc, (struct cWorldCache* cache, int type, unsigned int key, int size, void* data));
/* cSSXScriptEngine::GetScriptFromCategory's pick and OnStartScript's actor variations: 1 before the cast's BXrand
 * draws, 0 after them. In a descriptor race they draw from a stream of the race's own (pc/net/race.cpp; docs/online/
 * RACE.md section 10): the cast poses the riders, and BXrand is the presentation's stream, drawn per view. */
PC_HOOK_DECL(script_cast, (int on));
/* cReplay::saveFrame, after the AI generator's state (AIgetseed) is written into a replay frame, and
 * cReplay::restoreFrame, after it is read back (AIsetseed): a descriptor race's per-rider AIrand streams go with the
 * frame (pc/net/race.cpp, round G2), so the results' replay re-simulates the race as it was ridden. */
struct cBxReplayFrame;
PC_HOOK_DECL(replay_frame_save, (struct cBxReplayFrame* frame));
PC_HOOK_DECL(replay_frame_restore, (struct cBxReplayFrame* frame));
/* Round N7 (pc/net/race.cpp; docs/online/SESSION.md section 22): the humans past the replay's two input caches
 * (cReplay::InputCache[2]; slots 2-5 of a descriptor race) get caches of their own at race_players, so the results'
 * replay plays every human's commands. replay_caches_move (cReplay::rewind, lastFrame, stepFrame, rewindFrame, after
 * the game moves its caches to PlaybackTick) moves those too; replay_cache_remove (cPlayer::~cPlayer, before the
 * game's removeCache) frees a player's own. */
struct cReplay;
struct cPlayer;
PC_HOOK_DECL(replay_caches_move, (struct cReplay* replay));
PC_HOOK_DECL(replay_cache_remove, (struct cPlayer* player));
/* Round N10 (pc/net/race.cpp; docs/online/SESSION.md section 25): the replay's key frames hold the whole race's
 * state every second (cReplay::saveFrame), in blocks of a fixed size (cReplay::init: 0x14000 bytes, ten of them) that
 * cReplayFramePtr::write never checks. Two humans fit (the PS2's); six humans' frames reach 0x14000 and wrote past
 * their block (the race server's crash, a zeroed cFlagManager). replay_frame_blocks (cReplay::init, before the blocks
 * are allocated) gives a descriptor race with more than two humans blocks of twice the size; replay_frame_room
 * (cReplayFramePtr::write, before the copy) grows a replay frame's block when a write would pass its end. */
struct cReplayFramePtr;
PC_HOOK_DECL(replay_frame_blocks, (struct cReplay* replay));
PC_HOOK_DECL(replay_frame_room, (struct cReplayFramePtr* frame, int bytes));
/* SSX3_HEAP_GUARD (pc/heapguard.cpp, round N11; a test switch, off by default): cMemMan_alloc gives each block of the
 * game heap's bottom and pools kRoom more bytes (heap_guard_size, before the allocation) and writes a canary and a
 * trailer past the size asked for (heap_guard_alloc, after its fill); cMemMan_internalBlockSize answers the size asked
 * for (heap_guard_block_size); cMemMan_internalFree checks the canary (heap_guard_free); each tick the heap is
 * walked. */
PC_HOOK_DECL(heap_guard_size, (int* size, int headersize));
PC_HOOK_DECL(heap_guard_alloc, (void* block, int size, const char* name, int headersize));
PC_HOOK_DECL(heap_guard_block_size, (void* block, unsigned int* size));
PC_HOOK_DECL(heap_guard_free, (void* block));
/* Each human's replay input cache (cReplayCache) holds 0x1000 command runs, the PS2's; dense analog input fills it in a
 * few minutes, and a full cache ends the whole replay's recording (ReplayError), so six humans' races lose their
 * replay six times as often. replay_cache_new (the cache's constructor) nonzero: the hook gave CmdFrame a larger buffer
 * (a descriptor race); replay_cache_add (cReplayCache::addCmdFrame) nonzero: the hook appended the run to a larger
 * buffer (pc/net/race.cpp; round N11). */
struct cReplayCache;
union tControlCmd;
PC_HOOK_DECL_INT(replay_cache_new, (struct cReplayCache* cache));
PC_HOOK_DECL_INT(replay_cache_add, (struct cReplayCache* cache, union tControlCmd* cmd));
/* cSpinControl::update reads the command's GrabID (a signed byte) and indexes kGrabDB (15 grabs) with it. A results'
 * replay whose rider has left the race's path reads its recorded commands in another state, so GrabID holds other
 * bits: grab_id turns a value outside -1..14 into -1 (no grab) instead of reading past the table (the replay's crash
 * in cRiderAnimBase::play; pc/net/race.cpp, round N11). */
PC_HOOK_DECL(grab_id, (struct cRider* rider, int* grab));
/* cSSXAudio::UpdateBoostBar's riders (the boost meter's charge and the uber countdown's beeps) are riders 0 and 1, the
 * split screen's humans: in a descriptor race the local human may ride any slot, so view 0's rider is the local
 * human's and view 1's is never it (boost_bar_rider, pc/net/race.cpp; round N11). */
struct cRider;
PC_HOOK_DECL(boost_bar_rider, (int view, struct cRider** rider));
/* cWorldView::update, after the sections' states: nonzero skips the stream foci's refresh (touchPage) in a
 * re-simulated tick (pc/net/rollback.cpp; RESIDENCY.md H3). */
struct cWorldView;
PC_HOOK_DECL_INT(stream_refresh, (struct cWorldView* view));
/* cGame::update's stream pause (updatePause_2306B8): *forced stays 0 to let the game decide; 1 pauses the frame as its
 * first run did, without the streamer flush (page work); 2 runs it unpaused. A re-simulated frame repeats its first
 * run's decision (pc/net/rollback.cpp; docs/online/ROLLBACK.md). */
PC_HOOK_DECL(stream_pause, (struct cGame* game, int* forced));
/* cGameViewMan::updateStreamFocus (from cGame::update and cGame::render): nonzero skips the cameras' stream focus
 * update; a re-simulated frame keeps the stream foci (the live streamer's) and sets each camera's readiness as its
 * first run's update or render left it (pc/net/rollback.cpp; docs/online/ROLLBACK.md §9). */
struct cGameViewMan;
PC_HOOK_DECL_INT(stream_focus, (struct cGameViewMan* views));
/* FrustumIntersector::FrustumIntersector, after the occlusion views and VU0's two matrices: nonzero skips the walk of
 * the world's cells in a re-simulated frame's dropped render (its lists: what the hook filed, the first run's lit
 * instances; pc/net/rollback.cpp, round RX; docs/online/ROLLBACK.md section 16). */
struct FrustumIntersector;
PC_HOOK_DECL_INT(frustum_walk, (struct FrustumIntersector* fi));
/* cDebugMenuScreen::update: nonzero starts the game as the menu's Start does. Online N1 (pc/net/race.cpp): a race
 * descriptor (SSX3_RACE, PcRaceLoad) is written into the back end and the race loads with no front end. */
struct cDebugMenuScreen;
PC_HOOK_DECL_INT(race_fe, (struct cDebugMenuScreen* menu));
/* cGame::load, after the offline seed (GMsrand(BXrand())): a descriptor race seeds the game's and the AI's random
 * streams from its race seed as the 2003 online game did (AIsetseed, GMsrand(AIrand())), plus the per-rider streams. */
PC_HOOK_DECL(race_seed, (struct cGame* game));
/* cGame::load's views: nonzero gives a descriptor race one full-screen view (the 2003 online game's, for any number of
 * humans), and race_camera then points it at the local slot's rider. */
PC_HOOK_DECL_INT(race_views, (struct cGame* game));
PC_HOOK_DECL(race_camera, (struct cGame* game));
/* cAI::InitPlayers' end: a descriptor race marks the humans of other machines remote (mIsLocal 0, mViewIndex -2) as the
 * 2003 online game did. */
struct cAI;
PC_HOOK_DECL(race_players, (struct cAI* ai));
/* cAI::InitPlayers, per human: nonzero when a descriptor race gave @p player (its slot @p slot, input map @p map) an
 * input of its own: the humans past the app's two inputs and pads (slots 2-5; online N2). */
struct cPlayer;
PC_HOOK_DECL_INT(race_player_input, (struct cPlayer* player, int slot, int map));
/* Round N7 (cAI::applyPlayerRulesCustom's entry): nonzero when human @p human's custom rules were applied here: a
 * human past the rules' two bragging-rights records (cBERules::mRules.Bragging[2]; slots 2-5 of a descriptor race)
 * gets the rules with no handicap instead of reading past the table (its start points, a full boost meter). */
PC_HOOK_DECL_INT(race_player_rules, (struct cAI* ai, struct cPlayer* player, int human));
/* cGMMPRaceHandler::init (the multiplayer race's game mode): nonzero when the race takes the network game's AI count,
 * the back end's (newRace.iNumberAI), instead of the split screen's 4: a descriptor race (online N humans, 6 - N
 * AI). */
struct cGameModeMan;
PC_HOOK_DECL_INT(race_mp_rules, (struct cGameModeMan* gm));
/* Round HL (fork issue #9; cGMMPRaceHandler::init, after the game's AI line-up): a descriptor race's riders are all
 * different characters: each human's and each AI slot's from the descriptor (the hub's picks), the game's next pick no
 * rider has where a rider before it already has that one. */
PC_HOOK_DECL(race_lineup, (struct cGameModeMan* gm));
/* cGame::update's entry: nonzero skips the frame (a descriptor race waiting at its load barrier); also where the
 * pre-race intro ends on its tick. */
PC_HOOK_DECL_INT(race_hold, (struct cGame* game));
/* cAI::update, before each rider's part of each pass (and 0 after the passes): the rider being updated, for the
 * per-rider AIrand streams of a descriptor race (docs/online/DESIGN.md §4.4). */
struct cRider;
PC_HOOK_DECL(ai_rider, (struct cRider* rider));
/* Track import (pc/tracks, docs/tracks/LOCATION22.md). cSSXApp::startGameLoad, before the game module is built: a
 * selected track enters the virtual location 22. cSSXApp::startFELoad: location 22 is restored. */
struct cSSXApp;
PC_HOOK_DECL(game_start, (struct cSSXApp* app));
PC_HOOK_DECL(game_load, (struct cGame* game));
PC_HOOK_DECL(game_focus, (struct cGame* game));
PC_HOOK_DECL(fe_start, (struct cSSXApp* app));
/* Round T5F5: game_purge (cGame::purge, before the in-game audio's de-init and purge): an imported track's sound
 * banks live in host memory, attached to bank slots 8 and 9; detached here, so cSSXAudio::InGamePurge's BANK_UnLoad
 * does not free them as game heap (a slot never allocated reads as keSoundMemLocation_Dynamic). */
PC_HOOK_DECL(game_purge, (struct cGame* game));
/* Round T7Q: instance_pool (cGame::load, after the instance manager is made with SSX 3's 64 records): on an imported
 * track, pc/tracks/pools.cpp makes it again with kHostInstances (the records AddSpline / AddMultiSpline copies take:
 * SSX 2000's SplinePaths, 80 on Snow Dream; cInstanceMan::allocInstance has no empty check). */
PC_HOOK_DECL(instance_pool, (struct cGame* game));
/* Round T7Q: object_hit (cRider::checkObjectCollisions, after the contact is kept as the rider's collide info, before
 * the response): on a world with SSX 2000's rule (response_before_hit_script false), an object with no node runs its
 * collide script now, and a contact its node takes softly (shouldRebound false: a Roller) reacts with a normal speed of
 * 0, the soft rebound's (pc/tracks/race.cpp; OG.md 24.3). */
struct tIntersectInfo;
struct tCollideInfo;
PC_HOOK_DECL(object_hit, (struct cRider* rider, struct tIntersectInfo* hit, struct tCollideInfo* info));
/* The same place: the boot's character profiles copied at the first front end's start, before the real or the debug
 * front end runs, for every descriptor race of the process (round H2, pc/net/race.cpp). */
PC_HOOK_DECL(race_boot, (struct cSSXApp* app));
/* A save's load (cBESaveInterface::loadSaveGame, loadSaveProfile): the boot's autoload runs it before the first front
 * end's start, so the boot's profiles and rules are copied here first, before a save's career reaches them (round N6,
 * pc/net/race.cpp). */
struct cBESaveInterface;
PC_HOOK_DECL(race_save_load, (struct cBESaveInterface* save));
/* save_collect_recount (cBESaveInterface::loadSaveProfile): each collect record's count set from its found bits, as
 * cBEMissionInterface::setBit counts them (PC builds to 0.9.6 never stored the count: pc/quirks.cpp). */
PC_HOOK_DECL(save_collect_recount, (int profile));
/* Each location-keyed retail save write that aliases or records location 22 (site: 0 rider bests, 1 top-5 tables,
 * 2 medal and rewards, 3 the visited bit, 4 a collect pool's bits): nonzero skips it while an imported track holds
 * location 22. */
PC_HOOK_DECL_INT(track_save, (int site, int location));
/* cGameModeMan::raceFinish, after the retail results: a rider's final score, an imported track's own record. */
PC_HOOK_DECL(track_finish, (int rider, unsigned int score));
/* cSSXScriptEngine::FillOrientationFromObjectOrientationInfo: the "current location" anchor section of location
 * @p location (cSSXScriptEngine_locationSectionTable, read-only data on the host), which pc/tracks may replace. */
PC_HOOK_DECL(track_anchor, (int location, int* section));
/* cOVTemplate_PauseMenu::onCreateScreen, before the rows are labelled: the menu's @p count option ids, which pc/tracks
 * may shorten (an imported track drops Transport and Map: they move to other locations of the world). */
PC_HOOK_DECL(track_pause_menu, (int* options, int* count));
/* cOVState_FINAL_STANDINGS's option buttons: nonzero hides the button of @p option (cOVState_overlayOptionTextIDs:
 * Go To Map, Next Event) for an imported track. */
PC_HOOK_DECL_INT(track_results_option, (int option));
/* Round N3D (pc/net/race.cpp; docs/online/RACE.md section 12): an online race's results. net_results_menu
 * (cOVState_FINAL_STANDINGS::onGainTransition): nonzero gives the results the 2003 network game's menu, its one
 * choice (8, leave); net_results_leave (cOVStateManager_gotoNextOverlay, the final standings' choice 8): nonzero, the
 * online layer has gone back to the menus (cGame_exit, as the network game did) instead of the Quit dialog. */
PC_HOOK_DECL_INT(net_results_menu, (struct cUIState* state));
PC_HOOK_DECL_INT(net_results_leave, (int choice));
/* Round N3J (pc/net/race.cpp; docs/online/SESSION.md section 17): net_results_name (cOVState_FINAL_STANDINGS::
 * onGainTransition, a row's name just set): in a descriptor race the row of a human (@p rider: its rider index) reads
 * its player's name, every human's (the game names the first two humans only, the rest by character). */
struct cUIText;
PC_HOOK_DECL(net_results_name, (struct cUIText* text, int rider));
/* Round N7 (pc/net/race.cpp; docs/online/SESSION.md section 22): an online race's results mark this machine's human
 * and every human's medal. net_results_highlight (cOVState_FINAL_STANDINGS::onGainFocus, before the rows' fades): in a
 * descriptor race the local human's row pulses (the game's: humans 1 and 2, the split screen's), and *first and
 * *second are cleared; net_results_medals (onGainTransition, the medals just set): each human in the top three gets
 * its medal (the game's rule for its two humans, for every human). */
struct cUIState;
PC_HOOK_DECL(net_results_highlight, (struct cUIState* state, int* first, int* second));
PC_HOOK_DECL(net_results_medals, (struct cUIState* state));
/* Round RS (pc/net/race.cpp; docs/online/MODES_ONLINE.md section 15, fork issue #11): net_results_records
 * (cOVStateManager_gotoOverlay, the event's end, a top-5 table took a score): nonzero, no records screen (the 2003
 * network game's way: straight to the results). Online the records the game took are its slots 0 and 1, whoever plays
 * here, on maxed stats; the race's end and its leave put the tables back. @p event: cGameEvent. */
PC_HOOK_DECL_INT(net_results_records, (int event));
/* Round N3H (pc/net/colours.cpp; docs/online/RACE.md section 14): the course-progress widget's marks of another
 * human in its player's colour (cHUDRadar::renderTracker). @p phase 0: rider @p rider's arrow was drawn from @p verts
 * (drawn again, tinted); 1: its icon is chosen (*icon); 2: its icon was drawn from @p verts (its fill painted). */
struct tBxVertex;
PC_HOOK_DECL(net_radar, (int phase, int rider, int viewer, int* icon, struct tBxVertex* verts));
/* Round SU (pc/net/spectate.cpp; docs/online/RACE.md section 15, fork issue #62): net_tracker_rider
 * (cOVStateHUD1P::onRender2D, before panel @p panel's course-progress tracker draws): *rider, the panel's rider, may be
 * replaced by the rider the tracker shows. An online spectator watching a computer keeps the local rider's panel (a
 * computer has no cRiderMetrix), so its tracker showed the local rider's finished progress (100%). */
PC_HOOK_DECL(net_tracker_rider, (int panel, struct cRider** rider));
/* Round SV1 (pc/net/spectate.cpp; docs/online/SPECTATORS.md): net_panel_flags (cOVStateHUD1P::onRender2D, panel
 * @p panel's render flags just worked out): *flags may be cleared. A live spectator watching a computer keeps the
 * presented rider's panel (a computer has no cRiderMetrix): its place, points, speed and meters are another rider's,
 * so they are hidden (the clock and the course-progress tracker stay). */
PC_HOOK_DECL(net_panel_flags, (int panel, int* flags));
/* Round N3D (pc/net/race.cpp): an online race's sound, one view on each machine. snd_speaker (cSSXAudio::
 * PlayPositional, before the radius): a human with no view on this machine (another machine's) speaks as an AI rider
 * does (*isHuman 0: the 100 m radius, no side pan); snd_one_view (cSSXAudio::Calc3DPos): nonzero, a voice of the
 * split screen's side pan is placed by its position instead, as in single player. Split screen is unchanged. */
struct cBankMonitorInstance;
PC_HOOK_DECL(snd_speaker, (int* isHuman, int viewport));
PC_HOOK_DECL_INT(snd_one_view, (struct cBankMonitorInstance* source));
/* Round SS (fork issue #105; pc/net/watchsound.cpp): while this machine's view is on another rider (spectating, the
 * replay viewer), that rider is the audio's player. snd_player (after each test of a local human in the player's own
 * sounds: cSSXAudio::TurboOn .. PlayWipeoutRecoverFull): nonzero when this machine's answer to "is @p rider the
 * player?" differs from the game's (mIsHuman and mIsLocal); @p site, the function, for the trace. snd_player_view
 * (where those sounds index their per-view state by the rider's mViewIndex): *view, 0 for the watched rider, 1 for the
 * local rider (a view a descriptor race never shows). snd_focus_rider (after cSSXAudio::GetFocusRider(-1) in the arcade
 * voice's checks, ChangePosition and UpdateLandedUber): *rider, the watched rider. Round RM1: the three in
 * cSSXAudio::Wipeout (the crowd's fall cheer, the music's dip), snd_focus_rider in PlayerResetEvent (the dip) and
 * UpdateAirTimeVolume (the long air's duck) too. */
PC_HOOK_DECL_INT(snd_player, (struct cRider* rider, const char* site));
PC_HOOK_DECL(snd_player_view, (struct cRider* rider, int* view));
PC_HOOK_DECL(snd_focus_rider, (struct cRider** rider));
/* cRider::initPath, the rider's distance left just set at its start, and cRider_checkTrackPathEvents, the distance
 * left just measured (in and out): an imported track's lap gate adds the laps still to ride (pc/tracks/race.cpp). */
PC_HOOK_DECL(track_path_init, (struct cRider* rider));
PC_HOOK_DECL(track_path_dist, (struct cRider* rider, float* distLeft));
/* cRider::applyJumpPop, before the early take-off damping (x 0.694 within 0.54 s of a landing, off the superpipes):
 * nonzero skips it for an imported track whose source game has no such damping (rider_rules, pc/tracks/race.cpp). */
PC_HOOK_DECL_INT(takeoff_damping, (struct cRider* rider));
/* cAnimNode::updateIntersectInfo, before an animated mesh's motion is added to a hit (its velocity and spin; the rider
 * rides relative to it, cGroundMotion::setupGroundVectors): nonzero leaves the hit without it, for an imported track
 * whose source game's ground contact carries no motion (rider_rules ground_motion, pc/tracks/race.cpp). */
PC_HOOK_DECL_INT(anim_ground_still, (struct tIntersectInfo* hit));
/* Round TS: cGroundMotion::setupGroundVectors and cRailslideMotion::step (handplantcontrol.cpp), the rider's surface
 * just taken from its ground hit: track_ground_fx marks a ride surface on a moving object (Tricky's contact type 2).
 * cBoardTrailFX::shouldPlow, cBoardWakeFX::update and cDynamicSprayFX::update: board_fx_off nonzero lays no board
 * trail, wake or spray there, for an imported track whose source game has none on a moving object (rider_rules
 * moving_ground_board_fx, pc/tracks). */
PC_HOOK_DECL(track_ground_fx, (struct cRider* rider, struct tIntersectInfo* hit));
PC_HOOK_DECL_INT(board_fx_off, (struct cRider* rider));
/* cResetControl::gainFocus (a reset begins) and cRider::switchToResetPath (halfway through its fade, before SSX 3's
 * placement: nonzero, handled): an imported track whose source game resets ahead of the rider takes its own reset
 * path and point; cRider::checkAIPathSwitch (nonzero, handled): such a track's own path switch (rider_rules,
 * pc/tracks/aipath.cpp; round R4). cResetControl::update, as the reset hands the rider to natural air
 * (track_reset_end): such a track's reset start speed (round T7E). */
PC_HOOK_DECL(track_reset_begin, (struct cRider* rider));
PC_HOOK_DECL(track_reset_end, (struct cRider* rider));
PC_HOOK_DECL_INT(track_reset_path, (struct cRider* rider));
PC_HOOK_DECL_INT(track_path_switch, (struct cRider* rider, int keep));
/* cComputer::getControlCmd, before the rubber band (cRider::updateTimeWarp of cComputer::setupWarp's warp; nonzero:
 * handled): an imported track whose source game has its own catch-up sets the computer's time scale by that rule
 * (pc/tracks/catchup.cpp; round R4C). */
PC_HOOK_DECL_INT(track_warp, (struct cRider* rider));
/* cRailslideMotion::resolve, the sphere mask just set for the object test (outside an uber grind): an imported track
 * whose source game tests objects on a rail with the terrain test's spheres sets that mask (rider_rules,
 * pc/tracks/race.cpp; round R4D). */
PC_HOOK_DECL(track_rail_spheres, (struct cRider* rider));
/* cRider::initPath, the rider just put at its start lane (@p pos, @p dir; cRider::putAt dropped it to the ground): an
 * imported track's lane that starts in the air is put back at its own height (pc/tracks/race.cpp). */
struct t4Vector;
PC_HOOK_DECL(track_start, (struct cRider* rider, struct t4Vector* pos, struct t4Vector* dir));
/* cRider::updateTerminalVelocity, the boost row of its top-speed table just picked from mBoostStrength (0-3): an
 * imported track whose source game rides a speed power-up at a full boost's top speed (Tricky's 0x1179a4) takes row 3
 * while the rider's mPowerUpBoostTimer runs (rider_rules, pc/tracks/race.cpp; round R5). */
PC_HOOK_DECL(track_powerup_speed, (struct cRider* rider, int* boostRow));
/* cSSXAudio::StartLocationMusic (the hub test) and cSSXAudio::GetSongCategory: the race's location id, which an
 * imported track's location 22 answers as its host event's location (pc/tracks/location.cpp); and the mountain
 * radio's peak ambience (@p type: the caller's ePeakBit, kPEAKBIT_FromLocation to take it from the location). */
PC_HOOK_DECL(track_music_location, (int* location));
struct cSSXAudio;
PC_HOOK_DECL(track_music_peak, (struct cSSXAudio* audio, int* peak, int type));
/* cGame::render and cGame::renderVideo (a scripted scene's frame, after its black clear colour), just before DrawFrame:
 * an imported track's frame clears to its source game's colour (Tricky's open sky bands; pc/tracks/sky.cpp). */
PC_HOOK_DECL(track_clear_colour, (struct cGame* game));
/* FrustumIntersector's constructor (host block), the guard band its VU0 test files boxes by (the host stands the view
 * frustum in): while an imported track holds location 22, the PS2's guard band, so the fixed crossing lists hold what
 * they hold on the PS2 (pc/tracks/frustum.cpp; docs/tracks/OG.md 13.1). @p m: 16 floats, row vectors. */
PC_HOOK_DECL(track_guard_band, (float* m));
/* cCamera::updateCamMat, at its end: an imported track's far plane is its source game's course draw distance (SSX
 * 2000's: 400 m on Pipe Dream) in place of the painter's 300 m default and the view manager's MaxFar; the algorithms'
 * own far still caps it (pc/tracks/sky.cpp; docs/tracks/OG.md 20.9). */
struct cCamera;
PC_HOOK_DECL(track_draw_distance, (struct cCamera* camera));
/* Free Ride as a standalone single event (Track Packs' Free Ride; pc/tracks/freeride.cpp). cOVStateHUD1P::onUpdate: the
 * event (its HUD flags row) and game mode the HUD shows. cGFGateState::gainFocus, the gate a free ride skips (@p mode:
 * the race's game mode): the run's start. cOVStateManager_triggerFinishOverlay and cOVStateManager_gotoOverlay's
 * post-event case: the game mode and event (null: not read there) the finish overlay and the results are chosen by.
 * cOVState_BASSSP_QUAL_FINISHOV::onCreateScreen and cOVState_PEAKCHAL_RESULTS::onCreateScreen, at their end: the
 * finish overlay's and the results' texts. */
PC_HOOK_DECL(freeride_hud, (int* event, int* mode));
PC_HOOK_DECL(freeride_start, (int mode));
PC_HOOK_DECL(freeride_overlay, (int* mode, int* event));
struct cUIState;
PC_HOOK_DECL(freeride_screen, (struct cUIState* state));
// Round OF1: the multi-rider free ride's world and rules (pc/net/freeride.cpp).
struct tPathStartpoint;
PC_HOOK_DECL_INT(freeroam_section, (int being, int cmd, int location));
PC_HOOK_DECL_INT(freeroam_game_mode, (int mode));
PC_HOOK_DECL_INT(freeroam_cash, (int kind, int amount));
PC_HOOK_DECL_INT(freeroam_collectible, (struct cRider* rider));
PC_HOOK_DECL(freeroam_spawn, (struct cRider* rider, struct tPathStartpoint** start));
PC_HOOK_DECL(freeroam_finish, (struct cRider* rider, int type, int* finish));
/* Round FZ (fork issue #80): cRider::checkForReset, before its test: while online Free Ride offers @p rider the
 * finish-zone reset, the reset button's press (*isResetInput, cleared) is that reset, not the game's own. */
#ifdef __cplusplus       // C files include this header too, and have no bool
PC_HOOK_DECL(freeroam_reset, (struct cRider* rider, bool* isResetInput));
#endif
PC_HOOK_DECL_INT(freeroam_mission, (int cmd));
PC_HOOK_DECL_INT(freeroam_paths, (int section));
/* Round FC: freeroam_track_start (cGFTrackStartState::gainFocus, its next state chosen): the career's path rides a
 * course's location straight from the track start (kGFSM_Riding: the career's free roam through the courses); a
 * multi-rider free ride on a course goes through the event start (EventStart, PreEvent: the race layer's barrier, Gate,
 * Riding) as the backcountry's does. @p next the next state, @p startup its startup flag. */
PC_HOOK_DECL(freeroam_track_start, (int* next, int* startup));
/* Round MR (pc/net/marathon.cpp; docs/online/MODES_ONLINE.md section 18): a Marathon run (a peak run for 1-6 riders)
 * keeps each location's path file as that location's own path system instead of replacing gPaths (marathon_paths:
 * cAI::swaploadInjectedPathFile, a file the game's rule accepted; nonzero, handled: the file is the hook's); the game's
 * unload frees them before it purges gPaths (marathon_paths_end: cGame::purge, @p paths gPaths). */
PC_HOOK_DECL_INT(marathon_paths, (int section, char* data));
PC_HOOK_DECL(marathon_paths_end, (char* paths));
/* Round MR: a replay frame's path ids (cRiderHandler::writeToReplayFrame / readFromReplayFrame, @p write 1 / 0): a
 * Marathon rider's paths are its own location's, not gPaths' (@p ids: the track and AI path's). */
PC_HOOK_DECL(marathon_replay_paths, (struct cRider* rider, int* ids, int write));
/* Round MR: cBEScoreInterface::processRiderRanking (a human's place, after the race): a Marathon run has no career
 * medal, prize, trophy or rival messages (the race layer ranks the riders); nonzero: handled, the career's step
 * skipped. @p rider the race rider. */
PC_HOOK_DECL_INT(marathon_rewards, (int rider));
/* Round MR: cOVStateManager_getResultsOverlay: a Marathon run's results are the final standings (every rider, the
 * network game's one choice), not the career's peak challenge screen (its Transport and Restart choices); nonzero:
 * handled. @p event the game event. */
PC_HOOK_DECL_INT(marathon_results, (int event));
/* Round MR: cGMTimeHandler::init, cGMPointHandler::init (the peak events' handlers): a Marathon run's character table
 * (cGameModeMan::iCharacters, iCheatCharacters: the results' rows) holds every rider's, not the one player's alone;
 * round MH: a Race's clock is the run's lenient limit, not the career's goal. @p gm the game mode manager. */
PC_HOOK_DECL(marathon_lineup, (struct cGameModeMan* gm));
/* Round MH: cAI::UpdateRankingPlacement (the riders' keys just taken, before the sort): a Marathon Race's places by
 * each rider's progress along the whole run (@p keys by rider index, larger first). cOVStateHUD1P::onUpdate (after
 * updateRadarRiders): a Marathon run's course-progress tracker is the whole run's (@p flags the HUD's widget flags). */
struct cAI;
PC_HOOK_DECL(marathon_rank, (struct cAI* ai, int* keys));
PC_HOOK_DECL(marathon_radar, (int flags));
/* Round FR: freeroam_collect_inst (cCollectPool::collectInst, a location's global scripts listing its collectibles): a
 * multi-rider free ride takes every collectible out of the world, as every game path but the career's does (nonzero:
 * out; D8: no collectibles). */
PC_HOOK_DECL_INT(freeroam_collect_inst, (unsigned int inst));
/* Round OF2: freeroam_hud (cOVStateHUD1P::onUpdate, before its clock): the HUD's widget flags and its clock kind; a
 * multi-rider free ride shows no collectibles, money or two-rider points comparison, and the session's clock when the
 * host set a timer. freeroam_hud_clock (the same, the clock's ticks just taken): the session's ticks left. */
PC_HOOK_DECL(freeroam_hud, (int* flags, int* timer));
PC_HOOK_DECL(freeroam_hud_clock, (int* ticks, int* warn));
/* Round OM1a (pc/net/format.cpp; docs/online/MODES_ONLINE.md section 9): online Showoff, the 1v1 trick format.
 * net_trick_finish (cGMMPSlopeHandler::raceFinish, a rider's finish or time-out, before the score is stored): a rider
 * on AUTO (the server's bot) finishes with its frozen score (*points; nonzero: a finish, not a did-not-finish);
 * net_trick_ranked (the same, the event over, after sortScores(2)): the places follow the format's result;
 * net_contact_off (cRider::checkOpponentCollisions, each pair): nonzero, no contact for the pair (a rider on AUTO is
 * ghosted). */
PC_HOOK_DECL_INT(net_trick_finish, (int rider, int* points, int dnf));
PC_HOOK_DECL(net_trick_ranked, (int rider));
/* Round EV (pc/net/format.cpp; docs/online/MODES_ONLINE.md section 16): net_event_finish (cGameModeMan::raceFinish,
 * right after the event's handler stored a rider's result, before the back end records it): the backcountry Jam
 * (cGMRivalPointHandler, path 2) in a Jam or a Showoff: a rider on AUTO finishes with its frozen score, and once the
 * event is over every rider is ranked by the format's rules (the handler ranks riders 0 and 1 only). Round AF
 * (pc/net/race.cpp): an online Race's rider who never crossed the finish line is placed after every rider who did. */
PC_HOOK_DECL(net_event_finish, (int rider));
PC_HOOK_DECL_INT(net_contact_off, (struct cRider* a, struct cRider* b));
/* Round OL1a (pc/net/match.cpp; docs/online/MODES_ONLINE.md section 10): a private lobby's match. net_results_rows
 * (cOVState_FINAL_STANDINGS::onGainTransition, the rows' count just chosen, before they are filled): a match over
 * heats puts its standings into the game's tables; round RS: a Jam's or a 3-6 rider trick event's results list every
 * rider (*count raised; pc/net/format.cpp). net_contact_off (above) also ghosts every pair with `contact 0`. */
PC_HOOK_DECL(net_results_rows, (int* count));
/* Round HR (pc/net/match.cpp; docs/online/HEATS_UI.md, fork issue #43): between a match's heats each player sees
 * the career's heat standings (cOVState_HEAT_STANDINGS, "42freestyle_standings"). net_heat_standings
 * (cOVState_HEAT_STANDINGS::onCreateScreen, its screens just added): nonzero, handled: the match fills it (the
 * career's rows, scores and menu are not); net_heat_standings_focus (its onGainFocus, after the base's): nonzero,
 * handled: the local rider's row pulses (the career pulses human 1's heat row). */
PC_HOOK_DECL_INT(net_heat_standings, (struct cUIState* state));
PC_HOOK_DECL_INT(net_heat_standings_focus, (struct cUIState* state));
/* Round OM1b (pc/net/format.cpp; docs/online/MODES_ONLINE.md section 11): online Jam, the 2-6 rider trick format.
 * net_checkpoint (cGMMPSlopeHandler::riderCheckpointHit, a human's checkpoint): nonzero, handled, *secs (in: the
 * checkpoint's bonus) the verdict: in a Jam each rider's own count and clock; with 3-6 riders and no format the game's
 * rule over the whole field (L2: the handler holds two counts). net_rider_clock (cRider::updateFinishTest, the clock
 * in whole seconds just read): a Jam rider's own clock (*secs). net_hud_clock (cOVStateHUD1P::onUpdate, the ticks
 * left) and net_sound_clock (the countdown's seconds left): the local rider's own clock. rider_draw
 * (cRider::renderBody, begin 1 before the rider's model and 0 after): a Jam's other riders drawn as ghosts. */
PC_HOOK_DECL_INT(net_checkpoint, (int player, int* secs));
PC_HOOK_DECL(net_rider_clock, (struct cRider* rider, int* secs));
PC_HOOK_DECL(net_hud_clock, (int* ticksLeft));
PC_HOOK_DECL(net_sound_clock, (int* secsLeft));
PC_HOOK_DECL(rider_draw, (struct cRider* rider, int begin));
/* Round DR1 (pc/net/leaver.cpp; docs/online/MODES_ONLINE.md section 30): an online Race doesn't wait for a rider whose
 * player is gone. net_leaver_out (cAI::isRaceFinished, a human not home): nonzero, the race ended without it, as with
 * a computer rider still out; net_leaver_finish (cGameModeMan::raceFinish, before the handler): this finish may end
 * the race so; nonzero, the handler is left out (a rider the race ended without, home after its end);
 * net_leaver_coasts (cGFFinishlineState::update, the wait for every human to slow down): nonzero, not for this one. */
PC_HOOK_DECL_INT(net_leaver_out, (int player));
PC_HOOK_DECL_INT(net_leaver_finish, (int rider));
PC_HOOK_DECL_INT(net_leaver_coasts, (int player));
/* Round DR2 (pc/net/leaver.cpp; docs/online/MODES_ONLINE.md 31): the finish clock, a Race's stopwatch turned into the
 * last seconds the riders still out have. net_finish_clock (cOVStateHUD1P::onUpdate, the race clock's value): *ticks
 * the time left, *warn 1 (a countdown), *flags without the hundredths, *low the ticks its colour flashes below, or -1:
 * steady in it. net_finish_clock_sound (cSSXAudio::UpdateTimedEvent, an event without a time limit): nonzero while it
 * counts down, so the countdown's beeps sound (net_sound_clock has the seconds). */
PC_HOOK_DECL(net_finish_clock, (int* ticks, int* warn, int* flags, int* low));
PC_HOOK_DECL_INT(net_finish_clock_sound, (void));
/* Round UX2 (pc/net/format.cpp; docs/online/MODES_ONLINE.md L5): the HUD's live standings in a Showoff, a Jam or a
 * 3-6 rider trick event. net_hud_standings (cOVStateHUD1P::onUpdate, after the flags for two riders or more): nonzero,
 * the standings panel (flag 0x10) is shown instead of the course place (flag 1) with the riders' live scores (the
 * three places' ids and scores out). */
PC_HOOK_DECL_INT(net_hud_standings, (int* flags, int* rider, int* score));
/* Round OL1a (pc/net/pause.cpp): the private lobby's host's End match: pause_menu_text labels its pause row (after the
 * rows' labels), net_end_title retitles the game's Quit dialog it opens, net_end_yes takes its Yes (the request to the
 * server; the dialog closes back to the race). */
PC_HOOK_DECL(pause_menu_text, (void* screen, int* options, int count));
PC_HOOK_DECL(net_end_title, (struct cUIText* title, int type));
PC_HOOK_DECL_INT(net_end_yes, (int type));
/* Round SVH (pc/net/pause.cpp): online, pause_menu_help (cOVTemplate_PauseMenu::onWidgetEvent, a row's focus, after
 * the game set its help line) rewrites Quit's line (back to the lobby, a rider's or a spectator's) and End match's. */
PC_HOOK_DECL(pause_menu_help, (struct cUIText* text, int option));
/* Round N3E (pc/net/pause.cpp; docs/online/SESSION.md section 14): the pause menu of an online race runs over the
 * race. pause_open (cGame::update's overlays, the menu just triggered and its pause state pushed): nonzero, the pause
 * state keeps the race's flags, the pause sound plays and the frame simulates (no sound pause); pause_live (cGame::
 * update with the menu open, cOVTemplate_PauseMenu::onCreateScreen's sound pause): nonzero, the race runs on;
 * pause_menu (cOVTemplate_PauseMenu::onCreateScreen, after track_pause_menu): the rows (online: Return, Options,
 * Quit); pause_quit (cOVTemplate_PauseMenu::onWidgetEvent, Quit): nonzero, the race was left as a drop for the menus
 * (no Quit dialog). Offline all four leave the PS2's pause. */
PC_HOOK_DECL_INT(pause_open, (struct cGame* game));
PC_HOOK_DECL_INT(pause_live, (struct cGame* game));
PC_HOOK_DECL(pause_menu, (int* options, int* count));
PC_HOOK_DECL_INT(pause_quit, (int option));
/* Round OL4 (pc/net/pause.cpp; SESSION.md section 33): pause_ctrl (cGame::activatePauseMenu, a local rider's
 * controller id, before its pad is read): online, *ctrlId becomes 0, this machine's pad (the race reads the local
 * slot's samples from port 0): the descriptor binds slot 1 to port 1, which has no pad on a PC, so a client in slot 1
 * never saw START. Offline the PS2's id. */
PC_HOOK_DECL(pause_ctrl, (int* ctrlId));
/* Round OL4: pause_hold (cGame::activatePauseMenu, first): online, nonzero before the race's start (the intro, the
 * gate's countdown): the menu would stay open as the race starts under it, the start dropped the menu but left its
 * pause state on the stack, and every later menu then stopped the race (the leftover state's flags). */
PC_HOOK_DECL_INT(pause_hold, (struct cGame* game));
/* Round PM (fork issue #46): net_finish_unpause (cGFFinishlineState::gainFocus, first: an event's or a heat's end):
 * online, a pause menu still open is closed as its Return closes it (its states, the PDA backdrop, its pause state);
 * the finish line's purge took the menu but left its pause state, and the next heat's menu then stopped the race. */
PC_HOOK_DECL(net_finish_unpause, (struct cGame* game));
/* Tricky's Cracked panes (pc/tracks/hits.cpp, round R2B; docs/tracks/TRICKY.md 20). track_object_hits
 * (cRider::objectIntersect, after the static-object test): the rider's @p n hits, all of them (the game keeps one);
 * track_rider_touchdown (cAirMotion::resolve, a touchdown): the surface landed on (a pane's glass cover stands for the
 * pane); track_rider_collide (cRider::updateSplit10, before the collide dispatch): the pane contacts kept for the rider
 * this tick take strength off by Tricky's rule and run the panes' collide (crack) and expire (break) world scripts. */
struct tIntersectInfo;
PC_HOOK_DECL(track_object_hits, (struct cRider* rider, struct tIntersectInfo* hits, int n));
PC_HOOK_DECL(track_rider_touchdown, (struct cRider* rider, struct tIntersectInfo* hit));
PC_HOOK_DECL(track_rider_collide, (struct cRider* rider));
/* Round T5F: Freestyle (Tricky's Showoff) as a standalone single event (Track Packs; pc/tracks/freestyle.cpp).
 * freestyle_rules (cGMBigAirHandler::init, at its end): the event is solo (no computer, no simulated score) and its
 * time limit Showoff's clock of the track. When the clock runs out the run is did-not-finish, SSX 3's own rule (round
 * T5F5, the user's decision; T5F's freestyle_timeout made it a finish). */
PC_HOOK_DECL(freestyle_rules, (struct cGameModeMan* gm));
/* Round T5F4: freestyle_jam (cGMRivalPointHandler::init, at its end): a Track Packs Freestyle on a course with no
 * Showoff clock (Untracked) runs SSX 3's Happiness Jam (game mode 6, event 5); its time limit is simDB row 14's. */
PC_HOOK_DECL(freestyle_jam, (struct cGameModeMan* gm));
/* Round BC1: freestyle_multi (cGMMPSlopeHandler::init, at its end): a Track Packs trick event in Multi Play runs on
 * its event's clock (location 22 has no time limit of its own: the handler's was none). */
PC_HOOK_DECL(freestyle_multi, (struct cGameModeMan* gm));
/* freestyle_hud (cOVStateHUD1P::onUpdate, its flags just taken from the event's row): no standings panel (0x10) for
 * one rider. cOVState_FINAL_STANDINGS::onGainTransition: freestyle_results (the rider rows' count just chosen) lists
 * the rider alone; freestyle_results_medal (the medals and the help text just set): no medal, no medal text
 * (FREESTYLE.md 3: the user's decision). */
PC_HOOK_DECL(freestyle_hud, (int* flags));
PC_HOOK_DECL(freestyle_results, (int* count));
PC_HOOK_DECL(freestyle_results_medal, (struct cUIState* state));
/* Round T5F4: freestyle_results_medal shows a solo course's medal by its points (Tricky's Showoff thresholds) and
 * keeps the track's bests; freestyle_preevent (cOVState_FREESTYLE_PREEVENT::onCreateScreen, at its end): a solo
 * course's goal (the medals' least scores) and clock in place of the single event's standings. */
PC_HOOK_DECL(freestyle_preevent, (struct cUIState* state));
/* Tricky's course sounds (pc/tracks/sounds.cpp, round R2C; docs/tracks/TRICKY.md 22). track_world_sound
 * (cSSXAudio::WorldSound, a world script's PlayAudio): nonzero on an imported track, whose sounds are Tricky's
 * (its course bank in slot 8, Tricky's radius, the delayed ones queued); 0 elsewhere (SSX 3's world sound). */
struct cSSXAudio;
struct tInstanceRecord;
PC_HOOK_DECL_INT(track_world_sound, (struct cSSXAudio* audio, struct tInstanceRecord* inst, int sound));
/* Round R2C2: spu_reverb_area (SNDDRV_setupSpuReverb): the start of the SPU2 reverb work area (64-byte units), which
 * the sound-RAM allocator stays below; the host moves it to the end of its raised SPU2 RAM (host/plat/audio.c), as its
 * reverb runs in its own buffer (pc/tracks/sounds.cpp; docs/port/AUDIO.md). */
PC_HOOK_DECL(spu_reverb_area, (short* start));
/* Round RJ: mix_voice_out (MIX_audioslice: an EE mixer voice's frames pulled, before they are added to the outputs):
 * while an online client's catch-up runs out of sight, a voice that is not the music's is added at the sound effects'
 * fading gain or not at all (nonzero: done, the slice's adds skipped; host/plat/audio.c PlatAudioMixVoice). */
PC_HOOK_DECL_INT(mix_voice_out, (int voice, int frames, int offset));
/* Round AU (fork issue #41): mix_voice_ramp (SNDMIXI_volramp: a voice whose gains changed, its first 16 frames
 * pulled, before they are added at the ramping gains): the same, for those frames (nonzero: done, the ramp's adds
 * skipped; host/plat/audio.c PlatAudioMixRamp). Without it every voice whose gains moved leaked 16 frames a buffer. */
struct SNDMIXVOICE;
PC_HOOK_DECL_INT(mix_voice_ramp, (struct SNDMIXVOICE* voice));
/* Round AU (fork issue #41): audio_world_painter (cSSXAudio::UpdateAudioWorldPainter, a local rider's tick, before
 * the painter's queries): under an online catch-up's music hold the world's music, mix and ambience triggers are left
 * out (nonzero: skipped; pc/net/netglue.cpp PcNetGlueMusicHold). Round RM1: while the view is on another rider they
 * are read at its place instead (pc/net/watchsound.cpp PcNetWatchSoundPainter; nonzero: done there). */
PC_HOOK_DECL_INT(audio_world_painter, (struct cSSXAudio* audio, struct cRider* rider));
/* Round N3G (pc/net/prerace.cpp; docs/online/SESSION.md section 16): an online race's way from the intro to the
 * countdown. transition_alpha (cTransitionMan::render, the alpha just computed, after its world painter reset): the
 * alpha drawn (the intro's held fade is not drawn while the start is shown; round RM1: nor the local rider's reset
 * fade while the view shows another rider); game_render_top (cGame::render, after the
 * UI): the skip's fade to black, the barrier's fade in and "WAITING FOR PLAYERS". Offline both do nothing. */
struct cTransitionMan;
PC_HOOK_DECL(transition_alpha, (struct cTransitionMan* tm, float* alpha));
PC_HOOK_DECL(game_render_top, (struct cGame* game));
/* Round N3I (pc/net/prerace.cpp; SESSION.md section 16.6): game_render_views (cGame::render, past its early returns,
 * before the views are drawn): the online wait's camera behind the local rider stands in for the camera's own pose
 * and lens for this render (game_render_top puts them back). Offline it does nothing. */
PC_HOOK_DECL(game_render_views, (struct cGame* game));
/* Tricky's particle emitters (pc/tracks/particles.cpp, round R2F; docs/tracks/TRICKY.md 24): track_particles_render
 * (cGame::render, after SSX 3's own particles) draws an imported track's live emitters. */
PC_HOOK_DECL(track_particles_render, (struct cGame* game));
/* Tricky's per-light lens effect (pc/tracks/lens.cpp, round R2K; docs/tracks/TRICKY.md 38): track_lens_render
 * (cGame::render, after SSX 3's light halos, per view) draws an imported track's lights' ring, glow and star. */
PC_HOOK_DECL(track_lens_render, (struct cGame* game, int view));
/* SSX (2000)'s crowd stands (pc/tracks/ogcrowds.cpp, round OM3; docs/tracks/OG.md 32): track_models_render
 * (cGame::render, after the world's models, per view) draws an imported track's CrowdBox rows of library models. */
PC_HOOK_DECL(track_models_render, (struct cGame* game, int view));
/* The online hub's rider scene (round H4, pc/hub/hubscene.cpp; docs/online/HUB.md section 17): a profile index from
 * kPcHubLookProfile (8) up names a scene rider's look (a lobby member's character and gear), not a saved profile.
 * look_profile (cBEBoltInterface::getCharProfile) sets *record to that look's character record; for any other index
 * it leaves *record as it was. */
PC_HOOK_DECL(look_profile, (int profileIndex, int characterId, void** record));
/* Round N9 (pc/net/race.cpp; docs/online/SESSION.md section 24): bolt_db_keep (func_0014C7A0, the race load's cut of
 * the bolt database: it keeps the items of players 0 and 1's characters and the computers' shown ones)
 * lists more character records whose shown items it keeps: an online race's humans (profile << 8 | character, at
 * most @p max, *count of them). Offline it lists none. */
PC_HOOK_DECL(bolt_db_keep, (int* records, int max, int* count));
/* Round QK1 (pc/quirks.cpp; docs/port/QUIRKS.md): retail calls that fed the callee an argument from a register the
 * call left set. The PS2 passes arguments in registers ($a0-$a3, $t0-$t3; a variadic callee spills all eight), so a
 * call written with an argument missing still passed whatever its register held; the decomp keeps the call as retail
 * wrote it (the PS2 objects match), and on the host the missing argument is stack garbage. At each site a hook makes
 * the call with the value the PS2 passed (nonzero: done). Always on, classic too: it is the PS2's behaviour.
 * quirk_preevent_title (cOVState_MULTI_PREEVENT::onCreateScreen, "title2"): "%s - %s" with only the location; the
 *    PS2's second %s read @p event (the event's name, still in $a3; 0 prints "(null)" on both).
 * quirk_bx_find_one_of (cBXString_findOneOf) and quirk_bx_find (cBXString::find1): strpbrk's set and strstr's
 *    substring reached the callee in $a1, the function's own second argument; *result gets the call's result. */
PC_HOOK_DECL_INT(quirk_preevent_title, (unsigned short* line, unsigned short* format, unsigned short* location,
                                        unsigned short* event));
PC_HOOK_DECL_INT(quirk_bx_find_one_of, (const char* string, const char* set, int* result));
PC_HOOK_DECL_INT(quirk_bx_find, (const char* string, const char* subString, char** result));
/* Round F2 (pc/framerate.cpp; docs/port/FRAMERATE.md section 12): the sun's lens flare between ticks at an uncapped
 * frame rate. sun_place (cSunHalo::Process, after GetScreenCoord): the sun's world point @p world this frame;
 * sun_flare (cSunHalo::Render): @p begin 1 before the sun's sprite, 0 after its lens elements (cSunHalo::RenderLens),
 * which the pacer then moves with the sun in the pictures between ticks. Presentation only: nothing is changed. */
struct cSunHalo;
PC_HOOK_DECL(sun_place, (struct cSunHalo* sun, const struct t4Vector* world));
PC_HOOK_DECL(sun_flare, (struct cSunHalo* sun, int begin));
/* Round SUN (pc/tracks/sun.cpp; docs/tracks/SUN.md): track_sun (cSunHalo::Process, at its top; view @p view's sun):
 * while an imported track holds location 22, its sun setting (none, or a direction, colour, intensity, lens, radius
 * and type) is written into render states 6 and 7's world-painter sun record, which location 22's queries leave at
 * SSX 3's defaults each frame. Presentation only: only cSunHalo reads the record. */
PC_HOOK_DECL(track_sun, (struct cSunHalo* sun, int view));
/* Round JP (pc/net/jampickups.cpp; docs/online/MODES_ONLINE.md section 13): a Jam's own pickups on SSX 3's courses (the
 * world scripts' trick multipliers, point icons and collectibles: a magnet node each). jam_pickup_touch
 * (cMagnetModifier::runCollide, a being touching the pickup): nonzero, the shared magnet takes no rider (the rider's
 * own catch, flight and take are the Jam's). wscript_callc (luno's VM, a script's C call): nonzero, handled, *ret set
 * (the Jam's take of a pickup for one rider runs the pickup's collide script with only its effect: the shared object is
 * not changed). jam_pickup_hidden (cMoveNode::render, after its visibility test): nonzero, the shown rider took it (not
 * drawn); jam_pickup_flight (the same): nonzero, in flight to the shown rider (its halos drawn at the flight's place,
 * none at home: round PM); jam_pickup_xf (the same, the model's transform just chosen): the flight's transform;
 * jam_pickup_box (the same, the cull box): the box at the flight's place (round PM). Presentation only, all four.
 * jam_object_hits (cRider::objectIntersect, the rider's static-object hits): a rider's own taken or in-flight pickups
 * leave its hits (*n less), as the game's hidden pickup is not hit: the rider's collision of the tick goes to whatever
 * else it touches. */
struct cMagnetModifier;
struct cMoveNode;
PC_HOOK_DECL_INT(jam_pickup_touch, (struct cMagnetModifier* magnet, int being));
PC_HOOK_DECL_INT(wscript_callc, (int func, int numArgs, void* args, void* ret));
PC_HOOK_DECL_INT(jam_pickup_hidden, (struct cMoveNode* node));
PC_HOOK_DECL_INT(jam_pickup_flight, (struct cMoveNode* node));
PC_HOOK_DECL(jam_pickup_xf, (struct cMoveNode* node, void* xf));
PC_HOOK_DECL(jam_pickup_box, (struct cMoveNode* node, void* box));
PC_HOOK_DECL(jam_object_hits, (struct cRider* rider, struct tIntersectInfo* hits, int* n));

/* Round MW (pc/net/viewer.cpp, pc/net/freeride.cpp; docs/online/MODES_ONLINE.md section 18.6): what one machine
 * shows in an online race. story_movie (cGFTrackStartState::preloadUpdate, a peak's first-time intro, @p location its
 * peak): nonzero, the career's story movie stays out of the intro's NIS list (the in-engine opening plays).
 * world_flash (the world scripts' Lightning, @p being its rider): nonzero, no flash and no thunder on this machine (a
 * rider it does not show). sky_swap (cSectionMan::skySwap, a sky pending and its swap triggered): nonzero, handled (a
 * multi-rider world keeps every sky section loaded). sky_view (cGame::render, before view @p view's sky box): the sky
 * of the rider that view shows. */
struct cSectionMan;
PC_HOOK_DECL_INT(story_movie, (int location));
PC_HOOK_DECL_INT(world_flash, (int being));
PC_HOOK_DECL_INT(sky_swap, (struct cSectionMan* sm));
PC_HOOK_DECL(sky_view, (struct cGame* game, int view));
/* Round MST (pc/net/freeride.cpp; docs/online/MODES_ONLINE.md section 18.8; fork issue #96): view_sections
 * (cGame::render, at view @p view's start): in a multi-rider world the world sections the shown rider's career would
 * not draw (another location's, a commit's ahead of the rider's Activate) are left out of the view's draw; nothing
 * the simulation reads changes. view_sections_end (after the view's patches): they are back. */
PC_HOOK_DECL(view_sections, (struct cGame* game, int view));
PC_HOOK_DECL(view_sections_end, (struct cGame* game, int view));

/* Round IS (pc/net/intro.cpp; docs/online/MODES_ONLINE.md section 20; fork issue #48): the in-engine openings of the
 * online events. start_sequence (cSSXScriptEngine::AppendStartSequence, an event's first start; *@p table the game
 * path's fly-in list): a trick course opens as the career's event start does (the course's establishing shot, the
 * approach, the start). track_intro (cGFTrackStartState::preloadInit; *@p first its mPlayFirstTimeBCVideo): every
 * online event on the backcountry (14-16) opens with the helicopter's arrival, as the career's first visit does. */
PC_HOOK_DECL(start_sequence, (int** table));
PC_HOOK_DECL(track_intro, (int* first));

/* Round HB (pc/net/dropin.cpp; docs/online/MODES_ONLINE.md section 16.6; fork issue #82, an experiment): the
 * backcountry Race's drop-in start. countdown_beep (cGFGateState::gainFocus, its first beep, @p second 3): nonzero,
 * left out (a drop-in race's gate comes at the end of the countdown, which ran over the helicopter's drop). */
PC_HOOK_DECL_INT(countdown_beep, (int second));
/* nis_skip_prompt (cOVStateHUD1P::onUpdate, a skippable NIS): nonzero, its "Press X to skip" not shown (a drop-in
 * race's helicopter after the barrier: the pads are neutral, no skip is taken). */
PC_HOOK_DECL_INT(nis_skip_prompt, (int unused));
/* Round HB2: rider_reset (cRider::initAlways, at its end: a loaded rider reset for a new run, stood at the gate): in a
 * drop-in race from the helicopter's end to the gate's opening, the rider is held in the air above its spot instead
 * (the event start's and the gate's restarts run in frames without a tick). */
PC_HOOK_DECL(rider_reset, (struct cRider* rider));
/* Round GS1 (pc/sitstart.cpp; the sit-down start): rider_reset also sits a race rider down at its start (every Free
 * Ride; the courses with no gate of their own) as a Big Challenge's rider sits (cRider::initForMission). gate_sit
 * (cGateControl::doSit, the sitting rider's tick: nonzero, handled: its get-up timed by the countdown, the pad not
 * read), gate_getup (cGateControl::doGetupFromSit: nonzero, handled: the descriptor's sit_start 1 holds the rider
 * until GO, then pushes it off; sit_start 2, round GS1c, pushes it off at its get-up's halfway and hands it its controls
 * at GO) and
 * gate_countdown (cGFGateState::gainFocus, game modes 4-6, which skip the gate: nonzero, the countdown runs). */
PC_HOOK_DECL_INT(gate_sit, (struct cRider* rider));
PC_HOOK_DECL_INT(gate_getup, (struct cRider* rider));
PC_HOOK_DECL_INT(gate_countdown, (int mode));
/* Round DT (pc/net/dropin.cpp; docs/online/MODES_ONLINE.md section 16.7; fork issue #102): event_music
 * (cOVState_MULTI_PREEVENT::onLoseFocus, the pre-event overlay's close: cSSXAudio::StartEventWithNoStartGate, the
 * event's song): nonzero, left out (a later heat of the backcountry's drop-in trick event closes it at its restart:
 * its song starts at its GO). */
PC_HOOK_DECL_INT(event_music, (int unused));

/* Round PO (pc/net/podium.cpp; docs/online/MODES_ONLINE.md section 25; fork issue #76): the career's podium after an
 * online event. net_podium (cSSXScriptEngine::AppendEndEventSequence, at its top: the finish line's end-of-event
 * sequence): in a descriptor race the podium's script (the champion's, cast with the first three of the race's
 * standings) is queued where the event has one, or nothing; nonzero, handled (the career's rules skipped). */
struct cSSXScriptEngine;
PC_HOOK_DECL_INT(net_podium, (struct cSSXScriptEngine* engine));
/* Round MP (pc/net/podium.cpp; MODES_ONLINE.md section 25.6; fork issue #76): a Marathon run's podium. net_podium_load
 * (cSSXScriptEngine::AsyncLoadTrack, at its end: the track start's script load, by the back end's location, the run's
 * start): a Marathon run also loads its finish course's script filter table (kept aside) and script bank (bank 1).
 * net_podium_anchor (cSSXScriptEngine::FillOrientationFromObjectOrientationInfo: "the current location's" anchor
 * section, *@p section): while a Marathon run's podium is queued, its finish course's. */
PC_HOOK_DECL(net_podium_load, (struct cSSXScriptEngine* engine));
PC_HOOK_DECL(net_podium_anchor, (int* section));
/* Round MPD (pc/net/podium.cpp; MODES_ONLINE.md section 25.8): net_podium_reset (cRider::OnEndObjectUse, before its
 * cRider::initAlways: the end of a rider's part in a script resets it for a new run): once a descriptor race's podium
 * has begun, nonzero: no reset; the rider keeps the race's finish and result and stays where the podium left it,
 * static (the reset made it unfinished at its start gate: a Marathon run's winner timed out at once past the run's
 * clock, the results' "Draw", or rode the run again behind the results). */
PC_HOOK_DECL_INT(net_podium_reset, (struct cRider* rider));
/* Round COFLOW (pc/net/podium.cpp; docs/online/CTM3_TECH.md 11): net_podium_part (cRider::OnInSeqUpdate, before the
 * rider's own animation step): a rider's part in a script moves on. In a podium that stands teams on its steps, the
 * team's other riders (the script has a part for one a step) are placed beside it and move with a part of the same
 * script. Presentation: the podium plays after the race. */
struct cScriptPlayerEntity;
PC_HOOK_DECL(net_podium_part, (struct cRider* rider, struct cScriptPlayerEntity* entity, float frame, float delta,
                               int events));

/* Round MU (fork issues #51-#53; docs/port/AUDIO.md): the online events' music. music_song (cMusicSys::StartSong, at
 * its end): a song starts (the [music] trace counts it; pc/net/netglue.cpp). music_event (cSSXAudio::HandleMusicEvent:
 * a script's music event @p id, or the transport's, @p transport set): nonzero, left out: online, a script's song
 * change (21-25) while the event's song plays, before the countdown or under a catch-up's music hold
 * (pc/net/netglue.cpp).
 * music_heats (cSSXAudio::OnFinishEvent, the focus rider's finish: *@p heat and *@p next its cGameModeMan iHeatNum and
 * iNextHeat): online, a match's heat with another to come reads as the career's heat before the next one, so Big Air
 * and Super Pipe hold their song between heats as the career does (pc/net/match.cpp). */
struct cMusicSys;
PC_HOOK_DECL(music_song, (struct cMusicSys* music));
PC_HOOK_DECL_INT(music_event, (struct cSSXAudio* audio, int id, int transport));
PC_HOOK_DECL(music_heats, (int* heat, int* next));
/* Round HS (pc/net/match.cpp; docs/port/AUDIO.md): music_finish (cSSXAudio::OnFinishEvent, after its own choice, *end
 * nonzero when the song is to end there, state 10): online, a finish with riders still riding or another heat to come
 * holds the song in its prepare phase instead (state 36, as the career's Big Air between heats; *end cleared); the
 * song ends when the race's results come. */
struct cSSXAudio;
PC_HOOK_DECL(music_finish, (struct cSSXAudio* audio, int* end));
/* Round COFLOW (pc/hub/coopload.cpp): loading_loop (cSSXAudio::StartLoadingLoop, fade -1, and StopLoadingLoop, its
 * fade): between two parts of a co-op Conquer the Mountain session the loading screen's loop plays on through the
 * front end (it faded out there and began again a second later); nonzero, handled. */
PC_HOOK_DECL_INT(loading_loop, (struct cSSXAudio* audio, float fade));
/* Round MU (fork issue #52): audio_duck (cSSXAudio::DuckVolume: the controls of @p mask ducked to @p level, the music
 * under a speech line among them): nonzero, left out: a duck (a level below 1) under an online catch-up's music hold,
 * whose speech is muted and whose ducks, stepped per frame at up to 32 times the race's pace, cut the music in and out
 * (pc/net/netglue.cpp). */
PC_HOOK_DECL_INT(audio_duck, (struct cSSXAudio* audio, int mask, float level));
/* Round TN (pc/objwalk.cpp): a bucket walk's node freed under it. bucket_update (cBucketMan::updateBucket, before
 * @p node's update; @p next the node after it, read first, and @p index the bucket): nonzero, left out: @p node was
 * destroyed since the walk read it (a script run by the node before it killed it). The PS2 calls its update through
 * the base vtable ~cObjNode left (an empty body) and goes on through its links, which the free leaves; the host's
 * vptr is the block's first word, the one the free overwrites. objnode_life (~cObjNode: @p alive 0; cBucketMan::add,
 * a node linked into a bucket, a new one in the freed block among them: 1) marks or clears a watched node. */
struct cObjNode;
PC_HOOK_DECL_INT(bucket_update, (struct cObjNode* node, void* next, int index));
PC_HOOK_DECL(objnode_life, (struct cObjNode* node, int alive));
/* Rounds MT and AU2 (fork issue #86; pc/monstertricks.cpp): subtle monster tricks (the setting
 * subtle_monster_tricks). monster_speech (cSSXAudio::SpeakArcadeUberMilestone, its checks passed, before its speech
 * request: @p ev 8 for a monster trick, 1 and 2 the other uber milestones): nonzero, handled: the sting plays at once
 * on a stream of its own, no request made. arcade_milestone (the same, its speech event 8499 queued);
 * speech_play (cSpeechSys::PlayEvent, a speech started on instance @p instance: @p event the speech driver's event,
 * @p handle the stream request's); snd_update (cSSXAudio::Update, first: each audio update, before the streams'
 * volumes are applied; shared, pc/hooks.cpp) plays the sting at its level and fades it out before its voice-over.
 * monster_trick_hud (host/drafts/cOVStateHUD1P_onRender2D.cpp: the HUD effect 50's MONSTER TRICK picture, at its
 * progress @p p): nonzero, drawn instead (nothing). trick_name_hud (the same file: the HUD effect 0's trick name
 * @p text in the overlay at the bottom): nonzero, drawn instead: a monster's name in the picture's orange. */
struct cSSXAudio;
struct cOVStateHUD1P;
struct tHUDDef;
struct cRiderMetrix;
PC_HOOK_DECL_INT(monster_speech, (struct cSSXAudio* audio, int ev));
PC_HOOK_DECL(arcade_milestone, (int ev));
PC_HOOK_DECL(speech_play, (int instance, int event, int handle));
PC_HOOK_DECL(snd_update, (struct cSSXAudio* audio));
PC_HOOK_DECL_INT(monster_trick_hud, (struct cOVStateHUD1P* hud, struct tHUDDef* defs, int riderIndex, float p,
                                     struct cRiderMetrix* metrix));
PC_HOOK_DECL_INT(trick_name_hud, (struct cOVStateHUD1P* hud, struct tHUDDef* defs, int riderIndex, const char* text));
/* Round ANN (pc/net/announcer.cpp): speech_request (cSpeechSys::AddRequest, first: speech instance @p instance asked
 * for line @p requestId spoken by @p identity: 10 the DJ, 11 the PA, 12 the arcade voice, else a rider's character):
 * nonzero, refused (the request is not added; the caller posts nothing). Online, the PA's lines are refused on the
 * backcountry (locations 14-16), in a Marathon run and while this machine spectates; SSX3_SPEECH_TRACE=1 logs every
 * request. */
struct cSpeechSys;
PC_HOOK_DECL_INT(speech_request, (struct cSpeechSys* speech, int instance, int requestId, int identity));
/* Round SHF (fork issue #95): the setting music_order, Shuffle (the default) or Classic (the PS2's).
 * music_pick (cSSXAudio::PickRandomSong, at its end: the PS2's pick in mCurrentSongNum, its random draws taken): with
 * Shuffle the song may be replaced from the pool's shuffle bag, drawn with a generator of its own (pc/musicorder.cpp).
 * options_sound_screen (cFEStateOptionsSound::onCreateScreen, at its end) and options_sound_change (its onWidgetEvent's
 * kONCHANGE, first: nonzero, handled): Sound Options' entry "7" (the PS2's online voice chat row, hidden offline) is
 * the setting's row, "Music order: Shuffle / Classic" (pc/options.cpp). */
struct cFEStateOptionsSound;
PC_HOOK_DECL(music_pick, (struct cSSXAudio* audio));
PC_HOOK_DECL(options_sound_screen, (struct cFEStateOptionsSound* state));
PC_HOOK_DECL_INT(options_sound_change, (struct cFEStateOptionsSound* state, struct cUIThing* widget));
/* Rounds MI and MI2 (song packs: SSX Tricky's and SSX (2000)'s songs from the player's own discs; pc/packmusic.cpp,
 * docs/tracks/MUSIC.md): music_songs (cMusicSys's constructor, at its end: music.inf read): the mounted packs' songs
 * join the list after the front-end songs (counted with them, so the custom playlist lists them; Radio BIG's
 * playlist.inf names leave them out), up to kMaxSongs (128 on the host) in all; music_song_path (cSongInstance's
 * constructor, after mPath is built): a pack song's folder replaces the music big's prefix in @p path (0x40 bytes). */
struct cSongConfiguration;
struct tSongMask;
PC_HOOK_DECL(music_songs, (struct cMusicSys* music));
PC_HOOK_DECL(music_song_path, (char* path, struct cSongConfiguration* config));
/* The custom playlist (cFEStateRequestLine's constructors, cSSXAudio::InGameInit; cFEStateRequestLine::onWidgetEvent's
 * kONPREV; cFEStateAudioOptions's constructor): music_owned_songs (after the profile's owned songs are read into
 * *@p owned): the packs' songs are owned, listed and toggled like the PS2's own, in the lodge's store too (never for
 * sale; the store's counts, SONG_STORE, leave them out: its free songs, prices and cash are SSX 3's);
 * music_playlist_load (after the profile's playlist word is read into *@p playlist): the packs' ticked songs
 * (settings.ini music_pack_songs, by name) join it, bits the packs' songs took over left out; music_list_order (after
 * generatePlayList filled @p order, @p count songs): the packs' songs move after SSX 3's (the store's for sale
 * included); music_playlist_save (before the profile's words are stored, SONG_PROFILE: SSX 3's songs only): a pack
 * song's preview ends, and the packs' ticks are saved; music_playlist_created (after *@p created = the profile's
 * playlist has songs): a pack's ticked song counts, so a playlist of pack songs alone opens the custom modes. */
PC_HOOK_DECL(music_owned_songs, (struct tSongMask* owned));
PC_HOOK_DECL(music_playlist_load, (struct tSongMask* playlist));
PC_HOOK_DECL(music_list_order, (int* order, int count));
PC_HOOK_DECL(music_playlist_save, (struct tSongMask* playlist));
PC_HOOK_DECL(music_playlist_created, (int* created));
/* music_preview (cMusicSys::PreviewSong, before the song's PREVIEW event goes to the menu song): nonzero when song
 * @p song is a pack song, whose own preview plays (the song itself, about 20 s, its fade, then the menu song again);
 * music_active_songs (cMusicSys::SetActiveSongs, the list set): an empty list (a playlist of a pack's songs only, the
 * pack removed) gets Radio BIG's songs, where the PS2's next pick would never end (NextActiveSong); music_ramp
 * (cSSXAudio::UpdateMusicRamp, its start): nonzero while a pack song plays, whose variants follow its game's rule
 * (SSX Tricky's: the focus rider's place, or the boost meter alone); first, on an imported course, its music markers
 * send the zone states (round MI5, pc/tracks/music.cpp). Presentation only: the sound subsystem's. */
PC_HOOK_DECL_INT(music_preview, (struct cMusicSys* music, int song));
PC_HOOK_DECL(music_active_songs, (struct cMusicSys* music));
PC_HOOK_DECL_INT(music_ramp, (struct cSSXAudio* audio));
/* An online career segment (round K1, pc/ctm/ctm.cpp; docs/online/CTM3_TECH.md 8.1). career_rand
 * (cBERewardInterface's three random picks: getRandomUnownedPeakBolt, getRandomUnownedAwardBolt,
 * getRandomLockedRewardIndex; round K15: the messages' picks and variants too, which the career's record keeps:
 * queueMessage, queueAggressionMessage): with @p on 1 a draw for @p profile begins, with 0 it ends; between the two
 * that profile's career stream stands in for BXrandom (the presentation's), as script_cast's (S12). career_save
 * (cBESaveInterface::generateSaveProfile with the profile, generateSaveGame with -1): nonzero with *@p out the save
 * built from the player's own tables in a host buffer, no game heap and no interface touched (S14: the card never
 * gets online data); career_load (loadSaveProfile, loadSaveGame with -1): nonzero refuses the load (the career's
 * records stay pinned); career_preview (cWScriptMan::previewLocalMission): nonzero refuses a Big Challenge's preview,
 * a world rewind (S21). All inert outside a career segment. */
PC_HOOK_DECL(career_rand, (int profile, int on));
PC_HOOK_DECL_INT(career_save, (int profile, void** out));
PC_HOOK_DECL_INT(career_load, (int profile));
PC_HOOK_DECL_INT(career_preview, (int mission));
/* Round K3e (pc/ctm/event_peak.cpp; docs/online/CTM3_TECH.md 11): ctm_rival_rand (cBEScoreInterface::
 * processRiderRanking, around queueRivalResultMessage: the rival events' result message picks its text with BXrand):
 * in a career segment's rival event (4, 5) career_rand's swap, so the pick comes from the career's own stream, not
 * from the presentation's (which differs between machines and the input log's re-run); inert for other events. */
PC_HOOK_DECL(ctm_rival_rand, (int profile, int on));
/* An online career's world segment (round K2, pc/ctm/world.cpp; docs/online/CTM3_TECH.md 5.4, 8.1): career_prompt
 * (cOVState_BIGCHALLENGE_START::onWidgetEvent with @p kind 0, cOVState_BIGCHALLENGE_FAIL::onWidgetEvent with 1): nonzero
 * when the local menu's choice (@p item's misc data, @p msg) became a career command, applied at the frozen tick on
 * every machine through the same function; nothing is done now. Inert outside a career segment. */
PC_HOOK_DECL_INT(career_prompt, (int kind, void* overlay, struct cUIThing* item, unsigned int msg));
/* Round K5 (pc/ctm/world.cpp): ctm_transport (cUITemplate_MAP::onWidgetEvent's two Yes answers, the pause menu's
 * Transport; a host draft): nonzero in a career world segment, where the choice is a Transport command to location
 * @p location (its game start, or its event: @p event the map entry's game event + 1, 0 none; a Race course's event
 * segment, round K3e: a backcountry's rival event or a peak run) in place of the offline travel, and the map only
 * closes. Inert outside a career world segment. */
PC_HOOK_DECL_INT(ctm_transport, (int location, int event));
/* Round K14 (pc/ctm/world.cpp): ctm_session (cOVState_MAP::onWidgetEvent, the Session map's Yes): nonzero in a career
 * world segment, where session point @p id is a career command (that rider's, at a stamped tick) in place of the
 * offline session teleport state, and the map only closes. Inert outside a career world segment. */
PC_HOOK_DECL_INT(ctm_session, (int id));
/* Round K6 (pc/hub/hublodge.cpp): the online lodge, the game's lodge on a scratch copy of the online record. ctm_lodge
 * (cFEStateLodge::onWidgetEvent, first: nonzero, handled): Return to Game sends the order and Quit leaves without
 * one, both back to the career page; Rider Details, Music and Save Game do nothing. ctm_lodge_item
 * (cFEStateLodge::onWidgetCreate, last): those three hidden. */
struct cFEStateLodge;
PC_HOOK_DECL_INT(ctm_lodge, (struct cFEStateLodge* state, struct cUIThing* widget, unsigned int event));
PC_HOOK_DECL(ctm_lodge_item, (struct cFEStateLodge* state, struct cUIThing* widget));
/* Round K9 (pc/ctm/coop.cpp): an online co-op career's world ("career 2"), shared credit (CTM3_TECH.md 11).
 * career_collect (cWScriptMan::collect, first): nonzero when handled: rider @p rider's take of instance @p instId
 * (pool @p poolId) sets the bit in both careers' records at the instance's own location and pays each career that
 * lacked it. career_collect_keep (cCollectPool::collectInst, profile 0's bit @p bit found): nonzero keeps the instance
 * (profile 1 lacks it: dead only when both have it). career_collect_count (cCollectPool::collectCount): nonzero with
 * *@p out the count both records have. career_awards (cRiderMetrix::evAddCash, around the earnings award): @p on 1
 * the award targets of AI index @p aiIndex's career in the game's globals, 0 the previous back (S13).
 * career_hud_location (cOVStateHUD1P::renderCollectibles): the collectibles' row's location, the shown rider's.
 * All inert outside a co-op world. */
PC_HOOK_DECL_INT(career_collect, (int rider, int poolId, int instId));
PC_HOOK_DECL_INT(career_collect_keep, (int bit, int poolId));
PC_HOOK_DECL_INT(career_collect_count, (int poolId, int* out));
PC_HOOK_DECL(career_awards, (int aiIndex, int on));
PC_HOOK_DECL(career_hud_location, (int* id));
/* Round K10 (pc/ctm/coopmission.cpp): an online co-op career's Big Challenges, both riders at once (CTM3_TECH.md 11,
 * shared credit). career_mission_cmd (cWScriptMan::doMissionCmd, first): nonzero with *@p answer when a mission
 * question (@p cmd 12-16, 19) is answered from the asking rider's own record; with 0 *@p force may be set: the two
 * one-player gates open (S23). career_missions_setup (cWScriptMan::setupMissions, first): nonzero when handled: the
 * missions set up for both riders. career_mission_skip (cWScriptMan::updateWorld, each mission): nonzero skips mission
 * @p id's world-update script (it runs for either rider). career_missions_update (cWScriptMan::update, first): nonzero
 * when handled: the update runs once per rider's bank of the mission state. All inert outside a co-op world. */
PC_HOOK_DECL_INT(career_mission_cmd, (int id, int cmd, int* ctx, int* answer, int* force));
struct cWScriptMan;
PC_HOOK_DECL_INT(career_missions_setup, (struct cWScriptMan* wm));
PC_HOOK_DECL_INT(career_mission_skip, (int id));
PC_HOOK_DECL_INT(career_missions_update, (struct cWScriptMan* wm));
/* Round K10: career_mission_end (cWScriptMission::missionPass with @p pass 1, missionFail with 0; first): nonzero when
 * handled: a pass credits both careers (each record that lacks it completed, paid and its next unlocked; the pass
 * script and the world's update once), a fail makes it available in its owner's record only. Inert outside a co-op
 * world. */
struct cWScriptMission;
PC_HOOK_DECL_INT(career_mission_end, (struct cWScriptMission* mission, int pass));
/* Round K10b (pc/ctm/coopmission.cpp; CTM3_TECH.md 11): career_hud_bank (cOVStateHUD1P::onUpdate, host/drafts, around
 * its mission reads): @p on 1 puts the shown rider's bank of the mission state in the manager, 0 the held one back
 * (drawing only; exact). career_mission_sound (cSSXAudio::BigChallengeBegin with @p kind 0, BigChallengeComplete 1,
 * BigChallengeFailed 2; first): nonzero skips the sound (the challenge's rider is not the one this machine shows).
 * career_mission_section (cWScriptMan::purgeSection, first): the other bank's processes of section @p section unloaded
 * too. career_event_rider (cRider::cleanupAfterPutAt, around its reset event): @p on 1 puts @p rider's bank in the
 * manager outside its pass, 0 the held one back. All inert outside a co-op world. */
PC_HOOK_DECL(career_hud_bank, (int on));
PC_HOOK_DECL_INT(career_mission_sound, (int kind));
PC_HOOK_DECL(career_mission_section, (int section));
PC_HOOK_DECL(career_event_rider, (struct cRider* rider, int on));
/* Round K11 (pc/ctm/event.cpp): an online co-op career event (CTM3_DESIGN.md 5; CTM3_TECH.md 11), a Race as 2v2v2.
 * career_coop_heat (cGMRaceHandler::init, first): nonzero when handled: the heat set up for two humans and four AI
 * riders (two AI duos: the line-ups of CTM3_DESIGN.md 5). career_coop_finish (cGMRaceHandler::raceFinish, first):
 * nonzero when handled: rider @p idx's time stored and, once both humans are across, every rider ranked, the duos'
 * place points added and the heat decided (the duo goes on unless last; the final's medal by the duo's place).
 * career_coop_ranking (cGameModeMan::raceFinish, at the results' lock): nonzero when handled: both humans' records
 * take the duo's medal (platinum on the faster rider's time), each by its own rules. career_difficulty
 * (cBENewPlayerInterface::getDifficultyLevel, first): nonzero with *@p level the higher of the two careers' levels.
 * All inert outside a co-op career event. */
struct cGMRaceHandler;
PC_HOOK_DECL_INT(career_coop_heat, (struct cGMRaceHandler* handler));
PC_HOOK_DECL_INT(career_coop_finish, (struct cGMRaceHandler* handler, int idx));
PC_HOOK_DECL_INT(career_coop_ranking, (int idx));
PC_HOOK_DECL_INT(career_difficulty, (int which, short* level));
/* Round K16 (pc/ctm/event.cpp): the mountain conquered (cBERewardInterface::isMountainConquered, the highlights
 * summed): the game reads rider 0's highlights whoever is asked about (S18); career_highlights sums the co-op
 * partner's own. */
PC_HOOK_DECL(career_highlights, (int profile, int character, int* total));
/* Round K16 (pc/ctm/event.cpp): a peak's Big Challenges completed (cBERewardInterface::getBigChallengesMedal,
 * awardUserBigChallenge): the game counts rider 0's record whoever is asked about; in an online co-op career @p count
 * is that profile's own. */
PC_HOOK_DECL(career_missions_done, (int profile, int character, int peak, int* count));
/* Round K18b (pc/ctm/ctm.cpp): an event's gold or platinum in an online career, before the game gives the first one's
 * item (cBERewardInterface::calculateUserTrackMedalRewards): the medals are the account's, the gear that can only be
 * won the rider's, so a rider's own first gold or platinum of the event gives it its item when the account (@p golds:
 * its count so far) has the medal already. @p mode, @p location the event; @p award its award category (17-31). */
PC_HOOK_DECL(career_medal_item, (int profile, int character, int mode, int location, int award, int golds));
/* Round K16 (pc/ctm/coophud.cpp): the awards an online career's event gave. career_rewards
 * (cOVStateManager_gotoOverlay, the event's end, its overlay chosen): *@p state the awards' list when this machine's
 * rider was given anything, else the results. career_rewards_list (cOVState_REWARDS::checkRewardList): the
 * list's log, cash, medal and rider are this machine's rider's (a co-op partner's are not the game's globals'). */
PC_HOOK_DECL(career_rewards, (int kind, int heat, int* state));
PC_HOOK_DECL(career_rewards_list, (void** log, int* cash, int* medal, int* rider));
/* Round K11b (pc/ctm/event_trick.cpp, event_peak.cpp; CTM3_DESIGN.md 3, 4, 8; CTM3_TECH.md 11): the co-op Freestyle
 * events, rival events and peak runs. career_coop_event_finish (cGameModeMan::raceFinish, around the handler's
 * raceFinish): nonzero when handled: rider @p idx's result kept and, once both humans are across, the heat decided by
 * the co-op rules (the duo's score against the podium doubled; 2v2 against the rival pair or the duel; both riders
 * inside the run's goal, the slower one's tier). career_coop_score (cGameModeMan::raceFinish, before the rider's
 * stats): *@p score the rider's own heat score (co-op Freestyle: the handler's rider-1 column is a simulated
 * score). career_coop_podium (cGMBigAirHandler::fillScoreTable, last): the simulated scores doubled (the bars of the
 * duo's score), no simulated rider named as the partner. career_coop_rivals (cGMRivalTimeHandler::init,
 * cGMRivalPointHandler::init, last): the co-op line-up (the humans, the rival pair or a stand-in; none in a duel).
 * career_coop_total (cOVStateHUD1P::renderFinishMessage; round K15): *@p value the duo's score for the partner's finish
 * banner in co-op Freestyle (rider 1's column is a simulated score). career_coop_rider (onCreateScreen of
 * cOVState_RACE_FINISHOV, cOVState_BASSSP_QUAL_FINISHOV and cOVState_PEAKCHAL_RESULTS; round K15): *@p rider the rider
 * whose place and result the finish overlay shows: the partner's own on its screen (a Race, a rival event, a peak run;
 * Freestyle's is the duo's). All inert outside a co-op career event, but career_coop_total: in any online session the
 * banner keeps its number while the next heat's set-up has cleared the table (round K16). */
struct cGMBigAirHandler;
PC_HOOK_DECL_INT(career_coop_event_finish, (int idx));
PC_HOOK_DECL(career_coop_score, (int idx, unsigned int* score));
PC_HOOK_DECL(career_coop_total, (int idx, int* value));
PC_HOOK_DECL(career_coop_rider, (int* rider));
PC_HOOK_DECL(career_coop_podium, (struct cGMBigAirHandler* handler));
PC_HOOK_DECL(career_coop_rivals, (struct cGameModeMan* gm));
/* The sound driver's command buffer at its plain address, not the EE's uncached one (host/plat/audio.c, round
 * NOFAULT): *@p buf, before anything is written there. */
PC_HOOK_DECL(snd_command_buffer, (char** buf));
/* Round ACTRAIL (pc/trails.cpp): air_trail (cAirStreamerFX::render, its two strips of @p numVertices built, before they
 * are drawn): nonzero, a human's coloured trail was drawn in their place; @p boosted: the trick boost's ribbon, left
 * alone. Drawing only. */
PC_HOOK_DECL_INT(air_trail, (struct cRider* rider, int numVertices, const struct tBxVertex* left,
                             const struct tBxVertex* right, int boosted));
#else /* the PS2 build */

#define PC_HOOK(name, ...) ((void)0)
#define PC_HOOK_HANDLED(name, ...) 0

#endif /* HOST */

#endif /* PC_HOOK_H */
