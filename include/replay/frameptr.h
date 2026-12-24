#ifndef REPLAY_FRAMEPTR_H
#define REPLAY_FRAMEPTR_H
#pragma interface

// cReplayFramePtr: a replay data block with a write cursor and a read cursor: the stream every replayable object
// writes itself to and reads itself back from (writeToReplayFrame / readFromReplayFrame in On Tour). Derived from
// the interface cBxReplayFrame (vptr only; On Tour size 4), whose virtuals it implements: vtable cReplayFramePtr_vtbl, slots
// 1..7 = write (cReplayFramePtr_write), read (cReplayFramePtr_read), readReplayInstance() (cReplayFramePtr_readReplayInstance),
// readReplayInstance(cInstanceNode*) (cReplayFramePtr_readReplayInstance1), writeReplayInstance(const tInstanceRecord*) (cReplayFramePtr_writeReplayInstance),
// writeReplayInstance(cInstanceNode*) (cReplayFramePtr_writeReplayInstance1), destructor (cReplayFramePtr__cReplayFramePtr); the order is On Tour
// cBxReplayFrame's. cReplayFrame (replay/frame.h, vtable cReplayFrame_vtbl, ctor cReplayFrame_cReplayFrame) derives from it;
// cPlaybackMan embeds one at +0x14 (its destructor _$_12cPlaybackMan stores cReplayFramePtr_vtbl there).
// Size 0x14 [R]: the constructor cReplayFramePtr_cReplayFramePtr stores the vptr and zeroes 0x4..0x10, and cReplayFrame's first own
// member (Next) is at 0x14 (On Tour cReplayFrame, same offsets as here). Same size, order and offsets as On Tour's
// class cReplayFramePtr.
// EA's header is ../source/replay/frameptr.h: the July 2003 preview files the inline asserts "Block && ReadData" and
// "Block && pos.Data" under it. Retail code: cReplayFramePtr_cReplayFramePtr (last function of unit replay/frameptr),
// unit
// replay/frameptr 0x0026E908-0x0026ED98, and the out-of-line inline copies in unit replay/all_in_one_replay
// 0x002721D0-0x00272248.
//
// A real class over cBxReplayFrame: every field at its retail offset. The destructor is inline (retail inlines it
// into cReplayFrame's and cPlaybackMan's); cReplayFramePtr__cReplayFramePtr is its out-of-line copy (C). Tags:
//   [R] the constructor cReplayFramePtr_cReplayFramePtr and the destructor cReplayFramePtr__cReplayFramePtr;
//   [P] the preview's inline accessors cReplayFramePtr::getBlock (lw 0x4), GetSize / getBlockSaveSize (lw 0x10)
//       (tools/layout_xlate.py; retail keeps identical out-of-line copies at the same offsets) and the asserts above;
//   [U] how retail code uses the field (asm of the methods listed in methods.txt);
//   [O] SSX On Tour's DWARF (class cReplayFramePtr, struct tFramePos): member names, types and order.

#include "layout.h"
#include "vtable.h"

// A saved block's header word (On Tour struct tFramePtrSave, 0x4). [O] On Tour's cReplayFramePtr::loadBlock(char** d,
// const tFramePtrSave* ptrsave); [U] cReplayFramePtr_loadBlock copies its 4 bytes (unused); cReplay_writeFrames
// writes 0x11111111 into it (tReplayFrameSave::Data, header word 9).
struct tFramePtrSave {
    int Type;               // 0x0 [O]; [U] cReplay_writeFrames stores 0x11111111; loadBlock copies it
};

CHECK_OFFSET(tFramePtrSave, Type, 0x0);
CHECK_SIZE(tFramePtrSave, 0x4);

#include "replay/bxreplayframe.h" /* cBxReplayFrame: the stream interface cReplayFramePtr implements */

// A saved read position (On Tour tFramePos, 0x4); getReadPos/setReadPos copy it to/from ReadData.
struct tFramePos {
    char* Data;             // 0x0 [O]; [P] preview assert "Block && pos.Data" (replay/frameptr.h); [U]
                            //     cReplayFramePtr_getReadPos stores ReadData here, cReplayFramePtr_setReadPos loads ReadData from it
};

struct cReplayFramePtr : public cBxReplayFrame {
    // cBxReplayFrame (replay/bxreplayframe.h, 0x4): the vptr at 0x00: [R] ctor cReplayFramePtr_cReplayFramePtr and dtor
    //   cReplayFramePtr__cReplayFramePtr store cReplayFramePtr_vtbl (cReplayFrame's ctor then stores cReplayFrame_vtbl);
    //   [U] peekObjNodeType and the readReplayInstance / writeReplayInstance bodies call slots 1/2 (write/read) through it
    cReplayFramePtr() __asm__("cReplayFramePtr_cReplayFramePtr__FPv");
    virtual ~cReplayFramePtr() {}   // slot 7 [R] cReplayFramePtr_vtbl: cReplayFramePtr__cReplayFramePtr
    // --- cReplayFramePtr
    char* Block;            // 0x04 [O]; [P] getBlock (cReplayFramePtr_getBlock) lw 0x4; assert "Block && ReadData"; [R] ctor 0;
                            //      [U] initBlock stores the new "Frame Block" (operator new), setBlock stores data,
                            //      purgeBlock frees it; readRewind / writeRewind reset the cursors to it
    char* WriteData;        // 0x08 [O]; [R] ctor 0; [U] write (cReplayFramePtr_write) copies to it and advances it;
                            //      setBlock = data + size; loadBlock = Block + unpacked size; writeRewind = Block
    char* ReadData;         // 0x0C [O]; [P] assert "Block && ReadData"; [R] ctor 0; [U] read (cReplayFramePtr_read) copies
                            //      from it and advances it; peekObjNodeType restores it; readRewind = Block
    int Size;               // 0x10 [O]; [P] GetSize / getBlockSaveSize (cReplayFramePtr_getBlockSaveSize / cReplayFramePtr_GetSize) lw 0x10; [R]
                            //      ctor 0; [U] write adds len; setBlock stores size; writeRewind / purgeBlock 0

    // Methods bound to their retail symbols by asm labels.
    void initBlock(int size) __asm__("cReplayFramePtr_initBlock");
    void setBlock(char* data, int size) __asm__("cReplayFramePtr_setBlock");
    void purgeBlock() __asm__("cReplayFramePtr_purgeBlock");
    void readRewind() __asm__("cReplayFramePtr_readRewind__FP15cReplayFramePtr");
    char* writeRewind() __asm__("cReplayFramePtr_writeRewind__FPv");
    short peekObjNodeType() __asm__("cReplayFramePtr_peekObjNodeType");
    int loadBlock(char** pp, tFramePtrSave* src) __asm__("cReplayFramePtr_loadBlock");
    void clearBlock() __asm__("cReplayFramePtr_clearBlock");
    char* getBlock() __asm__("cReplayFramePtr_getBlock");
    void getReadPos(tFramePos& outPos) __asm__("cReplayFramePtr_getReadPos");
    void setReadPos(const tFramePos& readPos) __asm__("cReplayFramePtr_setReadPos");
    int getBlockSaveSize() __asm__("cReplayFramePtr_getBlockSaveSize");
    int GetSize() __asm__("cReplayFramePtr_GetSize");
    void putFrameBlock() __asm__("cReplayFramePtr_putFrameBlock__FPv");
    virtual void read(char* dst, int n) __asm__("cReplayFramePtr_read");
    void setBlockPointer(char* block) __asm__("cReplayFramePtr_setBlockPointer");
    virtual void write(const char* src, int n) __asm__("cReplayFramePtr_write");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual tInstanceRecord* readReplayInstance() __asm__("cReplayFramePtr_readReplayInstance");
    virtual tInstanceRecord* readReplayInstance(cInstanceNode* node) __asm__("cReplayFramePtr_readReplayInstance1");
    virtual void writeReplayInstance(const tInstanceRecord* pInst) __asm__("cReplayFramePtr_writeReplayInstance");
    virtual void writeReplayInstance(cInstanceNode* node) __asm__("cReplayFramePtr_writeReplayInstance1");
    static void getFrameBlock() __asm__("cReplayFramePtr_getFrameBlock__Fv");
};


CHECK_OFFSET(tFramePos, Data, 0x0);
CHECK_SIZE(tFramePos, 0x4);

CHECK_OFFSET(cReplayFramePtr, Block, 0x04);
CHECK_OFFSET(cReplayFramePtr, WriteData, 0x08);
CHECK_OFFSET(cReplayFramePtr, ReadData, 0x0C);
CHECK_OFFSET(cReplayFramePtr, Size, 0x10);
CHECK_SIZE(cReplayFramePtr, 0x14);

RETAIL_VTABLE_ALIAS("_vt$15cReplayFramePtr", "cReplayFramePtr_vtbl")

extern void* cReplayFramePtr_vtbl[];

#endif /* REPLAY_FRAMEPTR_H */
