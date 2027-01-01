// pc/hooks.cpp: the PC_HOOK dispatcher (include/pc_hook.h, pc/README.md). Host build only; never compiled by the PS2
// build.
//
// One function per registered hook: PcHook_<name>, with the signature of its PC_HOOK_DECL. Each one runs the pc/
// features that use the hook and are enabled (their setting, the game mode); with none enabled it returns at once and
// the game goes on as on the PS2 ("classic"). Adding a hook:
//   1. a row in pc/hooks.tsv: name, src site (file:function), purpose, setting;
//   2. PC_HOOK_DECL(name, (params)); in include/pc_hook.h's registry;
//   3. its definition here (extern "C" through the declaration);
//   4. PC_HOOK(name, args); at the site in src/. The PS2 objects stay identical (tools/full_check.sh).
// A hook that may take over from the PS2 code returns int: PC_HOOK_DECL_INT, and `if (PC_HOOK_HANDLED(name, args))`
// at the site (nonzero: handled).
// tools/pc/override_check.py checks that the four agree.
#define HOST 1
#include "pc_hook.h"

// The hooks so far are defined with their features: options_screen, options_select, options_game_screen,
// options_game_select (pc/options.cpp); game_lock30fps (pc/framerate.cpp); locale_text (pc/text.cpp); title_update
// (pc/title.cpp); keyboard_update (pc/textentry.cpp); update_begin, update_end, world_pages, stream_refresh,
// stream_pause, stream_focus, frustum_walk (pc/net/rollback.cpp); race_fe, race_seed, race_views, race_camera,
// race_players, race_player_input, race_player_rules, race_mp_rules, race_lineup, race_hold, ai_rider, script_cast,
// replay_caches_move, replay_cache_remove, net_results_menu, net_results_leave, net_results_name,
// net_results_highlight, net_results_medals, net_results_records, snd_speaker, snd_one_view (pc/net/race.cpp);
// pause_open, pause_live, pause_menu, pause_quit (pc/net/pause.cpp); mix_voice_out, mix_voice_ramp,
// audio_world_painter, music_song, music_event, audio_duck (pc/net/netglue.cpp); music_heats, music_finish
// (pc/net/match.cpp);
// bucket_update, objnode_life (pc/objwalk.cpp);
// game_start,
// fe_start,
// track_save, track_anchor, track_pause_menu, track_results_option (pc/tracks/location.cpp); track_finish
// (pc/tracks/results.cpp); track_path_init, track_path_dist, takeoff_damping, track_start, track_powerup_speed,
// track_rail_spheres (pc/tracks/race.cpp);
// track_reset_begin, track_reset_end, track_reset_path, track_path_switch (pc/tracks/aipath.cpp);
// track_warp (pc/tracks/catchup.cpp);
// track_music_location, track_music_peak (pc/tracks/music.cpp); track_world_sound, spu_reverb_area
// (pc/tracks/sounds.cpp); track_particles_render (pc/tracks/particles.cpp); track_lens_render (pc/tracks/lens.cpp);
// track_models_render (pc/tracks/ogcrowds.cpp);
// track_guard_band (pc/tracks/frustum.cpp); track_clear_colour, track_draw_distance (pc/tracks/sky.cpp);
// freeride_hud, freeride_start, freeride_overlay, freeride_screen (pc/tracks/freeride.cpp);
// freeroam_section, freeroam_game_mode, freeroam_cash, freeroam_collectible, freeroam_spawn, freeroam_finish,
// freeroam_mission, freeroam_paths, freeroam_collect_inst, freeroam_hud, freeroam_hud_clock, freeroam_track_start,
// freeroam_reset (pc/net/freeride.cpp);
// marathon_paths, marathon_paths_end, marathon_replay_paths, marathon_rewards,
// marathon_results, marathon_lineup, marathon_rank, marathon_radar (pc/net/marathon.cpp);
// net_trick_finish, net_trick_ranked, net_event_finish, net_contact_off, net_checkpoint, net_rider_clock,
// net_hud_clock, net_sound_clock, rider_draw, net_hud_standings (pc/net/format.cpp);
// jam_pickup_touch, wscript_callc, jam_pickup_hidden, jam_pickup_flight, jam_pickup_xf, jam_pickup_box,
// jam_object_hits
// (pc/net/jampickups.cpp);
// world_alloc (pc/tracks/pools.cpp); track_packs_row, track_packs_select, track_packs_back, track_packs_return
// (pc/fe/trackpacks.cpp); main_menu_online,
// main_menu_select (pc/hub/hubpages.cpp); char_setup_event, char_select_event,
// char_select_stats, char_select_render (pc/hub/hubriders.cpp); game_load_2d, game_load_pictures, game_load_hold
// (pc/hub/hubload.cpp);
// quirk_preevent_title, quirk_bx_find_one_of, quirk_bx_find (pc/quirks.cpp).
// sun_place, sun_flare (pc/framerate.cpp, round F2).
// track_sun (pc/tracks/sun.cpp, round SUN).
// start_sequence, track_intro (pc/net/intro.cpp, round IS).
// countdown_beep, nis_skip_prompt, event_music (pc/net/dropin.cpp, rounds HB, HB2 and DT).
// gate_sit, gate_getup, gate_countdown (pc/sitstart.cpp, round GS1).
// net_podium, net_podium_load, net_podium_anchor, net_podium_reset, net_podium_part (pc/net/podium.cpp, rounds PO, MP,
// MPD and COFLOW).
// net_heat_standings, net_heat_standings_focus (pc/net/match.cpp, round HR).
// air_trail (pc/trails.cpp, round ACTRAIL).
// net_tracker_rider (pc/net/spectate.cpp, round SU); net_panel_flags (pc/net/spectate.cpp, round SV1).
// arcade_milestone, speech_play, monster_trick_hud, monster_speech, trick_name_hud (pc/monstertricks.cpp, rounds MT
// and AU2).
// speech_request (pc/net/announcer.cpp, round ANN).
// music_pick (pc/musicorder.cpp, round SHF); options_sound_screen, options_sound_change (pc/options.cpp, round SHF).
// music_songs, music_song_path, music_owned_songs, music_playlist_load, music_list_order, music_playlist_save,
// music_playlist_created, music_preview, music_active_songs, music_ramp (pc/packmusic.cpp, rounds MI, MI2, MI3).
// Hooks shared by several features dispatch here: tick_input, tick_end, snd_update and rider_reset; pad_line
// dispatches here to the controls' driver (pc/controls/state.cpp, round C1).
#include "net/format.h"
#include "net/jampickups.h"
#include "net/freeride.h"
#include "net/race.h"
#include "sitstart.h"
#include "net/rollback.h"
#include "net/spectate.h"
#include "net/watchsound.h"
#include "net/statehash.h"
#include "ctm/ctm.h"

extern "C" void PcInputRecordTick(struct cGame* game);  // pc/record/inputrecord.cpp
extern "C" void PcNetTickEnd(struct cGame* game);       // pc/net/netgame.cpp
extern "C" void PcNetMatchTickEnd(struct cGame* game);  // pc/net/match.cpp
extern "C" void PcTracksTickInput(struct cGame* game);  // pc/tracks/race.cpp
extern "C" void PcTracksSoundsTick(struct cGame* game); // pc/tracks/sounds.cpp
extern "C" void PcTracksCameraTick(struct cGame* game); // pc/tracks/tubecam.cpp
extern "C" void PlatCheatsTick(int resimulated);        // host/plat/cheats.cpp
extern "C" void PcMonsterTricksSndUpdate(struct cSSXAudio* audio);  // pc/monstertricks.cpp
extern "C" void PcFreeRideMusicSndUpdate(struct cSSXAudio* audio);  // pc/freeridemusic.cpp
extern "C" void PcPackMusicSndUpdate(struct cSSXAudio* audio);     // pc/packmusic.cpp
extern "C" void PcControlsTickEnd(struct cGame* game);              // pc/controls/state.cpp (round C1)
extern "C" void PcControlsPadLine(int pad, int count, float* values);   // pc/controls/state.cpp (round C1)
extern "C" void PcNetDropInRiderReset(struct cRider* rider);       // pc/net/dropin.cpp (round HB2)

/**
 * tick_input (cGame::update, just before cAI::update): the console's rider changes kept by tick, so the replay makes
 * them again (host/plat/cheats.cpp, round T5F8), an imported track's tick (pc/tracks/race.cpp: the dev
 * autopilot's pad, the reset volumes; every tick, re-simulated ones too), then a descriptor race's pads from its input
 * timeline (pc/net/race.cpp, every tick, re-simulated ones too) and a free ride's finish-zone reset read from them
 * (pc/net/freeride.cpp, round FZ), then the rollback's input check of a re-simulated
 * tick, else the input recorder (pc/record/inputrecord.cpp: confirmed ticks only).
 * @param game the game module whose AI is about to tick
 */
extern "C" void PcHook_tick_input(struct cGame* game)
{
    if (PcRollbackPresenting())
        return;                     // round HS: a presentation tick after a heat's end: no input taken or recorded
    PlatCheatsTick(PcRollbackResimulating());
    PcTracksTickInput(game);
    PcNetSpectateInput(game);       // this machine's L1 / R1 before the race's pads (pc/net/spectate.cpp)
    PcRaceTickInput(game);
    PcNetFreeRideTickInput(game);   // a free ride's finish-zone reset, from the pads just set (pc/net/freeride.cpp)
    PcNetSpectateTick(game);        // the spectate choice by tick: camera and HUD (re-simulated ticks too)
    PcNetWatchSoundTick(game);      // round SS: the player's own sounds follow it (pc/net/watchsound.cpp)
    if (PcRollbackTickInput(game)) {
        return;
    }
    PcInputRecordTick(game);
}

/**
 * tick_end (cGame::update, at the end of a simulated tick): a descriptor race's device pads put back (pc/net/race.cpp,
 * round N3G), the pad ports' rider states for the controls' filters (pc/controls/state.cpp, round C1: read only;
 * re-simulated ticks too, the last one is the newest), a drop-in start's countdown (pc/net/dropin.cpp, round HB),
 * the net session's hash and inputs (pc/net/netgame.cpp,
 * inert offline), the rollback's record or check of the tick's state hash
 * (pc/net/rollback.cpp); for a tick simulated the first time, the state hash line and the scripted stop
 * (pc/net/statehash.cpp), then a results tick's tables back (round RP1: after the hash, which reads the tables the
 * tick ran on) and a descriptor race's pre-race count and end (pc/net/race.cpp). Round GS1c: the sit-down start's
 * test trace (pc/sitstart.cpp, SSX3_SIT_TRACE=1; read only).
 * @param game the game module that has just simulated a tick
 */
extern "C" void PcHook_tick_end(struct cGame* game)
{
    if (PcRollbackPresenting()) {   // round HS: a presentation tick after a heat's end (pc/net/match.cpp): nothing
        PcTracksSoundsTick(game);   // simulated is recorded, sent or hashed (the state is put back before the restart)
        PcTracksCameraTick(game);
        return;
    }
    PcRaceTickPadsBack();
    PcControlsTickEnd(game);    // the pad ports' rider states (pc/controls/state.cpp, round C1; read only)
    PcNetDropInTickEnd(game);   // a drop-in start's countdown (pc/net/dropin.cpp, round HB; re-simulated too)
    PcNetTickEnd(game);
    PcTracksSoundsTick(game);   // Tricky's delayed script sounds (pc/tracks/sounds.cpp): presentation only
    PcTracksCameraTick(game);   // the chase camera in a snap box (pc/tracks/tubecam.cpp): presentation only
    PcNetFreeRideTickEnd(game); // a multi-rider free ride's world and session (pc/net/freeride.cpp; re-simulated too)
    PcNetJamPickupsTick(game);  // a Jam's own pickups in flight (pc/net/jampickups.cpp; re-simulated too)
    PcNetFormatTickEnd(game);   // a Showoff's frozen scores and its log (pc/net/format.cpp; re-simulated too)
    PcNetMatchTickEnd(game);    // a match's heat ends, its standings, the host's end (pc/net/match.cpp; re-simulated)
    PcCtmTickEnd(game);         // a career segment's commit ticks (pc/ctm/ctm.cpp, round K1; re-simulated too)
    PcSitStartTickEnd(game);    // SSX3_SIT_TRACE=1's log of a countdown start (pc/sitstart.cpp, round GS1c; read only)
    if (PcRollbackTickEnd(game)) {
        PcRaceTickTablesOut();
        return;
    }
    PcStateHashTickEnd(game);
    PcRaceTickTablesOut();      // a results tick's tables, after its hash (pc/net/race.cpp, round RP1)
    PcRaceTickEnd(game);
}

/**
 * rider_reset (cRider::initAlways, at its end: a race rider reset for a new run): a drop-in start holds it in the air
 * above its spot (pc/net/dropin.cpp, round HB2), or the sit-down start sits it down at its start (pc/sitstart.cpp,
 * round GS1: every Free Ride, the courses with no gate of their own; never a drop-in race).
 * @param rider the rider just reset
 */
extern "C" void PcHook_rider_reset(struct cRider* rider)
{
    PcNetDropInRiderReset(rider);
    PcSitStartRiderReset(rider);
}

/**
 * pad_line (cSSXApp::preUpdate, for each of the two ports just before cInputPad::update takes the consumed line): the
 * controls' consume-time filters (pc/controls/state.cpp, round C1: the context, the side data; no filter yet, the line
 * passes through). Never in a re-simulated tick: rollback replays recorded pads and does not run preUpdate.
 * @param pad     the port (0 player 1, 1 player 2)
 * @param count   the line's values (0: no device in the port)
 * @param values  the line (24 floats in the pad cache's ring), written in place
 */
extern "C" void PcHook_pad_line(int pad, int count, void* values)
{
    PcControlsPadLine(pad, count, (float*)values);
}

/**
 * snd_update (cSSXAudio::Update, its first statement: each audio update, before the streams' volumes are applied): a
 * monster trick's sting, its level and fade (pc/monstertricks.cpp, rounds MT and AU2), then the next song a Free
 * Ride reset asked for (pc/freeridemusic.cpp, round AU2), then a pack song preview's time (pc/packmusic.cpp, round
 * MI2). Inside the sound subsystem's own call: presentation only.
 * @param audio the audio system
 */
extern "C" void PcHook_snd_update(struct cSSXAudio* audio)
{
    PcMonsterTricksSndUpdate(audio);
    PcFreeRideMusicSndUpdate(audio);
    PcPackMusicSndUpdate(audio);
}

/**
 * snd_command_buffer (SNDDRV_buildIopCommandBuffer, right after the buffer's address is set): the plain address in
 * place of the EE's uncached one (host/plat/audio.c, round NOFAULT). Always: the platform's, not a feature.
 * @param buf  the driver's pointer to the buffer
 */
extern "C" void HostSndCommandBuffer(char** buf);
extern "C" void PcHook_snd_command_buffer(char** buf)
{
    HostSndCommandBuffer(buf);
}
