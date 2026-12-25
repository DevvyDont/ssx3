#include "common.h"
#include "object/being.h"
#include "object/debouncenode.h"
#include "object/movenode.h"
#include "object/instancenode.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "intersect/worldline.h"
#include "object/animteeternode.h"
#include "object/boostnode.h"
#include "object/animobject.h"
#include "intersect/worldsphtree.h"
#include "intersect/worldsphere.h"
#include "object/rollermodifier.h"
#include "object/boostmodifier.h"
#include "replay/bxreplayframe.h"
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "object/conveyornode.h"
#include "object/counternode.h"
#include "render/ps2graphicsman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "object/effectmodifier.h"

//100%
INCLUDE_ASM("object/debouncenode", __13cDebounceNodeiP15tInstanceRecordP17tMakeDebounceDataPv);
#ifdef SKIP_ASM
/**
 * Constructs a debounce node that takes over from an instance's old node, and sets the instance's visibility.
 *
 * Runs the base constructor cMoveNode::cMoveNode(self, @p bucket, 0, @p instance), stores cDebounceNode_vtbl at +0xC, sets the debounce
 * time (+0x2C) to Time (+0x4) seconds times the frame rate (cAppMan_TheAppMan +0x10) and +0x30 to Type (+0x8), and
 * hands over from @p oldNode with cMoveNode::transferFromOld. Visible (+0xC) then edits the instance's flags (instance record
 * at +0x18, flags at +0x8): 0 clears the low four bits; 1 sets bit 0, clears bit 1 and sets bit 2; otherwise bit 1
 * becomes bit 2 only when bits 0 and 1 are both set.
 *
 * Callers allocate 52 bytes and pass bucket 1: MakeDebounceFunc (tag "Debounce", no old node) and checkActiveNode (tag
 * "cDebounce", passing the node being replaced).
 *
 * @param bucket  the bucket list the node joins
 * @param instance  the instance record
 * @param def  the script's debounce data (On Tour tMakeDebounceData)
 * @param oldNode  the node it replaces (On Tour pOldNode)
 */
cDebounceNode::cDebounceNode(int bucket, tInstanceRecord* instance, tMakeDebounceData* def, void* oldNode)
    : cMoveNode(bucket, ATYPE_DEBOUNCE, instance)
{
    Life = (int)(def->Time * (float)cAppMan_TheAppMan->TimerHz);
    Type = def->Type;
    transferFromOld((cInstanceNode*)oldNode);
    if (def->Visible == tMakeDebounceData::kVisible_Hide) {
        Instance->m_iFlags &= 0xFFFFFFF0;
    } else if (def->Visible == tMakeDebounceData::kVisible_Show) {
        Instance->m_iFlags |= 1;
        Instance->m_iFlags = (((unsigned int)(Instance)->m_iFlags) & ~2u) | 4;
    } else {
        tInstanceRecord* n = Instance;
        if ((((unsigned int)n->m_iFlags) & 3) == 3) {
            n->m_iFlags = (((unsigned int)n->m_iFlags) & ~2u) | 4;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/debouncenode", __13cDebounceNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a debounce node from a replay frame.
 *
 * Runs the cMoveNode replay constructor, then reads the countdown (+0x2C) and the expire mode (+0x30) through
 * the frame's read method (slot 2).
 *
 * @param bucket  update bucket
 * @param stream  the replay frame to read (On Tour cBxReplayFrame*)
 */
cDebounceNode::cDebounceNode(int bucket, cBxReplayFrame* stream) : cMoveNode(bucket, stream)
{
    stream->read((char*)&Life, 4);
    stream->read((char*)&Type, 4);
}
#endif

//100%
INCLUDE_ASM("object/debouncenode", updateNode__13cDebounceNode);
#ifdef SKIP_ASM
/**
 * Counts down the debounce node's timer and expires the node when it runs out.
 *
 * When the counter at offset 0x2C is positive it is decremented; on reaching 0 the node's expire virtual
 * (slot 34, cDebounceNode::expire) is called with 1.
 *
 * @return false on the tick the node expires, otherwise true
 */
bool cDebounceNode::updateNode()
{
    int n = Life;
    if (n > 0) {
        n--;
        Life = n;
        if (n == 0) {
            expire(true);
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("object/debouncenode", loseFocus__13cDebounceNode);
#ifdef SKIP_ASM
extern "C" void* __9cDeadNodeP15tInstanceRecord(void* self, void* parent);

/**
 * Removes a debounce node when its object loses focus, unless its countdown is negative.
 *
 * The node deletes itself; with expire mode 0 (+0x30) the instance then gets a new dead node ("DeadNode").
 */
void cDebounceNode::loseFocus()
{
    if (Life >= 0) {
        if (Type == 0) {
            void* parent = Instance;
            delete this;
            __9cDeadNodeP15tInstanceRecord(cMemMan_alloc(0x1C, "DeadNode", 0x20000000, 0), parent);
        } else {
            delete this;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/debouncenode", signal__13cDebounceNodeif);
#ifdef SKIP_ASM
/**
 * Passes a signal to the base cMoveNode::signal(), which forwards it to the node's modifier block if it has one.
 *
 * @param id  the signal number
 * @param value  the signal's argument
 */
void cDebounceNode::signal(int id, float value)
{
    cMoveNode::signal(id, value);
}
#endif

//100%
INCLUDE_ASM("object/debouncenode", expire__13cDebounceNodeb);
#ifdef SKIP_ASM
int cInstanceNode_runExpireScript(void* self) __asm__("runExpireScript__13cInstanceNode");
extern "C" void* __12cRestoreNodeP15tInstanceRecord(void* self, void* parent);

/**
 * Ends a debounce node and replaces it according to its expire mode.
 *
 * Does nothing when @p check is set and the instance's expire script runs instead (cInstanceNode::runExpireScript), or when
 * the countdown is negative. Otherwise the node deletes itself and the instance gets a dead node (kExpire_Dead), a
 * restore node (kExpire_Restore, "RestoreNode") or no new node (other types).
 *
 * @param check  nonzero to run the instance's script first (On Tour runscript)
 */
void cDebounceNode::expire(bool check)
{
    if (check != 0 && cInstanceNode_runExpireScript(this) != 0) {
        return;
    }
    if (Life >= 0) {
        int mode = Type;
        if (mode == cDebounceNode::kExpire_Dead) {
            void* parent = Instance;
            delete this;
            __9cDeadNodeP15tInstanceRecord(cMemMan_alloc(0x1C, "DeadNode", 0x20000000, 0), parent);
        } else if (mode == cDebounceNode::kExpire_Restore) {
            void* parent = Instance;
            delete this;
            __12cRestoreNodeP15tInstanceRecord(cMemMan_alloc(0x1C, "RestoreNode", 0x20000000, 0), parent);
        } else {
            delete this;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/debouncenode", writeToReplayFrame__13cDebounceNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a debounce node's state to a replay frame.
 *
 * Writes the cMoveNode part, then the countdown (+0x2C) and the expire mode (+0x30) through the frame's write
 * method (slot 1).
 *
 * @param stream  replay frame to write to (On Tour cBxReplayFrame*)
 */
void cDebounceNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cMoveNode::writeToReplayFrame(stream);
    stream->write((const char*)&Life, 4);
    stream->write((const char*)&Type, 4);
}
#endif
