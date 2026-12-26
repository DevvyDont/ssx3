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

#ifdef SKIP_ASM
template void nash::Cell::descend(const AudioOverlapCallback& oncell) const;
#endif
HEADER_INCLUDE_ASM("sound/all_in_one_sound_end", descend__H1Z20AudioOverlapCallback_CQ24nash4CellRCX01_v);

//100%
INCLUDE_ASM("sound/all_in_one_sound_end", func_002BAEE8);
#ifdef SKIP_ASM
extern "C" void __sti__all_in_one_sound_cpp(int, int);

/**
 * Runs __sti__all_in_one_sound_cpp(1, 0xFFFF): the global constructor entry listed in the constructor table at 0x43CE88.
 *
 * __sti__all_in_one_sound_cpp is the static initializer in sound/all_in_one_sound; (1, 0xFFFF) asks it to initialise at
 * the default priority.
 */
extern "C" void func_002BAEE8(void) {
    __sti__all_in_one_sound_cpp(1, 0xFFFF);
}
#endif
