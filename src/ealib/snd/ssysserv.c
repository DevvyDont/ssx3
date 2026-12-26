#include "common.h"
#include "ealib/shape.h"
#include "ealib/snd.h"

//100%
INCLUDE_ASM("ealib/snd/ssysserv", iSNDserveraddclient);
#ifdef SKIP_ASM
/**
 * Adds a function to the sound server's client list.
 *
 * Appends it to the table at +0x17C of sndgs (count +0x178), whose entries SNDSYS_service calls while the system
 * runs. No bounds check. SNDSTRMI_create registers the stream service this way.
 *
 * @param client  the client function
 */
void iSNDserveraddclient(void (*client)(void)) {
    sndgs.serverclient[sndgs.numserverclients] = client;
    sndgs.numserverclients = sndgs.numserverclients + 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysserv", iSNDserverremoveclient);
#ifdef SKIP_ASM
typedef struct { char pad[0x178]; signed char n; char pad2[0x23]; int arr[1]; } S_6040;

extern S_6040 sndgs_6040 __asm__("sndgs");
/**
 * Removes a function from the sound server's client list (+0x17C of sndgs), closing the gap.
 *
 * Does nothing when it is not listed. Called by SNDSTRM_destroy.
 *
 * @param client  the client function
 */
void iSNDserverremoveclient(int client) {
    int i;

    for (i = 0; i < sndgs_6040.n; i++) {
        if (sndgs_6040.arr[i] == client) {
            sndgs_6040.n--;
            while (i < sndgs_6040.n) {
                sndgs_6040.arr[i] = sndgs_6040.arr[i + 1];
                i++;
            }
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysserv", SNDSYS_service);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// When the flag at 0x174 is set, calls each callback in the list at 0x19C.
/**
 * Runs the sound server's clients: while the system is started (+0x174 of sndgs), calls each function in the
 * client list (+0x17C, count +0x178).
 *
 * SNDREAL_systemtask calls it every frame and SNDPLATFORM_restore once more at shutdown.
 */
void SNDSYS_service(void) {
    int i;
    if (sndgs.installed) {
        for (i = 0; i < sndgs.numserverclients; i++) sndgs.serverclient[i]();
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysserv", SNDI_validrendermode);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Scans the mask table at 0x4E from *idx for an entry whose 0x71C/0xE0 bits
// match the element's flags at 0x18; returns the matching bits (0 if none).
struct G_6158 { char p[0x4C]; unsigned char n; char p1; unsigned short tbl[1]; };

extern struct G_6158 sndgs_6158 __asm__("sndgs");
/**
 * Finds the next render mode, from the list index on, that a sound can be played in.
 *
 * Walks the render-mode list (+0x4C count, +0x4E 16-bit modes of sndgs, built by System_Init). A mode fits when
 * its kind bits (mask 0x71C) overlap the sound's flags at +0x18 of the header (any kind when the sound names none), and
 * likewise its format bits (mask 0xE0); a mode with bit 0x80 only fits a one-channel sound (header byte +0x03). Leaves
 * the index past the mode it returns, or at the end. Called by SNDBANKI_playtimbre and SNDPKTPLAY_start.
 *
 * @param idx  in/out: the list index to start at
 * @param patchHeader  the sound's header (+0x03 channel count, +0x18 flags)
 * @return the fitting mode's matching bits, or 0 when none is left
 */
int SNDI_validrendermode(int *idx, struct SNDIPATCHHEADER *patchHeader) {
    int matchBits = 0;
    while (*idx < sndgs_6158.n) {
        int modeKindBits = sndgs_6158.tbl[*idx] & 0x71C;
        if (patchHeader->rendermode & 0x71C) {
            matchBits = patchHeader->rendermode & modeKindBits;
            if (matchBits != 0) goto ok;
            goto next;
        } else {
            matchBits = modeKindBits;
        }
    ok:
        {
            int modeFormatBits = sndgs_6158.tbl[*idx] & 0xE0;
            if (patchHeader->rendermode & 0xE0) {
                int formatMatch = patchHeader->rendermode & modeFormatBits;
                matchBits |= formatMatch;
                if (formatMatch == 0) { matchBits = 0; goto next; }
            } else {
                matchBits |= modeFormatBits;
            }
        }
        if (patchHeader->numchan != 1 && (matchBits & 0x80)) { matchBits = 0; goto next; }
        if (matchBits) { (*idx)++; break; }
    next:
        (*idx)++;
    }
    return matchBits;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysserv", SNDMEM_gethighwater);
#ifdef SKIP_ASM
/**
 * Returns the sound heap's high-water mark as a percentage: (size - lowest free mark) * 100 / size.
 *
 * Reads the heap state (D_0050AB1C: +0x08 size, +0x10 low mark). Called by SNDMEMI_restore.
 *
 * @return the most of the heap ever used, in percent
 */
int SNDMEM_gethighwater(void) {
    int temp_3;

    temp_3 = sndgs.mm->heapsize;
    return (int) ((temp_3 - (sndgs.mm->lowmark)) * 100) / temp_3;
}
#endif
