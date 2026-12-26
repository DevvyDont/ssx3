#ifndef INTERSECT_INTERSECTINFO_H
#define INTERSECT_INTERSECTINFO_H

#include "bx/math3d.h"
#include "layout.h"
#include "world/instancerecord.h"
#include "world/patchrecord.h"

struct bxSphereTree;
struct tSplineRecord;

// tIntersectInfo::HitType
enum tHitType { kHit_Mesh = 1, kHit_Surface = 2 };

// What a line or a set of spheres hit.
struct tIntersectInfo {
    t4Vector Ipos;                          // 0x00 where
    t4Vector Inorm;                         // 0x10 the surface's normal there
    t4Vector Ivel;                          // 0x20 how it moves
    t4Vector Iangvel;                       // 0x30
    float Iparam;                           // 0x40 how far along the shape, or how deep
    int HitType;                            // 0x44 tHitType
    bxSphereTree* SphTree;                  // 0x48
    int Stype;                              // 0x4C eSurfaceType
    tInstanceRecord* Inst;                  // 0x50 what was hit: an object, a patch or a spline
    tPatchRecord* Patch;                    // 0x54
    tSplineRecord* Spline;                  // 0x58
    int Mesh;                               // 0x5C the triangle
    int Face;                               // 0x60
    int Seg;                                // 0x64
    float T;                                // 0x68 where on the spline's segment
    float u;                                // 0x6C where in the patch
    float v;                                // 0x70

    tIntersectInfo() {}

    // Nothing hit yet.
    void Init()
    {
        HitType = kHit_Surface;
        Patch = 0;
        Inst = 0;
        Spline = 0;
        Mesh = -1;
        Face = -1;
        Seg = -1;
        Stype = -1;
        Ivel = t4vect_Zero;
        Iangvel = t4vect_Zero;
        T = 0.0f;
        u = 0.0f;
        v = 0.0f;
    }

    // A patch's m_sSurfaceFlags (On Tour's names).
    static int isPatchBoostSurface(short flags) { return flags & 0x10; }
    static int isPatchOrientableSurface(short flags) { return flags & 0x8; }
    static int isPatchResetSurface(short flags) { return flags & 0x2; }
};

CHECK_OFFSET(tIntersectInfo, Iparam, 0x40);
CHECK_OFFSET(tIntersectInfo, Inst, 0x50);
CHECK_OFFSET(tIntersectInfo, T, 0x68);
CHECK_SIZE(tIntersectInfo, 0x80);

// Which of two hits at the same distance comes first: an object before a patch, then by their ids, so that the order
// they were found in does not matter.
inline bool orderIntersectInfo(const tIntersectInfo& left, const tIntersectInfo& right)
{
    if (left.Inst) {
        if (!right.Inst) return true;
        return left.Inst->m_RID < right.Inst->m_RID;
    }
    if (right.Inst) return false;
    return left.Patch->m_RID < right.Patch->m_RID;
}

#endif /* INTERSECT_INTERSECTINFO_H */
