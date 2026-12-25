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

//100%
INCLUDE_ASM("sound/all_in_one_sound_begin", help1__22nash_privy_QueryHelperP20AudioOverlapCallbackT1P18PointProximityTestP9nash_CellP12nash_CellKey);
#ifdef SKIP_ASM
extern "C" void octreeNode_collectType5Items_2(void* node, void* list) __asm__("octreeNode_collectType5Items");

union sFloatBits83F8 {
    int i;
    float f;
};

// How a position relates to an octree cell, Classify83F8's result (names ours): nash_privy_QueryHelper::help1 sends a cell's items to
// the inside list for kOctInside and to the crossing list for kOctCrossing; Classify83F8 never reports kOctInside.
enum eOctOverlap83F8 { kOctInside = 0, kOctOutside = 1, kOctCrossing = 2 };

static inline int Classify83F8(const t4Vector* v, const nash_CellKey* key)
{
    sFloatBits83F8 u;
    u.i = (key->level + 0x7F) << 23;
    float size = u.f;
    if (v->x < ((float)key->x - 0.2f) * size)
        return kOctOutside;
    if (((float)(key->x + 1) + 0.2f) * size < v->x)
        return kOctOutside;
    if (v->y < ((float)key->y - 0.2f) * size)
        return kOctOutside;
    if (((float)(key->y + 1) + 0.2f) * size < v->y)
        return kOctOutside;
    if (v->z < ((float)key->z - 0.2f) * size)
        return kOctOutside;
    if (((float)(key->z + 1) + 0.2f) * size < v->z)
        return kOctOutside;
    return kOctCrossing;
}

/**
 * Recursively collects the octree's audio items (kSNT_AudioVolume) near a position into the crossing or inside list.
 *
 * A node whose cell (key, grown by 0.2 cells) contains the position adds its kSNT_AudioVolume items to *partial and
 * recurses into its children down to level 11; otherwise nothing. Quirk: the cell test only returns 1 or 2, so the
 * inside branch (all items to *inside via octreeNode_collectType5Items) is never taken. Called by cAudioOverlapList::update for each
 * root.
 *
 * @param partial  the callback (overlap list) for crossing cells (On Tour oncross)
 * @param inside  the callback (overlap list) for cells fully inside (On Tour oninside)
 * @param pos  the point test: the position
 * @param node  the octree cell
 * @param key  its cell key (level, x, y, z)
 */
void nash_privy_QueryHelper::help1(AudioOverlapCallback* partial, AudioOverlapCallback* inside,
                                   PointProximityTest* pos, nash_Cell* node, nash_CellKey* key)
{
    int overlap = Classify83F8(pos->position, key);
    if (overlap == kOctInside)
    {
        for (nash_Node* item = node->nodesinside[2].head; item != 0; item = item->next)
        {
            if (((cTypedSpaceNode*)item)->type == kSNT_AudioVolume)
            {
                cAudioOverlapList* list = inside->overlaplist;
                list->overlaps[list->numoverlaps++] = (tInstanceAudio*)item;
            }
        }
        if (node->children[0][0][0]) octreeNode_collectType5Items_2(node->children[0][0][0], inside);
        if (node->children[0][0][1]) octreeNode_collectType5Items_2(node->children[0][0][1], inside);
        if (node->children[0][1][0]) octreeNode_collectType5Items_2(node->children[0][1][0], inside);
        if (node->children[0][1][1]) octreeNode_collectType5Items_2(node->children[0][1][1], inside);
        if (node->children[1][0][0]) octreeNode_collectType5Items_2(node->children[1][0][0], inside);
        if (node->children[1][0][1]) octreeNode_collectType5Items_2(node->children[1][0][1], inside);
        if (node->children[1][1][0]) octreeNode_collectType5Items_2(node->children[1][1][0], inside);
        if (node->children[1][1][1]) octreeNode_collectType5Items_2(node->children[1][1][1], inside);
    }
    else if (overlap == kOctCrossing)
    {
        for (nash_Node* item = node->nodesinside[2].head; item != 0; item = item->next)
        {
            if (((cTypedSpaceNode*)item)->type == kSNT_AudioVolume)
            {
                cAudioOverlapList* list = partial->overlaplist;
                list->overlaps[list->numoverlaps++] = (tInstanceAudio*)item;
            }
        }
        if (key->level == nash_CellKey::kLeafLevel)
            return;
        nash_CellKey k;
        k.level = key->level - 1;
        k.x = key->x * 2;
        k.y = key->y * 2;
        k.z = key->z * 2;
        if (node->children[0][0][0]) help1(partial, inside, pos, node->children[0][0][0], &k);
        k.x++;
        if (node->children[1][0][0]) help1(partial, inside, pos, node->children[1][0][0], &k);
        k.y++;
        if (node->children[1][1][0]) help1(partial, inside, pos, node->children[1][1][0], &k);
        k.x--;
        if (node->children[0][1][0]) help1(partial, inside, pos, node->children[0][1][0], &k);
        k.z++;
        if (node->children[0][1][1]) help1(partial, inside, pos, node->children[0][1][1], &k);
        k.x++;
        if (node->children[1][1][1]) help1(partial, inside, pos, node->children[1][1][1], &k);
        k.y--;
        if (node->children[1][0][1]) help1(partial, inside, pos, node->children[1][0][1], &k);
        k.x--;
        if (node->children[0][0][1]) help1(partial, inside, pos, node->children[0][0][1], &k);
    }
}
#endif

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
