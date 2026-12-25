#include "common.h"
#include "eefpu.h"
#include "bx/floatbits.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "world/instancerecord.h"
#include "world/worldrecords.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "ai/rider.h"
#include "ui/uithing.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animcombonode.h"
#include "object/transformmodifier.h"
#include "object/texflipmodifier.h"
#include "object/splinemodifier.h"
#include "replay/bxreplayframe.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "placementnew.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "render/lightman.h"

//100%
INCLUDE_ASM("object/texflipmodifier", __16cTexFlipModifierPvP15tInstanceRecord);
#ifdef SKIP_ASM
extern "C" void setupTexFlip__16cTexFlipModifier(cTexFlipModifier* self);


/**
 * Constructs a texture-flip modifier for an instance from tex-flip make-data.
 *
 * Stores Instance, zeroes TexIndex, NumMaterials, NumTexFlipMaterials and Time, takes Type (+0x4) and Dir (+0xC) and
 * sets Speed and BaseSpeed to Speed (+0x10) / frame rate. A negative StartId (+0x8) picks a random start index (ceil of
 * 0..8), otherwise TexIndex = StartId. Ends with cTexFlipModifier::setupTexFlip.
 *
 * @param def  tex-flip make-data (tAddTexFlipData)
 * @param owner  instance record
 */
cTexFlipModifier::cTexFlipModifier(void* def, tInstanceRecord* owner)
{
    tAddTexFlipData* defData = (tAddTexFlipData*)def;
    float one = 1.0f;
    Instance = (tInstanceRecord*)owner;
    TexIndex = 0;
    NumMaterials = 0;
    NumTexFlipMaterials = 0;
    Type = defData->Type;
    float rate = defData->Speed * (one / (float)cAppMan_TheAppMan->TimerHz);
    Speed = rate;
    Dir = defData->Dir;
    BaseSpeed = rate;
    Time = 0.0f;
    int n = defData->StartId;
    if ((float)n < *(float*)(int*)&Time) {
        union { int i; float f; } randBits;
        randBits.i = ((int)BXrand() & 0x7FFFFF) | kFloatOneBits;
        float x = (randBits.f - one) * 8.0f;
        float rounded = TruncF(x);
        if (rounded < x) {
            rounded += one;
        }
        TexIndex = (int)rounded;
    } else {
        TexIndex = n;
    }
    setupTexFlip();
}
#endif

//100%
INCLUDE_ASM("object/texflipmodifier", __16cTexFlipModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a texture-flip modifier from a replay frame: reads the 0x18-byte state and Instance, then
 * cTexFlipModifier::setupTexFlip.
 *
 * @param obj  replay stream to read from
 */
cTexFlipModifier::cTexFlipModifier(cBxReplayFrame* obj)
{
    obj->read((char*)this, 0x18);
    Instance = (tInstanceRecord*)(void*)obj->readReplayInstance();
    setupTexFlip();
}
#endif

//100%
INCLUDE_ASM("object/texflipmodifier", setupTexFlip__16cTexFlipModifier);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sRailItemF218 {
    char pad_0x0[0xC];
    int fC;                 // 0xC
    char* data;             // 0x10
};

struct sRailOutF218 {
    unsigned short value;   // 0x0
    short slot[3];          // 0x2
    int f8;
    int fC;
    int f10;
};

struct sRailSelF218 {
    char pad_0x0[0x14];
    int index;              // 0x14
    char* owner;            // 0x18
    int count;              // 0x1c
    int numTexFlipMaterials;    // 0x20 [O] NumTexFlipMaterials (the flip table's texture count)
    int blockNumMaterials;      // 0x24 [O] MaterialBlock (its m_iNumMaterials)
    sRailOutF218* src[8];   // 0x28
    sRailOutF218 out[1];    // 0x48
};

extern void ms_F218(void* p, int v, int n) __asm__("MEM_fill");

/**
 * Sets a texture-flip modifier up from its instance's materials.
 *
 * NumMaterials (+0x1C) comes from the material list of the Instance (+0x18; list at +0x94); the texture count (+0x20)
 * from
 * the first material that has a flip table (+0x10). Selects the current texture with cTexFlipModifier::setTexIndex(TexIndex +0x14),
 * clears the material block (+0x24, 0xC4 bytes) and fills it: count, then per material a pointer (+0x28) to its own
 * record (+0x48, 0x14 bytes) holding the flip frame's value, or to the material itself when it does not flip.
 * Likely bug (kept for matching): the -1 fill of slots 1..3 always writes record 0, not the current one.
 *
 */
void cTexFlipModifier::setupTexFlip()
{
    sRailSelF218* self = (sRailSelF218*)this;
    int i;
    self->numTexFlipMaterials = 0;
    self->count = **(int**)(self->owner + 0x94);
    for (i = 0; i < self->count; i++) {
        sRailItemF218* item = *(sRailItemF218**)(*(char**)(self->owner + 0x94) + (i << 2) + 4);
        int* table = (int*)item->data;
        if (table != 0) {
            self->numTexFlipMaterials = *table;
            break;
        }
    }
    ((cTexFlipModifier*)self)->setTexIndex(self->index);
    ms_F218(&self->blockNumMaterials, 0, 196);
    self->blockNumMaterials = self->count;
    for (i = 0; i < self->count; i++) {
        sRailItemF218* item = *(sRailItemF218**)(*(char**)(self->owner + 0x94) + (i << 2) + 4);
        if (item->data != 0) {
            self->src[i] = &self->out[i];
            self->src[i]->fC = item->fC;
            // writes slots 1..3 of out[0] for every entry, as tCrowdBlock3d_buildAnimation does (bug in the original)
            short* firstRecord = (short*)self->out;
            for (int j = 1; j < 4; j++) {
                firstRecord[j] = -1;
            }
            self->out[i].value = *(unsigned short*)(item->data + (self->index << 2) + 4);
        } else {
            self->src[i] = (sRailOutF218*)item;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/texflipmodifier", setTexIndex__16cTexFlipModifieri);
#ifdef SKIP_ASM
extern "C" void setupMaterialRecords__16cTexFlipModifier(cTexFlipModifier* self);

/**
 * Selects which texture a texture-flip modifier shows.
 *
 * Clamps @p i to the last texture (count at +0x20 minus 1; no lower bound), stores it in TexIndex (+0x14) and
 * updates every flipping material's record with cTexFlipModifier::setupMaterialRecords.
 *
 * @param i  the texture index (On Tour texindex)
 */
void cTexFlipModifier::setTexIndex(int i)
{
    int n = NumTexFlipMaterials;
    if (i >= n) {
        i = n - 1;
    }
    TexIndex = i;
    setupMaterialRecords();
}
#endif

//100%
INCLUDE_ASM("object/texflipmodifier", setupMaterialRecords__16cTexFlipModifier);
#ifdef SKIP_ASM
/**
 * Points every flipping material of a texture-flip modifier at the texture for TexIndex.
 *
 * For each of the NumMaterials materials it reads the instance's material list (m_MaterialBlock) and, where an entry
 * has a texture table (m_TextureFlip), copies the texture for TexIndex into that material's record (m_sTexture) in
 * MaterialBlock.
 */
void cTexFlipModifier::setupMaterialRecords()
{
    int i;
    for (i = 0; i < NumMaterials; i++) {
        tMaterialBlockRecord* list = Instance->m_MaterialBlock;
        tMaterialRecord* item = list->GetMaterialRecordList()[i];
        tTextureFlipRecord* table = item->m_TextureFlip.m_pTextureFlip;
        if (table != 0) {
            MaterialBlock.MaterialRecords[i].m_sTexture = table->GetTextureTable()[TexIndex];
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/texflipmodifier", update__16cTexFlipModifier);
#ifdef SKIP_ASM
/**
 * Advances the tex-flip timer and, on each whole step, shows the next (or previous) texture of the flip sequence.
 *
 * Time grows by Speed per frame (nothing happens while Speed <= 0); when it reaches 1.0 it drops by 1.0 and Type
 * decides: kTexFlip_Sequence (0) steps TexIndex forward or, with Dir set, backward, wrapping at NumTexFlipMaterials;
 * kTexFlip_RandomSlow (1) sets Speed to 10 / the frame rate (cAppMan_TheAppMan + 0x10), switches to kTexFlip_RandomFast
 * and steps forward; kTexFlip_RandomFast (2) sets Speed to BaseSpeed times a random 0.25..1.0 (BXrand mantissa trick),
 * switches to kTexFlip_RandomSlow and steps forward. Ends with cTexFlipModifier::setTexIndex (On Tour
 * setTexIndex). The comment above the definition calls the timer a rail timer; it is the tex-flip one.
 */
void cTexFlipModifier::update()
{
    if (!(0.0f < Speed)) {
        return;
    }
    float one = 1.0f;
    float* acc = (float*)(int*)&Time;
    *acc += Speed;
    if (!(one <= *acc)) {
        return;
    }
    *acc -= one;
    if (Type == cTexFlipModifier::kTexFlip_Sequence) {
        if (Dir == 0) {
            if (++TexIndex >= NumTexFlipMaterials) {
                TexIndex = 0;
            }
        } else if (--TexIndex < 0) {
            TexIndex = NumTexFlipMaterials - 1;
        }
    } else if (Type == cTexFlipModifier::kTexFlip_RandomSlow) {
        Speed = 10.0f / (float)cAppMan_TheAppMan->TimerHz;
        Type = cTexFlipModifier::kTexFlip_RandomFast;
        if (++TexIndex >= NumTexFlipMaterials) {
            TexIndex = 0;
        }
    } else if (Type == cTexFlipModifier::kTexFlip_RandomFast) {
        union { int i; float f; } bits;
        float base = 0.25f;
        bits.i = ((int)BXrand() & 0x7FFFFF) | kFloatOneBits;
        Type = cTexFlipModifier::kTexFlip_RandomSlow;
        Speed = BaseSpeed * ((bits.f - one) * 0.75f + base);
        if (++TexIndex >= NumTexFlipMaterials) {
            TexIndex = 0;
        }
    }
    setTexIndex(TexIndex);
}
#endif

//100%
INCLUDE_ASM("object/texflipmodifier", signal__16cTexFlipModifierif);
#ifdef SKIP_ASM
/**
 * Handles a script signal for the tex-flip modifier: set its speed, pick a texture or step to the next one.
 *
 * Signal kTexFlipSignal_Speed (300) sets Speed to @p value; kTexFlipSignal_SetTexture (301) with 0 <= @p value < 9 sets
 * TexIndex to @p value rounded up and applies it (cTexFlipModifier::setTexIndex, On Tour setTexIndex);
 * kTexFlipSignal_NextTexture (302) steps TexIndex forward, wrapping to 1 (not 0 as cTexFlipModifier::update does), and
 * applies it. Other ids are ignored.
 *
 * @param id  the signal id (On Tour signal)
 * @param value  the signal's argument value (On Tour arg)
 */
void cTexFlipModifier::signal(int id, float value)
{
    switch (id) {
    case kTexFlipSignal_Speed:
        Speed = value;
        break;
    case kTexFlipSignal_SetTexture:
        if (value >= 0.0f && value < 9.0f) {
            float ceilVal = TruncFEarlyClobber(value);
            if (ceilVal < value) {
                ceilVal += 1.0f;
            }
            int n = (int)ceilVal;
            TexIndex = n;
            setTexIndex(n);
        }
        break;
    case kTexFlipSignal_NextTexture:
        TexIndex++;
        if (TexIndex >= NumTexFlipMaterials) {
            TexIndex = 1;
        }
        setTexIndex(TexIndex);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("object/texflipmodifier", writeToReplayFrame__16cTexFlipModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the tex-flip modifier to a replay frame: the 0x18-byte cTexFlipModifierState (Type .. TexIndex) with slot
 * 1, then Instance with slot 5.
 *
 * @param stream  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cTexFlipModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((const char*)&Type, 0x18);
    stream->writeReplayInstance((const tInstanceRecord*)Instance);
}
#endif
