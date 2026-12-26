#ifndef UTIL_STRING16_H
#define UTIL_STRING16_H

// Strings of 16-bit characters (util/bxps2memcard.cpp; strcpy3, which widens an 8-bit one, is in util/bxps2memcard.h).
extern "C" unsigned short* strcpy1(unsigned short* dst, const unsigned short* src);
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);
extern "C" void sprintf2(unsigned short* dst, const char* fmt, ...);  // (%s takes 16-bit strings, as sprintf1's)

#endif
