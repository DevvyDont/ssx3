#include "common.h"
#include "dirtysock/dirtymem.h"
#include "dirtysock/lobbyutil.h"
#include "dirtysock/sortlist.h"
#include "libc.h"

// DirtySock's sorted list (dirtysock/sortlist.h). Most of these functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_grow);
#ifdef SKIP_ASM
// Adds free items, and room for them in the list. Returns how many, 0 when there is no memory.
int SortList_grow(SortListT* list) {
    int count;
    int size;
    SortListNodeT* block;
    SortListNodeT* node;
    SortListNodeT** items;

    if (list->iGrowPercent <= 0) {
        count = list->iGrowCount > 0 ? list->iGrowCount : 1;
    } else if (list->iGrowCount == 0) {
        count = list->iItemCount * 100 / list->iGrowPercent;
    } else {
        count = (list->iGrowCount + list->iItemCount * 100 / list->iGrowPercent) / 2;
    }
    count = count > 1 ? count : 2;
    count += 2;     // the link and the end
    size = count * sizeof(SortListNodeT);
    block = lobbyman_alloc(size);
    if (!block) {
        return 0;
    }
    memset(block, 0, size);
    count = 1;
    block[0].pNext = list->pBlocks;
    // block[count - 1] adds in another order than retail.
    *(unsigned int*)(size + (int)block - 4) = 0xFFFFFFFF;
    list->pBlocks = block;
    if (block[1].iWord == 0) {
        node = block + 1;
        do {
            node->pNext = list->pFree;
            list->pFree = node;
            node++;
            count++;
        } while (node->iWord == 0);
    }
    list->iFreeCount += count - 1;
    // Twice the size: SortList_update puts the records that don't pass behind the others.
    items = lobbyman_alloc((list->iItemCount + list->iFreeCount) * 2 * sizeof(SortListNodeT*));
    if (list->ppItems) {
        memcopy(items, list->ppItems, list->iItemCount * sizeof(SortListNodeT*));
        lobbyman_free(list->ppItems);
    }
    list->ppItems = items;
    return count - 1;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_compareItems);
#ifdef SKIP_ASM
// What the merge sort calls for two places in ppItems.
int SortList_compareItems(void* context, const void* lhs, const void* rhs) {
    SortListT* list = context;

    return list->pSort(list->pSortContext, list->iSortParam, (*(SortListNodeT**)lhs)->pRecord,
                       (*(SortListNodeT**)rhs)->pRecord);
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_create);
#ifdef SKIP_ASM
SortListT* SortList_create(int initialSize, int growCount, int growPercent) {
    SortListT* list = lobbyman_alloc(sizeof(SortListT));

    memset(list, 0, sizeof(SortListT));
    list->iGrowCount = initialSize;
    SortList_grow(list);
    list->iGrowCount = growCount;
    list->iGrowPercent = growPercent;
    return list;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_destroy);
#ifdef SKIP_ASM
void SortList_destroy(SortListT* list) {
    while (list->pBlocks) {
        SortListNodeT* block = list->pBlocks;
        list->pBlocks = block->pNext;
        lobbyman_free(block);
    }
    lobbyman_free(list->ppItems);
    lobbyman_free(list);
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_clear);
#ifdef SKIP_ASM
void SortList_clear(SortListT* list) {
    int i;

    for (i = 0; i < list->iItemCount; i++) {
        SortListNodeT* node = list->ppItems[i];
        node->pNext = list->pFree;
        list->pFree = node;
    }
    list->iResort = 1;
    list->iFreeCount += list->iItemCount;
    list->iItemCount = 0;
    list->iPassCount = 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_add);
#ifdef SKIP_ASM
// Returns the record's item, 0 when there is no memory.
int SortList_add(SortListT* list, void* record) {
    SortListNodeT* node;

    if (!list->pFree && SortList_grow(list) <= 0) {
        return 0;
    }
    node = list->pFree;
    list->pFree = node->pNext;
    node->pRecord = record;
    list->ppItems[list->iItemCount] = node;
    list->iItemCount++;
    list->iFreeCount--;
    if (!list->pFilter || list->pFilter(list->pFilterContext, list->iFilterParam, node->pRecord) > 0) {
        list->iResort++;
    }
    return (int)node;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_setValue);
#ifdef SKIP_ASM
// Puts another record in an item's place, or the same one after a change.
void SortList_setValue(SortListT* list, int item, void* record) {
    SortListNodeT* node = (SortListNodeT*)item;

    if (!list->pFilter || list->pFilter(list->pFilterContext, list->iFilterParam, node->pRecord) > 0 ||
        list->pFilter(list->pFilterContext, list->iFilterParam, record) > 0) {
        list->iResort++;
    }
    node->pRecord = record;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getValue);
#ifdef SKIP_ASM
void* SortList_getValue(SortListT* list, int item) {
    return item ? ((SortListNodeT*)item)->pRecord : 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_remove);
#ifdef SKIP_ASM
// Returns the record, for the caller to free.
void* SortList_remove(SortListT* list, int item) {
    SortListNodeT* node = (SortListNodeT*)item;
    int i;
    void* record;

    for (i = 0; i < list->iItemCount; i++) {
        if (list->ppItems[i] == node) {
            break;
        }
    }
    if (i == list->iItemCount) {
        return 0;
    }
    if (i < list->iPassCount) {
        list->iPassCount--;
        list->iResort++;
    }
    list->iItemCount--;
    for (; i < list->iItemCount; i++) {
        list->ppItems[i] = list->ppItems[i + 1];
    }
    record = node->pRecord;
    node->pNext = list->pFree;
    list->pFree = node;
    list->iFreeCount++;
    return record;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getCount);
#ifdef SKIP_ASM
int SortList_getCount(SortListT* list) {
    return list->iItemCount;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getPassCount);
#ifdef SKIP_ASM
int SortList_getPassCount(SortListT* list) {
    return list->iPassCount;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getAt);
#ifdef SKIP_ASM
// The record that stands at i, in the order of the last update.
void* SortList_getAt(SortListT* list, int i) {
    if (!list || i < 0 || i >= list->iItemCount) {
        return 0;
    }
    return list->ppItems[i]->pRecord;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_setSort);
#ifdef SKIP_ASM
void SortList_setSort(SortListT* list, void* context, int param, SortListSortT compare) {
    if (list->iItemCount > 0) {
        list->iResort = 1;
    }
    list->pSortContext = context;
    list->iSortParam = param;
    list->pSort = compare;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_setFilter);
#ifdef SKIP_ASM
void SortList_setFilter(SortListT* list, void* context, int param, SortListFilterT filter) {
    if (list->iItemCount > 0) {
        list->iResort = 1;
    }
    list->pFilterContext = context;
    list->iFilterParam = param;
    list->pFilter = filter;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_bumpResort);
#ifdef SKIP_ASM
// Returns whether the next update sorts; inc makes it.
int SortList_bumpResort(SortListT* list, int inc) {
    if (inc) {
        list->iResort++;
    }
    return list->iResort > 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_bumpChanged);
#ifdef SKIP_ASM
// Returns whether the next update reports a change; inc makes it.
int SortList_bumpChanged(SortListT* list, int inc) {
    if (inc) {
        list->iChanged++;
    }
    return list->iChanged > 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_update);
#ifdef SKIP_ASM
// Brings the records that pass the filter to the front and sorts them.
int SortList_update(SortListT* list) {
    SortListNodeT** pass;
    SortListNodeT** reject;
    SortListNodeT** scan;

    if (list->iResort + list->iChanged == 0) {
        return 0;
    }
    if (list->iResort == 0) {
        list->iChanged = 0;
        return 1;
    }
    pass = list->ppItems;
    reject = pass + list->iItemCount;
    for (scan = pass; scan != list->ppItems + list->iItemCount; scan++) {
        if (!list->pFilter || list->pFilter(list->pFilterContext, list->iFilterParam, (*scan)->pRecord) > 0) {
            *pass++ = *scan;
        } else {
            *reject++ = *scan;
        }
    }
    list->iPassCount = pass - list->ppItems;
    for (scan = list->ppItems + list->iItemCount; scan != reject;) {
        *pass++ = *scan++;
    }
    list->iItemCount = pass - list->ppItems;
    if (list->pSort) {
        LobbyUtil_mergeSort(list, list->ppItems, list->iPassCount, sizeof(SortListNodeT*), SortList_compareItems);
    }
    list->iResort = 0;
    list->iChanged = 0;
    return 2;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_setUserWord);
#ifdef SKIP_ASM
void SortList_setUserWord(SortListT* list, int word) {
    list->iUserWord = word;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getUserWord);
#ifdef SKIP_ASM
int SortList_getUserWord(SortListT* list) {
    return list->iUserWord;
}

#endif
