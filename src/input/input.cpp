#include "common.h"
#include "bx/execman.h"
#include "input/input.h"
#include "input/inputmap.h"
#include "bx/appman.h"
#include "input/inputpad.h"

//100%
INCLUDE_ASM("input/input", memlog2);
#ifdef SKIP_ASM
/**
 * Returns the base-2 logarithm of a number, rounded up.
 *
 * Counts leading zeros by halving the search window (16, 8, 4, 2 bits) and adds one when @p x is not a power of two;
 * the result is ceil(log2(@p x)) for positive @p x.
 *
 * @param x  the value, > 0 (On Tour val)
 * @return ceil(log2(x))
 */
// Branchless ceil(log2(x)): count leading zeros by halving the search
// window (16/8/4/2 bits), then subtract one more if x isn't a power of two.
extern "C" int memlog2(int x)
{
    int n, shift, y;
    n = ((x - 0x10000) >> 31) & 16;
    y = x << n;
    shift = ((y - 0x1000000) >> 31) & 8;
    y <<= shift;
    n += shift;
    shift = ((y - 0x10000000) >> 31) & 4;
    y <<= shift;
    n += shift;
    shift = ((y - 0x40000000) >> 31) & 2;
    y <<= shift;
    n += shift;
    n += 1 + (y >> 31);
    n += -(x & (x - 1)) >> 31;
    return n ^ 31;
}
#endif

//100%
INCLUDE_ASM("input/input", cInput_getValue);
#ifdef SKIP_ASM
/**
 * Reads the analogue value of one input state from the input's map and pad.
 *
 * Calls cInputMap::getValue(Map, Pad, state).
 *
 * @param state  input state id (On Tour eInputStates), the index of the compiled map statement to evaluate
 * @return the state's value
 */
float cInput::getValue(int state)
{
    return Map->getValue(Pad, state);
}
#endif


//100%
INCLUDE_ASM("input/input", getValue1__6cInputi16eButtonModifiersffffffff);
#ifdef SKIP_ASM
float cInput::getValue1(int state, eButtonModifiers modifier, float c0, float c1, float c2, float c3, float c4,
                        float c5, float c6, float c7)
{
    return Map->getValue1(Pad, state, modifier, c0, c1, c2, c3, c4, c5, c6, c7);
}
#endif

//100%
INCLUDE_ASM("input/input", cInput_getState__FPvi);
#ifdef SKIP_ASM
/**
 * Tells whether one input state is active, using the input's map and pad.
 *
 * @param state  input state id (On Tour eInputStates)
 * @return whether the state is active
 */
bool cInput::getState(int state)
{
    return Map->getState(Pad, state);
}
#endif


//100%
INCLUDE_ASM("input/input", getState1__6cInputi16eButtonModifiersffffffff);
#ifdef SKIP_ASM
bool cInput::getState1(int state, eButtonModifiers modifier, float c0, float c1, float c2, float c3, float c4,
                       float c5, float c6, float c7)
{
    return Map->getState1(Pad, state, modifier, c0, c1, c2, c3, c4, c5, c6, c7);
}
#endif
