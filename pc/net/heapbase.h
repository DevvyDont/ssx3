/** @file heapbase.h The game heap a co-op world's load starts from (heapbase.cpp, round LODGE1). */
#ifndef PC_NET_HEAPBASE_H
#define PC_NET_HEAPBASE_H
#ifdef __cplusplus
extern "C" {
#endif

/** The heap's layout now (every block's place and size, the small-block pools' slots in use), logged as @p name. */
unsigned int PcHeapBaseHash(const char* name);

/** The game module is about to be built (hook game_start): a co-op world's small-block pools in address order. */
void PcHeapBaseStart(void);

/** The front end is about to be built (hook fe_start): after a co-op world its small blocks stay out of the world's. */
void PcHeapBaseMenus(void);

/**
 * Before a game heap allocation (heap_guard_size, every thread), while PcHeapBaseSide is not -1: each small-block
 * pool's free list starts on the side of the line that is due, the slots of the other behind.
 */
void PcHeapBaseAlloc(void);
extern volatile int PcHeapBaseSide;     // 1: a co-op world is loading or stands; 0: the menus after one; -1: neither

/** The layout this co-op world had at its barrier: the same for every load whose snapshot fits another's; 0: none. */
unsigned int PcHeapBaseWorld(void);

/** A test's aid (SSX3_HEAP_SHIFT): after a co-op world's block named @p name was allocated (heapbase.cpp). */
void PcHeapBaseShift(const char* name);

#ifdef __cplusplus
}
#endif
#endif
