#include "common.h"
#include "eevarargs.h"
#include "minmax.h"
#include "util/surfprop.h"
#include "util/bxps2memcard.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "ealib/threads.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"
#include "ealib/timer.h"
#include "ealib/ustr.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "sce/libmc.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void func_0041605C(void* dst, void* src, int n);
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", convertAsciiCharToShiftJis);
#ifdef SKIP_ASM
struct convertAsciiCharToShiftJis_sRange {
    unsigned short base;
    unsigned short first;
};
extern convertAsciiCharToShiftJis_sRange asciiToSjis_rangeTable[];

/**
 * Returns the Shift-JIS full-width form of a printable ASCII character, byte-swapped so the lead byte comes first in
 * memory.
 *
 * Space and the punctuation ranges (0x20-0x2F, 0x3A-0x40, 0x5B-0x60, 0x7B-0x7E) come from the table asciiToSjis_punctuationTable; digits,
 * upper-case and lower-case letters are their range's first code (asciiToSjis_rangeTable) plus the offset into the range. Any other
 * byte (control characters, 0x7F and above) gives 0. cMemCard::AsciiToShiftJIS calls it per character.
 *
 * @param asciiChar  the ASCII character
 * @return the 16-bit Shift-JIS code with its bytes swapped, or 0
 */
extern "C" short convertAsciiCharToShiftJis(unsigned char asciiChar)
{
    int off = 0;
    int idx = 0;
    unsigned short sjisCode;

    if (asciiChar >= 0x20 && asciiChar <= 47) {
        off = 1;
    } else if (asciiChar >= 0x30 && asciiChar <= 57) {
    } else if (asciiChar >= 58 && asciiChar <= 0x40) {
        off = 11;
    } else if (asciiChar >= 65 && asciiChar <= 90) {
        idx = 1;
    } else if (asciiChar >= 91 && asciiChar <= 0x60) {
        off = 37;
    } else if (asciiChar >= 97 && asciiChar <= 122) {
        idx = 2;
    } else if (asciiChar >= 123 && asciiChar <= 0x7E) {
        off = 0x3F;
    } else {
        return 0;
    }
    if (off != 0) {
        sjisCode = asciiToSjis_punctuationTable[(asciiChar - 0x20) + 1 - off];
    } else {
        sjisCode = asciiToSjis_rangeTable[idx].base + asciiChar - asciiToSjis_rangeTable[idx].first;
    }
    return (sjisCode << 8) | (sjisCode >> 8);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", convertShiftJisCharToAscii);
#ifdef SKIP_ASM
// Shift-JIS full-width range table: {first code, ASCII of first code} per range (digits, upper, lower case).
// The two Shift-JIS lead bytes the converter knows (names ours): 0x81 starts the full-width punctuation (looked up in
// sjisToAscii_punctuationTable), 0x82 the full-width digits and letters (the range table).
enum { kSJISLeadPunctuation = 0x81, kSJISLeadAlphanumeric = 0x82 };

// Converts a Shift-JIS double-byte character (lead byte in the low byte) to ASCII; 0 if it has none.
// PORT: declared earlier in the unit as char(short); defined under its own name bound to the symbol.
/**
 * Returns the ASCII form of a Shift-JIS full-width character whose lead byte is in the low byte (the order
 * convertAsciiCharToShiftJis produces), or 0 when it has none.
 *
 * Lead byte kSJISLeadPunctuation (0x81) looks the trail byte up in sjisToAscii_punctuationTable (from trail byte 0x40);
 * kSJISLeadAlphanumeric (0x82) covers digits (trail 0x4F-0x58), upper-case (0x60-0x79) and lower-case letters
 * (0x81-0x9A), mapped through the range table
 * sjisToAscii_rangeTable (its ASCII column read from &sjisToAscii_rangeTable[1]; a trail byte outside the three ranges
 * is mapped with the digits' entry). Any other lead byte
 * gives 0. cMemCard::ShiftJISToAscii calls it per character.
 *
 * @param code  the 16-bit character (lead byte low, trail byte high)
 * @return the ASCII character, or 0
 */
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
/**
 * Returns the length of a 16-bit character string (On Tour: strlen for unsigned short strings).
 *
 * @param str  the NUL-terminated 16-bit string
 * @return the number of characters before the terminator
 */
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
/**
 * Copies a NUL-terminated 16-bit-character string.
 *
 * @param dst  destination buffer
 * @param src  string to copy
 * @return @p dst
 */
extern "C" unsigned short* strcpy1(unsigned short* dst, unsigned short* src)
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
/**
 * Copies an 8-bit string into a 16-bit one, widening each byte, and ends @p dst with a 0 (no length limit).
 *
 * The movie player's memory-card overlay (cMCOverlayManager) builds its text with it.
 *
 * @param dst  the 16-bit output buffer
 * @param src  the 8-bit string
 * @return @p dst
 */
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
/**
 * Copies a 16-bit-character string into a byte string, keeping only the low byte of each character.
 *
 * @param dst  destination byte buffer
 * @param src  NUL-terminated 16-bit string to copy
 * @return @p dst
 */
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
/**
 * Copies at most @p n units of a 16-bit string and ends @p dst with a 0, so @p dst needs room for n + 1 units.
 *
 * @param dst  the 16-bit output buffer
 * @param src  the 16-bit string
 * @param n  the most units to copy
 * @return @p dst
 */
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
/**
 * Copies at most @p n bytes of an 8-bit string into a 16-bit one, widening each byte, and ends @p dst with a 0, so
 * @p dst needs room for n + 1 units. Nothing in retail calls it.
 *
 * @param dst  the 16-bit output buffer
 * @param src  the 8-bit string
 * @param n  the most characters to copy
 * @return @p dst
 */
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
/**
 * Copies at most @p n units of a 16-bit string into an 8-bit one, keeping only each unit's low byte, and ends @p dst
 * with a 0, so @p dst needs room for n + 1 bytes. Nothing in retail calls it.
 *
 * @param dst  the 8-bit output buffer
 * @param src  the 16-bit string
 * @param n  the most characters to copy
 * @return @p dst
 */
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

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", strcat1);
#ifdef SKIP_ASM
extern "C" unsigned short* strcpy1(unsigned short* dst, unsigned short* src);

/**
 * Appends a 16-bit string to another: finds the end of @p dst and copies @p src there with strcpy1.
 *
 * @param dst  the 16-bit string to extend (needs room for both)
 * @param src  the 16-bit string to append
 * @return strcpy1's result (the end of the original @p dst)
 */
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
/**
 * Formats a 16-bit-character string, like sprintf(), through USTR_vsprintf().
 *
 * Retail leaves USTR_vsprintf's dst+1 in $v0; no caller reads it.
 *
 * @param dst  destination buffer of 16-bit characters
 * @param fmt  16-bit format string, followed by its arguments
 */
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
/**
 * Formats a wide (16-bit) string from an 8-bit format string, like sprintf.
 *
 * Copies @p fmt character by character into a 1024-entry wide buffer, then formats it into @p dst with the variable
 * arguments through USTR_vsprintf.
 *
 * Retail leaves USTR_vsprintf's dst+1 in $v0; no caller reads it.
 *
 * @param dst  the wide string to write (On Tour s)
 * @param fmt  printf-style format, 8-bit characters
 */
extern "C" void usprintf(unsigned short* dst, const char* fmt, ...)
{
    va_list ap;
    unsigned short buf[0x400];
    unsigned short* bufPos;
    int n;
    int i;
    bufPos = buf;
    n = strlen(fmt);
    for (i = 0; i < n; i++) {
        *bufPos++ = *fmt++;
    }
    *bufPos = 0;
    va_start(ap, fmt);
    USTR_vsprintf(dst, buf, ap);
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", sprintf2);
#ifdef SKIP_ASM
/**
 * Formats into a 16-bit string from an 8-bit format string (On Tour: sprintf for unsigned short strings).
 *
 * Widens @p fmt into a 1024-character buffer, then formats the variable arguments with USTR_vsprintf().
 *
 * Retail leaves USTR_vsprintf's dst+1 in $v0; no caller reads it.
 *
 * @param dst  the 16-bit destination string
 * @param fmt  the 8-bit format string
 */
extern "C" void sprintf2(unsigned short* dst, const char* fmt, ...)
{
    va_list ap;
    unsigned short buf[0x400];
    unsigned short* bufPos;
    int n;
    int i;
    bufPos = buf;
    n = strlen(fmt);
    for (i = 0; i < n; i++) {
        *bufPos++ = *fmt++;
    }
    *bufPos = 0;
    va_start(ap, fmt);
    USTR_vsprintf(dst, buf, ap);
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", lowercaseString);
#ifdef SKIP_ASM
/**
 * Converts the ASCII upper-case letters of a string to lower case in place.
 *
 * @param str  the string
 */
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

//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_getTick);
#ifdef SKIP_ASM
/**
 * Calls TIMER_gettick, which reads the counter TIMER_ticks; the GameLink platform table set up by gameLink_initPlatformFuncs holds it
 * at +0x58.
 */
extern "C" void gameLink_getTick(void) {
    TIMER_gettick();
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_alloc);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

/**
 * Allocates a block for GameLink: operator_new__FUi(size, "GAMELINK data", 0x100 when @p zeroFlag is set else 0, 0).
 *
 * gameLink_initPlatformFuncs stores it in the GameLink platform table (+0x3C); gameLink_realloc and gameLink_createThread use it.
 *
 * @param name  unused (the tag is always "GAMELINK data")
 * @param size  the block size in bytes
 * @param zeroFlag  nonzero to pass the 0x100 allocation flag
 * @return the block's address
 */
extern "C" void* gameLink_alloc(const char* name, int size, int zeroFlag)
{
    return new ("GAMELINK data", zeroFlag ? 0x100 : 0, 0) char[size];
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_free);
#ifdef SKIP_ASM
// Unit declares MEM_free / gameLink_free later with void return; keep the int-returning
// signatures under asm labels. The argument passes straight through in a0.
extern "C" int MEM_free_ret(void* p) __asm__("MEM_free");
extern "C" bool gameLink_free_impl(void* p) __asm__("gameLink_free");

/**
 * Frees a GameLink block with MEM_free and returns whether MEM_free returned nonzero.
 *
 * @param block  the block to free
 * @return true when MEM_free returned nonzero
 */
extern "C" bool gameLink_free_impl(void* block)
{
    return MEM_free_ret(block) != 0;
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_memcpy);
#ifdef SKIP_ASM
/**
 * Copies @p n bytes with MEM_copy and returns the destination (GameLink's memory copy).
 * Nothing in retail references it; gameLink_initPlatformFuncs stores memset in the copy slot instead.
 *
 * @param dst  the destination address
 * @param src  the source address
 * @param n  the byte count
 * @return @p dst
 */
extern "C" void* gameLink_memcpy(void* dst, const void* src, int n) {
    MEM_copy(dst, src, n);
    return dst;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", gameLink_realloc);
#ifdef SKIP_ASM
extern "C" void* gameLink_alloc(const char* name, int size, int zeroFlag);
extern "C" void gameLink_free(void* block);
extern char cMemMan_m_mutex_view[] __asm__("cMemMan_m_mutex");

/**
 * Resizes a GameLink block, realloc style.
 *
 * A null @p block allocates a new one (gameLink_alloc); a zero @p size frees it (gameLink_free) and returns 0; otherwise
 * cMemMan_internalResizeBlock resizes it with cMemMan_m_mutex locked.
 *
 * @param block  the block to resize, or 0
 * @param name  passed to gameLink_alloc (unused there)
 * @param size  the new size in bytes
 * @param zeroFlag  passed to gameLink_alloc for a new block
 * @return the block's (new) address, or 0
 */
extern "C" void* gameLink_realloc(void* block, const char* name, int size, int zeroFlag) {
    if (block == 0) {
        return gameLink_alloc(name, size, zeroFlag);
    }
    if (size == 0) {
        gameLink_free(block);
        return 0;
    } else {
        void* result;
        MUTEX_lock(cMemMan_m_mutex_view);
        result = cMemMan_internalResizeBlock(block, size);
        MUTEX_unlock(cMemMan_m_mutex_view);
        return result;
    }
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_createThread);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* gameLink_alloc_29D0(const char* name, int size, int zeroFlag) __asm__("gameLink_alloc");
extern "C" int gameLink_free_29D0(void* block) __asm__("gameLink_free");
extern "C" int THREAD_createparam(THREAD* thread, int entryProc, int param, void* stackAddr, int stackSize,
                                  int priority);

// A GameLink thread handle (0xC bytes; name ours): the stack gameLink_createThread allocates, then REAL's THREAD record that
// THREAD_createparam fills.
struct tGameLinkThread {
    void* stack;                    // 0x0 [U] gameLink_createThread allocates it ("threadstack"); gameLink_destroyThread frees it
    THREAD thread;                  // 0x4 [U] THREAD_createparam's record
};

CHECK_OFFSET(tGameLinkThread, stack, 0x0);
CHECK_OFFSET(tGameLinkThread, thread, 0x4);
CHECK_SIZE(tGameLinkThread, 0xC);

// Predicate helper; keeps p[0] in one register for both tests.
inline int gameLink_createThread_valid(void* stack)
{
    return stack != 0;
}

// PORT: the unit later declares gameLink_createThread() for its address use; bound by asm label
tGameLinkThread* gameLink_createThread_impl(int threadEntry, int threadArg, int size) __asm__("gameLink_createThread");

/**
 * Creates and starts a thread for GameLink and returns its 0xC-byte handle, or 0 on failure.
 *
 * The handle comes from gameLink_alloc; its first word is a @p size byte stack ("threadstack"), and THREAD_createparam
 * creates and starts the thread (CreateThread / StartThread, priority 99) with its id in the rest of the handle. When
 * the stack or the thread cannot be made, everything allocated is freed again.
 *
 * @param threadEntry  the thread's entry function
 * @param threadArg  the argument passed to the entry function
 * @param size  the stack size in bytes
 * @return the handle, or 0
 */
tGameLinkThread* gameLink_createThread_impl(int threadEntry, int threadArg, int size)
{
    tGameLinkThread* thread = (tGameLinkThread*)gameLink_alloc_29D0(0, sizeof(tGameLinkThread), 0);
    thread->stack = 0;
    thread->stack = gameLink_alloc_29D0("threadstack", size, 0);
    if (thread->stack != 0) {
        if (THREAD_createparam(&thread->thread, threadEntry, threadArg, thread->stack, size, 99) == 0) {
            gameLink_free_29D0(thread->stack);
            thread->stack = 0;
        }
    }
    if (gameLink_createThread_valid(thread->stack)) {
        return thread;
    }
    if (thread != 0) {
        if (thread->stack != 0) {
            gameLink_free_29D0(thread->stack);
        }
        gameLink_free_29D0(thread);
    }
    return 0;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", gameLink_destroyThread);
#ifdef SKIP_ASM
/**
 * Frees a thread handle made by gameLink_createThread: frees its stack (first word) and clears it, then frees the handle itself
 * with gameLink_free. The handle is read before it is checked for 0.
 */
extern "C" void gameLink_destroyThread(tGameLinkThread* self) {
    if (self->stack != 0) {
        gameLink_free(self->stack);
        self->stack = 0;
    }
    if (self != 0) {
        if (self->stack != 0) {
            gameLink_free(self->stack);
        }
        gameLink_free(self);
    }
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_yield);
#ifdef SKIP_ASM
/**
 * Calls THREAD_yield, which sleeps @p ms milliseconds or yields the current thread once (GameLink's yield).
 *
 * @param ms  milliseconds to sleep, or 0 to yield once
 */
extern "C" void gameLink_yield(int ms) {
    THREAD_yield(ms);
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_createMutex);
#ifdef SKIP_ASM
// The unit declares gameLink_createMutex later as void(); keep the real signature under an asm label.
extern "C" void* gameLink_createMutex_impl(void) __asm__("gameLink_createMutex");

/**
 * Allocates a 0x10-byte block with gameLink_alloc and initialises it as a mutex with MUTEX_create (GameLink's mutex
 * create).
 *
 * @return the mutex block
 */
extern "C" void* gameLink_createMutex_impl(void)
{
    void* mutex = gameLink_alloc("mutex", 0x10, 0);
    MUTEX_create(mutex);
    return mutex;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", gameLink_destroyMutex);
#ifdef SKIP_ASM
/**
 * Destroys a mutex made by gameLink_createMutex: calls MUTEX_destroy (DeleteSema), then frees the block with gameLink_free.
 *
 * @param mutexBlock  the mutex block
 */
extern "C" void gameLink_destroyMutex(void* mutexBlock) {
    MUTEX_destroy(mutexBlock);
    gameLink_free(mutexBlock);
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_lockMutex);
#ifdef SKIP_ASM
/**
 * Locks a mutex made by gameLink_createMutex with MUTEX_lock (GameLink's mutex lock).
 *
 * @param mutex  the mutex block
 */
extern "C" void gameLink_lockMutex(void* mutex) {
    MUTEX_lock(mutex);
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", gameLink_unlockMutex);
#ifdef SKIP_ASM
/**
 * Unlocks a mutex made by gameLink_createMutex with MUTEX_unlock (GameLink's mutex unlock).
 *
 * @param mutex  the mutex block
 */
extern "C" void gameLink_unlockMutex(void* mutex) {
    MUTEX_unlock(mutex);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", gameLink_initPlatformFuncs);
#ifdef SKIP_ASM
void strcmp_view() __asm__("strcmp");
extern "C" void gameLink_createThread();
extern "C" void gameLink_createMutex();
extern void gameLink_alloc_2BD8() __asm__("gameLink_alloc");
extern void gameLink_realloc_2BD8() __asm__("gameLink_realloc");
extern "C" void func_0041610C();
void memcmp_view() __asm__("memcmp");
extern "C" void atof();
void atoi_view() __asm__("atoi");
void bsearch_view() __asm__("bsearch");
void qsort_view() __asm__("qsort");
// A GameLink platform function table (names ours, from the routine stored in each slot; word 0 is not written by the filler).
struct tGameLinkPlatFuncs {
    void* unk_00;                   // 0x00
    void* pfnStrlen;                // 0x04 strlen
    void* pfnStrcpy;                // 0x08 strcpy
    void* pfnStrcmp;                // 0x0C strcmp
    void* pfnAtoi;                  // 0x10 atoi
    void* pfnAtof;                  // 0x14 atof
    void* pfnQsort;                 // 0x18 qsort
    void* pfnBsearch;               // 0x1C bsearch
    void* pfnThreadCreate;          // 0x20 gameLink_createThread
    void* pfnThreadFree;            // 0x24 gameLink_destroyThread
    void* pfnYield;                 // 0x28 gameLink_yield
    void* pfnMutexCreate;           // 0x2C gameLink_createMutex
    void* pfnMutexDestroy;          // 0x30 gameLink_destroyMutex
    void* pfnLock;                  // 0x34 gameLink_lockMutex
    void* pfnUnlock;                // 0x38 gameLink_unlockMutex
    void* pfnAlloc;                 // 0x3C gameLink_alloc
    void* pfnRealloc;               // 0x40 gameLink_realloc
    void* pfnFree;                  // 0x44 gameLink_free
    void* pfnMemset;                // 0x48 memset
    void* pfnMemcpy;                // 0x4C func_0041605C
    void* pfnMemmove;               // 0x50 func_0041610C
    void* pfnMemcmp;                // 0x54 memcmp
    void* pfnCounter;               // 0x58 gameLink_getTick
};

CHECK_OFFSET(tGameLinkPlatFuncs, pfnStrlen, 0x04);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnStrcpy, 0x08);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnStrcmp, 0x0C);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnAtoi, 0x10);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnAtof, 0x14);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnQsort, 0x18);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnBsearch, 0x1C);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnThreadCreate, 0x20);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnThreadFree, 0x24);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnYield, 0x28);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnMutexCreate, 0x2C);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnMutexDestroy, 0x30);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnLock, 0x34);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnUnlock, 0x38);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnAlloc, 0x3C);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnRealloc, 0x40);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnFree, 0x44);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnMemset, 0x48);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnMemcpy, 0x4C);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnMemmove, 0x50);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnMemcmp, 0x54);
CHECK_OFFSET(tGameLinkPlatFuncs, pfnCounter, 0x58);
CHECK_SIZE(tGameLinkPlatFuncs, 0x5C);

/**
 * Fills a GameLink platform function table with the game's implementations.
 *
 * +0x4 strlen, +0x8 strcpy, +0xC strcmp, +0x10 atoi, +0x14 atof, +0x18 qsort, +0x1C bsearch, +0x20
 * gameLink_createThread (thread create), +0x24 gameLink_destroyThread (thread free), +0x28 gameLink_yield (yield), +0x2C gameLink_createMutex
 * (mutex create), +0x30 gameLink_destroyMutex (mutex destroy), +0x34 / +0x38 gameLink_lockMutex / gameLink_unlockMutex (lock, unlock),
 * +0x3C gameLink_alloc (alloc), +0x40 gameLink_realloc (realloc), +0x44 gameLink_free (free), +0x48 memset, +0x4C
 * func_0041605C, +0x50 func_0041610C, +0x54 memcmp and +0x58 gameLink_getTick (counter). Nothing in retail calls
 * it.
 */
extern "C" void gameLink_initPlatformFuncs(tGameLinkPlatFuncs* self) {
    self->pfnAlloc = (void*)&gameLink_alloc_2BD8;
    self->pfnRealloc = (void*)&gameLink_realloc_2BD8;
    self->pfnFree = (void*)&gameLink_free;
    self->pfnMemset = (void*)&memset;
    self->pfnMemmove = (void*)&func_0041610C;
    self->pfnMemcmp = (void*)&memcmp_view;
    self->pfnMemcpy = (void*)&func_0041605C;
    self->pfnCounter = (void*)&gameLink_getTick;
    self->pfnAtof = (void*)&atof;
    self->pfnAtoi = (void*)&atoi_view;
    self->pfnBsearch = (void*)&bsearch_view;
    self->pfnQsort = (void*)&qsort_view;
    self->pfnStrcmp = (void*)&strcmp_view;
    self->pfnStrcpy = (void*)&strcpy;
    self->pfnStrlen = (void*)&strlen;
    self->pfnThreadCreate = (void*)&gameLink_createThread;
    self->pfnThreadFree = (void*)&gameLink_destroyThread;
    self->pfnYield = (void*)&gameLink_yield;
    self->pfnMutexCreate = (void*)&gameLink_createMutex;
    self->pfnMutexDestroy = (void*)&gameLink_destroyMutex;
    self->pfnLock = (void*)&gameLink_lockMutex;
    self->pfnUnlock = (void*)&gameLink_unlockMutex;
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", istr_alloc);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

/**
 * Allocates a block for ISTR: operator_new__FUi(size, "ISTR data", 0x100 when @p zeroFlag is set else 0, 0).
 *
 * istr_initFuncs stores it in the ISTR function table (+0x1C); istr_realloc uses it.
 *
 * @param name  unused (the tag is always "ISTR data")
 * @param size  the block size in bytes
 * @param zeroFlag  nonzero to pass the 0x100 allocation flag
 * @return the block's address
 */
extern "C" void* istr_alloc(const char* name, int size, int zeroFlag)
{
    return new ("ISTR data", zeroFlag ? 0x100 : 0, 0) char[size];
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", istr_free);
#ifdef SKIP_ASM
// Unit declares MEM_free / istr_free later with void return; keep the int-returning
// signatures under asm labels. The argument passes straight through in a0.
extern "C" int MEM_free_ret(void* p) __asm__("MEM_free");

/**
 * Frees an ISTR block with MEM_free and returns whether MEM_free returned nonzero.
 *
 * @param block  the block to free
 * @return true when MEM_free returned nonzero
 */
extern "C" bool istr_free(void* block)
{
    return MEM_free_ret(block) != 0;
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", istr_memcpy);
#ifdef SKIP_ASM
/**
 * Copies @p n bytes with MEM_copy and returns the destination (ISTR's memory copy, stored at +0x2C of the table by
 * istr_initFuncs).
 *
 * @param dst  the destination address
 * @param src  the source address
 * @param n  the byte count
 * @return @p dst
 */
extern "C" void* istr_memcpy(void* dst, const void* src, int n) {
    MEM_copy(dst, src, n);
    return dst;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", istr_realloc);
#ifdef SKIP_ASM
/**
 * Resizes an ISTR block, realloc style.
 *
 * A null @p block allocates a new one (istr_alloc); a zero @p size frees it (istr_free) and returns 0; otherwise
 * cMemMan_internalResizeBlock resizes it with cMemMan_m_mutex locked.
 *
 * @param block  the block to resize, or 0
 * @param name  passed to istr_alloc (unused there)
 * @param size  the new size in bytes
 * @param zeroFlag  passed to istr_alloc for a new block
 * @return the block's (new) address, or 0
 */
extern "C" void* istr_realloc(void* block, const char* name, int size, int zeroFlag) {
    if (block == 0) {
        return istr_alloc(name, size, zeroFlag);
    }
    if (size == 0) {
        istr_free(block);
        return 0;
    } else {
        void* result;
        MUTEX_lock(cMemMan_m_mutex_view);
        result = cMemMan_internalResizeBlock(block, size);
        MUTEX_unlock(cMemMan_m_mutex_view);
        return result;
    }
}
#endif
//100%
INCLUDE_ASM("util/bxps2memcard", istr_strlen16);
#ifdef SKIP_ASM
/**
 * Returns the length of a 16-bit string in units, not counting the terminating 0.
 *
 * @param str  the 16-bit string
 * @return the number of units before the 0
 */
extern "C" int istr_strlen16(unsigned short* str)
{
    int n = 0;
    while (*str++) {
        n++;
    }
    return n;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", istr_initFuncs);
#ifdef SKIP_ASM
// An ISTR function table (names ours, from the routine stored in each slot; word 0 is not written by the filler).
struct tIstrFuncs {
    void* unk_00;                   // 0x00
    void* pfnStrcat;                // 0x04 strcat
    void* pfnStrlen;                // 0x08 strlen
    void* pfnStrlen16;              // 0x0C istr_strlen16
    void* pfnSprintf;               // 0x10 sprintf
    void* pfnStrcpy;                // 0x14 strcpy
    void* pfnAtoi;                  // 0x18 atoi
    void* pfnAlloc;                 // 0x1C istr_alloc
    void* pfnRealloc;               // 0x20 istr_realloc
    void* pfnFree;                  // 0x24 istr_free
    void* pfnMemset;                // 0x28 memset
    void* pfnCopy;                  // 0x2C istr_memcpy
    void* pfnMemmove;               // 0x30 func_0041610C
    void* pfnMemcmp;                // 0x34 memcmp
};

CHECK_OFFSET(tIstrFuncs, pfnStrcat, 0x04);
CHECK_OFFSET(tIstrFuncs, pfnStrlen, 0x08);
CHECK_OFFSET(tIstrFuncs, pfnStrlen16, 0x0C);
CHECK_OFFSET(tIstrFuncs, pfnSprintf, 0x10);
CHECK_OFFSET(tIstrFuncs, pfnStrcpy, 0x14);
CHECK_OFFSET(tIstrFuncs, pfnAtoi, 0x18);
CHECK_OFFSET(tIstrFuncs, pfnAlloc, 0x1C);
CHECK_OFFSET(tIstrFuncs, pfnRealloc, 0x20);
CHECK_OFFSET(tIstrFuncs, pfnFree, 0x24);
CHECK_OFFSET(tIstrFuncs, pfnMemset, 0x28);
CHECK_OFFSET(tIstrFuncs, pfnCopy, 0x2C);
CHECK_OFFSET(tIstrFuncs, pfnMemmove, 0x30);
CHECK_OFFSET(tIstrFuncs, pfnMemcmp, 0x34);
CHECK_SIZE(tIstrFuncs, 0x38);

/**
 * Fills an ISTR function table with the game's implementations.
 *
 * +0x4 strcat, +0x8 strlen, +0xC istr_strlen16 (16-bit length), +0x10 sprintf, +0x14 strcpy, +0x18 atoi, +0x1C
 * istr_alloc (alloc), +0x20 istr_realloc (realloc), +0x24 istr_free (free), +0x28 memset, +0x2C
 * istr_memcpy (copy), +0x30 func_0041610C and +0x34 memcmp. Nothing in retail calls it.
 */
extern "C" void istr_initFuncs(tIstrFuncs* self) {
    self->pfnAlloc = (void*)&istr_alloc;
    self->pfnRealloc = (void*)&istr_realloc;
    self->pfnFree = (void*)&istr_free;
    self->pfnCopy = (void*)&istr_memcpy;
    self->pfnMemset = (void*)&memset;
    self->pfnMemmove = (void*)&func_0041610C;
    self->pfnMemcmp = (void*)&memcmp_view;
    self->pfnStrcat = (void*)&strcat;
    self->pfnStrlen = (void*)&strlen;
    self->pfnStrlen16 = (void*)&istr_strlen16;
    self->pfnSprintf = (void*)&sprintf;
    self->pfnStrcpy = (void*)&strcpy;
    self->pfnAtoi = (void*)&atoi_view;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", func_002C2F18);
#ifdef SKIP_ASM
// The slip friction curves (four points each), in the order init copies them.
extern t2Vector* D_004A38A4;
extern t2Vector* D_004A38AC;
extern t2Vector* D_004A38B4;
extern t2Vector* D_004A38BC;
extern t2Vector* D_004A38C4;
extern t2Vector* D_004A38CC;
extern t2Vector* D_004A38D4;
extern t2Vector* D_004A38DC;
extern t2Vector* D_004A38E4;
extern t2Vector* D_004A38EC;
extern t2Vector* D_004A38F4;
extern t2Vector* D_004A38FC;
extern t2Vector* D_004A3904;
extern t2Vector* D_004A390C;
extern t2Vector* D_004A3914;
extern t2Vector* D_004A391C;
extern t2Vector* D_004A3924;
extern t2Vector* D_004A392C;
extern t2Vector* D_004A3934;

/**
 * Fills the table of snow physics: the same defaults for every surface, then each surface's motion values, its sprays
 * and wakes, and its slip friction curve.
 */
void cSurfPropCache::init()
{
    for (int i = 0; i < 19; i++) {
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
        SurfData[i].IsResetSurface = 0;
        SurfData[i].WakeAlpha = 0.0f;
        SurfData[i].WakeSpeed = 1.0f;
        SurfData[i].CloudySprayActive = 0;
        SurfData[i].CloudySprayMaxHeight = 45.0f;
        SurfData[i].ParticleSnowTrailActive = 0;
        SurfData[i].SnowBuildupAmount = 0.0f;
        SurfData[i].ImpactActive = 0;
        SurfData[i].ImpactLarge = 0;
        SurfData[i].ImpactMultiplier = 0.0f;
        SurfData[i].RockSprayChance = 0.0f;
        SurfData[i].SmallChunkySprayChanceScale = 0.0f;
        SurfData[i].LargeChunkySprayChanceScale = 0.0f;
        SurfData[i].ChunksUseWakeVelocity = 1;
        SurfData[i].MinChunkWakeVelocityMult = 1.1f;
        SurfData[i].MaxChunkWakeVelocityMult = 1.1f;
        SurfData[i].HasVeryTightTurnWake = 0;
        SurfData[i].GrindingParticles = 0;
        SurfData[i].GrindingSparks = 0;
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
    SurfData[eST_Snow_Packed].IsResetSurface = 0;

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
    SurfData[eST_Snow_Loose].IsResetSurface = 0;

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
    SurfData[eST_Snow_Powder].IsResetSurface = 0;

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
    SurfData[eST_Snow_DeepPowder].IsResetSurface = 0;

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
    SurfData[eST_Ice_Surface].IsResetSurface = 0;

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
    SurfData[eST_Water_Surface].IsResetSurface = 0;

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
    SurfData[eST_Slush_Surface].IsResetSurface = 0;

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
    SurfData[eST_Rock_Surface].IsResetSurface = 0;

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
    SurfData[eST_Rock_WipeOut].IsResetSurface = 0;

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
    SurfData[eST_Gravel_Surface].IsResetSurface = 0;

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
    SurfData[eST_Wood_Surface].IsResetSurface = 0;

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
    SurfData[eST_Metal_Surface].IsResetSurface = 0;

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
    SurfData[eST_Glass_Surface].IsResetSurface = 0;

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
    SurfData[eST_Sand_Surface].IsResetSurface = 0;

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
    SurfData[eST_Impassable].IsResetSurface = 0;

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
    SurfData[eST_BlackIce].IsResetSurface = 0;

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
    SurfData[eST_Grass].IsResetSurface = 0;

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
    SurfData[eST_Pavement].IsResetSurface = 0;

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
    SurfData[eST_Concrete].IsResetSurface = 0;

    SurfData[eST_Snow_Packed].WakeAlpha = 1.0f;
    SurfData[eST_Snow_Packed].WakeSpeed = 0.5f;
    SurfData[eST_Snow_Packed].CloudySprayActive = 0;
    SurfData[eST_Snow_Packed].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Snow_Packed].ParticleSnowTrailActive = 1;
    SurfData[eST_Snow_Packed].SnowBuildupAmount = 2.0f;
    SurfData[eST_Snow_Packed].ImpactActive = 1;
    SurfData[eST_Snow_Packed].ImpactLarge = 0;
    SurfData[eST_Snow_Packed].ImpactMultiplier = 0.15f;
    SurfData[eST_Snow_Packed].RockSprayChance = 0.0f;
    SurfData[eST_Snow_Packed].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Snow_Packed].LargeChunkySprayChanceScale = 0.1f;
    SurfData[eST_Snow_Packed].ChunksUseWakeVelocity = 1;
    SurfData[eST_Snow_Packed].MinChunkWakeVelocityMult = 1.8f;
    SurfData[eST_Snow_Packed].MaxChunkWakeVelocityMult = 2.4f;
    SurfData[eST_Snow_Packed].HasVeryTightTurnWake = 0;
    SurfData[eST_Snow_Packed].GrindingParticles = 1;
    SurfData[eST_Snow_Packed].GrindingSparks = 0;

    SurfData[eST_Snow_Loose].WakeAlpha = 1.0f;
    SurfData[eST_Snow_Loose].WakeSpeed = 0.78f;
    SurfData[eST_Snow_Loose].CloudySprayActive = 1;
    SurfData[eST_Snow_Loose].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Snow_Loose].ParticleSnowTrailActive = 1;
    SurfData[eST_Snow_Loose].SnowBuildupAmount = 3.0f;
    SurfData[eST_Snow_Loose].ImpactActive = 1;
    SurfData[eST_Snow_Loose].ImpactLarge = 0;
    SurfData[eST_Snow_Loose].ImpactMultiplier = 0.2f;
    SurfData[eST_Snow_Loose].RockSprayChance = 0.0f;
    SurfData[eST_Snow_Loose].SmallChunkySprayChanceScale = 1.1f;
    SurfData[eST_Snow_Loose].LargeChunkySprayChanceScale = 0.32f;
    SurfData[eST_Snow_Loose].ChunksUseWakeVelocity = 1;
    SurfData[eST_Snow_Loose].MinChunkWakeVelocityMult = 1.2f;
    SurfData[eST_Snow_Loose].MaxChunkWakeVelocityMult = 1.3f;
    SurfData[eST_Snow_Loose].HasVeryTightTurnWake = 0;
    SurfData[eST_Snow_Loose].GrindingParticles = 1;
    SurfData[eST_Snow_Loose].GrindingSparks = 0;

    SurfData[eST_Snow_Powder].WakeAlpha = 1.0f;
    SurfData[eST_Snow_Powder].WakeSpeed = 1.0f;
    SurfData[eST_Snow_Powder].CloudySprayActive = 1;
    SurfData[eST_Snow_Powder].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Snow_Powder].ParticleSnowTrailActive = 1;
    SurfData[eST_Snow_Powder].SnowBuildupAmount = 4.0f;
    SurfData[eST_Snow_Powder].ImpactActive = 1;
    SurfData[eST_Snow_Powder].ImpactLarge = 1;
    SurfData[eST_Snow_Powder].ImpactMultiplier = 0.2f;
    SurfData[eST_Snow_Powder].RockSprayChance = 0.0f;
    SurfData[eST_Snow_Powder].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Snow_Powder].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Snow_Powder].ChunksUseWakeVelocity = 1;
    SurfData[eST_Snow_Powder].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Snow_Powder].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Snow_Powder].HasVeryTightTurnWake = 1;
    SurfData[eST_Snow_Powder].GrindingParticles = 1;
    SurfData[eST_Snow_Powder].GrindingSparks = 0;

    SurfData[eST_Snow_DeepPowder].WakeAlpha = 1.0f;
    SurfData[eST_Snow_DeepPowder].WakeSpeed = 1.05f;
    SurfData[eST_Snow_DeepPowder].CloudySprayActive = 1;
    SurfData[eST_Snow_DeepPowder].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Snow_DeepPowder].ParticleSnowTrailActive = 1;
    SurfData[eST_Snow_DeepPowder].SnowBuildupAmount = 5.0f;
    SurfData[eST_Snow_DeepPowder].ImpactActive = 1;
    SurfData[eST_Snow_DeepPowder].ImpactLarge = 1;
    SurfData[eST_Snow_DeepPowder].ImpactMultiplier = 0.2f;
    SurfData[eST_Snow_DeepPowder].RockSprayChance = 0.0f;
    SurfData[eST_Snow_DeepPowder].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Snow_DeepPowder].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Snow_DeepPowder].ChunksUseWakeVelocity = 1;
    SurfData[eST_Snow_DeepPowder].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Snow_DeepPowder].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Snow_DeepPowder].HasVeryTightTurnWake = 1;
    SurfData[eST_Snow_DeepPowder].GrindingParticles = 1;
    SurfData[eST_Snow_DeepPowder].GrindingSparks = 0;

    SurfData[eST_Ice_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Ice_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Ice_Surface].CloudySprayActive = 0;
    SurfData[eST_Ice_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Ice_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Ice_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Ice_Surface].ImpactActive = 0;
    SurfData[eST_Ice_Surface].ImpactLarge = 0;
    SurfData[eST_Ice_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Ice_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Ice_Surface].SmallChunkySprayChanceScale = 0.5f;
    SurfData[eST_Ice_Surface].LargeChunkySprayChanceScale = 0.0f;
    SurfData[eST_Ice_Surface].ChunksUseWakeVelocity = 0;
    SurfData[eST_Ice_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Ice_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Ice_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Ice_Surface].GrindingParticles = 1;
    SurfData[eST_Ice_Surface].GrindingSparks = 0;

    SurfData[eST_Water_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Water_Surface].WakeSpeed = 0.5f;
    SurfData[eST_Water_Surface].CloudySprayActive = 0;
    SurfData[eST_Water_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Water_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Water_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Water_Surface].ImpactActive = 0;
    SurfData[eST_Water_Surface].ImpactLarge = 0;
    SurfData[eST_Water_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Water_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Water_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Water_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Water_Surface].ChunksUseWakeVelocity = 1;
    SurfData[eST_Water_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Water_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Water_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Water_Surface].GrindingParticles = 0;
    SurfData[eST_Water_Surface].GrindingSparks = 0;

    SurfData[eST_Slush_Surface].WakeAlpha = 0.75f;
    SurfData[eST_Slush_Surface].WakeSpeed = 0.4f;
    SurfData[eST_Slush_Surface].CloudySprayActive = 0;
    SurfData[eST_Slush_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Slush_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Slush_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Slush_Surface].ImpactActive = 0;
    SurfData[eST_Slush_Surface].ImpactLarge = 0;
    SurfData[eST_Slush_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Slush_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Slush_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Slush_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Slush_Surface].ChunksUseWakeVelocity = 1;
    SurfData[eST_Slush_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Slush_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Slush_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Slush_Surface].GrindingParticles = 0;
    SurfData[eST_Slush_Surface].GrindingSparks = 0;

    SurfData[eST_Rock_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Rock_Surface].WakeSpeed = 1.0f;
    SurfData[eST_Rock_Surface].CloudySprayActive = 0;
    SurfData[eST_Rock_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Rock_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Rock_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Rock_Surface].ImpactActive = 0;
    SurfData[eST_Rock_Surface].ImpactLarge = 0;
    SurfData[eST_Rock_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Rock_Surface].RockSprayChance = 0.2f;
    SurfData[eST_Rock_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Rock_Surface].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Rock_Surface].ChunksUseWakeVelocity = 1;
    SurfData[eST_Rock_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Rock_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Rock_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Rock_Surface].GrindingParticles = 0;
    SurfData[eST_Rock_Surface].GrindingSparks = 1;

    SurfData[eST_Rock_WipeOut].WakeAlpha = 0.0f;
    SurfData[eST_Rock_WipeOut].WakeSpeed = 1.0f;
    SurfData[eST_Rock_WipeOut].CloudySprayActive = 0;
    SurfData[eST_Rock_WipeOut].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Rock_WipeOut].ParticleSnowTrailActive = 0;
    SurfData[eST_Rock_WipeOut].SnowBuildupAmount = 0.0f;
    SurfData[eST_Rock_WipeOut].ImpactActive = 0;
    SurfData[eST_Rock_WipeOut].ImpactLarge = 0;
    SurfData[eST_Rock_WipeOut].ImpactMultiplier = 0.0f;
    SurfData[eST_Rock_WipeOut].RockSprayChance = 0.2f;
    SurfData[eST_Rock_WipeOut].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Rock_WipeOut].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Rock_WipeOut].ChunksUseWakeVelocity = 1;
    SurfData[eST_Rock_WipeOut].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Rock_WipeOut].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Rock_WipeOut].HasVeryTightTurnWake = 0;
    SurfData[eST_Rock_WipeOut].GrindingParticles = 0;
    SurfData[eST_Rock_WipeOut].GrindingSparks = 1;

    SurfData[eST_Gravel_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Gravel_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Gravel_Surface].CloudySprayActive = 0;
    SurfData[eST_Gravel_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Gravel_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Gravel_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Gravel_Surface].ImpactActive = 0;
    SurfData[eST_Gravel_Surface].ImpactLarge = 0;
    SurfData[eST_Gravel_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Gravel_Surface].RockSprayChance = 0.6f;
    SurfData[eST_Gravel_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Gravel_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Gravel_Surface].ChunksUseWakeVelocity = 1;
    SurfData[eST_Gravel_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Gravel_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Gravel_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Gravel_Surface].GrindingParticles = 0;
    SurfData[eST_Gravel_Surface].GrindingSparks = 1;

    SurfData[eST_Wood_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Wood_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Wood_Surface].CloudySprayActive = 0;
    SurfData[eST_Wood_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Wood_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Wood_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Wood_Surface].ImpactActive = 0;
    SurfData[eST_Wood_Surface].ImpactLarge = 0;
    SurfData[eST_Wood_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Wood_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Wood_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Wood_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Wood_Surface].ChunksUseWakeVelocity = 1;
    SurfData[eST_Wood_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Wood_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Wood_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Wood_Surface].GrindingParticles = 1;
    SurfData[eST_Wood_Surface].GrindingSparks = 0;

    SurfData[eST_Metal_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Metal_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Metal_Surface].CloudySprayActive = 0;
    SurfData[eST_Metal_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Metal_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Metal_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Metal_Surface].ImpactActive = 0;
    SurfData[eST_Metal_Surface].ImpactLarge = 0;
    SurfData[eST_Metal_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Metal_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Metal_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Metal_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Metal_Surface].ChunksUseWakeVelocity = 1;
    SurfData[eST_Metal_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Metal_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Metal_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Metal_Surface].GrindingParticles = 0;
    SurfData[eST_Metal_Surface].GrindingSparks = 1;

    SurfData[eST_Glass_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Glass_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Glass_Surface].CloudySprayActive = 0;
    SurfData[eST_Glass_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Glass_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Glass_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Glass_Surface].ImpactActive = 0;
    SurfData[eST_Glass_Surface].ImpactLarge = 0;
    SurfData[eST_Glass_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Glass_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Glass_Surface].SmallChunkySprayChanceScale = 0.5f;
    SurfData[eST_Glass_Surface].LargeChunkySprayChanceScale = 0.0f;
    SurfData[eST_Glass_Surface].ChunksUseWakeVelocity = 0;
    SurfData[eST_Glass_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Glass_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Glass_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Glass_Surface].GrindingParticles = 1;
    SurfData[eST_Glass_Surface].GrindingSparks = 0;

    SurfData[eST_Sand_Surface].WakeAlpha = 0.0f;
    SurfData[eST_Sand_Surface].WakeSpeed = 0.0f;
    SurfData[eST_Sand_Surface].CloudySprayActive = 0;
    SurfData[eST_Sand_Surface].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Sand_Surface].ParticleSnowTrailActive = 0;
    SurfData[eST_Sand_Surface].SnowBuildupAmount = 0.0f;
    SurfData[eST_Sand_Surface].ImpactActive = 0;
    SurfData[eST_Sand_Surface].ImpactLarge = 0;
    SurfData[eST_Sand_Surface].ImpactMultiplier = 0.0f;
    SurfData[eST_Sand_Surface].RockSprayChance = 0.0f;
    SurfData[eST_Sand_Surface].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Sand_Surface].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Sand_Surface].ChunksUseWakeVelocity = 1;
    SurfData[eST_Sand_Surface].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Sand_Surface].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Sand_Surface].HasVeryTightTurnWake = 0;
    SurfData[eST_Sand_Surface].GrindingParticles = 0;
    SurfData[eST_Sand_Surface].GrindingSparks = 0;

    SurfData[eST_Impassable].WakeAlpha = 1.0f;
    SurfData[eST_Impassable].WakeSpeed = 1.05f;
    SurfData[eST_Impassable].CloudySprayActive = 1;
    SurfData[eST_Impassable].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Impassable].ParticleSnowTrailActive = 1;
    SurfData[eST_Impassable].SnowBuildupAmount = 5.0f;
    SurfData[eST_Impassable].ImpactActive = 1;
    SurfData[eST_Impassable].ImpactLarge = 1;
    SurfData[eST_Impassable].ImpactMultiplier = 0.2f;
    SurfData[eST_Impassable].RockSprayChance = 0.0f;
    SurfData[eST_Impassable].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Impassable].LargeChunkySprayChanceScale = 0.4f;
    SurfData[eST_Impassable].ChunksUseWakeVelocity = 1;
    SurfData[eST_Impassable].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Impassable].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Impassable].HasVeryTightTurnWake = 1;
    SurfData[eST_Impassable].GrindingParticles = 1;
    SurfData[eST_Impassable].GrindingSparks = 0;

    SurfData[eST_BlackIce].WakeAlpha = 0.0f;
    SurfData[eST_BlackIce].WakeSpeed = 1.0f;
    SurfData[eST_BlackIce].CloudySprayActive = 0;
    SurfData[eST_BlackIce].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_BlackIce].ParticleSnowTrailActive = 0;
    SurfData[eST_BlackIce].SnowBuildupAmount = 0.0f;
    SurfData[eST_BlackIce].ImpactActive = 0;
    SurfData[eST_BlackIce].ImpactLarge = 0;
    SurfData[eST_BlackIce].ImpactMultiplier = 0.0f;
    SurfData[eST_BlackIce].RockSprayChance = 0.0f;
    SurfData[eST_BlackIce].SmallChunkySprayChanceScale = 0.4f;
    SurfData[eST_BlackIce].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_BlackIce].ChunksUseWakeVelocity = 0;
    SurfData[eST_BlackIce].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_BlackIce].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_BlackIce].HasVeryTightTurnWake = 0;
    SurfData[eST_BlackIce].GrindingParticles = 1;
    SurfData[eST_BlackIce].GrindingSparks = 0;

    SurfData[eST_Grass].WakeAlpha = 0.0f;
    SurfData[eST_Grass].WakeSpeed = 1.0f;
    SurfData[eST_Grass].CloudySprayActive = 0;
    SurfData[eST_Grass].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Grass].ParticleSnowTrailActive = 0;
    SurfData[eST_Grass].SnowBuildupAmount = 0.0f;
    SurfData[eST_Grass].ImpactActive = 0;
    SurfData[eST_Grass].ImpactLarge = 0;
    SurfData[eST_Grass].ImpactMultiplier = 0.0f;
    SurfData[eST_Grass].RockSprayChance = 0.0f;
    SurfData[eST_Grass].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Grass].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Grass].ChunksUseWakeVelocity = 1;
    SurfData[eST_Grass].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Grass].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Grass].HasVeryTightTurnWake = 0;
    SurfData[eST_Grass].GrindingParticles = 0;
    SurfData[eST_Grass].GrindingSparks = 0;

    SurfData[eST_Pavement].WakeAlpha = 0.0f;
    SurfData[eST_Pavement].WakeSpeed = 1.0f;
    SurfData[eST_Pavement].CloudySprayActive = 0;
    SurfData[eST_Pavement].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Pavement].ParticleSnowTrailActive = 0;
    SurfData[eST_Pavement].SnowBuildupAmount = 0.0f;
    SurfData[eST_Pavement].ImpactActive = 0;
    SurfData[eST_Pavement].ImpactLarge = 0;
    SurfData[eST_Pavement].ImpactMultiplier = 0.0f;
    SurfData[eST_Pavement].RockSprayChance = 0.2f;
    SurfData[eST_Pavement].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Pavement].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Pavement].ChunksUseWakeVelocity = 1;
    SurfData[eST_Pavement].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Pavement].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Pavement].HasVeryTightTurnWake = 0;
    SurfData[eST_Pavement].GrindingParticles = 0;
    SurfData[eST_Pavement].GrindingSparks = 1;

    SurfData[eST_Concrete].WakeAlpha = 0.0f;
    SurfData[eST_Concrete].WakeSpeed = 1.0f;
    SurfData[eST_Concrete].CloudySprayActive = 0;
    SurfData[eST_Concrete].CloudySprayMaxHeight = 45.0f;
    SurfData[eST_Concrete].ParticleSnowTrailActive = 0;
    SurfData[eST_Concrete].SnowBuildupAmount = 0.0f;
    SurfData[eST_Concrete].ImpactActive = 0;
    SurfData[eST_Concrete].ImpactLarge = 0;
    SurfData[eST_Concrete].ImpactMultiplier = 0.0f;
    SurfData[eST_Concrete].RockSprayChance = 0.0f;
    SurfData[eST_Concrete].SmallChunkySprayChanceScale = 1.0f;
    SurfData[eST_Concrete].LargeChunkySprayChanceScale = 1.0f;
    SurfData[eST_Concrete].ChunksUseWakeVelocity = 1;
    SurfData[eST_Concrete].MinChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Concrete].MaxChunkWakeVelocityMult = 1.1f;
    SurfData[eST_Concrete].HasVeryTightTurnWake = 0;
    SurfData[eST_Concrete].GrindingParticles = 0;
    SurfData[eST_Concrete].GrindingSparks = 1;

    // The slip friction curves, one per surface.
    MEM_copy(SurfData[eST_Snow_Packed].SlipFriction, D_004A38A4, 0x20);
    MEM_copy(SurfData[eST_Snow_Loose].SlipFriction, D_004A38AC, 0x20);
    MEM_copy(SurfData[eST_Snow_Powder].SlipFriction, D_004A38B4, 0x20);
    MEM_copy(SurfData[eST_Snow_DeepPowder].SlipFriction, D_004A38BC, 0x20);
    MEM_copy(SurfData[eST_Ice_Surface].SlipFriction, D_004A38C4, 0x20);
    MEM_copy(SurfData[eST_Water_Surface].SlipFriction, D_004A38CC, 0x20);
    MEM_copy(SurfData[eST_Slush_Surface].SlipFriction, D_004A38D4, 0x20);
    MEM_copy(SurfData[eST_Rock_Surface].SlipFriction, D_004A38DC, 0x20);
    MEM_copy(SurfData[eST_Rock_WipeOut].SlipFriction, D_004A38E4, 0x20);
    MEM_copy(SurfData[eST_Gravel_Surface].SlipFriction, D_004A38EC, 0x20);
    MEM_copy(SurfData[eST_Wood_Surface].SlipFriction, D_004A38F4, 0x20);
    MEM_copy(SurfData[eST_Metal_Surface].SlipFriction, D_004A38FC, 0x20);
    MEM_copy(SurfData[eST_Glass_Surface].SlipFriction, D_004A3904, 0x20);
    MEM_copy(SurfData[eST_Sand_Surface].SlipFriction, D_004A390C, 0x20);
    MEM_copy(SurfData[eST_Impassable].SlipFriction, D_004A3914, 0x20);
    MEM_copy(SurfData[eST_BlackIce].SlipFriction, D_004A391C, 0x20);
    MEM_copy(SurfData[eST_Grass].SlipFriction, D_004A3924, 0x20);
    MEM_copy(SurfData[eST_Pavement].SlipFriction, D_004A392C, 0x20);
    MEM_copy(SurfData[eST_Concrete].SlipFriction, D_004A3934, 0x20);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", purge__14cSurfPropCache);
#ifdef SKIP_ASM
/**
 * Releases the surface property cache; does nothing in this build.
 */
void cSurfPropCache::purge()
{
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", __11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Constructs the PS2 memory card object: resets every field (Init, called directly).
 *
 * The unit is worldpainter/quadtree, but the class is util/bxps2memcard.h's.
 */
cPS2MemCard::cPS2MemCard()
{
    cPS2MemCard::Init();
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", _$_11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Destroys the PS2 memory card object: finishes any pending card operation and frees the icon data.
 *
 * Calls CleanUp directly (waits for a pending sceMcSync and clears the operation state) and MEM_frees the icon file
 * data (mIconFileData).
 */
cPS2MemCard::~cPS2MemCard()
{
    cPS2MemCard::CleanUp();
    void* iconData = mIconFileData;
    if (iconData != 0) {
        MEM_free(iconData);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", Init__11cPS2MemCard);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void MEM_fill_4050(void* dst, int c, int n) __asm__("MEM_fill");

/**
 * Puts the memory-card object into its idle state.
 *
 * Called by the constructor and through virtual slot 2. Sets mTitleOffsLF to 0x1C, mState, mDevice and mGetInfoDevice
 * to 0, mMaxFiles to 6, mFileDescriptor, mCurrentFileSlot and mIconFileHandle to -1, clears the remaining counters and
 * pending flags, the static libmc result words cPS2MemCard::mcInfoType / cPS2MemCard::mcInfoFree /
 * cPS2MemCard::mcInfoFormat (sceMcGetInfo) and cPS2MemCard::mcResult (last
 * result), the name/path buffers, both device records (mDevices), the file slots (mFileSlots), the directory entries
 * (mFileDirEntry, mDirTable) and mSourceIconPath.
 */
void cPS2MemCard::Init()
{
    mTitleOffsLF = 0x1C;
    mState = 0;
    mDevice = 0;
    mGetInfoDevice = 0;
    mGetInfoPending = 0;
    unk_04C = 0;
    cPS2MemCard::mcInfoType = 0;
    cPS2MemCard::mcInfoFree = 0;
    cPS2MemCard::mcResult = 0;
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
    cPS2MemCard::mcInfoFormat = 0;
    mScanFileSlot = 0;
    mOpenMode = 0;
    mSeekOrigin = 0;
    mSeekOffset = 0;
    mFileInfoValid = false;
    MEM_fill_4050(mFileName, 0, 0x40);
    MEM_fill_4050(mFilePath, 0, 0x40);
    MEM_fill_4050(mIconFilePath, 0, 0x40);
    MEM_fill_4050(mDirPattern, 0, 0x40);
    for (int i = 0; i < 2; i++) {
        mDevices[i].mType = 0;
        mDevices[i].mFreeClusters = 0;
        mDevices[i].mLastError = 0;
        mDevices[i].mFormat = 0;
        mDevices[i].mCardChanged = 0;
    }
    MEM_fill_4050(&mFileDirEntry, 0, 0x40);
    MEM_fill_4050(mFileSlots, 0, 720);
    MEM_fill_4050(mDirTable, 0, 0x1000);
    MEM_fill_4050(mSourceIconPath, 0, 0x20);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", GetDir1__11cPS2MemCardPUs);
#ifdef SKIP_ASM
/**
 * Starts a directory listing from a 16-bit pattern: converts @p name to ASCII into a 1000-byte stack buffer (strcpy2)
 * and passes it to the card's virtual slot 6 (cPS2MemCard::GetDir).
 *
 * @param name  the sceMcGetDir pattern (16-bit characters)
 */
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
/**
 * Starts a directory listing: copies @p name into the search pattern (mDirPattern) and calls cPS2MemCard::enterState with state
 * 5; cPS2MemCard::Update then runs cPS2MemCard::issueGetDir (sceMcGetDir of up to 6 entries into mDirTable).
 *
 * @param name  the sceMcGetDir pattern (ASCII; no length check)
 */
void cPS2MemCard::GetDir(const char* name)
{
    strcpy(mDirPattern, name);
    this->enterState(5);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueGetDir__11cPS2MemCard);
#ifdef SKIP_ASM
extern "C" void* MEM_fill(void* dst, int c, int n);

/**
 * Issues the directory listing of cPS2MemCard::GetDir: clears the directory table (mDirTable, 0x1000 bytes) and calls
 * sceMcGetDir (sceMcGetDir) on the current port (mDevice) with the pattern mDirPattern, for at most 6 entries.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 6, where cPS2MemCard::Update waits for the listing. cPS2MemCard::Update calls it in state 5.
 */
void cPS2MemCard::issueGetDir()
{
    char* buf = (char*)&mDirTable[0];
    MEM_fill(buf, 0, 0x1000);
    int mcResult = sceMcGetDir(mDevice, 0, mDirPattern, 0, 6, buf);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(6);
    }
}
#endif

extern "C" void* enterState__11cPS2MemCardi(cPS2MemCard*, int);

//100%
INCLUDE_ASM("util/bxps2memcard", startReadFileInfo__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Starts reading the directory entry of a file slot: stores @p fileSlot in the current slot (mCurrentFileSlot) and
 * calls cPS2MemCard::enterState with state 34; cPS2MemCard::Update then runs cPS2MemCard::issueGetFileInfo. Card vtable slot 76.
 *
 * @param fileSlot  the file slot index (0 .. mMaxFiles - 1; not checked)
 * @return cPS2MemCard::enterState's return register (it returns nothing)
 */
void* cPS2MemCard::startReadFileInfo(int fileSlot)
{
    mCurrentFileSlot = fileSlot;
    return enterState(34);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueGetFileInfo__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the single-entry directory read for the current file slot: clears mFileInfoValid, copies the slot's name
 * (mFileSlots[mCurrentFileSlot].mFileName) into the file name (mFileName), writes "/<name>/<name>" into the path
 * (mFilePath) and calls sceMcGetDir (sceMcGetDir) for that path with one entry into mFileDirEntry.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 35. cPS2MemCard::Update calls it in state 34; cPS2MemCard::GetDataSize later reads the entry's
 * m_fileSizeByte.
 */
void cPS2MemCard::issueGetFileInfo()
{
    char* name = mFileName;
    mFileInfoValid = false;
    char* path = mFilePath;
    strcpy(name, mFileSlots[mCurrentFileSlot].mFileName);
    sprintf(path, "/%s/%s", name, name);
    int mcResult = sceMcGetDir(mDevice, 0, path, 0, 1, &mFileDirEntry);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(35);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", Format__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Starts formatting the card in the current port.
 *
 * Calls cPS2MemCard::enterState with state 17; Update (cPS2MemCard::Update) then issues sceMcFormat through cPS2MemCard::issueFormat.
 * cPS2MemCard::DidFormatFail (slot 9) reports a failure afterwards.
 */
void cPS2MemCard::Format()
{
    enterState(17);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueFormat__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the format of cPS2MemCard::Format: calls sceMcFormat (sceMcFormat) on the current port (mDevice).
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 18. cPS2MemCard::Update calls it in state 17.
 */
void cPS2MemCard::issueFormat()
{
    int mcResult = sceMcFormat(mDevice, 0);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(18);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", DeleteFileSlot__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Starts deleting the save in a file slot.
 *
 * Stores @p fileSlot in mCurrentFileSlot and calls cPS2MemCard::enterState with state 19; Update (cPS2MemCard::Update) then runs
 * cPS2MemCard::startDeleteSave, which builds the "<name>/<name>" path from the slot and requests the sceMcDelete
 * states.
 *
 * @param fileSlot  the file slot (0..mMaxFiles-1)
 */
void cPS2MemCard::DeleteFileSlot(int fileSlot)
{
    mCurrentFileSlot = fileSlot;
    enterState(19);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetDataSize__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the size of the save file found by the last file lookup.
 *
 * The whole body reads mFileDirEntry.m_fileSizeByte (+0x490), filled by the single-entry sceMcGetDir of cPS2MemCard::issueGetFileInfo.
 *
 * @return the file size in bytes
 */
int cPS2MemCard::GetDataSize()
{
    return (int)mFileDirEntry.m_fileSizeByte;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetDataSize__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Sets the size of the save data the next operations expect.
 *
 * Stores @p val in mDataSize: Update compares it with the directory entry's m_fileSizeByte, slot 23
 * (cPS2MemCard::SpaceRequired1) turns it into the space needed, and the raw read/write requests use it as the transfer
 * size.
 *
 * @param val  the data size in bytes
 */
void cPS2MemCard::SetDataSize(int val)
{
    mDataSize = val;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startDeleteSave__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Starts deleting the save in the current file slot: clears mFileInfoValid, copies the slot's name
 * (mFileSlots[mCurrentFileSlot].mFileName) into the file name (mFileName), writes "/<name>/<name>" into the path
 * (mFilePath) and calls cPS2MemCard::enterState with state 54.
 *
 * States 54-59 then delete the data file, the icon files, icon.sys and finally the directory (sceMcDelete each).
 * cPS2MemCard::Update calls it in state 19, which cPS2MemCard::DeleteFileSlot requests.
 */
void cPS2MemCard::startDeleteSave()
{
    char* name = mFileName;
    mFileInfoValid = false;
    strcpy(name, mFileSlots[mCurrentFileSlot].mFileName);
    sprintf(mFilePath, "/%s/%s", name, name);
    enterState(54);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", CheckDevice__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Selects a memory-card port and starts checking what is in it.
 *
 * Stores @p device in mDevice; when the card is not busy (virtual slot 11, cPS2MemCard::IsBusy) also stores it in
 * mGetInfoDevice and calls cPS2MemCard::enterState with state 3, which starts a sceMcGetInfo on the port (cPS2MemCard::startGetInfo). Update
 * (cPS2MemCard::Update) records the result in the device record.
 *
 * @param device  the port to use (0 or 1)
 */
void cPS2MemCard::CheckDevice(int device)
{
    mDevice = device;
    if (IsBusy() == 0) {
        mGetInfoDevice = device;
        this->enterState(3);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", ClearCardChanged__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Clears the current port's card-changed flag (mCardChanged of mDevices[mDevice]) and turns a last libmc result
 * (mLastError) of kMcResChangedCard (-1) into 0. Card vtable slot 47.
 */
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
/**
 * Starts creating a save directory: copies @p name into the file name (mFileName), writes "/<name>" into the path
 * (mFilePath) and calls cPS2MemCard::enterState with state 20.
 *
 * cPS2MemCard::Update then, once no error is pending, runs state 36 (sceMcMkdir of the path) and the icon.sys and icon
 * file writes that follow (states 37-51).
 *
 * @param name  the directory name (ASCII; no length check)
 */
void cPS2MemCard::CreateFileSlot(const char* name)
{
    char* fileName = mFileName;
    strcpy(fileName, name);
    sprintf(mFilePath, "/%s", fileName);
    this->enterState(20);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", CreateFileSlot1__11cPS2MemCardPUs);
#ifdef SKIP_ASM
// PORT: strcpy2 takes (dst, src); the unit declares it with one arg

/**
 * Starts creating a save directory from a 16-bit name: converts @p name to ASCII into the file name (mFileName,
 * strcpy2), writes "/<name>" into the path (mFilePath) and calls cPS2MemCard::enterState with state 20, like
 * cPS2MemCard::CreateFileSlot.
 *
 * @param name  the directory name (16-bit characters)
 */
void cPS2MemCard::CreateFileSlot1(unsigned short* name)
{
    char* fileName = mFileName;
    strcpy2(fileName, name);
    sprintf(mFilePath, "/%s", fileName);
    this->enterState(20);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", StartFileSlotWrite1__11cPS2MemCardPUsii);
#ifdef SKIP_ASM
// PORT: strcpy2 takes (dst, src); the unit declares it with one arg

/**
 * Starts writing a save file named by a 16-bit string: converts @p wname to ASCII into the file name (mFileName,
 * strcpy2), then does what cPS2MemCard::StartFileSlotWrite does (path "/<name>/<name>", buffer, size, state 21).
 *
 * @param wname  the save directory and file name (16-bit characters)
 * @param writeBuffer  the data to write
 * @param writeSize  the number of bytes to write
 */
void cPS2MemCard::StartFileSlotWrite1(unsigned short* wname, int writeBuffer, int writeSize)
{
    char* name = mFileName;
    strcpy2(name, wname);
    sprintf(mFilePath, "/%s/%s", name, name);
    mBuffer = writeBuffer;
    mTransferSize = writeSize;
    this->enterState(21);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", StartFileSlotWrite__11cPS2MemCardPCcii);
#ifdef SKIP_ASM
/**
 * Starts writing a save file: copies @p src into the file name (mFileName), writes "/<name>/<name>" into the path
 * (mFilePath), stores the buffer in mBuffer and the size in mTransferSize and calls cPS2MemCard::enterState with state 21.
 *
 * cPS2MemCard::Update then, once no error is pending, opens the path for writing (state 22, sceMcOpen mode 0x203) and
 * writes the buffer (state 23, sceMcWrite).
 *
 * @param src  the save directory and file name (ASCII; no length check)
 * @param writeBuffer  the data to write
 * @param writeSize  the number of bytes to write
 */
void cPS2MemCard::StartFileSlotWrite(const char* src, int writeBuffer, int writeSize)
{
    char* name = mFileName;
    strcpy(name, src);
    sprintf(mFilePath, "/%s/%s", name, name);
    mBuffer = writeBuffer;
    mTransferSize = writeSize;
    this->enterState(21);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", StartFileSlotWrite2__11cPS2MemCardiii);
#ifdef SKIP_ASM
extern "C" void getFileSlotName__11cPS2MemCardiPc(cPS2MemCard* self, int a1, char* dst);

/**
 * Starts writing a save file into an existing file slot: copies the slot's name into a 64-byte stack buffer
 * (cPS2MemCard::getFileSlotName) and passes it, @p writeBuffer and @p writeSize to the card's virtual slot 36 (cPS2MemCard::StartFileSlotWrite).
 *
 * @param fileSlot  the file slot index (0 .. mMaxFiles - 1; not checked)
 * @param writeBuffer  the data to write
 * @param writeSize  the number of bytes to write
 */
void cPS2MemCard::StartFileSlotWrite2(int fileSlot, int writeBuffer, int writeSize)
{
    char name[64];
    this->getFileSlotName(fileSlot, name);
    StartFileSlotWrite(name, writeBuffer, writeSize);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", WriteData__11cPS2MemCardii);
#ifdef SKIP_ASM
/**
 * Starts writing more data to the open save file: stores the buffer in mBuffer and the size in mTransferSize and calls
 * cPS2MemCard::enterState with state 23, which issues sceMcWrite on mFileDescriptor. Card vtable slot 41.
 *
 * @param buffer  the data to write
 * @param transferSize  the number of bytes to write
 */
void cPS2MemCard::WriteData(int buffer, int transferSize)
{
    mBuffer = buffer;
    mTransferSize = transferSize;
    enterState(23);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsWriteWaiting__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tests whether a file write is waiting for the caller.
 *
 * @return true when mState is kStateWriteWaiting (52)
 */
bool cPS2MemCard::IsWriteWaiting()
{
    return mState == kStateWriteWaiting;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetWriteFailed__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Marks the current write as failed: sets mWriteFailed to 1, and cPS2MemCard::Update then abandons the write by calling
 * cPS2MemCard::enterState with state 24, which closes the save file. On Tour's cMemCard::SetWriteFailed; card vtable slot 44.
 */
void cPS2MemCard::SetWriteFailed()
{
    mWriteFailed = 1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetWriteClose__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Closes the save file after writing: calls cPS2MemCard::enterState with state 24, which issues sceMcClose when mFileDescriptor
 * is open and otherwise goes on to state 25. On Tour's cMemCard::SetWriteClose; card vtable slot 43.
 */
void cPS2MemCard::SetWriteClose()
{
    enterState(0x18);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startLoadFile__11cPS2MemCardPcii);
#ifdef SKIP_ASM
/**
 * Starts reading a save file: copies @p src into the file name (mFileName), writes "/<name>/<name>" into the path
 * (mFilePath), stores the buffer in mBuffer and the size in mTransferSize and calls cPS2MemCard::enterState with state 27.
 *
 * cPS2MemCard::Update then, once no error is pending, opens the path for reading (state 28, sceMcOpen mode 1) and reads
 * the buffer (state 29, sceMcRead); a read that returns fewer bytes than asked for ends in the error state with -10001.
 * cPS2MemCard::StartFileSlotRead calls it with a file slot's name.
 *
 * @param src  the save directory and file name (ASCII; no length check)
 * @param readBuffer  the buffer to read into
 * @param readSize  the number of bytes to read
 */
void cPS2MemCard::startLoadFile(char* src, int readBuffer, int readSize)
{
    char* name = mFileName;
    strcpy(name, src);
    sprintf(mFilePath, "/%s/%s", name, name);
    mBuffer = readBuffer;
    mTransferSize = readSize;
    enterState(27);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", StartFileSlotRead__11cPS2MemCardiii);
#ifdef SKIP_ASM
/**
 * Starts loading the save in a file slot into a buffer.
 *
 * Copies the slot's directory name into a local buffer (cPS2MemCard::getFileSlotName) and hands it to cPS2MemCard::startLoadFile, which builds the
 * "<name>/<name>" path, records the buffer and size and requests the open/read states.
 *
 * @param fileSlot  the file slot to read
 * @param buffer  where the data goes
 * @param transferSize  number of bytes to read
 */
void cPS2MemCard::StartFileSlotRead(int fileSlot, int buffer, int transferSize)
{
    char name[64];
    this->getFileSlotName(fileSlot, name);
    this->startLoadFile(name, buffer, transferSize);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", ReadData__11cPS2MemCardii);
#ifdef SKIP_ASM
/**
 * Starts reading more data from the open save file: stores the buffer in mBuffer and the size in mTransferSize and
 * calls cPS2MemCard::enterState with state 29, which issues sceMcRead on mFileDescriptor. Card vtable slot 30.
 *
 * @param buffer  the buffer to read into
 * @param transferSize  the number of bytes to read
 */
void cPS2MemCard::ReadData(int buffer, int transferSize)
{
    mBuffer = buffer;
    mTransferSize = transferSize;
    enterState(29);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsReadWaiting__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tests whether a file read is waiting for the caller.
 *
 * @return true when mState is kStateReadWaiting (53)
 */
bool cPS2MemCard::IsReadWaiting()
{
    return mState == kStateReadWaiting;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetReadFailed__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Marks the current read as failed: sets mReadFailed to 1, and cPS2MemCard::Update then abandons the read by calling
 * cPS2MemCard::enterState with state 30, which closes the save file. On Tour's cMemCard::SetReadFailed; card vtable slot 33.
 */
void cPS2MemCard::SetReadFailed()
{
    mReadFailed = 1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetReadClose__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Closes the save file after reading: calls cPS2MemCard::enterState with state 30, which issues sceMcClose when mFileDescriptor
 * is open and otherwise goes on to state 31. On Tour's cMemCard::SetReadClose; card vtable slot 32.
 */
void cPS2MemCard::SetReadClose()
{
    enterState(0x1e);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", enterState__11cPS2MemCardi);
#ifdef SKIP_ASM
extern "C" int startGetInfo__11cPS2MemCard(cPS2MemCard* self);
extern "C" void markIconSysUnreadable__11cPS2MemCardi(cPS2MemCard* self, int a1);
extern "C" int ASYNCFILE_load(char* path, int a1);

struct sIconSys_48C0 {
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
extern sIconSys_48C0 cPS2MemCard_iconSys;

static inline int slotOf_48C0(int state, int a, int b)
{
    return state == a ? 1 : (state == b ? 2 : 0);
}


/**
 * Moves the memory-card driver to a new state and issues the libmc request that state starts.
 *
 * Stores @p state in mState. Each sceMc* result goes to cPS2MemCard::mcResult, and a negative result (for opens and
 * reads a nonzero one) moves to the error state 1 by a recursive call. State 1 records the result in the current
 * port's record (mDevices[mDevice].mLastError), frees the icon data (mIconFileData), closes an open file (then state
 * 2) and clears the transfer fields; 3 starts sceMcGetInfo (cPS2MemCard::startGetInfo); 7 finds the next named file
 * slot and opens its icon.sys (8), whose read (10), close (9) and directory reads of the slot's files (11-14) fill the
 * file list (a failed read marks the slot with cPS2MemCard::markIconSysUnreadable); 22/23 open and write the save file,
 * 28/29 open and read it, 24 and 30 close it; 36-51 create the save directory and write icon.sys (title from mTitle
 * through cMemCard::AsciiToShiftJIS, colours and lights from cPS2MemCard::iconBgColor..cPS2MemCard::iconAmbient) and
 * the icon files (loaded asynchronously with ASYNCFILE_load from
 * mSourceIconPath); 54-59 delete a save's files and directory. Waiting states return without a call; any other state
 * starts sceMcGetInfo when none is pending (mGetInfoPending clear). cPS2MemCard::Update polls sceMcSync and picks the
 * next state.
 *
 * @param state  the new state
 * @return nothing; the return register holds whatever the last call left there
 */
void* cPS2MemCard::enterState(int state)
{
    mState = state;
    switch (state) {
    case 1: {
        mDevices[mDevice].mLastError = cPS2MemCard::mcResult;
        if (mIconFileData != 0) {
            MEM_free(mIconFileData);
            mIconFileData = 0;
        }
        if (mFileDescriptor >= 0) {
            int mcResult = sceMcClose(mFileDescriptor);
            cPS2MemCard::mcResult = mcResult;
            if (mcResult >= 0) {
                enterState(2);
            }
            mFileDescriptor = -1;
        }
        mBuffer = 0;
        mCurrentFileSlot = -1;
        mTransferSize = 0;
        break;
    }
    case 3:
        startGetInfo();
        break;
    case 36: {
        mWriteFailed = 0;
        int mcResult = sceMcMkdir(mDevice, 0, mFilePath);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 37: {
        char* path = mIconFilePath;
        sprintf(path, "%s/%s", mFilePath, "icon.sys");
        int mcResult = sceMcOpen(mDevice, 0, path, 515);
        cPS2MemCard::mcResult = mcResult;
        mFileDescriptor = -1;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 38: {
        char* title = mTitle;
        MEM_fill(&cPS2MemCard_iconSys, 0, 964);
        memcpy(&cPS2MemCard_iconSys, "PS2D", 5);
        AsciiToShiftJIS(cPS2MemCard_iconSys.title, title);
        if (mTitleOffsLF > 0)
            cPS2MemCard_iconSys.offsLF = mTitleOffsLF;
        else
            cPS2MemCard_iconSys.offsLF = (int)strlen(title) * 2;
        cPS2MemCard_iconSys.transRate = 0x60;
        MEM_copy(cPS2MemCard_iconSys.bgColor, cPS2MemCard::iconBgColor, 0x40);
        MEM_copy(cPS2MemCard_iconSys.lightDir, cPS2MemCard::iconLightDir, 0x30);
        MEM_copy(cPS2MemCard_iconSys.lightColor, cPS2MemCard::iconLightColor, 0x30);
        MEM_copy(cPS2MemCard_iconSys.ambient, cPS2MemCard::iconAmbient, 0x10);
        strcpy(cPS2MemCard_iconSys.fnameView, cPS2MemCard::iconFileNames[0]);
        strcpy(cPS2MemCard_iconSys.fnameCopy, cPS2MemCard::iconFileNames[1]);
        strcpy(cPS2MemCard_iconSys.fnameDel, cPS2MemCard::iconFileNames[2]);
        int mcResult = sceMcWrite(mFileDescriptor, (int)&cPS2MemCard_iconSys, 964);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 39: {
        int mcResult = sceMcClose(mFileDescriptor);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(1);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case 40: case 44: case 0x30: {
        char path[64];
        if (mIconFileData != 0) {
            MEM_free(mIconFileData);
            mIconFileData = 0;
        }
        int slot = slotOf_48C0(mState, 44, 0x30);
        sprintf(path, "%s/%s", mSourceIconPath, cPS2MemCard::iconFileNames[slot]);
        mIconFileHandle = ASYNCFILE_load(path, 0x100);
        break;
    }
    case 41: case 45: case 49: {
        int slot = slotOf_48C0(mState, 45, 49);
        char* path = mIconFilePath;
        sprintf(path, "/%s/%s", mFileName, cPS2MemCard::iconFileNames[slot]);
        int mcResult = sceMcOpen(mDevice, 0, path, 515);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(1);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case 42: case 46: case 50: {
        int mcResult = sceMcWrite(mFileDescriptor, (int)mIconFileData, mIconFileSize);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 43: case 47: case 51: {
        if (mIconFileData != 0) {
            MEM_free(mIconFileData);
            mIconFileData = 0;
        }
        int mcResult = sceMcClose(mFileDescriptor);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(1);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case 22: {
        int mcResult = sceMcOpen(mDevice, 0, mFilePath, 515);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(1);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case 23: {
        int mcResult = sceMcWrite(mFileDescriptor, mBuffer, mTransferSize);
        cPS2MemCard::mcResult = mcResult;
        mBuffer = 0;
        mTransferSize = 0;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 0x18:
        if (mFileDescriptor >= 0) {
            int mcResult = sceMcClose(mFileDescriptor);
            cPS2MemCard::mcResult = mcResult;
            if (mcResult < 0) {
                mFileDescriptor = -1;
                enterState(1);
            } else {
                mFileDescriptor = -1;
            }
        } else {
            enterState(25);
        }
        break;
    case 0x1C: {
        mReadFailed = 0;
        int mcResult = sceMcOpen(mDevice, 0, mFilePath, 1);
        cPS2MemCard::mcResult = mcResult;
        mFileDescriptor = -1;
        if (mcResult != 0)
            enterState(1);
        break;
    }
    case 29: {
        int mcResult = sceMcRead(mFileDescriptor, mBuffer, mTransferSize);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult != 0)
            enterState(1);
        break;
    }
    case 0x1E:
        if (mFileDescriptor >= 0) {
            int mcResult = sceMcClose(mFileDescriptor);
            cPS2MemCard::mcResult = mcResult;
            if (mcResult < 0) {
                mFileDescriptor = -1;
                enterState(1);
            } else {
                mFileDescriptor = -1;
            }
        } else {
            enterState(0x1F);
        }
        break;
    case 54: {
        mDevices[mDevice].mLastError = 0;
        int mcResult = sceMcDelete(mDevice, 0, mFilePath);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 55: case 0x38: case 57: {
        int slot = slotOf_48C0(mState, 0x38, 57);
        char* path = mIconFilePath;
        sprintf(path, "/%s/%s", mFileName, cPS2MemCard::iconFileNames[slot]);
        int mcResult = sceMcDelete(mDevice, 0, path);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 58: {
        char* path = mIconFilePath;
        sprintf(path, "/%s/%s", mFileName, "icon.sys");
        int mcResult = sceMcDelete(mDevice, 0, path);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 59: {
        int mcResult = sceMcDelete(mDevice, 0, mFileName);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(1);
        break;
    }
    case 7:
        for (mScanFileSlot = 0; mScanFileSlot < mMaxFiles; mScanFileSlot++) {
            if (HasFileName(mScanFileSlot)) {
                sprintf(mIconFilePath, "/%s/%s", mFileSlots[mScanFileSlot].mFileName, "icon.sys");
                enterState(8);
                break;
            }
        }
        break;
    case 8: {
        int mcResult = sceMcOpen(mDevice, 0, mIconFilePath, 1);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0) {
            mFileDescriptor = -1;
            markIconSysUnreadable(mScanFileSlot);
            enterState(0x10);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case 10: {
        int mcResult = sceMcRead(mFileDescriptor, (int)&cPS2MemCard_iconSys, 964);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0) {
            markIconSysUnreadable(mScanFileSlot);
            enterState(0xF);
        }
        break;
    }
    case 9: {
        int mcResult = sceMcClose(mFileDescriptor);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0) {
            enterState(0x10);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case 11: {
        char* path = mFilePath;
        mFileInfoValid = false;
        tPS2MemCardDirEntry* entry = &mFileDirEntry;
        char* name = mFileSlots[mScanFileSlot].mFileName;
        sprintf(path, "/%s/%s", name, name);
        MEM_fill(entry, 0, 0x40);
        int mcResult = sceMcGetDir(mDevice, 0, path, 0, 1, entry);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(0x10);
        break;
    }
    case 0xC: case 13: case 0xE: {
        int slot = slotOf_48C0(mState, 13, 0xE);
        char* path = mIconFilePath;
        tPS2MemCardDirEntry* entry = &mFileDirEntry;
        sprintf(path, "/%s/%s", mFileSlots[mScanFileSlot].mFileName, cPS2MemCard::iconFileNames[slot]);
        MEM_fill(entry, 0, 0x40);
        int mcResult = sceMcGetDir(mDevice, 0, path, 0, 1, entry);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0)
            enterState(0x10);
        break;
    }
    case 0xF: {
        int mcResult = sceMcClose(mFileDescriptor);
        cPS2MemCard::mcResult = mcResult;
        if (mcResult < 0) {
            mFileDescriptor = -1;
            enterState(0x10);
        } else {
            mFileDescriptor = -1;
        }
        break;
    }
    case 2: case 4: case 6: case 0x10: case 18: case 21: case 25: case 27: case 0x1F:
    case 35: case 52: case 53: case 61: case 0x40: case 66: case 68: case 70:
    case 72: case 74: case 76: case 78:
        break;
    default:
        if (mGetInfoPending == 0)
            startGetInfo();
        break;
    }
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds whatever the case left)
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startGetInfo__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Starts a sceMcGetInfo on the current port: clears mTransferSize and the three result words (type
 * cPS2MemCard::mcInfoType, free clusters cPS2MemCard::mcInfoFree, format cPS2MemCard::mcInfoFormat), calls
 * sceMcGetInfo on mDevice, stores whether the call was accepted in
 * mGetInfoPending (the pending flag cPS2MemCard::Update polls) and sets unk_04C to 5.
 *
 * @return 1 when the request was issued, else 0
 */
int cPS2MemCard::startGetInfo()
{
    cPS2MemCard::mcInfoType = 0;
    mTransferSize = 0;
    int devicePort = mDevice;
    cPS2MemCard::mcInfoFormat = 0;
    cPS2MemCard::mcInfoFree = 0;
    int syncPending = sceMcGetInfo(devicePort, 0, &cPS2MemCard::mcInfoType, &cPS2MemCard::mcInfoFree,
                                   &cPS2MemCard::mcInfoFormat) == 0;
    mGetInfoPending = syncPending;
    unk_04C = 5;
    return syncPending;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsBusy__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tests whether the card object is in the middle of an operation.
 *
 * @return true when mState is not idle (0) or a sceMcGetInfo is still pending (mGetInfoPending)
 */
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
/**
 * Tests whether the last card operation in the current port failed.
 *
 * Looks at the device record's result word (mDevices[mDevice].mLastError, the mapped sceMcSync result): -1, -3, -8, -9,
 * -10, -10001 and -10002 count as a failure. Virtual slot 9, declared right after Format; the test itself is not
 * specific to formatting.
 *
 * @return true when the last result is one of those codes
 */
bool cPS2MemCard::DidFormatFail()
{
    switch (((&mDevices[0]))[mDevice].mLastError) {
    case -1:
    case -3:
    case -8:
    case -9:
    case -10:
    case -10001:
    case -10002:
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetLastError__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Returns the last libmc result of a port (mLastError of device record mDevices[@p i]) when it is one of the codes the
 * driver knows (0, -1 .. -7, -10001, -10002), and -10 for anything else (-8, -9, -10, other negatives, positives).
 *
 * cPS2MemCard::Update resets the port's info (cPS2MemCard::clearDeviceInfo) on -10 or -1 and the directory data (cPS2MemCard::clearDirData) on -10
 * or -2.
 *
 * @param i  the memory-card port (0 or 1)
 * @return the result code, or -10
 */
int cPS2MemCard::GetLastError(int i)
{
    switch (mDevices[i].mLastError) {
    case -10002:
    case -10001:
    case -7:
    case -6:
    case -5:
    case -4:
    case -3:
    case -2:
    case -1:
    case 0:
        return mDevices[i].mLastError;
    case -10:
    case -9:
    case -8:
    default:
        return -10;
    }
}
#endif

//99.38%
INCLUDE_ASM("util/bxps2memcard", DidErrorOccur__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns whether the current port (mDevice) has an error: GetLastError for it is nonzero. Card vtable slot 73;
 * cPS2MemCard::Update checks it before starting a create, write or read.
 *
 * @return true when GetLastError returns nonzero
 */
bool cPS2MemCard::DidErrorOccur()
{
    return GetLastError(mDevice) != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", clearDeviceInfo__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Clears the current port's card type (mType) and free-cluster count (mFreeClusters) in mDevices[mDevice].
 */
void cPS2MemCard::clearDeviceInfo()
{
    mDevices[mDevice].mType = 0;
    mDevices[mDevice].mFreeClusters = 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", clearDirData__11cPS2MemCard);
#ifdef SKIP_ASM
extern "C" void clearFileDirEntry__11cPS2MemCard(cPS2MemCard* self);

/**
 * Empties the directory data: clears unk_050 and mNumDirTable, the single directory entry mFileDirEntry (0x40 bytes),
 * the six file slots mFileSlots (720 bytes) and the directory table mDirTable (0x1000 bytes), then calls cPS2MemCard::clearFileDirEntry
 * (which clears mFileDirEntry again).
 */
void cPS2MemCard::clearDirData()
{
    unk_050 = 0;
    mNumDirTable = 0;
    MEM_fill(&mFileDirEntry, 0, 0x40);
    MEM_fill(&mFileSlots[0], 0, 720);
    MEM_fill(&mDirTable[0], 0, 0x1000);
    clearFileDirEntry();
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", clearFileDirEntry__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Clears the single directory entry mFileDirEntry (0x40 bytes).
 */
void cPS2MemCard::clearFileDirEntry()
{
    MEM_fill(&mFileDirEntry, 0, 0x40);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsInvalid__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Returns whether the last libmc result of a port (mLastError of device record mDevices[@p device]) is
 * kMcResNotPS2Card (-10002), the code cPS2MemCard::Update stores for a card that is not a PS2 memory card.
 *
 * @param device  the memory-card port (0 or 1)
 * @return true for a non-PS2 card
 */
bool cPS2MemCard::IsInvalid(int device)
{
    return mDevices[device].mLastError == tPS2MemCardDevice::kMcResNotPS2Card;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetFreeSpace1__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Returns the free space on the card in a port: the free-cluster count (mFreeClusters) sceMcGetInfo stored in device
 * record mDevices[@p device].
 *
 * @param device  the memory-card port (0 or 1)
 * @return the free clusters (1 KB each on a PS2 card)
 */
int cPS2MemCard::GetFreeSpace1(int device)
{
    return mDevices[device].mFreeClusters;
}
#endif

//99.29%
INCLUDE_ASM("util/bxps2memcard", GetFreeSpace__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the free space on the card in the current port.
 *
 * Calls cPS2MemCard::GetFreeSpace1 with mDevice, which returns the free-cluster count sceMcGetInfo reported
 * (mDevices[mDevice].mFreeClusters; 1 KB clusters).
 *
 * @return the free space in KB
 */
int cPS2MemCard::GetFreeSpace()
{
    return GetFreeSpace1(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsAvailable__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Returns whether the last libmc result of a port (mLastError of device record mDevices[@p i]) is one that leaves a
 * card usable: 0, -1 to -5, -7 or -10001. Any other code (-6, -8 .. -10, -10002, positive values) gives 0.
 *
 * @param i  the memory-card port (0 or 1)
 * @return true for a usable code
 */
bool cPS2MemCard::IsAvailable(int i)
{
    switch (((&mDevices[0]))[i].mLastError) {
    case -10001:
    case -7:
    case -5:
    case -4:
    case -3:
    case -2:
    case -1:
    case 0:
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsFormatted1__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Returns whether the card in a port is formatted: the format word (mFormat) sceMcGetInfo stored in device record
 * mDevices[@p device] is nonzero. Card vtable slot 56 (cMemCard::IsFormatted1).
 *
 * @param device  the memory-card port (0 or 1)
 * @return true when formatted
 */
bool cPS2MemCard::IsFormatted1(int device)
{
    return mDevices[device].mFormat != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", CardChanged__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Returns whether the card in a port has changed: the card-changed flag (mCardChanged) of device record mDevices[@p
 * device], which cPS2MemCard::Update sets.
 *
 * @param device  the memory-card port (0 or 1)
 * @return true when the flag is set
 */
bool cPS2MemCard::CardChanged(int device)
{
    return mDevices[device].mCardChanged != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetStatus__11cPS2MemCardiPUs);
#ifdef SKIP_ASM
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);

/**
 * Writes a status line for a port into a 16-bit buffer.
 *
 * When the port's format word (mFormat of mDevices[@p idx]) is 0 or its last result (mLastError) is not 0, the line is
 * a single space (str_sp_d, widened by strcpy3). For a result of 0 it is the front-end locale's "kT_MEMFreePS2"
 * string (looked up through slot 4 of SSXApp->FELocale's vtable) formatted by sprintf1 with the free clusters
 * (cPS2MemCard::GetFreeSpace1, at least 0).
 *
 * @param idx  the memory-card port (0 or 1)
 * @param dst  the 16-bit output buffer
 */
void cPS2MemCard::GetStatus(int idx, unsigned short* dst)
{
    if (mDevices[idx].mFormat == 0) {
        strcpy3(dst, " ");
        return;
    }
    switch (mDevices[idx].mLastError) {
    case -2:
        strcpy3(dst, " ");
        break;
    case 0: {
        int freeClusters = MaxOf(GetFreeSpace1(idx), 0);
        cFELocale* obj = SSXApp->FELocale;
        sprintf1(dst, obj->getStringByHash(GetHashValue32("kT_MEMFreePS2")), freeClusters);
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
/**
 * Copies the name of a file slot (mFileSlots[@p fileSlot].mFileName) into @p dst with strcpy.
 *
 * @param fileSlot  the file slot index (0 .. mMaxFiles - 1; not checked)
 * @param dst  the output buffer (64 bytes is enough)
 */
void cPS2MemCard::getFileSlotName(int fileSlot, char* dst)
{
    strcpy(dst, mFileSlots[fileSlot].mFileName);
}
#endif

//99.29%
INCLUDE_ASM("util/bxps2memcard", SetTitleString__11cPS2MemCardPUs);
#ifdef SKIP_ASM
/**
 * Sets the save title (mTitle): converts the 16-bit string @p title to ASCII into it with strcpy2 (no length check
 * against its 0x21 bytes). Card vtable slot 45; the memory-card overlay passes the title it formatted.
 *
 * @param title  the 16-bit title
 */
void cPS2MemCard::SetTitleString(unsigned short* title)
{
    strcpy2(mTitle, title);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetTitleString1__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Does nothing (card vtable slot 46).
 */
void cPS2MemCard::SetTitleString1()
{
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", HasFileName__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Tests whether a file slot has a directory name (holds a save).
 *
 * @param fileSlot  the file slot
 * @return true when mFileSlots[@p fileSlot].mFileName is not an empty string
 */
bool cPS2MemCard::HasFileName(int fileSlot)
{
    return (int)strlen(mFileSlots[fileSlot].mFileName) != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SetBrokenFile__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Marks a file slot as broken (corrupt).
 *
 * Sets mFileSlots[@p fileSlot].mBroken to 1; cPS2MemCard::GetTitleString then shows the slot as corrupt and
 * cPS2MemCard::GetLastSavedFile skips it.
 *
 * @param fileSlot  the file slot
 */
void cPS2MemCard::SetBrokenFile(int fileSlot)
{
    mFileSlots[fileSlot].mBroken = 1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", markIconSysUnreadable__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Marks a file slot as unreadable: sets mIconSysUnreadable of mFileSlots[@p fileSlot] to 1. cPS2MemCard::enterState and
 * cPS2MemCard::Update call it when the slot's icon.sys cannot be opened or read.
 *
 * @param fileSlot  the file slot index
 */
void cPS2MemCard::markIconSysUnreadable(int fileSlot)
{
    mFileSlots[fileSlot].mIconSysUnreadable = 1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsFileSlotBroken__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Returns whether a file slot is flagged: its mBroken (set by cPS2MemCard::SetBrokenFile) or mIconSysUnreadable (set by
 * cPS2MemCard::markIconSysUnreadable) is nonzero. Card vtable slot 65.
 *
 * @param fileSlot  the file slot index (0 .. mMaxFiles - 1; not checked)
 * @return true when either flag is set
 */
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
/**
 * Tests whether a file slot is disabled.
 *
 * Tests mFileSlots[@p fileSlot].mDisabled; cPS2MemCard::GetTitleString shows such a slot as kT_MEMNoFreeSpace.
 *
 * @param fileSlot  the file slot
 * @return true when the flag is set
 */
bool cPS2MemCard::IsFileSlotDisabled(int fileSlot)
{
    return mFileSlots[fileSlot].mDisabled != 0;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", Update__11cPS2MemCard);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// PORT: the unit declares these later with other signatures; bound by asm label.
extern "C" int sceMcSync_i(int a0, int* a1, int* out) __asm__("sceMcSync");
extern "C" bool isResultInErrorRange__11cPS2MemCardUi(cPS2MemCard* self, unsigned int a1);
extern "C" void issueListDir__11cPS2MemCard(cPS2MemCard* self);
extern "C" void issueOpenFile__11cPS2MemCard(cPS2MemCard* self);
extern "C" void issueCloseFile__11cPS2MemCard(cPS2MemCard* self);
extern "C" void issueSeekFile__11cPS2MemCard(cPS2MemCard* self);
extern "C" void issueFlushFile__11cPS2MemCard(cPS2MemCard* self);
extern "C" void issueReadFile__11cPS2MemCard(cPS2MemCard* self);
extern "C" void issueWriteFile__11cPS2MemCard(cPS2MemCard* self);
extern "C" void issueMakeDir__11cPS2MemCard(cPS2MemCard* self);
extern "C" void issueDeletePath__11cPS2MemCard(cPS2MemCard* self);
// PORT: void-returning alias of MEM_fill (memset); the unused result changes register choice in case 6.
extern "C" void MEM_fill_v(void* dst, int c, int n) __asm__("MEM_fill");


/**
 * Advances the memory-card state machine; called every frame.
 *
 * Empties the file slots and directory counts when the current device's format word is 0. If a sceMcGetInfo is pending
 * (mGetInfoPending) it polls sceMcSync (sceMcSync) without waiting, maps the result (ranges of libmc codes to -10, a
 * non- PS2 card to -10002, an unformatted one to -2, -1/-2 set the device's changed flag) and stores type, free
 * clusters, result and format word in the device record (mDevices). Then, for a state that waits on a libmc call, polls
 * sceMcSync the same way and moves to the next state with cPS2MemCard::enterState, or to the error state 1 on a failure; the
 * request states (5, 17, 19, 34...) call their handlers (cPS2MemCard::issueGetDir, cPS2MemCard::issueFormat, cPS2MemCard::startDeleteSave,
 * cPS2MemCard::issueGetFileInfo...). Also finishes the directory scan (copies names, titles and dates into the file slots) and the
 * asynchronous icon file loads. mFileInfoValid is 1 while no call is outstanding.
 */
void cPS2MemCard::Update()
{
    if (mDevices[mDevice].mFormat == 0) {
        unk_050 = 0;
        mNumDirTable = 0;
        MEM_fill(mFileSlots, 0, 720);
    }
    int one = 1;
    mFileInfoValid = one;
    if (mGetInfoPending != 0) {
        int syncCmd;
        cPS2MemCard::mcResult = 0;
        syncCmd = 0;
        if (sceMcSync_i(1, &syncCmd, &cPS2MemCard::mcResult) == 0) {
            return;
        }
        int syncResult = cPS2MemCard::mcResult;
        if (syncResult == -1) {
            goto set;
        }
        if (syncResult == -2) {
        set:
            // mDevices[mGetInfoDevice].mCardChanged; both member spellings change the code here
            *(int*)((char*)this + mGetInfoDevice * 0x14 + 0x18C) = one;
            syncResult = cPS2MemCard::mcResult;
        }
        if ((unsigned)(syncResult + 19) < 9 || (unsigned)(syncResult + 49) < 10 || (unsigned)(syncResult + 59) < 10
            || (unsigned)(syncResult + 79) < 10) {
            cPS2MemCard::mcResult = -10;
        }
        if (this->isResultInErrorRange(cPS2MemCard::mcResult) == 0) {
            if (cPS2MemCard::mcInfoType != 2) {
                cPS2MemCard::mcResult = -10002;
            } else if (cPS2MemCard::mcInfoFormat == 0) {
                cPS2MemCard::mcResult = -2;
            }
        }
        mGetInfoPending = 0;
        mDevices[mGetInfoDevice].mLastError = cPS2MemCard::mcResult;
        mDevices[mGetInfoDevice].mType = cPS2MemCard::mcInfoType;
        mDevices[mGetInfoDevice].mFreeClusters = cPS2MemCard::mcInfoFree;
        mDevices[mGetInfoDevice].mFormat = cPS2MemCard::mcInfoFormat;
    }
    switch (mState) {
    case 2: case 6: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
    case 18: case 22: case 23: case 24: case 28: case 29: case 30: case 35: case 36: case 37:
    case 38: case 39: case 41: case 42: case 43: case 45: case 46: case 47: case 49: case 50:
    case 51: case 54: case 55: case 56: case 57: case 58: case 59: case 61: case 64: case 66:
    case 68: case 70: case 72: case 74: case 76: case 78:
        {
            mFileInfoValid = false;
            cPS2MemCard::mcResult = 0;
            if (sceMcSync_i(1, 0, &cPS2MemCard::mcResult) == 0) {
                return;
            }
            mFileInfoValid = true;
            if (cPS2MemCard::mcResult == -1) {
                mDevices[mDevice].mCardChanged = 1;
            }
            int syncResult = cPS2MemCard::mcResult;
            if (syncResult < 0) {
                int st = mState;
                if (st != 36 && (unsigned)(st - 54) >= 6) {
                    if ((unsigned)(st - 8) < 8 && syncResult != -1 && this->isResultInErrorRange(syncResult) == 0) {
                        SetBrokenFile(mScanFileSlot);
                        this->enterState(0x10);
                        return;
                    }
                } else {
                    if (syncResult == -4) {
                        cPS2MemCard::mcResult = 0;
                    }
                }
                if (cPS2MemCard::mcResult < 0) {
                    if (mState == 35 || mState == 7) {
                        this->clearFileDirEntry();
                    }
                    if (mState == 19) {
                        mCurrentFileSlot = -1;
                    }
                    this->enterState(1);
                    return;
                }
            }
            mDevices[mDevice].mLastError = 0;
        }
        break;
    }
    if (mReadFailed != 0) {
        mReadFailed = 0;
        this->enterState(0x1E);
        return;
    }
    if (mWriteFailed != 0) {
        mWriteFailed = 0;
        this->enterState(0x18);
        return;
    }
    switch (mState) {
    case 0:
    case 1:
    case 78:
        break;
    case 2:
        cPS2MemCard::mcResult = 0;
        if (sceMcSync_i(1, 0, &cPS2MemCard::mcResult) == 0) {
            return;
        }
        if (cPS2MemCard::mcResult == -1) {
            mDevices[mDevice].mCardChanged = 1;
        }
        break;
    case 3:
        this->enterState(4);
        break;
    case 5:
        if (DidErrorOccur() == 0) {
            this->issueGetDir();
            return;
        }
        break;
    case 34:
        if (DidErrorOccur() == 0) {
            this->issueGetFileInfo();
            return;
        }
        break;
    case 6:
        {
            int i;
            unk_050 = mMaxFiles;
            MEM_fill_v(mFileSlots, 0, 720);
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
            cPS2MemCard::mcResult = 0;
            this->enterState(7);
            return;
        }
    case 8:
        mFileDescriptor = cPS2MemCard::mcResult;
        this->enterState(10);
        return;
    case 10:
        ShiftJISToAscii(mFileSlots[mScanFileSlot].mTitle, cPS2MemCard_iconSys.title);
        this->enterState(9);
        return;
    case 9:
        this->enterState(11);
        return;
    case 11:
        if (mFileDirEntry.m_fileSizeByte != mDataSize) {
            SetBrokenFile(mScanFileSlot);
            this->enterState(0x10);
        }
        __builtin_memcpy(&mFileSlots[mScanFileSlot].mModifyTime, &mFileDirEntry.m_modify, 8);
        this->enterState(12);
        return;
    case 12:
    case 13:
    case 14:
        {
            int k;
            if (mState != 13) {
                k = mState == 14 ? 2 : 0;
            } else {
                k = 1;
            }
            if (mFileDirEntry.m_fileSizeByte != cPS2MemCard::saveFileSizeTable[k]) {
                this->markIconSysUnreadable(mScanFileSlot);
                this->enterState(0x10);
                return;
            }
        }
        goto next;
    case 15:
    case 16:
    next:
        while (++mScanFileSlot < mMaxFiles) {
            if (HasFileName(mScanFileSlot) != 0) {
                goto found;
            }
        }
    case 7:
        updateDisabledSlots();
        break;
    case 35:
        if (cPS2MemCard::mcResult != 1) {
            this->clearFileDirEntry();
        }
        cPS2MemCard::mcResult = 0;
        break;
    case 17:
        if (mDevices[mDevice].mFormat != 0) {
            break;
        }
        this->issueFormat();
        return;
    case 19:
        if (DidErrorOccur() != 0) {
            break;
        }
        this->startDeleteSave();
        return;
    case 40:
    case 44:
    case 48:
        if (ASYNCFILE_getstatus(mIconFileHandle) != 1) {
            return;
        }
        mIconFileData = 0;
        mIconFileSize = 0;
        ASYNCFILE_release(mIconFileHandle, (int*)(&mIconFileData), &mIconFileSize);
        this->enterState(mState + 1);
        return;
    case 22:
    case 28:
    case 37:
    case 41:
    case 45:
    case 49:
        mFileDescriptor = cPS2MemCard::mcResult;
        this->enterState(mState + 1);
        return;
    case 20:
        if (DidErrorOccur() != 0) {
            break;
        }
        this->enterState(36);
        return;
    case 27:
        if (DidErrorOccur() != 0) {
            break;
        }
        this->enterState(0x1C);
        return;
    case 55:
    case 56:
        this->enterState(58);
        return;
    case 36:
    case 38:
    case 39:
    case 42:
    case 46:
    case 50:
    case 54:
    case 57:
    case 58:
        this->enterState(mState + 1);
        return;
    case 21:
        if (DidErrorOccur() != 0) {
            break;
        }
        this->enterState(22);
        return;
    case 23:
        this->enterState(52);
        return;
    case 29:
        if (cPS2MemCard::mcResult != mTransferSize) {
            cPS2MemCard::mcResult = -10001;
            this->enterState(1);
            return;
        }
        this->enterState(53);
        return;
    case 25:
        mFileInfoValid = false;
        mFileSlots[mCurrentFileSlot].mIconSysUnreadable = 0;
        mFileSlots[mCurrentFileSlot].mBroken = 0;
        mFileSlots[mCurrentFileSlot].mDisabled = 0;
        strcpy(mFileSlots[mCurrentFileSlot].mFileName, mFileName);
        strcpy(mFileSlots[mCurrentFileSlot].mTitle, mTitle);
        break;
    case 60:
        if (DidErrorOccur() != 0) {
            break;
        }
        this->issueListDir();
        return;
    case 61:
        mNumDirTable = cPS2MemCard::mcResult;
        break;
    case 63:
        if (DidErrorOccur() != 0) {
            break;
        }
        this->issueOpenFile();
        return;
    case 73:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        this->issueCloseFile();
        return;
    case 65:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        this->issueSeekFile();
        return;
    case 71:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        this->issueFlushFile();
        return;
    case 67:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        this->issueReadFile();
        return;
    case 69:
        if (DidErrorOccur() != 0 || mFileDescriptor < 0) {
            break;
        }
        this->issueWriteFile();
        return;
    case 75:
        if (DidErrorOccur() != 0) {
            break;
        }
        this->issueMakeDir();
        return;
    case 77:
        if (DidErrorOccur() != 0) {
            break;
        }
        this->issueDeletePath();
        return;
    case 64:
        {
            int lastResult = cPS2MemCard::mcResult;
            mState = 0;
            mFileDescriptor = lastResult;
        }
        break;
    case 74:
        mState = 0;
        mFileDescriptor = -1;
        break;
    found:
        sprintf(mIconFilePath, "/%s/%s", mFileSlots[mScanFileSlot].mFileName, "icon.sys");
        this->enterState(8);
        return;
    case 52:
    case 53:
        return;
    case 66:
    case 68:
    case 70:
    case 72:
        mState = 0;
        break;
    }
    if (GetLastError(mDevice) == -10 || GetLastError(mDevice) == -1) {
        this->clearDeviceInfo();
    }
    if (GetLastError(mDevice) == -10 || GetLastError(mDevice) == -2) {
        this->clearDirData();
    }
    if (mState != 0) {
        this->enterState(0);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetTitleString__11cPS2MemCardiPUs);
#ifdef SKIP_ASM
static inline unsigned short* qtLoc6128(char* key)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(key));
}

/**
 * Builds the text the save menus show for a file slot.
 *
 * Picks a localized message when the slot cannot be shown: kT_MEMEmpty when slot 53 (cPS2MemCard::IsAvailable1) fails,
 * kT_MEMUnavailable when slot 55 (cPS2MemCard::IsFormatted) fails, kT_MEMFileCorruptPS2 when the slot's mBroken or
 * mIconSysUnreadable flag is set, kT_MEMNoFreeSpace when mDisabled is set, kT_MEMEmpty again when the slot has no name
 * (slot 67, cPS2MemCard::HasFileName). Otherwise widens the save title (mFileSlots[i].unk_4C from byte 6 on) with
 * strcpy3. The text is cut to 32 characters and copied to @p dst.
 *
 * @param fileSlot  the file slot
 * @param dst  the wide-character buffer that receives the text
 */
void cPS2MemCard::GetTitleString(int fileSlot, unsigned short* dst)
{
    unsigned short buf[64];
    if (IsAvailable1() == 0) {
        strcpy1(buf, qtLoc6128("kT_MEMEmpty"));
    } else if (IsFormatted() == 0) {
        strcpy1(buf, qtLoc6128("kT_MEMUnavailable"));
    } else if (mFileSlots[fileSlot].mBroken != 0 || mFileSlots[fileSlot].mIconSysUnreadable != 0) {
        strcpy1(buf, qtLoc6128("kT_MEMFileCorruptPS2"));
    } else if (mFileSlots[fileSlot].mDisabled != 0) {
        strcpy1(buf, qtLoc6128("kT_MEMNoFreeSpace"));
    } else if (HasFileName(fileSlot) == 0) {
        strcpy1(buf, qtLoc6128("kT_MEMEmpty"));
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
/**
 * Marks the empty file slots a new save no longer fits in.
 *
 * Takes the free space from virtual slot 20 (cPS2MemCard::GetFreeSpace) and the space one save needs from slot 22
 * (cPS2MemCard::SpaceRequired with mDataSize). For each of the mMaxFiles slots it clears mDisabled; for a slot without
 * a name (slot 67, cPS2MemCard::HasFileName, returns 0) it subtracts the needed space while enough is left and
 * otherwise sets mDisabled to 1, the flag cPS2MemCard::IsFileSlotDisabled reads. cPS2MemCard::Update calls it in state
 * 7.
 */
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
extern "C" void sceMcSync(int a0, int a1, int* out);

/**
 * Finishes any outstanding card operation and clears the card state.
 *
 * When a sceMcGetInfo is pending (mGetInfoPending) it waits for it (sceMcSync, sceMcSync, blocking) and sets the
 * current device's changed flag on a -1 result. Then clears mGetInfoPending, mDevice (back to port 0), the first four
 * words of device record 0 (mDevices[0]: type, free clusters, result, format word), mFileInfoValid and the directory
 * table (cPS2MemCard::clearDirData). mState is left as it is. Called by the destructor.
 *
 */
void cPS2MemCard::CleanUp()
{
    cPS2MemCard* self = this;
    if (self->mGetInfoPending != 0) {
        cPS2MemCard::mcResult = 0;
        sceMcSync(0, 0, &cPS2MemCard::mcResult);
        if (cPS2MemCard::mcResult == -1) {
            self->mDevices[self->mDevice].mCardChanged = 1;
        }
    }
    self->mGetInfoPending = 0;
    self->mDevice = 0;
    self->mDevices[0].mType = 0;
    self->mDevices[0].mFreeClusters = 0;
    self->mDevices[0].mLastError = 0;
    self->mDevices[0].mFormat = 0;
    self->mFileInfoValid = false;
    self->clearDirData();
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", isResultInErrorRange__11cPS2MemCardUi);
#ifdef SKIP_ASM
/**
 * Returns whether a libmc result lies in -9999 .. -10 (as an unsigned compare of status + 9999 against 9990).
 *
 * cPS2MemCard::Update uses it while polling: results outside this range are taken as they are.
 *
 * @param status  the result code
 * @return true for -9999 .. -10
 */
bool cPS2MemCard::isResultInErrorRange(unsigned int status)
{
    return status + 9999 < 9990;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetDeviceName__11cPS2MemCardiPUsi);
#ifdef SKIP_ASM
// PORT: void view of sprintf1 (defined returning int); this caller treats it as void.
extern "C" void sprintf1_v(unsigned short* dst, const unsigned short* fmt, ...) __asm__("sprintf1");

/**
 * Writes the display name of a memory-card port.
 *
 * Formats the port number (@p device + 1) with "%d" and inserts it into the localized kT_MEMMemDevicePS2 string
 * (SSXApp->FELocale's virtual slot 4). Writes nothing for a port outside 0..1.
 *
 * @param device  the port (0 or 1)
 * @param dst  the wide-character buffer that receives the name
 * @param dstLen  the buffer's length (unused here; the callers pass it)
 */
void cPS2MemCard::GetDeviceName(int device, unsigned short* dst, int dstLen)
{
    unsigned short fmt[8];
    unsigned short num[8];
    strcpy3(fmt, "%d");
    sprintf1_v(num, fmt, device + 1);
    if (device < 2) {
        if (device >= 0) {
            cFELocale* obj = SSXApp->FELocale;
            sprintf1(dst, obj->getStringByHash(GetHashValue32("kT_MEMMemDevicePS2")), num);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", GetFileDate__11cPS2MemCardiPUs);
#ifdef SKIP_ASM
/**
 * Writes a file slot's save date as text; the PS2 version has none and writes a single space.
 *
 * Widens str_sp_d (" ") into @p dst with strcpy3; the slot is ignored.
 *
 * @param fileSlot  the file slot (unused)
 * @param dst  the wide-character buffer that receives the text
 */
void cPS2MemCard::GetFileDate(int fileSlot, unsigned short* dst)
{
    strcpy3(dst, " ");
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/bxps2memcard", GetFileTime__11cPS2MemCardiPUs);
#ifdef SKIP_ASM
/**
 * Writes a file slot's save time as text; the PS2 version has none and writes a single space.
 *
 * Widens str_sp_d (" ") into @p dst with strcpy3; the slot is ignored.
 *
 * @param fileSlot  the file slot (unused)
 * @param dst  the wide-character buffer that receives the text
 */
void cPS2MemCard::GetFileTime(int fileSlot, unsigned short* dst)
{
    strcpy3(dst, " ");
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetLastSavedFile__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the file slot holding the most recent save, or -1.
 *
 * Returns -1 at once when the card is not formatted (IsFormatted). Otherwise it scans the 6 file slots, skipping broken
 * ones, ones whose icon.sys is unreadable, ones without a file name (HasFileName) and disabled ones, and keeps the slot
 * with the latest modify time, compared by year, month, day, then seconds of the day (a tie keeps the earlier slot).
 * Quirk: the candidate's seconds of the day add the current best slot's m_sec instead of its own.
 *
 * @return the slot index (0-5) of the latest save, or -1 when there is none
 */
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
                unsigned int ct = mFileSlots[i].mModifyTime.m_hour * 3600
                                  + mFileSlots[i].mModifyTime.m_min * 60
                                  + mFileSlots[best].mModifyTime.m_sec;
                unsigned short cy = mFileSlots[i].mModifyTime.m_year;
                unsigned char cd = mFileSlots[i].mModifyTime.m_day;
                unsigned int bt = mFileSlots[best].mModifyTime.m_hour * 3600
                                  + mFileSlots[best].mModifyTime.m_min * 60
                                  + mFileSlots[best].mModifyTime.m_sec;
                unsigned short by = mFileSlots[best].mModifyTime.m_year;
                unsigned char bm = mFileSlots[best].mModifyTime.m_month;
                unsigned char bd = mFileSlots[best].mModifyTime.m_day;
                unsigned char cm = mFileSlots[i].mModifyTime.m_month;
                if (cy < by) {
                } else if (by < cy) {
                    best = i;
                } else if (cm < bm) {
                } else if (bm < cm) {
                    best = i;
                } else if (cd < bd) {
                } else if (bd < cd) {
                    best = i;
                } else if (ct < bt) {
                } else if (bt < ct) {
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
/**
 * Sets the source path the save icon files are loaded from.
 *
 * Copies @p name into mSourceIconPath when @p flag is 0 (no length check in this build; the preview asserts it fits);
 * the icon states build their file paths from it.
 *
 * @param name  the icon source path (the preview's pszInfo)
 * @param flag  nonzero leaves the path unchanged
 */
void cPS2MemCard::SetFileSlotInfo(const char* name, int flag)
{
    if (flag == 0) {
        strcpy((char*)&mSourceIconPath, name);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", FileExistsError__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tests whether the last card operation in the current port failed because the file exists.
 *
 * Compares the device record's result word (mDevices[mDevice].mLastError) with kMcResFileExists (-11).
 *
 * @return true when the result is kMcResFileExists
 */
bool cPS2MemCard::FileExistsError()
{
    return mDevices[mDevice].mLastError == tPS2MemCardDevice::kMcResFileExists;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsEncodingCorrect__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Tells whether a port's card uses the right encoding: always true on PS2 (card vtable slot 57; the port is unused).
 *
 * @return true
 */
bool cPS2MemCard::IsEncodingCorrect(int)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsEncodingCorrect1__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tells whether the current port's card uses the right encoding: always true on PS2 (card vtable slot 58).
 *
 * @return true
 */
bool cPS2MemCard::IsEncodingCorrect1()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsRemovable__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Tells whether a port's card can be removed: always true on PS2 (card vtable slot 61, which
 * cPS2MemCard::IsRemovable1 calls; the port is unused).
 *
 * @return true
 */
bool cPS2MemCard::IsRemovable(int)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsRemovable1__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tells whether the card in the current port (mDevice) can be removed: asks the card's virtual IsRemovable (slot 61)
 * about it and passes the result back; cPS2MemCard's own (cPS2MemCard::IsRemovable) always returns true. Card
 * vtable slot 62.
 *
 * @return IsRemovable(mDevice)
 */
bool cPS2MemCard::IsRemovable1()
{
    return IsRemovable(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetBlockSize__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the card's block size.
 *
 * @return always 0x4000
 */
int cPS2MemCard::GetBlockSize()
{
    return 0x4000;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetTotalSpace__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the card's total space; not available on PS2.
 *
 * @return always -1
 */
int cPS2MemCard::GetTotalSpace()
{
    return -0x1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SpaceRequired__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Returns the card space a save of @p byteSize bytes needs: its size rounded up to 1 KB clusters plus 77 clusters for
 * the directory and icon files.
 *
 * @param byteSize  the save data size in bytes
 * @return (byteSize + 1023) / 1024 + 77
 */
int cPS2MemCard::SpaceRequired(int byteSize)
{
    return (byteSize + 0x3ff) / 0x400 + 77;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", SpaceRequired1__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Asks the card's virtual SpaceRequired (slot 22, cPS2MemCard::SpaceRequired) for the space the current data size
 * (mDataSize) needs and passes its result back. Card vtable slot 23.
 *
 * @return SpaceRequired(mDataSize)
 */
int cPS2MemCard::SpaceRequired1()
{
    return SpaceRequired(mDataSize);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsDamaged__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Tells whether a port's card is damaged: always false on PS2 (card vtable slot 50, which cPS2MemCard::IsDamaged1
 * calls; the port is unused).
 *
 * @return false
 */
bool cPS2MemCard::IsDamaged(int)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", IsDamaged1__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tells whether the card in the current port (mDevice) is damaged: asks the card's virtual IsDamaged (slot 50) about
 * it and passes the result back; cPS2MemCard's own (cPS2MemCard::IsDamaged) always returns false. Card vtable
 * slot 51.
 *
 * @return IsDamaged(mDevice)
 */
bool cPS2MemCard::IsDamaged1()
{
    return IsDamaged(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetFreeDirEntries__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the number of free directory entries on the card; not available on PS2.
 *
 * @return always -1
 */
int cPS2MemCard::GetFreeDirEntries()
{
    return -0x1;
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", selectDevice__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Selects a port and checks its card: stores @p device in mDevice and mGetInfoDevice and calls cPS2MemCard::enterState with state
 * 3, which starts a sceMcGetInfo (cPS2MemCard::startGetInfo).
 *
 * The network-config screen (cFEStateNetConfig) and the network-account library's card callbacks (dirtysock/tagsunk)
 * call it.
 *
 * @param device  the memory-card port (0 or 1)
 * @return cPS2MemCard::enterState's return register (it returns nothing)
 */
void* cPS2MemCard::selectDevice(int device)
{
    mDevice = device;
    mGetInfoDevice = device;
    return enterState(3);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startListDir__11cPS2MemCardPCc);
#ifdef SKIP_ASM
/**
 * Starts a full directory listing: clears mNumDirTable, copies @p name into the search pattern (mDirPattern) and calls
 * cPS2MemCard::enterState with state 60; cPS2MemCard::Update then runs cPS2MemCard::issueListDir.
 *
 * @param name  the sceMcGetDir pattern (ASCII; no length check)
 */
void cPS2MemCard::startListDir(const char* name)
{
    mNumDirTable = 0;
    strcpy(mDirPattern, name);
    enterState(0x3C);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueListDir__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the listing of cPS2MemCard::startListDir: clears the directory table (mDirTable, 0x1000 bytes) and calls sceMcGetDir
 * (sceMcGetDir) on mDevice with the pattern mDirPattern, for at most 64 entries.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 61. cPS2MemCard::Update calls it in state 60.
 */
void cPS2MemCard::issueListDir()
{
    char* buf = (char*)&mDirTable[0];
    MEM_fill(buf, 0, 0x1000);
    int mcResult = sceMcGetDir(mDevice, 0, mDirPattern, 0, 0x40, buf);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(61);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", getDirEntryName__11cPS2MemCardiPc);
#ifdef SKIP_ASM
/**
 * Copies the name (m_entryName) of directory table entry @p i (mDirTable[i]) into @p dst with strcpy.
 *
 * @param i  the entry index (0 .. mNumDirTable - 1; not checked)
 * @param dst  the output buffer (32 bytes is enough)
 */
void cPS2MemCard::getDirEntryName(int i, char* dst)
{

    strcpy(dst, (char*)mDirTable[i].m_entryName);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", GetNumFiles__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Counts the file slots that hold a save.
 *
 * Counts the slots below mMaxFiles whose directory name (mFileSlots[i].mFileName) is not empty. Card vtable slot 13.
 *
 * @return the number of named file slots
 */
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
/**
 * Starts opening a file: stores the sceMcOpen mode in mOpenMode, copies @p name into the path (mFilePath) and calls
 * cPS2MemCard::enterState with state 63; cPS2MemCard::Update then runs cPS2MemCard::issueOpenFile and, when the open completes, stores the
 * descriptor in mFileDescriptor.
 *
 * @param name  the file path (ASCII; no length check)
 * @param openMode  the sceMcOpen mode flags
 */
void cPS2MemCard::startOpenFile(const char* name, int openMode)
{
    mOpenMode = openMode;
    strcpy(mFilePath, name);
    enterState(0x3F);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueOpenFile__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the open of cPS2MemCard::startOpenFile: sets mFileDescriptor to -1 and calls sceMcOpen (sceMcOpen) on mDevice with the
 * path mFilePath and the mode mOpenMode.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 64. cPS2MemCard::Update calls it in state 63.
 */
void cPS2MemCard::issueOpenFile()
{
    mFileDescriptor = -1;
    int mcResult = sceMcOpen(mDevice, 0, mFilePath, mOpenMode);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(0x40);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startCloseFile__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Starts closing the open file: calls cPS2MemCard::enterState with state 73; cPS2MemCard::Update then runs cPS2MemCard::issueCloseFile.
 *
 * @return cPS2MemCard::enterState's return register (it returns nothing)
 */
void* cPS2MemCard::startCloseFile()
{
    return this->enterState(73);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueCloseFile__11cPS2MemCard);
#ifdef SKIP_ASM
// PORT: the unit declares cPS2MemCard::enterState as returning void*, but its body returns
// nothing (v0 is leftover); this caller needs the void prototype.
extern "C" void cPS2MemCard_enterState_v(void* self, int state) __asm__("enterState__11cPS2MemCardi");

/**
 * Issues the close of cPS2MemCard::startCloseFile: stores sceMcClose(mFileDescriptor) (sceMcClose) in
 * cPS2MemCard::mcResult and calls cPS2MemCard::enterState with state 74, without checking the result.
 * cPS2MemCard::Update calls it in state 73.
 */
void cPS2MemCard::issueCloseFile()
{
    cPS2MemCard::mcResult = sceMcClose(mFileDescriptor);
    cPS2MemCard_enterState_v(this, 74);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startSeekFile__11cPS2MemCardii);
#ifdef SKIP_ASM
/**
 * Starts a seek in the open file: stores the offset in mSeekOffset and the origin in mSeekOrigin and calls
 * cPS2MemCard::enterState with state 65; cPS2MemCard::Update then runs cPS2MemCard::issueSeekFile.
 *
 * @param seekOffset  the offset in bytes
 * @param seekOrigin  the sceMcSeek origin
 * @return cPS2MemCard::enterState's return register (it returns nothing)
 */
void* cPS2MemCard::startSeekFile(int seekOffset, int seekOrigin)
{
    mSeekOffset = seekOffset;
    mSeekOrigin = seekOrigin;
    return enterState(65);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueSeekFile__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the seek of cPS2MemCard::startSeekFile: calls sceMcSeek (sceMcSeek) on mFileDescriptor with mSeekOffset and
 * mSeekOrigin.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 66. cPS2MemCard::Update calls it in state 65.
 */
void cPS2MemCard::issueSeekFile()
{
    int mcResult = sceMcSeek(mFileDescriptor, mSeekOffset, mSeekOrigin);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(66);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startFlushFile__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Starts flushing the open file: calls cPS2MemCard::enterState with state 71; cPS2MemCard::Update then runs cPS2MemCard::issueFlushFile.
 *
 * @return cPS2MemCard::enterState's return register (it returns nothing)
 */
void* cPS2MemCard::startFlushFile()
{
    return this->enterState(71);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueFlushFile__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the flush of cPS2MemCard::startFlushFile: calls sceMcFlush (sceMcFlush) on mFileDescriptor.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 72. cPS2MemCard::Update calls it in state 71.
 */
void cPS2MemCard::issueFlushFile()
{
    int mcResult = sceMcFlush(mFileDescriptor);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(72);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startReadFile__11cPS2MemCardii);
#ifdef SKIP_ASM
/**
 * Starts a read from the open file: stores the buffer in mBuffer and the size in mDataSize and calls cPS2MemCard::enterState with
 * state 67; cPS2MemCard::Update then runs cPS2MemCard::issueReadFile.
 *
 * @param buffer  the buffer to read into
 * @param ioSize  the number of bytes to read
 * @return cPS2MemCard::enterState's return register (it returns nothing)
 */
void* cPS2MemCard::startReadFile(int buffer, int ioSize)
{
    mBuffer = buffer;
    mDataSize = ioSize;
    return enterState(67);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueReadFile__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the read of cPS2MemCard::startReadFile: calls sceMcRead (sceMcRead) on mFileDescriptor into mBuffer for mDataSize
 * bytes.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 68. cPS2MemCard::Update calls it in state 67.
 */
void cPS2MemCard::issueReadFile()
{
    int mcResult = sceMcRead(mFileDescriptor, mBuffer, mDataSize);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(68);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startWriteFile__11cPS2MemCardii);
#ifdef SKIP_ASM
/**
 * Starts a write to the open file: stores the buffer in mBuffer and the size in mDataSize and calls cPS2MemCard::enterState with
 * state 69; cPS2MemCard::Update then runs cPS2MemCard::issueWriteFile.
 *
 * @param buffer  the data to write
 * @param ioSize  the number of bytes to write
 * @return cPS2MemCard::enterState's return register (it returns nothing)
 */
void* cPS2MemCard::startWriteFile(int buffer, int ioSize)
{
    mBuffer = buffer;
    mDataSize = ioSize;
    return enterState(69);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueWriteFile__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the write of cPS2MemCard::startWriteFile: calls sceMcWrite (sceMcWrite) on mFileDescriptor from mBuffer for
 * mDataSize bytes.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 70. cPS2MemCard::Update calls it in state 69.
 */
void cPS2MemCard::issueWriteFile()
{
    int mcResult = sceMcWrite(mFileDescriptor, mBuffer, mDataSize);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(70);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startMakeDir__11cPS2MemCardPCci);
#ifdef SKIP_ASM
/**
 * Starts creating a directory: stores @p requestValue in mTransferSize, copies @p name into the path (mFilePath) and
 * calls cPS2MemCard::enterState with state 75; cPS2MemCard::Update then runs cPS2MemCard::issueMakeDir (sceMcMkdir). The mkdir does not use
 * mTransferSize.
 *
 * @param name  the directory path (ASCII; no length check)
 * @param requestValue  the value stored in mTransferSize
 */
void cPS2MemCard::startMakeDir(const char* name, int requestValue)
{
    mTransferSize = requestValue;
    strcpy(mFilePath, name);
    enterState(75);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueMakeDir__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the mkdir of cPS2MemCard::startMakeDir: calls sceMcMkdir (sceMcMkdir) on mDevice with the path mFilePath.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 76. cPS2MemCard::Update calls it in state 75.
 */
void cPS2MemCard::issueMakeDir()
{
    int mcResult = sceMcMkdir(mDevice, 0, mFilePath);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(76);
    }
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", startDeletePath__11cPS2MemCardPCc);
#ifdef SKIP_ASM
/**
 * Starts deleting a file or directory: copies @p name into the path (mFilePath) and calls cPS2MemCard::enterState with state 77;
 * cPS2MemCard::Update then runs cPS2MemCard::issueDeletePath (sceMcDelete).
 *
 * @param name  the path (ASCII; no length check)
 */
void cPS2MemCard::startDeletePath(const char* name)
{
    strcpy(mFilePath, name);
    enterState(77);
}
#endif

//100%
INCLUDE_ASM("util/bxps2memcard", issueDeletePath__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Issues the delete of cPS2MemCard::startDeletePath: calls sceMcDelete (sceMcDelete) on mDevice with the path
 * mFilePath.
 *
 * The result goes to cPS2MemCard::mcResult; a negative one moves to the error state 1 (cPS2MemCard::enterState),
 * otherwise to state 78. cPS2MemCard::Update calls it in state 77.
 */
void cPS2MemCard::issueDeletePath()
{
    int mcResult = sceMcDelete(mDevice, 0, mFilePath);
    cPS2MemCard::mcResult = mcResult;
    if (mcResult < 0) {
        enterState(1);
    } else {
        enterState(78);
    }
}
#endif
