// Host platform layer: plat/gfx, the renderer slot counters (debug: SSX3_GFX_LOG). Never compiled by the PS2 build.
//
// Every cNullGraphicsMan slot counts its calls; the list of slots a run calls is the renderer interface the game
// actually uses (notes/port/PORT_LAYER.md P2). C, so that the system headers stay out of the game's C++ units
// (glibc's sys/types.h `ulong` clashes with include/common.h's).
#ifndef HOST_GFX_GFXSLOTS_H
#define HOST_GFX_GFXSLOTS_H

#ifdef __cplusplus
extern "C" {
#endif

/** One renderer entry point's call counter (a function-local static, linked into the list on its first call). */
typedef struct sGfxSlot {
    const char* mName;
    unsigned int mCalls;
    struct sGfxSlot* mNext;
} sGfxSlot;

/**
 * Counts a call of @p slot. With SSX3_GFX_LOG set in the environment, the first call of each slot is logged with its
 * arguments (printf @p fmt), and the per-slot counts are printed at exit and on SIGTERM / SIGINT / SIGUSR1 (before
 * hwmap's trap table, which the handler chains to).
 */
void GfxSlotCalled(sGfxSlot* slot, const char* fmt, ...) __attribute__((format(printf, 2, 3)));

#ifdef __cplusplus
}
#endif

/** Counts the enclosing renderer slot @p name; the rest is the printf format and arguments of its first-call log. */
#define GFX_SLOT(name, ...)                                                                                          \
    do {                                                                                                             \
        static sGfxSlot gfxSlot_ = {name, 0, 0};                                                                     \
        GfxSlotCalled(&gfxSlot_, __VA_ARGS__);                                                                       \
    } while (0)

#endif /* HOST_GFX_GFXSLOTS_H */
