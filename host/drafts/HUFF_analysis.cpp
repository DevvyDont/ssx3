// EA HUFF codec encoder state (offsets from the HUFF_* functions of this unit).
struct HuffCtx_8E48 {
    char pad0[0x100];
    unsigned int count[0x300];      // 0x100: byte counts, then delta counts (+0x100), then run counts (+0x200)
    unsigned int bitnum[17];        // 0xD00: symbols per code length
    unsigned int len[252];          // 0xD44
    unsigned int base[252];         // 0x1134
    unsigned int l[0x208];          // 0x1524
    unsigned int r[0x208];          // 0x1D44
    unsigned int bits[256];         // 0x2564: code length per symbol
    unsigned int patterns[256];     // 0x2964: code per symbol
    unsigned int mask[17];          // 0x2D64
    unsigned int bitcount;          // 0x2DA8
    unsigned int bitbuf;            // 0x2DAC
    unsigned char* src;             // 0x2DB0
    unsigned char* srcend;          // 0x2DB4
    int srclen;                     // 0x2DB8
    unsigned int csum;              // 0x2DBC
    unsigned int mostbits;          // 0x2DC0
    unsigned int codes;             // 0x2DC4
    unsigned int chainused;         // 0x2DC8
    unsigned int clue;              // 0x2DCC
    unsigned int dclue;             // 0x2DD0
    unsigned int clues;             // 0x2DD4
    unsigned int dclues;            // 0x2DD8
    int mindelta;                   // 0x2DDC
    int maxdelta;                   // 0x2DE0
    int nbytes;                     // 0x2DE4
    unsigned int remaining;         // 0x2DE8
    unsigned int sortptr[256];      // 0x2DEC
};

extern void HUFF_maketree_8E48(void* s) __asm__("HUFF_maketree");
extern "C" unsigned int HUFF_minrep_8E48(HuffCtx_8E48* s, unsigned int v, unsigned int n) __asm__("HUFF_minrep");

// Counts byte, delta and run frequencies, picks the run/delta clue ranges and builds the code table.
extern "C" void HUFF_analysis(void* vs, int opt, int chainsaw)
{
    HuffCtx_8E48* s = (HuffCtx_8E48*)vs;
    unsigned int count2[256];
    unsigned int dcount[256];
    unsigned int threshold = 0;
    unsigned int i;
    unsigned int m;
    unsigned int n;
    unsigned int t;
    unsigned char* bptr;
    unsigned char* end;

    for (i = 0; i < 0x300; i++) {
        s->count[i] = 0;
    }

    /* count bytes, deltas and runs */
    t = 256;
    m = 0;
    bptr = s->src;
    while (bptr < s->srcend) {
        i = *bptr++;
        m += i;
        if (i == t) {
            end = bptr + 30000;
            if (end > s->srcend) {
                end = s->srcend;
            }
            n = 0;
            if (bptr < end) {
                do {
                    i = *bptr++;
                    ++n;
                    m += i;
                } while (i == t && bptr < end);
            }
            if (n < 255) {
                ++s->count[512 + n];
            } else {
                ++s->count[512];
            }
        }
        ++s->count[i];
        ++s->count[256 + ((i + 256 - t) & 255)];
        t = i;
    }
    s->csum = m;
    if (s->count[512] == 0) {
        s->count[512] = 1;
    }

    /* find the two longest runs of unused byte values */
    s->clues = 0;
    s->dclues = 0;
    m = 0;
    for (i = 0; i < 256; i++) {
        if (s->count[i] < s->count[m]) {
            m = i;
        }
        t = i;
        n = 0;
        while (s->count[i] == 0 && i < 256) {
            ++n;
            ++i;
        }
        if (n >= s->dclues) {
            s->dclue = t;
            s->dclues = n;
            if (n >= s->clues) {
                s->dclues = s->clues;
                s->dclue = s->clue;
                s->clue = t;
                s->clues = n;
            }
        }
    }

    if ((opt & 0x20) && s->clues == 0) {
        s->clue = m;
        s->clues = 1;
    }
    if (~opt & 2) {
        if (s->clues > 1) {
            s->clues = 1;
        }
        if (~opt & 1) {
            s->clues = 0;
        }
    }
    if (~opt & 4) {
        s->dclues = 0;
    } else {
        if (s->dclues > 10) {
            t = s->clue;
            n = s->clues;
            s->clues = s->dclues;
            s->clue = s->dclue;
            s->dclue = t;
            s->dclues = n;
        }
        if (s->clues * 4 < s->dclues) {
            s->clues = s->dclues / 4;
            s->dclues -= s->clues;
            s->clue = s->dclue + s->dclues;
        }
    }

    /* map the frequent deltas into the delta clue range */
    if (s->dclues) {
        s->mindelta = -((int)s->dclues / 2);
        s->maxdelta = s->dclues + s->mindelta;
        threshold = s->remaining / 25;
        for (i = 1; i <= (unsigned int)s->maxdelta; i++) {
            if (s->count[256 + i] > threshold) {
                s->count[s->dclue + (i - 1) * 2] = s->count[256 + i];
            }
        }
        for (i = 1; i <= (unsigned int)-s->mindelta; i++) {
            if (s->count[512 - i] > threshold) {
                s->count[s->dclue + (i - 1) * 2 + 1] = s->count[512 - i];
            }
        }
        n = 0;
        for (i = 0; i < s->dclues; i++) {
            if (s->count[s->dclue + i]) {
                n = i;
            }
        }
        {
            unsigned int unused = s->dclues - n - 1;
            s->dclues -= unused;
            if (s->clue == s->dclue + s->dclues + unused) {
                s->clue -= unused;
                s->clues += unused;
            }
        }
        s->mindelta = -((int)s->dclues / 2);
        s->maxdelta = s->dclues + s->mindelta;
    }

    /* map the run lengths into the run clue range */
    if (s->clues) {
        for (i = 0; i < s->clues; i++) {
            s->count[s->clue + i] = s->count[512 + i];
        }
    }

    HUFF_maketree_8E48(s);

    /* drop run codes that don't pay for themselves */
    if (s->clues > 1) {
        for (i = 1; i < s->clues; i++) {
            t = i - 1;
            if (t > 8) {
                t = 8;
            }
            if (s->count[s->clue + i]) {
                t = HUFF_minrep_8E48(s, i, t);
                if (s->bits[s->clue + i] >= t
                    || s->count[s->clue + i] * (t - s->bits[s->clue + i]) < i / 2) {
                    s->count[s->clue + i] = 0;
                }
            }
        }
    }

    for (i = 0; i < 256; i++) {
        count2[i] = s->count[i];
        s->count[i] = 0;
        dcount[i] = 0;
        s->count[256 + i] = 0;
        s->count[512 + i] = 0;
    }

    /* recount with the chosen clues */
    t = 256;
    bptr = s->src;
    while (bptr < s->srcend) {
        i = *bptr++;
        if (i == t) {
            n = 0;
            unsigned int clues = s->clues;
            end = bptr + 30000;
            if (end > s->srcend) {
                end = s->srcend;
            }
            if (bptr < end) {
                do {
                    i = *bptr++;
                    ++n;
                } while (i == t && bptr < end);
            }
            unsigned int cost0 = n * s->bits[t];
            unsigned int cost1 = 32000;
            unsigned int cost2 = 32000;
            if (clues) {
                if (count2[s->clue]) {
                    cost1 = 20;
                    if (n < 252) {
                        cost1 = s->bits[s->clue] + 3 + s->len[n] * 2;
                    }
                }
                if (clues > 1) {
                    unsigned int rem = n;
                    cost2 = 0;
                    for (m = clues - 1; m; m--) {
                        if (count2[s->clue + m]) {
                            unsigned int q = rem / m;
                            rem -= q * m;
                            cost2 += q * s->bits[s->clue + m];
                        }
                    }
                    if (rem) {
                        cost2 = 32000;
                    }
                }
            }
            if (cost1 >= cost0 && cost2 >= cost0) {
                s->count[t] += n;
            } else if (cost1 < cost2) {
                ++s->count[s->clue];
            } else {
                unsigned int rem = n;
                for (m = clues - 1; m; m--) {
                    if (count2[s->clue + m]) {
                        unsigned int q = rem / m;
                        s->count[s->clue + m] += q;
                        rem -= q * m;
                    }
                }
            }
        }
        if (s->dclues) {
            int d = i - t;
            m = 0;
            if (d <= s->maxdelta && d >= s->mindelta) {
                unsigned int di = (d - 1) * 2 + s->dclue;
                if (i < t) {
                    di = (t - i - 1) * 2 + s->dclue + 1;
                }
                m = count2[di] > threshold;
                if (m) {
                    if (count2[i] > 3) {
                        m = 0;
                    }
                    m += s->bits[di] < s->bits[i];
                    if (s->bits[di] == s->bits[i]) {
                        m += s->count[i] < s->count[di];
                    }
                }
                if (m) {
                    ++s->count[di];
                } else {
                    ++s->count[i];
                }
            } else {
                ++s->count[i];
            }
        } else {
            ++s->count[i];
        }
        t = i;
    }
    if (opt & 0x20) {
        ++s->count[s->clue];
    }

    HUFF_maketree_8E48(s);

    /* limit code lengths to chainsaw bits */
    s->chainused = 0;
    {
        while ((unsigned int)chainsaw < 99) {
            t = 0;
            for (i = 0; i < 256; i++) {
                if (s->count[i] && s->bits[i] >= t) {
                    m = n;
                    t = s->bits[i];
                    n = i;
                }
            }
            if (t <= (unsigned int)chainsaw) {
                break;
            }
            for (t = 0; t < 256; t++) {
                if (s->count[t] && s->bits[t] < (unsigned int)chainsaw) {
                    break;
                }
            }
            for (i = t; i < 256; i++) {
                if (s->count[i] && s->bits[i] < (unsigned int)chainsaw && s->bits[t] < s->bits[i]) {
                    t = i;
                }
            }
            i = s->bits[t] + 1;
            s->bits[t] = i;
            s->bits[n] = i;
            --s->bits[m];
            s->chainused = chainsaw;
        }
    }
    if (~opt & 8) {
        for (i = 0; i < 256; i++) {
            s->bits[i] = 8;
        }
    }

    /* sort symbols by code length */
    for (i = 0; i < 17; i++) {
        s->bitnum[i] = 0;
    }
    for (i = 0; i < 256; i++) {
        if (s->bits[i] < 17) {
            ++s->bitnum[s->bits[i]];
        }
    }
    {
        unsigned int k = 0;
        m = 0;
        for (n = 1; n < 17; n++) {
            if (s->bitnum[n]) {
                for (t = 0; t < 256; t++) {
                    if (s->bits[t] == n) {
                        s->sortptr[k++] = t;
                    }
                }
                m = n;
            }
        }
        s->mostbits = m;
    }

    /* assign canonical codes */
    {
        unsigned int code = 0;
        n = 0;
        for (i = 0; i < s->codes; i++) {
            t = s->sortptr[i];
            if (n < s->bits[t]) {
                do {
                    ++n;
                    code <<= 1;
                } while (n < s->bits[t]);
            }
            s->patterns[t] = code;
            ++code;
        }
    }
}
