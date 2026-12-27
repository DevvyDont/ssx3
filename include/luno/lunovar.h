#ifndef LUNO_LUNOVAR_H
#define LUNO_LUNOVAR_H
#pragma interface

// luno::cLunoVar, a value of the Luno script language: nil, a number, a table or a function. The names' sources and
// what the arithmetic does with mixed types: docs/classes/luno.md.

#include "layout.h"
#include "bx/memory.h"
#include "luno/lunofunc.h"
#include "world/resourceid.h"

enum eLunoVarType {
    eLunoVar_Nil,
    eLunoVar_Int,
    eLunoVar_Float,
    eLunoVar_Index,                 // an unsigned int: a key of a table, or a hashed name
    eLunoVar_Table,
    eLunoVar_Func
};

union luno_cLunoVarData {
    int Int;
    float Float;
    unsigned int Index;
    int Raw[2];                     // a cLunoTable (one word) or a cLunoFunc
};

namespace luno {

class cLunoTable;                   // luno/lunotable.h, with the bodies of the members that need it

class cLunoVar {
public:
    luno_cLunoVarData Data;         // 0x0
    eLunoVarType Type;              // 0x8

    cLunoVar()
    {
        Type = eLunoVar_Nil;
        Data.Int = 0;
    }
    cLunoVar(int value)
    {
        Type = eLunoVar_Int;
        castInt() = value;
    }
    cLunoVar(float value)
    {
        Type = eLunoVar_Float;
        castFloat() = value;
    }
    cLunoVar(unsigned int value)
    {
        Type = eLunoVar_Index;
        castIndex() = value;
    }
    cLunoVar(tResourceID value)
    {
        Type = eLunoVar_Int;
        castInt() = value.m_uiRID;
    }
    ~cLunoVar();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void operator delete[](void* p) { cMemMan_free(p); }

    // The value as what the caller knows it to be.
    int& castInt() const { return (int&)Data.Int; }
    float& castFloat() const { return (float&)Data.Float; }
    unsigned int& castIndex() const { return (unsigned int&)Data.Index; }
    cLunoTable& castTable() const { return *(cLunoTable*)&Data; }
    cLunoFunc& castFunc() const { return *(cLunoFunc*)&Data; }

    bool isNil() const { return Type == eLunoVar_Nil; }
    bool isTable() const { return Type == eLunoVar_Table; }
    bool isFunc() const { return Type == eLunoVar_Func; }

    void remove();                  // makes it nil
    cLunoVar& operator=(const cLunoVar& a);
    cLunoVar& operator=(const int& a);
    cLunoVar& operator=(const float& a);
    cLunoVar& operator=(const unsigned int& a);
    cLunoVar& operator=(const cLunoTable& a);
    cLunoVar& operator=(const cLunoFunc& a);

    int isTrue() const;
    int isFalse() const;

    int operator==(const cLunoVar& a) const;
    int operator!=(const cLunoVar& a) const;
    int operator>=(const cLunoVar& a) const;
    int operator>(const cLunoVar& a) const;
    int operator<=(const cLunoVar& a) const;
    int operator<(const cLunoVar& a) const;
    int operator&&(const cLunoVar& a) const;
    int operator||(const cLunoVar& a) const;

    // The result has the left operand's type, and is nil where there is none.
    cLunoVar operator+(const cLunoVar& a) const;
    cLunoVar operator-(const cLunoVar& a) const;
    cLunoVar operator*(const cLunoVar& a) const;
    cLunoVar operator/(const cLunoVar& a) const;
    cLunoVar operator%(const cLunoVar& a) const;
    cLunoVar operator^(const cLunoVar& a) const;
    cLunoVar operator-() const;
    cLunoVar operator!() const;
    cLunoVar& operator+=(const cLunoVar& a);

    void writeToReplayFrame(cBxReplayFrame* data, const char* base) const;
    void readFromReplayFrame(cBxReplayFrame* data, const char* base);
};

CHECK_SIZE(luno_cLunoVarData, 0x8);
CHECK_OFFSET(cLunoVar, Data, 0x0);
CHECK_OFFSET(cLunoVar, Type, 0x8);
CHECK_SIZE(cLunoVar, 0xC);

extern cLunoVar gLunoNil __asm__("luno_gLunoNil");

// An argument of a C function a script calls: which one it is (the functions take them in any order), and its value.
class cLunoCArg {
public:
    int Index;                      // 0x0
    cLunoVar Arg;                   // 0x4

    static void operator delete[](void* p) { cMemMan_free(p); }
};

CHECK_OFFSET(cLunoCArg, Index, 0x0);
CHECK_OFFSET(cLunoCArg, Arg, 0x4);
CHECK_SIZE(cLunoCArg, 0x10);

} // namespace luno

typedef luno::cLunoVar luno_cLunoVar;
typedef luno::cLunoCArg luno_cLunoCArg;

#endif /* LUNO_LUNOVAR_H */
