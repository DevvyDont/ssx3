// Host platform layer: plat/input, the PS2 pad library (libpad) under the game's cPadDevice (notes/port/PLATFORM.md).
// TODO(plat/input): cPCPadDevice (XInput and keyboard) at cPadDevice_construct; until then the library starts and
// reports no pad.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).

/** scePadInit(mode): starts the pad library. */
int scePadInit(int mode)
{
    (void)mode;
    return 1;
}
