// pc/controls/devices.h: the controllers core (round C5; docs/port/CONTROLS.md section 6, docs/port/INPUT.md
// "Controllers"). Host build only; never compiled by the PS2 build.
//
// A pure model: no SDL, no threads, no files. plat/input (host/plat/input.c) owns one model under its lock and feeds
// it what SDL reports and when; the self-test (pc/controls/devtest.c, tools/pc/devices_selftest.sh) feeds it scripted
// events. It holds:
//   - **the registry:** every controller seen this run or remembered in controllers.ini, by identity: VID:PID:serial
//     when the device has a serial, else VID:PID:name, with #2, #3 for identical ones by connection order;
//   - **which ones to open:** a controller set to Ignored is never opened (asked before SDL opens it, by VID, PID and
//     name; one with a serial is closed again once its serial shows it is the ignored one), nor the closed one of a
//     known pair while the kept one is open;
//   - **assignment (6.3):** one gamepad drives a player at a time (its active gamepad). Player 1 = the first gamepad
//     to send input (a button, or a stick or trigger past half); another one takes Player 1 over by pressing a button
//     while Player 1's has been idle for pad_takeover_ms (decided kPcDevWindowMs later, so a duplicate moving in step
//     never takes it); Player 2 only in Multi Play: the next gamepad to press a button alone (no press on Player 1's
//     within kPcDevWindowMs), kept until Multi Play is left; Player 1 / Player 2 fixed by the setting; Not used;
//   - **duplicates (6.5):** one controller seen twice: the same serial on two devices (at once), or presses in step
//     (within kPcDevWindowMs of each other, any button: Steam may map by label) kPcDevTwinPresses times in a row with
//     no press on one alone. The virtual one is kept (SDL's virtual flag, Valve's VID, a Steam handle, or an Xbox pad
//     on XInput beside a Switch / PlayStation pad), the other is closed; the pair is remembered (twin, used), a notice
//     is due once per new pair, and Swap uses the other one;
//   - the stick response (the PS2's curve, Radial) and the triggers (press point, release, Rapid) as pure functions,
//     and controllers.ini's text.
// Times are milliseconds on one clock (plat/input: SDL's ticks). With classic set the file's settings are not applied
// (every controller Auto with the defaults: the PS2's values) and nothing is saved.
#ifndef PC_CONTROLS_DEVICES_H
#define PC_CONTROLS_DEVICES_H
#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcDevMax = 24,                 ///< controllers known: open, present or remembered
    kPcDevIdMax = 112,              ///< an identity: "054C:0CE6:" + a serial or a name, "#9"
    kPcDevNameMax = 64,
    kPcDevPlayers = 2,              ///< the game's local players (the PS2's two ports)
    kPcDevWindowMs = 25,            ///< presses this close are one moment: a twin's, and the "alone" test
    kPcDevTwinPresses = 6,          ///< presses in step, in a row, that make two devices one controller
    kPcDevPressRing = 8,            ///< a device's recent presses kept
    kPcDevPending = 4               ///< decisions waiting for their window (takeovers, Player 2)
};

/** A controller's Player setting (CONTROLS.md 6.3, 6.4). */
enum ePcDevPlayer { kPcDevAuto, kPcDevPlayer1, kPcDevPlayer2, kPcDevNotUsed, kPcDevIgnored };
/** Its button prompts (6.4: refines the global button_prompts = auto). */
enum ePcDevPrompts { kPcDevPromptsAuto, kPcDevPromptsXbox, kPcDevPromptsPlayStation, kPcDevPromptsSwitch,
                     kPcDevPromptsPS2 };
/** Its stick response (section 7). */
enum ePcDevStick { kPcDevStickPS2, kPcDevStickRadial };
/** Its triggers' mode (section 7). */
enum ePcDevTriggerMode { kPcDevThreshold, kPcDevRapid };

/** A controller's settings (controllers.ini; the defaults are the PS2's: PcDevDefaults). */
typedef struct PcDevSettings {
    int player;                     ///< ePcDevPlayer
    int layout;                     ///< 0 Default, 1 Pro (the game's cControlMap: INPUT.MAP / INPUT2.MAP)
    int vibration;                  ///< percent: 100, 75, 50, 25 or 0 (off)
    int prompts;                    ///< ePcDevPrompts
    int stick;                      ///< ePcDevStick
    int lsDeadzone, rsDeadzone;     ///< Radial: percent of the travel, 0..50 (25)
    int stickOuter;                 ///< percent of the travel read as full, 0..30 (0)
    int l2Press, r2Press;           ///< 255ths of the travel, 3..153 (30: today's 30 / 255, 12 %)
    int triggerRelease;             ///< 255ths below the press point that still hold, 0..51 (0)
    int triggerMode;                ///< ePcDevTriggerMode
} PcDevSettings;

/** What SDL tells about a device (plat/input fills it; the serial only once it is open). */
typedef struct PcDevFacts {
    unsigned short vid, pid;
    char name[kPcDevNameMax];
    char serial[kPcDevNameMax];     ///< "" when it has none (or is not open)
    int device;                     ///< ePlatDevice (host/plat/input.h) by SDL's type
    int realDevice;                 ///< ePlatDevice by SDL's real type
    int isVirtual;                  ///< SDL's virtual flag, Valve's VID (Steam Input) or a Steam handle
    int xinput;                     ///< on SDL's XInput back end
    int wireless;                   ///< 1 wireless, 0 wired, -1 unknown
    char backend[12];               ///< "HIDAPI", "XInput", "RawInput", "WGI", "DirectInput", "Virtual" or ""
} PcDevFacts;

/** One recent press (the twin and "alone" tests). */
typedef struct PcDevPress {
    long long at;                   ///< ms
    unsigned int matched;           ///< bit e: matched by a press of entry e within the window
} PcDevPress;

/** One controller. */
typedef struct PcDev {
    char id[kPcDevIdMax];           ///< identity ("": a free entry)
    PcDevFacts facts;               ///< as last seen
    PcDevSettings set;
    char twin[kPcDevIdMax];         ///< the same controller's other identity ("": none known)
    int twinUsed;                   ///< 1: this one is closed for its twin (used = twin)
    int saved;                      ///< controllers.ini holds it (or will at the next write)
    int fresh;                      ///< first seen this run, the defaults, unchanged (not written: PcDevAdopt)
    int noticeDue;                  ///< a new pair found: the notice waits (on the closed one)
    // this run's
    int present;                    ///< SDL lists it (open or not)
    int open;                       ///< plat/input has it open
    unsigned int handle;            ///< plat/input's handle (SDL's instance id) while present
    unsigned int order;             ///< connection serial (identities' #n, the earlier of a pair)
    int closeAsked;                 ///< open, but the model wants it closed (Ignored, its twin used)
    int inherit;                    ///< a Swap: the player it takes when it opens (-1: none)
    long long lastActivity;         ///< ms of its last input (a button down, a stick or trigger past 25 %); -1
    long long lastPress;            ///< ms of its last button press; -1
    long long pressTimes[kPcDevPressRing];  ///< its last presses (ring; -1 unused), for the "alone" test
    int pressNext;
    PcDevPress presses[kPcDevPressRing];    ///< presses still inside the window, for the twin test
    int numPresses;
    int corr[kPcDevMax];            ///< presses in step with each entry, in a row
} PcDev;

/** A decision waiting for its window. */
typedef struct PcDevPendingDecision {
    int dev, player;
    long long at;
} PcDevPendingDecision;

/** The model. Zero it, then PcDevInit. */
typedef struct PcDevModel {
    PcDev dev[kPcDevMax];
    int active[kPcDevPlayers];      ///< each player's active gamepad (an entry), -1: none
    int keyboard;                   ///< the keyboard's player (0 / 1), -1: not used
    int keyboardLayout;             ///< round C6: the keyboard's layout (0 Default, 1 Pro), -1: not set yet (the
                                    ///< game's row of its player is adopted at the next event's start)
    int multiPlay;                  ///< in Multi Play (its front end and its events): Player 2 exists
    int takeoverMs;                 ///< pad_takeover_ms
    int classic;                    ///< classic = 1: settings not applied, nothing saved
    unsigned int orderNext;
    PcDevPendingDecision pending[kPcDevPending];
    int numPending;
    int dirty;                      ///< controllers.ini to write
    unsigned int generation;        ///< raised by every change of what is open, closed or active
    long long now;                  ///< the newest time given
} PcDevModel;

/** The PS2's defaults (CONTROLS.md 6.4, 7). */
void PcDevDefaults(PcDevSettings* s);
/** Starts @p m (zeroed): no entries, no active gamepads, the keyboard on Player 1, takeover 1000 ms. */
void PcDevInit(PcDevModel* m, int classic, int takeoverMs);

// ---- controllers.ini ----
/** Reads controllers.ini's text @p text into @p m's registry (entries saved; the keyboard's player). */
void PcDevParse(PcDevModel* m, const char* text);
/** Writes the registry's kept entries (saved or changed; not fresh) as controllers.ini's text. @return its length */
int PcDevFormat(const PcDevModel* m, char* out, int size);
/**
 * The VID / PID pairs every remembered controller of which is set to Ignored, as SDL's hint
 * SDL_GAMECONTROLLER_IGNORE_DEVICES takes them ("0x057E/0x2009,..."), into @p out. @return how many
 */
int PcDevIgnoreHint(const PcDevModel* m, char* out, int size);

// ---- devices coming and going (plat/input's pads thread) ----
/**
 * SDL lists a device not open yet (@p facts without a serial): whether to open it. 0 (logged): set to Ignored, or
 * the closed one of a pair whose kept one is open; it is then noted present (its entry, when one matches).
 */
int PcDevArrive(PcDevModel* m, unsigned int handle, const PcDevFacts* facts, long long now);
/** It is open (@p facts with its serial): its entry (made with the defaults when new), or -1 (the registry full). */
int PcDevOpened(PcDevModel* m, unsigned int handle, const PcDevFacts* facts, long long now);
/** plat/input closed entry @p d (closeAsked), the device still present. */
void PcDevClosed(PcDevModel* m, int d);
/** The device with @p handle is gone (open or not). */
void PcDevGone(PcDevModel* m, unsigned int handle);
/** The open entry with @p handle, or -1. */
int PcDevByHandle(const PcDevModel* m, unsigned int handle);
/** The entry with identity @p id, or -1. */
int PcDevById(const PcDevModel* m, const char* id);

// ---- input and time ----
/**
 * Entry @p d's input this poll: @p press a button went down (by position, any), @p claim the same or a stick or
 * trigger crossed half way, @p activity a button is down or a stick or trigger is past 25 %.
 */
void PcDevInput(PcDevModel* m, int d, long long now, int press, int claim, int activity);
/** The model's time moved on: decisions whose window has passed are made, old presses dropped. */
void PcDevStep(PcDevModel* m, long long now);
/** Multi Play entered (1) or left (0): Player 2 exists only in it. */
void PcDevSetMultiPlay(PcDevModel* m, int on);

// ---- what plat/input reads ----
/** The entry @p d's settings in effect (classic: the defaults, Auto). */
const PcDevSettings* PcDevSettingsOf(const PcDevModel* m, int d);
/** Player @p p's active gamepad (an entry), or -1. */
int PcDevActive(const PcDevModel* m, int p);
/** The player entry @p d drives (0 / 1), or -1: its light. */
int PcDevPlayerOf(const PcDevModel* m, int d);
/**
 * Whether player @p p reads as a connected pad: Player 1 always; Player 2 while it has an active gamepad, the
 * keyboard, a gamepad fixed to it, or a gamepad that could become it in Multi Play (the main menu's check).
 */
int PcDevPlayerPresent(const PcDevModel* m, int p);
/** The ePlatDevice whose pictures entry @p d's prompts show (its setting, else its SDL type). */
int PcDevPromptDevice(const PcDevModel* m, int d);

// ---- settings (the Controls page; controllers.ini's keys) ----
/** Entry @p d's setting @p key ("player", "layout", ..., "used") as controllers.ini writes it, into @p out. */
int PcDevGet(const PcDevModel* m, int d, const char* key, char* out, int size);
/** Sets entry @p d's @p key to @p value (validated). @return 1, or 0 (an unknown key, a bad value) */
int PcDevSet(PcDevModel* m, int d, const char* key, const char* value);
/** A pair: the other one is used (the kept one closed, the closed one opened, the player handed over). @return 1 */
int PcDevSwap(PcDevModel* m, int d);
/** Forgets entry @p d's settings and pair (back to the defaults; reopened when it was closed). @return 1 */
int PcDevForget(PcDevModel* m, int d);
/**
 * Round C5's migration: player @p p's active gamepad, when fresh (first seen, never changed), takes @p layout and
 * @p vibration (the game's own rows for that player, from its save). @return 1 when it did
 */
int PcDevAdopt(PcDevModel* m, int p, int layout, int vibration);
/** A pair whose notice is due: the closed entry (its twin the kept one), or -1. */
int PcDevNoticeDue(const PcDevModel* m);

// ---- sticks and triggers (CONTROLS.md section 7) ----
/**
 * The PS2's curve on one half-axis, as cPS2PadDevice::sampleButtons computes it from the DualShock 2's byte @p raw
 * (0..255): @p positive 0 the low half ((79 - raw) * 255 / 79), 1 the high half ((raw - 176) * 255 / 79), below 0
 * read as 0, times 1/255 in float.
 */
float PcDevPs2Half(int raw, int positive);
/** An SDL axis value (-32768..32767) as the DualShock 2's byte: (v + 32768) >> 8. */
int PcDevPs2Raw(int v);
/** A stick (SDL's x, y) through the PS2's curve per axis: @p x, @p y -1..1 (y < 0 up). */
void PcDevStickPs2(int x, int y, float* ox, float* oy);
/**
 * A stick through a radial dead zone @p deadzone (0..0.5) and outer edge @p outer (0..0.3), rescaled so the dead
 * zone's edge reads 0 and 1 - outer reads full (outer 0: today's ReadStick exactly).
 */
void PcDevStickRadial(int x, int y, float deadzone, float outer, float* ox, float* oy);
/** A trigger's state across reads (Rapid's low / high points, the release's hold). */
typedef struct PcDevTrigger {
    int held;
    float low, high;
} PcDevTrigger;
/**
 * A trigger @p v (0..32767) with press point @p press and release @p release (255ths) in mode @p mode: 0 at rest,
 * else the value past the press point rescaled to 0..1 (Threshold, release 0: today's ReadTrigger exactly); a held
 * trigger under its press point reads 1/255.
 */
float PcDevTriggerRead(PcDevTrigger* t, int v, int press, int release, int mode);

#ifdef __cplusplus
}
#endif
#endif /* PC_CONTROLS_DEVICES_H */
