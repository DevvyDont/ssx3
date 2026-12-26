#ifndef EALIB_FILE_H
#define EALIB_FILE_H

// Files read whole into a new block, which the caller frees (z: unpacked if they are packed), and two neighbours.
#ifdef __cplusplus
extern "C" {
#endif
void* FILE_load(const char* name, int flags);
void* FILE_loadz(const char* name, int flags);
void* FILE_loadsizez(const char* name, int* size, int align);
void* SHAPE_unpack(void* shape);                // the shape itself if it is not packed
void* MEM_fill(void* dst, int value, int size);
#ifdef __cplusplus
}
#endif

#endif
