#ifndef LUNO_LUNOTABLE_H
#define LUNO_LUNOTABLE_H
#pragma interface

// luno::cLunoTableEntry: one key / value slot of a Luno table's hash array (luno::cLunoTable's data holds an array of
// Modulus + 1 of them, allocated as "TableData" with an array cookie; collisions chain through Next). Retail gives it
// a virtual destructor, so the vptr sits after the data at +0x1C (On Tour's PSP build has the same 0x20 size, no
// vptr: its 4 bytes there are padding).
//
// Name: EA's luno::cLunoTableEntry (the July 2003 preview's linkonce sections _vt$Q24luno15cLunoTableEntry and
// _$_Q24luno15cLunoTableEntry; d:/ssx/code/source/luno/lunotable.cpp; retail's allocation tag "cLunoTableEntry"; On
// Tour's DWARF: class cLunoTableEntry, 0x20, {cLunoVar Index; cLunoVar Value; cLunoTableEntry* Next}). A real class in
// namespace luno (like RCMP's, movie/videodriver.h), with the project's flat name as a typedef; the vtable
// _vt$Q24luno15cLunoTableEntry = luno_cLunoTableEntry_vtbl (slot 1 the destructor _$_Q24luno15cLunoTableEntry, in
// luno/all_in_one_luno).
//
// Evidence tags: [O] On Tour's DWARF; [P] the preview; [R] retail code; [U] retail use.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"
#include "luno/lunovar.h"
#include "bx/memory.h"


namespace luno {

class cLunoTableEntry {
public:
    luno_cLunoVar Index;                // 0x00 [O]; [U] the dtor destroys it (cLunoVar's destructor)
    luno_cLunoVar Value;                // 0x0C [O]; [U] the dtor destroys it first
    cLunoTableEntry* Next;              // 0x18 [O]; [U] the dtor deletes the chain through it
    //   vptr 0x1C [R] luno_cLunoTableEntry_vtbl (the ctor and dtor store it) [P]

    // Inline ([R] the array news of constructTable / emptyTable / readFromReplayFrame and luno_cLunoTable_set's new
    // inline it): a nil key and value, no chain.
    cLunoTableEntry()
    {
        Index.Type = eLunoVar_Nil;
        Index.Data.Int = 0;
        Value.Type = eLunoVar_Nil;
        Value.Data.Int = 0;
        Next = 0;
    }
    virtual ~cLunoTableEntry();         // 1 g++'s own symbol _$_Q24luno15cLunoTableEntry (luno/all_in_one_luno)
    // [R] a table's Entries array (delete[], array cookie 0x10 before it) is freed with cMemMan_free.
    static void operator delete[](void* p) { cMemMan_free(p); }
};

} // namespace luno

typedef luno::cLunoTableEntry luno_cLunoTableEntry;
RETAIL_VTABLE_ALIAS("_vt$Q24luno15cLunoTableEntry", "luno_cLunoTableEntry_vtbl")

CHECK_OFFSET(luno_cLunoTableEntry, Index, 0x00);
CHECK_OFFSET(luno_cLunoTableEntry, Value, 0x0C);
CHECK_OFFSET(luno_cLunoTableEntry, Next, 0x18);
CHECK_SIZE(luno_cLunoTableEntry, 0x20);

// luno::cLunoTableData: a Luno table's shared, reference-counted hash data (On Tour class cLunoTableData, 0x14:
// RefCount 0x8, Modulus 0xC, Entries 0x10 after its base cLunoTableDataState). [R] luno_cLunoTable_constructTable
// allocates 0x14 bytes tagged "LunoTable" and stores Entries, RefCount and Modulus. A real class in namespace luno
// (like cLunoTableEntry) with the project's flat name as a typedef; [O] it has no virtuals, so no vtable. Its
// destructor is g++'s _$_Q24luno14cLunoTableData (luno/lunotable; luno_cLunoTable_destroyTable deletes the data).
// Local definitions it replaces: src/luno/lunotable.cpp's struct cLunoTable {pad[8]; refCount; modulus; nodes}.
namespace luno {

class cLunoTableData {
public:
    char unk_00[0x8];                   // 0x00 [O] the base cLunoTableDataState (its own RefCount / Modulus words); no
                                        //     retail access seen
    int RefCount;                       // 0x08 [O]; [R] constructTable 0, then 1; [U] operator= / destroyTable count it
    int Modulus;                        // 0x0C [O]; [R] constructTable n - 1; [U] get / set hash with it, emptyTable
                                        //     allocates Modulus + 1 entries
    cLunoTableEntry* Entries;           // 0x10 [O]; [R] constructTable: new cLunoTableEntry[n] ("TableData", array
                                        //     cookie); [U] the dtor and emptyTable destroy them

    ~cLunoTableData();                  // [O] g++'s own symbol _$_Q24luno14cLunoTableData (luno/lunotable)
};

} // namespace luno

typedef luno::cLunoTableData luno_cLunoTableData;

// luno::cLunoTable: a handle to shared table data (On Tour class cLunoTable, 0x4 {cLunoTableData* Data}; ctors
// cLunoTable(int numEntries) and cLunoTable(const cLunoTable&), dtor, operator=, get, set, emptyTable, ...). The retail
// methods are luno_cLunoTable_* (src/luno/lunotable.cpp); a type-4 (table) luno_cLunoVar keeps the handle in its Data
// word. A real class in namespace luno with the project's flat name as a typedef; the unit's struct cLunoTableRef
// {cLunoTable* table} is the same type. The copy constructor makes the class non-POD, so g++ 2.95 keeps a local handle
// in memory (BLKmode) - [R] luno_cLunoVar_readFromReplayFrame builds its type-4 temporary in a stack slot.
namespace luno {

class cLunoTable {
public:
    cLunoTableData* Data;               // 0x0 [O]; [U] every method goes through it (lw 0x0)

    cLunoTable() {}
    // [O] cLunoTable(int numEntries); [R] the world-script managers' local tables (8 entries) and
    // luno_cLunoVar_readFromReplayFrame's temporary (0x20).
    cLunoTable(int numEntries) __asm__("luno_cLunoTable_cLunoTable");
    cLunoTable(const cLunoTable& table) __asm__("luno_cLunoTable_cLunoTable1"); // [O]
    ~cLunoTable();                      // [O] g++'s own symbol _$_Q24luno10cLunoTable (luno/lunotable)
    static void operator delete(void* p) { operator_delete((int*)p); }

    // Methods bound to their retail symbols by asm labels ([O] On Tour's signatures; the replay base stays an int, as
    // in luno_cLunoVar's replay methods).
    void constructTable(int numEntries) __asm__("luno_cLunoTable_constructTable");
    void destroyTable() __asm__("luno_cLunoTable_destroyTable");
    void emptyTable() __asm__("luno_cLunoTable_emptyTable");
    luno_cLunoVar& get(unsigned int index) const __asm__("luno_cLunoTable_get");
    luno_cLunoVar& get(const luno_cLunoVar& index) const __asm__("luno_cLunoTable_get1");
    void set(const luno_cLunoVar& index, const luno_cLunoVar& value) __asm__("luno_cLunoTable_set");
    void writeToReplayFrame(cBxReplayFrame* stream, int base) const __asm__("luno_cLunoTable_writeToReplayFrame");
    void readFromReplayFrame(cBxReplayFrame* stream, int base) __asm__("luno_cLunoTable_readFromReplayFrame");
};

} // namespace luno

typedef luno::cLunoTable luno_cLunoTable;

CHECK_OFFSET(luno_cLunoTableData, unk_00, 0x00);
CHECK_OFFSET(luno_cLunoTableData, RefCount, 0x08);
CHECK_OFFSET(luno_cLunoTableData, Modulus, 0x0C);
CHECK_OFFSET(luno_cLunoTableData, Entries, 0x10);
CHECK_SIZE(luno_cLunoTableData, 0x14);

CHECK_OFFSET(luno_cLunoTable, Data, 0x0);
CHECK_SIZE(luno_cLunoTable, 0x4);

extern void* luno_cLunoTableEntry_vtbl[];

#endif /* LUNO_LUNOTABLE_H */
