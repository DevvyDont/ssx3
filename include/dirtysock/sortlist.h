#ifndef DIRTYSOCK_SORTLIST_H
#define DIRTYSOCK_SORTLIST_H

// EA's library code around sortlist.

struct SortListT;
union SortListNodeT;

#ifdef __cplusplus
extern "C" {
#endif
int _Utf8DecodeStringToUCS2(unsigned short* dst, int size, char* src);
int SortList_compareItems(struct SortListT* list, union SortListNodeT** lhs, union SortListNodeT** rhs);
int SortList_getCount(struct SortListT* list);
int SortList_getPassCount(struct SortListT* list);
int SortList_getUserWord(struct SortListT* list);
int SortList_grow(struct SortListT* list);
int SortList_update(struct SortListT* list);
struct SortListT* SortList_create(int initialSize, int growCount, int growPercent);
void LobbyUtil_mergeSort(struct SortListT*, union SortListNodeT**, int, int,
                         int (*)(struct SortListT*, union SortListNodeT**, union SortListNodeT**));
void SortList_destroy(struct SortListT* list);
void SortList_setUserWord(struct SortListT* list, int value);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_SORTLIST_H
