#include "common.h"
#include "eevarargs.h"
#include "minmax.h"
#include "util/string16.h"
#include "util/surfprop.h"
#include "util/bxps2memcard.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "ealib/threads.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/hlafile.h"
#include "ealib/mem.h"
#include "ealib/timer.h"
#include "ealib/ustr.h"
#include "libc.h"
#include "sce/libmc.h"
#include "mem/memfill.h"

// sceMcOpen's modes, Sony's numbers: read only, or read and write and make the file (names ours).
enum { kOpenForReading = 1, kOpenForWriting = 0x203 };

//100%
INCLUDE_ASM("util/bxps2memcard", convertAsciiCharToShiftJis);
#ifdef SKIP_ASM
// The full-width digits and letters: a range's first code and its first ASCII character.
struct tSjisRange {
    unsigned short base;
    unsigned short first;
};
extern tSjisRange asciiToSjis_rangeTable[];

// A printable character's full-width form, its first byte in the low half (as it lies in memory). 0 for the others.
extern "C" short convertAsciiCharToShiftJis(unsigned char asciiChar)
{
    int punctuation = 0; // how many letters and digits the punctuation table leaves out up to here, and one
    int range = 0;
    unsigned short sjisCode;

    if (asciiChar >= ' ' && asciiChar <= '/') {
        punctuation = 1;
    } else if (asciiChar >= '0' && asciiChar <= '9') {
    } else if (asciiChar >= ':' && asciiChar <= '@') {
        punctuation = 1 + 10;
    } else if (asciiChar >= 'A' && asciiChar <= 'Z') {
        range = 1;
    } else if (asciiChar >= '[' && asciiChar <= '`') {
        punctuation = 1 + 10 + 26;
    } else if (asciiChar >= 'a' && asciiChar <= 'z') {
        range = 2;
    } else if (asciiChar >= '{' && asciiChar <= '~') {
        punctuation = 1 + 10 + 26 + 26;
    } else {
        return 0;
    }
    if (punctuation != 0) {
        sjisCode = asciiToSjis_punctuationTable[(asciiChar - ' ') + 1 - punctuation];
    } else {
        sjisCode = asciiToSjis_rangeTable[range].base + asciiChar - asciiToSjis_rangeTable[range].first;
    }
    return (sjisCode << 8) | (sjisCode >> 8);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", convertShiftJisCharToAscii);
#ifdef SKIP_ASM
// The two Shift-JIS lead bytes the converter knows (names ours): 0x81 starts the full-width punctuation (looked up in
// sjisToAscii_punctuationTable), 0x82 the full-width digits and letters (the range table).
enum { kSJISLeadPunctuation = 0x81, kSJISLeadAlphanumeric = 0x82 };

// Converts a Shift-JIS double-byte character (lead byte in the low byte) to ASCII; 0 if it has none.
extern "C" unsigned char convertShiftJisCharToAscii(unsigned int code)
{
    unsigned int hi = (code >> 8) & 0xFF;
    int i = 0;
    unsigned char* ascii = &sjisToAscii_rangeTable[1];
    code &= 0xFF;
    if (code == kSJISLeadPunctuation)
        return sjisToAscii_punctuationTable[hi - 0x40];
    if (code == kSJISLeadAlphanumeric) {
        if (hi - 79 < 10)
            i = 0;
        else if (hi - 0x60 < 26)
            i = 1;
        else if ((unsigned char)(hi + 0x7F) < 26)
            i = 2;
        else
            i = 0;
        return ascii[i * 2] + (hi - sjisToAscii_rangeTable[i * 2]);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", strlen1);
#ifdef SKIP_ASM
extern "C" int strlen1(unsigned short* str)
{
    int n = 0;
    while (*str++ != 0) {
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", strcpy1);
#ifdef SKIP_ASM
// Copies a NUL-terminated 16-bit-character string.
extern "C" unsigned short* strcpy1(unsigned short* dst, const unsigned short* src)
{
    unsigned short* ret = dst;
    while (*src != 0) {
        *dst++ = *src++;
    }
    *dst = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", strcpy3);
#ifdef SKIP_ASM
// Copies an 8-bit string into a 16-bit one, widening each byte, and ends dst with a 0 (no length limit).
extern "C" unsigned short* strcpy3(unsigned short* dst, const char* src)
{
    unsigned short* ret = dst;
    while (*src != 0) {
        *dst++ = *src++;
    }
    *dst = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", strcpy2);
#ifdef SKIP_ASM
// Copies a 16-bit-character string into a byte string, keeping only the low byte of each character.
char* strcpy2(char* dst, const unsigned short* src)
{
    char* ret = dst;
    while (*src != 0) {
        *dst++ = *src++;
    }
    *dst = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", strncpy1);
#ifdef SKIP_ASM
// Copies at most n units of a 16-bit string and ends dst with a 0, so dst needs room for n + 1 units.
extern "C" unsigned short* strncpy1(unsigned short* dst, unsigned short* src, int n)
{
    unsigned short* ret = dst;
    while (*src != 0 && n > 0) {
        *dst++ = *src++;
        n--;
    }
    *dst = 0;
    return ret;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", strncpy2);
#ifdef SKIP_ASM
// Copies at most n bytes of an 8-bit string into a 16-bit one, widening each byte, and ends dst with a 0, so
extern "C" unsigned short* strncpy2(unsigned short* dst, const char* src, int n)
{
    unsigned short* start = dst;
    while (*src && n > 0) {
        *dst++ = *src++;
        n--;
    }
    *dst = 0;
    return start;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", strncpy3);
#ifdef SKIP_ASM
// Copies at most n units of a 16-bit string into an 8-bit one, keeping only each unit's low byte, and ends dst with a
// 0, so dst needs room for n + 1 bytes.
extern "C" unsigned char* strncpy3(unsigned char* dst, const unsigned short* src, int n)
{
    unsigned char* start = dst;
    while (*src && n > 0) {
        *dst++ = *src++;
        n--;
    }
    *dst = 0;
    return start;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", strcat1);
#ifdef SKIP_ASM

// Appends a 16-bit string to another: finds the end of dst and copies src there with strcpy1.
extern "C" unsigned short* strcat1(unsigned short* dst, unsigned short* src)
{
    while (*dst != 0) {
        dst++;
    }
    return strcpy1(dst, src);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", sprintf1);
#ifdef SKIP_ASM
// Formats a 16-bit-character string, like sprintf(), through USTR_vsprintf().
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    USTR_vsprintf(dst, (unsigned short*)fmt, ap);
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", usprintf);
#ifdef SKIP_ASM
// sprintf into 16-bit characters, with a plain format.
extern "C" void usprintf(unsigned short* dst, const char* fmt, ...)
{
    va_list ap;
    unsigned short wideFmt[1024];
    unsigned short* p = wideFmt;
    int len = strlen(fmt);
    for (int i = 0; i < len; i++) {
        *p++ = *fmt++;
    }
    *p = 0;
    va_start(ap, fmt);
    USTR_vsprintf(dst, wideFmt, ap);
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", sprintf2);
#ifdef SKIP_ASM
// The same again.
extern "C" void sprintf2(unsigned short* dst, const char* fmt, ...)
{
    va_list ap;
    unsigned short wideFmt[1024];
    unsigned short* p = wideFmt;
    int len = strlen(fmt);
    for (int i = 0; i < len; i++) {
        *p++ = *fmt++;
    }
    *p = 0;
    va_start(ap, fmt);
    USTR_vsprintf(dst, wideFmt, ap);
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", lowercaseString);
#ifdef SKIP_ASM
// Converts the ASCII upper-case letters of a string to lower case in place.
extern "C" void lowercaseString(char* str)
{
    while (*str != 0) {
        if (*str >= 'A' && *str <= 'Z') {
            *str += 'a' - 'A';
        }
        str++;
    }
}
#endif

// ---- What the game hands to two libraries: GameLink (a PC and the console on one line) and ISTR ----

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_getTick);
#ifdef SKIP_ASM
extern "C" void gameLink_getTick()
{
    TIMER_gettick();
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_alloc);
#ifdef SKIP_ASM
extern "C" void* gameLink_alloc(const char* name, int size, int zeroFlag)
{
    return new ("GAMELINK data", zeroFlag ? 0x100 : 0, 0) char[size];
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_free);
#ifdef SKIP_ASM
extern "C" bool gameLink_free(void* block)
{
    return MEM_free(block) != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_memcpy);
#ifdef SKIP_ASM
extern "C" void* gameLink_memcpy(void* dst, const void* src, int n)
{
    MEM_copy(dst, src, n);
    return dst;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_realloc);
#ifdef SKIP_ASM
extern "C" void* gameLink_realloc(void* block, const char* name, int size, int zeroFlag)
{
    if (block == 0) {
        return gameLink_alloc(name, size, zeroFlag);
    }
    if (size == 0) {
        gameLink_free(block);
        return 0;
    }
    MUTEX_lock(cMemMan_m_mutex);
    void* result = cMemMan_internalResizeBlock(block, size);
    MUTEX_unlock(cMemMan_m_mutex);
    return result;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_createThread);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// A thread and the stack it runs on (name ours).
struct tGameLinkThread {
    void* stack;                    // 0x0
    THREAD thread;                  // 0x4
};
CHECK_SIZE(tGameLinkThread, 0xC);

static inline int isRunning(void* stack)
{
    return stack != 0;
}

extern "C" tGameLinkThread* gameLink_createThread(void (*threadEntry)(void), void* threadArg, int size)
{
    tGameLinkThread* thread = (tGameLinkThread*)gameLink_alloc(0, sizeof(tGameLinkThread), 0);
    thread->stack = 0;
    thread->stack = gameLink_alloc("threadstack", size, 0);
    if (thread->stack != 0) {
        if (THREAD_createparam(&thread->thread, threadEntry, threadArg, thread->stack, size, 99) == 0) {
            gameLink_free(thread->stack);
            thread->stack = 0;
        }
    }
    if (isRunning(thread->stack)) {
        return thread;
    }
    if (thread != 0) {
        if (thread->stack != 0) {
            gameLink_free(thread->stack);
        }
        gameLink_free(thread);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_destroyThread);
#ifdef SKIP_ASM
extern "C" void gameLink_destroyThread(tGameLinkThread* thread)
{
    if (thread->stack != 0) {
        gameLink_free(thread->stack);
        thread->stack = 0;
    }
    if (thread != 0) {
        if (thread->stack != 0) {
            gameLink_free(thread->stack);
        }
        gameLink_free(thread);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_yield);
#ifdef SKIP_ASM
extern "C" void gameLink_yield(int ms)
{
    THREAD_yield(ms);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_createMutex);
#ifdef SKIP_ASM
extern "C" void* gameLink_createMutex()
{
    void* mutex = gameLink_alloc("mutex", 0x10, 0);
    MUTEX_create(mutex);
    return mutex;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_destroyMutex);
#ifdef SKIP_ASM
extern "C" void gameLink_destroyMutex(void* mutex)
{
    MUTEX_destroy(mutex);
    gameLink_free(mutex);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_lockMutex);
#ifdef SKIP_ASM
extern "C" void gameLink_lockMutex(void* mutex)
{
    MUTEX_lock(mutex);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_unlockMutex);
#ifdef SKIP_ASM
extern "C" void gameLink_unlockMutex(void* mutex)
{
    MUTEX_unlock(mutex);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_initPlatformFuncs);
#ifdef SKIP_ASM
typedef int (*tCompareFunc)(const void*, const void*);

// GameLink's table of what it needs (names ours, after the functions).
struct tGameLinkPlatFuncs {
    void* unk_00;                                                                   // 0x00 not filled in
    unsigned int (*pfnStrlen)(const char*);                                         // 0x04
    char* (*pfnStrcpy)(char*, const char*);                                         // 0x08
    int (*pfnStrcmp)(const char*, const char*);                                     // 0x0C
    int (*pfnAtoi)(const char*);                                                    // 0x10
    double (*pfnAtof)(const char*);                                                 // 0x14
    void (*pfnQsort)(void*, unsigned int, unsigned int, tCompareFunc);              // 0x18
    void* (*pfnBsearch)(const void*, const void*, unsigned int, unsigned int, tCompareFunc); // 0x1C
    tGameLinkThread* (*pfnThreadCreate)(void (*threadEntry)(void), void* threadArg, int size);    // 0x20
    void (*pfnThreadFree)(tGameLinkThread*);                                        // 0x24
    void (*pfnYield)(int);                                                          // 0x28
    void* (*pfnMutexCreate)();                                                      // 0x2C
    void (*pfnMutexDestroy)(void*);                                                 // 0x30
    void (*pfnLock)(void*);                                                         // 0x34
    void (*pfnUnlock)(void*);                                                       // 0x38
    void* (*pfnAlloc)(const char*, int, int);                                       // 0x3C
    void* (*pfnRealloc)(void*, const char*, int, int);                              // 0x40
    bool (*pfnFree)(void*);                                                         // 0x44
    void* (*pfnMemset)(void*, int, unsigned int);                                   // 0x48
    void* (*pfnMemcpy)(void*, const void*, unsigned int);                           // 0x4C
    void* (*pfnMemmove)(void*, const void*, unsigned int);                          // 0x50
    int (*pfnMemcmp)(const void*, const void*, unsigned int);                       // 0x54
    void (*pfnCounter)();                                                           // 0x58
};
CHECK_OFFSET(tGameLinkPlatFuncs, pfnCounter, 0x58);
CHECK_SIZE(tGameLinkPlatFuncs, 0x5C);

extern "C" void gameLink_initPlatformFuncs(tGameLinkPlatFuncs* funcs)
{
    funcs->pfnAlloc = gameLink_alloc;
    funcs->pfnRealloc = gameLink_realloc;
    funcs->pfnFree = gameLink_free;
    funcs->pfnMemset = memset;
    funcs->pfnMemmove = memmovecopy;
    funcs->pfnMemcmp = memcmp;
    funcs->pfnMemcpy = memcopy;
    funcs->pfnCounter = gameLink_getTick;
    funcs->pfnAtof = atof;
    funcs->pfnAtoi = atoi;
    funcs->pfnBsearch = bsearch;
    funcs->pfnQsort = qsort;
    funcs->pfnStrcmp = strcmp;
    funcs->pfnStrcpy = strcpy;
    funcs->pfnStrlen = strlen;
    funcs->pfnThreadCreate = gameLink_createThread;
    funcs->pfnThreadFree = gameLink_destroyThread;
    funcs->pfnYield = gameLink_yield;
    funcs->pfnMutexCreate = gameLink_createMutex;
    funcs->pfnMutexDestroy = gameLink_destroyMutex;
    funcs->pfnLock = gameLink_lockMutex;
    funcs->pfnUnlock = gameLink_unlockMutex;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", istr_alloc);
#ifdef SKIP_ASM
extern "C" void* istr_alloc(const char* name, int size, int zeroFlag)
{
    return new ("ISTR data", zeroFlag ? 0x100 : 0, 0) char[size];
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", istr_free);
#ifdef SKIP_ASM
extern "C" bool istr_free(void* block)
{
    return MEM_free(block) != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", istr_memcpy);
#ifdef SKIP_ASM
extern "C" void* istr_memcpy(void* dst, const void* src, int n)
{
    MEM_copy(dst, src, n);
    return dst;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", istr_realloc);
#ifdef SKIP_ASM
extern "C" void* istr_realloc(void* block, const char* name, int size, int zeroFlag)
{
    if (block == 0) {
        return istr_alloc(name, size, zeroFlag);
    }
    if (size == 0) {
        istr_free(block);
        return 0;
    }
    MUTEX_lock(cMemMan_m_mutex);
    void* result = cMemMan_internalResizeBlock(block, size);
    MUTEX_unlock(cMemMan_m_mutex);
    return result;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", istr_strlen16);
#ifdef SKIP_ASM
extern "C" int istr_strlen16(unsigned short* str)
{
    int n = 0;
    while (*str++) {
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", istr_initFuncs);
#ifdef SKIP_ASM
// ISTR's table (names ours, after the functions).
struct tIstrFuncs {
    void* unk_00;                                               // 0x00 not filled in
    char* (*pfnStrcat)(char*, const char*);                     // 0x04
    unsigned int (*pfnStrlen)(const char*);                     // 0x08
    int (*pfnStrlen16)(unsigned short*);                        // 0x0C
    int (*pfnSprintf)(char*, const char*, ...);                 // 0x10
    char* (*pfnStrcpy)(char*, const char*);                     // 0x14
    int (*pfnAtoi)(const char*);                                // 0x18
    void* (*pfnAlloc)(const char*, int, int);                   // 0x1C
    void* (*pfnRealloc)(void*, const char*, int, int);          // 0x20
    bool (*pfnFree)(void*);                                     // 0x24
    void* (*pfnMemset)(void*, int, unsigned int);               // 0x28
    void* (*pfnCopy)(void*, const void*, int);                  // 0x2C
    void* (*pfnMemmove)(void*, const void*, unsigned int);      // 0x30
    int (*pfnMemcmp)(const void*, const void*, unsigned int);   // 0x34
};
CHECK_OFFSET(tIstrFuncs, pfnMemcmp, 0x34);
CHECK_SIZE(tIstrFuncs, 0x38);

extern "C" void istr_initFuncs(tIstrFuncs* funcs)
{
    funcs->pfnAlloc = istr_alloc;
    funcs->pfnRealloc = istr_realloc;
    funcs->pfnFree = istr_free;
    funcs->pfnCopy = istr_memcpy;
    funcs->pfnMemset = memset;
    funcs->pfnMemmove = memmovecopy;
    funcs->pfnMemcmp = memcmp;
    funcs->pfnStrcat = strcat;
    funcs->pfnStrlen = strlen;
    funcs->pfnStrlen16 = istr_strlen16;
    funcs->pfnSprintf = sprintf;
    funcs->pfnStrcpy = strcpy;
    funcs->pfnAtoi = atoi;
}
#endif

// ---- cSurfPropCache: how each kind of ground rides ----

//100%
INCLUDE_ASM("util/bxps2memcard", init__14cSurfPropCache);
#ifdef SKIP_ASM
// Fills the table of snow physics: the same defaults for every surface, then each surface's motion values, its sprays
// and wakes, and its slip friction curve.
void cSurfPropCache::init()
{
    for (int i = 0; i < eST_Num; i++) {
        SurfData[i].Gravity = 980.0f;
        SurfData[i].TerminalVelocity = 0.0f;
        SurfData[i].Dig = 1.0f;
        SurfData[i].MaxLeanAngle = 58.3f;
        SurfData[i].AirHeight = 20.0f;
        SurfData[i].PowderDepth1G = 10.0f;
        SurfData[i].PowderDepth3G = 20.0f;
        SurfData[i].PowderDamping = 30.0f;
        SurfData[i].AutoBoostSpeed = 52.5f;
        SurfData[i].AutoBoostFactor = 2.2f;
        SurfData[i].SlopeFactorHeadMult = 1.1f;
        SurfData[i].BackTurnHeadMult = 0.1f;
        SurfData[i].TurnKickFlare = 1.0f;
        SurfData[i].TurnHeadAdjustRate = 27.0f;
        SurfData[i].TurnAdjustRate = 20.0f;
        SurfData[i].LandingHardness = 1.0f;
        SurfData[i].MaxLandingPenetrationVel = 0.0f;
        SurfData[i].IsResetSurface = false;
        SurfData[i].WakeAlpha = 0.0f;
        SurfData[i].WakeSpeed = 1.0f;
        SurfData[i].CloudySprayActive = false;
        SurfData[i].CloudySprayMaxHeight = 45.0f;
        SurfData[i].ParticleSnowTrailActive = false;
        SurfData[i].SnowBuildupAmount = 0.0f;
        SurfData[i].ImpactActive = false;
        SurfData[i].ImpactLarge = false;
        SurfData[i].ImpactMultiplier = 0.0f;
        SurfData[i].RockSprayChance = 0.0f;
        SurfData[i].SmallChunkySprayChanceScale = 0.0f;
        SurfData[i].LargeChunkySprayChanceScale = 0.0f;
        SurfData[i].ChunksUseWakeVelocity = true;
        SurfData[i].MinChunkWakeVelocityMult = 1.1f;
        SurfData[i].MaxChunkWakeVelocityMult = 1.1f;
        SurfData[i].HasVeryTightTurnWake = false;
        SurfData[i].GrindingParticles = false;
        SurfData[i].GrindingSparks = false;
        SurfData[i].SlipFriction[0] = t2Vector(0.0f, 0.004f);
        SurfData[i].SlipFriction[1] = t2Vector(40.0f, 0.017f);
        SurfData[i].SlipFriction[2] = t2Vector(80.0f, 0.04f);
        SurfData[i].SlipFriction[3] = t2Vector(120.0f, 0.07f);
    }

    SurfData[eST_Snow_Packed].Gravity = 1300.8503f;
    SurfData[eST_Snow_Packed].TerminalVelocity = 0.0f;
    SurfData[eST_Snow_Packed].Dig = 3.499604f;
    SurfData[eST_Snow_Packed].MaxLeanAngle = 45.002556f;
    SurfData[eST_Snow_Packed].AirHeight = 2.742038f;
    SurfData[eST_Snow_Packed].PowderDepth1G = 0.5f;
    SurfData[eST_Snow_Packed].PowderDepth3G = 2.504172f;
    SurfData[eST_Snow_Packed].PowderDamping = 5.005757f;
    SurfData[eST_Snow_Packed].AutoBoostSpeed = 51.00103f;
    SurfData[eST_Snow_Packed].AutoBoostFactor = 2.0011878f;
    SurfData[eST_Snow_Packed].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Snow_Packed].BackTurnHeadMult = 0.1f;
    SurfData[eST_Snow_Packed].TurnKickFlare = 1.0f;
    SurfData[eST_Snow_Packed].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Snow_Packed].TurnAdjustRate = 20.0f;
    SurfData[eST_Snow_Packed].LandingHardness = 1.0f;
    SurfData[eST_Snow_Packed].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Snow_Packed].IsResetSurface = false;

    SurfData[eST_Snow_Loose].Gravity = 1300.8503f;
    SurfData[eST_Snow_Loose].TerminalVelocity = 0.0f;
    SurfData[eST_Snow_Loose].Dig = 1.9999965f;
    SurfData[eST_Snow_Loose].MaxLeanAngle = 50.0011f;
    SurfData[eST_Snow_Loose].AirHeight = 2.742038f;
    SurfData[eST_Snow_Loose].PowderDepth1G = 0.5f;
    SurfData[eST_Snow_Loose].PowderDepth3G = 2.504172f;
    SurfData[eST_Snow_Loose].PowderDamping = 5.005757f;
    SurfData[eST_Snow_Loose].AutoBoostSpeed = 51.85011f;
    SurfData[eST_Snow_Loose].AutoBoostFactor = 2.0011878f;
    SurfData[eST_Snow_Loose].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Snow_Loose].BackTurnHeadMult = 0.1f;
    SurfData[eST_Snow_Loose].TurnKickFlare = 1.0f;
    SurfData[eST_Snow_Loose].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Snow_Loose].TurnAdjustRate = 20.0f;
    SurfData[eST_Snow_Loose].LandingHardness = 1.0f;
    SurfData[eST_Snow_Loose].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Snow_Loose].IsResetSurface = false;

    SurfData[eST_Snow_Powder].Gravity = 1151.3116f;
    SurfData[eST_Snow_Powder].TerminalVelocity = -1.0f;
    SurfData[eST_Snow_Powder].Dig = 4.4999876f;
    SurfData[eST_Snow_Powder].MaxLeanAngle = 39.997746f;
    SurfData[eST_Snow_Powder].AirHeight = 30.034382f;
    SurfData[eST_Snow_Powder].PowderDepth1G = 20.045794f;
    SurfData[eST_Snow_Powder].PowderDepth3G = 50.003433f;
    SurfData[eST_Snow_Powder].PowderDamping = 2.2999163f;
    SurfData[eST_Snow_Powder].AutoBoostSpeed = 40.49707f;
    SurfData[eST_Snow_Powder].AutoBoostFactor = 0.5000064f;
    SurfData[eST_Snow_Powder].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Snow_Powder].BackTurnHeadMult = 0.1f;
    SurfData[eST_Snow_Powder].TurnKickFlare = 1.0f;
    SurfData[eST_Snow_Powder].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Snow_Powder].TurnAdjustRate = 20.0f;
    SurfData[eST_Snow_Powder].LandingHardness = 0.6428906f;
    SurfData[eST_Snow_Powder].MaxLandingPenetrationVel = 1474.5828f;
    SurfData[eST_Snow_Powder].IsResetSurface = false;

    SurfData[eST_Snow_DeepPowder].Gravity = 999.1353f;
    SurfData[eST_Snow_DeepPowder].TerminalVelocity = -1.0f;
    SurfData[eST_Snow_DeepPowder].Dig = 3.5005493f;
    SurfData[eST_Snow_DeepPowder].MaxLeanAngle = 45.00006f;
    SurfData[eST_Snow_DeepPowder].AirHeight = 40.075283f;
    SurfData[eST_Snow_DeepPowder].PowderDepth1G = 29.574396f;
    SurfData[eST_Snow_DeepPowder].PowderDepth3G = 59.989635f;
    SurfData[eST_Snow_DeepPowder].PowderDamping = 2.3043401f;
    SurfData[eST_Snow_DeepPowder].AutoBoostSpeed = 29.996546f;
    SurfData[eST_Snow_DeepPowder].AutoBoostFactor = 0.50002646f;
    SurfData[eST_Snow_DeepPowder].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Snow_DeepPowder].BackTurnHeadMult = 0.1f;
    SurfData[eST_Snow_DeepPowder].TurnKickFlare = 1.0f;
    SurfData[eST_Snow_DeepPowder].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Snow_DeepPowder].TurnAdjustRate = 20.0f;
    SurfData[eST_Snow_DeepPowder].LandingHardness = 0.5048795f;
    SurfData[eST_Snow_DeepPowder].MaxLandingPenetrationVel = 1445.3982f;
    SurfData[eST_Snow_DeepPowder].IsResetSurface = false;

    SurfData[eST_Ice_Surface].Gravity = 1350.9349f;
    SurfData[eST_Ice_Surface].TerminalVelocity = 1.0f;
    SurfData[eST_Ice_Surface].Dig = 1.5003844f;
    SurfData[eST_Ice_Surface].MaxLeanAngle = 29.99914f;
    SurfData[eST_Ice_Surface].AirHeight = 2.0092037f;
    SurfData[eST_Ice_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Ice_Surface].PowderDepth3G = 2.1867816f;
    SurfData[eST_Ice_Surface].PowderDamping = 4.0524116f;
    SurfData[eST_Ice_Surface].AutoBoostSpeed = 64.02389f;
    SurfData[eST_Ice_Surface].AutoBoostFactor = 3.0004663f;
    SurfData[eST_Ice_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Ice_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Ice_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Ice_Surface].TurnHeadAdjustRate = 36.62704f;
    SurfData[eST_Ice_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Ice_Surface].LandingHardness = 1.0f;
    SurfData[eST_Ice_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Ice_Surface].IsResetSurface = false;

    SurfData[eST_Water_Surface].Gravity = 1300.8503f;
    SurfData[eST_Water_Surface].TerminalVelocity = 0.0f;
    SurfData[eST_Water_Surface].Dig = 1.0001531f;
    SurfData[eST_Water_Surface].MaxLeanAngle = 55.091454f;
    SurfData[eST_Water_Surface].AirHeight = 2.742038f;
    SurfData[eST_Water_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Water_Surface].PowderDepth3G = 2.504172f;
    SurfData[eST_Water_Surface].PowderDamping = 5.005757f;
    SurfData[eST_Water_Surface].AutoBoostSpeed = 51.85011f;
    SurfData[eST_Water_Surface].AutoBoostFactor = 2.0011878f;
    SurfData[eST_Water_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Water_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Water_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Water_Surface].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Water_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Water_Surface].LandingHardness = 1.0f;
    SurfData[eST_Water_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Water_Surface].IsResetSurface = false;

    SurfData[eST_Slush_Surface].Gravity = 1300.8503f;
    SurfData[eST_Slush_Surface].TerminalVelocity = 0.0f;
    SurfData[eST_Slush_Surface].Dig = 1.0001531f;
    SurfData[eST_Slush_Surface].MaxLeanAngle = 55.091454f;
    SurfData[eST_Slush_Surface].AirHeight = 2.742038f;
    SurfData[eST_Slush_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Slush_Surface].PowderDepth3G = 2.504172f;
    SurfData[eST_Slush_Surface].PowderDamping = 5.005757f;
    SurfData[eST_Slush_Surface].AutoBoostSpeed = 51.85011f;
    SurfData[eST_Slush_Surface].AutoBoostFactor = 2.0011878f;
    SurfData[eST_Slush_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Slush_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Slush_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Slush_Surface].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Slush_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Slush_Surface].LandingHardness = 1.0f;
    SurfData[eST_Slush_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Slush_Surface].IsResetSurface = false;

    SurfData[eST_Rock_Surface].Gravity = 1299.373f;
    SurfData[eST_Rock_Surface].TerminalVelocity = 0.0f;
    SurfData[eST_Rock_Surface].Dig = 0.11499996f;
    SurfData[eST_Rock_Surface].MaxLeanAngle = 14.925896f;
    SurfData[eST_Rock_Surface].AirHeight = 2.0565615f;
    SurfData[eST_Rock_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Rock_Surface].PowderDepth3G = 1.5185759f;
    SurfData[eST_Rock_Surface].PowderDamping = 30.0f;
    SurfData[eST_Rock_Surface].AutoBoostSpeed = 60.039776f;
    SurfData[eST_Rock_Surface].AutoBoostFactor = 0.5023431f;
    SurfData[eST_Rock_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Rock_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Rock_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Rock_Surface].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Rock_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Rock_Surface].LandingHardness = 1.0f;
    SurfData[eST_Rock_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Rock_Surface].IsResetSurface = false;

    SurfData[eST_Rock_WipeOut].Gravity = 980.0f;
    SurfData[eST_Rock_WipeOut].TerminalVelocity = 0.0f;
    SurfData[eST_Rock_WipeOut].Dig = 1.0f;
    SurfData[eST_Rock_WipeOut].MaxLeanAngle = 58.3f;
    SurfData[eST_Rock_WipeOut].AirHeight = 20.0f;
    SurfData[eST_Rock_WipeOut].PowderDepth1G = 10.0f;
    SurfData[eST_Rock_WipeOut].PowderDepth3G = 20.0f;
    SurfData[eST_Rock_WipeOut].PowderDamping = 30.0f;
    SurfData[eST_Rock_WipeOut].AutoBoostSpeed = 52.5f;
    SurfData[eST_Rock_WipeOut].AutoBoostFactor = 2.2f;
    SurfData[eST_Rock_WipeOut].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Rock_WipeOut].BackTurnHeadMult = 0.1f;
    SurfData[eST_Rock_WipeOut].TurnKickFlare = 1.0f;
    SurfData[eST_Rock_WipeOut].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Rock_WipeOut].TurnAdjustRate = 20.0f;
    SurfData[eST_Rock_WipeOut].LandingHardness = 1.0f;
    SurfData[eST_Rock_WipeOut].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Rock_WipeOut].IsResetSurface = false;

    SurfData[eST_Gravel_Surface].Gravity = 1300.8503f;
    SurfData[eST_Gravel_Surface].TerminalVelocity = 0.0f;
    SurfData[eST_Gravel_Surface].Dig = 1.0001531f;
    SurfData[eST_Gravel_Surface].MaxLeanAngle = 55.091454f;
    SurfData[eST_Gravel_Surface].AirHeight = 2.742038f;
    SurfData[eST_Gravel_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Gravel_Surface].PowderDepth3G = 2.504172f;
    SurfData[eST_Gravel_Surface].PowderDamping = 5.005757f;
    SurfData[eST_Gravel_Surface].AutoBoostSpeed = 51.85011f;
    SurfData[eST_Gravel_Surface].AutoBoostFactor = 2.0011878f;
    SurfData[eST_Gravel_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Gravel_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Gravel_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Gravel_Surface].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Gravel_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Gravel_Surface].LandingHardness = 1.0f;
    SurfData[eST_Gravel_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Gravel_Surface].IsResetSurface = false;

    SurfData[eST_Wood_Surface].Gravity = 1300.8503f;
    SurfData[eST_Wood_Surface].TerminalVelocity = 0.0f;
    SurfData[eST_Wood_Surface].Dig = 1.0001531f;
    SurfData[eST_Wood_Surface].MaxLeanAngle = 55.091454f;
    SurfData[eST_Wood_Surface].AirHeight = 2.742038f;
    SurfData[eST_Wood_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Wood_Surface].PowderDepth3G = 2.504172f;
    SurfData[eST_Wood_Surface].PowderDamping = 5.005757f;
    SurfData[eST_Wood_Surface].AutoBoostSpeed = 51.85011f;
    SurfData[eST_Wood_Surface].AutoBoostFactor = 2.0011878f;
    SurfData[eST_Wood_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Wood_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Wood_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Wood_Surface].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Wood_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Wood_Surface].LandingHardness = 1.0f;
    SurfData[eST_Wood_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Wood_Surface].IsResetSurface = false;

    SurfData[eST_Metal_Surface].Gravity = 1300.8503f;
    SurfData[eST_Metal_Surface].TerminalVelocity = 0.0f;
    SurfData[eST_Metal_Surface].Dig = 1.0001531f;
    SurfData[eST_Metal_Surface].MaxLeanAngle = 55.091454f;
    SurfData[eST_Metal_Surface].AirHeight = 2.742038f;
    SurfData[eST_Metal_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Metal_Surface].PowderDepth3G = 2.504172f;
    SurfData[eST_Metal_Surface].PowderDamping = 5.005757f;
    SurfData[eST_Metal_Surface].AutoBoostSpeed = 51.85011f;
    SurfData[eST_Metal_Surface].AutoBoostFactor = 2.0011878f;
    SurfData[eST_Metal_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Metal_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Metal_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Metal_Surface].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Metal_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Metal_Surface].LandingHardness = 1.0f;
    SurfData[eST_Metal_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Metal_Surface].IsResetSurface = false;

    SurfData[eST_Glass_Surface].Gravity = 1350.9349f;
    SurfData[eST_Glass_Surface].TerminalVelocity = 1.0f;
    SurfData[eST_Glass_Surface].Dig = 1.5003844f;
    SurfData[eST_Glass_Surface].MaxLeanAngle = 29.99914f;
    SurfData[eST_Glass_Surface].AirHeight = 2.0092037f;
    SurfData[eST_Glass_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Glass_Surface].PowderDepth3G = 2.1867816f;
    SurfData[eST_Glass_Surface].PowderDamping = 4.0524116f;
    SurfData[eST_Glass_Surface].AutoBoostSpeed = 64.02389f;
    SurfData[eST_Glass_Surface].AutoBoostFactor = 3.0004663f;
    SurfData[eST_Glass_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Glass_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Glass_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Glass_Surface].TurnHeadAdjustRate = 36.62704f;
    SurfData[eST_Glass_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Glass_Surface].LandingHardness = 1.0f;
    SurfData[eST_Glass_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Glass_Surface].IsResetSurface = false;

    SurfData[eST_Sand_Surface].Gravity = 1300.8503f;
    SurfData[eST_Sand_Surface].TerminalVelocity = 0.0f;
    SurfData[eST_Sand_Surface].Dig = 1.0001531f;
    SurfData[eST_Sand_Surface].MaxLeanAngle = 55.091454f;
    SurfData[eST_Sand_Surface].AirHeight = 2.742038f;
    SurfData[eST_Sand_Surface].PowderDepth1G = 0.5f;
    SurfData[eST_Sand_Surface].PowderDepth3G = 2.504172f;
    SurfData[eST_Sand_Surface].PowderDamping = 5.005757f;
    SurfData[eST_Sand_Surface].AutoBoostSpeed = 51.85011f;
    SurfData[eST_Sand_Surface].AutoBoostFactor = 2.0011878f;
    SurfData[eST_Sand_Surface].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Sand_Surface].BackTurnHeadMult = 0.1f;
    SurfData[eST_Sand_Surface].TurnKickFlare = 1.0f;
    SurfData[eST_Sand_Surface].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Sand_Surface].TurnAdjustRate = 20.0f;
    SurfData[eST_Sand_Surface].LandingHardness = 1.0f;
    SurfData[eST_Sand_Surface].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Sand_Surface].IsResetSurface = false;

    SurfData[eST_Impassable].Gravity = 997.9799f;
    SurfData[eST_Impassable].TerminalVelocity = -1.0f;
    SurfData[eST_Impassable].Dig = 3.1581662f;
    SurfData[eST_Impassable].MaxLeanAngle = 52.506832f;
    SurfData[eST_Impassable].AirHeight = 18.860273f;
    SurfData[eST_Impassable].PowderDepth1G = 29.275131f;
    SurfData[eST_Impassable].PowderDepth3G = 59.77236f;
    SurfData[eST_Impassable].PowderDamping = 2.974611f;
    SurfData[eST_Impassable].AutoBoostSpeed = 36.164536f;
    SurfData[eST_Impassable].AutoBoostFactor = 0.012f;
    SurfData[eST_Impassable].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Impassable].BackTurnHeadMult = 0.1f;
    SurfData[eST_Impassable].TurnKickFlare = 1.0f;
    SurfData[eST_Impassable].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Impassable].TurnAdjustRate = 20.0f;
    SurfData[eST_Impassable].LandingHardness = 1.0f;
    SurfData[eST_Impassable].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Impassable].IsResetSurface = false;

    SurfData[eST_BlackIce].Gravity = 980.0f;
    SurfData[eST_BlackIce].TerminalVelocity = 0.0f;
    SurfData[eST_BlackIce].Dig = 1.0f;
    SurfData[eST_BlackIce].MaxLeanAngle = 58.3f;
    SurfData[eST_BlackIce].AirHeight = 20.0f;
    SurfData[eST_BlackIce].PowderDepth1G = 10.0f;
    SurfData[eST_BlackIce].PowderDepth3G = 20.0f;
    SurfData[eST_BlackIce].PowderDamping = 30.0f;
    SurfData[eST_BlackIce].AutoBoostSpeed = 52.5f;
    SurfData[eST_BlackIce].AutoBoostFactor = 2.2f;
    SurfData[eST_BlackIce].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_BlackIce].BackTurnHeadMult = 0.1f;
    SurfData[eST_BlackIce].TurnKickFlare = 1.0f;
    SurfData[eST_BlackIce].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_BlackIce].TurnAdjustRate = 20.0f;
    SurfData[eST_BlackIce].LandingHardness = 1.0f;
    SurfData[eST_BlackIce].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_BlackIce].IsResetSurface = false;

    SurfData[eST_Grass].Gravity = 980.0f;
    SurfData[eST_Grass].TerminalVelocity = 0.0f;
    SurfData[eST_Grass].Dig = 1.0f;
    SurfData[eST_Grass].MaxLeanAngle = 58.3f;
    SurfData[eST_Grass].AirHeight = 20.0f;
    SurfData[eST_Grass].PowderDepth1G = 10.0f;
    SurfData[eST_Grass].PowderDepth3G = 20.0f;
    SurfData[eST_Grass].PowderDamping = 30.0f;
    SurfData[eST_Grass].AutoBoostSpeed = 52.5f;
    SurfData[eST_Grass].AutoBoostFactor = 2.2f;
    SurfData[eST_Grass].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Grass].BackTurnHeadMult = 0.1f;
    SurfData[eST_Grass].TurnKickFlare = 1.0f;
    SurfData[eST_Grass].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Grass].TurnAdjustRate = 20.0f;
    SurfData[eST_Grass].LandingHardness = 1.0f;
    SurfData[eST_Grass].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Grass].IsResetSurface = false;

    SurfData[eST_Pavement].Gravity = 980.0f;
    SurfData[eST_Pavement].TerminalVelocity = 0.0f;
    SurfData[eST_Pavement].Dig = 1.0f;
    SurfData[eST_Pavement].MaxLeanAngle = 58.3f;
    SurfData[eST_Pavement].AirHeight = 20.0f;
    SurfData[eST_Pavement].PowderDepth1G = 10.0f;
    SurfData[eST_Pavement].PowderDepth3G = 20.0f;
    SurfData[eST_Pavement].PowderDamping = 30.0f;
    SurfData[eST_Pavement].AutoBoostSpeed = 52.5f;
    SurfData[eST_Pavement].AutoBoostFactor = 2.2f;
    SurfData[eST_Pavement].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Pavement].BackTurnHeadMult = 0.1f;
    SurfData[eST_Pavement].TurnKickFlare = 1.0f;
    SurfData[eST_Pavement].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Pavement].TurnAdjustRate = 20.0f;
    SurfData[eST_Pavement].LandingHardness = 1.0f;
    SurfData[eST_Pavement].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Pavement].IsResetSurface = false;

    SurfData[eST_Concrete].Gravity = 980.0f;
    SurfData[eST_Concrete].TerminalVelocity = 0.0f;
    SurfData[eST_Concrete].Dig = 1.0f;
    SurfData[eST_Concrete].MaxLeanAngle = 58.3f;
    SurfData[eST_Concrete].AirHeight = 20.0f;
    SurfData[eST_Concrete].PowderDepth1G = 10.0f;
    SurfData[eST_Concrete].PowderDepth3G = 20.0f;
    SurfData[eST_Concrete].PowderDamping = 30.0f;
    SurfData[eST_Concrete].AutoBoostSpeed = 52.5f;
    SurfData[eST_Concrete].AutoBoostFactor = 2.2f;
    SurfData[eST_Concrete].SlopeFactorHeadMult = 1.1f;
    SurfData[eST_Concrete].BackTurnHeadMult = 0.1f;
    SurfData[eST_Concrete].TurnKickFlare = 1.0f;
    SurfData[eST_Concrete].TurnHeadAdjustRate = 27.0f;
    SurfData[eST_Concrete].TurnAdjustRate = 20.0f;
    SurfData[eST_Concrete].LandingHardness = 1.0f;
    SurfData[eST_Concrete].MaxLandingPenetrationVel = 0.0f;
    SurfData[eST_Concrete].IsResetSurface = false;

    SurfData[eST_Snow_Packed].WakeAlpha = 1.0f;
    SurfData[eST_Snow_Packed].WakeSpeed = 0.5f;
    SurfData[eST_Snow_Packed].CloudySprayActive = false;
    SurfData[eST_Snow_Packed].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Snow_Packed].ParticleSnowTrailActive = true;
    SurfData[eST_Snow_Packed].SnowBuildupAmount = 2.0f;
    SurfData[eST_Snow_Packed].ImpactActive = true;
    SurfData[eST_Snow_Packed].ImpactLarge = false;
    SurfData[eST_Snow_Packed].ImpactMultiplier = 0.15f;
    SurfData[eST_Snow_Packed].RockSprayChance = 0.0f;
    SurfData[eST_Snow_Packed].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Snow_Packed].LargeChunkySprayChanceScale = 0.1f;
    SurfData[eST_Snow_Packed].ChunksUseWakeVelocity = true;
    SurfData[eST_Snow_Packed].MinChunkWakeVelocityMult = 1.8f;
    SurfData[eST_Snow_Packed].MaxChunkWakeVelocityMult = 2.4f;
    SurfData[eST_Snow_Packed].HasVeryTightTurnWake = false;
    SurfData[eST_Snow_Packed].GrindingParticles = true;
    SurfData[eST_Snow_Packed].GrindingSparks = false;

    SurfData[eST_Snow_Loose].WakeAlpha = 1.0f;
    SurfData[eST_Snow_Loose].WakeSpeed = 0.78f;
    SurfData[eST_Snow_Loose].CloudySprayActive = true;
    SurfData[eST_Snow_Loose].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Snow_Loose].ParticleSnowTrailActive = true;
    SurfData[eST_Snow_Loose].SnowBuildupAmount = 3.0f;
    SurfData[eST_Snow_Loose].ImpactActive = true;
    SurfData[eST_Snow_Loose].ImpactLarge = false;
    SurfData[eST_Snow_Loose].ImpactMultiplier = 0.2f;
    SurfData[eST_Snow_Loose].RockSprayChance = 0.0f;
    SurfData[eST_Snow_Loose].SmallChunkySprayChanceScale = 1.1f;
    SurfData[eST_Snow_Loose].LargeChunkySprayChanceScale = 0.32f;
    SurfData[eST_Snow_Loose].ChunksUseWakeVelocity = true;
    SurfData[eST_Snow_Loose].MinChunkWakeVelocityMult = 1.2f;
    SurfData[eST_Snow_Loose].MaxChunkWakeVelocityMult = 1.3f;
    SurfData[eST_Snow_Loose].HasVeryTightTurnWake = false;
    SurfData[eST_Snow_Loose].GrindingParticles = true;
    SurfData[eST_Snow_Loose].GrindingSparks = false;

    SurfData[eST_Snow_Powder].WakeAlpha = 1.0f;
    SurfData[eST_Snow_Powder].WakeSpeed = 1.0f;
    SurfData[eST_Snow_Powder].CloudySprayActive = true;
    SurfData[eST_Snow_Powder].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Snow_Powder].ParticleSnowTrailActive = true;
    SurfData[eST_Snow_Powder].SnowBuildupAmount = 4.0f;
    SurfData[eST_Snow_Powder].ImpactActive = true;
    SurfData[eST_Snow_Powder].ImpactLarge = true;
    SurfData[eST_Snow_Powder].ImpactMultiplier = 0.2f;
    SurfData[eST_Snow_Powder].RockSprayChance = 0.0f;
    SurfData[eST_Snow_Powder].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Snow_Powder].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Snow_Powder].ChunksUseWakeVelocity = true;
    SurfData[eST_Snow_Powder].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Snow_Powder].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Snow_Powder].HasVeryTightTurnWake = true;
    SurfData[eST_Snow_Powder].GrindingParticles = true;
    SurfData[eST_Snow_Powder].GrindingSparks = false;

    SurfData[eST_Snow_DeepPowder].WakeAlpha = 1.0f;
    SurfData[eST_Snow_DeepPowder].WakeSpeed = 1.05f;
    SurfData[eST_Snow_DeepPowder].CloudySprayActive = true;
    SurfData[eST_Snow_DeepPowder].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Snow_DeepPowder].ParticleSnowTrailActive = true;
    SurfData[eST_Snow_DeepPowder].SnowBuildupAmount = 5.0f;
    SurfData[eST_Snow_DeepPowder].ImpactActive = true;
    SurfData[eST_Snow_DeepPowder].ImpactLarge = true;
    SurfData[eST_Snow_DeepPowder].ImpactMultiplier = 0.2f;
    SurfData[eST_Snow_DeepPowder].RockSprayChance = 0.0f;
    SurfData[eST_Snow_DeepPowder].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Snow_DeepPowder].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Snow_DeepPowder].ChunksUseWakeVelocity = true;
    SurfData[eST_Snow_DeepPowder].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Snow_DeepPowder].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Snow_DeepPowder].HasVeryTightTurnWake = true;
    SurfData[eST_Snow_DeepPowder].GrindingParticles = true;
    SurfData[eST_Snow_DeepPowder].GrindingSparks = false;

    SurfData[eST_Ice_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Ice_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Ice_Surface].CloudySprayActive = false;
    SurfData[eST_Ice_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Ice_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Ice_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Ice_Surface].ImpactActive = false;
    SurfData[eST_Ice_Surface].ImpactLarge = false;
    SurfData[eST_Ice_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Ice_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Ice_Surface].SmallChunkySprayChanceScale = 0.5f;
    SurfData[eST_Ice_Surface].LargeChunkySprayChanceScale = 0.0f;
    SurfData[eST_Ice_Surface].ChunksUseWakeVelocity = false;
    SurfData[eST_Ice_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Ice_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Ice_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Ice_Surface].GrindingParticles = true;
    SurfData[eST_Ice_Surface].GrindingSparks = false;

    SurfData[eST_Water_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Water_Surface].WakeSpeed = 0.5f;
    SurfData[eST_Water_Surface].CloudySprayActive = false;
    SurfData[eST_Water_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Water_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Water_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Water_Surface].ImpactActive = false;
    SurfData[eST_Water_Surface].ImpactLarge = false;
    SurfData[eST_Water_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Water_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Water_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Water_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Water_Surface].ChunksUseWakeVelocity = true;
    SurfData[eST_Water_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Water_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Water_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Water_Surface].GrindingParticles = false;
    SurfData[eST_Water_Surface].GrindingSparks = false;

    SurfData[eST_Slush_Surface].WakeAlpha = 0.75f;
    SurfData[eST_Slush_Surface].WakeSpeed = 0.4f;
    SurfData[eST_Slush_Surface].CloudySprayActive = false;
    SurfData[eST_Slush_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Slush_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Slush_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Slush_Surface].ImpactActive = false;
    SurfData[eST_Slush_Surface].ImpactLarge = false;
    SurfData[eST_Slush_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Slush_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Slush_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Slush_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Slush_Surface].ChunksUseWakeVelocity = true;
    SurfData[eST_Slush_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Slush_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Slush_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Slush_Surface].GrindingParticles = false;
    SurfData[eST_Slush_Surface].GrindingSparks = false;

    SurfData[eST_Rock_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Rock_Surface].WakeSpeed = 1.0f;
    SurfData[eST_Rock_Surface].CloudySprayActive = false;
    SurfData[eST_Rock_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Rock_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Rock_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Rock_Surface].ImpactActive = false;
    SurfData[eST_Rock_Surface].ImpactLarge = false;
    SurfData[eST_Rock_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Rock_Surface].RockSprayChance = 0.2f;
    SurfData[eST_Rock_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Rock_Surface].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Rock_Surface].ChunksUseWakeVelocity = true;
    SurfData[eST_Rock_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Rock_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Rock_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Rock_Surface].GrindingParticles = false;
    SurfData[eST_Rock_Surface].GrindingSparks = true;

    SurfData[eST_Rock_WipeOut].WakeAlpha = 0.0f;
    SurfData[eST_Rock_WipeOut].WakeSpeed = 1.0f;
    SurfData[eST_Rock_WipeOut].CloudySprayActive = false;
    SurfData[eST_Rock_WipeOut].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Rock_WipeOut].ParticleSnowTrailActive = false;
    SurfData[eST_Rock_WipeOut].SnowBuildupAmount = 0.0f;
    SurfData[eST_Rock_WipeOut].ImpactActive = false;
    SurfData[eST_Rock_WipeOut].ImpactLarge = false;
    SurfData[eST_Rock_WipeOut].ImpactMultiplier = 0.0f;
    SurfData[eST_Rock_WipeOut].RockSprayChance = 0.2f;
    SurfData[eST_Rock_WipeOut].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Rock_WipeOut].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Rock_WipeOut].ChunksUseWakeVelocity = true;
    SurfData[eST_Rock_WipeOut].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Rock_WipeOut].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Rock_WipeOut].HasVeryTightTurnWake = false;
    SurfData[eST_Rock_WipeOut].GrindingParticles = false;
    SurfData[eST_Rock_WipeOut].GrindingSparks = true;

    SurfData[eST_Gravel_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Gravel_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Gravel_Surface].CloudySprayActive = false;
    SurfData[eST_Gravel_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Gravel_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Gravel_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Gravel_Surface].ImpactActive = false;
    SurfData[eST_Gravel_Surface].ImpactLarge = false;
    SurfData[eST_Gravel_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Gravel_Surface].RockSprayChance = 0.6f;
    SurfData[eST_Gravel_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Gravel_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Gravel_Surface].ChunksUseWakeVelocity = true;
    SurfData[eST_Gravel_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Gravel_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Gravel_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Gravel_Surface].GrindingParticles = false;
    SurfData[eST_Gravel_Surface].GrindingSparks = true;

    SurfData[eST_Wood_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Wood_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Wood_Surface].CloudySprayActive = false;
    SurfData[eST_Wood_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Wood_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Wood_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Wood_Surface].ImpactActive = false;
    SurfData[eST_Wood_Surface].ImpactLarge = false;
    SurfData[eST_Wood_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Wood_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Wood_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Wood_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Wood_Surface].ChunksUseWakeVelocity = true;
    SurfData[eST_Wood_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Wood_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Wood_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Wood_Surface].GrindingParticles = true;
    SurfData[eST_Wood_Surface].GrindingSparks = false;

    SurfData[eST_Metal_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Metal_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Metal_Surface].CloudySprayActive = false;
    SurfData[eST_Metal_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Metal_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Metal_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Metal_Surface].ImpactActive = false;
    SurfData[eST_Metal_Surface].ImpactLarge = false;
    SurfData[eST_Metal_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Metal_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Metal_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Metal_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Metal_Surface].ChunksUseWakeVelocity = true;
    SurfData[eST_Metal_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Metal_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Metal_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Metal_Surface].GrindingParticles = false;
    SurfData[eST_Metal_Surface].GrindingSparks = true;

    SurfData[eST_Glass_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Glass_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Glass_Surface].CloudySprayActive = false;
    SurfData[eST_Glass_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Glass_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Glass_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Glass_Surface].ImpactActive = false;
    SurfData[eST_Glass_Surface].ImpactLarge = false;
    SurfData[eST_Glass_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Glass_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Glass_Surface].SmallChunkySprayChanceScale = 0.5f;
    SurfData[eST_Glass_Surface].LargeChunkySprayChanceScale = 0.0f;
    SurfData[eST_Glass_Surface].ChunksUseWakeVelocity = false;
    SurfData[eST_Glass_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Glass_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Glass_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Glass_Surface].GrindingParticles = true;
    SurfData[eST_Glass_Surface].GrindingSparks = false;

    SurfData[eST_Sand_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Sand_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Sand_Surface].CloudySprayActive = false;
    SurfData[eST_Sand_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Sand_Surface].ParticleSnowTrailActive = false;
    SurfData[eST_Sand_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Sand_Surface].ImpactActive = false;
    SurfData[eST_Sand_Surface].ImpactLarge = false;
    SurfData[eST_Sand_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Sand_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Sand_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Sand_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Sand_Surface].ChunksUseWakeVelocity = true;
    SurfData[eST_Sand_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Sand_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Sand_Surface].HasVeryTightTurnWake = false;
    SurfData[eST_Sand_Surface].GrindingParticles = false;
    SurfData[eST_Sand_Surface].GrindingSparks = false;

    SurfData[eST_Impassable].WakeAlpha = 1.0f;
    SurfData[eST_Impassable].WakeSpeed = 1.05f;
    SurfData[eST_Impassable].CloudySprayActive = true;
    SurfData[eST_Impassable].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Impassable].ParticleSnowTrailActive = true;
    SurfData[eST_Impassable].SnowBuildupAmount = 5.0f;
    SurfData[eST_Impassable].ImpactActive = true;
    SurfData[eST_Impassable].ImpactLarge = true;
    SurfData[eST_Impassable].ImpactMultiplier = 0.2f;
    SurfData[eST_Impassable].RockSprayChance = 0.0f;
    SurfData[eST_Impassable].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Impassable].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Impassable].ChunksUseWakeVelocity = true;
    SurfData[eST_Impassable].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Impassable].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Impassable].HasVeryTightTurnWake = true;
    SurfData[eST_Impassable].GrindingParticles = true;
    SurfData[eST_Impassable].GrindingSparks = false;

    SurfData[eST_BlackIce].WakeAlpha = 0.0f;
    SurfData[eST_BlackIce].WakeSpeed = 1.0f;
    SurfData[eST_BlackIce].CloudySprayActive = false;
    SurfData[eST_BlackIce].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_BlackIce].ParticleSnowTrailActive = false;
    SurfData[eST_BlackIce].SnowBuildupAmount = 0.0f;
    SurfData[eST_BlackIce].ImpactActive = false;
    SurfData[eST_BlackIce].ImpactLarge = false;
    SurfData[eST_BlackIce].ImpactMultiplier = 0.0f;
    SurfData[eST_BlackIce].RockSprayChance = 0.0f;
    SurfData[eST_BlackIce].SmallChunkySprayChanceScale = 0.4f;
    SurfData[eST_BlackIce].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_BlackIce].ChunksUseWakeVelocity = false;
    SurfData[eST_BlackIce].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_BlackIce].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_BlackIce].HasVeryTightTurnWake = false;
    SurfData[eST_BlackIce].GrindingParticles = true;
    SurfData[eST_BlackIce].GrindingSparks = false;

    SurfData[eST_Grass].WakeAlpha = 0.0f;
    SurfData[eST_Grass].WakeSpeed = 1.0f;
    SurfData[eST_Grass].CloudySprayActive = false;
    SurfData[eST_Grass].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Grass].ParticleSnowTrailActive = false;
    SurfData[eST_Grass].SnowBuildupAmount = 0.0f;
    SurfData[eST_Grass].ImpactActive = false;
    SurfData[eST_Grass].ImpactLarge = false;
    SurfData[eST_Grass].ImpactMultiplier = 0.0f;
    SurfData[eST_Grass].RockSprayChance = 0.0f;
    SurfData[eST_Grass].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Grass].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Grass].ChunksUseWakeVelocity = true;
    SurfData[eST_Grass].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Grass].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Grass].HasVeryTightTurnWake = false;
    SurfData[eST_Grass].GrindingParticles = false;
    SurfData[eST_Grass].GrindingSparks = false;

    SurfData[eST_Pavement].WakeAlpha = 0.0f;
    SurfData[eST_Pavement].WakeSpeed = 1.0f;
    SurfData[eST_Pavement].CloudySprayActive = false;
    SurfData[eST_Pavement].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Pavement].ParticleSnowTrailActive = false;
    SurfData[eST_Pavement].SnowBuildupAmount = 0.0f;
    SurfData[eST_Pavement].ImpactActive = false;
    SurfData[eST_Pavement].ImpactLarge = false;
    SurfData[eST_Pavement].ImpactMultiplier = 0.0f;
    SurfData[eST_Pavement].RockSprayChance = 0.2f;
    SurfData[eST_Pavement].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Pavement].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Pavement].ChunksUseWakeVelocity = true;
    SurfData[eST_Pavement].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Pavement].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Pavement].HasVeryTightTurnWake = false;
    SurfData[eST_Pavement].GrindingParticles = false;
    SurfData[eST_Pavement].GrindingSparks = true;

    SurfData[eST_Concrete].WakeAlpha = 0.0f;
    SurfData[eST_Concrete].WakeSpeed = 1.0f;
    SurfData[eST_Concrete].CloudySprayActive = false;
    SurfData[eST_Concrete].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Concrete].ParticleSnowTrailActive = false;
    SurfData[eST_Concrete].SnowBuildupAmount = 0.0f;
    SurfData[eST_Concrete].ImpactActive = false;
    SurfData[eST_Concrete].ImpactLarge = false;
    SurfData[eST_Concrete].ImpactMultiplier = 0.0f;
    SurfData[eST_Concrete].RockSprayChance = 0.0f;
    SurfData[eST_Concrete].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Concrete].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Concrete].ChunksUseWakeVelocity = true;
    SurfData[eST_Concrete].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Concrete].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Concrete].HasVeryTightTurnWake = false;
    SurfData[eST_Concrete].GrindingParticles = false;
    SurfData[eST_Concrete].GrindingSparks = true;

    // The slip friction curves, one per surface.
    MEM_copy(SurfData[eST_Snow_Packed].SlipFriction, slipFriction_Snow_Packed, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Snow_Loose].SlipFriction, slipFriction_Snow_Loose, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Snow_Powder].SlipFriction, slipFriction_Snow_Powder, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Snow_DeepPowder].SlipFriction, slipFriction_Snow_DeepPowder,
        sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Ice_Surface].SlipFriction, slipFriction_Ice_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Water_Surface].SlipFriction, slipFriction_Water_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Slush_Surface].SlipFriction, slipFriction_Slush_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Rock_Surface].SlipFriction, slipFriction_Rock_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Rock_WipeOut].SlipFriction, slipFriction_Rock_WipeOut, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Gravel_Surface].SlipFriction, slipFriction_Gravel_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Wood_Surface].SlipFriction, slipFriction_Wood_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Metal_Surface].SlipFriction, slipFriction_Metal_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Glass_Surface].SlipFriction, slipFriction_Glass_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Sand_Surface].SlipFriction, slipFriction_Sand_Surface, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Impassable].SlipFriction, slipFriction_Impassable, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_BlackIce].SlipFriction, slipFriction_BlackIce, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Grass].SlipFriction, slipFriction_Grass, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Pavement].SlipFriction, slipFriction_Pavement, sizeof(SurfData[0].SlipFriction));
    MEM_copy(SurfData[eST_Concrete].SlipFriction, slipFriction_Concrete, sizeof(SurfData[0].SlipFriction));
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", purge__14cSurfPropCache);
#ifdef SKIP_ASM
// Releases the surface property cache; does nothing in this build.
void cSurfPropCache::purge()
{
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", __11cPS2MemCard);
#ifdef SKIP_ASM
cPS2MemCard::cPS2MemCard()
{
    cPS2MemCard::Init();
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", _$_11cPS2MemCard);
#ifdef SKIP_ASM
cPS2MemCard::~cPS2MemCard()
{
    cPS2MemCard::CleanUp();
    if (mIconFileData != 0) {
        MEM_free(mIconFileData);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", Init__11cPS2MemCard);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Puts the memory-card object into its idle state.
void cPS2MemCard::Init()
{
    mTitleOffsLF = 0x1C;
    mState = 0;
    mDevice = 0;
    mGetInfoDevice = 0;
    mGetInfoPending = 0;
    unk_04C = 0;
    mcInfoType = 0;
    mcInfoFree = 0;
    mcResult = 0;
    mFileDescriptor = -1;
    mCurrentFileSlot = -1;
    mIconFileHandle = -1;
    mMaxFiles = 6;
    unk_050 = 0;
    mNumDirTable = 0;
    mTransferSize = 0;
    mDataSize = 0;
    mBuffer = 0;
    mIconFileData = 0;
    mIconFileSize = 0;
    mReadFailed = 0;
    mWriteFailed = 0;
    mcInfoFormat = 0;
    mScanFileSlot = 0;
    mOpenMode = 0;
    mSeekOrigin = 0;
    mSeekOffset = 0;
    mFileInfoValid = false;
    MEM_fill(mFileName, 0, sizeof(mFileName));
    MEM_fill(mFilePath, 0, sizeof(mFilePath));
    MEM_fill(mIconFilePath, 0, sizeof(mIconFilePath));
    MEM_fill(mDirPattern, 0, sizeof(mDirPattern));
    for (int i = 0; i < 2; i++) {
        mDevices[i].mType = 0;
        mDevices[i].mFreeClusters = 0;
        mDevices[i].mLastError = 0;
        mDevices[i].mFormat = 0;
        mDevices[i].mCardChanged = 0;
    }
    MEM_fill(&mFileDirEntry, 0, sizeof(mFileDirEntry));
    MEM_fill(mFileSlots, 0, sizeof(mFileSlots));
    MEM_fill(mDirTable, 0, sizeof(mDirTable));
    MEM_fill(mSourceIconPath, 0, sizeof(mSourceIconPath));
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetDir1__11cPS2MemCardPUs);
#ifdef SKIP_ASM
void cPS2MemCard::GetDir1(unsigned short* name)
{
    char buf[1000];
    strcpy2(buf, name);
    GetDir(buf);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetDir__11cPS2MemCardPCc);
#ifdef SKIP_ASM
void cPS2MemCard::GetDir(const char* name)
{
    strcpy(mDirPattern, name);
    enterState(kState_GetDir);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueGetDir__11cPS2MemCard);
#ifdef SKIP_ASM

// Issues the directory listing of cPS2MemCard::GetDir: clears the directory table (mDirTable, 0x1000 bytes) and calls
// sceMcGetDir (sceMcGetDir) on the current port (mDevice) with the pattern mDirPattern, for at most 6 entries.
void cPS2MemCard::issueGetDir()
{
    MEM_fill(mDirTable, 0, sizeof(mDirTable));
    mcResult = sceMcGetDir(mDevice, 0, mDirPattern, 0, 6, (char*)mDirTable);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_GetDirWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startReadFileInfo__11cPS2MemCardi);
#ifdef SKIP_ASM
void cPS2MemCard::startReadFileInfo(int fileSlot)
{
    mCurrentFileSlot = fileSlot;
    enterState(kState_GetFileInfo);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueGetFileInfo__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueGetFileInfo()
{
    mFileInfoValid = false;
    strcpy(mFileName, mFileSlots[mCurrentFileSlot].mFileName);
    sprintf(mFilePath, "/%s/%s", mFileName, mFileName);
    mcResult = sceMcGetDir(mDevice, 0, mFilePath, 0, 1, &mFileDirEntry);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_GetFileInfoWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", Format__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::Format()
{
    enterState(kState_Format);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueFormat__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueFormat()
{
    mcResult = sceMcFormat(mDevice, 0);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_FormatWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", DeleteFileSlot__11cPS2MemCardi);
#ifdef SKIP_ASM
void cPS2MemCard::DeleteFileSlot(int fileSlot)
{
    mCurrentFileSlot = fileSlot;
    enterState(kState_Delete);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetDataSize__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::GetDataSize()
{
    return (int)mFileDirEntry.m_fileSizeByte;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetDataSize__11cPS2MemCardi);
#ifdef SKIP_ASM
void cPS2MemCard::SetDataSize(int val)
{
    mDataSize = val;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startDeleteSave__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::startDeleteSave()
{
    mFileInfoValid = false;
    strcpy(mFileName, mFileSlots[mCurrentFileSlot].mFileName);
    sprintf(mFilePath, "/%s/%s", mFileName, mFileName);
    enterState(kState_DeleteFile);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", CheckDevice__11cPS2MemCardi);
#ifdef SKIP_ASM
void cPS2MemCard::CheckDevice(int device)
{
    mDevice = device;
    if (IsBusy() == 0) {
        mGetInfoDevice = device;
        enterState(kState_GetInfo);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", ClearCardChanged__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::ClearCardChanged()
{
    mDevices[mDevice].mCardChanged = 0;
    if (mDevices[mDevice].mLastError == tPS2MemCardDevice::kMcResChangedCard) {
        mDevices[mDevice].mLastError = 0;
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", CreateFileSlot__11cPS2MemCardPCc);
#ifdef SKIP_ASM
void cPS2MemCard::CreateFileSlot(const char* name)
{
    strcpy(mFileName, name);
    sprintf(mFilePath, "/%s", mFileName);
    enterState(kState_Create);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", CreateFileSlot1__11cPS2MemCardPUs);
#ifdef SKIP_ASM
void cPS2MemCard::CreateFileSlot1(unsigned short* name)
{
    strcpy2(mFileName, name);
    sprintf(mFilePath, "/%s", mFileName);
    enterState(kState_Create);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", StartFileSlotWrite1__11cPS2MemCardPUsii);
#ifdef SKIP_ASM
void cPS2MemCard::StartFileSlotWrite1(unsigned short* wname, int writeBuffer, int writeSize)
{
    strcpy2(mFileName, wname);
    sprintf(mFilePath, "/%s/%s", mFileName, mFileName);
    mBuffer = writeBuffer;
    mTransferSize = writeSize;
    enterState(kState_Write);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", StartFileSlotWrite__11cPS2MemCardPCcii);
#ifdef SKIP_ASM
void cPS2MemCard::StartFileSlotWrite(const char* src, int writeBuffer, int writeSize)
{
    strcpy(mFileName, src);
    sprintf(mFilePath, "/%s/%s", mFileName, mFileName);
    mBuffer = writeBuffer;
    mTransferSize = writeSize;
    enterState(kState_Write);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", StartFileSlotWrite2__11cPS2MemCardiii);
#ifdef SKIP_ASM

// Starts writing a save file into an existing file slot: copies the slot's name into a 64-byte stack buffer
// (cPS2MemCard::getFileSlotName) and passes it, writeBuffer and writeSize to the card's virtual slot 36
// (cPS2MemCard::StartFileSlotWrite).
void cPS2MemCard::StartFileSlotWrite2(int fileSlot, int writeBuffer, int writeSize)
{
    char name[64];
    getFileSlotName(fileSlot, name);
    StartFileSlotWrite(name, writeBuffer, writeSize);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", WriteData__11cPS2MemCardii);
#ifdef SKIP_ASM
void cPS2MemCard::WriteData(int buffer, int transferSize)
{
    mBuffer = buffer;
    mTransferSize = transferSize;
    enterState(kState_WriteData);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsWriteWaiting__11cPS2MemCard);
#ifdef SKIP_ASM
bool cPS2MemCard::IsWriteWaiting()
{
    return mState == kState_WriteWaiting;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetWriteFailed__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::SetWriteFailed()
{
    mWriteFailed = 1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetWriteClose__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::SetWriteClose()
{
    enterState(kState_WriteClose);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startLoadFile__11cPS2MemCardPcii);
#ifdef SKIP_ASM
void cPS2MemCard::startLoadFile(char* src, int readBuffer, int readSize)
{
    strcpy(mFileName, src);
    sprintf(mFilePath, "/%s/%s", mFileName, mFileName);
    mBuffer = readBuffer;
    mTransferSize = readSize;
    enterState(kState_Read);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", StartFileSlotRead__11cPS2MemCardiii);
#ifdef SKIP_ASM
void cPS2MemCard::StartFileSlotRead(int fileSlot, int buffer, int transferSize)
{
    char name[64];
    getFileSlotName(fileSlot, name);
    startLoadFile(name, buffer, transferSize);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", ReadData__11cPS2MemCardii);
#ifdef SKIP_ASM
void cPS2MemCard::ReadData(int buffer, int transferSize)
{
    mBuffer = buffer;
    mTransferSize = transferSize;
    enterState(kState_ReadData);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsReadWaiting__11cPS2MemCard);
#ifdef SKIP_ASM
bool cPS2MemCard::IsReadWaiting()
{
    return mState == kState_ReadWaiting;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetReadFailed__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::SetReadFailed()
{
    mReadFailed = 1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetReadClose__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::SetReadClose()
{
    enterState(kState_ReadClose);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", enterState__11cPS2MemCardi);
#ifdef SKIP_ASM
// The save's icon.sys, as Sony's libmc lays it out.
struct sIconSys {
    char head[4];               // 0x000
    unsigned short reserv1;     // 0x004
    unsigned short offsLF;      // 0x006
    unsigned int reserv2;       // 0x008
    unsigned int transRate;     // 0x00C
    int bgColor[4][4];          // 0x010
    float lightDir[3][4];       // 0x050
    float lightColor[3][4];     // 0x080
    float ambient[4];           // 0x0B0
    short title[34];            // 0x0C0
    char fnameView[64];         // 0x104
    char fnameCopy[64];         // 0x144
    char fnameDel[64];          // 0x184
    char reserve3[512];         // 0x1C4
};
extern sIconSys cPS2MemCard_iconSys;

// Which of the three icons a state is about.
static inline int iconOf(int state, int second, int third)
{
    return state == second ? 1 : (state == third ? 2 : 0);
}

// Enters a state and starts its work on the card; Update waits for the end of it.
void cPS2MemCard::enterState(int state)
{
    mState = state;
    switch (state) {
    case kState_Error: {
        mDevices[mDevice].mLastError = mcResult;
        if (mIconFileData != 0) {
            MEM_free(mIconFileData);
            mIconFileData = 0;
        }
        if (mFileDescriptor >= 0) {
            mcResult = sceMcClose(mFileDescriptor);
            if (mcResult >= 0) {
                enterState(kState_ErrorClose);
            }
            mFileDescriptor = -1;
        }
        mBuffer = 0;
        mCurrentFileSlot = -1;
        mTransferSize = 0;
        break;
    }
    case kState_GetInfo:
        startGetInfo();
        break;
    case kState_CreateDir: {
        mWriteFailed = 0;
        mcResult = sceMcMkdir(mDevice, 0, mFilePath);
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_CreateOpenIconSys: {
        sprintf(mIconFilePath, "%s/%s", mFilePath, "icon.sys");
        mcResult = sceMcOpen(mDevice, 0, mIconFilePath, kOpenForWriting);
        mFileDescriptor = -1;
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_CreateWriteIconSys: {
        MEM_fill(&cPS2MemCard_iconSys, 0, sizeof(cPS2MemCard_iconSys));
        memcpy(&cPS2MemCard_iconSys, "PS2D", 5);
        AsciiToShiftJIS(cPS2MemCard_iconSys.title, mTitle);
        if (mTitleOffsLF > 0)
            cPS2MemCard_iconSys.offsLF = mTitleOffsLF;
        else
            cPS2MemCard_iconSys.offsLF = (int)strlen(mTitle) * 2;
        cPS2MemCard_iconSys.transRate = 0x60;
        MEM_copy(cPS2MemCard_iconSys.bgColor, iconBgColor, sizeof(cPS2MemCard_iconSys.bgColor));
        MEM_copy(cPS2MemCard_iconSys.lightDir, iconLightDir, sizeof(cPS2MemCard_iconSys.lightDir));
        MEM_copy(cPS2MemCard_iconSys.lightColor, iconLightColor, sizeof(cPS2MemCard_iconSys.lightColor));
        MEM_copy(cPS2MemCard_iconSys.ambient, iconAmbient, sizeof(cPS2MemCard_iconSys.ambient));
        strcpy(cPS2MemCard_iconSys.fnameView, iconFileNames[0]);
        strcpy(cPS2MemCard_iconSys.fnameCopy, iconFileNames[1]);
        strcpy(cPS2MemCard_iconSys.fnameDel, iconFileNames[2]);
        mcResult = sceMcWrite(mFileDescriptor, (int)&cPS2MemCard_iconSys, sizeof(cPS2MemCard_iconSys));
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_CreateCloseIconSys: {
        mcResult = sceMcClose(mFileDescriptor);
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(kState_Error);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case kState_CreateLoadIcon1: case kState_CreateLoadIcon2: case kState_CreateLoadIcon3: {
        char path[64];
        if (mIconFileData != 0) {
            MEM_free(mIconFileData);
            mIconFileData = 0;
        }
        int icon = iconOf(mState, kState_CreateLoadIcon2, kState_CreateLoadIcon3);
        sprintf(path, "%s/%s", mSourceIconPath, iconFileNames[icon]);
        mIconFileHandle = ASYNCFILE_load(path, 0x100);
        break;
    }
    case kState_CreateOpenIcon1: case kState_CreateOpenIcon2: case kState_CreateOpenIcon3: {
        int icon = iconOf(mState, kState_CreateOpenIcon2, kState_CreateOpenIcon3);
        sprintf(mIconFilePath, "/%s/%s", mFileName, iconFileNames[icon]);
        mcResult = sceMcOpen(mDevice, 0, mIconFilePath, kOpenForWriting);
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(kState_Error);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case kState_CreateWriteIcon1: case kState_CreateWriteIcon2: case kState_CreateWriteIcon3: {
        mcResult = sceMcWrite(mFileDescriptor, (int)mIconFileData, mIconFileSize);
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_CreateCloseIcon1: case kState_CreateCloseIcon2: case kState_CreateCloseIcon3: {
        if (mIconFileData != 0) {
            MEM_free(mIconFileData);
            mIconFileData = 0;
        }
        mcResult = sceMcClose(mFileDescriptor);
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(kState_Error);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case kState_WriteOpen: {
        mcResult = sceMcOpen(mDevice, 0, mFilePath, kOpenForWriting);
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(kState_Error);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case kState_WriteData: {
        mcResult = sceMcWrite(mFileDescriptor, mBuffer, mTransferSize);
        mBuffer = 0;
        mTransferSize = 0;
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_WriteClose:
        if (mFileDescriptor >= 0) {
            mcResult = sceMcClose(mFileDescriptor);
            if (mcResult < 0) {
                mFileDescriptor = -1;
                enterState(kState_Error);
            } else {
                mFileDescriptor = -1;
            }
        } else {
            enterState(kState_WriteDone);
        }
        break;
    case kState_ReadOpen: {
        mReadFailed = 0;
        mcResult = sceMcOpen(mDevice, 0, mFilePath, kOpenForReading);
        mFileDescriptor = -1;
        if (mcResult != 0)
            enterState(kState_Error);
        break;
    }
    case kState_ReadData: {
        mcResult = sceMcRead(mFileDescriptor, mBuffer, mTransferSize);
        if (mcResult != 0)
            enterState(kState_Error);
        break;
    }
    case kState_ReadClose:
        if (mFileDescriptor >= 0) {
            mcResult = sceMcClose(mFileDescriptor);
            if (mcResult < 0) {
                mFileDescriptor = -1;
                enterState(kState_Error);
            } else {
                mFileDescriptor = -1;
            }
        } else {
            enterState(kState_ReadDone);
        }
        break;
    case kState_DeleteFile: {
        mDevices[mDevice].mLastError = 0;
        mcResult = sceMcDelete(mDevice, 0, mFilePath);
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_DeleteIcon1: case kState_DeleteIcon2: case kState_DeleteIcon3: {
        int icon = iconOf(mState, kState_DeleteIcon2, kState_DeleteIcon3);
        sprintf(mIconFilePath, "/%s/%s", mFileName, iconFileNames[icon]);
        mcResult = sceMcDelete(mDevice, 0, mIconFilePath);
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_DeleteIconSys: {
        sprintf(mIconFilePath, "/%s/%s", mFileName, "icon.sys");
        mcResult = sceMcDelete(mDevice, 0, mIconFilePath);
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_DeleteDir: {
        mcResult = sceMcDelete(mDevice, 0, mFileName);
        if (mcResult < 0)
            enterState(kState_Error);
        break;
    }
    case kState_Scan:
        for (mScanFileSlot = 0; mScanFileSlot < mMaxFiles; mScanFileSlot++) {
            if (HasFileName(mScanFileSlot)) {
                sprintf(mIconFilePath, "/%s/%s", mFileSlots[mScanFileSlot].mFileName, "icon.sys");
                enterState(kState_ScanOpenIconSys);
                break;
            }
        }
        break;
    case kState_ScanOpenIconSys: {
        mcResult = sceMcOpen(mDevice, 0, mIconFilePath, kOpenForReading);
        if (mcResult < 0) {
            mFileDescriptor = -1;
            markIconSysUnreadable(mScanFileSlot);
            enterState(kState_ScanNext);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case kState_ScanReadIconSys: {
        mcResult = sceMcRead(mFileDescriptor, (int)&cPS2MemCard_iconSys, sizeof(cPS2MemCard_iconSys));
        if (mcResult < 0) {
            markIconSysUnreadable(mScanFileSlot);
            enterState(kState_ScanCloseBroken);
        }
        break;
    }
    case kState_ScanCloseIconSys: {
        mcResult = sceMcClose(mFileDescriptor);
        if (mcResult < 0) {
            enterState(kState_ScanNext);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case kState_ScanFile: {
        mFileInfoValid = false;
        sprintf(mFilePath, "/%s/%s", mFileSlots[mScanFileSlot].mFileName, mFileSlots[mScanFileSlot].mFileName);
        MEM_fill(&mFileDirEntry, 0, sizeof(mFileDirEntry));
        mcResult = sceMcGetDir(mDevice, 0, mFilePath, 0, 1, &mFileDirEntry);
        if (mcResult < 0)
            enterState(kState_ScanNext);
        break;
    }
    case kState_ScanIcon1: case kState_ScanIcon2: case kState_ScanIcon3: {
        int icon = iconOf(mState, kState_ScanIcon2, kState_ScanIcon3);
        sprintf(mIconFilePath, "/%s/%s", mFileSlots[mScanFileSlot].mFileName, iconFileNames[icon]);
        MEM_fill(&mFileDirEntry, 0, sizeof(mFileDirEntry));
        mcResult = sceMcGetDir(mDevice, 0, mIconFilePath, 0, 1, &mFileDirEntry);
        if (mcResult < 0)
            enterState(kState_ScanNext);
        break;
    }
    case kState_ScanCloseBroken: {
        mcResult = sceMcClose(mFileDescriptor);
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(kState_ScanNext);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case kState_ErrorClose: case kState_GetInfoWait: case kState_GetDirWait: case kState_ScanNext:
    case kState_FormatWait: case kState_Write: case kState_WriteDone: case kState_Read: case kState_ReadDone:
    case kState_GetFileInfoWait: case kState_WriteWaiting: case kState_ReadWaiting: case kState_ListDirWait:
    case kState_OpenFileWait: case kState_SeekFileWait: case kState_ReadFileWait: case kState_WriteFileWait:
    case kState_FlushFileWait: case kState_CloseFileWait: case kState_MakeDirWait: case kState_DeletePathWait:
        break;
    default:
        if (mGetInfoPending == 0)
            startGetInfo();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startGetInfo__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::startGetInfo()
{
    mcInfoType = 0;
    mTransferSize = 0;
    mcInfoFormat = 0;
    mcInfoFree = 0;
    mGetInfoPending = sceMcGetInfo(mDevice, 0, &mcInfoType, &mcInfoFree, &mcInfoFormat) == 0;
    unk_04C = 5;
    return mGetInfoPending;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsBusy__11cPS2MemCard);
#ifdef SKIP_ASM
bool cPS2MemCard::IsBusy()
{
    if (mState != 0 || mGetInfoPending != 0) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", DidFormatFail__11cPS2MemCard);
#ifdef SKIP_ASM
// Tests whether the last card operation in the current port failed.
bool cPS2MemCard::DidFormatFail()
{
    switch (mDevices[mDevice].mLastError) {
    case tPS2MemCardDevice::kMcResChangedCard:
    case tPS2MemCardDevice::kMcResFullDevice:
    case tPS2MemCardDevice::kMcResFailReplace:
    case -9:
    case tPS2MemCardDevice::kMcResUnknown:
    case tPS2MemCardDevice::kMcResShortRead:
    case tPS2MemCardDevice::kMcResNotPS2Card:
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetLastError__11cPS2MemCardi);
#ifdef SKIP_ASM
// Returns the last libmc result of a port (mLastError of device record mDevices[i]) when it is one of the codes the
// driver knows (0, -1 .. -7, -10001, -10002), and -10 for anything else (-8, -9, -10, other negatives, positives).
int cPS2MemCard::GetLastError(int i)
{
    switch (mDevices[i].mLastError) {
    case tPS2MemCardDevice::kMcResNotPS2Card:
    case tPS2MemCardDevice::kMcResShortRead:
    case tPS2MemCardDevice::kMcResUpLimitHandle:
    case tPS2MemCardDevice::kMcResNotEmpty:
    case tPS2MemCardDevice::kMcResDeniedPermit:
    case tPS2MemCardDevice::kMcResNoEntry:
    case tPS2MemCardDevice::kMcResFullDevice:
    case tPS2MemCardDevice::kMcResNoFormat:
    case tPS2MemCardDevice::kMcResChangedCard:
    case tPS2MemCardDevice::kMcResSucceed:
        return mDevices[i].mLastError;
    case tPS2MemCardDevice::kMcResUnknown:
    case -9:
    case tPS2MemCardDevice::kMcResFailReplace:
    default:
        return tPS2MemCardDevice::kMcResUnknown;
    }
}
#endif

//99.38%
INCLUDE_ASM("util/bxps2memcard", DidErrorOccur__11cPS2MemCard);
#ifdef SKIP_ASM
bool cPS2MemCard::DidErrorOccur()
{
    return GetLastError(mDevice) != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", clearDeviceInfo__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::clearDeviceInfo()
{
    mDevices[mDevice].mType = 0;
    mDevices[mDevice].mFreeClusters = 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", clearDirData__11cPS2MemCard);
#ifdef SKIP_ASM

// Empties the directory data: clears unk_050 and mNumDirTable, the single directory entry mFileDirEntry, the six file
// slots mFileSlots (720 bytes) and the directory table mDirTable, then calls cPS2MemCard::clearFileDirEntry (which
// clears mFileDirEntry again).
void cPS2MemCard::clearDirData()
{
    unk_050 = 0;
    mNumDirTable = 0;
    MEM_fill(&mFileDirEntry, 0, sizeof(mFileDirEntry));
    MEM_fill(mFileSlots, 0, sizeof(mFileSlots));
    MEM_fill(mDirTable, 0, sizeof(mDirTable));
    clearFileDirEntry();
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", clearFileDirEntry__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::clearFileDirEntry()
{
    MEM_fill(&mFileDirEntry, 0, sizeof(mFileDirEntry));
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsInvalid__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::IsInvalid(int device)
{
    return mDevices[device].mLastError == tPS2MemCardDevice::kMcResNotPS2Card;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetFreeSpace1__11cPS2MemCardi);
#ifdef SKIP_ASM
int cPS2MemCard::GetFreeSpace1(int device)
{
    return mDevices[device].mFreeClusters;
}
#endif

//99.29%
INCLUDE_ASM("util/bxps2memcard", GetFreeSpace__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::GetFreeSpace()
{
    return GetFreeSpace1(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsAvailable__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::IsAvailable(int i)
{
    switch (mDevices[i].mLastError) {
    case tPS2MemCardDevice::kMcResShortRead:
    case tPS2MemCardDevice::kMcResUpLimitHandle:
    case tPS2MemCardDevice::kMcResDeniedPermit:
    case tPS2MemCardDevice::kMcResNoEntry:
    case tPS2MemCardDevice::kMcResFullDevice:
    case tPS2MemCardDevice::kMcResNoFormat:
    case tPS2MemCardDevice::kMcResChangedCard:
    case tPS2MemCardDevice::kMcResSucceed:
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsFormatted1__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::IsFormatted1(int device)
{
    return mDevices[device].mFormat != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", CardChanged__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::CardChanged(int device)
{
    return mDevices[device].mCardChanged != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetStatus__11cPS2MemCardiPUs);
#ifdef SKIP_ASM

// Writes a status line for a port into a 16-bit buffer.
void cPS2MemCard::GetStatus(int idx, unsigned short* dst)
{
    if (mDevices[idx].mFormat == 0) {
        strcpy3(dst, " ");
        return;
    }
    switch (mDevices[idx].mLastError) {
    case tPS2MemCardDevice::kMcResNoFormat:
        strcpy3(dst, " ");
        break;
    case tPS2MemCardDevice::kMcResSucceed: {
        int freeClusters = MaxOf(GetFreeSpace1(idx), 0);
        sprintf1(dst, SSXApp->FELocale->getStringByHash(GetHashValue32("kT_MEMFreePS2")), freeClusters);
        break;
    }
    default:
        strcpy3(dst, " ");
        break;
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", getFileSlotName__11cPS2MemCardiPc);
#ifdef SKIP_ASM
void cPS2MemCard::getFileSlotName(int fileSlot, char* dst)
{
    strcpy(dst, mFileSlots[fileSlot].mFileName);
}
#endif

//99.29%
INCLUDE_ASM("util/bxps2memcard", SetTitleString__11cPS2MemCardPUs);
#ifdef SKIP_ASM
void cPS2MemCard::SetTitleString(unsigned short* title)
{
    strcpy2(mTitle, title);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetTitleString1__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::SetTitleString1()
{
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", HasFileName__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::HasFileName(int fileSlot)
{
    return (int)strlen(mFileSlots[fileSlot].mFileName) != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetBrokenFile__11cPS2MemCardi);
#ifdef SKIP_ASM
void cPS2MemCard::SetBrokenFile(int fileSlot)
{
    mFileSlots[fileSlot].mBroken = 1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", markIconSysUnreadable__11cPS2MemCardi);
#ifdef SKIP_ASM
void cPS2MemCard::markIconSysUnreadable(int fileSlot)
{
    mFileSlots[fileSlot].mIconSysUnreadable = 1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsFileSlotBroken__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::IsFileSlotBroken(int fileSlot)
{
    if (mFileSlots[fileSlot].mIconSysUnreadable != 0 || mFileSlots[fileSlot].mBroken != 0) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsFileSlotDisabled__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::IsFileSlotDisabled(int fileSlot)
{
    return mFileSlots[fileSlot].mDisabled != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", Update__11cPS2MemCard);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Advances the memory-card state machine; called every frame.
void cPS2MemCard::Update()
{
    if (mDevices[mDevice].mFormat == 0) {
        unk_050 = 0;
        mNumDirTable = 0;
        MEM_fill(mFileSlots, 0, sizeof(mFileSlots));
    }
    int one = 1;
    mFileInfoValid = one;
    if (mGetInfoPending != 0) {
        int syncCmd;
        mcResult = 0;
        syncCmd = 0;
        if (sceMcSync(1, &syncCmd, &mcResult) == 0) {
            return;
        }
        int syncResult = mcResult;
        if (syncResult == tPS2MemCardDevice::kMcResChangedCard) {
            goto set;
        }
        if (syncResult == tPS2MemCardDevice::kMcResNoFormat) {
        set:
            // (mDevices[mGetInfoDevice].mCardChanged = one; that spelling gives other code here)
            *(int*)((char*)this + mGetInfoDevice * 0x14 + 0x18C) = one;
            syncResult = mcResult;
        }
        if ((syncResult >= -19 && syncResult <= -11) || (syncResult >= -49 && syncResult <= -40)
            || (syncResult >= -59 && syncResult <= -50) || (syncResult >= -79 && syncResult <= -70)) {
            mcResult = tPS2MemCardDevice::kMcResUnknown;
        }
        if (isResultInErrorRange(mcResult) == 0) {
            if (mcInfoType != 2) {
                mcResult = tPS2MemCardDevice::kMcResNotPS2Card;
            } else if (mcInfoFormat == 0) {
                mcResult = tPS2MemCardDevice::kMcResNoFormat;
            }
        }
        mGetInfoPending = 0;
        mDevices[mGetInfoDevice].mLastError = mcResult;
        mDevices[mGetInfoDevice].mType = mcInfoType;
        mDevices[mGetInfoDevice].mFreeClusters = mcInfoFree;
        mDevices[mGetInfoDevice].mFormat = mcInfoFormat;
    }
    switch (mState) {
    case kState_ErrorClose: case kState_GetDirWait: case kState_ScanOpenIconSys: case kState_ScanCloseIconSys:
    case kState_ScanReadIconSys: case kState_ScanFile: case kState_ScanIcon1: case kState_ScanIcon2:
    case kState_ScanIcon3: case kState_ScanCloseBroken: case kState_FormatWait: case kState_WriteOpen:
    case kState_WriteData: case kState_WriteClose: case kState_ReadOpen: case kState_ReadData: case kState_ReadClose:
    case kState_GetFileInfoWait: case kState_CreateDir: case kState_CreateOpenIconSys: case kState_CreateWriteIconSys:
    case kState_CreateCloseIconSys: case kState_CreateOpenIcon1: case kState_CreateWriteIcon1:
    case kState_CreateCloseIcon1: case kState_CreateOpenIcon2: case kState_CreateWriteIcon2:
    case kState_CreateCloseIcon2: case kState_CreateOpenIcon3: case kState_CreateWriteIcon3:
    case kState_CreateCloseIcon3: case kState_DeleteFile: case kState_DeleteIcon1: case kState_DeleteIcon2:
    case kState_DeleteIcon3: case kState_DeleteIconSys: case kState_DeleteDir: case kState_ListDirWait:
    case kState_OpenFileWait: case kState_SeekFileWait: case kState_ReadFileWait: case kState_WriteFileWait:
    case kState_FlushFileWait: case kState_CloseFileWait: case kState_MakeDirWait: case kState_DeletePathWait:
        {
            // Is the call over? A lost entry does not matter where a folder is made or deleted.
            mFileInfoValid = false;
            mcResult = 0;
            if (sceMcSync(1, 0, &mcResult) == 0) {
                return;
            }
            mFileInfoValid = true;
            if (mcResult == tPS2MemCardDevice::kMcResChangedCard) {
                mDevices[mDevice].mCardChanged = 1;
            }
            int syncResult = mcResult;
            if (syncResult < 0) {
                if (mState != 36 && !(mState >= kState_DeleteFile && mState <= kState_DeleteDir)) {
                    if (mState >= kState_ScanOpenIconSys && mState <= kState_ScanCloseBroken
                        && syncResult != tPS2MemCardDevice::kMcResChangedCard && !isResultInErrorRange(syncResult)) {
                        SetBrokenFile(mScanFileSlot);
                        enterState(kState_ScanNext);
                        return;
                    }
                } else {
                    if (syncResult == tPS2MemCardDevice::kMcResNoEntry) {
                        mcResult = 0;
                    }
                }
                if (mcResult < 0) {
                    if (mState == kState_GetFileInfoWait || mState == kState_Scan) {
                        clearFileDirEntry();
                    }
                    if (mState == kState_Delete) {
                        mCurrentFileSlot = -1;
                    }
                    enterState(kState_Error);
                    return;
                }
            }
            mDevices[mDevice].mLastError = 0;
        }
        break;
    }
    if (mReadFailed != 0) {
        mReadFailed = 0;
        enterState(kState_ReadClose);
        return;
    }
    if (mWriteFailed != 0) {
        mWriteFailed = 0;
        enterState(kState_WriteClose);
        return;
    }
    switch (mState) {
    case kState_Idle:
    case kState_Error:
    case kState_DeletePathWait:
        break;
    case kState_ErrorClose:
        mcResult = 0;
        if (sceMcSync(1, 0, &mcResult) == 0) {
            return;
        }
        if (mcResult == tPS2MemCardDevice::kMcResChangedCard) {
            mDevices[mDevice].mCardChanged = 1;
        }
        break;
    case kState_GetInfo:
        enterState(kState_GetInfoWait);
        break;
    case kState_GetDir:
        if (DidErrorOccur() == 0) {
            issueGetDir();
            return;
        }
        break;
    case kState_GetFileInfo:
        if (DidErrorOccur() == 0) {
            issueGetFileInfo();
            return;
        }
        break;
    case kState_GetDirWait:
        {
            int i;
            unk_050 = mMaxFiles;
            MEM_fill(mFileSlots, 0, sizeof(mFileSlots));
            for (i = 0; i < mMaxFiles; i++) {
                unsigned char slotDigit = i + '1';
                int j;
                for (j = 0; j < unk_050; j++) {
                    int n = strlen((char*)mDirTable[j].m_entryName);
                    if (n != 0 && mDirTable[j].m_entryName[n - 1] == slotDigit) {
                        strcpy(mFileSlots[i].mFileName, (char*)mDirTable[j].m_entryName);
                        break;
                    }
                }
            }
            mcResult = 0;
            enterState(kState_Scan);
            return;
        }
    case kState_ScanOpenIconSys:
        mFileDescriptor = mcResult;
        enterState(kState_ScanReadIconSys);
        return;
    case kState_ScanReadIconSys:
        ShiftJISToAscii(mFileSlots[mScanFileSlot].mTitle, cPS2MemCard_iconSys.title);
        enterState(kState_ScanCloseIconSys);
        return;
    case kState_ScanCloseIconSys:
        enterState(kState_ScanFile);
        return;
    case kState_ScanFile:
        if (mFileDirEntry.m_fileSizeByte != mDataSize) {
            SetBrokenFile(mScanFileSlot);
            enterState(kState_ScanNext);
        }
        __builtin_memcpy(&mFileSlots[mScanFileSlot].mModifyTime, &mFileDirEntry.m_modify, 8);
        enterState(kState_ScanIcon1);
        return;
    case kState_ScanIcon1:
    case kState_ScanIcon2:
    case kState_ScanIcon3:
        {
            int k;
            if (mState != kState_ScanIcon2) {
                k = mState == kState_ScanIcon3 ? 2 : 0;
            } else {
                k = 1;
            }
            if (mFileDirEntry.m_fileSizeByte != saveFileSizeTable[k]) {
                markIconSysUnreadable(mScanFileSlot);
                enterState(kState_ScanNext);
                return;
            }
        }
        // fall through: the next folder that is there
    case kState_ScanCloseBroken:
    case kState_ScanNext:
        while (++mScanFileSlot < mMaxFiles) {
            if (HasFileName(mScanFileSlot)) {
                sprintf(mIconFilePath, "/%s/%s", mFileSlots[mScanFileSlot].mFileName, "icon.sys");
                enterState(kState_ScanOpenIconSys);
                return;
            }
        }
        // fall through
    case kState_Scan:
        updateDisabledSlots();
        break;
    case kState_GetFileInfoWait:
        if (mcResult != 1) {
            clearFileDirEntry();
        }
        mcResult = 0;
        break;
    case kState_Format:
        if (mDevices[mDevice].mFormat != 0) {
            break;
        }
        issueFormat();
        return;
    case kState_Delete:
        if (DidErrorOccur() != 0) {
            break;
        }
        startDeleteSave();
        return;
    case kState_CreateLoadIcon1:
    case kState_CreateLoadIcon2:
    case kState_CreateLoadIcon3:
        if (ASYNCFILE_getstatus(mIconFileHandle) != 1) {
            return;
        }
        mIconFileData = 0;
        mIconFileSize = 0;
        ASYNCFILE_release(mIconFileHandle, &mIconFileData, &mIconFileSize);
        enterState(mState + 1);
        return;
    case kState_WriteOpen:
    case kState_ReadOpen:
    case kState_CreateOpenIconSys:
    case kState_CreateOpenIcon1:
    case kState_CreateOpenIcon2:
    case kState_CreateOpenIcon3:
        mFileDescriptor = mcResult;
        enterState(mState + 1);
        return;
    case kState_Create:
        if (DidErrorOccur() != 0) {
            break;
        }
        enterState(kState_CreateDir);
        return;
    case kState_Read:
        if (DidErrorOccur() != 0) {
            break;
        }
        enterState(kState_ReadOpen);
        return;
    case kState_DeleteIcon1:
    case kState_DeleteIcon2:
        enterState(kState_DeleteIconSys);
        return;
    case kState_CreateDir:
    case kState_CreateWriteIconSys:
    case kState_CreateCloseIconSys:
    case kState_CreateWriteIcon1:
    case kState_CreateWriteIcon2:
    case kState_CreateWriteIcon3:
    case kState_DeleteFile:
    case kState_DeleteIcon3:
    case kState_DeleteIconSys:
        enterState(mState + 1);
        return;
    case kState_Write:
        if (DidErrorOccur() != 0) {
            break;
        }
        enterState(kState_WriteOpen);
        return;
    case kState_WriteData:
        enterState(kState_WriteWaiting);
        return;
    case kState_ReadData:
        if (mcResult != mTransferSize) {
            mcResult = tPS2MemCardDevice::kMcResShortRead;
            enterState(kState_Error);
            return;
        }
        enterState(kState_ReadWaiting);
        return;
    case kState_WriteDone:
        mFileInfoValid = false;
        mFileSlots[mCurrentFileSlot].mIconSysUnreadable = 0;
        mFileSlots[mCurrentFileSlot].mBroken = 0;
        mFileSlots[mCurrentFileSlot].mDisabled = 0;
        strcpy(mFileSlots[mCurrentFileSlot].mFileName, mFileName);
        strcpy(mFileSlots[mCurrentFileSlot].mTitle, mTitle);
        break;
    case kState_ListDir:
        if (DidErrorOccur() != 0) {
            break;
        }
        issueListDir();
        return;
    case kState_ListDirWait:
        mNumDirTable = mcResult;
        break;
    case kState_OpenFile:
        if (DidErrorOccur() != 0) {
            break;
        }
        issueOpenFile();
        return;
    case kState_CloseFile:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        issueCloseFile();
        return;
    case kState_SeekFile:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        issueSeekFile();
        return;
    case kState_FlushFile:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        issueFlushFile();
        return;
    case kState_ReadFile:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        issueReadFile();
        return;
    case kState_WriteFile:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        issueWriteFile();
        return;
    case kState_MakeDir:
        if (DidErrorOccur() != 0) {
            break;
        }
        issueMakeDir();
        return;
    case kState_DeletePath:
        if (DidErrorOccur() != 0) {
            break;
        }
        issueDeletePath();
        return;
    case kState_OpenFileWait:
        {
            int lastResult = mcResult;
            mState = 0;
            mFileDescriptor = lastResult;
        }
        break;
    case kState_CloseFileWait:
        mState = 0;
        mFileDescriptor = -1;
        break;
    case kState_WriteWaiting:
    case kState_ReadWaiting:
        return;
    case kState_SeekFileWait:
    case kState_ReadFileWait:
    case kState_WriteFileWait:
    case kState_FlushFileWait:
        mState = 0;
        break;
    }
    if (GetLastError(mDevice) == tPS2MemCardDevice::kMcResUnknown
        || GetLastError(mDevice) == tPS2MemCardDevice::kMcResChangedCard) {
        clearDeviceInfo();
    }
    if (GetLastError(mDevice) == tPS2MemCardDevice::kMcResUnknown
        || GetLastError(mDevice) == tPS2MemCardDevice::kMcResNoFormat) {
        clearDirData();
    }
    if (mState != kState_Idle) {
        enterState(kState_Idle);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetTitleString__11cPS2MemCardiPUs);
#ifdef SKIP_ASM
static inline unsigned short* getText(const char* id)
{
    return SSXApp->FELocale->getStringByHash(GetHashValue32(id));
}

// Builds the text the save menus show for a file slot.
void cPS2MemCard::GetTitleString(int fileSlot, unsigned short* dst)
{
    unsigned short buf[64];
    if (IsAvailable1() == 0) {
        strcpy1(buf, getText("kT_MEMEmpty"));
    } else if (IsFormatted() == 0) {
        strcpy1(buf, getText("kT_MEMUnavailable"));
    } else if (mFileSlots[fileSlot].mBroken != 0 || mFileSlots[fileSlot].mIconSysUnreadable != 0) {
        strcpy1(buf, getText("kT_MEMFileCorruptPS2"));
    } else if (mFileSlots[fileSlot].mDisabled != 0) {
        strcpy1(buf, getText("kT_MEMNoFreeSpace"));
    } else if (HasFileName(fileSlot) == 0) {
        strcpy1(buf, getText("kT_MEMEmpty"));
    } else {
        strcpy3(buf, &mFileSlots[fileSlot].mTitle[6]);
    }
    buf[32] = 0;
    strcpy1(dst, buf);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", updateDisabledSlots__11cPS2MemCard);
#ifdef SKIP_ASM
// Marks the empty file slots a new save no longer fits in.
void cPS2MemCard::updateDisabledSlots()
{
    int i = 0;
    int remain = GetFreeSpace();
    int unit = SpaceRequired(mDataSize);
    for (; i < mMaxFiles; i++) {
        mFileSlots[i].mDisabled = 0;
        if (HasFileName(i) == 0) {
            if (remain >= unit) {
                remain -= unit;
            } else {
                mFileSlots[i].mDisabled = 1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", CleanUp__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::CleanUp()
{
    if (mGetInfoPending != 0) {
        mcResult = 0;
        sceMcSync(0, 0, &mcResult);
        if (mcResult == tPS2MemCardDevice::kMcResChangedCard) {
            mDevices[mDevice].mCardChanged = 1;
        }
    }
    mGetInfoPending = 0;
    mDevice = 0;
    mDevices[0].mType = 0;
    mDevices[0].mFreeClusters = 0;
    mDevices[0].mLastError = 0;
    mDevices[0].mFormat = 0;
    mFileInfoValid = false;
    clearDirData();
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", isResultInErrorRange__11cPS2MemCardUi);
#ifdef SKIP_ASM
bool cPS2MemCard::isResultInErrorRange(unsigned int status)
{
    return status + 9999 < 9990;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetDeviceName__11cPS2MemCardiPUsi);
#ifdef SKIP_ASM
void cPS2MemCard::GetDeviceName(int device, unsigned short* dst, int dstLen)
{
    unsigned short fmt[8];
    unsigned short num[8];
    strcpy3(fmt, "%d");
    sprintf1(num, fmt, device + 1);
    if (device < 2) {
        if (device >= 0) {
            sprintf1(dst, SSXApp->FELocale->getStringByHash(GetHashValue32("kT_MEMMemDevicePS2")), num);
        }
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetFileDate__11cPS2MemCardiPUs);
#ifdef SKIP_ASM
void cPS2MemCard::GetFileDate(int fileSlot, unsigned short* dst)
{
    strcpy3(dst, " ");
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetFileTime__11cPS2MemCardiPUs);
#ifdef SKIP_ASM
void cPS2MemCard::GetFileTime(int fileSlot, unsigned short* dst)
{
    strcpy3(dst, " ");
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetLastSavedFile__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::GetLastSavedFile()
{
    int best = -1;
    if (IsFormatted() == 0) {
        return -1;
    }
    for (int i = 0; i < 6; i++) {
        if (mFileSlots[i].mBroken == 0 && mFileSlots[i].mIconSysUnreadable == 0
            && HasFileName(i) != 0 && mFileSlots[i].mDisabled == 0) {
            if (best != -1) {
                // (its seconds are the other file's)
                unsigned int time = mFileSlots[i].mModifyTime.m_hour * 3600
                                  + mFileSlots[i].mModifyTime.m_min * 60
                                  + mFileSlots[best].mModifyTime.m_sec;
                unsigned short year = mFileSlots[i].mModifyTime.m_year;
                unsigned char day = mFileSlots[i].mModifyTime.m_day;
                unsigned int bestTime = mFileSlots[best].mModifyTime.m_hour * 3600
                                  + mFileSlots[best].mModifyTime.m_min * 60
                                  + mFileSlots[best].mModifyTime.m_sec;
                unsigned short bestYear = mFileSlots[best].mModifyTime.m_year;
                unsigned char bestMonth = mFileSlots[best].mModifyTime.m_month;
                unsigned char bestDay = mFileSlots[best].mModifyTime.m_day;
                unsigned char month = mFileSlots[i].mModifyTime.m_month;
                if (year < bestYear) {
                } else if (bestYear < year) {
                    best = i;
                } else if (month < bestMonth) {
                } else if (bestMonth < month) {
                    best = i;
                } else if (day < bestDay) {
                } else if (bestDay < day) {
                    best = i;
                } else if (time < bestTime) {
                } else if (bestTime < time) {
                    best = i;
                }
            } else {
                best = i;
            }
        }
    }
    return best;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetFileSlotInfo__11cPS2MemCardPCci);
#ifdef SKIP_ASM
void cPS2MemCard::SetFileSlotInfo(const char* name, int flag)
{
    if (flag == 0) {
        strcpy(mSourceIconPath, name);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", FileExistsError__11cPS2MemCard);
#ifdef SKIP_ASM
bool cPS2MemCard::FileExistsError()
{
    return mDevices[mDevice].mLastError == tPS2MemCardDevice::kMcResFileExists;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsEncodingCorrect__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::IsEncodingCorrect(int)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsEncodingCorrect1__11cPS2MemCard);
#ifdef SKIP_ASM
bool cPS2MemCard::IsEncodingCorrect1()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsRemovable__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::IsRemovable(int)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsRemovable1__11cPS2MemCard);
#ifdef SKIP_ASM
bool cPS2MemCard::IsRemovable1()
{
    return IsRemovable(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetBlockSize__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::GetBlockSize()
{
    return 0x4000;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetTotalSpace__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::GetTotalSpace()
{
    return -1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SpaceRequired__11cPS2MemCardi);
#ifdef SKIP_ASM
// Returns the card space a save of byteSize bytes needs: its size rounded up to 1 KB clusters plus 77 clusters for
// the directory and icon files.
int cPS2MemCard::SpaceRequired(int byteSize)
{
    return (byteSize + 0x3ff) / 0x400 + 77;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SpaceRequired1__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::SpaceRequired1()
{
    return SpaceRequired(mDataSize);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsDamaged__11cPS2MemCardi);
#ifdef SKIP_ASM
bool cPS2MemCard::IsDamaged(int)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsDamaged1__11cPS2MemCard);
#ifdef SKIP_ASM
bool cPS2MemCard::IsDamaged1()
{
    return IsDamaged(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetFreeDirEntries__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::GetFreeDirEntries()
{
    return -1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", selectDevice__11cPS2MemCardi);
#ifdef SKIP_ASM
void cPS2MemCard::selectDevice(int device)
{
    mDevice = device;
    mGetInfoDevice = device;
    enterState(kState_GetInfo);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startListDir__11cPS2MemCardPCc);
#ifdef SKIP_ASM
void cPS2MemCard::startListDir(const char* name)
{
    mNumDirTable = 0;
    strcpy(mDirPattern, name);
    enterState(kState_ListDir);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueListDir__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueListDir()
{
    MEM_fill(mDirTable, 0, sizeof(mDirTable));
    mcResult = sceMcGetDir(mDevice, 0, mDirPattern, 0, 64, (char*)mDirTable);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_ListDirWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", getDirEntryName__11cPS2MemCardiPc);
#ifdef SKIP_ASM
void cPS2MemCard::getDirEntryName(int i, char* dst)
{

    strcpy(dst, (char*)mDirTable[i].m_entryName);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetNumFiles__11cPS2MemCard);
#ifdef SKIP_ASM
int cPS2MemCard::GetNumFiles()
{
    int n = 0;
    int i;
    for (i = 0; i < mMaxFiles; i++) {
        if ((int)strlen(mFileSlots[i].mFileName) != 0) {
            n++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startOpenFile__11cPS2MemCardPCci);
#ifdef SKIP_ASM
void cPS2MemCard::startOpenFile(const char* name, int openMode)
{
    mOpenMode = openMode;
    strcpy(mFilePath, name);
    enterState(kState_OpenFile);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueOpenFile__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueOpenFile()
{
    mFileDescriptor = -1;
    mcResult = sceMcOpen(mDevice, 0, mFilePath, mOpenMode);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_OpenFileWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startCloseFile__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::startCloseFile()
{
    enterState(kState_CloseFile);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueCloseFile__11cPS2MemCard);
#ifdef SKIP_ASM
// nothing (v0 is leftover); this caller needs the void prototype.

// Issues the close of cPS2MemCard::startCloseFile: stores sceMcClose(mFileDescriptor) (sceMcClose) in
// mcResult and calls cPS2MemCard::enterState with state 74, without checking the result.
// cPS2MemCard::Update calls it in state 73.
void cPS2MemCard::issueCloseFile()
{
    mcResult = sceMcClose(mFileDescriptor);
    enterState(kState_CloseFileWait);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startSeekFile__11cPS2MemCardii);
#ifdef SKIP_ASM
void cPS2MemCard::startSeekFile(int seekOffset, int seekOrigin)
{
    mSeekOffset = seekOffset;
    mSeekOrigin = seekOrigin;
    enterState(kState_SeekFile);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueSeekFile__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueSeekFile()
{
    mcResult = sceMcSeek(mFileDescriptor, mSeekOffset, mSeekOrigin);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_SeekFileWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startFlushFile__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::startFlushFile()
{
    enterState(kState_FlushFile);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueFlushFile__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueFlushFile()
{
    mcResult = sceMcFlush(mFileDescriptor);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_FlushFileWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startReadFile__11cPS2MemCardii);
#ifdef SKIP_ASM
void cPS2MemCard::startReadFile(int buffer, int ioSize)
{
    mBuffer = buffer;
    mDataSize = ioSize;
    enterState(kState_ReadFile);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueReadFile__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueReadFile()
{
    mcResult = sceMcRead(mFileDescriptor, mBuffer, mDataSize);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_ReadFileWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startWriteFile__11cPS2MemCardii);
#ifdef SKIP_ASM
void cPS2MemCard::startWriteFile(int buffer, int ioSize)
{
    mBuffer = buffer;
    mDataSize = ioSize;
    enterState(kState_WriteFile);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueWriteFile__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueWriteFile()
{
    mcResult = sceMcWrite(mFileDescriptor, mBuffer, mDataSize);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_WriteFileWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startMakeDir__11cPS2MemCardPCci);
#ifdef SKIP_ASM
void cPS2MemCard::startMakeDir(const char* name, int requestValue)
{
    mTransferSize = requestValue;
    strcpy(mFilePath, name);
    enterState(kState_MakeDir);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueMakeDir__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueMakeDir()
{
    mcResult = sceMcMkdir(mDevice, 0, mFilePath);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_MakeDirWait);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startDeletePath__11cPS2MemCardPCc);
#ifdef SKIP_ASM
void cPS2MemCard::startDeletePath(const char* name)
{
    strcpy(mFilePath, name);
    enterState(kState_DeletePath);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueDeletePath__11cPS2MemCard);
#ifdef SKIP_ASM
void cPS2MemCard::issueDeletePath()
{
    mcResult = sceMcDelete(mDevice, 0, mFilePath);
    if (mcResult < 0) {
        enterState(kState_Error);
    } else {
        enterState(kState_DeletePathWait);
    }
}
#endif
