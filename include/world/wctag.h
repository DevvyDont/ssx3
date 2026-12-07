#ifndef WORLD_WCTAG_H
#define WORLD_WCTAG_H

// The world cache's tag word (tWorldCacheDataTag, world/worldcache.h): the refcount in the low byte, (pointer >> 2) in
// the high 24 bits. Retail decodes it as (word >> 8) << 2, through the struct's bitfield or through views of the raw
// word (tables read as unsigned int arrays, helpers that take the word by value).
//
// PORT (round MEM1; notes/port/LIMITS.md, "World cache tags"): 24 bits of (pointer >> 2) reach 64 MB, and the host's
// arena reaches 128 MB (host/plat/mem.c). On the host a pointer at or above 64 MB is stored "far": the field holds
// kWcTagFar and the whole pointer sits in the tag word's shadow (host/plat/mem.c PlatWcTagSet: a host mapping
// outside the arena, at the word's offset in it). Below 64 MB the word is the PS2's. Every decoder reads through
// WcTagLoc: the struct's member (world/worldcache.h), WC_TAG_LOC at the views that read the raw word, and WC_TAG_ARG
// for the helpers that take the word (by reference on the host, so its address travels with it). On the PS2 both
// macros are retail's own spelling. A decoder that still computes (word >> 8) << 2 gets address 4 for a far tag and
// faults at once: it never reads the wrong data.
//
// The tag stays 4 bytes, so the tables and the game heap keep the PS2's layout. The shadow is outside the rollback
// set: a far tag is written only while sections load (no rollback point is taken then: notes/online/DETERMINISM.md),
// or it is one of the streamed image tags the rollback keeps live (pc/net/rollback.cpp BuildRanges).

#ifdef HOST
enum { kWcTagFar = 1 };

#ifdef __cplusplus
extern "C" {
#endif
/** Stores @p address in tag word @p word, keeping its refcount byte: the PS2's field below 64 MB, else far. */
void PlatWcTagSet(unsigned int* word, unsigned int address);
/** A far tag's pointer: the shadow of @p word (fatal for a word outside the arena: a copy of a tag). */
unsigned int PlatWcTagFar(const unsigned int* word);
#ifdef __cplusplus
}
#endif

/**
 * The (pointer >> 2) a tag word holds: the PS2's 24-bit field, or a far tag's shadow.
 *
 * @param w  the tag word, where the world cache keeps it (never a copy: the shadow is found by its address)
 * @return the pointer >> 2 (0: none)
 */
static inline unsigned int WcTagLoc(const unsigned int* w)
{
    unsigned int f = *w >> 8;
    return f != kWcTagFar ? f : PlatWcTagFar(w) >> 2;
}

#define WC_TAG_LOC(word) WcTagLoc((const unsigned int*)&(word))
#define WC_TAG_ARG const unsigned int&
#else
#define WC_TAG_LOC(word) ((word) >> 8)
#define WC_TAG_ARG unsigned int
#endif /* HOST */

#endif /* WORLD_WCTAG_H */
