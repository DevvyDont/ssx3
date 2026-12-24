#include "common.h"
#include "worldpainter/worldpainterquery.h"
#include "visualfx/renderstateman.h"
#include "main/game.h"
#include "ai/rider.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/avalanche.h"
#include "ai/riderhandler.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "ai/ai.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("visualfx/aivisualeffectsman", aivisualEffectsMan);
#ifdef SKIP_ASM
/**
 * Returns the AI visual effects manager (gAIVisualEffectsMan), which cAIVisualEffectsMan_cAIVisualEffectsMan records.
 *
 * Nothing in the retail code references it.
 *
 * @return the manager
 */
extern "C" cAIVisualEffectsMan* aivisualEffectsMan(void) {
    return gAIVisualEffectsMan;
}
#endif

//100%
INCLUDE_ASM("visualfx/aivisualeffectsman", cAIVisualEffectsMan_cAIVisualEffectsMan);
#ifdef SKIP_ASM
/**
 * Constructs the base AI visual effects manager and makes it the current one.
 *
 * Clears +0x0, sets the vtable cAIVisualEffectsMan_vtbl at +0x4 and stores this in gAIVisualEffectsMan.
 *
 * @return this
 */
cAIVisualEffectsMan::cAIVisualEffectsMan()
{
    m_Avalanche = 0;
    gAIVisualEffectsMan = this;
}
#endif

//100%
INCLUDE_ASM("visualfx/aivisualeffectsman", func_002F0388);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It sits between cAIVisualEffectsMan_cAIVisualEffectsMan and cAIVisualEffectsMan_construct; nothing in the retail code
 * references it.
 */
extern "C" void func_002F0388(void) {

}
#endif

//100%
INCLUDE_ASM("visualfx/aivisualeffectsman", cAIVisualEffectsMan_construct);
#ifdef SKIP_ASM
// PORT: EA's placement form of operator new (bx/bxnew: the tagged cMemMan allocation).

/**
 * Creates the platform's AI visual effects manager.
 *
 * Allocates 8 bytes named "PS2AIVisualEffectsMan" and runs cPS2AIVisualEffectsMan_cPS2AIVisualEffectsMan on them.
 *
 * @return the new manager
 */
extern "C" cAIVisualEffectsMan* cAIVisualEffectsMan_construct()
{
    return new ("PS2AIVisualEffectsMan", 0, 0) cPS2AIVisualEffectsMan;
}
#endif
