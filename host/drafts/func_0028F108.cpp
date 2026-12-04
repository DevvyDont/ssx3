// Host: cSSXAudio's members sit 16 bytes before their retail offsets on the host (cSSXAudio's virtual bases), so the
// counter is written as the member, not at the retail offset 0x628C (which is 16 bytes past it there).
#include "sound/ssxaudio.h"   /* host: cSSXAudio::mMusicRampCounter */
extern "C" int func_00289C18(void* self, int rider);
extern "C" int func_0028F108_impl(cSSXAudio* self, int rider) __asm__("func_0028F108");

/**
 * Runs func_00289C18 for @p rider and clears the music ramp counter either way.
 *
 * @param self  the audio system
 * @param rider  the rider passed on to func_00289C18
 * @return 1 when func_00289C18 returned nonzero, else 0
 */
extern "C" int func_0028F108_impl(cSSXAudio* self, int rider)
{
    int r = func_00289C18(self, rider);
    if (r != 0) {
        r = 1;
    }
    self->mMusicRampCounter = 0;
    return r;
}
