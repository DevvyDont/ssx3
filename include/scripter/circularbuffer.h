#ifndef SCRIPTER_CIRCULARBUFFER_H
#define SCRIPTER_CIRCULARBUFFER_H

#include "layout.h"

// One script or video of a tNISList.
struct tNISListEntry {
    int category;                   // 0x00 eSSXScriptCategory, or eNISVideoCategory (29 and up)
    int scriptIndex;                // 0x04 in the master table, or -1 to choose one of the category when it is due
    int controlBits;                // 0x08 eNISControlBits
    int scriptHandle;               // 0x0C the script's request, or 0 for a video that is loaded; -1 before that
    int aiCharIndexMain;            // 0x10 the riders in it (indexes into cAI::Riders, -1 none)
    int aiCharIndexSupport0;        // 0x14
    int aiCharIndexSupport1;        // 0x18
};

CHECK_OFFSET(tNISListEntry, category, 0x00);
CHECK_OFFSET(tNISListEntry, scriptIndex, 0x04);
CHECK_OFFSET(tNISListEntry, controlBits, 0x08);
CHECK_OFFSET(tNISListEntry, scriptHandle, 0x0C);
CHECK_OFFSET(tNISListEntry, aiCharIndexMain, 0x10);
CHECK_OFFSET(tNISListEntry, aiCharIndexSupport0, 0x14);
CHECK_OFFSET(tNISListEntry, aiCharIndexSupport1, 0x18);
CHECK_SIZE(tNISListEntry, 0x1C);

// A queue of up to five entries in a ring (EA's is a template, cCircularBuffer<5, tNISListEntry>).
struct cCircularBuffer {
    enum { kNumEntries = 5 };

    tNISListEntry mBuffer[kNumEntries]; // 0x000
    int mHeadIndex;                     // 0x08C
    int mTailIndex;                     // 0x090 where the next one goes
    bool32 mIsFull;                     // 0x094 head and tail are equal in a full buffer too

    cCircularBuffer();
    void Reset();
    bool IsFull();
    bool IsEmpty();
    bool AddToTail(tNISListEntry& data);
    bool RemoveFromHead(tNISListEntry* pData);          // pData may be 0
    int GetNumEntries();
    tNISListEntry& operator[](int index);               // counted from the head
    int IncBufferIndex(int index);
};

CHECK_OFFSET(cCircularBuffer, mBuffer, 0x000);
CHECK_OFFSET(cCircularBuffer, mHeadIndex, 0x08C);
CHECK_OFFSET(cCircularBuffer, mTailIndex, 0x090);
CHECK_OFFSET(cCircularBuffer, mIsFull, 0x094);
CHECK_SIZE(cCircularBuffer, 0x98);

#endif
