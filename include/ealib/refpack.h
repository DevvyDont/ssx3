#ifndef EALIB_REFPACK_H
#define EALIB_REFPACK_H

// RefPack, EA's LZ77: the bytes 0x10 (bit 0: with the packed size too; bit 7: sizes of 4 bytes) 0xFB, then the unpacked
// size, big-endian. unpackz and unpacksizez know the headers of EA's other packers, but do nothing for them.

#ifdef __cplusplus
extern "C" {
#endif
int unpack(void* src, void* dst);           // the unpacked size, 0 if it is not packed
int unpackz(unsigned char* src, unsigned char* dst);
int unpacksize(unsigned char* src);
int unpacksizez(unsigned char* src);
int REF_decode(unsigned char* dst, unsigned char* src, int* used);
int sizerefpack(unsigned char* packed, int* outlen); // outlen: of the packed data
#ifdef __cplusplus
}
#endif

#endif // EALIB_REFPACK_H
