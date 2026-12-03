// Host platform layer: plat/iop, the IOP side of the PS2 as seen from the EE (notes/port/PLATFORM.md).
//
// The game's bxIop_* functions (src/seg/seg_21A1C0.cpp) stay as they are; this file is the SIF library under them.
// The host has no IOP: a reboot or a module load succeeds at once (except the drivers of hardware the host doesn't
// have, below), and no module is ever resident. The behaviour of
// the IOP modules lives in the platform modules that consume it (plat/fs for CDVD and files, plat/audio, plat/input,
// plat/save, plat/net). The SIF RPC / command calls stay named-abort stubs (host/stubs/iop.c) until a crash shows
// who needs them.
//
// IOP RAM is a 2 MB host image (IopRamPtr), so IOP addresses keep their PS2 meaning on the EE side: the game packs
// them into 23-bit fields (the sound driver's voice keys), ORs KSEG1 into them (NetLib_startQueue) and hands them to
// SIF DMA, and never dereferences one. sceSifAllocIopHeap / sceSifFreeIopHeap (func_0042AD08) allocate in the image,
// and sceSifSetDma copies into it; the sound driver's own per-tick transfer goes to plat/audio (AudioSifDma).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "hostlog.h"
#include "iop.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Drivers for hardware the host lacks: the network adapter's DEV9 interface, its Ethernet (SMAP) and the modem
// (SPDUART). Their load fails, as on a console without the adapter: initOnline then leaves EnableOnline at 0 and
// skips the online RPC layer, so the game runs offline. TODO(plat/net): online play brings its own module.
static const char* const kAbsentHardware[] = { "\\DEV9.IRX;", "\\SMAP.IRX;", "\\SPDUART.IRX;" };
#define SCE_NO_DEVICE (-1)

/** func_00426408: sceSifInitRpc(mode). Nothing to set up: no RPC server exists on the host. */
void func_00426408(int mode)
{
    (void)mode;
}

#define IOP_HEAP_START 0x80000      // the heap's part of IOP RAM; below it the IOP kernel and the modules would sit
#define IOP_HEAP_ALIGN 0x100        // sysmem's allocation unit
#define IOP_HEAP_BLOCKS 256         // blocks allocated at once, at most

/**
 * The IOP RAM image. Heap, not .bss: the host image must stay below the game arena (plat/mem.c). Allocated on first
 * use, zeroed.
 */
static unsigned char* gIopRam;
/** The heap's blocks in use, sorted by address. */
static struct { unsigned int addr, size; } gHeap[IOP_HEAP_BLOCKS];
static int gHeapCount;

void* IopRamPtr(unsigned int addr, unsigned int size)
{
    unsigned int seg = addr & 0xE0000000u, phys = addr & 0x1FFFFFFFu;

    if (seg != 0 && seg != 0x80000000u && seg != 0xA0000000u)
        return NULL;
    if (phys >= IOP_RAM_SIZE || size > IOP_RAM_SIZE - phys)
        return NULL;
    if (!gIopRam && !(gIopRam = calloc(1, IOP_RAM_SIZE)))
        HostFatal("iop", "no memory for the IOP RAM image");
    return gIopRam + phys;
}

/** sceSifInitIopHeap: the heap is the IOP RAM image's upper part (IopRamPtr); nothing to set up. */
int sceSifInitIopHeap(void)
{
    return 0;
}

/**
 * sceSifAllocIopHeap: a block of IOP memory (first fit, 256-byte units, zeroed), as an IOP address; 0 when out of
 * memory. The snd library's IOP-CPU sample data (render kind 0x100, SNDPLATFORM_memalloc) and its driver block live
 * here.
 */
void* sceSifAllocIopHeap(unsigned int size)
{
    unsigned int at = IOP_HEAP_START, need = (size + IOP_HEAP_ALIGN - 1) & ~(unsigned int)(IOP_HEAP_ALIGN - 1);
    int i;

    if (!size || need < size || gHeapCount == IOP_HEAP_BLOCKS)
        return NULL;
    for (i = 0; i <= gHeapCount; i++) {
        unsigned int end = i < gHeapCount ? gHeap[i].addr : IOP_RAM_SIZE;
        if (end >= at && end - at >= need)
            break;
        if (i < gHeapCount)
            at = gHeap[i].addr + gHeap[i].size;
    }
    if (i > gHeapCount) {
        HostLog("iop", "sceSifAllocIopHeap(0x%x): out of IOP memory", size);
        return NULL;
    }
    memmove(&gHeap[i + 1], &gHeap[i], (size_t)(gHeapCount - i) * sizeof gHeap[0]);
    gHeap[i].addr = at;
    gHeap[i].size = need;
    gHeapCount++;
    memset(IopRamPtr(at, need), 0, need);
    return (void*)(uintptr_t)at;
}

/**
 * func_0042AD08: sceSifFreeIopHeap(address), the libkernl RPC to the IOP's heap server (func_0042AC90); 0 when the
 * block was freed, -1 when no block starts at @p address. SNDPLATFORM_memfree frees kind-0x100 bank data with it.
 * Its unit (src/seg/seg_325220.c, the SDK's kernel library) does not compile for the host, so this replaces the stub.
 */
int func_0042AD08(void* address)
{
    unsigned int addr = (unsigned int)(uintptr_t)address & 0x1FFFFFFFu;
    int i;

    for (i = 0; i < gHeapCount; i++)
        if (gHeap[i].addr == addr) {
            memmove(&gHeap[i], &gHeap[i + 1], (size_t)(gHeapCount - i - 1) * sizeof gHeap[0]);
            gHeapCount--;
            return 0;
        }
    HostLog("iop", "sceSifFreeIopHeap(%p): no block starts there", address);
    return -1;
}

/** Sony's sceSifDmaData: one SIF DMA descriptor (EE source, IOP destination). */
typedef struct SifDmaData {
    unsigned int data;              // the EE address
    unsigned int addr;              // the IOP address
    int size;                       // bytes
    int mode;                       // SIF_DMA_INT_I / _O, SIF_DMA_ERT: no meaning on the host
} SifDmaData;

/**
 * sceSifSetDma(descriptors, count): EE-to-IOP SIF DMA; returns a transfer id (never 0), and the transfer has
 * completed on return. The sound driver's per-tick command buffer goes to plat/audio (AudioSifDma); any other
 * transfer is copied into IOP RAM, and one whose destination is outside it stops the run.
 */
unsigned int sceSifSetDma(void* descriptors, int count)
{
    static unsigned int id;
    const SifDmaData* d = descriptors;
    int i;

    if (AudioSifDma(descriptors))
        return ++id ? id : ++id;
    for (i = 0; i < count; i++) {
        void* dst = IopRamPtr(d[i].addr, (unsigned int)d[i].size);
        if (!dst || d[i].size < 0)
            HostFatal("iop", "sceSifSetDma: 0x%x bytes from 0x%x to IOP 0x%x: not IOP RAM", d[i].size, d[i].data,
                      d[i].addr);
        memcpy(dst, (const void*)(uintptr_t)d[i].data, (size_t)d[i].size);
    }
    return ++id ? id : ++id;
}

/** sceSifDmaStat(id): below 0 once the transfer has completed, which sceSifSetDma's always has. */
int sceSifDmaStat(unsigned int id)
{
    (void)id;
    return -1;
}

/** sceSifRebootIop(image): reboots the IOP with a module image (bxIop_rebootWithDnasImage: DNAS271.IMG). Done. */
int sceSifRebootIop(const char* image)
{
    HostLog("iop", "reboot with %s (no IOP: nothing to do)", image);
    return 1;
}

/** sceSifSyncIop: nonzero once the reboot has finished, which on the host is at once. */
int sceSifSyncIop(void)
{
    return 1;
}

/**
 * sceSifLoadModule(path, argLength, args): loads an IRX. Every load succeeds with a new module id (the modules'
 * services come from the platform modules instead, see the file comment), except a driver of absent hardware.
 */
int sceSifLoadModule(const char* path, int argLength, const char* args)
{
    static int nextId = 1;
    unsigned int i;

    (void)argLength;
    (void)args;
    for (i = 0; i < sizeof kAbsentHardware / sizeof kAbsentHardware[0]; i++)
        if (strstr(path, kAbsentHardware[i])) {
            HostLog("iop", "load module %s -> %d (the host has no such hardware)", path, SCE_NO_DEVICE);
            return SCE_NO_DEVICE;
        }
    HostLog("iop", "load module %s -> id %d (no IOP: its service is a platform module)", path, nextId);
    return nextId++;
}

/**
 * sceSifSearchModuleByName(name): the id of a resident module, or a negative error. No module is resident on the
 * host, so callers take their "module absent" path (bxIop_installPowerOffHandler: no DEV9, so no power-off thread).
 */
int sceSifSearchModuleByName(const char* name)
{
    HostLog("iop", "search module %s: not resident", name);
    return -1;
}

/** sceSifStopModule(id, argLength, args, result): nothing runs, so stopping succeeds with result 0. */
int sceSifStopModule(int id, int argLength, const char* args, int* result)
{
    (void)argLength;
    (void)args;
    if (result)
        *result = 0;
    return id;
}

/** sceSifUnloadModule(id): succeeds. */
int sceSifUnloadModule(int id)
{
    return id;
}
