#ifndef PLAT_EEMEM_H
#define PLAT_EEMEM_H
// PORT: the EE's main memory as the game manages it. On the PS2, systemInit hands everything from just past newlib's
// first malloc block up to EndOfHeap() to cMemMan; on a host the C library owns malloc's heap, so the platform layer
// (notes/port/PLATFORM.md, plat/mem) reserves the arena and says where it starts. Host builds only.

#ifdef __cplusplus
extern "C" {
#endif

/** The start of the game's heap arena (64-byte aligned); EndOfHeap() is its end. */
char* PlatHeapStart(void);

#ifdef __cplusplus
}
#endif

#endif /* PLAT_EEMEM_H */
