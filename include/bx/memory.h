#ifndef BX_MEMORY_H
#define BX_MEMORY_H

// The game's allocator (cMemMan) as plain functions, and the operators new and delete it stands behind.

struct cScriptHeap;

extern int cMemMan_m_initialized;
extern unsigned int cMemMan_m_heap;
extern unsigned int cMemMan_m_heapSize;
extern void* cMemMan_m_mutex[16];

extern "C" void cMemMan_internalFree(void* block);
extern "C" void cMemMan_validate();
extern "C" void operator_delete1(void* self);
extern "C" void* cMemMan_internalAlloc(unsigned int size, unsigned int align, int flags, int top);
extern "C" void* cMemMan_internalResizeBlock(void* old, unsigned int size);
extern "C" unsigned int cMemMan_internalBlockSize(void* block);
void cMemMan_free(void* p);
void operator_delete(int* p);
void operator_delete_array(void* self) __asm__("operator_delete_array__FPv");
void* operator_new(unsigned int size, const char* name, unsigned int type, int headersize) __asm__("operator_new__FUi");
void* operator_new1(int size);
void* operator_new_array(unsigned int size, cScriptHeap* heap) __asm__("operator_new_array__FPv");

#endif // BX_MEMORY_H
