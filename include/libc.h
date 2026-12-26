#ifndef LIBC_H
#define LIBC_H

// The C library functions the game calls (the retail compiler's: size_t is unsigned int).

#include "eevarargs.h"

#ifdef __cplusplus
extern "C" {
#endif
char* fcvt(double, int, int*, int*);
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
char* strchr(const char* s, int c);
char* strcpy(char* dst, const char* src);
char* strncat(char* dst, const char* src, unsigned int size);
char* strncpy(char* dst, const char* src, unsigned int size);
char* strrchr(const char* s, int c);
char* strstr(const char* s, const char* what);
double atof(const char* s);
double log(double x);
float expf(float x);
float fmodf(float x, float y);
float logf(float x);
float tanf(float x);
int abs(int);
int atoi(const char* s);
int memcmp(const void* a, const void* b, unsigned int size);
int sprintf(char* out, const char* format, ...);
int sscanf(const char* in, const char* format, ...);
int strcasecmp(const char* a, const char* b);
int strcmp(const char* a, const char* b);
int strncasecmp(const char* str1, const char* str2, unsigned int n);
int strncmp(const char* a, const char* b, unsigned int size);
int vsprintf(char* dst, const char* fmt, va_list ap);
int* __errno(void);
unsigned int strlen(const char* s);
void exit(int status);
void free(void* block);
void printf(int);
void qsort(void* base, unsigned int count, unsigned int size, int (*compare)(const void*, const void*));
void* bsearch(const void* key, const void* base, unsigned int count, unsigned int size,
              int (*compare)(const void*, const void*));
void* malloc(unsigned int byteCount);
void* memcpy(void* dst, const void* src, unsigned int size);
void* memset(void* dst, int value, unsigned int size);
// newlib's memcpy itself. A plain memcpy is the compiler's, which copies small known sizes in place.
void* memcopy(void* dst, const void* src, unsigned int size) __asm__("func_0041605C");
// newlib's memmove, by the same rule.
void* memmovecopy(void* dst, const void* src, unsigned int size) __asm__("func_0041610C");
#ifdef __cplusplus
}
#endif

#endif // LIBC_H
