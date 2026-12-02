#include "common.h"
#include "vtable.h"
#include "render/ps2bezierman.h"
#include "placementnew.h"

extern "C" void cBezierMan_cBezierMan(void* self);
extern "C" void __12cBezierCache(void* self);
extern "C" void cPS2BezierMan_Init(void* self);
extern void* cPS2BezierMan_vtbl[16];

//100%
INCLUDE_ASM("render/ps2bezierman", cPS2BezierMan_cPS2BezierMan__FPv);
#ifdef SKIP_ASM
// PORT: cBezierMan_cBezierMan (the base constructor) returns this; the unit declares it void.
extern "C" void* cBezierMan_cBezierMan_r(void* self) __asm__("cBezierMan_cBezierMan");
inline void* operator new[](unsigned int, void* p) { return p; }

// Element type of an inline-constructed array; its empty constructor leaves only the loop counters.
struct sBezSlot_8AE0 {
    void* p;
    sBezSlot_8AE0() {}
};

#if RETAIL_VTABLES
/**
 * Constructs the Bezier patch manager and allocates its VIF caches.
 *
 * The base constructor cBezierMan_cBezierMan() registers the object as the current manager (cBezierMan_TheBezierMan); then it stores
 * cPS2BezierMan's vtable, builds the vertex tables at offset 0x10, and cPS2BezierMan_Init() allocates the "4x4VifCache",
 * "6x6VifCache" and "8x8VifCache" buffers, sets the distance settings and fills the 6x6 and 8x8 UV grids.
 *
 * @return @p self
 */
void* cPS2BezierMan_cPS2BezierMan(void* vself)
{
    cPS2BezierMan* self = (cPS2BezierMan*)vself;
    cBezierMan_cBezierMan_r(self);
    VPTR_OF(cBezierMan, self) = (void**)cPS2BezierMan_vtbl;
    __12cBezierCache(&self->mPatchCache);
    new ((char*)self + 0x8) sBezSlot_8AE0[2];
    cPS2BezierMan_Init(self);
    return ((void*)self);
}
#else
/**
 * Constructs the Bezier patch manager and allocates its VIF caches.
 *
 * The base constructor registers the object as the current manager (cBezierMan_TheBezierMan); the patch cache's
 * constructor builds the vertex tables, and Init() allocates the "4x4VifCache", "6x6VifCache" and "8x8VifCache"
 * buffers, sets the distance settings and fills the 6x6 and 8x8 UV grids.
 */
cPS2BezierMan::cPS2BezierMan()
{
    Init();
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its function name, for cBezierMan_construct.
 *
 * @param vself  memory for the manager
 * @return the manager (@p vself)
 */
void* cPS2BezierMan_cPS2BezierMan(void* vself)
{
    return new (vself) cPS2BezierMan;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("render/ps2bezierman", _$_13cPS2BezierMan);
#ifdef SKIP_ASM
/**
 * Destroys the Bezier patch manager: g++ stores cPS2BezierMan_vtbl, the body runs Purge (qualified, so it is a direct
 * call), then g++ chains to the base destructor with the flags.
 */
cPS2BezierMan::~cPS2BezierMan()
{
    cPS2BezierMan::Purge();
}
#endif

