// Host platform layer: plat/input, the players' controller state (see input.h; docs/port/INPUT.md). Never compiled
// by the PS2 build.
//
// Two sides meet here. The game samples on the EE thread that runs the vblank tick (PlatInputSample); on Windows the
// window thread polls SDL once per frame (PlatInputSdlEvent / PlatInputSdlUpdate) and publishes each player's live
// state under a spinlock. The script needs neither SDL nor a window: it is evaluated at sampling time from the pad
// frame alone.
#include "input.h"
#include "anyinput.h"

#include "eekernel.h"
#include "hostlog.h"
#include "perf.h"
#include "savefs.h"
#include "settings.h"
#include "textinput.h"

#include "../../pc/controls/devices.h"     // round C5: the controllers' model (no SDL; any host)

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- state and values ----------------------------------------------------------------------------------------------

/** The PS2 button word (data[2] | data[3] << 8 of a libpad read, active high): bit layout of masks and scripts. */
enum {
    kBtnSelect = 0x0001, kBtnL3 = 0x0002, kBtnR3 = 0x0004, kBtnStart = 0x0008,
    kBtnUp = 0x0010, kBtnRight = 0x0020, kBtnDown = 0x0040, kBtnLeft = 0x0080,
    kBtnL2 = 0x0100, kBtnR2 = 0x0200, kBtnL1 = 0x0400, kBtnR1 = 0x0800,
    kBtnTriangle = 0x1000, kBtnCircle = 0x2000, kBtnCross = 0x4000, kBtnSquare = 0x8000
};

/** The analog inputs of a state: the sticks (-1..1, y < 0 up) and the trigger pressures (0..1). */
enum { kAxisLX, kAxisLY, kAxisRX, kAxisRY, kAxisL2, kAxisR2, kAxes };

/** One player's inputs from one source (or merged). */
typedef struct {
    unsigned buttons;               ///< PS2 button word
    float axis[kAxes];              ///< kAxisLX .. kAxisR2
    float press[16];                ///< round C2: values 0..15 at a level below 1 (a stick direction bound there)
} sPadState;

/** The values 0 .. 15 in sampleButtons' order (input.h): the button bit behind each. */
static const unsigned kValueButton[16] = {
    kBtnSelect, kBtnStart, kBtnL3, kBtnR3, kBtnRight, kBtnLeft, kBtnUp, kBtnDown,
    kBtnTriangle, kBtnCircle, kBtnCross, kBtnSquare, kBtnL1, kBtnR1, kBtnL2, kBtnR2
};

/** The button names of scripts and logs, by bit (0x0001 first). */
static const char* const kButtonName[16] = {
    "select", "l3", "r3", "start", "up", "right", "down", "left",
    "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square"
};

static const char* const kAxisName[kAxes] = {"lx", "ly", "rx", "ry", "l2", "r2"};

static float Clamp01(float v)
{
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

/** Merges @p src into @p dst: buttons OR-ed, each axis the larger in magnitude, each press level the larger. */
static void MergeState(sPadState* dst, const sPadState* src)
{
    int i;
    dst->buttons |= src->buttons;
    for (i = 0; i < kAxes; i++)
        if (fabsf(src->axis[i]) > fabsf(dst->axis[i]))
            dst->axis[i] = src->axis[i];
    for (i = 0; i < 16; i++)
        if (src->press[i] > dst->press[i])
            dst->press[i] = src->press[i];
}

/** A state as the 24 values of cPS2PadDevice::sampleButtons (input.h). */
static void StateToValues(const sPadState* s, float* out)
{
    int i;
    for (i = 0; i < 16; i++) {
        out[i] = (s->buttons & kValueButton[i]) ? 1.0f : 0.0f;
        if (s->press[i] > out[i])       // round C2: a stick direction bound to a button (the PS2's pressures)
            out[i] = Clamp01(s->press[i]);
    }
    if (s->axis[kAxisL2] > out[14])
        out[14] = Clamp01(s->axis[kAxisL2]);
    if (s->axis[kAxisR2] > out[15])
        out[15] = Clamp01(s->axis[kAxisR2]);
    out[16] = Clamp01(-s->axis[kAxisRX]);
    out[17] = Clamp01(s->axis[kAxisRX]);
    out[18] = Clamp01(-s->axis[kAxisRY]);
    out[19] = Clamp01(s->axis[kAxisRY]);
    out[20] = Clamp01(-s->axis[kAxisLX]);
    out[21] = Clamp01(s->axis[kAxisLX]);
    out[22] = Clamp01(-s->axis[kAxisLY]);
    out[23] = Clamp01(s->axis[kAxisLY]);
}

/** "start+cross lx=-1" for logs. */
static void StateText(const sPadState* s, char* buf, int size)
{
    int i, n = 0;
    buf[0] = 0;
    for (i = 0; i < 16 && n < size - 16; i++)
        if (s->buttons & (1u << i))
            n += snprintf(buf + n, size - n, "%s%s", n ? "+" : "", kButtonName[i]);
    for (i = 0; i < kAxes && n < size - 16; i++)
        if (s->axis[i] != 0.0f)
            n += snprintf(buf + n, size - n, "%s%s=%.2f", n ? " " : "", kAxisName[i], s->axis[i]);
    if (!n)
        snprintf(buf, size, "-");
}

// ---- the script (SSX3_PAD_SCRIPT) ----------------------------------------------------------------------------------

/** One script entry: @c state held by @c player over pad frames from .. to. */
typedef struct {
    int player;
    int from, to;
    sPadState state;
    int keyboard;                   ///< round K1: "kb:", keyboard input (else SSX3_PAD_SCRIPT_TYPE's gamepad)
    unsigned char keys[4];          ///< round K2: key=NAME items (SDL scancodes), through the bindings
    int numKeys;
    unsigned long long pads;        ///< round K2: pad=NAME items, a bit per ePlatPadInput, through the bindings
} sScriptEntry;

static sScriptEntry* gScript;
static int gScriptCount;
static int gScriptPlayers;          // bit p: player p appears in the script
static int gScriptParsed;
static int gPadLog;                 // SSX3_PAD_LOG
static int gFrame = -1;             // the pad frame of the last sample
static int gScriptDevice;           // round K1: SSX3_PAD_SCRIPT_TYPE's ePlatDevice (kPlatDeviceNone: unset)

// ---- the device last used (round K1: the button prompts) ------------------------------------------------------------

static volatile int gLastDevice[1 + kPlatInputPlayers];    // [0] any player, [1 + p] player p; written by the
                                                            // window thread (keys, pads) and the EE thread (script)
static volatile int gFirstPad[1 + kPlatInputPlayers];      // the first gamepad connected (any, per player)
static volatile int gLastPad;                               // round K2: the gamepad used last (PlatInputPadDevice)

/** Notes input from @p device by @p player (-1: unknown). */
static void NoteDevice(int player, int device)
{
    if (device == kPlatDeviceNone)
        return;
    gLastDevice[0] = device;
    if (device >= kPlatDeviceXbox)
        gLastPad = device;
    if (player >= 0 && player < kPlatInputPlayers)
        gLastDevice[1 + player] = device;
}

static int KeyboardPlayer(void);    // the keyboard's player (0 / 1), or -1: off

int PlatInputLastDevice(int player)
{
    int k = player >= 0 && player < kPlatInputPlayers ? 1 + player : 0;
    if (gLastDevice[k] != kPlatDeviceNone)
        return gLastDevice[k];
    if (gFirstPad[k] != kPlatDeviceNone)
        return gFirstPad[k];
    if (gScriptDevice != kPlatDeviceNone && (k == 0 || ((gScriptPlayers >> (k - 1)) & 1)))
        return gScriptDevice;
    if (KeyboardPlayer() >= 0 && (k == 0 || KeyboardPlayer() == k - 1))
        return kPlatDeviceKeyboard;
    return kPlatDeviceNone;
}

int PlatInputPadDevice(void)
{
    if (gLastPad != kPlatDeviceNone)
        return gLastPad;
    if (gFirstPad[0] != kPlatDeviceNone)
        return gFirstPad[0];
    return gScriptDevice >= kPlatDeviceXbox ? gScriptDevice : kPlatDeviceNone;
}

/** A non-negative decimal at @p *s (advanced past it). @return 1, or 0 when there is none */
static int ParseCount(const char** s, int* v)
{
    char* end;
    long n = strtol(*s, &end, 10);
    if (end == *s || n < 0 || !isdigit((unsigned char)**s))
        return 0;
    *v = (int)n;
    *s = end;
    return 1;
}

static int ParseKeyName(const char* name);      // round K2: an SDL scancode name's scancode, or -1
static int ParsePadName(const char* name);      // round K2: an SDL gamepad name's ePlatPadInput, or -1

/** One INPUT item of @p len characters into @p e. @return 1, or 0 when it is none of the forms in input.h */
static int ParseInput(const char* item, int len, sScriptEntry* e)
{
    sPadState* st = &e->state;
    char tok[32];
    char* end;
    const char* hex;
    int i;
    if (len <= 0 || len >= (int)sizeof tok)
        return 0;
    memcpy(tok, item, len);
    tok[len] = 0;
    for (i = 0; tok[i]; i++)
        tok[i] = (char)tolower((unsigned char)tok[i]);
    hex = tok + (strncmp(tok, "0x", 2) == 0 ? 2 : 0);
    if (*hex && strspn(hex, "0123456789abcdef") == strlen(hex)) {     // no button name is all hex digits
        unsigned long mask = strtoul(hex, &end, 16);
        if (*end || mask > 0xFFFF)
            return 0;
        st->buttons |= (unsigned)mask;
        return 1;
    }
    for (i = 0; i < 16; i++)
        if (strcmp(tok, kButtonName[i]) == 0) {
            st->buttons |= 1u << i;
            return 1;
        }
    if (!strncmp(tok, "key=", 4) || !strncmp(tok, "pad=", 4)) {      // round K2: a physical input
        int code = tok[0] == 'k' ? ParseKeyName(tok + 4) : ParsePadName(tok + 4);
        if (code < 0 || (tok[0] == 'k' && (e->numKeys >= 4 || code > 255)))
            return 0;
        if (tok[0] == 'k')
            e->keys[e->numKeys++] = (unsigned char)code;
        else
            e->pads |= 1ull << code;
        return 1;
    }
    for (i = 0; i < kAxes; i++) {
        int n = (int)strlen(kAxisName[i]);
        if (strncmp(tok, kAxisName[i], n) == 0 && tok[n] == '=') {
            float v = strtof(tok + n + 1, &end);
            if (end == tok + n + 1 || *end || v < (i >= kAxisL2 ? 0.0f : -1.0f) || v > 1.0f)
                return 0;
            st->axis[i] = v;
            return 1;
        }
    }
    return 0;
}

/** One ENTRY at @p *s (advanced past it and its comma). @p prevTo: the previous entry's last frame. @return 1 / 0 */
static int ParseEntry(const char** s, int prevTo, sScriptEntry* e)
{
    const char* p = *s;
    int rel;
    memset(e, 0, sizeof *e);
    if ((p[0] == 'k' || p[0] == 'K') && (p[1] == 'b' || p[1] == 'B') && p[2] == ':') {
        e->keyboard = 1;            // round K1
        p += 3;
    }
    if (*p == 'p' || *p == 'P') {
        p++;
        if (!ParseCount(&p, &e->player) || e->player < 1 || e->player > kPlatInputPlayers || *p++ != ':')
            return 0;
        e->player--;
    }
    rel = *p == '+';
    p += rel;
    if (!ParseCount(&p, &e->from))
        return 0;
    if (rel)
        e->from += prevTo;
    e->to = e->from;
    if (*p == '-') {
        p++;
        rel = *p == '+';
        p += rel;
        if (!ParseCount(&p, &e->to) || (rel && e->to < 1))
            return 0;
        if (rel)
            e->to = e->from + e->to - 1;
    }
    if (*p++ != ':' || e->to < e->from)
        return 0;
    for (;;) {
        // round C2: "pad=+leftx" (a stick's positive direction): that "+" is the name's, not the next input's
        int skip = tolower((unsigned char)p[0]) == 'p' && tolower((unsigned char)p[1]) == 'a'
                   && tolower((unsigned char)p[2]) == 'd' && p[3] == '=' && p[4] == '+' ? 5 : 0;
        int len = skip + (int)strcspn(p + skip, "+,");
        if (!ParseInput(p, len, e))
            return 0;
        p += len;
        if (*p != '+')
            break;
        p++;
    }
    if (*p == ',')
        p++;
    *s = p;
    return 1;
}

/**
 * SSX3_PAD_SCRIPT_TYPE's device (round K1): xbox, ps3, ps4, ps5, switch, gamecube; else kPlatDeviceNone (ParseScript
 * then takes a DualShock 3, so an untyped script's runs show the PS2 pictures as before).
 */
static int ScriptDevice(const char* name)
{
    static const char* const kNames[] = {"xbox", "ps3", "ps4", "ps5", "switch", "gamecube"};
    int i;
    for (i = 0; name && i < (int)(sizeof kNames / sizeof kNames[0]); i++)
        if (!strcmp(name, kNames[i]))
            return kPlatDeviceXbox + i;
    return kPlatDeviceNone;
}

/**
 * Round N0b: SSX3_PAD_SCRIPT_FILE names a file that holds the script when SSX3_PAD_SCRIPT is unset (a Windows batch
 * file cannot set a variable longer than about 8,000 characters; the classic route is longer). Line ends are dropped,
 * so the entries may be split over lines (each line still ends with its entry's comma). -> the text (malloc; never
 * freed: read once), or 0.
 */
static const char* ScriptFromFile(void)
{
    const char* path = getenv("SSX3_PAD_SCRIPT_FILE");
    FILE* f = path && *path ? fopen(path, "rb") : 0;
    char* text = 0;
    long n = 0, len = 0;
    int c;
    if (!f) {
        if (path && *path)
            HostLog("input", "SSX3_PAD_SCRIPT_FILE: cannot read %s", path);
        return 0;
    }
    while ((c = fgetc(f)) != EOF) {
        if (c == '\r' || c == '\n')
            continue;
        if (len + 1 >= n) {
            n = n ? n * 2 : 4096;
            text = (char*)realloc(text, n);
        }
        text[len++] = (char)c;
    }
    fclose(f);
    if (text)
        text[len] = 0;
    return text;
}

/** Reads SSX3_PAD_SCRIPT (or SSX3_PAD_SCRIPT_FILE) and SSX3_PAD_LOG once (the first sample). A bad entry ends the
 * script there (logged). */
static void ParseScript(void)
{
    const char* text = getenv("SSX3_PAD_SCRIPT") && *getenv("SSX3_PAD_SCRIPT") ? getenv("SSX3_PAD_SCRIPT")
                       : ScriptFromFile();
    const char* log = getenv("SSX3_PAD_LOG");
    const char* s = text;
    int cap = 0, prevTo = -1;

    gScriptParsed = 1;
    gPadLog = log && *log && *log != '0';
    gScriptDevice = ScriptDevice(getenv("SSX3_PAD_SCRIPT_TYPE"));
    if (gScriptDevice == kPlatDeviceNone && text && *text)
        gScriptDevice = kPlatDevicePS3;     // an untyped script names the PS2's buttons: the game's own pictures
    while (s && *s) {
        sScriptEntry e;
        const char* at = s;
        if (!ParseEntry(&s, prevTo, &e)) {
            HostLog("input", "SSX3_PAD_SCRIPT: cannot parse \"%.40s\" (input.h, INPUT.md): the script ends before it",
                    at);
            break;
        }
        if (gScriptCount == cap) {
            cap = cap ? cap * 2 : 16;
            gScript = (sScriptEntry*)realloc(gScript, cap * sizeof *gScript);
        }
        gScript[gScriptCount++] = e;
        gScriptPlayers |= 1 << e.player;
        prevTo = e.to;
    }
    if (gScriptCount)
        HostLog("input", "SSX3_PAD_SCRIPT: %d entries, frames %d..%d", gScriptCount, gScript[0].from, prevTo);
}

// ---- the bindings (round K2: the Controls page) ---------------------------------------------------------------------

/**
 * The bindings' setting names and defaults, by value (input.h; INPUT.md "Mapping"): key_<name> and its default key in
 * each keyboard scheme (round C3, CONTROLS.md 4.2: the Spin layer's, then the Classic scheme's, round K2's first PC
 * keys), pad_<name> and its default gamepad input (round C2: all 24; the sticks' directions "-leftx" ...). SDL3's
 * names (SDL_GetScancodeName, SDL_GetGamepadStringForButton / ForAxis); the semicolon key is "Semicolon"
 * (settings.ini cuts a value at ';').
 */
static const struct {
    const char* name;
    const char* spin;
    const char* key;
    const char* pad;
} kBind[kPlatInputValues] = {
    {"select", "R", "Tab", "back"}, {"start", "Escape", "Return", "start"}, {"l3", "Q", "Q", "leftstick"},
    {"r3", "E", "E", "rightstick"}, {"dpad_right", "Right", "Right", "dpright"},
    {"dpad_left", "Left", "Left", "dpleft"}, {"dpad_up", "Up", "Up", "dpup"}, {"dpad_down", "Down", "Down", "dpdown"},
    {"triangle", "O", "I", "y"},
    {"circle", "I", "L", "b"}, {"cross", "Space", "K", "a"}, {"square", "Left Shift", "J", "x"},
    {"l1", "K", "U", "leftshoulder"}, {"r1", "L", "O", "rightshoulder"}, {"l2", "J", "Y", "lefttrigger"},
    {"r2", "Semicolon", "P", "righttrigger"}, {"rs_left", "N", "F", "-rightx"}, {"rs_right", ",", "H", "+rightx"},
    {"rs_up", "U", "T", "-righty"}, {"rs_down", "M", "G", "+righty"}, {"ls_left", "A", "A", "-leftx"},
    {"ls_right", "D", "D", "+leftx"}, {"ls_up", "W", "W", "-lefty"}, {"ls_down", "S", "S", "+lefty"}};

/**
 * Round C2: the gamepad's default input per value (kBind's pad names as ePlatPadInput): the PS2 layout by position.
 * The menus always read it (CONTROLS.md 3; the Menu back button swaps Triangle's and Circle's), and the headless host
 * (no SDL names) reports it.
 */
static const signed char kDefaultSource[kPlatInputValues] = {
    kPlatPadBack, kPlatPadStart, kPlatPadLeftStick, kPlatPadRightStick,
    kPlatPadDpadRight, kPlatPadDpadLeft, kPlatPadDpadUp, kPlatPadDpadDown,
    kPlatPadNorth, kPlatPadEast, kPlatPadSouth, kPlatPadWest,
    kPlatPadLeftShoulder, kPlatPadRightShoulder, kPlatPadLeftTrigger, kPlatPadRightTrigger,
    kPlatPadRightXNeg, kPlatPadRightXPos, kPlatPadRightYNeg, kPlatPadRightYPos,
    kPlatPadLeftXNeg, kPlatPadLeftXPos, kPlatPadLeftYNeg, kPlatPadLeftYPos};

/** Round C2: 1 when gamepad input @p input is a trigger; a stick direction (IsStickDir). */
static int IsTrigger(int input)
{
    return input == kPlatPadLeftTrigger || input == kPlatPadRightTrigger;
}

static int IsStickDir(int input)
{
    return input >= kPlatPadLeftXNeg && input <= kPlatPadRightYPos;
}

static int gClassic = -1;           // round C2: classic = 1 (the menus read the bindings), -1 not read yet

int PlatInputMenuLayout(void)
{
    if (gClassic < 0)
        gClassic = PlatSettingInt("classic", 0) != 0;
    return !gClassic;
}

/** Round C2: 1 while the prompts and the menus' sources follow the menu layout (the menu context, not classic). */
static int MenuPrompts(void)
{
    return PlatInputContext() == kPlatContextMenu && PlatInputMenuLayout();
}

/** Round C2: the menu layout's input for value @p value (kDefaultSource, Triangle and Circle swapped by menu_back). */
static int MenuSource(int value, int circleBack)
{
    if (value < 0 || value >= kPlatInputValues)
        return -1;
    if (circleBack && (value == 8 || value == 9))
        return kDefaultSource[value == 8 ? 9 : 8];  // back on the east button, the menus' misc on the north one
    return kDefaultSource[value];
}

/** Round C2: menu_back = circle (and not classic). */
static int CircleBack(void)
{
    return PlatInputMenuLayout() && !strcmp(PlatSetting("menu_back"), "circle");
}

const char* PlatInputBindKey(int family, int value)
{
    static char names[2][kPlatInputValues][16];
    if (value < 0 || value >= kPlatInputValues || (family != kPlatBindKeys && family != kPlatBindPad)
        || (family == kPlatBindPad && !kBind[value].pad))
        return 0;
    if (!names[family][value][0])
        snprintf(names[family][value], sizeof names[family][value], "%s_%s", family == kPlatBindKeys ? "key" : "pad",
                 kBind[value].name);
    return names[family][value];
}

int PlatInputKeyScheme(void)
{
    if (PlatSettingInt("classic", 0) != 0)
        return kPlatKeysClassic;
    return !strcmp(PlatSetting("keyboard_scheme"), "classic") ? kPlatKeysClassic : kPlatKeysSpin;
}

const char* PlatInputKeySchemeDefault(int scheme, int value)
{
    if (value < 0 || value >= kPlatInputValues)
        return 0;
    return scheme == kPlatKeysClassic ? kBind[value].key : kBind[value].spin;
}

const char* PlatInputBindDefault(int family, int value)
{
    if (!PlatInputBindKey(family, value))
        return 0;
    return family == kPlatBindKeys ? PlatInputKeySchemeDefault(PlatInputKeyScheme(), value) : kBind[value].pad;
}

/**
 * A physical input's state through the bindings: @p keys (scancodes, @p numKeys) and @p pads (ePlatPadInput bits).
 * Round C2: @p menu 1, through the menu layout instead (CONTROLS.md 3: the fixed menu keys, the pad by position).
 */
static void PhysicalState(const unsigned char* keys, int numKeys, unsigned long long pads, int menu, sPadState* st);
/** Round C1: the values (a bit per value, 0..23) keys @p keys (scancodes, @p numKeys) drive through the bindings. */
static unsigned KeysMask(const unsigned char* keys, int numKeys);

// ---- rebinding's capture (round K2) --------------------------------------------------------------------------------

enum { kCapIdle, kCapWait, kCapArmed, kCapDone, kCapCancel, kCapGuard };
enum { kScancodeEscape = 41, kScancodeGrave = 53 };     // SDL scancodes (USB HID usages)

static volatile int gCapState;      // kCap*: set by the EE thread, a press (Armed -> Done / Cancel) by either thread
static volatile int gCapFamily;     // ePlatBindFamily
static volatile int gCapInput;      // the press: a scancode, or an ePlatPadInput
static volatile int gLiveDown;      // the window thread's last update: a key, gamepad button or trigger is down
static int gScriptDown;             // the script holds an input at this pad frame (EE thread)
static volatile unsigned gTestButtons[kPlatInputPlayers];  // round N3E: PlatInputTestPress's buttons
static volatile int gTestFrames[kPlatInputPlayers];         // and the samples still to hold them

/** The SDL name of @p family's input @p input into @p buf (size @p size). @return 1, or 0 when it has none */
static int InputName(int family, int input, char* buf, int size);

/** A press during a capture: @p family's input @p input (a scancode, or an ePlatPadInput). Either thread. */
static void CapturePress(int family, int input)
{
    if (gCapState != kCapArmed)
        return;
    if (family == kPlatBindKeys && input == kScancodeEscape) {
        __sync_bool_compare_and_swap(&gCapState, kCapArmed, kCapCancel);
        return;
    }
    if (family != gCapFamily || (family == kPlatBindKeys && input == kScancodeGrave))
        return;                     // another family's press, the console's key: not bound here (round C2: the
                                    // d-pad and the sticks' directions bind too)
    gCapInput = input;
    __sync_bool_compare_and_swap(&gCapState, kCapArmed, kCapDone);
}

void PlatInputCaptureBegin(int family)
{
    gCapFamily = family;
    gCapState = kCapWait;
    HostLog("input", "capture: waiting for a %s", family == kPlatBindKeys ? "key" : "gamepad button");
}

int PlatInputCapturePoll(char* binding, int size)
{
    if (gCapState == kCapCancel)
        return -1;
    if (gCapState != kCapDone)
        return 0;
    if (!InputName(gCapFamily, gCapInput, binding, size)) {
        __sync_bool_compare_and_swap(&gCapState, kCapDone, kCapArmed);    // no name to store: wait for another
        return 0;
    }
    return 1;
}

void PlatInputCaptureEnd(void)
{
    if (gCapState != kCapIdle)
        gCapState = kCapGuard;
}

/** The capture's step at each sample (EE thread): armed once nothing is down; idle again after the release. */
static void CaptureStep(void)
{
    int down = gLiveDown || gScriptDown;
    if (!down)
        __sync_bool_compare_and_swap(&gCapState, kCapWait, kCapArmed);
    if (!down && __sync_bool_compare_and_swap(&gCapState, kCapGuard, kCapIdle))
        HostLog("input", "capture: released");
}

/**
 * The script's inputs for @p player at pad frame @p frame; an entry's first frame notes its device (round K1) and
 * answers a capture with its physical inputs (round K2).
 */
static void ScriptState(int player, int frame, sPadState* st)
{
    static const sPadState kRest;
    int i, k;
    memset(st, 0, sizeof *st);
    for (i = 0; i < gScriptCount; i++) {
        const sScriptEntry* e = &gScript[i];
        sPadState phys;
        int held;
        if (e->player != player || frame < e->from || frame > e->to)
            continue;
        held = memcmp(&e->state, &kRest, sizeof kRest) != 0 || e->numKeys || e->pads;
        MergeState(st, &e->state);
        PhysicalState(e->keys, e->numKeys, e->pads, 0, &phys);
        MergeState(st, &phys);
        gScriptDown |= held;
        if (frame != e->from || !held)
            continue;
        NoteDevice(player, e->keyboard ? kPlatDeviceKeyboard : gScriptDevice);
        for (k = 0; k < e->numKeys; k++)
            CapturePress(kPlatBindKeys, e->keys[k]);
        for (k = 0; k < 64; k++)
            if ((e->pads >> k) & 1)
                CapturePress(kPlatBindPad, k);
    }
}

/**
 * Round C1 (the side data, input.h): ScriptState's inputs of @p player at @p frame without the key= items (@p st)
 * and the values those items drive (@p keys). No side effect (ScriptState notes the devices and the capture's
 * presses).
 */
static void ScriptSide(int player, int frame, sPadState* st, unsigned* keys)
{
    int i;
    memset(st, 0, sizeof *st);
    *keys = 0;
    for (i = 0; i < gScriptCount; i++) {
        const sScriptEntry* e = &gScript[i];
        sPadState phys;
        if (e->player != player || frame < e->from || frame > e->to)
            continue;
        MergeState(st, &e->state);
        PhysicalState(e->keys, 0, e->pads, 0, &phys);
        MergeState(st, &phys);
        *keys |= KeysMask(e->keys, e->numKeys);
    }
}

/**
 * Round C2 (the menu line, input.h): the script's inputs of @p player at @p frame as the menus read them: the PS2
 * items as they are, the key= and pad= items through the menu layout. No side effect.
 */
static void ScriptMenu(int player, int frame, sPadState* st)
{
    int i;
    memset(st, 0, sizeof *st);
    for (i = 0; i < gScriptCount; i++) {
        const sScriptEntry* e = &gScript[i];
        sPadState phys;
        if (e->player != player || frame < e->from || frame > e->to)
            continue;
        MergeState(st, &e->state);
        PhysicalState(e->keys, e->numKeys, e->pads, 1, &phys);
        MergeState(st, &phys);
    }
}

// ---- the live sources (SDL: Windows) -------------------------------------------------------------------------------

/**
 * 1 when a live device is assigned to @p player; its state (round C1: also without the keys, and the keys' values;
 * round C2: @p menu, as the menus read it).
 */
static int LiveState(int player, sPadState* st, sPadState* pads, unsigned* keys, sPadState* menu);
static void LiveActuator(int player, int actuator, float level);

// ---- round FCAM: the free camera's inputs (pc/freecam.cpp; PlatInputSetFreeCam) -------------------------------------

static volatile int gFreeCam;       // the free camera has the inputs: the game's samples are neutral
static volatile int gFreeCamGuard;  // after it: still neutral until every input is released
static sPadState gFreeScript;       // player 1's script (and a test's press) at the last sample (under gFreeLock)
static char gFreeLock;

static void FreeLock(void)
{
    while (__atomic_test_and_set(&gFreeLock, __ATOMIC_ACQUIRE))
        ;
}

static void FreeUnlock(void)
{
    __atomic_clear(&gFreeLock, __ATOMIC_RELEASE);
}

static int FreeCamLive(sPadState* st);  // player 1's gamepads by position (Windows), 1 when there is one
static void KeyPressesClear(void);      // PlatInputKeyTake's counts cleared (Windows)

void PlatInputSetFreeCam(int on)
{
    if (on) {
        gFreeCamGuard = 0;
        KeyPressesClear();
    } else if (gFreeCam) {
        gFreeCamGuard = 1;
    }
    gFreeCam = on != 0;
}

void PlatInputFreeCamPad(sPlatFreeCamPad* out)
{
    sPadState st, live;
    FreeLock();
    st = gFreeScript;
    FreeUnlock();
    if (FreeCamLive(&live))
        MergeState(&st, &live);
    out->buttons = st.buttons;
    memcpy(out->axis, st.axis, sizeof out->axis);
}

// ---- the game's side -----------------------------------------------------------------------------------------------

static int gForceConnected[kPlatInputPlayers];   // online N1: ports whose pad the race feeds (PlatInputSetConnected)
static volatile int gNeutral;                     // round N3F: every sample neutral (PlatInputSetNeutral)
static unsigned int gNeutralDown;                   // round N3G: player 1's buttons down at the last held sample
static volatile unsigned int gNeutralPresses;       // round N3G: presses since PlatInputNeutralPresses
static unsigned int gNeutralMenuDown;               // round RM1: the same of the menu line (sPlatPadLine::menu)
static volatile unsigned int gNeutralMenuPresses;
static int gRumblePort = 0;                         // online N1: the port whose rumble reaches player 1's device

void PlatInputSetConnected(int player, int on)
{
    if (player >= 0 && player < kPlatInputPlayers)
        gForceConnected[player] = on != 0;
}

void PlatInputRouteRumble(int port)
{
    gRumblePort = port < 0 ? -1 : port;
}

// ---- round C5: the controllers (pc/controls/devices.h; docs/port/CONTROLS.md 6) ------------------------------------
// One model (the registry, the assignment, the duplicates) under gDevLock: the pads thread tells it what SDL reports
// (devices coming and going, each poll's presses), main reads who drives which player and each controller's settings
// and writes controllers.ini when it changed, the game thread edits settings (the Controls page) and tells it when
// Multi Play is entered or left (pc/controls/players.cpp). Every lock is held for a few table lookups only.

static PcDevModel gDev;
static char gDevLock;
static int gDevReady;
static char gDevLast[kPlatInputPlayers][kPcDevIdMax];  // each player's controller last (PlatInputPlayerController)
static volatile int gHoldDev = -1;  // round C6: the entry the controller page holds (PlatInputControllerHold), -1
static volatile int gHoldMode;      // ... ePlatHold
static volatile int gHoldGuard = -1;    // round C6: the entry held last, idle until all its inputs are released

static void DevLock(void)
{
    while (__atomic_test_and_set(&gDevLock, __ATOMIC_ACQUIRE))
        ;
}

static void DevUnlock(void)
{
    __atomic_clear(&gDevLock, __ATOMIC_RELEASE);
}

/** controllers.ini's path: beside settings.ini (PlatSettingsPath), into @p out. */
static void DevPath(char* out, int size)
{
    const char* ini = PlatSettingsPath();
    const char* sep = 0;
    const char* c;
    for (c = ini; *c; c++)
        if (*c == '/' || *c == '\\')
            sep = c;
    snprintf(out, size, "%.*scontrollers.ini", sep ? (int)(sep - ini + 1) : 0, ini);
}

/**
 * The model, made once (any thread; before the pads thread starts): pad_takeover_ms, classic, and controllers.ini
 * unless classic. The keyboard's player: SSX3_KEYBOARD, else the file's [keyboard] player, else player 1.
 */
static void DevInit(void)
{
    unsigned char* data = 0;
    unsigned int size = 0;
    char path[1100];
    int classic;
    if (__atomic_load_n(&gDevReady, __ATOMIC_ACQUIRE))
        return;
    classic = PlatSettingInt("classic", 0) != 0;
    DevLock();
    if (!gDevReady) {
        PcDevInit(&gDev, classic, classic ? 1000 : PlatSettingInt("pad_takeover_ms", 1000));
        DevPath(path, sizeof path);
        if (!classic && SaveFsReadAll(path, &data, &size) == 0 && data) {
            char* text = (char*)malloc(size + 1);
            if (text) {
                memcpy(text, data, size);
                text[size] = 0;
                PcDevParse(&gDev, text);
                free(text);
            }
            free(data);
            HostLog("input", "controllers.ini read (%u bytes)", size);
        }
        __atomic_store_n(&gDevReady, 1, __ATOMIC_RELEASE);
    }
    DevUnlock();
}

/** Writes controllers.ini when the model changed (main, once per update; never with classic). */
static void DevSave(void)
{
    static char text[16384];
    char path[1100];
    int n = 0;
    if (!gDevReady || !__atomic_load_n(&gDev.dirty, __ATOMIC_RELAXED))
        return;
    DevLock();
    if (gDev.dirty && !gDev.classic)
        n = PcDevFormat(&gDev, text, sizeof text);
    gDev.dirty = 0;
    DevUnlock();
    if (n <= 0)
        return;
    DevPath(path, sizeof path);
    if (SaveFsWriteAtomic(path, text, (unsigned int)n) != 0)
        HostLog("input", "cannot write %s: %s", path, SaveFsError());
}

void PlatInputSetMultiPlay(int on)
{
    DevInit();
    DevLock();
    PcDevSetMultiPlay(&gDev, on);
    DevUnlock();
}

int PlatInputControllers(sPlatController* out, int max)
{
    int idx[kPcDevMax], i, k, n = 0, count = 0;
    DevInit();
    DevLock();
    for (i = 0; i < kPcDevMax; i++)             // connected ones first, by connection order; then remembered ones
        if (gDev.dev[i].id[0]) {
            for (k = count; k > 0; k--) {
                const PcDev* a = &gDev.dev[idx[k - 1]];
                const PcDev* b = &gDev.dev[i];
                if (a->present > b->present || (a->present == b->present && (!b->present || a->order <= b->order)))
                    break;
                idx[k] = idx[k - 1];
            }
            idx[k] = i;
            count++;
        }
    for (k = 0; k < count && n < max; k++, n++) {
        const PcDev* d = &gDev.dev[idx[k]];
        sPlatController* c = &out[n];
        memset(c, 0, sizeof *c);
        snprintf(c->id, sizeof c->id, "%s", d->id);
        snprintf(c->name, sizeof c->name, "%s", d->facts.name);
        c->device = d->facts.device;
        c->open = d->open && !d->closeAsked;
        c->connected = d->present;
        c->player = PcDevPlayerOf(&gDev, idx[k]);
        c->twinUsed = d->twinUsed;
        snprintf(c->twin, sizeof c->twin, "%s", d->twin);
        c->isVirtual = d->facts.isVirtual;
        c->wireless = d->facts.wireless;
        snprintf(c->backend, sizeof c->backend, "%s", d->facts.backend);
        c->vid = d->facts.vid;                  // round C6
        c->pid = d->facts.pid;
    }
    DevUnlock();
    return n;
}

int PlatInputControllerGet(const char* id, const char* key, char* out, int size)
{
    int ok;
    DevInit();
    DevLock();
    ok = PcDevGet(&gDev, PcDevById(&gDev, id), key, out, size);
    DevUnlock();
    return ok;
}

int PlatInputControllerSet(const char* id, const char* key, const char* value)
{
    int ok;
    DevInit();
    DevLock();
    ok = PcDevSet(&gDev, PcDevById(&gDev, id), key, value);
    DevUnlock();
    return ok;
}

int PlatInputControllerSwap(const char* id)
{
    int ok;
    DevInit();
    DevLock();
    ok = PcDevSwap(&gDev, PcDevById(&gDev, id));
    DevUnlock();
    return ok;
}

int PlatInputControllerForget(const char* id)
{
    int ok;
    DevInit();
    DevLock();
    ok = PcDevForget(&gDev, PcDevById(&gDev, id));
    DevUnlock();
    return ok;
}

int PlatInputPlayerController(int player, char* id, int size)
{
    int d;
    if (player < 0 || player >= kPlatInputPlayers)
        return 0;
    DevInit();
    DevLock();
    d = PcDevActive(&gDev, player);
    if (d >= 0)
        snprintf(gDevLast[player], sizeof gDevLast[player], "%s", gDev.dev[d].id);
    snprintf(id, size, "%s", gDevLast[player]);
    DevUnlock();
    return id[0] != 0;
}

int PlatInputControllerAdopt(int player, int layout, int vibration)
{
    int ok;
    DevInit();
    DevLock();
    ok = PcDevAdopt(&gDev, player, layout, vibration);
    DevUnlock();
    return ok;
}

int PlatInputControllerNotice(char* closedName, int closedSize, char* usedName, int usedSize, char* usedId,
                              int idSize)
{
    int d, t = -1;
    DevInit();
    DevLock();
    d = PcDevNoticeDue(&gDev);
    if (d >= 0) {
        t = PcDevById(&gDev, gDev.dev[d].twin);
        gDev.dev[d].noticeDue = 0;
        snprintf(closedName, closedSize, "%s", gDev.dev[d].facts.name);
        snprintf(usedName, usedSize, "%s", t >= 0 ? gDev.dev[t].facts.name : "?");
        snprintf(usedId, idSize, "%s", gDev.dev[d].twin);
    }
    DevUnlock();
    return d >= 0;
}

void PlatInputControllerHold(const char* id, int mode)
{
    int d = -1;
    DevInit();
    if (id && *id && mode != kPlatHoldNone) {
        DevLock();
        d = PcDevById(&gDev, id);
        DevUnlock();
    }
    if (d >= 0 && (d != gHoldDev || mode != gHoldMode))
        HostLog("input", "controller \"%s\" held (%s reach no one)", id, mode == kPlatHoldAll ? "its inputs"
                                                                       : "its sticks and triggers");
    else if (d < 0 && gHoldDev >= 0)
        HostLog("input", "the hold ends (the controller idle until released)");
    if (gHoldDev >= 0 && d != gHoldDev)
        gHoldGuard = gHoldDev;
    gHoldMode = d >= 0 ? mode : kPlatHoldNone;
    gHoldDev = d;
}

// ---- round PM (fork issue #44): the rumble's lease ------------------------------------------------------------------
// The game drives the motors from per-frame updates only (cPlayer::vibrationUpdate each tick, the options screen's
// vibratePad each update) and stops them itself only at the pause (cPadCache::clearAllVibrations). A state change that
// stops those updates mid-rumble (a race's end, the online leave to the menus, a heat's end, a menu left) left the
// last level running until the next vibration: SDL renews it, and so does a DualShock 2 holding its act data. So a
// player's motors stop when the game has not set them for kRumbleLeaseSamples of that player's samples (vblanks:
// cPadCache::cacheInput; a stall counts none). The levels are output only: no game state changes.
enum { kRumbleLeaseSamples = 12 };  ///< about 200 ms of vblanks

static float gActLevel[kPlatInputPlayers][kPlatInputActuators];    // the game's last levels (after the routing)
static int gActAge[kPlatInputPlayers];                              // the player's samples since the game set one
static int gRumbleStops;                                            // leases ended (logged: the first 50)
static int gRumbleSets;                                             // levels above 0 the game set (the exit's line)

/** The run's rumble at the exit (round PM: the lease's test evidence). */
__attribute__((destructor)) static void RumbleReport(void)
{
    if (gRumbleSets || gRumbleStops)
        fprintf(stderr, "[input] rumble: the game set a motor above 0 %d times; %d leases ended\n", gRumbleSets,
                gRumbleStops);
}

/** Ends @p player's rumble when the game has stopped driving it (a sample: one vblank of the player's). */
static void RumbleLease(int player)
{
    int a, on = 0;
    for (a = 0; a < kPlatInputActuators; a++)
        on |= gActLevel[player][a] > 0.0f;
    if (!on || ++gActAge[player] <= kRumbleLeaseSamples)
        return;
    for (a = 0; a < kPlatInputActuators; a++) {
        gActLevel[player][a] = 0.0f;
        LiveActuator(player, a, 0.0f);
    }
    if (gRumbleStops++ < 50)
        HostLog("input", "rumble: player %d's motors stopped: the game has not driven them for %d vblanks (a state "
                "change: an event's end, the menus, a menu left)", player + 1, kRumbleLeaseSamples);
}

/** Round FP3: whether the script holds an input of @p player at pad frame @p frame (ScriptState, no side effects). */
static int ScriptActive(int player, int frame)
{
    static const sPadState kRest;
    int i;
    for (i = 0; i < gScriptCount; i++) {
        const sScriptEntry* e = &gScript[i];
        if (e->player == player && frame >= e->from && frame <= e->to
            && (memcmp(&e->state, &kRest, sizeof kRest) != 0 || e->numKeys || e->pads))
            return 1;
    }
    return 0;
}

/**
 * Round FP3, a test option for real-time scripted runs (the determinism kit's): SSX3_PAD_SCRIPT_HOLD=loads. While the
 * game swaps modules (PlatAppLoading) the script's pad frames stand still, once no scripted input is under way. A
 * module swap steps once per main-loop pass, so on a PC that draws 8 pictures a second the race's load lasts several
 * times as many vblanks as at 60, and a press meant for after it (the kit's crosses at the pre-race intro) came during
 * it. Held, the frames after a load meet the game as in lockstep, whatever the load's length. @return 1 to hold
 */
static int HoldForLoad(void)
{
    static int sOn = -1, sHeld, sFrom;
    int hold;
    if (sOn < 0) {
        const char* v = getenv("SSX3_PAD_SCRIPT_HOLD");
        sOn = v && strcmp(v, "loads") == 0;
        if (sOn)
            HostLog("input", "SSX3_PAD_SCRIPT_HOLD=loads: the script's frames stand still while a module loads");
    }
    if (!sOn || !gScriptCount)
        return 0;
    hold = gFrame >= 0 && PlatAppLoading() && !ScriptActive(0, gFrame);
    if (hold && !sHeld++)
        sFrom = gFrame;
    if (!hold && sHeld) {
        HostLog("input", "pad script: held at pad frame %d for %d vblanks while a module loaded", sFrom, sHeld);
        sHeld = 0;
    }
    return hold;
}

// ---- round C1: the side data of the pad cache's lines, the context, the rider-state stamp (input.h) ----------------

enum { kCacheLines = 30 };          // cPadCache's ring (input/padcache.h)

/** The stick axes' half-axis values (kAxisLX .. kAxisRY: the negative one, the positive one), as StateToValues. */
static const unsigned char kHalfAxis[4][2] = {{20, 21}, {22, 23}, {16, 17}, {18, 19}};

static sPlatPadLine gSide[kCacheLines][kPlatInputPlayers];  // EE thread only (the sample, the consume)
static volatile int gContext = kPlatContextMenu;
static volatile unsigned gRiderStamp;

const sPlatPadLine* PlatInputLine(int line, int player)
{
    if (line < 0 || line >= kCacheLines || player < 0 || player >= kPlatInputPlayers)
        return 0;
    return &gSide[line][player];
}

void PlatInputLineCompose(const sPlatPadLine* side, unsigned keys, float* out)
{
    int v, a;
    if (!side) {
        memset(out, 0, kPlatInputValues * sizeof *out);
        return;
    }
    for (v = 0; v < 16; v++)
        out[v] = ((keys >> v) & 1) ? 1.0f : side->base[v];
    for (a = 0; a < 4; a++) {
        const int neg = kHalfAxis[a][0], pos = kHalfAxis[a][1];
        const float key = (float)((keys >> pos) & 1) - (float)((keys >> neg) & 1);
        const float base = side->base[pos] - side->base[neg];
        const float m = key != 0.0f && fabsf(key) >= fabsf(base) ? key : base;
        out[neg] = m < 0.0f ? -m : 0.0f;
        out[pos] = m > 0.0f ? m : 0.0f;
    }
}

int PlatInputContext(void)
{
    return __atomic_load_n(&gContext, __ATOMIC_RELAXED);
}

void PlatInputSetContext(int context)
{
    __atomic_store_n(&gContext, context, __ATOMIC_RELAXED);
}

unsigned PlatInputRiderStamp(void)
{
    return __atomic_load_n(&gRiderStamp, __ATOMIC_RELAXED);
}

void PlatInputRiderTick(void)
{
    __atomic_add_fetch(&gRiderStamp, 1u, __ATOMIC_RELAXED);
}

/** Round C1: keeps the side data of ring line @p line (-1: none) for @p player. */
static void KeepSide(int line, int player, unsigned flags, unsigned keys, const float* base, const float* menu)
{
    sPlatPadLine* s;
    if (line < 0 || line >= kCacheLines)
        return;
    s = &gSide[line][player];
    s->valid = 1;
    s->frame = gFrame;
    s->stamp = PlatInputRiderStamp();
    s->context = PlatInputContext();
    s->flags = flags;
    s->keys = keys;
    memcpy(s->base, base, sizeof s->base);
    memcpy(s->menu, menu, sizeof s->menu);
}

int PlatInputSample(int player, float* values, int maxValues)
{
    return PlatInputSampleLine(player, -1, values, maxValues);
}

int PlatInputSampleLine(int player, int line, float* values, int maxValues)
{
    static sPadState last[kPlatInputPlayers];
    sPadState st, live, base, livePads;     // round C1: base, the inputs but the keys; livePads, the live ones
    sPadState menu, liveMenu;               // round C2: the inputs as the menus read them (sPlatPadLine::menu)
    float v[kPlatInputValues], b[kPlatInputValues], pre[kPlatInputValues], m[kPlatInputValues];
    unsigned keys, liveKeys, flags = 0;
    int connected, n, i;

    if (player < 0 || player >= kPlatInputPlayers)
        return 0;
    RumbleLease(player);                // round PM: motors the game no longer drives stop (fork issue #44)
    if (!gScriptParsed)
        ParseScript();
    if (player == 0) {
        if (!HoldForLoad())             // round FP3: SSX3_PAD_SCRIPT_HOLD=loads
            gFrame++;
        gScriptDown = 0;
        if (gPadLog && gFrame % 600 == 0)
            HostLog("input", "pad frame %d (vblank %llu)", gFrame, HostVblankCount());
    }
    ScriptState(player, gFrame < 0 ? 0 : gFrame, &st);
    ScriptSide(player, gFrame < 0 ? 0 : gFrame, &base, &keys);     // round C1: the side data
    ScriptMenu(player, gFrame < 0 ? 0 : gFrame, &menu);             // round C2: the menu line
    if (gTestFrames[player] > 0) {      // round N3E: a test's press (PlatInputTestPress)
        st.buttons |= gTestButtons[player];
        base.buttons |= gTestButtons[player];
        menu.buttons |= gTestButtons[player];
        gTestFrames[player]--;
    }
    if (player == 0)
        CaptureStep();
    if (player == 0) {                  // round FCAM: the free camera's view of the script; the guard's release
        FreeLock();
        gFreeScript = st;
        FreeUnlock();
        if (gFreeCamGuard && !gFreeCam && !gLiveDown && !gScriptDown) {
            gFreeCamGuard = 0;
            HostLog("input", "free camera: every input released at pad frame %d: the game's again", gFrame);
        }
    }
    if (gPadLog && memcmp(&st, &last[player], sizeof st) != 0) {
        char text[160];
        StateText(&st, text, sizeof text);
        HostLog("input", "pad frame %d: p%d script %s", gFrame, player + 1, text);
        last[player] = st;
    }
    connected = player == 0 || ((gScriptPlayers >> player) & 1) || gForceConnected[player];
    if (player == 0) {                  // round P1: the latency's pad sample (and a script input's event time)
        static sPadState sScript;
        int change = memcmp(&st, &sScript, sizeof st) != 0;
        sScript = st;
        PlatPerfPadSample(gFrame, change);
    }
    if (LiveState(player, &live, &livePads, &liveKeys, &liveMenu)) {
        MergeState(&st, &live);
        MergeState(&base, &livePads);
        MergeState(&menu, &liveMenu);
        keys |= liveKeys;
        connected = 1;
    }
    if (!connected) {
        memset(v, 0, sizeof v);
        KeepSide(line, player, 0, 0, v, v);
        return 0;
    }
    if (gNeutral && player == 0) {      // round N3G: the presses the hold hides, for the presentation
        __atomic_fetch_or(&gNeutralPresses, st.buttons & ~gNeutralDown, __ATOMIC_RELAXED);
        gNeutralDown = st.buttons;
        __atomic_fetch_or(&gNeutralMenuPresses, menu.buttons & ~gNeutralMenuDown, __ATOMIC_RELAXED);
        gNeutralMenuDown = menu.buttons;    // round RM1: and as the menus read them (the menu layout, menu_back)
    }
    if (gCapState != kCapIdle || gNeutral || gFreeCam || gFreeCamGuard) {  // round K2: a rebinding's capture;
        memset(&st, 0, sizeof st);      // round N3F: an online pre-race; round FCAM: the free camera has the pad
        memset(&base, 0, sizeof base);
        memset(&menu, 0, sizeof menu);
        keys = 0;
        flags |= kPlatLineHeld;
    }
    StateToValues(&st, v);
    StateToValues(&base, b);
    StateToValues(&menu, m);
    memcpy(pre, v, sizeof pre);
    PlatAnyInputSample(player, v, kPlatInputValues, gCapState != kCapIdle);  // round T1: the title's any input
    if (player == KeyboardPlayer() && !gNeutral && !gFreeCam && !gFreeCamGuard)
        PlatTextPadSample(v, kPlatInputValues);     // round K4: Esc on the game's keyboard is Previous (Triangle)
    for (i = 0; i < kPlatInputValues; i++)
        if (v[i] != pre[i])
            b[i] = m[i] = v[i];         // round C1: the two above are not the keys': the base's too (C2: the menus')
    KeepSide(line, player, flags, keys, b, m);
    n = maxValues < kPlatInputValues ? maxValues : kPlatInputValues;
    memcpy(values, v, n * sizeof *values);
    return n;
}

void PlatInputSetActuator(int player, int actuator, float level)
{
    if (gRumblePort != 0) {             // online N1: the local slot's port rumbles player 1's device, no other
        if (player != gRumblePort)
            return;
        player = 0;
    }
    if (player >= 0 && player < kPlatInputPlayers && actuator >= 0 && actuator < kPlatInputActuators) {
        gRumbleSets += level > 0.0f;
        gActLevel[player][actuator] = level;
        gActAge[player] = 0;
        LiveActuator(player, actuator, level);
    }
}

void PlatInputSetNeutral(int on)
{
    if (on && !gNeutral)
        gNeutralDown = gNeutralMenuDown = ~0u;  // round N3G: a button down at the hold's start counts after a release
    gNeutral = on != 0;
}

unsigned int PlatInputNeutralPresses(void)
{
    // Round RM1: in the menu context (the replay viewer, the loads) the presses as the menus read them, the table the
    // prompts show there (PlatInputPadSource, PlatInputKeysFor: the pads by position, Triangle and Circle swapped by
    // menu_back, the fixed menu keys); in gameplay the bindings', as before. Both are taken, so a press is seen once.
    const unsigned int game = __atomic_exchange_n(&gNeutralPresses, 0u, __ATOMIC_RELAXED);
    const unsigned int menu = __atomic_exchange_n(&gNeutralMenuPresses, 0u, __ATOMIC_RELAXED);
    return MenuPrompts() ? menu : game;
}

int PlatInputFrame(void)
{
    return gFrame;
}

void PlatInputTestPress(int player, unsigned int buttons, int frames)
{
    if (player < 0 || player >= kPlatInputPlayers)
        return;
    gTestButtons[player] = buttons;
    gTestFrames[player] = frames;
}

/** The face labels by position (ePlatFace order), as SDL_GetGamepadButtonLabelForType gives them. */
static int FaceLabelTable(int device, int face)
{
    static const unsigned char kXbox[4] = {kPlatLabelA, kPlatLabelB, kPlatLabelX, kPlatLabelY};
    static const unsigned char kPlayStation[4] = {kPlatLabelCross, kPlatLabelCircle, kPlatLabelSquare,
                                                  kPlatLabelTriangle};
    static const unsigned char kSwitch[4] = {kPlatLabelB, kPlatLabelA, kPlatLabelY, kPlatLabelX};
    static const unsigned char kGameCube[4] = {kPlatLabelA, kPlatLabelX, kPlatLabelB, kPlatLabelY};
    if (face < 0 || face > 3)
        return 0;
    switch (device) {
    case kPlatDevicePS3:
    case kPlatDevicePS4:
    case kPlatDevicePS5:
        return kPlayStation[face];
    case kPlatDeviceSwitch:
        return kSwitch[face];
    case kPlatDeviceGameCube:
        return kGameCube[face];
    default:
        return kXbox[face];
    }
}

#ifdef _WIN32

#include <SDL3/SDL.h>

// ---- SDL3 gamepads and keyboard ------------------------------------------------------------------------------------

enum {
    kMaxPads = 8,                   ///< open gamepads (two play; the rest wait for a free player)
    kTriggerDeadZone = 30,          ///< of 255: XInput's XINPUT_GAMEPAD_TRIGGER_THRESHOLD
    kRumbleMs = 1000,               ///< each rumble call's duration: renewed while the level holds (kRumbleRenewMs)
    kRumbleRenewMs = 500
};

/** Round ST: a gamepad's inputs as the pads thread last read them. */
typedef struct {
    Uint64 buttons;                 ///< bit b: SDL_GamepadButton b is down
    Sint16 axes[SDL_GAMEPAD_AXIS_COUNT];
} sPadRaw;

/** An open gamepad (main's view: the pads thread's link copied at each update). */
typedef struct {
    SDL_JoystickID id;              ///< 0: a free entry
    int player;                     ///< 0 / 1: the player it drives (round C5: the model's), or -1: none
    int device;                     ///< its ePlatDevice for the prompts (round C5: its setting, else SDL's type)
    char name[64];
    sPadRaw raw;                    ///< its inputs at the last update
    Uint16 rumbleLow, rumbleHigh;   ///< the levels last asked for
    Uint64 rumbleAt;                ///< SDL_GetTicks of the last request
    int dev;                        ///< round C5: its entry in the model (gDev)
    PcDevSettings set;              ///< round C5: its settings in effect, copied at each update
    PcDevTrigger trig[2];           ///< round C5: its triggers' state (L2, R2: the release, Rapid)
} sPad;

/**
 * Round ST (fork issue #47): a gamepad the pads thread has open, and what main asks of it. SDL's device detection runs
 * in SDL_UpdateJoysticks (DirectInput's and HIDAPI's enumerations after any USB change: about 175 ms on the user's PC)
 * with SDL's joystick lock held, and opening a pad talks to it; on main's event pump that stalled the game and the
 * sound (the EE threads wait for main's baton). So SDL's automatic joystick update is off, a host thread updates the
 * joysticks, opens and closes the pads, reads their inputs and sends main's rumble and player lights, and main reads
 * its copy of these links only (no SDL gamepad call that takes the lock).
 */
typedef struct {
    SDL_JoystickID id;              ///< 0: a free entry
    SDL_Gamepad* pad;               ///< the pads thread's
    int device, rumble;             ///< its ePlatDevice; it has rumble
    char name[64];
    sPadRaw raw;
    Uint16 low, high;               ///< main's rumble request ...
    Uint32 ms;
    unsigned int want, sent;        ///< ... its serial, and the last one the thread sent
    int player, playerSent;         ///< main's player for its lights (-1: none), and the last one set
    int dev;                        ///< round C5: its entry in the model (gDev)
    sPadRaw prev;                   ///< round C5: the pads thread's previous read (the presses' edges)
    Uint64 identifyUntil;           ///< round C5: Identify's end (SDL_GetTicks), 0: none
    Uint64 identifyAt;              ///< ... its last rumble call
    int identifyPhase;              ///< ... its light's blink phase last set (-1: none yet)
    Uint64 buzzUntil;               ///< round C6: a test buzz's end (SDL_GetTicks), 0: none
    Uint16 buzzLevel;               ///< ... its strength
} sPadLink;

/** A keyboard binding: a key and the button bit or the axis (with its direction) it drives. */
typedef struct {
    SDL_Scancode key;
    unsigned button;                ///< a kBtn* bit, or 0 for an axis
    int axis;                       ///< kAxisLX .. kAxisRY when button is 0
    float value;                    ///< the axis value while the key is down (-1 or 1)
} sKeyBinding;

/**
 * The default map's extra keys (input.h; docs/port/INPUT.md "Mapping"): each drives its button while no binding
 * names it (round K2: the bindings are kBind's, from the settings).
 */
static const sKeyBinding kExtraKeys[] = {
    {SDL_SCANCODE_SPACE, kBtnCross, 0, 0.0f},
    {SDL_SCANCODE_KP_ENTER, kBtnStart, 0, 0.0f},
    {SDL_SCANCODE_RETURN, kBtnStart, 0, 0.0f},      // round C3: the Spin layer's Start is Esc; Enter stays Start
    {SDL_SCANCODE_ESCAPE, kBtnTriangle, 0, 0.0f},
    {SDL_SCANCODE_BACKSPACE, kBtnTriangle, 0, 0.0f},
};

/**
 * Round C2: the menus' fixed keys (CONTROLS.md 3): the arrows and W A S D move (the d-pad, the left stick), Enter and
 * Space select (Start, Cross), Esc and Backspace go back (Triangle), Q / E change tabs (L1 / R1), F is the option
 * (Square), R the misc button (Circle), Tab the PS2 Select. The values they leave (L2, R2, L3, R3, the right stick)
 * keep their bound keys in the menus too, unless the key is one of these (BuildMaps).
 */
static const sKeyBinding kMenuKeys[] = {
    {SDL_SCANCODE_UP, kBtnUp, 0, 0.0f},             {SDL_SCANCODE_DOWN, kBtnDown, 0, 0.0f},
    {SDL_SCANCODE_LEFT, kBtnLeft, 0, 0.0f},         {SDL_SCANCODE_RIGHT, kBtnRight, 0, 0.0f},
    {SDL_SCANCODE_W, 0, kAxisLY, -1.0f},            {SDL_SCANCODE_S, 0, kAxisLY, 1.0f},
    {SDL_SCANCODE_A, 0, kAxisLX, -1.0f},            {SDL_SCANCODE_D, 0, kAxisLX, 1.0f},
    {SDL_SCANCODE_SPACE, kBtnCross, 0, 0.0f},       {SDL_SCANCODE_RETURN, kBtnStart, 0, 0.0f},
    {SDL_SCANCODE_KP_ENTER, kBtnStart, 0, 0.0f},    {SDL_SCANCODE_ESCAPE, kBtnTriangle, 0, 0.0f},
    {SDL_SCANCODE_BACKSPACE, kBtnTriangle, 0, 0.0f}, {SDL_SCANCODE_Q, kBtnL1, 0, 0.0f},
    {SDL_SCANCODE_E, kBtnR1, 0, 0.0f},              {SDL_SCANCODE_F, kBtnSquare, 0, 0.0f},
    {SDL_SCANCODE_R, kBtnCircle, 0, 0.0f},          {SDL_SCANCODE_TAB, kBtnSelect, 0, 0.0f},
};
enum { kNumMenuKeys = sizeof kMenuKeys / sizeof kMenuKeys[0] };

static sPad gPads[kMaxPads];
static sPadLink gLinks[kMaxPads];   // round ST: the pads thread's (under gLinkLock)
static SDL_SpinLock gLinkLock;
static SDL_Thread* gPadThread;
static SDL_AtomicInt gPadStop;
static unsigned char gKeyDown[SDL_SCANCODE_COUNT];     // from the key events (all up when the focus goes)
static unsigned char gKeyHeldBack[SDL_SCANCODE_COUNT];  // round K4: down while typing; no pad input until released
static unsigned char gKeyPress[SDL_SCANCODE_COUNT];     // round FCAM: presses since PlatInputKeyTake
static volatile int gKeyTest;                           // round C3: the Controls page's key test holds every key back
static int gSdl;                    // the gamepad subsystem is up
static int gKeyboardPlayer;         // SSX3_KEYBOARD: 0 / 1 (player 1, the default) / 2, as 0 / 1 / 2
static float gDeadZone = 0.25f;     // SSX3_PAD_DEADZONE: the sticks' radial dead zone (0..0.9)
static int gDeadZoneForced;         // round C5: SSX3_PAD_DEADZONE set: every gamepad's sticks Radial at gDeadZone
static float gRumbleScale = 1.0f;   // SSX3_RUMBLE: 0 off .. 1 full

// Shared between the window thread (writes) and the sampling EE thread (reads), under gLock.
static SDL_SpinLock gLock;
static sPadState gLive[kPlatInputPlayers];
static int gLiveConnected[kPlatInputPlayers];
static sPadState gLivePads[kPlatInputPlayers];  // round C1: gLive without the keys (the side data's base)
static unsigned gLiveKeys[kPlatInputPlayers];   // round C1: the values the keys held (a bit per value)
static sPadState gLiveMenu[kPlatInputPlayers];  // round C2: the live inputs as the menus read them
static sPadState gFreeLive;          // round FCAM: player 1's gamepads by position (PlatInputFreeCamPad)
static int gFreeLiveOn;
static float gActuator[kPlatInputPlayers][kPlatInputActuators];
static sKeyBinding gKeyMap[kPlatInputValues + sizeof kExtraKeys / sizeof kExtraKeys[0]];   // round K2: BuildMaps
static int gNumKeys;
#define NONE24 -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
static int gPadSource[kPlatInputValues] = {NONE24};     // ePlatPadInput per value (round C2: all 24), BuildMaps
static sKeyBinding gMenuKeyMap[kNumMenuKeys + kPlatInputValues];   // round C2: the menus' keys (BuildMaps)
static int gNumMenuKeys;
static int gMenuSource[kPlatInputValues] = {NONE24};    // round C2: the menus' pad inputs (by position; menu_back)
#undef NONE24

static int LiveState(int player, sPadState* st, sPadState* pads, unsigned* keys, sPadState* menu)
{
    int connected;
    SDL_LockSpinlock(&gLock);
    *st = gLive[player];
    *pads = gLivePads[player];
    *keys = gLiveKeys[player];
    *menu = gLiveMenu[player];
    connected = gLiveConnected[player];
    SDL_UnlockSpinlock(&gLock);
    return connected;
}

static void LiveActuator(int player, int actuator, float level)
{
    SDL_LockSpinlock(&gLock);
    gActuator[player][actuator] = level;
    SDL_UnlockSpinlock(&gLock);
}

/** Round C1: the value (a bit, input.h's 0..23) key binding @p b drives: a button, or a stick's half-axis. */
static unsigned BindingBit(const sKeyBinding* b)
{
    int v;
    if (b->button) {
        for (v = 0; v < 16; v++)
            if (kValueButton[v] == b->button)
                return 1u << v;
        return 0;
    }
    if (b->axis < kAxisLX || b->axis > kAxisRY)
        return 0;
    return 1u << kHalfAxis[b->axis][b->value > 0.0f];
}

static void NoteFirstPad(int slot);

/** Round ST, main: asks the pads thread to show player @p player on gamepad @p id's light (LinkRead sends it). */
static void PostPlayer(SDL_JoystickID id, int player)
{
    int k;
    SDL_LockSpinlock(&gLinkLock);
    for (k = 0; k < kMaxPads; k++)
        if (gLinks[k].id == id)
            gLinks[k].player = player;
    SDL_UnlockSpinlock(&gLinkLock);
}

/**
 * Round C5, main: each gamepad's player, prompts and settings from the model (CONTROLS.md 6.3: it decides who drives
 * whom); a player change shows on the pad's light (rule 7: 0 / 1 on the active gamepads, off on the others).
 */
static void SyncPlayers(void)
{
    int i;
    DevLock();
    for (i = 0; i < kMaxPads; i++) {
        int p;
        if (!gPads[i].id)
            continue;
        p = PcDevPlayerOf(&gDev, gPads[i].dev);
        gPads[i].set = *PcDevSettingsOf(&gDev, gPads[i].dev);
        gPads[i].device = PcDevPromptDevice(&gDev, gPads[i].dev);
        if (p == gPads[i].player)
            continue;
        gPads[i].player = p;
        if (p >= 0)
            snprintf(gDevLast[p], sizeof gDevLast[p], "%s", gDev.dev[gPads[i].dev].id);
    }
    DevUnlock();
    for (i = 0; i < kMaxPads; i++)
        if (gPads[i].id)
            PostPlayer(gPads[i].id, gPads[i].player);   // (only a change reaches the pad: LinkRead)
    for (i = 0; i < kMaxPads; i++)
        if (gPads[i].id && gPads[i].player >= 0)
            NoteFirstPad(i);
}

/** The ePlatDevice of an SDL gamepad type (round K1). */
static int DeviceOfType(SDL_GamepadType type)
{
    switch (type) {
    case SDL_GAMEPAD_TYPE_PS3:
        return kPlatDevicePS3;
    case SDL_GAMEPAD_TYPE_PS4:
        return kPlatDevicePS4;
    case SDL_GAMEPAD_TYPE_PS5:
        return kPlatDevicePS5;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return kPlatDeviceSwitch;
    case SDL_GAMEPAD_TYPE_GAMECUBE:
        return kPlatDeviceGameCube;
    default:                        // Xbox 360 / One, standard, unknown, Steam (Deck, Steam Input)
        return kPlatDeviceXbox;
    }
}

static int KeyboardPlayer(void)
{
    return gKeyboardPlayer - 1;
}

int PlatInputKeyboardPlayer(void)
{
    return gKeyboardPlayer - 1;
}

void PlatInputSetKeyboardPlayer(int player)
{
    int p = player < -1 ? -1 : player >= kPlatInputPlayers ? kPlatInputPlayers - 1 : player;
    DevInit();
    if (p + 1 == gKeyboardPlayer)
        return;
    gKeyboardPlayer = p + 1;            // (read by main's updates: the next one merges the keys there)
    DevLock();
    gDev.keyboard = p;
    gDev.dirty = 1;
    DevUnlock();
    HostLog("input", "keyboard: %s (the Controls page)", p < 0 ? "not used" : p ? "player 2" : "player 1");
}

int PlatInputKeyboardLayout(void)
{
    int layout;
    DevInit();
    DevLock();
    layout = gDev.keyboardLayout;
    DevUnlock();
    return layout;
}

void PlatInputSetKeyboardLayout(int layout)
{
    int l = layout < 0 ? -1 : layout ? 1 : 0, changed;
    DevInit();
    DevLock();
    changed = gDev.keyboardLayout != l;
    gDev.keyboardLayout = l;
    gDev.dirty |= changed;
    DevUnlock();
    if (changed)
        HostLog("input", "keyboard: layout %s", l < 0 ? "not set" : l ? "Pro" : "Default");
}

int PlatInputFaceLabel(int device, int face)
{
    static const SDL_GamepadType kType[] = {
        SDL_GAMEPAD_TYPE_XBOXONE, SDL_GAMEPAD_TYPE_PS3, SDL_GAMEPAD_TYPE_PS4, SDL_GAMEPAD_TYPE_PS5,
        SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO, SDL_GAMEPAD_TYPE_GAMECUBE};
    static const SDL_GamepadButton kFace[4] = {SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST,
                                               SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH};
    int label;
    if (face < 0 || face > 3)
        return 0;
    label = device >= kPlatDeviceXbox && device <= kPlatDeviceGameCube
                ? (int)SDL_GetGamepadButtonLabelForType(kType[device - kPlatDeviceXbox], kFace[face]) : 0;
    return label ? label : FaceLabelTable(device, face);
}

/** Value @p value (0..23) as a keyboard binding's target: a button bit, or an axis and its direction. */
static int ValueTarget(int value, unsigned* button, int* axis, float* dir)
{
    static const signed char kStickAxis[8] = {kAxisRX, kAxisRX, kAxisRY, kAxisRY, kAxisLX, kAxisLX, kAxisLY, kAxisLY};
    *button = 0;
    if (value >= 0 && value < 16) {
        *button = kValueButton[value];
        return 1;
    }
    if (value < 0 || value >= kPlatInputValues)
        return 0;
    *axis = kStickAxis[value - 16];
    *dir = (value & 1) ? 1.0f : -1.0f;      // L R U D: left / up negative
    return 1;
}

/**
 * Round K4: while the keyboard types into the game's on-screen keyboard, the key that does a PS2 button's job there,
 * for the prompts (Enter: Done, Esc: Previous; Shift and Caps Lock type the case the on-screen L1 / R1 pick), or 0.
 */
static int TypingKey(int value)
{
    switch (value) {
    case 8:
        return SDL_SCANCODE_ESCAPE;         // Triangle
    case 10:
        return SDL_SCANCODE_RETURN;         // Cross
    case 12:
        return SDL_SCANCODE_LSHIFT;         // L1
    case 13:
        return SDL_SCANCODE_CAPSLOCK;       // R1
    default:
        return 0;
    }
}

int PlatInputKeysFor(int value, int* keys, int max)
{
    unsigned button;
    int axis = 0, k, n = 0, num, menu = MenuPrompts();
    const sKeyBinding* map = menu ? gMenuKeyMap : gKeyMap;      // round C2: the prompts follow the context
    float dir = 0.0f;
    if (max > 0 && TypingKey(value) && PlatTextEntryActive()) {
        keys[0] = TypingKey(value);
        return 1;
    }
    if (!ValueTarget(value, &button, &axis, &dir))
        return 0;
    SDL_LockSpinlock(&gLock);
    num = menu ? gNumMenuKeys : gNumKeys;
    for (k = 0; k < num && n < max; k++)            // the binding first, then a default's extra keys
        if (button ? map[k].button == button : !map[k].button && map[k].axis == axis && map[k].value == dir)
            keys[n++] = (int)map[k].key;
    SDL_UnlockSpinlock(&gLock);
    return n;
}

/**
 * Round C1 (TODO's semicolon item): the semicolon key's binding name. SDL names it ";", which settings.ini reads as
 * the start of a comment (host/plat/settings.c), so a binding to it came back empty after a restart (the default).
 */
static const char kSemicolonName[] = "Semicolon";

static int ParseKeyName(const char* name)
{
    SDL_Scancode sc;
    if (name && !SDL_strcasecmp(name, kSemicolonName))
        return SDL_SCANCODE_SEMICOLON;
    sc = name && *name ? SDL_GetScancodeFromName(name) : SDL_SCANCODE_UNKNOWN;
    return sc > SDL_SCANCODE_UNKNOWN && sc < SDL_SCANCODE_COUNT ? (int)sc : -1;
}

/** Round C2: the sticks' directions by name, in ePlatPadInput order from kPlatPadLeftXNeg ("+" / "-" on SDL's axis). */
static const char* const kStickDirName[8] = {"-leftx", "+leftx", "-lefty", "+lefty",
                                             "-rightx", "+rightx", "-righty", "+righty"};

static int ParsePadName(const char* name)
{
    SDL_GamepadButton b;
    SDL_GamepadAxis a;
    int k;
    if (!name || !*name)
        return -1;
    for (k = 0; k < 8; k++)             // round C2: a stick's direction
        if (!SDL_strcasecmp(name, kStickDirName[k]))
            return kPlatPadLeftXNeg + k;
    b = SDL_GetGamepadButtonFromString(name);
    if (b > SDL_GAMEPAD_BUTTON_INVALID && b < SDL_GAMEPAD_BUTTON_COUNT)
        return (int)b;
    a = SDL_GetGamepadAxisFromString(name);
    return a == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? kPlatPadLeftTrigger
           : a == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER ? kPlatPadRightTrigger : -1;
}

static int InputName(int family, int input, char* buf, int size)
{
    const char* name = 0;
    if (family == kPlatBindKeys && input == SDL_SCANCODE_SEMICOLON)
        name = kSemicolonName;          // round C1: a name settings.ini keeps
    else if (family == kPlatBindKeys && input > SDL_SCANCODE_UNKNOWN && input < SDL_SCANCODE_COUNT)
        name = SDL_GetScancodeName((SDL_Scancode)input);
    else if (family == kPlatBindPad && input >= 0 && input < SDL_GAMEPAD_BUTTON_COUNT)
        name = SDL_GetGamepadStringForButton((SDL_GamepadButton)input);
    else if (family == kPlatBindPad && (input == kPlatPadLeftTrigger || input == kPlatPadRightTrigger))
        name = SDL_GetGamepadStringForAxis(input == kPlatPadLeftTrigger ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER
                                                                        : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    else if (family == kPlatBindPad && IsStickDir(input))
        name = kStickDirName[input - kPlatPadLeftXNeg];            // round C2
    if (!name || !*name)
        return 0;
    snprintf(buf, size, "%s", name);
    return 1;
}

/** A gamepad input's name on @p device's family: the face buttons by their labels, the others by the family's. */
static const char* PadInputName(int input, int device)
{
    static const char* const kFaceName[] = {"?", "A", "B", "X", "Y", "Cross", "Circle", "Square", "Triangle"};
    static const struct {
        int input;
        const char* name[3];    ///< Xbox (and the others), PlayStation, Switch
    } kNames[] = {
        {kPlatPadBack, {"View", "Share", "-"}},          {kPlatPadGuide, {"Guide", "PS", "Home"}},
        {kPlatPadStart, {"Menu", "Options", "+"}},       {kPlatPadLeftStick, {"LS", "L3", "LS"}},
        {kPlatPadRightStick, {"RS", "R3", "RS"}},        {kPlatPadLeftShoulder, {"LB", "L1", "L"}},
        {kPlatPadRightShoulder, {"RB", "R1", "R"}},      {kPlatPadMisc1, {"Share", "Mic", "Capture"}},
        {SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1, {"P1", "Back R", "SR"}},
        {SDL_GAMEPAD_BUTTON_LEFT_PADDLE1, {"P3", "Back L", "SL"}},
        {SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2, {"P2", "Fn R", "SL"}},
        {SDL_GAMEPAD_BUTTON_LEFT_PADDLE2, {"P4", "Fn L", "SR"}},
        {kPlatPadTouchpad, {"Touchpad", "Touchpad", "Touchpad"}},
        {kPlatPadLeftTrigger, {"LT", "L2", "ZL"}},       {kPlatPadRightTrigger, {"RT", "R2", "ZR"}},
        {kPlatPadDpadUp, {"D-pad up", "D-pad up", "D-pad up"}},              // round C2: the d-pad and the
        {kPlatPadDpadDown, {"D-pad down", "D-pad down", "D-pad down"}},      // sticks' directions (no icons:
        {kPlatPadDpadLeft, {"D-pad left", "D-pad left", "D-pad left"}},      // the atlases have the whole
        {kPlatPadDpadRight, {"D-pad right", "D-pad right", "D-pad right"}},  // d-pad and sticks only)
        {kPlatPadLeftXNeg, {"LS left", "L stick left", "LS left"}},
        {kPlatPadLeftXPos, {"LS right", "L stick right", "LS right"}},
        {kPlatPadLeftYNeg, {"LS up", "L stick up", "LS up"}},
        {kPlatPadLeftYPos, {"LS down", "L stick down", "LS down"}},
        {kPlatPadRightXNeg, {"RS left", "R stick left", "RS left"}},
        {kPlatPadRightXPos, {"RS right", "R stick right", "RS right"}},
        {kPlatPadRightYNeg, {"RS up", "R stick up", "RS up"}},
        {kPlatPadRightYPos, {"RS down", "R stick down", "RS down"}}};
    int family = device == kPlatDevicePS3 || device == kPlatDevicePS4 || device == kPlatDevicePS5 ? 1
                 : device == kPlatDeviceSwitch ? 2 : 0;
    unsigned k;
    if (input >= kPlatPadSouth && input <= kPlatPadNorth) {
        int label = PlatInputFaceLabel(device, input);  // ePlatFace is the SDL order: south, east, west, north
        return kFaceName[label >= 0 && label <= 8 ? label : 0];
    }
    if (input == kPlatPadBack && device == kPlatDevicePS3)
        return "Select";
    if (input == kPlatPadBack && device == kPlatDevicePS5)
        return "Create";
    if (input == kPlatPadStart && device == kPlatDevicePS3)
        return "Start";
    for (k = 0; k < sizeof kNames / sizeof kNames[0]; k++)
        if (kNames[k].input == input)
            return kNames[k].name[family];
    return "?";
}

const char* PlatInputBindName(int family, const char* binding, int device, char* buf, int size)
{
    int input = family == kPlatBindKeys ? ParseKeyName(binding) : ParsePadName(binding);
    const char* name = "?";
    if (input >= 0 && family == kPlatBindKeys)
        name = input == SDL_SCANCODE_RETURN ? "Enter" : SDL_GetScancodeName((SDL_Scancode)input);
    else if (input >= 0)
        name = PadInputName(input, device);
    snprintf(buf, size, "%s", name && *name ? name : "?");
    return buf;
}

int PlatInputPadSource(int value)
{
    int src;
    if (value < 0 || value >= kPlatInputValues)
        return -1;
    SDL_LockSpinlock(&gLock);
    src = MenuPrompts() ? gMenuSource[value] : gPadSource[value];  // round C2: the prompts follow the context
    SDL_UnlockSpinlock(&gLock);
    return src;
}

/**
 * The maps in effect from the settings (input.h): a key per value, then a default's extra keys no binding names; a
 * gamepad input per value (round C2: all 24). classic = 1, an empty or unknown name: the default. Round C2: the menus'
 * maps (CONTROLS.md 3): the fixed menu keys, then the bound keys of the values they leave (not one of theirs); the
 * gamepad by position, Triangle and Circle swapped by menu_back = circle.
 */
static void BuildMaps(void)
{
    sKeyBinding keys[sizeof gKeyMap / sizeof gKeyMap[0]], menuKeys[sizeof gMenuKeyMap / sizeof gMenuKeyMap[0]];
    int pads[kPlatInputValues], menuPads[kPlatInputValues], n = 0, nm = 0, v, k;
    int classic = PlatSettingInt("classic", 0) != 0, circle, scheme = PlatInputKeyScheme();
    unsigned menuValues = 0;
    static unsigned char bound[SDL_SCANCODE_COUNT], menuKey[SDL_SCANCODE_COUNT];
    gClassic = classic;
    circle = CircleBack();
    memset(bound, 0, sizeof bound);
    memset(menuKey, 0, sizeof menuKey);
    for (v = 0; v < kPlatInputValues; v++) {        // round C3: classic = 1 the Classic keys (PlatInputKeyScheme)
        const char* text = classic ? "" : PlatSetting(PlatInputBindKey(kPlatBindKeys, v));
        const char* def = PlatInputKeySchemeDefault(scheme, v);
        int sc = ParseKeyName(text), axis = 0;
        unsigned button;
        float dir = 0.0f;
        if (sc < 0) {
            if (*text)
                HostLog("input", "%s = %s: no such key; the default (%s)", PlatInputBindKey(kPlatBindKeys, v), text,
                        def);
            sc = ParseKeyName(def);
        }
        ValueTarget(v, &button, &axis, &dir);
        keys[n].key = (SDL_Scancode)sc, keys[n].button = button, keys[n].axis = button ? 0 : axis;
        keys[n++].value = button ? 0.0f : dir;
        bound[sc] = 1;
    }
    for (k = 0; k < (int)(sizeof kExtraKeys / sizeof kExtraKeys[0]); k++)
        if (!bound[kExtraKeys[k].key])
            keys[n++] = kExtraKeys[k];
    for (k = 0; k < kNumMenuKeys; k++) {            // round C2: the menus' keys
        menuKeys[nm++] = kMenuKeys[k];
        menuKey[kMenuKeys[k].key] = 1;
        menuValues |= BindingBit(&kMenuKeys[k]);
    }
    for (k = 0; k < kPlatInputValues; k++)          // ... and the bound keys of the values they leave
        if (!(menuValues & BindingBit(&keys[k])) && !menuKey[keys[k].key])
            menuKeys[nm++] = keys[k];
    for (v = 0; v < kPlatInputValues; v++) {
        const char* text = classic ? "" : PlatSetting(PlatInputBindKey(kPlatBindPad, v));
        pads[v] = ParsePadName(text);
        if (pads[v] < 0) {
            if (*text)
                HostLog("input", "%s = %s: no such gamepad input; the default (%s)",
                        PlatInputBindKey(kPlatBindPad, v), text, kBind[v].pad);
            pads[v] = ParsePadName(kBind[v].pad);
        }
        menuPads[v] = MenuSource(v, circle);        // round C2
    }
    SDL_LockSpinlock(&gLock);
    memcpy(gKeyMap, keys, n * sizeof keys[0]);
    gNumKeys = n;
    memcpy(gPadSource, pads, sizeof pads);
    memcpy(gMenuKeyMap, menuKeys, nm * sizeof menuKeys[0]);
    gNumMenuKeys = nm;
    memcpy(gMenuSource, menuPads, sizeof menuPads);
    SDL_UnlockSpinlock(&gLock);
}

/** plat/settings' applier: a binding (or classic) changed. */
static void OnSettingChanged(const char* key, const char* value, void* user)
{
    (void)value;
    (void)user;
    if (!strncmp(key, "key_", 4) || !strncmp(key, "pad_", 4) || !strcmp(key, "classic") || !strcmp(key, "menu_back")
        || !strcmp(key, "keyboard_scheme"))
        BuildMaps();
    if (!strcmp(key, "pad_takeover_ms") && !gDev.classic) {    // round C5
        int ms = PlatSettingInt("pad_takeover_ms", 1000);
        DevLock();
        gDev.takeoverMs = ms > 0 ? ms : 1000;
        DevUnlock();
    }
}

/** Notes the first gamepad (any, and per player) for PlatInputLastDevice before any input. */
static void NoteFirstPad(int slot)
{
    int dev = gPads[slot].device, p = gPads[slot].player;
    if (gFirstPad[0] == kPlatDeviceNone)
        gFirstPad[0] = dev;
    if (p >= 0 && p < kPlatInputPlayers && gFirstPad[1 + p] == kPlatDeviceNone)
        gFirstPad[1 + p] = dev;
}

/** The open gamepad with SDL id @p id, or -1. */
static int PadSlot(SDL_JoystickID id)
{
    int i;
    for (i = 0; i < kMaxPads; i++)
        if (gPads[i].id && gPads[i].id == id)
            return i;
    return -1;
}

/**
 * Round C5: what SDL tells about gamepad @p id before it is opened (no serial: that needs it open). The test switch
 * SSX3_PAD_VIRTUAL_AS_REAL=1 counts SDL's virtual pads as real ones (Valve's VID still virtual): the pads test's
 * stand-ins for a real pad beside Steam Input's.
 */
static void FactsForId(SDL_JoystickID id, PcDevFacts* f)
{
    static int sVirtualAsReal = -1;
    const char* name = SDL_GetGamepadNameForID(id);
    SDL_GUID guid = SDL_GetGamepadGUIDForID(id);
    if (sVirtualAsReal < 0)
        sVirtualAsReal = getenv("SSX3_PAD_VIRTUAL_AS_REAL") && atoi(getenv("SSX3_PAD_VIRTUAL_AS_REAL")) == 1;
    memset(f, 0, sizeof *f);
    f->vid = SDL_GetGamepadVendorForID(id);
    f->pid = SDL_GetGamepadProductForID(id);
    snprintf(f->name, sizeof f->name, "%s", name ? name : "?");
    f->device = DeviceOfType(SDL_GetGamepadTypeForID(id));
    f->realDevice = DeviceOfType(SDL_GetRealGamepadTypeForID(id));
    f->isVirtual = (SDL_IsJoystickVirtual(id) && !sVirtualAsReal) || f->vid == 0x28DE;   // SDL's virtual; Valve's
    switch (guid.data[14]) {        // SDL's driver signature in the GUID ([U] beyond HIDAPI's 'h': CONTROLS.md 6.5)
    case 'h':
        snprintf(f->backend, sizeof f->backend, "HIDAPI");
        break;
    case 'x':
        snprintf(f->backend, sizeof f->backend, "XInput");
        f->xinput = 1;
        break;
    case 'r':
        snprintf(f->backend, sizeof f->backend, "RawInput");
        break;
    case 'w':
        snprintf(f->backend, sizeof f->backend, "WGI");
        break;
    case 'v':
        snprintf(f->backend, sizeof f->backend, "Virtual");
        break;
    default:
        break;
    }
    f->wireless = -1;
}

/** Round C5, the pads thread: gamepads the model declined (Ignored, a used twin's), asked again after a change. */
static struct {
    SDL_JoystickID id;
    unsigned int generation;        ///< the model's at the refusal
} sDeclined[16];
static int sNumDeclined;

static void Decline(SDL_JoystickID id, unsigned int generation)
{
    int i;
    for (i = 0; i < sNumDeclined && sDeclined[i].id != id; i++) {
    }
    if (i == sNumDeclined && sNumDeclined < 16)
        sNumDeclined++;
    if (i < sNumDeclined) {
        sDeclined[i].id = id;
        sDeclined[i].generation = generation;
    }
}

/**
 * Round ST, the pads thread: opens gamepad @p id into a free link (the lock not held while SDL opens it). Round C5:
 * the model is asked first (a controller set to Ignored, or the closed one of a known pair, is not opened), and once
 * open it learns the serial: an Ignored identity or a known pair's closed one is closed again at once.
 */
static void LinkOpen(SDL_JoystickID id)
{
    static SDL_JoystickID sFailed[16];
    static int sFails;
    sPadLink l;
    PcDevFacts facts;
    SDL_PropertiesID props;
    const char* serial;
    int i, free = -1, ok, d;
    unsigned int generation;
    for (i = 0; i < sFails; i++)
        if (sFailed[i] == id)
            return;                 // (tried once: logged, not again each millisecond)
    for (i = 0; i < kMaxPads; i++) {
        if (gLinks[i].id == id)
            return;
        if (!gLinks[i].id && free < 0)
            free = i;
    }
    if (free < 0) {
        HostLog("input", "gamepad %u ignored: %d already open", (unsigned)id, kMaxPads);
        if (sFails < 16)
            sFailed[sFails++] = id;
        return;
    }
    FactsForId(id, &facts);
    DevLock();
    ok = PcDevArrive(&gDev, id, &facts, (long long)SDL_GetTicks());
    generation = gDev.generation;
    DevUnlock();
    if (!ok) {
        Decline(id, generation);
        return;
    }
    memset(&l, 0, sizeof l);
    l.pad = SDL_OpenGamepad(id);
    if (!l.pad) {
        HostLog("input", "SDL_OpenGamepad(%u) failed: %s", (unsigned)id, SDL_GetError());
        if (sFails < 16)
            sFailed[sFails++] = id;
        return;
    }
    serial = SDL_GetGamepadSerial(l.pad);
    snprintf(facts.serial, sizeof facts.serial, "%s", serial ? serial : "");
    facts.isVirtual |= SDL_GetGamepadSteamHandle(l.pad) != 0;
    switch (SDL_GetGamepadConnectionState(l.pad)) {
    case SDL_JOYSTICK_CONNECTION_WIRED:
        facts.wireless = 0;
        break;
    case SDL_JOYSTICK_CONNECTION_WIRELESS:
        facts.wireless = 1;
        break;
    default:
        break;
    }
    DevLock();
    d = PcDevOpened(&gDev, id, &facts, (long long)SDL_GetTicks());
    ok = d >= 0 && !gDev.dev[d].closeAsked;
    if (d >= 0 && !ok)
        PcDevClosed(&gDev, d);
    generation = gDev.generation;
    DevUnlock();
    if (!ok) {
        SDL_CloseGamepad(l.pad);
        if (d < 0)
            HostLog("input", "gamepad \"%s\" ignored: %d controllers known", facts.name, kPcDevMax);
        Decline(id, generation);
        return;
    }
    props = SDL_GetGamepadProperties(l.pad);
    l.id = id;
    l.dev = d;
    l.device = facts.device;
    l.rumble = SDL_GetBooleanProperty(props, SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false);
    snprintf(l.name, sizeof l.name, "%s", facts.name);
    l.player = -1;
    l.playerSent = -2;              // round C5: its light set at the first read (off until it drives a player)
    SDL_LockSpinlock(&gLinkLock);
    gLinks[free] = l;
    SDL_UnlockSpinlock(&gLinkLock);
}

/**
 * Round ST, the pads thread: the links follow SDL's gamepads (new ones opened, gone ones closed). Round C5: a link the
 * model wants closed (set to Ignored, its twin used) is closed, and declined gamepads are asked again whenever the
 * model changed (a twin gone, a setting, a Swap).
 */
static void LinkSync(void)
{
    int i, k, count = 0;
    unsigned int generation;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    for (i = 0; i < kMaxPads; i++) {
        SDL_Gamepad* pad = gLinks[i].pad;
        int present, close;
        if (!gLinks[i].id)
            continue;
        for (k = 0; ids && k < count && ids[k] != gLinks[i].id; k++) {
        }
        present = ids && k < count && SDL_GamepadConnected(pad);
        DevLock();
        close = !present || gDev.dev[gLinks[i].dev].closeAsked;
        if (close && present)
            PcDevClosed(&gDev, gLinks[i].dev);
        else if (close)
            PcDevGone(&gDev, gLinks[i].id);
        if (close && present)
            Decline(gLinks[i].id, gDev.generation);
        DevUnlock();
        if (!close)
            continue;
        SDL_LockSpinlock(&gLinkLock);
        memset(&gLinks[i], 0, sizeof gLinks[i]);
        SDL_UnlockSpinlock(&gLinkLock);
        SDL_CloseGamepad(pad);
    }
    for (i = 0; i < sNumDeclined;) {            // declined ones gone
        for (k = 0; ids && k < count && ids[k] != sDeclined[i].id; k++) {
        }
        if (ids && k < count) {
            i++;
            continue;
        }
        DevLock();
        PcDevGone(&gDev, sDeclined[i].id);
        DevUnlock();
        sDeclined[i] = sDeclined[--sNumDeclined];
    }
    DevLock();
    generation = gDev.generation;
    DevUnlock();
    for (k = 0; ids && k < count; k++) {
        for (i = 0; i < sNumDeclined && sDeclined[i].id != ids[k]; i++) {
        }
        if (i < sNumDeclined && sDeclined[i].generation == generation)
            continue;               // declined, and nothing changed since
        LinkOpen(ids[k]);
    }
    SDL_free(ids);
}

/**
 * Round C5: @p raw's input against @p prev for the model: a button went down (@p press), it or a stick or trigger
 * crossed half way (@p claim: drift never does), a button is down or a stick or trigger is past 25 % (@p activity).
 */
static void RawEvents(const sPadRaw* raw, const sPadRaw* prev, int* press, int* claim, int* activity)
{
    int a;
    *press = (raw->buttons & ~prev->buttons) != 0;
    *claim = *press;
    *activity = raw->buttons != 0;
    for (a = 0; a < SDL_GAMEPAD_AXIS_COUNT; a++) {
        int v = raw->axes[a] < 0 ? -raw->axes[a] : raw->axes[a];
        int was = prev->axes[a] < 0 ? -prev->axes[a] : prev->axes[a];
        *activity |= v > 8192;
        *claim |= v > 16384 && was <= 16384;
    }
}

/**
 * Round ST, the pads thread: each link's inputs read, main's rumble and player light requests sent. Round C5: each
 * read's presses go to the model (the first input, the takeover, Player 2, the twin test), whose decisions are then
 * made; Identify's rumble and blinking light.
 */
static void LinkRead(void)
{
    int i, b, a;
    Uint64 now = SDL_GetTicks();
    for (i = 0; i < kMaxPads; i++) {
        sPadRaw raw;
        sPadLink req;
        int press, claim, activity, phase = -1, identifyRumble = 0;
        if (!gLinks[i].id)
            continue;
        memset(&raw, 0, sizeof raw);
        for (b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; b++)
            if (SDL_GetGamepadButton(gLinks[i].pad, (SDL_GamepadButton)b))
                raw.buttons |= 1ull << b;
        for (a = 0; a < SDL_GAMEPAD_AXIS_COUNT; a++)
            raw.axes[a] = SDL_GetGamepadAxis(gLinks[i].pad, (SDL_GamepadAxis)a);
        RawEvents(&raw, &gLinks[i].prev, &press, &claim, &activity);
        gLinks[i].prev = raw;
        if (gLinks[i].dev == gHoldGuard || (gLinks[i].dev == gHoldDev && gHoldMode == kPlatHoldAll))
            press = claim = 0;          // round C6: the input test's controller claims no player
        else if (gLinks[i].dev == gHoldDev)
            claim = press;              // round C6: held sticks and triggers claim none
        DevLock();
        PcDevInput(&gDev, gLinks[i].dev, (long long)now, press, claim, activity);
        DevUnlock();
        SDL_LockSpinlock(&gLinkLock);
        gLinks[i].raw = raw;
        req = gLinks[i];
        gLinks[i].sent = req.want;
        gLinks[i].playerSent = req.player;
        if (req.identifyUntil && now >= req.identifyUntil) {
            gLinks[i].identifyUntil = 0;
            gLinks[i].sent = req.want - 1;      // Identify over: main's rumble and light again
            gLinks[i].playerSent = -2;
        } else if (req.identifyUntil) {         // Identify: a rumble call every 100 ms, the light blinking at 4 Hz
            phase = (int)((now / 125) % 2);
            identifyRumble = now - gLinks[i].identifyAt >= 100;
            if (identifyRumble)
                gLinks[i].identifyAt = now;
            if (phase == gLinks[i].identifyPhase)
                phase = -1;
            else
                gLinks[i].identifyPhase = phase;
        }
        if (req.buzzUntil && (now >= req.buzzUntil || req.identifyUntil)) {
            gLinks[i].buzzUntil = 0;            // round C6: the test buzz over: main's rumble again
            gLinks[i].sent = req.want - 1;
            req.buzzUntil = 0;
            req.want = gLinks[i].want, req.sent = gLinks[i].sent;
        }
        SDL_UnlockSpinlock(&gLinkLock);
        if (req.buzzUntil) {                    // round C6: the test buzz (one call for its length)
            if (req.buzzLevel) {
                SDL_RumbleGamepad(req.pad, req.buzzLevel, req.buzzLevel, (Uint32)(req.buzzUntil - now));
                SDL_LockSpinlock(&gLinkLock);
                gLinks[i].buzzLevel = 0;        // (sent: the rest of the buzz is SDL's)
                SDL_UnlockSpinlock(&gLinkLock);
            }
            if (req.player != req.playerSent)
                SDL_SetGamepadPlayerIndex(req.pad, req.player);
            continue;
        }
        if (req.identifyUntil && now < req.identifyUntil) {
            if (identifyRumble)
                SDL_RumbleGamepad(req.pad, 0x6000, 0x6000, 150);
            if (phase >= 0)
                SDL_SetGamepadPlayerIndex(req.pad, phase ? 0 : -1);
            continue;
        }
        if (req.want != req.sent)
            SDL_RumbleGamepad(req.pad, req.low, req.high, req.ms);
        if (req.player != req.playerSent)
            SDL_SetGamepadPlayerIndex(req.pad, req.player);
    }
    DevLock();
    PcDevStep(&gDev, (long long)now);
    DevUnlock();
}

void PlatInputControllerIdentify(const char* id)
{
    int d, k;
    DevInit();
    DevLock();
    d = PcDevById(&gDev, id);
    DevUnlock();
    SDL_LockSpinlock(&gLinkLock);
    for (k = 0; d >= 0 && k < kMaxPads; k++)
        if (gLinks[k].id && gLinks[k].dev == d) {
            gLinks[k].identifyUntil = SDL_GetTicks() + 1000;
            gLinks[k].identifyAt = 0;
            gLinks[k].identifyPhase = -1;
        }
    SDL_UnlockSpinlock(&gLinkLock);
}

void PlatInputControllerBuzz(const char* id, int percent)
{
    int d, k;
    percent = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    DevInit();
    DevLock();
    d = PcDevById(&gDev, id);
    DevUnlock();
    SDL_LockSpinlock(&gLinkLock);
    for (k = 0; d >= 0 && percent && k < kMaxPads; k++)
        if (gLinks[k].id && gLinks[k].dev == d) {
            gLinks[k].buzzUntil = SDL_GetTicks() + 500;
            gLinks[k].buzzLevel = (Uint16)(65535 * percent / 100);
        }
    SDL_UnlockSpinlock(&gLinkLock);
}

/**
 * Round ST: the pads thread (see sPadLink): SDL's joystick update (the device detection with it), the links, the
 * inputs, about a thousand times a second.
 */
static int SDLCALL PadThread(void* arg)
{
    (void)arg;
    while (!SDL_GetAtomicInt(&gPadStop)) {
        Uint64 t0 = SDL_GetTicksNS();
        SDL_UpdateJoysticks();
        t0 = SDL_GetTicksNS() - t0;
        if (t0 >= 50000000u)        // a device change's detection: off main now (the log: a stall that used to be)
            HostLog("input", "SDL's joystick update took %.0f ms (a device change; the pads thread's)", t0 / 1e6);
        LinkSync();
        LinkRead();
        SDL_DelayNS(1000000);           // (a sleep: SDL_DelayPrecise spins the last millisecond)
    }
    return 0;
}

/** At exit: the pads thread stops before the process tears SDL down. */
static void StopPadThread(void)
{
    if (!gPadThread)
        return;
    SDL_SetAtomicInt(&gPadStop, 1);
    SDL_WaitThread(gPadThread, NULL);
    gPadThread = NULL;
}

/**
 * Round ST, main: its gamepads follow the links (@p links, a copy): a new one is connected (logged), a gone one
 * removed; each one's inputs copied. Round C5: the players come from the model (SyncPlayers).
 */
static void FollowLinks(const sPadLink* links)
{
    int i, k;
    for (i = 0; i < kMaxPads; i++) {
        if (!gPads[i].id)
            continue;
        for (k = 0; k < kMaxPads && links[k].id != gPads[i].id; k++) {
        }
        if (k < kMaxPads) {
            gPads[i].raw = links[k].raw;
            continue;
        }
        HostLog("input", "gamepad removed: \"%s\"%s", gPads[i].name,
                gPads[i].player >= 0 ? " (it drove a player)" : "");
        memset(&gPads[i], 0, sizeof gPads[i]);
    }
    for (k = 0; k < kMaxPads; k++) {
        int slot = -1;
        if (!links[k].id || PadSlot(links[k].id) >= 0)
            continue;
        for (i = 0; i < kMaxPads && slot < 0; i++)
            if (!gPads[i].id)
                slot = i;
        if (slot < 0)
            break;
        memset(&gPads[slot], 0, sizeof gPads[slot]);
        gPads[slot].id = links[k].id;
        gPads[slot].player = -1;
        gPads[slot].device = links[k].device;
        gPads[slot].dev = links[k].dev;
        gPads[slot].raw = links[k].raw;
        snprintf(gPads[slot].name, sizeof gPads[slot].name, "%s", links[k].name);
        HostLog("input", "gamepad connected: \"%s\"%s", gPads[slot].name, links[k].rumble ? " (rumble)" : "");
        NoteFirstPad(slot);
    }
    SyncPlayers();
}

/** Round ST, main: the links copied (@p links) and main's gamepads following them. */
static void ReadLinks(sPadLink* links)
{
    SDL_LockSpinlock(&gLinkLock);
    memcpy(links, gLinks, sizeof gLinks);
    SDL_UnlockSpinlock(&gLinkLock);
    FollowLinks(links);
}

/**
 * Round C5 (CONTROLS.md 6.5): SDL's gamepad hints from the settings, before its gamepad subsystem starts:
 * pad_enhanced_reports (auto: SDL switches a PlayStation / Switch pad to its enhanced reports only when a feature
 * needs them, so another program reading the pad keeps working), pad_switch_driver (off: SDL's HIDAPI Switch driver
 * not used), pad_backends (wgi, rawinput: those back ends on), and the VID / PID pairs of controllers set to Ignored
 * (SDL never opens them).
 */
static void SdlPadHints(void)
{
    char ignore[512];
    const char* enhanced = PlatSetting("pad_enhanced_reports");
    const char* sw = PlatSetting("pad_switch_driver");
    const char* backends = PlatSetting("pad_backends");
    if (!strcmp(enhanced, "auto") || !strcmp(enhanced, "0") || !strcmp(enhanced, "1"))
        SDL_SetHint(SDL_HINT_JOYSTICK_ENHANCED_REPORTS, enhanced);
    else
        HostLog("input", "pad_enhanced_reports = %s: not auto, 1 or 0 (SDL's default)", enhanced);
    if (!strcmp(sw, "off"))
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH, "0");
    if (strstr(backends, "wgi"))
        SDL_SetHint(SDL_HINT_JOYSTICK_WGI, "1");
    if (strstr(backends, "rawinput"))
        SDL_SetHint(SDL_HINT_JOYSTICK_RAWINPUT, "1");
    DevLock();
    PcDevIgnoreHint(&gDev, ignore, sizeof ignore);
    DevUnlock();
    if (ignore[0])
        SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES, ignore);
    HostLog("input", "SDL pads: enhanced reports %s, Switch driver %s, back ends +%s, ignored [%s]", enhanced,
            strcmp(sw, "off") ? "hidapi" : "off", backends[0] ? backends : "none", ignore);
}

// ---- round C6: test gamepads (SSX3_PAD_FAKE, SSX3_PAD_FAKE_SCRIPT) ----------------------------------------------------
// A test switch for the Controls page's frames and the input test's scripted pass: SSX3_PAD_FAKE=xbox,ps5,switch
// attaches SDL virtual gamepads of those types (xbox, ps4, ps5, switch, steam: Steam Input's virtual pad) at start;
// SSX3_PAD_FAKE_SCRIPT drives them by pad frame: ENTRY[,ENTRY...], ENTRY := PAD:FROM[-TO]:ITEM[+ITEM...] (PAD the
// fake pad's index, TO a frame or +count as in SSX3_PAD_SCRIPT), ITEM := an SDL gamepad button name (a, b, x, y,
// back, start, leftshoulder, dpup ...) | an axis=value (leftx, lefty, rightx, righty in -1..1; lefttrigger,
// righttrigger in 0..1). With SSX3_PAD_VIRTUAL_AS_REAL=1 they count as real pads (Steam's VID stays virtual). Never
// set in play.

enum { kMaxFake = 4, kMaxFakeEntries = 96 };

/** A fake pad's script entry. */
typedef struct {
    int pad, from, to;
    Uint64 buttons;
    unsigned axisMask;              ///< bit a: axis a set (SDL_GamepadAxis)
    float axis[SDL_GAMEPAD_AXIS_COUNT];
} sFakeEntry;

static struct {
    SDL_JoystickID id;
    SDL_Joystick* js;
    Uint64 buttons;
    Sint16 axes[SDL_GAMEPAD_AXIS_COUNT];
} gFake[kMaxFake];
static int gNumFake, gFakeTried;
static sFakeEntry gFakeScript[kMaxFakeEntries];
static int gNumFakeEntries;

/** A virtual trigger's joystick value for level @p t (0..1): SDL maps the joystick's -32768..32767 to 0..32767. */
static Sint16 FakeTrigger(float t)
{
    return (Sint16)(-32768 + (int)(65535.0f * Clamp01(t)));
}

/** Parses SSX3_PAD_FAKE_SCRIPT (logged when an entry does not parse). */
static void FakeParse(const char* text)
{
    while (text && *text && gNumFakeEntries < kMaxFakeEntries) {
        sFakeEntry* e = &gFakeScript[gNumFakeEntries];
        const char* end = strchr(text, ',');
        char buf[256], *items, *tok, *save = 0;
        int len = end ? (int)(end - text) : (int)strlen(text), ok = 1;
        snprintf(buf, sizeof buf, "%.*s", len < 255 ? len : 255, text);
        text = end ? end + 1 : 0;
        memset(e, 0, sizeof *e);
        items = strchr(buf, ':') ? strchr(strchr(buf, ':') + 1, ':') : 0;
        if (!items || sscanf(buf, "%d:%d", &e->pad, &e->from) != 2) {
            HostLog("input", "SSX3_PAD_FAKE_SCRIPT: cannot read \"%s\"", buf);
            continue;
        }
        *items++ = 0;
        e->to = e->from;
        if (strchr(buf, '-'))
            e->to = strchr(buf, '-')[1] == '+' ? e->from + atoi(strchr(buf, '-') + 2) - 1 : atoi(strchr(buf, '-') + 1);
        for (tok = SDL_strtok_r(items, "+", &save); tok; tok = SDL_strtok_r(0, "+", &save)) {
            char* eq = strchr(tok, '=');
            if (eq) {
                SDL_GamepadAxis a;
                *eq = 0;
                a = SDL_GetGamepadAxisFromString(tok);
                if (a == SDL_GAMEPAD_AXIS_INVALID)
                    ok = 0;
                else
                    e->axisMask |= 1u << a, e->axis[a] = strtof(eq + 1, 0);
            } else {
                SDL_GamepadButton b = SDL_GetGamepadButtonFromString(tok);
                if (b == SDL_GAMEPAD_BUTTON_INVALID)
                    ok = 0;
                else
                    e->buttons |= 1ull << b;
            }
        }
        if (!ok || e->pad < 0 || e->pad >= kMaxFake)
            HostLog("input", "SSX3_PAD_FAKE_SCRIPT: cannot read an item of entry %d", gNumFakeEntries);
        else
            gNumFakeEntries++;
    }
}

/** Attaches SSX3_PAD_FAKE's pads (main, after the gamepad subsystem starts). */
static void FakeAttach(void)
{
    static const struct {
        const char* type;
        Uint16 vid, pid;
        const char* name;
    } kTypes[] = {{"xbox", 0x045E, 0x0B12, "Xbox Wireless Controller"},
                  {"ps4", 0x054C, 0x09CC, "DUALSHOCK 4 Wireless Controller"},
                  {"ps5", 0x054C, 0x0CE6, "DualSense Wireless Controller"},
                  {"switch", 0x057E, 0x2009, "Pro Controller"},
                  {"steam", 0x28DE, 0x11FF, "Steam Virtual Gamepad"}};
    const char* list = getenv("SSX3_PAD_FAKE");
    char buf[128], *tok, *save = 0;
    if (!list || !*list)
        return;
    // SDL drops a pad's presses while no window of ours has the focus; a test's window is hidden (SSX3_HIDDEN)
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    snprintf(buf, sizeof buf, "%s", list);
    for (tok = SDL_strtok_r(buf, ",", &save); tok && gNumFake < kMaxFake; tok = SDL_strtok_r(0, ",", &save)) {
        unsigned t;
        int a;
        for (t = 0; t < sizeof kTypes / sizeof kTypes[0] && strcmp(kTypes[t].type, tok); t++) {
        }
        if (t == sizeof kTypes / sizeof kTypes[0]) {
            HostLog("input", "SSX3_PAD_FAKE: no type \"%s\" (xbox, ps4, ps5, switch, steam)", tok);
            continue;
        }
        SDL_VirtualJoystickDesc d;
        SDL_INIT_INTERFACE(&d);
        d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        d.vendor_id = kTypes[t].vid;
        d.product_id = kTypes[t].pid;
        d.naxes = SDL_GAMEPAD_AXIS_COUNT;
        d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        d.name = kTypes[t].name;
        gFake[gNumFake].id = SDL_AttachVirtualJoystick(&d);
        gFake[gNumFake].js = gFake[gNumFake].id ? SDL_OpenJoystick(gFake[gNumFake].id) : 0;
        if (!gFake[gNumFake].js) {
            HostLog("input", "SSX3_PAD_FAKE: %s not attached: %s", tok, SDL_GetError());
            continue;
        }
        for (a = 0; a < SDL_GAMEPAD_AXIS_COUNT; a++)
            gFake[gNumFake].axes[a] = a >= SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? FakeTrigger(0.0f) : 0;
        for (a = SDL_GAMEPAD_AXIS_LEFT_TRIGGER; a < SDL_GAMEPAD_AXIS_COUNT; a++)
            SDL_SetJoystickVirtualAxis(gFake[gNumFake].js, a, gFake[gNumFake].axes[a]);
        HostLog("input", "test gamepad %d: %s (%04X:%04X)", gNumFake, kTypes[t].name, kTypes[t].vid, kTypes[t].pid);
        gNumFake++;
    }
    FakeParse(getenv("SSX3_PAD_FAKE_SCRIPT"));
    if (gNumFakeEntries)
        HostLog("input", "SSX3_PAD_FAKE_SCRIPT: %d entries", gNumFakeEntries);
}

/** The fake pads' state at the pad frame now (main, each update): the entries covering it, set where it changed. */
static void FakeStep(void)
{
    int f, k, a, frame = gFrame;
    for (f = 0; f < gNumFake; f++) {
        Uint64 buttons = 0;
        Sint16 axes[SDL_GAMEPAD_AXIS_COUNT];
        for (a = 0; a < SDL_GAMEPAD_AXIS_COUNT; a++)
            axes[a] = a >= SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? FakeTrigger(0.0f) : 0;
        for (k = 0; k < gNumFakeEntries; k++) {
            const sFakeEntry* e = &gFakeScript[k];
            if (e->pad != f || frame < e->from || frame > e->to)
                continue;
            buttons |= e->buttons;
            for (a = 0; a < SDL_GAMEPAD_AXIS_COUNT; a++)
                if (e->axisMask >> a & 1u)
                    axes[a] = a >= SDL_GAMEPAD_AXIS_LEFT_TRIGGER
                                  ? FakeTrigger(e->axis[a])
                                  : (Sint16)(32767.0f * (e->axis[a] < -1.0f ? -1.0f : e->axis[a] > 1.0f ? 1.0f : e->axis[a]));
        }
        if (buttons != gFake[f].buttons)
            HostLog("input", "test gamepad %d: pad frame %d, buttons %llx", f, frame, (unsigned long long)buttons);
        for (k = 0; k < SDL_GAMEPAD_BUTTON_COUNT; k++)
            if (((buttons ^ gFake[f].buttons) >> k) & 1u)
                SDL_SetJoystickVirtualButton(gFake[f].js, k, (buttons >> k) & 1u);
        for (a = 0; a < SDL_GAMEPAD_AXIS_COUNT; a++)
            if (axes[a] != gFake[f].axes[a])
                SDL_SetJoystickVirtualAxis(gFake[f].js, a, axes[a]);
        gFake[f].buttons = buttons;
        memcpy(gFake[f].axes, axes, sizeof axes);
    }
}

void PlatInputSdlInit(void)
{
    const char* kb = getenv("SSX3_KEYBOARD");
    const char* dz = getenv("SSX3_PAD_DEADZONE");
    const char* rumble = getenv("SSX3_RUMBLE");
    sPadLink links[kMaxPads];
    int i, count = 0;

    if (gSdl)
        return;
    BuildMaps();                    // round K2: the bindings, and again at each change
    PlatSettingsOnChange("", OnSettingChanged, 0);
    DevInit();                      // round C5: the controllers' model and controllers.ini
    gKeyboardPlayer = kb && *kb ? atoi(kb) : gDev.keyboard + 1;
    if (gKeyboardPlayer < 0 || gKeyboardPlayer > kPlatInputPlayers)
        gKeyboardPlayer = 1;
    DevLock();
    gDev.keyboard = gKeyboardPlayer - 1;
    DevUnlock();
    if (dz && *dz) {
        gDeadZone = strtof(dz, 0) < 0.0f ? 0.0f : strtof(dz, 0) > 0.9f ? 0.9f : strtof(dz, 0);
        gDeadZoneForced = 1;
    }
    if (rumble && *rumble)
        gRumbleScale = Clamp01(strtof(rumble, 0));
    // round ST: SDL's event pump does not update the joysticks (their device detection stalled main); the pads
    // thread does (PadThread)
    SDL_SetHint(SDL_HINT_AUTO_UPDATE_JOYSTICKS, "0");
    SdlPadHints();
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        HostLog("input", "SDL_InitSubSystem(gamepad) failed: %s (keyboard and script only)", SDL_GetError());
        return;
    }
    gSdl = 1;
    SDL_UpdateJoysticks();          // round ST: the pads connected now, opened here (main, at start), then the thread
    LinkSync();
    ReadLinks(links);
    for (i = 0; i < kMaxPads; i++)
        count += links[i].id != 0;
    HostLog("input", "SDL gamepads: %d connected; keyboard: %s; sticks %s; rumble %.2f; takeover after %d ms", count,
            gKeyboardPlayer ? (gKeyboardPlayer == 1 ? "player 1" : "player 2") : "off",
            gDeadZoneForced ? "radial (SSX3_PAD_DEADZONE)" : "per controller (default the PS2's curve)", gRumbleScale,
            gDev.takeoverMs);
    gPadThread = SDL_CreateThread(PadThread, "pads", NULL);
    if (gPadThread)
        atexit(StopPadThread);
    else                            // no thread: SDL's event pump updates the joysticks (the stalls come back)
        HostLog("input", "the pads thread could not start: %s (SDL's event pump updates the pads)", SDL_GetError());
}

/** Round P1: an SDL input event's timestamp (SDL_GetTicksNS time) as HostMonotonicNs time, to plat/perf. */
static void NoteInputEvent(Uint64 timestamp)
{
    Uint64 sdlNow = SDL_GetTicksNS();
    unsigned long long now = HostMonotonicNs();
    Uint64 age = timestamp && timestamp <= sdlNow ? sdlNow - timestamp : 0;
    PlatPerfInputEvent(age < now ? now - age : now);
}

int PlatInputSdlEvent(const void* sdlEvent)
{
    const SDL_Event* e = (const SDL_Event*)sdlEvent;
    if ((e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) || e->type == SDL_EVENT_KEY_UP
        || e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->type == SDL_EVENT_GAMEPAD_BUTTON_UP
        || (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && (e->gaxis.value > 8192 || e->gaxis.value < -8192)))
        NoteInputEvent(e->common.timestamp);
    switch (e->type) {
    case SDL_EVENT_GAMEPAD_ADDED:
    case SDL_EVENT_GAMEPAD_REMOVED:
        return 1;                   // round ST: the pads thread opens and closes them (FollowLinks: main's view)
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (e->key.scancode > SDL_SCANCODE_UNKNOWN && e->key.scancode < SDL_SCANCODE_COUNT) {
            gKeyDown[e->key.scancode] = e->type == SDL_EVENT_KEY_DOWN;
            if (e->type == SDL_EVENT_KEY_UP)
                gKeyHeldBack[e->key.scancode] = 0;
        }
        if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && gKeyboardPlayer)
            NoteDevice(KeyboardPlayer(), kPlatDeviceKeyboard);
        if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat)
            CapturePress(kPlatBindKeys, (int)e->key.scancode);
        if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && e->key.scancode > SDL_SCANCODE_UNKNOWN
            && e->key.scancode < SDL_SCANCODE_COUNT)
            __atomic_add_fetch(&gKeyPress[e->key.scancode], 1, __ATOMIC_RELAXED);    // round FCAM
        return 1;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
        int slot = PadSlot(e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ? e->gbutton.which : e->gaxis.which);
        if (slot >= 0 && (gPads[slot].dev == gHoldGuard
                          || (gPads[slot].dev == gHoldDev && gHoldMode == kPlatHoldAll)))
            return 0;                   // round C6: the input test's controller
        if (slot >= 0 && (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->gaxis.value > 16384
                          || e->gaxis.value < -16384))
            NoteDevice(gPads[slot].player, gPads[slot].device);
        if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
            CapturePress(kPlatBindPad, e->gbutton.button);
        else if (e->gaxis.value > 16384 && (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER
                                            || e->gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER))
            CapturePress(kPlatBindPad, e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? kPlatPadLeftTrigger
                                                                                      : kPlatPadRightTrigger);
        else if ((e->gaxis.value > 16384 || e->gaxis.value < -16384) && e->gaxis.axis <= SDL_GAMEPAD_AXIS_RIGHTY)
            CapturePress(kPlatBindPad, kPlatPadLeftXNeg + 2 * e->gaxis.axis + (e->gaxis.value > 0));   // round C2
        return 0;
    }
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        memset(gKeyDown, 0, sizeof gKeyDown);
        memset(gKeyHeldBack, 0, sizeof gKeyHeldBack);
        return 0;                   // plat/window logs it
    default:
        return 0;
    }
}

void PlatInputReleaseKeys(void)
{
    memset(gKeyDown, 0, sizeof gKeyDown);
    memset(gKeyHeldBack, 0, sizeof gKeyHeldBack);
}

int PlatInputKeyDown(int scancode)
{
    return scancode > SDL_SCANCODE_UNKNOWN && scancode < SDL_SCANCODE_COUNT && gKeyDown[scancode];
}

int PlatInputKeyTake(int scancode)
{
    if (scancode <= SDL_SCANCODE_UNKNOWN || scancode >= SDL_SCANCODE_COUNT)
        return 0;
    return __atomic_exchange_n(&gKeyPress[scancode], 0, __ATOMIC_RELAXED);
}

static void KeyPressesClear(void)
{
    int k;
    for (k = 0; k < SDL_SCANCODE_COUNT; k++)
        __atomic_store_n(&gKeyPress[k], 0, __ATOMIC_RELAXED);
}

void PlatInputKeyTest(int on)
{
    __atomic_store_n(&gKeyTest, on != 0, __ATOMIC_RELAXED);
    HostLog("input", "key test %s", on ? "on: every key held back from the pads" : "off (keys held stay idle)");
}

int PlatInputKeysDown(int* scancodes, int max)
{
    int k, n = 0;
    for (k = SDL_SCANCODE_UNKNOWN + 1; k < SDL_SCANCODE_COUNT && n < max; k++)
        if (gKeyDown[k])
            scancodes[n++] = k;
    return n;
}

const char* PlatInputKeyLabel(int scancode, char* buf, int size)
{
    char name[64];
    if (!InputName(kPlatBindKeys, scancode, name, sizeof name))
        snprintf(name, sizeof name, "?");
    return PlatInputBindName(kPlatBindKeys, name, kPlatDeviceKeyboard, buf, size);
}

static int FreeCamLive(sPadState* st)
{
    int on;
    SDL_LockSpinlock(&gLock);
    *st = gFreeLive;
    on = gFreeLiveOn;
    SDL_UnlockSpinlock(&gLock);
    return on;
}

/** A stick pair (SDL's -32768..32767) through the radial dead zone, rescaled so its edge reads 0. */
static void ReadStick(const sPadRaw* pad, SDL_GamepadAxis ax, SDL_GamepadAxis ay, float* x, float* y)
{
    float fx = pad->axes[ax] / 32767.0f;
    float fy = pad->axes[ay] / 32767.0f;
    float m = sqrtf(fx * fx + fy * fy);
    float k;
    if (m <= gDeadZone) {
        *x = *y = 0.0f;
        return;
    }
    k = (m > 1.0f ? 1.0f : (m - gDeadZone) / (1.0f - gDeadZone)) / m;
    *x = fx * k < -1.0f ? -1.0f : fx * k > 1.0f ? 1.0f : fx * k;
    *y = fy * k < -1.0f ? -1.0f : fy * k > 1.0f ? 1.0f : fy * k;
}

/** A trigger (0..32767) through its dead zone, rescaled to 0..1. */
static float ReadTrigger(const sPadRaw* pad, SDL_GamepadAxis axis)
{
    float v = pad->axes[axis] / 32767.0f, dz = kTriggerDeadZone / 255.0f;
    return v <= dz ? 0.0f : Clamp01((v - dz) / (1.0f - dz));
}

/** Round ST: whether button @p b of @p pad is down. */
static int RawButton(const sPadRaw* pad, int b)
{
    return (int)((pad->buttons >> b) & 1u);
}

/**
 * Round FCAM: @p pad's inputs by position into @p st, the default layout whatever the bindings (the free camera's
 * controls are fixed): the face buttons, shoulders, stick clicks, Back (and the touchpad) as Select, Start, the d-pad,
 * the sticks through the dead zone and the triggers' pressures.
 */
static void PadByPosition(const sPadRaw* pad, sPadState* st)
{
    static const struct {
        SDL_GamepadButton button;
        unsigned bit;
    } kMap[] = {
        {SDL_GAMEPAD_BUTTON_SOUTH, kBtnCross},         {SDL_GAMEPAD_BUTTON_EAST, kBtnCircle},
        {SDL_GAMEPAD_BUTTON_WEST, kBtnSquare},         {SDL_GAMEPAD_BUTTON_NORTH, kBtnTriangle},
        {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, kBtnL1},    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, kBtnR1},
        {SDL_GAMEPAD_BUTTON_LEFT_STICK, kBtnL3},       {SDL_GAMEPAD_BUTTON_RIGHT_STICK, kBtnR3},
        {SDL_GAMEPAD_BUTTON_BACK, kBtnSelect},         {SDL_GAMEPAD_BUTTON_TOUCHPAD, kBtnSelect},
        {SDL_GAMEPAD_BUTTON_START, kBtnStart},         {SDL_GAMEPAD_BUTTON_DPAD_UP, kBtnUp},
        {SDL_GAMEPAD_BUTTON_DPAD_DOWN, kBtnDown},      {SDL_GAMEPAD_BUTTON_DPAD_LEFT, kBtnLeft},
        {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, kBtnRight},
    };
    unsigned k;
    memset(st, 0, sizeof *st);
    for (k = 0; k < sizeof kMap / sizeof kMap[0]; k++)
        if (RawButton(pad, kMap[k].button))
            st->buttons |= kMap[k].bit;
    ReadStick(pad, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, &st->axis[kAxisLX], &st->axis[kAxisLY]);
    ReadStick(pad, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, &st->axis[kAxisRX], &st->axis[kAxisRY]);
    st->axis[kAxisL2] = ReadTrigger(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    st->axis[kAxisR2] = ReadTrigger(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
}

/**
 * Asks for @p pad's motor levels when they changed, and renews a running rumble before it times out (round ST: the
 * pads thread sends them, LinkRead).
 */
static void Rumble(sPad* pad, float big, float small)
{
    int k;
    Uint16 low = 0, high = 0;
    Uint64 now = SDL_GetTicks();
    float scale = gRumbleScale * pad->set.vibration / 100.0f;     // round C5: the controller's Vibration
    if (big > 0.0f)                 // the PS2's big motor: speed 50..255 for a level above 0
        low = (Uint16)(Clamp01((50.0f + 205.0f * Clamp01(big)) / 255.0f) * scale * 65535.0f);
    if (small > 0.0f)               // the small motor: on / off
        high = (Uint16)(scale * 65535.0f);
    if (low == pad->rumbleLow && high == pad->rumbleHigh && (!(low | high) || now - pad->rumbleAt < kRumbleRenewMs))
        return;
    SDL_LockSpinlock(&gLinkLock);
    for (k = 0; k < kMaxPads; k++)
        if (gLinks[k].id == pad->id) {
            gLinks[k].low = low;
            gLinks[k].high = high;
            gLinks[k].ms = (low | high) ? kRumbleMs : 0;
            gLinks[k].want++;
        }
    SDL_UnlockSpinlock(&gLinkLock);
    pad->rumbleLow = low;
    pad->rumbleHigh = high;
    pad->rumbleAt = now;
}

/**
 * Round C5 (CONTROLS.md section 7): @p pad's sticks into @p st through its stick response: the PS2's curve per axis
 * (the default), or Radial with its dead zones and outer edge; SSX3_PAD_DEADZONE forces Radial at that size.
 */
static void PadSticks(const sPad* pad, sPadState* st)
{
    const PcDevSettings* c = &pad->set;
    const Sint16* a = pad->raw.axes;
    if (gDeadZoneForced) {
        ReadStick(&pad->raw, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, &st->axis[kAxisLX], &st->axis[kAxisLY]);
        ReadStick(&pad->raw, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, &st->axis[kAxisRX],
                  &st->axis[kAxisRY]);
    } else if (c->stick == kPcDevStickRadial) {
        PcDevStickRadial(a[SDL_GAMEPAD_AXIS_LEFTX], a[SDL_GAMEPAD_AXIS_LEFTY], c->lsDeadzone / 100.0f,
                         c->stickOuter / 100.0f, &st->axis[kAxisLX], &st->axis[kAxisLY]);
        PcDevStickRadial(a[SDL_GAMEPAD_AXIS_RIGHTX], a[SDL_GAMEPAD_AXIS_RIGHTY], c->rsDeadzone / 100.0f,
                         c->stickOuter / 100.0f, &st->axis[kAxisRX], &st->axis[kAxisRY]);
    } else {
        PcDevStickPs2(a[SDL_GAMEPAD_AXIS_LEFTX], a[SDL_GAMEPAD_AXIS_LEFTY], &st->axis[kAxisLX], &st->axis[kAxisLY]);
        PcDevStickPs2(a[SDL_GAMEPAD_AXIS_RIGHTX], a[SDL_GAMEPAD_AXIS_RIGHTY], &st->axis[kAxisRX], &st->axis[kAxisRY]);
    }
}

/**
 * Round C5: @p pad's triggers (L2, R2 into @p level) through its press points, release and mode, once per update
 * (Rapid and the release keep state). The defaults: today's 30 / 255 dead zone, rescaled.
 */
static void PadTriggers(sPad* pad, float* level)
{
    const PcDevSettings* c = &pad->set;
    level[0] = PcDevTriggerRead(&pad->trig[0], pad->raw.axes[SDL_GAMEPAD_AXIS_LEFT_TRIGGER], c->l2Press,
                                c->triggerRelease, c->triggerMode);
    level[1] = PcDevTriggerRead(&pad->trig[1], pad->raw.axes[SDL_GAMEPAD_AXIS_RIGHT_TRIGGER], c->r2Press,
                                c->triggerRelease, c->triggerMode);
}

/**
 * A gamepad input's level (ePlatPadInput): a button 0 / 1, a trigger 0..1 past its press point (@p trig: L2, R2), a
 * stick direction (round C2) its half-axis 0..1 past the stick's dead zone (@p sticks: kAxisLX .. kAxisRY, PadSticks).
 */
static float PadLevel(const sPadRaw* pad, int input, const float* trig, const float* sticks)
{
    if (IsTrigger(input))
        return trig[input == kPlatPadRightTrigger];
    if (IsStickDir(input)) {
        int k = input - kPlatPadLeftXNeg;
        return Clamp01((k & 1) ? sticks[k >> 1] : -sticks[k >> 1]);
    }
    return input >= 0 && input < SDL_GAMEPAD_BUTTON_COUNT && RawButton(pad, input);
}

/**
 * @p pad's 24 values through the binding table @p source (gPadSource, or the menus' gMenuSource; ePlatPadInput per
 * value) into @p st (CONTROLS.md 2). A button value: a button presses it; a trigger is the analog pressure for L2 /
 * R2, else a press past half way; a stick direction its level (the PS2's pressure buttons). A stick half-axis: a
 * button or a trigger past half way 1, a stick direction its level; each axis is its positive half minus its negative
 * one. The touchpad is Select while no binding names it. @p trig: the triggers' levels (L2, R2; PadTriggers),
 * @p sticks: the axes through the stick response (kAxisLX .. kAxisRY; PadSticks). The defaults give today's state
 * exactly. @return 1 when an input is down (a button, a trigger, a stick past half way: a capture's release)
 */
static int PadBound(const sPadRaw* pad, const int* source, const float* trig, const float* sticks, sPadState* st)
{
    float half[8] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    int v, a, touchpadBound = 0;
    for (v = 0; v < kPlatInputValues; v++) {
        const int src = source[v];
        float level = src >= 0 ? PadLevel(pad, src, trig, sticks) : 0.0f;
        touchpadBound |= src == kPlatPadTouchpad;
        if (level <= 0.0f)
            continue;
        if (IsTrigger(src) && !(v == 14 || v == 15))
            level = level > 0.5f ? 1.0f : 0.0f;     // a trigger as a button (K2's rule)
        if (v >= 16)
            half[v - 16] = level;
        else if ((v == 14 || v == 15) && (IsTrigger(src) || IsStickDir(src)))
            st->axis[v == 14 ? kAxisL2 : kAxisR2] = level;
        else if (IsStickDir(src))
            st->press[v] = level;
        else if (level > 0.0f)
            st->buttons |= kValueButton[v];
    }
    for (a = kAxisLX; a <= kAxisRY; a++) {
        const float m = half[kHalfAxis[a][1] - 16] - half[kHalfAxis[a][0] - 16];
        if (fabsf(m) > fabsf(st->axis[a]))
            st->axis[a] = m;
    }
    if (!touchpadBound && RawButton(pad, SDL_GAMEPAD_BUTTON_TOUCHPAD))
        st->buttons |= kBtnSelect;
    if (pad->buttons != 0 || trig[0] > 0.0f || trig[1] > 0.0f)
        return 1;
    for (a = kAxisLX; a <= kAxisRY; a++)
        if (fabsf(sticks[a]) > 0.5f)
            return 1;
    return 0;
}

int PlatInputControllerRaw(const char* id, sPlatPadRaw* out)
{
    int d, k, found = 0;
    memset(out, 0, sizeof *out);
    if (!gSdl || !id || !*id)
        return 0;
    DevInit();
    DevLock();
    d = PcDevById(&gDev, id);
    DevUnlock();
    SDL_LockSpinlock(&gLinkLock);
    for (k = 0; d >= 0 && k < kMaxPads && !found; k++)
        if (gLinks[k].id && gLinks[k].dev == d) {
            int a;
            out->buttons = gLinks[k].raw.buttons;
            for (a = 0; a < 6 && a < SDL_GAMEPAD_AXIS_COUNT; a++)
                out->axes[a] = gLinks[k].raw.axes[a];
            found = 1;
        }
    SDL_UnlockSpinlock(&gLinkLock);
    return found;
}

void PlatInputPadValues(const sPlatPadRaw* raw, const float* trig, const float* sticks, float* out)
{
    int source[kPlatInputValues], a;
    sPadRaw pad;
    sPadState st;
    memset(&pad, 0, sizeof pad);
    pad.buttons = raw->buttons;
    for (a = 0; a < 6 && a < SDL_GAMEPAD_AXIS_COUNT; a++)
        pad.axes[a] = raw->axes[a];
    SDL_LockSpinlock(&gLock);
    memcpy(source, gPadSource, sizeof source);
    SDL_UnlockSpinlock(&gLock);
    memset(&st, 0, sizeof st);
    PadBound(&pad, source, trig, sticks, &st);
    StateToValues(&st, out);
}

/** Round C6: whether @p pad is at rest (no button, the triggers under their press points, the sticks under half). */
static int PadAtRest(const sPad* pad, const float* trig)
{
    int a;
    if (pad->raw.buttons || trig[0] > 0.0f || trig[1] > 0.0f)
        return 0;
    for (a = SDL_GAMEPAD_AXIS_LEFTX; a <= SDL_GAMEPAD_AXIS_RIGHTY; a++)
        if (pad->raw.axes[a] > 16384 || pad->raw.axes[a] < -16384)
            return 0;
    return 1;
}

void PlatInputSdlUpdate(void)
{
    sPadState live[kPlatInputPlayers], pads[kPlatInputPlayers];    // round C1: pads, the gamepads alone
    sPadState menu[kPlatInputPlayers];                              // round C2: as the menus read them
    unsigned keyBits[kPlatInputPlayers];                            // round C1: the values the keys hold
    int connected[kPlatInputPlayers];
    float act[kPlatInputPlayers][kPlatInputActuators];
    sKeyBinding keys[sizeof gKeyMap / sizeof gKeyMap[0]], menuKeys[sizeof gMenuKeyMap / sizeof gMenuKeyMap[0]];
    sPadLink links[kMaxPads];
    sPadState freeLive;
    int source[kPlatInputValues], menuSource[kPlatInputValues];
    int i, k, p, numKeys, numMenuKeys, down = 0, typing = PlatTextEntryActive(), freeOn = 0;

    if (gSdl && !gFakeTried) {      // round C6: a test's gamepads (SSX3_PAD_FAKE; never in play), plugged in once
        gFakeTried = 1;             // the game runs (as a pad plugged in later: the pads thread opens them)
        FakeAttach();
    }
    if (gSdl && gNumFake)
        FakeStep();                 // round C6: the test gamepads' script
    if (gSdl)
        ReadLinks(links);           // round ST: the pads thread's view (pads come and go here)
    memset(live, 0, sizeof live);
    memset(pads, 0, sizeof pads);
    memset(menu, 0, sizeof menu);
    memset(keyBits, 0, sizeof keyBits);
    memset(connected, 0, sizeof connected);
    memset(&freeLive, 0, sizeof freeLive);
    SDL_LockSpinlock(&gLock);
    memcpy(act, gActuator, sizeof act);
    numKeys = gNumKeys;
    memcpy(keys, gKeyMap, numKeys * sizeof keys[0]);
    memcpy(source, gPadSource, sizeof source);
    numMenuKeys = gNumMenuKeys;
    memcpy(menuKeys, gMenuKeyMap, numMenuKeys * sizeof menuKeys[0]);
    memcpy(menuSource, gMenuSource, sizeof menuSource);
    SDL_UnlockSpinlock(&gLock);
    for (k = 0; k < SDL_SCANCODE_COUNT && !down; k++)
        down = gKeyDown[k];
    if (gKeyboardPlayer) {
        sPadState* st = &live[gKeyboardPlayer - 1];
        connected[gKeyboardPlayer - 1] = 1;
        for (k = 0; k < numKeys; k++) {
            if (!gKeyDown[keys[k].key])
                continue;
            if (typing || gKeyTest)
                gKeyHeldBack[keys[k].key] = 1;  // round K4: the key types into the game's keyboard, not the pad;
                                                // round C3: the key test shows it, the pad never gets it
            if (gKeyHeldBack[keys[k].key])
                continue;
            if (keys[k].button)
                st->buttons |= keys[k].button;
            else
                st->axis[keys[k].axis] += keys[k].value;    // opposite keys cancel
            keyBits[gKeyboardPlayer - 1] |= BindingBit(&keys[k]);
        }
        st = &menu[gKeyboardPlayer - 1];    // round C2: the menus' keys
        for (k = 0; k < numMenuKeys; k++) {
            if (!gKeyDown[menuKeys[k].key])
                continue;
            if (typing)
                gKeyHeldBack[menuKeys[k].key] = 1;  // (round K4, as above)
            if (gKeyHeldBack[menuKeys[k].key])
                continue;
            if (menuKeys[k].button)
                st->buttons |= menuKeys[k].button;
            else
                st->axis[menuKeys[k].axis] += menuKeys[k].value;
        }
    }
    for (i = 0; gSdl && i < kMaxPads; i++) {    // round C5: a player's active gamepad only (CONTROLS.md 6.3 rule 1)
        sPadState st;
        sPadRaw held;
        float trig[2], sticks[4];       // round C2: the levels both layouts read (PadBound)
        if (!gPads[i].id)
            continue;
        PadTriggers(&gPads[i], trig);
        if (gPads[i].dev == gHoldGuard || (gPads[i].dev == gHoldDev && gHoldMode == kPlatHoldAll)) {
            if (gPads[i].player >= 0)               // round C6: the input test's controller reaches no one;
                connected[gPads[i].player] = 1;     // its player keeps its pad
            Rumble(&gPads[i], 0.0f, 0.0f);
            if (gPads[i].dev == gHoldGuard && gPads[i].dev != gHoldDev && PadAtRest(&gPads[i], trig))
                gHoldGuard = -1;                    // released after the hold: it plays again
            continue;
        }
        if ((p = gPads[i].player) < 0) {
            down |= gPads[i].raw.buttons != 0 || trig[0] > 0.0f || trig[1] > 0.0f;  // (a capture's release)
            Rumble(&gPads[i], 0.0f, 0.0f);      // no player: no rumble (it may have driven one)
            continue;
        }
        memset(&st, 0, sizeof st);
        PadSticks(&gPads[i], &st);      // round C2: the sticks through the controller's response, then the bindings
        memcpy(sticks, &st.axis[kAxisLX], sizeof sticks);
        held = gPads[i].raw;
        if (gPads[i].dev == gHoldDev) { // round C6: the dead zones' view: its sticks and triggers reach no one
            memset(held.axes, 0, sizeof held.axes);
            memset(sticks, 0, sizeof sticks);
            trig[0] = trig[1] = 0.0f;
        }
        memset(&st, 0, sizeof st);
        down |= PadBound(&held, source, trig, sticks, &st);
        MergeState(&live[p], &st);
        MergeState(&pads[p], &st);
        memset(&st, 0, sizeof st);
        PadBound(&held, menuSource, trig, sticks, &st);
        MergeState(&menu[p], &st);
        connected[p] = 1;
        Rumble(&gPads[i], act[p][0], act[p][1]);
        if (p == 0) {                   // round FCAM: the free camera reads player 1's pads by position
            PadByPosition(&gPads[i].raw, &st);
            MergeState(&freeLive, &st);
            freeOn = 1;
        }
    }
    if (gSdl) {                         // round C5 (rule 4): player 2 reads connected while a gamepad could be it
        DevLock();
        connected[1] |= PcDevPlayerPresent(&gDev, 1);
        DevUnlock();
    }
    DevSave();                          // round C5: controllers.ini, when the model changed
    SDL_LockSpinlock(&gLock);
    memcpy(gLive, live, sizeof live);
    memcpy(gLivePads, pads, sizeof pads);
    memcpy(gLiveKeys, keyBits, sizeof keyBits);
    memcpy(gLiveMenu, menu, sizeof menu);
    memcpy(gLiveConnected, connected, sizeof connected);
    gFreeLive = freeLive;
    gFreeLiveOn = freeOn;
    SDL_UnlockSpinlock(&gLock);
    gLiveDown = down;
    PlatPerfInputApplied();             // round P1: the events so far are in the live state now
}

static void PhysicalState(const unsigned char* keys, int numKeys, unsigned long long pads, int menu, sPadState* st)
{
    sKeyBinding map[sizeof gMenuKeyMap / sizeof gMenuKeyMap[0]];
    int source[kPlatInputValues], n, i, k, v;
    float half[8] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    memset(st, 0, sizeof *st);
    if (!numKeys && !pads)
        return;
    SDL_LockSpinlock(&gLock);
    n = menu ? gNumMenuKeys : gNumKeys;
    memcpy(map, menu ? gMenuKeyMap : gKeyMap, n * sizeof map[0]);
    memcpy(source, menu ? gMenuSource : gPadSource, sizeof source);
    SDL_UnlockSpinlock(&gLock);
    for (i = 0; i < numKeys; i++)
        for (k = 0; k < n; k++)
            if (map[k].key == keys[i]) {
                if (map[k].button)
                    st->buttons |= map[k].button;
                else
                    st->axis[map[k].axis] += map[k].value;
            }
    for (v = 0; v < kPlatInputValues; v++)     // a pad= item held: its input fully pressed or pushed
        if (source[v] >= 0 && ((pads >> source[v]) & 1)) {
            if (v >= 16)
                half[v - 16] = 1.0f;
            else if ((v == 14 || v == 15) && (IsTrigger(source[v]) || IsStickDir(source[v])))
                st->axis[v == 14 ? kAxisL2 : kAxisR2] = 1.0f;
            else
                st->buttons |= kValueButton[v];
        }
    for (k = kAxisLX; k <= kAxisRY; k++) {
        const float m = half[kHalfAxis[k][1] - 16] - half[kHalfAxis[k][0] - 16];
        if (m != 0.0f && fabsf(m) >= fabsf(st->axis[k]))
            st->axis[k] = m;
    }
}

static unsigned KeysMask(const unsigned char* keys, int numKeys)
{
    sKeyBinding map[sizeof gKeyMap / sizeof gKeyMap[0]];
    unsigned mask = 0;
    int n, i, k;
    if (!numKeys)
        return 0;
    SDL_LockSpinlock(&gLock);
    n = gNumKeys;
    memcpy(map, gKeyMap, n * sizeof map[0]);
    SDL_UnlockSpinlock(&gLock);
    for (i = 0; i < numKeys; i++)
        for (k = 0; k < n; k++)
            if (map[k].key == keys[i])
                mask |= BindingBit(&map[k]);
    return mask;
}

#else /* !_WIN32: the headless host has the script only */

static int ParseKeyName(const char* name)
{
    (void)name;
    return -1;                      // the names are SDL's
}

static int ParsePadName(const char* name)
{
    (void)name;
    return -1;
}

static int InputName(int family, int input, char* buf, int size)
{
    (void)family;
    (void)input;
    (void)buf;
    (void)size;
    return 0;
}

static void PhysicalState(const unsigned char* keys, int numKeys, unsigned long long pads, int menu, sPadState* st)
{
    (void)keys;
    (void)numKeys;
    (void)pads;
    (void)menu;
    memset(st, 0, sizeof *st);
}

static unsigned KeysMask(const unsigned char* keys, int numKeys)
{
    (void)keys;
    (void)numKeys;
    return 0;
}

const char* PlatInputBindName(int family, const char* binding, int device, char* buf, int size)
{
    (void)family;
    (void)device;
    snprintf(buf, size, "%s", binding && *binding ? binding : "?");
    return buf;
}

int PlatInputPadSource(int value)
{
    return MenuSource(value, MenuPrompts() && CircleBack());    // the defaults (no SDL names); round C2: menu_back
}

static int LiveState(int player, sPadState* st, sPadState* pads, unsigned* keys, sPadState* menu)
{
    (void)player;
    memset(st, 0, sizeof *st);
    memset(pads, 0, sizeof *pads);
    memset(menu, 0, sizeof *menu);
    *keys = 0;
    return 0;
}

static void LiveActuator(int player, int actuator, float level)
{
    (void)player;
    (void)actuator;
    (void)level;
}

void PlatInputSdlInit(void)
{
}

int PlatInputSdlEvent(const void* sdlEvent)
{
    (void)sdlEvent;
    return 0;
}

void PlatInputSdlUpdate(void)
{
}

void PlatInputReleaseKeys(void)
{
}

int PlatInputKeyDown(int scancode)
{
    (void)scancode;
    return 0;
}

int PlatInputKeyTake(int scancode)
{
    (void)scancode;
    return 0;
}

static void KeyPressesClear(void)
{
}

void PlatInputKeyTest(int on)
{
    (void)on;
}

int PlatInputKeysDown(int* scancodes, int max)
{
    (void)scancodes;
    (void)max;
    return 0;
}

const char* PlatInputKeyLabel(int scancode, char* buf, int size)
{
    snprintf(buf, size, "%d", scancode);
    return buf;
}

static int FreeCamLive(sPadState* st)
{
    memset(st, 0, sizeof *st);
    return 0;
}

static int KeyboardPlayer(void)
{
    return -1;
}

void PlatInputControllerIdentify(const char* id)
{
    (void)id;
}

void PlatInputControllerBuzz(const char* id, int percent)
{
    (void)id;
    (void)percent;
}

int PlatInputFaceLabel(int device, int face)
{
    return FaceLabelTable(device, face);
}

int PlatInputKeysFor(int value, int* keys, int max)
{
    (void)value;
    (void)keys;
    (void)max;
    return 0;
}

int PlatInputKeyboardPlayer(void)
{
    return -1;
}

void PlatInputSetKeyboardPlayer(int player)
{
    (void)player;
}

int PlatInputKeyboardLayout(void)
{
    return -1;
}

void PlatInputSetKeyboardLayout(int layout)
{
    (void)layout;
}

int PlatInputControllerRaw(const char* id, sPlatPadRaw* out)
{
    (void)id;
    memset(out, 0, sizeof *out);
    return 0;
}

void PlatInputPadValues(const sPlatPadRaw* raw, const float* trig, const float* sticks, float* out)
{
    (void)raw;
    (void)trig;
    (void)sticks;
    memset(out, 0, kPlatInputValues * sizeof out[0]);
}

#endif /* _WIN32 */

int PlatInputBindInput(int family, const char* binding)
{
    return family == kPlatBindKeys ? ParseKeyName(binding) : ParsePadName(binding);
}
