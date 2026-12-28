#include "common.h"
#include "dirtysock/dirtymem.h"
#include "dirtysock/hashtable.h"
#include "libc.h"

// DirtySock's hash table (dirtysock/hashtable.h). Most of these functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_create);
#ifdef SKIP_ASM
HashTableT* HashTable_create(int n, int bucketCount) {
    int nodes = n > 0 ? n : 1;
    int buckets = bucketCount > 15 ? bucketCount : 16;
    HashTableT* table;

    table = lobbyman_alloc(sizeof(HashTableT));
    memset(table, 0, sizeof(HashTableT));
    table->iBucketCount = buckets;
    table->ppBuckets = lobbyman_alloc(buckets * sizeof(HashNodeT*));
    memset(table->ppBuckets, 0, table->iBucketCount * sizeof(HashNodeT*));
    table->pCompare = HashTable_compareKeys;
    if (nodes > 0) {
        HashTable_addNodes(table, nodes);
    }
    return table;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_destroy);
#ifdef SKIP_ASM
void HashTable_destroy(HashTableT* table) {
    while (table->pBlocks) {
        HashNodeT* block = table->pBlocks;
        table->pBlocks = block->pNext;
        lobbyman_free(block);
    }
    lobbyman_free(table->ppBuckets);
    lobbyman_free(table);
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_setCompare);
#ifdef SKIP_ASM
void HashTable_setCompare(HashTableT* table, HashCompareT compare) {
    table->pCompare = compare;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_clear);
#ifdef SKIP_ASM
void HashTable_clear(HashTableT* table) {
    int i;

    table->iCount = 0;
    for (i = 0; i < table->iBucketCount; i++) {
        HashNodeT* node;
        while ((node = table->ppBuckets[i]) != 0) {
            table->ppBuckets[i] = node->pNext;
            node->pNext = table->pFree;
            table->pFree = node;
        }
    }
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_addNodes);
#ifdef SKIP_ASM
// Adds n free entries, at least one. Returns how many, -1 when there is no memory.
int HashTable_addNodes(HashTableT* table, int n) {
    int enough = n > 0;
    int count = 1;
    int size;
    HashNodeT* block;
    HashNodeT* node;
    HashNodeT* end;

    if (enough) {
        count = n;
    }
    count++;        // the first one links the blocks
    size = count * sizeof(HashNodeT);
    block = lobbyman_alloc(size);
    if (!block) {
        return -1;
    }
    block->pNext = table->pBlocks;
    table->pBlocks = block;
    node = block + 1;
    end = block + count;
    while (node != end) {
        node->pNext = table->pFree;
        table->pFree = node;
        node++;
    }
    return count - 1;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_takeAny);
#ifdef SKIP_ASM
int HashTable_takeAny(HashTableT* table) {
    HashNodeT* node;

    if (!table->iCount) {
        return 0;
    }
    if (!table->ppBuckets[table->iTakeBucket]) {
        do {
            table->iTakeBucket = (table->iTakeBucket + 1) % table->iBucketCount;
        } while (!table->ppBuckets[table->iTakeBucket]);
    }
    node = table->ppBuckets[table->iTakeBucket];
    table->ppBuckets[table->iTakeBucket] = node->pNext;
    node->pNext = table->pFree;
    table->pFree = node;
    table->iCount--;
    return node->iValue;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_hashString);
#ifdef SKIP_ASM
// Returns the key's bucket. Like the comparison it leaves out blanks and case.
int HashTable_hashString(HashTableT* table, const char* key) {
    const char* c = key;
    int hash = 0;

    while (*c) {
        if (*c > ' ') {
            hash = hash * 131 + (*c & 0x5F);
        }
        c++;
    }
    hash &= 0x7FFFFFFF;
    return hash % table->iBucketCount;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_compareKeys);
#ifdef SKIP_ASM
int HashTable_compareKeys(const char* lhs, const char* rhs) {
    const unsigned char* left = (const unsigned char*)lhs;
    const unsigned char* right = (const unsigned char*)rhs;
    int leftChar, rightChar, diff;

    do {
        do {
            leftChar = HashTable_keyFoldTable[*left++];
        } while (leftChar == 1);
        do {
            rightChar = HashTable_keyFoldTable[*right++];
        } while (rightChar == 1);
        diff = leftChar - rightChar;
        if (diff != 0) {
            return diff;
        }
    } while (leftChar != 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_addString);
#ifdef SKIP_ASM
// Doesn't look whether the key is there already. Returns 1, -1 when there is no memory.
int HashTable_addString(HashTableT* table, const char* key, int value) {
    int bucket = HashTable_hashString(table, key);
    HashNodeT* node;

    if (!table->pFree && HashTable_addNodes(table, (table->iCount * 3 + 10) / 2) <= 0) {
        return -1;
    }
    node = table->pFree;
    table->pFree = node->pNext;
    node->Key.pName = key;
    node->iValue = value;
    node->pNext = table->ppBuckets[bucket];
    table->ppBuckets[bucket] = node;
    table->iCount++;
    return 1;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_replaceString);
#ifdef SKIP_ASM
// Returns the old value, 0 when the key isn't there.
int HashTable_replaceString(HashTableT* table, const char* key, int value) {
    HashNodeT* node = table->ppBuckets[HashTable_hashString(table, key)];

    while (node) {
        if (!table->pCompare(node->Key.pName, key)) {
            int old = node->iValue;
            node->iValue = value;
            return old;
        }
        node = node->pNext;
    }
    return 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_findString);
#ifdef SKIP_ASM
int HashTable_findString(HashTableT* table, const char* key) {
    HashNodeT* node = table->ppBuckets[HashTable_hashString(table, key)];

    while (node) {
        if (!table->pCompare(node->Key.pName, key)) {
            return node->iValue;
        }
        node = node->pNext;
    }
    return 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_removeString);
#ifdef SKIP_ASM
// Returns the value, 0 when the key isn't there.
int HashTable_removeString(HashTableT* table, const char* key) {
    HashNodeT* node;
    HashNodeT** link = &table->ppBuckets[HashTable_hashString(table, key)];

    for (;;) {
        node = *link;
        if (!node) {
            return 0;
        }
        if (!table->pCompare(node->Key.pName, key)) {
            break;
        }
        link = &(*link)->pNext;
    }
    *link = node->pNext;
    node->pNext = table->pFree;
    table->pFree = node;
    table->iCount--;
    return node->iValue;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_addInt);
#ifdef SKIP_ASM
int HashTable_addInt(HashTableT* table, int key, int value) {
    int bucket;
    HashNodeT* node;

    bucket = (key < 0 ? -key : key) % table->iBucketCount;
    if (!table->pFree && HashTable_addNodes(table, (table->iCount * 3 + 10) / 2) <= 0) {
        return -1;
    }
    node = table->pFree;
    table->pFree = node->pNext;
    node->Key.iNumber = key;
    node->iValue = value;
    node->pNext = table->ppBuckets[bucket];
    table->ppBuckets[bucket] = node;
    table->iCount++;
    return 1;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_replaceInt);
#ifdef SKIP_ASM
int HashTable_replaceInt(HashTableT* table, int key, int value) {
    int hash = key >= 0 ? key : -key;
    HashNodeT* node = table->ppBuckets[hash % table->iBucketCount];

    while (node) {
        if (node->Key.iNumber == key) {
            int old = node->iValue;
            node->iValue = value;
            return old;
        }
        node = node->pNext;
    }
    return 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_findInt);
#ifdef SKIP_ASM
int HashTable_findInt(HashTableT* table, int key) {
    int hash = key >= 0 ? key : -key;
    HashNodeT* node = table->ppBuckets[hash % table->iBucketCount];

    while (node) {
        if (node->Key.iNumber == key) {
            return node->iValue;
        }
        node = node->pNext;
    }
    return 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_removeInt);
#ifdef SKIP_ASM
int HashTable_removeInt(HashTableT* table, int key) {
    int hash = key >= 0 ? key : -key;
    HashNodeT** link = &table->ppBuckets[hash % table->iBucketCount];
    HashNodeT* node;

    for (;;) {
        node = *link;
        if (!node) {
            return 0;
        }
        if (node->Key.iNumber == key) {
            break;
        }
        link = &node->pNext;
    }
    *link = node->pNext;
    node->pNext = table->pFree;
    table->pFree = node;
    table->iCount--;
    return node->iValue;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_rewind);
#ifdef SKIP_ASM
void HashTable_rewind(HashTableT* table) {
    table->iNextBucket = 0;
    table->pNextNode = 0;
}

#endif

//100%
INCLUDE_ASM("dirtysock/hashtable", HashTable_next);
#ifdef SKIP_ASM
// Goes through the table from HashTable_rewind on: the next value, 0 at the end. key, when given, is for numbers.
int HashTable_next(HashTableT* table, int* key) {
    HashNodeT* node;

    if (table->iCount == 0) {
        return 0;
    }
    if (table->pNextNode == 0) {
        for (; table->iNextBucket < table->iBucketCount; table->iNextBucket++) {
            if (table->ppBuckets[table->iNextBucket]) {
                break;
            }
        }
        if (table->iNextBucket >= table->iBucketCount) {
            return 0;
        }
        table->pNextNode = table->ppBuckets[table->iNextBucket++];
    }
    node = table->pNextNode;
    table->pNextNode = node->pNext;
    if (key) {
        *key = node->Key.iNumber;
    }
    return node->iValue;
}

#endif
