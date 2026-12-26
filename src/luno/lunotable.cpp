#include "vtable.h"
#include "common.h"
#include "luno/lunotable.h"
#include "luno/lunofunc.h"
#include "replay/bxreplayframe.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
#include "luno/lunotable_shared.h"
#endif

// Table reference: the Data word of a type-4 (table) value (luno_cLunoTable's layout).
struct cLunoTableRef {
    luno_cLunoTableData* table;
};

extern "C" void destroyTable__Q24luno10cLunoTable(cLunoTableRef* ref);

//100%
INCLUDE_ASM("luno/lunotable", _$_Q24luno14cLunoTableData);
#ifdef SKIP_ASM
/**
 * Destroys a Luno table's shared data: every entry of its entry array, then the array.
 *
 * When the entry array (+0x10, On Tour Entries) exists, delete[] runs each entry's virtual destructor (slot 1, flags 0)
 * from the last to the first (the count sits in the array's 0x10-byte allocation header) and frees the block with
 * cMemMan_free. luno::cLunoTable::destroyTable deletes the data once the last reference goes.
 */
luno::cLunoTableData::~cLunoTableData()
{
    delete[] Entries;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", __Q24luno10cLunoTablei);
#ifdef SKIP_ASM
/**
 * Constructs a Luno table handle holding a new table with room for @p numEntries entries.
 *
 * Clears the data pointer, then creates the table (constructTable).
 *
 * @param numEntries  the number of entry slots
 */
luno::cLunoTable::cLunoTable(int numEntries)
{
    Data = 0;
    constructTable(numEntries);
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", __Q24luno10cLunoTableRCQ24luno10cLunoTable);
#ifdef SKIP_ASM
/**
 * Copies a Luno table handle: shares the source's table data and adds a reference to it.
 *
 * @param table  the handle to copy
 */
luno::cLunoTable::cLunoTable(const cLunoTable& table)
{
    luno_cLunoTableData* data = table.Data;
    Data = data;
    data->RefCount++;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", _$_Q24luno10cLunoTable);
#ifdef SKIP_ASM
/**
 * Destroys a Luno table handle, releasing the shared table when this was its last reference.
 *
 * Decrements the table's RefCount; at zero destroyTable() deletes the table and clears the pointer.
 */
luno::cLunoTable::~cLunoTable()
{
    if (--Data->RefCount == 0) {
        destroyTable();
    }
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void luno_cLunoTable__cLunoTable(luno::cLunoTable* self, int flags) __asm__("_$_Q24luno10cLunoTable");
extern "C" void luno_cLunoTable__cLunoTable(luno::cLunoTable* self, int flags)
{
    self->luno::cLunoTable::~cLunoTable();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("luno/lunotable", constructTable__Q24luno10cLunoTablei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: the game's operator new is cMemMan_alloc(size, tag, flags, 0); bound by asm label
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

/**
 * Creates a Luno script table with room for @p n nodes and points the handle at it.
 *
 * Allocates the table ("LunoTable") and its node array ("TableData"); the modulus is set to n - 1 and the
 * reference count to 1.
 *
 * @param n    the number of node slots (the modulus n - 1 suggests a power of two)
 */
void luno::cLunoTable::constructTable(int n)
{
    luno_cLunoTableData* newTable = (luno_cLunoTableData*)new ("LunoTable", 0xA0000000, 0) luno_cLunoTableData;
    luno_cLunoTableEntry** slot = &newTable->Entries;
    newTable->Entries = 0;
    newTable->RefCount = 0;
    newTable->Modulus = 0;
    Data = newTable;
    *slot = new ("TableData", 0xA0000000, 0) luno_cLunoTableEntry[n];
    Data->Modulus = n - 1;
    Data->RefCount = 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("luno/lunotable", destroyTable__Q24luno10cLunoTable);
#ifdef SKIP_ASM
/**
 * Destroys the table data the handle points at and clears the handle.
 *
 * Deletes the data (luno::cLunoTableData's destructor, which also frees it) when there is one, then sets the handle to
 * null. luno::cLunoTable::operator= and the destructor call it when the reference count drops to 0.
 */
void luno::cLunoTable::destroyTable()
{
    delete Data;
    Data = 0;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", emptyTable__Q24luno10cLunoTable);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label


/**
 * Empties a Luno table: destroys every entry of its array and allocates a fresh array of empty entries.
 *
 * The old entries (0x20 bytes: key, value, chain link +0x18, vtable luno_cLunoTableEntry_vtbl at +0x1C) are destroyed through their
 * virtual destructor (slot 1) from the last to the first and the block (count in its 0x10-byte header) is freed. The
 * new array has modulus (+0xC) + 1 nil entries, allocated with operator_new__FUi tagged "TableData", flags 0xA0000000.
 * Called by cWScriptMan::readFromReplayFrame.
 */
void luno::cLunoTable::emptyTable()
{
    delete[] Data->Entries;
    luno_cLunoTableEntry** slot = &Data->Entries;
    *slot = new ("TableData", 0xA0000000, 0) luno_cLunoTableEntry[Data->Modulus + 1];
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", __as__Q24luno10cLunoTableRCQ24luno10cLunoTable);
#ifdef SKIP_ASM
/**
 * Assigns one Luno table handle to another: shares the other's table data, releasing the old data on its last
 * reference.
 *
 * Does nothing when both already share the data. Otherwise it decrements the old data's reference count (+0x8) and
 * destroys it with luno::cLunoTable::destroyTable at 0, then takes @p other's data and increments its count. Used by
 * luno::cLunoTable::set, cLunoVM::execute and luno::cLunoVar::readFromReplayFrame.
 *
 * @param other  the handle to copy from
 * @return @p self
 */
extern "C" cLunoTableRef* lunoTableAssign(cLunoTableRef* self, cLunoTableRef* other)
    __asm__("__as__Q24luno10cLunoTableRCQ24luno10cLunoTable");
extern "C" cLunoTableRef* lunoTableAssign(cLunoTableRef* self, cLunoTableRef* other)
{
    if (self->table != other->table) {
        if (self->table != 0) {
            if (--self->table->RefCount == 0) {
                destroyTable__Q24luno10cLunoTable(self);
            }
        }
        self->table = other->table;
        self->table->RefCount++;
    }
    return self;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", get__CQ24luno10cLunoTableUi);
#ifdef SKIP_ASM
static inline int lunoKeyEquals_50E0(const luno_cLunoVar* a, const luno_cLunoVar* b)
{
    if (b->Type == a->Type) {
        return a->Data.Int == b->Data.Int;
    }
    if (a->Type == eLunoVar_Float && b->Type == eLunoVar_Int) {
        return a->Data.Float == (float)b->Data.Int;
    }
    if (a->Type == eLunoVar_Int && b->Type == eLunoVar_Float) {
        return a->Data.Int == (int)b->Data.Float;
    }
    if (a->Type == eLunoVar_Index && b->Type == eLunoVar_Int) {
        return a->Data.Int == b->Data.Int;
    }
    return 0;
}

/**
 * Looks up integer key @p index in a Luno table and returns the value stored under it, or luno_gLunoNil.
 *
 * Starts at hash bucket index % modulus of the table's node array and follows the chain (+0x18) while the bucket is in
 * use. Each node key is compared with a temporary index key (type 3): equal types compare the words, a float key (type
 * 2) matches an int (type 1) by value, and an index matches an int; the temporary is destroyed after each
 * comparison.
 *
 * @param index  the integer key
 * @return the node's value, or luno_gLunoNil when absent
 */
luno_cLunoVar& luno::cLunoTable::get(unsigned int index) const
{
    luno_cLunoTableData* hashTable = Data;
    luno_cLunoTableEntry* n = hashTable->Entries + index % (unsigned int)hashTable->Modulus;
    if (n->Value.Type != 0) {
        do {
            int eq;
            {
                luno_cLunoVar key;
                key.Type = eLunoVar_Index;
                *(int*)key.castIndex() = index;
                eq = lunoKeyEquals_50E0(&n->Index, &key);
            }
            if (eq) {
                return n->Value;
            }
            n = n->Next;
        } while (n != 0);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", get__CQ24luno10cLunoTableRCQ24luno8cLunoVar);
#ifdef SKIP_ASM
static inline int lunoKeyEquals(const luno_cLunoVar* a, const luno_cLunoVar* b)
{
    if (b->Type == a->Type) {
        return a->Data.Int == b->Data.Int;
    }
    if (a->Type == eLunoVar_Float && b->Type == eLunoVar_Int) {
        return a->Data.Float == (float)b->Data.Int;
    }
    if (a->Type == eLunoVar_Int && b->Type == eLunoVar_Float) {
        return a->Data.Int == (int)b->Data.Float;
    }
    if (a->Type == eLunoVar_Index && b->Type == eLunoVar_Int) {
        return a->Data.Int == b->Data.Int;
    }
    return 0;
}

/**
 * Looks a key value up in a Luno table and returns a reference to its value, or to luno_gLunoNil when absent.
 *
 * Hashes the key's first word modulo the modulus (+0xC) into the entry array (+0x10). An empty bucket head (value type
 * 0) means absent; otherwise it walks the chain (+0x18) comparing keys: equal types compare the first word, a stored
 * float key matches an int key by value, a stored int key matches a float key truncated, and a stored index key (type
 * 3) matches an int key with the same word. Quirk: the hash uses the raw word, so an int and a float key of the same
 * number usually land in different buckets and the cross-type matches rarely apply. Used by cWScriptMan::isFunc,
 * cWScriptMan::runFunc and cLunoVM::execute.
 *
 * @param index  the key value
 * @return the stored value, or luno_gLunoNil
 */
luno_cLunoVar& luno::cLunoTable::get(const luno_cLunoVar& index) const
{
    luno_cLunoTableData* hashTable = Data;
    luno_cLunoTableEntry* n = hashTable->Entries + index.Data.Index % (unsigned int)hashTable->Modulus;
    if (n->Value.Type != 0) {
        do {
            if (lunoKeyEquals(&n->Index, &index)) {
                return n->Value;
            }
            n = n->Next;
        } while (n != 0);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", set__Q24luno10cLunoTableRCQ24luno8cLunoVarT1);
#ifdef SKIP_ASM
// PORT: the game's operator new is cMemMan_alloc(size, tag, flags, 0); bound by asm label

// luno_cLunoVar::operator= (inline Clear of the destination, then copy by type)
#define LUNO_ASSIGN_SET(D, S)                                                   \
    {                                                                           \
        luno_cLunoVar* dest = &(D);                                             \
        if ((D).Type == eLunoVar_Table) {                                       \
            dest->castTable().~cLunoTable();                                    \
        }                                                                       \
        dest->Type = 0;                                                         \
        (D).Data.Int = 0;                                                       \
        if ((S)->Type == eLunoVar_Table) {                                      \
            lunoTableAssign((cLunoTableRef*)dest, (cLunoTableRef*)(S)); \
        } else if ((S)->Type == eLunoVar_Func) {                                \
            (D).Data = (S)->Data;                                               \
        } else {                                                                \
            (D).Data.Int = (S)->Data.Int;                                       \
        }                                                                       \
        dest->Type = (S)->Type;                                                 \
    }

static inline int lunoKeyEquals_set(const luno_cLunoVar* a, const luno_cLunoVar* b)
{
    if (b->Type == a->Type) {
        return a->Data.Int == b->Data.Int;
    }
    if (a->Type == eLunoVar_Float && b->Type == eLunoVar_Int) {
        return a->Data.Float == (float)b->Data.Int;
    }
    if (a->Type == eLunoVar_Int && b->Type == eLunoVar_Float) {
        return a->Data.Int == (int)b->Data.Float;
    }
    if (a->Type == eLunoVar_Index && b->Type == eLunoVar_Int) {
        return a->Data.Int == b->Data.Int;
    }
    return 0;
}

/**
 * Stores a value under a key in a Luno script table; a nil key does nothing.
 *
 * The key's first word modulo the table size picks the bucket. An empty bucket head, or one with an equal
 * key, takes the value directly. A matching chained entry gets the new value and is unlinked and deleted if
 * that value is nil. A new key with a non-nil value is appended to the chain in a new luno::cLunoTableEntry.
 *
 * @param index  the key value
 * @param value  the value to store (nil removes a chained entry)
 */
void luno::cLunoTable::set(const luno_cLunoVar& index, const luno_cLunoVar& value)
{
    if (index.Type == eLunoVar_Nil) {
        return;
    }
    luno_cLunoTableData* lunoTable = Data;
    luno_cLunoTableEntry* n = &lunoTable->Entries[index.Data.Index % (unsigned int)lunoTable->Modulus];
    if (n->Value.Type == eLunoVar_Nil) {
        LUNO_ASSIGN_SET(n->Index, &index)
        LUNO_ASSIGN_SET(n->Value, &value)
        return;
    }
    if (lunoKeyEquals_set(&n->Index, &index)) {
        LUNO_ASSIGN_SET(n->Value, &value)
        return;
    }
    luno_cLunoTableEntry* prev = n;
    for (n = n->Next; n != 0; n = n->Next) {
        if (lunoKeyEquals_set(&n->Index, &index)) {
            {
                luno_cLunoVar* dest = &n->Value;
                if (n->Value.Type == eLunoVar_Table) {
                    dest->castTable().~cLunoTable();
                }
                dest->Type = 0;
                // Expanded Clear(); the do/while(0) is the original macro's wrapper (changes scheduling).
                do {
                    n->Value.Data.Int = 0;
                } while (0);
                if (value.Type == eLunoVar_Table) {
                    lunoTableAssign((cLunoTableRef*)dest, (cLunoTableRef*)&value);
                } else if (value.Type == eLunoVar_Func) {
                    n->Value.Data = value.Data;
                } else {
                    n->Value.Data.Int = value.Data.Int;
                }
                dest->Type = value.Type;
            }
            if (n->Value.Type == eLunoVar_Nil) {
                prev->Next = n->Next;
                delete n;
            }
            return;
        }
        prev = n;
    }
    if (value.Type != 0) {
        // On Tour's cLunoTableEntry(index, value), inlined as retail does: nil members and the vptr, the two
        // assignments, then Next. Written as a real `new` with an inline ctor, g++ keeps the allocation and the ctor's
        // this in two registers (one more saved register), so the construction stays spelled out.
#if RETAIL_VTABLES
        luno_cLunoTableEntry* entry =
            (luno_cLunoTableEntry*)operator new(sizeof(luno_cLunoTableEntry), "cLunoTableEntry", 0x20000000, 0);
        entry->Value.Type = 0;
        entry->Value.Data.Int = 0;
        VPTR_OF(luno_cLunoTableEntry, entry) = luno_cLunoTableEntry_vtbl;
        entry->Index.Type = 0;
        entry->Index.Data.Int = 0;
#else
        luno_cLunoTableEntry* entry = new ("cLunoTableEntry", 0x20000000, 0) luno_cLunoTableEntry;
#endif /* RETAIL_VTABLES */
        LUNO_ASSIGN_SET(entry->Index, &index)
        LUNO_ASSIGN_SET(entry->Value, &value)
        entry->Next = 0;
        prev->Next = entry;
    }
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", writeToReplayFrame__CQ24luno10cLunoTableP14cBxReplayFramePCc);
#ifdef SKIP_ASM
extern "C" void writeToReplayFrame__CQ24luno8cLunoVarP14cBxReplayFramePCc(
        luno_cLunoVar* self, cBxReplayFrame* stream, int base);

/**
 * Writes a Luno table to a replay frame: the data's first 8 bytes, the number of used entries, then each one's key and
 * value.
 *
 * Counts the entries whose value type is non-zero over all modulus + 1 array slots and their chains (+0x18), writes the
 * count (4 bytes, write virtual slot 1), then writes key and value of each used entry with
 * luno::cLunoVar::writeToReplayFrame (pointers relative to @p base). luno::cLunoTable::readFromReplayFrame reads it
 * back.
 * Called by luno::cLunoVar::writeToReplayFrame for type 4, cWScriptProcess::writeToReplayFrame and
 * cWScriptMan::writeToReplayFrame.
 *
 * @param stream  the replay frame to write to
 * @param base  the address pointers are stored relative to
 */
void luno::cLunoTable::writeToReplayFrame(cBxReplayFrame* stream, int base) const
{
    stream->write((const char*)Data, 8);
    int cnt = 0;
    luno_cLunoTableData* hashTable = Data;
    luno_cLunoTableEntry* n = hashTable->Entries;
    for (int i = 0; i <= hashTable->Modulus; i++) {
        if (n->Value.Type != 0) {
            cnt++;
        }
        luno_cLunoTableEntry* next = n + 1;
        for (luno_cLunoTableEntry* chainNode = n->Next; chainNode != 0; chainNode = chainNode->Next) {
            if (chainNode->Value.Type != 0) {
                cnt++;
            }
        }
        n = next;
    }
    stream->write((const char*)&cnt, 4);
    if (cnt > 0) {
        luno_cLunoTableEntry* n = Data->Entries;
        for (int i = 0; i <= Data->Modulus; i++) {
            luno_cLunoVar* nodeValue = &n->Value;
            if (n->Value.Type != 0) {
                cnt--;
                n->Index.writeToReplayFrame(stream, base);
                nodeValue->writeToReplayFrame(stream, base);
            }
            luno_cLunoTableEntry* next = n + 1;
            for (luno_cLunoTableEntry* chainNode = n->Next; chainNode != 0; chainNode = chainNode->Next) {
                luno_cLunoVar* mv = &chainNode->Value;
                if (chainNode->Value.Type != 0) {
                    cnt--;
                    chainNode->Index.writeToReplayFrame(stream, base);
                    mv->writeToReplayFrame(stream, base);
                }
            }
            n = next;
        }
    }
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", readFromReplayFrame__Q24luno10cLunoTableP14cBxReplayFramePCc);
#ifdef SKIP_ASM
extern "C" void readFromReplayFrame__Q24luno8cLunoVarP14cBxReplayFramePCc(
        luno_cLunoVar* self, cBxReplayFrame* stream, int base);


/**
 * Rebuilds a Luno table from a replay frame, replacing its current contents.
 *
 * Destroys and frees the old node array, reads the table header (8 bytes) through the frame's read method,
 * allocates modulus + 1 empty nodes, then reads an entry count and that many key/value pairs
 * (luno::cLunoVar::readFromReplayFrame) and stores each pair with luno::cLunoTable::set().
 *
 * @param stream  the replay frame to read from (On Tour cBxReplayFrame*)
 * @param base    passed through to the value reader (On Tour: const char* base)
 */
void luno::cLunoTable::readFromReplayFrame(cBxReplayFrame* stream, int base)
{
    delete[] Data->Entries;
    stream->read((char*)Data, 8);
    luno_cLunoTableEntry** slot = &Data->Entries;
    *slot = new ("TableData", 0xA0000000, 0) luno_cLunoTableEntry[Data->Modulus + 1];
    int i;
    int cnt;
    stream->read((char*)&cnt, 4);
    for (i = 0; i < cnt; i++) {
        luno_cLunoVar key;
        key.Type = eLunoVar_Nil;
        key.Data.Int = 0;
        key.readFromReplayFrame(stream, base);
        luno_cLunoVar val;
        val.Type = eLunoVar_Nil;
        val.Data.Int = 0;
        val.readFromReplayFrame(stream, base);
        set(key, val);
    }
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", _$_Q24luno8cLunoVar);
#ifdef SKIP_ASM
/**
 * Destroys a Luno variable, releasing its table handle when it holds a table.
 *
 * A variable of type eLunoVar_Table destroys its handle (cLunoTable's destructor); the type is then reset to
 * eLunoVar_Nil.
 */
luno::cLunoVar::~cLunoVar()
{
    if (Type == eLunoVar_Table) {
        castTable().~cLunoTable();
    }
    Type = eLunoVar_Nil;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("luno/lunotable", writeToReplayFrame__CQ24luno8cLunoVarP14cBxReplayFramePCc);
#ifdef SKIP_ASM
/**
 * Saves a Luno value into a replay frame.
 *
 * Writes the 4-byte type through the stream's slot 1, then the payload: type 5 (eLunoVar_Func, a function value)
 * with luno_cLunoFunc::writeToReplayFrame, type 4 (table) with luno::cLunoTable::writeToReplayFrame, anything else
 * as one
 * 4-byte word. luno::cLunoVar::readFromReplayFrame() is the inverse.
 *
 * @param stream  the replay frame
 * @param base  the base address string pointers are stored relative to
 */
void luno_cLunoVar::writeToReplayFrame(cBxReplayFrame* stream, int base)
{
    stream->write((const char*)&Type, 4);
    if (Type == eLunoVar_Func) {
        ((luno_cLunoFunc*)this)->writeToReplayFrame(stream, base);
    } else if (Type == eLunoVar_Table) {
        castTable().writeToReplayFrame(stream, base);
    } else {
        stream->write((const char*)this, 4);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("luno/lunotable", readFromReplayFrame__Q24luno8cLunoVarP14cBxReplayFramePCc);
#ifdef SKIP_ASM
static inline int lunoReadInt_225CA0(cBxReplayFrame* stream)
{
    int v;
    stream->read((char*)&v, 4);
    return v;
}

/**
 * Restores a Luno value from a replay frame.
 *
 * Reads the type word. Type 5 (eLunoVar_Func) reads the function value (luno_cLunoFunc::readFromReplayFrame); type 4
 * reads a whole table into a temporary (a 0x20-entry cLunoTable + luno::cLunoTable::readFromReplayFrame) and copies
 * it in (luno::cLunoTable::operator=); otherwise it reads one 4-byte word. A table this value held before is released
 * first (cLunoTable's destructor).
 *
 * @param stream  the replay frame
 * @param base  the base address string pointers are relative to
 */
void luno_cLunoVar::readFromReplayFrame(cBxReplayFrame* stream, int base)
{
    int type = lunoReadInt_225CA0(stream);
    if (type == eLunoVar_Func) {
        luno_cLunoFunc pair;
        (*(int*)&pair.Chunk) = 0;
        pair.FuncNum = 0;
        pair.readFromReplayFrame(stream, (const char*)base);
        if (Type == eLunoVar_Table) {
            castTable().~cLunoTable();
        }
        Type = eLunoVar_Nil;
        Data.Int = 0;
        *(luno_cLunoFunc*)this = pair;
        Type = type;
    } else if (type == eLunoVar_Table) {
        luno_cLunoTable ref(0x20);
        ref.readFromReplayFrame(stream, base);
        if (Type == type) {
            castTable().~cLunoTable();
        }
        Type = eLunoVar_Nil;
        Data.Int = 0;
        lunoTableAssign((cLunoTableRef*)this, (cLunoTableRef*)&ref);
        Type = type;
    } else {
        Type = type;
        stream->read((char*)this, 4);
    }
}
#endif
