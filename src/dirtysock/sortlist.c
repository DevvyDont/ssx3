#include "common.h"
#include "dirtysock/sortlist.h"
#include "ealib/lobbyapi.h"
#include "libc.h"

/* A sorted list's node: one word, the item's value while in use and the free-list link while free. Nodes come in
   chunks (SortList_grow): a chunk's first word links the chunks and a -1 word ends it. */
typedef union SortListNodeT {
    union SortListNodeT *pNext;
    int value;
} SortListNodeT;

typedef int (*SortListFilterT)(int context, int param, int value);

typedef int (*SortListSortT)(int context, int param, int lhs, int rhs);

/* A sorted list: 68 bytes (SortList_create). Items that pass the filter come first in pItems, sorted
   (SortList_update). */
typedef struct SortListT {
    int growCount;                  /* 0x00 nodes per grow (with growPercent, averaged with it) */
    int growPercent;                /* 0x04 when positive, a grow adds items * 100 / growPercent nodes */
    int resort;                     /* 0x08 nonzero: filter and sort again (SortList_update) */
    int changed;                    /* 0x0C */
    int freeCount;                  /* 0x10 */
    int passCount;                  /* 0x14 the items that pass the filter */
    int itemCount;                  /* 0x18 */
    int filterParam;                /* 0x1C */
    int filterContext;              /* 0x20 */
    SortListFilterT filterFn;       /* 0x24 */
    int sortParam;                  /* 0x28 */
    int sortContext;                /* 0x2C */
    SortListSortT sortFn;           /* 0x30 */
    int user;                       /* 0x34 a word for the owner (SortList_setUserWord) */
    SortListNodeT *pFree;           /* 0x38 */
    SortListNodeT *pChunks;         /* 0x3C */
    SortListNodeT **pItems;         /* 0x40 */
} SortListT;

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_grow);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int* lobbyman_alloc(int);
extern void func_0041605C(void*, void*, int);
extern void lobbyman_free(void*);
/**
 * Grows a sorted list's node pool and item array.
 *
 * The list is a 68-byte block of words: [0] grow count, [1] grow percent, [2] re-sort counter, [3] change counter, [4]
 * free nodes, [5] items passing the filter, [6] items, [7]-[9] filter param, context and function, [10]-[12] sort
 * param, context and function, [13] a user word, [14] free-node list, [15] chunk list, [16] item array.
 *
 * The number of new nodes is the grow count when the grow percent is not positive, else items * 100 / grow percent
 * (averaged with the grow count when that is set), at least 2. A "Lobby" heap chunk (lobbyman_alloc) of nodes + 2 words
 * is zeroed and linked into the chunk list ([15]); its first word is the link, its last -1, and the words between
 * become free nodes ([14], [4]). The item array is reallocated at (items + free) * 8 bytes, keeping the old pointers.
 *
 * @param list  the sorted list
 * @return the number of nodes added, or 0 when the allocation fails
 */
int SortList_grow(SortListT* list) {
    int k;
    int bytes;
    SortListNodeT* chunk;
    SortListNodeT* entry;
    SortListNodeT** itemArray;
    if (list->growPercent <= 0) {
        k = list->growCount > 0 ? list->growCount : 1;
    } else if (list->growCount == 0) {
        k = list->itemCount * 100 / list->growPercent;
    } else {
        k = (list->growCount + list->itemCount * 100 / list->growPercent) / 2;
    }
    k = k > 1 ? k : 2;
    k += 2;
    bytes = k * 4;
    chunk = (SortListNodeT*)lobbyman_alloc(bytes);
    if (!chunk) {
        return 0;
    }
    memset(chunk, 0, bytes);
    k = 1;
    chunk[0].pNext = list->pChunks;
    // A chunk is a variable-length record (bytes long), so its -1 end word has no fixed index; the address is
    // summed as an integer, the order of retail's add (every pointer form reorders it)
    *(unsigned*)(bytes + (int)chunk - 4) = 0xFFFFFFFF;
    list->pChunks = chunk;
    if (chunk[1].value == 0) {
        entry = chunk + 1;
        do {
            entry->pNext = list->pFree;
            list->pFree = entry;
            entry++;
            k++;
        } while (entry->value == 0);
    }
    list->freeCount += k - 1;
    itemArray = (SortListNodeT**)lobbyman_alloc((list->itemCount + list->freeCount) * 8);
    if (list->pItems) {
        func_0041605C(itemArray, list->pItems, list->itemCount * 4);
        lobbyman_free(list->pItems);
    }
    list->pItems = itemArray;
    return k - 1;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_compareItems);
#ifdef SKIP_ASM
/**
 * Compares two list items with the list's sort function (the adapter SortList_update sorts with).
 *
 * Calls sort function [12] with sort context [11], sort param [10] and the two items' values.
 *
 * @param list  the sorted list
 * @param lhs  the first item slot
 * @param rhs  the second item slot
 * @return the sort function's result
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_compareItems(SortListT* list, SortListNodeT** lhs, SortListNodeT** rhs) {
    return list->sortFn(list->sortContext, list->sortParam, (*lhs)->value, (*rhs)->value);
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_create);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Creates an empty sorted list with a first pool of nodes.
 *
 * The list is a 68-byte block of words: [0] grow count, [1] grow percent, [2] re-sort counter, [3] change counter, [4]
 * free nodes, [5] items passing the filter, [6] items, [7]-[9] filter param, context and function, [10]-[12] sort
 * param, context and function, [13] a user word, [14] free-node list, [15] chunk list, [16] item array.
 *
 * Allocates and zeroes the 68-byte block ("Lobby" heap), grows it once for @p initialSize items (SortList_grow), then
 * stores the grow count and grow percent for later growth.
 *
 * @param initialSize  the number of nodes to preallocate
 * @param growCount  nodes added per later growth
 * @param growPercent  growth as a percentage, or 0 to use the count
 * @return the new list, or 0 when out of memory
 */
SortListT* SortList_create(int initialSize, int growCount, int growPercent) {
    SortListT* list = (SortListT*)lobbyman_alloc(sizeof(SortListT));
    memset(list, 0, sizeof(SortListT));
    list->growCount = initialSize;
    SortList_grow(list);
    list->growCount = growCount;
    list->growPercent = growPercent;
    return list;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_destroy);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Destroys a sorted list: frees its node chunks, its item array and the list itself.
 *
 * @param list  the sorted list
 */
void SortList_destroy(SortListT* list) {
    if (list->pChunks) {
        do {
            SortListNodeT* chunk = list->pChunks;
            list->pChunks = chunk->pNext;
            lobbyman_free(chunk);
        } while (list->pChunks);
    }
    lobbyman_free(list->pItems);
    lobbyman_free(list);
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_clear);
#ifdef SKIP_ASM
/**
 * Removes every item from a sorted list.
 *
 * Returns all item nodes to the free list, adds them to the free count, clears the item and passing counts and sets the
 * re-sort counter to 1. No retail code calls it.
 *
 * @param list  the sorted list
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void SortList_clear(SortListT* list) {
    int i;
    for (i = 0; i < list->itemCount; i++) {
        SortListNodeT* item = list->pItems[i];
        item->pNext = list->pFree;
        list->pFree = item;
    }
    list->resort = 1;
    list->freeCount += list->itemCount;
    list->itemCount = 0;
    list->passCount = 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_add);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Adds a value to a sorted list as a new item.
 *
 * Takes a free node (growing the pool with SortList_grow when none is left), stores @p value in it and appends it to
 * the item array. The re-sort counter goes up when the value passes the filter (no filter function, or filter(context,
 * param, value) > 0).
 *
 * @param list  the sorted list
 * @param value  the item value
 * @return the new item, or 0 when the pool cannot grow
 */
SortListNodeT* SortList_add(SortListT* list, int value) {
    SortListNodeT* n;
    if (!list->pFree && SortList_grow(list) <= 0) {
        return 0;
    }
    n = list->pFree;
    list->pFree = n->pNext;
    n->value = value;
    list->pItems[list->itemCount] = n;
    list->itemCount++;
    list->freeCount--;
    if (!list->filterFn || list->filterFn(list->filterContext, list->filterParam, n->value) > 0) {
        list->resort++;
    }
    return n;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_setValue);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Changes a list item's value.
 *
 * The re-sort counter goes up when the old or the new value passes the filter (no filter function, or filter(context,
 * param, value) > 0).
 *
 * @param list  the sorted list
 * @param item  the item
 * @param value  its new value
 */
void SortList_setValue(SortListT* list, SortListNodeT* item, int value) {
    if (!list->filterFn || list->filterFn(list->filterContext, list->filterParam, item->value) > 0 ||
        list->filterFn(list->filterContext, list->filterParam, value) > 0) {
        list->resort++;
    }
    item->value = value;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getValue);
#ifdef SKIP_ASM
/**
 * Returns a list item's value, or 0 for a null item.
 *
 * @param list  the sorted list (unused)
 * @param item  the item
 * @return the value
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_getValue(SortListT* list, SortListNodeT* item) {
    return item ? item->value : 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_remove);
#ifdef SKIP_ASM
/**
 * Removes an item from a sorted list.
 *
 * Finds @p item in the item array; when it was one of the passing items the passing count drops and the re-sort counter
 * goes up. The later items move down and the node returns to the free list.
 *
 * @param list  the sorted list
 * @param item  the item
 * @return the item's value, or 0 when it is not in the list
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_remove(SortListT* list, SortListNodeT* item) {
    int i;
    int value;
    for (i = 0; i < list->itemCount; i++) {
        if (list->pItems[i] == item) {
            break;
        }
    }
    if (i == list->itemCount) {
        return 0;
    }
    if (i < list->passCount) {
        list->passCount--;
        list->resort++;
    }
    list->itemCount--;
    for (; i < list->itemCount; i++) {
        list->pItems[i] = list->pItems[i + 1];
    }
    value = item->value;
    item->pNext = list->pFree;
    list->pFree = item;
    list->freeCount++;
    return value;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getCount);
#ifdef SKIP_ASM
/**
 * Returns the number of items in a sorted list (word [6]).
 *
 * @param list  the sorted list
 * @return the item count
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_getCount(SortListT* list) {
    return list->itemCount;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getPassCount);
#ifdef SKIP_ASM
/**
 * Returns the number of list items that passed the filter at the last update (word [5]).
 *
 * @param list  the sorted list
 * @return the passing count
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_getPassCount(SortListT* list) {
    return list->passCount;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getAt);
#ifdef SKIP_ASM
/**
 * Returns the value of the item at an index of a sorted list.
 *
 * @param list  the sorted list
 * @param i  the index
 * @return the value, or 0 for a null list or an index out of range
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_getAt(SortListT* list, int i) {
    if (!list || i < 0 || i >= list->itemCount) {
        return 0;
    }
    return list->pItems[i]->value;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_setSort);
#ifdef SKIP_ASM
/**
 * Sets a sorted list's sort function, context and parameter.
 *
 * Sets the re-sort counter to 1 when the list has items.
 *
 * @param list  the sorted list
 * @param sortContext  the first argument passed to the sort function
 * @param sortParam  the second argument
 * @param sortFunc  the compare function (context, param, value, value)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void SortList_setSort(SortListT* list, int sortContext, int sortParam, SortListSortT sortFunc) {
    if (list->itemCount > 0) {
        list->resort = 1;
    }
    list->sortContext = sortContext;
    list->sortParam = sortParam;
    list->sortFn = sortFunc;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_setFilter);
#ifdef SKIP_ASM
/**
 * Sets a sorted list's filter function, context and parameter.
 *
 * Sets the re-sort counter to 1 when the list has items. No retail code calls it.
 *
 * @param list  the sorted list
 * @param filterContext  the first argument passed to the filter
 * @param filterParam  the second argument
 * @param filterFunc  the filter (context, param, value); above 0 keeps the item
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void SortList_setFilter(SortListT* list, int filterContext, int filterParam, SortListFilterT filterFunc) {
    if (list->itemCount > 0) {
        list->resort = 1;
    }
    list->filterContext = filterContext;
    list->filterParam = filterParam;
    list->filterFn = filterFunc;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_bumpResort);
#ifdef SKIP_ASM
/**
 * Optionally bumps a sorted list's re-sort counter and returns whether it is set.
 *
 * No retail code calls it.
 *
 * @param list  the sorted list
 * @param inc  non-zero to add 1 first
 * @return 1 when the counter is above 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_bumpResort(SortListT* list, int inc) {
    if (inc) {
        list->resort++;
    }
    return list->resort > 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_bumpChanged);
#ifdef SKIP_ASM
/**
 * Optionally bumps a sorted list's change counter and returns whether it is set.
 *
 * @param list  the sorted list
 * @param inc  non-zero to add 1 first
 * @return 1 when the counter is above 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_bumpChanged(SortListT* list, int inc) {
    if (inc) {
        list->changed++;
    }
    return list->changed > 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// (prototype from their definition at line 90)

/**
 * Brings a sorted list up to date: filters and sorts its items when they changed.
 *
 * With both counters clear it returns 0. With only the change counter set it clears it and returns 1. Otherwise it
 * moves the items that pass the filter (no filter function, or filter(context, param, value) > 0) to the front of the
 * item array (the rest after them), stores their count in [5], sorts them with LobbyUtil_mergeSort and
 * SortList_compareItems when a sort function is set, clears both counters and returns 2.
 *
 * @param list  the sorted list
 * @return 0 nothing changed, 1 changed without re-sorting, 2 re-filtered and sorted
 */
int SortList_update(SortListT* list) {
    SortListNodeT** keepOut;
    SortListNodeT** rejectOut;
    SortListNodeT** scan;
    if (list->resort + list->changed == 0) {
        return 0;
    }
    if (list->resort == 0) {
        list->changed = 0;
        return 1;
    }
    keepOut = list->pItems;
    rejectOut = keepOut + list->itemCount;
    scan = keepOut;
    if (keepOut != rejectOut) {
        do {
            if (!list->filterFn || list->filterFn(list->filterContext, list->filterParam, (*scan)->value) > 0) {
                *keepOut++ = *scan;
            } else {
                *rejectOut++ = *scan;
            }
            scan++;
        } while (scan != list->pItems + list->itemCount);
    }
    list->passCount = keepOut - list->pItems;
    scan = list->pItems + list->itemCount;
    if (scan != rejectOut) {
        do {
            *keepOut++ = *scan++;
        } while (scan != rejectOut);
    }
    list->itemCount = keepOut - list->pItems;
    if (list->sortFn) {
        LobbyUtil_mergeSort(list, list->pItems, list->passCount, 4, SortList_compareItems);
    }
    list->resort = 0;
    list->changed = 0;
    return 2;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_setUserWord);
#ifdef SKIP_ASM
/**
 * Stores a user word in a sorted list (word [13]).
 *
 * @param list  the sorted list
 * @param value  the word
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void SortList_setUserWord(SortListT* list, int value) {
    list->user = value;
}

#endif

//100%
INCLUDE_ASM("dirtysock/sortlist", SortList_getUserWord);
#ifdef SKIP_ASM
/**
 * Returns the user word of a sorted list (word [13]).
 *
 * @param list  the sorted list
 * @return the word
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int SortList_getUserWord(SortListT* list) {
    return list->user;
}

#endif
