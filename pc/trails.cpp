// pc/trails.cpp: the coloured trails behind the board (round ACTRAIL; trails.h; docs/port/RENDERER3D.md "Trails in
// colour"). Host build only. Drawing only.
//
// - The game's ribbon is added light (Cs x As + Cd), width 15, upright on the board: on snow a colour added to white
//   stays white, and from behind it is seen edge on. So a trail is drawn in the ribbon's place, from the same rows
//   (cAirStreamerFX's ring, hook air_trail), but as paint: blended by alpha, in lanes across its width with a deep
//   colour at the sides (it reads on snow and in the sky) round a bright middle (it reads at night), turned to the
//   camera, no thinner far away. Since 0.10.8 thin and half see-through (kPaint, kThin): at full strength, as it first
//   was, it drew the eye from the ride (the game's own ribbon is at most 0.3). The rows are
//   doubled along a curve. While the trick boost runs the game's own wide purple ribbon is drawn: it says something
//   about the ride.
// - Who has which: a rider's name with its trail, heard in the hub's rows of riders (pc/hub/hubhttp.cpp). A race slot's
//   is its name's in the race's descriptor, so it is the same in every kind of event, after a rejoin, and in a replay
//   (whose names come from the hub with it). The newest race's are kept in the save folder (pc/trails.txt), for a game
//   started again during it: the hub's hand-off back into a race names no riders.
// - The setting trail_effects (Graphics Options): 0 draws everyone's as the white ribbon; classic = 1 too.
// - SSX3_TRAILS=ID[,ID...] (a development build's test switch): the trails of slots 0, 1, ... whoever rides there.
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/2drender.h"
#include "render/graphicsman.h"

#include "../host/gfx/gfxdraw.h"
#include "../host/gfx/uipass.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/savefs.h"
#include "classic.h"
#include "net/race.h"
#include "trails.h"
#include "ui/ui.h"

extern "C" char* getenv(const char* name);      // not <stdlib.h>: its ulong clashes with common.h's
extern "C" float sinf(float x);
extern "C" float sqrtf(float x);
extern "C" float powf(float x, float y);
extern "C" float floorf(float x);

extern cGraphicsMan* sTrailGrMan __asm__("GrMan");

namespace {

const struct {
    const char* id;
    const char* name;
} kTrailNames[kPcTrails] = {
    {"", ""},
    {"powder", "Powder"},
    {"ember", "Ember"},
    {"red-line", "Red Line"},
    {"ultraviolet", "Ultraviolet"},
    {"northern-lights", "Northern Lights"},
    {"platinum", "Platinum"},
    {"gold", "Gold"},
    {"prism", "Prism"},
};

// ---- how each looks ----

enum { kMaxLanes = 8 };

/** A line along the trail: where it is across it (units from the ribbon's own line; + is away from the other ribbon),
 *  its colour and its opacity. The trail is painted between neighbouring lines. */
struct Lane {
    float at;
    float rgb[3];
    float a;
};

float Clamp(float x, float lo, float hi)
{
    return x < lo ? lo : x > hi ? hi : x;
}

/** A wave, 0 .. 1, one period per unit of @p x; @p sharp above 1 narrows its crest. */
float Band(float x, float sharp)
{
    return powf(0.5f + 0.5f * sinf(x * 6.2831853f), sharp);
}

void Set(Lane* l, float at, float r, float g, float b, float a)
{
    l->at = at, l->rgb[0] = r / 255.0f, l->rgb[1] = g / 255.0f, l->rgb[2] = b / 255.0f, l->a = a;
}

void Mix(Lane* l, float r, float g, float b, float t)
{
    const float to[3] = {r / 255.0f, g / 255.0f, b / 255.0f};
    for (int k = 0; k < 3; k++)
        l->rgb[k] += (to[k] - l->rgb[k]) * t;
}

/** Hue @p h (a turn is 1) at full saturation, toward white by @p white. */
void Hue(Lane* l, float h, float value, float white)
{
    h = (h - floorf(h)) * 6.0f;
    const float f[3] = {Clamp(h < 3.0f ? 2.0f - h : h - 4.0f, 0.0f, 1.0f), Clamp(h < 2.0f ? h : 4.0f - h, 0.0f, 1.0f),
                        Clamp(h < 4.0f ? h - 2.0f : 6.0f - h, 0.0f, 1.0f)};
    for (int k = 0; k < 3; k++)
        l->rgb[k] = (f[k] + (1.0f - f[k]) * white) * value;
}

/** The plain shape: soft sides, a deep colour, a bright middle. */
int Ribbon(Lane* l, float half, const float deep[3], const float bright[3], float core)
{
    Set(&l[0], -half - 4.0f, deep[0], deep[1], deep[2], 0.0f);
    Set(&l[1], -half, deep[0], deep[1], deep[2], 0.92f);
    Set(&l[2], -core, bright[0], bright[1], bright[2], 0.97f);
    Set(&l[3], core, bright[0], bright[1], bright[2], 0.97f);
    Set(&l[4], half, deep[0], deep[1], deep[2], 0.92f);
    Set(&l[5], half + 4.0f, deep[0], deep[1], deep[2], 0.0f);
    return 6;
}

/**
 * Trail @p trail's lines at one place.
 * @param age  0 at the board .. 1 at the trail's end
 * @param d    the way along it from the board, in metres
 * @param t    the time in seconds
 * @return the lines (the same count all along a trail)
 */
int Lanes(int trail, float age, float d, float t, Lane l[kMaxLanes])
{
    switch (trail) {
    case kPcTrailPowder: {
        static const float kDeep[3] = {62, 150, 236}, kBright[3] = {158, 218, 255};
        return Ribbon(l, 8.0f, kDeep, kBright, 4.0f);
    }
    case kPcTrailEmber: {
        // hot at the board, cooling to charcoal
        float deep[3] = {255, 84, 0}, bright[3] = {255, 226, 120};
        const int n = Ribbon(l, 7.5f + 1.0f * Band(d / 4.6f - t * 1.5f, 1.0f), deep, bright, 2.5f);
        for (int i = 0; i < n; i++) {
            const bool side = i < 2 || i > 3;
            if (side)
                Mix(&l[i], 70, 14, 10, Clamp(age * 1.25f, 0.0f, 1.0f));
            else
                Mix(&l[i], 255, 92, 0, Clamp(age * 2.2f, 0.0f, 1.0f)), Mix(&l[i], 150, 24, 8,
                                                                         Clamp(age * 2.0f - 0.9f, 0.0f, 1.0f));
        }
        return n;
    }
    case kPcTrailRedLine:
        // two hard red lines on black
        Set(&l[0], -11.0f, 226, 0, 22, 0.0f);
        Set(&l[1], -9.5f, 226, 0, 22, 1.0f);
        Set(&l[2], -4.5f, 226, 0, 22, 1.0f);
        Set(&l[3], -3.0f, 26, 0, 6, 0.95f);
        Set(&l[4], 3.0f, 26, 0, 6, 0.95f);
        Set(&l[5], 4.5f, 226, 0, 22, 1.0f);
        Set(&l[6], 9.5f, 226, 0, 22, 1.0f);
        Set(&l[7], 11.0f, 226, 0, 22, 0.0f);
        return 8;
    case kPcTrailUltraviolet: {
        static const float kDeep[3] = {74, 0, 196}, kBright[3] = {226, 120, 255};
        return Ribbon(l, 8.5f, kDeep, kBright, 2.0f);
    }
    case kPcTrailNorthernLights: {
        // a green line with a curtain on its outer side, in rays that wander, green to violet
        const float ray = 0.5f + 0.5f * Band(d / 6.2f + 0.35f * sinf(t * 0.7f + d * 0.25f), 1.5f);
        const float tall = (14.0f + 8.0f * Band(d / 9.0f - t * 0.3f, 1.0f)) * Clamp(0.1f + d / 2.5f, 0.0f, 1.0f);
        Set(&l[0], -9.0f, 0, 150, 90, 0.0f);
        Set(&l[1], -6.0f, 0, 168, 96, 0.92f);
        Set(&l[2], 0.0f, 190, 255, 205, 0.97f);
        Set(&l[3], 6.0f, 22, 220, 120, 0.92f);
        Set(&l[4], 6.0f + tall * 0.40f, 0, 190, 170, 0.35f + 0.45f * ray);
        Set(&l[5], 6.0f + tall * 0.75f, 96, 60, 220, 0.55f * ray);
        Set(&l[6], 6.0f + tall * 1.15f, 150, 30, 200, 0.0f);
        return 7;
    }
    case kPcTrailPlatinum: {
        // polished metal: dark steel sides, bands of light running back
        static const float kDeep[3] = {46, 58, 80}, kBright[3] = {196, 204, 216};
        const int n = Ribbon(l, 8.5f, kDeep, kBright, 3.0f);
        const float glint = Band(d / 14.0f - t * 0.6f, 9.0f), shade = Band(d / 7.0f - t * 0.6f + 0.3f, 2.0f);
        for (int i = 0; i < n; i++) {
            Mix(&l[i], 84, 96, 116, (i == 2 || i == 3) ? 0.75f * shade : 0.0f);
            Mix(&l[i], 255, 255, 255, (i == 2 || i == 3) ? glint : 0.25f * glint);
        }
        return n;
    }
    case kPcTrailGold: {
        // warm gold, a slow shine
        static const float kDeep[3] = {150, 76, 0}, kBright[3] = {255, 190, 0};
        const int n = Ribbon(l, 8.5f, kDeep, kBright, 3.5f);
        const float on = Band(d / 14.0f - t * 0.5f, 8.0f);
        for (int i = 0; i < n; i++)
            Mix(&l[i], 255, 246, 190, (i == 2 || i == 3) ? 0.75f * on : 0.15f * on);
        return n;
    }
    case kPcTrailPrism: {
        const float h = d / 16.0f - t * 0.2f;
        static const float kAny[3] = {0, 0, 0};
        const int n = Ribbon(l, 9.0f, kAny, kAny, 2.0f);
        for (int i = 0; i < n; i++) {
            const bool side = i < 2 || i > 3;
            Hue(&l[i], h + (i < 3 ? 0.0f : 0.06f), side ? 0.92f : 1.0f, side ? 0.0f : 0.55f);
        }
        return n;
    }
    default:
        return 0;
    }
}

// ---- who has which ----

enum { kNameMax = 12 + 1, kHeardMax = 96 };     ///< a descriptor's names have 12 characters

struct Heard {
    char name[kNameMax];
    signed char trail;
    unsigned int at;            ///< the order of hearing (the oldest goes)
};

pthread_mutex_t gMu = PTHREAD_MUTEX_INITIALIZER;
Heard gHeard[kHeardMax];
unsigned int gHeardAt;

/** The entry of @p name (gMu held), or null. */
Heard* Find(const char* name)
{
    for (int i = 0; i < kHeardMax; i++)
        if (gHeard[i].at && !strncmp(gHeard[i].name, name, kNameMax - 1))
            return &gHeard[i];
    return 0;
}

void Hear(const char* name, int trail)
{
    pthread_mutex_lock(&gMu);
    Heard* h = Find(name);
    if (!h) {
        h = &gHeard[0];
        for (int i = 1; i < kHeardMax; i++)
            if (gHeard[i].at < h->at)
                h = &gHeard[i];
        snprintf(h->name, sizeof h->name, "%s", name);
    }
    h->trail = (signed char)trail;
    h->at = ++gHeardAt;
    pthread_mutex_unlock(&gMu);
}

/** @p name's trail, -1 when it was never heard of. */
int Known(const char* name)
{
    pthread_mutex_lock(&gMu);
    const Heard* h = Find(name);
    const int trail = h ? h->trail : -1;
    pthread_mutex_unlock(&gMu);
    return trail;
}

struct Slots {
    int race;                   ///< PcRaceNumber of `trail` (-1: none)
    int trail[kPcRaceSlots];
    bool saved;
    int read;                   ///< the frame the names were last looked up at
    int frame;                  ///< the frame they were last worked out at
    bool on;                    ///< the setting, that frame
} gSlots = {-1, {0}, false, 0, -1, false};

bool FilePath(char* out, int size)
{
    char dir[kSaveFsPathMax];
    snprintf(dir, sizeof dir, "%s" SAVEFS_SEP "pc", SaveFsRoot());
    if (SaveFsMkdirs(dir) != 0)
        return false;
    snprintf(out, size, "%s" SAVEFS_SEP "trails.txt", dir);
    return true;
}

/** The newest race's riders, "id name" a line ("-": none), for a game started again during it. */
void Save(const char names[][kNameMax], const int* trails, int n)
{
    char path[kSaveFsPathMax];
    FILE* f = FilePath(path, sizeof path) ? fopen(path, "wb") : 0;
    if (!f)
        return;
    for (int i = 0; i < n; i++)
        if (names[i][0])
            fprintf(f, "%s %s\n", trails[i] ? kTrailNames[trails[i]].id : "-", names[i]);
    fclose(f);
}

/** ... read once a process: what the hub has said since it started wins. */
void Load()
{
    static bool done;
    if (done)
        return;
    done = true;
    char path[kSaveFsPathMax], line[80];
    FILE* f = FilePath(path, sizeof path) ? fopen(path, "rb") : 0;
    while (f && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char* name = strchr(line, ' ');
        if (!name || !name[1])
            continue;
        *name++ = 0;
        if (Known(name) < 0)
            Hear(name, PcTrailOf(line));
    }
    if (f)
        fclose(f);
}

/** SSX3_TRAILS: slot @p slot's trail, -1 without the switch. */
int TestTrail(int slot)
{
    static int on = -1, trail[kPcRaceSlots];
    if (on < 0) {
        const char* p = getenv("SSX3_TRAILS");
        on = p && *p;
#ifdef SSX3_RELEASE_BUILD
        if (on)
            HostLog("trails", "SSX3_TRAILS: ignored (a release build; the test switch is a development build's)");
        on = 0;
#endif
        for (int i = 0; on && i < kPcRaceSlots && *p; i++) {
            char id[24];
            const int n = (int)strcspn(p, ",");
            snprintf(id, sizeof id, "%.*s", n, p);
            trail[i] = PcTrailOf(id);
            p += n + (p[n] == ',');
        }
    }
    return on ? trail[slot] : -1;
}

/** The slots' trails and the setting, once a frame. */
void Update(int frame)
{
    if (frame == gSlots.frame)
        return;
    gSlots.frame = frame;
    gSlots.on = strcmp(PcSettingOr("trail_effects", "0"), "0") != 0;
    const int race = PcRaceActive() ? PcRaceNumber() : -1;
    if (race == gSlots.race && frame >= gSlots.read && frame < gSlots.read + 16)
        return;                         // (again every 16 frames: a name heard late, a look changed between heats)
    gSlots.read = frame;
    const bool news = race != gSlots.race;
    if (news)
        gSlots.saved = false;
    gSlots.race = race;
    char names[kPcRaceSlots][kNameMax];
    int was[kPcRaceSlots];
    memcpy(was, gSlots.trail, sizeof was);
    for (int s = 0; s < kPcRaceSlots; s++) {
        names[s][0] = 0;
        gSlots.trail[s] = kPcTrailNone;
        if (race < 0 || !PcRaceSlotName(s, names[s], sizeof names[s]) || !names[s][0])
            continue;
        Load();
        const int t = Known(names[s]);
        gSlots.trail[s] = t > 0 ? t : kPcTrailNone;
    }
    int any = 0;
    for (int s = 0; s < kPcRaceSlots; s++)
        any |= names[s][0];
    if (any && (!gSlots.saved || memcmp(was, gSlots.trail, sizeof was))) {
        gSlots.saved = true;
        Save(names, gSlots.trail, kPcRaceSlots);
        HostLog("trails", "race %d: slots %s, %s, %s, %s, %s, %s", race, PcTrailId(gSlots.trail[0]),
                PcTrailId(gSlots.trail[1]), PcTrailId(gSlots.trail[2]), PcTrailId(gSlots.trail[3]),
                PcTrailId(gSlots.trail[4]), PcTrailId(gSlots.trail[5]));
    }
}

/** The slot of human @p rider, -1 for a computer's. */
int SlotOf(const cRider* rider)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    for (int k = 0; ai && k < kPcRaceSlots; k++) {
        const cRider* p = ai->Players[k];
        if (p && p == rider)
            return k;
    }
    return -1;
}

// ---- the drawing ----

enum {
    kRowsMax = 26,                      ///< cAirStreamerFX's ring (25 rows)
    kFineMax = 2 * kRowsMax             ///< doubled (a strip of 104 vertices: under the pacer's 128)
};
const float kNearCm = 80.0f, kNearFullCm = 240.0f;      ///< toward the camera a trail fades out between these
const float kRiderUpCm = 90.0f, kRiderCm = 170.0f;      ///< the rider's middle over the board, and round it
const float kPaint = 0.5f;                              ///< the opacity of all trails
const float kThin = 0.5f;                               ///< their width, of what Lanes() says
const float kOverRider = 0.3f;                          ///< a trail between the camera and its rider: this much of it
const float kWideFromCm = 1100.0f;                      ///< farther than this it keeps its width on the screen ...
const float kWideMax = 2.5f;                            ///< ... up to this many times its own

struct Vec {
    float x, y, z;
};
Vec operator+(const Vec& a, const Vec& b) { Vec r = {a.x + b.x, a.y + b.y, a.z + b.z}; return r; }
Vec operator-(const Vec& a, const Vec& b) { Vec r = {a.x - b.x, a.y - b.y, a.z - b.z}; return r; }
Vec operator*(const Vec& a, float s) { Vec r = {a.x * s, a.y * s, a.z * s}; return r; }
float Dot(const Vec& a, const Vec& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float Length(const Vec& a) { return sqrtf(Dot(a, a)); }
Vec Cross(const Vec& a, const Vec& b)
{
    Vec r = {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    return r;
}
Vec Unit(const Vec& a)
{
    const float n = Length(a);
    return n > 1e-4f ? a * (1.0f / n) : a;
}

/** The middle of the game's row @p i (its two vertices). */
Vec Middle(const tBxVertex* v, int i)
{
    const t4Vector &a = v[2 * i].p, &b = v[2 * i + 1].p;
    Vec r = {(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f};
    return r;
}

/** @p rows points doubled into @p out along a Catmull-Rom curve. @return the points */
int Fine(const Vec* p, int rows, Vec* out)
{
    int n = 0;
    for (int i = 0; i < rows; i++) {
        out[n++] = p[i];
        if (i + 1 == rows)
            break;
        const Vec &a = p[i ? i - 1 : 0], &d = p[i + 2 < rows ? i + 2 : rows - 1];
        out[n++] = (p[i] + p[i + 1]) * 0.5625f - (a + d) * 0.0625f;
    }
    return n;
}

/** One side's trail. @p c its rows, @p other the other side's, @p up the board's up. */
void DrawSide(int trail, const Vec* c, const Vec* other, const float* fade, int n, const Vec& eye, const Vec& up,
              float time, const unsigned char* keys)
{
    Vec across[kFineMax];
    float side = 0.0f;
    for (int i = 0; i < n; i++) {
        const Vec along = Unit(c[i + 1 < n ? i + 1 : i] - c[i ? i - 1 : 0]), view = Unit(eye - c[i]);
        Vec w = Cross(along, view);
        const float turn = Length(w);           // seen along its own line: the board's up instead
        if (turn < 0.3f)
            w = w + (up - view * Dot(up, view)) * (0.3f - turn);
        across[i] = Unit(w);
        if (i && Dot(across[i], across[i - 1]) < 0.0f)
            across[i] = across[i] * -1.0f;
        side += Dot(across[i], c[i] - other[i]);
    }
    for (int i = n - 2; i > 0; i--)             // (a kink turns over three rows, not in one)
        across[i] = Unit(across[i - 1] * 0.25f + across[i] * 0.5f + across[i + 1] * 0.25f);
    Lane lanes[kFineMax][kMaxLanes];
    int count = 0;
    float way = 0.0f;
    const Vec rider = (c[0] + other[0]) * 0.5f + up * kRiderUpCm, toRider = Unit(rider - eye);
    const float riderDist = Length(rider - eye);
    for (int i = 0; i < n; i++) {
        if (i)
            way += Length(c[i] - c[i - 1]) * 0.01f;
        const float dist = Length(eye - c[i]), age = sqrtf(Clamp(1.0f - fade[i], 0.0f, 1.0f));
        count = Lanes(trail, age, way, time, lanes[i]);
        float width = kThin * Clamp(dist / kWideFromCm, 1.0f, kWideMax) * (1.0f - 0.55f * age);
        width *= Clamp(dist / riderDist, 0.3f, 1.0f);       // (toward the camera no wider on the screen)
        if (side < 0.0f)
            width = -width;
        const float ahead = Dot(c[i] - eye, toRider);
        float over = 1.0f;
        if (ahead < riderDist)              // (nearer than the rider: does it cover it?)
            over = Clamp(Length(c[i] - eye - toRider * ahead) / (kRiderCm * Clamp(ahead / riderDist, 0.2f, 1.0f)),
                         kOverRider, 1.0f);
        over += (1.0f - over) * Clamp(1.0f - i / 6.0f, 0.0f, 1.0f);     // (at the board it is whole)
        const float gone = 1.0f - fade[i], near = Clamp((dist - kNearCm) / (kNearFullCm - kNearCm), 0.0f, 1.0f);
        const float shown = kPaint * over * near * (1.0f - gone) * (1.0f + 0.5f * gone);
        for (int k = 0; k < count; k++)
            lanes[i][k].at *= width, lanes[i][k].a *= shown;
    }
    tBxVertex strip[2 * kFineMax];
    for (int k = 0; k + 1 < count; k++) {
        for (int i = 0; i < n; i++)
            for (int e = 0; e < 2; e++) {
                const Lane& l = lanes[i][k + e];
                const Vec p = c[i] + across[i] * l.at;
                tBxVertex& v = strip[2 * i + e];
                v.u = v.v = v.pad = 0.0f, v.one = 1.0f;
                v.r = (unsigned int)(l.rgb[0] * 255.0f), v.g = (unsigned int)(l.rgb[1] * 255.0f);
                v.b = (unsigned int)(l.rgb[2] * 255.0f), v.a = (unsigned int)(l.a * 128.0f + 0.5f);
                v.p.x = p.x, v.p.y = p.y, v.p.z = p.z, v.p.w = 1.0f;
            }
        GfxStripKey(keys + k);                  // (the pacer pairs a lane with itself a tick before)
        sTrailGrMan->RenderTriStrip(2 * n, strip, 0);
    }
    GfxStripKey(0);
}

float TimeOf(int frame)
{
    return (float)(frame % (60 * 600)) / 59.94f;
}

} // namespace

int PcTrailOf(const char* id)
{
    for (int i = 1; id && i < kPcTrails; i++)
        if (!strcmp(id, kTrailNames[i].id))
            return i;
    return kPcTrailNone;
}

const char* PcTrailId(int trail)
{
    return trail > 0 && trail < kPcTrails ? kTrailNames[trail].id : "";
}

const char* PcTrailName(int trail)
{
    return trail > 0 && trail < kPcTrails ? kTrailNames[trail].name : "";
}

void PcTrailHeard(const char* name, const char* id)
{
    if (!name || !name[0])
        return;
    char cut[kNameMax];
    snprintf(cut, sizeof cut, "%s", name);
    Hear(cut, PcTrailOf(id));
}

int PcTrailOfRider(const char* name)
{
    const int t = name && name[0] ? Known(name) : -1;
    return t > 0 ? t : kPcTrailNone;
}

int PcTrailOfSlot(int slot)
{
    if (slot < 0 || slot >= kPcRaceSlots || !sTrailGrMan)
        return kPcTrailNone;
    Update(sTrailGrMan->getCurrentFrameCount());
    if (!gSlots.on)
        return kPcTrailNone;
    const int test = TestTrail(slot);
    return test >= 0 ? test : gSlots.trail[slot];
}

/**
 * air_trail (cAirStreamerFX::render, its two strips built, their draw state set): a human's trail in their place.
 * @param numVertices  each strip's vertices, two a row, the newest row first
 * @param boosted      the trick boost's ribbon: left to the game
 * @return 1 when it drew (the game's strips are skipped)
 */
extern "C" int PcHook_air_trail(struct cRider* rider, int numVertices, const struct tBxVertex* left,
                                const struct tBxVertex* right, int boosted)
{
    int rows = numVertices / 2;
    float e[3];
    if (boosted || rows < 2 || rows > kRowsMax || !sTrailGrMan)
        return 0;
    const int slot = SlotOf(rider);
    const int trail = slot < 0 ? kPcTrailNone : PcTrailOfSlot(slot);
    if (!trail || !GfxRibbonEye(e))
        return 0;
    Vec l[kRowsMax], r[kRowsMax], fl[kFineMax], fr[kFineMax];
    float fade[kFineMax];
    int kept = 0;
    for (int i = 0; i < rows; i++) {
        l[kept] = Middle(left, i), r[kept] = Middle(right, i);
        if (kept && Length(l[kept] - l[kept - 1]) < 1.0f)
            continue;                       // (every second tick the ring's newest row is there twice)
        fade[2 * kept] = Clamp((float)left[2 * i].a / 38.0f, 0.0f, 1.0f);   // the game's: alpha 0.3 at the board
        if (kept)
            fade[2 * kept - 1] = 0.5f * (fade[2 * kept - 2] + fade[2 * kept]);
        kept++;
    }
    rows = kept;
    if (rows < 2)
        return 1;
    const int n = Fine(l, rows, fl);
    Fine(r, rows, fr);
    const Vec eye = {e[0], e[1], e[2]};
    const Vec rise = {left[1].p.x - left[0].p.x, left[1].p.y - left[0].p.y, left[1].p.z - left[0].p.z}, up = Unit(rise);
    static const unsigned char kKeys[kPcRaceSlots][2][kMaxLanes] = {};      // (their addresses: a key a lane)
    const float time = TimeOf(sTrailGrMan->getCurrentFrameCount());
    sTrailGrMan->SetTexture(-1, 0);
    sTrailGrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    DrawSide(trail, fl, fr, fade, n, eye, up, time, kKeys[slot][0]);
    DrawSide(trail, fr, fl, fade, n, eye, up, time, kKeys[slot][1]);
    return 1;
}

/** Canvas place @p v on an edge between two pixels (@p px pixels a unit): boxes side by side then show no seam. */
static float Snap(float v, float px)
{
    return floorf(v * px + 0.5f) / px;
}

void PcTrailPreview(const PcUiRect& r, int trail, float alpha)
{
    Lane l[kMaxLanes], m[kMaxLanes];
    if (trail <= 0 || trail >= kPcTrails || r.w < 8.0f || r.h < 8.0f)
        return;
    const float time = (float)(PcUiNowMs() % 600000u) * 0.001f;
    int rect[4], backW, backH;
    const float px = GfxUiPictureRect(rect, &backW, &backH) && rect[3] > 0 ? (float)rect[3] / kGfxUiCanvasHeight : 1.0f;
    const int cols = (int)(r.w / 5.0f);
    const float step = r.w / (float)cols;
    const bool curtain = trail == kPcTrailNorthernLights;
    const float unit = r.h / (curtain ? 62.0f : 44.0f);     // canvas units a unit across
    for (int i = 0; i < cols; i++) {
        const float x = (i + 0.5f) / (float)cols, age = 1.0f - x;
        const int n = Lanes(trail, age, age * 22.0f, time, l);
        const float width = unit * (1.0f - 0.55f * age), fade = alpha * (1.0f - age * age);
        const float y = r.y + r.h * (curtain ? 0.76f : 0.5f) + r.h * 0.13f * sinf(x * 5.0f - time * 1.7f);
        for (int k = 0; k + 1 < n; k++) {
            m[0] = l[k], m[1] = l[k + 1];
            unsigned int c[2];
            for (int e = 0; e < 2; e++)
                c[e] = (unsigned int)(m[e].a * fade * 255.0f) << 24 | (unsigned int)(m[e].rgb[2] * 255.0f) << 16
                       | (unsigned int)(m[e].rgb[1] * 255.0f) << 8 | (unsigned int)(m[e].rgb[0] * 255.0f);
            // the lanes' + side is up
            const float x0 = Snap(r.x + i * step, px), x1 = Snap(r.x + (i + 1) * step, px);
            const float y0 = Snap(y - m[1].at * width, px), y1 = Snap(y - m[0].at * width, px);
            const PcUiRect b = {x0, y0, x1 - x0, y1 - y0};
            if (y1 <= y0)
                continue;
            PcUiBox(b, c[1], c[0], true, 0.0f, 0, 0.0f);
        }
    }
}

void PcTrailTestDraw(void)
{
#ifndef SSX3_RELEASE_BUILD
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_TRAIL_PREVIEW");
        on = e && *e && *e != '0' && PcUiAssetsLoad();
    }
    if (!on)
        return;
    PcUiBegin();
    for (int i = 1; i < kPcTrails; i++) {
        const PcUiRect r = {120.0f + ((i - 1) % 4) * 320.0f, 180.0f + ((i - 1) / 4) * 220.0f, 300.0f, 190.0f};
        PcUiPanel(r, 1.0f);
        const PcUiRect in = {r.x + 16.0f, r.y + 12.0f, r.w - 32.0f, 120.0f};
        PcTrailPreview(in, i, 1.0f);
        PcUiText(r.x + r.w * 0.5f, r.y + 144.0f, 30.0f, kPcUiInk, PcTrailName(i), kPcUiAlignCentre);
    }
    PcUiEnd();
#endif
}
