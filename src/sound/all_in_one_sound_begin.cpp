#include "common.h"
#include "bx/math3d.h"
#include "intersect/bxnash.h"
#include "sound/ssxaudio.h"
#include "sound/bankmanager.h"
#include "main/game.h"
#include "sound/icepick/worldsound.h"
#include "ai/rider.h"
#include "object/instancenode.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "sound/asyncsys.h"
#include "replay/frameptr.h"
#include "sound/bankmonitor.h"
#include "sound/crowdsys.h"
#include "sound/banksys.h"
#include "worldpainter/worldpainterquery.h"
#include "sound/speechsys.h"
#include "sound/musicsys.h"
#include "sound/songinstance.h"    // cMusicSys::MUSIC_SetDelay calls cSongInstance::ApplyDelay
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "placementnew.h"
#include "ealib/snd.h"

//100%
INCLUDE_ASM("sound/all_in_one_sound_begin", func_002B83B8);
#ifdef SKIP_ASM
/**
 * Returns self; no other effect.
 *
 * Declared variadic; no caller found.
 *
 * @return self
 */
extern "C" void* func_002B83B8(void* self, ...)
{
    return self;
}
#endif

// cAudioOverlapList::update's query (intersect/nash.h).
#ifdef SKIP_ASM
template struct nash::privy::QueryHelper<AudioOverlapCallback, AudioOverlapCallback, PointProximityTest>;
#endif
HEADER_INCLUDE_ASM("sound/all_in_one_sound_begin", help__Q34nash5privyt11QueryHelper3Z20AudioOverlapCallbackZ20AudioOverlapCallbackZ18PointProximityTestRC20AudioOverlapCallbackT1RC18PointProximityTestPCQ24nash4CellRCQ24nash7CellKey);

//100%
INCLUDE_ASM("sound/all_in_one_sound_begin", __sti__all_in_one_sound_cpp);
#ifdef SKIP_ASM
struct sPair_8818 {
    int a;
    int b;
};

CFM_SAV_DECLARE(sound)
extern sPair_8818 kNullNameField_sound;
WPR_DECLARE(sound)

static inline void Pair_8818(sPair_8818* p)
{
    p->b = 0;
    p->a = 0;
}

extern "C" void __sti__all_in_one_sound_cpp_impl(int init, int prio) __asm__("__sti__all_in_one_sound_cpp");

/**
 * Static initializer of the unit: fills the colour tables cfm_sav_* and the 14 colour keys kWPR_*
 *
 * Runs only for (1, DEFAULT_INIT_PRIORITY): sets the float colour tables, clears kNullNameField_sound and gives each
 * key kWPR_* + 8k index and id k (0..13). Listed in the global constructor table.
 *
 * @param init  nonzero to initialise
 * @param prio  the initialisation priority (acts on DEFAULT_INIT_PRIORITY, 65535)
 */
extern "C" void __sti__all_in_one_sound_cpp_impl(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY && init) {
        CFM_SAV_CONSTRUCT(sound);
        Pair_8818(&kNullNameField_sound);
        WPR_CONSTRUCT(sound);
    }
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound_begin", bxLogPrint);
#ifdef SKIP_ASM
/**
 * Discards a formatted log message: the body is empty in this build.
 *
 * @param fmt  printf-style format string (ignored, as are the variable arguments)
 */
extern "C" void bxLogPrint(const char *fmt, ...) {
}
#endif
