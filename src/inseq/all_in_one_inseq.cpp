#include "common.h"
#include "replay/frame.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "inseq/scriptplayerentity.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "scripter/scanimmgr.h"

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelSpline_GetValue__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of the spline channel's value storage at +0x1C.
 *
 * @return a pointer into the channel object
 */
void* cScriptPlayerChannelSpline::GetValue()
{
    return &mCurrKeyValue;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelSpline_GetCustom__FPv);
#ifdef SKIP_ASM
/**
 * Returns the spline channel's custom data word at +0x20.
 *
 * @return the custom data
 */
void* cScriptPlayerChannelSpline::GetCustom()
{
    return (void*)mpCurrKeyCustom;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelSpline_GetNextKeyFrame__FPv);
#ifdef SKIP_ASM
/**
 * Reports that a spline channel has no next key frame.
 *
 * @return always -1
 */
int cScriptPlayerChannelSpline::GetNextKeyFrame()
{
    return -0x1;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelSpline_GetType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the channel type id of a spline channel.
 *
 * @return always 0 (object channels return 1, block channels 2, event channels 3)
 */
eChannelType cScriptPlayerChannelSpline::GetType()
{
    return kChannelSpline;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelSpline_GetOwner__FPv);
#ifdef SKIP_ASM
/**
 * Returns the spline channel's owner, the word at +0xC.
 *
 * @return the owning entity
 */
cScriptPlayerEntity* cScriptPlayerChannelSpline::GetOwner()
{
    return mpOwner;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelSpline_IsPlaying__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the spline channel is playing, from its word at +0x8.
 *
 * @return true if the word at +0x8 is nonzero, otherwise false
 */
bool cScriptPlayerChannelSpline::IsPlaying()
{
    return (mpData != 0);
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelBlock_GetValue__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of the block channel's value storage at +0x28.
 *
 * @return a pointer into the channel object
 */
void* cScriptPlayerChannelBlock::GetValue()
{
    return &mNumActiveBlocks;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelBlock_GetCustom__FPv);
#ifdef SKIP_ASM
/**
 * Returns the block channel's custom data word at +0x24.
 *
 * @return the custom data
 */
void* cScriptPlayerChannelBlock::GetCustom()
{
    return (void*)mpActiveBlockList;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelBlock_GetType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the channel type id of a block channel.
 *
 * @return always 2 (spline channels return 0, object channels 1, event channels 3)
 */
eChannelType cScriptPlayerChannelBlock::GetType()
{
    return kChannelBlock;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelBlock_GetOwner__FPv);
#ifdef SKIP_ASM
/**
 * Returns the block channel's owner, the word at +0xC.
 *
 * @return the owning entity
 */
cScriptPlayerEntity* cScriptPlayerChannelBlock::GetOwner()
{
    return mpOwner;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelBlock_IsPlaying__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the block channel is playing, from its word at +0x8.
 *
 * @return true if the word at +0x8 is nonzero, otherwise false
 */
bool cScriptPlayerChannelBlock::IsPlaying()
{
    return (mpData != 0);
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelEvent_GetValue__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of the event channel's value storage at +0x20.
 *
 * @return a pointer into the channel object
 */
void* cScriptPlayerChannelEvent::GetValue()
{
    return &mNumActiveEvents;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelEvent_GetCustom__FPv);
#ifdef SKIP_ASM
/**
 * Returns the event channel's custom data word at +0x1C.
 *
 * @return the custom data
 */
void* cScriptPlayerChannelEvent::GetCustom()
{
    return (void*)mpEventArray;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelEvent_GetType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the channel type id of an event channel.
 *
 * @return always 3 (spline channels return 0, object channels 1, block channels 2)
 */
eChannelType cScriptPlayerChannelEvent::GetType()
{
    return kChannelEvent;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelEvent_GetOwner__FPv);
#ifdef SKIP_ASM
/**
 * Returns the event channel's owner, the word at +0xC.
 *
 * @return the owning entity
 */
cScriptPlayerEntity* cScriptPlayerChannelEvent::GetOwner()
{
    return mpOwner;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelEvent_IsPlaying__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the event channel is playing, from its word at +0x8.
 *
 * @return true if the word at +0x8 is nonzero, otherwise false
 */
bool cScriptPlayerChannelEvent::IsPlaying()
{
    return (mpData != 0);
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelObject_GetValue__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of the object channel's value storage at +0x24.
 *
 * @return a pointer into the channel object
 */
void* cScriptPlayerChannelObject::GetValue()
{
    return &mNumActiveObjects;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelObject_GetCustom__FPv);
#ifdef SKIP_ASM
/**
 * Returns the object channel's custom data word at +0x20.
 *
 * @return the custom data
 */
void* cScriptPlayerChannelObject::GetCustom()
{
    return (void*)mpActiveObjectList;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelObject_GetType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the channel type id of an object channel.
 *
 * @return always 1 (spline channels return 0, block channels 2, event channels 3)
 */
eChannelType cScriptPlayerChannelObject::GetType()
{
    return kChannelObject;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelObject_GetOwner__FPv);
#ifdef SKIP_ASM
/**
 * Returns the object channel's owner, the word at +0xC.
 *
 * @return the owning entity
 */
cScriptPlayerEntity* cScriptPlayerChannelObject::GetOwner()
{
    return mpOwner;
}
#endif

//100%
INCLUDE_ASM("inseq/all_in_one_inseq", cScriptPlayerChannelObject_IsPlaying__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the object channel is playing, from its word at +0x8.
 *
 * @return true if the word at +0x8 is nonzero, otherwise false
 */
bool cScriptPlayerChannelObject::IsPlaying()
{
    return (mpData != 0);
}
#endif
