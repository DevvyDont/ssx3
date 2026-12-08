/*
 * Minimal <stdint.h> for the PS2 build (SN ee-gcc 2.95.3 under Wine). Committed: the build needs it on Linux.
 * The compiler's only system include fallback is the host's /usr/include, whose glibc headers it can't parse
 * (DevvyDont/ssx3#1); configure.py puts include/gcc on every compile line with -isystem.
 *
 * Started from tools/macos/include/stdint.h, corrected for this compiler's measured type sizes:
 * int = 4, long = 8, long long = 16 (!), pointer = 4. So the 64-bit types use `long`, not `long long`.
 */
#ifndef _SSX3_LOCAL_STDINT_H
#define _SSX3_LOCAL_STDINT_H

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef long int64_t;
typedef unsigned long uint64_t;

typedef int intptr_t;
typedef unsigned int uintptr_t;

#endif
