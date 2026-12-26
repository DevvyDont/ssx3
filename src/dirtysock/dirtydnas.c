#include "common.h"
#include "dirtysock/dirtydnas.h"
#include "sce/eekernel.h"

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_loadModule);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int DirtyDnas_relInitEntry_i[] __asm__("DirtyDnas_relInitEntry");
extern int DirtyDnas_relUpdtEntry_i[] __asm__("DirtyDnas_relUpdtEntry");
extern int DirtyDnas_relExitEntry_i[] __asm__("DirtyDnas_relExitEntry");
extern char DirtyDnas_importTable[];
extern char DirtyDnas_importTableEnd[];
struct sSym;
/* A loaded ELF relocatable module (name ours): elfModule_open fills it from the image; the section, symbol and
 * relocation routines below read it. 0x30 bytes ([U] DirtyDnas_loadModule keeps one on its stack). */
struct sElfModule {
    char* image;                /* 0x00 the ELF image */
    int imageSize;              /* 0x04 */
    char* text;                 /* 0x08 the .text section in the image */
    int textSize;               /* 0x0C */
    struct sSym* symtab;        /* 0x10 the .symtab section in the image */
    int numSyms;                /* 0x14 */
    int pad18[2];
    char* strtab;               /* 0x20 the .strtab section in the image */
    int pad24[3];
};
/* The relocation context (name ours; [U] DirtyDnas_loadModule builds it, elfModule_applyRelSection reads it): a reference into the
 * module's [start, start + size) is redirected to the word at the same offset of table. The addresses are kept as
 * integers, like the symbol addresses elfModule_findSymbol returns. */
struct sRelocCtx {
    int size;                   /* 0x0 the table's size */
    int start;                  /* 0x4 the address of the module's "reloctable" symbol */
    int table;                  /* 0x8 the address of the game's import table (DirtyDnas_importTable) */
};
/**
 * Loads the DNAS module (an ELF relocatable image read from disc) so its entry points can be called.
 *
 * Checks the image (elfModule_open, -1), finds its "reloctable" symbol (-2), and relocates .text, .data and .rodata with
 * the context {size of the import table DirtyDnas_importTable, that symbol, DirtyDnas_importTable}, so the module's references into its
 * own reloctable resolve to the game's functions. Then looks up DirtyDnasRelInit / Updt / Exit into DirtyDnas_relInitEntry /
 * DirtyDnas_relUpdtEntry / DirtyDnas_relExitEntry (-3 .. -5) and flushes the data and instruction caches. The DNAS manager (DNASMan::updateLoadProgram)
 * calls it with the file it loaded.
 *
 * @param image  the image
 * @param imageSize  its size
 * @return 0, or -1 .. -5
 */
int DirtyDnas_loadModule(char* image, int imageSize) {
    struct sElfModule obj;
    struct sRelocCtx hdr;
    int relocTable;
    int* entrySlot;
    if (elfModule_open(&obj, image, imageSize) == 0) {
        return -1;
    }
    relocTable = elfModule_findSymbol(&obj, "_reloctable");
    if (relocTable == 0) {
        return -2;
    }
    hdr.size = DirtyDnas_importTableEnd - DirtyDnas_importTable;
    hdr.start = relocTable;
    // PORT: the context keeps the table's address as an integer: char* arithmetic on it in elfModule_applyRelSection changes
    // that function's register allocation
    hdr.table = (int)DirtyDnas_importTable;
    elfModule_relocate(&obj, &hdr);
    entrySlot = DirtyDnas_relInitEntry_i;
    *entrySlot = elfModule_findSymbol(&obj, "DirtyDnasRelInit");
    if (*entrySlot == 0) {
        return -3;
    }
    entrySlot = DirtyDnas_relUpdtEntry_i;
    *entrySlot = elfModule_findSymbol(&obj, "DirtyDnasRelUpdt");
    if (*entrySlot == 0) {
        return -4;
    }
    entrySlot = DirtyDnas_relExitEntry_i;
    *entrySlot = elfModule_findSymbol(&obj, "DirtyDnasRelExit");
    if (*entrySlot == 0) {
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
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Calls the DNAS module's DirtyDnasRelInit with @p initParams and 0x1020000.
 *
 * @param initParams  the DNAS parameters (DNASMan::startCheck passes its block at +0x24)
 */
void DirtyDnas_init(int initParams) {
    DirtyDnas_relInitEntry[0](initParams, 0x1020000);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int (*DirtyDnas_relUpdtEntry[])(void);
/**
 * Calls the DNAS module's DirtyDnasRelUpdt (the caller's argument passes through) and returns its result.
 *
 * @return the module's result (DNASMan::updateResult goes on to Exit once it is 0)
 */
int DirtyDnas_update(void) {
    return DirtyDnas_relUpdtEntry[0]();
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_exit);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int (*DirtyDnas_relExitEntry[])(void);
/**
 * Calls the DNAS module's DirtyDnasRelExit (the caller's argument, an info buffer, passes through) and returns its
 * result.
 *
 * @return the module's result
 */
int DirtyDnas_exit(void) {
    return DirtyDnas_relExitEntry[0]();
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtydnas", DirtyDnas_run);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int (*DirtyDnas_relUpdtEntry_a[])(int) __asm__("DirtyDnas_relUpdtEntry");
extern int (*DirtyDnas_relExitEntry_a[])(int) __asm__("DirtyDnas_relExitEntry");
/**
 * Runs the DNAS module to completion: Init with @p initParams and 0x1020000, Updt repeatedly with (@p fn(@p fnArg) == 0) until it
 * returns something other than 1, then Exit with @p exitArg. Nothing in retail calls it.
 *
 * @param initParams  the DNAS parameters
 * @param exitArg  argument for Exit
 * @param fn  callback polled before each update
 * @param fnArg  its argument
 */
void DirtyDnas_run(int initParams, int exitArg, int (*fn)(int), int fnArg) {
    int none;
    DirtyDnas_relInitEntry[0](initParams, 0x1020000);
    none = 0;
    do {
    } while (DirtyDnas_relUpdtEntry_a[0](fn(fnArg) == none) == 1);
    DirtyDnas_relExitEntry_a[0](exitArg);
}
#endif
