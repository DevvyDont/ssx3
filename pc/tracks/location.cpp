// pc/tracks/location.cpp: the virtual location 22 (track import round T0b; docs/tracks/PLAN.md 2.3, LOCATION22.md).
// Host build only.
//
// Location 22 is EA's debug slot: record "Debug Track" / dbg / DBG, a map row of one section (BE 49, named dbg) with no
// sky and no transport, the free-ride mode. While an imported track is selected, pc/tracks owns all of it:
//  - the record (cBELibrary_locationDB[22]): fileName = bigfileName = the engine name (fileName: a diagnostic may
//    name a retail location's event data), locationName = the title, the
//    short name, peak, type, script id and difficulty; locationID stays 22 (cGame::loadTrack activates the map row by
//    it);
//  - the map row (cSectionMan_mLocationMap[22]): the course sections, the sky section and the transport section;
//  - the mode map entry (cSectionMan_mLocationModeMap[22]): the event's section-manager mode;
//  - the scripts' anchor section (hook track_anchor; cSSXScriptEngine_locationSectionTable[22] is 49 in retail, read-
//    only data on the host): the first course section, under which the world registers its script anchors.
// The section-name binding stays the game's own (cSectionMan's constructor binds each BE section to the world section
// of the same name; BE 49 "dbg" falls back to world section 0).
// Entering (hook game_start, cSSXApp::startGameLoad) saves the three, fills them and points the race at 22; leaving
// (hook fe_start, cSSXApp::startFELoad: the game module ends, or the first front end at boot) restores them and the
// race's location. Retail locations never see the change; with no track selected nothing here runs.
// While a track holds location 22, the menus lose the items that move to another location of the world: the pause
// menu's Transport and Map (hook track_pause_menu), the results' Go To Map and Next Event (hook track_results_option).
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "be/beintnewrace.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "pc_hook.h"
#include "../net/promptsound.h"
#include "tracks.h"
#include "../net/heapbase.h"
#include "../controls/players.h"

extern tBELocationDB cBELibrary_locationDB[];   // the 23 location records (0x0043D950)
extern cBERaceDB cBELibrary_raceDB;             // the submitted race (cBENewRaceInterface::submit)

/** One row of cSectionMan_mLocationMap (On Tour tLocationMap; src/main/game.cpp's views of it). */
struct PcLocationMapRow {
    int LocationID;
    int iNumSection;
    int iBESkySectionID;        // -1: the default (49, so no sky loads)
    int iBETransportSectionID;  // -1: none
    int iBESectionID[6];
};

/** One entry of cSectionMan_mLocationModeMap (On Tour tLocationModeMap). */
struct PcLocationModeEntry {
    int LocationID;
    int Mode;                   // eSectionManMode
};

extern PcLocationMapRow cSectionMan_mLocationMap[];
extern PcLocationModeEntry cSectionMan_mLocationModeMap[];

/** The state of location 22 while a track holds it. */
static struct {
    int active;                 // 1 between enter and leave
    int hostLocation;           // the event's own location, restored into the race on leaving
    tBELocationDB record;       // location 22's retail record, map row and mode entry, restored on leaving
    PcLocationMapRow row;
    PcLocationModeEntry mode;
    int anchorSection;          // the scripts' "current location" anchor section (hook track_anchor)
} s;

extern "C" int PcTracksActive(void)
{
    return s.active;
}

extern "C" int PcTracksHostLocation(void)
{
    return s.active ? s.hostLocation : -1;
}

/** Copies at most @p n - 1 bytes of @p src into @p dst and ends it (the record's fields are fixed arrays). */
static void Put(char* dst, const char* src, unsigned int n)
{
    unsigned int i = 0;
    for (; i + 1 < n && src[i]; i++)
        dst[i] = src[i];
    for (; i < n; i++)
        dst[i] = 0;
}

extern "C" int PcTracksEnter(const PcTrackLocation* t, int hostLocation)
{
    if (s.active)
        PcTracksLeave();
    if (t->numSections < 1 || t->numSections > 6)
        return HostLog("tracks", "%s: %d course sections (1-6); not entered", t->engine, t->numSections), 0;
    tBELocationDB* rec = &cBELibrary_locationDB[kPcTracksLocation];
    PcLocationMapRow* row = &cSectionMan_mLocationMap[kPcTracksLocation];
    PcLocationModeEntry* mode = &cSectionMan_mLocationModeMap[kPcTracksLocation];
    s.record = *rec;
    s.row = *row;
    s.mode = *mode;
    s.anchorSection = t->sections[0];
    s.hostLocation = hostLocation;
    s.active = 1;

    Put(rec->fileName, t->file, sizeof rec->fileName);
    Put(rec->bigfileName, t->engine, sizeof rec->bigfileName);
    Put(rec->locationName, t->title, sizeof rec->locationName);
    Put(rec->shortName, t->shortName, sizeof rec->shortName);
    rec->segmentID = t->peak;
    rec->type = t->type;
    rec->scriptID = t->scriptID;
    rec->difficulty = t->difficulty;
    row->iNumSection = t->numSections;
    row->iBESkySectionID = t->sky;
    row->iBETransportSectionID = t->transport;
    for (int i = 0; i < 6; i++)
        row->iBESectionID[i] = i < t->numSections ? t->sections[i] : -1;
    mode->Mode = t->mode;
    if (cBENewRaceInterface_newRace.iLocationIdx == hostLocation)
        cBENewRaceInterface_newRace.iLocationIdx = kPcTracksLocation;
    if (cBELibrary_raceDB.iLocationIdx == hostLocation)
        cBELibrary_raceDB.iLocationIdx = kPcTracksLocation;
    HostLog("tracks", "location %d: %s / %s (\"%s\"), peak %d, type %d, script id %d, difficulty %d, mode %d; "
            "sections %d [%d %d %d %d %d %d], sky %d, transport %d (the event's location %d)", kPcTracksLocation,
            rec->bigfileName, rec->fileName, rec->locationName, rec->segmentID, rec->type, rec->scriptID,
            rec->difficulty, mode->Mode, row->iNumSection,
            row->iBESectionID[0], row->iBESectionID[1], row->iBESectionID[2], row->iBESectionID[3],
            row->iBESectionID[4], row->iBESectionID[5], row->iBESkySectionID, row->iBETransportSectionID,
            hostLocation);
    return 1;
}

extern "C" void PcTracksLeave(void)
{
    if (!s.active)
        return;
    cBELibrary_locationDB[kPcTracksLocation] = s.record;
    cSectionMan_mLocationMap[kPcTracksLocation] = s.row;
    cSectionMan_mLocationModeMap[kPcTracksLocation] = s.mode;
    if (cBENewRaceInterface_newRace.iLocationIdx == kPcTracksLocation)
        cBENewRaceInterface_newRace.iLocationIdx = s.hostLocation;
    if (cBELibrary_raceDB.iLocationIdx == kPcTracksLocation)
        cBELibrary_raceDB.iLocationIdx = s.hostLocation;
    s.active = 0;
    PcTracksRaceClear();
    HostLog("tracks", "location %d restored (the race's location %d again)", kPcTracksLocation, s.hostLocation);
}

/**
 * game_start (cSSXApp::startGameLoad, before the game module is built): a selected track enters location 22 when the
 * race is at its host event's location (round T0b: the dev selector, pc/tracks/devtrack.cpp). Round C5: each human's
 * layout and vibration from its controller (pc/controls/players.cpp).
 */
extern "C" void PcHook_game_start(struct cSSXApp* app)
{
    (void)app;
    PcHeapBaseStart();          // round LODGE1: a co-op world's loads place their blocks alike (pc/net/heapbase.cpp)
    PcTracksPoolsReset();
    PcTracksStatsGameStart();
    PcTracksDevGameStart();
    PcControlsGameStart();      // round C5: each human's layout from its controller (pc/controls/players.cpp)
}

/**
 * game_purge (cGame::purge, before the in-game audio's de-init and purge): an imported track's sound banks are host
 * memory in bank slots 8 and 9; they are detached here, before InGamePurge's BANK_UnLoad would free them as game heap
 * (round T5F5: the crash on Quit). Location 22 itself is left at fe_start, as before.
 */
extern "C" void PcHook_game_purge(struct cGame* game)
{
    (void)game;
    PcTracksSoundsPurge();
    PcPromptSoundsPurge();      // round DUOUI: the Transport request's bank, slot 11 (pc/net/promptsound.cpp)
}

/** fe_start (cSSXApp::startFELoad: the front end is built, at boot or after the game module): leave location 22. */
extern "C" void PcHook_fe_start(struct cSSXApp* app)
{
    (void)app;
    PcHeapBaseMenus();          // round LODGE1
    PcTracksPoolsReport();
    PcTracksLeave();
}

/**
 * track_anchor (cSSXScriptEngine::FillOrientationFromObjectOrientationInfo, a script object anchored to "the current
 * location"): while a track holds location 22, its anchor section is the track's first course section, the BE section
 * under which the world registers its script anchors (retail's table says 49, "dbg": the same for a one-section world).
 * @param location  the race's location id
 * @param section   the anchor section the table gave; replaced for location 22
 */
extern "C" void PcHook_track_anchor(int location, int* section)
{
    if (s.active && location == kPcTracksLocation)
        *section = s.anchorSection;
}

/**
 * track_save (each retail save write keyed by the race's location that aliases or records location 22, PLAN.md 2.5):
 * an imported track's results never reach the retail save. The sites (@p site): kPcTrackSaveBests, the score
 * interface's rider bests (be/beintscore.cpp cBEScoreInterface::processRiderBest), kPcTrackSaveScores its top-5 tables
 * and score stats (processEventRiderStats), kPcTrackSaveRanking its medals and rewards (processRiderRanking),
 * kPcTrackSaveVisited the visited bit (main/gamestate.cpp cGFTrackStartState::loseFocus), kPcTrackSaveCollect a collect
 * pool's bit (wscript/wscriptman.cpp cCollectPool::collect: mCollectibles[22 + pool] would run past the profile's 23
 * entries for pool ids above 0).
 * @return 1 (skip the write) while a track holds location 22 and @p location is 22, else 0 (the retail write; 22 is
 * aliased to ARA1 as on the PS2)
 */
extern "C" int PcHook_track_save(int site, int location)
{
    if (!s.active || location != kPcTracksLocation)
        return 0;
    PcTracksNoteSkippedSave(site);
    return 1;
}

/** The pause menu's options that move to another location of the world (cOVTemplate_PauseMenu: Map, Transport). */
enum { kPauseMap = 10, kPauseTransport = 11 };
/** The pause menus' option counts (cOVState_PAUSE_FREERIDE / _QUICKPLAY::onCreateScreen): 7 and 5. */
enum { kFreeRidePauseCount = 7, kQuickPlayPauseCount = 5 };
extern int gQuickPlayMenu[];    // the quick play pause menu's option ids (Resume, Restart, Audio, Options, Quit)
/** The results overlays' options that do (cOVState_overlayOptionTextIDs: Go To Map, Next Event). */
enum { kResultsGoToMap = 2, kResultsNextEvent = 3 };

/**
 * track_pause_menu (cOVTemplate_PauseMenu::onCreateScreen, before the rows are labelled): while a track holds location
 * 22, the menu loses Map and Transport (the free-ride menu's; the race menus have neither). Both lead to the map, whose
 * choices are other locations of the world: an imported world has none of them (LOCATION22.md 5).
 * @param options  the menu's option ids (mPauseMenuOptions), compacted in place
 * @param count    their number (mPauseMenuNumOptions), reduced
 */
extern "C" void PcHook_track_pause_menu(int* options, int* count)
{
    if (!s.active)
        return;
    if (PcFreeRideStandalone() && *count == kFreeRidePauseCount) {
        // a standalone free ride (pc/tracks/freeride.cpp) pauses as a single event: the quick play menu (Resume,
        // Restart, Audio, Options, Quit) in place of the career's free-ride menu
        for (int i = 0; i < kQuickPlayPauseCount; i++)
            options[i] = gQuickPlayMenu[i];
        *count = kQuickPlayPauseCount;
        HostLog("tracks", "pause menu: a standalone free ride's, the single events' (%d options)", *count);
        return;
    }
    int n = 0;
    for (int i = 0; i < *count; i++) {
        if (options[i] != kPauseMap && options[i] != kPauseTransport)
            options[n++] = options[i];
    }
    if (n != *count)
        HostLog("tracks", "pause menu: %d of %d options (no Map or Transport at location %d)", n, *count,
                kPcTracksLocation);
    *count = n;
}

/**
 * track_results_option (cOVState_FINAL_STANDINGS::onGainTransition, each option button): while a track holds location
 * 22, Go To Map and Next Event are hidden (the button stays in place, hidden and static as the game hides its unused
 * ones), for the reason above. Restart, Replay, Records and Quit stay.
 * @param option  the button's option id (cOVState_overlayOptionTextIDs)
 * @return 1: hide the button
 */
extern "C" int PcHook_track_results_option(int option)
{
    return s.active && (option == kResultsGoToMap || option == kResultsNextEvent);
}
