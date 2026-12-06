// pc/net/smooth.cpp: online smoothing (DESIGN.md §4.5, round N1D; notes/online/PLAYTEST.md). Host build only.
//
// A rollback corrects the riders' simulated poses at once. Drawn as simulated, a remote rider would jump to where the
// corrected inputs put it. Instead each rider is drawn where it was drawn before the rollback: its new pose plus an
// offset (the old drawn pose minus the new simulated one, a translation and a rotation about the rider's position),
// and the offset shrinks linearly to zero over SSX3_NET_SMOOTH ms (default 120; 0 turns smoothing off), or longer
// for a large one: each tick's step stays under SSX3_NET_SMOOTH_RATE units (default 20) up to twice that time. A new
// correction during the decay composes with what is left, and the decay starts over.
//
// Your own rider: its inputs are never mispredicted, but a contact can still move it. Corrections up to
// SSX3_NET_SMOOTH_SNAP units (default 300; riders move about 35 per tick) are smoothed the same way; a larger one, or
// a knock-down that did or did not happen (the motion state goes into or out of MS_Wipeout), is applied at once. The
// camera follows the drawn rider: the local view moves with the local rider's offset. Any rider's correction above
// SSX3_NET_SMOOTH_TELEPORT units (default 2000: a reset) is applied at once too.
//
// Presentation only: the offsets reach the picture through host/gfx's draw transform (GfxSetDrawXform: the rider's
// skinning palette, the camera matrix), never the game's state, so the simulation, the hashes and the rollback set are
// untouched. Offline nothing runs: the transform is installed by the first online rollback.
//
// SSX3_NET_SMOOTH_LOG=file: one line per rendered race tick and rider, "D tick rider sim_x sim_y sim_z draw_x draw_y
// draw_z offset_len offset_deg frame" (frame: the graphics frame count, as frame dumps number them), and one per
// correction, "C tick rider len deg snapped dx dy dz" (d: old - new).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "camera/camera.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/ps2graphicsman.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as race.cpp)
extern "C" double atof(const char* s);
extern "C" int atexit(void (*fn)(void));
// (no <math.h> either: the builtins below)

#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/hostlog.h"
#include "race.h"
#include "smooth.h"
#include "spectate.h"

namespace {

const int kRiders = 6;              // cAI::Riders
const float kTickMs = 16.6833f;     // the NTSC field: one AI tick

/** A rider's simulated root: its position and the rows (side, front, up) of its matrix. */
struct sRoot {
    float p[3];
    float r[3][3];
    int motion;
    int valid;
};

/** A rider's visual offset: v' = (v - c) O + c + d (row vectors), decaying linearly over @c total ticks. */
struct sOffset {
    float d[3];                     ///< the translation at the last correction
    float axis[3];                  ///< the rotation's axis at the last correction (row-vector matrices)
    float angle;                    ///< ... and its angle, radians
    int left;                       ///< ticks of decay left (0: no offset)
    int span;                       ///< the decay's length, ticks
    int fresh;                      ///< corrected since the last picture: its decay starts at the next one
};

struct sState {
    int init;
    int ticks;                      ///< SSX3_NET_SMOOTH in ticks (0: off)
    float snap, teleport;
    float rate;                     ///< SSX3_NET_SMOOTH_RATE: the decay's step at most this, units per tick
    int installed;
    int lastTick;                   ///< the race tick of the last rendered picture's step
    sRoot pre[kRiders];
    sOffset off[kRiders];
    FILE* log;
    unsigned int corrections, snaps, bodies, views;   ///< counts for the summary at exit
} s;

/** The summary at exit: corrections, snaps, and the transformed draws (bodies, local views). */
void Summary()
{
    HostLog("smooth", "%u corrections (%u applied at once); drawn with an offset: %u rider bodies, %u local views",
            s.corrections, s.snaps, s.bodies, s.views);
}

/** Reads the settings (SSX3_NET_SMOOTH*) once, at the first online rollback. */
void Init()
{
    if (s.init)
        return;
    s.init = 1;
    const char* e = getenv("SSX3_NET_SMOOTH");
    float ms = e ? (float)atof(e) : 120.0f;
    s.ticks = ms > 0.0f ? (int)(ms / kTickMs + 0.5f) : 0;
    if (ms > 0.0f && s.ticks < 1)
        s.ticks = 1;
    e = getenv("SSX3_NET_SMOOTH_SNAP");
    s.snap = e ? (float)atof(e) : 300.0f;
    e = getenv("SSX3_NET_SMOOTH_RATE");
    s.rate = e ? (float)atof(e) : 20.0f;
    e = getenv("SSX3_NET_SMOOTH_TELEPORT");
    s.teleport = e ? (float)atof(e) : 2000.0f;
    s.lastTick = -1;
    atexit(Summary);
    e = getenv("SSX3_NET_SMOOTH_LOG");
    if (e && *e)
        s.log = fopen(e, "w");
    HostLog("smooth", "online smoothing: %d ticks (%.0f ms; up to twice that at %.0f units per tick), local snap %.0f,"
            " teleport %.0f", s.ticks, ms, s.rate, s.snap, s.teleport);
}

/** The game's riders (cAI::Riders), or 0 outside a game. */
cRider** Riders()
{
    cGame* g = SSXApp ? SSXApp->Game : 0;
    return g && g->AI ? g->AI->Riders : 0;
}

/** This machine's rider: its human slot's (PcRaceLocalSlot). */
int IsLocal(const cRider* r)
{
    cGame* g = SSXApp->Game;
    int slot = PcRaceLocalSlot();
    return slot >= 0 && slot < cAI::kMaxPlayers && r == g->AI->Players[slot];
}

/** Rider @p r's simulated root into @p o (invalid for no rider). */
void ReadRoot(cRider* r, sRoot* o)
{
    o->valid = r != 0;
    if (!r)
        return;
    o->p[0] = r->mPosition.x, o->p[1] = r->mPosition.y, o->p[2] = r->mPosition.z;
    for (int i = 0; i < 3; i++) {
        const t4Vector& row = r->mMatrix.row[i];
        o->r[i][0] = row.x, o->r[i][1] = row.y, o->r[i][2] = row.z;
    }
    o->motion = r->getMotionState();
}

/** c = a b (3 x 3). */
void Mul3(const float a[3][3], const float b[3][3], float c[3][3])
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            c[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
}

/** The rotation by @p angle about the unit @p axis, in the convention ToAxisAngle reads (Rodrigues). */
void FromAxisAngle(const float axis[3], float angle, float m[3][3])
{
    float c = __builtin_cosf(angle), sn = __builtin_sinf(angle), t = 1.0f - c;
    float x = axis[0], y = axis[1], z = axis[2];
    m[0][0] = t * x * x + c, m[0][1] = t * x * y - sn * z, m[0][2] = t * x * z + sn * y;
    m[1][0] = t * x * y + sn * z, m[1][1] = t * y * y + c, m[1][2] = t * y * z - sn * x;
    m[2][0] = t * x * z - sn * y, m[2][1] = t * y * z + sn * x, m[2][2] = t * z * z + c;
}

/** The axis and angle (0 .. pi) of rotation @p m, through its quaternion (the largest component first). */
void ToAxisAngle(const float m[3][3], float axis[3], float* angle)
{
    float q[4];                     // x, y, z, w
    float tr = m[0][0] + m[1][1] + m[2][2];
    if (tr > 0.0f) {
        float k = 0.5f / __builtin_sqrtf(tr + 1.0f);
        q[3] = 0.25f / k, q[0] = (m[2][1] - m[1][2]) * k, q[1] = (m[0][2] - m[2][0]) * k,
        q[2] = (m[1][0] - m[0][1]) * k;
    } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
        float k = 2.0f * __builtin_sqrtf(1.0f + m[0][0] - m[1][1] - m[2][2]);
        q[3] = (m[2][1] - m[1][2]) / k, q[0] = 0.25f * k, q[1] = (m[0][1] + m[1][0]) / k,
        q[2] = (m[0][2] + m[2][0]) / k;
    } else if (m[1][1] > m[2][2]) {
        float k = 2.0f * __builtin_sqrtf(1.0f + m[1][1] - m[0][0] - m[2][2]);
        q[3] = (m[0][2] - m[2][0]) / k, q[0] = (m[0][1] + m[1][0]) / k, q[1] = 0.25f * k,
        q[2] = (m[1][2] + m[2][1]) / k;
    } else {
        float k = 2.0f * __builtin_sqrtf(1.0f + m[2][2] - m[0][0] - m[1][1]);
        q[3] = (m[1][0] - m[0][1]) / k, q[0] = (m[0][2] + m[2][0]) / k, q[1] = (m[1][2] + m[2][1]) / k,
        q[2] = 0.25f * k;
    }
    if (q[3] < 0.0f)
        for (int i = 0; i < 4; i++)
            q[i] = -q[i];
    float sn = __builtin_sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
    if (sn < 1e-7f) {
        axis[0] = 1.0f, axis[1] = axis[2] = 0.0f, *angle = 0.0f;
        return;
    }
    for (int i = 0; i < 3; i++)
        axis[i] = q[i] / sn;
    *angle = 2.0f * __builtin_atan2f(sn, q[3]);
}

/** The fraction of offset @p o still drawn. */
float Fraction(const sOffset& o)
{
    return o.left > 0 && o.span > 0 ? (float)o.left / (float)o.span : 0.0f;
}

/** The offset @p o as drawn now: its translation and rotation (row vectors). */
void Current(const sOffset& o, float d[3], float rot[3][3])
{
    float f = Fraction(o);
    for (int i = 0; i < 3; i++)
        d[i] = o.d[i] * f;
    FromAxisAngle(o.axis, o.angle * f, rot);
}

/** One rendered race tick: the offsets decay (by the ticks since the last picture) and the log line. */
void Step()
{
    int tick = PcRaceTick();
    if (tick == s.lastTick)
        return;
    int n = tick - s.lastTick;
    if (s.lastTick < 0 || tick < s.lastTick) {  // a new race
        n = 1;
        memset(s.off, 0, sizeof s.off);
    }
    s.lastTick = tick;
    for (int i = 0; i < kRiders; i++) {
        sOffset& o = s.off[i];
        int k = o.fresh ? 1 : n;    // a rollback can cost a picture or two: the decay starts at the first one shown
        o.fresh = 0;
        o.left = o.left > k ? o.left - k : 0;
    }
    cRider** riders = Riders();
    if (!s.log || !riders)
        return;
    for (int i = 0; i < kRiders; i++) {
        cRider* r = riders[i];
        if (!r)
            continue;
        float d[3], rot[3][3];
        Current(s.off[i], d, rot);
        const t4Vector& p = r->mPosition;
        fprintf(s.log, "D %d %d %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %d\n", tick, i, p.x, p.y, p.z, p.x + d[0],
                p.y + d[1], p.z + d[2], __builtin_sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]),
                s.off[i].angle * Fraction(s.off[i]) * 57.29578f, GrMan->getCurrentFrameCount());
    }
}

/**
 * The draw transform (host/gfx GfxSetDrawXform): a rider's body, rotated about its position and moved by its
 * offset; the local view, moved with the local rider's offset.
 */
int DrawXform(int kind, const void* key, t4Matrix* m)
{
    cRider** riders = Riders();
    if (!riders || s.ticks <= 0 || !PcRaceActive() || PcRaceFinished() || PcRaceTick() < 0)
        return 0;
    if (kind == kGfxXformView) {
        cGame* g = SSXApp->Game;
        cCamera* cam = g->ViewMan ? g->ViewMan->PlayerCamera[0] : 0;
        if (!cam || key != (const void*)&cam->CamMat)
            return 0;
        Step();                     // once per picture: the local view is loaded before the riders are drawn
        const int watched = PcNetSpectateWatched();     // round N3H: the view follows the watched rider
        for (int i = 0; i < kRiders; i++) {
            const bool viewed = watched >= 0 ? i == watched : riders[i] && IsLocal(riders[i]);
            if (!riders[i] || !viewed || s.off[i].left <= 0)
                continue;
            float d[3], rot[3][3];
            Current(s.off[i], d, rot);
            memset(m, 0, sizeof *m);
            m->row[0].x = m->row[1].y = m->row[2].z = m->row[3].w = 1.0f;
            m->row[3].x = -d[0], m->row[3].y = -d[1], m->row[3].z = -d[2];
            s.views++;
            return 1;
        }
        return 0;
    }
    for (int i = 0; i < kRiders; i++) {
        cRider* r = riders[i];
        if (!r || key != (const void*)&r->mPosition)
            continue;
        Step();                     // (when the local view's camera is not the one drawn)
        if (s.off[i].left <= 0)
            return 0;
        float d[3], rot[3][3];
        Current(s.off[i], d, rot);
        const float c[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
        // v' = (v - c) O + c + d: rows 0-2 O, row 3 c + d - c O
        for (int j = 0; j < 3; j++) {
            t4Vector& row = m->row[j];
            row.x = rot[j][0], row.y = rot[j][1], row.z = rot[j][2], row.w = 0.0f;
        }
        float t[3];
        for (int k = 0; k < 3; k++)
            t[k] = c[k] + d[k] - (c[0] * rot[0][k] + c[1] * rot[1][k] + c[2] * rot[2][k]);
        m->row[3].x = t[0], m->row[3].y = t[1], m->row[3].z = t[2], m->row[3].w = 1.0f;
        s.bodies++;
        return 1;
    }
    return 0;
}

/**
 * A correction of rider @p i from @p pre to @p post at the same tick: the new offset keeps the drawn pose where it
 * was. O' = Rpost^T Rpre O (the drawn body unchanged), d' = cpre + d - cpost (the drawn root unchanged).
 */
void Correct(int i, const sRoot& pre, const sRoot& post, int local)
{
    sOffset& o = s.off[i];
    float d[3], rot[3][3];
    Current(o, d, rot);
    float moved = 0.0f;
    for (int k = 0; k < 3; k++) {
        float delta = pre.p[k] - post.p[k];
        moved += delta * delta;
        d[k] += delta;
    }
    moved = __builtin_sqrtf(moved);
    float postT[3][3], a[3][3], b[3][3];
    for (int j = 0; j < 3; j++)
        for (int k = 0; k < 3; k++)
            postT[j][k] = post.r[k][j];
    Mul3(postT, pre.r, a);
    Mul3(a, rot, b);
    float axis[3], angle;
    ToAxisAngle(b, axis, &angle);
    float len = __builtin_sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (moved == 0.0f && pre.motion == post.motion && memcmp(pre.r, post.r, sizeof pre.r) == 0)
        return;                     // not corrected
    int knock = (pre.motion == MS_Wipeout) != (post.motion == MS_Wipeout);
    int snapped = len > s.teleport || (local && (moved > s.snap || knock));
    s.corrections++;
    if (snapped) {
        s.snaps++;
        o.left = 0;
        o.angle = 0.0f;
    } else {
        memcpy(o.d, d, sizeof o.d);
        memcpy(o.axis, axis, sizeof o.axis);
        o.angle = angle;
        // SSX3_NET_SMOOTH ms, longer for a large offset (each tick's step at most s.rate), at most twice as long
        int span = s.rate > 0.0f ? (int)(len / s.rate + 0.999f) : 0;
        o.span = span < s.ticks ? s.ticks : span > 2 * s.ticks ? 2 * s.ticks : span;
        o.left = o.span;
        o.fresh = 1;
    }
    if (s.log)
        fprintf(s.log, "C %d %d %.2f %.2f %d %.2f %.2f %.2f\n", PcRaceTick(), i, moved, angle * 57.29578f, snapped,
                pre.p[0] - post.p[0], pre.p[1] - post.p[1], pre.p[2] - post.p[2]);
}

}  // namespace

/** See smooth.h. */
/**
 * Round N3H (pc/net/spectate.cpp's nametags): rider @p rider's drawn offset now (the translation part: where it is
 * drawn minus where it is simulated). @param d receives it (zeros without one) @return 1 when it has one
 */
extern "C" int PcSmoothDrawnOffset(int rider, float d[3])
{
    d[0] = d[1] = d[2] = 0.0f;
    if (rider < 0 || rider >= kRiders || s.ticks <= 0 || s.off[rider].left <= 0)
        return 0;
    float rot[3][3];
    Current(s.off[rider], d, rot);
    return 1;
}

extern "C" void PcSmoothRollback(struct cGame* game, int phase)
{
    (void)game;
    Init();
    if (s.ticks <= 0)
        return;
    cRider** riders = Riders();
    if (!riders)
        return;
    if (phase == 0) {
        for (int i = 0; i < kRiders; i++)
            ReadRoot(riders[i], &s.pre[i]);
        return;
    }
    if (!s.installed) {
        s.installed = 1;
        GfxSetDrawXform(DrawXform);
    }
    for (int i = 0; i < kRiders; i++) {
        sRoot post;
        ReadRoot(riders[i], &post);
        if (post.valid && s.pre[i].valid)
            Correct(i, s.pre[i], post, IsLocal(riders[i]));
    }
}
