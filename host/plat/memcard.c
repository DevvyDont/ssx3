// Host platform layer: plat/save, the PS2 memory card library (libmc) (notes/port/PLATFORM.md).
// TODO(plat/save): cPCMemCard at cMemCard_CreateInstance (a save directory per slot); until then libmc itself is
// served here: port 0 holds an empty, formatted 8 MB card that keeps nothing, port 1 is empty (boot scaffolding,
// BOOT.md crash 28). An empty card is what lets the FE's boot check go on by itself: the autoload finds no save
// (callbackFileNotFound), where "no card" would wait for a button on the "no memory card" popup.
//
// libmc's calls are asynchronous: each records one pending command and sceMcSync reports it (1 finished, -1 no
// command). Here every command finishes at once. Results follow the SDK's: getinfo 0 (same card) / -1 (a new
// formatted card) / -10 and below (no card); getdir the number of entries. The card commands the boot has not
// reached (open, read, write, mkdir, ...) stay host/stubs (they abort, naming the call).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "hostlog.h"

enum {
    kMcFuncGetInfo = 1,         // sceMcGetInfo's RPC / sync command number (src/seg/seg_2FE810.c)
    kMcFuncGetDir = 13,         // sceMcGetDir's
    kMcTypePs2 = 2,             // sceMcTypePS2
    kMcFreeClusters = 8000,     // a freshly formatted 8 MB card's free 1 KB clusters
    kMcResChangedCard = -1,     // sceMcResChangedCard: a formatted card that was not there before
    kMcResNoCard = -10,         // the "no card" range starts here (cPS2MemCard_isResultInErrorRange: -9999..-10)
    kMcResInvalidPath = -210    // sceMcGetDir's result for an empty pattern
};

static int sPendingCmd;         // 0: no command since the last sync
static int sPendingResult;
static int sCardSeen[2];        // a getinfo has reported the card in this port

/** sceMcInit: starts the memory card library. */
int sceMcInit(void)
{
    HostLog("mc", "sceMcInit: port 0 an empty formatted card (nothing persists), port 1 empty");
    return 0;
}

static int Issue(int cmd, int result)
{
    sPendingCmd = cmd;
    sPendingResult = result;
    return 0;
}

/** sceMcGetInfo: the card type, free clusters and format of a port's card. */
int sceMcGetInfo(int port, int slot, int* type, int* freeClusters, int* format)
{
    int present = port == 0 && slot == 0;
    int result = kMcResNoCard;

    if (present) {
        result = sCardSeen[0] ? 0 : kMcResChangedCard;
        sCardSeen[0] = 1;
    }
    if (type)
        *type = present ? kMcTypePs2 : 0;
    if (freeClusters)
        *freeClusters = present ? kMcFreeClusters : 0;
    if (format)
        *format = present;
    return Issue(kMcFuncGetInfo, result);
}

/** sceMcGetDir: lists the entries matching a pattern; the card is empty, so none. */
int sceMcGetDir(int port, int slot, const char* pattern, int mode, int maxEntries, void* table)
{
    (void)mode, (void)maxEntries, (void)table;
    if (pattern == 0 || pattern[0] == 0)
        return kMcResInvalidPath;
    return Issue(kMcFuncGetDir, port == 0 && slot == 0 ? 0 : kMcResNoCard);
}

/** sceMcSync: reports the pending command (every command here has already finished). */
int sceMcSync(int mode, int* cmd, int* result)
{
    (void)mode;
    if (sPendingCmd == 0)
        return -1;
    if (cmd)
        *cmd = sPendingCmd;
    if (result)
        *result = sPendingResult;
    sPendingCmd = 0;
    return 1;
}
