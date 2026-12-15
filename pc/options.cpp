// pc/options.cpp: the PC's entries in the game's Options screens (rounds P1, O1; docs/port/OPTIONS.md). Host build
// only.
//
// The Options list (cFEStateOptions, the screen "18options": entries "1".."8", Game Options, Sound Options,
// Controller Settings, HUD Options, Save/Load, Enter Cheat, Credits, DONE) becomes Graphics Options, Game Options,
// Sound Options, Controller Settings, Save/Load, Enter Cheat, Credits, DONE: entries "2".."4" take the names, help
// lines and states of the old "1".."3", and entry "1" opens the PC's Graphics Options (pc/graphicsoptions.cpp), whose
// Interface tab holds HUD Options' setting. Round K2: entry "4" reads "Controls" and opens the PC's Controls page
// (pc/controls.cpp), which holds Controller Settings' rows. Hooks: options_screen (onCreateScreen's end) and
// options_select (onWidgetEvent's kONNEXT; it returns 1 for entries "1" and "4", so the PS2 code is skipped).
//
// Game Options (cFEStateOptionsGame, "19game_opt") has two entries that open PS2-only popups: "6" Screen Position
// (the TV's overscan offsets) and "7" Video Calibration. On the PC they are toggles: "6" "Subtle monster tricks: On /
// Off" (setting subtle_monster_tricks, off by default: pc/monstertricks.cpp) and "7" "Intro movies: On / Off"
// (intro_movies). Each label shows the state, its help line says what it does, and selecting it switches the setting
// and writes it to settings.ini instead of opening the popup. The screen data (from the disc) is unchanged. Hooks:
// options_game_screen (onCreateScreen's end) and options_game_select (onWidgetEvent's kONNEXT; it returns 1 for
// entries "6" and "7").
#define HOST 1
#include <stdio.h>
#include <string.h>

#include "pc_hook.h"

#include "fe/festateoptions.h"
#include "fe/festateoptionsgame.h"
#include "ui/uiengine.h"
#include "ui/uigroup.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"


#include "../host/plat/gfxsettings.h"
#include "../host/plat/hostlog.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
cUIState* PcNewGraphicsOptions(cUIEngine* engine);
cUIState* PcNewControls(cUIEngine* engine);

namespace {

/** cUIThing::getType's values (src/ui/uivector.cpp: cUIGroup_getType, cUIMenu_getType, cUIText_getType). */
enum { kUIGroup = 0x10, kUIMenu = 0x13, kUIText = 0x17 };

/** The front end's state ids (cFECustom::getNextState's): Game, Sound, Controller Settings. */
enum { kStateGame = 28, kStateSound = 29, kStateController = 31 };

/** The first text object at or under @p thing (depth-first through groups and menus), or 0. */
cUIText* FindText(cUIThing* thing, int depth)
{
    if (!thing || depth > 4)
        return 0;
    char type = thing->getType();
    if (type == kUIText)
        return (cUIText*)thing;
    if (type != kUIGroup && type != kUIMenu)
        return 0;
    cList& children = ((cUIGroup*)thing)->mList;
    for (cListNode* n = children.first(); n && n != &children.mEnd; n = n->next()) {
        cUIText* text = FindText((cUIThing*)n, depth + 1);
        if (text)
            return text;
    }
    return 0;
}

/** Child @p index of the group @p group (in list order), or 0. */
cUIThing* Child(cUIThing* group, int index)
{
    if (!group || (group->getType() != kUIGroup && group->getType() != kUIMenu))
        return 0;
    cList& children = ((cUIGroup*)group)->mList;
    for (cListNode* n = children.first(); n && n != &children.mEnd; n = n->next(), index--)
        if (index == 0)
            return (cUIThing*)n;
    return 0;
}

/** The object named @p name on @p screen, or 0. */
cUIThing* Find(cUIScreen* screen, const char* name)
{
    return screen ? screen->getObjectByHashName(GetHashValue32(name)) : 0;
}

/** Game Options' PC toggles: the entry, its setting, its label's two states, its help line. */
struct sGameToggle {
    const char* entry;
    const char* setting;
    const char* labelOn;
    const char* labelOff;
    const char* help;
};
const sGameToggle kGameToggles[] = {
    {"6", "subtle_monster_tricks", "Subtle monster tricks: On", "Subtle monster tricks: Off",
     "Monster tricks: the words by the trick's name and the sound cut before the voice-over."},
    {"7", "intro_movies", "Intro movies: On", "Intro movies: Off", "Play the intro movies. Applies at the next start."},
};

/** @p t's entry: its label shows the setting's state, its help line says what it does. */
void LabelGameToggle(cFEStateOptionsGame* state, const sGameToggle& t)
{
    char name[16];
    snprintf(name, sizeof name, "%s help text", t.entry);
    cUIText* text = FindText(Find(state->mpScreen, t.entry), 0);
    cUIThing* helpThing = Find(state->mpScreen, name);
    cUIText* help = helpThing ? FindText(helpThing, 0) : 0;   // the text itself, or the first text in its group
    char value[40];
    int on = strcmp(PlatGfxValue(t.setting, value, sizeof value), "0") != 0;
    if (text)
        text->setAsciiString(on ? t.labelOn : t.labelOff);
    if (help)
        help->setAsciiString(t.help);
    else
        HostLog("pc", "game options: entry %s has no help text (\"%s\": %s)", t.entry, name,
                helpThing ? "no text under it" : "not found");
}

} // namespace

/**
 * The Options list was built (onCreateScreen): entry "1" becomes Graphics Options, and "2".."4" take the old
 * "1".."3" (Game Options, Sound Options, Controller Settings) with their names, help lines (from the game's text) and
 * states. HUD Options (the old "4") leaves the list: its setting is in Graphics Options' Interface tab.
 */
extern "C" void PcHook_options_screen(struct cFEStateOptions* state)
{
    static const char* const kEntries[] = {"1", "2", "3", "4"};
    static const int kStates[] = {0, kStateGame, kStateSound, kStateController};
    cUIScreen* screen = state->mpScreen;
    cUIThing* helpGroup = Find(screen, "Help Text");
    for (int i = 3; i >= 1; i--) {
        cUIThing* entry = Find(screen, kEntries[i]);
        cUIText* text = FindText(entry, 0);
        cUIText* from = FindText(Find(screen, kEntries[i - 1]), 0);
        cUIText* help = (cUIText*)Child(helpGroup, i);
        cUIText* helpFrom = (cUIText*)Child(helpGroup, i - 1);
        if (!entry || !text || !from)
            continue;
        entry->mMiscData = kStates[i];
        text->setUnicodeStringByID(from->mStringID);
        if (help && helpFrom && help->getType() == kUIText && helpFrom->getType() == kUIText)
            help->setUnicodeStringByID(helpFrom->mStringID);
    }
    cUIText* first = FindText(Find(screen, "1"), 0);
    cUIText* firstHelp = (cUIText*)Child(helpGroup, 0);
    if (first)
        first->setAsciiString("Graphics Options");
    if (firstHelp && firstHelp->getType() == kUIText)
        firstHelp->setAsciiString("Modify Graphics options.");
    cUIText* controls = FindText(Find(screen, "4"), 0);      // round K2: Controller Settings -> Controls
    cUIText* controlsHelp = (cUIText*)Child(helpGroup, 3);
    if (controls)
        controls->setAsciiString("Controls");
    if (controlsHelp && controlsHelp->getType() == kUIText)
        controlsHelp->setAsciiString("Change controller and keyboard controls.");
    static int sLogged;
    if (!sLogged++)
        HostLog("pc", "options: the Options list's entry 1 is Graphics Options (%s)",
                first ? "relabelled" : "not found");
}

/**
 * The Options list's select (kONNEXT) on @p widget: entry "1" opens Graphics Options, "4" Controls (round K2).
 * @return 1 for those
 */
extern "C" int PcHook_options_select(struct cFEStateOptions* state, struct cUIThing* widget)
{
    bool graphics = widget && widget->mHashName == GetHashValue32("1");
    if (!graphics && (!widget || widget->mHashName != GetHashValue32("4")))
        return 0;
    cUIState* next = graphics ? PcNewGraphicsOptions(state->mpEngine) : PcNewControls(state->mpEngine);
    if (next)
        state->mpEngine->mStateStack.push(next);
    return 1;
}

/**
 * Game Options was built (onCreateScreen): entry "6" (the PS2's Screen Position) becomes the subtle monster tricks'
 * toggle and "7" (Video Calibration) the intro movies'.
 */
extern "C" void PcHook_options_game_screen(struct cFEStateOptionsGame* state)
{
    for (const sGameToggle& t : kGameToggles)
        LabelGameToggle(state, t);
}

/**
 * Game Options' select (kONNEXT) on @p widget: entries "6" and "7" switch their setting and save it (settings.ini),
 * instead of the PS2's popups. @return 1 for those entries
 */
extern "C" int PcHook_options_game_select(struct cFEStateOptionsGame* state, struct cUIThing* widget)
{
    if (!widget)
        return 0;
    for (const sGameToggle& t : kGameToggles) {
        if (widget->mHashName != GetHashValue32(t.entry))
            continue;
        char value[40];
        int on = strcmp(PlatGfxValue(t.setting, value, sizeof value), "0") != 0;
        PlatGfxSet(t.setting, on ? "0" : "1");
        LabelGameToggle(state, t);
        return 1;
    }
    return 0;
}
