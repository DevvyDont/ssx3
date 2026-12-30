// pc/text.cpp: the PC's wording (round T1, docs/port/TEXT.md). Host build only; never compiled by the PS2 build.
//
// The PS2 game's text names the PS2's hardware: the memory card and its slots, "do not reset or switch off the
// console", the START button. Every text the game shows is looked up by cFELocale::getStringByHash; its hook
// locale_text returns this file's text for the strings listed here, when the setting pc_text is 1 (the default) and
// classic is off. Any other string, and every string under classic = 1 or pc_text = 0, is the game's own.
//
// Languages: the tables are per language (kOPTLANG_*). The NTSC-U disc has English only, so only English has a table.
// A translation is one more table of {id, text} in UTF-8 (the same ids; an id it leaves out keeps the game's text),
// added to kLanguages for its kOPTLANG_ value: French 1, German 2, Spanish 3 (a PAL disc's languages).
#define HOST 1
#include "pc_hook.h"

#include "classic.h"
#include "../host/gfx/prompts.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"

#include <stdlib.h>
#include <string.h>

int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");

namespace {

/** A text: the game's string id (GetHashValue32 of it), or its hash where no id is known; and the PC's text. */
struct sText {
    const char* id;                 ///< the id, or 0 (then @p hash)
    unsigned int hash;              ///< the id's hash when @p id is 0
    const char* text;               ///< the PC's text, UTF-8; `\` breaks a line, as in the game's files
};

/** The title's prompt ("tReal" in the title screen's layout): Press START button on the PS2. */
const unsigned int kTitlePrompt = 0x05678C5E;

/**
 * English. The PC texts drop the PS2's slot number (`%s`) and keep no specifier, so the game's sprintf arguments go
 * unused. Where each one shows: docs/port/TEXT.md.
 */
const sText kEnglish[] = {
    // the boot check and every save and load
    {"kT_MEMFECheckingCardPS2", 0, "Checking for save data."},
    {"kT_MEMOVSaveSavingPS2NGC", 0, "Saving game data. Do not close the game."},
    {"kT_MEMOVLoadingPS2NGC", 0, "Loading save game data."},
    {"kT_MEMDeletingPS2", 0, "Deleting game data. Do not close the game."},
    {"kT_MEMMemDevicePS2", 0, "Save data"},
    {0, 0x04B4FB09, "Load a saved replay."},                       // Save/Load's help line for Load replay
    // corrupt data and errors
    {"kT_MEMOVGameCorruptPS2", 0, "Load failed. Save game data appears to be corrupt."},
    {"kT_MEMCorruptSavePS2", 0, "Save game data appears to be corrupt. Do you want to overwrite the corrupt file?"},
    {"kT_MEMOVSaveFailed", 0, "Save failed. An error occurred while saving game data."},
    {"kT_MEMOVLoadFailedPS2NGC", 0, "Load failed. An error occurred while loading save game data."},
    {"kT_MEMOVDeleteFailedError", 0, "Delete failed. An error occurred while deleting game data."},
    {"kT_MEMOVNotDetectedPS2", 0, "Save data is not available."},
    {"kT_MEMNoCardsPS2", 0, "Save data is not available."},
    // the title (the keyboard's form: kTitleKeyboard)
    {0, kTitlePrompt, "Press any button"},
    // round N3E: an online race's recovery (pc/net/notice.cpp; the PC's own texts, no game string behind them)
    {"kT_PCNetReconnecting", 0, "RECONNECTING..."},
    {"kT_PCNetReconnected", 0, "RECONNECTED"},
    {"kT_PCNetYourConnection", 0, "YOUR CONNECTION"},
    // round PM (fork issue #45): the help line of the private lobby host's End Match row (pc/net/pause.cpp: option
    // 13, the 2003 network game's quit, which no other PC menu shows)
    {"kT_CMNQuitToOnline", 0, "End the match for every rider."},
    // round N3G: an online race's load barrier (pc/net/prerace.cpp)
    {"kT_PCNetWaiting", 0, "WAITING FOR PLAYERS"},
};
const char kTitleKeyboard[] = "Press any key";

/** A language's table. */
struct sLanguage {
    int lang;                       ///< kOPTLANG_*
    const sText* texts;
    int count;
};

const sLanguage kLanguages[] = {
    {0 /* kOPTLANG_English */, kEnglish, (int)(sizeof kEnglish / sizeof kEnglish[0])},
};

/** A built entry: the key and the game's UTF-16 form of the text. */
struct sEntry {
    unsigned int key;
    unsigned short* text;
};

enum { kMaxEntries = 64, kPoolChars = 4096 };

struct sTable {
    int lang;
    int count;
    unsigned int min, max;          ///< the keys' range: most lookups end at this test
    sEntry entries[kMaxEntries];    ///< sorted by key: a binary search
};

sTable sTables[sizeof kLanguages / sizeof kLanguages[0]];
unsigned short* sTitleKeyboard;     ///< kTitleKeyboard, UTF-16
unsigned short sPool[kPoolChars];
int sPoolUsed;
int sBuilt;
int sOn = -1;                       ///< pc_text (classic: 0), read again when the settings change
unsigned int sGen;

/** Copies UTF-8 @p s into the pool as a NUL-terminated UTF-16 string (the game's form; BMP only). */
unsigned short* Utf16(const char* s)
{
    const unsigned char* p = (const unsigned char*)s;
    size_t need = strlen(s) + 1;
    if (sPoolUsed + (int)need > kPoolChars)
        return 0;
    unsigned short* out = sPool + sPoolUsed;
    int n = 0;
    while (*p) {
        unsigned int c = *p++;
        if (c >= 0xE0 && p[0] && p[1]) {
            c = ((c & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F);
            p += 2;
        } else if (c >= 0xC0 && p[0]) {
            c = ((c & 0x1F) << 6) | (p[0] & 0x3F);
            p += 1;
        }
        out[n++] = (unsigned short)c;
    }
    out[n++] = 0;
    sPoolUsed += n;
    return out;
}

/** Builds the tables once: the keys (GetHashValue32 of the ids), the UTF-16 texts, sorted by key. */
void Build()
{
    sBuilt = 1;
    sTitleKeyboard = Utf16(kTitleKeyboard);
    for (int l = 0; l < (int)(sizeof kLanguages / sizeof kLanguages[0]); l++) {
        sTable& t = sTables[l];
        t.lang = kLanguages[l].lang;
        t.min = 0xFFFFFFFFu;
        t.max = 0;
        for (int i = 0; i < kLanguages[l].count && t.count < kMaxEntries; i++) {
            const sText& src = kLanguages[l].texts[i];
            sEntry e;
            e.key = src.id ? (unsigned int)GetHashValue32(src.id) : src.hash;
            e.text = Utf16(src.text);
            if (!e.text) {
                HostLog("text", "pool full: %s left as the game's", src.id ? src.id : "(hash)");
                continue;
            }
            int j = t.count++;
            while (j > 0 && t.entries[j - 1].key > e.key) {
                t.entries[j] = t.entries[j - 1];
                j--;
            }
            t.entries[j] = e;
            if (e.key < t.min)
                t.min = e.key;
            if (e.key > t.max)
                t.max = e.key;
        }
    }
}

/** 1 when the PC wording is on: pc_text (classic gives 0), read again when the settings change. */
int On()
{
    if (sOn < 0 || sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        int on = atoi(PcSettingOr("pc_text", "0")) != 0;
        if (on != sOn)
            HostLog("text", "PC wording %s (pc_text)", on ? "on" : "off");
        sOn = on;
    }
    return sOn;
}

} // namespace

/**
 * The hook in cFELocale::getStringByHash (include/pc_hook.h): the PC's text for @p key in language @p lang.
 *
 * @param lang  the locale's language (kOPTLANG_*)
 * @param key   the string's hash (GetHashValue32 of its id)
 * @param text  receives the text when there is one
 * @return 1 with *text set, or 0: the game's own string
 */
extern "C" int PcHook_locale_text(int lang, unsigned int key, unsigned short** text)
{
    if (!On())
        return 0;
    if (!sBuilt)
        Build();
    for (int l = 0; l < (int)(sizeof sTables / sizeof sTables[0]); l++) {
        const sTable& t = sTables[l];
        if (t.lang != lang || key < t.min || key > t.max)
            continue;
        int lo = 0, hi = t.count - 1;
        while (lo <= hi) {
            int mid = (lo + hi) >> 1;
            if (t.entries[mid].key == key) {
                int device;
                if (key == kTitlePrompt && sTitleKeyboard && PcPromptFamily(-1, &device) == kGfxPromptKeyboard)
                    *text = sTitleKeyboard;
                else
                    *text = t.entries[mid].text;
                return 1;
            }
            if (t.entries[mid].key < key)
                lo = mid + 1;
            else
                hi = mid - 1;
        }
    }
    return 0;
}
