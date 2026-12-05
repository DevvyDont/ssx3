// pc/net/sndseam_wrap.c: the sound seam's --wrap stubs (host/plat/seam.h PLAT_SEAM_WRAPPER), one per function of
// sndseam_table.inc, in its order (pc/net/sndseam.cpp installs the functions in the same order). A C unit: the
// stubs are top-level assembly, which tools/port/host_build.py compiles directly on both targets (C++ goes through
// the win32 IR fixer, whose module-asm pass takes data directives only). Host build only.
#include "../../host/plat/seam.h"

#define SEAM(i, sym, words, inner) PLAT_SEAM_WRAPPER(i, sym)
#include "sndseam_table.inc"
#undef SEAM
