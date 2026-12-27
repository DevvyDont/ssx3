#ifndef UTIL_HUFF_H
#define UTIL_HUFF_H

// EA's Huffman packer with run lengths ("Huffman RLE"), for replays. Names, members and signatures are On Tour's
// (util/all_in_one_util.cpp); the types' names and HUFF_pack's use of `last` and `k` are ours.

#include "bx/memory.h"
#include "layout.h"

// The first two bytes of packed data (names ours).
enum {
    kHuffPlain = 0x30FB,
    kHuffDelta = 0x32FB,            // each byte is the difference from the one before
    kHuffDoubleDelta = 0x34FB,      // the same twice
    kHuffTwoSizes = 0x100           // set: a second length follows, that of the data before the difference passes
};

struct HuffEncodeContext {
    static void operator delete(void* p) { operator_delete((int*)p); }

    char qleapcode[256];                // 0x0000  the bytes whose place in the table is written
    unsigned int count[768];            // 0x0100  of the bytes, then of the differences, then of the runs by length
    unsigned int bitnum[17];            // 0x0D00  how many codes of each length
    unsigned int repbits[252];          // 0x0D44  HUFF_writenum's lengths ...
    unsigned int repbase[252];          // 0x1134  ... and the first number of each
    unsigned int tree_left[520];        // 0x1524  the tree, nodes from 256 on
    unsigned int tree_right[520];       // 0x1D44
    unsigned int bitsarray[256];        // 0x2564  each byte's code: its length ...
    unsigned int patternarray[256];     // 0x2964  ... and its bits
    unsigned int masks[17];             // 0x2D64  the low bits, by how many
    unsigned int packbits;              // 0x2DA8  the bits not written yet
    unsigned int workpattern;           // 0x2DAC
    unsigned char* buffer;              // 0x2DB0  the data
    unsigned char* bufptr;              // 0x2DB4  its end
    int flen;                           // 0x2DB8
    unsigned int csum;                  // 0x2DBC  the sum of the bytes
    unsigned int mostbits;              // 0x2DC0  the longest code
    unsigned int codes;                 // 0x2DC4  how many there are
    unsigned int chainused;             // 0x2DC8
    unsigned int clue;                  // 0x2DCC  the first clue byte
    unsigned int dclue;                 // 0x2DD0  the first that stands for a difference
    unsigned int clues;                 // 0x2DD4  how many of them
    unsigned int dclues;                // 0x2DD8
    int mindelta;                       // 0x2DDC  the differences they stand for
    int maxdelta;                       // 0x2DE0
    unsigned int plen;                  // 0x2DE4  written so far
    unsigned int ulen;                  // 0x2DE8
    unsigned int sortptr[256];          // 0x2DEC  the bytes in the order of their codes
};

CHECK_OFFSET(HuffEncodeContext, qleapcode, 0x0000);
CHECK_OFFSET(HuffEncodeContext, count, 0x0100);
CHECK_OFFSET(HuffEncodeContext, bitnum, 0x0D00);
CHECK_OFFSET(HuffEncodeContext, repbits, 0x0D44);
CHECK_OFFSET(HuffEncodeContext, repbase, 0x1134);
CHECK_OFFSET(HuffEncodeContext, tree_left, 0x1524);
CHECK_OFFSET(HuffEncodeContext, tree_right, 0x1D44);
CHECK_OFFSET(HuffEncodeContext, bitsarray, 0x2564);
CHECK_OFFSET(HuffEncodeContext, patternarray, 0x2964);
CHECK_OFFSET(HuffEncodeContext, masks, 0x2D64);
CHECK_OFFSET(HuffEncodeContext, packbits, 0x2DA8);
CHECK_OFFSET(HuffEncodeContext, workpattern, 0x2DAC);
CHECK_OFFSET(HuffEncodeContext, buffer, 0x2DB0);
CHECK_OFFSET(HuffEncodeContext, bufptr, 0x2DB4);
CHECK_OFFSET(HuffEncodeContext, flen, 0x2DB8);
CHECK_OFFSET(HuffEncodeContext, csum, 0x2DBC);
CHECK_OFFSET(HuffEncodeContext, mostbits, 0x2DC0);
CHECK_OFFSET(HuffEncodeContext, codes, 0x2DC4);
CHECK_OFFSET(HuffEncodeContext, chainused, 0x2DC8);
CHECK_OFFSET(HuffEncodeContext, clue, 0x2DCC);
CHECK_OFFSET(HuffEncodeContext, dclue, 0x2DD0);
CHECK_OFFSET(HuffEncodeContext, clues, 0x2DD4);
CHECK_OFFSET(HuffEncodeContext, dclues, 0x2DD8);
CHECK_OFFSET(HuffEncodeContext, mindelta, 0x2DDC);
CHECK_OFFSET(HuffEncodeContext, maxdelta, 0x2DE0);
CHECK_OFFSET(HuffEncodeContext, plen, 0x2DE4);
CHECK_OFFSET(HuffEncodeContext, ulen, 0x2DE8);
CHECK_OFFSET(HuffEncodeContext, sortptr, 0x2DEC);
CHECK_SIZE(HuffEncodeContext, 0x31EC);

struct HUFFMemStruct {
    char* ptr;                          // 0x0
    int len;                            // 0x4
};

CHECK_OFFSET(HUFFMemStruct, ptr, 0x0);
CHECK_OFFSET(HUFFMemStruct, len, 0x4);
CHECK_SIZE(HUFFMemStruct, 0x8);

extern "C" {
int HUFF_encode(void* unpacked, int len, void* packed, int* opts);
int HUFF_decode(void* packed, int* packedSize, void* unpacked);     // packedSize isn't used
int HUFF_decompress(unsigned char* packbuf, unsigned char* unpackbuf);
int HUFF_packfile(HuffEncodeContext* EC, HUFFMemStruct* infile, HUFFMemStruct* outfile, int ulen, int deltaed);
void HUFF_analysis(HuffEncodeContext* EC, unsigned int opt, unsigned int chainsaw);
void HUFF_pack(HuffEncodeContext* EC, HUFFMemStruct* dest, int opt);
}

#endif /* UTIL_HUFF_H */
