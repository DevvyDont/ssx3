#include "common.h"
#include "util/surfprop.h"
#include "util/bxmemcard.h"
#include "util/bxps2memcard.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("util/bxmemcard", func_002C2200);
#ifdef SKIP_ASM
/**
 * Does nothing. Nothing in retail references it.
 */
extern "C" void func_002C2200(void) {

}
#endif
//100%
INCLUDE_ASM("util/bxmemcard", func_002C2208);
#ifdef SKIP_ASM
/**
 * Does nothing. Nothing in retail references it.
 */
extern "C" void func_002C2208(void) {

}
#endif

//100%
INCLUDE_ASM("util/bxmemcard", AsciiToShiftJIS__8cMemCardPsPCc);
#ifdef SKIP_ASM
/**
 * Converts an ASCII string into 16-bit Shift-JIS full-width characters, one convertAsciiCharToShiftJis call per byte, and ends @p
 * dst with a 0.
 *
 * A character convertAsciiCharToShiftJis has no full-width form for becomes 0 and so ends the output early. cPS2MemCard::enterState (state 38)
 * uses it for the save title of the icon.sys it writes.
 *
 * @param dst  the 16-bit output buffer
 * @param src  the ASCII string
 */
void cMemCard::AsciiToShiftJIS(short* dst, const char* src)
{
    while (*src != 0) {
        *dst++ = convertAsciiCharToShiftJis(*src++);
    }
    *dst = 0;
}
#endif

//100%
INCLUDE_ASM("util/bxmemcard", ShiftJISToAscii__8cMemCardPcPCs);
#ifdef SKIP_ASM
/**
 * Converts a 16-bit Shift-JIS string into ASCII, one convertShiftJisCharToAscii call per character, and ends @p dst with a 0.
 *
 * A character with no ASCII form becomes 0 in the output (the loop goes on; the string just reads shorter).
 * cPS2MemCard::Update uses it for the save titles it reads from the cards.
 *
 * @param dst  the ASCII output buffer
 * @param src  the 16-bit Shift-JIS string
 */
void cMemCard::ShiftJISToAscii(char* dst, const short* src)
{
    for (; *src != 0; src++, dst++) {
        *dst = convertShiftJisCharToAscii(*src);
    }
    *dst = 0;
}
#endif

//100%
INCLUDE_ASM("util/bxmemcard", CreateInstance__8cMemCard);
#ifdef SKIP_ASM
/**
 * Creates the memory-card driver: a new cPS2MemCard (0x1500 bytes tagged "cPS2MemCard", memory flags 0x100).
 *
 * @return the new card
 */
cMemCard* cMemCard::CreateInstance()
{
    return new ("cPS2MemCard", 0x100, 0) cPS2MemCard;
}
#endif

//100%
INCLUDE_ASM("util/bxmemcard", DeleteInstance__8cMemCardP8cMemCard);
#ifdef SKIP_ASM
/**
 * Destroys a memory card object.
 *
 * Deletes it through its virtual destructor; a null pointer is ignored.
 *
 * @param pMemCard  the memory card object to delete
 */
void cMemCard::DeleteInstance(cMemCard* pMemCard)
{
    delete pMemCard;
}
#endif
