#include "vtable.h"
#include "common.h"
#include "luno/lunotable.h"
#include "luno/lunofunc.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "luno/lunovm.h"

#ifdef SKIP_ASM
#include "luno/lunotable_shared.h"
#endif



//100%
INCLUDE_ASM("luno/all_in_one_luno", func_00225DE8);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(luno)

/**
 * Constructs or destroys the unit's static objects: 56 colours and the Luno nil value luno_gLunoNil.
 *
 * Only for @p priority DEFAULT_INIT_PRIORITY (65535). With @p initialize set it builds the colour table
 * cfm_sav_* (four floats each, the table other units build too) and sets luno_gLunoNil to nil (type 0,
 * word 0); otherwise it destroys luno_gLunoNil (cLunoVar's destructor). func_002267F0 and func_00226810
 * call it as the unit's constructor and destructor (g++ __static_initialization_and_destruction_0).
 *
 * @param initialize  non-zero to construct, 0 to destroy
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_00225DE8(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY) {
        if (initialize != 0) {
            CFM_SAV_CONSTRUCT(luno);
            luno_gLunoNil.Type = 0;
            luno_gLunoNil.Data.Int = 0;
        } else {
            luno_gLunoNil.~cLunoVar();
        }
    }
}
#endif

//100%
INCLUDE_ASM("luno/all_in_one_luno", init__Q24luno9cLunoFuncPCci);
#ifdef SKIP_ASM
/**
 * Sets a Luno function value's code chunk and function index.
 *
 * @param data     the code chunk
 * @param funcNum  the function's index in it
 */
void luno_cLunoFunc::init(const char* data, int funcNum)
{
    Chunk = data;
    FuncNum = funcNum;
}
#endif

//100%
INCLUDE_ASM("luno/all_in_one_luno", castInt__CQ24luno8cLunoVar);
#ifdef SKIP_ASM
/**
 * Returns a Luno value's data as an int reference: the value's own address, since the data is its first word.
 *
 * @return this variable
 */
void* luno_cLunoVar::castInt()
{
    return this;
}
#endif

//100%
INCLUDE_ASM("luno/all_in_one_luno", castFloat__CQ24luno8cLunoVar);
#ifdef SKIP_ASM
/**
 * Returns a Luno value's data as a float reference: the value's own address.
 *
 * @return this variable
 */
void* luno_cLunoVar::castFloat()
{
    return this;
}
#endif

//100%
INCLUDE_ASM("luno/all_in_one_luno", castIndex__CQ24luno8cLunoVar);
#ifdef SKIP_ASM
/**
 * Returns a Luno value's data as an index reference: the value's own address.
 *
 * @return this variable
 */
void* luno_cLunoVar::castIndex()
{
    return this;
}
#endif


//100%
INCLUDE_ASM("luno/all_in_one_luno", __pl__CQ24luno8cLunoVarRCQ24luno8cLunoVar);
#ifdef SKIP_ASM
// The sum operator+ returns: a value of the given type set through its cast accessor, or a copy (nil). Returning one
// constructs it in the caller's result.
struct tLunoSum : luno_cLunoVar {
    tLunoSum(int type, float value)
    {
        Type = type;
        *(float*)castFloat() = value;
    }
    tLunoSum(int type, int value)
    {
        Type = type;
        *(int*)castInt() = value;
    }
    tLunoSum(int type, unsigned int index)
    {
        Type = type;
        *(int*)castIndex() = index;
    }
    tLunoSum(const luno_cLunoVar& value)
    {
        luno_cLunoVar::operator=(value);
    }
};

/**
 * Adds two Luno values (cLunoVar operator+), returning the sum by value.
 *
 * Same types: floats and ints add, index values (type 3) add as ints; any other same-type pair gives nil. A float plus
 * an int gives a float; an int plus a float gives an int (the float truncated). Mixed types otherwise give nil
 * (luno_gLunoNil). Used by cLunoVM::execute.
 *
 * @param lhs  the left operand (this)
 * @param rhs  the right operand
 * @return the sum
 */
extern "C" tLunoSum lunoVarAdd(const luno_cLunoVar& lhs, const luno_cLunoVar& rhs)
    __asm__("__pl__CQ24luno8cLunoVarRCQ24luno8cLunoVar");
extern "C" tLunoSum lunoVarAdd(const luno_cLunoVar& lhs, const luno_cLunoVar& rhs)
{
    if (rhs.Type == lhs.Type) {
        if (lhs.Type == eLunoVar_Float) {
            return tLunoSum(lhs.Type, lhs.Data.Float + rhs.Data.Float);
        } else if (lhs.Type == eLunoVar_Int) {
            return tLunoSum(lhs.Type, lhs.Data.Int + rhs.Data.Int);
        } else if (lhs.Type == eLunoVar_Index) {
            return tLunoSum(lhs.Type, (unsigned int)(lhs.Data.Int + rhs.Data.Int));
        } else {
            return tLunoSum(luno_gLunoNil);
        }
    } else if (lhs.Type == eLunoVar_Float && rhs.Type == eLunoVar_Int) {
        return tLunoSum(lhs.Type, lhs.Data.Float + (float)rhs.Data.Int);
    } else if (lhs.Type == eLunoVar_Int && rhs.Type == eLunoVar_Float) {
        return tLunoSum(lhs.Type, lhs.Data.Int + (int)rhs.Data.Float);
    } else {
        return tLunoSum(luno_gLunoNil);
    }
}
#endif

//100%
INCLUDE_ASM("luno/all_in_one_luno", _$_Q24luno15cLunoTableEntry);
#ifdef SKIP_ASM
/**
 * Destroys a Luno table entry: its chained successor, its value and its key.
 *
 * Deletes the next entry in the chain (its virtual destructor, so a whole chain is freed recursively); the value and
 * the key are then destroyed as members (cLunoVar's destructor). Slot 1 of luno_cLunoTableEntry_vtbl.
 */
luno::cLunoTableEntry::~cLunoTableEntry()
{
    delete Next;
}
#endif


//99.38%
INCLUDE_ASM("luno/all_in_one_luno", func_002267F0__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static constructor: func_00225DE8(1, 0xFFFF).
 */
void func_002267F0(void* self)
{
    func_00225DE8(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("luno/all_in_one_luno", func_00226810__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static destructor: func_00225DE8(0, 0xFFFF), which destroys luno_gLunoNil.
 */
void func_00226810(void* self)
{
    func_00225DE8(0, 0xffff);
}
#endif
