#ifndef LUNO_LUNOVAR_H
#define LUNO_LUNOVAR_H

// luno::cLunoVar: a Luno script value (nil / int / float / index / table / function), 12 bytes: 8 bytes of data and the
// type. Used everywhere in luno/lunovm and by the script engines (wscript). The data holds a luno::cLunoTable handle
// (one pointer) for tables and a luno::cLunoFunc (luno/lunofunc.h, 8 bytes) for functions.
//
// Name: EA's luno::cLunoVar (the July 2003 preview's linkonce sections castInt__CQ24luno8cLunoVar,
// castFloat__CQ24luno8cLunoVar, __pl__CQ24luno8cLunoVarRCQ24luno8cLunoVar and its asserts from
// ../source/luno/lunovar.h, "Type == eLunoVar_Int" ...; On Tour's DWARF: class cLunoVar, 0xC, {anonymous union at
// 0x0, eLunoVarType Type at 0x8}). A real class in namespace luno; luno_cLunoVar is its typedef (the project's
// luno_cLunoVar_* functions).
// eLunoVarType (On Tour): eLunoVar_Nil 0, eLunoVar_Int 1, eLunoVar_Float 2, eLunoVar_Index 3, eLunoVar_Table 4,
// eLunoVar_Func 5.
// Local definitions it replaces: src/luno/lunovm.cpp's cLunoValue {word0, word1, type} and the SKIP_ASM view
// class cLunoVar {union Data; eLunoVarType Type} (peak3project's names for the union members are kept).
//
// Evidence tags: [O] On Tour's DWARF; [P] the preview's asserts; [U] retail use.

#include "layout.h"
#include "bx/memory.h"
#include "world/resourceid.h"

// luno::eLunoVarType: what a cLunoVar holds ([O] On Tour's DWARF enum eLunoVarType, values below; [P] the preview's
// asserts name eLunoVar_Int ... eLunoVar_Func). [U] retail: the world-script functions turn an int argument into a
// float where their field type table says eLunoVar_Float, and cLunoVar_writeToReplayFrame writes a table (4) and a
// function (5) through their own writers.
enum eLunoVarType {
    eLunoVar_Nil,                       // 0 [O]
    eLunoVar_Int,                       // 1 [O]
    eLunoVar_Float,                     // 2 [O]
    eLunoVar_Index,                     // 3 [O]
    eLunoVar_Table,                     // 4 [O]
    eLunoVar_Func                       // 5 [O]
};

union luno_cLunoVarData {
    int Int;                            // eLunoVar_Int [P]
    float Float;                        // eLunoVar_Float [P]
    unsigned int Index;                 // eLunoVar_Index [P]
    void* Table;                        // eLunoVar_Table: the luno::cLunoTable handle (its table data pointer) [U]
    int Raw[2];                         // eLunoVar_Func: a luno::cLunoFunc {Chunk, FuncNum} [U]
};

struct cBxReplayFrame;

struct luno_cLunoFunc;           // luno/lunofunc.h

namespace luno {

class cLunoTable;                   // luno/lunotable.h

// A real class in namespace luno (like luno::cLunoTableEntry, luno/lunotable.h), with the project's flat name as a
// typedef. [O] cLunoVar has a destructor (cLunoVar::~cLunoVar): [R] it releases a table value's handle; every by-value
// cLunoVar in the matched code is destroyed (flags 2) at the end of its scope, as g++ does for a real local.
class cLunoVar {
public:
    luno_cLunoVarData Data;             // 0x0 [O] (anonymous union)
    int Type;                           // 0x8 [O] eLunoVarType; [U] cLunoVar_writeToReplayFrame / readFromReplayFrame,
                                        //     the table code (type 4 = table)

    // [O] the table a type-4 value holds (EA's castTable(): the handle is the Data word).
    cLunoTable& castTable() { return *(cLunoTable*)&Data; }

    cLunoVar() {}                                                                                       // [O]
    cLunoVar(int value) { Type = eLunoVar_Int; *(int*)castInt() = value; }                              // [O]
    cLunoVar(float value) { Type = eLunoVar_Float; *(float*)castFloat() = value; }                      // [O]
    cLunoVar(unsigned int value) { Type = eLunoVar_Index; *(unsigned int*)castIndex() = value; }        // [O]
    cLunoVar(tResourceID value) { Type = eLunoVar_Int; *(unsigned int*)castInt() = value.m_uiRID; }     // [O]

    void setNil()                       // (name ours)
    {
        Type = eLunoVar_Nil;
        Data.Int = 0;
    }
    luno_cLunoFunc& castFunc() { return *(luno_cLunoFunc*)&Data; }                                      // [O]

    ~cLunoVar();                        // [O] g++'s own symbol _$_Q24luno8cLunoVar (luno/lunotable)
    static void operator delete(void* p) { operator_delete((int*)p); }

    // Methods bound to their retail symbols by asm labels.
    void* castInt() __asm__("castInt__CQ24luno8cLunoVar");
    void* castFloat() __asm__("castFloat__CQ24luno8cLunoVar");
    void* castIndex() __asm__("castIndex__CQ24luno8cLunoVar");
    void writeToReplayFrame(cBxReplayFrame* stream, int base)
        __asm__("writeToReplayFrame__CQ24luno8cLunoVarP14cBxReplayFramePCc");
    void readFromReplayFrame(cBxReplayFrame* stream, int base)
        __asm__("readFromReplayFrame__Q24luno8cLunoVarP14cBxReplayFramePCc");
};

} // namespace luno

typedef luno::cLunoVar luno_cLunoVar;

CHECK_SIZE(luno_cLunoVarData, 0x8);
CHECK_OFFSET(luno_cLunoVar, Data, 0x0);
CHECK_OFFSET(luno_cLunoVar, Type, 0x8);
CHECK_SIZE(luno_cLunoVar, 0xC);

// luno::cLunoCArg: one argument of a script C function ([O] On Tour class cLunoCArg, 0x10: int Index, cLunoVar Arg).
// [U] the world-script functions (seg/seg_1FBE38) take an array of them: Index names the parameter-block field the
// argument sets, Arg its value (an int turned into a float where the field type table says eLunoVar_Float).
struct luno_cLunoCArg {
    int Index;                          // 0x0 [O]; [U] the field index
    luno_cLunoVar Arg;                  // 0x4 [O]; [U] Data.Int (+0x4) and Type (+0xC)
};

CHECK_OFFSET(luno_cLunoCArg, Index, 0x0);
CHECK_OFFSET(luno_cLunoCArg, Arg, 0x4);
CHECK_SIZE(luno_cLunoCArg, 0x10);

#endif /* LUNO_LUNOVAR_H */
