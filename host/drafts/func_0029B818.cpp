#include "sound/bankmanager.h"   /* host: cBankManager::mBank, BANK_UnLoad / BANK_AsyncLoad */
// Host (round S0b): a copy of results/func_0029B818.cpp that reads members. The draft viewed cSSXAudio at retail
// offsets: mUsedBank (+0x5838), mSwapBasePath (+0x587C), and the shared cBankManager through the virtual-base pointers
// at cMusicSys (+0x118) and cStreamSys (+0); clang lays out virtual bases its own way, so the host converts to the
// cBankManager virtual base instead. Bank slot 3 is the swap bank.
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int strcmp_0029B818(const char* a, const char* b) __asm__("func_004165A8");

/**
 * Starts loading the swap sound bank @p name into bank slot 3 (cBankManager), unloading the bank there first when it
 * holds a different one. Called when a world sound trigger needs its bank.
 *
 * @param self  the game's cSSXAudio (cAudioInterface_bxAudio)
 * @param name  the bank's name (no path, no extension)
 * @param slot  receives the bank slot (3)
 * @return 1 when the bank is loaded, -1 while it loads (or another one unloads)
 */
extern "C" int func_0029B818(char* self, char* name, int* slot)
{
    cSSXAudio* audio = (cSSXAudio*)self;
    cBankManager& banks = *audio;
    char path[0xD0];
    *slot = 3;
    if (strcmp_0029B818(name, audio->mUsedBank)) {
        switch (banks.mBank[*slot].mBankStatus) {
        case 0:
        case 1:
            strcpy(audio->mUsedBank, "");
            banks.BANK_UnLoad(*slot);
            break;
        case 2:
            return -1;
        }
    }
    switch (banks.mBank[*slot].mBankStatus) {
    case 1:
        return 1;
    case 0:
        strcpy(audio->mUsedBank, name);
        sprintf(path, "%s%s%s%s", "data/", audio->mSwapBasePath, name, ".bnk");
        banks.BANK_AsyncLoad(*slot, path, 0x100);
        break;
    case 2:
        return -1;
    }
    return -1;
}
