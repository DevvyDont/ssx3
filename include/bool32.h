#ifndef BOOL32_H
#define BOOL32_H

#ifdef __cplusplus
// A bool in a record copied as raw bytes (replay frames, saves): ee-gcc 2.95's bool is a 4-byte word, clang's 1 byte,
// so the host spells it as a 4-byte int and the record keeps the PS2 layout. The PS2 keeps bool (the same code).
#if defined(HOST)
typedef int bool32;
#else
typedef bool bool32;
#endif
#endif

#endif /* BOOL32_H */
