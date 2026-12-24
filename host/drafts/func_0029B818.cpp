// Host: the code of a function that is still asm in src/sound/ssxSFX.cpp (the arguments of its sprintf are set up in
// another order there).
#include "common.h"
#include "libc.h"
#include "sound/ssxaudio.h"

// Gets a world trigger's own sound bank into the swap slot, over the one that is there. 1: it can play; -1: not yet.
int cSSXAudio::SwapBankStart(char* name, int& bank)
{
    char path[200];
    bank = kBANK_Swap;
    if (strcmp(name, mUsedBank) != 0) {
        switch (BANK_Status(bank)) {
        case EMPTY:
        case USED:
            strcpy(mUsedBank, "");
            BANK_UnLoad(bank);
            break;
        case LOADING:
            return -1;
        }
    }
    switch (BANK_Status(bank)) {
    case USED:
        return 1;
    case EMPTY:
        strcpy(mUsedBank, name);
        sprintf(path, "%s%s%s%s", "data/", mSwapBasePath, name, ".bnk");
        BANK_AsyncLoad(bank, path, 0x100);
        break;
    case LOADING:
        return -1;
    }
    return -1;
}
