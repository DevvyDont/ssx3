#include "common.h"
#include "bx/appman.h"
#include "main/game.h"
#include "main/streampause.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "main/ssxapp.h"

//99.67%
INCLUDE_ASM("main/streampause", construct__12cStreamPause);
#ifdef SKIP_ASM
/**
 * Allocates and constructs the game's stream-pause object.
 *
 * `new` allocates the 4-byte cGenericStreamPause through cMemMan_alloc, named "GenericStreamPause" (type
 * 0x20000000; there is no null check). cGame::load keeps the result in StreamPause.
 *
 * @return the new stream pause
 */
cStreamPause* cStreamPause::construct()
{
    return new ("GenericStreamPause", 0x20000000, 0) cGenericStreamPause;
}
#endif

//100%
INCLUDE_ASM("main/streampause", func_00242D50);
#ifdef SKIP_ASM
/**
 * Returns @p self; the variadic body only spills the argument registers (no callers or references).
 *
 * @return @p self
 */
extern "C" void* func_00242D50(void* self, ...)
{
    return self;
}
#endif
//100%
INCLUDE_ASM("main/streampause", lexicographical_compare1);
#ifdef SKIP_ASM
/**
 * Compares two signed-char ranges lexicographically (the STL lexicographical_compare).
 *
 * @param first1  start of the first range
 * @param last1  end of the first range
 * @param first2  start of the second range
 * @param last2  end of the second range
 * @return true when the first range orders before the second (a smaller element first, or a proper prefix)
 */
extern "C" bool lexicographical_compare1(signed char *first1, signed char *last1, signed char *first2, signed char *last2) {
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 < *first2) return true;
        if (*first2 < *first1) return false;
    }
    return first1 == last1 && first2 != last2;
}
#endif
//100%
INCLUDE_ASM("main/streampause", __lexicographical_compare_3way1);
#ifdef SKIP_ASM
/**
 * Three-way compares two signed-char ranges lexicographically (the STL lexicographical_compare_3way).
 *
 * @param first1  start of the first range
 * @param last1  end of the first range
 * @param first2  start of the second range
 * @param last2  end of the second range
 * @return -1 when the first range orders first, 1 when the second does, 0 when they are equal
 */
extern "C" int __lexicographical_compare_3way1(signed char *first1, signed char *last1, signed char *first2, signed char *last2) {
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 < *first2) return -1;
        if (*first2 < *first1) return 1;
    }
    if (first2 == last2) return first1 != last1;
    return -1;
}
#endif
//100%
INCLUDE_ASM("main/streampause", stlList_clear);
#ifdef SKIP_ASM
/**
 * Clears a linked list: frees every node of the circular list whose sentinel is at +0x4, then relinks the sentinel to
 * itself.
 *
 * Each node's next link is at +0x0 and is freed with operator_delete(); the sentinel's next (+0x0) and prev (+0x4) are
 * set back to the sentinel.
 */
extern "C" void stlList_clear(void *self) {
    int **head = *(int ***)((char*)self + 4);
    int **node = (int **)*head;
    int **next;

    while (node != head) {
        next = (int **)*node;
        operator_delete((int*)node);
        node = next;
        head = *(int ***)((char*)self + 4);
    }
    **(int ***)((char*)self + 4) = *(int **)((char*)self + 4);
    *(int ***)((char*)*(int ***)((char*)self + 4) + 4) = *(int ***)((char*)self + 4);
}
#endif
