#ifndef LUNO_LUNOTABLE_H
#define LUNO_LUNOTABLE_H
#pragma interface

// luno::cLunoTable, the script language's table: a hash of keys to values that all its copies share. The names'
// sources: docs/classes/luno.md.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"
#include "luno/lunovar.h"
#include "bx/memory.h"

namespace luno {

// A key and its value. The keys of one slot are chained.
class cLunoTableEntry {
public:
    cLunoVar Index;                 // 0x00
    cLunoVar Value;                 // 0x0C nil: the entry is free
    cLunoTableEntry* Next;          // 0x18
    //   vptr 0x1C

    cLunoTableEntry() { Next = 0; }
    cLunoTableEntry(const cLunoVar& index, const cLunoVar& value);
    virtual ~cLunoTableEntry();     // 1 deletes the rest of the chain
    static void operator delete[](void* p) { cMemMan_free(p); }

    const cLunoVar& getIndex() const { return Index; }
    cLunoVar& getValue() { return Value; }
    cLunoTableEntry* getNext() const { return Next; }
    bool isNil() const { return Value.isNil(); }
    void setIndex(const cLunoVar& index);
    void setValue(const cLunoVar& value);
    void setNext(cLunoTableEntry* next) { Next = next; }
};

CHECK_OFFSET(cLunoTableEntry, Index, 0x00);
CHECK_OFFSET(cLunoTableEntry, Value, 0x0C);
CHECK_OFFSET(cLunoTableEntry, Next, 0x18);
CHECK_SIZE(cLunoTableEntry, 0x20);

// The part of a table its replay frames copy as it is (nothing else uses it).
struct cLunoTableDataState {
    int RefCount;                   // 0x0
    int Modulus;                    // 0x4
};

// What the copies of a table share.
class cLunoTableData : public cLunoTableDataState {
public:
    int RefCount;                   // 0x08
    int Modulus;                    // 0x0C a key's slot is key % Modulus; there is one entry more than that
    cLunoTableEntry* Entries;       // 0x10

    cLunoTableData()
    {
        Entries = 0;
        RefCount = 0;
        Modulus = 0;
    }
    ~cLunoTableData();
};

CHECK_OFFSET(cLunoTableData, RefCount, 0x08);
CHECK_OFFSET(cLunoTableData, Modulus, 0x0C);
CHECK_OFFSET(cLunoTableData, Entries, 0x10);
CHECK_SIZE(cLunoTableData, 0x14);

class cLunoTable {
public:
    cLunoTableData* Data;           // 0x0

    cLunoTable() {}
    cLunoTable(int numEntries);
    cLunoTable(const cLunoTable& table);
    ~cLunoTable();
    const cLunoTable& operator=(const cLunoTable& a);
    static void operator delete(void* p) { operator_delete((int*)p); }

    void constructTable(int numEntries);
    void destroyTable();
    void emptyTable();
    cLunoVar& get(unsigned int index) const;            // gLunoNil itself for a key that is not there
    cLunoVar& get(const cLunoVar& index) const;
    void set(const cLunoVar& index, const cLunoVar& value);
    void writeToReplayFrame(cBxReplayFrame* data, const char* base) const;
    void readFromReplayFrame(cBxReplayFrame* data, const char* base);
};

CHECK_OFFSET(cLunoTable, Data, 0x0);
CHECK_SIZE(cLunoTable, 0x4);

// cLunoVar's members that need the table.

inline void cLunoVar::remove()
{
    if (Type == eLunoVar_Table) {
        castTable().~cLunoTable();
    } else if (Type == eLunoVar_Func) {
        castFunc().~cLunoFunc();
    }
    Type = eLunoVar_Nil;
    Data.Int = 0;
}

inline cLunoVar& cLunoVar::operator=(const cLunoVar& a)
{
    remove();
    if (a.Type == eLunoVar_Table) {
        castTable() = a.castTable();
    } else if (a.Type == eLunoVar_Func) {
        castFunc() = a.castFunc();
    } else {
        Data.Int = a.Data.Int;
    }
    Type = a.Type;
    return *this;
}

inline cLunoVar& cLunoVar::operator=(const int& a)
{
    remove();
    Data.Int = a;
    Type = eLunoVar_Int;
    return *this;
}

inline cLunoVar& cLunoVar::operator=(const float& a)
{
    remove();
    Data.Float = a;
    Type = eLunoVar_Float;
    return *this;
}

inline cLunoVar& cLunoVar::operator=(const unsigned int& a)
{
    remove();
    Data.Index = a;
    Type = eLunoVar_Index;
    return *this;
}

inline cLunoVar& cLunoVar::operator=(const cLunoTable& a)
{
    remove();
    castTable() = a;
    Type = eLunoVar_Table;
    return *this;
}

inline cLunoVar& cLunoVar::operator=(const cLunoFunc& a)
{
    remove();
    castFunc() = a;
    Type = eLunoVar_Func;
    return *this;
}

inline cLunoVar& cLunoVar::operator+=(const cLunoVar& a)
{
    return *this = *this + a;
}

inline cLunoTableEntry::cLunoTableEntry(const cLunoVar& index, const cLunoVar& value)
{
    Index = index;
    Value = value;
    Next = 0;
}

inline void cLunoTableEntry::setIndex(const cLunoVar& index)
{
    Index = index;
}

inline void cLunoTableEntry::setValue(const cLunoVar& value)
{
    Value = value;
}

inline int cLunoVar::operator==(const cLunoVar& a) const
{
    if (a.Type == Type) {
        return Data.Int == a.Data.Int;
    }
    if (Type == eLunoVar_Float && a.Type == eLunoVar_Int) {
        return Data.Float == (float)a.Data.Int;
    }
    if (Type == eLunoVar_Int && a.Type == eLunoVar_Float) {
        return Data.Int == (int)a.Data.Float;
    }
    if (Type == eLunoVar_Index && a.Type == eLunoVar_Int) {
        return Data.Int == a.Data.Int;
    }
    return 0;
}

} // namespace luno

typedef luno::cLunoTableEntry luno_cLunoTableEntry;
typedef luno::cLunoTableData luno_cLunoTableData;
typedef luno::cLunoTable luno_cLunoTable;
RETAIL_VTABLE_ALIAS("_vt$Q24luno15cLunoTableEntry", "luno_cLunoTableEntry_vtbl")

extern void* luno_cLunoTableEntry_vtbl[];

#endif /* LUNO_LUNOTABLE_H */
