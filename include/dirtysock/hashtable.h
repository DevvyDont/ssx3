#ifndef DIRTYSOCK_HASHTABLE_H
#define DIRTYSOCK_HASHTABLE_H

// DirtySock's hash table: a value that is never 0 under a text or a number, by the functions used.

#include "layout.h"

#ifndef __cplusplus
typedef struct HashNodeT HashNodeT;
typedef struct HashTableT HashTableT;
#endif

typedef int (*HashCompareT)(const char* lhs, const char* rhs);      // 0: the same key

// An entry (names ours). They come in blocks (HashTable_addNodes) whose first entry links the blocks.
struct HashNodeT {
    struct HashNodeT* pNext;        // 0x0
    int iValue;                     // 0x4
    union {
        const char* pName;          // the user's own text, not a copy
        int iNumber;
    } Key;                          // 0x8
};

// (names ours, from use)
struct HashTableT {
    int iCount;                     // 0x00
    int iTakeBucket;                // 0x04 where HashTable_takeAny looks first
    int iNextBucket;                // 0x08 the bucket HashTable_next goes to after pNextNode's
    struct HashNodeT* pNextNode;    // 0x0C
    int iBucketCount;               // 0x10
    struct HashNodeT** ppBuckets;   // 0x14
    struct HashNodeT* pBlocks;      // 0x18
    struct HashNodeT* pFree;        // 0x1C
    HashCompareT pCompare;          // 0x20 HashTable_compareKeys, unless the user sets another
};

CHECK_SIZE(HashNodeT, 0xC);
CHECK_SIZE(HashTableT, 0x24);

#ifdef __cplusplus
extern "C" {
#endif
extern unsigned char HashTable_keyFoldTable[];      // letters in upper case; 1 for blanks and control characters

struct HashTableT* HashTable_create(int n, int bucketCount);
void HashTable_destroy(struct HashTableT* table);
void HashTable_setCompare(struct HashTableT* table, HashCompareT compare);
void HashTable_clear(struct HashTableT* table);
int HashTable_addNodes(struct HashTableT* table, int n);
int HashTable_takeAny(struct HashTableT* table);    // takes an entry out: its value, 0 when the table is empty
int HashTable_hashString(struct HashTableT* table, const char* key);
int HashTable_compareKeys(const char* lhs, const char* rhs);
int HashTable_addString(struct HashTableT* table, const char* key, int value);
int HashTable_replaceString(struct HashTableT* table, const char* key, int value);
int HashTable_findString(struct HashTableT* table, const char* key);
int HashTable_removeString(struct HashTableT* table, const char* key);
int HashTable_addInt(struct HashTableT* table, int key, int value);
int HashTable_replaceInt(struct HashTableT* table, int key, int value);
int HashTable_findInt(struct HashTableT* table, int key);
int HashTable_removeInt(struct HashTableT* table, int key);
void HashTable_rewind(struct HashTableT* table);
int HashTable_next(struct HashTableT* table, int* key);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_HASHTABLE_H
