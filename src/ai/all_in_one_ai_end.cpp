#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "placementnew.h"
#include "object/being.h"
#include "be/beinterface.h"
#include "be/beintnewrace.h"
#include "intersect/bxnash.h"
#include "world/worldview.h"
#include "world/worldrecords.h"
#include "world/patchrecord.h"
#include "ai/focusbox.h"
#include "intersect/worldrider.h"
#include "util/surfprop.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "ui/uithing.h"
#include "animation/animsequencer.h"
#include "ai/dangerman.h"
#include "ai/rideranim.h"
#include "replay/playbackman.h"
#include "replay/frameptr.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/player.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", FocusCallback_operatorCall);
#ifdef SKIP_ASM




extern "C" void FocusQuery_addcell(void* a, nash_Cell* node, int leaf);

/**
 * Walks a focus octree node and its children, calling FocusQuery_addcell for every cell that overlaps one of the boxes.
 *
 * @p key gives the cell's level and integer x/y/z; the cell spans [x, x + 1] x 2^level on each axis, widened by 0.2.
 * When the cell overlaps none of @p self's boxes it returns. Otherwise it calls FocusQuery_addcell with @p self's first
 * word, @p node and level < 14 and, unless that was a leaf (level below 14) or the level is 11, recurses into the eight
 * non-null children with the halved cell keys.
 *
 * @param node  the cell node (eight child pointers)
 * @param key  the cell's level and coordinates
 */
void FocusCallback::operatorCall(nash_Cell* node, nash_CellKey* key)
{
    int n = numboxes;
    int i = 0;
    int ok;
    do {
        if (i == n) {
            return;
        }
        union { int i; float f; } scaleBits;
        scaleBits.i = (key->level + 0x7F) << 23;
        float cellSize = scaleBits.f;
        // PORT: pointer arithmetic through int
        tBoundBox* box = (tBoundBox*)((i << 5) + (int)((tBoundBox*)boxes));
        ok = 0;
        if (((float)key->x - 0.2f) * cellSize <= box->MaxPoint.x && ((float)key->y - 0.2f) * cellSize <= box->MaxPoint.y && ((float)key->z - 0.2f) * cellSize <= box->MaxPoint.z
            && box->MinPoint.x <= ((float)(key->x + 1) + 0.2f) * cellSize && box->MinPoint.y <= ((float)(key->y + 1) + 0.2f) * cellSize && box->MinPoint.z <= ((float)(key->z + 1) + 0.2f) * cellSize) {
            ok = 1;
        }
        i++;
    } while (!ok);
    int leaf = key->level < 14;
    FocusQuery_addcell(((void*)query), node, leaf);
    if (leaf) {
        return;
    }
    if (key->level == 11) {
        return;
    }
    nash_CellKey k;
    k.level = key->level - 1;
    k.x = key->x * 2;
    k.y = key->y * 2;
    k.z = key->z * 2;
    if (((nash_Cell**)&node->children[0][0][0])[0]) operatorCall(((nash_Cell**)&node->children[0][0][0])[0], &k);
    k.x++;
    if (((nash_Cell**)&node->children[0][0][0])[4]) operatorCall(((nash_Cell**)&node->children[0][0][0])[4], &k);
    k.y++;
    if (((nash_Cell**)&node->children[0][0][0])[6]) operatorCall(((nash_Cell**)&node->children[0][0][0])[6], &k);
    k.x--;
    if (((nash_Cell**)&node->children[0][0][0])[2]) operatorCall(((nash_Cell**)&node->children[0][0][0])[2], &k);
    k.z++;
    if (((nash_Cell**)&node->children[0][0][0])[3]) operatorCall(((nash_Cell**)&node->children[0][0][0])[3], &k);
    k.x++;
    if (((nash_Cell**)&node->children[0][0][0])[7]) operatorCall(((nash_Cell**)&node->children[0][0][0])[7], &k);
    k.y--;
    if (((nash_Cell**)&node->children[0][0][0])[5]) operatorCall(((nash_Cell**)&node->children[0][0][0])[5], &k);
    k.x--;
    if (((nash_Cell**)&node->children[0][0][0])[1]) operatorCall(((nash_Cell**)&node->children[0][0][0])[1], &k);
}
#endif

extern "C" void cRiderAnimBase__cRiderAnimBase(cRiderAnimBase* self, int flags) __asm__("_$_14cRiderAnimBase");

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", cRiderAnim__cRiderAnim__FPv);
#ifdef SKIP_ASM
void cRiderAnim__cRiderAnim(void* vself, int flags) __asm__("cRiderAnim__cRiderAnim__FPv");

/**
 * Destroys a rider animation object by handing it to the base destructor (cRiderAnimBase::~cRiderAnimBase).
 *
 * That destructor expires the object's six animation sequencers and frees their storage, then frees the object
 * itself when bit 0 of the destructor flags is set. Retail's code is g++'s implicit destructor (no vtable store),
 * which a declared destructor does not reproduce, so cRiderAnim declares none.
 *
 * @param flags  g++ destructor flags, passed on
 */
void cRiderAnim__cRiderAnim(void* vself, int flags)
{
    cRiderAnim* self = (cRiderAnim*)vself;
    cRiderAnimBase__cRiderAnimBase(self, flags);
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", cRiderAnim_cRiderAnim);
#ifdef SKIP_ASM
extern "C" void* cRiderAnimBase_cRiderAnimBase(void* self);
extern void* cRiderAnim_vtbl[];

/**
 * Constructs a cRiderAnim: cRiderAnimBase_cRiderAnimBase, then +0x60 and +0x64 cleared and the cRiderAnim vtable at
 * +0x58.
 *
 * @return the object
 */
extern "C" void* cRiderAnim_cRiderAnim(cRiderAnim* self)
{
#if RETAIL_VTABLES
    cRiderAnimBase_cRiderAnimBase(((char*)self));
    self->Rider = 0;
    // the vptr follows AnimModel: the word before the last (0x5C is tail padding), so VPTR_OF does not apply
    VPTR_AT(self, sizeof(cRiderAnimBase) - 2 * sizeof(void**)) = cRiderAnim_vtbl;
    self->FERider = 0;
    return ((char*)self);
#else
    return new (self) cRiderAnim;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", tEventFlags_clear1);
#ifdef SKIP_ASM
/**
 * Clears event flag @p bit in a 64-bit flag set (+0x0) and sets it in the second set (+0x8) when it was set.
 *
 * @param bit  the flag number, 0-63
 */
void tEventFlags::clear1(int bit)
{
    ulong mask = (ulong)1 << bit;
    ulong oldBits = *(ulong*)this;
    *(ulong*)this = oldBits & ~mask;
    IsJustChanged |= mask & oldBits;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", tEventFlags_isSet1);
#ifdef SKIP_ASM
/**
 * Returns whether event flag @p bit is set in a 64-bit flag set (+0x0).
 *
 * @param bit  the flag number, 0-63
 * @return true when set
 */
bool tEventFlags::isSet1(int bit)
{
    ulong mask = (ulong)1 << bit;
    return (*(ulong*)this & mask) != 0;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", tEventFlags_isJustChanged);
#ifdef SKIP_ASM
/**
 * Returns whether event flag @p bit is set in the second 64-bit set (+0x8), the one tEventFlags_clear1 fills.
 *
 * @param bit  the flag number, 0-63
 * @return true when set
 */
bool tEventFlags::isJustChanged(int bit)
{
    ulong mask = (ulong)1 << bit;
    return (IsJustChanged & mask) != 0;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", cPlayer_setInput);
#ifdef SKIP_ASM
/**
 * Attaches an input source and a pad device to the player, storing them in Input and Pad.
 *
 * @param input  the cInput to read controls from (passed as an int)
 * @param device  the cPadDevice (passed as an int)
 */
void cPlayer::setInput(cInput* input, cPadDevice* device)
{
    Input = input;
    Pad = device;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_end", cPlayer_getInput);
#ifdef SKIP_ASM
/**
 * Returns the player's Input.
 *
 * @return Input
 */
cInput* cPlayer::getInput()
{
    return Input;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", cPlayer_scorePath__FPv);
#ifdef SKIP_ASM
/**
 * Scores an AI path for a human player; humans do not choose paths, so every path scores 0.
 *
 * The cPlayer override of the path-scoring virtual (cRider vtable slot 20) that cRider_checkAIPathSwitch
 * calls; cComputer_scorePath is the real one.
 *
 * @param path  the candidate path (not read)
 * @return always 0.0
 */
float cPlayer::scorePath(cAIPath* path)
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", _$_13cMissionRider);
#ifdef SKIP_ASM
#include "ai/missionrider.h"
#include "replay/bxreplayframe.h"

/**
 * Destroys a mission rider; cMissionRider has nothing of its own to release.
 *
 * g++ 2.95 restores the vtables, runs cPlayer's destructor (_$_7cPlayer) not in charge, destroys the cRider
 * virtual base (_$_6cRider) when in charge, and frees the object when bit 0 of the destructor flags is set.
 */
cMissionRider::~cMissionRider()
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_end", cPlaybackMan_isRecord);
#ifdef SKIP_ASM
/**
 * Returns whether the playback manager's mode word (State, +0x70) is kRecord.
 *
 * cRider_updateSplit1 calls it on SSXApp->Game->PlaybackMan.
 *
 * @return true when the mode is kRecord
 */
bool cPlaybackMan::isRecord()
{
    return State == kRecord;
}
#endif

extern "C" void __sti__all_in_one_ai_cpp(int, int);

//99.38%
INCLUDE_ASM("ai/all_in_one_ai_end", func_001448B8__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static initialisers: __sti__all_in_one_ai_cpp(1, 0xFFFF).
 */
void func_001448B8(void* self)
{
    __sti__all_in_one_ai_cpp(1, 0xffff);
}
#endif

