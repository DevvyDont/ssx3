#include "luno/lunotable.h"
#include "common.h"
#include "vtable.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "luno/lunofunc.h"
#include "replay/bxreplayframe.h"

//100%
INCLUDE_ASM("luno/lunotable", _$_Q24luno14cLunoTableData);
#ifdef SKIP_ASM
luno::cLunoTableData::~cLunoTableData()
{
    delete[] Entries;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", __Q24luno10cLunoTablei);
#ifdef SKIP_ASM
luno::cLunoTable::cLunoTable(int numEntries)
{
    Data = 0;
    constructTable(numEntries);
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", __Q24luno10cLunoTableRCQ24luno10cLunoTable);
#ifdef SKIP_ASM
luno::cLunoTable::cLunoTable(const cLunoTable& table)
{
    Data = table.Data;
    Data->RefCount++;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", _$_Q24luno10cLunoTable);
#ifdef SKIP_ASM
luno::cLunoTable::~cLunoTable()
{
    if (--Data->RefCount == 0) {
        destroyTable();
    }
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", constructTable__Q24luno10cLunoTablei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void luno::cLunoTable::constructTable(int numEntries)
{
    Data = new ("LunoTable", 0xA0000000, 0) cLunoTableData;
    Data->Entries = new ("TableData", 0xA0000000, 0) cLunoTableEntry[numEntries];
    Data->Modulus = numEntries - 1;
    Data->RefCount = 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("luno/lunotable", destroyTable__Q24luno10cLunoTable);
#ifdef SKIP_ASM
void luno::cLunoTable::destroyTable()
{
    delete Data;
    Data = 0;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", emptyTable__Q24luno10cLunoTable);
#ifdef SKIP_ASM
void luno::cLunoTable::emptyTable()
{
    delete[] Data->Entries;
    Data->Entries = new ("TableData", 0xA0000000, 0) cLunoTableEntry[Data->Modulus + 1];
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", __as__Q24luno10cLunoTableRCQ24luno10cLunoTable);
#ifdef SKIP_ASM
const luno::cLunoTable& luno::cLunoTable::operator=(const cLunoTable& a)
{
    if (Data != a.Data) {
        if (Data != 0) {
            if (--Data->RefCount == 0) {
                destroyTable();
            }
        }
        Data = a.Data;
        Data->RefCount++;
    }
    return *this;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", get__CQ24luno10cLunoTableUi);
#ifdef SKIP_ASM
luno::cLunoVar& luno::cLunoTable::get(unsigned int index) const
{
    cLunoTableEntry* entry = &Data->Entries[index % (unsigned int)Data->Modulus];
    if (!entry->isNil()) {
        do {
            if (entry->getIndex() == cLunoVar(index)) {
                return entry->getValue();
            }
            entry = entry->getNext();
        } while (entry != 0);
    }
    return gLunoNil;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", get__CQ24luno10cLunoTableRCQ24luno8cLunoVar);
#ifdef SKIP_ASM
luno::cLunoVar& luno::cLunoTable::get(const cLunoVar& index) const
{
    cLunoTableEntry* entry = &Data->Entries[index.Data.Index % (unsigned int)Data->Modulus];
    if (!entry->isNil()) {
        do {
            if (entry->getIndex() == index) {
                return entry->getValue();
            }
            entry = entry->getNext();
        } while (entry != 0);
    }
    return gLunoNil;
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", set__Q24luno10cLunoTableRCQ24luno8cLunoVarT1);
#ifdef SKIP_ASM
// Setting a key to nil frees its entry, except the first of a slot: that one stays, with a nil value. (The slot then
// looks empty to get, and the keys chained behind it are not found until something is set there again.)
void luno::cLunoTable::set(const cLunoVar& index, const cLunoVar& value)
{
    if (index.isNil()) {
        return;
    }
    cLunoTableEntry* entry = &Data->Entries[index.Data.Index % (unsigned int)Data->Modulus];
    if (entry->isNil()) {
        entry->setIndex(index);
        entry->setValue(value);
        return;
    }
    if (entry->getIndex() == index) {
        entry->setValue(value);
        return;
    }
    cLunoTableEntry* prev = entry;
    while ((entry = entry->getNext()) != 0) {
        if (entry->getIndex() == index) {
            entry->setValue(value);
            if (entry->isNil()) {
                prev->setNext(entry->getNext());
                delete entry;
            }
            return;
        }
        prev = entry;
    }
    if (!value.isNil()) {
        prev->setNext(new ("cLunoTableEntry", 0x20000000, 0) cLunoTableEntry(index, value));
    }
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", writeToReplayFrame__CQ24luno10cLunoTableP14cBxReplayFramePCc);
#ifdef SKIP_ASM
void luno::cLunoTable::writeToReplayFrame(cBxReplayFrame* data, const char* base) const
{
    data->write((const char*)(cLunoTableDataState*)Data, sizeof(cLunoTableDataState));
    int count = 0;
    cLunoTableEntry* entry = Data->Entries;
    for (int i = 0; i <= Data->Modulus; i++, entry++) {
        if (!entry->isNil()) {
            count++;
        }
        cLunoTableEntry* chained = entry;
        while ((chained = chained->getNext()) != 0) {
            if (!chained->isNil()) {
                count++;
            }
        }
    }
    data->write((const char*)&count, sizeof(count));
    if (count > 0) {
        cLunoTableEntry* entry = Data->Entries;
        for (int i = 0; i <= Data->Modulus; i++, entry++) {
            if (!entry->isNil()) {
                count--;
                entry->getIndex().writeToReplayFrame(data, base);
                entry->getValue().writeToReplayFrame(data, base);
            }
            cLunoTableEntry* chained = entry;
            while ((chained = chained->getNext()) != 0) {
                if (!chained->isNil()) {
                    count--;
                    chained->getIndex().writeToReplayFrame(data, base);
                    chained->getValue().writeToReplayFrame(data, base);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", readFromReplayFrame__Q24luno10cLunoTableP14cBxReplayFramePCc);
#ifdef SKIP_ASM
void luno::cLunoTable::readFromReplayFrame(cBxReplayFrame* data, const char* base)
{
    delete[] Data->Entries;
    data->read((char*)(cLunoTableDataState*)Data, sizeof(cLunoTableDataState));
    Data->Entries = new ("TableData", 0xA0000000, 0) cLunoTableEntry[Data->Modulus + 1];
    int i;
    int count;
    data->read((char*)&count, sizeof(count));
    for (i = 0; i < count; i++) {
        cLunoVar index;
        index.readFromReplayFrame(data, base);
        cLunoVar value;
        value.readFromReplayFrame(data, base);
        set(index, value);
    }
}
#endif

//100%
INCLUDE_ASM("luno/lunotable", _$_Q24luno8cLunoVar);
#ifdef SKIP_ASM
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
void luno::cLunoVar::writeToReplayFrame(cBxReplayFrame* data, const char* base) const
{
    data->write((const char*)&Type, sizeof(Type));
    if (Type == eLunoVar_Func) {
        castFunc().writeToReplayFrame(data, base);
    } else if (Type == eLunoVar_Table) {
        castTable().writeToReplayFrame(data, base);
    } else {
        data->write((const char*)&Data.Int, sizeof(Data.Int));
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("luno/lunotable", readFromReplayFrame__Q24luno8cLunoVarP14cBxReplayFramePCc);
#ifdef SKIP_ASM
static inline eLunoVarType readType(cBxReplayFrame* data)
{
    int type;
    data->read((char*)&type, sizeof(type));
    return (eLunoVarType)type;
}

void luno::cLunoVar::readFromReplayFrame(cBxReplayFrame* data, const char* base)
{
    eLunoVarType type = readType(data);
    if (type == eLunoVar_Func) {
        cLunoFunc func;
        func.readFromReplayFrame(data, base);
        *this = func;
    } else if (type == eLunoVar_Table) {
        cLunoTable table(32);
        table.readFromReplayFrame(data, base);
        *this = table;
    } else {
        Type = type;
        data->read((char*)&Data.Int, sizeof(Data.Int));
    }
}
#endif
