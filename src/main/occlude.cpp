#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "world/worldview.h"
#include "bx/math3d.h"
#include "render/occlusionman.h"
#include "render/ps2graphicsman.h"
#include "movie/mcoverlaymanager.h"
#include "main/ssxapp.h"
#include "util/bxmemcard.h"
#include "util/locale.h"
#include "be/beintplayer.h"
#include "libc.h"
#include "util/bxps2memcard.h"

//100%
INCLUDE_ASM("main/occlude", cOcclusionMan_cOcclusionMan__FPv);
#ifdef SKIP_ASM
/**
 * Constructs the occlusion manager with no curtains: no planes, none in view, none active.
 */
cOcclusionMan::cOcclusionMan()
{
    m_iNumPlanes = 0;
    m_iNumInView = 0;
    m_iNumActive = 0;
    m_pPlanes = 0;
}
#endif

//100%
INCLUDE_ASM("main/occlude", _$_13cOcclusionMan);
#ifdef SKIP_ASM
/**
 * Destroys the occlusion manager, which has nothing to release: frees it (operator_delete) when g++'s delete flag bit 0
 * is set.
 */
cOcclusionMan::~cOcclusionMan()
{
}
#endif

//100%
INCLUDE_ASM("main/occlude", cOcclusionMan_addVisCurtain);
#ifdef SKIP_ASM
/**
 * Adds an occlusion curtain to the front of the manager's plane list and increments the count.
 *
 * @param curtain  the curtain record
 */
void cOcclusionMan::addVisCurtain(tVisCurtainRecord* curtain)
{
    curtain->next = m_pPlanes;
    curtain->prev = 0;
    if (m_pPlanes != 0) {
        m_pPlanes->prev = curtain;
    }
    m_pPlanes = curtain;
    m_iNumPlanes++;
}
#endif

//100%
INCLUDE_ASM("main/occlude", cOcclusionMan_removeVisCurtain);
#ifdef SKIP_ASM
/**
 * Unlinks an occlusion curtain from the manager's plane list (updating the head when it was first) and decrements the
 * count.
 *
 * @param curtain  the curtain record
 */
void cOcclusionMan::removeVisCurtain(tVisCurtainRecord* curtain)
{
    if (curtain->prev != 0) {
        curtain->prev->next = curtain->next;
    }
    if (curtain->next != 0) {
        curtain->next->prev = curtain->prev;
    }
    if (curtain == m_pPlanes) {
        m_pPlanes = curtain->next;
    }
    m_iNumPlanes--;
}
#endif

//100%
INCLUDE_ASM("main/occlude", cOcclusionMan_updateView);
#ifdef SKIP_ASM
extern "C" void cOcclusionMan_updateVisPlane(cOcclusionMan* self, t4Vector* eye, tVisCurtainRecord* frustum);

// t4Vector with constructors (the vectors here are built and returned by value).
struct t4VectorInit : t4Vector {
    t4VectorInit() {}
    t4VectorInit(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

// The graphics manager's ClipBoundBox (slot 93; int in render/graphicsman.h) as this caller reads it: as a bool (the
// int form compiles differently).
typedef sVEntry<bool(void*, t4Vector*, t4Vector*, t4Matrix*)> tClipBoundBoxSlot;

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorInit vu0Scale_25C0(const t4VectorInit& v, float s)
{
#if EE_INLINE_ASM
    t4VectorInit r;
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
    return t4VectorInit(v.x * s, v.y * s, v.z * s, v.w * s);
#endif /* EE_INLINE_ASM */
}

static inline t4VectorInit rowPos_25C0(const t4Matrix* m)
{
    return *(const t4VectorInit*)&m->row[3];
}

static inline t4VectorInit mulT_25C0(const t4Matrix* m, const t4VectorInit& v)
{
    return t4VectorInit(v.x * m->row[0].x + v.y * m->row[0].y + v.z * m->row[0].z + v.w * m->row[0].w,
                        v.x * m->row[1].x + v.y * m->row[1].y + v.z * m->row[1].z + v.w * m->row[1].w,
                        v.x * m->row[2].x + v.y * m->row[2].y + v.z * m->row[2].z + v.w * m->row[2].w,
                        v.x * m->row[3].x + v.y * m->row[3].y + v.z * m->row[3].z + v.w * m->row[3].w);
}

static inline t4Matrix* camMtx_25C0()
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    return (t4Matrix*)ps2GraphicsMan->GetView();
}

/**
 * Picks the occlusion curtains for this view: the nearest two that the camera box @p bb overlaps and that face the
 * camera.
 *
 * Clears the active count (m_iNumActive) and mask (m_uiVisMask); returns when no curtains are registered
 * (m_iNumPlanes). Takes the eye position from the graphics manager's view (slot 35, cPS2GraphicsMan_GetView) and a
 * matrix from slot 43 (GetNetMatrix). Each curtain whose bounds (m_fvMin..m_fvMax) overlap @p bb, survive
 * cPS2GraphicsMan_ClipBoundBox (slot 93) and face the eye (the dot product with its plane m_fvPlaneCoeffs is not
 * positive) goes into the in-view table (m_InView, count m_iNumInView) with its squared distance to m_fvBSphere. The
 * table is sorted nearest first (qsort with cOcclusionMan__VisSortFunc); for the first two it sets the mask bit, builds
 * the clip planes (cOcclusionMan_updateVisPlane) and hands them to vu0_storeVectorAndMatrix. Likely bug: the in-view table has 32
 * entries and the count is not checked.
 *
 * @param bb  the camera's bounding box
 */
void cOcclusionMan::updateView(const tBoundBox& bb)
{
    m_iNumActive = 0;
    m_uiVisMask = 0;
    if (m_iNumPlanes == 0)
        return;
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    t4Matrix mtx = ps2GraphicsMan->GetNetMatrix();
    t4VectorInit eye = vu0Scale_25C0(rowPos_25C0(camMtx_25C0()), -1.0f);
    eye = mulT_25C0(camMtx_25C0(), eye);
    m_iNumInView = 0;
    eye.w = 1.0f;
    tVisCurtainRecord* it = m_pPlanes;
    while (it != 0) {
        tVisCurtainRecord* candidate = it;
        it = it->next;
        tBoundBox box;
        box.MinPoint.x = candidate->m_fvMin[0];
        box.MinPoint.y = candidate->m_fvMin[1];
        box.MinPoint.z = candidate->m_fvMin[2];
        box.MinPoint.w = 1.0f;
        box.MaxPoint.x = candidate->m_fvMax[0];
        box.MaxPoint.y = candidate->m_fvMax[1];
        box.MaxPoint.z = candidate->m_fvMax[2];
        box.MaxPoint.w = 1.0f;
        int ov = bb.MinPoint.x <= box.MaxPoint.x && box.MinPoint.x <= bb.MaxPoint.x
              && bb.MinPoint.y <= box.MaxPoint.y && box.MinPoint.y <= bb.MaxPoint.y
              && bb.MinPoint.z <= box.MaxPoint.z && box.MinPoint.z <= bb.MaxPoint.z;
        if (ov) {
            cPS2GraphicsMan* graphics = GrMan;
#if RETAIL_VTABLES
            tClipBoundBoxSlot* vt = (tClipBoundBoxSlot*)VPTR_OF(cGraphicsMan, graphics);
            bool vis = !vt[93].fn(vthis(graphics, vt[93]), &box.MinPoint, &box.MaxPoint, &mtx); // slot 93: ClipBoundBox
#else
            bool vis = !graphics->ClipBoundBox(box.MinPoint, box.MaxPoint, mtx);
#endif /* RETAIL_VTABLES */
            if (vis) {
                if (!(0.0f < Vec4Dot(eye, candidate->m_fvPlaneCoeffs))) {
                    float distSq = Vec3DistanceSquared(eye, candidate->m_fvBSphere);
                    m_InView[m_iNumInView].pVis = candidate;
                    m_InView[m_iNumInView].fDist = distSq;
                    m_iNumInView++;
                }
            }
        }
    }
    if (m_iNumInView == 0)
        return;
    qsort(m_InView, m_iNumInView, 8, cOcclusionMan__VisSortFunc);
    int n = m_iNumInView;
    if (n > 2)
        n = 2;
    m_iNumActive = n;
    for (int i = 0; i < m_iNumActive; i++) {
        m_uiVisMask |= 1 << i;
        updateVisPlane(eye, m_InView[i].pVis);
        vu0_storeVectorAndMatrix(i, &m_InView[i].pVis->m_fvPlaneCoeffs,
                                 (const t4Matrix*)(&m_InView[i].pVis->m_fvVisFrustum));
    }
}
#endif

//100%
INCLUDE_ASM("main/occlude", cOcclusionMan__VisSortFunc);
#ifdef SKIP_ASM
/**
 * Compares two in-view entries (tVisInView) by their distance (fDist), nearest first, for the sort in
 * cOcclusionMan_updateView.
 *
 * @param lhs  first entry
 * @param rhs  second entry
 * @return -1, 0 or 1
 */
extern "C" int cOcclusionMan__VisSortFunc(const void* lhs, const void* rhs)
{
    float fa = ((const tVisInView*)lhs)->fDist;
    float fb = ((const tVisInView*)rhs)->fDist;
    if (fa < fb) {
        return -1;
    }
    if (fb < fa) {
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("main/occlude", cOcclusionMan_updateVisPlane);
#ifdef SKIP_ASM
static inline void makePlane_29B0(tVisCurtainRecord* f, int i, const t4Vector& eye, const t4Vector& c0,
                                  const t4Vector& c1)
{
    t4Vector a;
    t4Vector b;
    t4Vector n;
    a = Vec4Sub(c1, eye);
    b = Vec4Sub(c0, eye);
    n = Vec4Normalize(Vec3Cross(a, b));
    n.w = -Vec4Dot(eye, n);
    f->m_fvVisFrustum[i].m[0] = n.x;
    f->m_fvVisFrustum[i].m[1] = n.y;
    f->m_fvVisFrustum[i].m[2] = n.z;
    f->m_fvVisFrustum[i].m[3] = n.w;
}

/**
 * Builds the four clip planes of an occlusion curtain (m_fvVisFrustum) from the eye position and the curtain's corners
 * (m_fvCorners, one plane per edge: corner 0-1, 1-2, 2-3, 3-0).
 *
 * @param eyep  the eye position
 * @param frustumPtr  the curtain record
 */
void cOcclusionMan::updateVisPlane(const t4Vector& eyep, tVisCurtainRecord* frustumPtr)
{
    const t4Vector& eye = eyep;
    tVisCurtainRecord* frustum = frustumPtr;
    makePlane_29B0(frustum, 0, eye, frustum->m_fvCorners[0], frustum->m_fvCorners[1]);
    makePlane_29B0(frustum, 1, eye, frustum->m_fvCorners[1], frustum->m_fvCorners[2]);
    makePlane_29B0(frustum, 2, eye, frustum->m_fvCorners[2], frustum->m_fvCorners[3]);
    makePlane_29B0(frustum, 3, eye, frustum->m_fvCorners[3], frustum->m_fvCorners[0]);
}
#endif
