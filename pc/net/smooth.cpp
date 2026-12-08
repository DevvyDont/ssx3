// pc/net/smooth.cpp: online smoothing (DESIGN.md §4.5, rounds N1D and SM; notes/online/PLAYTEST.md). Host build only.
//
// A rollback corrects the riders' simulated poses at once. Drawn as simulated, a remote rider would jump to where the
// corrected inputs put it. Instead each rider is drawn where it was drawn before the rollback, and the difference
// (the offset) is brought back to zero over a short time. Round SM rebuilt it for inputs that change every few ticks
// (a carve spammed left / right, spin taps in the air: nearly every tick a correction):
//
// A. The root. The air's spin and flip are not in mPosition / mRotation / mMatrix (N1D's root): cRider::updateSkeleton
//    turns the skeleton's root pose by them (cSpinControl_applyFlipSpinAngle, about the hips), so a spin lives in the
//    bones, and mRotation takes it only at the landing (cSpinControl::loseFocus). A's root is therefore the hips
//    bone's pose (world, cAnimModel::SkelMatrices): the spin's pivot, turned by the spin, the flip and the lean. (Not
//    cRiderState::RiderRoot, the frame the bones are posed from: a landing in switch turns it by 180 degrees in one
//    tick while the bones turn by the landing's pose only.) The offset is a translation e and a rotation O about it,
//    v' = (v - c) O + c + e, kept as e and the rotation vector of O. Each correction composes into it so that the drawn
//    root does not move (O' = Rpost^T Rpre O, e' = cpre + e - cpost). Both decay as critically damped springs
//    (exact steps per race tick): the drawn root's position and velocity stay continuous through any number of
//    corrections, where N1D's linear decay restarted at each one (a kink in the velocity, 40+ a second under spam).
//    The corrected branch's own velocity differs from the predicted one's; SSX3_NET_SMOOTH_VEL picks how that jump is
//    absorbed into the offset's velocity: 2 (default) the translation by the riders' mVelocity in both branches (the
//    next tick's step, as the game integrates it) and the rotation by the corrected branch's first step after the
//    correction; 1 both by that first step; 0 none.
// B. The pose. The bones keep the pose they were drawn with too: each bone's offset in the root's frame (a position
//    and a rotation, the pre-correction pose minus the corrected one) decays the same way over SSX3_NET_SMOOTH_POSE
//    ms. A carve's lean and crouch, an air trick's body pose and the spin's animation blend instead of switching.
//
// SSX3_NET_SMOOTH=ms (default 120; 0 turns smoothing off): the time a correction's rotation takes to fall to a tenth
// (the spring's rate: (1 + w t) e^(-w t) = 0.1). SSX3_NET_SMOOTH_POS=ms (default 80): the same for the translation
// (round SM's measurements: shorter keeps the position nearer the truth with its smoothness near the truth's own, where
// a shorter rotation shook more). SSX3_NET_SMOOTH_POSE=ms (default 90; 0: no pose blending): the bones.
// SSX3_NET_SMOOTH_RATE=units (default 20): a large offset decays more slowly, so that its drawn speed stays near that
// many units per tick, down to half the rate (N1D's rule, at most twice as long).
//
// Your own rider: its inputs are never mispredicted, but a contact can still move it. Corrections up to
// SSX3_NET_SMOOTH_SNAP units (default 300; riders move about 35 per tick) are smoothed the same way; a larger one, or
// a knock-down that did or did not happen (the motion state goes into or out of MS_Wipeout), is applied at once. The
// camera follows the drawn rider: the local view moves with the offset at the local rider's position. Any rider's
// correction above SSX3_NET_SMOOTH_TELEPORT units (default 2000: a reset) is applied at once too.
//
// Presentation only: the offsets reach the picture through host/gfx's draw hooks, never the game's state, so the
// simulation, the hashes and the rollback set are untouched. GfxSetDrawXform: the rider's skinning palette, post-
// multiplied by A's rigid transform, and the camera matrix. GfxSetDrawPose: a copy of the bone matrices the palette is
// blended from (cAnimModel::render's), each times its bone's B transform. Offline nothing runs: the hooks are installed
// by the first online rollback (or by SSX3_NET_SMOOTH_TRACE, a test).
//
// SSX3_NET_SMOOTH_LOG=file: one line per rendered race tick and rider, "D tick rider sim_x sim_y sim_z draw_x draw_y
// draw_z offset_len offset_deg frame" (at mPosition; frame: the graphics frame count, as frame dumps number them), and
// one per correction, "C tick rider len deg snapped dx dy dz" (at mPosition; d: old - new).
// SSX3_NET_SMOOTH_TRACE=file (tests, tools/online/smooth_test.sh): binary records, one per rendered race tick and
// rider (sTraceHead: the root simulated and drawn, the spin control's state), followed for the riders in
// SSX3_NET_SMOOTH_TRACE_BONES (a bit mask, default 0x3F) by each bone's simulated and drawn pose (sTraceBone). It
// installs the hooks at start-up, offline too, so an offline run of the same race traces the truth.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "animation/animmodel.h"
#include "camera/camera.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/ps2graphicsman.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's (as race.cpp)
extern "C" double atof(const char* s);
extern "C" long strtol(const char* s, char** end, int base);
extern "C" int atexit(void (*fn)(void));
// (no <math.h> either: the builtins below)

#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/hostlog.h"
#include "race.h"
#include "smooth.h"
#include "spectate.h"

namespace {

const int kRiders = 6;              // cAI::Riders
const int kBones = 64;              // cAnimModel_render_skinMatrices: the palette's bones
const float kTickMs = 16.6833f;     // the NTSC field: one AI tick
const float kTenth = 3.88972f;      // (1 + x) e^(-x) = 0.1: a still spring's offset falls to a tenth at w t = x
const int kMaxStep = 8;             // ticks one picture's step covers at most (a stall: the rest is skipped)

// ---- quaternions (x, y, z, w), the column convention: v' = q v q*. A matrix's rows (the game's row vectors, v R)
// are the images of the local axes, so R = M^T for the column matrix M of q. ------------------------------------------

void QMul(const float a[4], const float b[4], float o[4])
{
    float r[4];
    r[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
    r[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
    r[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
    r[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    memcpy(o, r, sizeof r);
}

void QConj(const float a[4], float o[4])
{
    o[0] = -a[0], o[1] = -a[1], o[2] = -a[2], o[3] = a[3];
}

/** o = q v q* (v and o may be the same). */
void QRot(const float q[4], const float v[3], float o[3])
{
    float tx = 2.0f * (q[1] * v[2] - q[2] * v[1]);
    float ty = 2.0f * (q[2] * v[0] - q[0] * v[2]);
    float tz = 2.0f * (q[0] * v[1] - q[1] * v[0]);
    float r0 = v[0] + q[3] * tx + (q[1] * tz - q[2] * ty);
    float r1 = v[1] + q[3] * ty + (q[2] * tx - q[0] * tz);
    float r2 = v[2] + q[3] * tz + (q[0] * ty - q[1] * tx);
    o[0] = r0, o[1] = r1, o[2] = r2;
}

void QNorm(float q[4])
{
    float n = __builtin_sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    if (n < 1e-12f) {
        q[0] = q[1] = q[2] = 0.0f, q[3] = 1.0f;
        return;
    }
    for (int i = 0; i < 4; i++)
        q[i] /= n;
}

/** The quaternion of a rotation given by its rows (the game's row vectors). */
void QFromRows(const float r[3][3], float q[4])
{
    // M = R^T: m[i][j] = r[j][i]
    float m00 = r[0][0], m11 = r[1][1], m22 = r[2][2];
    float tr = m00 + m11 + m22;
    if (tr > 0.0f) {
        float k = 0.5f / __builtin_sqrtf(tr + 1.0f);
        q[3] = 0.25f / k, q[0] = (r[1][2] - r[2][1]) * k, q[1] = (r[2][0] - r[0][2]) * k,
        q[2] = (r[0][1] - r[1][0]) * k;
    } else if (m00 > m11 && m00 > m22) {
        float k = 2.0f * __builtin_sqrtf(1.0f + m00 - m11 - m22);
        q[3] = (r[1][2] - r[2][1]) / k, q[0] = 0.25f * k, q[1] = (r[1][0] + r[0][1]) / k,
        q[2] = (r[2][0] + r[0][2]) / k;
    } else if (m11 > m22) {
        float k = 2.0f * __builtin_sqrtf(1.0f + m11 - m00 - m22);
        q[3] = (r[2][0] - r[0][2]) / k, q[0] = (r[1][0] + r[0][1]) / k, q[1] = 0.25f * k,
        q[2] = (r[2][1] + r[1][2]) / k;
    } else {
        float k = 2.0f * __builtin_sqrtf(1.0f + m22 - m00 - m11);
        q[3] = (r[0][1] - r[1][0]) / k, q[0] = (r[2][0] + r[0][2]) / k, q[1] = (r[2][1] + r[1][2]) / k,
        q[2] = 0.25f * k;
    }
    QNorm(q);
}

/** The rows (row vectors) of the rotation @p q. */
void QToRows(const float q[4], float r[3][3])
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    // column matrix M; r[i][j] = M[j][i]
    r[0][0] = 1.0f - 2.0f * (y * y + z * z), r[1][0] = 2.0f * (x * y - w * z), r[2][0] = 2.0f * (x * z + w * y);
    r[0][1] = 2.0f * (x * y + w * z), r[1][1] = 1.0f - 2.0f * (x * x + z * z), r[2][1] = 2.0f * (y * z - w * x);
    r[0][2] = 2.0f * (x * z - w * y), r[1][2] = 2.0f * (y * z + w * x), r[2][2] = 1.0f - 2.0f * (x * x + y * y);
}

/** The rotation vector (axis times angle, |angle| <= pi) of @p q. */
void QLog(const float q[4], float v[3])
{
    float s = __builtin_sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
    float w = q[3], sign = 1.0f;
    if (w < 0.0f)
        w = -w, sign = -1.0f;
    float k = s < 1e-7f ? 2.0f : 2.0f * __builtin_atan2f(s, w) / s;
    for (int i = 0; i < 3; i++)
        v[i] = q[i] * k * sign;
}

/** The quaternion of rotation vector @p v. */
void QExp(const float v[3], float q[4])
{
    float a = __builtin_sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    float k = a < 1e-7f ? 0.5f : __builtin_sinf(0.5f * a) / a;
    q[0] = v[0] * k, q[1] = v[1] * k, q[2] = v[2] * k, q[3] = __builtin_cosf(0.5f * a);
}

float Len3(const float v[3])
{
    return __builtin_sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

/**
 * @p n critically damped steps of rate @p w (per tick) and length 1 tick for x, v (3 components each): the exact
 * solution, x(t) = (x0 + (v0 + w x0) t) e^(-w t).
 */
void Spring(float x[3], float v[3], float w, int n)
{
    float t = (float)n, e = __builtin_expf(-w * t);
    for (int i = 0; i < 3; i++) {
        float j = v[i] + w * x[i];
        x[i] = (x[i] + j * t) * e;
        v[i] = (v[i] - w * j * t) * e;
    }
}

// ---- the riders -----------------------------------------------------------------------------------------------------

/** A rider's simulated root (A) and bones (B), as read from the game. */
struct sRoot {
    float c[3];                     ///< the centre: the hips' bind point in RiderRoot's frame
    float q[4];                     ///< RiderRoot's rotation
    float pos[3];                   ///< mPosition
    float vel[3];                   ///< mVelocity, units per tick
    int motion;
    int valid;
    int nb;                         ///< bones (0: none read)
    float bp[kBones][3];            ///< each bone's position (cAnimModel::SkelMatrices row 3)
    float bq[kBones][4];            ///< ... and rotation
};

/** A rider's offset: A, the root's (world), and B, each bone's (in the root's frame), with their springs' speeds. */
struct sOffset {
    float e[3], ev[3];              ///< A: the translation at the centre, units; its speed, units per tick
    float r[3], rv[3];              ///< A: the rotation vector (world); its speed, radians per tick
    int bones;                      ///< B: bones with an offset (0: none)
    float bp[kBones][3], bpv[kBones][3];    ///< B: position offsets in the root's frame, and their speeds
    float br[kBones][3], brv[kBones][3];    ///< B: rotation vectors in the root's frame, and their speeds
    int active;                     ///< anything to draw (cleared once it has all decayed)
    // the corrected branch's first step (SSX3_NET_SMOOTH_VEL), taken at the first picture after a correction
    int pending;                    ///< a correction at tick @c from waits for it
    int from;
    float preV[3], preW[3];         ///< the predicted branch's velocity and angular velocity there, per tick
    float postC[3], postQ[4];       ///< the corrected root at that tick
    int preVOk, preWOk;
};

/** The root as last read at a picture or a correction (SSX3_NET_SMOOTH_VEL's predicted-branch velocity). */
struct sHist {
    int tick;                       ///< -1: none
    float c[3], q[4];
};

struct sState {
    int init;
    int ms;                         ///< SSX3_NET_SMOOTH (0: off)
    float w;                        ///< A's spring rate for the rotation, per tick
    float wPos;                     ///< ... and for the translation (SSX3_NET_SMOOTH_POS)
    float wPose;                    ///< B's spring rate, per tick (0: no pose blending)
    float snap, teleport;
    float rate;                     ///< SSX3_NET_SMOOTH_RATE: units per tick
    int vel;                        ///< SSX3_NET_SMOOTH_VEL
    int installed;
    int lastTick;                   ///< the race tick of the last rendered picture's step
    sRoot pre[kRiders];
    sOffset off[kRiders];
    sHist last[kRiders], prev[kRiders];
    FILE* log;
    FILE* trace;
    unsigned int traceBones;
    unsigned int corrections, snaps, bodies, poses, views;  ///< counts for the summary at exit
    t4Matrix pal[kBones];           ///< GfxSetDrawPose's copy of the bone matrices
} s;

/** The summary at exit: corrections, snaps, and the transformed draws. */
void Summary()
{
    HostLog("smooth", "%u corrections (%u applied at once); drawn with an offset: %u rider bodies (%u with their "
            "pose), %u local views", s.corrections, s.snaps, s.bodies, s.poses, s.views);
}

/** A spring's rate for an offset to fall to a tenth in @p ms (0: none). */
float RateOf(float ms)
{
    return ms > 0.0f ? kTenth / (ms / kTickMs) : 0.0f;
}

int DrawXform(int kind, const void* key, t4Matrix* m);
const t4Matrix* DrawPose(const void* key, const t4Matrix* mats);

/** Reads the settings (SSX3_NET_SMOOTH*) once, at the first online rollback (or the trace's start-up). */
void Init()
{
    if (s.init)
        return;
    s.init = 1;
    const char* e = getenv("SSX3_NET_SMOOTH");
    float ms = e ? (float)atof(e) : 120.0f;
    s.ms = ms > 0.0f ? (int)ms : 0;
    s.w = RateOf(ms);
    e = getenv("SSX3_NET_SMOOTH_POS");
    float posMs = e ? (float)atof(e) : 80.0f;
    s.wPos = posMs > 0.0f ? RateOf(posMs) : s.w;
    e = getenv("SSX3_NET_SMOOTH_POSE");
    float pose = e ? (float)atof(e) : 90.0f;
    s.wPose = s.ms ? RateOf(pose) : 0.0f;
    e = getenv("SSX3_NET_SMOOTH_SNAP");
    s.snap = e ? (float)atof(e) : 300.0f;
    e = getenv("SSX3_NET_SMOOTH_RATE");
    s.rate = e ? (float)atof(e) : 20.0f;
    e = getenv("SSX3_NET_SMOOTH_TELEPORT");
    s.teleport = e ? (float)atof(e) : 2000.0f;
    e = getenv("SSX3_NET_SMOOTH_VEL");
    s.vel = e ? (int)strtol(e, 0, 10) : 2;
    s.lastTick = -1;
    for (int i = 0; i < kRiders; i++)
        s.last[i].tick = s.prev[i].tick = -1;
    atexit(Summary);
    e = getenv("SSX3_NET_SMOOTH_LOG");
    if (e && *e)
        s.log = fopen(e, "w");
    e = getenv("SSX3_NET_SMOOTH_TRACE");
    if (e && *e) {
        s.trace = fopen(e, "wb");
        const char* b = getenv("SSX3_NET_SMOOTH_TRACE_BONES");
        s.traceBones = b && *b ? (unsigned int)strtol(b, 0, 0) : 0x3Fu;
    }
    HostLog("smooth", "online smoothing: %d ms (the translation %.0f ms, the pose %.0f ms; a large offset at %.0f "
            "units per tick), local snap %.0f, teleport %.0f, velocity %d", s.ms, posMs > 0.0f ? posMs : ms,
            s.wPose > 0.0f ? pose : 0.0f, s.rate, s.snap, s.teleport, s.vel);
}

/** Installs the draw hooks (host/gfx) once. */
void Install()
{
    if (s.installed)
        return;
    s.installed = 1;
    GfxSetDrawXform(DrawXform);
    if (s.wPose > 0.0f)
        GfxSetDrawPose(DrawPose);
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

/** Rider @p r's skeleton: its anim model with bones, or 0. */
cAnimModel* Model(cRider* r)
{
    cAnimModel* m = r ? r->mAnimModel : 0;
    return m && m->SkelMatrices && m->numBones > 0 ? m : 0;
}

/**
 * Rider @p r's root (A): the centre @p c and rotation @p q. The hips bone's pose (cAnimModel::SkelMatrices, world):
 * the spin's pivot, turned by the spin and the flip, and continuous as drawn. Not RiderRoot itself: a landing in
 * switch turns RiderRoot by 180 degrees in one tick while the bones (the picture) turn by the landing's pose only.
 * Without a skeleton: RiderRoot.
 */
void ReadFrame(cRider* r, float c[3], float q[4])
{
    float rows[3][3];
    cAnimModel* m = Model(r);
    const int hips = r->mBoneHips;
    const t4Matrix& f = m && hips >= 0 && hips < m->numBones ? m->SkelMatrices[hips] : r->RiderRoot;
    for (int i = 0; i < 3; i++)
        rows[i][0] = f.row[i].x, rows[i][1] = f.row[i].y, rows[i][2] = f.row[i].z;
    QFromRows(rows, q);
    c[0] = f.row[3].x, c[1] = f.row[3].y, c[2] = f.row[3].z;
}

/** Rider @p r's simulated root into @p o (invalid for no rider); its bones too when @p bones. */
void ReadRoot(cRider* r, sRoot* o, int bones)
{
    o->valid = r != 0;
    o->nb = 0;
    if (!r)
        return;
    ReadFrame(r, o->c, o->q);
    o->pos[0] = r->mPosition.x, o->pos[1] = r->mPosition.y, o->pos[2] = r->mPosition.z;
    const float k = kTickMs / 1000.0f;
    o->vel[0] = r->mVelocity.x * k, o->vel[1] = r->mVelocity.y * k, o->vel[2] = r->mVelocity.z * k;
    o->motion = r->getMotionState();
    cAnimModel* m = bones ? Model(r) : 0;
    if (!m)
        return;
    o->nb = m->numBones < kBones ? m->numBones : kBones;
    for (int b = 0; b < o->nb; b++) {
        const t4Matrix& sm = m->SkelMatrices[b];
        float rows[3][3];
        for (int i = 0; i < 3; i++)
            rows[i][0] = sm.row[i].x, rows[i][1] = sm.row[i].y, rows[i][2] = sm.row[i].z;
        QFromRows(rows, o->bq[b]);
        o->bp[b][0] = sm.row[3].x, o->bp[b][1] = sm.row[3].y, o->bp[b][2] = sm.row[3].z;
    }
}

/** Offset @p o's rotation as a quaternion. */
void OffsetQ(const sOffset& o, float q[4])
{
    QExp(o.r, q);
}

/** Where offset @p o draws point @p p of a rider whose centre is @p c: (p - c) O + c + e. */
void Apply(const sOffset& o, const float c[3], const float p[3], float out[3])
{
    float q[4], d[3] = {p[0] - c[0], p[1] - c[1], p[2] - c[2]};
    OffsetQ(o, q);
    QRot(q, d, d);
    for (int i = 0; i < 3; i++)
        out[i] = d[i] + c[i] + o.e[i];
}

/** Bone @p b's drawn rotation and translation (world: v' = W (v - s) + s + t, s the bone's simulated position). */
void BoneOffset(const sOffset& o, const float rootQ[4], int b, float W[4], float t[3])
{
    float d[4], inv[4];
    QExp(o.br[b], d);
    QMul(rootQ, d, W);
    QConj(rootQ, inv);
    QMul(W, inv, W);
    QRot(rootQ, o.bp[b], t);
}

/** Clears rider @p i's offset (a snap, a new race). */
void Clear(int i)
{
    memset(&s.off[i], 0, sizeof s.off[i]);
}

/**
 * Advances rider @p i's offset by @p n ticks (its springs; first the corrected branch's velocity, SSX3_NET_SMOOTH_VEL,
 * when its first step after a correction is known: @p now, read at tick @p tick).
 */
void Advance(int i, int n, const sRoot& now, int tick)
{
    sOffset& o = s.off[i];
    if (o.pending && now.valid && tick > o.from) {
        int k = tick - o.from;
        if (s.vel >= 1) {
            float postW[3], inv[4], dq[4];
            QConj(o.postQ, inv);
            QMul(now.q, inv, dq);
            QLog(dq, postW);
            for (int j = 0; j < 3 && o.preWOk; j++)
                o.rv[j] += o.preW[j] - postW[j] / (float)k;
        }
        if (s.vel == 1 && o.preVOk)
            for (int j = 0; j < 3; j++)
                o.ev[j] += o.preV[j] - (now.c[j] - o.postC[j]) / (float)k;
        o.pending = 0;
    }
    if (!o.active || n <= 0)
        return;
    // a large offset decays more slowly: its drawn speed near s.rate per tick (a still spring's peak speed is w x / e)
    float len = Len3(o.e), w = s.wPos;
    if (s.rate > 0.0f && len * w > 2.71828f * s.rate)
        w = 2.71828f * s.rate / len < 0.5f * s.wPos ? 0.5f * s.wPos : 2.71828f * s.rate / len;
    Spring(o.e, o.ev, w, n);
    Spring(o.r, o.rv, s.w, n);
    float size = Len3(o.e) + Len3(o.ev) + 100.0f * (Len3(o.r) + Len3(o.rv));
    if (o.bones) {
        float bsize = 0.0f;
        for (int b = 0; b < o.bones; b++) {
            Spring(o.bp[b], o.bpv[b], s.wPose, n);
            Spring(o.br[b], o.brv[b], s.wPose, n);
            bsize += Len3(o.bp[b]) + Len3(o.bpv[b]) + 100.0f * (Len3(o.br[b]) + Len3(o.brv[b]));
        }
        if (bsize < 0.01f)
            o.bones = 0;
        size += bsize;
    }
    if (size < 0.01f && !o.bones)
        Clear(i);
}

/** Rider @p i's drawn root: its centre and rotation as the offset draws them. */
void DrawnRoot(int i, const sRoot& now, float c[3], float q[4])
{
    const sOffset& o = s.off[i];
    float oq[4];
    OffsetQ(o, oq);
    for (int j = 0; j < 3; j++)
        c[j] = now.c[j] + o.e[j];
    QMul(oq, now.q, q);
}

#pragma pack(push, 4)
/** SSX3_NET_SMOOTH_TRACE's record: one per rendered race tick and rider. */
struct sTraceHead {
    char magic[4];                  ///< "SMT1"
    int tick, rider, frame, flags;  ///< flags: 1 local, 2 watched, 4 an offset drawn, 8 bones follow
    int control, motion, spinState, nb;
    float simC[3], simQ[4], drawC[3], drawQ[4];
    float pos[3], drawPos[3], vel[3];
    float curSpin, desSpin, spinRate, trickSpin, airAdjSpin, totalSpin, maxSpinVel, curFlip, desFlip;
};
/** ... then, with flags & 8, nb of these: each bone's simulated and drawn pose (world). */
struct sTraceBone {
    float sp[3], sq[4], dp[3], dq[4];
};
#pragma pack(pop)

/** The trace's record of rider @p i at race tick @p tick (SSX3_NET_SMOOTH_TRACE). */
void Trace(int i, cRider* r, int tick)
{
    sRoot now;
    int bones = (s.traceBones >> i) & 1;
    ReadRoot(r, &now, bones);
    const sOffset& o = s.off[i];
    sTraceHead h;
    memset(&h, 0, sizeof h);
    memcpy(h.magic, "SMT1", 4);
    h.tick = tick, h.rider = i, h.frame = GrMan->getCurrentFrameCount();
    const int watched = PcNetSpectateWatched();
    h.flags = (IsLocal(r) ? 1 : 0) | (watched == i ? 2 : 0) | (o.active ? 4 : 0) | (now.nb ? 8 : 0);
    h.control = r->getControlState(), h.motion = now.motion, h.nb = now.nb;
    memcpy(h.simC, now.c, sizeof h.simC);
    memcpy(h.simQ, now.q, sizeof h.simQ);
    DrawnRoot(i, now, h.drawC, h.drawQ);
    memcpy(h.pos, now.pos, sizeof h.pos);
    Apply(o, now.c, now.pos, h.drawPos);
    memcpy(h.vel, now.vel, sizeof h.vel);
    cSpinControl& sc = *r->mRiderHandler;
    h.spinState = sc.SpinState, h.curSpin = sc.CurSpin, h.desSpin = sc.DesSpin, h.spinRate = r->mSpinRate;
    h.trickSpin = sc.TrickSpin, h.airAdjSpin = sc.AirAdjSpin, h.totalSpin = sc.TotalSpinAng;
    h.maxSpinVel = sc.MaxSpinAngVel, h.curFlip = sc.CurFlip, h.desFlip = sc.DesFlip;
    fwrite(&h, sizeof h, 1, s.trace);
    float oq[4];
    OffsetQ(o, oq);
    for (int b = 0; b < now.nb; b++) {
        sTraceBone t;
        memcpy(t.sp, now.bp[b], sizeof t.sp);
        memcpy(t.sq, now.bq[b], sizeof t.sq);
        float p[3], q[4];
        memcpy(p, now.bp[b], sizeof p);
        memcpy(q, now.bq[b], sizeof q);
        if (b < o.bones) {          // B, in the root's frame
            float W[4], tr[3];
            BoneOffset(o, now.q, b, W, tr);
            for (int j = 0; j < 3; j++)
                p[j] += tr[j];
            QMul(W, q, q);
        }
        Apply(o, now.c, p, t.dp);   // A
        QMul(oq, q, t.dq);
        fwrite(&t, sizeof t, 1, s.trace);
    }
}

/** One rendered race tick: the offsets advance (by the ticks since the last picture) and the log lines. */
void Step()
{
    int tick = PcRaceTick();
    if (tick == s.lastTick)
        return;
    int n = tick - s.lastTick;
    cRider** riders = Riders();
    if (s.lastTick < 0 || tick < s.lastTick) {  // a new race
        n = 0;
        for (int i = 0; i < kRiders; i++) {
            Clear(i);
            s.last[i].tick = s.prev[i].tick = -1;
        }
    }
    n = n > kMaxStep ? kMaxStep : n;
    s.lastTick = tick;
    for (int i = 0; i < kRiders; i++) {
        cRider* r = riders ? riders[i] : 0;
        sRoot now;
        ReadRoot(r, &now, 0);
        Advance(i, n, now, tick);
        if (now.valid) {
            s.prev[i] = s.last[i];
            s.last[i].tick = tick;
            memcpy(s.last[i].c, now.c, sizeof now.c);
            memcpy(s.last[i].q, now.q, sizeof now.q);
        }
        if (!r)
            continue;
        if (s.trace)
            Trace(i, r, tick);
        if (s.log) {
            float d[3];
            Apply(s.off[i], now.c, now.pos, d);
            float oq[4], v[3];
            OffsetQ(s.off[i], oq);
            QLog(oq, v);
            float dd[3] = {d[0] - now.pos[0], d[1] - now.pos[1], d[2] - now.pos[2]};
            fprintf(s.log, "D %d %d %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %d\n", tick, i, now.pos[0], now.pos[1],
                    now.pos[2], d[0], d[1], d[2], Len3(dd), Len3(v) * 57.29578f, GrMan->getCurrentFrameCount());
        }
    }
}

/** Fills @p m with an identity matrix. */
void Identity(t4Matrix* m)
{
    memset(m, 0, sizeof *m);
    m->row[0].x = m->row[1].y = m->row[2].z = m->row[3].w = 1.0f;
}

/**
 * Fills @p m (row vectors) with the rigid transform v' = W (v - c) + c + t: rows 0-2 W's rows, row 3 c + t - c W.
 */
void Rigid(const float W[4], const float c[3], const float t[3], t4Matrix* m)
{
    float rows[3][3];
    QToRows(W, rows);
    for (int j = 0; j < 3; j++) {
        t4Vector& row = m->row[j];
        row.x = rows[j][0], row.y = rows[j][1], row.z = rows[j][2], row.w = 0.0f;
    }
    float o[3];
    for (int k = 0; k < 3; k++)
        o[k] = c[k] + t[k] - (c[0] * rows[0][k] + c[1] * rows[1][k] + c[2] * rows[2][k]);
    m->row[3].x = o[0], m->row[3].y = o[1], m->row[3].z = o[2], m->row[3].w = 1.0f;
}

/** Whether the hooks may draw now: a race on, smoothing on. */
int Drawing(cRider** riders)
{
    return riders && s.ms > 0 && PcRaceActive() && !PcRaceFinished() && PcRaceTick() >= 0;
}

/** Rider @p r's index in the riders (key: its mPosition), or -1. */
int RiderOf(cRider** riders, const void* key)
{
    for (int i = 0; i < kRiders; i++)
        if (riders[i] && key == (const void*)&riders[i]->mPosition)
            return i;
    return -1;
}

/**
 * The draw transform (host/gfx GfxSetDrawXform): a rider's body, A's rigid transform about its centre; the local view,
 * moved with the offset at the viewed rider's position.
 */
int DrawXform(int kind, const void* key, t4Matrix* m)
{
    cRider** riders = Riders();
    if (!Drawing(riders))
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
            if (!riders[i] || !viewed || !s.off[i].active)
                continue;
            float d[3], c[3], q[4];
            const float p[3] = {riders[i]->mPosition.x, riders[i]->mPosition.y, riders[i]->mPosition.z};
            ReadFrame(riders[i], c, q);
            Apply(s.off[i], c, p, d);
            Identity(m);
            m->row[3].x = p[0] - d[0], m->row[3].y = p[1] - d[1], m->row[3].z = p[2] - d[2];
            s.views++;
            return 1;
        }
        return 0;
    }
    int i = RiderOf(riders, key);
    if (i < 0)
        return 0;
    Step();                         // (when the local view's camera is not the one drawn)
    const sOffset& o = s.off[i];
    if (!o.active)
        return 0;
    float c[3], q[4], oq[4];
    ReadFrame(riders[i], c, q);
    OffsetQ(o, oq);
    Rigid(oq, c, o.e, m);
    s.bodies++;
    return 1;
}

/**
 * The pose hook (host/gfx GfxSetDrawPose): inside rider @p key's body, the bone matrices @p mats the palette is blended
 * from, each times its bone's B transform (a copy; @p mats itself when the rider has no pose offset).
 */
const t4Matrix* DrawPose(const void* key, const t4Matrix* mats)
{
    cRider** riders = Riders();
    if (!Drawing(riders))
        return mats;
    int i = RiderOf(riders, key);
    if (i < 0 || !s.off[i].active || !s.off[i].bones)
        return mats;
    cRider* r = riders[i];
    cAnimModel* m = Model(r);
    if (!m)
        return mats;
    const sOffset& o = s.off[i];
    float c[3], q[4];
    ReadFrame(r, c, q);
    int n = m->numBones < kBones ? m->numBones : kBones;
    for (int b = 0; b < n; b++) {
        if (b >= o.bones) {
            s.pal[b] = mats[b];
            continue;
        }
        float W[4], t[3];
        BoneOffset(o, q, b, W, t);
        const t4Vector& sp = m->SkelMatrices[b].row[3];
        const float at[3] = {sp.x, sp.y, sp.z};
        t4Matrix x;
        Rigid(W, at, t, &x);
        for (int row = 0; row < 4; row++) {     // pal = mats x (row vectors)
            const t4Vector& a = mats[b].row[row];
            t4Vector& out = s.pal[b].row[row];
            out.x = a.x * x.row[0].x + a.y * x.row[1].x + a.z * x.row[2].x + a.w * x.row[3].x;
            out.y = a.x * x.row[0].y + a.y * x.row[1].y + a.z * x.row[2].y + a.w * x.row[3].y;
            out.z = a.x * x.row[0].z + a.y * x.row[1].z + a.z * x.row[2].z + a.w * x.row[3].z;
            out.w = a.x * x.row[0].w + a.y * x.row[1].w + a.z * x.row[2].w + a.w * x.row[3].w;
        }
    }
    s.poses++;
    return s.pal;
}

/**
 * A correction of rider @p i from @p pre to @p post at the same tick: the new offset keeps the drawn root and bones
 * where they were. A: O' = Rpost^T Rpre O, e' = cpre + e - cpost. B, in the root's frame: each bone's drawn position
 * and rotation before (its simulated one plus its offset) minus its corrected one.
 */
void Correct(int i, const sRoot& pre, const sRoot& post, int local, int tick)
{
    sOffset& o = s.off[i];
    float moved = 0.0f;
    for (int k = 0; k < 3; k++)
        moved += (pre.pos[k] - post.pos[k]) * (pre.pos[k] - post.pos[k]);
    moved = __builtin_sqrtf(moved);
    int bonesSame = pre.nb == post.nb && !memcmp(pre.bp, post.bp, sizeof pre.bp[0] * pre.nb)
                    && !memcmp(pre.bq, post.bq, sizeof pre.bq[0] * pre.nb);
    if (moved == 0.0f && pre.motion == post.motion && !memcmp(pre.c, post.c, sizeof pre.c)
        && !memcmp(pre.q, post.q, sizeof pre.q) && bonesSame)
        return;                     // not corrected
    // A: the offset at the centre and its rotation (oq' = oq qpre qpost^-1 in the column convention)
    float oq[4], inv[4], e[3];
    OffsetQ(o, oq);
    QMul(oq, pre.q, oq);
    QConj(post.q, inv);
    QMul(oq, inv, oq);
    QNorm(oq);
    for (int k = 0; k < 3; k++)
        e[k] = pre.c[k] + o.e[k] - post.c[k];
    float len = Len3(e), rv[3];
    QLog(oq, rv);
    int knock = (pre.motion == MS_Wipeout) != (post.motion == MS_Wipeout);
    int snapped = len > s.teleport || (local && (moved > s.snap || knock));
    s.corrections++;
    if (snapped) {
        s.snaps++;
        Clear(i);
    } else {
        // the predicted branch's velocity (SSX3_NET_SMOOTH_VEL): the step to this tick, from the root the predicted
        // tick was simulated from (s.prev: the last root read before it, at a picture or a correction)
        o.pending = s.vel >= 1;
        o.from = tick;
        o.preVOk = o.preWOk = 0;
        const sHist& a = s.prev[i];
        if (s.last[i].tick == tick && a.tick == tick - 1) {
            float dq[4], ainv[4];
            QConj(a.q, ainv);
            QMul(pre.q, ainv, dq);
            QLog(dq, o.preW);
            o.preWOk = 1;
            for (int k = 0; k < 3; k++)
                o.preV[k] = pre.c[k] - a.c[k];
            o.preVOk = 1;
        }
        memcpy(o.postC, post.c, sizeof o.postC);
        memcpy(o.postQ, post.q, sizeof o.postQ);
        if (s.vel == 2)             // the translation's jump in velocity: the two branches' mVelocity
            for (int k = 0; k < 3; k++)
                o.ev[k] += pre.vel[k] - post.vel[k];
        memcpy(o.e, e, sizeof o.e);
        memcpy(o.r, rv, sizeof o.r);
        // B: each bone, in the root's frame
        int nb = s.wPose > 0.0f && pre.nb == post.nb ? pre.nb : 0;
        if (nb) {
            float preInv[4], postInv[4];
            QConj(pre.q, preInv);
            QConj(post.q, postInv);
            for (int b = 0; b < nb; b++) {
                float lp[3], lq[4], cp[3], cq[4], d[3];
                for (int k = 0; k < 3; k++)
                    d[k] = pre.bp[b][k] - pre.c[k];
                QRot(preInv, d, lp);                // the predicted bone in the root's frame
                QMul(preInv, pre.bq[b], lq);
                for (int k = 0; k < 3; k++)
                    d[k] = post.bp[b][k] - post.c[k];
                QRot(postInv, d, cp);               // the corrected one
                QMul(postInv, post.bq[b], cq);
                float dq[4], cinv[4];
                if (b < o.bones) {                  // what was drawn: the predicted one plus the offset left
                    for (int k = 0; k < 3; k++)
                        lp[k] += o.bp[b][k];
                    QExp(o.br[b], dq);
                    QMul(dq, lq, lq);
                } else {
                    memset(o.bpv[b], 0, sizeof o.bpv[b]);
                    memset(o.brv[b], 0, sizeof o.brv[b]);
                }
                for (int k = 0; k < 3; k++)
                    o.bp[b][k] = lp[k] - cp[k];
                QConj(cq, cinv);
                QMul(lq, cinv, dq);
                QNorm(dq);
                QLog(dq, o.br[b]);
            }
            o.bones = nb;
        } else {
            o.bones = 0;
        }
        o.active = 1;
    }
    if (s.log) {
        float v[3];
        QLog(oq, v);
        fprintf(s.log, "C %d %d %.2f %.2f %d %.2f %.2f %.2f\n", tick, i, moved, Len3(v) * 57.29578f, snapped,
                pre.pos[0] - post.pos[0], pre.pos[1] - post.pos[1], pre.pos[2] - post.pos[2]);
    }
}

/** SSX3_NET_SMOOTH_TRACE (a test): the hooks from start-up, offline too, so an offline run traces the truth. */
struct sTraceStart {
    sTraceStart()
    {
        const char* e = getenv("SSX3_NET_SMOOTH_TRACE");
        if (e && *e) {
            Init();
            Install();
        }
    }
} sTraceStartUp;

}  // namespace

/** See smooth.h. */
extern "C" int PcSmoothDrawnOffset(int rider, float d[3])
{
    d[0] = d[1] = d[2] = 0.0f;
    cRider** riders = Riders();
    if (rider < 0 || rider >= kRiders || s.ms <= 0 || !s.off[rider].active || !riders || !riders[rider])
        return 0;
    cRider* r = riders[rider];
    float c[3], q[4], at[3];
    const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
    ReadFrame(r, c, q);
    Apply(s.off[rider], c, p, at);
    for (int k = 0; k < 3; k++)
        d[k] = at[k] - p[k];
    return 1;
}

extern "C" void PcSmoothRollback(struct cGame* game, int phase)
{
    (void)game;
    Init();
    if (s.ms <= 0)
        return;
    cRider** riders = Riders();
    if (!riders)
        return;
    if (phase == 0) {
        for (int i = 0; i < kRiders; i++)
            ReadRoot(riders[i], &s.pre[i], s.wPose > 0.0f);
        return;
    }
    Install();
    const int tick = PcRaceTick();
    for (int i = 0; i < kRiders; i++) {
        sRoot post;
        ReadRoot(riders[i], &post, s.wPose > 0.0f);
        if (!post.valid || !s.pre[i].valid)
            continue;
        Correct(i, s.pre[i], post, IsLocal(riders[i]), tick);
        if (s.last[i].tick == tick) {   // the root this tick is now the corrected one (the next tick goes on from it)
            memcpy(s.last[i].c, post.c, sizeof post.c);
            memcpy(s.last[i].q, post.q, sizeof post.q);
        }
    }
}
