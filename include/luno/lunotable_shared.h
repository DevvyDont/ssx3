#ifndef LUNO_LUNOTABLE_SHARED_H
#define LUNO_LUNOTABLE_SHARED_H

// Private types and helpers used by several of the files that were luno/lunovm.cpp.

#include "vtable.h"
#include "common.h"
#include "luno/lunotable.h"

class cLunoVar;
extern cLunoVar gLunoNil __asm__("luno_gLunoNil");
// luno::cLunoFunc: compiled code block and function index (stored in a value's data area; trivial destructor).
struct cLunoFunc {
    const char* Code;
    int Index;
    void init(const char* code, int index) __asm__("init__Q24luno9cLunoFuncPCci");
    ~cLunoFunc() {}
};

// luno::cLunoTable: reference-counted table handle.
class cLunoTab {
public:
    luno_cLunoTableData* m_pTable;
    cLunoTab(int numEntries) __asm__("__Q24luno10cLunoTablei");
    cLunoTab& operator=(const cLunoTab& o) __asm__("__as__Q24luno10cLunoTableRCQ24luno10cLunoTable");
    void set(const cLunoVar& key, const cLunoVar& val) __asm__("set__Q24luno10cLunoTableRCQ24luno8cLunoVarT1");
    cLunoVar& get(const cLunoVar& key) __asm__("get__CQ24luno10cLunoTableRCQ24luno8cLunoVar");
    ~cLunoTab();
#if !RETAIL_VTABLES
    void destroyTable() __asm__("destroyTable__Q24luno10cLunoTable");
#endif /* !RETAIL_VTABLES */
};

__asm__("_$_8cLunoTab = _$_Q24luno10cLunoTable");
class cLunoVar {
public:
    union {
        int Int;
        float Float;
        unsigned int Index;
        int Raw[2];
    } Data;
    eLunoVarType Type;

    cLunoVar()
    {
        Type = eLunoVar_Nil;
        Data.Int = 0;
    }
    cLunoVar(int i)
    {
        Type = eLunoVar_Int;
        castInt() = i;
    }
    cLunoVar(float f)
    {
        Type = eLunoVar_Float;
        castFloat() = f;
    }
    cLunoVar(eLunoVarType t, int i)
    {
        Type = t;
        castInt() = i;
    }
    cLunoVar(eLunoVarType t, float f)
    {
        Type = t;
        castFloat() = f;
    }
    cLunoVar(eLunoVarType t, unsigned int idx)
    {
        Type = t;
        castIndex() = idx;
    }
    ~cLunoVar();

    int& castInt() const __asm__("castInt__CQ24luno8cLunoVar");
    float& castFloat() const __asm__("castFloat__CQ24luno8cLunoVar");
    unsigned int& castIndex() const __asm__("castIndex__CQ24luno8cLunoVar");
    cLunoTab& castTable()
    {
        return *(cLunoTab*)&Data;
    }
    cLunoFunc& castFunc()
    {
        return *(cLunoFunc*)&Data;
    }
    const cLunoTab& castTable() const { return *(const cLunoTab*)&Data; }
    const cLunoFunc& castFunc() const { return *(const cLunoFunc*)&Data; }

    void Clear()
    {
        if (Type == eLunoVar_Table) {
            castTable().~cLunoTab();
        } else if (Type == eLunoVar_Func) {
            castFunc().~cLunoFunc();
        }
        Type = eLunoVar_Nil;
        Data.Int = 0;
    }

    cLunoVar& operator=(const cLunoVar& o)
    {
        Clear();
        if (o.Type == eLunoVar_Table) {
            castTable() = o.castTable();
        } else if (o.Type == eLunoVar_Func) {
            castFunc() = o.castFunc();
        } else {
            Data.Int = o.Data.Int;
        }
        Type = o.Type;
        return *this;
    }
    cLunoVar& operator=(const int& i)
    {
        Clear();
        Data.Int = i;
        Type = eLunoVar_Int;
        return *this;
    }
    cLunoVar& operator=(const float& f)
    {
        Clear();
        Data.Float = f;
        Type = eLunoVar_Float;
        return *this;
    }
    cLunoVar& operator=(const unsigned int& idx)
    {
        Clear();
        Data.Index = idx;
        Type = eLunoVar_Index;
        return *this;
    }
    cLunoVar& operator=(const cLunoTab& t)
    {
        Clear();
        castTable() = t;
        Type = eLunoVar_Table;
        return *this;
    }
    cLunoVar& operator=(const cLunoFunc& f)
    {
        Clear();
        castFunc() = f;
        Type = eLunoVar_Func;
        return *this;
    }

    int isTrue() const
    {
        if (Type == eLunoVar_Nil) {
            return 0;
        }
        if (Type == eLunoVar_Int) {
            return Data.Int != 0;
        }
        if (Type == eLunoVar_Float) {
            return Data.Float != 0.0f;
        }
        if (Type == eLunoVar_Index) {
            return Data.Index != 0;
        }
        return 1;
    }
    int isFalse() const
    {
        if (Type == eLunoVar_Nil) {
            return 1;
        }
        if (Type == eLunoVar_Int) {
            return Data.Int == 0;
        }
        if (Type == eLunoVar_Float) {
            return Data.Float == 0.0f;
        }
        if (Type == eLunoVar_Index) {
            return Data.Index == 0;
        }
        return 0;
    }

    int operator==(const cLunoVar& o) const
    {
        if (o.Type == Type) {
            return Data.Int == o.Data.Int;
        }
        if (Type == eLunoVar_Float && o.Type == eLunoVar_Int) {
            return Data.Float == (float)o.Data.Int;
        }
        if (Type == eLunoVar_Int && o.Type == eLunoVar_Float) {
            return Data.Int == (int)o.Data.Float;
        }
        if (Type == eLunoVar_Index && o.Type == eLunoVar_Int) {
            return Data.Int == o.Data.Int;
        }
        return 0;
    }
    int operator!=(const cLunoVar& o) const
    {
        if (o.Type == Type) {
            return Data.Int != o.Data.Int;
        }
        if (Type == eLunoVar_Float && o.Type == eLunoVar_Int) {
            return Data.Float != (float)o.Data.Int;
        }
        if (Type == eLunoVar_Int && o.Type == eLunoVar_Float) {
            return Data.Int != (int)o.Data.Float;
        }
        if (Type == eLunoVar_Index && o.Type == eLunoVar_Int) {
            return Data.Int != o.Data.Int;
        }
        return 0;
    }
    int operator>=(const cLunoVar& o) const
    {
        if (o.Type == Type) {
            return Data.Int >= o.Data.Int;
        }
        if (Type == eLunoVar_Float && o.Type == eLunoVar_Int) {
            return Data.Float >= (float)o.Data.Int;
        }
        if (Type == eLunoVar_Int && o.Type == eLunoVar_Float) {
            return Data.Int >= (int)o.Data.Float;
        }
        if (Type == eLunoVar_Index && o.Type == eLunoVar_Int) {
            return Data.Index >= o.Data.Index;
        }
        return 0;
    }
    int operator>(const cLunoVar& o) const
    {
        if (o.Type == Type) {
            return Data.Int > o.Data.Int;
        }
        if (Type == eLunoVar_Float && o.Type == eLunoVar_Int) {
            return Data.Float > (float)o.Data.Int;
        }
        if (Type == eLunoVar_Int && o.Type == eLunoVar_Float) {
            return Data.Int > (int)o.Data.Float;
        }
        if (Type == eLunoVar_Index && o.Type == eLunoVar_Int) {
            return Data.Index > o.Data.Index;
        }
        return 0;
    }
    int operator<=(const cLunoVar& o) const
    {
        if (o.Type == Type) {
            return Data.Int <= o.Data.Int;
        }
        if (Type == eLunoVar_Float && o.Type == eLunoVar_Int) {
            return Data.Float <= (float)o.Data.Int;
        }
        if (Type == eLunoVar_Int && o.Type == eLunoVar_Float) {
            return Data.Int <= (int)o.Data.Float;
        }
        if (Type == eLunoVar_Index && o.Type == eLunoVar_Int) {
            return Data.Index <= o.Data.Index;
        }
        return 0;
    }
    int operator<(const cLunoVar& o) const
    {
        if (o.Type == Type) {
            return Data.Int < o.Data.Int;
        }
        if (Type == eLunoVar_Float && o.Type == eLunoVar_Int) {
            return Data.Float < (float)o.Data.Int;
        }
        if (Type == eLunoVar_Int && o.Type == eLunoVar_Float) {
            return Data.Int < (int)o.Data.Float;
        }
        if (Type == eLunoVar_Index && o.Type == eLunoVar_Int) {
            return Data.Index < o.Data.Index;
        }
        return 0;
    }
    int operator||(const cLunoVar& o) const
    {
        if (o.Type == eLunoVar_Nil) {
            if (Type == eLunoVar_Nil) {
                return 0;
            }
            return Data.Int != 0;
        }
        if (Type == eLunoVar_Nil) {
            return 0;
        }
        return Data.Int != 0 || o.Data.Int != 0;
    }
    int operator&&(const cLunoVar& o) const
    {
        if (o.Type == eLunoVar_Nil) {
            return 0;
        }
        if (Type == eLunoVar_Nil) {
            return 0;
        }
        return Data.Int != 0 && o.Data.Int != 0;
    }

    cLunoVar operator!() const
    {
        if (Type == eLunoVar_Nil) {
            return gLunoNil;
        }
        if (Type == eLunoVar_Int) {
            return cLunoVar(Data.Int == 0);
        }
        if (Type == eLunoVar_Float) {
            return cLunoVar(Data.Float == 0.0f);
        }
        return gLunoNil;
    }
    cLunoVar operator-() const
    {
        if (Type == eLunoVar_Nil) {
            return gLunoNil;
        }
        if (Type == eLunoVar_Int) {
            return cLunoVar(-Data.Int);
        }
        if (Type == eLunoVar_Float) {
            return cLunoVar(-Data.Float);
        }
        return gLunoNil;
    }
    cLunoVar operator+(const cLunoVar& o) const __asm__("__pl__CQ24luno8cLunoVarRCQ24luno8cLunoVar");
    cLunoVar& operator+=(const cLunoVar& o)
    {
        return *this = *this + o;
    }

    static void operator delete[](void* p) { cMemMan_free(p); }
};

__asm__("_$_8cLunoVar = _$_Q24luno8cLunoVar");
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern luno_cLunoVar luno_gLunoNil;

#endif // LUNO_LUNOTABLE_SHARED_H
