#include "common.h"
#include "dirtysock/lobbymd5.h"
#include "dirtysock/lobbyutil.h"

// DirtySock's memory check: the server names ranges of memory and gets their digest back, to see whether the program
// was changed. These functions were matched in peak3project's fork (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("dirtysock/memcheck", LobbyUtil_parseHex);
#ifdef SKIP_ASM
#define IS_HEX_DIGIT(c) \
    ((unsigned char)((c) - '0') < 10 || (unsigned char)((c) - 'a') < 6 || (unsigned char)((c) - 'A') < 6)

// Returns what follows the number.
char* LobbyUtil_parseHex(char* text, unsigned int* value) {
    int number = 0;
    int digit;

    for (;; text++) {
        if (IS_HEX_DIGIT(*(unsigned char*)text)) {
            digit = *text;
            if (digit >= ':') {
                digit = (char)(digit + 9);
            }
            number = (number << 4) | (digit & 0xF);
            continue;
        }
        break;
    }
    *value = number;
    return text;
}
#endif

//100%
INCLUDE_ASM("dirtysock/memcheck", LobbyUtil_parseHexRange);
#ifdef SKIP_ASM
// Reads "low:high," and returns what follows; 0 when it isn't one.
char* LobbyUtil_parseHexRange(char* text, unsigned int* low, unsigned int* high) {
    text = LobbyUtil_parseHex(text, low);
    if (*text++ != ':') return 0;
    text = LobbyUtil_parseHex(text, high);
    if (*text == ',') text++;
    return text;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/memcheck", LobbyUtil_hashMemoryRanges);
#ifdef SKIP_ASM
// The server names the ranges ("low:high," in hex) and compares the digest: a check against changed code.
void LobbyUtil_hashMemoryRanges(char* ranges, int len, char* digest, int digestSize) {
    Md5Ctx md5;
    unsigned int low, high;
    char* text;

    LobbyMd5_init(&md5);
    text = ranges;
    LobbyMd5_update(&md5, text, len);
    if (text) {
        do {
            ranges = LobbyUtil_parseHexRange(ranges, &low, &high);
            if (!low || !high) {
                break;
            }
            if (low >= LobbyUtil_hashRangeLow && high < LobbyUtil_hashRangeHigh && low < high) {
                LobbyMd5_update(&md5, (void*)low, high - low);
            }
        } while (ranges);
    }
    LobbyMd5_update(&md5, text, len);
    LobbyMd5_final(&md5, (unsigned char*)digest, digestSize);
}
#endif
