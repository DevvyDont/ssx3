#include "common.h"
#include "eevarargs.h"
#include "seg/buddyapi.h"
#include "dirtysock/sortlist.h"
#include "dirtysock/tags.h"
#include "ealib/lobbyapi.h"
#include "ealib/ustr.h"
#include "libc.h"
#include "seg/dirtynet.h"

/* The Lobby library's sorted list and hash table (names ours, from use). */

/* A sorted list's node: one word, the item's value while in use and the free-list link while free. Nodes come in
   chunks (SortList_grow): a chunk's first word links the chunks and a -1 word ends it. */
typedef union SortListNodeT {
    union SortListNodeT *pNext;
    int value;
} SortListNodeT;

typedef int (*SortListFilterT)(int context, int param, int value);
typedef int (*SortListSortT)(int context, int param, int lhs, int rhs);

/* A sorted list: 68 bytes (SortList_create). Items that pass the filter come first in pItems, sorted (SortList_update). */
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

/* A hash table entry (12 bytes). Its key is a string or an integer, by the functions used. Entries come in chunks
   (HashTable_addNodes) whose first entry links the chunks. */
typedef struct HashNodeT {
    struct HashNodeT *pNext;        /* 0x0 */
    int value;                      /* 0x4 */
    union {
        char *name;                 /* the string tables' key (HashTable_addString) */
        int id;                     /* the integer tables' key (HashTable_addInt) */
    } key;                          /* 0x8 */
} HashNodeT;

typedef int (*HashCompareT)(char *lhs, char *rhs);

/* A hash table: 36 bytes (HashTable_create). */
typedef struct HashTableT {
    int count;                      /* 0x00 */
    int drainBucket;                /* 0x04 HashTable_takeAny's bucket cursor */
    int iterBucket;                 /* 0x08 HashTable_next's bucket cursor (HashTable_rewind resets it) */
    HashNodeT *pIterNode;           /* 0x0C HashTable_next's next entry */
    int bucketCount;                /* 0x10 */
    HashNodeT **pBuckets;           /* 0x14 */
    HashNodeT *pChunks;             /* 0x18 */
    HashNodeT *pFree;               /* 0x1C */
    HashCompareT compareFn;         /* 0x20 the string key compare (HashTable_compareKeys by default) */
} HashTableT;

/* A code point range of an 8-bit translation table (Utf8_toByteString walks a list of them, ended by last == 0). */
typedef struct Utf8RangeT {
    unsigned int first;             /* 0x0 */
    unsigned int last;              /* 0x4 */
    unsigned char *map;             /* 0x8 the 8-bit codes from first on (0xFF: none) */
} Utf8RangeT;

//100%
INCLUDE_ASM("seg/seg_2EEF50", LobbyUtil_compareTagText);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned char cDirtysock_tag_upperTable[];
/**
 * Compares two tag strings without regard to case; either may be quoted.
 *
 * A string that starts with " or ' ends at the matching quote, an unquoted one at the first control character (below
 * 0x20). Characters are compared through the upper-case table cDirtysock_tag_upperTable. No retail code calls it.
 *
 * @param leftText  the first string
 * @param rightText  the second string (not checked for null)
 * @return -1 when @p leftText is null or empty, else the difference of the first differing characters (0 when equal)
 */
int LobbyUtil_compareTagText(char *leftText, char *rightText) {
    unsigned qa, qb;
    unsigned ca, cb;
    if (leftText == 0 || *leftText == 0) return -1;
    if (*leftText == '"' || *leftText == '\'') {
        qa = *(unsigned char *)leftText;
        leftText++;
    } else {
        qa = 0;
    }
    if (*rightText == '"' || *rightText == '\'') {
        qb = *(unsigned char *)rightText;
        rightText++;
    } else {
        qb = 0;
    }
    do {
        ca = cDirtysock_tag_upperTable[(int)*leftText];
        leftText++;
        if (ca == qa || (ca < 0x20 && qa == 0)) ca = 0;
        cb = cDirtysock_tag_upperTable[(int)*rightText];
        rightText++;
        if (cb == qb || (cb < 0x20 && qb == 0)) cb = 0;
    } while (ca == cb && ca != 0);
    return ca - cb;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", SortList_grow);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_compareItems);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_create);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_destroy);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_clear);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_add);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_setValue);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_getValue);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_remove);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_getCount);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_getPassCount);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_getAt);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_setSort);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_setFilter);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_bumpResort);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_bumpChanged);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// (prototype from their definition at line 90)

/**
 * Brings a sorted list up to date: filters and sorts its items when they changed.
 *
 * With both counters clear it returns 0. With only the change counter set it clears it and returns 1. Otherwise it
 * moves the items that pass the filter (no filter function, or filter(context, param, value) > 0) to the front of the
 * item array (the rest after them), stores their count in [5], sorts them with func_003EF210 and SortList_compareItems when a
 * sort function is set, clears both counters and returns 2.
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
        func_003EF210(list, list->pItems, list->passCount, 4, SortList_compareItems);
    }
    list->resort = 0;
    list->changed = 0;
    return 2;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", SortList_setUserWord);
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
INCLUDE_ASM("seg/seg_2EEF50", SortList_getUserWord);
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

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_create);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int HashTable_compareKeys();
/**
 * Creates a string-keyed hash table.
 *
 * The hash table is a 36-byte block of words: [0] entries, [1] drain cursor, [2] and [3] iteration bucket and node, [4]
 * bucket count, [5] bucket array, [6] chunk list, [7] free-node list, [8] string compare function; a node is 12 bytes
 * (next, value, key).
 *
 * Allocates and zeroes the table and its bucket array ("Lobby" heap) with at least 16 buckets, sets the compare
 * function to HashTable_compareKeys (case- and space-insensitive) and preallocates the nodes (HashTable_addNodes).
 *
 * @param n  the number of nodes to preallocate (at least 1)
 * @param bucketCount  the number of buckets (at least 16)
 * @return the new table
 */
HashTableT* HashTable_create(int n, int bucketCount) {
    int cnt = n > 0 ? n : 1;
    int nb = bucketCount > 15 ? bucketCount : 16;
    HashTableT* table;
    table = (HashTableT*)lobbyman_alloc(sizeof(HashTableT));
    memset(table, 0, sizeof(HashTableT));
    table->bucketCount = nb;
    table->pBuckets = (HashNodeT**)lobbyman_alloc(nb * 4);
    memset(table->pBuckets, 0, table->bucketCount * 4);
    table->compareFn = HashTable_compareKeys;
    if (cnt > 0) {
        HashTable_addNodes(table, cnt);
    }
    return table;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_destroy);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Destroys a hash table: frees its node chunks, its bucket array and the table itself.
 *
 * @param table  the hash table
 */
void HashTable_destroy(HashTableT* table) {
    if (table->pChunks) {
        do {
            HashNodeT* chunk = table->pChunks;
            table->pChunks = chunk->pNext;
            lobbyman_free(chunk);
        } while (table->pChunks);
    }
    lobbyman_free(table->pBuckets);
    lobbyman_free(table);
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_setCompare);
#ifdef SKIP_ASM
/**
 * Sets a hash table's key compare function (word [8]).
 *
 * No retail code calls it.
 *
 * @param table  the hash table
 * @param compareFunc  the compare function (key, key); 0 means equal
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void HashTable_setCompare(HashTableT* table, HashCompareT compareFunc) {
    table->compareFn = compareFunc;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_clear);
#ifdef SKIP_ASM
/**
 * Empties a hash table, returning every node to the free list.
 *
 * No retail code calls it.
 *
 * @param table  the hash table
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void HashTable_clear(HashTableT* table) {
    int i;
    table->count = 0;
    for (i = 0; i < table->bucketCount; i++) {
        HashNodeT* n;
        while ((n = table->pBuckets[i]) != 0) {
            table->pBuckets[i] = n->pNext;
            n->pNext = table->pFree;
            table->pFree = n;
        }
    }
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_addNodes);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Adds a chunk of free nodes to a hash table.
 *
 * Allocates (count + 1) 12-byte entries ("Lobby" heap): the first links the chunk into the chunk list, the others go to
 * the free-node list.
 *
 * @param table  the hash table
 * @param n  the number of nodes (at least 1)
 * @return the number of nodes added, or -1 when out of memory
 */
int HashTable_addNodes(HashTableT* table, int n) {
    int hasCount = n > 0;
    int cnt = 1;
    int size;
    HashNodeT* mem;
    HashNodeT* item;
    HashNodeT* end;
    if (hasCount) {
        cnt = n;
    }
    cnt++;
    size = cnt * 12;
    mem = (HashNodeT*)lobbyman_alloc(size);
    if (!mem) {
        return -1;
    }
    mem->pNext = table->pChunks;
    table->pChunks = mem;
    item = mem + 1;
    end = mem + cnt;
    while (item != end) {
        item->pNext = table->pFree;
        table->pFree = item;
        item++;
    }
    return cnt - 1;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_takeAny);
#ifdef SKIP_ASM
/**
 * Removes one entry from a hash table and returns its value.
 *
 * Moves the drain cursor to the next non-empty bucket (wrapping) and frees that bucket's first node.
 *
 * @param table  the hash table
 * @return the removed value, or 0 when the table is empty
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int HashTable_takeAny(HashTableT* table) {
    HashNodeT* n;
    if (!table->count) {
        return 0;
    }
    if (!table->pBuckets[table->drainBucket]) {
        do {
            table->drainBucket = (table->drainBucket + 1) % table->bucketCount;
        } while (!table->pBuckets[table->drainBucket]);
    }
    n = table->pBuckets[table->drainBucket];
    table->pBuckets[table->drainBucket] = n->pNext;
    n->pNext = table->pFree;
    table->pFree = n;
    table->count--;
    return n->value;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_hashString);
#ifdef SKIP_ASM
/**
 * Hashes a string key to a bucket of a hash table.
 *
 * Skips characters at or below a space (and bytes above 0x7F, which are negative), folds case with & 0x5F and computes
 * hash * 131 + character, then takes it modulo the bucket count.
 *
 * @param table  the hash table
 * @param key  the key string
 * @return the bucket index
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int HashTable_hashString(HashTableT* table, char* key) {
    char* cursor = key;
    int hash = 0;
    while (*cursor) {
        if (*cursor > 32) {
            hash = hash * 131 + (*cursor & 0x5F);
        }
        cursor++;
    }
    hash &= 0x7FFFFFFF;
    return hash % table->bucketCount;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_compareKeys);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Compares two strings without regard to case, ignoring spaces and control characters.
 *
 * Both strings go through HashTable_keyFoldTable, which upper-cases letters and maps characters 1 to 0x20 to 1; those are skipped.
 * Used as the hash tables' default key compare.
 *
 * @param leftText  the first string
 * @param rightText  the second string
 * @return the difference of the first differing characters, or 0 when equal
 */
int HashTable_compareKeys(unsigned char* leftText, unsigned char* rightText) {
    int leftChar, rightChar, charDiff;
    do {
        do {
            leftChar = HashTable_keyFoldTable[*leftText++];
        } while (leftChar == 1);
        do {
            rightChar = HashTable_keyFoldTable[*rightText++];
        } while (rightChar == 1);
        charDiff = leftChar - rightChar;
        if (charDiff != 0) {
            return charDiff;
        }
    } while (leftChar != 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_addString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Adds a string-keyed entry to a hash table.
 *
 * Takes a free node (growing the pool by (entries * 3 + 10) / 2 when none is left), stores the key pointer and value
 * and puts it at the head of the key's bucket (HashTable_hashString). Duplicate keys are not checked.
 *
 * @param table  the hash table
 * @param key  the key string (kept, not copied)
 * @param value  the value
 * @return 1, or -1 when the pool cannot grow
 */
int HashTable_addString(HashTableT* table, char* key, int value) {
    int bucket = HashTable_hashString(table, key);
    HashNodeT* n;
    if (!table->pFree && HashTable_addNodes(table, (table->count * 3 + 10) / 2) <= 0) {
        return -1;
    }
    n = table->pFree;
    table->pFree = n->pNext;
    n->key.name = key;
    n->value = value;
    n->pNext = table->pBuckets[bucket];
    table->pBuckets[bucket] = n;
    table->count++;
    return 1;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_replaceString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Replaces the value of a string-keyed hash table entry.
 *
 * Looks the key up with the table's compare function. No retail code calls it.
 *
 * @param table  the hash table
 * @param key  the key string
 * @param val  the new value
 * @return the old value, or 0 when the key is not found
 */
int HashTable_replaceString(HashTableT* table, char* key, int val) {
    HashNodeT* n = table->pBuckets[HashTable_hashString(table, key)];
    while (n) {
        if (!table->compareFn(n->key.name, key)) {
            int old = n->value;
            n->value = val;
            return old;
        }
        n = n->pNext;
    }
    return 0;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_findString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Looks up a string key in a hash table.
 *
 * @param table  the hash table
 * @param key  the key string
 * @return the value, or 0 when the key is not found
 */
int HashTable_findString(HashTableT* table, char* key) {
    HashNodeT* n = table->pBuckets[HashTable_hashString(table, key)];
    while (n) {
        if (!table->compareFn(n->key.name, key)) {
            return n->value;
        }
        n = n->pNext;
    }
    return 0;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_removeString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Removes a string-keyed entry from a hash table.
 *
 * Unlinks the first matching node from its bucket and returns it to the free list.
 *
 * @param table  the hash table
 * @param key  the key string
 * @return the removed value, or 0 when the key is not found
 */
int HashTable_removeString(HashTableT* table, char* key) {
    HashNodeT* n;
    HashNodeT** prev = &table->pBuckets[HashTable_hashString(table, key)];
    for (;;) {
        n = *prev;
        if (!n) {
            return 0;
        }
        if (!table->compareFn(n->key.name, key)) {
            break;
        }
        prev = &(*prev)->pNext;
    }
    *prev = n->pNext;
    n->pNext = table->pFree;
    table->pFree = n;
    table->count--;
    return n->value;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_addInt);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Adds an integer-keyed entry to a hash table.
 *
 * The bucket is |key| modulo the bucket count; otherwise like HashTable_addString. Duplicate keys are not checked.
 *
 * @param table  the hash table
 * @param key  the integer key
 * @param value  the value
 * @return 1, or -1 when the pool cannot grow
 */
int HashTable_addInt(HashTableT* table, int key, int value) {
    int bucket;
    HashNodeT* n;
    bucket = (key < 0 ? -key : key) % table->bucketCount;
    if (!table->pFree && HashTable_addNodes(table, (table->count * 3 + 10) / 2) <= 0) {
        return -1;
    }
    n = table->pFree;
    table->pFree = n->pNext;
    n->key.id = key;
    n->value = value;
    n->pNext = table->pBuckets[bucket];
    table->pBuckets[bucket] = n;
    table->count++;
    return 1;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_replaceInt);
#ifdef SKIP_ASM
/**
 * Replaces the value of an integer-keyed hash table entry.
 *
 * No retail code calls it.
 *
 * @param table  the hash table
 * @param key  the integer key
 * @param val  the new value
 * @return the old value, or 0 when the key is not found
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int HashTable_replaceInt(HashTableT* table, int key, int val) {
    int k = key >= 0 ? key : -key;
    HashNodeT* n = table->pBuckets[k % table->bucketCount];
    while (n) {
        if (n->key.id == key) {
            int old = n->value;
            n->value = val;
            return old;
        }
        n = n->pNext;
    }
    return 0;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_findInt);
#ifdef SKIP_ASM
/**
 * Looks up an integer key in a hash table.
 *
 * @param table  the hash table
 * @param key  the integer key
 * @return the value, or 0 when the key is not found
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int HashTable_findInt(HashTableT* table, int key) {
    int k = key >= 0 ? key : -key;
    HashNodeT* n = table->pBuckets[k % table->bucketCount];
    while (n) {
        if (n->key.id == key) {
            return n->value;
        }
        n = n->pNext;
    }
    return 0;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_removeInt);
#ifdef SKIP_ASM
/**
 * Removes an integer-keyed entry from a hash table.
 *
 * @param table  the hash table
 * @param key  the integer key
 * @return the removed value, or 0 when the key is not found
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int HashTable_removeInt(HashTableT* table, int key) {
    int k = key >= 0 ? key : -key;
    HashNodeT** prev = &table->pBuckets[k % table->bucketCount];
    HashNodeT* n;
    for (;;) {
        n = *prev;
        if (!n) {
            return 0;
        }
        if (n->key.id == key) {
            break;
        }
        prev = &n->pNext;
    }
    *prev = n->pNext;
    n->pNext = table->pFree;
    table->pFree = n;
    table->count--;
    return n->value;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_rewind);
#ifdef SKIP_ASM
/**
 * Restarts iteration over a hash table (clears words [2] and [3]).
 *
 * No retail code calls it.
 *
 * @param table  the hash table
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void HashTable_rewind(HashTableT* table) {
    table->iterBucket = 0;
    table->pIterNode = 0;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", HashTable_next);
#ifdef SKIP_ASM
/**
 * Returns the next entry of a hash table iteration.
 *
 * Walks the buckets from the iteration bucket [2] and node [3]; HashTable_rewind restarts it. An entry whose value is 0
 * cannot be told from the end. No retail code calls it.
 *
 * @param table  the hash table
 * @param key  receives the entry key; may be null
 * @return the entry value, or 0 at the end or for an empty table
 */
int HashTable_next(HashTableT* table, int* key) {
    HashNodeT* n;
    if (table->count == 0) {
        return 0;
    }
    if (table->pIterNode == 0) {
        for (; table->iterBucket < table->bucketCount; table->iterBucket++) {
            if (table->pBuckets[table->iterBucket]) {
                break;
            }
        }
        if (table->iterBucket >= table->bucketCount) {
            return 0;
        }
        table->pIterNode = table->pBuckets[table->iterBucket++];
    }
    n = table->pIterNode;
    table->pIterNode = n->pNext;
    if (key) {
        *key = n->key.id;
    }
    return n->value;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", LobbyUtil_getCurrentTime);
#ifdef SKIP_ASM
/**
 * Returns 0.
 *
 * cDirtysock_tag_TagFieldGetTime and cDirtysock_tag_TagFieldSetEpoch call it.
 *
 * @return 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int LobbyUtil_getCurrentTime(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", LobbyUtil_getTimeZoneOffset);
#ifdef SKIP_ASM
// FAKEMATCH: `*&c.bits = 0` clears the 8-byte clock through its address; plain form 73.79%.
// Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
/* The Sony SDK's real-time clock record (libcdvd.h), BCD fields. */
typedef struct sceCdCLOCK {
    unsigned char stat;
    unsigned char second;
    unsigned char minute;
    unsigned char hour;
    unsigned char pad;
    unsigned char day;
    unsigned char month;
    unsigned char year;
} sceCdCLOCK;
extern int LobbyUtil_timeZoneOffset;
extern void sceScfGetGMTfromRTC(void*);
extern void sceScfGetLocalTimefromRTC(void*);
#define BCD(x) (((x) >> 4) * 10 + ((x) & 0xF))
/**
 * Returns, computed once, the difference in seconds between two clock conversions of the same date.
 *
 * On the first call (LobbyUtil_timeZoneOffset is -1) it fills an 8-byte clock record (BCD seconds, minutes, hours, day 2, month 1,
 * year 1), converts it with sceScfGetGMTfromRTC and with sceScfGetLocalTimefromRTC, turns each result into seconds (day * 86400 + hours *
 * 3600 + minutes * 60 + seconds) and caches the second minus the first in LobbyUtil_timeZoneOffset (in effect a time-zone offset). No
 * retail code calls it.
 *
 * @return the cached difference in seconds
 */
int LobbyUtil_getTimeZoneOffset(void) {
    union {
        sceCdCLOCK clock;
        long bits;                  /* the 8 bytes at once, to clear them */
    } c;
    int firstSecs;
    int secondSecs;
    if (LobbyUtil_timeZoneOffset == -1) {
        *&c.bits = 0;
        c.clock.day = 2;
        c.clock.month = 1;
        c.clock.year = 1;
        sceScfGetGMTfromRTC(&c.clock);
        firstSecs = BCD(c.clock.day) * 86400 + BCD(c.clock.hour) * 3600 + BCD(c.clock.minute) * 60 +
                    BCD(c.clock.second);
        *&c.bits = 0;
        c.clock.day = 2;
        c.clock.month = 1;
        c.clock.year = 1;
        sceScfGetLocalTimefromRTC(&c.clock);
        secondSecs = BCD(c.clock.day) * 86400 + BCD(c.clock.hour) * 3600 + BCD(c.clock.minute) * 60 +
                     BCD(c.clock.second);
        LobbyUtil_timeZoneOffset = secondSecs - firstSecs;
    }
    return LobbyUtil_timeZoneOffset;
}

#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", func_003EF210);
#ifdef SKIP_ASM
/* memcpy with its own return type: this unit's declaration returns void, which changes the code. */
extern void *sortMemcpy(void *, const void *, int) __asm__("func_0041605C");
#define SORT_LOCAL_ITEMS 512
#define SORT_LOCAL_ITEM_SIZE 1024
/**
 * Sorts an array of items: a natural merge sort over pointers, then the items are moved into place.
 *
 * First pass: the lengths of the runs that are in order already. Then pairs of runs are merged from one of two pointer
 * arrays into the other until one run is left; equal items keep their order. At the end each cycle of the permutation
 * is walked once with one item held in a buffer. Up to 511 items of 1024 bytes work on the stack, more allocate their
 * arrays. SortList_update calls it.
 *
 * @param list      passed to the compare function
 * @param items     the array (of SortListNodeT pointers here; the size decides)
 * @param n         the number of items
 * @param size      the size of an item in bytes
 * @param compare   compares two items by address: above 0 when the first goes behind the second
 */
void func_003EF210(struct SortListT *list, union SortListNodeT **items, int n, int size,
                   int (*compare)(struct SortListT *, union SortListNodeT **, union SortListNodeT **)) {
    int localRuns[SORT_LOCAL_ITEMS];
    char **order[2];
    char *localOrder0[SORT_LOCAL_ITEMS];
    char *localOrder1[SORT_LOCAL_ITEMS];
    char localItem[SORT_LOCAL_ITEM_SIZE];
    char *base = (char *)items;
    int *runs;
    char *heldItem;
    char **from;
    char *cur;
    char *end;
    int *out;               /* the merged runs' lengths, written over runs */
    int *in;
    char **to;
    int leftLen;
    int rightLen;
    char **left;
    char **leftEnd;
    char **right;
    char **rightEnd;
    int i;
    int j;
    int k;
    int pass;

    if (n < 2) {
        return;
    }
    if (n < SORT_LOCAL_ITEMS) {
        runs = localRuns;
        order[0] = localOrder0;
        order[1] = localOrder1;
    } else {
        runs = (int *)lobbyman_alloc(n * sizeof(int));
        order[0] = (char **)lobbyman_alloc(n * sizeof(char *));
        order[1] = (char **)lobbyman_alloc(n * sizeof(char *));
    }
    if (size <= SORT_LOCAL_ITEM_SIZE) {
        heldItem = localItem;
    } else {
        heldItem = (char *)lobbyman_alloc(size);
    }

    from = order[0];
    cur = base + size;
    *from = base;
    end = base + n * size;
    out = runs;
    *out = 1;
    while (cur != end) {
        if (compare(list, (union SortListNodeT **)*from, (union SortListNodeT **)cur) <= 0) {
            (*out)++;
        } else {
            *++out = 1;
        }
        *++from = cur;
        cur += size;
    }
    out++;
    out[0] = 0;
    out[1] = 0;

    pass = 0;
    while (runs[1] != 0) {
        from = order[pass & 1];
        to = order[(pass & 1) ^ 1];
        out = runs;
        in = runs;
        for (;;) {
            leftLen = *in++;
            rightLen = *in++;
            left = from;
            right = from + leftLen;
            leftEnd = right;
            rightEnd = right + rightLen;
            if (leftLen == 0) {
                break;
            }
            for (;;) {
                if (left == leftEnd) {
                    if (right == rightEnd) {
                        break;
                    }
                    *to++ = *right++;
                } else if (right == rightEnd) {
                    *to++ = *left++;
                } else if (compare(list, (union SortListNodeT **)*left, (union SortListNodeT **)*right) <= 0) {
                    *to++ = *left++;
                } else {
                    *to++ = *right++;
                }
            }
            *out++ = leftLen + rightLen;
            from = rightEnd;
        }
        pass++;
        *out++ = 0;
        *out = 0;
    }

    if (pass != 0) {
        from = order[pass & 1];
        for (i = 0; i < n; i++) {
            if (from[i]) {
                sortMemcpy(heldItem, from[i], size);
                k = i;
                while ((j = (from[k] - base) / size) != i) {
                    sortMemcpy(from[k], from[j], size);
                    from[k] = 0;
                    k = j;
                }
                sortMemcpy(from[k], heldItem, size);
                from[k] = 0;
            }
        }
    }

    if (runs != localRuns) {
        lobbyman_free(runs);
        lobbyman_free(order[0]);
        lobbyman_free(order[1]);
    }
    if (heldItem != localItem) {
        lobbyman_free(heldItem);
    }
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", Utf8_getLeadLength);
#ifdef SKIP_ASM
/**
 * Returns the length a UTF-8 lead byte announces, plus one for multi-byte leads.
 *
 * Counts the leading 1 bits and adds 1 (at most 7): 1 for ASCII, 2 for a continuation byte, 3 for a two-byte lead
 * (110xxxxx), 4 for a three-byte lead.
 *
 * Likely bug: the callers use it as the sequence length, so they skip one byte too many per multi-byte character.
 *
 * @param x  the byte
 * @return the leading-one count + 1
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int Utf8_getLeadLength(unsigned char x) {
    int n;
    for (n = 1; n < 7 && (x & 0x80); n++) {
        x <<= 1;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", Utf8_decodeChar);
#ifdef SKIP_ASM
/**
 * Decodes one UTF-8 character (up to three bytes) into UCS-2.
 *
 * One-, two- and three-byte sequences are decoded into @p out; for a longer sequence nothing is written and
 * Utf8_getLeadLength's count is returned.
 *
 * @param out  receives the UCS-2 character
 * @param src  the UTF-8 text
 * @return the bytes consumed
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int Utf8_decodeChar(unsigned short* out, char* src) {
    unsigned char* in = (unsigned char*)src;
    int n;
    if (!(in[0] & 0x80)) {
        n = 1;
        *out = in[0];
    } else if ((in[0] & 0xE0) == 0xC0) {
        n = 2;
        *out = ((in[0] & ~0xE0) << 6) | (in[1] & ~0xC0);
    } else if ((in[0] & 0xF0) == 0xE0) {
        n = 3;
        *out = ((in[0] & ~0xF0) << 12) | ((in[1] & ~0xC0) << 6) | (in[2] & ~0xC0);
    } else {
        n = Utf8_getLeadLength(in[0]);
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", Utf8_encodeChar);
#ifdef SKIP_ASM
/**
 * Encodes a UCS-2 character as one to three UTF-8 bytes.
 *
 * @param dst  the output
 * @param ch  the character (its low 16 bits)
 * @return the number of bytes written
 */
int Utf8_encodeChar(char* dst, int ch) {
    unsigned short codePoint = ch;
    int n;
    if (codePoint < 0x80) {
        dst[0] = codePoint;
        n = 1;
    } else if (codePoint < 0x800) {
        n = 2;
        dst[0] = (codePoint >> 6) | 0xC0;
        dst[1] = (codePoint & 0x3F) | 0x80;
    } else {
        n = 3;
        dst[0] = (codePoint >> 12) | 0xE0;
        dst[1] = ((codePoint >> 6) & 0x3F) | 0x80;
        dst[2] = (codePoint & 0x3F) | 0x80;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", Utf8_translateChar);
#ifdef SKIP_ASM
/**
 * Translates a UCS-2 character to an 8-bit character through a table of ranges.
 *
 * @p range is a list of 12-byte entries (low, high, byte map) ended by a high of 0. In the first range that holds @p
 * codePoint the byte is map[codePoint - low]; a mapped 0xFF becomes @p ch when that is non-zero. When no range holds
 * it, @p ch is written if non-zero.
 *
 * @param dst  the output
 * @param range  the range table
 * @param codePoint  the character
 * @param ch  the replacement byte, or 0 for none
 * @return the bytes written (0 or 1)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int Utf8_translateChar(unsigned char* dst, Utf8RangeT* range, unsigned short codePoint, signed char ch) {
    int found = 0;
    unsigned char* dstStart = dst;
    for (; range->last; range++) {
        if (codePoint < range->first) {
            continue;
        }
        if (range->last < codePoint) {
            continue;
        }
        {
            unsigned char mapped;
            codePoint = codePoint - range->first;
            mapped = range->map[codePoint];
            if (mapped != 0xFF) {
                *dst = mapped;
            } else if (ch) {
                *dst = ch;
            } else {
                *dst = mapped;
            }
            dst++;
            found = 1;
            break;
        }
    }
    if (!found && ch) {
        *dst++ = ch;
    }
    return dst - dstStart;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", Utf8_stripNonAscii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Strips the non-ASCII characters from a UTF-8 string (Utf8_replaceNonAscii with no replacement byte).
 *
 * No retail code calls it.
 *
 * @param dst  the output
 * @param maxLen  the output size
 * @param src  the UTF-8 string
 */
void Utf8_stripNonAscii(char* dst, int maxLen, char* src) {
    Utf8_replaceNonAscii(dst, maxLen, src, 0);
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", Utf8_replaceNonAscii);
#ifdef SKIP_ASM
/**
 * Replaces each non-ASCII character of a UTF-8 string with a byte, or drops it.
 *
 * It is written for @p dst == @p src: the leading ASCII run is not copied, and a pure-ASCII string writes nothing and
 * returns 0. From the first multi-byte character on, ASCII bytes are copied and each multi-byte sequence becomes @p ch
 * (or nothing) while fewer than @p max bytes are written; then a terminator follows (possibly at index @p max).
 *
 * Quirk: Utf8_getLeadLength returns one more than the sequence length (3 for a two-byte sequence), so every multi-byte
 * character skips one byte too many, and a multi-byte character at the end skips the terminator.
 *
 * @param dst  the output (normally the input itself)
 * @param max  the output limit
 * @param src  the UTF-8 string
 * @param ch  the replacement byte, or 0 to drop
 * @return the output length including the terminator, or 0 when the string is pure ASCII
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int Utf8_replaceNonAscii(char* dst, int max, char* src, signed char ch) {
    int i = 0;
    int j = 0;
    while (!(src[i] & 0x80) && src[i]) {
        i++;
    }
    if (src[i]) {
        j = i;
        while (src[i] && j < max) {
            if (src[i] & 0x80) {
                i += Utf8_getLeadLength(src[i]);
                if (ch) {
                    dst[j++] = ch;
                }
            } else {
                dst[j++] = src[i++];
            }
        }
        dst[j++] = 0;
    }
    return j;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", Utf8_countChars);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Counts the characters of a UTF-8 string.
 *
 * Quirk: Utf8_getLeadLength returns one more than the sequence length (3 for a two-byte sequence), so every multi-byte
 * character skips one byte too many, and a multi-byte character at the end skips the terminator. No retail code calls
 * it.
 *
 * @param utf8  the UTF-8 string
 * @return the character count
 */
int Utf8_countChars(char* utf8) {
    int i = 0;
    int count = 0;
    if (utf8[0]) {
        do {
            if (utf8[i] & 0x80) {
                i += Utf8_getLeadLength(utf8[i]);
            } else {
                i++;
            }
            count++;
        } while (utf8[i]);
    }
    return count;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("seg/seg_2EEF50", Utf8_encodeString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Encodes a UCS-2 string as UTF-8.
 *
 * Encodes characters while the output is below @p size - 2 and then terminates it; a three-byte character started at
 * size - 3 puts the terminator at index @p size, one byte past the buffer. No retail code calls it.
 *
 * @param dst  the output
 * @param size  the output size
 * @param src  the UCS-2 string
 * @return the bytes written including the terminator
 */
int Utf8_encodeString(char* dst, int size, unsigned short* src) {
    int i = 0;
    int lim = size - 2;
    if (*src && lim > 0) {
        do {
            i += Utf8_encodeChar(dst + i, *src++);
        } while (*src && i < lim);
    }
    dst[i] = 0;
    return i + 1;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", _Utf8DecodeStringToUCS2);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Decodes a UTF-8 string into UCS-2.
 *
 * Decodes with Utf8_decodeChar while fewer than @p size - 1 characters are written; sequences longer than three bytes are
 * skipped. cFEStateNet::showBuddyPresence and cFEStateNetConfig::loadConfigs call it.
 *
 * @param dst  the UCS-2 output
 * @param size  the output size in characters
 * @param src  the UTF-8 string
 * @return the characters written including the terminator
 */
int _Utf8DecodeStringToUCS2(unsigned short* dst, int size, char* src) {
    int di = 0;
    int si = 0;
    int lim = size - 1;
    if (*src && lim > 0) {
        do {
            int consumed = Utf8_decodeChar(dst + di, src + si);
            si += consumed;
            if (consumed <= 3) {
                di++;
            }
        } while (src[si] && di < lim);
    }
    dst[di] = 0;
    return di + 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("seg/seg_2EEF50", Utf8_fromByteString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Converts an 8-bit string to UTF-8 through a 256-entry UCS-2 table.
 *
 * Each byte is looked up in @p tbl and encoded with Utf8_encodeChar while the output is below @p size - 2. No retail code
 * calls it.
 *
 * @param dst  the output
 * @param size  the output size
 * @param src  the 8-bit string
 * @param tbl  the byte-to-UCS-2 table
 * @return the bytes written including the terminator
 */
int Utf8_fromByteString(char* dst, int size, char* src, unsigned short* tbl) {
    int i = 0;
    int lim = size - 2;
    if (*src && lim > 0) {
        do {
            unsigned short* tblEntry = &tbl[(unsigned char)*src++];
            i += Utf8_encodeChar(dst + i, *tblEntry);
        } while (*src && i < lim);
    }
    dst[i] = 0;
    return i + 1;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", Utf8_toByteString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Converts a UTF-8 string to 8-bit characters through range tables.
 *
 * Decodes each character (Utf8_decodeChar) and translates it with Utf8_translateChar while fewer than @p size - 1 bytes are
 * written. No retail code calls it.
 *
 * @param dst  the output
 * @param size  the output size
 * @param src  the UTF-8 string
 * @param ch  the replacement byte for unmapped characters, or 0
 * @param ranges  the range table
 * @return the bytes written including the terminator
 */
int Utf8_toByteString(unsigned char* dst, int size, char* src, signed char ch, Utf8RangeT* ranges) {
    int di = 0;
    int si = 0;
    int lim = size - 1;
    if (*src && lim > 0) {
        unsigned short codePoint;
        do {
            si += Utf8_decodeChar(&codePoint, src + si);
            di += Utf8_translateChar(dst + di, ranges, codePoint, ch);
        } while (src[si] && di < lim);
    }
    dst[di] = 0;
    return di + 1;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", LobbyUtil_parseHex);
#ifdef SKIP_ASM
/**
 * Parses a hexadecimal number (digits 0-9, a-f, A-F) from text.
 *
 * Stops at the first other character; no prefix or sign is accepted.
 *
 * @param cursor  the text
 * @param out  receives the value
 * @return the position after the digits
 */
// From peak3project's fork (github.com/peak3project/ssx3).
char* LobbyUtil_parseHex(char* cursor, int* out) {
    int value = 0;
    int digit;
    for (;; cursor++) {
        if ((unsigned char)(*(unsigned char*)cursor - '0') < 10 || (unsigned char)(*(unsigned char*)cursor - 'a') < 6 || (unsigned char)(*(unsigned char*)cursor - 'A') < 6) {
            digit = *cursor;
            if (digit >= ':') {
                digit = (char)(digit + 9);
            }
            value = (value << 4) | (digit & 0xF);
            continue;
        }
        break;
    }
    *out = value;
    return cursor;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", LobbyUtil_parseHexRange);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
char* LobbyUtil_parseHexRange_p(char* s, int* lo, int* hi) __asm__("LobbyUtil_parseHexRange");
/**
 * Parses one "lo:hi" hexadecimal range from a list, skipping a following comma.
 *
 * @param rangeText  the text
 * @param lo  receives the start
 * @param hi  receives the end
 * @return the position after the range, or 0 when the ':' is missing
 */
char* LobbyUtil_parseHexRange_p(char* rangeText, int* lo, int* hi) {
    rangeText = LobbyUtil_parseHex(rangeText, lo);
    if (*rangeText++ != ':') return 0;
    rangeText = LobbyUtil_parseHex(rangeText, hi);
    if (*rangeText == ',') rangeText++;
    return rangeText;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("seg/seg_2EEF50", LobbyUtil_hashMemoryRanges);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned int LobbyUtil_parseHexRange(unsigned int, unsigned int*, unsigned int*);
extern void LobbyMd5_update(void*, unsigned int, int);
extern void LobbyMd5_final(void*, int, int);
/**
 * Computes an MD5 digest over a range list and the memory ranges it names (a memory check).
 *
 * Starts an MD5 context (LobbyMd5_init, the 0x67452301... constants), adds the range-list text (LobbyMd5_update), then
 * parses its "lo:hi," entries (LobbyUtil_parseHexRange) until one is empty and adds every range with lo < hi inside [LobbyUtil_hashRangeLow,
 * LobbyUtil_hashRangeHigh) (0x00100000 to 0x02000000); then adds the text again and finishes into @p digestOut (LobbyMd5_final).
 * LobbyMan_onauthentication calls it.
 *
 * @param rangeSpec  the range-list text
 * @param specLen  its length
 * @param digestOut  the digest output
 * @param digestLen  the digest output size
 */
void LobbyUtil_hashMemoryRanges(unsigned int rangeSpec, int specLen, int digestOut, int digestLen) {
    char buf[96];
    unsigned int lo, hi;
    unsigned int orig;
    LobbyMd5_init(buf);
    orig = rangeSpec;
    LobbyMd5_update(buf, orig, specLen);
    if (orig) {
        do {
            rangeSpec = LobbyUtil_parseHexRange(rangeSpec, &lo, &hi);
            if (!lo || !hi) {
                break;
            }
            if (lo >= LobbyUtil_hashRangeLow && hi < LobbyUtil_hashRangeHigh && lo < hi) {
                LobbyMd5_update(buf, lo, hi - lo);
            }
        } while (rangeSpec);
    }
    LobbyMd5_update(buf, orig, specLen);
    LobbyMd5_final(buf, digestOut, digestLen);
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", LobbyUtil_findCodeName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sE { int key; short code; short pad; char* name; };
extern struct sE LobbyUtil_codeNameTable[];
/**
 * Finds the first table entry for a key whose code is in a list, and copies its name.
 *
 * Scans LobbyUtil_codeNameTable (12-byte entries: key, code, name; ended by key 0) for entries with @p key; for the first whose code
 * is among the @p n codes of @p list, copies its name into @p x with cDirtysock_tag_TagFieldDupl. BuddyApi_parsePresence calls
 * it; @p self is not used.
 *
 * @param key  the key to match
 * @param list  the accepted codes
 * @param n  how many codes
 * @param x  the name output
 * @param y  the output size
 * @return the matched code, or 0
 */
short LobbyUtil_findCodeName(void* self, int key, short* list, int n, char* x, int y) {
    int i, j;
    if (LobbyUtil_codeNameTable[0].key) {
        for (i = 0; LobbyUtil_codeNameTable[i].key; i++) {
            if (LobbyUtil_codeNameTable[i].key == key) {
                for (j = 0; j < n; j++) {
                    if (list[j] == LobbyUtil_codeNameTable[i].code) {
                        cDirtysock_tag_TagFieldDupl(x, y, LobbyUtil_codeNameTable[i].name);
                        return LobbyUtil_codeNameTable[i].code;
                    }
                }
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("seg/seg_2EEF50", BuddyApi_debugPrintf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Formats a debug line for a buddy-API object and passes it to its log callback.
 *
 * Formats into a 4 KB stack buffer (vsprintf, vsprintf) and, when the callback at +0x508 is set, calls it with the
 * user word at +0x504 and the text.
 *
 * @param buddyApi  the buddy-API object
 * @param fmt  the printf format, followed by its arguments
 */
void BuddyApi_debugPrintf(BuddyApiRefT* buddyApi, const char* fmt, ...) {
    char buf[0x1000];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    if (buddyApi->mpDebugProc) {
        buddyApi->mpDebugProc(buddyApi->mpDebugData, buf);
    }
}
#endif
