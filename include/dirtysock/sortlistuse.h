#ifndef DIRTYSOCK_SORTLISTUSE_H
#define DIRTYSOCK_SORTLISTUSE_H

// DirtySock's sorted list and hash table as their C users see them. The list keeps pointers to the users' records,
// whatever they are; where a record stands in it is an item, which the table keeps under the record's key (an int,
// never 0).

#include "dirtysock/sortlist.h"

void* lobbyman_alloc(int size);         // what the game gives DirtySock for its memory (online/lobbyman)
void lobbyman_free(void* block);

int HashTable_findString(struct HashTableT* table, const char* key);
int SortList_add(struct SortListT* list, void* record);
int SortList_bumpChanged(struct SortListT* list, int inc);
void SortList_setValue(struct SortListT* list, int item, void* record);
void* SortList_getAt(struct SortListT* list, int i);
void* SortList_getValue(struct SortListT* list, int item);
void* SortList_remove(struct SortListT* list, int item);

#endif // DIRTYSOCK_SORTLISTUSE_H
