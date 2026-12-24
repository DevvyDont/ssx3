#ifndef BX_BX_H
#define BX_BX_H

// bx/bx.cpp: its functions and data outside a class.

extern "C" int BXFILE_exists(const char* name);
extern "C" int BXFILE_size(const char* name);
extern "C" int BXFILE_sizez(const char* name);

#endif // BX_BX_H
