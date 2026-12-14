// Host platform layer: plat/console, the developer console (see console.h; docs/port/CONSOLE.md). Never compiled by
// the PS2 build.
#include "console.h"
#include "gfxsettings.h"
#include "perf.h"

#include "hostlog.h"
#include "input.h"
#include "settings.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    kScrollLines = 512,     ///< scrollback ring
    kInputMax = 200,        ///< input line length (without the terminator)
    kHistoryMax = 32,       ///< remembered command lines
    kQueueMax = 16,         ///< command lines waiting for the game thread
    kMaxArgs = 16,          ///< words per command line
    kScriptMax = 64         ///< SSX3_CONSOLE_SCRIPT / SSX3_CONSOLE_SDLTEST entries
};

// ---- the shared state (gLock) ---------------------------------------------------------------------------------------

static volatile int gLock;
static char (*gScroll)[kPlatConsoleCols];  // the scrollback ring, kScrollLines lines: heap, by the first AddLine
static int gScrollCount;                    // lines ever added (the ring holds the last kScrollLines)
static int gScrolled;                       // PageUp / PageDown: lines back from the newest
static char gInput[kInputMax + 1];
static int gInputLen, gCursor;
static char gHistory[kHistoryMax][kInputMax + 1];
static int gHistoryCount;                   // lines ever added
static int gHistoryPos = -1;                // Up / Down: the history line being shown (-1: the line being typed)
static char gQueue[kQueueMax][kInputMax + 1];
static int gQueueHead, gQueueTail;          // gQueue[gQueueHead % kQueueMax] is the oldest
static volatile int gOpen;

/** Takes the console's spinlock (the shared state: scrollback, input line, history, queue). */
static void Lock(void)
{
    while (__sync_lock_test_and_set(&gLock, 1))
        ;
}

/** Releases the spinlock. */
static void Unlock(void)
{
    __sync_lock_release(&gLock);
}

// ---- output ---------------------------------------------------------------------------------------------------------

/** One scrollback line (clipped to the line length) into the ring and the log. Takes the lock. */
static void AddLine(const char* text, int len)
{
    char line[kPlatConsoleCols];
    if (len >= kPlatConsoleCols)
        len = kPlatConsoleCols - 1;
    memcpy(line, text, (size_t)len);
    line[len] = 0;
    HostLog("console", "%s", line);
    Lock();
    if (!gScroll && !(gScroll = calloc(kScrollLines, sizeof *gScroll))) {
        Unlock();
        return;                             // no ring: the line is in the log only
    }
    memcpy(gScroll[gScrollCount % kScrollLines], line, (size_t)len + 1);
    gScrollCount++;
    if (gScrolled)
        gScrolled++;                        // keep the view where the reader left it
    Unlock();
}

void PlatConsolePrint(const char* fmt, ...)
{
    char text[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    const char* s = text;
    for (;;) {
        const char* nl = strchr(s, '\n');
        AddLine(s, nl ? (int)(nl - s) : (int)strlen(s));
        if (!nl)
            break;
        s = nl + 1;
    }
}

int PlatConsoleIsOpen(void)
{
    return gOpen;
}

int PlatConsoleView(sPlatConsoleView* view, int maxLines)
{
    if (!gOpen)
        return 0;
    if (maxLines > kPlatConsoleViewLines)
        maxLines = kPlatConsoleViewLines;
    if (maxLines < 0)
        maxLines = 0;
    Lock();
    int avail = gScrollCount < kScrollLines ? gScrollCount : kScrollLines;
    int scrolled = gScrolled;
    if (scrolled > avail - maxLines)
        scrolled = avail - maxLines > 0 ? avail - maxLines : 0;
    int end = gScrollCount - scrolled;      // one past the newest line shown
    int n = avail - scrolled < maxLines ? avail - scrolled : maxLines;
    for (int i = 0; i < n; i++)
        memcpy(view->lines[i], gScroll[(end - n + i) % kScrollLines], kPlatConsoleCols);
    view->numLines = n;
    view->scrolled = scrolled;
    int from = gCursor > kPlatConsoleCols - 4 ? gCursor - (kPlatConsoleCols - 4) : 0;
    int len = gInputLen - from < kPlatConsoleCols - 1 ? gInputLen - from : kPlatConsoleCols - 1;
    memcpy(view->input, gInput + from, (size_t)len);
    view->input[len] = 0;
    view->cursor = gCursor - from;
    Unlock();
    return 1;
}

// ---- the generic commands -------------------------------------------------------------------------------------------

static void CmdHelp(int argc, char** argv);
static void CmdClear(int argc, char** argv);
static void CmdEcho(int argc, char** argv);
static void CmdSet(int argc, char** argv);
static void CmdGet(int argc, char** argv);
static void CmdDisplay(int argc, char** argv);

static const sPlatConsoleCommand kGenericCommands[] = {
    {"help", "[command]", "lists the commands, or shows one command's usage", CmdHelp},
    {"clear", "", "clears the console's scrollback", CmdClear},
    {"echo", "text...", "prints its arguments", CmdEcho},
    {"perf", "[on|off|toggle|items LIST]", "the performance overlay (FPS, CPU / GPU time, latency; TELEMETRY.md); "
                                          "no argument: the current values", PlatPerfCommand},
    {"set", "KEY VALUE", "round O2: a setting (settings.ini's keys, or a Graphics Options row: resolution, refresh, "
                         "perf_fps ...), applied at once and saved", CmdSet},
    {"get", "KEY", "round O2: a setting's value now (and a row's choices)", CmdGet},
    {"display", "begin|keep|revert", "round O2: try display changes (set window_mode ...), then keep or revert them",
     CmdDisplay},
};
enum { kNumGeneric = sizeof kGenericCommands / sizeof kGenericCommands[0] };

/** The command named @p name (generic first, then the game's), or 0. */
static const sPlatConsoleCommand* FindCommand(const char* name)
{
    for (int i = 0; i < kNumGeneric; i++)
        if (!strcmp(kGenericCommands[i].name, name))
            return &kGenericCommands[i];
    for (int i = 0; i < kPlatNumGameCommands; i++)
        if (!strcmp(kPlatGameCommands[i].name, name))
            return &kPlatGameCommands[i];
    return 0;
}

/** Command @p i of the generic table followed by the game's (0 past the end): for help and completion. */
static const sPlatConsoleCommand* CommandAt(int i)
{
    if (i < kNumGeneric)
        return &kGenericCommands[i];
    i -= kNumGeneric;
    return i < kPlatNumGameCommands ? &kPlatGameCommands[i] : 0;
}

/** `help [command]`: every command with its usage and help line, or one command's. */
static void CmdHelp(int argc, char** argv)
{
    if (argc > 1) {
        const sPlatConsoleCommand* c = FindCommand(argv[1]);
        if (!c)
            PlatConsolePrint("help: no command '%s'", argv[1]);
        else
            PlatConsolePrint("%s %s: %s", c->name, c->usage, c->help);
        return;
    }
    PlatConsolePrint("commands (Tab completes, Up / Down recall, PageUp / PageDown scroll, ` or Esc closes):");
    for (int i = 0; CommandAt(i); i++)
        PlatConsolePrint("  %-10s %-14s %s", CommandAt(i)->name, CommandAt(i)->usage, CommandAt(i)->help);
}

/** `clear`: empties the scrollback (the log keeps everything). */
static void CmdClear(int argc, char** argv)
{
    (void)argc, (void)argv;
    Lock();
    gScrollCount = 0;
    gScrolled = 0;
    Unlock();
    HostLog("console", "(scrollback cleared)");
}

/** `echo text...`: prints its arguments, one blank apart. */
static void CmdEcho(int argc, char** argv)
{
    char text[kPlatConsoleCols];
    int n = 0;
    text[0] = 0;
    for (int i = 1; i < argc && n < (int)sizeof text - 1; i++)
        n += snprintf(text + n, sizeof text - n, i > 1 ? " %s" : "%s", argv[i]);
    PlatConsolePrint("%s", text);
}

/** `set KEY VALUE`: a Graphics Options row (plat/gfxsettings.h), else a settings.ini key (PlatSettingSet). */
static void CmdSet(int argc, char** argv)
{
    char value[64];
    if (argc != 3) {
        PlatConsolePrint("usage: set KEY VALUE");
        return;
    }
    int ok = PlatGfxValue(argv[1], value, sizeof value)[0] ? PlatGfxSet(argv[1], argv[2])
                                                            : PlatSettingSet(argv[1], argv[2]);
    PlatConsolePrint(ok ? "%s = %s" : "set: %s does not take %s", argv[1], argv[2]);
}

/** `get KEY`: the effective value, and a row's choices. */
static void CmdGet(int argc, char** argv)
{
    static sPlatChoice choices[kPlatChoicesMax];
    char value[64], line[kPlatConsoleCols];
    if (argc != 2) {
        PlatConsolePrint("usage: get KEY");
        return;
    }
    if (!PlatGfxValue(argv[1], value, sizeof value)[0]) {
        PlatConsolePrint("%s = %s", argv[1], PlatSetting(argv[1]));
        return;
    }
    int n = PlatGfxChoices(argv[1], choices, kPlatChoicesMax), at = PlatGfxChoiceIndex(argv[1], choices, n), len = 0;
    PlatConsolePrint("%s = %s%s", argv[1], value, PlatGfxRowActive(argv[1]) ? "" : " (inactive)");
    line[0] = 0;
    for (int i = 0; i < n; i++) {
        int w = snprintf(line + len, sizeof line - (size_t)len, "%s%s%s=%s", len ? " " : "  ", i == at ? "*" : "",
                         choices[i].value, choices[i].label);
        if (len + w >= (int)sizeof line - 1 && len) {
            PlatConsolePrint("%s", line);
            len = 0;
            i--;
            continue;
        }
        len += w;
        len = len < (int)sizeof line - 1 ? len : (int)sizeof line - 1;
    }
    if (len)
        PlatConsolePrint("%s", line);
}

/** `display begin|keep|revert`: PlatGfxDisplayBegin / Confirm / Revert (the menu's "Keep these settings?"). */
static void CmdDisplay(int argc, char** argv)
{
    if (argc == 2 && !strcmp(argv[1], "begin"))
        PlatGfxDisplayBegin();
    else if (argc == 2 && !strcmp(argv[1], "keep"))
        PlatGfxDisplayConfirm();
    else if (argc == 2 && !strcmp(argv[1], "revert"))
        PlatGfxDisplayRevert();
    else
        PlatConsolePrint("usage: display begin|keep|revert");
}

// ---- running a line (game thread) -----------------------------------------------------------------------------------

/** Echoes @p line as typed, splits it into words (double quotes group) and runs its command. */
static void RunLine(const char* line)
{
    char buf[kInputMax + 1];
    char* argv[kMaxArgs];
    int argc = 0;

    snprintf(buf, sizeof buf, "%s", line);
    PlatConsolePrint("] %s", buf);
    char* s = buf;
    while (*s && argc < kMaxArgs) {
        while (*s == ' ' || *s == '\t')
            s++;
        if (!*s)
            break;
        if (*s == '"') {
            argv[argc++] = ++s;
            while (*s && *s != '"')
                s++;
        } else {
            argv[argc++] = s;
            while (*s && *s != ' ' && *s != '\t')
                s++;
        }
        if (*s)
            *s++ = 0;
    }
    if (!argc)
        return;
    for (char* p = argv[0]; *p; p++)
        *p = (char)tolower((unsigned char)*p);
    const sPlatConsoleCommand* c = FindCommand(argv[0]);
    if (!c) {
        PlatConsolePrint("unknown command '%s' (help lists them)", argv[0]);
        return;
    }
    c->handler(argc, argv);
}

/** Queues @p line for the game thread (Enter; the script). A full queue drops it, with a reply line. */
static void QueueLine(const char* line)
{
    int full;
    Lock();
    full = gQueueTail - gQueueHead >= kQueueMax;
    if (!full) {
        snprintf(gQueue[gQueueTail % kQueueMax], kInputMax + 1, "%s", line);
        gQueueTail++;
    }
    Unlock();
    if (full)
        PlatConsolePrint("(the command queue is full: '%s' dropped)", line);
}

// ---- the script (SSX3_CONSOLE_SCRIPT) and the synthetic events (SSX3_CONSOLE_SDLTEST) -------------------------------

typedef struct {
    int frame;
    char text[kInputMax + 1];
    int done;
} sScriptEntry;

/** Parses "FRAME:TEXT;FRAME:TEXT.." from the environment variable @p var into @p entries. @return the count */
static int ParseScript(const char* var, sScriptEntry* entries)
{
    const char* s = getenv(var);
    int n = 0;
    if (!s || !*s)
        return 0;
    while (*s && n < kScriptMax) {
        const char* end = strchr(s, ';');
        int len = end ? (int)(end - s) : (int)strlen(s);
        char item[kInputMax + 16];
        snprintf(item, sizeof item, "%.*s", len, s);
        char* colon = strchr(item, ':');
        if (colon && colon != item) {
            *colon = 0;
            entries[n].frame = atoi(item);
            snprintf(entries[n].text, sizeof entries[n].text, "%s", colon + 1);
            entries[n].done = 0;
            n++;
        } else if (len) {
            HostLog("console", "%s: '%s' is not FRAME:TEXT (ignored)", var, item);
        }
        if (!end)
            break;
        s = end + 1;
    }
    HostLog("console", "%s: %d entries", var, n);
    return n;
}

static sScriptEntry gScript[kScriptMax];
static int gScriptCount = -1;               // -1: not parsed yet

/** Runs one script entry: "!open", "!close", "!type TEXT", or a command line. */
static void RunScriptEntry(const char* text)
{
    if (!strcmp(text, "!open") || !strcmp(text, "!close")) {
        PlatConsoleSetOpen(text[1] == 'o');
    } else if (!strncmp(text, "!type ", 6)) {
        Lock();
        snprintf(gInput, sizeof gInput, "%s", text + 6);
        gInputLen = gCursor = (int)strlen(gInput);
        Unlock();
        HostLog("console", "script: typed '%s'", text + 6);
    } else {
        RunLine(text);
    }
}

void PlatConsoleFrame(void)
{
    char line[kInputMax + 1];
    int frame = PlatInputFrame();

    if (gScriptCount < 0)
        gScriptCount = ParseScript("SSX3_CONSOLE_SCRIPT", gScript);
    for (;;) {
        int have;
        Lock();
        have = gQueueHead != gQueueTail;
        if (have) {
            memcpy(line, gQueue[gQueueHead % kQueueMax], sizeof line);
            gQueueHead++;
        }
        Unlock();
        if (!have)
            break;
        RunLine(line);
    }
    for (int i = 0; i < gScriptCount; i++) {
        if (!gScript[i].done && frame >= gScript[i].frame) {
            gScript[i].done = 1;
            HostLog("console", "script entry at pad frame %d (due %d): %s", frame, gScript[i].frame, gScript[i].text);
            RunScriptEntry(gScript[i].text);
        }
    }
    PlatCheatsFrame();
}

// ---- the input line (window thread) ---------------------------------------------------------------------------------

/** Inserts printable ASCII from @p text at the cursor (the grave / tilde of the toggle key are dropped). Locked. */
static void InsertText(const char* text)
{
    for (; *text; text++) {
        unsigned char c = (unsigned char)*text;
        if (c < 0x20 || c > 0x7E || c == '`' || c == '~' || gInputLen >= kInputMax)
            continue;
        memmove(gInput + gCursor + 1, gInput + gCursor, (size_t)(gInputLen - gCursor + 1));
        gInput[gCursor++] = (char)c;
        gInputLen++;
    }
}

/** Puts history line @p pos (-1: an empty line) in the input line. Locked. */
static void ShowHistory(int pos)
{
    gHistoryPos = pos;
    if (pos < 0)
        gInput[0] = 0;
    else
        memcpy(gInput, gHistory[pos % kHistoryMax], sizeof gInput);
    gInputLen = gCursor = (int)strlen(gInput);
}

/** Tab: completes the first word to the commands it starts; several: their common prefix, and lists them. */
static void Complete(void)
{
    char word[kInputMax + 1], first[kInputMax + 1], names[1024];
    int matches = 0, common = 0, n = 0;

    Lock();
    int len = 0;
    while (len < gInputLen && gInput[len] != ' ')
        len++;
    if (gCursor > len || strchr(gInput, ' ')) {
        Unlock();
        return;                             // only the command's name completes
    }
    memcpy(word, gInput, (size_t)len);
    word[len] = 0;
    Unlock();
    names[0] = 0;
    for (int i = 0; CommandAt(i); i++) {
        const char* name = CommandAt(i)->name;
        if (strncmp(name, word, (size_t)len))
            continue;
        if (!matches++) {
            snprintf(first, sizeof first, "%s", name);
            common = (int)strlen(first);
        } else {
            int k = 0;
            while (k < common && first[k] == name[k])
                k++;
            common = k;
        }
        n += snprintf(names + n, sizeof names - n, " %s", name);
    }
    if (!matches)
        return;
    if (matches > 1)
        PlatConsolePrint("%s", names + 1);
    first[common] = 0;
    Lock();
    snprintf(gInput, sizeof gInput, "%s%s", first, matches == 1 ? " " : "");
    gInputLen = gCursor = (int)strlen(gInput);
    Unlock();
}

/** Enter: the input line into the history and the queue (an empty line does nothing). */
static void Submit(void)
{
    char line[kInputMax + 1];
    Lock();
    memcpy(line, gInput, sizeof line);
    for (int n = (int)strlen(line); n > 0 && line[n - 1] == ' '; n--)
        line[n - 1] = 0;                    // Tab's completion leaves a blank
    gInput[0] = 0;
    gInputLen = gCursor = 0;
    gHistoryPos = -1;
    gScrolled = 0;
    int keep = line[0] && (!gHistoryCount || strcmp(gHistory[(gHistoryCount - 1) % kHistoryMax], line));
    if (keep)
        memcpy(gHistory[gHistoryCount++ % kHistoryMax], line, sizeof line);
    Unlock();
    if (line[0])
        QueueLine(line);
}

#ifdef _WIN32

#include <SDL3/SDL.h>

static SDL_Window* gTextWindow;             // text input is on for this window while the console is open

/** Text input on / off with the console (the window thread; SDL wants its main thread for it). */
static void SyncTextInput(SDL_Window* window)
{
    if (gOpen && !gTextWindow && window) {
        SDL_StartTextInput(window);
        gTextWindow = window;
    } else if (!gOpen && gTextWindow) {
        SDL_StopTextInput(gTextWindow);
        gTextWindow = 0;
    }
}

/** An editing key (scancode @p sc, Ctrl held: @p ctrl) on the open console. */
static void EditKey(SDL_Scancode sc, int ctrl)
{
    int submit = 0, complete = 0;
    Lock();
    int visible = kPlatConsoleViewLines / 2;
    switch (sc) {
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
        submit = 1;
        break;
    case SDL_SCANCODE_TAB:
        complete = 1;
        break;
    case SDL_SCANCODE_BACKSPACE:
        if (gCursor > 0) {
            memmove(gInput + gCursor - 1, gInput + gCursor, (size_t)(gInputLen - gCursor + 1));
            gCursor--, gInputLen--;
        }
        break;
    case SDL_SCANCODE_DELETE:
        if (gCursor < gInputLen) {
            memmove(gInput + gCursor, gInput + gCursor + 1, (size_t)(gInputLen - gCursor));
            gInputLen--;
        }
        break;
    case SDL_SCANCODE_LEFT:
        if (gCursor > 0)
            gCursor--;
        break;
    case SDL_SCANCODE_RIGHT:
        if (gCursor < gInputLen)
            gCursor++;
        break;
    case SDL_SCANCODE_HOME:
        gCursor = 0;
        break;
    case SDL_SCANCODE_END:
        gCursor = gInputLen;
        break;
    case SDL_SCANCODE_UP:
        if (gHistoryCount && (gHistoryPos < 0 || gHistoryPos > gHistoryCount - kHistoryMax) && gHistoryPos != 0)
            ShowHistory(gHistoryPos < 0 ? gHistoryCount - 1 : gHistoryPos - 1);
        break;
    case SDL_SCANCODE_DOWN:
        if (gHistoryPos >= 0)
            ShowHistory(gHistoryPos + 1 < gHistoryCount ? gHistoryPos + 1 : -1);
        break;
    case SDL_SCANCODE_PAGEUP:
        gScrolled += visible;
        break;
    case SDL_SCANCODE_PAGEDOWN:
        gScrolled = gScrolled > visible ? gScrolled - visible : 0;
        break;
    case SDL_SCANCODE_L:
        if (ctrl)
            gScrollCount = gScrolled = 0;   // Ctrl+L: as `clear`
        break;
    case SDL_SCANCODE_U:
        if (ctrl) {                         // Ctrl+U: the line before the cursor
            memmove(gInput, gInput + gCursor, (size_t)(gInputLen - gCursor + 1));
            gInputLen -= gCursor;
            gCursor = 0;
        }
        break;
    default:
        break;
    }
    int maxBack = (gScrollCount < kScrollLines ? gScrollCount : kScrollLines) - 1;
    if (gScrolled > maxBack)
        gScrolled = maxBack > 0 ? maxBack : 0;
    Unlock();
    if (submit)
        Submit();
    if (complete)
        Complete();
}

int PlatConsoleSdlEvent(const void* sdlEvent, void* sdlWindow)
{
    const SDL_Event* e = (const SDL_Event*)sdlEvent;
    static int enabled = -1;

    if (enabled < 0)
        enabled = PlatSettingInt("console", 1) != 0;
    if (!enabled)
        return 0;
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (e->key.scancode == SDL_SCANCODE_GRAVE) {
            if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat)
                PlatConsoleSetOpen(!gOpen);
            SyncTextInput((SDL_Window*)sdlWindow);
            return 1;
        }
        if (!gOpen)
            return 0;
        if (e->type == SDL_EVENT_KEY_DOWN) {
            if (e->key.scancode == SDL_SCANCODE_ESCAPE) {
                if (!e->key.repeat)
                    PlatConsoleSetOpen(0);
                SyncTextInput((SDL_Window*)sdlWindow);
            } else {
                EditKey(e->key.scancode, (e->key.mod & SDL_KMOD_CTRL) != 0);
            }
        }
        return 1;                           // open: no key reaches the game's keyboard pad
    case SDL_EVENT_TEXT_INPUT:
    case SDL_EVENT_TEXT_EDITING:
        if (!gOpen)
            return 0;
        if (e->type == SDL_EVENT_TEXT_INPUT && e->text.text) {
            Lock();
            InsertText(e->text.text);
            Unlock();
        }
        return 1;
    default:
        return 0;
    }
}

/** SSX3_CONSOLE_SDLTEST's key names and their scancodes. */
static const struct {
    const char* name;
    SDL_Scancode sc;
} kTestKeys[] = {
    {"grave", SDL_SCANCODE_GRAVE}, {"esc", SDL_SCANCODE_ESCAPE}, {"enter", SDL_SCANCODE_RETURN},
    {"tab", SDL_SCANCODE_TAB}, {"bs", SDL_SCANCODE_BACKSPACE}, {"del", SDL_SCANCODE_DELETE},
    {"left", SDL_SCANCODE_LEFT}, {"right", SDL_SCANCODE_RIGHT}, {"home", SDL_SCANCODE_HOME},
    {"end", SDL_SCANCODE_END}, {"up", SDL_SCANCODE_UP}, {"down", SDL_SCANCODE_DOWN},
    {"pgup", SDL_SCANCODE_PAGEUP}, {"pgdn", SDL_SCANCODE_PAGEDOWN}, {"w", SDL_SCANCODE_W},
};

/** Pushes one SSX3_CONSOLE_SDLTEST token's events (a key press and release, or a text-input event). */
static void PushTestToken(const char* token, SDL_Window* window)
{
    static char texts[16][kInputMax + 1];   // text events point at these (they outlive the pump)
    static int nextText;
    SDL_Event ev;
    memset(&ev, 0, sizeof ev);
    if (!strncmp(token, "t=", 2)) {
        char* t = texts[nextText++ % 16];
        snprintf(t, kInputMax + 1, "%s", token + 2);
        ev.type = SDL_EVENT_TEXT_INPUT;
        ev.text.windowID = window ? SDL_GetWindowID(window) : 0;
        ev.text.text = t;
        SDL_PushEvent(&ev);
        return;
    }
    if (!strncmp(token, "mm=", 3) || !strncmp(token, "mw=", 3)) {   // round FCAM: the mouse (relative, the wheel)
        float a = 0.0f, b = 0.0f;
        if (token[1] == 'm' && sscanf(token + 3, "%f/%f", &a, &b) == 2) {
            ev.type = SDL_EVENT_MOUSE_MOTION;
            ev.motion.windowID = window ? SDL_GetWindowID(window) : 0;
            ev.motion.xrel = a, ev.motion.yrel = b;
        } else if (token[1] == 'w' && sscanf(token + 3, "%f", &a) == 1) {
            ev.type = SDL_EVENT_MOUSE_WHEEL;
            ev.wheel.windowID = window ? SDL_GetWindowID(window) : 0;
            ev.wheel.y = a;
            ev.wheel.direction = SDL_MOUSEWHEEL_NORMAL;
        } else {
            HostLog("console", "SSX3_CONSOLE_SDLTEST: bad mouse token '%s'", token);
            return;
        }
        SDL_PushEvent(&ev);
        return;
    }
    if (!strncmp(token, "kd=", 3) || !strncmp(token, "ku=", 3) || !strncmp(token, "k=", 2)) {
        // round FCAM: any key by its SDL scancode name: kd= a press (held), ku= its release, k= both
        const char* name = token + (token[1] == '=' ? 2 : 3);
        SDL_Scancode sc = SDL_GetScancodeFromName(name);
        if (sc == SDL_SCANCODE_UNKNOWN) {
            HostLog("console", "SSX3_CONSOLE_SDLTEST: unknown key '%s'", name);
            return;
        }
        ev.key.windowID = window ? SDL_GetWindowID(window) : 0;
        ev.key.scancode = sc;
        ev.key.key = SDL_GetKeyFromScancode(sc, SDL_KMOD_NONE, false);
        if (token[1] != 'u') {
            ev.type = SDL_EVENT_KEY_DOWN;
            ev.key.down = true;
            SDL_PushEvent(&ev);
        }
        if (token[1] != 'd') {
            ev.type = SDL_EVENT_KEY_UP;
            ev.key.down = false;
            SDL_PushEvent(&ev);
        }
        return;
    }
    for (size_t i = 0; i < sizeof kTestKeys / sizeof kTestKeys[0]; i++) {
        if (strcmp(token, kTestKeys[i].name))
            continue;
        ev.type = SDL_EVENT_KEY_DOWN;
        ev.key.windowID = window ? SDL_GetWindowID(window) : 0;
        ev.key.scancode = kTestKeys[i].sc;
        ev.key.key = SDL_GetKeyFromScancode(kTestKeys[i].sc, SDL_KMOD_NONE, false);
        ev.key.down = true;
        SDL_PushEvent(&ev);
        ev.type = SDL_EVENT_KEY_UP;
        ev.key.down = false;
        SDL_PushEvent(&ev);
        return;
    }
    HostLog("console", "SSX3_CONSOLE_SDLTEST: unknown token '%s'", token);
}

void PlatConsolePump(void* sdlWindow)
{
    static sScriptEntry tests[kScriptMax];
    static int count = -1;
    if (count < 0)
        count = ParseScript("SSX3_CONSOLE_SDLTEST", tests);
    int frame = PlatInputFrame();
    for (int i = 0; i < count; i++) {
        if (tests[i].done || frame < tests[i].frame)
            continue;
        tests[i].done = 1;
        HostLog("console", "SSX3_CONSOLE_SDLTEST at pad frame %d: %s", frame, tests[i].text);
        for (char* tok = strtok(tests[i].text, ","); tok; tok = strtok(0, ","))
            PushTestToken(tok, (SDL_Window*)sdlWindow);
    }
    SyncTextInput((SDL_Window*)sdlWindow);  // a script's !open / !close
}

#else /* !_WIN32: no window; the script only */

int PlatConsoleSdlEvent(const void* sdlEvent, void* sdlWindow)
{
    (void)sdlEvent, (void)sdlWindow;
    return 0;
}

void PlatConsolePump(void* sdlWindow)
{
    (void)sdlWindow;
}

#endif

void PlatConsoleSetOpen(int open)
{
    open = open != 0;
    if (open == gOpen)
        return;
    gOpen = open;
    if (open)
        PlatInputReleaseKeys();             // keys held at the toggle must not stay held for the game
    HostLog("console", "%s", open ? "open" : "closed");
}
