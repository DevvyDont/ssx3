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

#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe_rest", calcCRC16);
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
INCLUDE_ASM("fe/all_in_one_fe_rest", func_002224A0);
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
INCLUDE_ASM("fe/all_in_one_fe_rest", luno_cLunoVM_cLunoVM);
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
INCLUDE_ASM("fe/all_in_one_fe_rest", luno_cLunoVM_run);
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

extern LV_24B8 luno_gLunoNil;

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
    LV_24B8* nilVal = &luno_gLunoNil;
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
INCLUDE_ASM("fe/all_in_one_fe_rest", luno_cLunoVM_run1);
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
