// Host platform layer: plat/gfxsettings, the settings behind Graphics Options (see gfxsettings.h). Never compiled by
// the PS2 build.
#include "gfxsettings.h"

#include "../gfx/dlssbridge.h"

#include "hostlog.h"
#include "settings.h"
#include "window.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Round F2 (pc/fov.cpp): the field of view row's angles. */
float PcFovVerticalOf(const char* vertical, const char* offset, int* isDefault);

/** A fixed choice: its value and label. */
typedef struct {
    const char* value;
    const char* label;
} sFixed;

/** A row whose choices are fixed: its key (row = key) and choices, the first being the default's place. */
typedef struct {
    const char* row;
    const sFixed* choices;
    int count;
} sFixedRow;

#define FIXED(row, list) {row, list, (int)(sizeof list / sizeof list[0])}

static const sFixed kWindowMode[] = {{"windowed", "Windowed"}, {"borderless", "Borderless"},
                                     {"exclusive", "Exclusive"}};
static const sFixed kAspect[] = {{"auto", "Dynamic"}, {"4:3", "4:3"}, {"16:9", "16:9"}, {"16:10", "16:10"},
                                 {"21:9", "21:9"}, {"32:9", "32:9"}};
static const sFixed kAspectScaling[] = {{"bars", "Black bars"}, {"stretch", "Stretched"}};
static const sFixed kWidescreen[] = {{"1", "On"}, {"race", "Races only"}, {"0", "Off (4:3)"}};
static const sFixed kCutsceneLetterbox[] = {{"auto", "Auto"}, {"0", "Off"}, {"1", "PS2"}};
static const sFixed kRenderResolution[] = {{"50", "50%"}, {"67", "67%"}, {"75", "75%"}, {"85", "85%"},
                                           {"100", "100%"}, {"125", "125%"}, {"150", "150%"}, {"175", "175%"},
                                           {"200", "200%"}};
static const sFixed kMsaa[] = {{"1", "Off"}, {"2", "2x"}, {"4", "4x"}, {"8", "8x"}};
static const sFixed kAntialiasing[] = {{"off", "Off"},         {"fxaa", "FXAA"},       {"msaa2", "MSAA 2x"},
                                       {"msaa4", "MSAA 4x"},   {"msaa8", "MSAA 8x"},   {"taa", "TAA"},
                                       {"dlaa", "DLAA"}};
// round D2 (docs/port/AA.md): upscaling, its quality (DLSS's modes and ratios), sharpening (RCAS), DLSS's preset
static const sFixed kUpscaling[] = {{"off", "Off"}, {"taa", "TAA"}, {"dlss", "DLSS"}, {"fsr1", "FSR 1"}};
static const sFixed kUpscalingQuality[] = {{"auto", "Auto"},           {"quality", "Quality"},
                                           {"balanced", "Balanced"},   {"performance", "Performance"},
                                           {"ultra", "Ultra Performance"}};
static const sFixed kSharpening[] = {{"auto", "Auto"}, {"off", "Off"}, {"low", "Low"}, {"medium", "Medium"},
                                     {"high", "High"}};
static const sFixed kDlssPreset[] = {{"default", "Recommended"}, {"j", "Preset J"}, {"k", "Preset K"},
                                     {"l", "Preset L"}, {"m", "Preset M"}};
static const sFixed kAnisotropy[] = {{"bilinear", "Bilinear"}, {"trilinear", "Trilinear"}, {"2", "Aniso 2x"},
                                     {"4", "Aniso 4x"}, {"8", "Aniso 8x"}, {"16", "Aniso 16x"}};
static const sFixed kShadow[] = {{"1", "Low (PS2)"}, {"2", "Medium"}, {"3", "High"}, {"4", "Ultra"}};
static const sFixed kOnOff[] = {{"1", "On"}, {"0", "Off"}};
static const sFixed kOffOn[] = {{"0", "Off"}, {"1", "On"}};
static const sFixed kFps[] = {{"native", "60 (PS2)"}, {"120", "120"}, {"144", "144"}, {"165", "165"},
                              {"240", "240"}, {"360", "360"}, {"uncapped", "Unlimited"}};
static const sFixed kMenuFps[] = {{"monitor", "Monitor"}, {"60", "60"}, {"120", "120"}, {"144", "144"},
                                  {"uncapped", "Unlimited"}};
static const sFixed kLock30[] = {{"off", "Removed"}, {"classic", "Classic"}};
static const sFixed kBackground[] = {{"30", "30"}, {"same", "Same"}, {"uncapped", "Unlimited"}};
static const sFixed kUi[] = {{"native", "Anchored"}, {"43", "4:3"}, {"stretch", "Stretched"}};
static const sFixed kUiWidth[] = {{"16:9", "16:9"}, {"2.4", "21:9"}, {"full", "Full width"}};
static const sFixed kUiImages[] = {{"centre", "Centred"}, {"extend", "Extended"}, {"stretch", "Stretched"}};
static const sFixed kMusicOrder[] = {{"shuffle", "Shuffle"}, {"classic", "Classic"}};   // round SHF (Sound Options)

static const sFixedRow kFixedRows[] = {
    FIXED("window_mode", kWindowMode),  FIXED("aspect", kAspect),         FIXED("aspect_scaling", kAspectScaling),
    FIXED("widescreen", kWidescreen),   FIXED("render_resolution", kRenderResolution),
    FIXED("msaa", kMsaa),               FIXED("anisotropy", kAnisotropy), FIXED("shadow_scale", kShadow),
    FIXED("texture_pack", kOnOff),      FIXED("fps", kFps),               FIXED("menu_fps", kMenuFps),
    FIXED("vsync", kOnOff),             FIXED("frame_smoothing", kOnOff), FIXED("ps2_30fps_lock", kLock30),
    FIXED("background_fps", kBackground), FIXED("ui", kUi),               FIXED("ui_width", kUiWidth),
    FIXED("ui_images", kUiImages),      FIXED("perf_overlay", kOffOn),    FIXED("intro_movies", kOnOff),
    FIXED("subtle_monster_tricks", kOnOff), FIXED("music_order", kMusicOrder),
    FIXED("cutscene_letterbox", kCutsceneLetterbox), FIXED("antialiasing", kAntialiasing),
    FIXED("upscaling", kUpscaling),     FIXED("upscaling_quality", kUpscalingQuality),
    FIXED("trail_effects", kOnOff),
    FIXED("sharpening", kSharpening),   FIXED("dlss_preset", kDlssPreset),
};

/** Round D2: the new rows' values when settings.ini has none (every older file). */
static const char* const kDefaults[][2] = {{"upscaling", "off"}, {"upscaling_quality", "auto"},
                                           {"sharpening", "auto"}, {"dlss_preset", "default"}};

/** Round D2: @p value of row @p row needs DLSS (the helper: host/gfx/dlssbridge). */
static int NeedsDlss(const char* row, const char* value)
{
    return (!strcmp(row, "upscaling") && !strcmp(value, "dlss"))
           || (!strcmp(row, "antialiasing") && !strcmp(value, "dlaa"));
}
enum { kNumFixedRows = sizeof kFixedRows / sizeof kFixedRows[0] };

/** The performance overlay's items as rows perf_<item> (On / Off each: perf_overlay_items). */
static const char* const kPerfItems[] = {"fps", "frametime", "cpu", "gpu", "latency", "ping", "jitter", "loss",
                                         "lead", "rollback", "servertick", "netstate"};
enum { kNumPerfItems = sizeof kPerfItems / sizeof kPerfItems[0] };

/** The display rows (PlatGfxIsDisplayRow) and the keys they are made of (the preview's snapshot). */
static const char* const kDisplayRows[] = {"window_mode", "resolution", "refresh", "monitor"};
static const char* const kDisplayKeys[] = {"window_mode", "window_width", "window_height", "fullscreen_mode",
                                           "monitor"};
enum { kNumDisplayKeys = sizeof kDisplayKeys / sizeof kDisplayKeys[0], kValueMax = 512 };

static int gPending;                                    // a display change is being tried (PlatGfxDisplayBegin)
static char gSnapshot[kNumDisplayKeys][kValueMax];      // the display keys then
static unsigned char gHeld[kNumDisplayKeys];            // changed since: written at the confirm

/** Round O3: the staged changes (the menu's Apply): keys and values, set through PlatGfxStage, applied and written
 *  by PlatGfxCommit. Read through Get / GetInt while the staged view is on, written by Store while staging. */
enum { kMaxStaged = 32, kKeyMax = 40 };
typedef struct {
    char key[kKeyMax];
    char value[kValueMax];
} sStaged;
static sStaged gStaged[kMaxStaged];
static int gNumStaged;
static int gStaging;                                    // Store writes the staged view (PlatGfxStage)
static int gView;                                       // Get / GetInt read the staged view (PlatGfxStagedView)

/** The staged entry of @p key, or 0. */
static sStaged* Staged(const char* key)
{
    for (int i = 0; i < gNumStaged; i++)
        if (!strcmp(gStaged[i].key, key))
            return &gStaged[i];
    return 0;
}

/** Setting @p key: its staged value in the staged view, else PlatSetting's. */
static const char* Get(const char* key)
{
    sStaged* st = gView ? Staged(key) : 0;
    return st ? st->value : PlatSetting(key);
}

/** Get as an integer (as PlatSettingInt: @p fallback when empty or not a number). */
static int GetInt(const char* key, int fallback)
{
    const char* v = Get(key);
    char* end;
    long n = strtol(v, &end, 10);
    return end == v ? fallback : (int)n;
}

/** Windowed sizes offered (those that fit the monitor), the largest first. */
static const int kWindowSizes[][2] = {{3840, 2160}, {2560, 1440}, {1920, 1200}, {1920, 1080}, {1680, 1050},
                                      {1600, 900},  {1440, 1080}, {1366, 768},  {1280, 960},  {1280, 720},
                                      {1024, 768},  {960, 720},   {640, 480}};

static const sFixedRow* FixedRow(const char* row)
{
    for (int i = 0; i < kNumFixedRows; i++)
        if (!strcmp(kFixedRows[i].row, row))
            return &kFixedRows[i];
    return 0;
}

/** @p n choices so far in @p out (@p max): one more, unless full. */
static void Add(sPlatChoice* out, int max, int* n, const char* value, const char* label)
{
    if (*n >= max)
        return;
    snprintf(out[*n].value, sizeof out[*n].value, "%s", value);
    snprintf(out[*n].label, sizeof out[*n].label, "%s", label);
    (*n)++;
}

/** A refresh rate as a value: "165", "59.94" (two decimals at most, no trailing zeros). */
static void FormatHz(float hz, char* buf, int size)
{
    snprintf(buf, (size_t)size, "%.2f", hz);
    char* dot = strchr(buf, '.');
    if (dot) {
        char* e = buf + strlen(buf) - 1;
        while (e > dot && *e == '0')
            *e-- = 0;
        if (e == dot)
            *e = 0;
    }
}

/** The window mode in effect: the setting (fullscreen = 1 reads as borderless when it names none). */
static const char* WindowMode(void)
{
    const char* m = Get("window_mode");
    if (!strcmp(m, "windowed") || !strcmp(m, "borderless") || !strcmp(m, "exclusive"))
        return m;
    return GetInt("fullscreen", 0) ? "borderless" : "windowed";
}

/** fullscreen_mode -> @p mode (w, h, hz: 0 = the size's highest); the desktop's size when empty or bad. */
static void FullscreenMode(sPlatDisplayMode* mode)
{
    const char* v = Get("fullscreen_mode");
    float hz = 0.0f;
    memset(mode, 0, sizeof *mode);
    if (sscanf(v, "%dx%d@%f", &mode->w, &mode->h, &hz) >= 2 && mode->w > 0 && mode->h > 0) {
        mode->hz = hz > 0.0f ? hz : 0.0f;
        return;
    }
    sPlatDisplayMode desk;
    if (PlatWindowDesktopMode(0, &desk))
        mode->w = desk.w, mode->h = desk.h;
}

/** The monitor's modes (PlatWindowDisplayModes of the window's monitor). */
static int Modes(sPlatDisplayMode* modes, int max)
{
    return PlatWindowDisplayModes(0, modes, max);
}

/** Row resolution's choices: exclusive: the monitor's sizes; windowed: those that fit; borderless: the monitor's. */
static int ResolutionChoices(sPlatChoice* out, int max)
{
    char v[32], l[48];
    int n = 0;
    const char* wm = WindowMode();
    sPlatDisplayMode desk;
    int haveDesk = PlatWindowDesktopMode(0, &desk);
    if (!strcmp(wm, "exclusive")) {
        static sPlatDisplayMode modes[256];
        int count = Modes(modes, 256);
        for (int i = 0; i < count; i++) {
            int seen = 0;
            for (int j = 0; j < i && !seen; j++)
                seen = modes[j].w == modes[i].w && modes[j].h == modes[i].h;
            if (seen)
                continue;
            snprintf(v, sizeof v, "%dx%d", modes[i].w, modes[i].h);
            snprintf(l, sizeof l, "%dx%d", modes[i].w, modes[i].h);
            Add(out, max, &n, v, l);
        }
    } else if (!strcmp(wm, "borderless")) {
        if (haveDesk) {
            snprintf(v, sizeof v, "%dx%d", desk.w, desk.h);
            snprintf(l, sizeof l, "%dx%d", desk.w, desk.h);
            Add(out, max, &n, v, l);
        }
    } else {
        for (int i = 0; i < (int)(sizeof kWindowSizes / sizeof kWindowSizes[0]); i++) {
            if (haveDesk && (kWindowSizes[i][0] > desk.w || kWindowSizes[i][1] > desk.h))
                continue;
            snprintf(v, sizeof v, "%dx%d", kWindowSizes[i][0], kWindowSizes[i][1]);
            snprintf(l, sizeof l, "%dx%d", kWindowSizes[i][0], kWindowSizes[i][1]);
            Add(out, max, &n, v, l);
        }
    }
    return n;
}

/** Row refresh's choices (exclusive): the size's highest ("max"), then each rate the size offers. */
static int RefreshChoices(sPlatChoice* out, int max)
{
    static sPlatDisplayMode modes[256];
    sPlatDisplayMode want;
    char v[32], l[48];
    int n = 0, count = Modes(modes, 256);
    float top = 0.0f;
    FullscreenMode(&want);
    for (int i = 0; i < count; i++)
        if (modes[i].w == want.w && modes[i].h == want.h && modes[i].hz > top)
            top = modes[i].hz;
    if (top > 0.0f)
        snprintf(l, sizeof l, "Max %.0f Hz", top);
    else
        snprintf(l, sizeof l, "Max");
    Add(out, max, &n, "max", l);
    for (int i = 0; i < count; i++) {
        if (modes[i].w != want.w || modes[i].h != want.h || modes[i].hz <= 0.0f)
            continue;
        FormatHz(modes[i].hz, v, sizeof v);
        int seen = 0;
        for (int j = 1; j < n && !seen; j++)
            seen = !strcmp(out[j].value, v);
        if (seen)
            continue;
        snprintf(l, sizeof l, "%s Hz", v);
        Add(out, max, &n, v, l);
    }
    return n;
}

/** Row monitor's choices: 1 .. the number of monitors, labelled with their names. */
static int MonitorChoices(sPlatChoice* out, int max)
{
    char v[16], l[48];
    int n = 0, count = PlatWindowDisplayCount();
    for (int i = 1; i <= count; i++) {
        snprintf(v, sizeof v, "%d", i);
        snprintf(l, sizeof l, "%d: %.8s", i, PlatWindowDisplayName(i));    // the menu shows 11 characters
        for (size_t e = strlen(l); e > 0 && l[e - 1] == ' '; e--)
            l[e - 1] = 0;
        Add(out, max, &n, v, l);
    }
    return n;
}

/** perf_<item> -> its index in kPerfItems, or -1. */
static int PerfItem(const char* row)
{
    if (strncmp(row, "perf_", 5) || !strcmp(row, "perf_overlay"))
        return -1;
    for (int i = 0; i < kNumPerfItems; i++)
        if (!strcmp(row + 5, kPerfItems[i]))
            return i;
    return -1;
}

/** 1 when perf_overlay_items lists @p item. */
static int PerfHas(const char* item)
{
    const char* s = Get("perf_overlay_items");
    size_t len = strlen(item);
    while (*s) {
        size_t n = strcspn(s, ", \t");
        if (n == len && !strncmp(s, item, len))
            return 1;
        s += n;
        s += strspn(s, ", \t");
    }
    return 0;
}

const char* PlatGfxValue(const char* row, char* buf, int size)
{
    const char* v;
    buf[0] = 0;
    if (!row)
        return buf;
    if (!strcmp(row, "window_mode")) {
        v = WindowMode();
    } else if (!strcmp(row, "resolution")) {
        const char* wm = WindowMode();
        sPlatDisplayMode m;
        if (!strcmp(wm, "exclusive"))
            FullscreenMode(&m);
        else if (strcmp(wm, "borderless") || !PlatWindowDesktopMode(0, &m))     // borderless: the monitor's size
            m.w = GetInt("window_width", 1920), m.h = GetInt("window_height", 1080);
        snprintf(buf, (size_t)size, "%dx%d", m.w, m.h);
        return buf;
    } else if (!strcmp(row, "refresh")) {
        sPlatDisplayMode m;
        FullscreenMode(&m);
        if (m.hz > 0.0f)
            FormatHz(m.hz, buf, size);
        else
            snprintf(buf, (size_t)size, "max");
        return buf;
    } else if (!strcmp(row, "monitor")) {
        int i = GetInt("monitor", 0);
        if (i < 1 || i > PlatWindowDisplayCount())
            i = PlatWindowCurrentDisplay();
        snprintf(buf, (size_t)size, "%d", i > 0 ? i : 1);
        return buf;
    } else if (!strcmp(row, "msaa")) {
        int s = GetInt("msaa", 4);
        snprintf(buf, (size_t)size, "%d", s >= 8 ? 8 : s >= 4 ? 4 : s >= 2 ? 2 : 1);
        return buf;
    } else if (!strcmp(row, "antialiasing")) {      // round A1: the key, else msaa's count (older files)
        v = Get("antialiasing");
        int known = 0;
        for (int i = 0; i < (int)(sizeof kAntialiasing / sizeof kAntialiasing[0]); i++)
            known |= !strcmp(v, kAntialiasing[i].value);
        if (!known) {
            int s = GetInt("msaa", 4);
            v = s >= 8 ? "msaa8" : s >= 4 ? "msaa4" : s >= 2 ? "msaa2" : "off";
        }
    } else if (!strcmp(row, "anisotropy")) {
        v = Get("anisotropy");
        if (strcmp(v, "bilinear") && strcmp(v, "trilinear")) {
            int a = atoi(v);
            if (a <= 1) {
                v = "trilinear";
            } else {
                snprintf(buf, (size_t)size, "%d", a >= 16 ? 16 : a >= 8 ? 8 : a >= 4 ? 4 : 2);
                return buf;
            }
        }
    } else if (!strcmp(row, "shadow_scale")) {
        int s = GetInt("shadow_scale", 3);
        snprintf(buf, (size_t)size, "%d", s < 1 ? 1 : s > 4 ? 4 : s);
        return buf;
    } else if (!strcmp(row, "fps")) {
        v = Get("fps");
        if (!*v || !strcmp(v, "0"))
            v = "native";
    } else if (!strcmp(row, "fov_vertical")) {    // round F2: the vertical angle, or default (see PlatGfxSet)
        int isDefault;
        float v = PcFovVerticalOf(Get("fov_vertical"), Get("fov"), &isDefault);
        if (isDefault)
            snprintf(buf, (size_t)size, "default");
        else
            snprintf(buf, (size_t)size, "%.2f", v);
        return buf;
    } else if (!strcmp(row, "brightness") || !strcmp(row, "render_resolution")) {
        snprintf(buf, (size_t)size, "%d", GetInt(row, !strcmp(row, "brightness") ? 50 : 100));
        return buf;
    } else if (!strcmp(row, "vsync") || !strcmp(row, "frame_smoothing") || !strcmp(row, "texture_pack")
               || !strcmp(row, "intro_movies") || !strcmp(row, "perf_overlay")) {
        snprintf(buf, (size_t)size, "%d", GetInt(row, strcmp(row, "perf_overlay") ? 1 : 0) != 0);
        return buf;
    } else if (PerfItem(row) >= 0) {
        snprintf(buf, (size_t)size, "%d", PerfHas(kPerfItems[PerfItem(row)]));
        return buf;
    } else if (!strcmp(row, "ui_width")) {
        v = Get("ui_width");
        float a = (float)atof(v);
        if (!strcmp(v, "full") || !strcmp(v, "0"))
            v = "full";
        else if (!strcmp(v, "16:9") || (a > 1.7f && a < 1.8f))
            v = "16:9";
        else if (a > 2.3f && a < 2.45f)
            v = "2.4";
    } else if (FixedRow(row)) {
        v = Get(row);
        for (int i = 0; !v[0] && i < (int)(sizeof kDefaults / sizeof kDefaults[0]); i++)
            if (!strcmp(row, kDefaults[i][0]))
                v = kDefaults[i][1];        // round D2
    } else {
        return buf;
    }
    snprintf(buf, (size_t)size, "%s", v);
    return buf;
}

int PlatGfxChoices(const char* row, sPlatChoice* out, int max)
{
    int n = 0;
    const sFixedRow* fixed = row ? FixedRow(row) : 0;
    if (!row || max <= 0)
        return 0;
    if (fixed) {
        char cur[kPlatChoiceValueMax];
        PlatGfxValue(row, cur, sizeof cur);
        for (int i = 0; i < fixed->count; i++) {
            // round D2: DLSS / DLAA only when the helper says DLSS is available (or is still starting); the current
            // value stays listed, marked
            int dlss = NeedsDlss(row, fixed->choices[i].value) ? GfxDlssStatus(0, 0) : 1;
            if (dlss)
                Add(out, max, &n, fixed->choices[i].value, fixed->choices[i].label);
            else if (!strcmp(cur, fixed->choices[i].value))
                Add(out, max, &n, cur, !strcmp(cur, "dlss") ? "DLSS (unavailable)" : "DLAA (unavailable)");
        }
        if (!strcmp(row, "menu_fps")) {             // the label says the rate it stands for now
            float hz = 0.0f;
            sPlatDisplayMode d;
            if (PlatWindowDesktopMode(0, &d))
                hz = d.hz;
            if (hz > 1.0f)
                snprintf(out[0].label, sizeof out[0].label, "Monitor %.0f", hz);
        }
    } else if (!strcmp(row, "resolution")) {
        n = ResolutionChoices(out, max);
    } else if (!strcmp(row, "refresh")) {
        n = RefreshChoices(out, max);
    } else if (!strcmp(row, "monitor")) {
        n = MonitorChoices(out, max);
    } else if (PerfItem(row) >= 0) {
        Add(out, max, &n, "1", "On");
        Add(out, max, &n, "0", "Off");
    } else {
        return 0;                                   // a slider (PlatGfxRange) or unknown
    }
    char cur[kPlatChoiceValueMax];
    PlatGfxValue(row, cur, sizeof cur);
    if (cur[0] && PlatGfxChoiceIndex(row, out, n) < 0 && n < max) {
        // a value set by hand: listed where it sorts (numbers), else last
        int at = n;
        if (atof(cur) > 0.0f && strcmp(row, "resolution"))
            for (at = 0; at < n && !(atof(out[at].value) > atof(cur)); at++)
                ;
        memmove(&out[at + 1], &out[at], (size_t)(n - at) * sizeof out[0]);
        snprintf(out[at].value, sizeof out[at].value, "%s", cur);
        snprintf(out[at].label, sizeof out[at].label, "%s (custom)", cur);
        n++;
    }
    return n;
}

int PlatGfxChoiceIndex(const char* row, const sPlatChoice* choices, int n)
{
    char cur[kPlatChoiceValueMax];
    PlatGfxValue(row, cur, sizeof cur);
    for (int i = 0; i < n; i++)
        if (!strcmp(choices[i].value, cur))
            return i;
    return -1;
}

int PlatGfxRange(const char* row, int* min, int* max, int* step)
{
    if (row && !strcmp(row, "brightness")) {
        *min = 0, *max = 100, *step = 5;
        return 1;
    }
    return 0;
}

int PlatGfxIsDisplayRow(const char* row)
{
    for (int i = 0; row && i < (int)(sizeof kDisplayRows / sizeof kDisplayRows[0]); i++)
        if (!strcmp(kDisplayRows[i], row))
            return 1;
    return 0;
}

int PlatGfxRowActive(const char* row)
{
    if (!row)
        return 0;
    if (!strcmp(row, "refresh"))
        return !strcmp(WindowMode(), "exclusive");
    if (!strcmp(row, "monitor"))
        return PlatWindowDisplayCount() > 1;
    if (!strcmp(row, "resolution"))
        return strcmp(WindowMode(), "borderless") != 0;
    if (!strcmp(row, "aspect_scaling"))
        return strcmp(Get("aspect"), "auto") != 0 && Get("aspect")[0];
    if (!strcmp(row, "render_resolution") || !strcmp(row, "antialiasing") || !strcmp(row, "upscaling_quality")
        || !strcmp(row, "sharpening") || !strcmp(row, "dlss_preset")) {   // round D2: what upscaling takes over
        char up[16], aa[16];
        PlatGfxValue("upscaling", up, sizeof up);
        PlatGfxValue("antialiasing", aa, sizeof aa);
        int upscaling = strcmp(up, "off") != 0, dlaa = !upscaling && !strcmp(aa, "dlaa");
        if (!strcmp(row, "render_resolution"))
            return !upscaling && !dlaa;
        if (!strcmp(row, "antialiasing"))
            return !upscaling || !strcmp(up, "fsr1");
        if (!strcmp(row, "upscaling_quality"))
            return upscaling;
        if (!strcmp(row, "sharpening"))
            return upscaling || dlaa || !strcmp(aa, "taa");
        return !strcmp(up, "dlss") || dlaa;
    }
    return 1;
}

const char* PlatGfxRowNote(const char* row)
{
    static char note[96];
    char why[80];
    note[0] = 0;
    if (row && (!strcmp(row, "upscaling") || !strcmp(row, "antialiasing") || !strcmp(row, "dlss_preset"))
        && GfxDlssStatus(why, sizeof why) == 0)
        snprintf(note, sizeof note, "DLSS: %s.", why);
    return note;
}

/** Sets @p key: applied, and written unless a display change is being tried (then held for the confirm). */
static int Store(const char* key, const char* value)
{
    if (gStaging) {                                     // PlatGfxStage: the staged view only
        sStaged* st = Staged(key);
        if (!st && gNumStaged < kMaxStaged && strlen(key) < kKeyMax)
            st = &gStaged[gNumStaged++], snprintf(st->key, sizeof st->key, "%s", key);
        if (!st)
            return 0;
        snprintf(st->value, sizeof st->value, "%s", value);
        return 1;
    }
    for (int i = 0; gPending && i < kNumDisplayKeys; i++) {
        if (!strcmp(kDisplayKeys[i], key)) {
            gHeld[i] = 1;
            return PlatSettingApply(key, value);
        }
    }
    return PlatSettingSet(key, value);
}

/** @p value is one of row @p row's choices. */
static int IsChoice(const char* row, const char* value)
{
    static sPlatChoice choices[kPlatChoicesMax];
    int n = PlatGfxChoices(row, choices, kPlatChoicesMax);
    for (int i = 0; i < n; i++)
        if (!strcmp(choices[i].value, value))
            return 1;
    return 0;
}

int PlatGfxSet(const char* row, const char* value)
{
    char buf[kValueMax];
    int w = 0, h = 0, lo, hi, step;
    if (!row || !value)
        return 0;
    HostLog("settings", "graphics options: %s = %s", row, value);
    if (!strcmp(row, "fov_vertical")) {         // round F2: the vertical angle in degrees; default: the PS2's
        int isDefault;
        float v = PcFovVerticalOf(value, "0", &isDefault);     // clamped; default (not a number): the PS2's
        if (isDefault)
            buf[0] = 0;
        else
            snprintf(buf, sizeof buf, "%.2f", v);
        if (GetInt("fov", 0))
            Store("fov", "0");                      // the older offset would count while fov_vertical is empty
        return Store("fov_vertical", buf);
    }
    if (PlatGfxRange(row, &lo, &hi, &step)) {
        int v = atoi(value);
        v = v < lo ? lo : v > hi ? hi : v;
        snprintf(buf, sizeof buf, "%d", v);
        return Store(row, buf);
    }
    if (!strcmp(row, "resolution")) {
        if (sscanf(value, "%dx%d", &w, &h) != 2 || w < 64 || h < 64)
            return 0;
        if (!strcmp(WindowMode(), "exclusive")) {
            sPlatDisplayMode cur;
            FullscreenMode(&cur);
            snprintf(buf, sizeof buf, "%dx%d", w, h);
            if (cur.hz > 0.0f) {                    // keep the chosen refresh when the new size offers it
                char hz[32];
                FormatHz(cur.hz, hz, sizeof hz);
                Store("fullscreen_mode", buf);
                if (IsChoice("refresh", hz))
                    snprintf(buf, sizeof buf, "%dx%d@%s", w, h, hz);
            }
            return Store("fullscreen_mode", buf);
        }
        if (!strcmp(WindowMode(), "borderless"))
            return 1;                               // the monitor's own size
        snprintf(buf, sizeof buf, "%d", h);
        Store("window_height", buf);
        snprintf(buf, sizeof buf, "%d", w);
        return Store("window_width", buf);
    }
    if (!strcmp(row, "refresh")) {
        sPlatDisplayMode cur;
        FullscreenMode(&cur);
        if (!strcmp(value, "max"))
            snprintf(buf, sizeof buf, "%dx%d", cur.w, cur.h);
        else if (atof(value) > 0.0)
            snprintf(buf, sizeof buf, "%dx%d@%s", cur.w, cur.h, value);
        else
            return 0;
        return Store("fullscreen_mode", buf);
    }
    if (!strcmp(row, "monitor")) {
        int i = atoi(value);
        if (i < 1)
            return 0;
        return Store("monitor", value);
    }
    if (PerfItem(row) >= 0) {
        const char* item = kPerfItems[PerfItem(row)];
        int on = atoi(value) != 0, n = 0;
        const char* s = Get("perf_overlay_items");
        buf[0] = 0;
        while (*s) {                                // the list without the item ...
            size_t len = strcspn(s, ", \t");
            if (len && !(len == strlen(item) && !strncmp(s, item, len)))
                n += snprintf(buf + n, sizeof buf - (size_t)n, "%s%.*s", n ? "," : "", (int)len, s);
            s += len;
            s += strspn(s, ", \t");
        }
        if (on)                                     // ... and with it at the end (the overlay draws in its own order)
            n += snprintf(buf + n, sizeof buf - (size_t)n, "%s%s", n ? "," : "", item);
        return Store("perf_overlay_items", buf);
    }
    if (!FixedRow(row))
        return 0;
    if (!strcmp(row, "antialiasing") && (!strcmp(value, "off") || !strncmp(value, "msaa", 4)))
        Store("msaa", value[0] == 'o' ? "1" : value + 4);   // round A1: an older build reads the same MSAA
    if (!strcmp(row, "msaa"))
        Store("antialiasing", "");                  // round A1: the console's msaa wins over the newer key
    if (!strcmp(row, "render_resolution") && GetInt("render_scale", 0) > 0)
        Store("render_scale", "0");                 // the older key would win
    if (!strcmp(row, "window_mode") && GetInt("fullscreen", 0))
        Store("fullscreen", "0");
    return Store(row, value);
}

void PlatGfxDisplayBegin(void)
{
    for (int i = 0; i < kNumDisplayKeys; i++) {
        snprintf(gSnapshot[i], sizeof gSnapshot[i], "%s", PlatSetting(kDisplayKeys[i]));
        gHeld[i] = 0;
    }
    gPending = 1;
    HostLog("settings", "graphics options: trying display changes (keep or revert)");
}

void PlatGfxDisplayConfirm(void)
{
    if (!gPending)
        return;
    gPending = 0;
    for (int i = 0; i < kNumDisplayKeys; i++)
        if (gHeld[i])
            PlatSettingSet(kDisplayKeys[i], PlatSetting(kDisplayKeys[i]));
    HostLog("settings", "graphics options: display changes kept");
}

void PlatGfxDisplayRevert(void)
{
    if (!gPending)
        return;
    gPending = 0;
    for (int i = 0; i < kNumDisplayKeys; i++)
        if (gHeld[i] && strcmp(PlatSetting(kDisplayKeys[i]), gSnapshot[i]))
            PlatSettingApply(kDisplayKeys[i], gSnapshot[i]);
    HostLog("settings", "graphics options: display changes reverted");
}

int PlatGfxDisplayPending(void)
{
    return gPending;
}

int PlatGfxStage(const char* row, const char* value)
{
    int view = gView, ok;
    gView = 1;
    gStaging = 1;
    ok = PlatGfxSet(row, value);
    gStaging = 0;
    gView = view;
    for (int i = 0; i < gNumStaged; i++) {              // a change back to the setting is no change
        if (strcmp(gStaged[i].value, PlatSetting(gStaged[i].key)))
            continue;
        gStaged[i--] = gStaged[--gNumStaged];
    }
    return ok;
}

int PlatGfxStagedView(int on)
{
    int was = gView;
    gView = on;
    return was;
}

int PlatGfxStagedCount(void)
{
    return gNumStaged;
}

int PlatGfxRowStaged(const char* row)
{
    char staged[kValueMax], now[kValueMax];
    int view = gView;
    gView = 1;
    PlatGfxValue(row, staged, sizeof staged);
    gView = 0;
    PlatGfxValue(row, now, sizeof now);
    gView = view;
    return strcmp(staged, now) != 0;
}

void PlatGfxDiscard(void)
{
    if (gNumStaged)
        HostLog("settings", "graphics options: %d staged changes discarded", gNumStaged);
    gNumStaged = 0;
}

int PlatGfxCommit(void)
{
    int n = gNumStaged, display = 0;
    for (int i = 0; i < n; i++)
        for (int k = 0; k < kNumDisplayKeys; k++)
            display |= !strcmp(gStaged[i].key, kDisplayKeys[k]);
    if (display && !gPending)
        PlatGfxDisplayBegin();                          // the display keys are tried: kept or reverted together
    gNumStaged = 0;                                     // Store writes the settings from here
    for (int i = 0; i < n; i++)
        Store(gStaged[i].key, gStaged[i].value);
    HostLog("settings", "graphics options: %d staged changes applied%s", n,
            display ? " (display: keep or revert)" : "");
    return n;
}
