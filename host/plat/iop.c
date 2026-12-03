// Host platform layer: plat/iop, the IOP side of the PS2 as seen from the EE (notes/port/PLATFORM.md).
//
// The game's bxIop_* functions (src/seg/seg_21A1C0.cpp) stay as they are; this file is the SIF library under them.
// The host has no IOP: a reboot or a module load succeeds at once (except the drivers of hardware the host doesn't
// have, below), and no module is ever resident. The behaviour of
// the IOP modules lives in the platform modules that consume it (plat/fs for CDVD and files, plat/audio, plat/input,
// plat/save, plat/net). The SIF RPC / command / DMA calls stay named-abort stubs (host/stubs/iop.c) until a crash
// shows who needs them.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "hostlog.h"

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

/** sceSifInitIopHeap: IOP heap allocations (sceSifAllocIopHeap) are host memory, so there is nothing to set up. */
int sceSifInitIopHeap(void)
{
    return 0;
}

/**
 * sceSifAllocIopHeap: a block of IOP memory, which on the host is host memory (zeroed); 0 when out of memory. The snd
 * library's IOP-CPU sample data (render kind 0x100, SNDPLATFORM_memalloc) lives here.
 */
void* sceSifAllocIopHeap(unsigned int size)
{
    return calloc(1, size);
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
