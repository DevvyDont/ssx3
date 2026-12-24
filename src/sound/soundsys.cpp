#include "common.h"
#include "sound/ssxaudio.h"
#include "sound/songinstance.h"
#include "sound/soundsys.h"
#include "ai/rider.h"           // host build: cSpeechSys::ApplyRequest reads the request's rider
#include "sound/ps2soundman.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
extern "C" void* cSoundSys_cSoundSys(cSoundSys* self, int a);
#endif

//100%
INCLUDE_ASM("sound/soundsys", cSoundSys_cSoundSys);
#ifdef SKIP_ASM
/**
 * Constructs the sound system base and makes it the current one (SoundSys).
 *
 * It creates the platform sound manager (cSoundManager::Construct) and passes the mode to its Init.
 *
 * @param audioMode  the audio mode (On Tour eSOUNDDEF_MODE)
 */
cSoundSys::cSoundSys(int audioMode)
{
    SoundSys = this;
    cSoundManager* manager = cSoundManager::Construct();
    pManager = manager;
    manager->Init(audioMode);
}
#endif

//100%
INCLUDE_ASM("sound/soundsys", _$_9cSoundSys);
#ifdef SKIP_ASM
/**
 * Destroys the sound system base: shuts down and deletes the platform sound object and clears SoundSys.
 *
 * cSoundManager declares no destructor, so the delete frees the manager without a virtual call (retail leaves the
 * destructor flags in their argument register).
 */
cSoundSys::~cSoundSys()
{
    pManager->Shutdown();
    delete pManager;
    SoundSys = 0;
}
#endif

//100%
INCLUDE_ASM("sound/soundsys", cSoundSys_SndAssert);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function between cSoundSys__cSoundSys and the random-number helper; no caller found).
 */
void cSoundSys::SndAssert() {

}
#endif

//100%
INCLUDE_ASM("sound/soundsys", cSoundSys_SndRand);
#ifdef SKIP_ASM
/**
 * Returns a random number from BXrand().
 *
 * Declared without parameters, but callers pass the sound system as this (cSongInstance_GetRandomLoopBank and cSongInstance_GetRandomPhraseStart pass
 * SoundSys; others the cSoundSys pointer).
 *
 * @return BXrand()'s result
 */
int cSoundSys::SndRand()
{
    return BXrand();
}
#endif

//100%
INCLUDE_ASM("sound/soundsys", cSoundSys_SetMode);
#ifdef SKIP_ASM
/**
 * Passes a sound-mode change on to the sound manager this object wraps.
 *
 * Calls the manager's SetMode with @p mode and returns its result. Every cSoundSys subclass vtable keeps this as
 * slot 2 (none overrides it).
 *
 * @param mode  the new sound mode (On Tour eSOUNDDEF_MODE mode)
 * @return the manager's result (On Tour eSOUNDMANAGER_SETMODE)
 */
int cSoundSys::SetMode(int mode)
{
    return pManager->SetMode(mode);
}
#endif
