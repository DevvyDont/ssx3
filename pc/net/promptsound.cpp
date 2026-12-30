// pc/net/promptsound.cpp: the prompts' sounds that a ride does not have loaded (round DUOUI). Two small banks from the
// player's own disc, read at a co-op segment's load and attached to slots the game leaves empty on the mountain:
//   slot 11 (no name)   the Transport request: the M-Comm's sounds from the game's Transport cutscene (script category
//                       11, wctransportstart: the master table's script 166, transport\hub_trans_arr), whose bank the
//                       script engine attaches only for the cutscene
//   slot 6 (kBANK_Aux)  the menus' main bank, SSX3Menu.bnk (data/config/banks.inf [FE] MAIN). On the mountain slot 0
//                       holds zbxsfx.bnk instead, which has no patch 4, 16 or 17: cSSXAudio::MenuSound's back,
//                       challenge and mail play nothing there
// A missing bank costs its sounds only (PcPromptSound returns -1: pc/net/teamui.cpp plays another). Host build only;
// presentation only.
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "sound/bankmanager.h"
#include "sound/ssxaudio.h"
#pragma clang diagnostic pop

#include "../../host/plat/audioout.h"
#include "../../host/plat/hostlog.h"
#include "promptsound.h"

extern "C" void* malloc(size_t size);                    // not <stdlib.h>: its types clash with common.h's
extern "C" int PcNetIsServer(void);
extern "C" int PcSndSeamPresentation(int on);           // pc/net/sndseam.cpp
extern "C" cSSXAudio* cAudioInterface_bxAudio(void) __asm__("bxAudio__15cAudioInterface");

namespace {

enum {
    kDir = 0x2000, kInner = 0x100,  ///< an archive's directory (7,412 bytes at most), a script's own (88)
    kMaxBank = 0x60000
};

struct Bank {
    const char *archive, *script, *name, *what;     ///< its file; the archive in it (0: none), the bank's name in that
    int slot;
    unsigned char *orig, *work;                     ///< as on the disc; the game's (attaching changes it)
    unsigned int size;                              ///< 0: not read, or not there
};
Bank sBank[kPcPromptBanks] = {
    {"DATA/SCRIPTS/SCDAT.BIG", "00000166.big", "snd00000166.bnk", "the M-Comm's (the Transport cutscene's bank)", 11, 0, 0, 0},
    {"DATA/AUDIO/AUDIO.BIG", 0, "\\SSX3Menu.bnk", "the menus' (SSX3Menu.bnk)", 6, 0, 0, 0}};

unsigned int Be32(const unsigned char* p)
{
    return (unsigned int)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

/** The place and size of the entry whose name ends in @p want in the BIGF archive at @p at of
 *  the disc's file @p archive (@p got bytes of its directory read). */
int Entry(const char* archive, unsigned int at, unsigned int got, const char* want, unsigned int* off, unsigned int* size)
{
    static unsigned char dir[kDir];
    if (!PlatDiscRead(archive, at, dir, got) || memcmp(dir, "BIGF", 4) != 0)
        return 0;
    const unsigned int n = Be32(dir + 8), len = (unsigned int)strlen(want);
    unsigned int p = 16;
    for (unsigned int i = 0; i < n && p + 9 < got; i++) {
        const char* name = (const char*)dir + p + 8;
        const unsigned char* z = (const unsigned char*)memchr(name, 0, got - p - 8);
        if (!z)
            return 0;
        const unsigned int l = (unsigned int)(z - (const unsigned char*)name);
        if (l >= len && !strcmp(name + l - len, want)) {
            *off = at + Be32(dir + p);
            *size = Be32(dir + p + 4);
            return 1;
        }
        p += 8 + l + 1;
    }
    return 0;
}

/** Reads @p b from the player's disc. @return 1 when it is there */
int Read(Bank& b)
{
    unsigned int at = 0, off, size;
    if (b.script && !Entry(b.archive, 0, kDir, b.script, &at, &size))
        return 0;
    if (!Entry(b.archive, at, b.script ? kInner : kDir, b.name, &off, &size) || size < 32 || size > kMaxBank)
        return 0;
    b.orig = (unsigned char*)malloc(size);
    b.work = (unsigned char*)malloc(size);
    if (!b.orig || !b.work || !PlatDiscRead(b.archive, off, b.orig, size) || memcmp(b.orig, "BNKl", 4) != 0)
        return 0;
    b.size = size;
    return 1;
}

/** @p b's place in the game's bank table while it is ours, else 0. */
cBankInstance* Ours(cSSXAudio* audio, const Bank& b)
{
    if (!audio || !b.size)
        return 0;
    cBankManager& bm = *audio;
    cBankInstance& i = bm.mBank[b.slot];
    return i.mBankStatus == USED && i.mpMainMemData == (char*)b.work && i.mBankHandle >= 0 ? &i : 0;
}

} // namespace

extern "C" void PcPromptSoundsLoad(void)
{
    static int tried;
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (PcNetIsServer() || !audio)
        return;
    cBankManager& bm = *audio;
    for (int k = 0; k < kPcPromptBanks; k++) {
        Bank& b = sBank[k];
        if (!tried && !Read(b))
            HostLog("card", "sounds: %s not read from the disc", b.what);
        if (!b.size || Ours(audio, b))
            continue;
        if (bm.mBank[b.slot].mBankStatus != EMPTY) {
            HostLog("card", "sounds: bank slot %d is taken", b.slot);
            continue;
        }
        memcpy(b.work, b.orig, b.size);
        bm.BANK_Attach(b.slot, b.work, (int)b.size);
        HostLog("card", "sounds: %s from the disc: %u bytes in bank slot %d%s", b.what, b.size, b.slot,
                Ours(audio, b) ? "" : ", NOT ATTACHED");
    }
    tried = 1;
}

extern "C" void PcPromptSoundsPurge(void)
{
    cSSXAudio* audio = cAudioInterface_bxAudio();
    for (int k = 0; k < kPcPromptBanks; k++) {
        if (!Ours(audio, sBank[k]))
            continue;
        const int was = PcSndSeamPresentation(1);
        cBankManager& bm = *audio;
        bm.BANK_UnAttach(sBank[k].slot);
        PcSndSeamPresentation(was);
        HostLog("card", "sounds: bank slot %d detached before the game's audio purge", sBank[k].slot);
    }
}

extern "C" int PcPromptSound(int bank, int patch)
{
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!audio)
        return -1;
    if (bank == kPcPromptMain)
        return audio->SFX_Play2D(kBANK_Main, patch);
    return Ours(audio, sBank[bank]) ? audio->SFX_Play2D(sBank[bank].slot, patch) : -1;
}
