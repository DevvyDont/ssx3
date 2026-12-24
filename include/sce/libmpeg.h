#ifndef SCE_LIBMPEG_H
#define SCE_LIBMPEG_H

// Sony's SDK: the libmpeg functions the game calls.

#ifdef __cplusplus
extern "C" {
#endif
int sceMpegIsEnd(int* mpeg);
void sceMpegAddBs(void* dst, void* src, int size);
void sceMpegCreate(void* a, void* b, int size);
void sceMpegGetPicture(void* dma, void* data, int qwc);
void sceMpegInit(void);
void* sceMpegAddCallback(void* a, int n, void* fn, void* arg);
#ifdef __cplusplus
}
#endif

#endif // SCE_LIBMPEG_H
