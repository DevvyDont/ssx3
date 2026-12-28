#include "common.h"
#include "dirtysock/dirtydnas.h"
#include "dirtysock/elfmodule.h"
#include "sce/eekernel.h"

// DirtySock's side of DNAS (dirtysock/dirtydnas.h). These functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

#define DNAS_VERSION 0x01020000     // 1.2, it seems

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_loadModule);
#ifdef SKIP_ASM
int DirtyDnas_loadModule(char* image, int imageSize) {
    sElfModule module;
    sRelocCtx imports;
    int table;
    int* entry;

    if (elfModule_open(&module, image, imageSize) == 0) {
        return -1;
    }
    table = elfModule_findSymbol(&module, "_reloctable");
    if (table == 0) {
        return -2;
    }
    imports.size = (char*)DirtyDnas_importTableEnd - (char*)DirtyDnas_importTable;
    imports.start = table;
    imports.table = (int)DirtyDnas_importTable;
    elfModule_relocate(&module, &imports);
    entry = (int*)DirtyDnas_relInitEntry;
    *entry = elfModule_findSymbol(&module, "DirtyDnasRelInit");
    if (*entry == 0) {
        return -3;
    }
    entry = (int*)DirtyDnas_relUpdtEntry;
    *entry = elfModule_findSymbol(&module, "DirtyDnasRelUpdt");
    if (*entry == 0) {
        return -4;
    }
    entry = (int*)DirtyDnas_relExitEntry;
    *entry = elfModule_findSymbol(&module, "DirtyDnasRelExit");
    if (*entry == 0) {
        return -5;
    }
    FlushCache(0);
    FlushCache(2);
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_init);
#ifdef SKIP_ASM
void DirtyDnas_init(void* params) {
    DirtyDnas_relInitEntry[0](params, DNAS_VERSION);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_update);
#ifdef SKIP_ASM
int DirtyDnas_update(int cancel) {
    return DirtyDnas_relUpdtEntry[0](cancel);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_exit);
#ifdef SKIP_ASM
int DirtyDnas_exit(void* info) {
    return DirtyDnas_relExitEntry[0](info);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_run);
#ifdef SKIP_ASM
// The whole check in one call; poll returns 0 to cancel it.
void DirtyDnas_run(void* params, void* info, int (*poll)(void* context), void* context) {
    int none;

    DirtyDnas_relInitEntry[0](params, DNAS_VERSION);
    none = 0;
    while (DirtyDnas_relUpdtEntry[0](poll(context) == none) == 1) {
    }
    DirtyDnas_relExitEntry[0](info);
}
#endif
