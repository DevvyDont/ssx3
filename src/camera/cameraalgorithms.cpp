#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "ai/riderhandler.h"
#include "main/gameviewman.h"
#include "camera/cameracontroller.h"
#include "ai/ai.h"
#include "camera/race/racealgorithms.h"
#include "camera/camerajitterer.h"
#include "camera/cameraalgorithms.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "camera/script/scriptcontroller.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"
#include "input/input.h"
#include "replay/replay.h"
#include "bx/bxutil.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("camera/cameraalgorithms", cBasicCameraAlgorithm_cBasicCameraAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a basic camera algorithm (a position with pitch and heading).
 *
 * The cCameraAlgorithm part takes the default view, near 10 and far 30000; then Position (0, 0, 0, 1), zero pitch and
 * heading and AlgorithmType CAMERA_ALGORITHM_BASIC (0x4F).
 */
cBasicCameraAlgorithm::cBasicCameraAlgorithm()
{
    Pitch = 0.0f;
    Heading = 0.0f;
    Position = t4vect_Origin;
    AlgorithmType = CAMERA_ALGORITHM_BASIC;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cBasicCameraAlgorithm_getPose);
#ifdef SKIP_ASM
extern "C" tPose tPose_tPose_15F9B8(t4Matrix* m) __asm__("tPose_tPose");

static inline void SinCos_15F9B8(float* s, float* c, float angle)
{
    fSinCos(s, c, angle);
}

static inline void RotAxis_15F9B8(t4Matrix* m, const t4Vector& axis, float angle)
{
    t4Matrix r;
    float s;
    float c;
    float one = 1.0f;
    SinCos_15F9B8(&s, &c, angle);
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    ((float (*)[4])&r.row[0])[0][0] = tx * x + c;
    ((float (*)[4])&r.row[0])[1][0] = tx * y + sz;
    ((float (*)[4])&r.row[0])[2][0] = tx * z - sy;
    ((float (*)[4])&r.row[0])[0][1] = ty * x - sz;
    ((float (*)[4])&r.row[0])[1][1] = ty * y + c;
    ((float (*)[4])&r.row[0])[2][1] = ty * z + sx;
    ((float (*)[4])&r.row[0])[0][2] = tz * x + sy;
    ((float (*)[4])&r.row[0])[1][2] = tz * y - sx;
    ((float (*)[4])&r.row[0])[2][2] = tz * z + c;
    ((float (*)[4])&r.row[0])[3][0] = 0.0f;
    ((float (*)[4])&r.row[0])[3][1] = 0.0f;
    ((float (*)[4])&r.row[0])[3][2] = 0.0f;
    ((float (*)[4])&r.row[0])[0][3] = 0.0f;
    ((float (*)[4])&r.row[0])[1][3] = 0.0f;
    ((float (*)[4])&r.row[0])[2][3] = 0.0f;
    ((float (*)[4])&r.row[0])[3][3] = one;
    Mat4MulSetReorderVolatile(m, m, &r);
}

/**
 * Returns the free camera's pose: t4mat_Identity translated to Position, turned by -Pitch about the y axis and by
 * Heading about the z axis, converted with tPose_tPose.
 *
 * @return the pose (position and rotation quaternion), through the hidden return slot
 */
tPose cBasicCameraAlgorithm::getPose()
{
    t4Matrix poseMatrix;
    Mat4CopySetReorderVolatile(&poseMatrix, &t4mat_Identity);
    Mat4TranslateLocalSetReorderVolatile(&poseMatrix, *(&Position));
    RotAxis_15F9B8(&poseMatrix, t4vect_YAxis, -Pitch);
    RotAxis_15F9B8(&poseMatrix, t4vect_ZAxis, Heading);
    return tPose_tPose_15F9B8(&poseMatrix);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameraalgorithms", cManualCameraAlgorithm_cManualCameraAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a manual camera algorithm on top of the basic one: AlgorithmType CAMERA_ALGORITHM_MANUAL (0x51).
 */
cManualCameraAlgorithm::cManualCameraAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_MANUAL;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cManualCameraAlgorithm_snap__FPv);
#ifdef SKIP_ASM
/**
 * Snaps the manual camera algorithm to its subject: an empty stub in retail (On Tour snap(int subjectID)).
 */
void cManualCameraAlgorithm::snap(int)
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cManualCameraAlgorithm_update);
#ifdef SKIP_ASM
// A t4Vector with EA's constructors and in-place add (ours has none).
struct t4VectorSum : t4Vector {
    t4VectorSum() {}
    t4VectorSum(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
    t4VectorSum(const t4Vector& v) : t4Vector(v) {}
    t4VectorSum& operator+=(const t4VectorSum& b);
};

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorSum fcScale_0015FD50(const t4VectorSum& v, float s)
{
#if EE_INLINE_ASM
    t4VectorSum r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorSum r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

inline t4VectorSum& t4VectorSum::operator+=(const t4VectorSum& b)
{
    Vec4AddInPlaceSplit(*this, b);
    return *this;
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4VectorSum fcAdd_0015FD50(const t4VectorSum& a, const t4VectorSum& b)
{
#if EE_INLINE_ASM
    t4VectorSum r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorSum r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float fcClamp_0015FD50(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Moves the free-flying manual camera one frame from the analogue inputs of the viewing player's pad.
 *
 * Takes the pad from SSXApp->Game->ViewMan (PlayerCamera[0]->ManualController->Input) and reads cInput_getValue
 * channels 0x34 (speed), 0x31 and 0x30 (pitch and heading rates), 0x32 (forward) and 0x33 (strafe). Pitch changes by
 * max(speed, 2) * input * pi/5 per 1/60 s and is clamped to +-pi/2; heading changes the same way and wraps into
 * [0, 2pi). Position
 * then moves along the look vector built from them (cos/sin: fCos/fSin) by speed * forward * 25 and
 * along the side vector by speed * strafe * -25.
 */
void cManualCameraAlgorithm::update()
{
    cInput* input = SSXApp->Game->ViewMan->PlayerCamera[0]->ManualController->Input;
    float speed = input->getValue(52);
    float ry = input->getValue(49);
    float rx = input->getValue(0x30);
    float mf = input->getValue(50);
    float ms = input->getValue(51);
    float rs = MaxOf(speed, 2.0f);
    float pitch = fcClamp_0015FD50(Pitch + rs * (ry * 0.62831855f) * (1.0f / 60.0f),
                                   -1.5707964f, 1.5707964f);
    float yaw = Heading + rs * (rx * 0.62831855f) * (1.0f / 60.0f);
    yaw -= FloorF(yaw * (1.0f / 6.2831855f)) * 6.2831855f;
    t4VectorSum fwd(fCos(pitch) * fCos(yaw), fCos(pitch) * fSin(yaw),
                      fSin(pitch), 0.0f);
    t4VectorSum right(fSin(yaw), -fCos(yaw), 0.0f, 0.0f);
    t4VectorSum pos = fcAdd_0015FD50(t4VectorSum(Position), fcScale_0015FD50(fwd, speed * (mf * 25.0f)));
    pos += fcScale_0015FD50(right, speed * (ms * -25.0f));
    Pitch = pitch;
    Heading = yaw;
    Position = pos;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameraalgorithms", cEditorCameraAlgorithm_cEditorCameraAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs an editor camera algorithm on top of the basic one: AlgorithmType CAMERA_ALGORITHM_EDITOR (0x50).
 */
cEditorCameraAlgorithm::cEditorCameraAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_EDITOR;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", __15cCameraJitterer);
#ifdef SKIP_ASM
/**
 * Constructs a camera jitterer: focus and roll jitter times 0.05, current times 1.05, all random jitter values zero.
 */
cCameraJitterer::cCameraJitterer()
{
    FocusJitterTime = 0.05f;
    RollJitterTime = 0.05f;
    OldRandomSideJitter = 0.0f;
    OldRandomUpJitter = 0.0f;
    OldRandomRollJitter = 0.0f;
    RandomSideJitter = 0.0f;
    RandomUpJitter = 0.0f;
    RandomRollJitter = 0.0f;
    CurrFocusJitterTime = 1.05f;
    CurrRollJitterTime = 1.05f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cCameraJitterer_updatePositionalJitter);
#ifdef SKIP_ASM
// Uniform float in [0, 1) built from the random mantissa bits.
static inline float randf_160028()
{
    union {
        int i;
        float f;
    } u;
    u.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

/**
 * Advances the positional (focus) jitter one frame: stores @p amount and picks new random side/up offsets every
 * FocusJitterTime seconds.
 *
 * With a nonzero amount, once CurrFocusJitterTime passes FocusJitterTime the current RandomSideJitter/RandomUpJitter
 * become the Old values, new ones are drawn in [-1, 1) and the timer restarts; otherwise the timer advances by 1/60.
 * A zero amount clears the four offsets and the timer.
 *
 * @param amount  the jitter strength, stored in FocusJitterFactor; 0 turns the jitter off (On Tour posJitter)
 */
void cCameraJitterer::updatePositionalJitter(float amount)
{
    FocusJitterFactor = amount;
    if (amount != 0.0f) {
        if (CurrFocusJitterTime > FocusJitterTime) {
            OldRandomSideJitter = RandomSideJitter;
            OldRandomUpJitter = RandomUpJitter;
            RandomSideJitter = (randf_160028() - 0.5f) * 2.0f;
            RandomUpJitter = (randf_160028() - 0.5f) * 2.0f;
            CurrFocusJitterTime = 0.0f;
        } else {
            CurrFocusJitterTime = CurrFocusJitterTime + 1.0f / 60.0f;
        }
    } else {
        OldRandomSideJitter = 0.0f;
        OldRandomUpJitter = 0.0f;
        RandomSideJitter = 0.0f;
        RandomUpJitter = 0.0f;
        CurrFocusJitterTime = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cCameraJitterer_updateRollJitter);
#ifdef SKIP_ASM
// Uniform float in [0, 1) built from the random mantissa bits.
static inline float randf_160130()
{
    union {
        int i;
        float f;
    } u;
    u.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

/**
 * Advances the roll jitter one frame: stores @p amount and picks a new random roll every RollJitterTime seconds.
 *
 * With a nonzero amount, once CurrRollJitterTime passes RollJitterTime the current RandomRollJitter becomes
 * OldRandomRollJitter and a new value in [-1, 1) is drawn until it differs from the old one by at least 0.5; the
 * timer then restarts. Otherwise the timer advances by 1/60. A zero amount clears the timer and both roll values.
 *
 * @param amount  the roll jitter strength, stored in RollJitterFactor; 0 turns it off (On Tour rollJitter)
 */
void cCameraJitterer::updateRollJitter(float amount)
{
    RollJitterFactor = amount;
    if (amount != 0.0f) {
        if (CurrRollJitterTime > RollJitterTime) {
            OldRandomRollJitter = RandomRollJitter;
            while (AbsF(OldRandomRollJitter - RandomRollJitter) < 0.5f)
                RandomRollJitter = (randf_160130() - 0.5f) * 2.0f;
            CurrRollJitterTime = 0.0f;
        } else {
            CurrRollJitterTime = CurrRollJitterTime + 1.0f / 60.0f;
        }
    } else {
        CurrRollJitterTime = 0.0f;
        RandomRollJitter = 0.0f;
        OldRandomRollJitter = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cCameraJitterer_getPositionalJitter);
#ifdef SKIP_ASM
// A t4Vector with EA's constructors (ours has none).
struct t4VectorJitter : t4Vector {
    t4VectorJitter() {}
    t4VectorJitter(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};


// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorJitter Scale_00160228(const t4VectorJitter& v, float s)
{
#if EE_INLINE_ASM
    t4VectorJitter r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorJitter r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4VectorJitter Add_00160228(const t4VectorJitter& a, const t4VectorJitter& b)
{
#if EE_INLINE_ASM
    t4VectorJitter r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorJitter r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline t4VectorJitter Cross_00160228(const t4VectorJitter& a, const t4VectorJitter& b)
{
#if EE_INLINE_ASM
    t4VectorJitter r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorJitter r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Returns the current positional jitter as an offset across the view.
 *
 * Returns t4vect_Zero when FocusJitterFactor is 0. Otherwise builds the view's forward vector from the angles @p heading and
 * @p pitch (cosines and sines from fCos and fSin), the side vector (sin a, -cos a, 0) and up = forward x
 * side, and returns (side * sx + up * sy) * FocusJitterFactor * 10, where k = CurrFocusJitterTime / FocusJitterTime,
 * sx = k * (RandomSideJitter - OldRandomSideJitter) and sy = k * (RandomUpJitter - OldRandomUpJitter).
 *
 * @param heading  the view heading (radians)
 * @param pitch  the view pitch (radians)
 * @return the offset (w = 0)
 */
t4Vector cCameraJitterer::getPositionalJitter(float heading, float pitch)
{
    float zero = 0.0f;
    if (FocusJitterFactor == zero) return t4vect_Zero;
    t4VectorJitter fwd(fCos(pitch) * fCos(heading), fCos(pitch) * fSin(heading), -fSin(pitch), zero);
    t4VectorJitter right(fSin(heading), -fCos(heading), zero, zero);
    t4VectorJitter up = Cross_00160228(fwd, right);
    float k = CurrFocusJitterTime / FocusJitterTime;
    float sx = k * (RandomSideJitter - OldRandomSideJitter);
    float sy = k * (RandomUpJitter - OldRandomUpJitter);
    float sz = FocusJitterFactor * 10.0f;
    t4VectorJitter res = Scale_00160228(Add_00160228(Scale_00160228(right, sx), Scale_00160228(up, sy)), sz);
    return res;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cCameraJitterer_getRollJitter);
#ifdef SKIP_ASM
/**
 * Returns the current roll jitter angle.
 *
 * RollJitterFactor * (CurrRollJitterTime / RollJitterTime) * pi/400 * (RandomRollJitter - OldRandomRollJitter), or 0
 * when RollJitterFactor is 0.
 *
 * @return the roll offset in radians
 */
float cCameraJitterer::getRollJitter()
{
    float jitterFactor = RollJitterFactor;
    if (jitterFactor == 0.0f)
        return 0.0f;
    return jitterFactor * (CurrRollJitterTime / RollJitterTime * 0.007853982f)
             * (RandomRollJitter - OldRandomRollJitter);
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cManualChaseAlgorithm_cManualChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the player-steered (manual) chase camera algorithm on top of the look-at chase one: AlgorithmType
 * CAMERA_ALGORITHM_CHASE_MANUAL (0xB).
 */
cManualChaseAlgorithm::cManualChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_MANUAL;
}
#endif


//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_21cManualChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a player-steered (manual) chase camera algorithm; the look-at chase part destroys the rest and frees it when
 * asked.
 */
cManualChaseAlgorithm::~cManualChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cManualChaseAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the manual chase camera's rest drop (vtable slot 13, On Tour getRestDrop): always 0.
 *
 * @return 0
 */
float cManualChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cManualChaseAlgorithm_getRaceCamFinalPhaseData__FPvT0);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the manual chase camera: only clears DoPitchBlending (+0x10), so
 * doRaceCamFinalPhase skips pitch blending.
 *
 * @param other  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cManualChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* other)
{
    other->DoPitchBlending = 0;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cManualChaseAlgorithm_update);
#ifdef SKIP_ASM
extern "C" void cLookAtChaseAlgorithm_setupChaseData(void* self, struct cChaseSetup* out, float a, float b, float c, float d,
                              float e, float f, float g, float h);
extern "C" void cLookAtChaseAlgorithm_calcLookVectorFromPitchAndHeading(void* self, void* out);
extern float cManualChaseAlgorithm_update_heading;
extern float cManualChaseAlgorithm_update_pitch;
extern float cManualChaseAlgorithm_update_distance;



static inline float Clamp_1604B8(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}


/**
 * Runs one frame of the manual chase camera: the player orbits the rider and zooms with three analogue axes.
 *
 * Runs setupChaseData (cLookAtChaseAlgorithm_setupChaseData) with the standard smoothing constants, then reads cInput_getValue channels
 * 0xBE, 0xBF and 0xC0 (negated) of the replay pad's input (SSXApp->Inputs[Game->Replay->PadNum]), squaring each
 * but keeping its sign. They drive three globals shared by every manual chase camera: heading cManualChaseAlgorithm_update_heading (+= 0.05 * x,
 * wrapped into [0, 2pi]), pitch cManualChaseAlgorithm_update_pitch (+= 0.05 * y, clamped to 0..0.48pi) and distance cManualChaseAlgorithm_update_distance (*= 1 + 0.05 *
 * z, clamped to 150..850). Pitch and Heading take the globals, CamTargetPos becomes the setup's target position and
 * Position sits that distance back along the look vector (cLookAtChaseAlgorithm_calcLookVectorFromPitchAndHeading, normalised).
 */
void cManualChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    cInput* inputPad = SSXApp->Inputs[SSXApp->Game->Replay->PadNum];
    float ax = inputPad->getValue(190);
    float ay = inputPad->getValue(191);
    float az = -inputPad->getValue(0xC0);
    ax *= AbsF(ax);
    ay *= AbsF(ay);
    az *= AbsF(az);
    ax *= 0.05f;
    cManualChaseAlgorithm_update_heading += ax;
    if (cManualChaseAlgorithm_update_heading > 6.2831855f) {
        cManualChaseAlgorithm_update_heading = cManualChaseAlgorithm_update_heading - 6.2831855f;
    } else if (cManualChaseAlgorithm_update_heading < 0.0f) {
        cManualChaseAlgorithm_update_heading = cManualChaseAlgorithm_update_heading + 6.2831855f;
    }
    float k = 0.05f;
    cManualChaseAlgorithm_update_pitch += ay * k;
    cManualChaseAlgorithm_update_pitch = Clamp_1604B8(cManualChaseAlgorithm_update_pitch, 0.0f, 1.5079645f);
    Pitch = cManualChaseAlgorithm_update_pitch;
    Heading = cManualChaseAlgorithm_update_heading;
    t4Vector dir;
    calcLookVectorFromPitchAndHeading(&dir);
    Vec4DivInPlace(dir, Vec4Length(dir));
    cManualChaseAlgorithm_update_distance = Clamp_1604B8(cManualChaseAlgorithm_update_distance * (az * k + 1.0f), 150.0f, 850.0f);
    *(&CamTargetPos) = info.TPos;
    *(&Position) = Vec4Sub(*(&CamTargetPos), Vec4Scale(dir, cManualChaseAlgorithm_update_distance));
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cManualChaseAlgorithm_snap);
#ifdef SKIP_ASM
extern "C" void cLookAtChaseAlgorithm_snap(void* self, int id);
extern "C" void cLookAtChaseAlgorithm_setupInitialCamDir(cLookAtChaseAlgorithm* self, float a, float b);

/**
 * Snaps the manual chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with slot 7 of the rider's +0x6C0 interface (Target->Rider). On a match runs the look-at chase snap,
 * setupInitialCamDir(100, 100) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cManualChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex())
    {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(100.0f, 100.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cMatrixChaseAlgorithm_cMatrixChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the matrix (orbiting) chase camera algorithm on top of the look-at chase one: AlgorithmType
 * CAMERA_ALGORITHM_CHASE_MATRIX (0x29) and LastAngle 0.
 */
cMatrixChaseAlgorithm::cMatrixChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_MATRIX;
    LastAngle = 0.0f;
}
#endif


//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_21cMatrixChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a matrix (orbiting) chase camera algorithm; the look-at chase part destroys the rest and frees it when
 * asked.
 */
cMatrixChaseAlgorithm::~cMatrixChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cMatrixChaseAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the matrix chase camera's rest drop: always 0.
 *
 * The last virtual of the chase algorithms (after cChaseAlgorithm_setTarget); each algorithm supplies its own value.
 *
 * @return 0.0f
 */
float cMatrixChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cMatrixChaseAlgorithm_getRaceCamFinalPhaseData__FPvT0);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the matrix chase camera: only clears DoPitchBlending (+0x10), so
 * doRaceCamFinalPhase skips pitch blending.
 *
 * @param other  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cMatrixChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* other)
{
    other->DoPitchBlending = 0;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cMatrixChaseAlgorithm_update);
#ifdef SKIP_ASM
static inline void cmNormalize_001607E0(t4Vector& v)
{
    Vec4DivInPlace(v, Vec4Length(v));
}

/**
 * Runs one frame of the matrix camera: circles the rider at a fixed radius of 216.2, advancing LastAngle each frame.
 *
 * After setupChaseData (cLookAtChaseAlgorithm_setupChaseData) takes the horizontal travel direction from the setup's velocity, or the
 * target's front (slot 4) or the X axis (t4vect_XAxis) when that is near zero, with z cleared, and its side vector
 * (t4vect_ZAxis x dir); both are normalised. LastAngle (+0x390) advances by 0.0614 rad and wraps into [-pi, pi).
 * CamTargetPos becomes the rider position (target slot 1) and Position = target + dir * cos(angle) * 216.2 + side *
 * sin(angle) * 216.2 - Z * 0.56.
 */
void cMatrixChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    float eps = 0.001f;
    t4Vector dir;
    if (__builtin_fabsf(info.TVel.x) > eps || __builtin_fabsf(info.TVel.y) > eps) {
        dir = info.TVel;
    } else {
        dir = Target->getFront();
        if (__builtin_fabsf(dir.x) < eps && __builtin_fabsf(dir.y) < eps) {
            dir = t4vect_XAxis;
        }
    }
    dir.z = 0.0f;
    t4Vector side = Vec3Cross(t4vect_ZAxis, dir);
    cmNormalize_001607E0(dir);
    cmNormalize_001607E0(side);
    float* ang = (float*)(&LastAngle);
    *ang += 0.06135241f;
    *ang -= FloorF(*ang * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
    float radius = 216.23183f;
    *(&CamTargetPos) = Vec4Add(Target->getPosition(), Vec4Scale(t4vect_ZAxis, 0.0f));
    *(&Position) = Vec4Add(
        Vec4Add(Vec4Add(*(&CamTargetPos), Vec4Scale(dir, fCos(*ang) * radius)),
                Vec4Scale(side, fSin(*ang) * radius)),
        Vec4Scale(t4vect_ZAxis, -0.5597707f));
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cMatrixChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the matrix chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with slot 7 of the rider's +0x6C0 interface (Target->Rider). On a match runs the look-at chase snap,
 * setupInitialCamDir(100, 100) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cMatrixChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex())
    {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(100.0f, 100.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cRelativeChaseAlgorithm_cRelativeChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a relative chase camera that watches the rider from a fixed @p angle around its travel direction: keeps
 * Angle and clears Initialized. It leaves AlgorithmType at the look-at chase part's 0x54; the factory stores the camera
 * type afterwards.
 *
 * @param angle  the angle around the rider in radians (the factory passes (type - 33) * pi/4)
 */
cRelativeChaseAlgorithm::cRelativeChaseAlgorithm(float angle)
{
    Angle = angle;
    Initialized = 0;
}
#endif


//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_23cRelativeChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a relative chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cRelativeChaseAlgorithm::~cRelativeChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cRelativeChaseAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the relative chase camera's rest drop: always 0.
 *
 * The last virtual of the chase algorithms (after cChaseAlgorithm_setTarget); each algorithm supplies its own value.
 *
 * @return 0.0f
 */
float cRelativeChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cRelativeChaseAlgorithm_getRaceCamFinalPhaseData__FPvT0);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the relative chase camera: only clears DoPitchBlending (+0x10), so
 * doRaceCamFinalPhase skips pitch blending.
 *
 * @param other  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cRelativeChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* other)
{
    other->DoPitchBlending = 0;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cRelativeChaseAlgorithm_update);
#ifdef SKIP_ASM
/**
 * Runs one frame of a relative chase camera: holds the eye 385.9 units from the rider at Angle around its horizontal
 * travel direction and 53.2 units up, smoothing both points after the first frame.
 *
 * After setupChaseData takes the travel direction from the setup's velocity (else the target's front, slot 4, else
 * the X axis t4vect_XAxis) with z cleared, and its side vector. CamTargetPos becomes the rider position (slot 1); once
 * Initialized it is blended 0.64 LastCamTargetPos + 0.36 new. Position = target + dir * cos(Angle) * 385.9 + side *
 * sin(Angle) * 385.9 + Z * 53.2; once Initialized the look vector is blended 0.97 LastLook + 0.03 new. Stores
 * LastCamTargetPos and LastLook and sets Initialized.
 */
void cRelativeChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    float eps = 0.001f;
    t4Vector dir;
    if (__builtin_fabsf(info.TVel.x) > eps || __builtin_fabsf(info.TVel.y) > eps) {
        dir = info.TVel;
    } else {
        dir = Target->getFront();
        if (__builtin_fabsf(dir.x) < eps && __builtin_fabsf(dir.y) < eps) {
            dir = t4vect_XAxis;
        }
    }
    dir.z = 0.0f;
    t4Vector side = Vec3Cross(t4vect_ZAxis, dir);
    cmNormalize_001607E0(dir);
    cmNormalize_001607E0(side);
    *(&CamTargetPos) = Vec4Add(Target->getPosition(), Vec4Scale(t4vect_ZAxis, 0.0f));
    if (Initialized) {
        *(&CamTargetPos) = Vec4Add(Vec4Scale(*(&LastCamTargetPos), 0.64f),
                                                    Vec4Scale(*(&CamTargetPos), 0.36f));
    }
    *(&LastCamTargetPos) = *(&CamTargetPos);
    float radius = 385.9184f;
    *(&Position) = Vec4Add(
        Vec4Add(Vec4Add(*(&CamTargetPos), Vec4Scale(dir, fCos(Angle) * radius)),
                Vec4Scale(side, fSin(Angle) * radius)),
        Vec4Scale(t4vect_ZAxis, 53.241573f));
    if (Initialized) {
        t4Vector look = Vec4Sub(*(&CamTargetPos), *(&Position));
        t4Vector newLook = Vec4Add(Vec4Scale(*(&LastLook), 0.97f),
                                         Vec4Scale(look, 0.029999971f));
        *(&Position) = Vec4Sub(*(&CamTargetPos), newLook);
    }
    *(&LastLook) = Vec4Sub(*(&CamTargetPos), *(&Position));
    Initialized = 1;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cRelativeChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the relative chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with slot 7 of the rider's +0x6C0 interface (Target->Rider). On a match runs the look-at chase snap,
 * setupInitialCamDir(100, 100), clears Initialized and runs the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cRelativeChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex())
    {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(100.0f, 100.0f);
        Initialized = 0;
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cSplineCamAlgorithm_cSplineCamAlgorithm);
#ifdef SKIP_ASM
// cCubicSplineInterpolant::initAsNatural(n) under its C name (its g++ 2.95 symbol says (void*)).

// A t4Vector with EA's constructors (ours has none).
struct t4VectorPoint : t4Vector {
    t4VectorPoint() {}
    t4VectorPoint(float a, float b, float c, const float& d) { x = a; y = b; z = c; w = d; }
};

// PORT: PS2-only VU0 inline asm (a - b).
static inline t4VectorPoint Sub_161060(const t4VectorPoint& a, const t4VectorPoint& b)
{
#if EE_INLINE_ASM
    t4VectorPoint r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorPoint r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Constructs a spline camera that flies through four points in @p dur seconds.
 *
 * Builds the cLookAtChaseAlgorithm part and the X/Y/Z interpolants XOfT, YOfT and ZOfT (+0x390, +0x39C, +0x3A8).
 * Sets LeadDistance, HeightOffset, View = @p fov and AlgorithmType CAMERA_ALGORITHM_SPLINE (0x4B). Each interpolant
 * gets four keys (cCubicSplineInterpolant_initAsNatural, addPoint) at times 0, dur/3, 2dur/3 and dur from the points'
 * x, y and z. TotalTime = dur and LastEvaluatedTime = 0; the path length is then summed over 100 samples (evaluate)
 * and Speed = 0.9 * length / dur.
 *
 * @param point1  first point, three floats x, y, z (On Tour const t4Vector&)
 * @param point2  second point, reached at dur/3
 * @param point3  third point, reached at 2dur/3
 * @param point4  last point, reached at dur
 * @param dur  the flight time in seconds (On Tour time)
 * @param leadDistance  stored in LeadDistance
 * @param heightOffset  stored in HeightOffset
 * @param fov  the field of view, stored in View
 */
cSplineCamAlgorithm::cSplineCamAlgorithm(float* point1, float* point2, float* point3, float* point4, float dur,
                                         float leadDistance, float heightOffset, float fov)
{
    cCubicSplineInterpolant* sx = &XOfT;
    cCubicSplineInterpolant* sy = &YOfT;
    cCubicSplineInterpolant* sz = &ZOfT;
    LeadDistance = leadDistance;
    HeightOffset = heightOffset;
    View = fov;
    AlgorithmType = CAMERA_ALGORITHM_SPLINE;
    sx->initAsNatural(4);
    sy->initAsNatural(4);
    sz->initAsNatural(4);
    float firstKeyTime = dur * 0.333333f;
    float secondKeyTime = dur * 0.666667f;
    sx->addPoint(0.0f, point1[0]);
    sx->addPoint(firstKeyTime, point2[0]);
    sx->addPoint(secondKeyTime, point3[0]);
    sx->addPoint(dur, point4[0]);
    sy->addPoint(0.0f, point1[1]);
    sy->addPoint(firstKeyTime, point2[1]);
    sy->addPoint(secondKeyTime, point3[1]);
    sy->addPoint(dur, point4[1]);
    sz->addPoint(0.0f, point1[2]);
    sz->addPoint(firstKeyTime, point2[2]);
    sz->addPoint(secondKeyTime, point3[2]);
    sz->addPoint(dur, point4[2]);
    TotalTime = dur;
    LastEvaluatedTime = 0.0f;
    float total = 0.0f;
    t4VectorPoint prev(sx->evaluate(total), sy->evaluate(total),
                       sz->evaluate(total), 1.0f);
    for (int i = 1; i < 101; i++) {
        float testTime = MinOf(dur * (float)i * 0.01f, dur);
        t4VectorPoint cur(XOfT.evaluate(testTime),
                          YOfT.evaluate(testTime),
                          ZOfT.evaluate(testTime), 1.0f);
        t4VectorPoint chord = Sub_161060(cur, prev);
        total += Vec4Length(chord);
        prev = cur;
    }
    Speed = total * 0.9f / dur;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_19cSplineCamAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a spline camera algorithm: its three coordinate splines (z, y, x), then the cLookAtChaseAlgorithm part
 * (which frees it when asked).
 */
cSplineCamAlgorithm::~cSplineCamAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cSplineCamAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the spline camera's rest drop (vtable slot 13, On Tour getRestDrop): always 0.
 *
 * @return 0
 */
float cSplineCamAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cSplineCamAlgorithm_getRaceCamFinalPhaseData__FPvT0);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the spline camera: only clears DoPitchBlending (+0x10), so
 * doRaceCamFinalPhase skips pitch blending.
 *
 * @param other  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cSplineCamAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* other)
{
    other->DoPitchBlending = 0;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cSplineCamAlgorithm_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.


// The same vector with a constructor taking w by const reference (its callers compile differently from sVec4).
struct sVec4R : t4Vector
{
    sVec4R() {}
    sVec4R(float ax, float ay, float az, const float& aw) { x = ax; y = ay; z = az; w = aw; }
    sVec4R(const t4Vector& v) : t4Vector(v) {}
} __attribute__((aligned(16)));




// PORT: PS2-only VU0 inline asm (a - b).
static inline sVec4R Sub_13F0(const sVec4R& a, const sVec4R& b)
{
#if EE_INLINE_ASM
    sVec4R r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec4R r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector at pointer times scalar).
static inline sVec4R ScaleP_13F0(float s, const t4Vector* v)
{
#if EE_INLINE_ASM
    sVec4R r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "o"(*v), "f"(s)
        : "memory");
    return r;
#else
    sVec4R r;
    r.x = v->x * s;
    r.y = v->y * s;
    r.z = v->z * s;
    r.w = v->w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sVec4R Scale_13F0(float s, const t4Vector& v)
{
#if EE_INLINE_ASM
    sVec4R r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sVec4R r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline sVec4R Add_13F0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sVec4R r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec4R r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Moves the spline camera one frame along its path at constant speed and aims it ahead of the rider.
 *
 * Evaluates the x/y/z splines (+0x390/+0x39C/+0x3A8, cCubicSplineInterpolant_evaluate) one 1/60 s step past LastEvaluatedTime (capped at
 * TotalTime), then rescales the step so the camera moves Speed / 60 units: LastEvaluatedTime advances by the step
 * times (Speed / 60) / distance and Position is re-evaluated there. CamTargetPos becomes the target's position +
 * HeightOffset up (t4vect_ZAxis) + LeadDistance along the target's front (Target->getPosition, getFront).
 */
void cSplineCamAlgorithm::update()
{
    cCubicSplineInterpolant* sx = &XOfT;
    cCubicSplineInterpolant* sy = &YOfT;
    cCubicSplineInterpolant* sz = &ZOfT;
    float nextTime = MinOf(LastEvaluatedTime + (1.0f / 60.0f), TotalTime);
    float speed = Speed * (1.0f / 60.0f);
    {
        sVec4R prev = Position;
        sVec4R cur(sx->evaluate(nextTime), sy->evaluate(nextTime), sz->evaluate(nextTime), 1.0f);
        sVec4R step = Sub_13F0(cur, prev);
        float len = Vec4Length(step);
        if (0.0f < len) {
            float lastTime = LastEvaluatedTime;
            float nt = MinOf(lastTime + (nextTime - lastTime) / (len / speed), TotalTime);
            LastEvaluatedTime = nt;
            Position = sVec4R(sx->evaluate(nt), sy->evaluate(nt), sz->evaluate(nt), 1.0f);
        }
    }
    CamTargetPos =
        Add_13F0(Add_13F0(Target->getPosition(), ScaleP_13F0(HeightOffset, &t4vect_ZAxis)),
                 Scale_13F0(LeadDistance, Target->getFront()));
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cSplineCamAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the spline camera when @p id is the target rider's subject id.
 *
 * Compares @p id with slot 7 of the target rider's cRider vtable (+0x6C0); on a match runs the chase snap
 * (cLookAtChaseAlgorithm_snap) and then its own slot 5.
 *
 * @param id  the subject id to snap to (On Tour snap(int subjectID))
 */
void cSplineCamAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex())
    {
        cLookAtChaseAlgorithm::snap(id);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cIdleChaseAlgorithm_cIdleChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the idle chase camera algorithm on top of the look-at chase one: AlgorithmType CAMERA_ALGORITHM_CHASE_IDLE
 * (7).
 */
cIdleChaseAlgorithm::cIdleChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_IDLE;
}
#endif


//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_19cIdleChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys an idle chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cIdleChaseAlgorithm::~cIdleChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cIdleChaseAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the idle chase camera's rest drop (vtable slot 13, On Tour getRestDrop): always 0.
 *
 * @return 0
 */
float cIdleChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cIdleChaseAlgorithm_getRaceCamFinalPhaseData__FPvT0);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the idle chase camera: only clears DoPitchBlending (+0x10), so
 * doRaceCamFinalPhase skips pitch blending.
 *
 * @param other  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cIdleChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* other)
{
    other->DoPitchBlending = 0;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cIdleChaseAlgorithm_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.





/**
 * Runs one frame of the idle chase camera: the eye stays put and the view narrows as the rider moves away.
 *
 * After setupChaseData (cLookAtChaseAlgorithm_setupChaseData) sets CamTargetPos to the rider position (target slot 1) + Z * 13.5. When the
 * eye-to-target distance is positive, View = min(531.66 / distance, 1) * pi/4. Position is not changed.
 */
void cIdleChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    t4Vector* camTargetPos = (t4Vector*)(&CamTargetPos);
    t4Vector* eyePos = (t4Vector*)(&Position);
    *camTargetPos = Vec4Add(Target->getPosition(), Vec4ScaleOffsettable(&t4vect_ZAxis, 13.495581f));
    t4Vector eyeToTarget = Vec4Sub(*camTargetPos, *eyePos);
    float len = Vec4Length(eyeToTarget);
    if (0.0f < len) {
        View = MinOf(531.66046f / len, 1.0f) * 0.7853982f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cIdleChaseAlgorithm_snap);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.





// PORT: PS2-only VU0 inline asm (vector plus vector at pointer).
static inline t4Vector cmAddP_1848(const t4Vector& a, const t4Vector* b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "o"(*b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x + b->x;
    r.y = a.y + b->y;
    r.z = a.z + b->z;
    r.w = a.w + b->w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Snaps the idle chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with slot 7 of the rider's +0x6C0 interface (Target->Rider). On a match puts Position at the rider
 * position (target slot 1) + Z * 100.05 + the X axis (t4vect_XAxis), then runs the look-at chase snap,
 * setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cIdleChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex())
    {
        Position = cmAddP_1848(Vec4Add(Target->getPosition(), Vec4ScaleOffsettable(&t4vect_ZAxis,
                100.05f)), &t4vect_XAxis);
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif
