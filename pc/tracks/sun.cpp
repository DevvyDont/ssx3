// pc/tracks/sun.cpp: the sun and its lens flares on imported tracks (round SUN; docs/tracks/SUN.md). Host build only.
//
// SSX 3 draws one sun per view (cSunHalo, visualfx/lensfx): cSunHalo::Process places it from the world painter's sun
// record of render state 6 (7 for the second view) and draws nothing, samples no depth and lights no flare when the
// record's SunType is -1; cSunHalo::Render takes its colour, intensity (the sprite's alpha), radius and texture from
// the record and cSunHalo::RenderLens scales the flares by its LensIntensity. SSX 3's courses paint the record per
// region (tWPInGameData_Sun::blend); location 22 has no painter data, so every query ends in setDefaults (type 0,
// colour, intensity, lens and radius 1, yaw and pitch 0: the default direction, 107 and 16 degrees) and every imported
// course had a full sun and flares from that one direction, night and indoor courses too (SUN.md 1).
// Here each imported course has a sun setting (SUN.md 2): none (SunType -1) or a sun (direction, colour, intensity,
// lens, radius, type), from, in this order:
//  - the course's JSON (`/DATA/WORLDS/<ENGINE>.JSON`, "sun": "none" or an object; a custom track's, part of its content
//    hash, so set before publishing);
//  - kSuns, the 20 imported courses' built-in table (numbers only: the converted files, their content hashes, the
//    boards and the converter's version stay as they are);
//  - neither: SSX 3's defaults (the record left alone).
// It is read when a world is picked (PcTracksSunLoad, from PcTracksSkyLoad: the three load paths) and written into
// render states 6 and 7's sun record by hook track_sun at the top of cSunHalo::Process, each frame and view, after the
// frame's queries reset the record (cRenderStateMan::update runs the queries in the game's update, the sun in its
// render). Presentation only: only cSunHalo reads the record; the record is outside the state hash and the replay
// (cRenderStateMan's replay frames carry the weather query alone); a re-simulated frame draws nothing.
// The console's `sun` (SUN.md 4) shows the record and sets the setting live, to line a sun up with a sky by eye.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "render/ps2graphicsman.h"
#include "visualfx/renderstateman.h"
#include "worldpainter/worldpainterquery.h"
#pragma clang diagnostic pop

#include "../../host/plat/console.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../freecam.h"
#include "thumbs.h"
#include "tracks.h"

extern tRenderState cRenderStateMan_m_state[];  // visualfx/renderstateman (8 rows; the sun reads rows 6 and 7)
extern int cRenderStateMan_m_initialized;       // 0 before cRenderStateMan::init and after its purge (the rows'
                                                //       queries)
extern "C" char* getenv(const char* name);     // not <stdlib.h>: its ulong clashes with common.h's
extern "C" double strtod(const char* text, char** end);
extern "C" int atoi(const char* text);

namespace {

const float kPi = 3.14159265f;
const int kSunQuery = 5;                        // m_query[5]: kWPR_Sun (renderstateman.h)
const int kFirstRow = 6, kLastRow = 7;          // the sun's render states: view 0, view 1
const int kTypes = 4;                           // SunType 0-3: the effect textures 51-54 (checked: `sun show`)

/** One course's sun: none (on 0: SunType -1) or the record's values. */
struct sSun {
    int on;                 ///< 0: no sun, no depth sample, no flare
    float yaw, pitch;       ///< degrees: SunYawOffset / SunPitchOffset (from +x towards +y; above the horizon)
    float rgb[3];           ///< SunColorR / G / B
    float intensity;        ///< SunIntensity: the sprite's alpha
    float lens;             ///< LensIntensity: the flares' alpha
    float radius;           ///< SunRadius: the sprite's size in pixels, 1 meaning 320
    int type;               ///< SunType: the sprite's texture (the effect texture 51 + type)
};

/** SSX 3's record defaults (tWPInGameData_Sun::setDefaults): a full sun at 107 / 16 degrees. */
const sSun kDefault = {1, 0.0f, 0.0f, {1.0f, 1.0f, 1.0f}, 1.0f, 1.0f, 1.0f, 0};
const sSun kNone = {0, 0.0f, 0.0f, {1.0f, 1.0f, 1.0f}, 1.0f, 1.0f, 1.0f, 0};

struct sSunRow {
    const char* engine;
    sSun sun;
};

/** SSX 3's day sun (Snow Jam's, peak 1's record): intensity, lens and radius of every day course here. */
#define SUN_DAY 0.95f, 0.85f, 280.0f, 0

/**
 * The 20 imported courses (round SUN; SUN.md 3). No sun on the night and indoor courses (the user's list,
 * 2026-12-14). On the day courses: yaw and pitch (degrees, towards the sun) from the source game's own sun light (the
 * world's directional light: SSX Tricky's PBD light of type 0, SSX (2000)'s .wdf one) where it agrees with the sky;
 * on the three SSX (2000) skies that paint their sun elsewhere, the sky's (its glow, or its glare on the sea). The
 * colour: the light's, or the sky's at its sun, scaled to 1; intensity, lens and radius SSX 3's day values.
 */
const sSunRow kSuns[] = {
    {"TRK_GARI", {1, -0.6f, 56.2f, {1.0f, 0.91f, 0.83f}, SUN_DAY}},
    {"TRK_SNOW", kNone},
    {"TRK_ELYSIUM", {1, -128.2f, 16.6f, {1.0f, 0.45f, 0.15f}, SUN_DAY}},
    {"TRK_MESA", {1, 48.8f, 34.6f, {1.0f, 0.41f, 0.12f}, SUN_DAY}},
    {"TRK_MERQUER", kNone},
    {"TRK_MEGAPLE", kNone},
    {"TRK_ALOHA", {1, 126.0f, 12.7f, {0.83f, 0.97f, 1.0f}, SUN_DAY}},
    {"TRK_ALASKA", {1, 92.6f, 52.5f, {1.0f, 1.0f, 1.0f}, SUN_DAY}},
    {"TRK_UNTRACK", {1, -128.7f, 51.6f, {0.99f, 1.0f, 0.92f}, SUN_DAY}},
    {"TRK_PIPE", {1, 128.8f, 17.5f, {1.0f, 0.74f, 0.08f}, SUN_DAY}},
    {"TRK_TRICK", kNone},
    {"OG_WARMUP", kNone},
    {"OG_SNOW", kNone},
    {"OG_ELYSIUM", {1, 100.0f, 10.0f, {1.0f, 0.99f, 1.0f}, SUN_DAY}},     // the sky's glow (the light: -128.2 / 16.6)
    {"OG_MESA", {1, 24.0f, 15.0f, {1.0f, 0.89f, 0.41f}, SUN_DAY}},        // the sky's glow (the light: -132.5 / 28.6)
    {"OG_MERQUERY", kNone},
    {"OG_MEGAPLEX", kNone},
    {"OG_PIPE", kNone},
    {"OG_ALOHA", {1, 82.0f, 14.0f, {1.0f, 1.0f, 1.0f}, SUN_DAY}},         // the sea's glare (the light: -123.3 / 25.8)
    {"OG_UNTRACK", {1, -113.9f, 62.9f, {1.0f, 1.0f, 1.0f}, SUN_DAY}},
};
#undef SUN_DAY

enum eSource { kSourceGame, kSourceJson, kSourceTable, kSourceConsole };
const char* const kSourceNames[] = {"SSX 3's defaults", "the track's JSON", "the built-in table", "the console"};

struct sState {
    char engine[32];        ///< the course's engine name (the world's without its _F / _R / _S)
    int source;             ///< eSource of `sun` (kSourceGame: the record is left alone)
    sSun sun;               ///< what the hook writes
    sSun own;               ///< the course's own setting (`sun reset`)
    int ownSource;
    int logEvery;           ///< SSX3_TRACK_SUN_LOG=N: the record logged every N hook calls when it changed
    unsigned int calls;
    char logged[200];       ///< the record's text when last logged
};
sState s;

/** The JSON value after "key": (a minimal scan, as thumbs.cpp's), or 0. */
const char* Value(const char* json, const char* key)
{
    char pat[48];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char* p = strstr(json, pat);
    if (!p)
        return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        p++;
    if (*p++ != ':')
        return 0;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        p++;
    return p;
}

/** A number at @p p into @p v (kept when absent or not a number). */
void Number(const char* p, float* v)
{
    char* end = 0;
    if (p) {
        double d = strtod(p, &end);
        if (end != p)
            *v = (float)d;
    }
}

/**
 * The course's JSON "sun" (SUN.md 2.1): "none", or {"yaw": deg, "pitch": deg, "colour": [r, g, b], "intensity": x,
 * "lens": x, "radius": x, "type": n}, each key optional (SSX 3's default for one left out). @return 1 when it sets one
 */
int JsonSun(const char* engine, sSun* out)
{
    static char json[16384];
    char path[64];
    snprintf(path, sizeof path, "/DATA/WORLDS/%s.JSON", engine);
    long n = PlatOverlayReadPath(path, 0, json, sizeof json - 1, 0);
    if (n <= 0)
        return 0;
    json[n] = 0;
    const char* v = Value(json, "sun");
    if (!v)
        return 0;
    if (!strncmp(v, "\"none\"", 6)) {
        *out = kNone;
        return 1;
    }
    if (*v != '{') {
        HostLog("tracks", "%s: the JSON's \"sun\" is neither \"none\" nor an object: SSX 3's sun", engine);
        return 0;
    }
    const char* end = strchr(v, '}');
    char obj[512];
    snprintf(obj, sizeof obj, "%.*s", end ? (int)(end - v + 1) : 0, v);
    sSun sun = kDefault;
    Number(Value(obj, "yaw"), &sun.yaw);
    Number(Value(obj, "pitch"), &sun.pitch);
    const char* c = Value(obj, "colour");
    if (c && sscanf(c, " [ %f , %f , %f ]", &sun.rgb[0], &sun.rgb[1], &sun.rgb[2]) != 3)
        sun.rgb[0] = sun.rgb[1] = sun.rgb[2] = 1.0f;
    Number(Value(obj, "intensity"), &sun.intensity);
    Number(Value(obj, "lens"), &sun.lens);
    Number(Value(obj, "radius"), &sun.radius);
    float type = 0.0f;
    Number(Value(obj, "type"), &type);
    sun.type = (int)type;
    if (sun.type < 0 || sun.type >= kTypes) {
        HostLog("tracks", "%s: the JSON's sun type %d is not 0-3: type 0", engine, sun.type);
        sun.type = 0;
    }
    *out = sun;
    return 1;
}

/** The sun record of render state @p row, or 0. */
tWPInGameData_Sun* Record(int row)
{
    if (!cRenderStateMan_m_initialized)
        return 0;
    tWorldPainterQuery* q = cRenderStateMan_m_state[row].m_query[kSunQuery];
    return q && q->m_data ? (tWPInGameData_Sun*)q->m_data : 0;
}

/** The record's values (what cSunHalo reads). */
sSun Read(const tWPInGameData_Sun* r)
{
    sSun v;
    v.on = r->m_SunType != -1;
    v.yaw = r->m_SunYawOffset, v.pitch = r->m_SunPitchOffset;
    v.rgb[0] = r->m_SunColorR, v.rgb[1] = r->m_SunColorG, v.rgb[2] = r->m_SunColorB;
    v.intensity = r->m_SunIntensity, v.lens = r->m_LensIntensity, v.radius = r->m_SunRadius;
    v.type = r->m_SunType;
    return v;
}

void Write(tWPInGameData_Sun* r, const sSun& v)
{
    r->m_SunType = v.on ? v.type : -1;
    r->m_SunYawOffset = v.yaw, r->m_SunPitchOffset = v.pitch;
    r->m_SunColorR = v.rgb[0], r->m_SunColorG = v.rgb[1], r->m_SunColorB = v.rgb[2];
    r->m_SunIntensity = v.intensity, r->m_LensIntensity = v.lens, r->m_SunRadius = v.radius;
}

/** One line of the values: "none", or the direction, colour, intensity, lens, radius and type. */
void Text(const sSun& v, char* out, int size)
{
    if (!v.on) {
        snprintf(out, size, "none (type -1)");
        return;
    }
    snprintf(out, size, "yaw %.1f pitch %.1f colour %.3f %.3f %.3f intensity %.3f lens %.3f radius %.1f type %d",
             (double)v.yaw, (double)v.pitch, (double)v.rgb[0], (double)v.rgb[1], (double)v.rgb[2],
             (double)v.intensity, (double)v.lens, (double)v.radius, v.type);
}

/** The view's direction now (the free camera's, else the game camera's) as yaw / pitch in degrees. @return 1 */
int ViewDirection(float* yaw, float* pitch, float eye[3])
{
    PcThumbCamera cam;
    if (!(PcFreeCamOn() && PcFreeCamView(&cam)) && !PcThumbGameCamera(&cam))
        return 0;
    const float dx = cam.at[0] - cam.eye[0], dy = cam.at[1] - cam.eye[1], dz = cam.at[2] - cam.eye[2];
    *yaw = __builtin_atan2f(dy, dx) * 180.0f / kPi;
    *pitch = __builtin_atan2f(dz, __builtin_sqrtf(dx * dx + dy * dy)) * 180.0f / kPi;
    if (eye)
        memcpy(eye, cam.eye, sizeof cam.eye);
    return 1;
}

void Show(void)
{
    char text[200];
    if (PcTracksActive()) {
        Text(s.sun, text, sizeof text);
        PlatConsolePrint("sun: %s, from %s: %s", s.engine, kSourceNames[s.source], s.source ? text : "the record left "
                         "alone");
    } else {
        PlatConsolePrint("sun: an SSX 3 course: the world painter's record");
    }
    for (int row = kFirstRow; row <= kLastRow; row++) {
        const tWPInGameData_Sun* r = Record(row);
        if (!r)
            continue;
        Text(Read(r), text, sizeof text);
        PlatConsolePrint("  render state %d: %s", row, text);
    }
    if (cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan)
        PlatConsolePrint("  the sun's textures (type 0-%d: effect textures 51-%d): %d %d %d %d", kTypes - 1,
                         50 + kTypes, gfx->getEffectTexMap(51), gfx->getEffectTexMap(52), gfx->getEffectTexMap(53),
                         gfx->getEffectTexMap(54));
    float yaw = 0.0f, pitch = 0.0f, eye[3] = {0.0f, 0.0f, 0.0f};
    if (ViewDirection(&yaw, &pitch, eye))
        PlatConsolePrint("  the view: yaw %.1f pitch %.1f from %.0f %.0f %.0f (`sun here` takes it)", (double)yaw,
                         (double)pitch, (double)eye[0], (double)eye[1], (double)eye[2]);
}

void Line(void)
{
    const sSun& v = s.sun;
    if (!v.on) {
        PlatConsolePrint("  table: {\"%s\", kNone},", s.engine);
        PlatConsolePrint("  JSON: \"sun\": \"none\"");
        return;
    }
    PlatConsolePrint("  table: {\"%s\", {1, %.1ff, %.1ff, {%.3ff, %.3ff, %.3ff}, %.3ff, %.3ff, %.1ff, %d}},", s.engine,
                     (double)v.yaw, (double)v.pitch, (double)v.rgb[0], (double)v.rgb[1], (double)v.rgb[2],
                     (double)v.intensity, (double)v.lens, (double)v.radius, v.type);
    PlatConsolePrint("  JSON: \"sun\": {\"yaw\": %.1f, \"pitch\": %.1f, \"colour\": [%.3f, %.3f, %.3f], "
                     "\"intensity\": %.3f, \"lens\": %.3f, \"radius\": %.1f, \"type\": %d}", (double)v.yaw,
                     (double)v.pitch, (double)v.rgb[0], (double)v.rgb[1], (double)v.rgb[2], (double)v.intensity,
                     (double)v.lens, (double)v.radius, v.type);
}

float Arg(const char* a)
{
    return (float)strtod(a, 0);
}

/**
 * `sun look [YAW PITCH [FOV]]` / `sun look off`: holds the thumbnail camera (pc/tracks/thumbcam.cpp) at the game
 * camera's eye, looking towards the sun (the record's direction; SSX 3's default when it is 0, 0) or towards YAW /
 * PITCH, so a sun can be compared with its sky from where the rider is; `off` lets go.
 */
void Look(int argc, char** argv)
{
    if (argc > 2 && !strcmp(argv[2], "off")) {
        PcThumbHold(0);
        PlatConsolePrint("sun look: off");
        return;
    }
    PcThumbCamera cam;
    if (!PcThumbGameCamera(&cam)) {
        PlatConsolePrint("sun look: no game camera (a race or a free ride, one view)");
        return;
    }
    float yaw = 107.0f, pitch = 16.0f;              // cSunHalo::Process's default direction
    if (argc > 3) {
        yaw = Arg(argv[2]), pitch = Arg(argv[3]);
    } else if (const tWPInGameData_Sun* r = Record(kFirstRow)) {
        if (r->m_SunYawOffset != 0.0f || r->m_SunPitchOffset != 0.0f)
            yaw = r->m_SunYawOffset, pitch = r->m_SunPitchOffset;
    }
    const float y = yaw * kPi / 180.0f, p = pitch * kPi / 180.0f, d = 1000.0f;
    cam.at[0] = cam.eye[0] + d * __builtin_cosf(y) * __builtin_cosf(p);
    cam.at[1] = cam.eye[1] + d * __builtin_sinf(y) * __builtin_cosf(p);
    cam.at[2] = cam.eye[2] + d * __builtin_sinf(p);
    cam.fov = argc > 4 ? Arg(argv[4]) : 60.0f;
    PcThumbHold(&cam);
    PlatConsolePrint("sun look: yaw %.1f pitch %.1f fov %.0f from %.0f %.0f %.0f", (double)yaw, (double)pitch,
                     (double)cam.fov, (double)cam.eye[0], (double)cam.eye[1], (double)cam.eye[2]);
}

}  // namespace

/**
 * Picks the sun of world @p world (an engine name with its _F / _R / _S; from PcTracksSkyLoad): the course's JSON,
 * then kSuns, then SSX 3's defaults (SUN.md 2).
 */
extern "C" void PcTracksSunLoad(const char* world)
{
    int n = (int)strlen(world);
    if (n > 2 && world[n - 2] == '_' && (world[n - 1] == 'F' || world[n - 1] == 'R' || world[n - 1] == 'S'))
        n -= 2;
    snprintf(s.engine, sizeof s.engine, "%.*s", n, world);
    s.source = kSourceGame;
    s.sun = kDefault;
    if (JsonSun(s.engine, &s.sun)) {
        s.source = kSourceJson;
    } else {
        for (unsigned i = 0; i < sizeof kSuns / sizeof kSuns[0]; i++)
            if (!strcmp(kSuns[i].engine, s.engine)) {
                s.sun = kSuns[i].sun;
                s.source = kSourceTable;
            }
    }
    s.own = s.sun;
    s.ownSource = s.source;
    char text[200];
    Text(s.sun, text, sizeof text);
    HostLog("tracks", "%s: the sun from %s%s%s", s.engine, kSourceNames[s.source], s.source ? ": " : "",
            s.source ? text : "");
}

/**
 * Hook track_sun (cSunHalo::Process, at its top; per view and frame): while a track holds location 22 and has a sun
 * setting, render states 6 and 7's sun record gets it (the frame's queries left SSX 3's defaults there).
 * @param sun   the view's sun (unused)
 * @param view  the view (unused: both rows are written)
 */
extern "C" void PcHook_track_sun(struct cSunHalo* sun, int view)
{
    (void)sun, (void)view;
    if (s.logEvery == 0) {
        const char* e = getenv("SSX3_TRACK_SUN_LOG");
        s.logEvery = e ? atoi(e) : -1;
        if (s.logEvery == 0)
            s.logEvery = -1;
    }
    const int active = PcTracksActive();
    if (active && s.source != kSourceGame)
        for (int row = kFirstRow; row <= kLastRow; row++)
            if (tWPInGameData_Sun* r = Record(row))
                Write(r, s.sun);
    const tWPInGameData_Sun* r = Record(kFirstRow);
    char text[200];
    if (s.logEvery > 0 && r && s.calls++ % (unsigned)s.logEvery == 0 && (Text(Read(r), text, sizeof text),
                                                                        strcmp(text, s.logged))) {
        snprintf(s.logged, sizeof s.logged, "%s", text);
        float yaw = 0.0f, pitch = 0.0f, eye[3] = {0.0f, 0.0f, 0.0f};
        ViewDirection(&yaw, &pitch, eye);
        HostLog("tracks", "sun: %s render state 6: %s (camera at %.0f %.0f %.0f)", active ? s.engine : "SSX 3",
                text, (double)eye[0], (double)eye[1], (double)eye[2]);
    }
}

/**
 * The console's `sun` (SUN.md 4): show, none, on, yaw D, pitch D, dir YAW PITCH, here, colour R G B, intensity X,
 * lens X, radius X, type N, reset, line. Edits apply to an imported course only, until it is left or `sun reset`.
 */
extern "C" void PcTracksSunCommand(int argc, char** argv)
{
    const char* op = argc > 1 ? argv[1] : "show";
    if (!strcmp(op, "show")) {
        Show();
        return;
    }
    if (!strcmp(op, "look")) {
        Look(argc, argv);
        return;
    }
    if (!PcTracksActive()) {
        PlatConsolePrint("sun: %s needs an imported course (Track Packs); `sun show` and `look` work on any", op);
        return;
    }
    if (!strcmp(op, "line")) {
        Line();
        return;
    }
    sSun v = s.source == kSourceGame ? kDefault : s.sun;
    int ok = 1;
    if (!strcmp(op, "none")) {
        v.on = 0;
    } else if (!strcmp(op, "on")) {
        v.on = 1;
    } else if (!strcmp(op, "reset")) {
        s.sun = s.own;
        s.source = s.ownSource;
        Show();
        return;
    } else if (!strcmp(op, "here")) {
        ok = ViewDirection(&v.yaw, &v.pitch, 0);
        v.on = 1;
    } else if (!strcmp(op, "yaw") && argc > 2) {
        v.yaw = Arg(argv[2]), v.on = 1;
    } else if (!strcmp(op, "pitch") && argc > 2) {
        v.pitch = Arg(argv[2]), v.on = 1;
    } else if (!strcmp(op, "dir") && argc > 3) {
        v.yaw = Arg(argv[2]), v.pitch = Arg(argv[3]), v.on = 1;
    } else if (!strcmp(op, "colour") && argc > 4) {
        v.rgb[0] = Arg(argv[2]), v.rgb[1] = Arg(argv[3]), v.rgb[2] = Arg(argv[4]);
    } else if (!strcmp(op, "intensity") && argc > 2) {
        v.intensity = Arg(argv[2]);
    } else if (!strcmp(op, "lens") && argc > 2) {
        v.lens = Arg(argv[2]);
    } else if (!strcmp(op, "radius") && argc > 2) {
        v.radius = Arg(argv[2]);
    } else if (!strcmp(op, "type") && argc > 2) {
        v.type = atoi(argv[2]);
        ok = v.type >= 0 && v.type < kTypes;
    } else {
        ok = 0;
    }
    if (!ok) {
        PlatConsolePrint("sun: [show|none|on|yaw D|pitch D|dir YAW PITCH|here|colour R G B|intensity X|lens X|"
                         "radius X|type 0-3|reset|line|look [YAW PITCH [FOV]]|look off]");
        return;
    }
    s.sun = v;
    s.source = kSourceConsole;
    Show();
}
