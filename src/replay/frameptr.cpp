#include "common.h"
#include "world/wctag.h"
#include "object/deadfadenode.h"
#include "replay/frame.h"
#include "replay/frameptr.h"
#include "ai/ridermetrix.h"
#include "replay/replay.h"
#include "world/world.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "replay/bxreplayframe.h"
#include "visualfx/avalanche.h"
#include "object/animobject.h"
#include "object/animdeltanode.h"
#include "object/animcombonode.h"
#include "object/animteeternode.h"
#include "object/meshanimnode.h"
#include "pc_hook.h"
#include "wscript/wscriptman.h"
#include "bx/memnew.h"
#include "object/instancenode.h"
#include "world/instancerecord.h"
#include "object/instanceman.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/festaterewards.h"

//100%
INCLUDE_ASM("replay/frameptr", cReplayHighlight_begin);
#ifdef SKIP_ASM
/**
 * Starts marking a highlight for this player on frame @p rider: flags the frame and keeps a copy of the rider stats.
 *
 * Sets bit PlayerId in the frame's highlight byte (+0x1E), resets the player's ranking on the frame to 0
 * (cReplayFrame_setRanking), stores the frame in Frame (+0xB0) and copies the 0xAC bytes of @p src into Stats (+0x4).
 *
 * @param frame  the replay frame the highlight starts on
 * @param stats  the rider stats at the start of the highlight
 */
void cReplayHighlight::begin(cReplayFrame* frame, const tRiderStats* stats)
{
    frame->FrameType.Highlights |= 1 << PlayerId;
    frame->setRanking(PlayerId, 0);
    Frame = frame;
    Stats = *stats;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayHighlight_end__FPv);
#ifdef SKIP_ASM
/**
 * Ends this player's highlight mark: clears Frame (+0xB0) and leaves the frame's highlight flag and ranking in place.
 *
 * cReplay_endMarkHighlight calls it on Highlight[playerId] once the highlight is kept.
 */
void cReplayHighlight::end()
{
    Frame = 0;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayHighlight_cancel);
#ifdef SKIP_ASM
/**
 * Cancels this player's highlight mark: clears bit PlayerId in the marked frame's highlight byte (+0x1E) and clears
 * Frame.
 *
 * Does nothing when no frame is marked (Frame, +0xB0, is null).
 */
void cReplayHighlight::cancel()
{
    unsigned char* cache = (unsigned char*)Frame;
    if (cache) {
        cache[0x1e] &= ~(1 << *(int*)this);
        Frame = 0;
    }
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayHighlight_setRanking);
#ifdef SKIP_ASM
/**
 * Ranks this player's highlight from the rider stats at its end and stores the ranking on the marked frame.
 *
 * With @p mode set (a landing): the points gained since the highlight began (the stats word at +0x9C minus the kept
 * copy) give the ranking when they are at least 1000; otherwise an air time (float at +0x44) of at least 5.0 gives air
 * time * 1000. With no gain at all the result is false. Without @p mode, or when neither rule applied, the ranking is
 * minus the increase of the word at +0xA4 (On Tour TotalPointsLostToWipeouts), and false is returned when it did not
 * change. The ranking is stored with cReplayFrame_setRanking on Frame (+0xB0) for PlayerId.
 *
 * @param stats  the rider stats now (On Tour tRiderStats)
 * @param mode  non-zero when the highlight ended with a landing
 * @return true when a ranking was stored, false when nothing changed
 */
bool cReplayHighlight::setRanking(const tRiderStats* stats, bool mode)
{
    if (mode) {
        int pointsGained = stats->TotalPoints - Stats.TotalPoints;
        if (pointsGained == 0) return false;
        if (pointsGained >= 1000) {
            Frame->setRanking(PlayerId, pointsGained);
            return true;
        }
        float airTime = stats->AirTime;
        if (airTime >= 5.0f) {
            Frame->setRanking(PlayerId, (int)(airTime * 1000.0f));
            return true;
        }
    }
    int pointsLost = stats->TotalPointsLostToWipeouts - Stats.TotalPointsLostToWipeouts;
    if (pointsLost == 0) return false;
    Frame->setRanking(PlayerId, -pointsLost);
    return true;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_cReplayFramePtr__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty replay frame: installs the cReplayFramePtr vtable (cReplayFramePtr_vtbl) and clears Block,
 * WriteData, ReadData and Size.
 */
cReplayFramePtr::cReplayFramePtr() : Block(0), WriteData(0), ReadData(0), Size(0)
{
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_initBlock);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

// same body as cReplayFramePtr_setBlock, inlined here
static inline void cReplayFramePtr_setBlockInl(void* vself, char* buf, int size)
{
    cReplayFramePtr* self = (cReplayFramePtr*)vself;
    self->Block = buf;
    self->WriteData = buf + size;
    self->ReadData = buf;
    self->Size = size;
}

/**
 * Allocates a replay frame block and points the frame pointer at it as an empty block.
 *
 * Allocates @p size bytes tagged "Frame Block", then sets the start and read position to it and the end and
 * used size to the start and 0.
 *
 * @param size  size of the block in bytes
 */
void cReplayFramePtr::initBlock(int size)
{
    cReplayFramePtr_setBlockInl(this, (char*)operator_new(size, "Frame Block", 0, 0), 0);
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_setBlock);
#ifdef SKIP_ASM
/**
 * Points the replay frame at an existing block of data: the read cursor at its start, the write cursor at its end.
 *
 * Sets Block and ReadData to @p data, WriteData to @p data + @p size and Size to @p size.
 *
 * @param data  the block's data (On Tour char* data)
 * @param size  the block's size in bytes (On Tour size)
 */
void cReplayFramePtr::setBlock(char* data, int size)
{
    Block = data;
    WriteData = data + size;
    ReadData = data;
    Size = size;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_purgeBlock);
#ifdef SKIP_ASM
/**
 * Frees the frame's data block, when it has one, and resets the block and its cursors to empty (size 0).
 */
void cReplayFramePtr::purgeBlock()
{
    void* block = Block;
    if (block != 0) {
        cMemMan_free(block);
    }
    cReplayFramePtr_setBlockInl(this, 0, 0);
}
#endif


//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_readRewind__FP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Rewinds the frame pointer's read position (+0xC) to the start of its block (+0x4).
 */
void cReplayFramePtr::readRewind()
{
    ReadData = Block;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_writeRewind__FPv);
#ifdef SKIP_ASM
/**
 * Rewinds the frame pointer's write position: sets WriteData to Block and Size to 0, so the block is rewritten.
 *
 * cReplay_saveFrame calls it before writing a frame; cReplayFramePtr_readRewind is the read-side counterpart.
 *
 * @return the block start (Block)
 */
char* cReplayFramePtr::writeRewind()
{
    char* block = Block;
    Size = 0;
    WriteData = block;
    return block;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_write);
#ifdef SKIP_ASM
/**
 * Appends @p n bytes to the frame: copies them to WriteData, then advances WriteData and grows Size by @p n.
 *
 * @param src  the bytes to write (On Tour const char* data)
 * @param n  how many (On Tour len)
 */
void cReplayFramePtr::write(const char* src, int n)
{
    PC_HOOK(replay_frame_room, this, n); // PC: a replay frame's block grows rather than overrun (pc/net/race.cpp)
    MEM_copy(WriteData, src, n);
    WriteData += n;
    Size += n;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_read);
#ifdef SKIP_ASM
/**
 * Reads the next @p n bytes of the frame into @p dst and advances ReadData.
 *
 * @param dst  receives the bytes (On Tour char* data)
 * @param n  how many (On Tour len)
 */
void cReplayFramePtr::read(char* dst, int n)
{
    MEM_copy(dst, ReadData, n);
    ReadData += n;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_peekObjNodeType);
#ifdef SKIP_ASM
/**
 * Reads the type of the next object record in the replay frame without consuming it.
 *
 * Reads the 4-byte record header (type, size) through the read virtual (slot 2), then puts ReadData back.
 *
 * @return the record's object node type (On Tour tObjNodeType)
 */
// Peek the next frame header's id without consuming it.
short cReplayFramePtr::peekObjNodeType()
{
    struct {
        short id;
        short size;
    } hdr;
    char* pos = ReadData;
    read((char*)&hdr, 4);
    ReadData = pos;
    return hdr.id;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_loadBlock);
#ifdef SKIP_ASM
extern "C" int HUFF_decode(void* src, int a, char* dst);

/**
 * Loads a saved replay frame block: unpacks the saved bytes into Block and rewinds the read cursor.
 *
 * Reads the 4-byte size at *@p pp and steps over it, unpacks the data that follows into Block (HUFF_decode, which
 * returns the unpacked size), steps *@p pp past the saved size, sets WriteData to Block + the unpacked size and
 * calls cReplayFramePtr_readRewind. The 4-byte tag copied from @p src is not used.
 *
 * @param pp  the read cursor in the saved data (On Tour char** d); advanced past the block
 * @param src  the frame's save record (On Tour tFramePtrSave* ptrsave)
 * @return always 1
 */
int cReplayFramePtr::loadBlock(char** pp, tFramePtrSave* src)
{
    struct {
        int tag;
        int size;
    } hdr;
    MEM_copy(&hdr.tag, src, 4);
    MEM_copy(&hdr.size, *pp, 4);
    *pp += 4;
    int n = HUFF_decode(*pp, 0, Block);
    *pp += hdr.size;
    WriteData = Block + n;
    readRewind();
    return 1;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_readReplayInstance);
#ifdef SKIP_ASM
struct sRefSet_EB48 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C
};

struct sRefWorld_EB48 {
    char pad_0x0[0x8];
    sRefSet_EB48** sets;    // 0x8
};



static inline void* refToPtr_EB48(unsigned int p)
{
    return (void*)(p << 2);
}

static inline void* lookup_EB48(unsigned int id)
{
    sRefSet_EB48* set = ((sRefWorld_EB48*)cWorld_m_pTheWorld->m_pWorldCache)->sets[id & 0xFF];
    if (set == 0) {
        return 0;
    }
    unsigned int p = WC_TAG_LOC(set->refs[id >> 8]);
    if (p == 0) {
        return 0;
    }
    return refToPtr_EB48(p);
}

struct sRefH_EB48 {
    unsigned int id;
    sRefH_EB48() : id(0xFFFFFFFF) {}
};

/**
 * Reads a 4-byte instance id from the frame and returns the instance record it names, or 0.
 *
 * The id is read through the stream's read slot (virtual slot 2). An id of 0xFFFFFFFF gives 0. Otherwise the instance
 * manager is asked first (cInstanceMan_getInstanceRecord on SSXApp->Game->InstanceMan); if it has no record, the world cache of
 * cWorld_m_pTheWorld is used: set (id & 0xFF), entry (id >> 8), whose upper 24 bits are the record address / 4.
 * cReplayFramePtr_writeReplayInstance writes what this reads.
 *
 * @param stream  the frame pointer to read from
 * @return the instance record, or 0 for no id or an unknown one
 */
extern "C" void* cReplayFramePtr_readReplayInstance(cBxReplayFrame* stream)
{
    void* instRecord = 0;
    sRefH_EB48 savedId;
    stream->read((char*)&savedId, 4);
    if (~savedId.id != 0) {
        instRecord = SSXApp->Game->InstanceMan->getInstanceRecord(savedId.id);
        if (instRecord == 0) {
            void* cachedRecord = lookup_EB48(savedId.id);
            instRecord = cachedRecord;
        }
    }
    return instRecord;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_readReplayInstance1);
#ifdef SKIP_ASM
struct sRefSet_EC08 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C
};

struct sRefWorld_EC08 {
    char pad_0x0[0x8];
    sRefSet_EC08** sets;    // 0x8
};

// asm-label view: cReplayFramePtr_readReplayInstance declares cWorld_m_pTheWorld with its own struct type in this unit

struct sRec_EC08 {
    unsigned int id;
    unsigned short type;
    sRec_EC08() : id(0xFFFFFFFF) {}
};

struct sNode_EC08 {
    char pad_0x0[0x8];
    unsigned int flags;     // 0x8
    void* owner;            // 0xC
};

static inline void* refToPtr_EC08(unsigned int p)
{
    return (void*)(p << 2);
}

static inline void* lookup_EC08(unsigned int id)
{
    sRefSet_EC08* set = ((sRefWorld_EC08*)cWorld_m_pTheWorld->m_pWorldCache)->sets[id & 0xFF];
    if (set == 0) {
        return 0;
    }
    unsigned int p = WC_TAG_LOC(set->refs[id >> 8]);
    if (p == 0) {
        return 0;
    }
    return refToPtr_EC08(p);
}

/**
 * Reads an 8-byte instance reference (id, type) from the frame, binds the record it names to @p owner and returns it.
 *
 * The id and a 16-bit type are read through the stream's read slot (virtual slot 2). An id of 0xFFFFFFFF gives 0;
 * otherwise the record comes from the world cache of cWorld_m_pTheWorld (set id & 0xFF, entry id >> 8, upper 24 bits =
 * address / 4), with no null check. The record's word at +0xC is set to @p owner and the low 16 bits of its flags
 * (+0x8) are replaced by the saved type, keeping bits 8 and 9. cReplayFramePtr_writeReplayInstance1 writes what this reads.
 *
 * @param stream  the frame pointer to read from
 * @param owner  the node that becomes the record's owner (stored at +0xC)
 * @return the instance record, or 0 for no id
 */
extern "C" void* cReplayFramePtr_readReplayInstance1(cBxReplayFrame* stream, void* owner)
{
    sNode_EC08* instRecord = 0;
    sRec_EC08 rec;
    stream->read((char*)&rec, 8);
    if (~rec.id != 0) {
        void* cachedRecord = lookup_EC08(rec.id);
        instRecord = (sNode_EC08*)cachedRecord;
        instRecord->owner = owner;
        instRecord->flags = (instRecord->flags & 0xFFFF0300) | (rec.type & 0xFCFF);
    }
    return instRecord;
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_writeReplayInstance);
#ifdef SKIP_ASM
/**
 * Writes the 4-byte id of instance record @p obj (its word at +0x78) to the frame, or 0xFFFFFFFF when @p obj is null.
 *
 * The id goes through the stream's write slot (virtual slot 1); cReplayFramePtr_readReplayInstance reads it back.
 *
 * @param obj  the instance record, or null
 */
void cReplayFramePtr::writeReplayInstance(const tInstanceRecord* obj)
{
    unsigned int id = 0xFFFFFFFF;
    if (((void*)obj) != 0) {
        id = obj->m_RID;
    }
    write((const char*)&id, 4);
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_writeReplayInstance1);
#ifdef SKIP_ASM
/**
 * Writes an 8-byte reference to the instance record of node @p obj (its pointer at +0x18) to the frame.
 *
 * The record holds the instance's id (+0x78) and the 16-bit type from its flags (+0x8); with no instance it is id
 * 0xFFFFFFFF and type 0. It goes through the stream's write slot (virtual slot 1); cReplayFramePtr_readReplayInstance1 reads it back. @p obj
 * itself must not be null.
 *
 * @param obj  the node whose instance is written
 */
void cReplayFramePtr::writeReplayInstance(cInstanceNode* obj)
{
    struct {
        unsigned int id;
        unsigned short type;
    } rec;
    rec.id = 0xFFFFFFFF;
    tInstanceRecord* inst = (tInstanceRecord*)(obj->Instance);
    if (((void*)inst) != 0) {
        rec.id = inst->m_RID;
        rec.type = *(unsigned short*)&inst->m_iFlags;
    } else {
        rec.type = 0;
    }
    write((const char*)&rec, 8);
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_putFrameBlock__FPv);
#ifdef SKIP_ASM
/**
 * Hands a frame's data block back to storage: a no-op on the PS2.
 *
 * An empty stub, as in On Tour. cReplayFrame_loadFrame (cReplayFrame_loadFrame) calls it with (frame, 1) after
 * cReplayFramePtr_loadBlock; the wait flag in $a1 is ignored.
 */
void cReplayFramePtr::putFrameBlock()
{
}
#endif

//100%
INCLUDE_ASM("replay/frameptr", cReplayFramePtr_getFrameBlock__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing and returns nothing, despite the name: the body is empty.
 */
void cReplayFramePtr::getFrameBlock()
{
}
#endif
