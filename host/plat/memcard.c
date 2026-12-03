// Host platform layer: plat/save, the PS2 memory card library (libmc) (notes/port/PLATFORM.md).
// TODO(plat/save): cPCMemCard at cMemCard_CreateInstance (a save directory per slot); until then the library starts
// and the slots are empty.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).

/** sceMcInit: starts the memory card library. */
int sceMcInit(void)
{
    return 0;
}
