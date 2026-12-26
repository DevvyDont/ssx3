#ifndef EALIB_MEM_H
#define EALIB_MEM_H

// EA's library code around mem.

#ifdef __cplusplus
extern "C" {
#endif
extern char* MEM_blockStateNameTable[];
extern int (*MEM_outOfMemoryHook)(int, int, int);
extern int MEM_errorCode;
extern void* MEM_defaultClass;

int MEM_comment(void* allocation);
int MEM_tailsize(int ignoredName, int id);
void MEM_clear(void* dst, int n);
void MEM_copy(void* dst, const void* src, int n);
void MEM_move(void* dst, void* src, int n);
void MEM_printclassf(void* thing, const char* fmt, void (*cb)(const char*, ...));
void* MEM_alloc(void* name, int size, int memtype);
void* MEM_allocalign(void* name, int size, int alignment, int hdrSize, int memType) __asm__("MEM_allocalign__FPv");
void* MEM_allocaligna(void* tag, int size, int align, int hdrsize, int flags, int abortflag);
void* MEM_free(void* self);
#ifdef __cplusplus
}
#endif
#ifdef __cplusplus
int MEM_name(void* self);
#endif

#endif // EALIB_MEM_H
