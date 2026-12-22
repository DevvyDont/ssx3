// pc/net/ptrtab_data.c: the executable's pointer table (round K12c; pc/net/ptrshape.h, tools/pc/ptrtab.py).
//
// Host build only. Read-only data of a fixed size, compiled as an empty header: tools/pc/ptrtab.py writes the table
// into the linked executable from its own symbols (host_build.py runs it after every link), so the table always
// describes the executable it sits in, a stripped release included. Volatile: the compiler must read the words the
// link step wrote, never fold the empty header it compiled.

/** The table's size in 32-bit words (tools/pc/ptrtab.py fails the build when a table does not fit). */
#define PC_PTRTAB_WORDS 98304

/** "PTB0" (an empty table: tools/pc/ptrtab.py MAGIC_EMPTY), the version, the capacity. */
const volatile unsigned int gPcPtrTab[PC_PTRTAB_WORDS] __attribute__((used, aligned(16))) = {
    0x30425450u, 1u, PC_PTRTAB_WORDS};

/** The table's anchor: its address in the table says the table was made from this executable. */
__attribute__((used, noinline)) void PcPtrTabAnchor(void)
{
}
