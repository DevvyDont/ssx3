#include "common.h"
#include "scripter/scriptobjgs.h"
#include "scripter/scriptentitycam.h"
#include "scripter/scriptobjevent.h"
#include "scripter/scriptobjtransition.h"
#include "scripter/scriptobjrider.h"
#include "scripter/videngine.h"
#include "scripter/scriptobjcammgr.h"
#include "scripter/bxscriptengine.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/ssxscriptengine.h"

//100%
INCLUDE_ASM("scripter/all_in_one_scripter_rest", StreamToDuckVolumeControl);
#ifdef SKIP_ASM
/**
 * Returns the volume-duck mask for a duck stream: 371 (0x173) for stream 0, otherwise 0.
 *
 * cSSXAudio_DuckToStream passes the result as the mask argument of cSSXAudio_DuckVolume.
 *
 * @param duckStream  the duck stream number
 * @return 0x173 for stream 0, else 0
 */
extern "C" int StreamToDuckVolumeControl(int duckStream) {
    return (duckStream != 0) ? 0 : 371;
}
#endif
