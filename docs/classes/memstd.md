# EA's standard heap (include/mem/memstd.h, src/mem/memstd.cpp): where the names come from

**Sources.** *On Tour*: the debug data of SSX On Tour (mem/all_in_one_mem.cpp): MEMBLOCK, FREEBLOCK and MEMCLASS with their
members and order (its `bool hasmutex` is a word in retail), and the functions' names and arguments. *Retail*:
MEMCLASS_create fills every member of MEMCLASS except `freeadr`, which nothing uses.

Ours: the enumerators' names (the values are retail's), `kMemError_...`, MEMBLOCK::data, MEMCLASS::get, `blockOf`,
clearMemClassBuffer, blockSize and resizeBlock.

**The two heaps.** Since cMemMan (bx/memman) the game allocates elsewhere. MEM_alloc and the others without an underscore
go to operator new, MEM_free to cMemMan_free. Only `_MEM_...` and MEMCLASS use this heap, and nothing in the game calls
those: MEM_initadr, which would create class 0, has no caller either.

**The free-list functions** (FREE_find, FREE_findlargest, FREE_gettotalfree, FREE_add, FREE_remove) are inline functions of
the header: retail has a copy of each at the end of the unit, and their code inside MEM_largestunused, MEM_totalunused,
_MEM_free, _MEM_resize, _MEM_allocaligna, MEMCLASS_create and MEMCLASS::link. Written so, with `-fforce-addr`, the two
FAKEMATCH asserts that MEM_largestunused and MEM_totalunused had are gone.

MEM_largestunused and MEM_totalunused were first matched in peak3project's fork (github.com/peak3project/ssx3).
