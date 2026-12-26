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
cCircularBuffer::cCircularBuffer()
{
    Reset();
}
#endif

//100%
INCLUDE_ASM("scripter/circularbuffer", IsFull__15cCircularBuffer);
#ifdef SKIP_ASM
bool cCircularBuffer::IsFull()
{
    return mIsFull;
}
#endif

//100%
INCLUDE_ASM("scripter/circularbuffer", IncBufferIndex__15cCircularBufferi);
#ifdef SKIP_ASM
int cCircularBuffer::IncBufferIndex(int index)
{
    if (index == kNumEntries - 1) {
        return 0;
    }
    return index + 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/circularbuffer", AddToTail__15cCircularBufferR13tNISListEntry);
#ifdef SKIP_ASM
bool cCircularBuffer::AddToTail(tNISListEntry& data)
{
    if (IsFull()) return false;
    mBuffer[mTailIndex] = data;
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
int cCircularBuffer::GetNumEntries()
{
    int n;
    if (IsFull()) {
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
INCLUDE_ASM("scripter/circularbuffer", __vc__15cCircularBufferi);
#ifdef SKIP_ASM
tNISListEntry& cCircularBuffer::operator[](int index)
{
    return mBuffer[(mHeadIndex + index) % kNumEntries];
}
#endif

//100%
INCLUDE_ASM("scripter/circularbuffer", IsEmpty__15cCircularBuffer);
#ifdef SKIP_ASM
bool cCircularBuffer::IsEmpty()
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
bool cCircularBuffer::RemoveFromHead(tNISListEntry* pData)
{
    if (IsEmpty()) {
        return false;
    }
    mIsFull = 0;
    if (pData != 0) {
        *pData = mBuffer[mHeadIndex];
    }
    mHeadIndex = IncBufferIndex(mHeadIndex);
    return true;
}
#endif
