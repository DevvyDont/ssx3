#ifndef EALIB_MEM_H
#define EALIB_MEM_H

// EA's library code around mem.

#ifdef __cplusplus
extern "C" {
#endif
extern char* MEM_blockStateNameTable[];
extern int (*MEM_outOfMemoryHook)(int, int, int);
extern int MEM_errorCode;
extern int MEM_defaultClass;
extern unsigned short crctab[];                  // MEM_crc16's table

int MEM_initblock(struct MEMBLOCK* block, const char* name, int size, int infosize, int memtype, struct MEMBLOCK* prev,
                  struct MEMBLOCK* next);
int MEM_comment(void* mem);
int MEM_tailsize(const char* name, int memtype);
void MEM_clear(void* dst, int n);
void MEM_copy(void* dst, const void* src, int n);
void MEM_move(void* dst, void* src, int n);
void MEM_printclassf(int memtype, const char* fmt, void (*print)(const char*, ...));
// abortflag asks for an abort when there is no room; nothing reads it.
void* MEM_allocaligna(const char* name, int size, int align, int hdrsize, int memtype, int abortflag);
void* MEM_allocalign(const char* name, int size, int align, int hdrsize, int memtype);
void* MEM_alloc(const char* name, int size, int memtype);       // aligned to 128 bytes
void* MEM_free(void* p);
#ifdef __cplusplus
}
#endif
#ifdef __cplusplus
const char* MEM_name(void* mem);
#endif

#endif // EALIB_MEM_H
