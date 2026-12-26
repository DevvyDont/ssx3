#include "common.h"
#include "seg/buddyapi.h"
#include "ealib/lobbyapi.h"
#include "libc.h"
#include "dirtysock/dirtydnas.h"

//100%
INCLUDE_ASM("dirtysock/lobbymd5", LobbyMd5_transform);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

#define MD5_F(x, y, z) ((z) ^ (((y) ^ (z)) & (x)))
#define MD5_G(x, y, z) ((y) ^ (((x) ^ (y)) & (z)))
#define MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z) ((y) ^ ((x) | ~(z)))
#define MD5_STEP(f, a, b, c, d, x, s, ac)     { (a) += f((b), (c), (d)) + (x) + (unsigned int)(ac);       (a) = ((a) << (s)) | ((a) >> (32 - (s)));       (a) += (b); }
struct Md5Ctx { unsigned int count; unsigned int state[4]; unsigned char buf[64]; };
/**
 * Runs the MD5 compression function on the 64-byte block buffered in an MD5 context.
 *
 * Loads the block (+0x14) as sixteen little-endian words, runs the four MD5 rounds of sixteen steps with the standard
 * constants and shifts, and adds the result into the state words (+0x4..+0x10). LobbyMd5_update calls it each time the
 * buffer fills.
 *
 * @param ctx  the MD5 context: byte count, four state words, 64-byte block
 */
void LobbyMd5_transform(struct Md5Ctx* ctx) {
    struct Md5Ctx* st = ctx;
    unsigned int x[16];
    unsigned int a, b, c, d;
    unsigned char* srcByte;
    unsigned int* dstWord;
    dstWord = x + 16;
    a = 16;
    srcByte = st->buf + 64;
    do {
        dstWord--;
        b = *--srcByte;
        a--;
        b = (b << 8) + *--srcByte;
        b = (b << 8) + *--srcByte;
        b = (b << 8) + *--srcByte;
        *dstWord = b;
    } while (a);
    a = st->state[0];
    b = st->state[1];
    c = st->state[2];
    d = st->state[3];
    MD5_STEP(MD5_F, a, b, c, d, x[0], 7, 0xD76AA478U);
    MD5_STEP(MD5_F, d, a, b, c, x[1], 12, 0xE8C7B756U);
    MD5_STEP(MD5_F, c, d, a, b, x[2], 17, 0x242070DBU);
    MD5_STEP(MD5_F, b, c, d, a, x[3], 22, 0xC1BDCEEEU);
    MD5_STEP(MD5_F, a, b, c, d, x[4], 7, 0xF57C0FAFU);
    MD5_STEP(MD5_F, d, a, b, c, x[5], 12, 0x4787C62AU);
    MD5_STEP(MD5_F, c, d, a, b, x[6], 17, 0xA8304613U);
    MD5_STEP(MD5_F, b, c, d, a, x[7], 22, 0xFD469501U);
    MD5_STEP(MD5_F, a, b, c, d, x[8], 7, 0x698098D8U);
    MD5_STEP(MD5_F, d, a, b, c, x[9], 12, 0x8B44F7AFU);
    MD5_STEP(MD5_F, c, d, a, b, x[10], 17, 0xFFFF5BB1U);
    MD5_STEP(MD5_F, b, c, d, a, x[11], 22, 0x895CD7BEU);
    MD5_STEP(MD5_F, a, b, c, d, x[12], 7, 0x6B901122U);
    MD5_STEP(MD5_F, d, a, b, c, x[13], 12, 0xFD987193U);
    MD5_STEP(MD5_F, c, d, a, b, x[14], 17, 0xA679438EU);
    MD5_STEP(MD5_F, b, c, d, a, x[15], 22, 0x49B40821U);
    MD5_STEP(MD5_G, a, b, c, d, x[1], 5, 0xF61E2562U);
    MD5_STEP(MD5_G, d, a, b, c, x[6], 9, 0xC040B340U);
    MD5_STEP(MD5_G, c, d, a, b, x[11], 14, 0x265E5A51U);
    MD5_STEP(MD5_G, b, c, d, a, x[0], 20, 0xE9B6C7AAU);
    MD5_STEP(MD5_G, a, b, c, d, x[5], 5, 0xD62F105DU);
    MD5_STEP(MD5_G, d, a, b, c, x[10], 9, 0x02441453U);
    MD5_STEP(MD5_G, c, d, a, b, x[15], 14, 0xD8A1E681U);
    MD5_STEP(MD5_G, b, c, d, a, x[4], 20, 0xE7D3FBC8U);
    MD5_STEP(MD5_G, a, b, c, d, x[9], 5, 0x21E1CDE6U);
    MD5_STEP(MD5_G, d, a, b, c, x[14], 9, 0xC33707D6U);
    MD5_STEP(MD5_G, c, d, a, b, x[3], 14, 0xF4D50D87U);
    MD5_STEP(MD5_G, b, c, d, a, x[8], 20, 0x455A14EDU);
    MD5_STEP(MD5_G, a, b, c, d, x[13], 5, 0xA9E3E905U);
    MD5_STEP(MD5_G, d, a, b, c, x[2], 9, 0xFCEFA3F8U);
    MD5_STEP(MD5_G, c, d, a, b, x[7], 14, 0x676F02D9U);
    MD5_STEP(MD5_G, b, c, d, a, x[12], 20, 0x8D2A4C8AU);
    MD5_STEP(MD5_H, a, b, c, d, x[5], 4, 0xFFFA3942U);
    MD5_STEP(MD5_H, d, a, b, c, x[8], 11, 0x8771F681U);
    MD5_STEP(MD5_H, c, d, a, b, x[11], 16, 0x6D9D6122U);
    MD5_STEP(MD5_H, b, c, d, a, x[14], 23, 0xFDE5380CU);
    MD5_STEP(MD5_H, a, b, c, d, x[1], 4, 0xA4BEEA44U);
    MD5_STEP(MD5_H, d, a, b, c, x[4], 11, 0x4BDECFA9U);
    MD5_STEP(MD5_H, c, d, a, b, x[7], 16, 0xF6BB4B60U);
    MD5_STEP(MD5_H, b, c, d, a, x[10], 23, 0xBEBFBC70U);
    MD5_STEP(MD5_H, a, b, c, d, x[13], 4, 0x289B7EC6U);
    MD5_STEP(MD5_H, d, a, b, c, x[0], 11, 0xEAA127FAU);
    MD5_STEP(MD5_H, c, d, a, b, x[3], 16, 0xD4EF3085U);
    MD5_STEP(MD5_H, b, c, d, a, x[6], 23, 0x04881D05U);
    MD5_STEP(MD5_H, a, b, c, d, x[9], 4, 0xD9D4D039U);
    MD5_STEP(MD5_H, d, a, b, c, x[12], 11, 0xE6DB99E5U);
    MD5_STEP(MD5_H, c, d, a, b, x[15], 16, 0x1FA27CF8U);
    MD5_STEP(MD5_H, b, c, d, a, x[2], 23, 0xC4AC5665U);
    MD5_STEP(MD5_I, a, b, c, d, x[0], 6, 0xF4292244U);
    MD5_STEP(MD5_I, d, a, b, c, x[7], 10, 0x432AFF97U);
    MD5_STEP(MD5_I, c, d, a, b, x[14], 15, 0xAB9423A7U);
    MD5_STEP(MD5_I, b, c, d, a, x[5], 21, 0xFC93A039U);
    MD5_STEP(MD5_I, a, b, c, d, x[12], 6, 0x655B59C3U);
    MD5_STEP(MD5_I, d, a, b, c, x[3], 10, 0x8F0CCC92U);
    MD5_STEP(MD5_I, c, d, a, b, x[10], 15, 0xFFEFF47DU);
    MD5_STEP(MD5_I, b, c, d, a, x[1], 21, 0x85845DD1U);
    MD5_STEP(MD5_I, a, b, c, d, x[8], 6, 0x6FA87E4FU);
    MD5_STEP(MD5_I, d, a, b, c, x[15], 10, 0xFE2CE6E0U);
    MD5_STEP(MD5_I, c, d, a, b, x[6], 15, 0xA3014314U);
    MD5_STEP(MD5_I, b, c, d, a, x[13], 21, 0x4E0811A1U);
    MD5_STEP(MD5_I, a, b, c, d, x[4], 6, 0xF7537E82U);
    MD5_STEP(MD5_I, d, a, b, c, x[11], 10, 0xBD3AF235U);
    MD5_STEP(MD5_I, c, d, a, b, x[2], 15, 0x2AD7D2BBU);
    MD5_STEP(MD5_I, b, c, d, a, x[9], 21, 0xEB86D391U);
    st->state[0] += a;
    st->state[1] += b;
    st->state[2] += c;
    st->state[3] += d;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbymd5", LobbyMd5_init);
#ifdef SKIP_ASM
/**
 * Initialises an MD5 context: byte count 0 and the standard state words 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476.
 *
 * @param md5Ctx  the context
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void LobbyMd5_init(unsigned int* md5Ctx) {
    md5Ctx[0] = 0;
    md5Ctx[1] = 0x67452301;
    md5Ctx[2] = 0xEFCDAB89;
    md5Ctx[3] = 0x98BADCFE;
    md5Ctx[4] = 0x10325476;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbymd5", LobbyMd5_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).





/**
 * Feeds bytes into an MD5 context.
 *
 * A negative @p len means @p data is NUL-terminated (its length is counted). Bytes are appended to the block buffer one
 * at a time, counting them in +0x0, and LobbyMd5_transform hashes each full 64-byte block.
 *
 * @param ctx  the MD5 context
 * @param data  bytes to hash
 * @param len  byte count, or negative for a C string
 */
void LobbyMd5_update(struct Md5Ctx* ctx, unsigned char* data, int len) {
    unsigned int idx;
    unsigned char* cursor;
    cursor = data;
    if (len < 0) {
        len = 0;
        while (data[len]) {
            len++;
        }
    }
    idx = ctx->count & 0x3F;
    while (len > 0) {
        ctx->buf[idx] = *cursor++;
        ctx->count++;
        idx++;
        if (idx == 0x40) {
            LobbyMd5_transform(ctx);
            idx = 0;
        }
        len--;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbymd5", LobbyMd5_final);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef struct { unsigned count; unsigned st[4]; unsigned char buf[64]; } sMd5;
/**
 * Finishes an MD5 hash and writes the digest as 16 raw bytes or as 32 lower-case hex characters.
 *
 * Pads the buffered block with 0x80 and zeros up to byte 56 (hashing a full block with LobbyMd5_transform on the way),
 * stores the message length in bits (byte count << 3) little-endian in bytes 56..63 and hashes the last block. Then
 * walks the 16 digest bytes of the state words: @p n == 16 writes them raw; @p n > 32 writes two hex digits each
 * (digits from LobbyMd5_hexDigits) and a NUL. Likely bug: for any other positive @p n the zero-fill loop never decrements
 * @p n, so it writes zeros forever.
 *
 * @param ctx  the MD5 context
 * @param out  digest output
 * @param n  output size: 16 for raw bytes, more than 32 for hex text
 */
void LobbyMd5_final(sMd5 *ctx, unsigned char *out, int n) {
    unsigned char fillByte = 0x80;
    unsigned w = 0;
    int i;
    i = ctx->count & 0x3F;
    do {
        ctx->buf[i] = fillByte;
        i++;
        fillByte = 0;
        if (i == 0x40) {
            LobbyMd5_transform(ctx);
            i = 0;
        }
    } while (i != 0x38);
    ctx->buf[61] = 0;
    ctx->buf[0x38] = (unsigned char)ctx->count << 3;
    ctx->buf[0x3E] = 0;
    ctx->buf[0x3F] = 0;
    ctx->buf[57] = ctx->count >> 5;
    ctx->buf[58] = ctx->count >> 13;
    ctx->buf[59] = ctx->count >> 21;
    ctx->buf[0x3C] = ctx->count >> 29;
    LobbyMd5_transform(ctx);
    for (i = 0; i < 16; i++) {
        if ((i & 3) == 0) w = ctx->st[i >> 2];
        if (n == 16) {
            *out = w;
            out++;
        } else if (n > 32) {
            *out = LobbyMd5_hexDigits[(w >> 4) & 0xF];
            out++;
            *out = LobbyMd5_hexDigits[w & 0xF];
            out++;
        }
        w >>= 8;
    }
    if (n > 32) {
        *out = 0;
    } else if (n != 16) {
        while (n > 0) {
            *out = 0;
            out++;
        }
    }
}
#endif
