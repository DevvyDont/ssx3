#include "common.h"
#include "render/lightman.h"
#include "render/ps2lightman.h"

//99.83%
INCLUDE_ASM("render/ps2lightman", cLightMan_cLightMan__FP12cPSPLightMan);
#ifdef SKIP_ASM
/**
 * The cLightMan base constructor: registers the object as the global light manager (cLightMan_TheLightMan, returned
 * by cLightMan_getTheLightMan()). cLightMan::construct's inline cPS2LightMan constructor then installs the PS2 vtable.
 * (Its retail symbol is named after On Tour's cPSPLightMan constructor.)
 */
cLightMan::cLightMan()
{
    cLightMan_TheLightMan = this;
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", _$_9cLightMan);
#ifdef SKIP_ASM
/**
 * Destroys the light manager base: unregisters the global light manager (On Tour first asserts TheLightMan == this).
 * The derived destructor cPS2LightMan__cPS2LightMan__FPv chains to it.
 */
cLightMan::~cLightMan()
{
    cLightMan_TheLightMan = 0;
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
void operator_delete(int* ptr);
extern "C" void cLightMan__cLightMan(cLightMan* self, int flags) __asm__("_$_9cLightMan");
extern "C" void cLightMan__cLightMan(cLightMan* self, int flags)
{
    self->cLightMan::~cLightMan();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

