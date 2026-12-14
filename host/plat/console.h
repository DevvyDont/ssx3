// Host platform layer: plat/console, the developer console (round C1; docs/port/CONSOLE.md). Never compiled by the
// PS2 build.
//
// A Quake-style drop-down console. The grave key (SDL_SCANCODE_GRAVE: the key left of 1, whatever the layout) opens
// and closes it, Escape closes it; the setting console = 0 (plat/settings.h) disables the key. While it is open, typed
// text goes to its input line and the game's keyboard pad gets no keys (gamepads still work); the game keeps running.
//
// Three threads' worth of entry points, one lock:
// - the window thread (plat/window.c's pump; Windows only): PlatConsolePump and PlatConsoleSdlEvent edit the input
//   line and queue a command line on Enter. Nothing there touches game state.
// - the game thread, at the end of each frame (cNullGraphicsMan::DrawFrame, after the present): PlatConsoleFrame runs
//   the queued lines and the due SSX3_CONSOLE_SCRIPT entries, then the game commands' per-frame work (plat/cheats.cpp).
// - the back ends' present: PlatConsoleView copies what to draw (host/gfx/console.cpp draws it).
// Every command line and every reply line also goes to the log (stderr: "[console] ...").
//
// Commands are rows of a table (sPlatConsoleCommand): the generic ones (help, clear, echo) in console.c, the game's in
// plat/cheats.cpp (kPlatGameCommands). A handler runs on the game thread and answers with PlatConsolePrint.
//
// Testing without a screen (both hosts):
//   SSX3_CONSOLE_SCRIPT="FRAME:LINE;FRAME:LINE..."  runs LINE at the first frame end at or after pad frame FRAME (the
//       pad script's frame numbers: plat/input.h PlatInputFrame). A LINE of "!open" / "!close" shows / hides the
//       console, "!type TEXT" puts TEXT in the input line (as if typed); any other LINE runs as a typed command.
//   SSX3_CONSOLE_SDLTEST="FRAME:TOKEN,TOKEN..;FRAME:.."  (Windows) pushes synthetic SDL events at pad frame FRAME
//       through the window's real event path: grave esc enter tab bs del left right home end up down pgup pgdn (a key
//       press and release each), t=TEXT (a text-input event); round FCAM: kd=KEY / ku=KEY / k=KEY (any key by its SDL
//       scancode name: a press, a release, both), mm=DX/DY (a relative mouse motion), mw=N (wheel steps).
#ifndef HOST_PLAT_CONSOLE_H
#define HOST_PLAT_CONSOLE_H
#ifdef __cplusplus
extern "C" {
#endif

/** A console command: a row of a command table. */
typedef struct sPlatConsoleCommand {
    const char* name;       ///< what is typed (lower case, no blanks)
    const char* usage;      ///< its arguments, e.g. "[on|off]" ("" for none)
    const char* help;       ///< one line for `help`
    /** Runs the command on the game thread: @p argv[0] is its name, @p argc counts it. Replies: PlatConsolePrint. */
    void (*handler)(int argc, char** argv);
} sPlatConsoleCommand;

/** The game's commands (plat/cheats.cpp) and their number: add a row there to add a command. */
extern const sPlatConsoleCommand kPlatGameCommands[];
extern const int kPlatNumGameCommands;

/**
 * The game's per-frame work (plat/cheats.cpp), called by PlatConsoleFrame after the commands: multi-frame commands
 * (spectral's code entry) advance here.
 */
void PlatCheatsFrame(void);

/**
 * The console's rider changes (plat/cheats.cpp, round T5F8), once per AI tick just before cAI::update (pc/hooks.cpp,
 * tick_input): a live tick makes the ones asked for since the last tick and keeps them by tick; every tick, a replay's
 * and a rollback's re-simulated ones (@p resimulated) too, makes the kept ones of its tick again.
 */
void PlatCheatsTick(int resimulated);

/** Adds a line (printf format; '\n' splits it) to the scrollback and the log. Any thread. */
void PlatConsolePrint(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

/** Whether the console is open (drawn and taking the keyboard). */
int PlatConsoleIsOpen(void);

/** Opens (@p open 1) or closes (0) the console. Any thread. */
void PlatConsoleSetOpen(int open);

/**
 * Game thread, at the end of each frame: runs the queued command lines and the due SSX3_CONSOLE_SCRIPT entries, then
 * PlatCheatsFrame. Game state is only ever touched from here.
 */
void PlatConsoleFrame(void);

/**
 * Window thread, once per pump before its events (Windows): pushes the due SSX3_CONSOLE_SDLTEST events. @p sdlWindow
 * is the SDL_Window*.
 */
void PlatConsolePump(void* sdlWindow);

/**
 * Window thread (Windows): offers one polled SDL event (an SDL_Event*) to the console. The grave key toggles it; while
 * it is open every key and text event is the console's. @p sdlWindow is the SDL_Window* (for text input).
 * @return 1 when the console took the event (the game must not see it)
 */
int PlatConsoleSdlEvent(const void* sdlEvent, void* sdlWindow);

/** What the drawing needs, copied under the lock (PlatConsoleView). */
enum { kPlatConsoleCols = 160, kPlatConsoleViewLines = 64 };
typedef struct sPlatConsoleView {
    int numLines;                                       ///< lines in @c lines, oldest first (the newest is last)
    char lines[kPlatConsoleViewLines][kPlatConsoleCols];
    char input[kPlatConsoleCols];                       ///< the input line (its tail when longer)
    int cursor;                                         ///< the cursor's column in @c input
    int scrolled;                                       ///< lines scrolled back from the newest (PageUp / PageDown)
} sPlatConsoleView;

/**
 * Copies the newest @p maxLines (at most kPlatConsoleViewLines) scrollback lines, after the scroll position, and the
 * input line into @p view. @return 1 when the console is open (else @p view is untouched and nothing is drawn)
 */
int PlatConsoleView(sPlatConsoleView* view, int maxLines);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_CONSOLE_H */
