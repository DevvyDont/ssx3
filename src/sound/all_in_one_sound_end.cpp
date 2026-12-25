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
INCLUDE_ASM("sound/all_in_one_sound_end", octreeNode_collectType5Items);
#ifdef SKIP_ASM
struct Item_ADD0 { Item_ADD0* next; int pad; int type; };
struct List_ADD0 { int count; Item_ADD0* items[1]; };
struct Node_ADD0 { Node_ADD0* child[8]; int pad[2]; Item_ADD0* items; };

/**
 * Collects every type-5 item in an octree node and all its descendants into a list.
 *
 * Walks the node's item chain (+0x28; next at +0x0, type at +0x8), appending each item of type 5 to (*@p out)'s array
 * and incrementing its count, then recurses into each of the eight children that is set. nash_privy_QueryHelper::help1 calls it for
 * nodes that lie wholly inside the query box. No bound on the list's capacity.
 *
 * @param node  the octree node
 * @param out  the list to append to (count, then the item pointers)
 */
extern "C" void octreeNode_collectType5Items(Node_ADD0* node, List_ADD0** out) {
    Item_ADD0* it;
    for (it = node->items; it != 0; it = it->next) {
        if (it->type == 5) {
            List_ADD0* outList = *out;
            outList->items[outList->count++] = it;
        }
    }
    if (node->child[0]) octreeNode_collectType5Items(node->child[0], out);
    if (node->child[1]) octreeNode_collectType5Items(node->child[1], out);
    if (node->child[2]) octreeNode_collectType5Items(node->child[2], out);
    if (node->child[3]) octreeNode_collectType5Items(node->child[3], out);
    if (node->child[4]) octreeNode_collectType5Items(node->child[4], out);
    if (node->child[5]) octreeNode_collectType5Items(node->child[5], out);
    if (node->child[6]) octreeNode_collectType5Items(node->child[6], out);
    if (node->child[7]) octreeNode_collectType5Items(node->child[7], out);
}
#endif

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
