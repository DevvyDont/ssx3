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
//
// Sound Options (cFEStateOptionsSound, "141advsettings") has a seventh row, "7" (a name and the value list "7lb"),
// the PS2's voice chat switch, shown only on its online path (cFEStateNet_fePath, never set on the PC): hidden and
// static offline. Round SHF (fork issue #95): on the PC it is "Music order: Shuffle / Classic" (setting music_order,
// Shuffle by default: pc/musicorder.cpp), shown and selectable, its help line set (the screen's seventh help text, and
// the row's focus frame made to show it: the disc's frame shows none); a change (the list's left / right)
// writes settings.ini at once (PlatGfxSet) and applies at the next song's pick. Hooks: options_sound_screen
// (onCreateScreen's end) and options_sound_change (onWidgetEvent's kONCHANGE, first; it returns 1 for "7lb", so the
// PS2's code, which would mark the sound options changed, is skipped).
#define HOST 1
#include <stdio.h>
#include <string.h>

#include "pc_hook.h"

#include "fe/festatenet.h"
#include "fe/festateoptions.h"
#include "fe/festateoptionsgame.h"
#include "fe/festateoptionssound.h"
#include "ui/uilistbox.h"
#include "ui/uidata.h"
#include "ui/uipair.h"
#include "ui/uiengine.h"
#include "ui/uigroup.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"


#include "../host/plat/gfxsettings.h"
#include "../host/plat/hostlog.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern int cFEStateNet_fePath;          // cFEStateNet::kFEPathOnline: the PS2's online menus (never on the PC)
cUIState* PcNewGraphicsOptions(cUIEngine* engine);
cUIState* PcNewControls(cUIEngine* engine);

namespace {

/** cUIThing::getType's values (src/ui/all_in_one_ui.cpp: cUIGroup::getType, cUIMenu::getType, cUIText::getType). */
enum { kUIGroup = 0x10, kUIMenu = 0x13, kUIPair = 0x15, kUIText = 0x17 };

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
    const char* helpName;   ///< the text the screen shows while the entry has focus (entry "6" shows "5 help text")
    const char* setting;
    const char* labelOn;
    const char* labelOff;
    const char* help;
};
const sGameToggle kGameToggles[] = {
    {"6", "5 help text", "subtle_monster_tricks", "Subtle monster tricks: On", "Subtle monster tricks: Off",
     "Quieter monster tricks: no voice-over or banner."},
    {"7", "7 help text", "intro_movies", "Intro movies: On", "Intro movies: Off",
     "Play the intro movies. Applies at the next start."},
};

/** @p t's entry: its label shows the setting's state, its help line says what it does. */
void LabelGameToggle(cFEStateOptionsGame* state, const sGameToggle& t)
{
    cUIText* text = FindText(Find(state->mpScreen, t.entry), 0);
    cUIText* help = FindText(Find(state->mpScreen, t.helpName), 0);
    char value[40];
    int on = strcmp(PlatGfxValue(t.setting, value, sizeof value), "0") != 0;
    if (text)
        text->setAsciiString(on ? t.labelOn : t.labelOff);
    if (help)
        help->setAsciiString(t.help);
    else
        HostLog("pc", "game options: entry %s: no \"%s\" on the screen", t.entry, t.helpName);
}

/** Sound Options' music order row: its entry, value list and help text, and the choices' entry data. */
const char* const kSoundEntry = "7";
const char* const kSoundList = "7lb";
const char* const kSoundHelpGroup = "Help text";      ///< its seven texts, entries "1".."7" in order (their names unknown)
const int kSoundHelpIndex = 6;                          ///< entry "7"'s (labelled on screen: text i shows for entry i + 1)
enum { kOrderShuffle = 0, kOrderClassic = 1 };

/**
 * A keyframe packet that sets an object's channels (cUIScreen::parseObjectSetPos, tag 0x21): the object's hash, the
 * channel count, then a (channel, value) pair of shorts per channel (cUIThing::setChannelDataKCP).
 */
struct sSetChannels {
    unsigned char tag;
    unsigned char pad;
    unsigned short size;
    unsigned int object;
    int count;
    short channels[1];          ///< count pairs
};

/**
 * Entry @p entry's focus frame (its keyframer event 0, which cUIMenu::setSelected plays) shows @p help: the screen's
 * data sets each help text's channels in every entry's frame, alpha 255 for its own entry's text and 0 for the others,
 * and entry "7"'s frame gives all of them 0 (the PS2's voice chat row has no help line). Its packet for @p help gets
 * 255. @p help takes the packet's channels now (its size and scale: what the help line wraps at; the screen's frames
 * set them again as they play). @return 1 when the packet was found
 */
int ShowHelpOnFocus(cUIScreen* screen, cUIThing* entry, cUIThing* help)
{
    const unsigned short frame = entry->getKeyframerEvent(0);
    tUIFrameHeader* list = frame != cUIScreen::kNoFrame ? screen->getFrameByIndex(frame) : 0;
    if (!list || !help)
        return 0;
    unsigned char* kcp = (unsigned char*)(list + 1);
    for (int i = 0; i < list->mNumKCP; i++, kcp += ((tUIKCPBase*)kcp)->mPacketSize) {
        sSetChannels* p = (sSetChannels*)kcp;
        if (p->tag != tUIKCPBase::kKCP_ObjectSetPos || p->object != (unsigned int)help->mHashName ||
            12 + p->count * 4 > p->size)
            continue;
        help->setChannelDataKCP(p->count, p->channels);
        for (int c = 0; c < p->count; c++)
            if (p->channels[c * 2] == cUIThing::kUIChannel_Alpha)
                p->channels[c * 2 + 1] = 255;
        return 1;
    }
    return 0;
}

/** The music order row's list (@p box): Shuffle, Classic, the setting's selected. */
void FillMusicOrder(cUIListBox* box)
{
    char value[40];
    const bool classic = !strcmp(PlatGfxValue("music_order", value, sizeof value), "classic");
    box->deleteAllEntries();
    box->addEntryByAsciiString("Shuffle", kOrderShuffle);
    box->addEntryByAsciiString("Classic", kOrderClassic);
    box->setCurrentEntryByIndex(classic ? 1 : 0);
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

/**
 * Round SHF: Sound Options was built (onCreateScreen): entry "7" (the PS2's online voice chat row, hidden offline) is
 * shown as "Music order" with the values Shuffle / Classic and its help line. The PS2's online path keeps its row.
 */
extern "C" void PcHook_options_sound_screen(struct cFEStateOptionsSound* state)
{
    if (cFEStateNet_fePath == cFEStateNet::kFEPathOnline)
        return;
    cUIThing* entry = Find(state->mpScreen, kSoundEntry);
    cUIListBox* box = (cUIListBox*)Find(state->mpScreen, kSoundList);
    if (!entry || !box) {
        HostLog("pc", "sound options: no entry \"%s\" or \"%s\" on the screen", kSoundEntry, kSoundList);
        return;
    }
    entry->setVisible(1);
    entry->setStatic(0);
    cUIThing* name = entry->getType() == kUIPair ? ((cUIPair*)entry)->mpEntry : 0;    // the row's name, then its list
    cUIText* text = name && name->getType() == kUIText ? (cUIText*)name : FindText(entry, 0);
    if (text)
        text->setAsciiString("Music order");
    FillMusicOrder(box);
    static const char kHelp[] = "Shuffle: no song again until the rest have played. Classic: the PS2's order.";
    cUIText* help = FindText(Child(Find(state->mpScreen, kSoundHelpGroup), kSoundHelpIndex), 0);
    if (help && ShowHelpOnFocus(state->mpScreen, entry, help)) {
        unsigned short wide[sizeof kHelp];
        for (unsigned int i = 0; i < sizeof kHelp; i++)
            wide[i] = (unsigned char)kHelp[i];
        help->setUnicodeStringWrap(wide);       // two lines in the help box, as the PS2's longer help lines
    } else {
        HostLog("pc", "sound options: no help text %d in \"%s\" for entry \"%s\"", kSoundHelpIndex, kSoundHelpGroup,
                kSoundEntry);
    }
}

/**
 * Round SHF: a Sound Options value changed (kONCHANGE) on @p widget: the music order's list sets music_order and saves
 * it (settings.ini). @return 1 for that list (the PS2's code skipped)
 */
extern "C" int PcHook_options_sound_change(struct cFEStateOptionsSound* state, struct cUIThing* widget)
{
    (void)state;
    if (!widget || widget->mHashName != GetHashValue32(kSoundList) || cFEStateNet_fePath == cFEStateNet::kFEPathOnline)
        return 0;
    const int data = ((cUIListBox*)widget)->getCurrentEntryData();
    PlatGfxSet("music_order", data == kOrderClassic ? "classic" : "shuffle");
    return 1;
}
