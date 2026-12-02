#ifndef PLACEMENTNEW_H
#define PLACEMENTNEW_H

// Placement new: runs a constructor on memory the caller already holds. Units build their static objects in place
// (`new (&D_x) tARGB(...)`), and the host side of a hand-built object (`#if RETAIL_VTABLES` ... `#else`) is
// `new (p) cX(...)`. There is no <new> for the PS2 compiler here, so the units include this one definition.
// __SIZE_TYPE__ is the compiler's size_t (unsigned int for ee-gcc and a 32-bit host; the first parameter must be
// size_t on a 64-bit one). A unit that also includes <new> would still see a second definition.
inline void* operator new(__SIZE_TYPE__, void* p) { return p; }

#endif
