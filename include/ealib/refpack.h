#ifndef EALIB_REFPACK_H
#define EALIB_REFPACK_H

// EA's library code around refpack.

#ifdef __cplusplus
extern "C" {
#endif
int REF_decode(unsigned char* dst, unsigned char* src, int* used);
int sizerefpack(unsigned char* packed, int* outlen);
int unpacksizez(unsigned char* src);
int unpackz(unsigned char* src, unsigned char* dst);
void reftolpc(char* a_, void* out_);
void undxtpack(void* out, char* src, int w, int height, int fmt);
#ifdef __cplusplus
}
#endif

#endif // EALIB_REFPACK_H
