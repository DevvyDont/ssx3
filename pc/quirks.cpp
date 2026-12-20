// pc/quirks.cpp: retail calls that fed the callee an argument from a register the call left set (round QK1;
// docs/port/QUIRKS.md). Host build only.
//
// The PS2 passes arguments in registers ($a0-$a3, then $t0-$t3), and a variadic callee spills all eight to its
// argument area before va_arg reads them. So retail code could call a function with an argument missing and still
// pass the value its register held at the call: EA's `sprintf2(line, "%s - %s", title)` printed the event's name
// because the compiler had just loaded it into $a3. The decomp reproduces each call as retail wrote it (the PS2
// objects match); on the host the missing argument is whatever the stack holds, and a %s of it crashed Windows.
// Each site calls a hook here with the value the PS2 passed, and the hook makes the call with every argument: the
// host gets exactly what the PS2 got. Always on, classic too (it is the PS2's behaviour, not a PC feature).
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <string.h>

#include "../host/plat/hostlog.h"
#include "be/bedbprofile.h"

extern "C" void sprintf2(unsigned short* dst, const char* fmt, ...);  // src/worldpainter/quadtree.cpp

/**
 * quirk_preevent_title (cOVState_MULTI_PREEVENT::onCreateScreen): the pre-event screen's "title2", "<location> -
 * <event>". Retail's call passes only the location to the "%s - %s" format (str_pct_s_pct_s_k, an 8-bit format: it
 * is widened before USTR_vsprintf); the second %s read $a3, which held the event's name.
 *
 * @param line  the 16-bit title to write
 * @param format  the format, "%s - %s" (8-bit characters, as sprintf2 takes)
 * @param location  the location's name (16-bit)
 * @param event  the event's name (16-bit): 0 when the game mode has none, which prints "(null)" as on the PS2
 * Logs the title ("[quirk] the pre-event title: ...", ASCII; other characters as '?').
 *
 * @return 1: the title is written
 */
extern "C" int PcHook_quirk_preevent_title(unsigned short* line, unsigned short* format, unsigned short* location,
                                           unsigned short* event)
{
    sprintf2(line, (const char*)format, location, event);
    char text[104];
    int n = 0;
    for (; n < (int)sizeof text - 1 && line[n] != 0; n++)
        text[n] = line[n] < 0x80 ? (char)line[n] : '?';
    text[n] = 0;
    HostLog("quirk", "the pre-event title: %s", text);
    return 1;
}

/**
 * quirk_bx_find_one_of (cBXString_findOneOf): strpbrk with the character set the PS2 passed in $a1.
 *
 * @param string  the text
 * @param set  the characters to look for
 * @param result  gets strpbrk's result (the address of the first match, or 0), as the int the site keeps
 * @return 1: *result is set
 */
extern "C" int PcHook_quirk_bx_find_one_of(const char* string, const char* set, int* result)
{
    *result = (int)strpbrk(string, set);
    return 1;
}

/**
 * quirk_bx_find (cBXString::find1): strstr with the substring the PS2 passed in $a1.
 *
 * @param string  the text from the search's start
 * @param subString  the substring to find
 * @param result  gets strstr's result (the match, or 0)
 * @return 1: *result is set
 */
extern "C" int PcHook_quirk_bx_find(const char* string, const char* subString, char** result)
{
    *result = (char*)strstr(string, subString);
    return 1;
}

extern cBECharProfileDB cBELibrary_profileLib[][10];

/**
 * save_collect_recount (cBESaveInterface::loadSaveProfile): sets each collect record's count (cTotalCollected) of the
 * loaded profile's ten characters to the number of its found bits, the count cBEMissionInterface::setBit and setBits
 * store. Their loops over the 64 bits shift by the bit number; the EE uses its low 5 bits, while C leaves bits 32-63
 * undefined, and clang -O2 deleted the loops and the stores: PC builds to 0.9.6 set the bits (a found collectible
 * stays gone) but left every count at 0 (the HUD's and the Mountain map's collectibles). The fix (EE_SLLV,
 * include/eeasm.h) stores the counts again; this brings saves made before it in line. A no-op for a correct save.
 * Always on, classic too: it is the PS2's own count.
 *
 * @param profile  the profile slot just loaded
 */
extern "C" void PcHook_save_collect_recount(int profile)
{
    if (profile < 0 || profile >= 3)
        return;
    int fixed = 0, found = 0;
    for (int c = 0; c < 10; c++) {
        cBECharProfileDB& rec = cBELibrary_profileLib[profile][c];
        for (int loc = 0; loc < 23; loc++) {
            tBEProfileCollectBits& col = rec.mCollectibles[loc];
            int n = __builtin_popcount(col.uiCollectedBits[0]) + __builtin_popcount(col.uiCollectedBits[1]);
            found += n;
            if (col.cTotalCollected != n) {
                col.cTotalCollected = (signed char)n;
                fixed++;
            }
        }
    }
    if (fixed)
        HostLog("quirk", "profile %d: %d collectibles' counts set from their found bits (%d found)", profile, fixed,
                found);
}
