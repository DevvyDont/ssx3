#ifndef DIRTYSOCK_SORTLIST_H
#define DIRTYSOCK_SORTLIST_H

// DirtySock's sorted list. It keeps pointers to the users' records, whatever they are. A record's place in it is an
// item, an int that is never 0: users keep it in a hash table (dirtysock/hashtable.h) under the record's key.

#include "layout.h"

struct SortListT;
union SortListNodeT;

#ifndef __cplusplus
typedef struct SortListT SortListT;
typedef union SortListNodeT SortListNodeT;
#endif

typedef int (*SortListFilterT)(void* context, int param, void* record);             // above 0: the record passes
typedef int (*SortListSortT)(void* context, int param, void* lhs, void* rhs);       // above 0: lhs goes behind rhs

// An item (names ours). They come in blocks (SortList_grow) whose first word links the blocks and whose last is -1.
union SortListNodeT {
    union SortListNodeT* pNext;     // while it is free
    void* pRecord;                  // while it is in use
    int iWord;
};

// (names ours, from use)
struct SortListT {
    int iGrowCount;                 // 0x00 how many items to add when there is none left
    int iGrowPercent;               // 0x04 above 0: add one for each iGrowPercent / 100 items there are
    int iResort;                    // 0x08 not 0: filter and sort again at the next update
    int iChanged;                   // 0x0C not 0: a record has changed, but not its place
    int iFreeCount;                 // 0x10
    int iPassCount;                 // 0x14 the records that pass the filter; they stand first
    int iItemCount;                 // 0x18
    int iFilterParam;               // 0x1C
    void* pFilterContext;           // 0x20
    SortListFilterT pFilter;        // 0x24
    int iSortParam;                 // 0x28
    void* pSortContext;             // 0x2C
    SortListSortT pSort;            // 0x30
    int iUserWord;                  // 0x34 the owner's
    union SortListNodeT* pFree;     // 0x38
    union SortListNodeT* pBlocks;   // 0x3C
    union SortListNodeT** ppItems;  // 0x40
};

CHECK_SIZE(SortListT, 0x44);

#ifdef __cplusplus
extern "C" {
#endif
int SortList_grow(struct SortListT* list);
struct SortListT* SortList_create(int initialSize, int growCount, int growPercent);
void SortList_destroy(struct SortListT* list);
void SortList_clear(struct SortListT* list);
int SortList_add(struct SortListT* list, void* record);
void SortList_setValue(struct SortListT* list, int item, void* record);
void* SortList_getValue(struct SortListT* list, int item);
void* SortList_remove(struct SortListT* list, int item);
int SortList_getCount(struct SortListT* list);
int SortList_getPassCount(struct SortListT* list);
void* SortList_getAt(struct SortListT* list, int i);
void SortList_setSort(struct SortListT* list, void* context, int param, SortListSortT compare);
void SortList_setFilter(struct SortListT* list, void* context, int param, SortListFilterT filter);
int SortList_bumpResort(struct SortListT* list, int inc);
int SortList_bumpChanged(struct SortListT* list, int inc);
int SortList_update(struct SortListT* list);        // 0: nothing is new, 1: a record has changed, 2: sorted again
int SortList_compareItems(void* list, const void* lhs, const void* rhs);   // for LobbyUtil_mergeSort
void SortList_setUserWord(struct SortListT* list, int word);
int SortList_getUserWord(struct SortListT* list);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_SORTLIST_H
