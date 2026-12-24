#ifndef BX_MEMNEW_H
#define BX_MEMNEW_H

// The tagged operator new: `new ("FocusMan", 0, 0) cFocusMan` takes its block from cMemMan_alloc.

extern "C" void* cMemMan_alloc(int size, const char* name, unsigned int type, int headersize);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");

#endif // BX_MEMNEW_H
