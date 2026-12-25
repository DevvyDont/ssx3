#include "common.h"
#include "scripter/nislist.h"
#include "sound/ssxaudio.h"
#include "scripter/videngine.h"
#include "scripter/circularbuffer.h"
#include "visualfx/cutscenetransitionman.h"
#include "main/ssxapp.h"

//100%
INCLUDE_ASM("scripter/circularbuffer", Reset__15cCircularBuffer);
#ifdef SKIP_ASM
/**
 * Empties a circular buffer of NIS list entries: head (+0x8C, On Tour mHeadIndex), tail (+0x90, mTailIndex) and full
 * flag (+0x94, mIsFull) become 0.
 */
void cCircularBuffer::Reset()
{
    mHeadIndex = 0;
    mTailIndex = 0;
    mIsFull = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/circularbuffer", __15cCircularBuffer);
#ifdef SKIP_ASM
/**
 * Constructs a circular buffer of NIS list entries: resets it (cCircularBuffer::Reset).
 */
cCircularBuffer::cCircularBuffer()
{
    Reset();
}
#endif

//100%
INCLUDE_ASM("scripter/circularbuffer", IsFull__15cCircularBuffer);
#ifdef SKIP_ASM
/**
 * Returns whether a circular buffer of NIS list entries is full: its full flag (+0x94, On Tour mIsFull).
 *
 * @return the flag
 */
int cCircularBuffer::IsFull()
{
    return mIsFull;
}
#endif

//100%
INCLUDE_ASM("scripter/circularbuffer", IncBufferIndex__15cCircularBufferi);
#ifdef SKIP_ASM
/**
 * Returns the buffer index after @p index in a kNumEntries-entry circular buffer: @p index + 1, wrapping
 * kNumEntries - 1 to 0.
 *
 * @param index  the index (0 to kNumEntries - 1)
 * @return the next index
 */
int cCircularBuffer::IncBufferIndex(int index)
{
    if (index == kNumEntries - 1) {
        return 0;
    }
    return index + 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/circularbuffer", AddToTail__15cCircularBufferP13tNISListEntry);
#ifdef SKIP_ASM
/**
 * Appends a NIS list entry to a circular buffer: copies the 0x1C-byte @p cmd to the tail slot (+0x90), advances the
 * tail (cCircularBuffer::IncBufferIndex) and sets the full flag (+0x94) when the tail reaches the head (+0x8C).
 *
 * @param cmd  the entry to copy
 * @return true, or false when the buffer was full
 */
bool cCircularBuffer::AddToTail(tNISListEntry* cmd)
{
    if (IsFull() != 0) return false;
    ((tNISListEntry*)this)[mTailIndex] = *cmd;
    mTailIndex = IncBufferIndex(mTailIndex);
    if (mTailIndex == mHeadIndex) {
        mIsFull = 1;
    }
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/circularbuffer", GetNumEntries__15cCircularBuffer);
#ifdef SKIP_ASM
/**
 * Returns the number of entries in a circular buffer of NIS list entries: kNumEntries when full, else tail (+0x90)
 * minus head (+0x8C), modulo kNumEntries.
 *
 * @return the entry count (0 to kNumEntries)
 */
int cCircularBuffer::GetNumEntries()
{
    int n;
    if (IsFull() != 0) {
        return kNumEntries;
    }
    n = mTailIndex - mHeadIndex;
    if (n < 0) {
        n += kNumEntries;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("scripter/circularbuffer", operatorIndex__15cCircularBufferi);
#ifdef SKIP_ASM
/**
 * Returns entry @p index of a circular buffer, counted from the head: slot (head + @p index) mod 5 (0x1C bytes each).
 * The index is not range-checked against the entry count.
 *
 * @param index  the position from the head
 * @return the entry
 */
void* cCircularBuffer::operatorIndex(int index)
{
    return (char*)this + ((mHeadIndex + index) % 5) * 0x1c;
}
#endif

//100%
INCLUDE_ASM("scripter/circularbuffer", IsEmpty__15cCircularBuffer);
#ifdef SKIP_ASM
/**
 * Returns whether a circular buffer of NIS list entries is empty: head (+0x8C) equals tail (+0x90) and the full flag
 * (+0x94) is clear.
 *
 * @return 1 when empty, else 0
 */
int cCircularBuffer::IsEmpty()
{
    int isEmpty = 0;
    if (mTailIndex == mHeadIndex) {
        isEmpty = mIsFull == 0;
    }
    return isEmpty;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/circularbuffer", RemoveFromHead__15cCircularBufferP13tNISListEntry);
#ifdef SKIP_ASM
/**
 * Removes the head entry of a circular buffer of NIS list entries: clears the full flag (+0x94), copies the entry to
 * @p pData when given, and advances the head (+0x8C, cCircularBuffer::IncBufferIndex).
 *
 * @param pData  receives the 0x1C-byte entry, or 0
 * @return true, or false when the buffer was empty
 */
bool cCircularBuffer::RemoveFromHead(tNISListEntry* pData)
{
    if (IsEmpty() != 0) {
        return false;
    }
    mIsFull = 0;
    if (pData != 0) {
        *pData = ((tNISListEntry*)this)[mHeadIndex];
    }
    mHeadIndex = IncBufferIndex(mHeadIndex);
    return true;
}
#endif
