#include "common.h"
#include "render/bezierman.h"
#include "visualfx/visualeffectsman.h"
#include "render/garbageman.h"
#include "render/bxps2deferman.h"
#include "ui/uianimation.h"
#include "ui/uithing.h"   // tARGB
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "render/ps2lightman.h"

//100%
INCLUDE_ASM("render/font_rest", cUIAnimationBank_setData__FPvi);
#ifdef SKIP_ASM
/**
 * Points an animation bank at its loaded animation block.
 *
 * cUIEngine_loadFile calls it for the engine's bank (mAnimBank) with the UI file's animation block (file +
 * mAnimBlockOffset).
 *
 * @param pData  the animation block
 */
void cUIAnimationBank::setData(char* pData)
{
    mpAnimationBlock = (tUIAnimationBlock*)pData;
}
#endif
