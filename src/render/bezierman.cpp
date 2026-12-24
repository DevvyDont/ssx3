#include "common.h"
#include "render/bezierman.h"
#include "visualfx/snowbox.h"
#include "render/graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionman.h"
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"

//100%
INCLUDE_ASM("render/bezierman", cBezierMan_cBezierMan);
#ifdef SKIP_ASM
/**
 * Constructs the Bezier patch manager base: g++ installs its vtable cBezierMan_vtbl, the body registers the object as
 * cBezierMan_TheBezierMan.
 *
 * cPS2BezierMan_cPS2BezierMan__FPv calls it first.
 */
cBezierMan::cBezierMan()
{
    cBezierMan_TheBezierMan = this;
}
#endif

//100%
INCLUDE_ASM("render/bezierman", _$_10cBezierMan);
#ifdef SKIP_ASM
/**
 * Destroys the Bezier patch manager base: g++ re-installs its vtable cBezierMan_vtbl, the body clears
 * cBezierMan_TheBezierMan, and g++ frees the object when bit 0 of its flags is set.
 *
 * Slot 1 of cBezierMan_vtbl; the cPS2BezierMan destructor chains to it.
 */
cBezierMan::~cBezierMan()
{
    cBezierMan_TheBezierMan = 0;
}
#endif
