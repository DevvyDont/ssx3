#ifndef DIRTYSOCK_LOBBYUTIL_H
#define DIRTYSOCK_LOBBYUTIL_H

// Helpers of DirtySock's lobby and buddy clients (dirtysock/lobbyutil, memcheck and buddyapi).

#ifndef __cplusplus
typedef struct LobbyCodeNameT LobbyCodeNameT;
#endif

// A product's name in one language (names ours). Retail's table is empty.
struct LobbyCodeNameT {
    int iKey;                       // the product's four letters; 0 ends the table
    short iLanguage;                // two letters
    char* pName;
};

typedef int (*LobbySortT)(void* context, const void* lhs, const void* rhs);     // above 0: lhs goes behind rhs

#ifdef __cplusplus
extern "C" {
#endif
extern struct LobbyCodeNameT LobbyUtil_codeNameTable[];
extern int LobbyUtil_timeZoneOffset;                // seconds; -1 until it is known
extern unsigned int LobbyUtil_hashRangeLow;         // the memory the server may ask about
extern unsigned int LobbyUtil_hashRangeHigh;

unsigned int LobbyUtil_getCurrentTime(void);
int LobbyUtil_getTimeZoneOffset(void);
// Sorts n items of size bytes; equal ones keep their order.
void LobbyUtil_mergeSort(void* context, void* items, int n, int size, LobbySortT compare);
char* LobbyUtil_parseHex(char* text, unsigned int* value);
char* LobbyUtil_parseHexRange(char* text, unsigned int* low, unsigned int* high);
void LobbyUtil_hashMemoryRanges(char* ranges, int len, char* digest, int digestSize);
short LobbyUtil_findCodeName(void* self, int key, short* languages, int numLanguages, char* name, int size);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_LOBBYUTIL_H
