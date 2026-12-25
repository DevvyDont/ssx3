// Host platform layer: plat/input, the controllers (docs/port/PLATFORM.md plat/input, PORT_LAYER.md P5,
// docs/port/INPUT.md). Never compiled by the PS2 build.
//
// EA's seam: cPadDevice::construct (host/replaced_functions.txt) makes the pad devices that cPadCache samples once per
// vblank tick (cSSXApp::timerCallback -> cPadCache::cacheInput -> sampleButtons). On the PS2 it makes a
// cPS2PadDevice per port (libpad); here it makes a cPCPadDevice per player (host/plat/paddevice.cpp), which fills the
// same 24 values from this module. cPadCache, cInputPad and the data-driven input map (DATA/CONFIG/INPUT.MAP) are the
// game's, unchanged.
//
// The 24 values, as cPS2PadDevice::sampleButtons fills them and INPUT.MAP names them (Button0 .. Button23):
//   0 Select   1 Start    2 L3       3 R3        (0 or 1)
//   4 DPadR    5 DPadL    6 DPadU    7 DPadD     (0 or 1; a DualShock 2 in pressure mode: pressure / 255)
//   8 Triangle 9 Circle  10 Cross   11 Square    (likewise)
//  12 L1      13 R1      14 L2      15 R2        (likewise; here L2 / R2 carry a gamepad's analog triggers)
//  16 RStickL 17 RStickR 18 RStickU 19 RStickD   (the sticks as eight half-axes, each 0..1 past a dead zone)
//  20 LStickL 21 LStickR 22 LStickU 23 LStickD
// cInputPad::update counts a value > 0 as held, so every source reports exactly 0 at rest: the sticks and triggers
// through dead zones (round C5: by default the PS2 code's own curve, 49 of 128 steps per half-axis; Radial per
// controller, or forced by SSX3_PAD_DEADZONE).
//
// Sources, merged per player (buttons OR-ed, each analog value the larger in magnitude):
//   - SDL3 gamepads (Windows; Xbox, PlayStation, Switch and anything SDL maps): hot-plug; round C5 (the controllers,
//     docs/port/CONTROLS.md 6): one gamepad drives a player at a time, player 1 the first to send input (another
//     takes it over with a press after pad_takeover_ms idle), player 2 in Multi Play only (the next to press alone),
//     or as a controller's Player setting fixes; one controller seen twice (another program's virtual pad) is read
//     once; per-controller settings in controllers.ini (vibration, layout, prompts, sticks, triggers); rumble
//     through setActuator. Buttons by position, the PS2 layout: south = Cross, east = Circle, west = Square, north =
//     Triangle (so a Switch pad's B is Cross), shoulders L1 / R1, triggers L2 / R2 (analog), stick clicks L3 / R3,
//     Back / Share = Select, Start = Start.
//     These are the defaults of settings.ini [pad] pad_* (round K2: the Controls page rebinds the 12 buttons; round
//     C2: all 24 values, from any button, trigger, d-pad direction or stick direction; one set for every gamepad).
//   - The keyboard (Windows, the focused window): player 1 (SSX3_KEYBOARD=2: player 2, =0: off). The map (settings.ini
//     [keys] key_*, round K2: rebindable; docs/port/INPUT.md "Mapping"); its defaults are the keyboard scheme's (round
//     C3, ePlatKeyScheme below): the Spin layer's, or Classic's: arrows = D-pad, WASD = left stick, TFGH = right
//     stick, I J K L = Triangle Square Cross Circle, Y U O P = L2 L1 R1 R2, Q / E = L3 / R3, Enter = Start, Tab =
//     Select. While no binding has them, Space = Cross, Enter and keypad Enter = Start and Esc / Backspace = Triangle
//     (the menus' back).
//     Round K4: while the game's on-screen keyboard is up, the keyboard types into it instead (plat/textinput): no
//     key reaches the pad, a key held then stays idle until it is released, and Esc holds Triangle (Previous).
//   - The script, SSX3_PAD_SCRIPT (any host; no SDL): inputs held over ranges of pad frames, deterministic. A pad
//     frame is one cacheInput tick (one vblank sample, the game's 60 Hz logic step: each preUpdate takes one sample
//     from the ring in order); frame 0 is player 1's first sample. Syntax (docs/port/INPUT.md):
//       SCRIPT := ENTRY[,ENTRY...]    ENTRY := [pN:]FROM[-TO]:INPUT[+INPUT...]
//       FROM   := frame | +gap (gap frames after the previous entry's last frame)
//       TO     := frame | +count (held for count frames); no TO: the one frame FROM
//       INPUT  := HEX (a PS2 button word: 0x0001 Select, 0x0002 L3, 0x0004 R3, 0x0008 Start, 0x0010 Up, 0x0020 Right,
//                 0x0040 Down, 0x0080 Left, 0x0100 L2, 0x0200 R2, 0x0400 L1, 0x0800 R1, 0x1000 Triangle,
//                 0x2000 Circle, 0x4000 Cross, 0x8000 Square) | a button name (select start l3 r3 up right down left
//                 l2 r2 l1 r1 triangle circle cross square) | AXIS=VALUE (lx ly rx ry in -1..1, y < 0 is up;
//                 l2 r2 in 0..1)
//     e.g. "1300-1306:8" (round S0's form: Start held for frames 1300..1306), "600-+6:start,+30-+6:down,p2:700:cross".
//     Round K2: physical inputs, which go through the bindings (PlatInputBindKey) as a live key or pad does:
//     key=NAME (an SDL scancode name: key=space, key=j) and pad=NAME (an SDL gamepad name: pad=a, pad=leftshoulder,
//     pad=lefttrigger); Windows only (the names are SDL's). They also answer a rebinding's capture.
//     Round K1 (the button prompts' device): an entry prefixed "kb:" counts as keyboard input, the others as a
//     gamepad of the type SSX3_PAD_SCRIPT_TYPE names (xbox, ps3, ps4, ps5, switch, gamecube; unset: a DualShock 3),
//     each from its first frame, e.g. "kb:900-+6:start,1100-+6:cross" with SSX3_PAD_SCRIPT_TYPE=ps5.
//     A press needs about 4 frames held and 4 released: cInputPad::update ignores changes for 3 updates after one.
//     SSX3_PAD_LOG=1 logs each frame where the script's inputs change, and every 600th frame.
// Round C2 (docs/port/CONTROLS.md 3): each sample also makes the line the menus read (sPlatPadLine::menu): the
// gamepads by position (the PS2 layout, whatever the bindings; menu_back = circle swaps north and east), the fixed
// menu keys, the script's PS2 items as they are; pc/controls/menus.c gives it to the game in menu context.
// Player 1 always reads as a connected pad (as the Linux host's digital pad did); player 2 only while a gamepad drives
// it or could (round C5: another usable gamepad is connected), the keyboard plays it or a p2 script entry exists,
// like an empty PS2 port otherwise.
#ifndef HOST_PLAT_INPUT_H
#define HOST_PLAT_INPUT_H
#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPlatInputPlayers = 2,          ///< pad devices made (cPadDevice::construct clamps to 2, as on the PS2)
    kPlatInputValues = 24,          ///< values per sample (the PS2 device's count)
    kPlatInputActuators = 2         ///< motors per player: 0 the big (variable speed), 1 the small (on / off)
};

/**
 * The input devices (round K1: the button prompts show the device last used). kPlatDeviceXbox covers Xbox 360 / One /
 * Series pads, SDL's standard and unknown mappings and the Steam Deck / Steam Input (SDL reports them as Steam or as a
 * virtual Xbox pad).
 */
enum ePlatDevice {
    kPlatDeviceNone = 0,
    kPlatDeviceKeyboard,
    kPlatDeviceXbox,
    kPlatDevicePS3,                 ///< a DualShock 3: the PS2's Select / Start
    kPlatDevicePS4,
    kPlatDevicePS5,
    kPlatDeviceSwitch,              ///< Switch Pro, Joy-Cons
    kPlatDeviceGameCube
};

/** A face button's label (SDL_GamepadButtonLabel's values). */
enum ePlatLabel {
    kPlatLabelA = 1, kPlatLabelB, kPlatLabelX, kPlatLabelY,
    kPlatLabelCross, kPlatLabelCircle, kPlatLabelSquare, kPlatLabelTriangle
};

/** The face buttons by position (the PS2's Cross, Circle, Square, Triangle). */
enum ePlatFace { kPlatFaceSouth, kPlatFaceEast, kPlatFaceWest, kPlatFaceNorth };

/**
 * The device last used: a key pressed, a gamepad button pressed or a stick / trigger moved past half way (a script
 * entry's first frame counts too). @p player -1: by any player; 0 / 1: that player's. Before any input: the first
 * gamepad connected (the player's), else the keyboard when it plays (SSX3_KEYBOARD), else kPlatDeviceNone.
 * @return an ePlatDevice
 */
int PlatInputLastDevice(int player);

/** Round K2: the gamepad used last, else the first connected, else the script's type; kPlatDeviceNone: none. */
int PlatInputPadDevice(void);

/** The label @p device has at face position @p face (ePlatFace; SDL_GetGamepadButtonLabelForType). */
int PlatInputFaceLabel(int device, int face);

/**
 * The keys bound to value @p value (0..23, the 24 values above: a button, or a stick's half-axis) on the keyboard,
 * as SDL scancodes, primary first. Round K4: while the keyboard types into the game's on-screen keyboard, Cross,
 * Triangle, L1 and R1 give the keys that do their job there: Enter, Esc, Shift, Caps Lock. Round C2: in the menus
 * (PlatInputContext, PlatInputMenuLayout) the fixed menu keys (CONTROLS.md 3: Space Cross, Enter Start, Esc and
 * Backspace Triangle, F Square, R Circle, Q / E L1 / R1, Tab Select, the arrows the d-pad, W A S D the left stick;
 * the other values their bound keys). @return how many (at most @p max)
 */
int PlatInputKeysFor(int value, int* keys, int max);

/**
 * Round K2 (the Controls page, docs/port/INPUT.md "Bindings"): the two binding families. Keys bind each of the 24
 * values (the buttons, the d-pad and both sticks' half-axes); round C2: a gamepad input binds each of the 24 too
 * (docs/port/CONTROLS.md 2: any button, trigger, d-pad direction or stick direction, so spins can move off the
 * d-pad). The bindings are settings (settings.ini [keys] key_cross = K, [pad] pad_cross = a, pad_dpad_left = dpleft,
 * pad_ls_left = -leftx: SDL3's scancode and gamepad names), read at start and on every change; classic = 1 uses the
 * defaults. A default's extra keys (Space = Cross, Esc and Backspace = Triangle, keypad Enter = Start) and the
 * touchpad (Select) work while no binding names them. One set for every gamepad (CONTROLS.md, the user's answer 2).
 */
enum ePlatBindFamily { kPlatBindKeys, kPlatBindPad };

/**
 * A gamepad input a binding names: SDL3's SDL_GamepadButton values (the face buttons by position, as the PS2 layout
 * maps them), the two triggers and (round C2) the sticks' eight directions ("-leftx" left .. "+righty" down: y < 0 is
 * up, as SDL reports it).
 */
enum ePlatPadInput {
    kPlatPadSouth = 0, kPlatPadEast, kPlatPadWest, kPlatPadNorth, kPlatPadBack, kPlatPadGuide, kPlatPadStart,
    kPlatPadLeftStick, kPlatPadRightStick, kPlatPadLeftShoulder, kPlatPadRightShoulder,
    kPlatPadDpadUp, kPlatPadDpadDown, kPlatPadDpadLeft, kPlatPadDpadRight, kPlatPadMisc1,
    kPlatPadTouchpad = 20, kPlatPadButtons = 26,
    kPlatPadLeftTrigger = 32, kPlatPadRightTrigger = 33,
    kPlatPadLeftXNeg = 34, kPlatPadLeftXPos, kPlatPadLeftYNeg, kPlatPadLeftYPos,       ///< round C2: the left stick
    kPlatPadRightXNeg, kPlatPadRightXPos, kPlatPadRightYNeg, kPlatPadRightYPos,        ///< and the right one
    kPlatPadInputs                  ///< (the count; every input fits a 64-bit mask)
};

/** The setting of value @p value's binding in @p family ("key_cross", "pad_l1"), or 0 when it has none. */
const char* PlatInputBindKey(int family, int value);

/** That binding's default ("K", "a"; SDL names; keys: the scheme's, PlatInputKeyScheme), or 0. */
const char* PlatInputBindDefault(int family, int value);

/**
 * Round C3 (docs/port/CONTROLS.md 4): the keyboard's schemes. Spin layer (settings.ini keyboard_scheme = spin, the
 * default): W A S D the left stick, Space Cross, Left Shift Square, J K L ; the shoulders, I / O Circle / Triangle,
 * U M N , the right stick, R Select, Esc Start, Q / E L3 / R3, the arrows the d-pad, and the layer of
 * pc/controls/kblayer.c. Classic (keyboard_scheme = classic; classic = 1 too): round K2's first PC keys, no layer.
 * The schemes share the 24 key_ settings: a scheme gives their defaults (the Controls page loads them on a switch).
 */
enum ePlatKeyScheme { kPlatKeysSpin = 0, kPlatKeysClassic = 1 };

/** The scheme in effect (ePlatKeyScheme): Classic with classic = 1 or keyboard_scheme = classic, else Spin. */
int PlatInputKeyScheme(void);

/** Scheme @p scheme's default key for value @p value (0..23; an SDL scancode name), or 0. */
const char* PlatInputKeySchemeDefault(int scheme, int value);

/**
 * Round C3: the Controls page's key test. While @p on is 1 every key is held back from the pads (the game sees none;
 * gamepads still play), as while the keyboard types into the game's keyboard; a key still down at the end stays idle
 * until it is released.
 */
void PlatInputKeyTest(int on);

/** Round C3: the keys down now (SDL scancodes, ascending; the Windows host's keyboard). @return how many (<= @p max) */
int PlatInputKeysDown(int* scancodes, int max);

/** Round C3: the menu's name of key @p scancode (an SDL scancode: "Enter", "Left Shift", "Semicolon"). */
const char* PlatInputKeyLabel(int scancode, char* buf, int size);

/**
 * The menu's name of @p binding (a setting's value) in @p family: the key's name ("K", "Space", "Enter"), or the
 * gamepad input's on @p device (ePlatDevice: "A" / "Cross" / "B" for the south button, "LB" / "L1" / "L" ...).
 * @return @p buf ("?" for a name that is no key or input)
 */
const char* PlatInputBindName(int family, const char* binding, int device, char* buf, int size);

/** Round K3: the input @p binding (a setting's value) names in @p family: an SDL scancode or ePlatPadInput, or -1. */
int PlatInputBindInput(int family, const char* binding);

/**
 * The gamepad input (ePlatPadInput) that gives value @p value (0..23), or -1. Round C2: it follows the context (the
 * button prompts do): in the menus (PlatInputContext, not classic) the menu layout's input by position (CONTROLS.md
 * 3: the PS2 layout, the Menu back button's swap of north and east), in gameplay the binding.
 */
int PlatInputPadSource(int value);

/**
 * Round C2 (CONTROLS.md 3): 1 when the menus read the menu layout (the PS2 layout by position, the fixed menu keys,
 * menu_back), i.e. not classic = 1 (then the menus read the bindings, which are the defaults there: the PS2's own).
 */
int PlatInputMenuLayout(void);

/**
 * Rebinding's capture. Begin: the players' inputs are held back (the game sees none) until the next press of the
 * family's kind after everything was released: a key (Esc cancels; the console's grave key is refused), or a gamepad
 * button, trigger, d-pad direction or (round C2) stick direction pushed past half way. Poll: 0 still waiting, 1 a
 * press (@p binding: its SDL name), -1 cancelled. End: the inputs stay held back until everything is released (a
 * stick back under half way), so the press reaches no one.
 */
void PlatInputCaptureBegin(int family);
int PlatInputCapturePoll(char* binding, int size);
void PlatInputCaptureEnd(void);

/**
 * Samples one player (cPCPadDevice::sampleButtons, on the EE thread that runs the vblank tick). Player 0's call also
 * advances the script's frame. @return the number of values written (kPlatInputValues), or 0 when no device is
 * connected for @p player (the game's "no pad in this port"). Round C1: PlatInputSampleLine with no ring line.
 */
int PlatInputSample(int player, float* values, int maxValues);

/** cPCPadDevice::setActuator: motor @p actuator (0 big, 1 small) of @p player at @p level (0..1). */
void PlatInputSetActuator(int player, int actuator, float level);

/**
 * Online N1 (pc/net/race.cpp): port @p player counts as connected (on 1) although no device or script drives it: a
 * networked race feeds the other machines' humans' pads tick by tick, and the game must not see them unplugged.
 */
void PlatInputSetConnected(int player, int on);

/**
 * Online N1: the port of this machine's human in a networked race (-1: none, the server). When it is not 0, its
 * rumble goes to player 1's device (the one this machine plays with) and every other port's is dropped; 0 restores
 * the normal routing (each port to its own player).
 */
void PlatInputRouteRumble(int port);

/**
 * Round N3F (pc/net/race.cpp): with @p on 1 every port's samples are neutral (every button released, the sticks
 * centred, the ports still connected; the script's frames still count) until 0: an online race's load, pre-race and
 * barrier, which no machine's own pad may reach (a press there cut that machine's pre-race short: a desync;
 * docs/online/RACE.md section 3). Any thread.
 */
void PlatInputSetNeutral(int on);

/**
 * Round N3G: the PS2 buttons player 1 pressed (released, then down) while the samples were held neutral, since the
 * last call; cleared by it. A button already down when the hold began counts only after a release. Presentation only
 * (pc/net/race.cpp: the intro's skip, which the game never sees; the replay viewer's controls). Round RM1: in the menu
 * context the buttons as the menus read them (sPlatPadLine::menu: the pads by position with menu_back's swap, the
 * fixed menu keys), so they match the prompts there; in gameplay the bindings'. Any thread.
 */
unsigned int PlatInputNeutralPresses(void);

/** Round FCAM: the free camera's pad (PlatInputFreeCamPad): a PS2 button word and the axes lx ly rx ry l2 r2. */
typedef struct sPlatFreeCamPad {
    unsigned buttons;           ///< the PS2 button word (the script's bit layout: 0x0001 Select .. 0x8000 Square)
    float axis[6];              ///< the sticks (-1..1, y < 0 up, past the dead zone) and the triggers (0..1)
} sPlatFreeCamPad;

/**
 * Round FCAM (pc/freecam.cpp): with @p on 1 every port's samples are neutral (as PlatInputSetNeutral: the riders get
 * no input) and the free camera reads the inputs instead (PlatInputFreeCamPad, PlatInputKeyDown, PlatInputKeyTake);
 * with 0 the samples stay neutral until every input is released, so nothing pressed for the camera reaches the game.
 * Any thread.
 */
void PlatInputSetFreeCam(int on);
/**
 * Round FCAM: player 1's pad for the free camera: the script's state at the last sample and player 1's gamepads read
 * by position (the default layout: the camera's controls are fixed, the user's bindings stay the game's), merged.
 * Any thread.
 */
void PlatInputFreeCamPad(sPlatFreeCamPad* out);
/** Round FCAM: 1 while physical key @p scancode (SDL's) is down (Windows; never while the console has the keys). */
int PlatInputKeyDown(int scancode);
/** Round FCAM: the presses of key @p scancode since the last call (a press and release within a frame count). */
int PlatInputKeyTake(int scancode);

/** The pad frame of the last sample (-1 before the first): for logs and frame-dump correlation. */
int PlatInputFrame(void);

/** Round FP2 (the test switch SSX3_TEST_PICTURE_MS): 1 while the game swaps modules (cAppMan::LoadState not idle: a
 *  loading screen). */
int PlatAppLoading(void);

/**
 * Round N3E (a test's press, pc/net's SSX3_NET_PAUSE): PS2 button word @p buttons is held on @p player's next
 * @p frames pad samples as a script entry's would be (merged with the script and the live device). Any thread.
 */
void PlatInputTestPress(int player, unsigned int buttons, int frames);

/**
 * Round P1 (plat/perf): the pad lines the game has taken from its pad cache so far (read by cSSXApp::preUpdate, or
 * dropped by the main loop's flushes): the lines cached (PlatInputFrame() + 1) minus those still unread; -1 before the
 * cache exists. Implemented in plat/cheats.cpp (it reads the game's cPadCache).
 */
int PlatInputLinesRead(void);

/**
 * SDL side (Windows; plat/window.c calls these on the window thread). PlatInputSdlInit starts SDL's gamepad
 * subsystem after the video one and opens the connected pads; PlatInputSdlEvent takes each polled event (an
 * SDL_Event*; returns 1 when it was an input event); PlatInputSdlUpdate, after the events, reads the pads and the
 * keyboard into the players' state and sends rumble changes.
 */
void PlatInputSdlInit(void);
int PlatInputSdlEvent(const void* sdlEvent);
void PlatInputSdlUpdate(void);
/** Releases every key the keyboard pad holds (plat/console opening: its keys must not stay held for the game). */
void PlatInputReleaseKeys(void);

// ---- round C1: the consumed pad line (docs/port/CONTROLS.md 1.3 and 12) -------------------------------------------
//
// The game samples the pads into cPadCache's 30-line ring at the vblank and consumes one line per logic step
// (cSSXApp::preUpdate). The controls' filters (the menu layout, the keyboard's Spin layer, the punch guard) run when
// a line is consumed, in the hook pad_line (pc/controls/state.cpp), with the rider's state after the last tick. What
// they need of the sample is kept here, per ring line and player: the side data below, written by the sample of that
// line. Nothing here changes a sample: the line in the ring is today's.

/** The game's context for the pad (CONTROLS.md 3): its menus, or gameplay (a rider the bindings drive). */
enum ePlatInputContext { kPlatContextMenu = 0, kPlatContextGameplay = 1 };

/** Side data flags. */
enum {
    kPlatLineHeld = 1               ///< the sample was held neutral (a capture, an online pre-race, the free camera)
};

/**
 * What plat/input knew of one player's sample of one ring line (CONTROLS.md 1.3). A line is made of the keys bound
 * to the 24 values (the keyboard player's live keys and the script's key= items) and every other source (gamepads,
 * the script's other items, a test's press, the title's any input, the on-screen keyboard's Esc): @c keys and
 * @c base. PlatInputLineCompose makes the line from them again, with any key mask.
 */
typedef struct sPlatPadLine {
    int valid;                      ///< written by the sample of this line (0: never sampled)
    int frame;                      ///< the pad frame of the sample (PlatInputFrame)
    unsigned stamp;                 ///< the rider-state stamp at the sample (PlatInputRiderStamp)
    int context;                    ///< the context at the sample (PlatInputContext: the line consumed before it)
    unsigned flags;                 ///< kPlatLine*
    unsigned keys;                  ///< bit v: a key bound to value v (0..23) was down
    float base[kPlatInputValues];   ///< the line from every source but those keys
    float menu[kPlatInputValues];   ///< round C2: the line as the menus read it (CONTROLS.md 3; PlatInputMenuLayout)
} sPlatPadLine;

/**
 * The side data of ring line @p line (cPadCache::CacheReadPos at the consume, 0..29) for @p player, or 0 for an index
 * out of range. Only the EE thread (the sample and the consume) reads and writes it.
 */
const sPlatPadLine* PlatInputLine(int line, int player);

/**
 * The line made of @p side's base and the keys @p keys (a key mask as sPlatPadLine::keys): a button held by a key
 * reads 1; per stick axis the keys give -1, 0 or 1 (opposite keys cancel) and the larger magnitude of theirs and the
 * base's wins (the keys on a tie). With @p keys = side->keys it is the sampled line, but where a script's stick item
 * and a key hold one axis at the same magnitude, or two keys bound to one half-axis meet the opposite one.
 * @param out 24 values
 */
void PlatInputLineCompose(const sPlatPadLine* side, unsigned keys, float* out);

/**
 * cPCPadDevice::sampleButtons (paddevice.cpp): PlatInputSample into ring line @p line (cPadCache::CacheWritePos, the
 * line cacheInput fills; -1: unknown, no side data), keeping its side data.
 */
int PlatInputSampleLine(int player, int line, float* values, int maxValues);

/** The context of the line consumed last (ePlatInputContext; kPlatContextMenu before the first). Any thread. */
int PlatInputContext(void);
/** pc/controls/state.cpp, at each consumed line (before its filters): the context the game is in now. */
void PlatInputSetContext(int context);

/**
 * The rider-state stamp: pc/controls/state.cpp bumps it at each tick's end, re-simulated ticks too, once it has
 * published the riders' states (PlatInputRiderTick). A line whose side data holds an older stamp than the consume's
 * was sampled before the last tick ran: a filter run at the sample would have seen an older rider state.
 */
unsigned PlatInputRiderStamp(void);
void PlatInputRiderTick(void);

/**
 * Round C5 (docs/port/CONTROLS.md 6): the controllers. Each gamepad has an identity (VID:PID:serial, else
 * VID:PID:name, with #2, #3 for identical ones by connection order) and settings in controllers.ini beside
 * settings.ini (pc/controls/devices.h: the keys player, layout, vibration, prompts, stick_response, ls_deadzone,
 * rs_deadzone, stick_outer, l2_press, r2_press, trigger_release, trigger_mode; read-only name, twin, used). With
 * classic = 1 the file's settings are not applied (the PS2's values, every controller Auto) and nothing is saved.
 * Any thread.
 */
typedef struct sPlatController {
    char id[112];                   ///< its identity
    char name[64];
    int device;                     ///< ePlatDevice by SDL's type
    int open;                       ///< read now
    int connected;                  ///< SDL lists it (open, or closed for its twin, or set to Ignored)
    int player;                     ///< the player it drives now (0 / 1), -1: none
    int twinUsed;                   ///< closed: the same controller is read through its twin
    char twin[112];                 ///< that twin's identity ("": none known)
    int isVirtual;                  ///< another program's (Steam Input, an emulator's Xbox pad)
    int wireless;                   ///< 1, 0, or -1 unknown
    char backend[12];               ///< "HIDAPI", "XInput", "RawInput", "WGI", "Virtual" or ""
    unsigned short vid, pid;        ///< round C6: its USB vendor and product ids (the controller page's facts)
} sPlatController;

/** The known controllers (connected first, by connection order), up to @p max into @p out. @return how many */
int PlatInputControllers(sPlatController* out, int max);
/** Controller @p id's setting @p key as controllers.ini writes it, into @p out. @return 1, or 0 (unknown) */
int PlatInputControllerGet(const char* id, const char* key, char* out, int size);
/** Sets controller @p id's @p key to @p value (validated; written to controllers.ini). @return 1, or 0 */
int PlatInputControllerSet(const char* id, const char* key, const char* value);
/** A duplicate pair (@p id either one): the other one is read from now on. @return 1, or 0 (no pair) */
int PlatInputControllerSwap(const char* id);
/** Forgets controller @p id's settings and pair (the defaults again). @return 1, or 0 */
int PlatInputControllerForget(const char* id);
/** Rumbles controller @p id and blinks its player light for a second (the Controls page's Identify). */
void PlatInputControllerIdentify(const char* id);
/**
 * Player @p player's controller: the gamepad driving it now, else the one that drove it last this run, into @p id.
 * @return 1 when it has one, else 0
 */
int PlatInputPlayerController(int player, char* id, int size);
/**
 * The migration (round C5): player @p player's controller, when seen for the first time and never changed, takes
 * @p layout (0 Default, 1 Pro) and @p vibration (0 off, else on) from the game's own rows for that player (its save).
 * @return 1 when it did
 */
int PlatInputControllerAdopt(int player, int layout, int vibration);
/**
 * A new duplicate pair's notice, once (taken: not given again): the closed one's name into @p closedName, the read
 * one's into @p usedName and its identity into @p usedId (for PlatInputControllerSwap). @return 1 when one was due
 */
int PlatInputControllerNotice(char* closedName, int closedSize, char* usedName, int usedSize, char* usedId,
                              int idSize);
/**
 * Round C5 (CONTROLS.md 6.3 rule 4): Multi Play entered (1: its front end and its events, pc/controls/players.cpp
 * from the main menu's choice) or left (0). Player 2 has a gamepad only in Multi Play.
 */
void PlatInputSetMultiPlay(int on);

// ---- round C6: the controllers screen (docs/port/CONTROLS.md 6.6; pc/controls.cpp, pc/controls/devicepage.cpp) ----

/**
 * The keyboard's player (CONTROLS.md 6.2): 0 / 1, or -1 not used. Set: from now on (written to controllers.ini;
 * SSX3_KEYBOARD still decides at the next start). Any thread.
 */
int PlatInputKeyboardPlayer(void);
void PlatInputSetKeyboardPlayer(int player);
/**
 * The keyboard's layout (0 Default, 1 Pro), or -1 not set yet: the game's row of its player is then left as it is and
 * adopted at the next event's start (pc/controls/players.cpp). Set: written to controllers.ini. Any thread.
 */
int PlatInputKeyboardLayout(void);
void PlatInputSetKeyboardLayout(int layout);

/** A controller's inputs as read (the pads thread's last read): SDL's buttons and axes. */
typedef struct sPlatPadRaw {
    unsigned long long buttons;     ///< bit b: SDL_GamepadButton b is down (the face buttons by position: ePlatPadInput)
    short axes[6];                  ///< left x, left y, right x, right y (-32768..32767, y < 0 up), the triggers 0..32767
} sPlatPadRaw;

/** Controller @p id's inputs now into @p out. @return 1 when it is open (else @p out is zeroed). Any thread. */
int PlatInputControllerRaw(const char* id, sPlatPadRaw* out);

/**
 * The 24 values (input.h's order) that @p raw gives through the gameplay bindings (CONTROLS.md 2), with @p trig (L2,
 * R2: the levels past the press points, PcDevTriggerRead) and @p sticks (the axes lx ly rx ry through the stick
 * response) worked out by the caller, so a page can show its staged settings. Any thread.
 */
void PlatInputPadValues(const sPlatPadRaw* raw, const float* trig, const float* sticks, float* out);

/** PlatInputControllerHold's modes. */
enum ePlatHold {
    kPlatHoldNone = 0,
    kPlatHoldSticks = 1,            ///< its sticks and triggers reach no one (the dead zones' view); the rest plays
    kPlatHoldAll = 2                ///< its every input reaches no one, nor claims a player (the input test)
};

/**
 * The controller page's live views (CONTROLS.md 6.6): controller @p id held in @p mode (ePlatHold); its player stays
 * connected. kPlatHoldNone (or @p id 0 / ""): the hold ends, and that controller stays idle until every input of it is
 * released (the back button held to leave reaches no one). Any thread.
 */
void PlatInputControllerHold(const char* id, int mode);

/** A test buzz on controller @p id: @p percent strength for half a second (its vibration's row). Any thread. */
void PlatInputControllerBuzz(const char* id, int percent);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_INPUT_H */
