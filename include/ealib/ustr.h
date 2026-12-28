#ifndef EALIB_USTR_H
#define EALIB_USTR_H

// EA's library code around ustr.

#include "eevarargs.h"

struct Utf8RangeT;

#ifdef __cplusplus
extern "C" {
#endif
int output_number(unsigned short** pp, double val, int base, unsigned int flags, int width, int prec,
                  unsigned short* digits);
int USTR_compare(const unsigned short* lhs, const unsigned short* rhs);
int USTR_findchar(unsigned short* str, int wanted);
int USTR_find(const unsigned short* src, const unsigned short* target);
int USTR_length(const unsigned short* str);
int USTR_ncompare(const unsigned short* lhs, const unsigned short* rhs, int n);
int _Utf8DecodeStringToUCS2(unsigned short* dst, int size, char* src);
int Utf8_decodeChar(unsigned short* out, char* src);
int Utf8_encodeChar(char* dst, int ch);
int Utf8_getLeadLength(unsigned char x);
int Utf8_replaceNonAscii(char* dst, int max, char* src, signed char ch);
int Utf8_translateChar(unsigned char* dst, struct Utf8RangeT* range, unsigned short codePoint, signed char ch);
unsigned short* format_int(unsigned short* out, int value, unsigned int base, unsigned short* digits);
unsigned short* format_uint(unsigned short* out, unsigned int n, unsigned int base, unsigned short* digits);
void USTR_copy(unsigned short* dst, const unsigned short* src);
void USTR_ncopy(unsigned short* dst, const unsigned short* src, int n);
void USTR_copycstr(short* dst, signed char* csrc);
void USTR_format1(unsigned short* dst, unsigned short* fmt, unsigned short* insert1);
void USTR_format2(unsigned short* dst, unsigned short* fmt, unsigned short* insert1, unsigned short* insert2);
void USTR_sprintf(unsigned short* dst, const unsigned short* fmt, ...);
void USTR_strcpyA(short* dst, char* src);
void USTR_strcpyW(char* dst, unsigned short* src);
void USTR_vsprintf(unsigned short* dst, const unsigned short* fmt, va_list ap);
#ifdef __cplusplus
}
#endif

#endif // EALIB_USTR_H
