#ifndef BX_HASHVALUE_H
#define BX_HASHVALUE_H

// EA's hash of a name (bx/bxutil.cpp), which the widgets and the texts are found by. Apart from bx/bxutil.h because the
// PC's own code can't include that one (it brings common.h).
int GetHashValue32(const char* param_1) __asm__("GetHashValue32__FPc");

#endif
