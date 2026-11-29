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

