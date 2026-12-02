// Host C++ runtime shims: names the game's C units call by their g++ 2.95 spelling, which the host's C++ definitions
// don't carry (clang mangles them its own way).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).

// The fork's declaration of the global operator delete (src/bx/memman.cpp defines it).
void operator_delete(int* p);

// operator_delete__FPi: the global operator delete under its g++ 2.95 name. The C unit src/seg/seg_32F020.c (the RCMP
// system's deleting destructor) calls it by that name, as a C caller has to.
extern "C" void operator_delete__FPi(int* p)
{
    operator_delete(p);
}
