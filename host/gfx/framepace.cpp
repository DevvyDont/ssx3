// Host platform layer: plat/gfx, the frame pacer (see framepace.h; notes/port/FRAMERATE.md). Never compiled by the PS2
// build.
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "framepace.h"
#include "gfxdraw.h"
#include "../plat/eekernel.h"
#include "../plat/hostlog.h"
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

int gMode = -1;                     ///< -1: not read; 0: native (one picture per tick, no pacer); 1: paced
unsigned long long gIntervalNs;     ///< the least time between two pictures
int gVsync;                         ///< settings vsync: no more pictures than the display shows (PlatWindowRefreshRate)

/** settings `fps` (SSX3_FPS): native (or empty, 0), uncapped, or a picture rate 10..1000. */
void ReadMode()
{
    if (gMode >= 0)
        return;
    const char* v = PlatSetting("fps");
    gMode = 0;
    gVsync = PlatSettingInt("vsync", 1) != 0;
    if (!v || !*v || !strcmp(v, "native") || !strcmp(v, "0"))
        return;
    if (!strcmp(v, "uncapped")) {
        gMode = 1;
        gIntervalNs = kMinIntervalNs;
    } else if (atoi(v) >= 10 && atoi(v) <= 1000) {
        gMode = 1;
        gIntervalNs = 1000000000ull / (unsigned long long)atoi(v);
    } else {
        HostLog("pace", "fps = %s: not native, uncapped or 10..1000: native", v);
        return;
    }
    HostLog("pace", "fps = %s: pictures between the ticks, interpolated (at most one per %.2f ms)", v,
            gIntervalNs / 1e6);
}

/** Grows @p *array to hold @p n items of @p size bytes. @return 0 on no memory */
int Reserve(void** array, int* max, int n, int size)
{
    if (n <= *max)
        return 1;
    int want = n + n / 2 + 16;
    void* p = realloc(*array, (size_t)want * (size_t)size);
    if (!p)
        return 0;
    *array = p;
    *max = want;
    return 1;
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
};

/** One interpolated record of the newer tick: its object matrix, or its skinned vertices into mOut. */
struct sRecordLerp {
    int mRecord;
    float mWorldA[4][4], mWorldB[4][4];
    const sGfxModelVertex* mVertsA;
    const sGfxModelVertex* mVertsB;
    int mNumVerts;
    int mOutFirst;                  ///< characters: the first of its vertices in mOut; else -1
};

/** One interpolated 3D view of the newer tick. */
struct sViewLerp {
    int mView;
    float mClipA[4][4], mClipB[4][4];
};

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
        __atomic_store_n(&mOtherMs, (unsigned int)(HostMonotonicNs() >> 20), __ATOMIC_RELAXED);
        mReal->CreateTexture(id, width, height, rgba, levels, lodK);
    }
    virtual void DestroyTexture(int id)
    {
        Lock l(this);
        __atomic_store_n(&mOtherMs, (unsigned int)(HostMonotonicNs() >> 20), __ATOMIC_RELAXED);
        mReal->DestroyTexture(id);
    }
    virtual void BeginFrame(const sGfxDrawList& list) { (void)list; }
    virtual void Draw(const sGfxDrawList& list) { (void)list; }
    virtual void EndFrame(const sGfxDrawList& list);
    virtual int ZSampleResult(const void* key, int* visible, int* total)
    {
        Lock l(this);
        return mReal->ZSampleResult(key, visible, total);
    }
    virtual void CreateTarget(int id, int width, int height)
    {
        Lock l(this);
        __atomic_store_n(&mOtherMs, (unsigned int)(HostMonotonicNs() >> 20), __ATOMIC_RELAXED);
        mReal->CreateTarget(id, width, height);
    }
    virtual int CreateReplacement(int id, const unsigned char* file, unsigned int size, int dds, int gsWidth,
                                  int gsHeight, float lodK)
    {
        Lock l(this);
        __atomic_store_n(&mOtherMs, (unsigned int)(HostMonotonicNs() >> 20), __ATOMIC_RELAXED);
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
    void match();
    void draw(float alpha);
    void log(const sGfxDrawList& list, int pictures);
    unsigned long long intervalNs() const;
    void scheduleNext(unsigned long long startNs);

    cGfxBackend* mReal;
    pthread_mutex_t mMutex;
    int mWaiting;                   ///< threads waiting for mMutex (Lock)
    unsigned int mOtherMs;          ///< when another thread last used the back end (HostMonotonicNs >> 20, ~1 ms)
    int mStripFrame, mStripCount;   ///< SSX3_PACE_STRIP=F:N
    sTick mTicks[2];
    int mNewer;                     ///< mTicks[mNewer] is the newer tick, mTicks[mNewer ^ 1] the older
    int mHave;                      ///< ticks kept since the start or the last Drop (0, 1, 2 = both)
    int mTicksBetween;              ///< vblanks between the two (1; 2 at the game's 30 fps lock)
    sRecordLerp* mRecords;
    int mNumRecords, mMaxRecords;
    sViewLerp* mViews;
    int mNumViews, mMaxViews;
    sGfxModelVertex* mOut;          ///< the characters' interpolated vertices
    int mNumOut, mMaxOut;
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

cGfxPaceBackend::cGfxPaceBackend(cGfxBackend* real)
    : mReal(real), mNewer(0), mHave(0), mTicksBetween(1), mRecords(0), mNumRecords(0), mMaxRecords(0), mViews(0),
      mNumViews(0), mMaxViews(0), mOut(0), mNumOut(0), mMaxOut(0), mHash(0), mHashSize(0), mUsed(0), mMaxUsed(0),
      mLastPresentNs(0), mDueNs(0), mCostNs(1000000), mLogSkipped(0), mSubFrame(0), mLogTicks(0), mLogPictures(0),
      mLogMin(1 << 30), mLogMax(0), mLogSnapViews(0),
      mLogLerpViews(0), mLogWorlds(0), mLogChars(0), mLogDropped(0), mLogMaxGapNs(0), mLogStartNs(0),
      mLogCopyBytes(0.0), mTrace(0)
{
    memset(mTicks, 0, sizeof mTicks);
    pthread_mutex_init(&mMutex, 0);
    mWaiting = 0;
    mOtherMs = 0;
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
}

cGfxPaceBackend::~cGfxPaceBackend()
{
    for (int i = 0; i < 2; i++)
        GfxDrawListFree(&mTicks[i].mList);
    free(mRecords);
    free(mViews);
    free(mOut);
    free(mHash);
    free(mUsed);
    if (mTrace)
        fclose(mTrace);
    delete mReal;
}

/** Puts the newer tick's records and views back as the game made them (before it becomes the older one). */
void cGfxPaceBackend::restoreNewer()
{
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
    const sGfxDrawList& a = mTicks[mNewer ^ 1].mList;
    sGfxDrawList& b = mTicks[mNewer].mList;
    mNumRecords = mNumViews = mNumOut = 0;
    if (mHave < 2 || mTicksBetween > kMaxTicksBetween)
        return;
    const float maxStep = kMaxStep * (float)mTicksBetween;
    if (a.mNumViews == b.mNumViews && Reserve((void**)&mViews, &mMaxViews, b.mNumViews, sizeof(sViewLerp))) {
        for (int v = 0; v < b.mNumViews; v++) {
            float ea[3], fa[3], eb[3], fb[3];
            if (!memcmp(a.mViews[v].mClip, b.mViews[v].mClip, sizeof b.mViews[v].mClip))
                continue;
            if (!ViewEye(a.mViews[v].mClip, ea, fa) || !ViewEye(b.mViews[v].mClip, eb, fb)
                || Dist3(ea, eb) > maxStep || fa[0] * fb[0] + fa[1] * fb[1] + fa[2] * fb[2] < kMinCosTurn) {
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
    if (size > mHashSize) {
        int* h = (int*)realloc(mHash, sizeof(int) * (size_t)size);
        if (!h)
            return;
        mHash = h;
        mHashSize = size;
    }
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
        if (rb.mCharPass) {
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
        if (rb.mCharPass) {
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

/** The newer tick's list with its movable parts at @p alpha between the older tick (0) and it (1), drawn. */
void cGfxPaceBackend::draw(float alpha)
{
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
        if (l.mOutFirst >= 0) {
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
    Lock lock(this);
    mReal->BeginFrame(b);
    mReal->Draw(b);
    mReal->EndFrame(b);
}

void cGfxPaceBackend::EndFrame(const sGfxDrawList& list)
{
    unsigned long long now = HostMonotonicNs();
    int idlePictures = mSubFrame;           // pictures since the last tick
    log(list, idlePictures);
    if (mHave > 0)
        restoreNewer();
    mNewer ^= 1;
    sTick& t = mTicks[mNewer];
    sGfxDrawList& d = t.mList;
    int ok = CopyArray((void**)&d.mVertices, &d.mMaxVertices, list.mVertices, list.mNumVertices, sizeof(sGfxVertex))
             && CopyArray((void**)&d.mDraws, &d.mMaxDraws, list.mDraws, list.mNumDraws, sizeof(sGfxDraw))
             && CopyArray((void**)&d.mRecords, &d.mMaxRecords, list.mRecords, list.mNumRecords, sizeof(sGfxRecord))
             && CopyArray((void**)&d.mViews, &d.mMaxViews, list.mViews, list.mNumViews, sizeof(sGfxView))
             && CopyArray((void**)&d.mPasses, &d.mMaxPasses, list.mPasses, list.mNumPasses, sizeof(sGfxPass))
             && CopyArray((void**)&d.mZSamples, &d.mMaxZSamples, list.mZSamples, list.mNumZSamples,
                          sizeof(sGfxZSample));
    d.mNumVertices = list.mNumVertices;
    d.mNumDraws = list.mNumDraws;
    d.mNumRecords = list.mNumRecords;
    d.mNumViews = list.mNumViews;
    d.mNumPasses = list.mNumPasses;
    d.mNumZSamples = list.mNumZSamples;
    memcpy(d.mClear, list.mClear, sizeof d.mClear);
    memcpy(d.mPresent, list.mPresent, sizeof d.mPresent);
    d.mFrame = list.mFrame;
    d.mWide = list.mWide;
    d.mOverlayState = list.mOverlayState;
    d.mSubFrame = 0;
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
    mTicksBetween = mHave > 0 ? (int)(vblank - mTicks[mNewer ^ 1].mVblank) : 1;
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
        return;
    }
    // a picture is due but none came since the last tick (the game never waited: it used the whole tick): this
    // tick's own, at once
    if (now >= mLastPresentNs + gIntervalNs && (idlePictures == 0 || mHave < 2)) {
        mLastPresentNs = now;
        scheduleNext(now);
        draw(1.0f);
        if (mTrace)
            fprintf(mTrace, "P %llu %d %d 1.000\n", now, list.mFrame, mSubFrame);
    }
}

/**
 * Round R2: the least time between two pictures: the settings' fps, and with vsync the display's refresh period
 * unless the back end waits for the display itself (DisplayPaced: a waitable swap chain).
 */
unsigned long long cGfxPaceBackend::intervalNs() const
{
    unsigned long long interval = gIntervalNs;
    float hz = gVsync && !mReal->DisplayPaced() ? PlatWindowRefreshRate() : 0.0f;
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
    if (mHave == 2 && mTicksBetween <= kMaxTicksBetween) {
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
    unsigned long long cost = HostMonotonicNs() - now;
    cost = cost < kMaxCostNs ? cost : kMaxCostNs;
    mCostNs = cost > mCostNs ? (mCostNs + cost) / 2 : (mCostNs * 15 + cost) / 16;  // rises fast, falls slowly
    if (mTrace)
        fprintf(mTrace, "P %llu %d %d %.3f %llu\n", now, t.mList.mFrame, mSubFrame, alpha, cost);
    return 1;
}

void cGfxPaceBackend::Drop()
{
    if (mHave > 0)
        restoreNewer();
    mHave = 0;
    mLogDropped++;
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
            "interpolated per tick: %.1f views (%d cuts), %.1f models, %.1f character parts; copy %.0f KB per tick;"
            " %d drops, %d skipped (no time)", list.mFrame, n, sec, mLogPictures / sec, (double)mLogPictures / n,
            mLogMin, mLogMax,
            mLogMaxGapNs / 1e6, (double)mLogLerpViews / n, mLogSnapViews, (double)mLogWorlds / n,
            (double)mLogChars / n, mLogCopyBytes / 1024.0 / n, mLogDropped, mLogSkipped);
    mLogTicks = 1;
    mLogStartNs = now;
    mLogPictures = 0;
    mLogMin = 1 << 30;
    mLogMax = 0;
    mLogMaxGapNs = 0;
    mLogLerpViews = mLogSnapViews = mLogWorlds = mLogChars = mLogDropped = mLogSkipped = 0;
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

int GfxPaceKeep()
{
    ReadMode();
    return gMode == 1;
}

void GfxPaceDrop()
{
    if (gPacer)
        gPacer->Drop();
}

cGfxBackend* GfxPaceWrap(cGfxBackend* real, int (*tickSema)())
{
    gTickSema = tickSema;
    if (!GfxPaceKeep() || !real)
        return real;
    gPacer = new cGfxPaceBackend(real);
    HostSetPresenter(&kPresenter);
    return gPacer;
}
