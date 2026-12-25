#include "common.h"
#include "replay/replaycache.h"
#include "replay/frame.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "replay/frameptr.h"
#include "replay/replay.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "scripter/scanimmgr.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);
#endif

//100%
INCLUDE_ASM("replay/all_in_one_replay", func_002718E8);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(replay)
WPR_DECLARE(replay)

/**
 * Runs the replay/replaycache unit's static initialisers: builds its 56 float4 constants and 14 two-word slots.
 *
 * Only for @p initialize set and @p priority 0xFFFF (the g++ static-initialisation convention). It constructs the
 * 16-byte vectors cfm_sav_* in place, zeroes kNullNameField_replay and kNullNameField_replay_word1 and fills the 8-byte
 * slots kWPR_* with 0 to 13 (each slot's low byte and upper 24 bits both get its number). The unit's global
 * constructor func_002722C0 calls it.
 *
 * @param initialize  non-zero to construct (0 would destroy; nothing is done then)
 * @param priority  the initialisation priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_002718E8(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(replay);
        kNullNameField_replay_word1 = 0;
        kNullNameField_replay = 0;
        WPR_CONSTRUCT(replay);
    }
}
#endif

//100%
INCLUDE_ASM("replay/all_in_one_replay", cReplayFramePtr__cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Destroys a replay frame: restores cReplayFramePtr_vtbl and frees the object when bit 0 of @p flags is set (the
 * block itself is not freed here).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cReplayFramePtr__cReplayFramePtr(cReplayFramePtr* self, int flags)
{
    self->cReplayFramePtr::~cReplayFramePtr();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("replay/all_in_one_replay", clearBlock__15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Empties the frame without freeing its block: clears WriteData, ReadData and Size.
 */
void cReplayFramePtr::clearBlock()
{
    WriteData = 0;
    ReadData = 0;
    Size = 0;
}
#endif
//100%
INCLUDE_ASM("replay/all_in_one_replay", getBlock__15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Returns the frame pointer's data block (Block).
 *
 * @return Block (as an int)
 */
char* cReplayFramePtr::getBlock()
{
    return Block;
}
#endif
//100%
INCLUDE_ASM("replay/all_in_one_replay", getReadPos__15cReplayFramePtrR9tFramePos);
#ifdef SKIP_ASM
/**
 * Saves the frame pointer's read position: stores ReadData in the position record @p outPos (On Tour tFramePos).
 *
 * cReplayFramePtr::setReadPos restores it. The preview's version asserted Block and ReadData; this one checks nothing.
 *
 * @param outPos  receives the read position
 */
void cReplayFramePtr::getReadPos(tFramePos& outPos)
{
    outPos.Data = ReadData;
}
#endif
//100%
INCLUDE_ASM("replay/all_in_one_replay", setReadPos__15cReplayFramePtrRC9tFramePos);
#ifdef SKIP_ASM
/**
 * Restores the frame pointer's read position: sets ReadData (+0xC) from the position record @p readPos.
 *
 * The record comes from cReplayFramePtr::getReadPos. The preview's version asserted Block and the saved position; this one checks
 * nothing.
 *
 * @param readPos  the saved read position
 */
void cReplayFramePtr::setReadPos(const tFramePos& readPos)
{
    ReadData = readPos.Data;
}
#endif
//100%
INCLUDE_ASM("replay/all_in_one_replay", getBlockSaveSize__15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Returns the number of bytes written to the frame block (Size), the amount a save stores.
 *
 * cReplayFramePtr::GetSize returns the same field.
 *
 * @return Size
 */
int cReplayFramePtr::getBlockSaveSize()
{
    return (Size);
}
#endif
//100%
INCLUDE_ASM("replay/all_in_one_replay", GetSize__15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Returns the number of bytes written to the frame block (Size).
 *
 * Same body as cReplayFramePtr::getBlockSaveSize.
 *
 * @return Size
 */
int cReplayFramePtr::GetSize()
{
    return (Size);
}
#endif
//100%
INCLUDE_ASM("replay/all_in_one_replay", func_00272248);
#ifdef SKIP_ASM
/**
 * Stores @p newValue into the int @p dest points to.
 *
 * One of the small out-of-line copies kept after the cReplayFramePtr accessors; no retail caller was found.
 *
 * @param dest  the int to write
 * @param newValue  the value to store
 */
extern "C" void func_00272248(int *dest, int newValue) {
    *dest = newValue;
}
#endif
//100%
INCLUDE_ASM("replay/all_in_one_replay", setBlockPointer__15cReplayFramePtrPc);
#ifdef SKIP_ASM
/**
 * Stores @p block in the word at +0x4 of @p framePtr (Block, for a cReplayFramePtr).
 *
 * One of the small out-of-line copies kept after the cReplayFramePtr accessors; no retail caller was found.
 *
 * @param block  the value to store
 */
void cReplayFramePtr::setBlockPointer(char* block)
{
    Block = block;
}
#endif

//100%
INCLUDE_ASM("replay/all_in_one_replay", cReplayFrame__cReplayFrame);
#ifdef SKIP_ASM
/**
 * Destroys a replay frame: installs the base cReplayFramePtr_vtbl and frees the object (operator_delete) when
 * @p flags bit 0 is set.
 *
 * Slot 7 of cReplayFrame_vtbl; the replay block itself is not freed here.
 *
 * @param flags  bit 0 frees the memory
 */
extern "C" void cReplayFrame__cReplayFrame(cReplayFrame* self, int flags)
{
    self->cReplayFrame::~cReplayFrame();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("replay/all_in_one_replay", reset__16cReplayHighlight);
#ifdef SKIP_ASM
/**
 * Clears a highlight record: PlayerId = -1, Frame (+0xB0) = 0 and the 0xAC bytes of Stats (+0x4) zeroed.
 *
 * cReplay::cReplay runs it on both Highlight records; cReplay::reset then gives them their player numbers.
 */
void cReplayHighlight::reset()
{
    (this)->PlayerId = -1;
    (this)->Frame = 0;
    MEM_fill(&Stats, 0, sizeof(Stats));
}
#endif


//99.38%
INCLUDE_ASM("replay/all_in_one_replay", func_002722C0__FPv);
#ifdef SKIP_ASM
/**
 * Runs the replay/all_in_one_replay unit's static initialisers: calls func_002718E8(1, 0xFFFF) (the unit's global
 * constructor).
 */
void func_002722C0(void* self)
{
    func_002718E8(1, 0xffff);
}
#endif
