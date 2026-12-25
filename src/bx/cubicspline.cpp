#include "common.h"
#include "bx/cubicspline.h"
#include "bx/memory.h"
#include "libc.h"

//100%
INCLUDE_ASM("bx/cubicspline", cCSICubicSpline_evaluate);
#ifdef SKIP_ASM
// cCSICubicSpline (bx/cubicspline.h) under its [O] member names: the cubic A t^3 + B t^2 + C t + D at t = x - X0.
struct Cubic_D5A8 {
    float A;
    float B;
    float C;
    float D;
    float X0; // 0x10
};
/**
 * Evaluates one cubic segment of a spline interpolant at @p x.
 *
 * With t = @p x - X0 (+0x10) it returns A t^3 + B t^2 + C t + D from the segment's coefficients (+0x0 to +0xC, On Tour
 * cCSICubicSpline).
 *
 * @param spline  the segment (A, B, C, D, X0)
 * @param x  where to evaluate
 * @return the cubic's value
 */
extern "C" float cCSICubicSpline_evaluate(Cubic_D5A8 *spline, float x) {
    float relX = x - spline->X0;
    float coefA = spline->A;
    float coefB = spline->B;
    float coefC = spline->C;
    float coefD = spline->D;
    float relXSq = relX * relX;
    float lowerTerms = coefC * relX + coefD;
    lowerTerms += coefB * relXSq;
    return relX * coefA * relXSq + lowerTerms;
}
#endif

//100%
INCLUDE_ASM("bx/cubicspline", __23cCubicSplineInterpolant);
#ifdef SKIP_ASM
struct Flags_D5E8 {
    unsigned int a : 1;
    unsigned int b : 1;
    unsigned int c : 1;
    unsigned int pad : 8;
    unsigned int d : 8;
    unsigned int rest : 13;
    int w4;
    int w8;
};
/**
 * Constructs an empty cubic-spline interpolant.
 *
 * Clears CubicSplines (+0x8) and the Initialized, Loaded and NumSplines bit fields of the first word (On Tour
 * cCubicSplineInterpolant layout); the other bits and MaxX are left as they are.
 */
cCubicSplineInterpolant::cCubicSplineInterpolant()
{
    CubicSplines = 0;
    ((Flags_D5E8*)this)->b = 0;
    ((Flags_D5E8*)this)->c = 0;
    ((Flags_D5E8*)this)->d = 0;
}
#endif

//100%
INCLUDE_ASM("bx/cubicspline", _$_23cCubicSplineInterpolant);
#ifdef SKIP_ASM
/**
 * Destroys a cubic-spline interpolant: frees its segments (purge).
 */
cCubicSplineInterpolant::~cCubicSplineInterpolant()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("bx/cubicspline", initCommon__23cCubicSplineInterpolanti);
#ifdef SKIP_ASM
/**
 * Prepares the spline for @p n points: frees any old data and allocates n - 1 segment records.
 *
 * Purges the old data (purge), stores n - 1 in NumSplines, allocates (n - 1) cCSICubicSpline records
 * ("cCSICubicSpline"), sets Initialized and resets the added-point counter LoadingIndex.
 *
 * @param n  number of points (On Tour numPoints); at most 256 fit the count field
 */
void cCubicSplineInterpolant::initCommon(int n)
{
    if (CubicSplines != 0) {
        purge();
    }
    NumSplines = n - 1;
    CubicSplines = (cCSICubicSpline*)operator_new(NumSplines * sizeof(cCSICubicSpline), "cCSICubicSpline", 0, 0);
    Initialized = 1;
    LoadingIndex = 0;
}
#endif

//99.62%
INCLUDE_ASM("bx/cubicspline", initAsNatural__23cCubicSplineInterpolanti);
#ifdef SKIP_ASM
/**
 * Prepares a spline interpolant as a natural spline: initCommon(@p n), then clears the type bit (bit 0). The spline
 * camera algorithm builds its interpolants with it.
 *
 * @param n  number of points (On Tour numPoints)
 */
void cCubicSplineInterpolant::initAsNatural(int n)
{
    initCommon(n);
    *(int*)this &= -2;
}
#endif

//99.76%
INCLUDE_ASM("bx/cubicspline", initAsClamped__23cCubicSplineInterpolantiff);
#ifdef SKIP_ASM
/**
 * Prepares a spline interpolant as a clamped spline with given end slopes.
 *
 * Runs initCommon(@p n), sets the type bit (bit 0), and parks @p start in the first segment's fifth float (+0x10 of
 * the data, +0x8) and @p end in +0x4 until cCubicSplineInterpolant::calculateSplines reads them.
 *
 * @param n  number of points (On Tour numPoints)
 * @param start  the slope at the first point
 * @param end  the slope at the last point
 */
void cCubicSplineInterpolant::initAsClamped(int n, float start, float end)
{
    initCommon(n);
    unsigned int flags = *(unsigned int*)this;
    cCSICubicSpline* ptr = CubicSplines;
    flags |= 1;
    *(unsigned int*)this = flags;
    ptr->X0 = start;
    MaxX = end;
}
#endif


//100%
INCLUDE_ASM("bx/cubicspline", purge__23cCubicSplineInterpolant);
#ifdef SKIP_ASM
/**
 * Frees a spline interpolant's segment data (+0x8, cMemMan_free) and clears its allocated and loaded flags (bits 1 and
 * 2).
 *
 * cCubicSplineInterpolant::initCommon calls it before allocating new data.
 */
void cCubicSplineInterpolant::purge()
{
    if (CubicSplines != 0) {
        cMemMan_free(CubicSplines);
        CubicSplines = 0;
    }
    int flags = *(int*)this;
    flags &= -3;
    flags &= -5;
    *(int*)this = flags;
}
#endif

//100%
INCLUDE_ASM("bx/cubicspline", addPoint__23cCubicSplineInterpolantff);
#ifdef SKIP_ASM
/**
 * Adds the next point (@p x, @p y) to a spline interpolant; the last point completes it.
 *
 * While the added-point counter (bits 3-10) is below the segment count (bits 11-18), the point goes into that segment's
 * start (+0x0, +0x4 of its 0x14 bytes) and the counter goes up. The point after that becomes the last segment's end
 * (+0x8, +0xC); the coefficients are then computed (calculateSplines) and the loaded flag (bit 2) is set. The camera
 * code feeds its key times and values through it.
 *
 * @param x  the point's input value (time)
 * @param y  the point's output value
 */
void cCubicSplineInterpolant::addPoint(float x, float y)
{
    // Until calculateSplines runs, segment i holds key i in A, B and the last segment holds the end key in C, D.
    if (LoadingIndex == NumSplines) {
        CubicSplines[LoadingIndex - 1].C = x;
        CubicSplines[LoadingIndex - 1].D = y;
        calculateSplines();
        Loaded = 1;
    } else {
        CubicSplines[LoadingIndex].A = x;
        CubicSplines[LoadingIndex].B = y;
        LoadingIndex++;
    }
}
#endif

//100%
INCLUDE_ASM("bx/cubicspline", calculateSplines__23cCubicSplineInterpolant);
#ifdef SKIP_ASM
/**
 * Computes a spline interpolant's cubic coefficients from its points, natural or clamped by the type bit.
 *
 * Copies the points into local arrays and solves the tridiagonal system for the second-derivative terms: with natural
 * end conditions (type bit 0 clear) or with the end slopes that cCubicSplineInterpolant::initAsClamped parked at +0x10 of the data and at +0x4.
 * Each 0x14-byte segment then holds d, c, b, a and its start x, for y = a + b*u + c*u^2 + d*u^3 with u = t - x.
 *
 * +0x4 becomes the last point's x and the cached segment index (bits 19-26) is cleared. The local arrays hold 256
 * entries. cCubicSplineInterpolant::addPoint calls it after the last point.
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// CubicSplines holds 5 floats per key: x, y, end x, end y, start slope on input;
// d, c, b, a, x of each segment (y = a + b*u + c*u^2 + d*u^3, u = t - x) on output.
// Builds the natural (Type kNatural) or clamped (Type kClamped) cubic spline through the added keys.
void cCubicSplineInterpolant::calculateSplines()
{
    float x[256];
    float yValues[256];
    float spans[256];
    float alpha[256];
    float diagonal[256];
    float mu[256];
    float z[256];
    float linCoefs[256];
    float quadCoefs[256];
    float cubicCoefs[256];
    int n = NumSplines;
    int i;
    for (i = 0; i < n; i++) {
        x[i] = ((float*)CubicSplines)[i * 5 + 0];
        yValues[i] = ((float*)CubicSplines)[i * 5 + 1];
    }
    x[n] = ((float*)CubicSplines)[(n - 1) * 5 + 2];
    yValues[n] = ((float*)CubicSplines)[(n - 1) * 5 + 3];
    for (i = 0; i < n; i++) {
        spans[i] = x[i + 1] - x[i];
    }
    switch (Type) {
    case cCubicSplineInterpolant::kNatural:
        for (i = 1; i < n; i++) {
            alpha[i] = 3.0f / spans[i] * (yValues[i + 1] - yValues[i]) - 3.0f / spans[i - 1] * (yValues[i] - yValues[i - 1]);
        }
        diagonal[0] = 1.0f;
        mu[0] = 0.0f;
        z[0] = 0.0f;
        for (i = 1; i < n; i++) {
            diagonal[i] = 2.0f * (x[i + 1] - x[i - 1]) - spans[i - 1] * mu[i - 1];
            mu[i] = spans[i] / diagonal[i];
            z[i] = (alpha[i] - spans[i - 1] * z[i - 1]) / diagonal[i];
        }
        diagonal[n] = 1.0f;
        z[n] = 0.0f;
        quadCoefs[n] = 0.0f;
        for (i = n - 1; i >= 0; i--) {
            quadCoefs[i] = z[i] - mu[i] * quadCoefs[i + 1];
            linCoefs[i] = (yValues[i + 1] - yValues[i]) / spans[i] - spans[i] * (quadCoefs[i + 1] + 2.0f * quadCoefs[i]) * 0.33333334f;
            cubicCoefs[i] = (quadCoefs[i + 1] - quadCoefs[i]) / (3.0f * spans[i]);
        }
        break;
    case cCubicSplineInterpolant::kClamped:
        alpha[0] = 3.0f * (yValues[1] - yValues[0]) / spans[0] - 3.0f * ((float*)CubicSplines)[4];
        alpha[n] = 3.0f * MaxX - 3.0f * (yValues[n] - yValues[n - 1]) / spans[n - 1];
        for (i = 1; i < n; i++) {
            alpha[i] = 3.0f / spans[i] * (yValues[i + 1] - yValues[i]) - 3.0f / spans[i - 1] * (yValues[i] - yValues[i - 1]);
        }
        diagonal[0] = 2.0f * spans[0];
        mu[0] = 0.5f;
        z[0] = alpha[0] / diagonal[0];
        for (i = 1; i < n; i++) {
            diagonal[i] = 2.0f * (x[i + 1] - x[i - 1]) - spans[i - 1] * mu[i - 1];
            mu[i] = spans[i] / diagonal[i];
            z[i] = (alpha[i] - spans[i - 1] * z[i - 1]) / diagonal[i];
        }
        diagonal[n] = spans[n - 1] * (2.0f - mu[n - 1]);
        z[n] = (alpha[n] - spans[n - 1] * z[n - 1]) / diagonal[n];
        quadCoefs[n] = z[n];
        for (i = n - 1; i >= 0; i--) {
            quadCoefs[i] = z[i] - mu[i] * quadCoefs[i + 1];
            linCoefs[i] = (yValues[i + 1] - yValues[i]) / spans[i] - spans[i] * (quadCoefs[i + 1] + 2.0f * quadCoefs[i]) * 0.33333334f;
            cubicCoefs[i] = (quadCoefs[i + 1] - quadCoefs[i]) / (3.0f * spans[i]);
        }
        break;
    }
    for (i = 0; i < n; i++) {
        ((float*)CubicSplines)[i * 5 + 0] = cubicCoefs[i];
        ((float*)CubicSplines)[i * 5 + 1] = quadCoefs[i];
        ((float*)CubicSplines)[i * 5 + 2] = linCoefs[i];
        ((float*)CubicSplines)[i * 5 + 3] = yValues[i];
        ((float*)CubicSplines)[i * 5 + 4] = x[i];
    }
    MaxX = x[n];
    LastEvaluatedIndex = 0;
}
#endif

//100%
INCLUDE_ASM("bx/cubicspline", evaluate__23cCubicSplineInterpolantf);
#ifdef SKIP_ASM
extern "C" float cCSICubicSpline_evaluate_2(cCSICubicSpline* seg, float t) __asm__("cCSICubicSpline_evaluate");

/**
 * Evaluates a spline interpolant at @p time.
 *
 * Uses the cached segment (bits 19-26) when @p time lies in it, else its neighbour, else a bisection over the segments,
 * caches the one found and evaluates its cubic with cCSICubicSpline_evaluate. Times before the first segment use segment 0; when
 * the cached segment is the second-to-last, times past the end use the last.
 *
 * Likely bug: a time past the end (+0x4) while the cached segment is any other one reads past the segment array
 * (seg[cur + 2]) or never leaves the bisection, which keeps landing on the last segment.
 *
 * @param time  the input value
 * @return the interpolated value
 */
float cCubicSplineInterpolant::evaluate(float time)
{
    int last = NumSplines - 1;
    float* pend;
    if (last == (int)LastEvaluatedIndex) {
        pend = &MaxX;
    } else {
        pend = &CubicSplines[LastEvaluatedIndex + 1].X0;
    }
    cCSICubicSpline* seg = &CubicSplines[LastEvaluatedIndex];
    if (seg->X0 <= time && time <= *pend) {
        return cCSICubicSpline_evaluate_2(seg, time);
    }
    if (time < seg->X0) {
        if (time < CubicSplines[1].X0) {
            LastEvaluatedIndex = 0;
            return cCSICubicSpline_evaluate_2(CubicSplines, time);
        }
    } else {
        if ((int)LastEvaluatedIndex == last - 1) {
            LastEvaluatedIndex = last;
            return cCSICubicSpline_evaluate_2(&CubicSplines[last], time);
        }
        if (time < CubicSplines[LastEvaluatedIndex + 2].X0) {
            LastEvaluatedIndex = LastEvaluatedIndex + 1;
            return cCSICubicSpline_evaluate_2(&CubicSplines[LastEvaluatedIndex], time);
        }
    }
    int hi = last;
    int lo = 0;
    for (;;) {
        int mid = (hi + lo) / 2;
        cCSICubicSpline* midSeg = &CubicSplines[mid];
        float segStart = midSeg->X0;
        float segEnd;
        if (mid < last) {
            segEnd = midSeg[1].X0;
        } else {
            segEnd = MaxX;
        }
        if (segStart <= time) {
            if (time <= segEnd) {
                LastEvaluatedIndex = mid;
                return cCSICubicSpline_evaluate_2(midSeg, time);
            } else {
                lo = mid + 1;
            }
        } else {
            hi = mid;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("bx/cubicspline", SpewGraphPoints__23cCubicSplineInterpolant);
#ifdef SKIP_ASM
/**
 * Steps through a spline interpolant's range in 99 steps, evaluating it at each one and discarding the values.
 *
 * The range runs from the first segment's start x (+0x10 of the data) to the end (+0x4). A first loop over the same
 * steps is empty; this is what remains of a debug dump. Nothing calls it.
 */
void cCubicSplineInterpolant::SpewGraphPoints()
{
    float end = MaxX;
    float start = CubicSplines->X0;
    float step = (end - start) * 0.01010101f;
    for (float firstPassT = start; firstPassT <= end; firstPassT += step) {
    }
    for (float sampleT = start; sampleT <= end; sampleT += step) {
        evaluate(sampleT);
    }
}
#endif
//100%
INCLUDE_ASM("bx/cubicspline", SpewSplineNumbers__23cCubicSplineInterpolant);
#ifdef SKIP_ASM
// Number of spline segments (NumSplines, bits 11..18); the empty loop is a stripped debug walk.
static inline int cCubicSpline_getCount(cCubicSplineInterpolant* s) { return s->NumSplines; }

/**
 * Loops over a spline interpolant's segments (count in bits 11-18) doing nothing.
 *
 * An empty loop, what remains of a debug dump. Nothing calls it.
 */
void cCubicSplineInterpolant::SpewSplineNumbers()
{
    for (int i = 0; i < cCubicSpline_getCount(this); i++) {
    }
}
#endif
