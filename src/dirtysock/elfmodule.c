#include "common.h"
#include "dirtysock/elfmodule.h"
#include "libc.h"

// The linker for the DNAS library (dirtysock/elfmodule.h). These functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

// The object file's own structures, with the names of the ELF specification.
typedef struct Elf32_Ehdr {
    unsigned char e_ident[16];
    unsigned short e_type;
    unsigned short e_machine;
    int e_version;
    int e_entry;
    int e_phoff;
    int e_shoff;
    int e_flags;
    unsigned short e_ehsize;
    unsigned short e_phentsize;
    unsigned short e_phnum;
    unsigned short e_shentsize;
    unsigned short e_shnum;
    unsigned short e_shstrndx;
} Elf32_Ehdr;

typedef struct Elf32_Shdr {
    int sh_name;
    int sh_type;
    int sh_flags;
    int sh_addr;
    int sh_offset;
    unsigned int sh_size;
    int sh_link;
    int sh_info;
    int sh_addralign;
    int sh_entsize;
} Elf32_Shdr;

typedef struct Elf32_Sym {
    int st_name;
    int st_value;
    int st_size;
    unsigned char st_info;
    unsigned char st_other;
    unsigned short st_shndx;
} Elf32_Sym;

typedef struct Elf32_Rel {
    unsigned int r_offset;
    unsigned int r_info;
} Elf32_Rel;

#define ELF_MAGIC 0x464C457F            // "\x7FELF"
#define ELF_TYPE_MIPS_REL 0x80001       // e_type ET_REL and e_machine EM_MIPS

#define SHN_LORESERVE 0xFF00
#define SHN_ABS 0xFFF1

#define ELF32_R_SYM(info) ((info) >> 8)
#define ELF32_R_TYPE(info) ((info) & 0xFF)

enum { R_MIPS_32 = 2, R_MIPS_26 = 4, R_MIPS_HI16 = 5, R_MIPS_LO16 = 6 };

#define MAX_HI16 31

//100%
INCLUDE_ASM("dirtysock/elfmodule", elfModule_hasElfMagic);
#ifdef SKIP_ASM
int elfModule_hasElfMagic(int* image) {
    return *image == ELF_MAGIC;
}
#endif

//100%
INCLUDE_ASM("dirtysock/elfmodule", elfModule_getSectionHeader);
#ifdef SKIP_ASM
Elf32_Shdr* elfModule_getSectionHeader(sElfModule* module, int section) {
    char* image = module->image;
    Elf32_Ehdr* header = (Elf32_Ehdr*)image;

    return (Elf32_Shdr*)(image + header->e_shoff + section * sizeof(Elf32_Shdr));
}
#endif

//100%
INCLUDE_ASM("dirtysock/elfmodule", elfModule_findSection);
#ifdef SKIP_ASM
Elf32_Shdr* elfModule_findSection(sElfModule* module, const char* name) {
    Elf32_Ehdr* header = (Elf32_Ehdr*)module->image;
    Elf32_Shdr* section = (Elf32_Shdr*)((char*)header + header->e_shoff);
    int names = section[header->e_shstrndx].sh_offset;
    unsigned int i = 0;

    while (i < header->e_shnum) {
        if (strcmp((char*)header + (names + section->sh_name), name) == 0) {
            return section;
        }
        i++;
        section++;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/elfmodule", elfModule_getSectionBase);
#ifdef SKIP_ASM
// Where the section starts in the image; the symbols' values count from there.
unsigned int elfModule_getSectionBase(sElfModule* module, unsigned int section) {
    unsigned int base;

    if (section < SHN_LORESERVE) {
        base = elfModule_getSectionHeader(module, section)->sh_offset;
    } else {
        base = section == SHN_ABS ? 0xFFF00000 : 0;
    }
    return base;
}
#endif

//100%
INCLUDE_ASM("dirtysock/elfmodule", elfModule_applyRelSection);
#ifdef SKIP_ASM
// Puts the addresses into one section. An address comes in two halves when code loads it: the high ones wait for the
// next low one, whose sign they need. (Only the first one's own offset counts; EA's compiler never made another.)
void elfModule_applyRelSection(sElfModule* module, const char* section, const char* relSection, sRelocCtx* imports) {
    char name[0x100];
    struct {
        unsigned int word;
        unsigned int value;
    } high[MAX_HI16];
    Elf32_Shdr* target;
    Elf32_Shdr* rels;

    target = elfModule_findSection(module, section);
    rels = elfModule_findSection(module, relSection);
    if (target != 0 && rels != 0) {
        unsigned int numHigh = 0;
        unsigned int n = rels->sh_size / sizeof(Elf32_Rel);
        Elf32_Rel* rel = (Elf32_Rel*)(module->image + rels->sh_offset);
        unsigned int* data = (unsigned int*)(module->image + target->sh_offset);
        unsigned int i;

        for (i = 0; i < n; i++, rel++) {
            unsigned int word = rel->r_offset / sizeof(int);
            unsigned int type = ELF32_R_TYPE(rel->r_info);
            unsigned int value = data[word];
            unsigned int address = elfModule_getSymbolAddress(module, ELF32_R_SYM(rel->r_info), name);

            if (address >= (unsigned int)imports->start && address < (unsigned int)imports->start + imports->size) {
                address = *(unsigned int*)(address - imports->start + imports->table);
            }
            switch (type) {
            case R_MIPS_32:
                value += address;
                data[word] = value;
                break;
            case R_MIPS_26:
                value += address >> 2;
                data[word] = value;
                break;
            case R_MIPS_HI16:
                if (numHigh < MAX_HI16) {
                    high[numHigh].word = word;
                    high[numHigh].value = value;
                    numHigh++;
                }
                break;
            case R_MIPS_LO16: {
                unsigned int j;
                unsigned int carry;

                address += ((high[0].value & 0xFFFF) << 16) + (short)value;
                data[word] = (value & 0xFFFF0000) | (address & 0xFFFF);
                carry = (address & 0x8000) != 0;
                for (j = 0; j < numHigh; j++) {
                    data[high[j].word] = (high[j].value & 0xFFFF0000) | ((address >> 16) + carry);
                }
                numHigh = 0;
                break;
            }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/elfmodule", elfModule_open);
#ifdef SKIP_ASM
// Finds the sections of a module that is in memory. Nothing is copied: module points into image.
int elfModule_open(sElfModule* module, char* image, int imageSize) {
    int* words = (int*)image;
    int ok = 0;
    Elf32_Shdr* text;
    Elf32_Shdr* symtab;
    Elf32_Shdr* strtab;

    if (elfModule_hasElfMagic(words)) {
        if (words[4] == ELF_TYPE_MIPS_REL) {
            module->imageSize = imageSize;
            module->image = image;
            ok = 1;
            text = elfModule_findSection(module, ".text");
            symtab = elfModule_findSection(module, ".symtab");
            strtab = elfModule_findSection(module, ".strtab");
            if (text) {
                module->text = image + text->sh_offset;
                module->textSize = text->sh_size;
            }
            if (strtab) {
                module->strtab = image + strtab->sh_offset;
            }
            if (symtab) {
                module->numSyms = symtab->sh_size / sizeof(Elf32_Sym);
                module->symtab = (Elf32_Sym*)(image + symtab->sh_offset);
            }
        }
    }
    return ok;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/elfmodule", elfModule_relocate);
#ifdef SKIP_ASM
void elfModule_relocate(sElfModule* module, sRelocCtx* imports) {
    elfModule_applyRelSection(module, ".text", ".rel.text", imports);
    elfModule_applyRelSection(module, ".data", ".rel.data", imports);
    elfModule_applyRelSection(module, ".rodata", ".rel.rodata", imports);
}
#endif

//100%
INCLUDE_ASM("dirtysock/elfmodule", elfModule_getSymbolAddress);
#ifdef SKIP_ASM
// Copies the symbol's name to name, too.
int elfModule_getSymbolAddress(sElfModule* module, int symbol, char* name) {
    int address = 0;
    Elf32_Sym* symtab = module->symtab;

    if (symtab) {
        char* strtab = module->strtab;
        if (strtab) {
            // &symtab[symbol] takes other registers than retail.
            Elf32_Sym* sym = (Elf32_Sym*)(symbol * sizeof(Elf32_Sym) + (int)symtab);
            strcpy(name, strtab + sym->st_name);
            address = (int)module->image + elfModule_getSectionBase(module, sym->st_shndx) + sym->st_value;
        }
    }
    return address;
}
#endif

//100%
INCLUDE_ASM("dirtysock/elfmodule", elfModule_findSymbol);
#ifdef SKIP_ASM
int elfModule_findSymbol(sElfModule* module, const char* name) {
    int address = 0;
    Elf32_Sym* symtab = module->symtab;

    if (symtab) {
        if (module->strtab) {
            Elf32_Sym* sym = symtab;
            unsigned int i;

            for (i = 0; i < (unsigned int)module->numSyms; i++) {
                if (strcmp(module->strtab + sym->st_name, name) == 0) {
                    address = (int)module->image + elfModule_getSectionBase(module, sym->st_shndx) + sym->st_value;
                    break;
                }
                sym++;
            }
        }
    }
    return address;
}
#endif
