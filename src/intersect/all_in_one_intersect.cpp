#include "vtable.h"
#include "common.h"
#include "object/debouncenode.h"
#include "world/patchrecord.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#include "intersect/worldinttypes.h"
#include "ai/rider.h"
#include "world/worldview.h"
#include "bx/appman.h"
#include "intersect/worldline.h"
#include "intersect/bxnash.h"
#include "intersect/nashcallbacks.h"
#include "intersect/overlaplist.h"
#include "object/animteeternode.h"
#include "object/boostnode.h"
#include "object/animobject.h"
#include "intersect/worldsphtree.h"
#include "intersect/worldsphere.h"
#include "object/rollermodifier.h"
#include "object/boostmodifier.h"
#include "object/railspacenode.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "object/railmodifier.h"
#include "bx/memnew.h"
#if !RETAIL_VTABLES
#include "intersect/aifwddiff.h"
#endif
#include "bx/math3d.h"

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", func_003400D8);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(intersect)

// gSphTreeAlignAxis: the eight corners (+-1, +-1, +-1, 0), written as one 32-float block.
struct sCorners_3400D8 {
    float v[32];
    void init()
    {
        v[0] = -1.0f;
        v[1] = -1.0f;
        v[2] = -1.0f;
        v[3] = 0.0f;
        v[4] = -1.0f;
        v[5] = -1.0f;
        v[6] = 1.0f;
        v[7] = 0.0f;
        v[8] = -1.0f;
        v[9] = 1.0f;
        v[10] = -1.0f;
        v[11] = 0.0f;
        v[12] = -1.0f;
        v[13] = 1.0f;
        v[14] = 1.0f;
        v[15] = 0.0f;
        v[16] = 1.0f;
        v[17] = -1.0f;
        v[18] = -1.0f;
        v[19] = 0.0f;
        v[20] = 1.0f;
        v[21] = -1.0f;
        v[22] = 1.0f;
        v[23] = 0.0f;
        v[24] = 1.0f;
        v[25] = 1.0f;
        v[26] = -1.0f;
        v[27] = 0.0f;
        v[28] = 1.0f;
        v[29] = 1.0f;
        v[30] = 1.0f;
        v[31] = 0.0f;
    }
};
extern sCorners_3400D8 gSphTreeAlignAxis_c __asm__("gSphTreeAlignAxis");


// Static initialisation of the unit's vector globals cfm_sav_* and the corner table gSphTreeAlignAxis
// (g++ __static_initialization_and_destruction_0).
/**
 * Constructs the unit's static constants: 56 colours and the eight unit-cube corners.
 *
 * Runs only for @p initialize non-zero and @p priority 0xFFFF (func_00341368 passes 1, 0xFFFF). The colours
 * (cfm_sav_*, four floats each) are the table also built in pathsys, memstd and all_in_one_scripter;
 * gSphTreeAlignAxis gets the corners (+-1, +-1, +-1, 0) in x-major order, the default axes riderspheretree's sphere-tree code
 * copies (g++ __static_initialization_and_destruction_0).
 *
 * @param initialize  non-zero to construct
 * @param priority  the init priority; only 0xFFFF does anything
 */
extern "C" void func_003400D8(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(intersect);
        gSphTreeAlignAxis_c.init();
    }
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", __10tAIFwdDiff);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The July 2003 prototype names this function tAIFwdDiff::tAIFwdDiff() (an out-of-line copy of the inline ctor).
#if RETAIL_VTABLES
struct tAIFwdDiffElem {
    float v;
    tAIFwdDiffElem() {}
};
class tAIFwdDiff {
public:
    tAIFwdDiffElem a[10][10];
    tAIFwdDiffElem b[9][9];
    tAIFwdDiffElem c[3][3];
    tAIFwdDiff();
};

/**
 * Constructs a tAIFwdDiff (an AI forward-difference table): there is nothing to initialise.
 *
 * The element constructors are empty, so all that is left are three empty counting loops over the rows of the 10x10,
 * 9x9 and 3x3 tables (a, b, c). cAIFwdDiffCache::Init calls it on each entry of a newly allocated cache.
 */
tAIFwdDiff::tAIFwdDiff()
{
}
#else
/**
 * Constructs a tAIFwdDiff (an AI forward-difference cache entry, intersect/aifwddiff.h): there is nothing to
 * initialise. cAIFwdDiffCache::Init calls it on each entry of a newly allocated cache.
 */
tAIFwdDiff::tAIFwdDiff()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", IntersectSubPatch__C19cWorldIntersectTypePC12tPatchRecordRfT2R8t4VectorT4T2);
#ifdef SKIP_ASM
/**
 * Does nothing: the base cWorldIntersectType default for the virtual slot cWorldLine fills with
 * cWorldLine::IntersectSubPatch.
 *
 * Slot 8 of cWorldRider_vtbl, cWorldSphTree_vtbl and cWorldSphere_vtbl (between IsBoxInt and IsInBoxTransformed), which
 * inherit it.
 */
void cWorldIntersectType::IntersectSubPatch(const tPatchRecord*, float&, float&, t4Vector&, t4Vector&, float&) const
{
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", GetIdealParam__C10cWorldLine);
#ifdef SKIP_ASM
/**
 * Returns the world line's capsule radius.
 *
 * Unlike the sphere and rider versions it neither doubles the value nor checks the active word.
 *
 * @return the radius stored at offset 0xA0 by the line's constructor
 */
float cWorldLine::GetIdealParam() const
{
    return idealParam;
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", GetIdealParam__C12cWorldSphere);
#ifdef SKIP_ASM
/**
 * Returns the world sphere's diameter, or -1 when the sphere is inactive.
 *
 * The sphere's constructor sets the first word to 1 unless it is told otherwise.
 *
 * @return 2 * the radius at offset 0x70, or -1.0 if the first word is 0
 */
float cWorldSphere::GetIdealParam() const
{
    if (mPrecision == kIntPrecision_Low) {
        return -1.0f;
    }
    return rad * 2.0f;
}
#endif

// The queries of cOverlapList and cBXNash for the cells inside their box (intersect/nash.h).
#ifdef SKIP_ASM
template void nash::Cell::descend(const OverlapInstancesCallback& oncell) const;
template void nash::Cell::descend(const OverlapTypedCallback& oncell) const;
template void nash::Cell::descend(const OverlapPatchesAndInstancesCallback& oncell) const;
template void nash::Cell::descend(const OverlapEverythingCallback& oncell) const;
template void nash::Cell::descend(const TerrainCallback& oncell) const;
template void nash::Cell::descend(const StaticObjectCallback& oncell) const;
template void nash::Cell::descend(const SplineCallback& oncell) const;
#endif
HEADER_INCLUDE_ASM("intersect/all_in_one_intersect", descend__H1Z24OverlapInstancesCallback_CQ24nash4CellRCX01_v);
HEADER_INCLUDE_ASM("intersect/all_in_one_intersect", descend__H1Z20OverlapTypedCallback_CQ24nash4CellRCX01_v);
HEADER_INCLUDE_ASM("intersect/all_in_one_intersect", descend__H1Z34OverlapPatchesAndInstancesCallback_CQ24nash4CellRCX01_v);
HEADER_INCLUDE_ASM("intersect/all_in_one_intersect", descend__H1Z25OverlapEverythingCallback_CQ24nash4CellRCX01_v);
HEADER_INCLUDE_ASM("intersect/all_in_one_intersect", descend__H1Z15TerrainCallback_CQ24nash4CellRCX01_v);
HEADER_INCLUDE_ASM("intersect/all_in_one_intersect", descend__H1Z20StaticObjectCallback_CQ24nash4CellRCX01_v);
HEADER_INCLUDE_ASM("intersect/all_in_one_intersect", descend__H1Z14SplineCallback_CQ24nash4CellRCX01_v);

//99.38%
INCLUDE_ASM("intersect/all_in_one_intersect", func_00341368__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static initialiser: func_003400D8(1, 0xFFFF).
 */
void func_00341368(void* self)
{
    func_003400D8(1, 0xffff);
}
#endif
