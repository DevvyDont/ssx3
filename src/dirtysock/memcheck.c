#include "common.h"
#include "ealib/lobbyapi.h"

//100%
INCLUDE_ASM("dirtysock/memcheck", LobbyUtil_parseHex);
#ifdef SKIP_ASM
/**
 * Parses a hexadecimal number (digits 0-9, a-f, A-F) from text.
 *
 * Stops at the first other character; no prefix or sign is accepted.
 *
 * @param cursor  the text
 * @param out  receives the value
 * @return the position after the digits
 */
// From peak3project's fork (github.com/peak3project/ssx3).
char* LobbyUtil_parseHex(char* cursor, int* out) {
    int value = 0;
    int digit;
    for (;; cursor++) {
        if ((unsigned char)(*(unsigned char*)cursor - '0') < 10 || (unsigned char)(*(unsigned char*)cursor - 'a') < 6 || (unsigned char)(*(unsigned char*)cursor - 'A') < 6) {
            digit = *cursor;
            if (digit >= ':') {
                digit = (char)(digit + 9);
            }
            value = (value << 4) | (digit & 0xF);
            continue;
        }
        break;
    }
    *out = value;
    return cursor;
}
#endif

//100%
INCLUDE_ASM("dirtysock/memcheck", LobbyUtil_parseHexRange);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
char* LobbyUtil_parseHexRange_p(char* s, int* lo, int* hi) __asm__("LobbyUtil_parseHexRange");
/**
 * Parses one "lo:hi" hexadecimal range from a list, skipping a following comma.
 *
 * @param rangeText  the text
 * @param lo  receives the start
 * @param hi  receives the end
 * @return the position after the range, or 0 when the ':' is missing
 */
char* LobbyUtil_parseHexRange_p(char* rangeText, int* lo, int* hi) {
    rangeText = LobbyUtil_parseHex(rangeText, lo);
    if (*rangeText++ != ':') return 0;
    rangeText = LobbyUtil_parseHex(rangeText, hi);
    if (*rangeText == ',') rangeText++;
    return rangeText;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/memcheck", LobbyUtil_hashMemoryRanges);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned int LobbyUtil_parseHexRange(unsigned int, unsigned int*, unsigned int*);
extern void LobbyMd5_update(void*, unsigned int, int);
extern void LobbyMd5_final(void*, int, int);
/**
 * Computes an MD5 digest over a range list and the memory ranges it names (a memory check).
 *
 * Starts an MD5 context (LobbyMd5_init, the 0x67452301... constants), adds the range-list text (LobbyMd5_update), then
 * parses its "lo:hi," entries (LobbyUtil_parseHexRange) until one is empty and adds every range with lo < hi inside [LobbyUtil_hashRangeLow,
 * LobbyUtil_hashRangeHigh) (0x00100000 to 0x02000000); then adds the text again and finishes into @p digestOut (LobbyMd5_final).
 * onauthentication__8LobbyManP12LobbyApiMsgT calls it.
 *
 * @param rangeSpec  the range-list text
 * @param specLen  its length
 * @param digestOut  the digest output
 * @param digestLen  the digest output size
 */
void LobbyUtil_hashMemoryRanges(unsigned int rangeSpec, int specLen, int digestOut, int digestLen) {
    char buf[96];
    unsigned int lo, hi;
    unsigned int orig;
    LobbyMd5_init(buf);
    orig = rangeSpec;
    LobbyMd5_update(buf, orig, specLen);
    if (orig) {
        do {
            rangeSpec = LobbyUtil_parseHexRange(rangeSpec, &lo, &hi);
            if (!lo || !hi) {
                break;
            }
            if (lo >= LobbyUtil_hashRangeLow && hi < LobbyUtil_hashRangeHigh && lo < hi) {
                LobbyMd5_update(buf, lo, hi - lo);
            }
        } while (rangeSpec);
    }
    LobbyMd5_update(buf, orig, specLen);
    LobbyMd5_final(buf, digestOut, digestLen);
}
#endif
