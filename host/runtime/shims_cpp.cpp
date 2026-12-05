// Host C++ runtime shims: names the game's C units call by their g++ 2.95 spelling, which the host's C++ definitions
// don't carry (clang mangles them its own way).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).

// The fork's declaration of the global operator delete (src/bx/memman.cpp defines it).
void operator_delete(int* p);

// operator_delete__FPi: the global operator delete under its g++ 2.95 name. The C unit src/seg/seg_32F020.c (the RCMP
// system's deleting destructor) calls it by that name, as a C caller has to.
extern "C" void operator_delete__FPi(int* p)
{
    operator_delete(p);
}

// The global operator delete. On the PS2 a `delete` expression reaches the game's operator delete (memman.cpp's
// operator_delete: cMemMan); clang's deleting destructors call ::operator delete(void*) (_ZdlPv), which would
// otherwise bind to the host libstdc++'s (glibc free) and abort on a block of the game arena (BOOT.md crash 25).
// The game allocates only through its own named operator new (operator_new__FUi, ...; nothing calls ::operator
// new(size_t)), so a block inside the arena or its uncached mirrors goes back to cMemMan, a host object that stands in
// for a PS2 object (round N0E: host/plat/arena.h, PlatHostObjectAlloc) to PlatHostObjectFree, and anything else (the
// host C++ library's own allocations) to the C library.
#include <stdlib.h>

#include "plat/eemem.h"
#include "../plat/arena.h"


static bool InGameArena(void* p)
{
    unsigned int arenaLo, arenaHi;
    PlatArenaRange(&arenaLo, &arenaHi);     // the whole arena: the presentation pool's blocks are game blocks too
    unsigned long a = (unsigned long)p, lo = (unsigned long)PlatHeapStart(), hi = arenaHi;
    for (unsigned long mirror = 0; mirror <= 0x30000000ul; mirror += 0x10000000ul) {
        if (mirror != 0x10000000ul && a >= lo + mirror && a < hi + mirror) {
            return true;
        }
    }
    return false;
}

static void HostDelete(void* p)
{
    if (p == 0) {
        return;
    }
    if (InGameArena(p)) {
        operator_delete((int*)p);
    } else if (!PlatHostObjectFree(p)) {
        free(p);
    }
}

void operator delete(void* p) throw()
{
    HostDelete(p);
}

void operator delete[](void* p) throw()
{
    HostDelete(p);
}
