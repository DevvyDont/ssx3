// pc/ctm/record.cpp: the career file (round K1; pc/ctm/record.h has the layout; docs/online/CTM3_TECH.md 6.2).
// Host build only. Bytes only: no game header, no game state; the game side (pinning, commits) is pc/ctm/ctm.cpp.
//
// A career is the game's own ten character records (cBECharProfileDB, 0xF88 bytes each), each with its heap pointer
// at +0x288 zeroed, plus a small PC-only text (ext), named by the SHA-256 of both. The hub stores careers (round K4),
// a descriptor names each human's by its hash, every machine pins the same bytes, and the segment's authority (the
// race server, or an offline run) writes a commit file of the same format at each commit tick. SHA-256 because the
// hub (Python's hashlib) and the game compute it alike with nothing optional in the build (monocypher is not always
// linked: pc/net/datahash.cpp).
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "record.h"

namespace {

const char kMagic[8] = {'S', 'S', 'X', '3', 'C', 'A', 'R', '1'};

const uint32_t kK[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98,
    0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
    0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8,
    0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819,
    0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
    0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
    0xc67178f2};

/** A running SHA-256. */
struct Sha {
    uint32_t h[8];
    unsigned char buf[64];
    unsigned int fill;
    uint64_t bytes;
};

uint32_t Ror(uint32_t x, int n)
{
    return x >> n | x << (32 - n);
}

void ShaBlock(Sha* s, const unsigned char* p)
{
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        const uint32_t s0 = Ror(w[i - 15], 7) ^ Ror(w[i - 15], 18) ^ w[i - 15] >> 3;
        const uint32_t s1 = Ror(w[i - 2], 17) ^ Ror(w[i - 2], 19) ^ w[i - 2] >> 10;
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4], f = s->h[5], g = s->h[6], h = s->h[7];
    for (int i = 0; i < 64; i++) {
        const uint32_t t1 = h + (Ror(e, 6) ^ Ror(e, 11) ^ Ror(e, 25)) + ((e & f) ^ (~e & g)) + kK[i] + w[i];
        const uint32_t t2 = (Ror(a, 2) ^ Ror(a, 13) ^ Ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    s->h[0] += a;
    s->h[1] += b;
    s->h[2] += c;
    s->h[3] += d;
    s->h[4] += e;
    s->h[5] += f;
    s->h[6] += g;
    s->h[7] += h;
}

void ShaInit(Sha* s)
{
    static const uint32_t kInit[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                      0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    memcpy(s->h, kInit, sizeof kInit);
    s->fill = 0;
    s->bytes = 0;
}

void ShaAdd(Sha* s, const void* data, unsigned int n)
{
    const unsigned char* p = (const unsigned char*)data;
    s->bytes += n;
    while (n) {
        unsigned int take = 64 - s->fill < n ? 64 - s->fill : n;
        memcpy(s->buf + s->fill, p, take);
        s->fill += take;
        p += take;
        n -= take;
        if (s->fill == 64) {
            ShaBlock(s, s->buf);
            s->fill = 0;
        }
    }
}

void ShaEnd(Sha* s, unsigned char out[kPcCtmHashBytes])
{
    const uint64_t bits = s->bytes * 8;
    const unsigned char one = 0x80, zero = 0;
    ShaAdd(s, &one, 1);
    while (s->fill != 56)
        ShaAdd(s, &zero, 1);
    unsigned char len[8];
    for (int i = 0; i < 8; i++)
        len[i] = (unsigned char)(bits >> (56 - 8 * i));
    ShaAdd(s, len, 8);
    for (int i = 0; i < 8; i++) {
        out[4 * i] = (unsigned char)(s->h[i] >> 24);
        out[4 * i + 1] = (unsigned char)(s->h[i] >> 16);
        out[4 * i + 2] = (unsigned char)(s->h[i] >> 8);
        out[4 * i + 3] = (unsigned char)s->h[i];
    }
}

uint32_t Get32(const unsigned char* p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

void Put32(unsigned char* p, uint32_t v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

/** 1 when @p ext (@p n bytes) is well-formed: "key value\n" lines of ASCII 32-126, keys ascending, no duplicates. */
int ExtOk(const char* ext, int n)
{
    char last[64] = "";
    for (int i = 0; i < n;) {
        int k = i;
        while (k < n && ext[k] != ' ' && ext[k] != '\n')
            k++;
        if (k == i || k >= n || ext[k] != ' ' || k - i >= (int)sizeof last)
            return 0;
        char key[64];
        memcpy(key, ext + i, (size_t)(k - i));
        key[k - i] = 0;
        if (last[0] && strcmp(key, last) <= 0)
            return 0;
        memcpy(last, key, sizeof last);
        int e = k + 1;
        while (e < n && ext[e] != '\n') {
            if (ext[e] < 32 || ext[e] > 126)
                return 0;
            e++;
        }
        if (e >= n)
            return 0;           // (every line ends in '\n')
        for (int j = i; j < k; j++)
            if (ext[j] < 33 || ext[j] > 126)
                return 0;
        i = e + 1;
    }
    return 1;
}

/**
 * Round K18: a record's account part (record.h), by offset and size (include/be/bedbprofile.h). The rest is the
 * rider's: 0x280 the difficulty, 0x288 the bolt map (0 in a file), 0x28C the gear, 0xBC0 its id, relations, attributes
 * and uber tricks; 0xF10 and 0xF2C the game never uses. tools/online/career_rec.py has the same table (the hub's
 * self-test compares them).
 */
const struct { short at, size; } kAccount[] = {
    {0x000, 0x280},     // the first ride, the collectibles, the Big Challenges, the peaks' flags, the last station
    {0xAC4, 0x0FC},     // the money and earnings, the places visited, the bests and medals, the highlights
    {0xDE4, 0x12C},     // the best stats, the messages, their read bits and their groups' flags
    {0xF28, 0x004},     // the awards received
    {0xF30, 0x058}      // the rewards (posters .. cheat characters, songs, the playlist), the radio mode
};

} // namespace

extern "C" int PcCtmAccountRange(int i, int* at)
{
    if (i < 0 || i >= (int)(sizeof kAccount / sizeof kAccount[0]))
        return 0;
    *at = kAccount[i].at;
    return kAccount[i].size;
}

extern "C" void PcCtmAccountShare(PcCtmCareer* c, int character)
{
    if (character < 0 || character >= kPcCtmRecords)
        return;
    for (int r = 0; r < kPcCtmRecords; r++)
        for (int i = 0, at, n; r != character && (n = PcCtmAccountRange(i, &at)) != 0; i++)
            memcpy(c->records[r] + at, c->records[character] + at, (size_t)n);
}

extern "C" void PcCtmSha256(const void* p, unsigned int n, unsigned char out[kPcCtmHashBytes])
{
    Sha s;
    ShaInit(&s);
    ShaAdd(&s, p, n);
    ShaEnd(&s, out);
}

extern "C" void PcCtmCareerHash(PcCtmCareer* c)
{
    Sha s;
    ShaInit(&s);
    ShaAdd(&s, c->records, sizeof c->records);
    ShaAdd(&s, c->ext, (unsigned int)c->extSize);
    ShaEnd(&s, c->hash);
}

extern "C" void PcCtmHex(const unsigned char h[kPcCtmHashBytes], char* out)
{
    static const char kDigits[] = "0123456789abcdef";
    for (int i = 0; i < kPcCtmHashBytes; i++) {
        out[2 * i] = kDigits[h[i] >> 4];
        out[2 * i + 1] = kDigits[h[i] & 15];
    }
    out[2 * kPcCtmHashBytes] = 0;
}

extern "C" int PcCtmUnhex(const char* s, unsigned char h[kPcCtmHashBytes])
{
    for (int i = 0; i < 2 * kPcCtmHashBytes; i++) {
        const char ch = s[i];
        const int v = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10
                      : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1;
        if (v < 0)
            return 0;
        if (i & 1)
            h[i / 2] = (unsigned char)(h[i / 2] << 4 | v);
        else
            h[i / 2] = (unsigned char)v;
    }
    const char end = s[2 * kPcCtmHashBytes];
    return end == 0 || end == ' ' || end == '\t' || end == '\n' || end == '\r';
}

extern "C" int PcCtmFileParse(const unsigned char* f, unsigned int n, PcCtmCareer* c, PcCtmCommitInfo* info,
                              char* err, int errSize)
{
    if (n < kPcCtmFileHeader || memcmp(f, kMagic, sizeof kMagic)) {
        snprintf(err, (size_t)errSize, "not a career file (%u bytes, no SSX3CAR1 header)", n);
        return 0;
    }
    const uint32_t header = Get32(f + 0x08), format = Get32(f + 0x0C), records = Get32(f + 0x10);
    const uint32_t size = Get32(f + 0x14), ext = Get32(f + 0x18);
    if (header != kPcCtmFileHeader || format != kPcCtmFileFormat || records != kPcCtmRecords
        || size != kPcCtmRecordBytes || ext > kPcCtmExtMax) {
        snprintf(err, (size_t)errSize, "a career file of another layout (header %u, format %u, %u records of %u "
                 "bytes, ext %u): this build reads header %d, format %d, %d of %d, ext <= %d", header, format, records,
                 size, ext, kPcCtmFileHeader, kPcCtmFileFormat, kPcCtmRecords, kPcCtmRecordBytes, kPcCtmExtMax);
        return 0;
    }
    if (n != kPcCtmFileHeader + kPcCtmCareerBytes + ext) {
        snprintf(err, (size_t)errSize, "a career file of %u bytes, its header says %u", n,
                 (unsigned int)(kPcCtmFileHeader + kPcCtmCareerBytes + ext));
        return 0;
    }
    memcpy(c->records, f + kPcCtmFileHeader, sizeof c->records);
    c->extSize = (int)ext;
    memcpy(c->ext, f + kPcCtmFileHeader + kPcCtmCareerBytes, ext);
    c->ext[ext] = 0;
    if (!ExtOk(c->ext, c->extSize)) {
        snprintf(err, (size_t)errSize, "the career file's ext is not \"key value\" lines in key order");
        return 0;
    }
    for (int r = 0; r < kPcCtmRecords; r++) {
        static const unsigned char kZero[4] = {0, 0, 0, 0};
        if (memcmp(c->records[r] + kPcCtmBoltsMapAt, kZero, 4)) {
            snprintf(err, (size_t)errSize, "record %d holds a pointer at +0x288 (a career file never does)", r);
            return 0;
        }
    }
    PcCtmCareerHash(c);
    if (memcmp(c->hash, f + 0x50, kPcCtmHashBytes)) {
        char want[65], got[65];
        PcCtmHex(f + 0x50, want);
        PcCtmHex(c->hash, got);
        snprintf(err, (size_t)errSize, "the career file's hash %.12s is not its content's %.12s", want, got);
        return 0;
    }
    if (info) {
        info->kind = (int)Get32(f + 0x1C);
        info->seq = Get32(f + 0x20);
        info->tick = (int)Get32(f + 0x24);
        info->slot = (int)Get32(f + 0x28);
        info->character = (int)Get32(f + 0x2C);
        memcpy(info->base, f + 0x30, kPcCtmHashBytes);
        info->seed = Get32(f + 0x70);
    }
    return 1;
}

extern "C" unsigned int PcCtmFileBuild(const PcCtmCareer* c, const PcCtmCommitInfo* info,
                                       unsigned char out[kPcCtmFileMax])
{
    memset(out, 0, kPcCtmFileHeader);
    memcpy(out, kMagic, sizeof kMagic);
    Put32(out + 0x08, kPcCtmFileHeader);
    Put32(out + 0x0C, kPcCtmFileFormat);
    Put32(out + 0x10, kPcCtmRecords);
    Put32(out + 0x14, kPcCtmRecordBytes);
    Put32(out + 0x18, (uint32_t)c->extSize);
    Put32(out + 0x1C, info ? (uint32_t)info->kind : kPcCtmKindCareer);
    Put32(out + 0x20, info ? info->seq : 0);
    Put32(out + 0x24, info ? (uint32_t)info->tick : 0xFFFFFFFFu);
    Put32(out + 0x28, info ? (uint32_t)info->slot : 0xFFFFFFFFu);
    Put32(out + 0x2C, info ? (uint32_t)info->character : 0xFFFFFFFFu);
    if (info)
        memcpy(out + 0x30, info->base, kPcCtmHashBytes);
    memcpy(out + 0x50, c->hash, kPcCtmHashBytes);
    Put32(out + 0x70, info ? info->seed : 0);
    memcpy(out + kPcCtmFileHeader, c->records, sizeof c->records);
    memcpy(out + kPcCtmFileHeader + kPcCtmCareerBytes, c->ext, (size_t)c->extSize);
    return (unsigned int)(kPcCtmFileHeader + kPcCtmCareerBytes + c->extSize);
}

extern "C" const char* PcCtmExtGet(const PcCtmCareer* c, const char* key, int* len)
{
    const int kl = (int)strlen(key);
    for (int i = 0; i < c->extSize;) {
        const char* nl = (const char*)memchr(c->ext + i, '\n', (size_t)(c->extSize - i));
        const int e = nl ? (int)(nl - c->ext) : c->extSize;
        if (e - i > kl && !memcmp(c->ext + i, key, (size_t)kl) && c->ext[i + kl] == ' ') {
            *len = e - (i + kl + 1);
            return c->ext + i + kl + 1;
        }
        i = e + 1;
    }
    *len = 0;
    return 0;
}

namespace {

const char kItemsWon[] = "items_won";

/** The ext's ten masks into @p m (0 for what is absent or malformed). @return 1 when the key is there */
int ItemsWon(const PcCtmCareer* c, unsigned int m[kPcCtmRecords])
{
    int len = 0;
    const char* v = PcCtmExtGet(c, kItemsWon, &len);
    memset(m, 0, kPcCtmRecords * sizeof m[0]);
    for (int k = 0, i = 0; v && k < kPcCtmRecords && i < len; k++, i++)     // (a space, or the end, after each)
        for (; i < len && v[i] != ' '; i++) {
            const char ch = v[i];
            const int d = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : 0;
            m[k] = m[k] << 4 | (unsigned int)d;
        }
    return v != 0;
}

} // namespace

extern "C" unsigned int PcCtmItemsWon(const PcCtmCareer* c, int character)
{
    unsigned int m[kPcCtmRecords];
    ItemsWon(c, m);
    return character >= 0 && character < kPcCtmRecords ? m[character] : 0;
}

extern "C" int PcCtmItemsWonSet(PcCtmCareer* c, int character, unsigned int mask)
{
    unsigned int m[kPcCtmRecords];
    const int had = ItemsWon(c, m);
    if (character < 0 || character >= kPcCtmRecords || (!had && !mask))
        return 1;
    m[character] = mask;
    char v[kPcCtmRecords * 9 + 1];
    int n = 0;
    for (int k = 0; k < kPcCtmRecords; k++)
        n += snprintf(v + n, sizeof v - (size_t)n, "%s%x", k ? " " : "", m[k]);
    return PcCtmExtSet(c, kItemsWon, v);
}

extern "C" int PcCtmExtSet(PcCtmCareer* c, const char* key, const char* value)
{
    char out[kPcCtmExtMax + 1];
    int n = 0, done = 0;
    const int kl = (int)strlen(key), vl = (int)strlen(value);
    for (int i = 0; i <= c->extSize;) {
        const char* nl = i < c->extSize ? (const char*)memchr(c->ext + i, '\n', (size_t)(c->extSize - i)) : 0;
        const int e = nl ? (int)(nl - c->ext) : c->extSize;
        const char* sp = i < c->extSize ? (const char*)memchr(c->ext + i, ' ', (size_t)(e - i)) : 0;
        const int cmp = !sp ? 1 : strncmp(c->ext + i, key, (size_t)kl) ? strncmp(c->ext + i, key, (size_t)kl)
                        : (int)(sp - (c->ext + i)) - kl;
        if (!done && cmp >= 0) {
            if (n + kl + 1 + vl + 1 > kPcCtmExtMax)
                return 0;
            memcpy(out + n, key, (size_t)kl);
            out[n + kl] = ' ';
            memcpy(out + n + kl + 1, value, (size_t)vl);
            out[n + kl + 1 + vl] = '\n';
            n += kl + vl + 2;
            done = 1;
            if (cmp == 0) {             // (the old line is replaced)
                i = e + 1;
                continue;
            }
        }
        if (!sp)
            break;
        if (n + e + 1 - i > kPcCtmExtMax)
            return 0;
        memcpy(out + n, c->ext + i, (size_t)(e + 1 - i));
        n += e + 1 - i;
        i = e + 1;
    }
    memcpy(c->ext, out, (size_t)n);
    c->ext[n] = 0;
    c->extSize = n;
    return 1;
}
