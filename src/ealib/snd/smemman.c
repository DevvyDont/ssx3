#include "common.h"
#include "ealib/snd.h"

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDSYS_setMemLimits);
#ifdef SKIP_ASM
// Sets the address range of sound memory the driver may use.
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
// Finds the largest unused block of sound memory.
int SNDSYS_getLargestUnusedMem(int *outAddr) {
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
// Shrinks a free span so that it ends at the sound heap's limit.
void SNDMEMI_constrain(int *freeAddr, int *freeSpace) {
    int x = *freeAddr;
    unsigned int lim = sndgs.mm->endaddr;
    if (lim < (unsigned int)(x + *freeSpace))
        *freeSpace = lim - x;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDMEMI_init);
#ifdef SKIP_ASM
// Sets up the sound system's memory heap in a buffer.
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
// Releases the sound system's memory (forwards to SNDMEM_gethighwater).
int SNDMEMI_restore(void) {
    return SNDMEM_gethighwater();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smemman", SNDMEMI_alloc);
#ifdef SKIP_ASM
/* SNDMEMI_alloc (EA snd library, smemman.c; On Tour's SNDMEMI_allocz minus its debug checks) */

// Allocates a 16-byte-aligned block from the sound heap.
void *SNDMEMI_alloc(int size) {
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
// Frees a block from the sound heap.
void SNDMEMI_free(void *address) {
    int i = 0;
    int heapOffset = (char *)address - sndgs.mm->pheap;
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
// Returns the sound output latency, or 0 when the sound system is not started.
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
