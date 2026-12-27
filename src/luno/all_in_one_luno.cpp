#ifdef SKIP_ASM
#pragma implementation "lunofunc.h"
#pragma implementation "lunovar.h"
#endif
#include "luno/lunovm.h"
#include "common.h"
#include "vtable.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "luno/lunofunc.h"
#include "luno/lunotable.h"
#include "placementnew.h"
#include "util/cfm_sav.h"

#include "lunovar.inl"

//100%
INCLUDE_ASM("luno/all_in_one_luno", func_00225DE8);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(luno)

// g++'s own function for the file's static objects: the colours every file of the game has a copy of, and gLunoNil.
extern "C" void func_00225DE8(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY) {
        if (initialize != 0) {
            CFM_SAV_CONSTRUCT(luno);
            new (&luno::gLunoNil) luno::cLunoVar;
        } else {
            luno::gLunoNil.~cLunoVar();
        }
    }
}
#endif

// The headers' inline functions that something calls before they are defined.
HEADER_INCLUDE_ASM("luno/all_in_one_luno", init__Q24luno9cLunoFuncPCci);
HEADER_INCLUDE_ASM("luno/all_in_one_luno", castInt__CQ24luno8cLunoVar);
HEADER_INCLUDE_ASM("luno/all_in_one_luno", castFloat__CQ24luno8cLunoVar);
HEADER_INCLUDE_ASM("luno/all_in_one_luno", castIndex__CQ24luno8cLunoVar);
HEADER_INCLUDE_ASM("luno/all_in_one_luno", __pl__CQ24luno8cLunoVarRCQ24luno8cLunoVar);

//100%
INCLUDE_ASM("luno/all_in_one_luno", _$_Q24luno15cLunoTableEntry);
#ifdef SKIP_ASM
luno::cLunoTableEntry::~cLunoTableEntry()
{
    delete Next;
}
#endif


//99.38%
INCLUDE_ASM("luno/all_in_one_luno", func_002267F0__FPv);
#ifdef SKIP_ASM
// The file's static constructor.
void func_002267F0(void* self)
{
    func_00225DE8(1, DEFAULT_INIT_PRIORITY);
}
#endif

//99.38%
INCLUDE_ASM("luno/all_in_one_luno", func_00226810__FPv);
#ifdef SKIP_ASM
// The file's static destructor.
void func_00226810(void* self)
{
    func_00225DE8(0, DEFAULT_INIT_PRIORITY);
}
#endif
