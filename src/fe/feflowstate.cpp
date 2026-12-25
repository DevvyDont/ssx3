#include "common.h"
#include "fe/feflowstate.h"
#include "bx/memory.h"
#include "libc.h"

//100%
INCLUDE_ASM("fe/feflowstate", setNumStates__12cFEFlowStatei);
#ifdef SKIP_ASM
extern "C" void purge__12cFEFlowState(cFEFlowState* self);
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Sets the number of flow states and allocates a zeroed byte per state ("FEFlowState"), freeing the old
 * array.
 *
 * @param NumStates  number of states
 */
void cFEFlowState::setNumStates(int NumStates)
{
    signed char n = NumStates;
    purge();
    *(signed char*)this = n;
    void* states = operator_new(n, "FEFlowState", 0x100, 0);
    mpValues = (char*)states;
    memset(states, 0, n);
}
#endif

//100%
INCLUDE_ASM("fe/feflowstate", purge__12cFEFlowState);
#ifdef SKIP_ASM
/**
 * Frees the flow state's value array (+0x4, cMemMan_free) when there is one and sets the state count (+0x0) to 0.
 *
 * cFEFlowState::setNumStates calls it before allocating a new array; cRealFE::loseFocus calls it on the front-end flow
 * state gFlowState.
 */
void cFEFlowState::purge()
{
    void* buffer = mpValues;
    if (buffer != 0) {
        cMemMan_free(buffer);
        mpValues = 0;
    }
    *(char*)this = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feflowstate", getValue__12cFEFlowStatec);
#ifdef SKIP_ASM
/**
 * Returns the flow state's saved value for one state: the signed byte at index @p index of the array at +0x4.
 *
 * There is no range check.
 *
 * @param index  state index (used as a signed char)
 * @return the stored value
 */
signed char cFEFlowState::getValue(char index)
{
    return *(signed char*)((int)mpValues + (signed char)index);
}
#endif

//100%
INCLUDE_ASM("fe/feflowstate", setValue__12cFEFlowStatecc);
#ifdef SKIP_ASM
/**
 * Stores the flow state's value for one state: writes @p value as a byte at index @p index of the array at +0x4.
 *
 * There is no range check.
 *
 * @param index  state index (used as a signed char)
 * @param value  value to store (its low byte)
 */
void cFEFlowState::setValue(char index, char value)
{
    *(char*)((int)mpValues + (signed char)index) = value;
}
#endif

