// Host platform layer: the USB keyboard (libusbkb) and typing into the game's on-screen keyboard (round K4;
// textinput.h, notes/port/INPUT.md "Text input"). Never compiled by the PS2 build.
#include "textinput.h"
#include "console.h"
#include "hostlog.h"
#include "input.h"
#include "settings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <SDL3/SDL.h>
#endif

enum {
    kMaxCodes = 62,                 ///< key codes in one read (Sony's USBKB_MAX_KEYCODES)
    kMaxReports = 128,              ///< reads waiting for the game
    kStaleSteps = 3,                ///< logic steps without a report that end the entry
    kHoldSamples = 6,               ///< Esc's Triangle: a press needs about 4 samples held (cInputPad::update)
    kValueTriangle = 8,             ///< the pad value of Triangle (input.h), the menus' Previous
    kModLeftShift = 0x02,           ///< the modifier word's left Shift (kbReader_testModifierKey)
    kModRightShift = 0x20,
    kLedCaps = 0x02,                ///< the LED word's Caps Lock (kbReader_testLockKey)
    kRawFlag = 0x8000,              ///< sceUsbKbCnvRawCode's result for a key with no character (the game keeps 0)
    kUsageEnter = 0x28, kUsageBackspace = 0x2A, kUsageRight = 0x4F, kUsageLeft = 0x50
};

/** USBKBDATA_t: one read (sceUsbKbRead); kbReader keeps its own ready byte after it (seg/kbreader.h). */
typedef struct sUsbKbData {
    unsigned int led;
    unsigned int mkey;
    int len;
    unsigned short keycode[kMaxCodes];
} sUsbKbData;

/** One read waiting for the game: the modifier word and the new key codes. */
typedef struct sReport {
    unsigned int mkey;
    int len;
    unsigned short code[kMaxCodes];
} sReport;

static sPlatTextEntry gEntry;           // the on-screen keyboard's last report
static int gEntryAt = -1;               // PlatInputLinesRead() at that report (-1: none yet)
static int gActive;                     // the entry was active at the last check
static int gClearSent;                  // a Backspace went ahead of the first character (clear-on-first)
static int gSent;                       // keys sent in this entry (logs)
static int gVerbose;                    // SSX3_TEXT_SCRIPT is set: log each key
static sReport gQueue[kMaxReports];
static int gHead, gTail;                // gQueue[gHead .. gTail) wait, modulo kMaxReports
static volatile int gBackHold;          // samples left of Esc's Triangle

// ---- the US 101 layout (sceUsbKbCnvRawCode's arrangement 0): USB HID usage -> character ----------------------------

static const char kUsLower[] = "abcdefghijklmnopqrstuvwxyz1234567890\0\0\0\0 -=[]\\\0;'`,./";
static const char kUsUpper[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()\0\0\0\0 _+{}|\0:\"~<>?";
enum { kUsFirst = 0x04, kUsCount = (int)sizeof kUsLower - 1 };     // usages 0x04 .. 0x38

/** The usage and Shift state that type @p c on a US keyboard. @return the usage, or 0 for none */
static int UsageForChar(int c, int* shift)
{
    int i;
    for (i = 0; i < kUsCount; i++) {
        if (kUsLower[i] && kUsLower[i] == c) {
            *shift = 0;
            return kUsFirst + i;
        }
        if (kUsUpper[i] && kUsUpper[i] == c) {
            *shift = 1;
            return kUsFirst + i;
        }
    }
    return 0;
}

// ---- the entry's state ----------------------------------------------------------------------------------------------

static void Flush(void)
{
    gHead = gTail = 0;
}

/** 1 while the entry is active; notes its start and end. */
static int Active(void)
{
    int steps = PlatInputLinesRead();
    int active = gEntryAt >= 0 && gEntry.up && steps >= 0 && steps - gEntryAt <= kStaleSteps;
    if (active != gActive) {
        gActive = active;
        if (active) {
            gClearSent = 0;
            gSent = 0;
            HostLog("textinput", "on-screen keyboard up: the PC keyboard types into it (at most %d characters)",
                    gEntry.maxChars);
        } else {
            Flush();
            HostLog("textinput", "on-screen keyboard closed: %d key(s) typed", gSent);
        }
    }
    return active;
}

void PlatTextEntryReport(const sPlatTextEntry* entry)
{
    gEntry = *entry;
    gEntryAt = PlatInputLinesRead();
    if (!entry->clearOnFirst)
        gClearSent = 0;             // cleared (by a key): a later clear-on-first is a new one
    Active();
}

int PlatTextEntryActive(void)
{
    return Active();
}

static int Allowed(int c)
{
    return c >= 0 && c < 128 && ((gEntry.allowed[c >> 5] >> (c & 31)) & 1);
}

/** Queues one read of @p count key codes with the modifier word @p mkey. */
static void Push(unsigned int mkey, const unsigned short* codes, int count)
{
    sReport* r;
    if ((gTail + 1) % kMaxReports == gHead) {
        HostLog("textinput", "too many keys waiting: one dropped");
        return;
    }
    r = &gQueue[gTail];
    r->mkey = mkey;
    r->len = count > kMaxCodes ? kMaxCodes : count;
    memcpy(r->code, codes, r->len * sizeof *codes);
    gTail = (gTail + 1) % kMaxReports;
    gSent++;
}

static void PushKey(int usage)
{
    unsigned short code = (unsigned short)usage;
    Push(0, &code, 1);
}

/** @p count presses of @p usage in one read (Home / End). */
static void PushRepeated(int usage, int count)
{
    unsigned short codes[kMaxCodes];
    int i;
    if (count > kMaxCodes)
        count = kMaxCodes;
    for (i = 0; i < count; i++)
        codes[i] = (unsigned short)usage;
    if (count > 0)
        Push(0, codes, count);
}

/** A typed character: the US key that types it, when the box takes it. */
static char gRefused[16];                // round H7: characters the box refused, for PlatTextTakeRefused
static int gRefusedCount;

static void TypeChar(int c)
{
    unsigned short code;
    int shift = 0;
    if ((c | 0x20) >= 'a' && (c | 0x20) <= 'z' && !Allowed(c) && Allowed(c ^ 0x20))
        c ^= 0x20;                  // round H7: a box of capitals only types a small letter as its capital
    if (c < 0x20 || c > 0x7E || !Allowed(c) || !(code = (unsigned short)UsageForChar(c, &shift))) {
        if (gVerbose)
            HostLog("textinput", "character 0x%02X: not in this box's set (dropped)", c);
        if (c > 0x20 && c <= 0x7E && gRefusedCount < (int)sizeof gRefused)
            gRefused[gRefusedCount++] = (char)c;
        return;
    }
    if (gEntry.clearOnFirst && !gClearSent) {
        unsigned short bs = kUsageBackspace;    // the box's first key clears it: let a key do that before the char
        Push(0, &bs, 1);
        gClearSent = 1;
    }
    Push(shift ? kModLeftShift : 0, &code, 1);
    if (gVerbose)
        HostLog("textinput", "typed '%c' (usage 0x%02X%s)", c, code, shift ? " + Shift" : "");
}

/** Decodes UTF-8 @p text and types each character. */
static void TypeText(const char* text)
{
    const unsigned char* s = (const unsigned char*)text;
    while (*s) {
        int c = *s++;
        if (c >= 0x80) {            // a character outside ASCII: the game's font and keys have none
            while ((*s & 0xC0) == 0x80)
                s++;
            c = 0x80;
        }
        TypeChar(c);
    }
}

int PlatTextTakeRefused(char* out, int max)
{
    int n = gRefusedCount < max ? gRefusedCount : max;
    memcpy(out, gRefused, (size_t)(n > 0 ? n : 0));
    gRefusedCount = 0;
    return n;
}

static char gFakeClip[256];             // SSX3_CLIPBOARD (tests): the clipboard, never the system's
static int gFakeClipRead;

/** 1 when a test's SSX3_CLIPBOARD stands in for the system clipboard (its first use reads it). */
static int FakeClipboard(void)
{
    const char* e = getenv("SSX3_CLIPBOARD");
    if (!e)
        return 0;
    if (!gFakeClipRead) {
        gFakeClipRead = 1;
        snprintf(gFakeClip, sizeof gFakeClip, "%s", e);
    }
    return 1;
}

int PlatClipboardSet(const char* text)
{
    if (FakeClipboard()) {
        snprintf(gFakeClip, sizeof gFakeClip, "%s", text ? text : "");
        HostLog("textinput", "the clipboard (SSX3_CLIPBOARD): set, %d characters", (int)strlen(gFakeClip));
        return 1;
    }
#ifdef _WIN32
    return SDL_SetClipboardText(text ? text : "") ? 1 : 0;
#else
    return 0;
#endif
}

int PlatClipboardGet(char* out, int size)
{
    if (size <= 0)
        return 0;
    out[0] = 0;
    if (FakeClipboard()) {
        snprintf(out, (size_t)size, "%s", gFakeClip);
        return (int)strlen(out);
    }
#ifdef _WIN32
    char* t = SDL_GetClipboardText();
    if (t) {
        snprintf(out, (size_t)size, "%s", t);
        SDL_free(t);
    }
#endif
    return (int)strlen(out);
}

int PlatTextPaste(void)
{
    char text[256];
    if (!Active() || PlatClipboardGet(text, sizeof text) <= 0)
        return 0;
    char* nl = strpbrk(text, "\r\n");     // the first line only; spaces around it go
    if (nl)
        *nl = 0;
    char* p = text;
    while (*p == ' ' || *p == '\t')
        p++;
    int n = (int)strlen(p);
    while (n > 0 && (p[n - 1] == ' ' || p[n - 1] == '\t'))
        p[--n] = 0;
    int room = gEntry.maxChars - (gEntry.clearOnFirst ? 0 : gEntry.length);
    if (n > room && room >= 0)
        p[n = room] = 0;            // what the box has room for (the keyboard drops the rest anyway)
    HostLog("textinput", "paste: %d characters from the clipboard", n);
    TypeText(p);
    return n;
}

/** An editing key: Backspace, Enter, Left / Right, Home / End, Delete (round K4's set). */
static void EditKey(int usageOrName)
{
    int last = gEntry.maxChars - 1;
    int end = gEntry.length < last ? gEntry.length : last;  // the box's last cursor place (a full box: its last char)
    switch (usageOrName) {
    case 'H':                       // Home: Left to the start
        PushRepeated(kUsageLeft, gEntry.cursor);
        break;
    case 'E':                       // End: Right to the end
        PushRepeated(kUsageRight, end - gEntry.cursor);
        break;
    case 'D':                       // Delete: Right, then Backspace (not on the last place of a full box)
        if (gEntry.cursor < end) {
            unsigned short codes[2] = {kUsageRight, kUsageBackspace};
            Push(0, codes, 2);
        }
        break;
    default:
        PushKey(usageOrName);
        break;
    }
    if (gVerbose)
        HostLog("textinput", "key %s (cursor %d, length %d)",
                usageOrName == 'H' ? "Home" : usageOrName == 'E' ? "End" : usageOrName == 'D' ? "Delete"
                : usageOrName == kUsageBackspace ? "Backspace" : usageOrName == kUsageEnter ? "Enter"
                : usageOrName == kUsageLeft ? "Left" : "Right", gEntry.cursor, gEntry.length);
}

void PlatTextPadSample(float* values, int count)
{
    if (gBackHold > 0 && count > kValueTriangle) {
        gBackHold--;
        values[kValueTriangle] = 1.0f;
    }
}

// ---- libusbkb (Sony's EE library; the game calls the functions below) -----------------------------------------------

/** The keyboard is plugged in unless classic = 1 (the PS2 without one). */
static int Plugged(void)
{
    return PlatSettingInt("classic", 0) == 0;
}

/** sceUsbKbInit(maxConnect): one keyboard; fails with classic = 1 at boot (no USB keyboard, as before round K4). */
int sceUsbKbInit(int* maxConnect)
{
    if (!Plugged()) {
        *maxConnect = 0;
        return -1;
    }
    *maxConnect = 1;
    gVerbose = getenv("SSX3_TEXT_SCRIPT") && *getenv("SSX3_TEXT_SCRIPT");
    HostLog("textinput", "USB keyboard: the PC keyboard, plugged in (it types only into the on-screen keyboard)");
    return 0;
}

int sceUsbKbEnd(void)
{
    Flush();
    return 0;
}

/** sceUsbKbGetInfo(info): USBKBINFO_t (max_connect, now_connect, status[]); done at once (sceUsbKbSync). */
int sceUsbKbGetInfo(void* info)
{
    int* words = (int*)info;
    unsigned char* status = (unsigned char*)(words + 2);
    int plugged = Plugged();
    words[0] = 1;
    words[1] = plugged;
    memset(status, 0, 8);
    status[0] = (unsigned char)plugged;
    return 0;
}

/**
 * sceUsbKbRead(no, data): the next waiting read while the entry is active, else no keys. The LED word reads 0: the
 * PC's lock keys are the OS's (its text input), and the game takes the word's bit 0 (Num Lock) for its keyboard's
 * Caps (cKeyboardPopup), so a set bit would start that keyboard in capitals.
 */
int sceUsbKbRead(int no, void* out)
{
    sUsbKbData* data = (sUsbKbData*)out;
    data->led = 0;
    data->mkey = 0;
    data->len = 0;
    if (no != 0 || !Active())
        return 0;
    if (gHead != gTail) {
        const sReport* r = &gQueue[gHead];
        data->mkey = r->mkey;
        data->len = r->len;
        memcpy(data->keycode, r->code, r->len * sizeof r->code[0]);
        gHead = (gHead + 1) % kMaxReports;
    }
    return 0;
}

/** sceUsbKbSync(mode, result): every request is done when made. @return 0 (done), *result 0 (no error) */
int sceUsbKbSync(int mode, int* result)
{
    (void)mode;
    if (result)
        *result = 0;
    return 0;
}

/**
 * sceUsbKbCnvRawCode(arrangement, mkey, led, code): the character of a US 101 key (the game passes arrangement 0)
 * with Shift (either) and Caps Lock; a key with no character gives kRawFlag | code (the game keeps 0 for it).
 */
int sceUsbKbCnvRawCode(int arrangement, int mkey, int led, int code)
{
    int i = code - kUsFirst, shift = (mkey & (kModLeftShift | kModRightShift)) != 0;
    (void)arrangement;
    if (i < 0 || i >= kUsCount || !kUsLower[i])
        return kRawFlag | code;
    if (kUsLower[i] >= 'a' && kUsLower[i] <= 'z' && (led & kLedCaps))
        shift = !shift;
    return (unsigned char)(shift ? kUsUpper[i] : kUsLower[i]);
}

int sceUsbKbClearRbuf(int no)
{
    if (no == 0)
        Flush();
    return 0;
}

int sceUsbKbSetLEDStatus(int no, int status)
{
    (void)no, (void)status;
    return 0;
}

int sceUsbKbSetLEDMode(int no, int mode)
{
    (void)no, (void)mode;
    return 0;
}

int sceUsbKbSetRepeat(int no, int delay, int rate)
{
    (void)no, (void)delay, (void)rate;      // the OS repeats keys (its text input and key events)
    return 0;
}

int sceUsbKbSetCodeType(int no, int type)
{
    (void)no, (void)type;                   // raw codes (the game's 0)
    return 0;
}

int sceUsbKbSetArrangement(int no, int arrangement)
{
    (void)no, (void)arrangement;
    return 0;
}

int sceUsbKbSetReadMode(int no, int mode)
{
    (void)no, (void)mode;                   // character input: each read has the keys newly pressed
    return 0;
}

// ---- SDL (Windows) ------------------------------------------------------------------------------------------------

#ifdef _WIN32

static int gGraveDown;                  // the console's key is held: what it types is the console's

int PlatTextSdlEvent(const void* sdlEvent)
{
    const SDL_Event* e = (const SDL_Event*)sdlEvent;
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (e->key.scancode == SDL_SCANCODE_GRAVE) {
            gGraveDown = e->type == SDL_EVENT_KEY_DOWN;
            return 0;
        }
        if (e->type != SDL_EVENT_KEY_DOWN || PlatConsoleIsOpen() || !Active())
            return 0;
        switch (e->key.scancode) {
        case SDL_SCANCODE_BACKSPACE:
            EditKey(kUsageBackspace);
            break;
        case SDL_SCANCODE_LEFT:
            EditKey(kUsageLeft);
            break;
        case SDL_SCANCODE_RIGHT:
            EditKey(kUsageRight);
            break;
        case SDL_SCANCODE_DELETE:
            EditKey('D');
            break;
        case SDL_SCANCODE_V:        // round H7: Ctrl+V pastes the clipboard's first line (the box's characters)
        case SDL_SCANCODE_INSERT:   // and Shift+Insert
            if (!e->key.repeat && ((e->key.scancode == SDL_SCANCODE_V && (e->key.mod & SDL_KMOD_CTRL))
                                   || (e->key.scancode == SDL_SCANCODE_INSERT && (e->key.mod & SDL_KMOD_SHIFT))))
                PlatTextPaste();
            break;
        case SDL_SCANCODE_HOME:
            if (!e->key.repeat)
                EditKey('H');
            break;
        case SDL_SCANCODE_END:
            if (!e->key.repeat)
                EditKey('E');
            break;
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_KP_ENTER:
            if (!e->key.repeat && !(e->key.mod & SDL_KMOD_ALT))
                EditKey(kUsageEnter);
            break;
        case SDL_SCANCODE_ESCAPE:
            if (!e->key.repeat) {
                gBackHold = kHoldSamples;       // the game's Previous: cancel, as Triangle does
                if (gVerbose)
                    HostLog("textinput", "key Esc: Previous (Triangle)");
            }
            break;
        default:
            break;
        }
        return 0;                   // plat/input still tracks the key (its pad binding is held back meanwhile)
    case SDL_EVENT_TEXT_INPUT:
        if (PlatConsoleIsOpen() || !Active())
            return 0;
        if (gGraveDown && PlatSettingInt("console", 1))
            return 1;               // the console's key types nothing (its toggle)
        if (e->text.text)
            TypeText(e->text.text);
        return 1;
    case SDL_EVENT_TEXT_EDITING:
        return !PlatConsoleIsOpen() && Active();
    default:
        return 0;
    }
}

// SSX3_TEXT_SCRIPT (a test hook): "FRAME:TOKEN,TOKEN..;FRAME:..".
enum { kScriptMax = 64, kScriptText = 256 };
typedef struct {
    int frame;
    int done;
    char text[kScriptText];
} sScriptEntry;
static sScriptEntry gScript[kScriptMax];
static int gScriptCount = -1;

static void ParseScript(void)
{
    const char* s = getenv("SSX3_TEXT_SCRIPT");
    gScriptCount = 0;
    while (s && *s && gScriptCount < kScriptMax) {
        const char* end = strchr(s, ';');
        int len = end ? (int)(end - s) : (int)strlen(s);
        char item[kScriptText + 16];
        char* colon;
        snprintf(item, sizeof item, "%.*s", len, s);
        colon = strchr(item, ':');
        if (colon && colon != item) {
            *colon = 0;
            gScript[gScriptCount].frame = atoi(item);
            snprintf(gScript[gScriptCount].text, kScriptText, "%s", colon + 1);
            gScriptCount++;
        } else if (len) {
            HostLog("textinput", "SSX3_TEXT_SCRIPT: '%s' is not FRAME:TOKENS (ignored)", item);
        }
        if (!end)
            break;
        s = end + 1;
    }
    if (gScriptCount)
        HostLog("textinput", "SSX3_TEXT_SCRIPT: %d entries", gScriptCount);
}

/**
 * Pushes one script token's events: t=TEXT, down=KEY, up=KEY or KEY (a press and a release); round H7: KEY may be
 * ctrl+KEY or shift+KEY (that modifier held for it).
 */
static void PushToken(const char* token, SDL_Window* window)
{
    static char texts[32][kScriptText];     // text events point at these (they outlive the pump)
    static int next;
    SDL_Event ev;
    SDL_Scancode sc;
    int down = 1, up = 1;
    memset(&ev, 0, sizeof ev);
    if (!strncmp(token, "t=", 2)) {
        char* t = texts[next++ % 32];
        snprintf(t, kScriptText, "%s", token + 2);
        ev.type = SDL_EVENT_TEXT_INPUT;
        ev.text.windowID = window ? SDL_GetWindowID(window) : 0;
        ev.text.text = t;
        SDL_PushEvent(&ev);
        return;
    }
    if (!strncmp(token, "down=", 5))
        token += 5, up = 0;
    else if (!strncmp(token, "up=", 3))
        token += 3, down = 0;
    if (!SDL_strncasecmp(token, "ctrl+", 5))        // round H7: a modifier held with the key (ctrl+V, shift+Insert)
        token += 5, ev.key.mod = SDL_KMOD_LCTRL;
    else if (!SDL_strncasecmp(token, "shift+", 6))
        token += 6, ev.key.mod = SDL_KMOD_LSHIFT;
    sc = !SDL_strcasecmp(token, "grave") ? SDL_SCANCODE_GRAVE : SDL_GetScancodeFromName(token);
    if (sc == SDL_SCANCODE_UNKNOWN) {
        HostLog("textinput", "SSX3_TEXT_SCRIPT: unknown key '%s'", token);
        return;
    }
    ev.key.windowID = window ? SDL_GetWindowID(window) : 0;
    ev.key.scancode = sc;
    ev.key.key = SDL_GetKeyFromScancode(sc, SDL_KMOD_NONE, false);
    if (down) {
        ev.type = SDL_EVENT_KEY_DOWN;
        ev.key.down = true;
        SDL_PushEvent(&ev);
    }
    if (up) {
        ev.type = SDL_EVENT_KEY_UP;
        ev.key.down = false;
        SDL_PushEvent(&ev);
    }
}

void PlatTextPump(void* sdlWindow)
{
    static int started;             // this module turned SDL's text input on
    SDL_Window* window = (SDL_Window*)sdlWindow;
    int frame = PlatInputFrame(), i, active;
    if (gScriptCount < 0)
        ParseScript();
    for (i = 0; i < gScriptCount; i++) {
        char* tok;
        if (gScript[i].done || frame < gScript[i].frame)
            continue;
        gScript[i].done = 1;
        HostLog("textinput", "SSX3_TEXT_SCRIPT at pad frame %d", frame);
        for (tok = strtok(gScript[i].text, ","); tok; tok = strtok(0, ","))
            PushToken(tok, window);
    }
    active = Active();
    if (!window)
        return;
    if (active && !SDL_TextInputActive(window)) {
        SDL_StartTextInput(window);         // again after the console's close turned it off
        started = 1;
    } else if (!active && started) {
        started = 0;
        if (!PlatConsoleIsOpen())
            SDL_StopTextInput(window);      // an open console keeps it (and turns it off when it closes)
    }
}

#else /* !_WIN32: no window; the keyboard reports no keys */

int PlatTextSdlEvent(const void* sdlEvent)
{
    (void)sdlEvent;
    return 0;
}

void PlatTextPump(void* sdlWindow)
{
    (void)sdlWindow;
    (void)EditKey;
    (void)TypeText;
    Active();
}

#endif /* _WIN32 */
