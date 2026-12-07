// Host platform layer: hardware write watchpoints and a backtrace for SSX3_HEAP_GUARD (memwatch.c; round N11).
#ifndef PLAT_MEMWATCH_H
#define PLAT_MEMWATCH_H

#ifdef __cplusplus
extern "C" {
#endif

/** Watches the 4-byte word at @p address for writes in watch @p slot (0-3), replacing that slot's watch.
 * @return 0, or -1 where there is no watch (Windows, or the kernel refused) */
int PlatWatchArm(int slot, void* address);
/** Ends watch @p slot (nothing when it has none). */
void PlatWatchDisarm(int slot);
/** A backtrace of the caller on stderr (Linux; nothing on Windows). */
void PlatWatchBacktrace(void);

#ifdef __cplusplus
}
#endif

#endif /* PLAT_MEMWATCH_H */
