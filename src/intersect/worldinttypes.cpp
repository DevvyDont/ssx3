#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "world/worldrecords.h"
#include "ai/rider.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "intersect/worldsphere.h"
#include "ui/uithing.h"
#include "bx/math3d.h"
#include "intersect/worldinttypes.h"
#include "world/patchrecord.h"
#include "vu0prog.h"
#include "bx/mathconst.h"

#ifdef SKIP_ASM
#include "intersect/riderspheretree_shared.h"
#endif



//100%
INCLUDE_ASM("intersect/worldinttypes", func_0032B460);
#ifdef SKIP_ASM
/**
 * Does nothing; nothing calls it or stores its address.
 */
extern "C" void func_0032B460(void) {

}
#endif
//100%
INCLUDE_ASM("intersect/worldinttypes", sphTreeRLE);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: the inner run loop wrapped in a non-empty `do { ... } while (0)`, and the stand-in local `one = 1` for the `1 < minRun` test (li + slt instead of slti); plain form 94.74% (97.65% without the wrapper only, 95.24% without `one` only). Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern "C" void MEM_fill(void* dst, int c, int n);

/**
 * Run-length encodes a byte buffer in the format sphTreeUnRLE decodes.
 *
 * Writes literal blocks as a count byte -n followed by n bytes and repeated runs (at least max(2, @p minRun) bytes) as
 * n - 1 followed by the byte, both at most 0x7F long, then a 0 terminator. A run that reaches the end of the input is
 * shortened by one. Looking for a run it reads one byte past the end of @p in. Nothing calls it.
 *
 * @param start  the output buffer
 * @param in  the input bytes
 * @param len  the number of input bytes
 * @param minRun  the shortest repeat to encode as a run; values below 2 mean 2
 * @return the number of bytes written, terminator included
 */
extern "C" int sphTreeRLE(unsigned char* start, unsigned char* in, int len, int minRun)
{
    unsigned char* out = start;
    unsigned char* end = in + len;
    int one = 1;
    int min = 2;
    if (one < minRun) {
        min = minRun;
    }
    while (in < end) {
        unsigned char* cursor = in;
        int run = 0;
        int lit = 0;
        unsigned char* runEnd;
        while (run == 0 && lit < 0x7F && cursor < end) {
            unsigned char runByte = *cursor;
            run = 1;
            runEnd = cursor + 1;
            if (runByte == cursor[1] && runEnd < end) {
                do {
                    do {
                        runEnd++;
                        run++;
                    } while (runByte == *runEnd && runEnd < end && run < 0x7F);
                } while (0);
            }
            if (runEnd == end && 1 < run) {
                run--;
                runEnd = end - 1;
            }
            if (run < min) {
                lit += run;
                run = 0;
                cursor = runEnd;
            }
        }
        if (0x7F < lit) {
            lit = 0x7F;
        }
        if (lit != 0) {
            MEM_fill(out++, -lit, 1);
            while (lit-- != 0) {
                *out++ = *in++;
            }
        }
        if (run != 0) {
            run--;
            MEM_fill(out++, run, 1);
            *out++ = *in++;
            in += run;
        }
    }
    MEM_fill(out++, 0, 1);
    return out - start;
}
#endif

//100%
INCLUDE_ASM("intersect/worldinttypes", sphTreeUnRLE);
#ifdef SKIP_ASM
// Run-length decode (PackBits style) into dst: a negative count -n copies the next n bytes, a positive count n
// repeats the next byte n+1 times, 0 terminates. Returns the number of bytes written.
// PORT: the unit declares it later as void*(void*, void*); defined under its own name bound to the symbol.
extern "C" int sphTreeUnRLE_impl(char* dst, signed char* src) __asm__("sphTreeUnRLE");
/**
 * Decodes run-length encoded sphere tree data.
 *
 * Each count byte c is followed by -c literal bytes when negative, or by one byte to repeat c + 1 times when positive;
 * 0 ends the data. A null @p src gives 0. SphereTree_AllocBuf calls it to unpack compressed trees.
 *
 * @param dst  the output buffer (On Tour dest)
 * @param src  the encoded data, or 0
 * @return the number of bytes written
 */
extern "C" int sphTreeUnRLE_impl(char* dst, signed char* src)
{
    if (src == 0)
        return 0;
    char* out = dst;
    int code;
    do {
        code = *src++;
        if (code < 0) {
            int n = -code;
            do {
                *out++ = *src++;
            } while (--n);
        } else {
            int n = code + 1;
            if (code == 0)
                break;
            do {
                *out++ = *src;
            } while (--n);
            src++;
        }
    } while (code != 0);
    return out - dst;
}
#endif

//100%
INCLUDE_ASM("intersect/worldinttypes", gIsPointInsideTri);
#ifdef SKIP_ASM
// VU0 microprogram entry (micro-memory address 0x6E0; resolved via undefined_syms_auto.txt)
extern char D_6E0[];

/**
 * Tells whether a point lies inside a triangle, using a VU0 micro-program.
 *
 * Loads the four vectors into vf10..vf13, runs the VU0 micro-program at micro address 0x6E0 and returns whether it left
 * vi2 nonzero. A tolerance some callers pass in $f12 (SphereTree::isSphereInsideTri passes 1e-4) is not read. Called by the triangle
 * tests (cRiderSphereTree_IsTriCollision and its 2-sided form, cWorldLine::IsTriInt, cWorldSphere::IsTriInt and its
 * 2-sided form) and SphereTree::isSphereInsideTri.
 *
 * @param corner1  first corner (On Tour p1)
 * @param corner2  second corner (On Tour p2)
 * @param corner3  third corner (On Tour p3)
 * @param testPoint  the point to test (On Tour cen)
 * @return true when the point is inside, else false
 */
// Loads four vectors into vf10-vf13, runs the VU0 microprogram at D_6E0 and
// returns whether it left a nonzero result in vi2.
// PORT: PS2-only VU0 microprogram call (ctc2/vcallmsr/cfc2); other builds call Vu0PointInTriangle
// (include/vu0prog.h).
extern "C" bool gIsPointInsideTri(t4Vector* corner1, t4Vector* corner2, t4Vector* corner3, t4Vector* testPoint)
{
    int hit;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf10, 0x0(%1)\n"
        "lqc2      $vf11, 0x0(%2)\n"
        "lqc2      $vf12, 0x0(%3)\n"
        "lqc2      $vf13, 0x0(%4)\n"
        "ctc2.ni   %5, $vi27\n"
        "vnop\n"
        "vnop\n"
        "vcallmsr  $vi27\n"
        "cfc2.i    %0, $vi2\n"
        ".set pop\n"
        : "=r"(hit)
        : "r"(corner1), "r"(corner2), "r"(corner3), "r"(testPoint), "0"((int)D_6E0 >> 3));
#else
    hit = Vu0PointInTriangle(*corner1, *corner2, *corner3, *testPoint);
#endif /* EE_INLINE_ASM */
    return hit != 0;
}
#endif

//100%
INCLUDE_ASM("intersect/worldinttypes", cWorldIntersectType_IsPatchInt);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sCell_B6E0 {
    t4Vector n[2];   // 0x00 triangle normals (1e10 = not computed, 1e11 = degenerate)
    t4Vector lo;     // 0x20 bounds (lo.x 1e10 = not computed)
    t4Vector hi;     // 0x30
};

struct sPatch_B6E0 {
    char pad_0x00[0x10];
    t4Vector verts[10][10];  // 0x0010
    sCell_B6E0 fine[9][9];      // 0x0650
    sCell_B6E0 coarse[3][3];    // 0x1A90
};




// PORT: PS2-only VU0 inline asm (bounds of four points).
static inline void Bounds_B6E0(sCell_B6E0* c, const t4Vector& a, const t4Vector& b,
                               const t4Vector& d, const t4Vector& e)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf2, %2\n"
        "lqc2      $vf3, %3\n"
        "lqc2      $vf4, %4\n"
        "lqc2      $vf5, %5\n"
        "vmax.xyzw $vf6, $vf2, $vf3\n"
        "vmini.xyzw $vf7, $vf2, $vf3\n"
        "vmax.xyzw $vf8, $vf4, $vf5\n"
        "vmini.xyzw $vf9, $vf4, $vf5\n"
        "vmax.xyzw $vf6, $vf6, $vf8\n"
        "vmini.xyzw $vf7, $vf7, $vf9\n"
        "sqc2      $vf6, %0\n"
        "sqc2      $vf7, %1\n"
        : "=m"(c->hi), "=m"(c->lo)
        : "m"(a), "m"(b), "m"(d), "m"(e));
#else
    float c_hi_x = MaxOf(MaxOf(a.x, b.x), MaxOf(d.x, e.x));
    float c_hi_y = MaxOf(MaxOf(a.y, b.y), MaxOf(d.y, e.y));
    float c_hi_z = MaxOf(MaxOf(a.z, b.z), MaxOf(d.z, e.z));
    float c_hi_w = MaxOf(MaxOf(a.w, b.w), MaxOf(d.w, e.w));
    float c_lo_x = MinOf(MinOf(a.x, b.x), MinOf(d.x, e.x));
    float c_lo_y = MinOf(MinOf(a.y, b.y), MinOf(d.y, e.y));
    float c_lo_z = MinOf(MinOf(a.z, b.z), MinOf(d.z, e.z));
    float c_lo_w = MinOf(MinOf(a.w, b.w), MinOf(d.w, e.w));
    c->hi.x = c_hi_x;
    c->hi.y = c_hi_y;
    c->hi.z = c_hi_z;
    c->hi.w = c_hi_w;
    c->lo.x = c_lo_x;
    c->lo.y = c_lo_y;
    c->lo.z = c_lo_z;
    c->lo.w = c_lo_w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (unit normal of triangle a b c; returns 1/|n|).
static inline float TriNormal_B6E0(t4Vector& n, const t4Vector& a, const t4Vector& b,
                                  const t4Vector& c)
{
#if EE_INLINE_ASM
    union { int i; float f; } inv;
    __asm__(
        "lqc2      $vf2, %2\n"
        "lqc2      $vf3, %3\n"
        "lqc2      $vf4, %4\n"
        "vsub.xyzw $vf5, $vf2, $vf3\n"
        "vsub.xyzw $vf6, $vf3, $vf4\n"
        "vopmula.xyz ACC, $vf5, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf5\n"
        "vsub.w    $vf7, $vf7, $vf7\n"
        "vaddw.x   $vf8, $vf0, $vf0w\n"
        "vmul.xyzw $vf9, $vf7, $vf7\n"
        "vadday.x  ACC, $vf9, $vf9y\n"
        "vmaddaz.x ACC, $vf8, $vf9z\n"
        "vmaddw.x  $vf9, $vf8, $vf9w\n"
        "vrsqrt    Q, $vf0w, $vf9x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf7, Q\n"
        "vaddw.x   $vf10, $vf0, $vf0w\n"
        "vmulq.xyzw $vf10, $vf10, Q\n"
        "qmfc2.ni  %1, $vf10\n"
        "sqc2      $vf5, %0\n"
        : "=m"(n), "=r"(inv.i)
        : "m"(a), "m"(b), "m"(c));
    return inv.f;
#else
    float abx = a.x - b.x, aby = a.y - b.y, abz = a.z - b.z;
    float bcx = b.x - c.x, bcy = b.y - c.y, bcz = b.z - c.z;
    float nx = aby * bcz - bcy * abz;
    float ny = abz * bcx - bcz * abx;
    float nz = abx * bcy - bcx * aby;
    // vrsqrt of 0 gives +max on VU0 (no Inf / NaN): a degenerate triangle gets the normal 0 and a huge 1 / |n|
    float lenSq = nx * nx + ny * ny + nz * nz;
    float inv = lenSq > 0.0f ? 1.0f / __builtin_sqrtf(lenSq) : __FLT_MAX__;
    n.x = nx * inv;
    n.y = ny * inv;
    n.z = nz * inv;
    n.w = 0.0f;
    return inv;
#endif /* EE_INLINE_ASM */
}

// does the cell's bounding box overlap the query box?
static inline int Overlap_B6E0(const sCell_B6E0* c, const cWorldIntersectType* q)
{
    return q->boxMax.x > c->lo.x && q->boxMin.x < c->hi.x
        && q->boxMax.y > c->lo.y && q->boxMin.y < c->hi.y
        && q->boxMax.z > c->lo.z && q->boxMin.z < c->hi.z;
}

// the cell's k-th triangle normal, built on first use (99999997952 marks a degenerate triangle)
static inline t4Vector& CellNormal_B6E0(sCell_B6E0* cell, int k, const t4Vector& a,
                                           const t4Vector& b, const t4Vector& c)
{
    if (cell->n[k].x == 1.0e10f) {
        if (TriNormal_B6E0(cell->n[k], a, b, c) > 10.0f)
            cell->n[k].x = 1.0e11f;
    }
    return cell->n[k];
}

/**
 * Intersects a world query with a tessellated terrain patch, trying the cell remembered in a hint first.
 *
 * Low precision (mPrecision kIntPrecision_Low) walks the 3 x 3 coarse cells (+0x1A90 of the tessellation, every third
 * vertex); otherwise the 9 x 9 fine cells (+0x650). Each cell's bounds and its two triangles' normals are computed on
 * first use (1e10 marks "not yet", a normal flagged 99999997952 a degenerate triangle). A cell whose bounds overlap the
 * query box (boxMin / boxMax) has its triangles tested with IsTriInt, skipping triangles whose normal points along
 * rejectNormal (dot > 0.8) when useRejectNormal is set.
 *
 * On a hit the uv is the cell centre (refined by IntersectSubPatch at kIntPrecision_High), and the hint remembers
 * patch, cell and triangle. When the hinted cell misses, the hint is cleared and all cells are walked. Called by
 * cOverlapList::terrainIntersect and TerrainCallback_intersectpatch once cAIFwdDiffCache::GetFwdDiff has fetched the
 * tessellation.
 *
 * @param pPatch  the terrain patch record
 * @param pFwdDiff  its tessellation (viewed as sPatch_B6E0: the 10 x 10 vertices and the cells)
 * @param ipos  out: the hit position
 * @param inorm  out: the hit normal
 * @param hitParam  out: the hit parameter
 * @param uv  out: the hit's patch u, v
 * @param hint  the hint, or 0
 * @return true on a hit, else false
 */
bool cWorldIntersectType::IsPatchInt(const tPatchRecord* pPatch, tAIFwdDiff* pFwdDiff, t4Vector& ipos, t4Vector& inorm,
        float& hitParam, t2Vector& uv, tIntHint* hint) const
{
    sPatch_B6E0* patch = (sPatch_B6E0*)pFwdDiff;
    // the cached cell's row is scaled by its own step variable: the binary keeps it in a
    // second register next to step and multiplies only the row index by it
    int rowStep;
    int step;
    int n;
    int skip;
    float scale;
    float half;
    sCell_B6E0* cell;
    if (mPrecision == 0) {
        step = 3;
        rowStep = 3;
        skip = 21;
        n = 3;
        scale = 1.0f / 3.0f;
        half = 1.0f / 6.0f;
        cell = patch->coarse[0];
    } else {
        step = 1;
        rowStep = 1;
        skip = 1;
        n = 9;
        scale = 1.0f / 9.0f;
        half = 1.0f / 18.0f;
        cell = patch->fine[0];
    }
    if (hint != 0 && hint->mPatch == pPatch && hint->mPrecision == mPrecision) {
        sCell_B6E0* cachedCell;
        if (hint->mPrecision == 0)
            cachedCell = &patch->coarse[hint->mU][hint->mV];
        else
            cachedCell = &patch->fine[hint->mU][hint->mV];
        t4Vector* corner00 = &patch->verts[hint->mU * rowStep][hint->mV * step];
        t4Vector* corner10 = corner00 + step * 10;
        t4Vector* corner01 = corner00 + step;
        t4Vector* corner11 = corner10 + step;
        if (cachedCell->lo.x == 1.0e10f)
            Bounds_B6E0(cachedCell, *corner00, *corner10, *corner01, *corner11);
        if (hint->mFirstTri) {
            t4Vector& triNormal0 = CellNormal_B6E0(cachedCell, 0, *corner11, *corner10, *corner01);
            if (triNormal0.x != 1.0e11f && (!useRejectNormal || Dot_A1C0(triNormal0, rejectNormal) <= 0.8f)) {
                if (IsTriInt(*corner11, *corner10, *corner01, triNormal0, ipos, inorm, hitParam)) {
                    float hitU = hint->mU * scale + half;
                    float hitV = hint->mV * scale + half;
                    if (mPrecision == kIntPrecision_High) {
                        IntersectSubPatch(pPatch, hitU, hitV, ipos, inorm, hitParam);
                    }
                    uv.x = hitU;
                    uv.y = hitV;
                    return true;
                }
            }
        } else {
            t4Vector& triNormal1 = CellNormal_B6E0(cachedCell, 1, *corner01, *corner10, *corner00);
            if (triNormal1.x != 1.0e11f && (!useRejectNormal || Dot_A1C0(triNormal1, rejectNormal) <= 0.8f)) {
                if (IsTriInt(*corner01, *corner10, *corner00, triNormal1, ipos, inorm, hitParam)) {
                    float hitU = hint->mU * scale + half;
                    float hitV = hint->mV * scale + half;
                    if (mPrecision == kIntPrecision_High) {
                        IntersectSubPatch(pPatch, hitU, hitV, ipos, inorm, hitParam);
                    }
                    uv.x = hitU;
                    uv.y = hitV;
                    return true;
                }
            }
        }
        hint->mPatch = 0;
        hint->mU = 0;
        hint->mV = 0;
        hint->mFirstTri = 0;
        hint->mPrecision = 0;
    }
    t4Vector* corner00 = patch->verts[0];
    for (int cellU = 0; cellU < n; cellU++) {
        t4Vector* corner10 = corner00 + step * 10;
        t4Vector* corner01 = corner00 + step;
        t4Vector* corner11 = corner10 + step;
        for (int cellV = 0; cellV < n; cellV++) {
            if (cell->lo.x == 1.0e10f)
                Bounds_B6E0(cell, *corner00, *corner10, *corner01, *corner11);
            if (Overlap_B6E0(cell, this)) {
                t4Vector& triNormal0 = CellNormal_B6E0(cell, 0, *corner11, *corner10, *corner01);
                if (triNormal0.x != 1.0e11f
                        && (!useRejectNormal || Dot_A1C0(triNormal0, rejectNormal) <= 0.8f)) {
                    if (IsTriInt(*corner11, *corner10, *corner01, triNormal0, ipos, inorm, hitParam)) {
                        float hitU = cellU * scale + half;
                        float hitV = cellV * scale + half;
                        if (mPrecision == kIntPrecision_High) {
                            IntersectSubPatch(pPatch, hitU, hitV, ipos, inorm, hitParam);
                        }
                        uv.x = hitU;
                        uv.y = hitV;
                        if (hint) {
                            hint->mPatch = pPatch;
                            hint->mU = cellU;
                            hint->mV = cellV;
                            hint->mFirstTri = 1;
                            hint->mPrecision = mPrecision;
                        }
                        return true;
                    }
                }
                t4Vector& triNormal1 = CellNormal_B6E0(cell, 1, *corner01, *corner10, *corner00);
                if (triNormal1.x != 1.0e11f
                        && (!useRejectNormal || Dot_A1C0(triNormal1, rejectNormal) <= 0.8f)) {
                    if (IsTriInt(*corner01, *corner10, *corner00, triNormal1, ipos, inorm, hitParam)) {
                        float hitU = cellU * scale + half;
                        float hitV = cellV * scale + half;
                        if (mPrecision == kIntPrecision_High) {
                            IntersectSubPatch(pPatch, hitU, hitV, ipos, inorm, hitParam);
                        }
                        uv.x = hitU;
                        uv.y = hitV;
                        if (hint) {
                            hint->mPatch = pPatch;
                            hint->mU = cellU;
                            hint->mV = cellV;
                            hint->mFirstTri = 0;
                            hint->mPrecision = mPrecision;
                        }
                        return true;
                    }
                }
            }
            corner00 += step;
            corner10 += step;
            corner01 += step;
            corner11 += step;
            cell++;
        }
        corner00 += skip;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("intersect/worldinttypes", IsMeshInt__C19cWorldIntersectTypeP14tPolyModelMeshiP14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Intersects the query with a polygon mesh and records the hits.
 *
 * For meshes of fewer than 11 triangles tests each triangle with IsTriInt (one-sided) or Is2SidedTriInt
 * (two-sided), skipping triangles whose normal points along rejectNormal (dot > 0.8) when useRejectNormal is set;
 * larger meshes first test each 10-face box (IsInBoxTransformed). Each hit fills a record in @p out (type 2,
 * position, normal). The hit capacity On Tour passes as num is not declared here: retail writes every hit; the host
 * reads it as @p cap and stops there (the hit-array guard, worldinttypes.h HostHitArrayFull).
 *
 * @param mesh  the polygon mesh
 * @param flag  nonzero for two-sided triangles (On Tour is2Sided)
 * @param out   out: the hit records
 * @param cap   (host only) the number of records @p out holds
 * @return the number of hits
 */
int cWorldIntersectType::IsMeshInt(tPolyModelMesh* mesh, int flag, tIntersectInfo* out
#ifdef HOST
                                   , int cap
#endif /* HOST */
                                   ) const
{
    t4Vector pos;
    t4Vector hn;
    float hitParam;
    int n = 0;
    if (mesh->NumFaces < 11) {
        for (int i = 0; i < mesh->NumFaces; i++) {
            t4Vector* nrm = &mesh->Normal[i];
            if (useRejectNormal != 0 && Vec4Dot(*nrm, rejectNormal) > 0.8f) {
                continue;
            }
            t4Vector* vertices = mesh->Vertex;
            t4Vector* corner0 = &vertices[mesh->Face[i][0]];
            t4Vector* corner1 = &vertices[mesh->Face[i][1]];
            t4Vector* corner2 = &vertices[mesh->Face[i][2]];
            int isHit;
            if (flag != 0) {
                isHit = Is2SidedTriInt(*corner0, *corner1, *corner2, *nrm, pos, hn, hitParam);
            } else {
                isHit = IsTriInt(*corner0, *corner1, *corner2, *nrm, pos, hn, hitParam);
            }
            if (isHit == 0) {
                continue;
            }
#ifdef HOST
            if (n >= cap) {             // the hit-array guard: retail writes past the caller's array
                HostHitArrayFull("cWorldIntersectType_IsMeshInt", cap);
                return n;
            }
#endif /* HOST */
            tIntersectInfo* record = &out[n];
            record->Patch = 0;
            record->HitType = 2;
            record->Face = -1;
            record->Inst = 0;
            record->Spline = 0;
            record->Mesh = -1;
            record->Seg = -1;
            record->Stype = -1;
            (record->Ivel) = t4vect_Zero;
            (record->Iangvel) = t4vect_Zero;
            record->T = 0.0f;
            record->u = 0.0f;
            record->v = 0.0f;
            (record->Ipos) = pos;
            (record->Inorm) = hn;
            record->Iparam = hitParam;
            record->Face = i;
            record->Patch = 0;
            n++;
        }
    } else {
        int nb = (mesh->NumFaces + 9) / 10;
        for (int boxIndex = 0; boxIndex < nb; boxIndex++) {
            tPolyBoundBox* box = &mesh->Boxes[boxIndex];
            if (!IsInBoxTransformed(box->MinPoint, box->MaxPoint)) {
                continue;
            }
            int end = (boxIndex + 1) * 10 < mesh->NumFaces ? (boxIndex + 1) * 10 : mesh->NumFaces;
            for (int i = boxIndex * 10; i < end; i++) {
                t4Vector* nrm = &mesh->Normal[i];
                if (useRejectNormal != 0 && Vec4Dot(*nrm, rejectNormal) > 0.8f) {
                    continue;
                }
                t4Vector* vertices = mesh->Vertex;
                t4Vector* corner0 = &vertices[mesh->Face[i][0]];
                t4Vector* corner1 = &vertices[mesh->Face[i][1]];
                t4Vector* corner2 = &vertices[mesh->Face[i][2]];
                int isHit;
                if (flag != 0) {
                    isHit = Is2SidedTriInt(*corner0, *corner1, *corner2, *nrm, pos, hn, hitParam);
                } else {
                    isHit = IsTriInt(*corner0, *corner1, *corner2, *nrm, pos, hn, hitParam);
                }
                if (isHit == 0) {
                    continue;
                }
#ifdef HOST
                if (n >= cap) {             // the hit-array guard: retail writes past the caller's array
                    HostHitArrayFull("cWorldIntersectType_IsMeshInt", cap);
                    return n;
                }
#endif /* HOST */
                tIntersectInfo* record = &out[n];
                record->Patch = 0;
                record->HitType = 2;
                record->Face = -1;
                record->Inst = 0;
                record->Spline = 0;
                record->Mesh = -1;
                record->Seg = -1;
                record->Stype = -1;
                (record->Ivel) = t4vect_Zero;
                (record->Iangvel) = t4vect_Zero;
                record->T = 0.0f;
                record->u = 0.0f;
                record->v = 0.0f;
                (record->Ipos) = pos;
                (record->Inorm) = hn;
                record->Iparam = hitParam;
                record->Face = i;
                record->Patch = 0;
                n++;
            }
        }
    }
    return n;
}
#endif
