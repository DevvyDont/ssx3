#ifndef PLACEMENTNEW_H
#define PLACEMENTNEW_H

// Placement new: runs a constructor on memory the caller already holds. Units build their static objects in place
// (`new (&D_x) tARGB(...)`), and the host side of a hand-built object (`#if RETAIL_VTABLES` ... `#else`) is
// `new (p) cX(...)`. There is no <new> for the PS2 compiler here, so the units include this one definition.
inline void* operator new(unsigned int, void* p) { return p; }

#endif
