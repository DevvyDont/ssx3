#ifndef BX_DYNAMICMEM_H
#define BX_DYNAMICMEM_H

// bx/dynamicmem.cpp: its functions and data outside a class.

extern "C" int largebin_index(unsigned int sz);
void malloc_init_state(void* vself);

#endif // BX_DYNAMICMEM_H
