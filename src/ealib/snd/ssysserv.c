#include "common.h"
#include "ealib/shape.h"
#include "ealib/snd.h"

// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/ssysserv", iSNDserveraddclient);
#ifdef SKIP_ASM
// Adds a function to the sound server's client list.
void iSNDserveraddclient(void (*client)(void)) {
    sndgs.serverclient[sndgs.numserverclients] = client;
    sndgs.numserverclients = sndgs.numserverclients + 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssysserv", iSNDserverremoveclient);
#ifdef SKIP_ASM
// Removes a function from the sound server's client list, closing the gap.
void iSNDserverremoveclient(void (*client)(void)) {
    int i;

    for (i = 0; i < sndgs.numserverclients; i++) {
        if (sndgs.serverclient[i] == client) {
            sndgs.numserverclients--;
            while (i < sndgs.numserverclients) {
                sndgs.serverclient[i] = sndgs.serverclient[i + 1];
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
// Runs the sound server's clients: while the system is started, calls each function in the client list.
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
// Finds the next render mode, from the list index on, that a sound can be played in.
int SNDI_validrendermode(int *idx, struct SNDIPATCHHEADER *patchHeader) {
    int matchBits = 0;
    while (*idx < sndgs.sso.set.numrendermodes) {
        int modeKindBits = sndgs.sso.set.rendermode[*idx] & 0x71C;
        if (patchHeader->rendermode & 0x71C) {
            matchBits = patchHeader->rendermode & modeKindBits;
            if (matchBits != 0) goto ok;
            goto next;
        } else {
            matchBits = modeKindBits;
        }
    ok:
        {
            int modeFormatBits = sndgs.sso.set.rendermode[*idx] & 0xE0;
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
// Returns the sound heap's high-water mark as a percentage: (size - lowest free mark) * 100 / size.
int SNDMEM_gethighwater(void) {
    int temp_3;

    temp_3 = sndgs.mm->heapsize;
    return (int) ((temp_3 - (sndgs.mm->lowmark)) * 100) / temp_3;
}
#endif
