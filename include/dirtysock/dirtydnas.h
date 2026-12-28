#ifndef DIRTYSOCK_DIRTYDNAS_H
#define DIRTYSOCK_DIRTYDNAS_H

// DirtySock's side of DNAS, Sony's check of the disc and the console for online games. The library comes from the disc
// as an object file; the game links it itself.

#ifdef __cplusplus
extern "C" {
#endif
// The library's three routines.
extern void (*DirtyDnas_relInitEntry[])(void* params, int version);
extern int (*DirtyDnas_relUpdtEntry[])(int cancel);
extern int (*DirtyDnas_relExitEntry[])(void* info);

// What the library may call: the addresses of 59 functions (seg/seg_2FE810.c).
void DirtyDnas_importTable(void);
void DirtyDnas_importTableEnd(void);

int DirtyDnas_loadModule(char* image, int imageSize);       // below 0: which part of it is missing
void DirtyDnas_init(void* params);
int DirtyDnas_update(int cancel);          // 0: finished
int DirtyDnas_exit(void* info);
void DirtyDnas_run(void* params, void* info, int (*poll)(void* context), void* context);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_DIRTYDNAS_H
