// Host platform layer: plat/gfx, XXH3-64 (see xxh3.h). Never compiled by the PS2 build.
//
// The algorithm and the default secret are xxHash's (Yann Collet, BSD 2-Clause: github.com/Cyan4973/xxHash), written
// out here for the one use the port has, scalar and one-shot with seed 0; checked against xxhash.h 0.8.3 on inputs of
// every length from 0 to 4,200 bytes and on longer ones (notes/port/SETTINGS.md, the texture pack).
#include "xxh3.h"

#include <string.h>

typedef unsigned long long tU64;
typedef unsigned int tU32;

static const unsigned char kSecret[192] = {
    0xb8, 0xfe, 0x6c, 0x39, 0x23, 0xa4, 0x4b, 0xbe, 0x7c, 0x01, 0x81, 0x2c, 0xf7, 0x21, 0xad, 0x1c,
    0xde, 0xd4, 0x6d, 0xe9, 0x83, 0x90, 0x97, 0xdb, 0x72, 0x40, 0xa4, 0xa4, 0xb7, 0xb3, 0x67, 0x1f,
    0xcb, 0x79, 0xe6, 0x4e, 0xcc, 0xc0, 0xe5, 0x78, 0x82, 0x5a, 0xd0, 0x7d, 0xcc, 0xff, 0x72, 0x21,
    0xb8, 0x08, 0x46, 0x74, 0xf7, 0x43, 0x24, 0x8e, 0xe0, 0x35, 0x90, 0xe6, 0x81, 0x3a, 0x26, 0x4c,
    0x3c, 0x28, 0x52, 0xbb, 0x91, 0xc3, 0x00, 0xcb, 0x88, 0xd0, 0x65, 0x8b, 0x1b, 0x53, 0x2e, 0xa3,
    0x71, 0x64, 0x48, 0x97, 0xa2, 0x0d, 0xf9, 0x4e, 0x38, 0x19, 0xef, 0x46, 0xa9, 0xde, 0xac, 0xd8,
    0xa8, 0xfa, 0x76, 0x3f, 0xe3, 0x9c, 0x34, 0x3f, 0xf9, 0xdc, 0xbb, 0xc7, 0xc7, 0x0b, 0x4f, 0x1d,
    0x8a, 0x51, 0xe0, 0x4b, 0xcd, 0xb4, 0x59, 0x31, 0xc8, 0x9f, 0x7e, 0xc9, 0xd9, 0x78, 0x73, 0x64,
    0xea, 0xc5, 0xac, 0x83, 0x34, 0xd3, 0xeb, 0xc3, 0xc5, 0x81, 0xa0, 0xff, 0xfa, 0x13, 0x63, 0xeb,
    0x17, 0x0d, 0xdd, 0x51, 0xb7, 0xf0, 0xda, 0x49, 0xd3, 0x16, 0x55, 0x26, 0x29, 0xd4, 0x68, 0x9e,
    0x2b, 0x16, 0xbe, 0x58, 0x7d, 0x47, 0xa1, 0xfc, 0x8f, 0xf8, 0xb8, 0xd1, 0x7a, 0xd0, 0x31, 0xce,
    0x45, 0xcb, 0x3a, 0x8f, 0x95, 0x16, 0x04, 0x28, 0xaf, 0xd7, 0xfb, 0xca, 0xbb, 0x4b, 0x40, 0x7e,
};

#define P32_1 0x9E3779B1u
#define P32_2 0x85EBCA77u
#define P32_3 0xC2B2AE3Du
#define P64_1 0x9E3779B185EBCA87ull
#define P64_2 0xC2B2AE3D27D4EB4Full
#define P64_3 0x165667B19E3779F9ull
#define P64_4 0x85EBCA77C2B2AE63ull
#define P64_5 0x27D4EB2F165667C5ull
#define PMX_1 0x165667919E3779F9ull
#define PMX_2 0x9FB21C651E98DF25ull

static tU32 Read32(const unsigned char* p)
{
    return (tU32)p[0] | ((tU32)p[1] << 8) | ((tU32)p[2] << 16) | ((tU32)p[3] << 24);
}

static tU64 Read64(const unsigned char* p)
{
    return (tU64)Read32(p) | ((tU64)Read32(p + 4) << 32);
}

static tU64 Rotl64(tU64 x, int r)
{
    return (x << r) | (x >> (64 - r));
}

static tU64 Swap64(tU64 x)
{
    tU64 r = 0;
    for (int i = 0; i < 8; i++)
        r = (r << 8) | ((x >> (8 * i)) & 0xFF);
    return r;
}

/** The 128-bit product of @p a and @p b, its halves xor'ed (no 128-bit type on the 32-bit host). */
static tU64 MulFold(tU64 a, tU64 b)
{
    tU64 al = a & 0xFFFFFFFFu, ah = a >> 32, bl = b & 0xFFFFFFFFu, bh = b >> 32;
    tU64 ll = al * bl, hl = ah * bl, lh = al * bh, hh = ah * bh;
    tU64 cross = (ll >> 32) + (hl & 0xFFFFFFFFu) + lh;
    tU64 hi = (hl >> 32) + (cross >> 32) + hh;
    tU64 lo = (cross << 32) | (ll & 0xFFFFFFFFu);
    return hi ^ lo;
}

static tU64 Avalanche64(tU64 h)
{
    h ^= h >> 33;
    h *= P64_2;
    h ^= h >> 29;
    h *= P64_3;
    return h ^ (h >> 32);
}

static tU64 Avalanche3(tU64 h)
{
    h ^= h >> 37;
    h *= PMX_1;
    return h ^ (h >> 32);
}

static tU64 Rrmxmx(tU64 h, tU64 len)
{
    h ^= Rotl64(h, 49) ^ Rotl64(h, 24);
    h *= PMX_2;
    h ^= (h >> 35) + len;
    h *= PMX_2;
    return h ^ (h >> 28);
}

static tU64 Mix16(const unsigned char* in, const unsigned char* sec)
{
    return MulFold(Read64(in) ^ Read64(sec), Read64(in + 8) ^ Read64(sec + 8));
}

/** One 64-byte stripe into the eight accumulators. */
static void Accumulate512(tU64 acc[8], const unsigned char* in, const unsigned char* sec)
{
    for (int i = 0; i < 8; i++) {
        tU64 v = Read64(in + 8 * i);
        tU64 k = v ^ Read64(sec + 8 * i);
        acc[i ^ 1] += v;
        acc[i] += (k & 0xFFFFFFFFu) * (k >> 32);
    }
}

static void Scramble(tU64 acc[8], const unsigned char* sec)
{
    for (int i = 0; i < 8; i++) {
        tU64 a = acc[i];
        a ^= a >> 47;
        a ^= Read64(sec + 8 * i);
        acc[i] = a * P32_1;
    }
}

static tU64 HashLong(const unsigned char* in, size_t len)
{
    enum { kStripe = 64, kSecretSize = sizeof kSecret, kStripesPerBlock = (kSecretSize - kStripe) / 8 };
    const size_t blockLen = (size_t)kStripe * kStripesPerBlock;
    tU64 acc[8] = {P32_3, P64_1, P64_2, P64_3, P64_4, P32_2, P64_5, P32_1};
    size_t blocks = (len - 1) / blockLen;
    for (size_t b = 0; b < blocks; b++) {
        for (int s = 0; s < kStripesPerBlock; s++)
            Accumulate512(acc, in + b * blockLen + (size_t)s * kStripe, kSecret + 8 * s);
        Scramble(acc, kSecret + kSecretSize - kStripe);
    }
    size_t stripes = ((len - 1) - blockLen * blocks) / kStripe;
    for (size_t s = 0; s < stripes; s++)
        Accumulate512(acc, in + blocks * blockLen + s * kStripe, kSecret + 8 * s);
    Accumulate512(acc, in + len - kStripe, kSecret + kSecretSize - kStripe - 7);
    tU64 r = (tU64)len * P64_1;
    for (int i = 0; i < 4; i++)
        r += MulFold(acc[2 * i] ^ Read64(kSecret + 11 + 16 * i), acc[2 * i + 1] ^ Read64(kSecret + 11 + 16 * i + 8));
    return Avalanche3(r);
}

unsigned long long GfxXxh3(const void* data, size_t len)
{
    const unsigned char* in = (const unsigned char*)data;
    const unsigned char* s = kSecret;

    if (len == 0)
        return Avalanche64(Read64(s + 56) ^ Read64(s + 64));
    if (len <= 3) {
        tU32 c = ((tU32)in[0] << 16) | ((tU32)in[len >> 1] << 24) | (tU32)in[len - 1] | ((tU32)len << 8);
        return Avalanche64((tU64)(c ^ (Read32(s) ^ Read32(s + 4))));
    }
    if (len <= 8) {
        tU64 v = (tU64)Read32(in + len - 4) + ((tU64)Read32(in) << 32);
        return Rrmxmx(v ^ (Read64(s + 8) ^ Read64(s + 16)), len);
    }
    if (len <= 16) {
        tU64 lo = Read64(in) ^ (Read64(s + 24) ^ Read64(s + 32));
        tU64 hi = Read64(in + len - 8) ^ (Read64(s + 40) ^ Read64(s + 48));
        return Avalanche3((tU64)len + Swap64(lo) + hi + MulFold(lo, hi));
    }
    if (len <= 128) {
        tU64 acc = (tU64)len * P64_1;
        if (len > 32) {
            if (len > 64) {
                if (len > 96) {
                    acc += Mix16(in + 48, s + 96);
                    acc += Mix16(in + len - 64, s + 112);
                }
                acc += Mix16(in + 32, s + 64);
                acc += Mix16(in + len - 48, s + 80);
            }
            acc += Mix16(in + 16, s + 32);
            acc += Mix16(in + len - 32, s + 48);
        }
        acc += Mix16(in, s);
        acc += Mix16(in + len - 16, s + 16);
        return Avalanche3(acc);
    }
    if (len <= 240) {
        tU64 acc = (tU64)len * P64_1;
        int rounds = (int)(len / 16);
        for (int i = 0; i < 8; i++)
            acc += Mix16(in + 16 * i, s + 16 * i);
        acc = Avalanche3(acc);
        for (int i = 8; i < rounds; i++)
            acc += Mix16(in + 16 * i, s + 16 * (i - 8) + 3);
        acc += Mix16(in + len - 16, s + 136 - 17);
        return Avalanche3(acc);
    }
    return HashLong(in, len);
}
