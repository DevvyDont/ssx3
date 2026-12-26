#include "common.h"
#include "ealib/snd.h"

#ifdef SKIP_ASM
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDSYS_setMemLimits);
#ifdef SKIP_ASM
/**
 * Sets the address range of sound memory the driver may use.
 *
 * Calls SNDPLATFORM_memlimits inside the critical section. Called by cPS2SoundManager::SetSoundMemLoadLimits,
 * cPS2SoundManager::RestoreSoundMemLoadLimits, cPS2SoundManager::AllocSoundMem, cPS2SoundManager::Shutdown and
 * cPS2SoundManager::FreeTopBlock.
 *
 * @param startAddr  first usable address
 * @param endAddr  end of the usable range
 * @return SNDPLATFORM_memlimits's result
 */
int SNDSYS_setMemLimits(int startAddr, int endAddr) {
    int result;

    SNDSYS_entercritical();
    result = SNDPLATFORM_memlimits(startAddr, endAddr);
    SNDSYS_leavecritical();
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDSYS_getLargestUnusedMem);
#ifdef SKIP_ASM
extern int SNDPLATFORM_memlargestunused(int);

/**
 * Finds the largest unused block of sound memory.
 *
 * Calls SNDPLATFORM_memlargestunused inside the critical section. Called by cPS2SoundManager::Init and cPS2SoundManager::AllocSoundMem.
 *
 * @param outAddr  receives the block's address
 * @return the block's size
 */
int SNDSYS_getLargestUnusedMem(int outAddr) {
    int largest;

    SNDSYS_entercritical();
    largest = SNDPLATFORM_memlargestunused(outAddr);
    SNDSYS_leavecritical();
    return largest;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDMEMI_constrain);
#ifdef SKIP_ASM
struct G_5BA0 { char pad[0xC]; unsigned int lim; };
/**
 * Shrinks a free span so that it ends at the sound heap's limit.
 *
 * Clamps the space so that address + space does not pass the heap state's end (+0xC of D_0050AB1C). Called by
 * SNDMEMI_alloc for every candidate gap.
 *
 * @param freeAddr  in: the span's heap offset
 * @param freeSpace  in/out: the span's size
 */
void SNDMEMI_constrain(int *freeAddr, int *freeSpace) {
    int x = *freeAddr;
    unsigned int lim = ((struct G_5BA0*)sndgs.mm)->lim;
    if (lim < (unsigned int)(x + *freeSpace))
        *freeSpace = lim - x;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDMEMI_init);
#ifdef SKIP_ASM
/**
 * Sets up the sound system's memory heap in a buffer.
 *
 * Uses the start of the buffer as the heap state (the sound driver state sndgs +0x234): the data start 16-byte
 * aligned after 0x18 bytes, the record table growing down from the end - 8, the size, the free end (size - 15 - 0x20)
 * and the low-water mark (size - 15). Called by SNDSYSI_init.
 *
 * @param heap  the buffer
 * @param heapSize  its size in bytes
 */
void SNDMEMI_init(struct SNDMEMSTATE *heap, int heapSize) {
    // ORIGINAL-PTR: EA's sound heap carves one raw buffer (On Tour: SNDMEMI_init(void* pheap, int size)): the state
    // at its start, the 16-byte aligned data after it and the allocation records growing down from its end
    sndgs.mm = heap;
    heap->heapsize = heapSize;
    sndgs.mm->r = (struct SNDMEMREC *)((char *)heap + heapSize - 8);
    heapSize -= 0xF;
    sndgs.mm->pheap = (char *)(heap + 1);
    sndgs.mm->pheap += 0xF;
    sndgs.mm->pheap = (char *)((unsigned int)sndgs.mm->pheap & 0xFFFFFFF0);
    sndgs.mm->endaddr = heapSize - 0x20;
    sndgs.mm->lowmark = heapSize;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDMEMI_restore);
#ifdef SKIP_ASM
/**
 * Releases the sound system's memory (forwards to SNDMEM_gethighwater).
 *
 * Called by SNDSYS_restore during shutdown, which returns the result.
 *
 * @return SNDMEM_gethighwater's result
 */
int SNDMEMI_restore(void) {
    return SNDMEM_gethighwater();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDMEMI_alloc);
#ifdef SKIP_ASM
/* SNDMEMI_alloc (EA snd library, smemman.c; On Tour's SNDMEMI_allocz minus its debug checks) */

void *SNDMEMI_alloc_5C60(int size) __asm__("SNDMEMI_alloc");
/**
 * Allocates a 16-byte-aligned block from the sound heap.
 *
 * First fit over the gaps between the allocation records (sorted, stored downward from the end of the heap), each gap
 * clamped with SNDMEMI_constrain; the new record is inserted in order, the free end shrinks by 8 for it and the low-water
 * mark (lowmark) is updated. Used by SNDSYSI_init and the driver's table and voice setup.
 *
 * @param size  bytes wanted (rounded up to 16)
 * @return the block, or 0 when nothing fits
 */
void *SNDMEMI_alloc_5C60(int size) {
    struct SNDMEMREC *pcurrec;
    struct SNDMEMREC *pprevrec;
    void *allocated;
    unsigned int freeaddr;
    int freespace;
    int lowmark;
    int i = 0;
    int j;

    size += 15;
    size &= ~15;
    if (sndgs.mm->nummallocs == 0) {
        freeaddr = 0;
        freespace = sndgs.mm->endaddr;
        SNDMEMI_constrain(&freeaddr, &freespace);
        if (freespace >= size) goto alloc;
        else goto fail;
    } else {
        for (i = 0; sndgs.mm->nummallocs < i; i--) {
            pcurrec = &sndgs.mm->r[i];
            if (i == 0) {
                freeaddr = 0;
                freespace = pcurrec->addr;
            } else {
                pprevrec = &sndgs.mm->r[i + 1];
                freeaddr = pprevrec->addr + pprevrec->size;
                freespace = pcurrec->addr - freeaddr;
            }
            SNDMEMI_constrain(&freeaddr, &freespace);
            if (freespace >= size) {
                for (j = sndgs.mm->nummallocs; j < i; j++) {
                    sndgs.mm->r[j] = sndgs.mm->r[j + 1];
                }
                goto alloc;
            }
        }
        pprevrec = &sndgs.mm->r[i + 1];
        freeaddr = pprevrec->addr + pprevrec->size;
        freespace = sndgs.mm->endaddr - freeaddr;
        SNDMEMI_constrain(&freeaddr, &freespace);
        if (freespace < size) {
            goto fail;
        }
    }
alloc:
    pcurrec = &sndgs.mm->r[i];
    pcurrec->addr = freeaddr;
    pcurrec->size = size;
    sndgs.mm->nummallocs--;
    sndgs.mm->endaddr -= sizeof(struct SNDMEMREC);
    allocated = sndgs.mm->pheap + freeaddr;
    lowmark = sndgs.mm->endaddr - (freeaddr + size);
    if (lowmark < sndgs.mm->lowmark) {
        sndgs.mm->lowmark = lowmark;
    }
    return allocated;
fail:
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDMEMI_free);
#ifdef SKIP_ASM
void SNDMEMI_free_5E98(char *) __asm__("SNDMEMI_free");

/**
 * Frees a block from the sound heap.
 *
 * Finds the record whose offset matches (address - heap start), removes it, closes the gap in the record table and
 * gives its 8 bytes back to the free end. An unknown address is ignored.
 *
 * @param address  the block's address
 */
void SNDMEMI_free_5E98(char *address) {
    int i = 0;
    int heapOffset = address - sndgs.mm->pheap;
    if (sndgs.mm->nummallocs >= 0) return;
    while (1) {
        struct SNDMEMSTATE *memState = sndgs.mm;
        struct SNDMEMREC *rec = &memState->r[i];
        if (rec->addr == heapOffset) {
            memState->nummallocs++;
            sndgs.mm->endaddr += 8;
            if (!(sndgs.mm->nummallocs < i)) return;
            do {
                sndgs.mm->r[i] = sndgs.mm->r[i - 1];
                i--;
            } while (sndgs.mm->nummallocs < i);
            return;
        }
        i--;
        if (!(memState->nummallocs < i)) return;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDPROFILE_outputlatency);
#ifdef SKIP_ASM
/**
 * Returns the sound output latency, or 0 when the sound system is not started.
 *
 * Forwards to SNDPLATFORM_outputlatency. The movie player's RCMP_AV_PLAYER::SyncedAudioTime subtracts it from the audio play position.
 *
 * @return the latency (in ms, as RCMP_AV_PLAYER::SyncedAudioTime uses it)
 */
int SNDPROFILE_outputlatency(void) {
    int latencyMs;
    if (sndgs.installed != 0) {
        latencyMs = SNDPLATFORM_outputlatency();
    } else {
        latencyMs = 0;
    }
    return latencyMs;
}
#endif
