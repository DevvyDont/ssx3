#include "common.h"
#include "ui/uithing.h"
#include "fe/fememcard.h"
#include "fe/ovstateeventresults.h"
#include "fe/ovstatetrophy.h"
#include "fe/ovstaterewardslist.h"
#include "fe/ovstatehud.h"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "fe/ovtemplatedialog.h"
#include "fe/ovstateheat.h"
#include "fe/ovstateenterlodge.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatetoptimes.h"
#include "fe/ovstatereplay.h"
#include "fe/ovstatebigchallenge.h"
#include "fe/ovstatepause.h"
#include "fe/ovstatetransport.h"
#include "fe/ovstatemap.h"
#include "fe/ovstateprofile.h"
#include "fe/ovstatesavereplay.h"
#include "fe/ovstatesaveoptions.h"
#include "fe/ovstateautosave.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatelodge.h"
#include "fe/festatebuyattrib.h"
#include "fe/festatecareerstats.h"
#include "fe/messagecenter.h"
#include "render/ps2graphicsman.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "luno/lunovar.h"
#include "placementnew.h"
#include "be/beintmission.h"
#include "be/beintplayer.h"
#include "fe/all_in_one_fe.h"
#include "object/flagnode.h"
#include "vtable.h"
#include "luno/lunotable.h"
#include "luno/lunofunc.h"
#include "replay/bxreplayframe.h"
#include "pc_hook.h"
#include "bx/memnew.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }
#endif

//100%
INCLUDE_ASM("luno/lunovm", calcCRC16);
#ifdef SKIP_ASM
extern unsigned short calcCRC16_table[];

/**
 * Computes a CRC-16 over @p n bytes at @p bytes with the 256-entry table calcCRC16_table.
 *
 * calcCRC16_table is the reflected CRC-16/IBM table (0x0000, 0xC0C1, 0xC181, 0x0140, ...; polynomial 0xA001). Byte-wise: crc
 * = calcCRC16_table[(byte ^ crc) & 0xFF] ^ (crc >> 8), starting from 0xFBEA (64490), with no final XOR. No callers.
 *
 * @param bytes  the bytes to checksum
 * @param n  how many bytes
 * @return the CRC
 */
extern "C" unsigned int calcCRC16(const unsigned char *bytes, int n) {
    const unsigned char *end = bytes + n;
    unsigned int crc = 64490;
    while (bytes < end) {
        crc = calcCRC16_table[(*bytes++ ^ crc) & 0xFF] ^ (crc >> 8);
    }
    return crc;
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", func_002224A0);
#ifdef SKIP_ASM
/**
 * Returns 0 and does nothing else.
 *
 * luno_cLunoVM_execute calls it, ignoring the result, when a call opcode (27) finds a nil function register: an empty
 * error hook.
 *
 * @return 0
 */
extern "C" int func_002224A0(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", luno_cLunoVM_cLunoVM);
#ifdef SKIP_ASM
/**
 * Constructs a Luno VM handle: does nothing and returns @p value.
 *
 * lunovm.cpp binds it as cLunoVM's constructor; cWScriptMan_runScript and luno_cLunoVM_execute construct a VM on the stack with
 * it before calling luno_cLunoVM_run / luno_cLunoVM_run1.
 *
 * @param value  the object to construct
 * @return @p value
 */
extern "C" int luno_cLunoVM_cLunoVM(int value) {
    return value;
}
#endif

/**
 * Does nothing (empty body; no callers or references).
 */
extern "C" void func_002224B0(void) {
}

//100%
INCLUDE_ASM("luno/lunovm", luno_cLunoVM_run);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
struct LV_24B8;
extern "C" void luno_cLunoTable__cLunoTable_24B8(LV_24B8*, int) __asm__("_$_Q24luno10cLunoTable");
extern "C" void luno_cLunoTable_operatorE_24B8(LV_24B8*, const LV_24B8*) __asm__("luno_cLunoTable_operatorE");
extern "C" void luno_cLunoVM_execute_24B8(LV_24B8**, char**, int) __asm__("luno_cLunoVM_execute");

struct LVPair_24B8 { int a, b; };
struct LV_24B8 {
    union { int i; LVPair_24B8 pair; } u;
    int type;
    LV_24B8() { type = eLunoVar_Nil; u.i = 0; }
    ~LV_24B8() {}
    void Release() { if (type == eLunoVar_Table) luno_cLunoTable__cLunoTable_24B8(this, 2); }
    void Clear() { type = eLunoVar_Nil; u.i = 0; }
    void SetTable(const LV_24B8* src) {
        Release();
        Clear();
        luno_cLunoTable_operatorE_24B8(this, src);
        type = eLunoVar_Table;
    }
    void Assign(const LV_24B8* src) {
        Release();
        Clear();
        if (src->type == eLunoVar_Table) {
            luno_cLunoTable_operatorE_24B8(this, src);
        } else if (src->type == eLunoVar_Func) {
            u.pair = src->u.pair;
        } else {
            u.i = src->u.i;
        }
        type = src->type;
    }
};

extern LV_24B8 luno_gLunoNil_2 __asm__("luno_gLunoNil");

/**
 * Runs a Luno function with a global table and no argument: allocates the register file, puts the table in register 0
 * and nil in register 1, then executes.
 *
 * Reads the register count from the function's chunk (at chunk + chunk[1] + 8), allocates that many 8-byte values with
 * operator new[] ("LunoVMRegister"), stores the array in the VM's first word, makes register 0 a table reference
 * to @p table (luno_cLunoTable_operatorE), copies luno_gLunoNil into register 1 (releasing a table it held with
 * cLunoTable's destructor) and calls luno_cLunoVM_execute(@p out, @p state, @p retVar). cWScriptMan_runScript (world scripts)
 * uses it.
 *
 * @param out  the VM; its first word receives the register array
 * @param state  the function to run (its first word points at the compiled chunk)
 * @param table  the global table, placed in register 0
 * @param retVar  receives the function's return value
 */
extern "C" void luno_cLunoVM_run(LV_24B8** out, char** state, LV_24B8* table, int retVar) {
    char* chunk = *state;
    int n = *(int*)(chunk + *(int*)(chunk + 4) + 8);
    LV_24B8* arr = new ("LunoVMRegister", 0x20000000, 0) LV_24B8[n];
    *out = arr;
    arr[0].SetTable(table);
    LV_24B8* nilVal = &luno_gLunoNil_2;
    LV_24B8* regs = *out;
    LV_24B8* secondReg = &regs[1];
    if (regs[1].type == eLunoVar_Table) luno_cLunoTable__cLunoTable_24B8(secondReg, 2);
    secondReg->type = eLunoVar_Nil;
    regs[1].u.i = 0;
    if (nilVal->type == eLunoVar_Table) {
        luno_cLunoTable_operatorE_24B8(secondReg, nilVal);
    } else if (nilVal->type == eLunoVar_Func) {
        regs[1].u.pair = nilVal->u.pair;
    } else {
        regs[1].u.i = nilVal->u.i;
    }
    secondReg->type = nilVal->type;
    luno_cLunoVM_execute_24B8(out, state, retVar);
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", luno_cLunoVM_run1);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
struct LV_2648;
extern "C" void luno_cLunoTable__cLunoTable_2648(LV_2648*, int) __asm__("_$_Q24luno10cLunoTable");
extern "C" void luno_cLunoTable_operatorE_2648(LV_2648*, const LV_2648*) __asm__("luno_cLunoTable_operatorE");
extern "C" void luno_cLunoVM_execute_2648(LV_2648**, char**, int) __asm__("luno_cLunoVM_execute");

struct LVPair_2648 { int a, b; };
struct LV_2648 {
    union { int i; LVPair_2648 pair; } u;
    int type;
    LV_2648() { type = eLunoVar_Nil; u.i = 0; }
    ~LV_2648() {}
    void Release() { if (type == eLunoVar_Table) luno_cLunoTable__cLunoTable_2648(this, 2); }
    void Clear() { type = eLunoVar_Nil; u.i = 0; }
    void SetTable(const LV_2648* src) {
        Release();
        Clear();
        luno_cLunoTable_operatorE_2648(this, src);
        type = eLunoVar_Table;
    }
    void Assign(const LV_2648* src) {
        Release();
        Clear();
        if (src->type == eLunoVar_Table) {
            luno_cLunoTable_operatorE_2648(this, src);
        } else if (src->type == eLunoVar_Func) {
            u.pair = src->u.pair;
        } else {
            u.i = src->u.i;
        }
        type = src->type;
    }
};

/**
 * Runs a Luno function with a global table and one argument: allocates the register file, puts the table in register 0
 * and @p value in register 1, then executes.
 *
 * Same as luno_cLunoVM_run except that register 1 is a copy of @p value (a table reference through luno_cLunoTable_operatorE, a
 * two-word value copied whole, or a single word). luno_cLunoVM_execute uses it for its call opcode (27).
 *
 * @param out  the VM; its first word receives the register array
 * @param state  the function to run (its first word points at the compiled chunk)
 * @param table  the global table, placed in register 0
 * @param value  the argument, copied into register 1
 * @param retVar  receives the function's return value
 */
extern "C" void luno_cLunoVM_run1(LV_2648** out, char** state, LV_2648* table, LV_2648* value, int retVar) {
    char* chunk = *state;
    int n = *(int*)(chunk + *(int*)(chunk + 4) + 8);
    LV_2648* arr = new ("LunoVMRegister", 0x20000000, 0) LV_2648[n];
    *out = arr;
    arr[0].SetTable(table);
    LV_2648* regs = *out;
    LV_2648* secondReg = &regs[1];
    if (regs[1].type == eLunoVar_Table) luno_cLunoTable__cLunoTable_2648(secondReg, 2);
    secondReg->type = eLunoVar_Nil;
    regs[1].u.i = 0;
    if (value->type == eLunoVar_Table) {
        luno_cLunoTable_operatorE_2648(secondReg, value);
    } else if (value->type == eLunoVar_Func) {
        regs[1].u.pair = value->u.pair;
    } else {
        regs[1].u.i = value->u.i;
    }
    secondReg->type = value->type;
    luno_cLunoVM_execute_2648(out, state, retVar);
}
#endif

#ifdef SKIP_ASM
#include "luno/lunotable_shared.h"
#endif



//100%
INCLUDE_ASM("luno/lunovm", luno_cLunoVM_execute);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// luno::cLunoVM::execute: the Luno script interpreter (lunovm.cpp), with the inline classes of lunovar.h,
// lunofunc.h and lunovm.h. Out-of-line members are bound to their retail symbols.

#if !RETAIL_VTABLES

/**
 * Host build: releases a table handle, as luno::cLunoTable::~cLunoTable does (the PS2 build binds this view's
 * destructor to that one by the equate above): the shared table is destroyed with its last reference.
 */
cLunoTab::~cLunoTab()
{
    if (--m_pTable->RefCount == 0) {
        destroyTable();
    }
}

/**
 * Host build: destroys a Luno value, as luno::cLunoVar::~cLunoVar does (the PS2 build binds this view's destructor
 * to that one by the equate above): a table value releases its handle, and the type is reset to eLunoVar_Nil.
 */
cLunoVar::~cLunoVar()
{
    if (Type == eLunoVar_Table) {
        castTable().~cLunoTab();
    }
    Type = eLunoVar_Nil;
}
#endif /* !RETAIL_VTABLES */

// Binary arithmetic (operator+ is also emitted out of line as luno_cLunoVar_operatorPlus).
static inline cLunoVar lunoAdd(const cLunoVar& a, const cLunoVar& b)
{
    if (b.Type == a.Type) {
        if (a.Type == eLunoVar_Float) {
            return cLunoVar(a.Type, a.Data.Float + b.Data.Float);
        }
        if (a.Type == eLunoVar_Int) {
            return cLunoVar(a.Type, a.Data.Int + b.Data.Int);
        }
        if (a.Type == eLunoVar_Index) {
            return cLunoVar(a.Type, a.Data.Index + b.Data.Index);
        }
        return gLunoNil;
    }
    if (a.Type == eLunoVar_Float && b.Type == eLunoVar_Int) {
        return cLunoVar(a.Type, a.Data.Float + (float)b.Data.Int);
    }
    if (a.Type == eLunoVar_Int && b.Type == eLunoVar_Float) {
        return cLunoVar(a.Type, a.Data.Int + (int)b.Data.Float);
    }
    return gLunoNil;
}

static inline cLunoVar lunoSub(const cLunoVar& a, const cLunoVar& b)
{
    if (b.Type == a.Type) {
        if (a.Type == eLunoVar_Float) {
            return cLunoVar(a.Type, a.Data.Float - b.Data.Float);
        }
        if (a.Type == eLunoVar_Int) {
            return cLunoVar(a.Type, a.Data.Int - b.Data.Int);
        }
        return gLunoNil;
    }
    if (a.Type == eLunoVar_Float && b.Type == eLunoVar_Int) {
        return cLunoVar(a.Type, a.Data.Float - (float)b.Data.Int);
    }
    if (a.Type == eLunoVar_Int && b.Type == eLunoVar_Float) {
        return cLunoVar(a.Type, a.Data.Int - (int)b.Data.Float);
    }
    return gLunoNil;
}

static inline cLunoVar lunoMul(const cLunoVar& a, const cLunoVar& b)
{
    if (b.Type == a.Type) {
        if (a.Type == eLunoVar_Float) {
            return cLunoVar(a.Type, a.Data.Float * b.Data.Float);
        }
        if (a.Type == eLunoVar_Int) {
            return cLunoVar(a.Type, a.Data.Int * b.Data.Int);
        }
        return gLunoNil;
    }
    if (a.Type == eLunoVar_Float && b.Type == eLunoVar_Int) {
        return cLunoVar(a.Type, a.Data.Float * (float)b.Data.Int);
    }
    if (a.Type == eLunoVar_Int && b.Type == eLunoVar_Float) {
        return cLunoVar(a.Type, a.Data.Int * (int)b.Data.Float);
    }
    return gLunoNil;
}

static inline cLunoVar lunoDiv(const cLunoVar& a, const cLunoVar& b)
{
    if (b.Type == a.Type) {
        if (a.Type == eLunoVar_Float) {
            return cLunoVar(a.Type, a.Data.Float / b.Data.Float);
        }
        if (a.Type == eLunoVar_Int) {
            return cLunoVar(a.Type, a.Data.Int / b.Data.Int);
        }
        return gLunoNil;
    }
    if (a.Type == eLunoVar_Float && b.Type == eLunoVar_Int) {
        return cLunoVar(a.Type, a.Data.Float / (float)b.Data.Int);
    }
    if (a.Type == eLunoVar_Int && b.Type == eLunoVar_Float) {
        return cLunoVar(a.Type, a.Data.Int / (int)b.Data.Float);
    }
    return gLunoNil;
}

static inline cLunoVar lunoMod(const cLunoVar& a, const cLunoVar& b)
{
    if (b.Type == a.Type) {
        if (a.Type == eLunoVar_Int) {
            return cLunoVar(a.Type, a.Data.Int % b.Data.Int);
        }
        return gLunoNil;
    }
    return gLunoNil;
}

// Power is not implemented for any operand types. The two identical returns are real: the July 2003 prototype
// keeps the type test and two separate nil copies; retail cross-jumped them (only the type loads remain).
static inline cLunoVar lunoPow(const cLunoVar& a, const cLunoVar& b)
{
    if (b.Type == a.Type) {
        return gLunoNil;
    }
    return gLunoNil;
}

// One pushed C-function argument: the register index it came from and its value.
struct cLunoArg {
    int Index;
    cLunoVar Value;
    static void operator delete[](void* p) { cMemMan_free(p); }
};

// PORT: the game's operator new is cMemMan_alloc(size, tag, flags, 0); bound by asm label

typedef cLunoVar (*tLunoCFunc)(int numArgs, cLunoArg* args);
extern tLunoCFunc gLunoCFunctions[] __asm__("D_00441F38");

#ifdef HOST
// The natives of seg/seg_1FBE38.cpp that take their result as an explicit first parameter and return it: g++ 2.95's
// MIPS struct return (the hidden pointer in $a0) written out in C. On the PS2 they are called like the others, through
// tLunoCFunc; an i386 struct return differs from an explicit parameter (Linux: the callee pops the hidden pointer), so
// the host calls them through their own type.
typedef void* (*tLunoCFuncResultArg)(void* result, int numArgs, cLunoArg* args);
extern "C" void* MakeFenceFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* CollectFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* MissionFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* IsGamePathFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* IsGameModeFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* RiderActionFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* HasActiveObjectFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* CollectCountFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* AnimFrameFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* FrameUpdateEventFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* GotoTaskFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* AdvanceToTaskFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* RiderDistanceFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* RiderSpeedFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* CurrentInstanceFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* CurrentTaskFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* CurrentRailFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* RiderInVolumeFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* RiderIsHumanFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* AIRandomFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* CurrentTrickFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* RiderMetricFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* RiderHeightFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* IsIconEnabledFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* CheckGateFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* IsGameEventFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* AnimDirFunc(void* result, int numArgs, cLunoArg* args);
extern "C" void* ShowMessageIconFunc(void* result, int numArgs, cLunoArg* args);
static const tLunoCFuncResultArg kLunoCFuncsResultArg[] = {
    MakeFenceFunc, CollectFunc, MissionFunc, IsGamePathFunc, IsGameModeFunc, RiderActionFunc, HasActiveObjectFunc,
    CollectCountFunc, AnimFrameFunc, FrameUpdateEventFunc, GotoTaskFunc, AdvanceToTaskFunc, RiderDistanceFunc,
    RiderSpeedFunc, CurrentInstanceFunc, CurrentTaskFunc, CurrentRailFunc, RiderInVolumeFunc, RiderIsHumanFunc,
    AIRandomFunc, CurrentTrickFunc, RiderMetricFunc, RiderHeightFunc, IsIconEnabledFunc, CheckGateFunc,
    IsGameEventFunc, AnimDirFunc, ShowMessageIconFunc
};

/**
 * Whether native @p func takes its result as an explicit first parameter (kLunoCFuncsResultArg).
 *
 * @param func  a native of gLunoCFunctions
 * @return true for the natives of kLunoCFuncsResultArg
 */
static bool TakesResultArg(tLunoCFunc func)
{
    for (unsigned int i = 0; i < sizeof(kLunoCFuncsResultArg) / sizeof(kLunoCFuncsResultArg[0]); i++) {
        if ((void*)kLunoCFuncsResultArg[i] == (void*)func)
            return true;
    }
    return false;
}
#endif /* HOST */

// Compiled code: a 16-byte header (tChunkHeader, luno/lunofunc.h), the instruction words, then the function table.
struct sLunoFuncEntry {
    int Name;
    int Start;
    int Size;
    int NumArgs;
};

// A Luno instruction's op code (tLunoOp's first byte; names ours, from what cLunoVM::execute below does with each:
// [U]).
// Three pairs run the same code in the VM (Move / Move2, LoadInt / LoadInt2, PushInt / PushInt2); why the compiler
// emits both of each is not known. 26 is not handled.
enum eLunoOpCode {
    kLunoOp_Jump = 0,               // pc = the jump target
    kLunoOp_JumpIfTrue = 1,         // jump when register A is true
    kLunoOp_JumpIfFalse = 2,        // jump when register A is false
    kLunoOp_Equal = 3,              // A = B == C
    kLunoOp_NotEqual = 4,           // A = B != C
    kLunoOp_GreaterEqual = 5,       // A = B >= C
    kLunoOp_Greater = 6,            // A = B > C
    kLunoOp_LessEqual = 7,          // A = B <= C
    kLunoOp_Less = 8,               // A = B < C
    kLunoOp_Or = 9,                 // A = B || C
    kLunoOp_And = 10,               // A = B && C
    kLunoOp_Move = 11,              // A = B
    kLunoOp_Add = 12,               // A = B + C
    kLunoOp_Sub = 13,               // A = B - C
    kLunoOp_Mul = 14,               // A = B * C
    kLunoOp_Div = 15,               // A = B / C
    kLunoOp_Pow = 16,               // A = B ^ C (always nil)
    kLunoOp_Mod = 17,               // A = B % C
    kLunoOp_TableSet = 18,          // table A[B] = C
    kLunoOp_Move2 = 19,             // A = B, as Move
    kLunoOp_LoadIndex = 20,         // A = the next word as an index
    kLunoOp_LoadInt2 = 21,          // A = the next word as an int, as LoadInt
    kLunoOp_LoadInt = 22,           // A = the next word as an int
    kLunoOp_LoadFloat = 23,         // A = the next word as a float
    kLunoOp_TableGet = 24,          // A = table B[C]
    kLunoOp_NewTable = 25,          // A = a new 32-slot table
    kLunoOp_Call = 27,              // A = script function B(C), on a fresh cLunoVM
    kLunoOp_TableAppend = 28,       // table A[B] = C, then B's index + 1
    kLunoOp_LoadFunc = 29,          // A = function (the next word) of this chunk
    kLunoOp_LoadNil = 30,           // A = nil
    kLunoOp_Return = 31,            // return A
    kLunoOp_PushArg = 32,           // push C-function argument (key A, register B)
    kLunoOp_CallC = 33,             // A = gLunoCFunctions[B](the last C arguments)
    kLunoOp_Not = 34,               // A = !B
    kLunoOp_Neg = 35,               // A = -B
    kLunoOp_ForStep = 36,           // numeric for-loop step: A += C and jump while A has not passed B
    kLunoOp_PushInt = 37,           // push argument (key A, the next word as an int)
    kLunoOp_PushFloat = 38,         // push argument (key A, the next word as a float)
    kLunoOp_PushInt2 = 39,          // as PushInt
    kLunoOp_PushSmallInt = 40,      // push argument (key A, byte B as an int)
    kLunoOp_PushSmallFloat = 41,    // push argument (key A, byte B as a float)
    kLunoOp_ReturnNil = 42          // return nil
};

// One instruction word.
union tLunoOp {
    unsigned int Raw;
    int Int;
    float Float;
    struct {
        unsigned char Op;
        unsigned char A;
        unsigned char B;
        unsigned char C;
    } ABC;
    struct {
        unsigned char Op;
        unsigned char A;
        unsigned short Target;
    } Jump;
    struct {
        unsigned char Op;
        unsigned char Ret;
        unsigned char CFunc;
        unsigned char NumArgs;
    } CCall;
};

class cLunoVM {
public:
    cLunoVar* m_Regs;
    cLunoVM() __asm__("luno_cLunoVM_cLunoVM");
    ~cLunoVM() {}
    void call(const cLunoFunc& func, cLunoVar& self, const cLunoVar& arg, cLunoVar& result) __asm__("luno_cLunoVM_run1");
    void execute(const cLunoFunc& func, cLunoVar& result) __asm__("luno_cLunoVM_execute");
};

/**
 * Runs one compiled Luno script function to completion on this VM's registers.
 *
 * Starts at the function table entry's first instruction and interprets op-codes (eLunoOpCode) until a return op
 * (kLunoOp_Return stores a register into @p result, kLunoOp_ReturnNil returns nil) or the end of the code: jumps,
 * comparisons, arithmetic, table get/set, numeric for-loop steps, script calls (each through a fresh cLunoVM) and
 * C-function calls through gLunoCFunctions with arguments pushed onto a local stack. On exit it frees the argument
 * stack and also the VM's register array (m_Regs).
 *
 * @param func    the compiled function (code block and function index)
 * @param result  receives the returned value; left untouched if the code runs off the end
 */
void cLunoVM::execute(const cLunoFunc& func, cLunoVar& result)
{
    const char* code = func.Code;
    // ORIGINAL-PTR: a compiled Luno chunk is a file blob: its instruction words follow the tChunkHeader and its
    // function table sits FunctionOffset bytes from the chunk's start
    const int* ops = (const int*)(code + sizeof(tChunkHeader));
    int numOps = (((const tChunkHeader*)code)->FunctionOffset - sizeof(tChunkHeader)) / sizeof(int);
    cLunoArg* args = 0;
    int argDepth = 0;
    const sLunoFuncEntry* entry = (const sLunoFuncEntry*)(code + ((const tChunkHeader*)code)->FunctionOffset);
    entry += func.Index;
    int argDepthMax = entry->NumArgs;

    if (argDepthMax > 0) {
        args = new ("LunoVMCallParam", 0xA0000000, 0) cLunoArg[argDepthMax];
    }
    int pc = entry->Start;
    while (pc < numOps) {
        tLunoOp op;
        op.Raw = ops[pc++];
        switch (op.ABC.Op) {
        case kLunoOp_PushArg:
            args[argDepth].Index = op.ABC.A;
            args[argDepth].Value = m_Regs[op.ABC.B];
            argDepth++;
            break;
        case kLunoOp_LoadFloat: {
            tLunoOp value;
            value.Int = ops[pc++];
            m_Regs[op.ABC.A] = value.Float;
            break;
        }
        case kLunoOp_LoadInt: {
            tLunoOp value;
            value.Int = ops[pc++];
            m_Regs[op.ABC.A] = value.Int;
            break;
        }
        case kLunoOp_JumpIfTrue:
            if (m_Regs[op.ABC.A].isTrue()) {
                pc = op.Jump.Target;
            }
            break;
        case kLunoOp_JumpIfFalse:
            if (m_Regs[op.ABC.A].isFalse()) {
                pc = op.Jump.Target;
            }
            break;
        case kLunoOp_Jump:
            pc = op.Jump.Target;
            break;
        case kLunoOp_Not:
            m_Regs[op.ABC.A] = !m_Regs[op.ABC.B];
            break;
        case kLunoOp_Neg:
            m_Regs[op.ABC.A] = -m_Regs[op.ABC.B];
            break;
        case kLunoOp_Equal:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B] == m_Regs[op.ABC.C];
            break;
        case kLunoOp_NotEqual:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B] != m_Regs[op.ABC.C];
            break;
        case kLunoOp_GreaterEqual:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B] >= m_Regs[op.ABC.C];
            break;
        case kLunoOp_Greater:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B] > m_Regs[op.ABC.C];
            break;
        case kLunoOp_LessEqual:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B] <= m_Regs[op.ABC.C];
            break;
        case kLunoOp_Less:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B] < m_Regs[op.ABC.C];
            break;
        case kLunoOp_Or:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B] || m_Regs[op.ABC.C];
            break;
        case kLunoOp_And:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B] && m_Regs[op.ABC.C];
            break;
        case kLunoOp_Move:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B];
            break;
        case kLunoOp_Add:
            m_Regs[op.ABC.A] = lunoAdd(m_Regs[op.ABC.B], m_Regs[op.ABC.C]);
            break;
        case kLunoOp_Sub:
            m_Regs[op.ABC.A] = lunoSub(m_Regs[op.ABC.B], m_Regs[op.ABC.C]);
            break;
        case kLunoOp_Mul:
            m_Regs[op.ABC.A] = lunoMul(m_Regs[op.ABC.B], m_Regs[op.ABC.C]);
            break;
        case kLunoOp_Div:
            m_Regs[op.ABC.A] = lunoDiv(m_Regs[op.ABC.B], m_Regs[op.ABC.C]);
            break;
        case kLunoOp_Mod:
            m_Regs[op.ABC.A] = lunoMod(m_Regs[op.ABC.B], m_Regs[op.ABC.C]);
            break;
        case kLunoOp_Pow:
            m_Regs[op.ABC.A] = lunoPow(m_Regs[op.ABC.B], m_Regs[op.ABC.C]);
            break;
        case kLunoOp_Call:
            if (m_Regs[op.ABC.B].Type != eLunoVar_Nil) {
                cLunoVar& callArg = m_Regs[op.ABC.C];
                cLunoVM vm;
                vm.call(m_Regs[op.ABC.B].castFunc(), m_Regs[0], callArg, m_Regs[op.ABC.A]);
            } else {
                func_002224A0();
            }
            break;
        case kLunoOp_CallC:
#ifdef HOST
            if (PC_HOOK_HANDLED(wscript_callc, op.CCall.CFunc, op.CCall.NumArgs, &args[argDepth - op.CCall.NumArgs],
                                &m_Regs[op.CCall.Ret])) {
                argDepth -= op.CCall.NumArgs;           // PC: a Jam pickup's take for one rider (pc/net/jampickups)
                break;
            }
            if (TakesResultArg(gLunoCFunctions[op.CCall.CFunc])) {
                cLunoVar value;
                ((tLunoCFuncResultArg)gLunoCFunctions[op.CCall.CFunc])(&value, op.CCall.NumArgs,
                                                                      &args[argDepth - op.CCall.NumArgs]);
                m_Regs[op.CCall.Ret] = value;
            } else
#endif /* HOST */
            m_Regs[op.CCall.Ret] = gLunoCFunctions[op.CCall.CFunc](op.CCall.NumArgs, &args[argDepth - op.CCall.NumArgs]);
            argDepth -= op.CCall.NumArgs;
            break;
        case kLunoOp_TableSet:
            m_Regs[op.ABC.A].castTable().set(m_Regs[op.ABC.B], m_Regs[op.ABC.C]);
            break;
        case kLunoOp_TableAppend:
            m_Regs[op.ABC.A].castTable().set(m_Regs[op.ABC.B], m_Regs[op.ABC.C]);
            m_Regs[op.ABC.B].Data.Index++;
            break;
        case kLunoOp_Move2:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B];
            break;
        case kLunoOp_LoadIndex: {
            unsigned int value = ops[pc++];
            m_Regs[op.ABC.A] = value;
            break;
        }
        case kLunoOp_LoadInt2: {
            tLunoOp value;
            value.Int = ops[pc++];
            m_Regs[op.ABC.A] = value.Int;
            break;
        }
        case kLunoOp_LoadFunc: {
            cLunoFunc newFunc;
            newFunc.init(code, ops[pc++]);
            m_Regs[op.ABC.A] = newFunc;
            break;
        }
        case kLunoOp_ForStep: {
            int target = ops[pc++];
            int down = m_Regs[op.ABC.C] < cLunoVar(0.0f);
            if (down) {
                if (m_Regs[op.ABC.A] >= m_Regs[op.ABC.B]) {
                    m_Regs[op.ABC.A] += m_Regs[op.ABC.C];
                    pc = target;
                }
            } else {
                if (m_Regs[op.ABC.A] <= m_Regs[op.ABC.B]) {
                    m_Regs[op.ABC.A] += m_Regs[op.ABC.C];
                    pc = target;
                }
            }
            break;
        }
        case kLunoOp_TableGet:
            m_Regs[op.ABC.A] = m_Regs[op.ABC.B].castTable().get(m_Regs[op.ABC.C]);
            break;
        case kLunoOp_NewTable:
            m_Regs[op.ABC.A] = *new ("cLunoTable", 0x20000000, 0) cLunoTab(0x20);
            break;
        case kLunoOp_LoadNil:
            m_Regs[op.ABC.A] = gLunoNil;
            break;
        case kLunoOp_Return:
            result = m_Regs[op.ABC.A];
            pc = numOps;
            break;
        case kLunoOp_PushInt: {
            tLunoOp value;
            value.Int = ops[pc++];
            args[argDepth].Index = op.ABC.A;
            args[argDepth].Value = value.Int;
            argDepth++;
            break;
        }
        case kLunoOp_PushFloat: {
            tLunoOp value;
            value.Int = ops[pc++];
            args[argDepth].Index = op.ABC.A;
            args[argDepth].Value = value.Float;
            argDepth++;
            break;
        }
        case kLunoOp_PushInt2: {
            tLunoOp value;
            value.Int = ops[pc++];
            args[argDepth].Index = op.ABC.A;
            args[argDepth].Value = value.Int;
            argDepth++;
            break;
        }
        case kLunoOp_PushSmallInt:
            args[argDepth].Index = op.ABC.A;
            args[argDepth].Value = op.ABC.B;
            argDepth++;
            break;
        case kLunoOp_PushSmallFloat:
            args[argDepth].Index = op.ABC.A;
            args[argDepth].Value = (float)op.ABC.B;
            argDepth++;
            break;
        case kLunoOp_ReturnNil:
            result = gLunoNil;
            pc = numOps;
            break;
        }
    }
    delete[] args;
    delete[] m_Regs;
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", luno_cLunoFunc_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a Luno function value (type 5) to a replay frame: its code-chunk pointer relative to @p base, then its index.
 *
 * Writes the first word (On Tour cLunoFunc Chunk) minus @p base and the second word (FuncNum), 4 bytes each, through
 * the frame's write virtual (slot 1). Called by luno_cLunoVar_writeToReplayFrame for type 5;
 * luno_cLunoFunc_readFromReplayFrame is the inverse.
 *
 * @param stream  the replay frame to write to
 * @param base  the address the chunk pointer is stored relative to
 */
void luno_cLunoFunc::writeToReplayFrame(cBxReplayFrame* stream, int base)
{
    int off;
    int secondWord;
    off = (int)Chunk - base;
    stream->write((const char*)&off, 4);
    secondWord = FuncNum;
    stream->write((const char*)&secondWord, 4);
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", luno_cLunoFunc_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads a Luno function value (type 5) back from a replay frame, turning the stored offset into a pointer again.
 *
 * Reads two 4-byte words through the frame's read virtual (slot 2): the first plus @p base becomes the code-chunk
 * pointer (+0x0), the second the function index (+0x4). Called by luno_cLunoVar_readFromReplayFrame; inverse of
 * luno_cLunoFunc_writeToReplayFrame.
 *
 * @param stream  the replay frame to read from
 * @param base  the address the chunk pointer was stored relative to
 */
void luno_cLunoFunc::readFromReplayFrame(cBxReplayFrame* stream, const char* base)
{
    int buf[2];
    stream->read((char*)&buf[0], 4);
    Chunk = base + buf[0];
    stream->read((char*)&buf[1], 4);
    FuncNum = buf[1];
}
#endif
