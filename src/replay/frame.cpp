#include "common.h"
#include "ealib/hlafile.h"
#include "ai/missionrider.h"
#include "ai/ai.h"
#include "main/gameviewman.h"
#include "replay/frame.h"
#include "replay/replaycache.h"
#include "replay/replay.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "replay/bxreplayframe.h"
#include "object/instancenode.h"
#include "pc_hook.h"
#include "ai/focusbox.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "camera/camera.h"
#include "main/crowdman2d.h"
#include "main/crowdman3d.h"
#include "object/bucketman.h"
#include "object/multiparticle.h"
#include "visualfx/avalanche.h"
#include "wscript/wscriptman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "object/objnode.h"
#include "world/wctag.h"
#include "object/deadfadenode.h"
#include "replay/frameptr.h"
#include "world/world.h"
#include "object/animobject.h"
#include "object/animdeltanode.h"
#include "object/animcombonode.h"
#include "object/animteeternode.h"
#include "object/meshanimnode.h"
#include "worldpainter/worldpainterman.h"

#ifdef SKIP_ASM
extern "C" void cReplayFrame_clearFrame(cReplayFrame* self);
extern "C" void cReplay_saveFrame1(cReplay* self, cReplayFrame* out, tReplayFrameType* src);
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrame_cReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs an empty replay frame.
 *
 * Runs the cReplayFramePtr base constructor, installs the cReplayFrame vtable (cReplayFrame_vtbl) and clears the
 * frame (clearFrame). cReplay::cReplay builds its 16 Frames and cPlaybackMan::cPlaybackMan its saved frame (+0x14)
 * with it.
 */
cReplayFrame::cReplayFrame()
{
    clearFrame();
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrame_clearFrame);
#ifdef SKIP_ASM
/**
 * Resets a replay frame's fields to their empty values.
 *
 * Zeroes the frame type at +0x1C (a halfword and two bytes), the start tick at +0x30 and the words at +0x8, +0xC
 * and +0x10, and sets the words at +0x20, +0x24, +0x28, +0x2C and +0x34 to -1. The vtable and the list links
 * (+0x14, +0x18) are left alone.
 */
void cReplayFrame::clearFrame()
{
    tReplayFrameType k;
    k.Type = 0;
    k.Highlights = 0;
    k.Chapter = 0;
    FrameStartTick = 0;
    FrameEndTick = -1;
    FrameType = k;
    Ranking[0] = -1;
    Ranking[1] = -1;
    HighlightEndTick[0] = -1;
    WriteData = 0;
    ReadData = 0;
    HighlightEndTick[1] = -1;
    Size = 0;
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrame_loadFrame);
#ifdef SKIP_ASM
extern "C" int cReplayFramePtr_loadBlock(void* self, char** pp, void* src);
// PORT: cReplayFramePtr_putFrameBlock is an empty (void*) stub, but this caller passes a second
// argument; bind the 2-arg form to the symbol.
void cReplayFramePtr_putFrameBlock_2(void* self, int a) __asm__("cReplayFramePtr_putFrameBlock__FPv");

/**
 * Loads a replay frame from saved replay data.
 *
 * Copies the 0x28-byte frame header from *@p pp and advances past it; restores +0x10, the tick (+0x30, written by
 * cReplay_saveFrame1 from RecordTick), +0x34, the 4-byte frame type descriptor (+0x1C, named colour in this unit), and the
 * four words +0x20..+0x2C (likely the rider rankings: cReplayFrame_setRanking stores word i there). Then loads the data block
 * (cReplayFramePtr_loadBlock, header + 0x24) and calls cReplayFramePtr_putFrameBlock(self, 1).
 *
 * @param pp  in/out: the read cursor in the save data
 * @return 1 (always; On Tour asserts the save type)
 */
int cReplayFrame::loadFrame(char** pp)
{
    tReplayFrameSave header;
    char* start = *pp;
    *pp = start + 0x28;
    MEM_copy(&header, start, 40);
    Size = header.Size;
    FrameStartTick = ((int)header.FrameStartTick);
    FrameEndTick = ((int)header.FrameEndTick);
    (*(&FrameType)) = header.FrameType;
    Ranking[0] = header.Ranking[0];
    Ranking[1] = header.Ranking[1];
    HighlightEndTick[0] = header.HighlightEndTick[0];
    HighlightEndTick[1] = header.HighlightEndTick[1];
    cReplayFramePtr_loadBlock(this, pp, start + 0x24);
    cReplayFramePtr_putFrameBlock_2(this, 1);
    return 1;
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrame_setRanking__FPvii);
#ifdef SKIP_ASM
/**
 * Stores @p value as the frame's ranking word for player @p i (the array of words at +0x20; no bounds check).
 *
 * The highlight code in replay/frameptr (cReplayHighlight_setRanking, cReplayHighlight_begin) stores rider scores and
 * 0 here.
 *
 * @param i  the player index
 * @param value  the value to store
 */
void cReplayFrame::setRanking(int i, int value)
{
    Ranking[i] = value;
}
#endif


//100%
INCLUDE_ASM("replay/frame", cReplay_addReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Appends a frame to the replay's recorded frame list.
 *
 * Tail call to cReplayFrameList_addFrame on FrameList (+0x3B0).
 *
 * @param frame  the frame to append
 */
void cReplay::addReplayFrame(void* frame)
{
    cReplayFrameList_addFrame((sReplayList*)(&FrameList), (sReplayNode*)frame);
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_saveReplayFrame);
#ifdef SKIP_ASM
extern "C" void cReplay_saveFrame(cReplay* self, cBxReplayFrame* out);
// PORT: cReplayFramePtr_putFrameBlock is an empty (void*) stub, but this caller passes a second
// argument; bind the 2-arg form to the symbol.

/**
 * Takes a free frame, stores its type, saves the game into it and closes its block.
 *
 * Copies the 4-byte frame type from @p src to FrameType (+0x1C), saves (cReplay_saveFrame), stores RecordTick as
 * FrameStartTick (+0x30) and calls cReplayFramePtr_putFrameBlock(frame, 0) (putFrameBlock).
 *
 * @param src  the frame type, passed by address here (On Tour tReplayFrameType type)
 * @return the saved frame
 */
void* cReplay::saveReplayFrame(tReplayFrameType* src)
{
    cReplayFrame* out = (cReplayFrame*)allocReplayFrame();
    out->FrameType = *src;
    saveFrame((cReplayFramePtr*)out);
    out->FrameStartTick = RecordTick;
    cReplayFramePtr_putFrameBlock_2(out, 0);
    return ((void*)out);
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_saveFrame1);
#ifdef SKIP_ASM
/**
 * Saves the replay's current state into frame @p out, tagged with frame type @p src and the current RecordTick.
 *
 * Copies the 4-byte frame type descriptor to +0x1C of the frame, writes the frame with cReplay_saveFrame and stores
 * RecordTick at +0x30. cPlaybackMan_saveFrame calls it with its embedded frame and a type-1 descriptor.
 *
 * @param out  the replay frame to fill
 * @param src  the 4-byte frame type descriptor
 */
void cReplay::saveFrame1(cReplayFrame* out, tReplayFrameType* src)
{
    out->FrameType = *src;
    saveFrame((cReplayFramePtr*)out);
    out->FrameStartTick = RecordTick;
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_saveFrame);
#ifdef SKIP_ASM
struct sPbTime {
    int v[6];
};

extern "C" void cReplay_saveBucket(cReplay* self, cBxReplayFrame* s, int a);
extern "C" void cReplay_saveDeadBucket(cReplay* self, cBxReplayFrame* s);

extern void* cWScriptMan_TheWScriptMan;

/**
 * Writes one replay key frame: the state of every game system that a restore needs.
 *
 * In order: the frame start (cReplayFramePtr_writeRewind), a 0x18-byte time block (AIgetseed), the object-id counters
 * cSortObjNode::ObjNodeSortIndex and cSortObjNode::ObjNodeNoSortIndex, the BE state, the game and its AI (their save
 * virtuals), cAvalanche_writeToReplayFrame (where the restore reads the avalanche), the world-script manager,
 * TheCrowdMan2d, TheCrowdMan3d, the multi-particle manager, the object buckets (cReplay_saveBucket with 1,
 * cReplay_saveDeadBucket) and the AI's focus manager. cReplay_restoreFrame() reads them back in the same order.
 *
 * @param stream  the frame stream to write (On Tour: cReplayFramePtr*)
 */
void cReplay::saveFrame(cReplayFramePtr* stream)
{
    cReplayFramePtr* out = stream;
    sPbTime timeStamp;
    int id;
    out->writeRewind();
    AIgetseed(&timeStamp);
    out->write((const char*)&timeStamp, 0x18);
    PC_HOOK(replay_frame_save, out); // PC: a descriptor race's per-rider AIrand streams kept (pc/net/race.cpp)
    id = cSortObjNode::ObjNodeSortIndex;
    out->write((const char*)&id, 4);
    id = cSortObjNode::ObjNodeNoSortIndex;
    out->write((const char*)&id, 4);
    cBE::getBE()->writeToReplayFrame(out);
    SSXApp->Game->writeToReplayFrame(out);
    SSXApp->Game->AI->writeToReplayFrame(out);
    cAvalanche::writeToReplayFrame(out);
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->writeToReplayFrame(out);
    ((cCrowdMan2d*)TheCrowdMan2d)->writeToReplayFrame(out);
    ((cCrowdMan3d*)TheCrowdMan3d)->writeToReplayFrame(out);
    ((cMultiParticleMan*)cMultiParticleMan::TheMultiParticleMan)->writeToReplayFrame(out);
    saveBucket(out, 1);
    saveDeadBucket(out);
    SSXApp->Game->AI->FocusMan->writeToReplayFrame(out);
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_saveBucket);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cBucketMan;
// small-data alias of the bucket manager global (its real type is declared elsewhere; see gameload.cpp)
extern char gBucketMan;
static inline cBucketMan* bucketMan_D988() { return (cBucketMan*)&gBucketMan; }

/**
 * Writes the node count of one bucket (an 8-byte header) and then each node's saved state (its writeToReplayFrame
 * virtual, slot 12).
 *
 * @param data  the replay frame written to (On Tour cReplayFramePtr* data)
 * @param bucket  the bucket
 */
// Writes the bucket's node count (8-byte header) and then each node's serialised form to the stream.
void cReplay::saveBucket(cReplayFramePtr* data, int bucket)
{
    int hdr[2];
    cObjNode* node;

    hdr[0] = 0;
    hdr[1] = 0;
    for (node = (cObjNode*)bucketMan_D988()->first(
            bucket); node != 0; node = (cObjNode*)bucketMan_D988()->next(node, bucket)) {
        hdr[0]++;
    }
    data->write((const char*)hdr, 8);
    if (hdr[0] > 0) {
        for (node = (cObjNode*)bucketMan_D988()->first(
                bucket); node != 0; node = (cObjNode*)bucketMan_D988()->next(node, bucket)) {
            node->writeToReplayFrame(data);
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_saveDeadBucket);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cBucketMan;
static inline cBucketMan* bucketMan_DA88() { return (cBucketMan*)&gBucketMan; }
/**
 * Writes the dead-object bucket (8): its node count (an 8-byte header), then each node's instance id (the
 * cInstanceNode's Instance->m_RID, 4 bytes).
 *
 * @param data  the replay frame written to (On Tour cReplayFramePtr* data)
 */
void cReplay::saveDeadBucket(cReplayFramePtr* data)
{
    int hdr[2];
    cInstanceNode* node;

    hdr[0] = 0;
    hdr[1] = 0;
    for (node = (cInstanceNode*)bucketMan_DA88()->first(
            8); node != 0; node = (cInstanceNode*)bucketMan_DA88()->next(node, 8)) {
        hdr[0]++;
    }
    {
        data->write((const char*)hdr, 8);
    }
    if (hdr[0] > 0) {
        for (node = (cInstanceNode*)bucketMan_DA88()->first(
                8); node != 0; node = (cInstanceNode*)bucketMan_DA88()->next(node, 8)) {
            int id[1];
            id[0] = node->Instance->m_RID;
            data->write((const char*)id, 4);
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_restoreReplayFrame);
#ifdef SKIP_ASM
// PORT: cReplayFramePtr_getFrameBlock is mangled with no parameters (__Fv) but is
// called here with (frame, 1); bind the 2-arg form to the symbol.
void cReplayFramePtr_getFrameBlock_2(void* frame, int n) __asm__("cReplayFramePtr_getFrameBlock__Fv");

/**
 * Restores the game from a saved frame: opens its block for reading (cReplayFramePtr_putFrameBlock-style getFrameBlock(1)), then
 * cReplay_restoreFrame1.
 *
 * @param frame  the frame to restore (On Tour cReplayFrame*)
 */
void cReplay::restoreReplayFrame(void* frame)
{
    cReplayFramePtr_getFrameBlock_2(frame, 1);
    restoreFrame1((cReplayFrame*)frame);
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_restoreFrame1);
#ifdef SKIP_ASM
/**
 * Thin wrapper that restores a replay frame through cReplay_restoreFrame().
 *
 * @param stream  the frame's stream
 */
void cReplay::restoreFrame1(cReplayFrame* stream)
{
    restoreFrame(stream);
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_restoreFrame);
#ifdef SKIP_ASM
class cStreamRB;
class cStreamRDB;
struct cReplayFramePtr;
extern "C" void cBucketMan_mergeBucket(void* mgr, int bucket);
extern "C" void cReplay_restoreDeadBucket(cReplay* self, cBxReplayFrame* stream);
extern "C" void cReplay_applyBucket(cReplay* self, int a);
extern char gBucketMan;
extern void* cWScriptMan_TheWScriptMan;

/**
 * Restores the whole game state from a replay frame: world map, BE, game, AI, avalanche, scripts and the
 * object buckets.
 *
 * Clears the dynamic object buckets first, rewinds the frame stream and reads each system's part in recording
 * order, then rebuilds the AI overlap list and updates every view.
 *
 * @param stream  the frame's stream (On Tour cReplayFramePtr* framePtr)
 */
void cReplay::restoreFrame(cReplayFramePtr* stream)
{
    cBucketMan* bm = (cBucketMan*)(&gBucketMan);
    bm->mergeBucket(1);
    bm->purgeBucket(1);
    bm->purgeBucket(8);
    cWorld_m_pTheWorld->resetMap();
    stream->readRewind();
    char buf[0x18];
    stream->read((char*)buf, 0x18);
    AIsetseed(buf);
    PC_HOOK(replay_frame_restore, stream); // PC: the frame's per-rider AIrand streams back (pc/net/race.cpp)
    int savedValue;
    stream->read((char*)&savedValue, 4);
    cSortObjNode::ObjNodeSortIndex = savedValue;
    stream->read((char*)&savedValue, 4);
    cSortObjNode::ObjNodeNoSortIndex = savedValue;
    cWorldPainterMan::reset();
    cBE::getBE()->readFromReplayFrame(stream);
    SSXApp->Game->readFromReplayFrame(stream);
    SSXApp->Game->AI->readFromReplayFrame(stream);
    cAvalanche::readFromReplayFrame(stream);
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->readFromReplayFrame(stream);
    ((cCrowdMan2d*)TheCrowdMan2d)->readFromReplayFrame(stream);
    ((cCrowdMan3d*)TheCrowdMan3d)->readFromReplayFrame(stream);
    ((cMultiParticleMan*)cMultiParticleMan::TheMultiParticleMan)->readFromReplayFrame(stream);
    restoreBucket(1, stream);
    restoreDeadBucket(stream);
    SSXApp->Game->AI->FocusMan->readFromReplayFrame(stream);
    applyBucket(1);
    SSXApp->Game->AI->updateOverlapList();
    SSXApp->Game->ViewMan->updateAll();
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_restoreBucket);
#ifdef SKIP_ASM
class cStreamRB {
public:
    // vptr at 0x0; slot N at vtable offset N*8
    virtual void v01(void* buf, int size);
    virtual void read(void* buf, int size);
};


/**
 * Restores one bucket of scene objects from a replay stream and merges it into the global bucket manager.
 *
 * Reads an 8-byte header whose first word is the object count, then calls cReplay_restoreObject() that many
 * times.
 *
 * @param bucket  the bucket the objects are restored into
 * @param stream  the replay stream to read from
 */
void cReplay::restoreBucket(int bucket, cReplayFramePtr* stream)
{
    struct {
        int count;
        int pad;
    } hdr;
    int i;
    stream->read((char*)&hdr, 8);
    for (i = 0; i < hdr.count; i++) {
        restoreObject(bucket, stream);
    }
    cBucketMan_mergeBucket(&gBucketMan, bucket);
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_applyBucket);
#ifdef SKIP_ASM
struct cBucketMan;
void* cBucketMan_first(cBucketMan* self, int index) __asm__("cBucketMan_first__FP10cBucketMani");
/**
 * Calls slot 3 (cMoveNode_apply for move nodes) on every node in one bucket of the global bucket manager.
 *
 * @param bucket  the bucket (On Tour const int bucket)
 */
// Calls virtual slot 3 on every object in the given bucket of the global bucket manager.
void cReplay::applyBucket(int bucket)
{
    cObjNode* node = (cObjNode*)cBucketMan_first((cBucketMan*)&gBucketMan, bucket);
    cBucketMan* bm = (cBucketMan*)&gBucketMan;
    while (((void*)node) != 0) {
        node->apply();
        node = (cObjNode*)bm->next(node, bucket);
    }
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_restoreObject);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cDebounceNode_cDebounceNode_RO(void* self, int bucket, void* stream)
    __asm__("cDebounceNode_cDebounceNode");
extern "C" void* cFlexBridgeNode_cFlexBridgeNode1_RO(void* self, int bucket, void* stream)
    __asm__("cFlexBridgeNode_cFlexBridgeNode1");
extern "C" void* cCounterNode_cCounterNode_RO(void* self, int bucket, void* stream)
    __asm__("cCounterNode_cCounterNode");
extern "C" void* cBoostNode_cBoostNode_RO(void* self, int bucket, void* stream) __asm__("cBoostNode_cBoostNode");
extern "C" void* cFenceNode_cFenceNode_RO(void* self, int bucket, void* stream) __asm__("cFenceNode_cFenceNode");
extern "C" void* cFlagNode_cFlagNode_RO(void* self, int bucket, void* stream) __asm__("cFlagNode_cFlagNode");
extern "C" void* cParticleNode_cParticleNode_RO(void* self, int bucket, void* stream)
    __asm__("cParticleNode_cParticleNode");
extern "C" void* cRailManNode_cRailManNode_RO(void* self, int bucket, void* stream)
    __asm__("cRailManNode_cRailManNode");
extern "C" void* cRestoreNode_cRestoreNode1_RO(void* self, int bucket, void* stream)
    __asm__("cRestoreNode_cRestoreNode1");
extern "C" void* cFloatingNode_cFloatingNode1_RO(void* self, int bucket, void* stream)
    __asm__("cFloatingNode_cFloatingNode1");
extern "C" void* cConveyorNode_cConveyorNode1_RO(void* self, int bucket, void* stream)
    __asm__("cConveyorNode_cConveyorNode1");
extern "C" void* cHideNode_cHideNode1_RO(void* self, int bucket, void* stream) __asm__("cHideNode_cHideNode1");
extern "C" void* cObjectNode_cObjectNode1_RO(void* self, int bucket, void* stream) __asm__("cObjectNode_cObjectNode1");
extern "C" void* cFloatRailNode_cFloatRailNode1_RO(void* self, int bucket, void* stream)
    __asm__("cFloatRailNode_cFloatRailNode1");
extern "C" void* cSpringRailNode_cSpringRailNode1_RO(void* self, int bucket, void* stream)
    __asm__("cSpringRailNode_cSpringRailNode1");

/**
 * Recreates one recorded world object of the stream's next node type in a bucket.
 *
 * ATYPE_DEAD and ATYPE_TRICKTRIGGER have no case and are not read. ATYPE_DEADFADE is constructed and then deleted at
 * once (through its virtual destructor), which looks like a leftover.
 *
 * @param bucket  the bucket to link the object into
 * @param stream  the frame's stream, positioned at the object (On Tour cReplayFramePtr* data)
 */
// Recreates a replay object of the recorded type and links it into the bucket.
void cReplay::restoreObject(int bucket, cReplayFramePtr* stream)
{
    switch (stream->peekObjNodeType()) {
    case ATYPE_DEBOUNCE:
        cDebounceNode_cDebounceNode_RO(cMemMan_alloc(52, "Debounce", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_ANIMOBJECT:
        new ("AnimObject", 0x20000000, 0) cAnimObjectNode(bucket, stream);
        break;
    case ATYPE_ANIMDELTA:
        new ("AnimDelta", 0x20000000, 0) cAnimDeltaNode(bucket, stream);
        break;
    case ATYPE_ANIMCOMBO:
        new ("AnimCombo", 0x20000000, 0) cAnimComboNode(bucket, stream);
        break;
    case ATYPE_ANIMTEETER:
        new ("AnimTeeter", 0x20000000, 0) cAnimTeeterNode(bucket, stream);
        break;
    case ATYPE_FLEXBRIDGE:
        cFlexBridgeNode_cFlexBridgeNode1_RO(cMemMan_alloc(176, "FlexBridge", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_COUNTER:
        cCounterNode_cCounterNode_RO(cMemMan_alloc(36, "Counter", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_BOOST:
        cBoostNode_cBoostNode_RO(cMemMan_alloc(80, "Boost", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_FENCE:
        cFenceNode_cFenceNode_RO(cMemMan_alloc(268, "Fence", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_FLAG:
        cFlagNode_cFlagNode_RO(cMemMan_alloc(0x1C, "Flag", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_MESHANIM:
        new ("MeshAnim", 0x20000000, 0) cMeshAnimNode(bucket, stream);
        break;
    case ATYPE_PARTICLE:
        cParticleNode_cParticleNode_RO(cMemMan_alloc(44, "Particle", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_RAILMAN:
        cRailManNode_cRailManNode_RO(cMemMan_alloc(536, "RailMan", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_RESTORE:
        cRestoreNode_cRestoreNode1_RO(cMemMan_alloc(0x1C, "Restore", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_FLOATING:
        cFloatingNode_cFloatingNode1_RO(cMemMan_alloc(0x7C, "Floating", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_CONVEYOR:
        cConveyorNode_cConveyorNode1_RO(cMemMan_alloc(72, "Conveyor", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_HIDE:
        cHideNode_cHideNode1_RO(cMemMan_alloc(0x1C, "Hide", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_OBJECT:
        cObjectNode_cObjectNode1_RO(cMemMan_alloc(44, "Object", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_FLOATRAIL:
        cFloatRailNode_cFloatRailNode1_RO(cMemMan_alloc(0x80, "FloatRail", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_SPRINGRAIL:
        cSpringRailNode_cSpringRailNode1_RO(cMemMan_alloc(0x80, "SpringRail", 0x20000000, 0), bucket, stream);
        break;
    case ATYPE_DEADFADE: {
        cDeadFadeNode* deadFadeNode = new ("DeadFade", 0x20000000, 0) cDeadFadeNode(bucket, stream);
        delete deadFadeNode;
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplay_restoreDeadBucket);
#ifdef SKIP_ASM
class cStreamRDB {
public:
    // vptr at 0x0; slot N at vtable offset N*8
    virtual void v01(void* buf, int size);
    virtual void read(void* buf, int size);
};

struct sRdbModelSet {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C
};

struct sRdbWorld {
    char pad_0x0[0x8];
    sRdbModelSet** sets;    // 0x8
};

extern "C" void* cDeadNode_cDeadNode(void* self, void* model);

static inline void* refToPtrRDB(unsigned int p)
{
    return (void*)(p << 2);
}

struct sRdbRef {
    unsigned int id;
    sRdbRef() : id(0xFFFFFFFF) {}

    void* get()
    {
        sRdbModelSet* set = ((sRdbWorld*)cWorld_m_pTheWorld->m_pWorldCache)->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        unsigned int p = WC_TAG_LOC(set->refs[id >> 8]);
        if (p == 0) {
            return 0;
        }
        return refToPtrRDB(p);
    }
};

/**
 * Recreates the dead (removed) objects recorded in a replay stream.
 *
 * Reads an 8-byte header with the count, then for each a 4-byte world cache reference (low byte model set,
 * upper bits index); allocates a 0x1C-byte "Dead Object" and builds a cDeadNode (cDeadNode_cDeadNode) for the
 * referenced instance.
 *
 * @param stream  the replay stream to read from
 */
void cReplay::restoreDeadBucket(cReplayFramePtr* stream)
{
    struct {
        int count;
        int pad;
    } hdr;
    sRdbRef ref;
    stream->read((char*)&hdr, 8);
    for (int i = 0; i < hdr.count; i++) {
        stream->read((char*)&ref, 4);
        void* mem = cMemMan_alloc(0x1C, "Dead Object", 0x20000000, 0);
        cDeadNode_cDeadNode(mem, ref.get());
    }
}
#endif


//100%
INCLUDE_ASM("replay/frame", cReplay_findFrame__FPv);
#ifdef SKIP_ASM
/**
 * Returns the recorded frame that holds a tick, by searching FrameList (+0x3B0) with cReplayFrameList_findFrame.
 *
 * cReplay_findNextFrame, cReplay_findPrevFrame and cReplay_lastFrame use it.
 *
 * @param tick  the tick to look for
 * @return the frame containing the tick (see cReplayFrameList_findFrame)
 */
void* cReplay::findFrame(int tick)
{
    return cReplayFrameList_findFrame((sReplayFrameList*)(&FrameList), tick);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/frame", cReplay_findNextFrame);
#ifdef SKIP_ASM
/**
 * Returns the recorded frame after the one containing a tick, or that frame itself when it is the newest (On Tour
 * findNextFrame(int tick)).
 *
 * Finds the frame with cReplay_findFrame; its Next (+0x14) is taken when non-null.
 *
 * @param tick  the tick to look for
 * @return the next cReplayFrame
 */
void* cReplay::findNextFrame(int tick)
{
    cReplayFrame* frame = (cReplayFrame*)findFrame(tick);
    void* nextFrame = frame->Next;
    if (nextFrame != 0) {
        frame = (cReplayFrame*)nextFrame;
    }
    return ((void*)frame);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/frame", cReplay_findPrevFrame);
#ifdef SKIP_ASM
/**
 * Returns the recorded frame before the one containing a tick, or that frame itself when it is the oldest (On Tour
 * findPrevFrame(int tick)).
 *
 * Finds the frame with cReplay_findFrame; its Prev (+0x18) is taken when non-null.
 *
 * @param tick  the tick to look for
 * @return the previous cReplayFrame
 */
void* cReplay::findPrevFrame(int tick)
{
    cReplayFrame* frame = (cReplayFrame*)findFrame(tick);
    void* prevFrame = frame->Prev;
    if (prevFrame != 0) {
        frame = (cReplayFrame*)prevFrame;
    }
    return ((void*)frame);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/frame", cReplay_rewindFrame);
#ifdef SKIP_ASM
/**
 * Moves the playback cursor back to the start of its frame: PlaybackFrame = the frame containing PlaybackTick,
 * PlaybackTick = its FrameStartTick (+0x30), and each rider input cache moves there (cReplayCache_moveTo,
 * cReplayCache::moveTo).
 *
 */
void cReplay::rewindFrame()
{
    cReplay* self = this;
    int i;
    void* frame = self->findFrame(self->PlaybackTick);
    (*(void**)&self->PlaybackFrame) = frame;
    self->PlaybackTick = *(int*)((char*)frame + 0x30);
    for (i = 0; i < 2; i++) {
        if (self->InputCache[i] != 0) {
            self->InputCache[i]->moveTo(self->PlaybackTick);
        }
    }
    PC_HOOK(replay_caches_move, self); // PC: the online humans' own caches too (pc/net/race.cpp)
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/frame", cReplay_nextFrame);
#ifdef SKIP_ASM
/**
 * Moves the playback cursor to the start of the next recorded frame (findNextFrame of PlaybackTick), then rewindFrame
 * re-syncs the frame and the input caches.
 */
void cReplay::nextFrame()
{
    cReplayFrame* frame = (cReplayFrame*)findNextFrame(PlaybackTick);
    PlaybackFrame = (cReplayFrame*)frame;
    PlaybackTick = frame->FrameStartTick;
    rewindFrame();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/frame", cReplay_prevFrame);
#ifdef SKIP_ASM
/**
 * Moves the playback cursor to the start of the previous recorded frame (findPrevFrame of PlaybackTick), then
 * rewindFrame re-syncs the frame and the input caches.
 */
void cReplay::prevFrame()
{
    cReplayFrame* frame = (cReplayFrame*)findPrevFrame(PlaybackTick);
    PlaybackFrame = (cReplayFrame*)frame;
    PlaybackTick = frame->FrameStartTick;
    rewindFrame();
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrameList_cReplayFrameList__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty replay frame list: zeroes Tail (+0x0), Head (+0x4) and NumFrames (+0x8).
 *
 * cReplay::cReplay builds FrameList and FreeFrameList with it.
 */
cReplayFrameList::cReplayFrameList()
{
    Head = 0;
    Tail = 0;
    NumFrames = 0;
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrameList_reset__FPv);
#ifdef SKIP_ASM
/**
 * Empties a replay frame list.
 *
 * Clears the head (+0x0), tail (+0x4) and count (+0x8) without touching the frames. cReplay_reset and cReplay_purge
 * reset FrameList and FreeFrameList with it, cReplay_load FrameList.
 */
void cReplayFrameList::reset()
{
    Head = 0;
    Tail = 0;
    NumFrames = 0;
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrameList_addFrame);
#ifdef SKIP_ASM
struct sReplayNode {
    char pad[0x14];
    sReplayNode* next;
    sReplayNode* prev;
};

struct sReplayList {
    sReplayNode* head;
    sReplayNode* tail;
    int count;
};

/**
 * Appends a frame at the tail of a replay frame list.
 *
 * Links @p node after the current tail (its prev +0x18 = tail, next +0x14 = 0), makes it the tail (and the head of an
 * empty list) and increments the count.
 *
 * @param list  the frame list (this)
 * @param node  the frame to append
 */
extern "C" void cReplayFrameList_addFrame(sReplayList* list, sReplayNode* node)
{
    node->prev = list->tail;
    node->next = 0;
    if (list->tail) {
        list->tail->next = node;
    }
    list->tail = node;
    if (!list->head) {
        list->head = node;
    }
    list->count++;
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrameList_remFrame);
#ifdef SKIP_ASM
/**
 * Unlinks frame @p node from the replay frame list and decrements its NumFrames.
 *
 * If the frame is the list's first (oldest, +0x0) or last (newest, +0x4) entry that end moves to its neighbour; the
 * neighbours' Next (+0x14) and Prev (+0x18) are joined and the frame's own links cleared. The frame must be in the
 * list: nothing is checked. cReplay_freeReplayFrame calls it on FrameList.
 *
 * @param list  the frame list
 * @param node  the frame to remove
 */
extern "C" void cReplayFrameList_remFrame(sReplayList* list, sReplayNode* node)
{
    if (node == list->head) {
        list->head = node->next;
    }
    if (node == list->tail) {
        list->tail = node->prev;
    }
    if (node->next != 0) {
        node->next->prev = node->prev;
    }
    if (node->prev != 0) {
        node->prev->next = node->next;
    }
    node->next = 0;
    node->prev = 0;
    list->count--;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/frame", cReplayFrameList_remTail);
#ifdef SKIP_ASM
/**
 * Removes the oldest frame (Tail, +0x0) from the replay frame list and returns it.
 *
 * Unlinks it with cReplayFrameList_remFrame. The list must not be empty: a null Tail is passed on unchecked.
 * cReplay_allocReplayFrame takes free frames from FreeFrameList with it.
 *
 * @param list  the frame list
 * @return the removed frame
 */
extern "C" sReplayNode* cReplayFrameList_remTail(sReplayList* list)
{
    sReplayNode* node = list->head;
    cReplayFrameList_remFrame(list, node);
    return node;
}
#endif

//100%
INCLUDE_ASM("replay/frame", cReplayFrameList_findFrame);
#ifdef SKIP_ASM
struct sReplayFrame {
    char pad[0x14];
    sReplayFrame* next;
    char pad2[0x30 - 0x18];
    int time;
};

struct sReplayFrameList {
    sReplayFrame* head;
    sReplayFrame* tail;
    int count;
};

// the body's own list view (sReplayFrameList) of cReplayFrameList, bound to the symbol

/**
 * Returns the frame of the list that holds tick @p time: the newest frame starting at or before it.
 *
 * Walks from the oldest frame (+0x0) along Next (+0x14) and stops at a frame whose FrameStartTick (+0x30) equals
 * @p time or lies below it with the next frame starting above it; with no later frame the newest frame is returned, so
 * a tick before the first frame also gives the oldest one only if it matches. The list must not be empty.
 *
 * @param list  the frame list
 * @param time  the tick to look for
 * @return the frame containing the tick (the newest frame when none matches)
 */
sReplayFrame* cReplayFrameList_findFrame(sReplayFrameList* list, int time)
{
    sReplayFrame* frame = list->head;
    while (frame->next) {
        if (frame->time == time) {
            break;
        }
        if (frame->time < time && time < frame->next->time) {
            break;
        }
        frame = frame->next;
    }
    return frame;
}
#endif
