#ifndef UTIL_STRING16_H
#define UTIL_STRING16_H

// Strings of 16-bit characters (util/bxps2memcard.cpp). strcpy3 widens an 8-bit one.
extern "C" unsigned short* strcpy1(unsigned short* dst, const unsigned short* src);
extern "C" unsigned short* strcpy3(unsigned short* dst, const char* src);
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);
extern "C" void usprintf(unsigned short* dst, const char* fmt, ...);  // (%s takes 16-bit strings, as sprintf1's)
extern "C" void sprintf2(unsigned short* dst, const char* fmt, ...);  // (%s takes 16-bit strings, as sprintf1's)

#endif
