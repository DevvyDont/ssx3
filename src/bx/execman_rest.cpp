#include "common.h"
#include "bx/execman.h"
#include "input/input.h"
#include "input/inputmap.h"
#include "bx/appman.h"
#include "input/inputpad.h"

//100%
INCLUDE_ASM("bx/execman_rest", memlog2);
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
INCLUDE_ASM("bx/execman_rest", cInput_getValue);
#ifdef SKIP_ASM
/**
 * Reads the analogue value of one input state from the input's map and pad.
 *
 * Calls cInputMap_getValue(Map, Pad, state).
 *
 * @param state  input state id (On Tour eInputStates), the index of the compiled map statement to evaluate
 * @return the state's value
 */
float cInput::getValue(int state)
{
    return Map->getValue(Pad, state);
}
#endif

extern "C" void* cInputMap_getState(cInputMap* map, cInputPad* pad, int state);

//100%
INCLUDE_ASM("bx/execman_rest", cInput_getValue1);
#ifdef SKIP_ASM
/**
 * Reads an input state's analogue value with a button modifier and eight config values, through the input's map and
 * pad: cInputMap::getValue1(Pad, @p state, @p modifier, the configs). Nothing in the C calls it.
 *
 * @param state  the input state id
 * @param modifier  the button modifier
 * @param config0  config value 1 (On Tour c0)
 * @param config1  config value 2
 * @param config2  config value 3
 * @param config3  config value 4
 * @param config4  config value 5
 * @param config5  config value 6
 * @param config6  config value 7
 * @param config7  config value 8 (On Tour c7)
 * @return the statement's value
 */
float cInput::getValue1(int state, int modifier, float config0, float config1, float config2, float config3,
                        float config4, float config5, float config6, float config7)
{
    return Map->getValue1(Pad, state, modifier, config0, config1, config2, config3, config4, config5, config6, config7);
}
#endif

//100%
INCLUDE_ASM("bx/execman_rest", cInput_getState__FPvi);
#ifdef SKIP_ASM
/**
 * Tells whether one input state is active, using the input's map and pad.
 *
 * Calls cInputMap_getState(Map, Pad, state), which is true when the state's value is nonzero.
 *
 * @param state  input state id (On Tour eInputStates)
 * @return nonzero when the state is active (On Tour returns bool)
 */
void* cInput::getState(int state)
{
    cInput* input = (cInput*)this;
    return cInputMap_getState(input->Map, input->Pad, state);
}
#endif


//100%
INCLUDE_ASM("bx/execman_rest", cInput_getState1);
#ifdef SKIP_ASM
/**
 * Tells whether an input state is active with a button modifier and eight config values, through the input's map and
 * pad: cInputMap::getState1(Pad, @p state, @p modifier, the configs). Nothing in the C calls it.
 *
 * @param state  the input state id
 * @param modifier  the button modifier
 * @param config0  config value 1 (On Tour c0)
 * @param config1  config value 2
 * @param config2  config value 3
 * @param config3  config value 4
 * @param config4  config value 5
 * @param config5  config value 6
 * @param config6  config value 7
 * @param config7  config value 8 (On Tour c7)
 * @return true when the state is active
 */
bool cInput::getState1(int state, int modifier, float config0, float config1, float config2, float config3,
                       float config4, float config5, float config6, float config7)
{
    return Map->getState1(Pad, state, modifier, config0, config1, config2, config3, config4, config5, config6, config7);
}
#endif
