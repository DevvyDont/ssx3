#ifndef EEVARARGS_H
#define EEVARARGS_H

// va_list, va_start(ap, last), va_arg(ap, T), va_copy(dst, src) and va_end(ap) for the game's variadic functions.
// The PS2 build's ee-gcc 2.95 has no <stdarg.h> here, so the game's code builds its argument pointer by hand in the
// EE EABI form of gcc 2.95's va-mips.h: va_start points at the first variadic argument in the register save area,
// and every argument takes an 8-byte slot. Under gcc / g++ 2.95 the macros expand to the hand-rolled forms the
// matched code used, so the PS2 build is unchanged (va_start ignores `last`, va_end is empty). The host build uses the
// compiler's own <stdarg.h>; other clang readers (the readability scorer, which has no system headers) get clang's
// builtins, which are what that <stdarg.h> defines.
#if defined(__GNUC__) && __GNUC__ < 3 && !defined(__clang__)
typedef char* va_list;
#define va_start(ap, last) \
    ((ap) = (char*)__builtin_next_arg() - (__builtin_args_info(2) < 8 ? (8 - __builtin_args_info(2)) * 8 : 0))
#define va_arg(ap, T) (*(T*)(((ap) += 8) - 8))
#define va_copy(dst, src) ((dst) = (src))
#define va_end(ap)
#elif defined(HOST)
#include <stdarg.h>
#else
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, T) __builtin_va_arg(ap, T)
#define va_copy(dst, src) __builtin_va_copy(dst, src)
#define va_end(ap) __builtin_va_end(ap)
#endif

#endif
