#include "common.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "visualfx/aivisualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/aivisualeffectsman", aivisualEffectsMan);
#ifdef SKIP_ASM
extern "C" cAIVisualEffectsMan* aivisualEffectsMan()
{
    return gAIVisualEffectsMan;
}
#endif

//100%
INCLUDE_ASM("visualfx/aivisualeffectsman", __19cAIVisualEffectsMan);
#ifdef SKIP_ASM
cAIVisualEffectsMan::cAIVisualEffectsMan()
{
    m_Avalanche = 0;
    gAIVisualEffectsMan = this;
}
#endif

//100%
INCLUDE_ASM("visualfx/aivisualeffectsman", commonUpdate__19cAIVisualEffectsMan19eRenderStateQueryId);
#ifdef SKIP_ASM
void cAIVisualEffectsMan::commonUpdate(eRenderStateQueryId)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/aivisualeffectsman", cAIVisualEffectsMan_construct);
#ifdef SKIP_ASM
extern "C" cAIVisualEffectsMan* cAIVisualEffectsMan_construct()
{
    return new ("PS2AIVisualEffectsMan", 0, 0) cPS2AIVisualEffectsMan;
}
#endif
