#ifndef DIRTYSOCK_ELFMODULE_H
#define DIRTYSOCK_ELFMODULE_H

// A linker for one ELF object file in memory (type REL, MIPS): it finds symbols and puts the addresses in. The game
// loads the DNAS library with it (dirtysock/dirtydnas).

#include "layout.h"

struct Elf32_Shdr;
struct Elf32_Sym;

#ifndef __cplusplus
typedef struct sElfModule sElfModule;
typedef struct sRelocCtx sRelocCtx;
#endif

// (names ours, from use)
struct sElfModule {
    char* image;                    // 0x00 the file
    int imageSize;                  // 0x04
    char* text;                     // 0x08 the section .text in it
    int textSize;                   // 0x0C
    struct Elf32_Sym* symtab;       // 0x10
    int numSyms;                    // 0x14
    int unk_18[2];
    char* strtab;                   // 0x20
    int unk_24[3];
};

CHECK_SIZE(sElfModule, 0x30);

// The imports: a symbol in the module's import section stands for the address in the same place of the game's table.
struct sRelocCtx {
    int size;
    int start;                      // the module's section
    int table;                      // the game's
};

#ifdef __cplusplus
extern "C" {
#endif
int elfModule_open(struct sElfModule* module, char* image, int imageSize);      // 0: not such a file
void elfModule_relocate(struct sElfModule* module, struct sRelocCtx* imports);
int elfModule_findSymbol(struct sElfModule* module, const char* name);          // its address, 0: not there
int elfModule_hasElfMagic(int* image);
struct Elf32_Shdr* elfModule_getSectionHeader(struct sElfModule* module, int section);
struct Elf32_Shdr* elfModule_findSection(struct sElfModule* module, const char* name);
unsigned int elfModule_getSectionBase(struct sElfModule* module, unsigned int section);
void elfModule_applyRelSection(struct sElfModule* module, const char* section, const char* relSection,
                               struct sRelocCtx* imports);
int elfModule_getSymbolAddress(struct sElfModule* module, int symbol, char* name);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_ELFMODULE_H
