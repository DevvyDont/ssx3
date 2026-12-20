// Host platform layer: plat/gfx, the frame pacer (see framepace.h; docs/port/FRAMERATE.md). Never compiled by the PS2
// build.
#include <malloc.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "framepace.h"
#include "gfxdraw.h"
#include "xxh3.h"
#include "../plat/eekernel.h"
#include "../plat/hostlog.h"
#include "../plat/input.h"
#include "../plat/perf.h"
#include "../plat/settings.h"
#include "../plat/window.h"

namespace {

enum {
    kMaxTicksBetween = 4,           ///< a longer gap between two kept ticks (a hitch, a load): no interpolation
    kMinIntervalNs = 200000,        ///< fps = uncapped: at most 5000 pictures a second (no loop of empty pictures)
    kMaxCostNs = 4000000,           ///< the most one picture counts in the cost estimate (frame dumps take longer)
    kOtherQuiet = 2                 ///< no picture within ~2 ms (2 << 20 ns) of another thread's back-end call
};
const float kMaxStep = 600.0f;      ///< world units per tick the camera or a record may move and still be interpolated
const float kMinCosTurn = 0.9f;     ///< the camera may turn up to ~25 degrees per tick and still be interpolated
float sViewLeap = 0.0f;             ///< GfxPaceViewLeap: the frame being drawn's, until GfxPaceTakeViewLeap

int gMode = -1;                     ///< -1: not read; 0: native (one picture per tick); 1: paced (this tick's cap)
int gKeep;                          ///< round O2: the pacer has been paced this run (GfxPaceKeep: stays 1)
unsigned long long gIntervalNs;     ///< the least time between two pictures
int gVsync;                         ///< settings vsync: no more pictures than the display shows (PlatWindowRefreshRate)
int gSmooth = 1;                    ///< round O2: frame_smoothing: blend the two ticks (0: the newer tick's own)
int gSkip = 1;                      ///< round O2: native: one picture every gSkip ticks (background_fps under 60)
int gGameplay = 1;                  ///< round O2: a race, not paused (GfxPaceSetGameplay): fps, else menu_fps
unsigned int gGen = ~0u;            ///< the settings' generation last read
int gRenderThread = -1;             ///< round R1: settings render_thread (read once; -1: not yet)
int gRtCheck;                       ///< round R1: SSX3_RT_CHECK=1: the render thread's ownership rules checked
// round FP1: test switches, off by default (docs/port/RENDERTHREAD.md section 14)
int gStressUs;                      ///< SSX3_PACE_STRESS=US: random pauses of up to US us in the hand-over's windows
int gGuard;                         ///< SSX3_PACE_GUARD=1: guard bytes after the pacer's arrays; 2: + heap walks
// round FP2: a test switch, off by default (docs/port/FRAMERATE.md section 13)
unsigned long long gSlowPictureNs;  ///< SSX3_TEST_PICTURE_MS=MS[:F]: every picture takes at least MS ms (SlowPicture)
int gSlowPictureFrom;               ///< ... from pad frame F on, and never on a loading screen (SlowPicture)
int gSlowPictureLoads;              ///< round FP3: SSX3_TEST_PICTURE_LOADS=1: on loading screens too
// round SR: a test trace, off by default (SSX3_VIEW_TRACE; ViewTracePicture)
FILE* gViewTrace;                   ///< SSX3_VIEW_TRACE's file (0: off)
int gViewTraceRead;                 ///< SSX3_VIEW_TRACE read
int (*gViewTraceTag)(char* buf, int size);  ///< GfxPaceSetTraceTag's: a tick's own line (0: none)

/** Round SR: SSX3_VIEW_TRACE's file, opened at the first call (0: off). */
FILE* ViewTrace()
{
    if (!gViewTraceRead) {
        gViewTraceRead = 1;
        const char* path = getenv("SSX3_VIEW_TRACE");
        gViewTrace = path && *path ? fopen(path, "w") : 0;
    }
    return gViewTrace;
}

/**
 * Round SR (tests, tools/online/view_test.py), SSX3_VIEW_TRACE=file: what picture @p sub of tick @p l shows of the
 * riders (@p alpha between the older tick and it, @p between ticks apart), as the back end gets it. One line:
 * `P ns frame sub alpha between` (HostMonotonicNs), then `V` and the characters' view (world -> GS screen, row vectors,
 * 16 numbers), then per character drawn in it (its model data) `O owner vertices sx sy wx wy wz`: the mean of its
 * main-pass vertices on the screen (x / w, y / w: GS pixels, 640 x 448) and in the world. Every picture: native, paced,
 * main's or the render thread's (one fprintf a line: the stream's lock keeps lines whole).
 */
void ViewTracePicture(const sGfxDrawList& l, float alpha, int sub, int between)
{
    FILE* f = ViewTrace();
    if (!f)
        return;
    struct sAcc {
        const void* owner;
        int n;
        double sx, sy, wx, wy, wz;
    } acc[16];
    int na = 0, view = -1;
    for (int i = 0; i < l.mNumRecords; i++) {
        const sGfxRecord& r = l.mRecords[i];
        if (r.mCharPass != 1 || !r.mMeshVertices || r.mNumMeshVertices <= 0 || r.mView < 0 || r.mView >= l.mNumViews)
            continue;
        if (view < 0)
            view = r.mView;
        if (r.mView != view)
            continue;
        int k = 0;
        while (k < na && acc[k].owner != r.mOwner)
            k++;
        if (k == na) {
            if (na == 16)
                continue;
            memset(&acc[na], 0, sizeof acc[na]);
            acc[na++].owner = r.mOwner;
        }
        const float (*c)[4] = l.mViews[view].mClip;     // characters are skinned in world space (mWorld identity)
        for (int j = 0; j < r.mNumMeshVertices; j++) {
            const sGfxModelVertex& v = r.mMeshVertices[j];
            float w = v.mX * c[0][3] + v.mY * c[1][3] + v.mZ * c[2][3] + c[3][3];
            if (!(w > 1e-3f))
                continue;
            acc[k].sx += (v.mX * c[0][0] + v.mY * c[1][0] + v.mZ * c[2][0] + c[3][0]) / w;
            acc[k].sy += (v.mX * c[0][1] + v.mY * c[1][1] + v.mZ * c[2][1] + c[3][1]) / w;
            acc[k].wx += v.mX, acc[k].wy += v.mY, acc[k].wz += v.mZ;
            acc[k].n++;
        }
    }
    if (view < 0)
        view = l.mNumViews > 0 ? 0 : -1;
    char line[2048];
    int n = snprintf(line, sizeof line, "P %llu %d %d %.4f %d V", HostMonotonicNs(), l.mFrame, sub, alpha, between);
    for (int j = 0; j < 16 && n < (int)sizeof line; j++)
        n += snprintf(line + n, sizeof line - n, " %.7g", view >= 0 ? (&l.mViews[view].mClip[0][0])[j] : 0.0f);
    for (int k = 0; k < na && n < (int)sizeof line; k++) {
        const sAcc& a = acc[k];
        const double d = a.n > 0 ? 1.0 / a.n : 0.0;
        n += snprintf(line + n, sizeof line - n, " O %p %d %.3f %.3f %.2f %.2f %.2f", a.owner, a.n, a.sx * d, a.sy * d,
                      a.wx * d, a.wy * d, a.wz * d);
    }
    if (n < (int)sizeof line - 1)
        fprintf(f, "%s\n", line);
}

/** Round SR, SSX3_VIEW_TRACE: at each tick's frame end (main), `T ns frame` and GfxPaceSetTraceTag's line. */
void ViewTraceTick(const sGfxDrawList& l)
{
    FILE* f = ViewTrace();
    char tag[1024];
    if (f && gViewTraceTag && gViewTraceTag(tag, sizeof tag) > 0)
        fprintf(f, "T %llu %d %s\n", HostMonotonicNs(), l.mFrame, tag);
}

/** Round R1: settings render_thread (SSX3_RENDER_THREAD), read once: pictures drawn by a host thread of its own. */
int RenderThreadWanted()
{
    if (gRenderThread < 0) {
        gRenderThread = PlatSettingInt("render_thread", 1) != 0;
        const char* check = getenv("SSX3_RT_CHECK");
        gRtCheck = check && *check && *check != '0';
    }
    return gRenderThread;
}

/**
 * Round FP2, the test switch SSX3_TEST_PICTURE_MS=MS[:F]: from pad frame F on (default 0), the picture the real back
 * end began drawing at @p startNs (HostMonotonicNs) ends no sooner than MS ms after it (a sleep after its EndFrame,
 * under the back end's lock as a slow Present is): a PC that cannot draw 60 pictures a second, on any PC. Main
 * (native) or the render thread. Main holds the EE baton meanwhile, as in a blocked Present: while every picture is
 * slower than a tick main never waits for one, and the lower priority EE threads (the loaders) do not run. So not
 * while the game swaps modules (PlatAppLoading: a loading screen, cheap on a real PC; else the load never ends).
 * Round FP3: main now draws without the baton (HostGsWaitBegin), so the loaders run in a slow picture;
 * SSX3_TEST_PICTURE_LOADS=1 slows the loading screens' pictures too (a PC slow on every screen).
 */
void SlowPicture(unsigned long long startNs)
{
    if (!gSlowPictureNs || PlatInputFrame() < gSlowPictureFrom || (PlatAppLoading() && !gSlowPictureLoads))
        return;
    unsigned long long end = startNs + gSlowPictureNs, now = HostMonotonicNs();
    if (end > now)
        HostSleepNs(end - now);
}

/**
 * Round O2: a rate setting -> the least time between pictures: native (or empty, 0) 0, uncapped kMinIntervalNs,
 * 10..1000 that rate, monitor the display's refresh (0 when unknown); else @p bad.
 */
unsigned long long RateNs(const char* key, const char* v, unsigned long long bad)
{
    if (!v || !*v || !strcmp(v, "native") || !strcmp(v, "0"))
        return 0;
    if (!strcmp(v, "uncapped"))
        return kMinIntervalNs;
    if (!strcmp(v, "monitor")) {
        float hz = PlatWindowRefreshRate();
        return hz > 1.0f ? (unsigned long long)(1e9f / hz) : 0;
    }
    if (atoi(v) >= 1 && atoi(v) <= 1000)
        return 1000000000ull / (unsigned long long)atoi(v);
    HostLog("pace", "%s = %s: not a rate (native, uncapped, monitor or 10..1000)", key, v);
    return bad;
}

/**
 * The settings `fps` (SSX3_FPS: native, uncapped, or a picture rate 10..1000), and round O2's menu_fps (the front end
 * and the pause menu: no more than fps), background_fps (the window not focused) and frame_smoothing: this tick's
 * mode and cap, read again when the settings change and at each tick (the game's state, the focus). A cap at or below
 * the game's 59.94 Hz is native: one picture per tick (background_fps under it: one every gSkip ticks).
 */
void ReadMode()
{
    static unsigned long long sFps, sMenu, sBack;
    static int sBackSame, sMenuMonitor, sLogged = -1;
    if (gGen != PlatSettingsGeneration() || gMode < 0) {
        gGen = PlatSettingsGeneration();
        sFps = RateNs("fps", PlatSetting("fps"), 0);
        sMenuMonitor = !strcmp(PlatSetting("menu_fps"), "monitor");
        sMenu = sMenuMonitor ? 0 : RateNs("menu_fps", PlatSetting("menu_fps"), 0);
        sBackSame = !strcmp(PlatSetting("background_fps"), "same");
        sBack = sBackSame ? 0 : RateNs("background_fps", PlatSetting("background_fps"), 0);
        gVsync = PlatSettingInt("vsync", 1) != 0;
        gSmooth = PlatSettingInt("frame_smoothing", 1) != 0;
    }
    const unsigned long long tick = 16683333ull;    // the game's tick, 59.94 Hz
    unsigned long long cap = sFps;
    if (!gGameplay && cap) {
        unsigned long long menu = sMenuMonitor ? RateNs("menu_fps", "monitor", 0) : sMenu;
        cap = !menu ? (sMenuMonitor ? 0 : cap) : (menu > cap ? menu : cap);     // no more than fps
    }
    gSkip = 1;
    if (!PlatWindowFocused() && !sBackSame) {
        if (sBack == kMinIntervalNs)
            cap = kMinIntervalNs;
        else if (sBack >= tick)
            cap = 0, gSkip = (int)((sBack + tick / 2) / tick);
        else if (sBack > cap && cap)
            cap = sBack;
    }
    gMode = cap && cap < tick - tick / 64 ? 1 : 0;
    gIntervalNs = gMode ? cap : 0;
    int state = gMode ? (int)(1000000000ull / cap) : -gSkip;
    if (state != sLogged) {
        sLogged = state;
        if (gMode)
            HostLog("pace", "pictures between the ticks, interpolated: at most one per %.2f ms (%s%s)", cap / 1e6,
                    gGameplay ? "fps" : "menu_fps", PlatWindowFocused() ? "" : ", background_fps");
        else
            HostLog("pace", "one picture per tick%s", gSkip > 1 ? " every few ticks (background_fps)" : "");
    }
}

const int kGuardBytes = 32;         ///< round FP1, SSX3_PACE_GUARD: bytes after each array's last item
const unsigned char kGuardByte = 0xA7;

/**
 * Grows @p *array to hold @p n items of @p size bytes (SSX3_PACE_GUARD: and kGuardBytes guard bytes after the last).
 * @return 0 on no memory
 */
int Reserve(void** array, int* max, int n, int size)
{
    if (n <= *max)
        return 1;
    int want = n + n / 2 + 16;
    size_t bytes = (size_t)want * (size_t)size;
    void* p = realloc(*array, bytes + (gGuard ? kGuardBytes : 0));
    if (!p)
        return 0;
    if (gGuard)
        memset((char*)p + bytes, kGuardByte, kGuardBytes);
    *array = p;
    *max = want;
    return 1;
}

/**
 * Round FP1, SSX3_PACE_GUARD: @p array's guard bytes (after @p max items of @p size bytes) are intact, else fatal
 * (@p what names the array, @p where the check).
 */
void GuardCheck(const void* array, int max, int size, const char* what, const char* where)
{
    if (!gGuard || !array || max <= 0)
        return;
    const unsigned char* g = (const unsigned char*)array + (size_t)max * (size_t)size;
    for (int i = 0; i < kGuardBytes; i++)
        if (g[i] != kGuardByte)
            HostFatal("pace", "SSX3_PACE_GUARD: %s written past its end (%d items of %d bytes; byte %d after it is "
                      "0x%02X) at %s", what, max, size, i, g[i], where);
}

#if defined(_WIN32) && !defined(SSX3_RELEASE_BUILD)   // round AV: the heap walks are a development aid
extern "C" __declspec(dllimport) void* __stdcall GetProcessHeap(void);
extern "C" __declspec(dllimport) int __stdcall HeapValidate(void* heap, unsigned long flags, const void* mem);
const char* gHeapGood = "start";    ///< round FP1, SSX3_PACE_GUARD=2: the last heap walk that passed
#endif

/**
 * Round FP1, SSX3_PACE_GUARD=2 (Windows): the process heap (malloc's, the UCRT's) walked (HeapValidate) at @p where;
 * damage is fatal, naming the last walk that passed (on either thread): it was done in between. Only that heap: the
 * process's others (the driver's) may be unserialized, and a walk while their owner uses them reports damage that is
 * not there (or raises 0xC0000374 itself: 4 of round FP1's first 9 runs). Development builds only (round AV: a
 * release imports no HeapValidate; its SSX3_PACE_GUARD=2 checks the guard bytes alone).
 */
void GuardHeaps(const char* where)
{
#if defined(_WIN32) && !defined(SSX3_RELEASE_BUILD)
    if (gGuard < 2)
        return;
    if (!HeapValidate(GetProcessHeap(), 0, 0))
        HostFatal("pace", "SSX3_PACE_GUARD=2: the process heap is damaged at %s (the last walk that passed: %s)", where,
                  __atomic_load_n(&gHeapGood, __ATOMIC_ACQUIRE));
    __atomic_store_n(&gHeapGood, where, __ATOMIC_RELEASE);
#else
    (void)where;
#endif
}

/** Round FP1, SSX3_PACE_GUARD: the guard bytes of kept tick list @p d's arrays, at @p where. */
void GuardList(const sGfxDrawList& d, const char* where)
{
    GuardCheck(d.mVertices, d.mMaxVertices, sizeof(sGfxVertex), "a tick's vertices", where);
    GuardCheck(d.mDraws, d.mMaxDraws, sizeof(sGfxDraw), "a tick's draws", where);
    GuardCheck(d.mRecords, d.mMaxRecords, sizeof(sGfxRecord), "a tick's records", where);
    GuardCheck(d.mViews, d.mMaxViews, sizeof(sGfxView), "a tick's views", where);
    GuardCheck(d.mPasses, d.mMaxPasses, sizeof(sGfxPass), "a tick's passes", where);
    GuardCheck(d.mZSamples, d.mMaxZSamples, sizeof(sGfxZSample), "a tick's depth reads", where);
    GuardCheck(d.mProjs, d.mMaxProjs, sizeof(sGfxProj), "a tick's projections", where);
    GuardCheck(d.mFx, d.mMaxFx, sizeof(sGfxFx), "a tick's effects", where);
    GuardCheck(d.mFxData, d.mMaxFxData, 1, "a tick's effect data", where);
}

/**
 * Round FP1, SSX3_PACE_STRESS=US: a random pause of up to US microseconds (on about half the calls), so the two
 * threads' steps around the hand-over interleave in more ways than they do at full speed.
 */
void Stress()
{
    if (gStressUs <= 0)
        return;
    static __thread unsigned int s;
    if (!s)
        s = (unsigned int)(HostMonotonicNs() ^ (unsigned long long)(size_t)&s) | 1u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    if (s & 1)
        HostSleepNs((unsigned long long)((s >> 1) % (unsigned int)gStressUs) * 1000ull);
}

/** @p n items of @p size bytes from @p src into @p *array. @return 0 on no memory */
int CopyArray(void** array, int* max, const void* src, int n, int size)
{
    if (!Reserve(array, max, n, size))
        return 0;
    if (n > 0)
        memcpy(*array, src, (size_t)n * (size_t)size);
    return 1;
}

/** A kept tick: a copy of the frame's draw list (its records still point into the caches and the frame arena). */
struct sTick {
    sGfxDrawList mList;
    unsigned long long mSubmitNs;   ///< when DrawFrame handed it over (HostMonotonicNs)
    unsigned long long mVblank;     ///< HostVblankCount then
    // round R1: what the render thread needs of this tick's pacing (main's values when it was published)
    unsigned long long mPeriodNs;   ///< HostVblankPeriodNs
    unsigned long long mIntervalNs; ///< gIntervalNs
    int mVsync, mSmooth;            ///< gVsync, gSmooth
    unsigned int mSeq;              ///< the publication's number (mPubSeq)
};

/** One interpolated record of the newer tick: its object matrix, or its skinned vertices into mOut. */
struct sRecordLerp {
    int mRecord;
    float mWorldA[4][4], mWorldB[4][4];
    const sGfxModelVertex* mVertsA;
    const sGfxModelVertex* mVertsB;
    int mNumVerts;
    int mOutFirst;                  ///< characters: the first of its vertices in mOut; else -1
    /**
     * Round J1: a shadow projector pass (sGfxRecord::mPaceVertices): only its UVs are lerped. Its positions are its
     * patch's, which the pass must meet exactly (Z test GEQUAL); lerped in float they moved by an ulp now and then,
     * and the shadow was gone from that picture.
     */
    int mUvOnly;
};

/** One interpolated 3D view of the newer tick. */
struct sViewLerp {
    int mView;
    float mClipA[4][4], mClipB[4][4];
};

/** Round FX1: one immediate projection of the newer tick that moves (sGfxDraw::mProj). */
struct sProjLerp {
    float mA[4][4], mB[4][4];       ///< the two ticks' screen-world matrices (sGfxProj)
    double mInvB[4][4];             ///< inv(mB x GfxScreenToClip): the newer tick's clip -> world
    float mNow[4][4];               ///< the picture's screen-world matrix (draw)
    float mR[4][4];                 ///< the picture's re-projection: inv(clip B) x clip(now)
};

/** Round FX1: a draw changed for one picture (a regenerated effect), put back after it. */
struct sDrawSave {
    int mDraw, mFirst, mNum;
};

/** @p m x GfxScreenToClip in double: a screen-world matrix's world -> clip. */
void ClipOf(const float m[4][4], double out[4][4])
{
    float t[4][4];
    GfxScreenToClip(t);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            out[i][j] = (double)m[i][0] * t[0][j] + (double)m[i][1] * t[1][j] + (double)m[i][2] * t[2][j]
                        + (double)m[i][3] * t[3][j];
}

/** The inverse of @p m (Gauss-Jordan, partial pivoting). @return 0 when singular */
int Invert4(const double m[4][4], double out[4][4])
{
    double a[4][8];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            a[i][j] = m[i][j], a[i][j + 4] = i == j ? 1.0 : 0.0;
    for (int c = 0; c < 4; c++) {
        int p = c;
        for (int r = c + 1; r < 4; r++)
            if (fabs(a[r][c]) > fabs(a[p][c]))
                p = r;
        if (fabs(a[p][c]) < 1e-30)
            return 0;
        for (int j = 0; p != c && j < 8; j++) {
            double x = a[c][j];
            a[c][j] = a[p][j], a[p][j] = x;
        }
        double k = 1.0 / a[c][c];
        for (int j = 0; j < 8; j++)
            a[c][j] *= k;
        for (int r = 0; r < 4; r++) {
            double f = a[r][c];
            if (r == c || f == 0.0)
                continue;
            for (int j = 0; j < 8; j++)
                a[r][j] -= f * a[c][j];
        }
    }
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            out[i][j] = a[i][j + 4];
    return 1;
}

/** @p inv x clip(@p now) (double, then float): a clip-space vertex of one projection to the picture's. */
void Reprojection(const double inv[4][4], const float now[4][4], float r[4][4])
{
    double c[4][4];
    ClipOf(now, c);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i][j] = (float)(inv[i][0] * c[0][j] + inv[i][1] * c[1][j] + inv[i][2] * c[2][j] + inv[i][3] * c[3][j]);
}

/** @p v's position x @p r (row vectors); a vertex at the far plane (z = w: a trail's depth pass) stays there. */
void Reproject(sGfxVertex* v, const sGfxVertex& s, const float r[4][4])
{
    float x = s.mX, y = s.mY, z = s.mZ, w = s.mW;
    v->mX = x * r[0][0] + y * r[1][0] + z * r[2][0] + w * r[3][0];
    v->mY = x * r[0][1] + y * r[1][1] + z * r[2][1] + w * r[3][1];
    v->mW = x * r[0][3] + y * r[1][3] + z * r[2][3] + w * r[3][3];
    v->mZ = z == w ? v->mW : x * r[0][2] + y * r[1][2] + z * r[2][2] + w * r[3][2];
}

/** The camera of a view's clip matrix (row vectors): the eye (where x = y = w = 0) and the forward axis (+w). */
int ViewEye(const float m[4][4], float eye[3], float fwd[3])
{
    // x M[.][j] + y M[.][j] + z M[.][j] = -M[3][j] for the columns j = 0 (x), 1 (y), 3 (w)
    const int col[3] = {0, 1, 3};
    float a[3][3], b[3];
    for (int r = 0; r < 3; r++) {
        for (int i = 0; i < 3; i++)
            a[r][i] = m[i][col[r]];
        b[r] = -m[3][col[r]];
    }
    float det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0])
                + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);
    float len = sqrtf(m[0][3] * m[0][3] + m[1][3] * m[1][3] + m[2][3] * m[2][3]);
    if (fabsf(det) < 1e-12f || len < 1e-12f)
        return 0;                   // orthographic, or degenerate
    for (int k = 0; k < 3; k++) {
        float t[3][3];
        memcpy(t, a, sizeof t);
        for (int r = 0; r < 3; r++)
            t[r][k] = b[r];
        eye[k] = (t[0][0] * (t[1][1] * t[2][2] - t[1][2] * t[2][1]) - t[0][1] * (t[1][0] * t[2][2] - t[1][2] * t[2][0])
                  + t[0][2] * (t[1][0] * t[2][1] - t[1][1] * t[2][0])) / det;
    }
    for (int i = 0; i < 3; i++)
        fwd[i] = m[i][3] / len;
    return 1;
}

/** The distance between two points. */
float Dist3(const float a[3], const float b[3])
{
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return sqrtf(x * x + y * y + z * z);
}

/** Round N8: @p p through @p m (row vectors, (x w, y w, -, w)): @p x, @p y; @return 0 behind the eye. */
int MarkProject(const float m[4][4], const float p[3], float* x, float* y)
{
    float w = p[0] * m[0][3] + p[1] * m[1][3] + p[2] * m[2][3] + m[3][3];
    if (!(w > 1e-3f))
        return 0;
    *x = (p[0] * m[0][0] + p[1] * m[1][0] + p[2] * m[2][0] + m[3][0]) / w;
    *y = (p[0] * m[0][1] + p[1] * m[1][1] + p[2] * m[2][1] + m[3][1]) / w;
    return 1;
}

/**
 * Round N8: whether world mark @p a of the older tick is @p b's own a tick earlier: the point moved at most
 * @p maxStep and the camera neither jumped nor turned more than the views may (a cut: the mark stays put).
 */
int MarkPairsAt(const sGfxWorldMark& a, const sGfxWorldMark& b, float maxStep)
{
    float ea[3], fwa[3], eb[3], fwb[3];
    return Dist3(a.mAnchor, b.mAnchor) <= maxStep && ViewEye(a.mToLayout, ea, fwa) && ViewEye(b.mToLayout, eb, fwb)
           && Dist3(ea, eb) <= maxStep && fwa[0] * fwb[0] + fwa[1] * fwb[1] + fwa[2] * fwb[2] >= kMinCosTurn;
}

/** MarkPairsAt for two kGfxFxWorldMark entries (their states whole). */
int MarkPairs(const sGfxFx& fa, const unsigned char* dataA, const sGfxFx& fb, const unsigned char* dataB,
              float maxStep)
{
    if (fa.mSize != (int)sizeof(sGfxWorldMark) || fb.mSize != (int)sizeof(sGfxWorldMark))
        return 0;
    return MarkPairsAt(*(const sGfxWorldMark*)(dataA + fa.mData), *(const sGfxWorldMark*)(dataB + fb.mData),
                       maxStep);
}

/**
 * Round F2: whether flare sprite @p fa of the older tick is @p fb's a tick earlier: the same factor, and their suns'
 * marks pair (MarkPairsAt: the sun's point follows the eye, so a cut snaps it).
 */
int FlarePairs(const sGfxFx& fa, const unsigned char* dataA, const sGfxFx& fb, const unsigned char* dataB,
               float maxStep)
{
    if (fa.mSize != (int)sizeof(sGfxFlare) || fb.mSize != (int)sizeof(sGfxFlare))
        return 0;
    const sGfxFlare& a = *(const sGfxFlare*)(dataA + fa.mData);
    const sGfxFlare& b = *(const sGfxFlare*)(dataB + fb.mData);
    return a.mFactor == b.mFactor && MarkPairsAt(a.mMark, b.mMark, maxStep);
}

/**
 * Round N8: how far world mark @p b's draws move in the picture at @p alpha (clip x / w and y / w: @p dx, @p dy): the
 * point between the two ticks' anchors through the matrix between theirs, less @p b's own place (0 at alpha 1).
 * @return 0 when either point is behind the eye (the draws stay put)
 */
int MarkShift(const sGfxWorldMark& a, const sGfxWorldMark& b, float alpha, float* dx, float* dy)
{
    const float k = 1.0f - alpha;
    float p[3], m[4][4], x, y, xb, yb;
    for (int e = 0; e < 3; e++)
        p[e] = a.mAnchor[e] * k + b.mAnchor[e] * alpha;
    for (int j = 0; j < 16; j++)
        (&m[0][0])[j] = (&a.mToLayout[0][0])[j] * k + (&b.mToLayout[0][0])[j] * alpha;
    if (!MarkProject(m, p, &x, &y) || !MarkProject(b.mToLayout, b.mAnchor, &xb, &yb) || !(b.mLayoutW > 0.0f)
        || !(b.mLayoutH > 0.0f))
        return 0;
    *dx = (x - xb) * 2.0f / b.mLayoutW;
    *dy = (yb - y) * 2.0f / b.mLayoutH;     // the layout's y runs down, clip y up
    return 1;
}

/** Round F2: @p a to @p b at @p alpha (k = 1 - alpha), rounded: a GS unit between the ticks'. */
int LerpGs(int a, int b, float k, float alpha)
{
    return (int)lrintf((float)a * k + (float)b * alpha);
}

/**
 * Round F2: full-screen pass @p p of the newer tick at @p alpha after its older tick's @p a (the same kind and view):
 * the settings the world painter blends tick by tick (fog colour and table, tint, glow strengths) between the two;
 * the glow's buffer size stays @p p's.
 */
void LerpPass(const sGfxPass& a, sGfxPass* p, float alpha)
{
    const float k = 1.0f - alpha;
    for (int c = 0; c < 3; c++) {
        p->mFogColour[c] = LerpGs(a.mFogColour[c], p->mFogColour[c], k, alpha);
        p->mTintColour[c] = LerpGs(a.mTintColour[c], p->mTintColour[c], k, alpha);
        p->mTintFill[c] = LerpGs(a.mTintFill[c], p->mTintFill[c], k, alpha);
    }
    for (int i = 0; i < 256; i++)
        p->mFogAlpha[i] = (unsigned char)LerpGs(a.mFogAlpha[i], p->mFogAlpha[i], k, alpha);
    p->mGlowSrcScale = LerpGs(a.mGlowSrcScale, p->mGlowSrcScale, k, alpha);
    p->mGlowMinGrey = LerpGs(a.mGlowMinGrey, p->mGlowMinGrey, k, alpha);
    p->mGlowMod = LerpGs(a.mGlowMod, p->mGlowMod, k, alpha);
    p->mGlowCopy = LerpGs(a.mGlowCopy, p->mGlowCopy, k, alpha);
    p->mGlowDstScale = LerpGs(a.mGlowDstScale, p->mGlowDstScale, k, alpha);
    for (int i = 0; i < 4; i++)
        p->mGlowAlpha[i] = LerpGs(a.mGlowAlpha[i], p->mGlowAlpha[i], k, alpha);
    p->mGlowJitter = a.mGlowJitter * k + p->mGlowJitter * alpha;
}

/** SSX3_PACE_FLARES=0 (round F2): the sun's flare as the newer tick's (read once). */
int FlaresPaced()
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* e = getenv("SSX3_PACE_FLARES");
        sOn = !e || *e != '0';
    }
    return sOn;
}

/** SSX3_PACE_PASSES=0 (round F2): the full-screen passes and the display copy as the newer tick's (read once). */
int PassesPaced()
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* e = getenv("SSX3_PACE_PASSES");
        sOn = !e || *e != '0';
    }
    return sOn;
}

/** The key a record is matched by between two ticks (its owner, what it draws, its pass). */
unsigned int RecordHash(const sGfxRecord& r)
{
    unsigned int h = 2166136261u;
    const unsigned int w[6] = {(unsigned int)r.mKind, (unsigned int)(unsigned long)r.mOwner,
                               (unsigned int)(unsigned long)r.mSource, (unsigned int)(unsigned long)r.mMeshIndices,
                               r.mId, (unsigned int)r.mCharPass};
    for (int i = 0; i < 6; i++)
        h = (h ^ w[i]) * 16777619u;
    return h ^ (h >> 15);
}

/** 1 when @p a and @p b have the same RecordHash key (the same owner, source, indices, id, kind and pass). */
int SameKey(const sGfxRecord& a, const sGfxRecord& b)
{
    return a.mKind == b.mKind && a.mOwner == b.mOwner && a.mSource == b.mSource && a.mMeshIndices == b.mMeshIndices
           && a.mId == b.mId && a.mCharPass == b.mCharPass;
}

/** Whether a record can move between ticks: a model's box or mesh, or a character's, with an owner. */
int Movable(const sGfxRecord& r)
{
    return r.mOwner && (r.mKind == kGfxRecordModel || r.mKind == kGfxRecordMesh);
}

/**
 * The pacer: a back end in front of the real one. The game's frames (EndFrame) are kept, the last two of them; the
 * kernel's presenter draws pictures from them through the real back end. Every other call passes through.
 */
class cGfxPaceBackend : public cGfxBackend {
public:
    explicit cGfxPaceBackend(cGfxBackend* real);
    virtual ~cGfxPaceBackend();
    virtual void CreateTexture(int id, int width, int height, const unsigned char* rgba, int levels, float lodK)
    {
        Lock l(this);
        noteOther();
        mReal->CreateTexture(id, width, height, rgba, levels, lodK);
    }
    virtual void DestroyTexture(int id)
    {
        Lock l(this);
        noteOther();
        mReal->DestroyTexture(id);
    }
    virtual void BeginFrame(const sGfxDrawList& list) { (void)list; }
    virtual void Draw(const sGfxDrawList& list) { (void)list; }
    virtual void EndFrame(const sGfxDrawList& list);
    virtual int ZSampleResult(const void* key, int* visible, int* total)
    {
        if (mThreadOn)              // round R1: the back ends keep their answers under a lock of their own
            return mReal->ZSampleResult(key, visible, total);
        Lock l(this);
        return mReal->ZSampleResult(key, visible, total);
    }
    virtual void CreateTarget(int id, int width, int height)
    {
        Lock l(this);
        noteOther();
        mReal->CreateTarget(id, width, height);
    }
    virtual int CreateReplacement(int id, const unsigned char* file, unsigned int size, int dds, int gsWidth,
                                  int gsHeight, float lodK)
    {
        Lock l(this);
        noteOther();
        return mReal->CreateReplacement(id, file, size, dds, gsWidth, gsHeight, lodK);
    }

    /** The presenter's next picture time (sHostPresenter::next). */
    unsigned long long NextNs() const;
    /**
     * Draws and presents one picture now, when it can be done by @p deadlineNs, waiting for the display until
     * @p untilNs at most; @p mayRunLate: see sHostPresenter::present.
     */
    int Present(unsigned long long untilNs, unsigned long long deadlineNs, int mayRunLate);
    /** GfxPaceDrop. */
    void Drop();
    /** Round R1: the render thread's body (RenderMain). */
    void RenderLoop();
    /** Round R1: at exit: stops the render thread after its picture (at most 0.5 s), unless called on it. */
    void StopThread();
    /** Round R1: the render thread runs (set once by main, before it starts). */
    int ThreadOn() const { return mThreadOn; }
    /**
     * Round R1, SSX3_RT_CHECK: called where the frame arena or a cache frees what drawn frames point into (after the
     * newest publication): the render thread must hold no tick older than the one published before it.
     */
    void CheckFree(const char* what);

private:
    /**
     * The real back end is shared: the presenter draws on main while it waits for the baton, when another EE thread
     * may run and upload a texture (the loader). Every call into it holds this. The presenter gives way: it does not
     * start a picture while another thread waits for the lock (that thread holds the baton main is waiting for).
     */
    struct Lock {
        explicit Lock(cGfxPaceBackend* b) : mB(b)
        {
            __atomic_add_fetch(&b->mWaiting, 1, __ATOMIC_SEQ_CST);
            pthread_mutex_lock(&b->mMutex);
            __atomic_sub_fetch(&b->mWaiting, 1, __ATOMIC_SEQ_CST);
        }
        ~Lock() { pthread_mutex_unlock(&mB->mMutex); }
        cGfxPaceBackend* mB;
    };

    void restoreNewer();
    void noteOther();
    unsigned long long giveWay(unsigned long long startNs);
    void drawOwn(float alpha);
    void match();
    void matchImmediate(const sGfxDrawList& a, sGfxDrawList& b, float maxStep);
    void matchPasses(const sGfxDrawList& a, const sGfxDrawList& b);
    void moveImmediate(sGfxDrawList& b, float alpha);
    void traceFx(const sGfxDrawList& b, float alpha);
    void traceSnowFlare(const sGfxDrawList& b, float alpha);
    void draw(float alpha);
    void log(const sGfxDrawList& list, int pictures);
    unsigned long long intervalNs() const;
    void scheduleNext(unsigned long long startNs);
    int copyTick(sTick& t, const sGfxDrawList& list);
    // round R1: the render thread (docs/port/RENDERTHREAD.md)
    int startThread();
    void publish(const sGfxDrawList& list, unsigned long long now);
    void take();
    unsigned long long picture();
    void dropSync();
    void checkRender(const char* what) const;
    void checkPicture();
    unsigned long long olderHash() const;
    void guardRender(const char* where);

    cGfxBackend* mReal;
    pthread_mutex_t mMutex;
    int mWaiting;                   ///< threads waiting for mMutex (Lock)
    unsigned int mOtherMs;          ///< when another thread last used the back end (HostMonotonicNs >> 20, ~1 ms)
    unsigned int mEeOtherMs;        ///< round FP3: ... an EE thread other than main (a load's uploads), likewise
    unsigned long long mPictureNs;  ///< round FP3: main's last picture's cost (giveWay)
    int mStripFrame, mStripCount;   ///< SSX3_PACE_STRIP=F:N
    sTick mTicks[3];                ///< round R1: three (main copies into the one the render thread cannot hold)
    int mNewer;                     ///< mTicks[mNewer] is the newer tick, mTicks[mOlder] the older
    int mOlder;
    int mHave;                      ///< ticks kept since the start or the last Drop (0, 1, 2 = both)
    // round R1: the render thread and the hand-over (mHand guards mPub*, mTakenSeq, mDropReq, mStop, mStopped,
    // and the render side's switch of mNewer / mOlder / mHave in take)
    pthread_t mThread;
    int mThreadOn;                  ///< the render thread runs (main sets it before the thread starts)
    pthread_mutex_t mHand;
    pthread_cond_t mHandCv;
    int mPubNewer, mPubOlder;       ///< the slots of the latest two publications (-1: none)
    unsigned int mPubSeq, mTakenSeq;    ///< publications made, and the newest the render thread took
    int mDropReq, mStop, mStopped;
    unsigned int mHeldOlderSeq;     ///< the publication number of the render thread's older tick (mHave == 2)
    unsigned long long mPeriodNs, mTickIntervalNs;  ///< the newer tick's pacing values (render side)
    int mTickVsync, mTickSmooth;
    int mOwed;                      ///< the newer tick has had no picture yet: one is drawn even while others upload
    unsigned long long mOlderHash;  ///< SSX3_RT_CHECK: the older tick's arrays when taken
    unsigned int mFenceWaits;       ///< main waited for the render thread to take the last tick (count, time)
    unsigned long long mFenceNs, mFenceMaxNs;
    int mTicksBetween;              ///< vblanks between the two (1; 2 at the game's 30 fps lock)
    sRecordLerp* mRecords;
    int mNumRecords, mMaxRecords;
    sViewLerp* mViews;
    int mNumViews, mMaxViews;
    sGfxModelVertex* mOut;          ///< the characters' interpolated vertices
    int mNumOut, mMaxOut;
    // round FX1: the immediate draws
    sProjLerp* mProjLerps;          ///< the newer tick's moving projections
    int mNumProjLerps, mMaxProjLerps;
    int* mProjMap;                  ///< per projection of the newer tick: its mProjLerps entry, or -1
    int mMaxProjMap;
    int* mFxPair;                   ///< per fx of the newer tick: the older tick's partner, or -1
    int mMaxFxPair;
    int* mFxDrawA;                  ///< per fx of the older tick: its draw
    int mMaxFxDrawA;
    int* mFxDrawB;                  ///< per fx of the newer tick: its draw
    int mMaxFxDrawB;
    unsigned char* mFxUsed;         ///< round J1: per fx of the older tick: a strip already paired
    int mMaxFxUsed;
    double (*mInvA)[4][4];          ///< per projection of the older tick: inv(its clip), when mInvAOk
    unsigned char* mInvAOk;
    int mMaxInvA, mMaxInvAOk;
    int mNumFxPair;                 ///< b.mNumFx when mFxPair is this tick's, else 0
    sGfxVertex* mPic;               ///< the picture's vertices: the newer tick's, moved; regenerated effects after
    int mMaxPic, mPicNeed;          ///< mPicNeed: 0 when nothing moves (the tick's own vertices are drawn)
    int mPicVertices;               ///< the newer tick's vertex count while a picture draws from mPic
    sDrawSave* mSaves;
    int mNumSaves, mMaxSaves;
    unsigned char* mSnow;           ///< round F2: a snow box's state at the picture (GfxSnowAt)
    int mMaxSnow;
    int* mPassPair;                 ///< round F2: per full-screen pass of the newer tick, the older tick's, or -1
    sGfxPass* mPassSave;            ///< ... and the newer tick's own while a picture draws them lerped
    int mMaxPassPair, mMaxPassSave, mNumPassPairs;
    int mLogProjs, mLogFx, mLogPasses;
    int* mHash;                     ///< the older tick's records by RecordHash (open addressing, -1 empty)
    int mHashSize;
    unsigned char* mUsed;           ///< the older tick's records already matched
    int mMaxUsed;
    unsigned long long mLastPresentNs;
    unsigned long long mDueNs;      ///< round R2: when the next picture is due (the cadence of intervalNs)
    unsigned long long mCostNs;     ///< what a picture takes (draw and present), a running estimate
    int mLogSkipped;                ///< pictures not drawn: no time before the tick
    int mSubFrame;                  ///< pictures since the newer tick came
    // SSX3_PACE_LOG=N (ticks) and SSX3_PACE_TRACE=file
    int mLogEvery, mLogTicks, mLogPictures, mLogMin, mLogMax, mLogSnapViews, mLogLerpViews, mLogWorlds, mLogChars;
    int mLogDropped;
    unsigned long long mLogMaxGapNs, mLogStartNs;
    double mLogCopyBytes;
    FILE* mTrace;
};

cGfxPaceBackend* gPacer;
extern const sHostPresenter kPresenter;    ///< (below) round O2: set when the pacer first paces

cGfxPaceBackend::cGfxPaceBackend(cGfxBackend* real)
    : mReal(real), mNewer(0), mOlder(1), mHave(0), mTicksBetween(1), mRecords(0), mNumRecords(0), mMaxRecords(0),
      mViews(0), mNumViews(0), mMaxViews(0), mOut(0), mNumOut(0), mMaxOut(0), mHash(0), mHashSize(0), mUsed(0),
      mMaxUsed(0), mLastPresentNs(0), mDueNs(0), mCostNs(1000000), mLogSkipped(0), mSubFrame(0), mLogTicks(0),
      mLogPictures(0), mLogMin(1 << 30), mLogMax(0), mLogSnapViews(0),
      mLogLerpViews(0), mLogWorlds(0), mLogChars(0), mLogDropped(0), mLogMaxGapNs(0), mLogStartNs(0),
      mLogCopyBytes(0.0), mTrace(0)
{
    mProjLerps = 0, mNumProjLerps = mMaxProjLerps = 0;
    mProjMap = mFxPair = mFxDrawA = mFxDrawB = 0;
    mMaxProjMap = mMaxFxPair = mMaxFxDrawA = mMaxFxDrawB = 0;
    mFxUsed = 0, mMaxFxUsed = 0;
    mInvA = 0, mInvAOk = 0, mMaxInvA = mMaxInvAOk = mNumFxPair = 0;
    mPic = 0, mMaxPic = mPicNeed = mPicVertices = 0;
    mSaves = 0, mNumSaves = mMaxSaves = 0;
    mSnow = 0, mMaxSnow = 0;
    mPassPair = 0, mPassSave = 0, mMaxPassPair = mMaxPassSave = mNumPassPairs = 0;
    mLogProjs = mLogFx = mLogPasses = 0;
    memset(mTicks, 0, sizeof mTicks);
    pthread_mutex_init(&mMutex, 0);
    pthread_mutex_init(&mHand, 0);
    pthread_cond_init(&mHandCv, 0);
    mThreadOn = 0;
    mPubNewer = mPubOlder = -1;
    mPubSeq = mTakenSeq = mHeldOlderSeq = 0;
    mDropReq = mStop = mStopped = 0;
    mPeriodNs = mTickIntervalNs = 0;
    mTickVsync = mTickSmooth = mOwed = 0;
    mOlderHash = 0;
    mFenceWaits = 0;
    mFenceNs = mFenceMaxNs = 0;
    mWaiting = 0;
    mOtherMs = 0;
    mEeOtherMs = 0;
    mPictureNs = 0;
    mStripFrame = -1;
    mStripCount = 0;
    const char* strip = getenv("SSX3_PACE_STRIP");
    if (strip && sscanf(strip, "%d:%d", &mStripFrame, &mStripCount) != 2)
        mStripFrame = -1;
    const char* every = getenv("SSX3_PACE_LOG");
    mLogEvery = every ? atoi(every) : 0;
    const char* trace = getenv("SSX3_PACE_TRACE");
    if (trace && *trace && !(mTrace = fopen(trace, "w")))
        HostLog("pace", "SSX3_PACE_TRACE: cannot write %s", trace);
    const char* stress = getenv("SSX3_PACE_STRESS");   // round FP1: the test switches (before any array grows)
    gStressUs = stress ? atoi(stress) : 0;
    const char* guard = getenv("SSX3_PACE_GUARD");
    gGuard = guard ? atoi(guard) : 0;
    if (gStressUs > 0 || gGuard > 0)
        HostLog("pace", "test switches: SSX3_PACE_STRESS=%d us, SSX3_PACE_GUARD=%d", gStressUs, gGuard);
    const char* slow = getenv("SSX3_TEST_PICTURE_MS");     // round FP2
    gSlowPictureNs = slow && atof(slow) > 0.0 ? (unsigned long long)(atof(slow) * 1e6) : 0;
    gSlowPictureFrom = slow && strchr(slow, ':') ? atoi(strchr(slow, ':') + 1) : 0;
    const char* loads = getenv("SSX3_TEST_PICTURE_LOADS");  // round FP3
    gSlowPictureLoads = loads && *loads && *loads != '0';
    if (gSlowPictureNs)
        HostLog("pace", "test switch SSX3_TEST_PICTURE_MS: every picture takes at least %.2f ms from pad frame %d%s",
                (double)gSlowPictureNs / 1e6, gSlowPictureFrom, gSlowPictureLoads ? ", loading screens too" : "");
}

cGfxPaceBackend::~cGfxPaceBackend()
{
    StopThread();
    for (int i = 0; i < 3; i++)
        GfxDrawListFree(&mTicks[i].mList);
    free(mRecords);
    free(mViews);
    free(mOut);
    free(mHash);
    free(mUsed);
    free(mProjLerps);
    free(mProjMap);
    free(mFxPair);
    free(mFxDrawA);
    free(mFxDrawB);
    free(mFxUsed);
    free(mInvA);
    free(mInvAOk);
    free(mPic);
    free(mSaves);
    free(mSnow);
    free(mPassPair);
    free(mPassSave);
    if (mTrace)
        fclose(mTrace);
    delete mReal;
    if (gPacer == this)
        gPacer = 0;                 // round FP1: StopAtExit and GfxPaceDrop find no freed pacer
}

/** Puts the newer tick's records and views back as the game made them (before it becomes the older one). */
void cGfxPaceBackend::restoreNewer()
{
    checkRender("restoreNewer");
    sGfxDrawList& b = mTicks[mNewer].mList;
    for (int i = 0; i < mNumRecords; i++) {
        sGfxRecord& r = b.mRecords[mRecords[i].mRecord];
        if (mRecords[i].mOutFirst >= 0)
            r.mMeshVertices = mRecords[i].mVertsB;
        else
            memcpy(r.mWorld, mRecords[i].mWorldB, sizeof r.mWorld);
    }
    for (int i = 0; i < mNumViews; i++)
        memcpy(b.mViews[mViews[i].mView].mClip, mViews[i].mClipB, sizeof mViews[i].mClipB);
    mNumRecords = mNumViews = mNumOut = 0;
}

/** What moves between the two ticks: the views (the camera) and the movable records found in both. */
void cGfxPaceBackend::match()
{
    checkRender("match");
    const sGfxDrawList& a = mTicks[mOlder].mList;
    sGfxDrawList& b = mTicks[mNewer].mList;
    mNumRecords = mNumViews = mNumOut = 0;
    mNumProjLerps = mPicNeed = mNumPassPairs = 0;
    if (mHave < 2 || mTicksBetween > kMaxTicksBetween)
        return;
    const float maxStep = kMaxStep * (float)mTicksBetween;
    static int sImmediate = -1;         // SSX3_PACE_FX=0: the immediate draws as the newer tick's (F1's pictures)
    if (sImmediate < 0)
        sImmediate = !getenv("SSX3_PACE_FX") || atoi(getenv("SSX3_PACE_FX")) != 0;
    if (sImmediate)
        matchImmediate(a, b, maxStep);
    matchPasses(a, b);
    if (a.mNumViews == b.mNumViews && Reserve((void**)&mViews, &mMaxViews, b.mNumViews, sizeof(sViewLerp))) {
        for (int v = 0; v < b.mNumViews; v++) {
            float ea[3], fa[3], eb[3], fb[3];
            if (!memcmp(a.mViews[v].mClip, b.mViews[v].mClip, sizeof b.mViews[v].mClip))
                continue;
            if (!ViewEye(a.mViews[v].mClip, ea, fa) || !ViewEye(b.mViews[v].mClip, eb, fb)
                || Dist3(ea, eb) > maxStep + b.mViewLeap    // round T5F14: a catch-up's leap is no cut
                || fa[0] * fb[0] + fa[1] * fb[1] + fa[2] * fb[2] < kMinCosTurn) {
                mLogSnapViews++;
                continue;           // a cut
            }
            sViewLerp& l = mViews[mNumViews++];
            l.mView = v;
            memcpy(l.mClipA, a.mViews[v].mClip, sizeof l.mClipA);
            memcpy(l.mClipB, b.mViews[v].mClip, sizeof l.mClipB);
        }
    } else if (a.mNumViews != b.mNumViews) {
        mLogSnapViews++;
    }
    mLogLerpViews += mNumViews;
    // the older tick's movable records by key; a key drawn several times matches in order (the k-th to the k-th)
    int size = 64;
    while (size < 2 * a.mNumRecords)
        size *= 2;
    if (!Reserve((void**)&mHash, &mHashSize, size, sizeof(int)))
        return;
    if (!Reserve((void**)&mUsed, &mMaxUsed, a.mNumRecords, 1))
        return;
    memset(mHash, 0xFF, sizeof(int) * (size_t)size);
    memset(mUsed, 0, (size_t)a.mNumRecords);
    for (int i = 0; i < a.mNumRecords; i++) {
        if (!Movable(a.mRecords[i]))
            continue;
        unsigned int s = RecordHash(a.mRecords[i]) & (unsigned int)(size - 1);
        while (mHash[s] >= 0)
            s = (s + 1) & (unsigned int)(size - 1);
        mHash[s] = i;
    }
    int outTotal = 0;
    for (int i = 0; i < b.mNumRecords; i++) {
        const sGfxRecord& rb = b.mRecords[i];
        if (!Movable(rb))
            continue;
        int found = -1;
        for (unsigned int s = RecordHash(rb) & (unsigned int)(size - 1); mHash[s] >= 0;
             s = (s + 1) & (unsigned int)(size - 1)) {
            if (!mUsed[mHash[s]] && SameKey(a.mRecords[mHash[s]], rb)) {
                found = mHash[s];
                break;
            }
        }
        if (found < 0)
            continue;
        mUsed[found] = 1;
        const sGfxRecord& ra = a.mRecords[found];
        if (rb.mCharPass || rb.mPaceVertices) {
            if (ra.mNumMeshVertices != rb.mNumMeshVertices || rb.mNumMeshVertices <= 0 || !ra.mMeshVertices
                || !rb.mMeshVertices)
                continue;
            const sGfxModelVertex& va = ra.mMeshVertices[0];
            const sGfxModelVertex& vb = rb.mMeshVertices[0];
            float pa[3] = {va.mX, va.mY, va.mZ}, pb[3] = {vb.mX, vb.mY, vb.mZ};
            if (Dist3(pa, pb) > maxStep)
                continue;
        } else {
            if (!memcmp(ra.mWorld, rb.mWorld, sizeof rb.mWorld))
                continue;           // static
            if (Dist3(ra.mWorld[3], rb.mWorld[3]) > maxStep)
                continue;
        }
        if (!Reserve((void**)&mRecords, &mMaxRecords, mNumRecords + 1, sizeof(sRecordLerp)))
            return;
        sRecordLerp& l = mRecords[mNumRecords++];
        l.mRecord = i;
        memcpy(l.mWorldA, ra.mWorld, sizeof l.mWorldA);
        memcpy(l.mWorldB, rb.mWorld, sizeof l.mWorldB);
        l.mVertsA = ra.mMeshVertices;
        l.mVertsB = rb.mMeshVertices;
        l.mNumVerts = rb.mNumMeshVertices;
        l.mOutFirst = -1;
        l.mUvOnly = !rb.mCharPass && rb.mPaceVertices;
        if (rb.mCharPass || rb.mPaceVertices) {
            l.mOutFirst = outTotal;
            outTotal += rb.mNumMeshVertices;
            mLogChars++;
        } else {
            mLogWorlds++;
        }
    }
    if (!Reserve((void**)&mOut, &mMaxOut, outTotal, sizeof(sGfxModelVertex))) {
        for (int i = 0; i < mNumRecords; i++)
            if (mRecords[i].mOutFirst >= 0)
                mRecords[i].mOutFirst = -2;     // no memory: drawn as the newer tick
    }
    mNumOut = outTotal;
    for (int i = 0; i < mNumRecords; i++)
        if (mRecords[i].mOutFirst >= 0)
            b.mRecords[mRecords[i].mRecord].mMeshVertices = mOut + mRecords[i].mOutFirst;
}

/** Round FX1: @p v (clip) through @p inv (clip -> world): the world point, @return 0 at infinity. */
int ToWorld(const sGfxVertex& v, const double inv[4][4], float out[3])
{
    double p[4];
    for (int j = 0; j < 4; j++)
        p[j] = v.mX * inv[0][j] + v.mY * inv[1][j] + v.mZ * inv[2][j] + v.mW * inv[3][j];
    if (fabs(p[3]) < 1e-12)
        return 0;
    for (int j = 0; j < 3; j++)
        out[j] = (float)(p[j] / p[3]);
    return 1;
}

/**
 * Round F2: pairs each full-screen pass of the newer tick with the older tick's of the same kind and view rectangle,
 * in order (mPassPair; mNumPassPairs: how many, the display copy's change counting as one).
 */
void cGfxPaceBackend::matchPasses(const sGfxDrawList& a, const sGfxDrawList& b)
{
    mNumPassPairs = 0;
    if (!PassesPaced() || !Reserve((void**)&mPassPair, &mMaxPassPair, b.mNumPasses, sizeof(int)))
        return;
    for (int i = 0; i < b.mNumPasses; i++) {
        const sGfxPass& p = b.mPasses[i];
        int nth = 0;
        for (int j = 0; j < i; j++)
            nth += b.mPasses[j].mKind == p.mKind && !memcmp(b.mPasses[j].mRect, p.mRect, sizeof p.mRect);
        mPassPair[i] = -1;
        for (int j = 0; j < a.mNumPasses && mPassPair[i] < 0; j++)
            if (a.mPasses[j].mKind == p.mKind && !memcmp(a.mPasses[j].mRect, p.mRect, sizeof p.mRect) && nth-- == 0)
                mPassPair[i] = j;
        if (mPassPair[i] >= 0 && p.mKind != kGfxPassZSamples
            && memcmp(&a.mPasses[mPassPair[i]], &p, sizeof p))
            mNumPassPairs++;
        else
            mPassPair[i] = -1;          // the same both ticks (or nothing to lerp): drawn as it is
    }
    mNumPassPairs += memcmp(a.mPresent, b.mPresent, sizeof b.mPresent) != 0;
    mLogPasses += mNumPassPairs;
}

/**
 * Round FX1: the immediate draws' part of match. Each projection of the newer tick that moved is paired with the
 * nearest one of the older tick (a cut snaps, as for the views); each fx with the older tick's of the same kind and
 * key, in order. The newer tick's vertices are copied once into mPic, which the pictures change.
 */
void cGfxPaceBackend::matchImmediate(const sGfxDrawList& a, sGfxDrawList& b, float maxStep)
{
    mNumFxPair = 0;
    if (!Reserve((void**)&mProjMap, &mMaxProjMap, b.mNumProjs, sizeof(int))
        || !Reserve((void**)&mProjLerps, &mMaxProjLerps, b.mNumProjs, sizeof(sProjLerp))
        || !Reserve((void**)&mInvA, &mMaxInvA, a.mNumProjs, sizeof(double[4][4]))
        || !Reserve((void**)&mInvAOk, &mMaxInvAOk, a.mNumProjs, 1))
        return;
    if (a.mNumProjs > 0)
        memset(mInvAOk, 0, (size_t)a.mNumProjs);
    for (int j = 0; j < b.mNumProjs; j++) {
        mProjMap[j] = -1;
        const float(*mb)[4] = b.mProjs[j].mScreenWorld;
        int best = -1;
        double bestD = 0.0;
        for (int i = 0; i < a.mNumProjs; i++) {
            const float* p = &a.mProjs[i].mScreenWorld[0][0];
            const float* q = &mb[0][0];
            double d = 0.0, n = 1e-30;
            for (int k = 0; k < 16; k++)
                d += fabs((double)p[k] - q[k]), n += fabs((double)q[k]);
            if (best < 0 || d / n < bestD)
                best = i, bestD = d / n;
        }
        if (best < 0 || bestD == 0.0)
            continue;               // the same: drawn as the tick made it
        const float(*ma)[4] = a.mProjs[best].mScreenWorld;
        float ea[3], fa[3], eb[3], fb[3];
        if (!ViewEye(ma, ea, fa) || !ViewEye(mb, eb, fb) || Dist3(ea, eb) > maxStep
            || fa[0] * fb[0] + fa[1] * fb[1] + fa[2] * fb[2] < kMinCosTurn)
            continue;               // a cut, or no camera (2D)
        sProjLerp& l = mProjLerps[mNumProjLerps];
        double clip[4][4];
        ClipOf(mb, clip);
        if (!Invert4(clip, l.mInvB))
            continue;
        memcpy(l.mA, ma, sizeof l.mA);
        memcpy(l.mB, mb, sizeof l.mB);
        mProjMap[j] = mNumProjLerps++;
    }
    mLogProjs += mNumProjLerps;
    int extra = 0, pairs = 0;
    if (b.mNumFx > 0 && a.mNumFx > 0 && Reserve((void**)&mFxPair, &mMaxFxPair, b.mNumFx, sizeof(int))
        && Reserve((void**)&mFxDrawA, &mMaxFxDrawA, a.mNumFx, sizeof(int))
        && Reserve((void**)&mFxDrawB, &mMaxFxDrawB, b.mNumFx, sizeof(int))
        && Reserve((void**)&mFxUsed, &mMaxFxUsed, a.mNumFx, 1)) {
        mNumFxPair = b.mNumFx;
        memset(mFxUsed, 0, (size_t)a.mNumFx);
        for (int i = 0; i < a.mNumFx; i++)
            mFxDrawA[i] = -1;
        for (int i = 0; i < b.mNumFx; i++)
            mFxDrawB[i] = -1;
        for (int d = 0; d < a.mNumDraws; d++)
            if (a.mDraws[d].mFx >= 0 && a.mDraws[d].mFx < a.mNumFx)
                mFxDrawA[a.mDraws[d].mFx] = d;
        for (int d = 0; d < b.mNumDraws; d++)
            if (b.mDraws[d].mFx >= 0 && b.mDraws[d].mFx < b.mNumFx)
                mFxDrawB[b.mDraws[d].mFx] = d;
        for (int i = 0; i < b.mNumFx; i++) {
            const sGfxFx& f = b.mFx[i];
            if (f.mKind == kGfxFxStrip) {   // round J1: the older strip of its call site that it continues best
                int found = -1, most = 0;
                float best = 0.0f;
                for (int j = 0; j < a.mNumFx; j++) {
                    int n = 0;
                    float c = a.mFx[j].mKind != kGfxFxStrip || a.mFx[j].mKey != f.mKey || mFxUsed[j]
                                  ? -1.0f
                                  : GfxStripPairCost(a.mFx[j], a.mFxData + a.mFx[j].mData, f, b.mFxData + f.mData,
                                                     maxStep, &n);
                    if (c >= 0.0f && (found < 0 || c < best))
                        found = j, best = c, most = n;
                }
                mFxPair[i] = found;
                if (found >= 0) {
                    mFxUsed[found] = 1;
                    b.mFx[i].mMaxVertices = most;
                    extra += most;
                    pairs++;
                }
                continue;
            }
            if (f.mKind == kGfxFxFlare) {       // round F2: the older tick's sprite of the same place in the flare
                int found = -1;
                for (int j = 0; j < a.mNumFx && found < 0; j++)
                    if (a.mFx[j].mKind == kGfxFxFlare && a.mFx[j].mKey == f.mKey)
                        found = j;
                mFxPair[i] = found >= 0 && FlarePairs(a.mFx[found], a.mFxData, f, b.mFxData, maxStep) ? found : -1;
                pairs += mFxPair[i] >= 0;
                continue;
            }
            if (f.mKind == kGfxFxWorldMark) {   // round N8: the older tick's mark of the same key (its first draw)
                int found = -1;
                for (int j = 0; j < a.mNumFx && found < 0; j++)
                    if (a.mFx[j].mKind == kGfxFxWorldMark && a.mFx[j].mKey == f.mKey)
                        found = j;
                mFxPair[i] = found >= 0 && MarkPairs(a.mFx[found], a.mFxData, f, b.mFxData, maxStep) ? found : -1;
                pairs += mFxPair[i] >= 0;
                continue;
            }
            int nth = 0, found = -1;
            for (int j = 0; j < i; j++)
                nth += b.mFx[j].mKind == f.mKind && b.mFx[j].mKey == f.mKey;
            for (int j = 0; j < a.mNumFx && found < 0; j++)
                if (a.mFx[j].mKind == f.mKind && a.mFx[j].mKey == f.mKey && nth-- == 0)
                    found = j;
            mFxPair[i] = found;
            if (found < 0)
                continue;
            if (f.mKind == kGfxFxSilhouette) {
                int da = mFxDrawA[found], db = mFxDrawB[i];
                if (da < 0 || db < 0 || a.mDraws[da].mNumVertices != b.mDraws[db].mNumVertices)
                    mFxPair[i] = -1;
                else
                    pairs++;
                continue;
            }
            if (f.mKind != kGfxFxRibbonHead) {
                extra += f.mMaxVertices;
                pairs++;
                continue;
            }
            // a trail's head: both ends in world space, to see that it is the same trail (not a restart)
            int da = mFxDrawA[found], db = mFxDrawB[i];
            int pa = da >= 0 ? a.mDraws[da].mProj : -1, pb = db >= 0 ? b.mDraws[db].mProj : -1;
            mFxPair[i] = -1;
            if (pa < 0 || pb < 0 || pa >= a.mNumProjs || pb >= b.mNumProjs || a.mDraws[da].mNumVertices < 6
                || b.mDraws[db].mNumVertices < 6)
                continue;
            double ca[4][4], cb[4][4], ib[4][4];
            if (!mInvAOk[pa]) {
                ClipOf(a.mProjs[pa].mScreenWorld, ca);
                mInvAOk[pa] = (unsigned char)Invert4(ca, mInvA[pa]);
            }
            ClipOf(b.mProjs[pb].mScreenWorld, cb);
            float wa[3], wb[3];
            const sGfxVertex& va = a.mVertices[a.mDraws[da].mFirstVertex + a.mDraws[da].mNumVertices - 1];
            const sGfxVertex& vb = b.mVertices[b.mDraws[db].mFirstVertex + b.mDraws[db].mNumVertices - 1];
            if (mInvAOk[pa] && Invert4(cb, ib) && ToWorld(va, mInvA[pa], wa) && ToWorld(vb, ib, wb)
                && Dist3(wa, wb) <= maxStep) {
                mFxPair[i] = found;
                pairs++;
            }
        }
    }
    mLogFx += pairs;
    if ((mNumProjLerps == 0 && pairs == 0)
        || !Reserve((void**)&mPic, &mMaxPic, b.mNumVertices + extra, sizeof(sGfxVertex)))
        return;
    if (b.mNumVertices > 0)
        memcpy(mPic, b.mVertices, sizeof(sGfxVertex) * (size_t)b.mNumVertices);
    mPicNeed = 1;
}

/**
 * Round FX1: the immediate draws of the newer tick at @p alpha: re-projected to the picture's camera, the particle
 * effects regenerated at the picture's time after their vertices (GfxFxEval), a trail's newest pair moved between the
 * older tick's and the newer's. The list draws from mPic until draw puts it back.
 */
void cGfxPaceBackend::moveImmediate(sGfxDrawList& b, float alpha)
{
    const sGfxDrawList& a = mTicks[mOlder].mList;
    const float k = 1.0f - alpha;
    for (int i = 0; i < mNumProjLerps; i++) {
        sProjLerp& l = mProjLerps[i];
        for (int j = 0; j < 16; j++)
            (&l.mNow[0][0])[j] = (&l.mA[0][0])[j] * k + (&l.mB[0][0])[j] * alpha;
        Reprojection(l.mInvB, l.mNow, l.mR);
    }
    int tail = b.mNumVertices;
    for (int d = 0; d < b.mNumDraws; d++) {
        sGfxDraw& dr = b.mDraws[d];
        if (dr.mRecord >= 0 || dr.mPass >= 0)
            continue;
        if (dr.mFx >= 0 && dr.mFx < mNumFxPair && mFxPair[dr.mFx] >= 0
            && b.mFx[dr.mFx].mKind == kGfxFxSilhouette) {
            const sGfxDraw& ad = a.mDraws[mFxDrawA[mFxPair[dr.mFx]]];
            const sGfxVertex* va = a.mVertices + ad.mFirstVertex;
            const sGfxVertex* vs = b.mVertices + dr.mFirstVertex;
            sGfxVertex* vb = mPic + dr.mFirstVertex;
            for (int v = 0; v < dr.mNumVertices; v++) {
                vb[v].mX = va[v].mX * k + vs[v].mX * alpha;
                vb[v].mY = va[v].mY * k + vs[v].mY * alpha;
            }
            continue;
        }
        if (dr.mFx >= 0 && dr.mFx < mNumFxPair && mFxPair[dr.mFx] >= 0 && b.mFx[dr.mFx].mKind == kGfxFxFlare
            && FlaresPaced()) {
            // round F2: a sprite of the sun's flare: moved with the sun's screen point times its place on the line
            const sGfxFlare& fa = *(const sGfxFlare*)(a.mFxData + a.mFx[mFxPair[dr.mFx]].mData);
            const sGfxFlare& fb = *(const sGfxFlare*)(b.mFxData + b.mFx[dr.mFx].mData);
            float dx, dy;
            if (MarkShift(fa.mMark, fb.mMark, alpha, &dx, &dy))
                for (int v = dr.mFirstVertex; v < dr.mFirstVertex + dr.mNumVertices; v++) {
                    mPic[v] = b.mVertices[v];
                    mPic[v].mX += dx * fb.mFactor * b.mVertices[v].mW;
                    mPic[v].mY += dy * fb.mFactor * b.mVertices[v].mW;
                }
            continue;
        }
        if (dr.mFx >= 0 && dr.mFx < mNumFxPair && mFxPair[dr.mFx] >= 0 && b.mFx[dr.mFx].mKind == kGfxFxSnow) {
            // round F2: a snow box drawn again at the picture's camera turn, travel and cell (GfxSnowAt)
            const sGfxFx& fa = a.mFx[mFxPair[dr.mFx]];
            const sGfxFx& fb = b.mFx[dr.mFx];
            if (tail + fb.mMaxVertices > mMaxPic || !Reserve((void**)&mSnow, &mMaxSnow, fb.mSize, 1)
                || !GfxSnowAt(fa, a.mFxData + fa.mData, fb, b.mFxData + fb.mData, alpha, mTicksBetween, mSnow)
                || !Reserve((void**)&mSaves, &mMaxSaves, mNumSaves + 1, sizeof(sDrawSave)))
                continue;               // B's own flakes
            sDrawSave& sv = mSaves[mNumSaves++];
            sv.mDraw = d, sv.mFirst = dr.mFirstVertex, sv.mNum = dr.mNumVertices;
            dr.mFirstVertex = tail;
            dr.mNumVertices = GfxSnowDraw(mSnow, fb.mMaxVertices, mPic + tail);
            tail += dr.mNumVertices;
            continue;
        }
        if (dr.mFx >= 0 && dr.mFx < mNumFxPair && mFxPair[dr.mFx] >= 0 && b.mFx[dr.mFx].mKind == kGfxFxWorldMark) {
            // round N8: a world mark's 2D draw (a nametag): moved whole with its point and the camera
            const sGfxFx& fa = a.mFx[mFxPair[dr.mFx]];
            const sGfxFx& fb = b.mFx[dr.mFx];
            float dx, dy;
            if (MarkShift(*(const sGfxWorldMark*)(a.mFxData + fa.mData),
                          *(const sGfxWorldMark*)(b.mFxData + fb.mData), alpha, &dx, &dy))
                for (int v = dr.mFirstVertex; v < dr.mFirstVertex + dr.mNumVertices; v++) {
                    mPic[v] = b.mVertices[v];
                    mPic[v].mX += dx * b.mVertices[v].mW;
                    mPic[v].mY += dy * b.mVertices[v].mW;
                }
            continue;
        }
        if (dr.mProj < 0 || dr.mProj >= b.mNumProjs)
            continue;
        int lp = mProjMap[dr.mProj];
        const float(*now)[4] = lp >= 0 ? mProjLerps[lp].mNow : b.mProjs[dr.mProj].mScreenWorld;
        int paired = dr.mFx >= 0 && dr.mFx < mNumFxPair && mFxPair[dr.mFx] >= 0;
        int regen = paired && (b.mFx[dr.mFx].mKind <= kGfxFxDynamicColour || b.mFx[dr.mFx].mKind == kGfxFxStrip);
        if (lp >= 0 && !regen)          // (the regenerated ones below)
            for (int v = dr.mFirstVertex; v < dr.mFirstVertex + dr.mNumVertices; v++)
                Reproject(&mPic[v], b.mVertices[v], mProjLerps[lp].mR);
        if (!paired)
            continue;
        const sGfxFx& fb = b.mFx[dr.mFx];
        const sGfxFx& fa = a.mFx[mFxPair[dr.mFx]];
        if (fb.mKind == kGfxFxRibbonHead) {
            const sGfxDraw& ad = a.mDraws[mFxDrawA[mFxPair[dr.mFx]]];
            float ra[4][4];
            Reprojection(mInvA[ad.mProj], now, ra);
            const sGfxVertex* va = a.mVertices + ad.mFirstVertex + ad.mNumVertices;
            sGfxVertex* vb = mPic + dr.mFirstVertex + dr.mNumVertices;
            // the strip's last pair: vertex 2n - 2 is at [-4] and [-2] of its triangles, 2n - 1 at [-1]
            sGfxVertex h[2];
            Reproject(&h[0], va[-2], ra);
            Reproject(&h[1], va[-1], ra);
            for (int s = 0; s < 2; s++) {
                sGfxVertex& t = vb[s - 2];
                t.mX = h[s].mX * k + t.mX * alpha, t.mY = h[s].mY * k + t.mY * alpha;
                t.mZ = h[s].mZ * k + t.mZ * alpha, t.mW = h[s].mW * k + t.mW * alpha;
            }
            vb[-4].mX = vb[-2].mX, vb[-4].mY = vb[-2].mY, vb[-4].mZ = vb[-2].mZ, vb[-4].mW = vb[-2].mW;
            continue;
        }
        int n = tail + fb.mMaxVertices <= mMaxPic
                    && Reserve((void**)&mSaves, &mMaxSaves, mNumSaves + 1, sizeof(sDrawSave))
                    ? GfxFxEval(fa, a.mFxData + fa.mData, fb, b.mFxData + fb.mData, alpha, mTicksBetween, now,
                                mPic + tail)
                    : -1;
        if (n < 0) {                    // drawn as the newer tick's, re-projected
            for (int v = dr.mFirstVertex; lp >= 0 && v < dr.mFirstVertex + dr.mNumVertices; v++)
                Reproject(&mPic[v], b.mVertices[v], mProjLerps[lp].mR);
            continue;
        }
        sDrawSave& sv = mSaves[mNumSaves++];
        sv.mDraw = d, sv.mFirst = dr.mFirstVertex, sv.mNum = dr.mNumVertices;
        dr.mFirstVertex = tail;
        dr.mNumVertices = n;
        tail += n;
    }
    mPicVertices = b.mNumVertices;
    b.mNumVertices = tail;
    b.mVertices = mPic;
}

/**
 * SSX3_PACE_TRACE: per picture, the first three particle effects' and the first trail head's screen centre (x / w,
 * y / w averaged over their vertices, GS pixels) and vertex count: `F frame k alpha x y n ...`; round N8: each world
 * mark's first vertex (`mKEY x y`, a nametag's place in this picture).
 */
void cGfxPaceBackend::traceFx(const sGfxDrawList& b, float alpha)
{
    fprintf(mTrace, "F %d %d %.3f", b.mFrame, mSubFrame, alpha);
    int parts = 0, heads = 0, strips = 0;
    // round J1: per call site, the strip whose head is nearest the screen's centre (the player's): strip vertices 0,
    // 2 and 8 (the head, the next row, row 4)
    const void* keys[8];
    int best[8];
    float bestD[8];
    for (int d = 0; d < b.mNumDraws; d++) {
        const sGfxDraw& dr = b.mDraws[d];
        if (dr.mFx < 0 || dr.mFx >= b.mNumFx || dr.mRecord >= 0 || b.mFx[dr.mFx].mKind != kGfxFxStrip
            || dr.mNumVertices < 9 || !(b.mVertices[dr.mFirstVertex].mW > 0.0f))
            continue;
        const sGfxVertex& h = b.mVertices[dr.mFirstVertex];
        float x = (h.mX / h.mW + 1.0f) * 320.0f - 320.0f, y = (1.0f - h.mY / h.mW) * 224.0f - 260.0f;
        int k = 0;
        while (k < strips && keys[k] != b.mFx[dr.mFx].mKey)
            k++;
        if (k == strips) {
            if (strips == 8)
                continue;
            keys[strips++] = b.mFx[dr.mFx].mKey, bestD[k] = 1e30f;
        }
        if (x * x + y * y < bestD[k])
            bestD[k] = x * x + y * y, best[k] = d;
    }
    for (int k = 0; k < strips; k++) {
        const sGfxDraw& dr = b.mDraws[best[k]];
        fprintf(mTrace, " s%x", (unsigned int)(unsigned long)keys[k] & 0xFFFFF);
        const int at[3] = {0, 6, 24};
        for (int e = 0; e < 3; e++) {
            const sGfxVertex& v = b.mVertices[dr.mFirstVertex + (at[e] < dr.mNumVertices ? at[e] : 0)];
            fprintf(mTrace, " %.2f %.2f", v.mW > 0.0f ? (v.mX / v.mW + 1.0) * 320.0 : 0.0,
                    v.mW > 0.0f ? (1.0 - v.mY / v.mW) * 224.0 : 0.0);
        }
        fprintf(mTrace, " %d", dr.mNumVertices);
    }
    const void* marks[6];           // round N8: each world mark's first draw, its first vertex (GS pixels)
    int nMarks = 0;
    for (int d = 0; d < b.mNumDraws && nMarks < 6; d++) {
        const sGfxDraw& dr = b.mDraws[d];
        if (dr.mFx < 0 || dr.mFx >= b.mNumFx || b.mFx[dr.mFx].mKind != kGfxFxWorldMark || dr.mNumVertices < 1)
            continue;
        int seen = 0;
        for (int k = 0; k < nMarks; k++)
            seen |= marks[k] == b.mFx[dr.mFx].mKey;
        const sGfxVertex& v = b.mVertices[dr.mFirstVertex];
        if (seen || !(v.mW > 0.0f))
            continue;
        marks[nMarks++] = b.mFx[dr.mFx].mKey;
        fprintf(mTrace, " m%x %.2f %.2f", (unsigned int)(unsigned long)b.mFx[dr.mFx].mKey & 0xFFFFF,
                (v.mX / v.mW + 1.0) * 320.0, (1.0 - v.mY / v.mW) * 224.0);
    }
    traceSnowFlare(b, alpha);
    for (int d = 0; d < b.mNumDraws && (parts < 3 || heads < 1); d++) {
        const sGfxDraw& dr = b.mDraws[d];
        if (dr.mFx < 0 || dr.mFx >= b.mNumFx || dr.mRecord >= 0)
            continue;
        int kind = b.mFx[dr.mFx].mKind;
        if (kind == kGfxFxRibbonHead ? heads++ >= 1 : (kind > kGfxFxDynamicColour || parts++ >= 3))
            continue;
        double x = 0.0, y = 0.0;
        int n = 0;
        const sGfxVertex* v = b.mVertices + dr.mFirstVertex + (kind == kGfxFxRibbonHead ? dr.mNumVertices - 1 : 0);
        for (int i = 0; i < (kind == kGfxFxRibbonHead ? 1 : dr.mNumVertices); i++)
            if (v[i].mW > 0.0f)
                x += (v[i].mX / v[i].mW + 1.0) * 320.0, y += (1.0 - v[i].mY / v[i].mW) * 224.0, n++;
        fprintf(mTrace, " %c %.2f %.2f %d", kind == kGfxFxRibbonHead ? 'h' : 'p', n ? x / n : 0.0, n ? y / n : 0.0,
                dr.mNumVertices);
    }
    fprintf(mTrace, "\n");
}

/**
 * Round F2, SSX3_PACE_TRACE: per picture, the full-screen passes' settings (` qKIND:LEVEL ... PR,G,B`), the first
 * snow box's flakes 0-7 (` wKEY` then per flake its centre and where its world point at the newer tick shows through
 * the picture's camera, GS pixels: 0 0 0 0 behind the eye) and the first flare sprite's centre with the sun's point
 * through the picture's mark (` fKEY x y rx ry`).
 */
void cGfxPaceBackend::traceSnowFlare(const sGfxDrawList& b, float alpha)
{
    const sGfxDrawList& a = mTicks[mOlder].mList;
    // the full-screen passes as drawn: ` qKIND:LEVEL` (the sum of the pass's settings, GS units) for the first four
    // that are not the depth reads, then the display copy's multiplier
    for (int i = 0, n = 0; i < b.mNumPasses && n < 4; i++) {
        const sGfxPass& p = b.mPasses[i];
        if (p.mKind == kGfxPassZSamples)
            continue;
        int level = p.mGlowSrcScale + p.mGlowMinGrey + p.mGlowMod + p.mGlowCopy + p.mGlowDstScale;
        for (int c = 0; c < 3; c++)
            level += p.mFogColour[c] + p.mTintColour[c] + p.mTintFill[c];
        for (int c = 0; c < 4; c++)
            level += p.mGlowAlpha[c];
        for (int c = 0; c < 256; c++)
            level += p.mFogAlpha[c];
        fprintf(mTrace, " q%d:%d", p.mKind, level);
        n++;
    }
    fprintf(mTrace, " P%d,%d,%d", b.mPresent[0], b.mPresent[1], b.mPresent[2]);
    int snow = 0, flare = 0;
    for (int d = 0; d < b.mNumDraws && (!snow || !flare); d++) {
        const sGfxDraw& dr = b.mDraws[d];
        if (dr.mFx < 0 || dr.mFx >= b.mNumFx || dr.mRecord >= 0)
            continue;
        const sGfxFx& fb = b.mFx[dr.mFx];
        int pa = dr.mFx < mNumFxPair ? mFxPair[dr.mFx] : -1;
        if (fb.mKind == kGfxFxSnow && !snow++) {
            const unsigned char* st = b.mFxData + fb.mData;
            if (pa >= 0 && Reserve((void**)&mSnow, &mMaxSnow, fb.mSize, 1)
                && GfxSnowAt(a.mFx[pa], a.mFxData + a.mFx[pa].mData, fb, st, alpha, mTicksBetween, mSnow))
                st = mSnow;
            fprintf(mTrace, " w%x", (unsigned int)(unsigned long)fb.mKey & 0xFFFFF);
            for (int f = 0; f < 8; f++) {
                float x, y, rel[3], xb, yb, relB[3], rx = 0.0f, ry = 0.0f;
                if (!GfxSnowFlake(st, f, &x, &y, rel) || !GfxSnowFlake(b.mFxData + fb.mData, f, &xb, &yb, relB)) {
                    fprintf(mTrace, " 0 0 0 0");
                    continue;
                }
                // the camera's share: the flake's world point at B (that tick's eye + its offset) through the
                // picture's projection, of the moving projection that shows it where B's flake is
                float best = 4.0f;
                for (int j = 0; j < mNumProjLerps; j++) {
                    float eye[3], fwd[3], wp[3], px, py, qx, qy;
                    if (!ViewEye(mProjLerps[j].mB, eye, fwd))
                        continue;
                    for (int e = 0; e < 3; e++)
                        wp[e] = eye[e] + relB[e];
                    if (MarkProject(mProjLerps[j].mB, wp, &px, &py) && fabsf(px - xb) + fabsf(py - yb) < best
                        && MarkProject(mProjLerps[j].mNow, wp, &qx, &qy))
                        best = fabsf(px - xb) + fabsf(py - yb), rx = qx, ry = qy;
                }
                fprintf(mTrace, " %.2f %.2f %.2f %.2f", x, y, rx, ry);
            }
        }
        if (fb.mKind == kGfxFxFlare && !flare++ && dr.mNumVertices > 0) {
            double x = 0.0, y = 0.0;
            int n = 0;
            for (int v = dr.mFirstVertex; v < dr.mFirstVertex + dr.mNumVertices; v++)
                if (b.mVertices[v].mW > 0.0f)
                    x += (b.mVertices[v].mX / b.mVertices[v].mW + 1.0) * 320.0,
                    y += (1.0 - b.mVertices[v].mY / b.mVertices[v].mW) * 224.0, n++;
            const sGfxFlare& lb = *(const sGfxFlare*)(b.mFxData + fb.mData);
            const sGfxFlare& la = pa >= 0 ? *(const sGfxFlare*)(a.mFxData + a.mFx[pa].mData) : lb;
            const float k = 1.0f - alpha;
            float p[3], m[4][4], rx = 0.0f, ry = 0.0f;
            for (int e = 0; e < 3; e++)
                p[e] = la.mMark.mAnchor[e] * k + lb.mMark.mAnchor[e] * alpha;
            for (int j = 0; j < 16; j++)
                (&m[0][0])[j] = (&la.mMark.mToLayout[0][0])[j] * k + (&lb.mMark.mToLayout[0][0])[j] * alpha;
            MarkProject(m, p, &rx, &ry);
            fprintf(mTrace, " f%x %.2f %.2f %.2f %.2f", (unsigned int)(unsigned long)fb.mKey & 0xFFFFF,
                    n ? x / n : 0.0, n ? y / n : 0.0, rx, ry);
        }
    }
}

/** The newer tick's list with its movable parts at @p alpha between the older tick (0) and it (1), drawn. */
void cGfxPaceBackend::draw(float alpha)
{
    checkRender("draw");
    sGfxDrawList& b = mTicks[mNewer].mList;
    const float k = 1.0f - alpha;
    for (int i = 0; i < mNumViews; i++) {
        float* d = &b.mViews[mViews[i].mView].mClip[0][0];
        const float* p = &mViews[i].mClipA[0][0];
        const float* q = &mViews[i].mClipB[0][0];
        for (int j = 0; j < 16; j++)
            d[j] = p[j] * k + q[j] * alpha;
    }
    for (int i = 0; i < mNumRecords; i++) {
        const sRecordLerp& l = mRecords[i];
        if (l.mOutFirst == -2)
            continue;
        if (l.mOutFirst >= 0 && l.mUvOnly) {
            sGfxModelVertex* d = mOut + l.mOutFirst;
            for (int j = 0; j < l.mNumVerts; j++) {
                d[j] = l.mVertsB[j];
                d[j].mU = l.mVertsA[j].mU * k + l.mVertsB[j].mU * alpha;
                d[j].mV = l.mVertsA[j].mV * k + l.mVertsB[j].mV * alpha;
            }
        } else if (l.mOutFirst >= 0) {
            const float* p = &l.mVertsA[0].mX;
            const float* q = &l.mVertsB[0].mX;
            float* d = &mOut[l.mOutFirst].mX;
            for (int j = 0; j < l.mNumVerts * 8; j++)       // x, y, z, u, v, nx, ny, nz
                d[j] = p[j] * k + q[j] * alpha;
        } else {
            float* d = &b.mRecords[l.mRecord].mWorld[0][0];
            const float* p = &l.mWorldA[0][0];
            const float* q = &l.mWorldB[0][0];
            for (int j = 0; j < 16; j++)
                d[j] = p[j] * k + q[j] * alpha;
        }
    }
    b.mSubFrame = ++mSubFrame;
    sGfxVertex* own = b.mVertices;
    if (mPicNeed)
        moveImmediate(b, alpha);
    // round F2: the full-screen passes and the display copy between the ticks' settings
    unsigned char present[3];
    memcpy(present, b.mPresent, sizeof present);
    int passes = mNumPassPairs > 0 && alpha < 1.0f
                 && Reserve((void**)&mPassSave, &mMaxPassSave, b.mNumPasses, sizeof(sGfxPass));
    if (passes) {
        const sGfxDrawList& a = mTicks[mOlder].mList;
        if (b.mNumPasses > 0)
            memcpy(mPassSave, b.mPasses, sizeof(sGfxPass) * (size_t)b.mNumPasses);
        for (int i = 0; i < b.mNumPasses; i++)
            if (mPassPair[i] >= 0)
                LerpPass(a.mPasses[mPassPair[i]], &b.mPasses[i], alpha);
        for (int c = 0; c < 3; c++)
            b.mPresent[c] = (unsigned char)LerpGs(a.mPresent[c], b.mPresent[c], k, alpha);
    }
    if (mTrace)
        traceFx(b, alpha);
    if (gViewTrace)
        ViewTracePicture(b, alpha, mSubFrame, mTicksBetween);  // round SR (tests)
    Stress();
    Lock lock(this);
    unsigned long long startNs = gSlowPictureNs ? HostMonotonicNs() : 0;
    mReal->BeginFrame(b);
    mReal->Draw(b);
    mReal->EndFrame(b);
    SlowPicture(startNs);
    if (b.mVertices != own)
        b.mNumVertices = mPicVertices;
    b.mVertices = own;
    if (passes) {
        if (b.mNumPasses > 0)
            memcpy(b.mPasses, mPassSave, sizeof(sGfxPass) * (size_t)b.mNumPasses);
        memcpy(b.mPresent, present, sizeof present);
    }
    for (int i = 0; i < mNumSaves; i++) {
        b.mDraws[mSaves[i].mDraw].mFirstVertex = mSaves[i].mFirst;
        b.mDraws[mSaves[i].mDraw].mNumVertices = mSaves[i].mNum;
    }
    mNumSaves = 0;
}

/** Copies @p list into kept tick @p t (its storage grows as needed). @return 0 when there was no memory for it */
int cGfxPaceBackend::copyTick(sTick& t, const sGfxDrawList& list)
{
    sGfxDrawList& d = t.mList;
    int ok = CopyArray((void**)&d.mVertices, &d.mMaxVertices, list.mVertices, list.mNumVertices, sizeof(sGfxVertex))
             && CopyArray((void**)&d.mDraws, &d.mMaxDraws, list.mDraws, list.mNumDraws, sizeof(sGfxDraw))
             && CopyArray((void**)&d.mRecords, &d.mMaxRecords, list.mRecords, list.mNumRecords, sizeof(sGfxRecord))
             && CopyArray((void**)&d.mViews, &d.mMaxViews, list.mViews, list.mNumViews, sizeof(sGfxView))
             && CopyArray((void**)&d.mPasses, &d.mMaxPasses, list.mPasses, list.mNumPasses, sizeof(sGfxPass))
             && CopyArray((void**)&d.mZSamples, &d.mMaxZSamples, list.mZSamples, list.mNumZSamples,
                          sizeof(sGfxZSample))
             && CopyArray((void**)&d.mProjs, &d.mMaxProjs, list.mProjs, list.mNumProjs, sizeof(sGfxProj))
             && CopyArray((void**)&d.mFx, &d.mMaxFx, list.mFx, list.mNumFx, sizeof(sGfxFx))
             && CopyArray((void**)&d.mFxData, &d.mMaxFxData, list.mFxData, list.mNumFxData, 1);
    d.mNumVertices = list.mNumVertices;
    d.mNumDraws = list.mNumDraws;
    d.mNumRecords = list.mNumRecords;
    d.mNumViews = list.mNumViews;
    d.mNumPasses = list.mNumPasses;
    d.mNumZSamples = list.mNumZSamples;
    d.mNumProjs = list.mNumProjs;
    d.mNumFx = list.mNumFx;
    d.mNumFxData = list.mNumFxData;
    memcpy(d.mClear, list.mClear, sizeof d.mClear);
    memcpy(d.mPresent, list.mPresent, sizeof d.mPresent);
    d.mFrame = list.mFrame;
    d.mWide = list.mWide;
    d.mOverlayState = list.mOverlayState;
    d.mViewLeap = list.mViewLeap;
    d.mSubFrame = 0;
    return ok;
}

void cGfxPaceBackend::EndFrame(const sGfxDrawList& list)
{
    if (__atomic_load_n(&mStop, __ATOMIC_ACQUIRE))
        return;                             // round FP1: the render thread was stopped (the process exits: StopThread)
    unsigned long long now = HostMonotonicNs();
    ReadMode();                             // round O2: the settings, the game's state and the focus, live
    if (ViewTrace())
        ViewTraceTick(list);                // round SR (tests): the tick's line
    if (gMode == 1 && !gKeep) {
        gKeep = 1;                          // the caches keep two ticks from now on; the kernel calls the presenter
        if (!RenderThreadWanted())          // (round R1: or the render thread draws, once it runs: below)
            HostSetPresenter(&kPresenter);
    }
    if (gMode == 0) {                       // native: this tick's own picture (one every gSkip ticks)
        if (mThreadOn)
            dropSync();                     // round R1: the render thread forgets its ticks (it idles)
        else if (mHave > 0)
            Drop();                         // the presenter has nothing to show
        static unsigned int sTicks;
        if (gSkip > 1 && sTicks++ % (unsigned int)gSkip) {
            PlatWindowPump();               // no picture, but the window's events
            return;
        }
        int gs = HostGsWaitBegin();         // round FP3: the loaders run while main draws (the EE waits for the GS)
        unsigned long long start = gs ? giveWay(now) : now;
        if (gViewTrace)
            ViewTracePicture(list, 1.0f, 0, 1);  // round SR (tests): the tick's own picture
        {
            Lock lock(this);
            mReal->BeginFrame(list);
            mReal->Draw(list);
            mReal->EndFrame(list);
            SlowPicture(start);
        }
        mPictureNs = HostMonotonicNs() - start;
        HostGsWaitEnd(gs);                  // (the back end's lock released first: an EE thread may wait for it)
        mLastPresentNs = now;
        return;
    }
    if (mThreadOn) {                        // round R1: the render thread draws; main hands the tick over
        publish(list, now);
        PlatWindowPump();                   // (the back end's EndFrame runs on the render thread: no pump there)
        return;
    }
    int idlePictures = mSubFrame;           // pictures since the last tick
    log(list, idlePictures);
    if (mHave > 0)
        restoreNewer();
    mOlder = mNewer;
    mNewer ^= 1;
    if (gGuard && (mNewer < 0 || mNewer > 2))   // round FP1: the slot main copies into is one of mTicks
        HostFatal("pace", "SSX3_PACE_GUARD: main would copy tick %d into mTicks[%d], past the array (render thread "
                  "%s)", list.mFrame, mNewer, mThreadOn ? "on" : mStop ? "stopped" : "never started");
    sTick& t = mTicks[mNewer];
    GuardList(t.mList, "main, before its copy");
    GuardHeaps("main, before its copy");
    int ok = copyTick(t, list);
    GuardList(t.mList, "main, after its copy");
    GuardHeaps("main, after its copy");
    mLogCopyBytes += (double)list.mNumVertices * sizeof(sGfxVertex) + (double)list.mNumDraws * sizeof(sGfxDraw)
                     + (double)list.mNumRecords * sizeof(sGfxRecord);
    if (!ok) {
        HostLog("pace", "no memory for the frame copy: drawn as is");
        Lock lock(this);
        mReal->BeginFrame(list);
        mReal->Draw(list);
        mReal->EndFrame(list);
        mHave = 0;
        return;
    }
    unsigned long long vblank = HostVblankCount();
    mTicksBetween = mHave > 0 ? (int)(vblank - mTicks[mOlder].mVblank) : 1;
    if (mTicksBetween < 1)
        mTicksBetween = 1;
    t.mSubmitNs = now;
    t.mVblank = vblank;
    if (mHave < 2)
        mHave++;
    match();
    if (mTrace)
        fprintf(mTrace, "T %llu %d %llu %d %d %d %llu\n", now, list.mFrame, vblank, mTicksBetween, mNumViews,
                mNumRecords, HostLastVblankNs());
    mSubFrame = 0;
    if (mStripFrame >= 0 && list.mFrame >= mStripFrame && list.mFrame < mStripFrame + 3 && mStripCount > 0) {
        for (int k = 1; k <= mStripCount; k++)      // SSX3_PACE_STRIP=F:N: N pictures at alpha k / N, at once
            draw((float)k / (float)mStripCount);
        mLastPresentNs = HostMonotonicNs();
    } else if (now >= mLastPresentNs + gIntervalNs && (idlePictures == 0 || mHave < 2)) {
        // a picture is due but none came since the last tick (the game never waited: it used the whole tick): this
        // tick's own, at once
        mLastPresentNs = now;
        scheduleNext(now);
        drawOwn(1.0f);                      // round FP3: as the native picture, without the baton
        if (gGuard)                         // round FP1
            guardRender("main, after a picture");
        if (mTrace)
            fprintf(mTrace, "P %llu %d %d 1.000\n", now, list.mFrame, mSubFrame);
    }
    // round R1: render_thread: from the first paced tick that main drew (the window is open: its owner is main),
    // the render thread draws the pictures
    if (RenderThreadWanted() && mLastPresentNs && !startThread())
        HostSetPresenter(&kPresenter);      // (no thread: main presents, as with render_thread = 0)
}

/**
 * Round R2: the least time between two pictures: the settings' fps, and with vsync the display's refresh period
 * unless the back end waits for the display itself (DisplayPaced: a waitable swap chain).
 */
unsigned long long cGfxPaceBackend::intervalNs() const
{
    unsigned long long interval = mThreadOn ? mTickIntervalNs : gIntervalNs;     // (round R1: the newer tick's)
    float hz = (mThreadOn ? mTickVsync : gVsync) && !mReal->DisplayPaced() ? PlatWindowRefreshRate() : 0.0f;
    static float sLoggedHz;
    if (hz != sLoggedHz) {
        sLoggedHz = hz;
        HostLog("pace", "vsync: the display refreshes at %.2f Hz", hz);
    }
    if (hz > 1.0f && (unsigned long long)(1e9f / hz) > interval)
        interval = (unsigned long long)(1e9f / hz);        // vsync: the display's rate at most
    return interval;
}

/**
 * Round R2: the next picture's time after one that started at @p startNs: one interval after the last due time, so a
 * picture that starts late (a sleep's overshoot, the game's tick) does not push every later one back. After a hitch
 * of more than an interval, a new cadence from @p startNs: no burst of pictures to catch up.
 */
void cGfxPaceBackend::scheduleNext(unsigned long long startNs)
{
    unsigned long long interval = intervalNs();
    mDueNs = mDueNs + interval > startNs ? mDueNs + interval : startNs + interval;
}

unsigned long long cGfxPaceBackend::NextNs() const
{
    if (mHave == 0)
        return 0;
    return mDueNs ? mDueNs : 1;     // (1: the first picture is due at once)
}

int cGfxPaceBackend::Present(unsigned long long untilNs, unsigned long long deadlineNs, int mayRunLate)
{
    if (mHave == 0)
        return 0;
    unsigned long long now = HostMonotonicNs();
    const sTick& t = mTicks[mNewer];
    if (__atomic_load_n(&mWaiting, __ATOMIC_SEQ_CST) > 0
        || (unsigned int)(now >> 20) - __atomic_load_n(&mOtherMs, __ATOMIC_RELAXED) < kOtherQuiet)
        return 0;                   // another thread waits for the back end, or uses it now (see Lock)
    if (mStripFrame >= 0 && t.mList.mFrame >= mStripFrame && t.mList.mFrame < mStripFrame + 3)
        return 0;                   // SSX3_PACE_STRIP: only the strip's pictures for these ticks
    // the latest a picture may start, so that it ends by the deadline by the cost estimate (else it would hold the
    // game's next tick back). Round R2: with vsync, a waitable swap chain and a cap above the display's rate (every
    // refresh wants a picture), when @p mayRunLate (main waits for the baton: the vblank and its pad sample come on
    // time from another thread), until the deadline itself: main's tick then starts up to a picture late, where a
    // skipped picture would leave the last one on screen for a second refresh. Below the display's rate (fps = 120 at
    // 240 Hz) the picture is skipped and the next one comes right after the tick: the cadence keeps that phase
    int paced = mReal->DisplayPaced();
    float hz = paced && mayRunLate ? PlatWindowRefreshRate() : 0.0f;
    int runLate = hz > 1.0f && (double)intervalNs() * hz < 1e9;
    unsigned long long need = mCostNs + mCostNs / 4;
    unsigned long long last = runLate ? deadlineNs : deadlineNs > need ? deadlineNs - need : 0;
    if (now > last) {
        mLogSkipped++;
        mCostNs -= mCostNs / 32;    // (an estimate raised by one slow picture, a frame dump, comes back down)
        return 0;
    }
    if (paced) {                    // round R2: wait for the display's next refresh, until the latest start at most
        int ready = mReal->WaitDisplay(untilNs < last ? untilNs : last);
        unsigned long long waited = HostMonotonicNs() - now;
        PlatPerfDisplayWait(waited);
        now += waited;
        if (!ready || now > last) {
            mLogSkipped++;
            return 0;
        }
    }
    float alpha = 1.0f;
    if (mHave == 2 && mTicksBetween <= kMaxTicksBetween && gSmooth) {     // (round O2: frame_smoothing)
        double span = (double)HostVblankPeriodNs() * mTicksBetween;
        alpha = (float)((double)(now - t.mSubmitNs) / span);
        alpha = alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha;
    }
    if (mLastPresentNs && now - mLastPresentNs > mLogMaxGapNs)
        mLogMaxGapNs = now - mLastPresentNs;
    mLastPresentNs = now;
    scheduleNext(now);
    PlatPerfPresenterBegin();       // round P1: a picture in main's wait counts as main's work (CPU TIME)
    draw(alpha);
    PlatPerfPresenterEnd();
    if (gGuard)                     // round FP1
        guardRender("main, after a picture");
    unsigned long long cost = HostMonotonicNs() - now;
    cost = cost < kMaxCostNs ? cost : kMaxCostNs;
    mCostNs = cost > mCostNs ? (mCostNs + cost) / 2 : (mCostNs * 15 + cost) / 16;  // rises fast, falls slowly
    if (mTrace)
        fprintf(mTrace, "P %llu %d %d %.3f %llu\n", now, t.mList.mFrame, mSubFrame, alpha, cost);
    return 1;
}

/** Round FP3: a texture or target call: when another thread used the back end, and whether an EE thread but main. */
void cGfxPaceBackend::noteOther()
{
    unsigned int ms = (unsigned int)(HostMonotonicNs() >> 20);
    __atomic_store_n(&mOtherMs, ms, __ATOMIC_RELAXED);
    if (HostEeThreadSelf() != 1)
        __atomic_store_n(&mEeOtherMs, ms, __ATOMIC_RELAXED);
}

/**
 * Round FP3: main is about to draw a picture without the baton (HostGsWaitBegin) at @p startNs. A picture holds the
 * back end's lock throughout, its Present included, so while every picture is slower than a tick a load's thread got
 * to upload one texture per picture (cheap pictures leave it the rest of each tick). When the last picture was slower
 * than a tick, the EE threads' back-end calls go first: main waits, the lock free, while one waits for the lock or
 * made a call in the last ~2 ms (the render thread's rule, kOtherQuiet), for at most half that picture's cost (at
 * least a tick): a load's uploads then get about a third of the time, and a loading screen at 8 pictures a second
 * shows 5 while they last. A PC that draws within a tick never waits here. @return when the picture starts
 */
unsigned long long cGfxPaceBackend::giveWay(unsigned long long startNs)
{
    unsigned long long now = startNs, tick = HostVblankPeriodNs();
    if (mPictureNs <= tick)
        return startNs;
    unsigned long long limit = startNs + (mPictureNs / 2 > tick ? mPictureNs / 2 : tick);
    while (now < limit
           && (__atomic_load_n(&mWaiting, __ATOMIC_SEQ_CST) > 0
               || (unsigned int)(now >> 20) - __atomic_load_n(&mEeOtherMs, __ATOMIC_RELAXED) < kOtherQuiet)) {
        HostSleepNs(250000);
        now = HostMonotonicNs();
    }
    return now;
}

/** Round FP3: main's own picture of the newer tick (paced, no render thread), drawn as the native one. */
void cGfxPaceBackend::drawOwn(float alpha)
{
    unsigned long long now = HostMonotonicNs();
    int gs = HostGsWaitBegin();
    unsigned long long start = gs ? giveWay(now) : now;
    draw(alpha);
    mPictureNs = HostMonotonicNs() - start;
    HostGsWaitEnd(gs);
}

void cGfxPaceBackend::Drop()
{
    if (mThreadOn) {                // round R1: the render thread holds the ticks: it lets them go (synchronous)
        dropSync();
        return;
    }
    Lock lock(this);                // round FP3: not under a picture main draws without the baton (another EE
    if (mHave > 0)                  // thread frees what the picture may point into: ~cPCBezierMan)
        restoreNewer();
    mHave = 0;
    mLogDropped++;
}

// ---- round R1: the render thread (docs/port/RENDERTHREAD.md) ------------------------------------------------------

/** Round R1: the render thread's entry. */
void* RenderMain(void* pacer)
{
    ((cGfxPaceBackend*)pacer)->RenderLoop();
    return 0;
}

/** Round R1: at exit, the render thread stops before the other atexit handlers (the log's) run. */
void StopAtExit()
{
    if (gPacer)
        gPacer->StopThread();
    if (gStressUs > 0)          // round FP1, SSX3_PACE_STRESS: a main thread still drawing meets the stopped pacer
        HostSleepNs(100000000ull);
}

/** SSX3_RT_CHECK: the render side's state is the render thread's alone once it runs. */
void cGfxPaceBackend::checkRender(const char* what) const
{
    if (gRtCheck && mThreadOn && !pthread_equal(pthread_self(), mThread))
        HostFatal("pace", "SSX3_RT_CHECK: %s called off the render thread", what);
}

/** SSX3_RT_CHECK: the older tick's arrays (they are not written while it is held). */
unsigned long long cGfxPaceBackend::olderHash() const
{
    const sGfxDrawList& a = mTicks[mOlder].mList;
    return GfxXxh3(a.mVertices, (size_t)a.mNumVertices * sizeof(sGfxVertex))
           ^ GfxXxh3(a.mRecords, (size_t)a.mNumRecords * sizeof(sGfxRecord)) * 3
           ^ GfxXxh3(a.mDraws, (size_t)a.mNumDraws * sizeof(sGfxDraw)) * 5
           ^ GfxXxh3(a.mViews, (size_t)a.mNumViews * sizeof(sGfxView)) * 7;
}

/**
 * SSX3_RT_CHECK, after each picture: the older tick did not change under it, and no record of the two points at
 * memory released since (the frame arena and the caches poison what they release: kGfxPoison bytes).
 */
void cGfxPaceBackend::checkPicture()
{
    if (mHave == 2 && olderHash() != mOlderHash)
        HostFatal("pace", "SSX3_RT_CHECK: the older tick (frame %d) changed while the render thread held it",
                  mTicks[mOlder].mList.mFrame);
    for (int k = 0; k < mHave; k++) {
        const sGfxDrawList& l = mTicks[k ? mOlder : mNewer].mList;
        for (int i = 0; i < l.mNumRecords; i++) {
            const sGfxRecord& r = l.mRecords[i];
            const void* p[3] = {r.mMeshVertices, r.mColours, r.mGrid};
            for (int j = 0; j < 3; j++) {
                unsigned int w;
                if (!p[j])
                    continue;
                memcpy(&w, p[j], sizeof w);
                if (w == kGfxPoisonWord)
                    HostFatal("pace", "SSX3_RT_CHECK: frame %d record %d points at released memory (%s)", l.mFrame,
                              i, j == 0 ? "mesh vertices" : j == 1 ? "colours" : "patch grid");
            }
        }
    }
}

/** Round FP1, SSX3_PACE_GUARD: the guard bytes of the render side's pair and its own arrays, at @p where. */
void cGfxPaceBackend::guardRender(const char* where)
{
    for (int k = 0; k < mHave; k++)
        GuardList(mTicks[k ? mOlder : mNewer].mList, where);
    GuardCheck(mRecords, mMaxRecords, sizeof(sRecordLerp), "the record lerps", where);
    GuardCheck(mViews, mMaxViews, sizeof(sViewLerp), "the view lerps", where);
    GuardCheck(mOut, mMaxOut, sizeof(sGfxModelVertex), "the characters' vertices", where);
    GuardCheck(mProjLerps, mMaxProjLerps, sizeof(sProjLerp), "the projection lerps", where);
    GuardCheck(mProjMap, mMaxProjMap, sizeof(int), "the projection map", where);
    GuardCheck(mFxPair, mMaxFxPair, sizeof(int), "the effects' pairs", where);
    GuardCheck(mFxDrawA, mMaxFxDrawA, sizeof(int), "the older effects' draws", where);
    GuardCheck(mFxDrawB, mMaxFxDrawB, sizeof(int), "the newer effects' draws", where);
    GuardCheck(mFxUsed, mMaxFxUsed, 1, "the strips' used marks", where);
    GuardCheck(mInvA, mMaxInvA, sizeof(double[4][4]), "the older projections' inverses", where);
    GuardCheck(mInvAOk, mMaxInvAOk, 1, "the inverses' marks", where);
    GuardCheck(mPic, mMaxPic, sizeof(sGfxVertex), "the picture's vertices", where);
    GuardCheck(mSaves, mMaxSaves, sizeof(sDrawSave), "the draw saves", where);
    GuardCheck(mHash, mHashSize, sizeof(int), "the record hash", where);
    GuardCheck(mUsed, mMaxUsed, 1, "the records' used marks", where);
    GuardHeaps(where);
}

void cGfxPaceBackend::CheckFree(const char* what)
{
    if (!gRtCheck || !mThreadOn)
        return;
    pthread_mutex_lock(&mHand);
    // after publication n, what frames up to n - 3 point into is released: the render thread holds n - 2 or newer
    int bad = mHave == 2 && mPubSeq >= 3 && mHeldOlderSeq + 2 < mPubSeq;
    unsigned int held = mHeldOlderSeq, pub = mPubSeq;
    pthread_mutex_unlock(&mHand);
    if (bad)
        HostFatal("pace", "SSX3_RT_CHECK: %s released after publication %u while the render thread holds %u", what,
                  pub, held);
}

/**
 * Starts the render thread (main, at a paced tick's end, after main drew a picture: the window is open and main owns
 * it). The ticks main kept so far become the render thread's, as if it had taken them. @return 0 when it cannot run
 */
int cGfxPaceBackend::startThread()
{
    if (mThreadOn)
        return 1;
    mPubNewer = mHave > 0 ? mNewer : -1;
    mPubOlder = mHave == 2 ? mOlder : -1;
    mPubSeq = mTakenSeq = mHave;
    mHeldOlderSeq = mHave == 2 ? 1 : 0;
    mTicks[mNewer].mSeq = mHave;
    mTicks[mOlder].mSeq = mHave - 1;
    mPeriodNs = HostVblankPeriodNs();
    mTickIntervalNs = gIntervalNs;
    mTickVsync = gVsync;
    mTickSmooth = gSmooth;
    if (gRtCheck && mHave == 2)
        mOlderHash = olderHash();
    mThreadOn = 1;
    if (pthread_create(&mThread, 0, RenderMain, this)) {
        mThreadOn = 0;
        gRenderThread = 0;
        HostLog("pace", "render thread: cannot start: main draws the pictures (render_thread = 0)");
        return 0;
    }
    atexit(StopAtExit);
    HostLog("pace", "render thread: the pictures are drawn off the main thread (render_thread = 1%s)",
            gRtCheck ? ", SSX3_RT_CHECK" : "");
    return 1;
}

void cGfxPaceBackend::StopThread()
{
    if (!mThreadOn)
        return;
    int self = pthread_equal(pthread_self(), mThread);
    pthread_mutex_lock(&mHand);
    int again = mStop;
    __atomic_store_n(&mStop, 1, __ATOMIC_RELEASE);
    pthread_cond_broadcast(&mHandCv);
    pthread_mutex_unlock(&mHand);
    if (self || again)
        return;                             // (a fatal error on the render thread itself: no join; stopped already)
    unsigned long long until = HostMonotonicNs() + 500000000ull;
    while (!__atomic_load_n(&mStopped, __ATOMIC_ACQUIRE) && HostMonotonicNs() < until)
        HostSleepNs(1000000);
    if (__atomic_load_n(&mStopped, __ATOMIC_ACQUIRE))
        pthread_join(mThread, 0);
    else
        HostLog("pace", "render thread: still drawing 0.5 s after the stop: exiting without it");
    // round FP1: mThreadOn stays 1. exit() may run on another thread (SSX3_CTL's "exit") while main still runs the
    // game: main's EndFrame then returns at once (mStop). With mThreadOn 0 it took the single-threaded path, whose
    // two slots (mNewer ^= 1) do not include the render thread's third: from slot 2 it copied the tick into
    // mTicks[3], past the array, growing "arrays" read from the members after it (a realloc of a wild pointer: the
    // heap reported a corruption, 0xC0000374, in copyTick; docs/port/RENDERTHREAD.md section 14).
    HostLog("pace", "render thread: stopped; main waited %u times for it to take a tick (%.2f ms in all, %.2f ms at "
            "most) in %u ticks; its newer tick in slot %d", mFenceWaits, mFenceNs / 1e6, mFenceMaxNs / 1e6, mPubSeq,
            mNewer);
}

/**
 * Main hands tick @p list (submitted at @p now) over: it waits until the render thread took the last one (the fence:
 * the slot it writes and the memory the frames it frees point into are then out of the render thread's reach), copies
 * it into the slot outside the latest two publications, and publishes it.
 */
void cGfxPaceBackend::publish(const sGfxDrawList& list, unsigned long long now)
{
    Stress();
    pthread_mutex_lock(&mHand);
    if (mTakenSeq != mPubSeq) {
        // round FP3: main waits for the render thread's picture without the baton (the EE waiting for the GS), so
        // the loaders run when every picture is slower than a tick; the fence's own lock is not held across the
        // kernel's calls (the render thread takes it between pictures)
        pthread_mutex_unlock(&mHand);
        int gs = HostGsWaitBegin();
        pthread_mutex_lock(&mHand);
        unsigned long long t0 = HostMonotonicNs();
        while (mTakenSeq != mPubSeq && !mStopped)
            pthread_cond_wait(&mHandCv, &mHand);
        unsigned long long waited = HostMonotonicNs() - t0;
        mFenceWaits++;
        mFenceNs += waited;
        mFenceMaxNs = waited > mFenceMaxNs ? waited : mFenceMaxNs;
        if (gs) {
            pthread_mutex_unlock(&mHand);
            HostGsWaitEnd(gs);          // (mTakenSeq only moves up to mPubSeq, which only main moves: still taken)
            pthread_mutex_lock(&mHand);
        }
    }
    int w = 0;
    while (w == mPubNewer || w == mPubOlder)
        w++;
    if (gRtCheck && mHave > 0 && (w == mNewer || (mHave == 2 && w == mOlder)))
        HostFatal("pace", "SSX3_RT_CHECK: main would write slot %d, which the render thread holds", w);
    pthread_mutex_unlock(&mHand);
    Stress();
    sTick& t = mTicks[w];
    GuardList(t.mList, "main, before its copy");
    GuardHeaps("main, before its copy");
    int ok = copyTick(t, list);
    GuardList(t.mList, "main, after its copy");
    GuardHeaps("main, after its copy");
    Stress();
    t.mSubmitNs = now;
    t.mVblank = HostVblankCount();
    t.mPeriodNs = HostVblankPeriodNs();
    t.mIntervalNs = gIntervalNs;
    t.mVsync = gVsync;
    t.mSmooth = gSmooth;
    if (!ok) {
        HostLog("pace", "no memory for the frame copy: drawn as is");
        dropSync();
        Lock lock(this);
        mReal->BeginFrame(list);
        mReal->Draw(list);
        mReal->EndFrame(list);
        return;
    }
    pthread_mutex_lock(&mHand);
    t.mSeq = ++mPubSeq;
    mPubOlder = mPubNewer;
    mPubNewer = w;
    pthread_cond_broadcast(&mHandCv);
    pthread_mutex_unlock(&mHand);
}

/**
 * The render thread takes the latest publication (mHand held on entry and on return; released for the matching):
 * the older tick is the one published before it.
 */
void cGfxPaceBackend::take()
{
    int newer = mPubNewer, older = mPubOlder;
    if (mHave > 0)
        restoreNewer();                     // the old newer tick's own values (it becomes the older one)
    int pictures = mSubFrame;
    mNewer = newer;
    mOlder = older >= 0 ? older : (newer + 1) % 3;
    mHave = older >= 0 ? 2 : 1;
    mTakenSeq = mPubSeq;
    mHeldOlderSeq = mHave == 2 ? mTicks[mOlder].mSeq : mTicks[mNewer].mSeq;
    pthread_cond_broadcast(&mHandCv);       // (main may wait for this: the fence)
    pthread_mutex_unlock(&mHand);
    Stress();
    sTick& t = mTicks[mNewer];
    log(t.mList, pictures);
    mLogCopyBytes += (double)t.mList.mNumVertices * sizeof(sGfxVertex) + (double)t.mList.mNumDraws * sizeof(sGfxDraw)
                     + (double)t.mList.mNumRecords * sizeof(sGfxRecord);
    mTicksBetween = mHave == 2 ? (int)(t.mVblank - mTicks[mOlder].mVblank) : 1;
    if (mTicksBetween < 1)
        mTicksBetween = 1;
    mPeriodNs = t.mPeriodNs;
    mTickIntervalNs = t.mIntervalNs;
    mTickVsync = t.mVsync;
    mTickSmooth = t.mSmooth;
    match();
    if (gRtCheck && mHave == 2)
        mOlderHash = olderHash();
    if (mTrace)
        fprintf(mTrace, "T %llu %d %llu %d %d %d %llu\n", t.mSubmitNs, t.mList.mFrame, t.mVblank, mTicksBetween,
                mNumViews, mNumRecords, HostLastVblankNs());
    mSubFrame = 0;
    mOwed = 1;
    if (mStripFrame >= 0 && t.mList.mFrame >= mStripFrame && t.mList.mFrame < mStripFrame + 3 && mStripCount > 0) {
        for (int k = 1; k <= mStripCount; k++)      // SSX3_PACE_STRIP=F:N: N pictures at alpha k / N, at once
            draw((float)k / (float)mStripCount);
        mLastPresentNs = HostMonotonicNs();
        mOwed = 0;
    }
    pthread_mutex_lock(&mHand);
}

/**
 * The render thread draws and presents one picture when one is due. @return 0 when it drew one, else how long to
 * wait (ns) before asking again
 */
unsigned long long cGfxPaceBackend::picture()
{
    unsigned long long now = HostMonotonicNs();
    const sTick& t = mTicks[mNewer];
    if (mStripFrame >= 0 && t.mList.mFrame >= mStripFrame && t.mList.mFrame < mStripFrame + 3)
        return 1000000;                     // SSX3_PACE_STRIP: only the strip's pictures for these ticks
    unsigned long long due = mDueNs ? mDueNs : now;
    if (due > now)
        return due - now;
    // give way to an EE thread's upload (it would wait a picture for the lock), but draw each new tick once
    if (!mOwed && (__atomic_load_n(&mWaiting, __ATOMIC_SEQ_CST) > 0
                   || (unsigned int)(now >> 20) - __atomic_load_n(&mOtherMs, __ATOMIC_RELAXED) < kOtherQuiet)) {
        mLogSkipped++;
        return 250000;
    }
    if (mReal->DisplayPaced()) {            // vsync with a waitable swap chain: right after a refresh
        int ready = mReal->WaitDisplay(now + 2000000ull);
        unsigned long long waited = HostMonotonicNs() - now;
        PlatPerfDisplayWait(waited);
        now += waited;
        if (!ready)
            return 1;                       // (no refresh within 2 ms: look for a new tick, then wait again)
    }
    float alpha = 1.0f;
    if (mHave == 2 && mTicksBetween <= kMaxTicksBetween && mTickSmooth) {
        double span = (double)mPeriodNs * mTicksBetween;
        alpha = (float)((double)(now - t.mSubmitNs) / span);
        alpha = alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha;
    }
    if (mLastPresentNs && now - mLastPresentNs > mLogMaxGapNs)
        mLogMaxGapNs = now - mLastPresentNs;
    mLastPresentNs = now;
    scheduleNext(now);
    Stress();
    PlatPerfPresenterBegin();               // the picture's CPU time counts as presenter time (CPU TIME)
    draw(alpha);
    PlatPerfPresenterEnd();
    if (gGuard)                             // round FP1: the pair's arrays and the render thread's own
        guardRender("the render thread, after a picture");
    mOwed = 0;
    unsigned long long cost = HostMonotonicNs() - now;
    cost = cost < kMaxCostNs ? cost : kMaxCostNs;
    mCostNs = cost > mCostNs ? (mCostNs + cost) / 2 : (mCostNs * 15 + cost) / 16;
    if (mTrace)
        fprintf(mTrace, "P %llu %d %d %.3f %llu\n", now, t.mList.mFrame, mSubFrame, alpha, cost);
    if (gRtCheck)
        checkPicture();
    return 0;
}

/** Main: the render thread forgets its ticks (after its picture) and the publications restart; waits for it. */
void cGfxPaceBackend::dropSync()
{
    pthread_mutex_lock(&mHand);
    mDropReq = 1;
    pthread_cond_broadcast(&mHandCv);
    while (mDropReq && !mStopped)
        pthread_cond_wait(&mHandCv, &mHand);
    pthread_mutex_unlock(&mHand);
}

void cGfxPaceBackend::RenderLoop()
{
    pthread_mutex_lock(&mHand);
    while (!mStop) {
        if (mDropReq) {
            if (mHave > 0) {
                restoreNewer();
                mLogDropped++;
            }
            mHave = 0;
            mPubNewer = mPubOlder = -1;
            mTakenSeq = mPubSeq;
            mDropReq = 0;
            pthread_cond_broadcast(&mHandCv);
            continue;
        }
        if (mTakenSeq != mPubSeq) {
            take();
            continue;
        }
        if (mHave == 0) {
            pthread_cond_wait(&mHandCv, &mHand);
            continue;
        }
        pthread_mutex_unlock(&mHand);
        Stress();
        unsigned long long wait = picture();
        if (wait)                           // a precise sleep, in steps of at most 1 ms (a new tick is taken soon)
            HostSleepNs(wait < 1000000ull ? wait : 1000000ull);
        pthread_mutex_lock(&mHand);
    }
    __atomic_store_n(&mStopped, 1, __ATOMIC_RELEASE);
    pthread_cond_broadcast(&mHandCv);
    pthread_mutex_unlock(&mHand);
}

/** SSX3_PACE_LOG=N: every N ticks, the pictures per tick (@p pictures: since the last one) and what moved. */
void cGfxPaceBackend::log(const sGfxDrawList& list, int pictures)
{
    if (!mLogEvery)
        return;
    unsigned long long now = HostMonotonicNs();
    if (mLogTicks++ == 0) {
        mLogStartNs = now;
        return;
    }
    mLogPictures += pictures;
    mLogMin = pictures < mLogMin ? pictures : mLogMin;
    mLogMax = pictures > mLogMax ? pictures : mLogMax;
    int n = mLogTicks - 1;
    if (n < mLogEvery)
        return;
    double sec = (double)(now - mLogStartNs) / 1e9;
    HostLog("pace", "frame %d: %d ticks in %.2f s: %.1f pictures/s, %.2f per tick (%d..%d), longest gap %.2f ms; "
            "interpolated per tick: %.1f views (%d cuts), %.1f models, %.1f character parts, %.1f immediate "
            "projections, %.1f effects, %.1f passes; copy %.0f KB per tick; %d drops, %d skipped (no time)",
            list.mFrame, n, sec, mLogPictures / sec, (double)mLogPictures / n, mLogMin, mLogMax, mLogMaxGapNs / 1e6,
            (double)mLogLerpViews / n, mLogSnapViews, (double)mLogWorlds / n, (double)mLogChars / n,
            (double)mLogProjs / n, (double)mLogFx / n, (double)mLogPasses / n, mLogCopyBytes / 1024.0 / n,
            mLogDropped, mLogSkipped);
    mLogTicks = 1;
    mLogStartNs = now;
    mLogPictures = 0;
    mLogMin = 1 << 30;
    mLogMax = 0;
    mLogMaxGapNs = 0;
    mLogLerpViews = mLogSnapViews = mLogWorlds = mLogChars = mLogDropped = mLogSkipped = 0;
    mLogProjs = mLogFx = mLogPasses = 0;
    mLogCopyBytes = 0.0;
}

/** sHostPresenter::next: the pacer's next picture time, 0 when there is no pacer. */
unsigned long long PresenterNext()
{
    return gPacer ? gPacer->NextNs() : 0;
}

/** sHostPresenter::present: one picture by @p deadlineNs (see there); 1 when one was presented. */
int PresenterPresent(unsigned long long untilNs, unsigned long long deadlineNs, int mayRunLate)
{
    return gPacer ? gPacer->Present(untilNs, deadlineNs, mayRunLate) : 0;
}

int (*gTickSema)();                 ///< GfxPaceWrap's: the main loop's tick semaphore

/** sHostPresenter::tickSema: the main loop's tick semaphore (GfxPaceWrap's tickSema), 0 while unknown. */
int PresenterTickSema()
{
    return gTickSema ? gTickSema() : 0;
}

const sHostPresenter kPresenter = {PresenterNext, PresenterPresent, PresenterTickSema};

} // namespace

void GfxPaceSetTraceTag(int (*fn)(char* buf, int size))
{
    gViewTraceTag = fn;
}

void GfxPaceViewLeap(float units)
{
    if (units > sViewLeap)
        sViewLeap = units;
}

float GfxPaceTakeViewLeap()
{
    const float units = sViewLeap;
    sViewLeap = 0.0f;
    return units;
}

int GfxPaceKeep()
{
    if (gMode < 0) {
        ReadMode();
        gKeep = gMode == 1;
    }
    return gKeep;
}

void GfxPaceSetGameplay(int gameplay)
{
    gGameplay = gameplay != 0;
}

int GfxPaceKeepFrames()
{
    return !GfxPaceKeep() ? 0 : RenderThreadWanted() ? 3 : 2;
}

void GfxPaceCheckFree(const char* what)
{
    if (gRtCheck && gPacer)
        gPacer->CheckFree(what);
}

int GfxPaceChecking()
{
    RenderThreadWanted();
    return gRtCheck;
}

void GfxPacePoison(void* p)
{
    if (!p || !GfxPaceChecking())
        return;
#ifdef _WIN32
    memset(p, kGfxPoisonByte, _msize(p));
#else
    memset(p, kGfxPoisonByte, malloc_usable_size(p));
#endif
}

void GfxPaceDrop()
{
    if (gPacer)
        gPacer->Drop();
}

cGfxBackend* GfxPaceWrap(cGfxBackend* real, int (*tickSema)())
{
    gTickSema = tickSema;
    if (!real)
        return real;
    gPacer = new cGfxPaceBackend(real);     // round O2: always (fps may change while the game runs)
    if (GfxPaceKeep() && !RenderThreadWanted())
        HostSetPresenter(&kPresenter);      // (round R1: else the render thread, from the first paced tick)
    return gPacer;
}
