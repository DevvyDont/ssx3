#ifndef COMMON_H
#define COMMON_H

// Just include the Splat header for now.
#include "include_asm.h"

typedef unsigned int uint;

// The game's 64-bit words. ee-gcc's `long` is 8 bytes, a 32-bit host's 4, so 64-bit data is spelled int64_t (signed)
// or ulong / uint64_t (unsigned): `long` / `unsigned long` on the PS2 (the same types, so the same code and mangled
// names), the host's own 64-bit types under HOST. The PS2 types are declared here rather than through <stdint.h>:
// ee-gcc 2.95 has none of its own, and under Wine it would fall back to the host's glibc header.
#if defined(HOST)
#include <stdint.h>
#elif !defined(_SSX3_LOCAL_STDINT_H)
typedef long int64_t;
typedef unsigned long uint64_t;
#endif
typedef uint64_t ulong;

#ifdef __cplusplus
// A bool in a record copied as raw bytes (replay frames, saves): ee-gcc 2.95's bool is a 4-byte word, clang's 1 byte,
// so the host spells it as a 4-byte int and the record keeps the PS2 layout. The PS2 keeps bool (the same code).
#if defined(HOST)
typedef int bool32;
#else
typedef bool bool32;
#endif
#endif

// g++ 2.95's default static-initialization priority (gcc's DEFAULT_INIT_PRIORITY): a unit's generated
// __static_initialization_and_destruction_0(initialize, priority) builds and destroys its static objects only for it.
#define DEFAULT_INIT_PRIORITY 65535

#endif