// Host platform layer: plat/settings, the PC port's settings file (see settings.h). Never compiled by the PS2 build.
#include "settings.h"

#include "hostlog.h"
#include "savefs.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** One setting: its key, default and the comment written beside it (the first run's file). */
typedef struct {
    const char* section;    ///< the [section] it is written under (only a new section starts a header)
    const char* key;
    const char* value;      ///< the default
    const char* comment;
} sSettingDef;

static const sSettingDef kDefs[] = {
    {"display", "window_mode", "borderless", "windowed, borderless (fullscreen at the desktop's mode) or exclusive "
                                             "(fullscreen at fullscreen_mode: the display mode changes); Alt+Enter "
                                             "toggles windowed / fullscreen"},
    {"display", "window_width", "1920", "the window's size (windowed), in pixels (made to fit the desktop)"},
    {"display", "window_height", "1080", ""},
    {"display", "fullscreen_mode", "", "window_mode = exclusive: WxH@HZ (2560x1440@165), WxH (the size's highest "
                                       "refresh) or empty (the desktop's size at its highest refresh)"},
    {"display", "monitor", "0", "the monitor the window opens on: 1, 2 ... (0: the primary)"},
    {"display", "fullscreen", "0", "older files: 1 reads as window_mode = borderless when window_mode is empty"},
    {"display", "render_resolution", "100", "the 3D's resolution, percent of the picture's size: 50 to 200"},
    {"display", "render_scale", "0", "older files: 1 to 8: the PS2's 640 x 448 times N (wins over render_resolution); "
                                     "0: render_resolution"},
    {"display", "aspect", "auto", "the picture's shape: auto (the window's), 4:3, 16:9, 16:10, 21:9 or 32:9"},
    {"display", "aspect_scaling", "bars", "a fixed aspect in a window of another shape: bars (black bars fill the "
                                          "rest) or stretch (the picture stretched to the window, HUD included)"},
    {"display", "brightness", "50", "0 to 100: the picture's brightness (a gamma curve); 50: the PS2's"},
    {"display", "widescreen", "1", "1: the 3D fills a wide picture with a wider view (Hor+), races and menus; race: "
                                   "races only; 0: 4:3, pillarboxed (movies always play 4:3)"},
    {"display", "cutscene_letterbox", "auto", "cut scenes (race and event intros): 0 = the gameplay's picture; 1 = "
                                              "the PS2's letterbox (bars, the picture squashed to 0.84 of its "
                                              "height); auto = 1 only with widescreen = 0"},
    {"display", "ui", "native", "the 2D (HUD, menus, text) over a wide picture: native = its own shape at the "
                                "picture's height, the HUD's edge widgets at the edges, the rest centred; 43 = the 4:3 "
                                "layout centred; stretch = stretched across (as PCSX2's widescreen patches)"},
    {"display", "ui_width", "2.4", "ui=native: the widest the HUD's edges sit apart, as an aspect (2.4: a 21:9 "
                                   "monitor's whole width, the middle of a 32:9 one; full = the picture's edges)"},
    {"display", "ui_images", "extend", "full-screen pictures and backdrops (menus, the MComm frame): centre = their "
                                       "own shape; extend = their own shape, their edge columns continued across the "
                                       "sides; stretch = across the picture"},
    {"display", "ui_stretch", "title,snow,femenu,pause", "ui=native: the 2D parts drawn across the whole picture "
                                                         "(the user's picks; comma separated; empty or none: none). "
                                                         "title: the title's backdrop stretched (title:cover: scaled "
                                                         "to the width, the top cropped); snow: the front end's "
                                                         "snowflakes fly across the whole picture; femenu: the "
                                                         "menus' frame at the window's edges, their backdrop "
                                                         "stretched; pause: the MComm frame (pause menu) at the "
                                                         "window's edges, its page at the left edge"},
    {"display", "vsync", "1", "1: at most one picture per display refresh, no tearing; 0: no wait, tearing allowed "
                              "(variable refresh: G-Sync, FreeSync). The game paces itself at 59.94 Hz either way"},
    {"display", "fps", "native", "native: one picture per game tick (59.94 Hz, as the PS2); uncapped: pictures "
                                 "between the ticks too, interpolated, as many as the display takes (vsync) or the "
                                 "PC draws; 10 to 1000: interpolated, at most that many per second. The game logic "
                                 "keeps its 59.94 Hz tick either way"},
    {"display", "menu_fps", "monitor", "the front end and the pause menu: at most this many pictures a second "
                                       "(and no more than fps): monitor (the display's refresh), 10 to 1000, or "
                                       "uncapped"},
    {"display", "background_fps", "30", "while the window is not focused: at most this many pictures a second (1 to "
                                        "1000), same (as focused) or uncapped"},
    {"display", "render_thread", "1", "fps not native: 1: the pictures are drawn by a thread of their own, so they "
                                      "never wait for the game's tick, a rollback or a load; 0: by the game's main "
                                      "thread between its ticks (read at start)"},
    {"display", "frame_smoothing", "1", "fps not native: 1: the pictures between the ticks blend the two ticks "
                                        "(smooth motion); 0: each picture shows the newest tick"},
    {"display", "ps2_30fps_lock", "off", "off: 60 pictures per second where the PS2 dropped to 30 (Metro City's "
                                         "painted heavy areas, split screen); classic: the PS2's 30 there"},
    {"display", "perf_overlay", "0", "1: the performance overlay at the top left (FPS, CPU / GPU time, input latency); "
                                     "the console's `perf on|off` too"},
    {"display", "perf_overlay_items", "fps,frametime,cpu,tick,gpu,latency,ping,jitter,loss,lead,rollback,servertick,"
     "netstate",
     "the overlay's boxes, any of (drawn in this order): fps, frametime, cpu, tick (shown when fps is not native), "
     "gpu, latency, tickrate; and a second row in an online race only (round N3E): ping, jitter, loss (in / out), "
     "lead (the inputs' earliness at the server), rollback (ticks re-simulated a second, the deepest), servertick, "
     "netstate"},
    {"quality", "antialiasing", "", "off, fxaa, msaa2, msaa4, msaa8, taa (temporal; with render_resolution under "
                                    "100 it upscales) or dlaa (NVIDIA RTX); empty: msaa says"},
    {"quality", "upscaling", "off", "round D2: off, taa, dlss (NVIDIA RTX) or fsr1 (AMD FSR 1): the 3D at "
                                    "upscaling_quality's size, rebuilt at the window's (render_resolution unused)"},
    {"quality", "upscaling_quality", "auto", "auto (by the window's size), quality (67%), balanced (58%), "
                                             "performance (50%) or ultra (33%)"},
    {"quality", "sharpening", "auto", "RCAS after taa, dlaa or upscaling: off, low, medium, high; auto: high with "
                                      "fsr1, else off"},
    {"quality", "dlss_preset", "default", "DLSS's model: default (NVIDIA's choice per mode), j, k, l or m"},
    {"quality", "msaa", "4", "multisample anti-aliasing of the 3D scene: 1 (off), 2, 4 or 8 (when antialiasing is "
                             "empty)"},
    {"quality", "anisotropy", "4", "texture filtering: bilinear, trilinear (the PS2's own mip selection, TEX1 K / L; "
                                    "older files: 1), or 2 to 16: anisotropic"},
    {"quality", "shadow_scale", "3", "rider shadow textures: the PS2's 128 x 128 times N (1 to 4)"},
    {"quality", "trail_effects", "1", "1: the players' coloured trails behind the board in the air (rewards, online "
                                      "events); 0: everyone's the game's white ribbon"},
    {"quality", "track_translucency", "smooth", "imported tracks' sorted see-through pieces (ice, glass): smooth = "
                                                "faint pixels write no depth, overlapping sheets all show; tricky = "
                                                "SSX Tricky's own state (the sheets cut each other)"},
    {"textures", "texture_pack", "1", "1: use the PCSX2-format texture pack in texture_pack_dir"},
    {"textures", "texture_pack_dir", "", "a folder holding replacements\\ (PCSX2's layout); empty: "
                                         "%USERPROFILE%\\Documents\\PCSX2\\textures\\SLUS-20772 when it exists"},
    {"textures", "texture_pack_preload", "1", "1: read every replacement at start on a background thread; 0: each on "
                                              "first use"},
    {"game", "movies", "1", "1: play the movies (the EA and THX logos, the intro, the Previews and reward videos); "
                            "0: skip them"},
    {"game", "intro_movies", "1", "1: play the boot movies (the EA and THX logos, the intro); 0: skip just those"},
    {"game", "console", "1", "1: the grave key (left of 1) opens the developer console (CONSOLE.md); 0: off"},
    {"game", "fov_vertical", "", "the riding camera's vertical field of view in degrees, 36 to 101 (Graphics Options "
                                 "shows the horizontal one at the picture's shape); empty: the PS2's (70.3)"},
    {"game", "fov", "0", "older files: degrees added to the PS2's 4:3 horizontal view (-10 to 30), read while "
                         "fov_vertical is empty; Graphics Options sets it to 0"},
    {"game", "subtle_monster_tricks", "0", "1: a monster trick's MONSTER TRICK in the trick name's overlay, not the "
                                           "middle of the screen, and its arcade speech cut before the voice-over "
                                           "(round MT; Game Options); 0: the PS2's"},
    {"game", "pc_text", "1", "1: PC wording (save data instead of the memory card, the title's \"Press any button\"); "
                            "0: the PS2's text (docs/port/TEXT.md)"},
    {"game", "classic", "0", "1: every PC feature that changes the game at its classic value (the PS2's behaviour), "
                             "whatever its own key says (tests: the classic gate); 0: each as set"},
    {"game", "input_record", "0", "1: record the riders' pad input at every race tick, a file per race in the save "
                                  "folder's input_records (docs/online/INPUT_STATS.md); 0: off"},
    {"sound", "music_order", "shuffle", "the playlist's order (round SHF; Sound Options' Music order): shuffle: no "
                                         "song again until the rest of its pool has played, never one of the last "
                                         "two; classic: the PS2's (any song but the current one)"},
    {"sound", "music_pack_songs", "", "the song packs' songs ticked in the custom playlist, by name (round MI2, "
                                      "pc/packmusic.cpp; written by the playlist screen): the memory card keeps "
                                      "SSX 3's own songs only"},
    {"online", "online", "0", "1: the main menu's Online row opens the online hub (round H1, pc/hub); 0: greyed, as "
                              "on the PS2 (classic = 1 too)"},
    {"online", "online_ui", "new", "the online hub's screens: new (pc/ui, round UX2) or h1 (round H1's pages, kept "
                                   "for developers' comparisons, UX1.md section 4.4; they sign in through the pc/ui "
                                   "sign-in screen since round H6)"},
    {"online", "net_nametags", "1", "1: an online race shows the other players' names over their riders, in their "
                                    "colours (round N3H); 0: none"},
    {"online", "online_hub", "fake", "the online hub's back end: fake (in process, scripted: no network; round H1) "
                                     "or http (the service at online_service; round H2; read at boot: an http "
                                     "process can race online from the hub)"},
    {"online", "online_service", "127.0.0.1:47800", "the online service's address for online_hub = http: today "
                                                    "tools/online/hub_stub.py on this PC (loopback only)"},
    {"online", "online_name", "", "the rider name the http back end signs in with (a stand-in until sign-in, H5); "
                                  "empty: the service picks one"},
    {"online", "online_fake", "", "the fake back end's script, comma separated (pc/hub/hubfake.cpp): fill_ai[:S] "
                                  "(quick match finds 2 riders, then AI riders fill at S s), every:S (a rider found "
                                  "every S s), leaver (a lobby member leaves), error:KIND (unreachable, maintenance, "
                                  "old_build, signed_out, banned, data, full, not_found, not_allowed, no_server, "
                                  "kicked, closed), race[:S] (made-up results S s after race.ready, then Quick "
                                  "Match's Race Again vote); empty: quick match finds 5 riders, 2 s apart"},
    {"input", "button_prompts", "auto", "the button pictures (help bars, hints, Controller Settings): auto (the "
                                        "controller or keyboard used last), xbox, ps4, ps5, switch, keyboard, or ps2 "
                                        "(the game's own; classic = 1 too)"},
    {"input", "menu_back", "triangle", "round C2: the menus' back button (they read the PS2 layout by position, "
                                       "whatever the bindings): triangle (north, the PS2's; classic = 1 too) or "
                                       "circle (east; north is then the menus' misc button)"},
    {"input", "button_theme", "default", "reserved: the prompt icons' theme (default: the icon pack's Default "
                                         "themes, the keyboard's Dark)"},
    {"input", "title_any_input", "1", "1: any key, gamepad button or left click continues the title; 0: Start or "
                                      "Cross only (the PS2's)"},
    {"input", "keyboard_typing", "1", "1: while the game's on-screen keyboard is up (a name, a cheat code), the "
                                      "keyboard types into its box; 0: the keyboard stays a pad there (the PS2's)"},
    {"input", "punch_guard", "0", "round C4 (CONTROLS.md 5; the Controls page's Punch guard): 1: no punch right "
                                  "after a rail, a jump or a landing, or carried into the air (the attack "
                                  "buttons' punches filtered by the windows below); 0: punches as on the PS2"},
    {"input", "punch_guard_rail_ms", "50", "punch_guard = 1, the windows (0 turns one off; read again when this file "
                                           "changes while the game runs): a press this soon after leaving a rail is "
                                           "dropped"},
    {"input", "punch_guard_jump_ms", "100", "... after a jump button press or release"},
    {"input", "punch_guard_land_ms", "100", "... after a landing"},
    {"input", "punch_guard_prewind_ms", "50", "any other punch on the snow waits this long; a jump in that time drops "
                                              "it"},
    {"input", "punch_guard_trace", "0", "1: log each of the punch guard's decisions"},
    {"input", "keyboard_scheme", "spin", "round C3 (CONTROLS.md 4): the keyboard's scheme: spin (the Spin layer: from "
                                         "a jump's Space to the landing the left stick's keys, W A S D, send the "
                                         "d-pad: spins and flips) or classic (the first PC keys, no layer; classic "
                                         "= 1 too). A file without it: key_ lines at the first PC keys move to the "
                                         "Spin layer's"},
    {"input", "kb_layer_natural_air", "spin", "the Spin layer's tuning: spin (a take-off without Space turns the "
                                              "layer on) or steer (only Space does)"},
    {"input", "kb_layer_takeoff_keys", "keep", "keep (keys held when the layer comes on without Space keep steering "
                                               "until released) or switch (they spin at once)"},
    {"input", "kb_layer_trace", "0", "1: a log line per change of the layer, its keys or what they send"},
    {"keys", "key_select", "R",
     "round K2 (the Controls page): the key for each PS2 button, d-pad direction and stick half-axis (SDL key names, "
     "Semicolon for ';'; INPUT.md \"Bindings\"); the defaults are the Spin layer's (keyboard_scheme); Space, Enter, "
     "keypad Enter, Esc and Backspace also act while no key_ setting names them"},
    {"keys", "key_start", "Escape", ""},
    {"keys", "key_l3", "Q", ""},
    {"keys", "key_r3", "E", ""},
    {"keys", "key_dpad_right", "Right", ""},
    {"keys", "key_dpad_left", "Left", ""},
    {"keys", "key_dpad_up", "Up", ""},
    {"keys", "key_dpad_down", "Down", ""},
    {"keys", "key_triangle", "O", ""},
    {"keys", "key_circle", "I", ""},
    {"keys", "key_cross", "Space", ""},
    {"keys", "key_square", "Left Shift", ""},
    {"keys", "key_l1", "K", ""},
    {"keys", "key_r1", "L", ""},
    {"keys", "key_l2", "J", ""},
    {"keys", "key_r2", "Semicolon", ""},
    {"keys", "key_rs_left", "N", ""},
    {"keys", "key_rs_right", ",", ""},
    {"keys", "key_rs_up", "U", ""},
    {"keys", "key_rs_down", "M", ""},
    {"keys", "key_ls_left", "A", ""},
    {"keys", "key_ls_right", "D", ""},
    {"keys", "key_ls_up", "W", ""},
    {"keys", "key_ls_down", "S", ""},
    {"pad", "pad_select", "back",
     "round K2: the gamepad input for each PS2 button (SDL names: a b x y by position, back, start, leftstick, "
     "rightstick, leftshoulder, rightshoulder, lefttrigger, righttrigger, touchpad, misc1, paddle1..4); round C2: "
     "also the d-pad (dpup dpdown dpleft dpright) and the sticks' directions (-leftx +leftx -lefty +lefty -rightx "
     "+rightx -righty +righty: y < 0 is up), for every value; one set for every gamepad"},
    {"pad", "pad_start", "start", ""},
    {"pad", "pad_l3", "leftstick", ""},
    {"pad", "pad_r3", "rightstick", ""},
    {"pad", "pad_triangle", "y", ""},
    {"pad", "pad_circle", "b", ""},
    {"pad", "pad_cross", "a", ""},
    {"pad", "pad_square", "x", ""},
    {"pad", "pad_l1", "leftshoulder", ""},
    {"pad", "pad_r1", "rightshoulder", ""},
    {"pad", "pad_l2", "lefttrigger", ""},
    {"pad", "pad_r2", "righttrigger", ""},
    {"pad", "pad_dpad_right", "dpright", ""},
    {"pad", "pad_dpad_left", "dpleft", ""},
    {"pad", "pad_dpad_up", "dpup", ""},
    {"pad", "pad_dpad_down", "dpdown", ""},
    {"pad", "pad_rs_left", "-rightx", ""},
    {"pad", "pad_rs_right", "+rightx", ""},
    {"pad", "pad_rs_up", "-righty", ""},
    {"pad", "pad_rs_down", "+righty", ""},
    {"pad", "pad_ls_left", "-leftx", ""},
    {"pad", "pad_ls_right", "+leftx", ""},
    {"pad", "pad_ls_up", "-lefty", ""},
    {"pad", "pad_ls_down", "+lefty", ""},
    {"pad", "pad_takeover_ms", "1000",
     "round C5 (CONTROLS.md 6.3): another gamepad takes player 1 over with a button press once player 1's has been "
     "idle this long, in milliseconds"},
    {"pad", "pad_enhanced_reports", "auto",
     "SDL's enhanced reports for PlayStation and Switch pads: auto (only when a feature needs them, so other "
     "programs reading the pad keep working), 1 (always: SDL's default) or 0 (never)"},
    {"pad", "pad_switch_driver", "hidapi", "hidapi: SDL's own Switch driver; off: not used (another program, or "
                                           "Windows, reads Switch pads)"},
    {"pad", "pad_backends", "", "extra SDL back ends: wgi, rawinput or both (comma separated); empty: none"},
};

enum { kNumDefs = sizeof kDefs / sizeof kDefs[0], kMaxValue = 512 };

static char sValues[kNumDefs][kMaxValue];   // the file's values (or the defaults); a change made in this run
static unsigned char sInFile[kNumDefs];     // round C3: the settings file has the key's line
static unsigned char sChanged[kNumDefs];    // round O2: changed in this run (PlatSettingApply): wins over SSX3_<KEY>
static char sPath[1024];
static int sLoaded;
static unsigned int sGeneration;            // round O2: changes so far (PlatSettingsGeneration)

/** Round O2: one applier (PlatSettingsOnChange). */
typedef struct {
    int key;                                ///< its key's index, or -1 for every key
    tPlatSettingChanged fn;
    void* user;
} sApplier;

enum { kMaxAppliers = 64 };
static sApplier sAppliers[kMaxAppliers];
static int sNumAppliers;

/** Keys of earlier rounds that a settings file may still hold: read without effect (round S10: hud and fe -> ui). */
static const char* const kRetired[] = {"hud", "fe"};

static int Retired(const char* key)
{
    for (int i = 0; i < (int)(sizeof kRetired / sizeof kRetired[0]); i++)
        if (!strcmp(kRetired[i], key))
            return 1;
    return 0;
}

static int FindKey(const char* key)
{
    for (int i = 0; i < kNumDefs; i++)
        if (!strcmp(kDefs[i].key, key))
            return i;
    return -1;
}

/** @p s without leading and trailing blanks, in place. */
static char* Trim(char* s)
{
    while (*s && isspace((unsigned char)*s))
        s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1]))
        s[--n] = 0;
    return s;
}

/** The first run's file: every key at its default, with its comment. */
static void WriteDefaults(void)
{
    static const char kHead[] = "; SSX 3 PC settings (docs/port/SETTINGS.md). Written with the defaults on the first "
                                "run; edit and restart.\n; Any key can be overridden by an environment variable "
                                "SSX3_<KEY>, e.g. SSX3_MSAA=1.\n";
    size_t cap = sizeof kHead;          // rounds C3, C4: sized from the table (12 KB, then 24 KB, stopped fitting)
    for (int i = 0; i < kNumDefs; i++)
        cap += strlen(kDefs[i].section) + strlen(kDefs[i].comment) + strlen(kDefs[i].key) + strlen(kDefs[i].value)
               + 16;
    char* text = (char*)malloc(cap);
    if (!text)
        return;
    int n = snprintf(text, cap, "%s", kHead);
    const char* section = "";
    for (int i = 0; i < kNumDefs && n < (int)cap; i++) {
        if (strcmp(section, kDefs[i].section)) {
            section = kDefs[i].section;
            n += snprintf(text + n, cap - n, "\n[%s]\n", section);
        }
        if (kDefs[i].comment[0] && n < (int)cap)
            n += snprintf(text + n, cap - n, "; %s\n", kDefs[i].comment);
        if (n < (int)cap)
            n += snprintf(text + n, cap - n, "%s = %s\n", kDefs[i].key, kDefs[i].value);
    }
    if (n < (int)cap && SaveFsWriteAtomic(sPath, text, (unsigned int)n) == 0)
        HostLog("settings", "wrote the defaults to %s", sPath);
    else
        HostLog("settings", "cannot write %s: %s", sPath, n < (int)cap ? SaveFsError() : "the defaults do not fit");
    free(text);
}

static char* SetInText(const char* text, unsigned int size, int k, const char* value, unsigned int* outSize);

/** @p a and @p b name the same thing (ASCII, case blind: SDL's key names). */
static int SameText(const char* a, const char* b)
{
    while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b))
        a++, b++;
    return tolower((unsigned char)*a) == tolower((unsigned char)*b);
}

/**
 * Round C3 (CONTROLS.md 4.5): the key_ defaults of the builds before the keyboard schemes (round K2's first PC keys,
 * today's Classic scheme). Their first run wrote them into the file as if chosen.
 */
static const char* const kFirstKeys[][2] = {
    {"key_select", "Tab"}, {"key_start", "Return"}, {"key_l3", "Q"}, {"key_r3", "E"}, {"key_dpad_right", "Right"},
    {"key_dpad_left", "Left"}, {"key_dpad_up", "Up"}, {"key_dpad_down", "Down"}, {"key_triangle", "I"},
    {"key_circle", "L"}, {"key_cross", "K"}, {"key_square", "J"}, {"key_l1", "U"}, {"key_r1", "O"}, {"key_l2", "Y"},
    {"key_r2", "P"}, {"key_rs_left", "F"}, {"key_rs_right", "H"}, {"key_rs_up", "T"}, {"key_rs_down", "G"},
    {"key_ls_left", "A"}, {"key_ls_right", "D"}, {"key_ls_up", "W"}, {"key_ls_down", "S"}};
enum { kNumFirstKeys = sizeof kFirstKeys / sizeof kFirstKeys[0] };

/**
 * Round C3: a settings file of a build before the keyboard schemes (no keyboard_scheme line) moves to the Spin layer:
 * every key_ line still at its first PC default takes the Spin layer's (kDefs), the lines the player changed stay,
 * and the file gets keyboard_scheme = spin and the moved lines (written once).
 */
static void MigrateKeyScheme(void)
{
    const int scheme = FindKey("keyboard_scheme");
    int moved[kNumFirstKeys], numMoved = 0, numKept = 0;
    if (scheme < 0 || sInFile[scheme])
        return;
    for (int i = 0; i < kNumFirstKeys; i++) {
        const int k = FindKey(kFirstKeys[i][0]);
        moved[i] = k >= 0 && sInFile[k] && SameText(sValues[k], kFirstKeys[i][1])
                   && !SameText(kDefs[k].value, kFirstKeys[i][1]);
        numKept += k >= 0 && sInFile[k] && !SameText(sValues[k], kFirstKeys[i][1]);
        if (moved[i]) {
            snprintf(sValues[k], kMaxValue, "%s", kDefs[k].value);
            numMoved++;
        }
    }
    for (int i = 0; i < kNumFirstKeys; i++) {       // a kept line that a moved one now shares: both act; say so
        const int a = FindKey(kFirstKeys[i][0]);
        for (int j = i + 1; a >= 0 && j < kNumFirstKeys; j++) {
            const int b = FindKey(kFirstKeys[j][0]);
            if (b >= 0 && (moved[i] || moved[j]) && SameText(sValues[a], sValues[b]))
                HostLog("settings", "keyboard_scheme: %s and %s are both %s (the Controls page's Keyboard tab "
                        "rebinds them)", kDefs[a].key, kDefs[b].key, sValues[a]);
        }
    }
    unsigned char* data = 0;
    unsigned int size = 0;
    if (SaveFsReadAll(sPath, &data, &size) != 0)
        return;
    char* text = (char*)malloc(size + 1);
    if (!text) {
        free(data);
        return;
    }
    memcpy(text, data, size);
    free(data);
    for (int i = -1; i < kNumFirstKeys && text; i++) {
        const int k = i < 0 ? scheme : FindKey(kFirstKeys[i][0]);
        unsigned int outSize = 0;
        if (i >= 0 && !moved[i])
            continue;
        char* out = SetInText(text, size, k, i < 0 ? kDefs[scheme].value : sValues[k], &outSize);
        free(text);
        text = out;
        size = outSize;
    }
    if (text && SaveFsWriteAtomic(sPath, text, size) == 0)
        HostLog("settings", "keyboard_scheme: %s had none (an older build's): spin; %d key_ lines moved from the first "
                "PC keys to the Spin layer's, %d the player changed kept", sPath, numMoved, numKept);
    else
        HostLog("settings", "keyboard_scheme: cannot write %s: %s", sPath, text ? SaveFsError() : "out of memory");
    free(text);
}

static void LoadFile(void)
{
    unsigned char* data = 0;
    unsigned int size = 0;

    sLoaded = 1;
    for (int i = 0; i < kNumDefs; i++)
        snprintf(sValues[i], kMaxValue, "%s", kDefs[i].value);
    const char* path = getenv("SSX3_SETTINGS");
    if (path && *path) {
        snprintf(sPath, sizeof sPath, "%s", path);
    } else {
        const char* root = SaveFsRoot();
        SaveFsMkdirs(root);
#ifdef _WIN32
        snprintf(sPath, sizeof sPath, "%s\\settings.ini", root);
#else
        snprintf(sPath, sizeof sPath, "%s/settings.ini", root);
#endif
    }
    if (SaveFsReadAll(sPath, &data, &size) != 0) {
        WriteDefaults();
        return;
    }
    char* text = (char*)malloc(size + 1);
    if (!text) {
        free(data);
        return;
    }
    memcpy(text, data, size);
    text[size] = 0;
    free(data);
    int line = 0;
    for (char* s = text; s && *s; line++) {
        char* next = strchr(s, '\n');
        if (next)
            *next++ = 0;
        char* semi = strchr(s, ';');
        if (semi)
            *semi = 0;
        char* l = Trim(s);
        char* eq = strchr(l, '=');
        if (*l && *l != '[' && *l != '#') {
            if (!eq) {
                HostLog("settings", "%s line %d: not key = value", sPath, line + 1);
            } else {
                *eq = 0;
                int k = FindKey(Trim(l));
                if (k < 0 && Retired(Trim(l)))
                    HostLog("settings", "%s line %d: %s is retired (round S10: see ui), ignored", sPath, line + 1,
                            Trim(l));
                else if (k < 0)
                    HostLog("settings", "%s line %d: unknown key %s", sPath, line + 1, Trim(l));
                else {
                    snprintf(sValues[k], kMaxValue, "%s", Trim(eq + 1));
                    sInFile[k] = 1;
                }
            }
        }
        s = next;
    }
    free(text);
    HostLog("settings", "read %s", sPath);
    MigrateKeyScheme();                 // round C3
}

#ifdef SSX3_RELEASE_SERVICE
/**
 * Round DP2: a release's online settings (tools/pc/release.sh --service, notes/online/ALPHA.md 5): the alpha's hub
 * at SSX3_RELEASE_SERVICE (https://DOMAIN), whatever the settings file says. The file is shared with a developer's own
 * builds, whose values point at a hub on this PC, and it is never written with these. SSX3_<KEY> still wins (tests).
 */
static const char* const kRelease[][2] = {
    {"online", "1"}, {"online_hub", "http"}, {"online_service", SSX3_RELEASE_SERVICE}, {"online_name", ""},
    {"online_ui", "new"},
};
#endif

/** The settings file's values (or the defaults), then a release's fixed values. */
static void Load(void)
{
    LoadFile();
#ifdef SSX3_RELEASE_SERVICE
    for (int i = 0; i < (int)(sizeof kRelease / sizeof kRelease[0]); i++) {
        int k = FindKey(kRelease[i][0]);
        if (k >= 0)
            snprintf(sValues[k], kMaxValue, "%s", kRelease[i][1]);
    }
    HostLog("settings", "release: the online service is %s", SSX3_RELEASE_SERVICE);
#endif
}

const char* PlatSetting(const char* key)
{
    char env[96];
    int k = FindKey(key);

    if (!sLoaded)
        Load();
    if (k < 0)
        return "";
    int n = snprintf(env, sizeof env, "SSX3_");
    for (const char* p = key; *p && n < (int)sizeof env - 1; p++)
        env[n++] = (char)toupper((unsigned char)*p);
    env[n] = 0;
    const char* e = sChanged[k] ? 0 : getenv(env);
    if (e)
        return e;
    return sValues[k];
}

int PlatSettingInt(const char* key, int fallback)
{
    const char* v = PlatSetting(key);
    char* end;
    long n = strtol(v, &end, 10);
    return *v && end != v ? (int)n : fallback;
}

/** The settings file's text with @p key's line set to @p value (malloc'd; *@p size its length), or 0. */
static char* SetInText(const char* text, unsigned int size, int k, const char* value, unsigned int* outSize)
{
    const char* key = kDefs[k].key;
    size_t cap = size + strlen(key) + strlen(value) + strlen(kDefs[k].section) + 16;
    char* out = (char*)malloc(cap);
    const char* end = text + size;
    size_t insertAt = 0;                // in out: after its section's last key line (when the key is missing)
    int inSection = 0, done = 0, keyLine;
    size_t n = 0;
    if (!out)
        return 0;
    for (const char* l = text; l < end;) {
        const char* nl = memchr(l, '\n', (size_t)(end - l));
        const char* le = nl ? nl + 1 : end;
        const char* p = l;
        while (p < le && (*p == ' ' || *p == '\t'))
            p++;
        size_t kl = strlen(key);
        const char* after = p + kl;
        while (after < le && (*after == ' ' || *after == '\t'))
            after++;
        if (*p == '[') {
            const char* close = memchr(p, ']', (size_t)(le - p));
            inSection = close && (size_t)(close - p - 1) == strlen(kDefs[k].section)
                        && !memcmp(p + 1, kDefs[k].section, (size_t)(close - p - 1));
        } else if (!done && (size_t)(le - p) > kl && !memcmp(p, key, kl) && after < le && *after == '=') {
            const char* comment = memchr(after, ';', (size_t)(le - after));     // a comment after the value stays
            n += (size_t)snprintf(out + n, cap - n, "%.*s= %s", (int)(after - l), l, value);
            if (comment) {
                n += (size_t)snprintf(out + n, cap - n, " %.*s", (int)(le - comment), comment);
            } else if (nl) {
                out[n++] = '\n';
            }
            done = 1;
            l = le;
            continue;
        }
        keyLine = inSection && *p != '[' && *p != ';' && *p != '#' && p < le && *p != '\n' && *p != '\r';
        memcpy(out + n, l, (size_t)(le - l));
        n += (size_t)(le - l);
        if (keyLine && nl)
            insertAt = n;               // the section's last key line so far
        l = le;
    }
    if (!done) {                        // not in the file (written by an older version): add it
        if (insertAt) {
            size_t at = insertAt, tail = n - at;
            char line[kMaxValue + 128];
            int ln = snprintf(line, sizeof line, "%s = %s\n", key, value);
            if (n + (size_t)ln >= cap || ln < 0)
                return free(out), (char*)0;
            memmove(out + at + ln, out + at, tail);
            memcpy(out + at, line, (size_t)ln);
            n += (size_t)ln;
        } else {
            if (n && out[n - 1] != '\n')
                out[n++] = '\n';
            n += (size_t)snprintf(out + n, cap - n, "\n[%s]\n%s = %s\n", kDefs[k].section, key, value);
        }
    }
    *outSize = (unsigned int)n;
    return out;
}

int PlatSettingApply(const char* key, const char* value)
{
    if (!sLoaded)
        Load();
    int k = FindKey(key);
    if (k < 0 || !value || strlen(value) >= kMaxValue || strchr(value, '\n') || strchr(value, '\r'))
        return 0;
    snprintf(sValues[k], kMaxValue, "%s", value);
    sChanged[k] = 1;
    sGeneration++;
    for (int i = 0; i < sNumAppliers; i++)
        if (sAppliers[i].key < 0 || sAppliers[i].key == k)
            sAppliers[i].fn(kDefs[k].key, sValues[k], sAppliers[i].user);
    return 1;
}

int PlatSettingsOnChange(const char* key, tPlatSettingChanged fn, void* user)
{
    int k = key && *key ? FindKey(key) : -1;
    if (!fn || (key && *key && k < 0) || sNumAppliers >= kMaxAppliers)
        return 0;
    sAppliers[sNumAppliers].key = k;
    sAppliers[sNumAppliers].fn = fn;
    sAppliers[sNumAppliers].user = user;
    sNumAppliers++;
    return 1;
}

unsigned int PlatSettingsGeneration(void)
{
    return sGeneration;
}

const char* PlatSettingDefault(const char* key)
{
    int k = FindKey(key);
    return k < 0 ? "" : kDefs[k].value;
}

int PlatSettingSet(const char* key, const char* value)
{
    if (!sLoaded)
        Load();
    int k = FindKey(key);
    if (!sPath[0] || !PlatSettingApply(key, value))
        return 0;
    unsigned char* data = 0;
    unsigned int size = 0, outSize = 0;
    if (SaveFsReadAll(sPath, &data, &size) != 0) {
        WriteDefaults();
        if (SaveFsReadAll(sPath, &data, &size) != 0)
            return 0;
    }
    char* out = SetInText((const char*)data, size, k, value, &outSize);
    free(data);
    if (!out)
        return 0;
    int ok = SaveFsWriteAtomic(sPath, out, outSize) == 0;
    free(out);
    if (ok)
        HostLog("settings", "%s = %s (written to %s)", key, value, sPath);
    else
        HostLog("settings", "cannot write %s: %s", sPath, SaveFsError());
    return ok;
}

const char* PlatSettingsPath(void)
{
    if (!sLoaded)
        Load();
    return sPath;
}

/**
 * Round C4: @p key's value in a settings file's line @p l (comments cut at ';', blanks trimmed), or 0 when the line
 * sets another key. @p l is changed in place.
 */
static const char* LineValue(char* l, const char* key)
{
    char* semi = strchr(l, ';');
    if (semi)
        *semi = 0;
    l = Trim(l);
    char* eq = strchr(l, '=');
    if (!eq || *l == '[' || *l == '#')
        return 0;
    *eq = 0;
    return strcmp(Trim(l), key) ? 0 : Trim(eq + 1);
}

int PlatSettingsReload(const char* const* keys, int count)
{
    static int sKnown;                  // the file's size and time below were taken
    static long long sMtime;
    static unsigned int sSize;
    SaveFsInfo info;
    if (!sLoaded)
        Load();
    if (!sPath[0] || !SaveFsStat(sPath, &info) || info.isDir)
        return 0;
    if (sKnown && info.mtime == sMtime && info.size == sSize)
        return 0;
    const int first = !sKnown;
    sKnown = 1, sMtime = info.mtime, sSize = info.size;
    if (first)                          // the first call takes the file as read at the start
        return 0;
    unsigned char* data = 0;
    unsigned int size = 0;
    if (SaveFsReadAll(sPath, &data, &size) != 0)
        return 0;
    int changed = 0;
    for (int i = 0; i < count; i++) {
        const int k = FindKey(keys[i]);
        if (k < 0)
            continue;
        const char* value = 0;
        char line[kMaxValue + 128], found[kMaxValue];
        for (unsigned int at = 0; at < size;) {     // the key's last line in the file wins, as at the start
            unsigned int end = at;
            while (end < size && data[end] != '\n')
                end++;
            unsigned int len = end - at < sizeof line - 1 ? end - at : (unsigned int)sizeof line - 1;
            memcpy(line, data + at, len);
            line[len] = 0;
            const char* v = LineValue(line, kDefs[k].key);
            if (v) {
                snprintf(found, sizeof found, "%s", v);
                value = found;
            }
            at = end + 1;
        }
        if (!value || !strcmp(value, sValues[k]))
            continue;
        snprintf(sValues[k], kMaxValue, "%s", value);
        changed++;
        sGeneration++;
        HostLog("settings", "%s = %s (%s changed)", kDefs[k].key, sValues[k], sPath);
        for (int a = 0; a < sNumAppliers; a++)
            if (sAppliers[a].key < 0 || sAppliers[a].key == k)
                sAppliers[a].fn(kDefs[k].key, sValues[k], sAppliers[a].user);
    }
    free(data);
    return changed;
}
