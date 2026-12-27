#include "common.h"
#include "libc.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/codex.h"
#include "util/huff.h"

//100%
INCLUDE_ASM("util/huff", HUFF_decompress);
#ifdef SKIP_ASM
// GPL-3.0: EA EAC HUFF_decompress. Its structure, macros and variable names follow huffdecode.cpp from EA's
// Command & Conquer Generals Zero Hour source release (Electronic Arts, published under the GNU General Public
// License, version 3), in the older version SSX 3 links (no 0x8000 4-byte-size header, no `if (n)` guard in
// SQgetbits). This function stays under GPL v3; the repository's CC0 dedication does not apply to it (README, License).
//
// The stream: a type, the length, the clue byte, how many codes there are of each length, the bytes in the order of
// their codes, then the codes. The clue byte's code starts a run of the byte before it, a byte written out or the end.
#define HUFF_GET16BITS()                                   \
    bitsunshifted = qs[0] | (bitsunshifted << 8);              \
    bitsunshifted = qs[1] | (bitsunshifted << 8);              \
    qs += 2;

#define HUFF_REFILL()                                      \
    if (bitsleft < 0) {                                         \
        HUFF_GET16BITS()                                   \
                                                                \
        bits = bitsunshifted << (-bitsleft);                    \
        bitsleft += 16;                                         \
    }

#define HUFF_GETBITS(v, n)                                 \
    v = bits >> (32 - (n));                                     \
    bits <<= (n);                                               \
    bitsleft -= (n);                                            \
    HUFF_REFILL()

#define HUFF_GETNUM(v)                                     \
    if ((int)bits < 0) {                                        \
        HUFF_GETBITS(v, 3);                                \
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
            HUFF_REFILL()                            \
        } else {                                                \
            n = 2;                                              \
            do {                                                \
                ++n;                                            \
                HUFF_GETBITS(v, 1);                        \
            } while (!v);                                       \
        }                                                       \
        if (n > 16) {                                           \
            HUFF_GETBITS(v, n - 16);                       \
            HUFF_GETBITS(v1, 16);                          \
            v = (v1 | (v << 16)) + (1 << n) - 4;                \
        } else {                                                \
            HUFF_GETBITS(v, n);                            \
            v = (v + (1 << n) - 4);                             \
        }                                                       \
    }

/* note: requires 'amt' be a multiple of 16 */
#define HUFF_MEMSET(ptr, val, amt)                         \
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

// FAKEMATCH: stand-in constant `leap[nextchar] = !leapdelta;` for the leap-table store's literal 1; plain form 99.63%.
// leapdelta is always 0 once `while (leapdelta)` exits, so the value is 1 and behaviour is unchanged. cse1 leaves `!leapdelta`
// unfolded, so loop.c sees no invariant QImode 1 for combine_movables to merge into the SImode 1 of GETNUM's `1 << n`; that 1
// is hoisted alone (savings 2), and cse2 folds the store value to a block-local `li 1` via the loop-exit jump equivalence.
// Returns the unpacked length.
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
            HUFF_REFILL()

            HUFF_GETBITS(type, 16);

            if (type & kHuffTwoSizes) { /* skip ulen */
                HUFF_GETBITS(v, 8);
                HUFF_GETBITS(v, 16);
            }
            type &= ~kHuffTwoSizes;

            HUFF_GETBITS(v, 8); /* unpack len */
            HUFF_GETBITS(ulen, 16);
            ulen |= (v << 16);

            {
                {
                    int numchars;

                    {
                        unsigned int basecmp;

                        {
                            unsigned int t;
                            HUFF_GETBITS(t, 8); /* clue byte */
                            clue = (unsigned char)t;
                        }

                        numchars = 0;
                        numbits = 1;
                        basecmp = (unsigned int)0;

                        /* decode bitnums */
                        do {
                            basecmp <<= 1;
                            deltatbl[numbits] = basecmp - numchars;

                            HUFF_GETNUM(bitnum); /* # of codes of n bits */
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

                        HUFF_MEMSET(leap, 0, 256);
                        nextchar = (unsigned char)-1;

                        for (i = 0; i < numchars; ++i) {
                            int leapdelta = 0;

                            HUFF_GETNUM(leapdelta);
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
                HUFF_MEMSET(quicklentbl, 64, 256);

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
                    HUFF_GET16BITS();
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
                        HUFF_GET16BITS();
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

                        HUFF_GETNUM(runlen);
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

                    HUFF_GETBITS(v, 1); /* end of file */
                    if (v)
                        break;

                    {
                        unsigned int t;
                        HUFF_GETBITS(t, 8); /* explicit byte */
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

                if (type == kHuffDelta) { /* deltaed? */
                    i = 0;
                    qd = unpackbuf;
                    while (qd < unpackbuf + ulen) {
                        i += (int)*qd;
                        *qd++ = (unsigned char)i;
                    }
                } else if (type == kHuffDoubleDelta) { /* accelerated? */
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
// What EA's packers say about themselves.
extern "C" void* HUFF_about()
{
    CODEXABOUT* about = new ("CODEXABOUT", 0x20000000, 0) CODEXABOUT;
    if (about != 0) {
        memset(about, 0, sizeof(CODEXABOUT));
        about->signature = 'HUFF';
        about->size = sizeof(CODEXABOUT);
        about->version = 100;
        about->decode = 1;
        about->encode = 1;
        about->lossless = 1;
        about->overlap = 1;
        about->external = 0;
        about->encodememory = 0;
        about->decodememory = 0;
        about->encodebuffers = 1;
        about->decodebuffers = 0;
        strcpy(about->authorstr, "FrANK G. Barchard");
        strcpy(about->versionstr, "1.03");
        strcpy(about->shorttypestr, "huf");
        strcpy(about->wordtypestr, "Huffman");
        strcpy(about->longtypestr, "Huffman RLE");
    }
    return about;
}
#endif

//100%
INCLUDE_ASM("util/huff", bxggetm);
#ifdef SKIP_ASM
// A number of n bytes, the highest first.
extern "C" unsigned int bxggetm(const unsigned char* bytes, int n)
{
    unsigned int value = 0;
    while (n--) value = (value << 8) + *bytes++;
    return value;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_is);
#ifdef SKIP_ASM
// 100 when data is packed with this, else 0.
extern "C" int HUFF_is(const unsigned char* packed)
{
    int confidence = 0;
    if (bxggetm(packed, 2) == kHuffPlain || bxggetm(packed, 2) == (kHuffPlain | kHuffTwoSizes)
        || bxggetm(packed, 2) == kHuffDelta || bxggetm(packed, 2) == (kHuffDelta | kHuffTwoSizes)
        || bxggetm(packed, 2) == kHuffDoubleDelta || bxggetm(packed, 2) == (kHuffDoubleDelta | kHuffTwoSizes)) {
        confidence = 100;
    }
    return confidence;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_size);
#ifdef SKIP_ASM
// The unpacked length.
extern "C" int HUFF_size(const unsigned char* packed)
{
    int size;
    if (bxggetm(packed, 2) & kHuffTwoSizes) {
        size = bxggetm(packed + 5, 3);
    } else {
        size = bxggetm(packed + 2, 3);
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_decode);
#ifdef SKIP_ASM
extern "C" int HUFF_decode(void* packed, int* packedSize, void* unpacked)
{
    return HUFF_decompress((unsigned char*)packed, (unsigned char*)unpacked);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_deltabytes);
#ifdef SKIP_ASM
// Each byte becomes its difference from the one before.
extern "C" void HUFF_deltabytes(const unsigned char* src, unsigned char* dst, int len)
{
    const unsigned char* end = src + len;
    int prev = 0;
    while (src < end) {
        int byte = *src++;
        *dst++ = byte - prev;
        prev = byte;
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_writebits);
#ifdef SKIP_ASM
// Appends the low len bits of a pattern, the highest first.
extern "C" void HUFF_writebits(HuffEncodeContext* EC, HUFFMemStruct* dest, unsigned int bitpattern, unsigned int len)
{
    if (len > 16) {
        HUFF_writebits(EC, dest, bitpattern >> 16, len - 16);
        HUFF_writebits(EC, dest, bitpattern, 16);
        return;
    }
    EC->packbits += len;
    EC->workpattern += (bitpattern & EC->masks[len]) << (24 - EC->packbits);
    while (EC->packbits >= 8) {
        ((unsigned char*)dest->ptr)[dest->len] = (unsigned char)(EC->workpattern >> 16);
        dest->len++;
        EC->workpattern <<= 8;
        EC->packbits -= 8;
        EC->plen++;
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_treechase);
#ifdef SKIP_ASM
// The length of the code of every byte below a node, bits deep. Nodes below 256 are the bytes.
extern "C" void HUFF_treechase(HuffEncodeContext* EC, unsigned int node, unsigned int bits)
{
    if (node < 256) {
        EC->bitsarray[node] = bits;
        return;
    }
    HUFF_treechase(EC, EC->tree_left[node], bits + 1);
    HUFF_treechase(EC, EC->tree_right[node], bits + 1);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_maketree);
#ifdef SKIP_ASM
// The code lengths from the counts: the two rarest nodes are joined until two are left. A byte that doesn't occur gets
// the length 99.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void HUFF_maketree(HuffEncodeContext* EC)
{
    unsigned int counts[260];
    unsigned int nodes[260];
    unsigned int n = 1;
    int node = 256;
    unsigned int i;
    counts[0] = 0;                  // ends the search below
    for (i = 0; i < 256; i++) {
        EC->bitsarray[i] = 99;
        if (EC->count[i]) {
            counts[n] = EC->count[i];
            nodes[n] = i;
            n++;
        }
    }
    EC->codes = n - 1;
    if (n >= 3) {
        do {
            // The rarest and the next.
            i = n - 1;
            unsigned int nextCount = counts[i];
            int next = i;
            i--;
            unsigned int leastCount = counts[i];
            int least = i;
            if (nextCount < leastCount) {
                leastCount = nextCount;
                nextCount = counts[i];
                least = next;
                next = i;
            }
            if (i != 0) {
                for (;;) {
                    while (nextCount < counts[--i]) ;
                    if (i == 0) break;
                    nextCount = counts[i];
                    if (leastCount < nextCount) {
                        next = i;
                    } else {
                        nextCount = leastCount;
                        next = least;
                        leastCount = counts[i];
                        least = i;
                    }
                }
            }

            unsigned int left = nodes[next];
            unsigned int right = nodes[least];
            counts[next] = nextCount + leastCount;
            nodes[next] = node;
            EC->tree_left[node] = left;
            n--;
            counts[least] = counts[n];
            EC->tree_right[node] = right;
            node++;
            nodes[least] = nodes[n];
        } while (n >= 3);
        HUFF_treechase(EC, node - 1, 0);
    } else {
        HUFF_treechase(EC, nodes[n - 1], 1);
    }
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_minrep);
#ifdef SKIP_ASM
// The fewest bits for a run of remaining bytes, with the clue bytes for runs of up to r.
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" int HUFF_minrep(HuffEncodeContext* EC, unsigned int remaining, unsigned int r)
{
    int min;
    if (r != 0) {
        min = HUFF_minrep(EC, remaining, r - 1);
        if (EC->count[EC->clue + r] != 0) {
            unsigned int uses = remaining / r;
            int bits = HUFF_minrep(EC, remaining - uses * r, r - 1) + EC->bitsarray[EC->clue + r] * uses;
            if (bits < min) min = bits;
        }
    } else {
        min = 0;
        if (remaining != 0) {
            min = 20;
            if (remaining < 252) min = EC->bitsarray[EC->clue] + 3 + EC->repbits[remaining] * 2;
        }
    }
    return min;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_writenum);
#ifdef SKIP_ASM
// A number: a one after as many zeros as tell the length, then the distance from the first number of that length.
extern "C" void HUFF_writenum(HuffEncodeContext* EC, HUFFMemStruct* dest, unsigned int num)
{
    unsigned int base;
    unsigned int bits;
    if (num < 0xFC) {
        bits = EC->repbits[num];
        base = EC->repbase[num];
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
    HUFF_writebits(EC, dest, 1, bits + 1);
    HUFF_writebits(EC, dest, num - base, bits + 2);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_writeexp);
#ifdef SKIP_ASM
// A byte written out, after the clue.
extern "C" void HUFF_writeexp(HuffEncodeContext* EC, HUFFMemStruct* dest, unsigned int code)
{
    HUFF_writebits(EC, dest, EC->patternarray[EC->clue], EC->bitsarray[EC->clue]);
    HUFF_writenum(EC, dest, 0);
    HUFF_writebits(EC, dest, code, 9);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_writecode);
#ifdef SKIP_ASM
extern "C" void HUFF_writecode(HuffEncodeContext* EC, HUFFMemStruct* dest, unsigned int code)
{
    if (code == EC->clue) {
        HUFF_writeexp(EC, dest, code);
        return;
    }
    HUFF_writebits(EC, dest, EC->patternarray[code], EC->bitsarray[code]);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_init);
#ifdef SKIP_ASM
// The lengths that HUFF_writenum writes the numbers below 252 with.
extern "C" void HUFF_init(HuffEncodeContext* EC)
{
    unsigned int i;
    for (i = 0; i < 4; i++) {
        EC->repbits[i] = 0;
        EC->repbase[i] = 0;
    }
    for (; i < 12; i++) {
        EC->repbits[i] = 1;
        EC->repbase[i] = 4;
    }
    for (; i < 28; i++) {
        EC->repbits[i] = 2;
        EC->repbase[i] = 12;
    }
    for (; i < 60; i++) {
        EC->repbits[i] = 3;
        EC->repbase[i] = 28;
    }
    for (; i < 124; i++) {
        EC->repbits[i] = 4;
        EC->repbase[i] = 60;
    }
    for (; i < 252; i++) {
        EC->repbits[i] = 5;
        EC->repbase[i] = 124;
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
//
// Chooses the clue bytes among those that don't occur (the first for runs, dclue's for differences), then every byte's
// code, in two passes: the first counts the bytes, the second what will be written with the codes of the first.
// opt: 1 runs, 2 a clue for each short run, 4 differences, 8 codes of other than 8 bits, 32 at least one clue.
// chainsaw is the longest code, in bits.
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
// Writes the header after the sizes, the data and the end. A run is written the shortest of three ways: byte by byte,
// as the clue and its length, or with the clues that stand for a length each. Some locals have two uses, which retail's
// registers need: run is also the place in the table of bytes, last the byte looked for there, k tells that a
// difference was written.
extern "C" void HUFF_pack(HuffEncodeContext* EC, HUFFMemStruct* dest, int opt)
{
    unsigned int i;
    unsigned int k;
    unsigned int repCount;
    unsigned int rem;
    unsigned int run;
    unsigned int last;
    unsigned int mode;
    unsigned char* srcPtr;

    HUFF_writebits(EC, dest, EC->clue, 8);
    for (i = 1; i <= EC->mostbits; i++)
        HUFF_writenum(EC, dest, EC->bitnum[i]);
    for (i = 0; i < 256; i++)
        EC->qleapcode[i] = 0;
    run = 0xFF;
    for (i = 0; i < EC->codes; i++) {
        int n = -1;
        last = EC->sortptr[i];
        do {
            run = (run + 1) & 0xFF;
            if (!EC->qleapcode[run])
                n++;
        } while (last != run);
        EC->qleapcode[run] = 1;
        HUFF_writenum(EC, dest, n);
    }
    mode = EC->clues;
    if (mode == 0)
        EC->clue = 32000;
    srcPtr = EC->buffer;
    last = 0x100;
    while (srcPtr < EC->bufptr) {
        i = *srcPtr++;
        if (i == last) {
            unsigned char* lim = srcPtr + 30000;
            if (EC->bufptr < lim)
                lim = EC->bufptr;
            run = 0;
            mode = EC->clues;
            if (srcPtr < lim) {
                do {
                    i = *srcPtr++;
                    run++;
                } while (i == last && srcPtr < lim);
            }
            unsigned int cost1 = run * EC->bitsarray[last];
            unsigned int cost2 = 32000;
            unsigned int cost3 = 32000;
            if (mode != 0) {
                if (EC->count[EC->clue] != 0) {
                    cost2 = 20;
                    if (run < 252)
                        cost2 = EC->bitsarray[EC->clue] + 3 + EC->repbits[run] * 2;
                }
                if (mode >= 2) {
                    rem = run;
                    cost3 = 0;
                    for (k = mode - 1; k != 0; k--) {
                        if (EC->count[EC->clue + k] != 0) {
                            repCount = rem / k;
                            rem -= repCount * k;
                            cost3 += repCount * EC->bitsarray[EC->clue + k];
                        }
                    }
                    if (rem != 0)
                        cost3 = 32000;
                }
            }
            if (cost1 <= cost2 && cost1 <= cost3) {
                while (run--)
                    HUFF_writecode(EC, dest, last);
            } else if (cost2 < cost3) {
                HUFF_writebits(EC, dest, EC->patternarray[EC->clue], EC->bitsarray[EC->clue]);
                HUFF_writenum(EC, dest, run);
            } else {
                rem = run;
                for (k = mode - 1; k != 0; k--) {
                    if (EC->count[EC->clue + k] != 0) {
                        repCount = rem / k;
                        rem -= repCount * k;
                        while (repCount--)
                            HUFF_writecode(EC, dest, EC->clue + k);
                    }
                }
            }
        }
        k = 0;
        if (EC->dclues) {
            int diff = i - last;
            if (diff <= EC->maxdelta && diff >= EC->mindelta) {
                diff = (diff - 1) * 2 + EC->dclue;
                if (i < last)
                    diff = ((last - i) - 1) * 2 + EC->dclue + 1;
                if (EC->bitsarray[diff] < EC->bitsarray[i]) {
                    HUFF_writebits(EC, dest, EC->patternarray[diff], EC->bitsarray[diff]);
                    k = 1;
                }
            }
        }
        last = i;
        if (!k)
            HUFF_writecode(EC, dest, i);
    }
    HUFF_writebits(EC, dest, EC->patternarray[EC->clue], EC->bitsarray[EC->clue]);
    HUFF_writenum(EC, dest, 0);
    HUFF_writebits(EC, dest, 2, 2);
    HUFF_writebits(EC, dest, 0, 7);
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_packfile);
#ifdef SKIP_ASM
// Packs a file whose length was ulen before the difference passes.
extern "C" int HUFF_packfile(HuffEncodeContext* EC, HUFFMemStruct* infile, HUFFMemStruct* outfile, int ulen,
                             int deltaed)
{
    enum { kOptions = 57, kLongestCode = 15 };
    unsigned int i;
    unsigned int type;
    EC->packbits = 0;
    EC->workpattern = 0;
    EC->masks[0] = 0;
    for (i = 1; i < 17; i++) {
        EC->masks[i] = EC->masks[i - 1] * 2 + 1;
    }
    HUFF_init(EC);
    EC->buffer = (unsigned char*)infile->ptr;
    int len = infile->len;
    EC->flen = len;
    EC->ulen = len;
    EC->bufptr = EC->buffer + len;
    outfile->len = 0;
    EC->packbits = 0;
    EC->workpattern = 0;
    EC->plen = 0;
    HUFF_analysis(EC, kOptions, kLongestCode);
    if (ulen == infile->len) {
        type = 0;
        if (deltaed == 0) type = kHuffPlain;
        else if (deltaed == 1) type = kHuffDelta;
        else if (deltaed == 2) type = kHuffDoubleDelta;
        HUFF_writebits(EC, outfile, type, 16);
        HUFF_writebits(EC, outfile, infile->len, 24);
    } else {
        type = 0;
        if (deltaed == 0) type = kHuffPlain | kHuffTwoSizes;
        else if (deltaed == 1) type = kHuffDelta | kHuffTwoSizes;
        else if (deltaed == 2) type = kHuffDoubleDelta | kHuffTwoSizes;
        HUFF_writebits(EC, outfile, type, 16);
        HUFF_writebits(EC, outfile, ulen, 24);
        HUFF_writebits(EC, outfile, infile->len, 24);
    }
    HUFF_pack(EC, outfile, kOptions);
    return outfile->len;
}
#endif

//100%
INCLUDE_ASM("util/huff", HUFF_encode);
#ifdef SKIP_ASM
// Packs len bytes and returns the packed length, 0 without the memory to work in. The first of opts, if there are any,
// is how many times to take differences first: 0, 1 or 2. The room in packed isn't checked.
extern "C" int HUFF_encode(void* unpacked, int len, void* packed, int* opts)
{
    unsigned char* deltaBuffer = 0;
    int deltaed = 0;
    int packedLen = 0;
    if (opts) deltaed = *opts;
    HuffEncodeContext* EC = new ("HuffEncodeContext", 0x20000000, 0) HuffEncodeContext;
    if (EC) {
        HUFFMemStruct infile;
        HUFFMemStruct outfile;
        switch (deltaed) {
        case 1:
            deltaBuffer = new ("huffdeltadata", 0x20000000, 0) unsigned char[len];
            HUFF_deltabytes((unsigned char*)unpacked, deltaBuffer, len);
            infile.ptr = (char*)deltaBuffer;
            break;
        case 2:
            deltaBuffer = new ("huffdeltadata", 0x20000000, 0) unsigned char[len];
            HUFF_deltabytes((unsigned char*)unpacked, deltaBuffer, len);
            HUFF_deltabytes(deltaBuffer, deltaBuffer, len);
            infile.ptr = (char*)deltaBuffer;
            break;
        case 0:
        default:
            infile.ptr = (char*)unpacked;
            break;
        }
        infile.len = len;
        outfile.ptr = (char*)packed;
        outfile.len = len;
        packedLen = HUFF_packfile(EC, &infile, &outfile, len, deltaed);
        if (deltaBuffer) cMemMan_free(deltaBuffer);
        delete EC;
    }
    return packedLen;
}
#endif
