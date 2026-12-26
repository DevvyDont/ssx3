#include "common.h"
#include "ealib/lobbyapi.h"
#include "libc.h"
#include "seg/dirtynet.h"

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

#ifdef SKIP_ASM
extern int* lobbyman_alloc(int);
extern void lobbyman_free(void*);
#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_create);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_destroy);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_setCompare);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_clear);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_addNodes);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_takeAny);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_hashString);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_compareKeys);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_addString);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_replaceString);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_findString);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_removeString);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_addInt);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_replaceInt);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_findInt);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_removeInt);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_rewind);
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
INCLUDE_ASM("dirtysock/hashtable", HashTable_next);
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
