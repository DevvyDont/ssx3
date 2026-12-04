// Host platform layer: plat/input, the players' controller state (see input.h; notes/port/INPUT.md). Never compiled
// by the PS2 build.
//
// Two sides meet here. The game samples on the EE thread that runs the vblank tick (PlatInputSample); on Windows the
// window thread polls SDL once per frame (PlatInputSdlEvent / PlatInputSdlUpdate) and publishes each player's live
// state under a spinlock. The script needs neither SDL nor a window: it is evaluated at sampling time from the pad
// frame alone.
#include "input.h"

#include "eekernel.h"
#include "hostlog.h"
#include "perf.h"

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

/** Merges @p src into @p dst: buttons OR-ed, each axis the larger in magnitude. */
static void MergeState(sPadState* dst, const sPadState* src)
{
    int i;
    dst->buttons |= src->buttons;
    for (i = 0; i < kAxes; i++)
        if (fabsf(src->axis[i]) > fabsf(dst->axis[i]))
            dst->axis[i] = src->axis[i];
}

/** A state as the 24 values of cPS2PadDevice::sampleButtons (input.h). */
static void StateToValues(const sPadState* s, float* out)
{
    int i;
    for (i = 0; i < 16; i++)
        out[i] = (s->buttons & kValueButton[i]) ? 1.0f : 0.0f;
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

/** Notes input from @p device by @p player (-1: unknown). */
static void NoteDevice(int player, int device)
{
    if (device == kPlatDeviceNone)
        return;
    gLastDevice[0] = device;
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

/** One INPUT item of @p len characters into @p st. @return 1, or 0 when it is none of the forms in input.h */
static int ParseInput(const char* item, int len, sPadState* st)
{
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
        int len = (int)strcspn(p, "+,");
        if (!ParseInput(p, len, &e->state))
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

/** Reads SSX3_PAD_SCRIPT and SSX3_PAD_LOG once (the first sample). A bad entry ends the script there (logged). */
static void ParseScript(void)
{
    const char* text = getenv("SSX3_PAD_SCRIPT");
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

/** The script's inputs for @p player at pad frame @p frame; an entry's first frame notes its device (round K1). */
static void ScriptState(int player, int frame, sPadState* st)
{
    static const sPadState kRest;
    int i;
    memset(st, 0, sizeof *st);
    for (i = 0; i < gScriptCount; i++)
        if (gScript[i].player == player && frame >= gScript[i].from && frame <= gScript[i].to) {
            MergeState(st, &gScript[i].state);
            if (frame == gScript[i].from && memcmp(&gScript[i].state, &kRest, sizeof kRest) != 0)
                NoteDevice(player, gScript[i].keyboard ? kPlatDeviceKeyboard : gScriptDevice);
        }
}

// ---- the live sources (SDL: Windows) -------------------------------------------------------------------------------

static int LiveState(int player, sPadState* st);     // 1 when a live device is assigned to @p player
static void LiveActuator(int player, int actuator, float level);

// ---- the game's side -----------------------------------------------------------------------------------------------

int PlatInputSample(int player, float* values, int maxValues)
{
    static sPadState last[kPlatInputPlayers];
    sPadState st, live;
    float v[kPlatInputValues];
    int connected, n;

    if (player < 0 || player >= kPlatInputPlayers)
        return 0;
    if (!gScriptParsed)
        ParseScript();
    if (player == 0) {
        gFrame++;
        if (gPadLog && gFrame % 600 == 0)
            HostLog("input", "pad frame %d (vblank %llu)", gFrame, HostVblankCount());
    }
    ScriptState(player, gFrame < 0 ? 0 : gFrame, &st);
    if (gPadLog && memcmp(&st, &last[player], sizeof st) != 0) {
        char text[160];
        StateText(&st, text, sizeof text);
        HostLog("input", "pad frame %d: p%d script %s", gFrame, player + 1, text);
        last[player] = st;
    }
    connected = player == 0 || ((gScriptPlayers >> player) & 1);
    if (player == 0) {                  // round P1: the latency's pad sample (and a script input's event time)
        static sPadState sScript;
        int change = memcmp(&st, &sScript, sizeof st) != 0;
        sScript = st;
        PlatPerfPadSample(gFrame, change);
    }
    if (LiveState(player, &live)) {
        MergeState(&st, &live);
        connected = 1;
    }
    if (!connected)
        return 0;
    StateToValues(&st, v);
    n = maxValues < kPlatInputValues ? maxValues : kPlatInputValues;
    memcpy(values, v, n * sizeof *values);
    return n;
}

void PlatInputSetActuator(int player, int actuator, float level)
{
    if (player >= 0 && player < kPlatInputPlayers && actuator >= 0 && actuator < kPlatInputActuators)
        LiveActuator(player, actuator, level);
}

int PlatInputFrame(void)
{
    return gFrame;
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

/** An open gamepad. */
typedef struct {
    SDL_JoystickID id;              ///< 0: a free entry
    SDL_Gamepad* pad;
    int player;                     ///< 0 / 1, or -1: waiting for a free player
    Uint16 rumbleLow, rumbleHigh;   ///< the levels last sent
    Uint64 rumbleAt;                ///< SDL_GetTicks of the last send
} sPad;

/** A keyboard binding: a key and the button bit or the axis (with its direction) it drives. */
typedef struct {
    SDL_Scancode key;
    unsigned button;                ///< a kBtn* bit, or 0 for an axis
    int axis;                       ///< kAxisLX .. kAxisRY when button is 0
    float value;                    ///< the axis value while the key is down (-1 or 1)
} sKeyBinding;

/** The default keyboard map (input.h; notes/port/INPUT.md): the left hand steers, the right does the buttons. */
static const sKeyBinding kKeyMap[] = {
    {SDL_SCANCODE_UP, kBtnUp, 0, 0.0f},
    {SDL_SCANCODE_DOWN, kBtnDown, 0, 0.0f},
    {SDL_SCANCODE_LEFT, kBtnLeft, 0, 0.0f},
    {SDL_SCANCODE_RIGHT, kBtnRight, 0, 0.0f},
    {SDL_SCANCODE_W, 0, kAxisLY, -1.0f},
    {SDL_SCANCODE_S, 0, kAxisLY, 1.0f},
    {SDL_SCANCODE_A, 0, kAxisLX, -1.0f},
    {SDL_SCANCODE_D, 0, kAxisLX, 1.0f},
    {SDL_SCANCODE_T, 0, kAxisRY, -1.0f},
    {SDL_SCANCODE_G, 0, kAxisRY, 1.0f},
    {SDL_SCANCODE_F, 0, kAxisRX, -1.0f},
    {SDL_SCANCODE_H, 0, kAxisRX, 1.0f},
    {SDL_SCANCODE_I, kBtnTriangle, 0, 0.0f},
    {SDL_SCANCODE_J, kBtnSquare, 0, 0.0f},
    {SDL_SCANCODE_K, kBtnCross, 0, 0.0f},
    {SDL_SCANCODE_L, kBtnCircle, 0, 0.0f},
    {SDL_SCANCODE_SPACE, kBtnCross, 0, 0.0f},
    {SDL_SCANCODE_Y, kBtnL2, 0, 0.0f},
    {SDL_SCANCODE_U, kBtnL1, 0, 0.0f},
    {SDL_SCANCODE_O, kBtnR1, 0, 0.0f},
    {SDL_SCANCODE_P, kBtnR2, 0, 0.0f},
    {SDL_SCANCODE_Q, kBtnL3, 0, 0.0f},
    {SDL_SCANCODE_E, kBtnR3, 0, 0.0f},
    {SDL_SCANCODE_RETURN, kBtnStart, 0, 0.0f},
    {SDL_SCANCODE_KP_ENTER, kBtnStart, 0, 0.0f},
    {SDL_SCANCODE_TAB, kBtnSelect, 0, 0.0f},
    {SDL_SCANCODE_ESCAPE, kBtnTriangle, 0, 0.0f},
    {SDL_SCANCODE_BACKSPACE, kBtnTriangle, 0, 0.0f},
};

/** The gamepad buttons by position (SDL's south / east / west / north are the PS2's Cross / Circle / Square /
    Triangle positions). */
static const struct {
    SDL_GamepadButton button;
    unsigned bit;
} kPadMap[] = {
    {SDL_GAMEPAD_BUTTON_SOUTH, kBtnCross},
    {SDL_GAMEPAD_BUTTON_EAST, kBtnCircle},
    {SDL_GAMEPAD_BUTTON_WEST, kBtnSquare},
    {SDL_GAMEPAD_BUTTON_NORTH, kBtnTriangle},
    {SDL_GAMEPAD_BUTTON_BACK, kBtnSelect},
    {SDL_GAMEPAD_BUTTON_TOUCHPAD, kBtnSelect},
    {SDL_GAMEPAD_BUTTON_START, kBtnStart},
    {SDL_GAMEPAD_BUTTON_LEFT_STICK, kBtnL3},
    {SDL_GAMEPAD_BUTTON_RIGHT_STICK, kBtnR3},
    {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, kBtnL1},
    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, kBtnR1},
    {SDL_GAMEPAD_BUTTON_DPAD_UP, kBtnUp},
    {SDL_GAMEPAD_BUTTON_DPAD_DOWN, kBtnDown},
    {SDL_GAMEPAD_BUTTON_DPAD_LEFT, kBtnLeft},
    {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, kBtnRight},
};

static sPad gPads[kMaxPads];
static unsigned char gKeyDown[SDL_SCANCODE_COUNT];     // from the key events (all up when the focus goes)
static int gSdl;                    // the gamepad subsystem is up
static int gKeyboardPlayer;         // SSX3_KEYBOARD: 0 / 1 (player 1, the default) / 2, as 0 / 1 / 2
static float gDeadZone = 0.25f;     // SSX3_PAD_DEADZONE: the sticks' radial dead zone (0..0.9)
static float gRumbleScale = 1.0f;   // SSX3_RUMBLE: 0 off .. 1 full

// Shared between the window thread (writes) and the sampling EE thread (reads), under gLock.
static SDL_SpinLock gLock;
static sPadState gLive[kPlatInputPlayers];
static int gLiveConnected[kPlatInputPlayers];
static float gActuator[kPlatInputPlayers][kPlatInputActuators];

static int LiveState(int player, sPadState* st)
{
    int connected;
    SDL_LockSpinlock(&gLock);
    *st = gLive[player];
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

/** The lowest player no gamepad holds, or -1. */
static int FreePlayer(void)
{
    int p, i;
    for (p = 0; p < kPlatInputPlayers; p++) {
        for (i = 0; i < kMaxPads; i++)
            if (gPads[i].id && gPads[i].player == p)
                break;
        if (i == kMaxPads)
            return p;
    }
    return -1;
}

static void NoteFirstPad(int slot);

/** Gives waiting gamepads the free players, oldest first. */
static void AssignPlayers(void)
{
    int i, p;
    for (i = 0; i < kMaxPads; i++) {
        if (!gPads[i].id || gPads[i].player >= 0 || (p = FreePlayer()) < 0)
            continue;
        gPads[i].player = p;
        NoteFirstPad(i);
        SDL_SetGamepadPlayerIndex(gPads[i].pad, p);
        HostLog("input", "gamepad \"%s\" is player %d", SDL_GetGamepadName(gPads[i].pad), p + 1);
    }
}

/** The ePlatDevice of an open gamepad (round K1). */
static int PadDevice(SDL_Gamepad* pad)
{
    switch (SDL_GetGamepadType(pad)) {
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

int PlatInputKeysFor(int value, int* keys, int max)
{
    unsigned button;
    int axis = 0, k, n = 0;
    float dir = 0.0f;
    if (!ValueTarget(value, &button, &axis, &dir))
        return 0;
    for (k = 0; k < (int)(sizeof kKeyMap / sizeof kKeyMap[0]) && n < max; k++)
        if (button ? kKeyMap[k].button == button : !kKeyMap[k].button && kKeyMap[k].axis == axis
                                                       && kKeyMap[k].value == dir)
            keys[n++] = (int)kKeyMap[k].key;
    return n;
}

/** Notes the first gamepad (any, and per player) for PlatInputLastDevice before any input. */
static void NoteFirstPad(int slot)
{
    int dev = PadDevice(gPads[slot].pad), p = gPads[slot].player;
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

static void OpenPad(SDL_JoystickID id)
{
    int i, slot = -1;
    for (i = 0; i < kMaxPads; i++) {
        if (gPads[i].id == id)
            return;                 // already open (the startup scan and its ADDED event)
        if (!gPads[i].id && slot < 0)
            slot = i;
    }
    if (slot < 0) {
        HostLog("input", "gamepad %u ignored: %d already open", (unsigned)id, kMaxPads);
        return;
    }
    gPads[slot].pad = SDL_OpenGamepad(id);
    if (!gPads[slot].pad) {
        HostLog("input", "SDL_OpenGamepad(%u) failed: %s", (unsigned)id, SDL_GetError());
        return;
    }
    gPads[slot].id = id;
    gPads[slot].player = -1;
    gPads[slot].rumbleLow = gPads[slot].rumbleHigh = 0;
    HostLog("input", "gamepad connected: \"%s\"%s", SDL_GetGamepadName(gPads[slot].pad),
            SDL_GetBooleanProperty(SDL_GetGamepadProperties(gPads[slot].pad), SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN,
                                   false) ? " (rumble)" : "");
    NoteFirstPad(slot);
    AssignPlayers();
}

static void ClosePad(SDL_JoystickID id)
{
    int i;
    for (i = 0; i < kMaxPads; i++) {
        if (gPads[i].id != id)
            continue;
        HostLog("input", "gamepad removed: player %d", gPads[i].player + 1);
        SDL_CloseGamepad(gPads[i].pad);
        memset(&gPads[i], 0, sizeof gPads[i]);
        AssignPlayers();
        return;
    }
}

void PlatInputSdlInit(void)
{
    const char* kb = getenv("SSX3_KEYBOARD");
    const char* dz = getenv("SSX3_PAD_DEADZONE");
    const char* rumble = getenv("SSX3_RUMBLE");
    SDL_JoystickID* ids;
    int i, count = 0;

    if (gSdl)
        return;
    gKeyboardPlayer = kb && *kb ? atoi(kb) : 1;
    if (gKeyboardPlayer < 0 || gKeyboardPlayer > kPlatInputPlayers)
        gKeyboardPlayer = 1;
    if (dz && *dz)
        gDeadZone = strtof(dz, 0) < 0.0f ? 0.0f : strtof(dz, 0) > 0.9f ? 0.9f : strtof(dz, 0);
    if (rumble && *rumble)
        gRumbleScale = Clamp01(strtof(rumble, 0));
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        HostLog("input", "SDL_InitSubSystem(gamepad) failed: %s (keyboard and script only)", SDL_GetError());
        return;
    }
    gSdl = 1;
    ids = SDL_GetGamepads(&count);
    for (i = 0; ids && i < count; i++)
        OpenPad(ids[i]);
    SDL_free(ids);
    HostLog("input", "SDL gamepads: %d connected; keyboard: %s; stick dead zone %.2f; rumble %.2f", count,
            gKeyboardPlayer ? (gKeyboardPlayer == 1 ? "player 1" : "player 2") : "off", gDeadZone, gRumbleScale);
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
        OpenPad(e->gdevice.which);
        return 1;
    case SDL_EVENT_GAMEPAD_REMOVED:
        ClosePad(e->gdevice.which);
        return 1;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (e->key.scancode > SDL_SCANCODE_UNKNOWN && e->key.scancode < SDL_SCANCODE_COUNT)
            gKeyDown[e->key.scancode] = e->type == SDL_EVENT_KEY_DOWN;
        if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && gKeyboardPlayer)
            NoteDevice(KeyboardPlayer(), kPlatDeviceKeyboard);
        return 1;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
        int slot = PadSlot(e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ? e->gbutton.which : e->gaxis.which);
        if (slot >= 0 && (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->gaxis.value > 16384
                          || e->gaxis.value < -16384))
            NoteDevice(gPads[slot].player, PadDevice(gPads[slot].pad));
        return 0;
    }
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        memset(gKeyDown, 0, sizeof gKeyDown);
        return 0;                   // plat/window logs it
    default:
        return 0;
    }
}

void PlatInputReleaseKeys(void)
{
    memset(gKeyDown, 0, sizeof gKeyDown);
}

/** A stick pair (SDL's -32768..32767) through the radial dead zone, rescaled so its edge reads 0. */
static void ReadStick(SDL_Gamepad* pad, SDL_GamepadAxis ax, SDL_GamepadAxis ay, float* x, float* y)
{
    float fx = SDL_GetGamepadAxis(pad, ax) / 32767.0f;
    float fy = SDL_GetGamepadAxis(pad, ay) / 32767.0f;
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
static float ReadTrigger(SDL_Gamepad* pad, SDL_GamepadAxis axis)
{
    float v = SDL_GetGamepadAxis(pad, axis) / 32767.0f, dz = kTriggerDeadZone / 255.0f;
    return v <= dz ? 0.0f : Clamp01((v - dz) / (1.0f - dz));
}

/** Sends @p pad's motor levels when they changed, and renews a running rumble before it times out. */
static void Rumble(sPad* pad, float big, float small)
{
    Uint16 low = 0, high = 0;
    Uint64 now = SDL_GetTicks();
    if (big > 0.0f)                 // the PS2's big motor: speed 50..255 for a level above 0
        low = (Uint16)(Clamp01((50.0f + 205.0f * Clamp01(big)) / 255.0f) * gRumbleScale * 65535.0f);
    if (small > 0.0f)               // the small motor: on / off
        high = (Uint16)(gRumbleScale * 65535.0f);
    if (low == pad->rumbleLow && high == pad->rumbleHigh && (!(low | high) || now - pad->rumbleAt < kRumbleRenewMs))
        return;
    SDL_RumbleGamepad(pad->pad, low, high, (low | high) ? kRumbleMs : 0);
    pad->rumbleLow = low;
    pad->rumbleHigh = high;
    pad->rumbleAt = now;
}

void PlatInputSdlUpdate(void)
{
    sPadState live[kPlatInputPlayers];
    int connected[kPlatInputPlayers];
    float act[kPlatInputPlayers][kPlatInputActuators];
    int i, k, p;

    memset(live, 0, sizeof live);
    memset(connected, 0, sizeof connected);
    if (gKeyboardPlayer) {
        sPadState* st = &live[gKeyboardPlayer - 1];
        connected[gKeyboardPlayer - 1] = 1;
        for (k = 0; k < (int)(sizeof kKeyMap / sizeof kKeyMap[0]); k++) {
            if (!gKeyDown[kKeyMap[k].key])
                continue;
            if (kKeyMap[k].button)
                st->buttons |= kKeyMap[k].button;
            else
                st->axis[kKeyMap[k].axis] += kKeyMap[k].value;     // opposite keys cancel
        }
    }
    SDL_LockSpinlock(&gLock);
    memcpy(act, gActuator, sizeof act);
    SDL_UnlockSpinlock(&gLock);
    for (i = 0; gSdl && i < kMaxPads; i++) {
        sPadState st;
        if (!gPads[i].id || (p = gPads[i].player) < 0)
            continue;
        memset(&st, 0, sizeof st);
        for (k = 0; k < (int)(sizeof kPadMap / sizeof kPadMap[0]); k++)
            if (SDL_GetGamepadButton(gPads[i].pad, kPadMap[k].button))
                st.buttons |= kPadMap[k].bit;
        ReadStick(gPads[i].pad, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, &st.axis[kAxisLX], &st.axis[kAxisLY]);
        ReadStick(gPads[i].pad, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, &st.axis[kAxisRX],
                  &st.axis[kAxisRY]);
        st.axis[kAxisL2] = ReadTrigger(gPads[i].pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
        st.axis[kAxisR2] = ReadTrigger(gPads[i].pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
        MergeState(&live[p], &st);
        connected[p] = 1;
        Rumble(&gPads[i], act[p][0], act[p][1]);
    }
    SDL_LockSpinlock(&gLock);
    memcpy(gLive, live, sizeof live);
    memcpy(gLiveConnected, connected, sizeof connected);
    SDL_UnlockSpinlock(&gLock);
    PlatPerfInputApplied();             // round P1: the events so far are in the live state now
}

#else /* !_WIN32: the headless host has the script only */

static int LiveState(int player, sPadState* st)
{
    (void)player;
    memset(st, 0, sizeof *st);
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

static int KeyboardPlayer(void)
{
    return -1;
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

#endif /* _WIN32 */
