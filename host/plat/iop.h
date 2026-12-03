// Host platform layer: plat/iop's IOP RAM (iop.c): the IOP's 2 MB as a host image, so IOP addresses stay IOP
// addresses on the EE side (sceSifAllocIopHeap, SIF DMA destinations, the sound driver's voice keys). Never compiled
// by the PS2 build.
#ifndef HOST_PLAT_IOP_H
#define HOST_PLAT_IOP_H
#ifdef __cplusplus
extern "C" {
#endif

#define IOP_RAM_SIZE 0x200000   // the IOP's RAM: 2 MB, physical addresses 0..0x1FFFFF

/**
 * The host address of IOP address @p addr (physical, or its KSEG0 / KSEG1 alias 0x80000000 / 0xA0000000) for @p size
 * bytes, or NULL when the range is not inside IOP RAM.
 */
void* IopRamPtr(unsigned int addr, unsigned int size);

/**
 * plat/audio's part of sceSifSetDma: takes the sound driver's per-tick transfer (SNDDRV_thread's command buffer) and
 * returns 1, or returns 0 for any other transfer. Defined in audio.c.
 */
int AudioSifDma(const void* descriptors);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_IOP_H */
