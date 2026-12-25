#include "common.h"
#include "util/consoleconfig.h"
#include "main/ssxapp.h"
#include "bx/memnew.h"
#include "util/huff.h"
#include "bx/memory.h"
#include "libc.h"

//100%
INCLUDE_ASM("util/huff", HUFF_decompress);
#ifdef SKIP_ASM
// GPL-3.0: EA EAC HUFF_decompress. Its structure, macros and variable names follow huffdecode.cpp from EA's
// Command & Conquer Generals Zero Hour source release (Electronic Arts, published under the GNU General Public
// License, version 3), in the older version SSX 3 links (no 0x8000 4-byte-size header, no `if (n)` guard in
// SQgetbits). This function stays under GPL v3; the repository's CC0 dedication does not apply to it (README, License).
// EA HUFF codec decoder (huffman with run/delta clues).
#define HUFF_GET16BITS_76C0()                                   \
    bitsunshifted = qs[0] | (bitsunshifted << 8);              \
    bitsunshifted = qs[1] | (bitsunshifted << 8);              \
    qs += 2;

#define HUFF_REFILL_76C0()                                      \
    if (bitsleft < 0) {                                         \
        HUFF_GET16BITS_76C0()                                   \
                                                                \
        bits = bitsunshifted << (-bitsleft);                    \
        bitsleft += 16;                                         \
    }

#define HUFF_GETBITS_76C0(v, n)                                 \
    v = bits >> (32 - (n));                                     \
    bits <<= (n);                                               \
    bitsleft -= (n);                                            \
    HUFF_REFILL_76C0()

#define HUFF_GETNUM_76C0(v)                                     \
    if ((int)bits < 0) {                                        \
        HUFF_GETBITS_76C0(v, 3);                                \
        v -= 4;                                                 \
    } else {                                                    \
        int n;                                                  \
        unsigned int v1;                                        \
                                                                \
        if (bits >> 16) {                                       \
            n = 2;                                              \
            do {                                                \
                bits <<= 1;                                     \
                ++n;                                            \
            } while ((int)bits >= 0);                           \
            bits <<= 1;                                         \
            bitsleft -= (n - 1);                                \
            HUFF_REFILL_76C0()                            \
        } else {                                                \
            n = 2;                                              \
            do {                                                \
                ++n;                                            \
                HUFF_GETBITS_76C0(v, 1);                        \
            } while (!v);                                       \
        }                                                       \
        if (n > 16) {                                           \
            HUFF_GETBITS_76C0(v, n - 16);                       \
            HUFF_GETBITS_76C0(v1, 16);                          \
            v = (v1 | (v << 16)) + (1 << n) - 4;                \
        } else {                                                \
            HUFF_GETBITS_76C0(v, n);                            \
            v = (v + (1 << n) - 4);                             \
        }                                                       \
    }

/* note: requires 'amt' be a multiple of 16 */
#define HUFF_MEMSET_76C0(ptr, val, amt)                         \
    {                                                           \
        int i = amt / 16;                                       \
        int intval = (val << 24) | (val << 16) | (val << 8) | val; \
        int* lptr = (int*)ptr;                                  \
                                                                \
        while (i) {                                             \
            lptr[0] = intval;                                   \
            lptr[1] = intval;                                   \
            lptr[2] = intval;                                   \
            lptr[3] = intval;                                   \
            lptr += 4;                                          \
            --i;                                                \
        }                                                       \
    }

/**
 * Decompresses an EA HUFF stream from @p packbuf into @p unpackbuf and returns the uncompressed length.
 *
 * EA's HUFF_decompress (Huffman codes plus a clue byte for run lengths and explicit bytes): reads the 16-bit type (bit
 * 0x100: skip a stored length), the 24-bit unpacked length and the clue byte, the per-bit-length code counts and the
 * leapfrog-coded symbol table, builds 8-bit fast lookup tables, then decodes with an 8-bit fast path and a 16-bit
 * compare path. The clue introduces a run of the previous byte, the end of the stream, or an explicit byte. Type 13051
 * then undoes a byte delta and 13563 a double delta. A null @p packbuf returns 0. HUFF_decode calls it.
 *
 * @param packbuf  compressed data
 * @param unpackbuf  output buffer, large enough for the unpacked length
 * @return the unpacked length
 */
// FAKEMATCH: stand-in constant `leap[nextchar] = !leapdelta;` for the leap-table store's literal 1; plain form 99.63%.
// leapdelta is always 0 once `while (leapdelta)` exits, so the value is 1 and behaviour is unchanged. cse1 leaves `!leapdelta`
// unfolded, so loop.c sees no invariant QImode 1 for combine_movables to merge into the SImode 1 of GETNUM's `1 << n`; that 1
// is hoisted alone (savings 2), and cse2 folds the store value to a block-local `li 1` via the loop-exit jump equivalence.
// Decodes a HUFF stream from packbuf into unpackbuf; returns the uncompressed length.
// Same layout as EA's EAC HUFF_decompress, without the 4-byte size (0x8000) header form.
extern "C" int HUFF_decompress(unsigned char* packbuf, unsigned char* unpackbuf)
{
    unsigned int type;
    unsigned char clue;
    int ulen;
    unsigned int cmp;
    int bitnum = 0;
    int cluelen = 0;
    unsigned char* qs;
    unsigned char* qd;
    unsigned int bits;
    unsigned int bitsunshifted = 0;
    int numbits;
    int bitsleft;
    unsigned int v;

    qs = packbuf;
    qd = unpackbuf;
    ulen = 0L;

    if (qs) {
        {
            int mostbits;
            int i;
            int bitnumtbl[16];
            unsigned int deltatbl[16];
            unsigned int cmptbl[16];
            unsigned char codetbl[256];
            unsigned char quickcodetbl[256];
            unsigned char quicklentbl[256];

            bitsleft = -16; /* init bit stream */
            bits = 0;
            HUFF_REFILL_76C0()

            HUFF_GETBITS_76C0(type, 16);

            if (type & 0x100) { /* skip ulen */
                HUFF_GETBITS_76C0(v, 8);
                HUFF_GETBITS_76C0(v, 16);
            }
            type &= ~0x100;

            HUFF_GETBITS_76C0(v, 8); /* unpack len */
            HUFF_GETBITS_76C0(ulen, 16);
            ulen |= (v << 16);

            {
                {
                    int numchars;

                    {
                        unsigned int basecmp;

                        {
                            unsigned int t;
                            HUFF_GETBITS_76C0(t, 8); /* clue byte */
                            clue = (unsigned char)t;
                        }

                        numchars = 0;
                        numbits = 1;
                        basecmp = (unsigned int)0;

                        /* decode bitnums */
                        do {
                            basecmp <<= 1;
                            deltatbl[numbits] = basecmp - numchars;

                            HUFF_GETNUM_76C0(bitnum); /* # of codes of n bits */
                            bitnumtbl[numbits] = bitnum;

                            numchars += bitnum;
                            basecmp += bitnum;

                            cmp = 0;
                            if (bitnum) /* left justify cmp */
                                cmp = (basecmp << (16 - numbits) & 0xffff);

                            cmptbl[numbits++] = cmp;

                        } while (!bitnum || cmp); /* n+1 bits in cmp? */
                    }
                    cmptbl[numbits - 1] = 0xffffffff; /* force match on most bits */

                    mostbits = numbits - 1;

                    /* decode leapfrog code table */
                    {
                        signed char leap[256];
                        unsigned char nextchar;

                        HUFF_MEMSET_76C0(leap, 0, 256);
                        nextchar = (unsigned char)-1;

                        for (i = 0; i < numchars; ++i) {
                            int leapdelta = 0;

                            HUFF_GETNUM_76C0(leapdelta);
                            ++leapdelta;

                            do {
                                ++nextchar;
                                if (!leap[nextchar])
                                    --leapdelta;
                            } while (leapdelta);

                            leap[nextchar] = !leapdelta; /* FAKEMATCH: stand-in for 1 (leapdelta is 0 here) */
                            codetbl[i] = nextchar;
                        }
                    }
                }

                /* make fast 8 tables */
                HUFF_MEMSET_76C0(quicklentbl, 64, 256);

                {
                    int bits;
                    int bitnum;
                    int numbitentries;
                    int nextcode;
                    int nextlen;
                    int i;
                    unsigned char* codeptr;
                    unsigned char* quickcodeptr;
                    unsigned char* quicklenptr;

                    codeptr = codetbl;
                    quickcodeptr = quickcodetbl;
                    quicklenptr = quicklentbl;

                    for (bits = 1; bits <= mostbits; ++bits) {
                        bitnum = bitnumtbl[bits];
                        if (bits >= 9)
                            break;
                        numbitentries = 1 << (8 - bits);

                        while (bitnum--) {
                            nextcode = *codeptr++;
                            nextlen = bits;
                            if (nextcode == clue) {
                                cluelen = bits;
                                nextlen = 96; /* will force out of main loop */
                            }
                            for (i = 0; i < numbitentries; ++i) {
                                *quickcodeptr++ = (unsigned char)nextcode;
                                *quicklenptr++ = (unsigned char)nextlen;
                            }
                        }
                    }
                }
            }

            /* main decoder */
            for (;;) {
                unsigned char* quickcodeptr = quickcodetbl;
                unsigned char* quicklenptr = quicklentbl;

                goto nextloop;

                /* quick 8 fetch */
                do {
                    *qd++ = quickcodeptr[bits >> 24];
                    HUFF_GET16BITS_76C0();
                    bits = bitsunshifted << (16 - bitsleft);

                    /* quick 8 decode */
                nextloop:
                    numbits = quicklenptr[bits >> 24];
                    bitsleft -= numbits;

                    if (bitsleft >= 0) {
                        do {
                            *qd++ = quickcodeptr[bits >> 24];
                            bits <<= numbits;

                            numbits = quicklenptr[bits >> 24];
                            bitsleft -= numbits;
                            if (bitsleft < 0) break;
                            *qd++ = quickcodeptr[bits >> 24];
                            bits <<= numbits;

                            numbits = quicklenptr[bits >> 24];
                            bitsleft -= numbits;
                            if (bitsleft < 0) break;
                            *qd++ = quickcodeptr[bits >> 24];
                            bits <<= numbits;

                            numbits = quicklenptr[bits >> 24];
                            bitsleft -= numbits;
                            if (bitsleft < 0) break;
                            *qd++ = quickcodeptr[bits >> 24];
                            bits <<= numbits;

                            numbits = quicklenptr[bits >> 24];
                            bitsleft -= numbits;

                        } while (bitsleft >= 0);
                    }
                    bitsleft += 16;

                } while (bitsleft >= 0); /* would fetching 16 bits do it? */

                bitsleft = bitsleft - 16 + numbits; /* back to normal */

                /* 16 bit decoder */
                {
                    unsigned char code;

                    if (numbits != 96) {
                        cmp = (unsigned int)(bits >> 16); /* 16 bit left justified compare */

                        numbits = 8;
                        do {
                            ++numbits;
                        } while (cmp >= cmptbl[numbits]);
                    } else
                        numbits = cluelen;

                    cmp = bits >> (32 - (numbits));
                    bits <<= (numbits);
                    bitsleft -= (numbits);

                    code = codetbl[cmp - deltatbl[numbits]]; /* the code */

                    if (code != clue && bitsleft >= 0) {
                        *qd++ = code;
                        goto nextloop;
                    }

                    if (bitsleft < 0) {
                        HUFF_GET16BITS_76C0();
                        bits = bitsunshifted << -bitsleft;
                        bitsleft += 16;
                    }

                    if (code != clue) {
                        *qd++ = code;
                        goto nextloop;
                    }

                    /* handle clue */
                    {
                        int runlen = 0;
                        unsigned char* runCursor = qd;
                        unsigned char* dest;

                        HUFF_GETNUM_76C0(runlen);
                        if (runlen) { /* runlength sequence */
                            dest = runCursor + runlen;
                            code = *(runCursor - 1);
                            do {
                                *runCursor++ = code;
                            } while (runCursor < dest);

                            qd = runCursor;
                            goto nextloop;
                        }
                    }

                    HUFF_GETBITS_76C0(v, 1); /* end of file */
                    if (v)
                        break;

                    {
                        unsigned int t;
                        HUFF_GETBITS_76C0(t, 8); /* explicit byte */
                        code = (unsigned char)t;
                    }
                    *qd++ = code;
                    goto nextloop;
                }
            }

            /* undelta */
            {
                int i;
                int nextchar;

                if (type == 13051) { /* deltaed? */
                    i = 0;
                    qd = unpackbuf;
                    while (qd < unpackbuf + ulen) {
                        i += (int)*qd;
                        *qd++ = (unsigned char)i;
                    }
                } else if (type == 13563) { /* accelerated? */
                    i = 0;
                    nextchar = 0;
                    qd = unpackbuf;
                    while (qd < unpackbuf + ulen) {
                        i += (int)*qd;
                        nextchar += i;
                        *qd++ = (unsigned char)nextchar;
                    }
                }
            }
        }
    }
    return (ulen);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_about);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.
extern char D_004865D8[] __attribute__((aligned(8)));
extern char D_004A3988[] __attribute__((aligned(8)));
extern char D_004865F0[] __attribute__((aligned(8)));

// EA codex "about" block describing the Huffman/RLE codec.
struct sCodexAbout_HUFF {
    int signature;                  // 0x0
    int size;                       // 0x4
    int version;                    // 0x8
    unsigned int b0 : 1;            // 0xC
    unsigned int b1 : 1;
    unsigned int b2 : 1;
    unsigned int b3 : 1;
    unsigned int b4 : 1;
    unsigned int pad : 27;
    int f10;
    int f14;
    int f18;
    int f1C;
    int f20;
    char author[32];                // 0x24
    char versionstr[8];             // 0x44
    char shorttypestr[8];           // 0x4C
    char longtypestr[16];           // 0x54
    char desc[32];                  // 0x64
};

/**
 * Returns a newly allocated "CODEXABOUT" block describing EA's Huffman/RLE codec (short name "huf", version
 * 1.03).
 *
 * The caller owns the block.
 *
 * @return the block, or 0 when allocation failed
 */
extern "C" void* HUFF_about(void)
{
    sCodexAbout_HUFF* about = (sCodexAbout_HUFF*)operator new(132, "CODEXABOUT", 0x20000000, 0);
    if (about != 0) {
        memset(about, 0, 132);
        about->signature = 'HUFF';
        about->size = 132;
        about->version = 100;
        about->b0 = 1;
        about->b1 = 1;
        about->b2 = 1;
        about->b3 = 1;
        about->b4 = 0;
        about->f14 = 0;
        about->f18 = 0;
        about->f1C = 1;
        about->f20 = 0;
        __builtin_memcpy(about->author, D_004865D8, 18);
        __builtin_memcpy(about->versionstr, "1.03", 5);
        __builtin_memcpy(about->shorttypestr, D_004A3988, 4);
        __builtin_memcpy(about->longtypestr, "Huffman", 8);
        __builtin_memcpy(about->desc, D_004865F0, 12);
    }
    return about;
}
#endif

//100%
INCLUDE_ASM("util/huff", bxggetm);
#ifdef SKIP_ASM
/**
 * Reads a big-endian unsigned number of @p n bytes.
 *
 * HUFF_is and HUFF_size read the header fields of HUFF-compressed data with it.
 *
 * @param bytes  the first byte
 * @param n  how many bytes to read (0 gives 0)
 * @return the value
 */
extern "C" unsigned bxggetm(unsigned char *bytes, int n) {
    unsigned value = 0;
    while (n--) {
        value = (value << 8) + *bytes++;
    }
    return value;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_is);
#ifdef SKIP_ASM
extern "C" unsigned bxggetm(unsigned char *p, int n);

/**
 * Tells whether a buffer starts with a HUFF compression header.
 *
 * Reads the first two bytes (big-endian, bxggetm) and gives 100 for the ids 0x30FB, 0x31FB, 0x32FB, 0x33FB,
 * 0x34FB and 0x35FB, else 0. Nothing in the build calls it.
 *
 * @param compressed  the compressed data
 * @return 100 for a HUFF header, else 0
 */
extern "C" int HUFF_is(unsigned char *compressed) {
    int confidence = 0;
    if (bxggetm(compressed, 2) == 12539
        || bxggetm(compressed, 2) == 12795
        || bxggetm(compressed, 2) == 13051
        || bxggetm(compressed, 2) == 13307
        || bxggetm(compressed, 2) == 13563
        || bxggetm(compressed, 2) == 13819) {
        confidence = 100;
    }
    return confidence;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_size);
#ifdef SKIP_ASM
/**
 * Reads the uncompressed size from a HUFF compression header.
 *
 * Reads the 2-byte id (bxggetm); when bit 0x100 is set the 3-byte big-endian size at offset 5 is read, otherwise
 * the one at offset 2. The C declares no return value, but the code returns the last read (it is left in the return
 * register). Nothing in the build calls it.
 *
 * @param compressed  the compressed data
 */
extern "C" void HUFF_size(unsigned char *compressed) {
    if (bxggetm(compressed, 2) & 0x100) {
        bxggetm(compressed + 5, 3);
    } else {
        bxggetm(compressed + 2, 3);
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_decode);
#ifdef SKIP_ASM
extern "C" int HUFF_decompress_2(int, int) __asm__("HUFF_decompress");

/**
 * Decompresses HUFF data into a buffer: returns HUFF_decompress(@p packBuf, @p unpackBuf).
 *
 * @p packedSizePtr is not used. The replay code (cReplayFramePtr::loadBlock, cPlaybackMan::setupFile, cReplayCache::load) calls it
 * with 0 there.
 *
 * @param packBuf  the compressed data
 * @param packedSizePtr  not used (callers pass 0)
 * @param unpackBuf  the output buffer
 * @return what HUFF_decompress returns
 */
extern "C" int HUFF_decode(int packBuf, int packedSizePtr, int unpackBuf) {
    return HUFF_decompress_2(packBuf, unpackBuf);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_deltabytes);
#ifdef SKIP_ASM
/**
 * Delta-encodes a byte buffer for the Huffman compressor: each output byte is the input byte minus the previous
 * one.
 *
 * The first byte is taken relative to 0.
 *
 * @param src  the bytes to encode
 * @param dst  receives the deltas (n bytes)
 * @param n    the number of bytes
 */
extern "C" void HUFF_deltabytes(unsigned char *src, unsigned char *dst, int n) {
    unsigned char *end = src + n;
    int prev = 0;
    if (src < end) {
        do {
            int curByte = *src++;
            *dst++ = curByte - prev;
            prev = curByte;
        } while (src < end);
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_writebits);
#ifdef SKIP_ASM
// PORT: the unit declares this with other parameter types; defined under an asm label
extern "C" void HUFF_writebits_impl(HuffEncodeContext* s, HUFFMemStruct* out, unsigned int code, unsigned int len) __asm__("HUFF_writebits");
/**
 * Appends up to 32 bits of a code to the packed output, most significant first, flushing whole bytes.
 *
 * @param encodeCtx  the encoder context (On Tour HuffEncodeContext* EC)
 * @param out  the output buffer (On Tour HUFFMemStruct* dest)
 * @param code  the bits to write, right-aligned
 * @param len  number of bits
 */
extern "C" void HUFF_writebits_impl(HuffEncodeContext* encodeCtx, HUFFMemStruct* out, unsigned int code, unsigned int len)
{
    if (len > 16) {
        HUFF_writebits_impl(encodeCtx, out, code >> 16, len - 16);
        HUFF_writebits_impl(encodeCtx, out, code, 16);
        return;
    }
    encodeCtx->packbits += len;
    encodeCtx->workpattern += (code & encodeCtx->masks[len]) << (24 - encodeCtx->packbits);
    while (encodeCtx->packbits >= 8) {
        ((unsigned char*)out->ptr)[out->len] = (unsigned char)(encodeCtx->workpattern >> 16);
        out->len++;
        encodeCtx->workpattern <<= 8;
        encodeCtx->packbits -= 8;
        encodeCtx->plen++;
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_treechase);
#ifdef SKIP_ASM
/**
 * Walks the Huffman tree from a node and records each leaf's code length.
 *
 * @param i  the node; values below 256 are byte symbols (On Tour node)
 * @param bits  the node's depth
 */
extern "C" void HUFF_treechase(HuffEncodeContext *self, unsigned i, int bits) {
    if (i < 0x100) {
        self->bitsarray[i] = bits;
        return;
    }
    HUFF_treechase(self, self->tree_left[i], bits + 1);
    HUFF_treechase(self, self->tree_right[i], bits + 1);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_maketree);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Builds the Huffman tree from the byte frequencies by joining the two lightest nodes until one is left, then
 * sets the code lengths.
 *
 * Bytes that never occur get length 99; a single used byte gets length 1.
 */
extern "C" void HUFF_maketree(HuffEncodeContext *self) {
    unsigned w[260];
    unsigned id[260];
    unsigned n = 1;
    int node = 256;
    unsigned i;
    w[0] = 0;
    for (i = 0; i < 256; i++) {
        self->bitsarray[i] = 99;
        if (self->count[i]) {
            w[n] = self->count[i];
            id[n] = i;
            n++;
        }
    }
    self->codes = n - 1;
    if (n >= 3) {
        do {
            i = n - 1;
            unsigned mx = w[i];
            int imax = i;
            i--;
            unsigned mn = w[i];
            int imin = i;
            if (mx < mn) {
                mn = mx;
                mx = w[i];
                imin = imax;
                imax = i;
            }
            if (i != 0)
                for (;;) {
                    while (mx < w[--i]) ;
                    if (i == 0)
                        break;
                    mx = w[i];
                    if (mn < mx) {
                        imax = i;
                    } else {
                        mx = mn;
                        imax = imin;
                        mn = w[i];
                        imin = i;
                    }
                }

            unsigned left = id[imax];
            unsigned right = id[imin];
            w[imax] = mx + mn;
            id[imax] = node;
            self->tree_left[node] = left;
            n--;
            w[imin] = w[n];
            self->tree_right[node] = right;
            node++;
            id[imin] = id[n];
        } while (n >= 3);
        HUFF_treechase(self, node - 1, 0);
    } else {
        HUFF_treechase(self, id[n - 1], 1);
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_minrep);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Returns the cheapest bit cost of coding a run with the repeat codes up to @p n, or with one clue-coded run
 * length.
 *
 * @param remaining  the run length still to code
 * @param n  the longest repeat code to consider (On Tour r)
 * @return the cost in bits
 */
extern "C" int HUFF_minrep(HuffEncodeContext* self, unsigned remaining, unsigned n)
{
    int best;
    if (n != 0) {
        best = HUFF_minrep(self, remaining, n - 1);
        if (self->count[self->clue + n] != 0) {
            unsigned repCount = remaining / n;
            int cost = HUFF_minrep(self, remaining - repCount * n, n - 1) + self->bitsarray[self->clue + n] * repCount;
            if (cost < best) {
                best = cost;
            }
        }
    } else {
        best = 0;
        if (remaining != 0) {
            best = 20;
            if (remaining < 0xFC) {
                best = self->bitsarray[self->clue] + 3 + self->repbits[remaining] * 2;
            }
        }
    }
    return best;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_writenum);
#ifdef SKIP_ASM
extern "C" void HUFF_writebits_8A78(HuffEncodeContext* s, HUFFMemStruct* out, unsigned int code, unsigned int len)
    __asm__("HUFF_writebits");

// PORT: the unit declares this with other parameter types; defined under an asm label
/**
 * Writes a number to the Huffman bit stream as a size prefix followed by the offset within that size class.
 *
 * For values below 0xFC the bit count and base come from the context's tables (+0xD44 and +0x1134, one entry per
 * value); larger values fall into fixed classes: 6 bits from 0xFC, 7 from 0x1FC, ... 16 from 0x3FFFC, 17 from 0x80000
 * and 18 from 0x100000. It then calls HUFF_writebits twice: the value 1 in bits + 1 bits (the prefix) and @p num minus
 * the base in bits + 2 bits. Called by HUFF_pack and by HUFF_writeexp.
 *
 * @param encodeContext    the encoder context (On Tour HuffEncodeContext)
 * @param out  the output stream (HUFFMemStruct)
 * @param num    the number to write
 */
extern "C" void HUFF_writenum(HuffEncodeContext* encodeContext, HUFFMemStruct* out, unsigned int num)
{
    unsigned int base;
    unsigned int bits;
    if (num < 0xFC) {
        bits = encodeContext->repbits[num];
        base = encodeContext->repbase[num];
    } else if (num < 0x1FC) {
        bits = 6;
        base = 0xFC;
    } else if (num < 0x3FC) {
        bits = 7;
        base = 0x1FC;
    } else if (num < 0x7FC) {
        bits = 8;
        base = 0x3FC;
    } else if (num < 0xFFC) {
        bits = 9;
        base = 0x7FC;
    } else if (num < 0x1FFC) {
        bits = 10;
        base = 0xFFC;
    } else if (num < 0x3FFC) {
        bits = 11;
        base = 0x1FFC;
    } else if (num < 0x7FFC) {
        bits = 12;
        base = 0x3FFC;
    } else if (num < 0xFFFC) {
        bits = 13;
        base = 0x7FFC;
    } else if (num < 0x1FFFC) {
        bits = 14;
        base = 0xFFFC;
    } else if (num < 0x3FFFC) {
        bits = 15;
        base = 0x1FFFC;
    } else if (num < 0x80000) {
        bits = 16;
        base = 0x3FFFC;
    } else if (num < 0x100000) {
        bits = 17;
        base = 0x80000;
    } else {
        bits = 18;
        base = 0x100000;
    }
    HUFF_writebits_8A78(encodeContext, out, 1, bits + 1);
    HUFF_writebits_8A78(encodeContext, out, num - base, bits + 2);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/huff", HUFF_writeexp);
#ifdef SKIP_ASM
extern void HUFF_writebits_8C30(HuffEncodeContext *, HUFFMemStruct *, int, int) __asm__("HUFF_writebits");

extern "C" void HUFF_writeexp_impl(HuffEncodeContext *self, HUFFMemStruct *out, int y) __asm__("HUFF_writeexp");
/**
 * Writes an escaped symbol: the escape code, a zero count, then the symbol itself as a raw 9-bit value.
 *
 * The escape symbol is the context's +0x2DCC entry; its bit pattern comes from the code table (+0x2964) and its length
 * from the length table (+0x2564), written with HUFF_writebits. Then HUFF_writenum writes 0 and
 * HUFF_writebits writes @p y in 9 bits.
 *
 * @param out  the output stream (HUFFMemStruct)
 * @param y  the symbol to write
 */
extern "C" void HUFF_writeexp_impl(HuffEncodeContext *self, HUFFMemStruct *out, int y) {
    HUFF_writebits_8C30(self, out, self->patternarray[self->clue], self->bitsarray[self->clue]);
    HUFF_writenum(self, out, 0);
    HUFF_writebits_8C30(self, out, y, 9);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/huff", HUFF_writecode);
#ifdef SKIP_ASM
struct HS_8CA8 { char pad[0x2564]; int a[256]; int b[0x11A]; int cur; };
extern "C" void HUFF_writebits(HS_8CA8 *, int, int, int);
extern "C" void HUFF_writeexp(HS_8CA8 *, int, int);

/**
 * Writes one symbol's Huffman code to the bit stream.
 *
 * If @p idx is the escape symbol (+0x2DCC) it goes through HUFF_writeexp; otherwise HUFF_writebits writes
 * its bit pattern (code table +0x2964) with its length (length table +0x2564).
 *
 * @param x    the output stream (HUFFMemStruct)
 * @param idx  the symbol to write
 */
extern "C" void HUFF_writecode(HS_8CA8 *self, int x, int idx) {
    if (idx == self->cur) {
        HUFF_writeexp(self, x, idx);
        return;
    }
    HUFF_writebits(self, x, self->b[idx], self->a[idx]);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_init);
#ifdef SKIP_ASM
struct HuffState_8CF8 {
    char pad0[0xD44];
    unsigned int len[252];      // 0xD44
    unsigned int base[252];     // 0x1134
};

/**
 * Fills the Huffman encoder's length and base tables for byte values 0 to 251.
 *
 * Values are grouped in runs of 4, 8, 16, 32, 64 and 128: each run gets the extra-bit count 0 to 5 in len[] and
 * its first value (0, 4, 12, 28, 60, 124) in base[].
 *
 * @param EC  the encoder state (On Tour HuffEncodeContext*)
 */
extern "C" void HUFF_init(HuffState_8CF8* EC)
{
    unsigned int i;
    for (i = 0; i < 4; i++) {
        EC->len[i] = 0;
        EC->base[i] = 0;
    }
    for (; i < 12; i++) {
        EC->len[i] = 1;
        EC->base[i] = 4;
    }
    for (; i < 28; i++) {
        EC->len[i] = 2;
        EC->base[i] = 12;
    }
    for (; i < 60; i++) {
        EC->len[i] = 3;
        EC->base[i] = 28;
    }
    for (; i < 124; i++) {
        EC->len[i] = 4;
        EC->base[i] = 60;
    }
    for (; i < 252; i++) {
        EC->len[i] = 5;
        EC->base[i] = 124;
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_analysis);
#ifdef SKIP_ASM
// GPL-3.0: EA EAC HUFF_analysis, from huffencode.cpp in EA's Command & Conquer Generals Zero Hour source release
// (Copyright 2025 Electronic Arts Inc., published under the GNU General Public License, version 3 or later; the
// original file: Copyright (C) Electronic Arts Canada Inc. 1995-2002). This function stays under GPL v3; the
// repository's CC0 dedication does not apply to it (README, License).
extern "C" void HUFF_maketree(HuffEncodeContext *self);
extern "C" int HUFF_minrep(HuffEncodeContext *self, unsigned remaining, unsigned n);
/**
 * Plans the Huffman coding of a buffer: which unused bytes become the clue codes and every symbol's length and code.
 *
 * Counts the bytes, the deltas and the runs, takes the two longest ranges of unused bytes as the clues for runs and
 * deltas, and builds a first tree with their counts. With its lengths it counts again, each run and delta as the
 * cheaper form, and builds the second tree. Codes longer than @p chainsaw bits are shortened by grafting. At the end
 * the symbols are sorted by length (sortptr) and get their codes (patternarray).
 *
 * @param EC        the encoder's context: the buffer, its end and length are set
 * @param opt       what is allowed: bit 0 runs, 1 more run lengths, 2 deltas, 3 codes other than 8 bits; bit 5 forces
 *                  a clue byte
 * @param chainsaw  the longest code in bits
 */
extern "C" void HUFF_analysis(HuffEncodeContext *EC, unsigned int opt, unsigned int chainsaw)
{
    unsigned char           *bptr1;
    unsigned char           *bptr2;
    unsigned int            i;
    unsigned int            i1;
    unsigned int            i2=0;
    unsigned int            i3;

    unsigned int            thres=0;
    int                     di;
    unsigned int            pattern;
    unsigned int            rep1;
    unsigned int            repn;
    unsigned int            ncode;
    unsigned int            irep;
    unsigned int            remaining;

    unsigned int            count2[256];
    unsigned int            dcount[256];

/* count file (pass 1) */

/* registers vars usage
    i  - current byte
    i1 - previous byte
    i2 - rep
    i3 - checksum
*/

    for (i=0; i<768; ++i)
        EC->count[i] = 0;

    bptr1 = EC->buffer;
    i1 = 256;
    i3 = 0;
    while (bptr1<EC->bufptr)
    {   i = (unsigned int) *bptr1++;
        i3 = i3 + i;
        if (i == i1)
        {
            i2 = 0;
            bptr2 = bptr1+30000;
            if (bptr2>(EC->bufptr))
                bptr2 = EC->bufptr;

            while ((i == i1) && (bptr1 < bptr2))
            {   ++i2;
                i = (unsigned int) *bptr1++;
                i3 = i3 + i;
            }

            if (i2 < 255)
                ++EC->count[512+i2];
            else
                ++EC->count[512];
        }
        ++EC->count[i];
        ++EC->count[((i+256-i1)&255)+256];
        i1 = i;
    }
    EC->csum = i3;
    if (!EC->count[512])
        ++EC->count[512];

/* find clue bytes */

/* registers vars usage
    i  - code
    i1 - cluebyte
    i2 - clues
    i3 - best forced clue
*/

    EC->clues = 0;
    EC->dclues = 0;
    i3 = 0;
    for (i=0;i<256; ++i)
    {   i1 = i;
        i2 = 0;
        if (EC->count[i]<EC->count[i3])
            i3 = i;
        while (!EC->count[i] && (i<256))
        {   ++i2;
            ++i;
        }
        if (i2 >= EC->dclues)
        {   EC->dclue = i1;
            EC->dclues = i2;
            if (EC->dclues >= EC->clues)
            {   EC->dclue = EC->clue;
                EC->dclues = EC->clues;
                EC->clue = i1;
                EC->clues = i2;
            }
        }
    }

/* force a clue byte */

    if (opt & 32)
    {   if (!EC->clues)
        {   EC->clues = 1;
            EC->clue = i3;
        }
    }

/* disable & split clue bytes */

    if ((~opt) & 2)
    {   if (EC->clues>1)
            EC->clues = 1;
        if ((~opt) & 1)
            EC->clues = 0;
    }
    if ((~opt) & 4)
        EC->dclues = 0;
    else
    {   if (EC->dclues > 10)
        {   i1 = EC->clue;
            i2 = EC->clues;
            EC->clue = EC->dclue;
            EC->clues = EC->dclues;
            EC->dclue = i1;
            EC->dclues = i2;
        }

        if ((EC->clues*4) < EC->dclues)
        {   EC->clues = EC->dclues/4;
            EC->dclues = EC->dclues-EC->clues;
            EC->clue = EC->dclue+EC->dclues;
        }
    }


/* copy delta clue bytes */

    if (EC->dclues)
    {
        EC->mindelta = -((int)EC->dclues/2);
        EC->maxdelta = EC->dclues+EC->mindelta;
        thres = (int) (EC->ulen/25);

        for (i=1;i<=(unsigned int)EC->maxdelta;++i)
            if (EC->count[256+i] > thres)
                EC->count[EC->dclue+(i-1)*2] = EC->count[256+i];
        for (i=1;i<=(unsigned int)(-EC->mindelta);++i)
            if (EC->count[512-i] > thres)
                EC->count[EC->dclue+(i-1)*2+1] = EC->count[512-i];

/* adjust delta clues */

        for (i=0, i2=0;i<EC->dclues;++i)
            if (EC->count[EC->dclue+i])
                i2 = i;
        di = EC->dclues-i2-1;
        EC->dclues -= di;
        if (EC->clue == (EC->dclue+EC->dclues+di))
        {   EC->clue -= di;
            EC->clues += di;
        }
        EC->mindelta = -((int)EC->dclues/2);
        EC->maxdelta = EC->dclues+EC->mindelta;
    }

/* copy rep clue bytes */

    if (EC->clues)
    {
        for (i=0;i<EC->clues;++i)
            EC->count[EC->clue+i] = EC->count[512+i];
    }

/* make a first approximation tree */

    HUFF_maketree(EC);



/* remove implied rep clues */

/* registers vars usage
    i  - clues
    i1 - minrep
    i2 -
    i3 -
*/

    if (EC->clues>1)
    {
        for (i=1; i<EC->clues; ++i)
        {   i1 = i-1;
            if (i1>8)
                i1 = 8;
            if (EC->count[EC->clue+i])
            {   i1 = HUFF_minrep(EC,i,i1);
                if ((i1 <= EC->bitsarray[EC->clue+i])
                     || (EC->count[EC->clue+i]*(i1-EC->bitsarray[EC->clue+i])<(i/2)))
                {   EC->count[EC->clue+i] = 0;
                }
            }
        }
    }

/* count file (pass 2) */

/* registers vars usage
    i  - current byte
    i1 - previous byte
    i2 - rep
    i3 - rep2
*/

    for (i=0; i<256; ++i)
    {   count2[i] = EC->count[i];
        dcount[i] = 0;
        EC->count[i] = 0;
        EC->count[256+i] = 0;
        EC->count[512+i] = 0;
    }

    i = 1;
    i1 = 256;
    bptr1 = EC->buffer;
    while (bptr1<EC->bufptr)
    {   i = (unsigned int) *bptr1++;
        if (i == i1)
        {
            i2 = 0;
            bptr2 = bptr1+30000;
            if (bptr2>(EC->bufptr))
                bptr2 = EC->bufptr;

            while ((i == i1) && (bptr1 < bptr2))
            {   i = (unsigned int) *bptr1++;
                ++i2;
            }

            repn = 32000;
            irep = 32000;
            ncode = i2*EC->bitsarray[i1];
            if (EC->clues)
            {
                if (count2[EC->clue])
                {   repn = 20;
                    if (i2 < 252)
                        repn = EC->bitsarray[EC->clue]+3+EC->repbits[i2]*2;
                }
                if (EC->clues>1)
                {
                    remaining = i2;
                    irep = 0;
                    i3=EC->clues-1;
                    while (i3)
                    {   if (count2[EC->clue+i3])
                        {   rep1 = remaining/i3;
                            irep = irep+rep1*EC->bitsarray[EC->clue+i3];
                            remaining = remaining-rep1*i3;
                        }
                        --i3;
                    }
                    if (remaining)
                        irep=32000;
                }
            }

            if ((ncode<=repn) && (ncode<=irep))
                EC->count[i1] += i2;
            else
            {   if (repn < irep)
                    ++EC->count[EC->clue];
                else
                {
                    remaining = i2;
                    irep = 0;
                    i3=EC->clues-1;
                    while (i3)
                    {   if (count2[EC->clue+i3])
                        {   rep1 = remaining/i3;
                            irep = irep+rep1*EC->bitsarray[EC->clue+i3];
                            remaining = remaining-rep1*i3;
                            EC->count[EC->clue+i3] += rep1;
                        }
                        --i3;
                    }
                }
            }
        }
        if (EC->dclues)
        {   i3 = 0;
            di = i-i1;
            if (di <= EC->maxdelta)
            {   if (di >= EC->mindelta)
                {   di = (i-i1-1)*2+EC->dclue;
                    if (i<i1)
                        di = (i1-i-1)*2+EC->dclue+1;
                    if (count2[di]>thres)
                    {   if (count2[i]<4)
                            ++i3;
                        if (EC->bitsarray[di] < EC->bitsarray[i])
                            ++i3;
                        if (EC->bitsarray[di] == EC->bitsarray[i])
                            if (EC->count[di] > EC->count[i])
                                ++i3;
                    }
                }
            }
            if (i3)
                ++EC->count[di];
            else
                ++EC->count[i];
        }
        else
            ++EC->count[i];
        i1 = i;
    }

/* force a clue byte */

    if (opt & 32)
        ++EC->count[EC->clue];

/* make a second approximation tree */

    HUFF_maketree(EC);

/* chainsaw IV branch clipping algorithm */

/* - maintains perfect tree

   - find intest code
   - find intest branch thats shorter than maximum bits
   - graft one branch to the shorter branch
   - shorten the other code by 1
*/

/* registers vars usage
    i  - code
    i1 - codes lengths
    i2 - int code1 ptr
    i3 - int code2 ptr
*/

    EC->chainused = 0;
    i1 = 99;
    while (i1>chainsaw)
    {   i1 = 0;
        for (i=0; i<256; ++i)                   /* find intest code */
        {   if (EC->count[i])
            {   if (EC->bitsarray[i]>=i1)
                {   i3 = i2;
                    i2 = i;
                    i1 = EC->bitsarray[i];
                }
            }
        }

        if (i1>chainsaw)
        {
            i1 = 0;
            while (i1<256)
            {   if (EC->count[i1])
                {
                    if (EC->bitsarray[i1]<chainsaw)
                        break;
                }
                ++i1;
            }
            for (i=i1; i<256; ++i)              /* find code to graft to */
            {   if (EC->count[i])
                {
                    if ((EC->bitsarray[i]<chainsaw) && (EC->bitsarray[i]>EC->bitsarray[i1]))
                        i1 = i;
                }
            }

            i = EC->bitsarray[i1]+1;                /* graft to short code */
            EC->bitsarray[i1] = i;
            EC->bitsarray[i2] = i;
            EC->bitsarray[i3] = EC->bitsarray[i3]-1;/* shorten other code by 1 */

            EC->chainused = chainsaw;
            i1 = 99;
        }
    }

/* if huffman inhibited make all codes 8 bits */

/* registers vars usage
    i  - code
    i1 - 8
    i2 -
    i3 -
*/

    if ((~opt) & 8)
    {
        i1 = 8;
        for (i=0; i<256; ++i)
            EC->bitsarray[i] = i1;
    }

/* count bitnums */

/* registers vars usage
    i  - code/bits
    i1 -
    i2 -
    i3 -
*/

    for (i=0; i<=16; ++i)
        EC->bitnum[i] = 0;
    for (i=0; i<256; ++i)
    {   if (EC->bitsarray[i]<=16)
            ++EC->bitnum[EC->bitsarray[i]];
    }

/* sort codes */

/* registers vars usage
    i  - next sorted ptr
    i1 - code
    i2 - bits
    i3 - EC->mostbits
*/

    i=0;
    i3=0;
    for (i2=1; i2<=16; ++i2)
    {   if (EC->bitnum[i2])
        {   for (i1=0; i1<256; ++i1)
                if (EC->bitsarray[i1] == i2)
                    EC->sortptr[i++] = i1;
            i3 = i2;
        }
    }
    EC->mostbits = i3;

/* assign bit patterns */

/* registers vars usage
    i  - code index
    i1 - code
    i2 - bits
    i3 -
*/

    pattern = 0L;
    i2 = 0;
    for (i=0; i<EC->codes; ++i)
    {   i1 = EC->sortptr[i];
        while (i2 < EC->bitsarray[i1])
        {   ++i2;
            pattern = pattern << 1;
        }
        EC->patternarray[i1] = pattern;
        ++pattern;
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_pack);
#ifdef SKIP_ASM
extern "C" void huffBits_9A48(void* s, void* out, unsigned int code, unsigned int len) __asm__("HUFF_writebits");
extern "C" void huffSym_9A48(void* s, void* out, unsigned int sym) __asm__("HUFF_writecode");

/**
 * Writes the packed stream: code table, symbol order, then the data as literals, clue-coded runs and byte
 * deltas, then an end code.
 *
 * Each run is coded the cheapest of three ways (literal repeats, a clue code and length, or repeat codes).
 *
 * @param vs  the encoder context (On Tour HuffEncodeContext* EC)
 * @param out  the output buffer (On Tour HUFFMemStruct* dest)
 * @param opt  packing options (On Tour opt)
 */
// Huffman pack: writes the clue byte, code-length counts and the move-to-front symbol order, then
// codes src..srcend with literals, clue-coded runs and delta codes, and ends with an end code.
// Locals are reused the way the original does (run doubles as the MTF cursor, last holds the order
// value, k is also the "coded as delta" flag, d becomes the delta code index); the register
// allocation depends on that reuse.
extern "C" void HUFF_pack(HuffEncodeContext* vs, HUFFMemStruct* out, int opt)
{
    HuffEncodeContext* encoder = vs;
    unsigned int i;
    unsigned int k;
    unsigned int repCount;
    unsigned int rem;
    unsigned int run;
    unsigned int last;
    unsigned int mode;
    unsigned char* srcPtr;

    huffBits_9A48(encoder, out, encoder->clue, 8);
    for (i = 1; i <= encoder->mostbits; i++)
        HUFF_writenum(encoder, out, encoder->bitnum[i]);
    for (i = 0; i < 256; i++)
        encoder->qleapcode[i] = 0;
    run = 0xFF;
    for (i = 0; i < encoder->codes; i++) {
        int n = -1;
        last = encoder->sortptr[i];
        do {
            run = (run + 1) & 0xFF;
            if (!encoder->qleapcode[run])
                n++;
        } while (last != run);
        encoder->qleapcode[run] = 1;
        HUFF_writenum(encoder, out, n);
    }
    mode = encoder->clues;
    if (mode == 0)
        encoder->clue = 32000;
    srcPtr = encoder->buffer;
    last = 0x100;
    while (srcPtr < encoder->bufptr) {
        i = *srcPtr++;
        if (i == last) {
            unsigned char* lim = srcPtr + 30000;
            if (encoder->bufptr < lim)
                lim = encoder->bufptr;
            run = 0;
            mode = encoder->clues;
            if (srcPtr < lim) {
                do {
                    i = *srcPtr++;
                    run++;
                } while (i == last && srcPtr < lim);
            }
            unsigned int cost1 = run * encoder->bitsarray[last];
            unsigned int cost2 = 32000;
            unsigned int cost3 = 32000;
            if (mode != 0) {
                if (encoder->count[encoder->clue] != 0) {
                    cost2 = 20;
                    if (run < 252)
                        cost2 = encoder->bitsarray[encoder->clue] + 3 + encoder->repbits[run] * 2;
                }
                if (mode >= 2) {
                    rem = run;
                    cost3 = 0;
                    for (k = mode - 1; k != 0; k--) {
                        if (encoder->count[encoder->clue + k] != 0) {
                            repCount = rem / k;
                            rem -= repCount * k;
                            cost3 += repCount * encoder->bitsarray[encoder->clue + k];
                        }
                    }
                    if (rem != 0)
                        cost3 = 32000;
                }
            }
            if (cost1 <= cost2 && cost1 <= cost3) {
                while (run--)
                    huffSym_9A48(encoder, out, last);
            } else if (cost2 < cost3) {
                huffBits_9A48(encoder, out, encoder->patternarray[encoder->clue], encoder->bitsarray[encoder->clue]);
                HUFF_writenum(encoder, out, run);
            } else {
                rem = run;
                for (k = mode - 1; k != 0; k--) {
                    if (encoder->count[encoder->clue + k] != 0) {
                        repCount = rem / k;
                        rem -= repCount * k;
                        while (repCount--)
                            huffSym_9A48(encoder, out, encoder->clue + k);
                    }
                }
            }
        }
        k = 0;
        if (((int)encoder->dclues) != 0) {
            int diff = i - last;
            if (diff <= encoder->maxdelta && diff >= encoder->mindelta) {
                diff = (diff - 1) * 2 + encoder->dclue;
                if (i < last)
                    diff = ((last - i) - 1) * 2 + encoder->dclue + 1;
                if (encoder->bitsarray[diff] < encoder->bitsarray[i]) {
                    huffBits_9A48(encoder, out, encoder->patternarray[diff], encoder->bitsarray[diff]);
                    k = 1;
                }
            }
        }
        last = i;
        if (!k)
            huffSym_9A48(encoder, out, i);
    }
    huffBits_9A48(encoder, out, encoder->patternarray[encoder->clue], encoder->bitsarray[encoder->clue]);
    HUFF_writenum(encoder, out, 0);
    huffBits_9A48(encoder, out, 2, 2);
    huffBits_9A48(encoder, out, 0, 7);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/huff", HUFF_packfile);
#ifdef SKIP_ASM
extern "C" void HUFF_init_9F60(HuffEncodeContext* s) __asm__("HUFF_init");
extern "C" void HUFF_writebits_9F60(HuffEncodeContext* s, HUFFMemStruct* out, unsigned int code, unsigned int len) __asm__("HUFF_writebits");

/**
 * Packs a buffer with a Huffman header: 0x30FB-0x35FB by delta mode, plus the sizes.
 *
 * The odd header forms (0x31FB...) also store @p len when it differs from the input length.
 *
 * @param EC  the encoder context
 * @param in  the input (On Tour HUFFMemStruct* infile)
 * @param out  the output; its length is set to the packed size
 * @param len  the original (unpacked) length
 * @param mode  delta mode: 0 none, 1 or 2 delta passes
 * @return the packed size in bytes
 */
extern "C" int HUFF_packfile(HuffEncodeContext* EC, HUFFMemStruct* in, HUFFMemStruct* out, int len, int mode)
{
    unsigned int i;
    unsigned int code;
    EC->packbits = 0;
    EC->workpattern = 0;
    EC->masks[0] = 0;
    for (i = 1; i < 17; i++) {
        EC->masks[i] = EC->masks[i - 1] * 2 + 1;
    }
    HUFF_init_9F60(EC);
    EC->buffer = (unsigned char*)in->ptr;
    {
        int n = in->len;
        EC->flen = n;
        EC->ulen = n;
        EC->bufptr = EC->buffer + n;
    }
    out->len = 0;
    EC->packbits = 0;
    EC->workpattern = 0;
    EC->plen = 0;
    HUFF_analysis(EC, 57, 0xF);
    if (len == in->len) {
        code = 0;
        if (mode == 0) code = 12539;
        else if (mode == 1) code = 13051;
        else if (mode == 2) code = 13563;
        HUFF_writebits_9F60(EC, out, code, 16);
        HUFF_writebits_9F60(EC, out, in->len, 24);
    } else {
        code = 0;
        if (mode == 0) code = 12795;
        else if (mode == 1) code = 13307;
        else if (mode == 2) code = 13819;
        HUFF_writebits_9F60(EC, out, code, 16);
        HUFF_writebits_9F60(EC, out, len, 24);
        HUFF_writebits_9F60(EC, out, in->len, 24);
    }
    HUFF_pack(EC, out, 57);
    return out->len;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_encode);
#ifdef SKIP_ASM
/**
 * Huffman-packs a buffer into @p dst, after 0, 1 or 2 byte-delta passes ("huffdeltadata") chosen by the
 * options.
 *
 * Allocates and frees its own "HuffEncodeContext". The output's capacity is not checked.
 *
 * @param src  the data to pack
 * @param len  its length in bytes
 * @param dst  the output buffer
 * @param opts  the delta mode in its first int, or 0 for none
 * @return the packed size, or 0 when the context could not be allocated
 */
extern "C" int HUFF_encode(void* src, int len, void* dst, int* opts)
{
    void* deltaBuf = 0;
    int mode = 0;
    int result = 0;
    void* encodeCtx;
    if (opts) mode = *opts;
    encodeCtx = cMemMan_alloc(12780, "HuffEncodeContext", 0x20000000, 0);
    if (encodeCtx) {
        HUFFMemStruct in;
        HUFFMemStruct out;
        switch (mode) {
        case 1:
            deltaBuf = operator_new(len, "huffdeltadata", 0x20000000, 0);
            HUFF_deltabytes((unsigned char*)src, (unsigned char*)deltaBuf, len);
            in.ptr = (char*)deltaBuf;
            break;
        case 2:
            deltaBuf = operator_new(len, "huffdeltadata", 0x20000000, 0);
            HUFF_deltabytes((unsigned char*)src, (unsigned char*)deltaBuf, len);
            HUFF_deltabytes((unsigned char*)deltaBuf, (unsigned char*)deltaBuf, len);
            in.ptr = (char*)deltaBuf;
            break;
        case 0:
        default:
            in.ptr = (char*)src;
            break;
        }
        in.len = len;
        out.ptr = (char*)dst;
        out.len = len;
        result = HUFF_packfile((HuffEncodeContext*)encodeCtx, &in, &out, len, mode);
        if (deltaBuf) cMemMan_free(deltaBuf);
        operator_delete((int*)encodeCtx);
    }
    return result;
}
#endif
