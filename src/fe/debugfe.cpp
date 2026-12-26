#include "common.h"
#include "bx/bigfile.h"
#include "bx/bxstring.h"
#include "fe/debugfe.h"
#include "fe/ovstate.h"
#include "render/ps2graphicsman.h"
#include "main/ssxapp.h"
#include "be/beintnewrace.h"
#include "be/be.h"
#include "bx/memnew.h"
#include "ealib/mem.h"
#include "mem/memfill.h"
#include "libc.h"
#include "world/world.h"
#include "pc_hook.h"
#include "util/menusys.h"
#include "sound/ssxaudio.h"
#include "be/beintnetwork.h"
#include "online/commsystem.h"
#include "be/beintplayer.h"
#include "input/input.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "online/voipman.h"
#include "bx/mathconst.h"
#include "bx/bxutil.h"
#include "ealib/threads.h"
#include "main/crowdman2d.h"
#include "online/dnasman.h"
#include "sound/audiointerface.h"
#include "main/loadscreens.h"
#include "ealib/shape.h"
#include "online/onlineevent.h"
#include "render/font.h"
#include "render/playerlights.h"
#include "online/gamecomm.h"
#include "ui/uivector.h"
#include "visualfx/visualeffectsman.h"
#include "be/beintcharacter.h"
#include "ealib/file.h"

// The displayed texts (the game's, so not written out here).
extern char str_1st_Time_WC_Flag[];
extern char str_Anims_pct_d[];
extern char str_Authenticating_account[];
extern char str_Board[];
extern char str_Challenge_Declined[];
extern char str_Character[];
extern char str_Client_Address[];
extern char str_Connecting_to_lobby[];
extern char str_Connecting_to_network[];
extern char str_Control_Map[];
extern char str_Creating_Persona[];
extern char str_Creating_account[];
extern char str_Deleting_Persona[];
extern char str_Disconnected_from_server[];
extern char str_Error_Authenticating_Account[];
extern char str_Error_Connecting[];
extern char str_Error_Creating_Account[];
extern char str_Error_Entering_room[];
extern char str_Error_Issueing_Challenge[];
extern char str_Game_Event[];
extern char str_Game_Mode[];
extern char str_Game_Path[];
extern char str_HDTV[];
extern char str_Host_Address[];
extern char str_Network_pct_s[];
extern char str_Number_of_AI_riders[];
extern char str_Off_NTSC[];
extern char str_On_480p[];
extern char str_Persona_Error[];
extern char str_Play_Game[];
extern char str_Playlist[];
extern char str_Real_Front_End[];
extern char str_Screen_Calibration[];
extern char str_Selecting_Persona[];
extern char str_Selecting_Room[];
extern char str_Track[];
extern char str_Waiting_for_reponse[];
extern char str_pleaseat_get_lost[];
extern char str_press_start_to_play[];

//100%
INCLUDE_ASM("fe/debugfe", testWCBAMStartLocation__13cTrackFileMan13eBELocationID);
#ifdef SKIP_ASM
/** Whether a World Circuit race down the mountain can start here: the hubs and the three backcountry courses. */
bool cTrackFileMan::testWCBAMStartLocation(eBELocationID loc)
{
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (pNewRaceInt->getLocationType(loc) == kLOCATIONTYPE_HUB)
        return true;
    if (loc >= kLOCATION_ABC1 && loc <= kLOCATION_EBC3)
        return true;
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", getNextWCBAMStartLocation__13cTrackFileMani);
#ifdef SKIP_ASM
/** The next World Circuit start after @p i, round the list; -1 without any. */
int cTrackFileMan::getNextWCBAMStartLocation(int i)
{
    if (NumWCBAMStartLocations == 0)
        return -1;
    i = (i + 1) % NumLocations;
    while (!LocationInfo[i].bIsWCBAMStart)
        i = (i + 1) % NumLocations;
    return i;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", getPrevWCBAMStartLocation__13cTrackFileMani);
#ifdef SKIP_ASM
int cTrackFileMan::getPrevWCBAMStartLocation(int i)
{
    if (NumWCBAMStartLocations == 0)
        return -1;
    i = (i + NumLocations - 1) % NumLocations;
    while (!LocationInfo[i].bIsWCBAMStart)
        i = (i + NumLocations - 1) % NumLocations;
    return i;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", legalTrackMode__13cTrackFileMani11eBEGameMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** Whether location @p i has a course for the mode: each mode has its own run of locations, a free ride has all. */
bool cTrackFileMan::legalTrackMode(int i, eBEGameMode mode)
{
    if (i >= 0 && i < NumLocations) {
        unsigned int loc = LocationInfo[i].locationID;
        switch (mode) {
        case kGAMEMODE_RACE:
            if (loc < kLOCATION_ASS1)
                return true;
            break;
        case kGAMEMODE_SLOPESTYLE:
            if (loc >= kLOCATION_ASS1 && loc < kLOCATION_ABA1)
                return true;
            break;
        case kGAMEMODE_BIGAIR:
            if (loc >= kLOCATION_ABA1 && loc < kLOCATION_BHP1)
                return true;
            break;
        case kGAMEMODE_HALFPIPE:
            if (loc >= kLOCATION_BHP1 && loc < kLOCATION_ABC1)
                return true;
            break;
        case kGAMEMODE_TIMECHALLENGE:
        case kGAMEMODE_PNTSCHALLENGE:
            if (loc >= kLOCATION_ABC1 && loc <= kLOCATION_EBC3)
                return true;
            break;
        case kGAMEMODE_FREERIDE:
            if (!((cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace))->getLocationType(loc))
                return true;
            break;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", getNextLocation__13cTrackFileMani11eBEGameMode);
#ifdef SKIP_ASM
/** The next location after @p i with a course for the mode, round the list; -1 without any. */
int cTrackFileMan::getNextLocation(int i, eBEGameMode mode)
{
    int next = (i + 1) % NumLocations;
    for (int count = 0; count < NumLocations; count++) {
        if (legalTrackMode(next, mode))
            return next;
        next = (next + 1) % NumLocations;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", getPrevLocation__13cTrackFileMani11eBEGameMode);
#ifdef SKIP_ASM
int cTrackFileMan::getPrevLocation(int i, eBEGameMode mode)
{
    int prev = (i + NumLocations - 1) % NumLocations;
    for (int count = 0; count < NumLocations; count++) {
        if (legalTrackMode(prev, mode))
            return prev;
        prev = (prev + NumLocations - 1) % NumLocations;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", scanTrackIndex__13cTrackFileManPCc);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
static inline bool isBlank(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

static inline bool isPathChar(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.'
           || c == '-' || c == '/';
}

/**
 * Adds the tracks that a text file lists, one name after the other, in quotes or not. Of a DOS path only the file's
 * name counts, up to its first dot. Nothing calls it.
 */
void cTrackFileMan::scanTrackIndex(const char* indexname)
{
    int size;
    char* pData = (char*)FILE_loadsizez(indexname, &size, 0x100);
    if (pData == 0)
        return;
    char* pChar = pData;
    for (;;) {
        while (pChar < pData + size) {
            if (!isBlank(*pChar))
                break;
            pChar++;
        }
        if (!(pChar < pData + size))
            break;
        if (*pChar == '"' || *pChar == '\'')
            pChar++;
        if (!(pChar < pData + size))
            break;
        char* pName = pChar;
        char* pEnd = 0;
        for (;;) {
            while (pChar < pData + size) {
                if (!isPathChar(*pChar))
                    break;
                if (pEnd == 0 && *pChar == '.')
                    pEnd = pChar;
                pChar++;
            }
            if ((pChar < pData + size && *pChar == '\\') || *pChar == ':') {
                pName = pChar + 1;
                pEnd = 0;
                pChar = pName;
                continue;
            }
            break;
        }
        if (pEnd == 0)
            pEnd = pChar;
        if (pChar < pData + size && (*pChar == '"' || *pChar == '\''))
            pChar++;
        if (pEnd == pName)
            continue;
        cBXString name(pName, pEnd - pName);
        if (checkLocation(name.Str, name.Str)) {
            strcpy(LocationInfo[NumLocations].File, name.Str);
            strcpy(LocationInfo[NumLocations].BigFile, name.Str);
            LocationInfo[NumLocations].locationID = kLOCATION_DEBUG;
            LocationInfo[NumLocations].bIsBAM = 0;
            NumLocations++;
        }
    }
    MEM_free(pData);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", scanLocations__13cTrackFileMan);
#ifdef SKIP_ASM
/** Lists the game's locations that are in the mountain's big file, BAM.big. */
void cTrackFileMan::scanLocations()
{
    tWorldSectionScan sections[24];
    NumLocations = 0;
    NumBAMLocations = 0;
    NumWCBAMStartLocations = 0;
    MEM_fill(LocationInfo, 0, sizeof(LocationInfo));
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    for (int i = 0; i < kLOCATION_DEBUG; i++)
        sections[i].sectionName = (const char*)pNewRaceInt->getLocationFile(i);
    if (checkLocation(kLOCATION_DEBUG, sections, "BAM")) {
        for (int i = 0; i < kLOCATION_DEBUG && NumLocations < 256; i++) {
            if (sections[i].bFound) {
                strcpy(LocationInfo[NumLocations].File, (const char*)pNewRaceInt->getLocationFile(i));
                strcpy(LocationInfo[NumLocations].BigFile, "BAM");
                LocationInfo[NumLocations].locationID = (eBELocationID)i;
                LocationInfo[NumLocations].bIsBAM = 1;
                NumBAMLocations++;
                if (testWCBAMStartLocation(LocationInfo[NumLocations].locationID)) {
                    LocationInfo[NumLocations].bIsWCBAMStart = 1;
                    NumWCBAMStartLocations++;
                }
                NumLocations++;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", checkLocation__13cTrackFileManPCcT1);
#ifdef SKIP_ASM
/** Whether a track can be added: it is not in the list yet, and its big file has it. */
bool cTrackFileMan::checkLocation(const char* sLocationFile, const char* sBigFile)
{
    for (int i = 0; i < NumLocations; i++) {
        if (strcasecmp(sLocationFile, LocationInfo[i].File) == 0
            && strcasecmp(sBigFile, LocationInfo[i].BigFile) == 0)
            return false;
    }
    cBXString worldName = "data/worlds/" + cBXString(sBigFile);
    cBigFile bigFile((worldName + ".big").Str, 0x100);
    tWorldSectionScan section;
    section.sectionName = sLocationFile;
    bool bValid = isValidMap(worldName.Str, 1, &section);
    return bValid ? section.bFound : false;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", checkLocation__13cTrackFileManiP17tWorldSectionScanPCc);
#ifdef SKIP_ASM
/**
 * The same for several tracks of one big file: @p pSectionScan's bFound says which. False when there is nothing to add
 * (but not when all it found is in the list already).
 */
bool cTrackFileMan::checkLocation(int iNumSectionScan, tWorldSectionScan* pSectionScan, const char* sBigFile)
{
    bool bNew = false;
    for (int i = 0; i < iNumSectionScan; i++) {
        bool bListed = false;
        for (int j = 0; j < NumLocations; j++) {
            if (strcasecmp(pSectionScan[i].sectionName, LocationInfo[j].File) == 0
                && strcasecmp(sBigFile, LocationInfo[j].BigFile) == 0) {
                bListed = true;
                break;
            }
        }
        if (!bListed) {
            bNew = true;
            break;
        }
    }
    if (!bNew)
        return false;
    cBXString worldName = "data/worlds/" + cBXString(sBigFile);
    cBigFile bigFile((worldName + ".big").Str, 0x100);
    bool bFound = isValidMap(worldName.Str, iNumSectionScan, pSectionScan);
    if (!bFound)
        return false;
    for (int i = 0; i < iNumSectionScan; i++) {
        if (pSectionScan[i].bFound) {
            for (int j = 0; j < NumLocations; j++) {
                if (strcasecmp(pSectionScan[i].sectionName, LocationInfo[j].File) == 0
                    && strcasecmp(sBigFile, LocationInfo[j].BigFile) == 0) {
                    pSectionScan[i].bFound = 0;
                    break;
                }
            }
        }
    }
    return bFound;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __14cBackgroundMan);
#ifdef SKIP_ASM
cBackgroundMan::cBackgroundMan()
{
    miNumImage = 0;
    miActiveImage = kNoImage;
    mpiImageTID = 0;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", _$_14cBackgroundMan);
#ifdef SKIP_ASM
cBackgroundMan::~cBackgroundMan()
{
    if (mpiImageTID != 0) {
        for (int i = 0; i < miNumImage; i++) {
            if (mpiImageTID[i] >= 0)
                GrMan->RemoveTexture(mpiImageTID[i]);
        }
        // EA's delete[]: it asks once more, and its operator is cMemMan_free.
        if (mpiImageTID != 0)
            cMemMan_free(mpiImageTID);
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", setActiveImage__14cBackgroundMani);
#ifdef SKIP_ASM
/** An image that is not there means none. */
bool cBackgroundMan::setActiveImage(int i)
{
    if (i >= 0 && i < miNumImage)
        miActiveImage = i;
    else
        miActiveImage = kNoImage;
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", loadImages__14cBackgroundMan);
#ifdef SKIP_ASM
/** Loads the pictures of the screen calibration row as textures. */
bool cBackgroundMan::loadImages()
{
    SHAPEFILE* pShapeFile = (SHAPEFILE*)FILE_loadz("data/textures/backs.ssh", 0x100);
    if (pShapeFile == 0)
        return false;
    miNumImage = pShapeFile->num;
    mpiImageTID = new ("BackTID", 0, 0) int[miNumImage];
    for (int i = 0; i < miNumImage; i++) {
        SHAPE* pShape = INLINESHAPE_pointer(pShapeFile, i);
        SHAPE* pUnpacked = (SHAPE*)SHAPE_unpack(pShape);
        mpiImageTID[i] = GrMan->AddTexture(pUnpacked, "back", 0, 1, -1);
        if (pUnpacked != pShape && pUnpacked != 0)
            cMemMan_free(pUnpacked);
    }
    if (pShapeFile != 0)
        cMemMan_free(pShapeFile);
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", renderImage__14cBackgroundMan);
#ifdef SKIP_ASM
/** Draws the active picture over the whole screen. */
void cBackgroundMan::renderImage()
{
    if (miActiveImage < 0 || miActiveImage >= miNumImage)
        return;
    GrMan->PushViewport();
    GrMan->PushView();
    GrMan->PushDrawState();
    GrMan->SetDrawLayer(GM_DRAWLAYER_OVERLAY0);
    GrMan->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_GREATER, 13);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity);
    GrMan->SetDrawLayer(GM_DRAWLAYER_OVERLAY0);
    GrMan->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_GREATER, 13);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    tBxVertex verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].a = 0x80;
        verts[i].r = 0x80;
        verts[i].g = 0x80;
        verts[i].b = 0x80;
        verts[i].one = 1.0f;
    }
    verts[0].p = t4Vector(0.0f, 0.0f, 0.0f, 1.0f);
    verts[1].p = t4Vector(640.0f, 0.0f, 0.0f, 1.0f);
    verts[2].p = t4Vector(0.0f, 480.0f, 0.0f, 1.0f);
    verts[3].p = t4Vector(640.0f, 480.0f, 0.0f, 1.0f);
    verts[0].u = 0.0f;
    verts[0].v = 0.0f;
    verts[1].u = 1.0f;
    verts[1].v = 0.0f;
    verts[2].u = 0.0f;
    verts[2].v = 1.0f;
    verts[3].u = 1.0f;
    verts[3].v = 1.0f;
    GrMan->SetDrawLayer(GM_DRAWLAYER_OVERLAY15);
    GrMan->SetTexture(mpiImageTID[miActiveImage], 0);
    GrMan->RenderTriStrip(4, verts, 0);
    GrMan->PopDrawState();
    GrMan->PopView();
    GrMan->PopViewport();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __16cDebugMenuScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** Lists the tracks and sets up a free ride down the mountain, or a single event when there is no mountain. */
cDebugMenuScreen::cDebugMenuScreen()
{
    TrackFileMan.scanLocations();
    BackgroundMan.loadImages();
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENetworkInterface* pNetworkInt = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    CurrentBoard = 0;
    cBE::getBE()->BoardType = CurrentBoard;
    CurrentBoard = 0;
    pNewRaceInt->setNumberHumans(1);
    for (int i = 0; i < 3; i++)
        LastGamePathGameMode[i] = kGAMEMODE_FREERIDE;
    pNewRaceInt->setGamePath(kGAMEPATH_WORLDCIRCUIT);
    pNewRaceInt->setGameMode(kGAMEMODE_FREERIDE);
    pNewRaceInt->setGameEvent(kGAMEEVENT_FREERIDE);
    currentLocation = 0;
    pNetworkInt->setIsNetworkGame(false);
    if (EnableOnline != 0) {
        cVoipMan::destroyInstance();
        BuddyMan::destroyInstance();
        LobbyMan::destroyInstance();
        cCommSystem::destroy();
        cCommSystem_construct();
        cCommSystem_netConnQuery(cCommSystem_mCommSystem, "mc0:");
        LobbyMan::createInstance();
        BuddyMan::createInstance();
        cVoipMan::createInstance();
    }
    if (TrackFileMan.getNumWCBAMStartLocation()) {
        if (!TrackFileMan.isWCBAMStartLocation(currentLocation))
            currentLocation = TrackFileMan.getNextWCBAMStartLocation(currentLocation);
    } else {
        setGamePath(kGAMEPATH_SINGLEEVENT);
    }
    int loc = TrackFileMan.getLocationID(currentLocation);
    pNewRaceInt->setLocationID(loc);
    if (!TrackFileMan.isBAMLocation(currentLocation))
        pNewRaceInt->setDebugNonBAMLocation();
    if (loc == kLOCATION_DEBUG)
        pNewRaceInt->setDebugLocationFile(TrackFileMan.getLocationFile(currentLocation));
    SelectedItem = kTrackItem;
    pNetworkInt->setLatency(1.0f / 60.0f);
    pNetworkInt->setPort(3658);
    pNetworkInt->setIsHost(false);
    pNetworkInt->submit();
    NetworkMode = kNetwork_Disabled;
    CurrentPlaylist = 0;
    CurrentBack = cBackgroundMan::kNoImage;
    cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    pNewPlayerInt->setPlayerCtrlID(0, 0);
    pNewPlayerInt->setPlayerCtrlID(1, 1);
    CurrentChar = 2;
    pNewPlayerInt->setPlayerCharID(0, 2);
    CurrentMap = pNewPlayerInt->getControllerMapping(0);
    cAudioInterface::bxAudio()->SelectPlayList(cAudioInterface::bxAudio()->GetPlayListName(CurrentPlaylist));
    pNewPlayerInt->submit();
    pNewRaceInt->submit();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", update__16cDebugMenuScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline int stepRow(int row, int step)
{
    return (row + cDebugMenuScreen::kNumItems + step) % cDebugMenuScreen::kNumItems;
}

/** Moves the cursor, or changes what the row under it says. Start begins the game (or the real front end). */
void cDebugMenuScreen::update()
{
    // PC: a race descriptor starts the game as Start does (pc/net/race.cpp)
    if (SSXApp->getInput(0)->getState(kIS_FEAdvance) || PC_HOOK_HANDLED(race_fe, this)) {
        connectDirectLink();
        if (SelectedItem == kRealFEItem) {
            SSXApp->UseRealFE = 1;
            SSXApp->setNextModule(new ("cPreFELoadScreen", 0x100, 0) cPreFELoadScreen);
        } else {
            SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
        }
    }
    int key = (int)SSXApp->getInput(0)->getValue(kIS_MenuKey);
    if (key == kMenuKeyUp && CurrentBack == cBackgroundMan::kNoImage) {
        SelectedItem = stepRow(SelectedItem, -1);
        if (SelectedItem == kLobbyItem) {
            if (cCommSystem_mCommSystem == 0)
                SelectedItem = stepRow(SelectedItem, -2);
            else if (cCommSystem_mNumNetConn <= 0)
                SelectedItem = stepRow(SelectedItem, -1);
        }
        return;
    }
    if (key == kMenuKeyDown && CurrentBack == cBackgroundMan::kNoImage) {
        SelectedItem = (SelectedItem + 1) % kNumItems;
        if (SelectedItem == kNetworkItem && cCommSystem_mCommSystem == 0)
            SelectedItem = stepRow(SelectedItem, 2);
        if (SelectedItem == kLobbyItem) {
            if (cCommSystem_mCommSystem == 0 || cCommSystem_mNumNetConn <= 0)
                SelectedItem = stepRow(SelectedItem, 1);
        }
        return;
    }
    switch (SelectedItem) {
    case kGamePathItem: {
        cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)SSXApp->getBE()->getInterface(kInt_Newrace);
        int path = pNewRaceInt->getGamePath();
        if (key == kMenuKeyRight) {
            path = (path + 1) % kGAMEPATH_NUM;
            if (path == kGAMEPATH_WORLDCIRCUIT) {
                if (TrackFileMan.getNumWCBAMStartLocation()) {
                    if (!TrackFileMan.isWCBAMStartLocation(currentLocation))
                        currentLocation = TrackFileMan.getNextWCBAMStartLocation(currentLocation);
                    pNewRaceInt->setLocationID(TrackFileMan.getLocationID(currentLocation));
                } else {
                    path = (path + 1) % kGAMEPATH_NUM;
                }
            }
            setGamePath(path);
        } else if (key == kMenuKeyLeft) {
            path = (path + kGAMEPATH_NUM - 1) % kGAMEPATH_NUM;
            if (path == kGAMEPATH_WORLDCIRCUIT) {
                if (TrackFileMan.getNumWCBAMStartLocation()) {
                    if (!TrackFileMan.isWCBAMStartLocation(currentLocation))
                        currentLocation = TrackFileMan.getNextWCBAMStartLocation(currentLocation);
                    pNewRaceInt->setLocationID(TrackFileMan.getLocationID(currentLocation));
                } else {
                    path = (path + kGAMEPATH_NUM - 1) % kGAMEPATH_NUM;
                }
            }
            setGamePath(path);
        }
        // The first mode from the present one that the path has, and that a track has a course for.
        bool bNewLocation = false;
        int mode = pNewRaceInt->getGameMode();
        do {
            while (!pNewRaceInt->setGameMode(mode))
                mode = (mode + 1) % kGAMEMODE_NUM;
            if (!TrackFileMan.legalTrackMode(currentLocation, (eBEGameMode)mode)) {
                bNewLocation = true;
                currentLocation = TrackFileMan.getNextLocation(currentLocation, (eBEGameMode)mode);
            }
        } while (currentLocation < 0);
        if (bNewLocation) {
            int loc = TrackFileMan.getLocationID(currentLocation);
            pNewRaceInt->setLocationID(loc);
            if (!TrackFileMan.isBAMLocation(currentLocation))
                pNewRaceInt->setDebugNonBAMLocation();
            if (loc == kLOCATION_DEBUG)
                pNewRaceInt->setDebugLocationFile(TrackFileMan.getLocationFile(currentLocation));
        }
        pNewRaceInt->submit();
        int event = pNewRaceInt->getGameEvent();
        if (!pNewRaceInt->setGameEvent(event)) {
            event = (event + 1) % kGAMEEVENT_NUM;
            while (!pNewRaceInt->setGameEvent(event))
                event = (event + 1) % kGAMEEVENT_NUM;
            pNewRaceInt->submit();
        }
        int numAI = pNewRaceInt->getAIRiders_Num();
        int maxAI = getMaxAIRiders(pNewRaceInt->getGamePath(), pNewRaceInt->getGameMode(), pNewRaceInt->getGameEvent());
        if (maxAI < numAI) {
            pNewRaceInt->setNumberAI(maxAI);
            pNewRaceInt->submit();
        }
        break;
    }
    case kGameModeItem: {
        cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)SSXApp->getBE()->getInterface(kInt_Newrace);
        if (pNewRaceInt->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
            pNewRaceInt->setGameMode(kGAMEMODE_FREERIDE);
            pNewRaceInt->setNumberAI(0);
            pNewRaceInt->submit();
            break;
        }
        int mode = pNewRaceInt->getGameMode();
        if (key != kMenuKeyLeft && key != kMenuKeyRight)
            return;
        bool bNewLocation = false;
        do {
            do {
                if (key == kMenuKeyRight)
                    mode = (mode + 1) % kGAMEMODE_NUM;
                else if (key == kMenuKeyLeft)
                    mode = (mode + kGAMEMODE_NUM - 1) % kGAMEMODE_NUM;
            } while (!pNewRaceInt->setGameMode(mode));
            if (!TrackFileMan.legalTrackMode(currentLocation, (eBEGameMode)mode)) {
                bNewLocation = true;
                currentLocation = TrackFileMan.getNextLocation(currentLocation, (eBEGameMode)mode);
            }
        } while (currentLocation < 0);
        if (bNewLocation) {
            int loc = TrackFileMan.getLocationID(currentLocation);
            pNewRaceInt->setLocationID(loc);
            if (!TrackFileMan.isBAMLocation(currentLocation))
                pNewRaceInt->setDebugNonBAMLocation();
            if (loc == kLOCATION_DEBUG)
                pNewRaceInt->setDebugLocationFile(TrackFileMan.getLocationFile(currentLocation));
        }
        pNewRaceInt->submit();
        int event = pNewRaceInt->getGameEvent();
        if (!pNewRaceInt->setGameEvent(event)) {
            event = (event + 1) % kGAMEEVENT_NUM;
            while (!pNewRaceInt->setGameEvent(event))
                event = (event + 1) % kGAMEEVENT_NUM;
            pNewRaceInt->submit();
        }
        int numAI = pNewRaceInt->getAIRiders_Num();
        int maxAI = getMaxAIRiders(pNewRaceInt->getGamePath(), pNewRaceInt->getGameMode(), pNewRaceInt->getGameEvent());
        if (maxAI < numAI) {
            pNewRaceInt->setNumberAI(maxAI);
            pNewRaceInt->submit();
        }
        break;
    }
    case kGameEventItem: {
        cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)SSXApp->getBE()->getInterface(kInt_Newrace);
        int event = pNewRaceInt->getGameEvent();
        if (pNewRaceInt->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
            pNewRaceInt->setGameMode(kGAMEMODE_FREERIDE);
            pNewRaceInt->setNumberAI(0);
        } else if (key == kMenuKeyLeft || key == kMenuKeyRight) {
            do {
                if (key == kMenuKeyRight)
                    event = (event + 1) % kGAMEEVENT_NUM;
                else if (key == kMenuKeyLeft)
                    event = (event + kGAMEEVENT_NUM - 1) % kGAMEEVENT_NUM;
            } while (!pNewRaceInt->setGameEvent(event));
        }
        pNewRaceInt->submit();
        int numAI = pNewRaceInt->getAIRiders_Num();
        int maxAI = getMaxAIRiders(pNewRaceInt->getGamePath(), pNewRaceInt->getGameMode(), pNewRaceInt->getGameEvent());
        if (maxAI < numAI) {
            pNewRaceInt->setNumberAI(maxAI);
            pNewRaceInt->submit();
        }
        break;
    }
    case kFirstTimeWCItem: {
        cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)SSXApp->getBE()->getInterface(kInt_Newrace);
        cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)SSXApp->getBE()->getInterface(kInt_Newplayer);
        bool bFirstTime = pNewPlayerInt->isFirstTimeWC(0);
        if (pNewRaceInt->getGamePath() != kGAMEPATH_WORLDCIRCUIT)
            break;
        if (key != kMenuKeyLeft && key != kMenuKeyRight)
            return;
        if (key == kMenuKeyRight)
            bFirstTime = true;
        else if (key == kMenuKeyLeft)
            bFirstTime = false;
        pNewPlayerInt->setIsFirstTimeWC(0, bFirstTime);
        pNewPlayerInt->setFirstTimeOnTrack(bFirstTime, 0, 14);
        pNewPlayerInt->submit();
        break;
    }
    case kTrackItem: {
        cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)SSXApp->getBE()->getInterface(kInt_Newrace);
        if (key != kMenuKeyLeft && key != kMenuKeyRight)
            return;
        if (pNewRaceInt->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
            if (key == kMenuKeyRight)
                currentLocation = TrackFileMan.getNextWCBAMStartLocation(currentLocation);
            else if (key == kMenuKeyLeft)
                currentLocation = TrackFileMan.getPrevWCBAMStartLocation(currentLocation);
        } else {
            int mode = pNewRaceInt->getGameMode();
            do {
                if (key == kMenuKeyRight)
                    currentLocation =
                        TrackFileMan.getNextLocation(currentLocation, (eBEGameMode)pNewRaceInt->getGameMode());
                else
                    currentLocation =
                        TrackFileMan.getPrevLocation(currentLocation, (eBEGameMode)pNewRaceInt->getGameMode());
                if (currentLocation < 0) {
                    do
                        mode = (mode + 1) % kGAMEMODE_NUM;
                    while (!pNewRaceInt->setGameMode(mode));
                }
            } while (currentLocation < 0);
            pNewRaceInt->submit();
        }
        int loc = TrackFileMan.getLocationID(currentLocation);
        pNewRaceInt->setLocationID(loc);
        if (!TrackFileMan.isBAMLocation(currentLocation))
            pNewRaceInt->setDebugNonBAMLocation();
        if (loc == kLOCATION_DEBUG)
            pNewRaceInt->setDebugLocationFile(TrackFileMan.getLocationFile(currentLocation));
        pNewRaceInt->submit();
        break;
    }
    case kBoardItem:
        // One kind of board: always 0.
        if (key == kMenuKeyRight)
            CurrentBoard = (CurrentBoard + 1) % kNumBoards;
        else if (key == kMenuKeyLeft)
            CurrentBoard = (CurrentBoard + kNumBoards - 1) % kNumBoards;
        SSXApp->getBE()->BoardType = CurrentBoard;
        break;
    case kCharItem: {
        cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        if (key == kMenuKeyRight)
            CurrentChar = (CurrentChar + 1) % kNumChars;
        else if (key == kMenuKeyLeft)
            CurrentChar = (CurrentChar + kNumChars - 1) % kNumChars;
        pNewPlayerInt->setPlayerCharID(0, CurrentChar);
        pNewPlayerInt->submit();
        break;
    }
    case kCtrlMapItem: {
        if (key == kMenuKeyLeft || key == kMenuKeyRight)
            CurrentMap = !CurrentMap;
        cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        pNewPlayerInt->setControllerMapping(0, CurrentMap);
        pNewPlayerInt->submit();
        break;
    }
    case kNumAIRidersItem: {
        cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)SSXApp->getBE()->getInterface(kInt_Newrace);
        int numAI = pNewRaceInt->getAIRiders_Num();
        int maxAI = getMaxAIRiders(pNewRaceInt->getGamePath(), pNewRaceInt->getGameMode(), pNewRaceInt->getGameEvent());
        if (maxAI < numAI)
            numAI = maxAI;
        for (;;) {
            if (key == kMenuKeyRight)
                numAI = (pNewRaceInt->getAIRiders_Num() + 1) % (maxAI + 1);
            else if (key == kMenuKeyLeft)
                numAI = (pNewRaceInt->getAIRiders_Num() + maxAI) % (maxAI + 1);
            if (pNewRaceInt->setNumberAI(numAI))
                break;
            if (key != kMenuKeyLeft && key != kMenuKeyRight)
                break;
        }
        pNewRaceInt->submit();
        break;
    }
    case kBackgroundItem:       // -1, no picture, is one more in the round
        if (key == kMenuKeyRight)
            CurrentBack = (CurrentBack + 2) % (BackgroundMan.getNumImage() + 1) - 1;
        else if (key == kMenuKeyLeft)
            CurrentBack = (CurrentBack + BackgroundMan.getNumImage() + 1) % (BackgroundMan.getNumImage() + 1) - 1;
        BackgroundMan.setActiveImage(CurrentBack);
        break;
    case kDTVItem:
        if (key != kMenuKeyLeft && key != kMenuKeyRight)
            return;
        GrMan->SetDTV(!GrMan->GetDTV());
        break;
    case kPlaylistItem:
        if (key == kMenuKeyRight) {
            CurrentPlaylist = (CurrentPlaylist + 1) % cAudioInterface::bxAudio()->GetNumPlayLists();
            cAudioInterface::bxAudio()->SelectPlayList(cAudioInterface::bxAudio()->GetPlayListName(CurrentPlaylist));
        } else if (key == kMenuKeyLeft) {
            CurrentPlaylist = (CurrentPlaylist + cAudioInterface::bxAudio()->GetNumPlayLists() - 1)
                              % cAudioInterface::bxAudio()->GetNumPlayLists();
            cAudioInterface::bxAudio()->SelectPlayList(cAudioInterface::bxAudio()->GetPlayListName(CurrentPlaylist));
        }
        break;
    case kNetworkItem: {
        if (key == kMenuKeySelect) {
            if (NetworkMode == kNetwork_NetGui)
                netConfig_launchGui();
            if (NetworkMode == kNetwork_DNAS)
                dnasDebug_runAuth();
        }
        if (cCommSystem_mCommSystem == 0)
            return;
        // Host and Join want a network connection.
        if (key == kMenuKeyRight) {
            NetworkMode++;
            if (cCommSystem_mNumNetConn <= 0 && (NetworkMode == kNetwork_Host || NetworkMode == kNetwork_Join))
                NetworkMode = kNetwork_NetGui;
        } else if (key == kMenuKeyLeft) {
            NetworkMode--;
            if (cCommSystem_mNumNetConn <= 0 && (NetworkMode == kNetwork_Host || NetworkMode == kNetwork_Join))
                NetworkMode = kNetwork_Disabled;
        }
        if (NetworkMode > kNetwork_DNAS)
            NetworkMode = kNetwork_Disabled;
        if (NetworkMode < kNetwork_Disabled)
            NetworkMode = kNetwork_DNAS;
        cBENetworkInterface* pNetworkInt = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
        pNetworkInt->setIsNetworkGame(NetworkMode != kNetwork_Disabled && NetworkMode < kNetwork_NetGui);
        pNetworkInt->setIsHost(NetworkMode == kNetwork_Host);
        pNetworkInt->submit();
        if (NetworkMode != kNetwork_Disabled) {
            if (NetworkMode != kNetwork_NetGui) {
                if (cCommSystem_mCommSystem->isNetConnIdle()) {
                    cCommSystem_mCommSystem->netConnConnect(0);
                    while (cCommSystem_mCommSystem->isNetConnBusy()) {
                        cCommSystem_mCommSystem->update();
                        SYNCTASK_run(0);
                        THREAD_yieldticks(1);
                    }
                }
            }
        } else {
            if (!cCommSystem_mCommSystem->isNetConnIdle())
                cCommSystem_mCommSystem->netConnDisconnect();
        }
        break;
    }
    case kLobbyItem:
        if (cCommSystem_mCommSystem == 0)
            return;
        if (cCommSystem_mNumNetConn <= 0)
            return;
        if (key == kMenuKeySelect)
            SSXApp->getDebugFE()->startlobby();
        break;
    case kRealFEItem:
        break;
    }
    if (key == kMenuKeyLeft || key == kMenuKeyRight) {
        cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        CurrentBoard = SSXApp->getBE()->BoardType;
        CurrentChar = pNewPlayerInt->getPlayerCharID(0);
    }
}
#endif

#ifdef SKIP_ASM
// What the network row can say (names ours). The table stands with retail's data.
struct tNetworkModeNames {
    char* name[5];
};
extern const tNetworkModeNames kNetworkModeNames;
#endif

//100%
INCLUDE_ASM("fe/debugfe", draw__16cDebugMenuScreen);
#ifdef SKIP_ASM
/** Draws the rows, the one under the cursor in red, or the picture of the screen calibration row. */
void cDebugMenuScreen::draw()
{
    if (BackgroundMan.getActiveImage() >= 0) {
        BackgroundMan.renderImage();
        return;
    }
    cFont* pFont = SSXApp->getDebugFE()->getFont();
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBECharacterInterface* pCharacterInt = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)SSXApp->getBE()->getInterface(kInt_Newplayer);
    const float left = 60.0f;
    const float right = 580.0f;
    const float lineheight = pFont->getMaxCharHeight();
    pFont->setScale(1.0f, 1.0f);
    // A byte of a colour as a float. Not the same as n / 255.0f, which differs in the last bit for these.
    const float kByteToColour = 1.0f / 255.0f;
    tARGB selectColor(1.0f, 200.0f * kByteToColour, 0.0f, 0.0f);
    tARGB normalColor(1.0f, 200.0f * kByteToColour, 200.0f * kByteToColour, 200.0f * kByteToColour);
    tARGB disabledColor(1.0f, 100.0f * kByteToColour, 100.0f * kByteToColour, 100.0f * kByteToColour);
    float y = 20.0f;
    char track[128];

    pFont->setColor(SelectedItem == kGamePathItem ? selectColor : normalColor);
    pFont->text(left, y, str_Game_Path);
    pFont->righttext((const char*)pNewRaceInt->getPathName(), right, y);
    y += lineheight;
    pFont->setColor(SelectedItem == kGameModeItem ? selectColor : normalColor);
    pFont->text(left, y, str_Game_Mode);
    pFont->righttext((const char*)pNewRaceInt->getModeName(), right, y);
    y += lineheight;
    pFont->setColor(SelectedItem == kGameEventItem ? selectColor : normalColor);
    pFont->text(left, y, str_Game_Event);
    pFont->righttext((const char*)pNewRaceInt->getEventName(), right, y);
    y += lineheight;
    pFont->setColor(SelectedItem == kFirstTimeWCItem ? selectColor : normalColor);
    pFont->text(left, y, str_1st_Time_WC_Flag);
    pFont->righttextf(right, y, "%d", pNewPlayerInt->isFirstTimeWC(0));
    y += lineheight;
    if (pNewRaceInt->isDebugBAMLocation())
        sprintf(track, "%s (%s-%s)", pNewRaceInt->getLocation()->locationName, pNewRaceInt->getLocation()->bigfileName,
                pNewRaceInt->getLocation()->fileName);
    else
        sprintf(track, "%s (%s)", pNewRaceInt->getLocation()->fileName, pNewRaceInt->getLocation()->fileName);
    pFont->setColor(SelectedItem == kTrackItem ? selectColor : normalColor);
    pFont->text(left, y, str_Track);
    pFont->righttext(track, right, y);
    y += lineheight;
    pFont->setColor(SelectedItem == kCharItem ? selectColor : normalColor);
    pFont->text(left, y, str_Character);
    pFont->righttext((const char*)pCharacterInt->getName(0), right, y);
    y += lineheight;
    pFont->setColor(SelectedItem == kCtrlMapItem ? selectColor : normalColor);
    pFont->text(left, y, str_Control_Map);
    pFont->righttextf(right, y, "%d", pNewPlayerInt->getControllerMapping(0));
    y += lineheight;
    pFont->setColor(SelectedItem == kBoardItem ? selectColor : normalColor);
    pFont->text(left, y, str_Board);
    pFont->righttext(cDebugMenuScreen_boardNameTable[CurrentBoard], right, y);
    y += lineheight;
    pFont->setColor(SelectedItem == kNumAIRidersItem ? selectColor : normalColor);
    pFont->text(left, y, str_Number_of_AI_riders);
    pFont->righttextf(right, y, "%d", pNewRaceInt->getAIRiders_Num());
    y += lineheight;
    pFont->setColor(SelectedItem == kBackgroundItem ? selectColor : normalColor);
    pFont->text(left, y, str_Screen_Calibration);
    pFont->righttextf(right, y, "%d", CurrentBack);
    y += lineheight;
    pFont->setColor(SelectedItem == kDTVItem ? selectColor : normalColor);
    pFont->text(left, y, str_HDTV);
    pFont->righttextf(right, y, "%s", GrMan->GetDTV() ? str_On_480p : str_Off_NTSC);
    y += lineheight;
    pFont->setColor(SelectedItem == kPlaylistItem ? selectColor : normalColor);
    pFont->text(left, y, str_Playlist);
    pFont->righttextf(right, y, "%s", cAudioInterface::bxAudio()->GetPlayListName(CurrentPlaylist));
    y += lineheight;
    unsigned int addr = 0;
    if (cCommSystem_mCommSystem != 0)
        cCommSystem_mCommSystem->netConnLocalAddr((int*)&addr);
    char addrText[32];
    sprintf(addrText, "%d.%d.%d.%d", addr >> 24, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF, addr & 0xFF);
    tNetworkModeNames networkModeNames = kNetworkModeNames;
    if (cCommSystem_mCommSystem != 0)
        pFont->setColor(SelectedItem == kNetworkItem ? selectColor : normalColor);
    else
        pFont->setColor(SelectedItem == kNetworkItem ? selectColor : disabledColor);
    pFont->textf(left, y, str_Network_pct_s, addrText);
    pFont->righttextf(right, y, "%s", networkModeNames.name[NetworkMode]);
    y += lineheight;
    y += 5.0f;
    pFont->setColor(SelectedItem == kLobbyItem ? selectColor : disabledColor);
    pFont->centertextf(320.0f, y, "Lobby");
    pFont->setColor(SelectedItem == kRealFEItem ? selectColor : normalColor);
    pFont->centertextf(320.0f, y + lineheight, str_Real_Front_End);
    if (!SSXApp->isLoading()) {
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.0f));
        pFont->centertext(320.0f, 420.0f, str_press_start_to_play);
    }
    pFont->setColor(tARGB(1.0f, 0.5f, 0.5f, 0.5f));
    pFont->textf1(left, 420.0f, 0.5f, 0.5f, str_Anims_pct_d, 7);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", setGamePath__16cDebugMenuScreeni);
#ifdef SKIP_ASM
/** Sets the game path, with the mode it had last. */
void cDebugMenuScreen::setGamePath(int path)
{
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)SSXApp->getBE()->getInterface(kInt_Newrace);
    LastGamePathGameMode[pNewRaceInt->getGamePath()] = pNewRaceInt->getGameMode();
    pNewRaceInt->setGamePath(path);
    pNewRaceInt->setGameMode(LastGamePathGameMode[path]);
    pNewRaceInt->submit();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", connectDirectLink__16cDebugMenuScreen);
#ifdef SKIP_ASM
/**
 * For the Network row's Host and Join: connects two consoles with fixed addresses (each the other's partner) and waits
 * for the other one, for ever if need be. The voice chat gets this console's own address, not the partner's.
 */
void cDebugMenuScreen::connectDirectLink()
{
    cBENetworkInterface* pNetworkInt = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    if (!pNetworkInt->getIsNetworkGame())
        return;
    char partnerAddr[32];
    int localAddr[4];
    cCommSystem_mCommSystem->netConnLocalAddr(localAddr);
    if (localAddr[0] == 0x0A0A3519)     // 10.10.53.25
        strcpy(partnerAddr, "10.10.53.35");
    else
        strcpy(partnerAddr, "10.10.53.25");
    int channel;
    if (pNetworkInt->getIsHost())
        channel = cCommSystem_openDSockChannel(cCommSystem_mCommSystem, partnerAddr, pNetworkInt->getPort(), 1);
    else
        channel = cCommSystem_openDSockChannel(cCommSystem_mCommSystem, partnerAddr, pNetworkInt->getPort(), 0);
    while (!cCommSystem_mCommSystem->isChannelConnected(channel)) {
        cCommSystem_mCommSystem->update();
        SYNCTASK_run(0);
        THREAD_yieldticks(1);
    }
    cGameComm_construct(channel, pNetworkInt->getIsHost());
    VoipMan->connect(localAddr[0]);
    VoipMan->turnVoiceOn();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", getMaxAIRiders__16cDebugMenuScreeniii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** How many computer riders the race can have. */
int cDebugMenuScreen::getMaxAIRiders(int path, int mode, int event)
{
    int maxAIRiders = path == kGAMEPATH_MULTIPLAYER ? 4 : 5;
    switch (mode) {
    case kGAMEMODE_RACE:
    case kGAMEMODE_FREERIDE:
    case kGAMEMODE_TIMECHALLENGE:
    case kGAMEMODE_PNTSCHALLENGE:
        maxAIRiders = 0;
        break;
    case kGAMEMODE_SLOPESTYLE:
    case kGAMEMODE_BIGAIR:
    case kGAMEMODE_HALFPIPE:
        maxAIRiders = 1;
        break;
    }
    return maxAIRiders;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __12ContinueMenu);
#ifdef SKIP_ASM
ContinueMenu::ContinueMenu() : mContinueItem("Continue")
{
    addItem(&mContinueItem, -1);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", dispatchLobbyEvent);
#ifdef SKIP_ASM
/** LobbyMan::update's way out for its events: the debug lobby screen if there is one, then the real front end. */
extern "C" void dispatchLobbyEvent(LobbyMan* self, online::Event* ev)
{
    if (cDebugLobbyScreen::instance != 0)
        cDebugLobbyScreen::instance->handleLobbyEvent(ev);
    lobbyman_postEventToTopScreen(ev);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __17cDebugLobbyScreen);
#ifdef SKIP_ASM
/** Each menu gets this screen, which it calls back when something is chosen. */
cDebugLobbyScreen::cDebugLobbyScreen()
    : mState(initialize_network), mLoginMenu(this, this), mPersonaMenu(this, this, this), mRoomMenu(this),
      mOccupantsMenu(this, this), mChatMenu(this), mChallengedMenu(this, this), mAbortMenu(this)
{
    cSSXApp* app = SSXApp;
    mMenuSys.setFont(app->getDebugFE()->getFont());
    mMenuSys.setInput(app->getInput(0));
    mMenuSys.setBoxTexture(app->getDebugFE()->getBoxTID());
    instance = this;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", _$_17cDebugLobbyScreen);
#ifdef SKIP_ASM
cDebugLobbyScreen::~cDebugLobbyScreen()
{
    instance = 0;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", update__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/** The lobby manager's update brings the events (dispatchLobbyEvent), the menus' input the answers. */
void cDebugLobbyScreen::update()
{
    cCommSystem_mCommSystem->update();
    LobbyMan_mLobbyMan->update();
    if (mMenuSys.getActiveMenu() != 0)
        mMenuSys.input();
    runStateMachine();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", handleLobbyEvent__17cDebugLobbyScreenPQ26online5Event);
#ifdef SKIP_ASM
// What the screen takes a challenge's event for. LobbyMan posts a plain Event for it, so the name read here is whatever
// lies behind it in memory (retail's mistake).
struct tChallengeEvent : online::Event {
    cBXString mName;

    tChallengeEvent();
};

/**
 * Goes on with the next step when the lobby server has answered. With SSXApp->AutoLobby there are no menus: the login
 * is the app's own, the persona the first one and the room the one called "A.West".
 */
void cDebugLobbyScreen::handleLobbyEvent(online::Event* ev)
{
    switch (ev->mType) {
    case kNetEvent_ConnectionMsg:
        mMenuSys.popAll();
        if (SSXApp->AutoLobby) {
            mState = initialize_network;
        } else {
            mState = disconnected_error;
            mMenuSys.pushMenu(&mContinueMenu);
        }
        break;
    case kNetEvent_Error:
        showLobbyError(static_cast<online::ErrorEvent*>(ev)->mError);
        break;
    case kNetEvent_LobbyConnect:
        if (SSXApp->AutoLobby) {
            LobbyMan_mLobbyMan->mUserName = SSXApp->UserName.Str;
            LobbyMan_mLobbyMan->mPassword = SSXApp->Password.Str;
            LobbyMan_mLobbyMan->authenticate();
            mState = wait_login_account;
        } else {
            mState = login_method;
            mMenuSys.pushMenu(&mLoginMenu);
        }
        break;
    case kNetEvent_AccountCreated:
        mState = wait_login_account;
        LobbyMan_mLobbyMan->mUserName = mUserName.Str;
        LobbyMan_mLobbyMan->mPassword = mPassword.Str;
        LobbyMan_mLobbyMan->authenticate();
        break;
    case kNetEvent_Authentication:
        if (SSXApp->AutoLobby) {
            mState = wait_select_persona;
            LobbyMan_mLobbyMan->selectPersonaAt(0);
        } else {
            mPersonaMenu.setpersonas(LobbyMan_mLobbyMan);
            mMenuSys.pushMenu(&mPersonaMenu);
            mState = select_persona;
        }
        break;
    case kNetEvent_PersonaSelected:
        if (SSXApp->AutoLobby) {
            for (int i = 0; i < LobbyMan_mLobbyMan->getnumrooms(); i++) {
                if (strcmp(LobbyMan_mLobbyMan->getRoomNameAt(i), "A.West") == 0) {
                    LobbyMan_mLobbyMan->joinRoomAt(i, 0);
                    mState = wait_room_select;
                }
            }
        } else {
            mMenuSys.pushMenu(&mRoomMenu);
            mState = select_room;
        }
        break;
    case kNetEvent_PersonaCreated:
    case kNetEvent_PersonaDeleted:
        mPersonaMenu.setpersonas(LobbyMan_mLobbyMan);
        mMenuSys.pushMenu(&mPersonaMenu);
        mState = select_persona;
        break;
    case kNetEvent_RoomSelected:
        if (LobbyMan_mLobbyMan->isInRoom()) {
            mMenuSys.pushMenu(&mOccupantsMenu);
            mState = present_room;
        } else {
            mMenuSys.pushMenu(&mRoomMenu);
            mState = select_room;
        }
        break;
    case 237:       // the challenge was declined,
    case 240:       // ignored
    case 241:
        mState = challenge_declined;
        mMenuSys.popAll();
        mMenuSys.pushMenu(&mContinueMenu);
        break;
    case 239:       // both have agreed
        startOnlineRace();
        mState = play_game;
        break;
    case 236:       // a challenge: only in the room's menu, elsewhere the answer is no
        if (mState == present_room) {
            mMenuSys.popAll();
            mState = challenge_response;
            mChallenger = static_cast<tChallengeEvent*>(ev)->mName;
            mChallengedMenu.mChallengerItem.Caption = mChallenger.Str;
            mMenuSys.pushMenu(&mChallengedMenu);
        } else {
            LobbyMan_mLobbyMan->sendDecline(static_cast<tChallengeEvent*>(ev)->mName.Str);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", showLobbyError__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** The error screen of the step that failed. With AutoLobby a login is tried again at once, for ever. */
void cDebugLobbyScreen::showLobbyError(int errorCode)
{
    mErrorCode = errorCode;
    switch (mState) {
    case wait_lobby_connect:
        showError(connection_error);
        break;
    case wait_create_account:
        showError(create_account_error);
        break;
    case wait_login_account:
        if (SSXApp->AutoLobby) {
            LobbyMan_mLobbyMan->mUserName = SSXApp->UserName.Str;
            LobbyMan_mLobbyMan->mPassword = SSXApp->Password.Str;
            LobbyMan_mLobbyMan->authenticate();
        } else {
            showError(login_account_error);
        }
        break;
    case wait_select_persona:
        showError(persona_error);
        break;
    case wait_create_persona:
        showError(persona_error);
        break;
    case wait_delete_persona:
        showError(persona_error);
        break;
    case wait_room_select:
        showError(room_error);
        break;
    case wait_challenge_response:
        showError(challenge_error);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", runStateMachine__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/**
 * Runs the state's step, and the next one's when it changes the state. Most states only wait for an event; the others
 * put a menu back that was closed without a choice, or go on when "Continue" was pressed.
 *
 * (The first step asks for the network and the second takes "asked for" as "there", so the lobby is called too early.)
 */
void cDebugLobbyScreen::runStateMachine()
{
    unsigned int state;
    do {
        state = mState;
        switch (state) {
        case initialize_network:
            if (cCommSystem_mCommSystem->isNetConnIdle())
                cCommSystem_mCommSystem->netConnConnect(0);
            mState = wait_network;
            break;
        case wait_network:
            if (!cCommSystem_mCommSystem->isNetConnBusy()) {
                LobbyMan_mLobbyMan->connect(0);
                mState = wait_lobby_connect;
            }
            break;
        case wait_challenge_response:
            if (!mMenuSys.isActive())
                mMenuSys.pushMenu(&mAbortMenu);
            break;
        case challenge_declined:
            if (!mMenuSys.isActive()) {
                mState = present_room;
                mMenuSys.pushMenu(&mOccupantsMenu);
            }
            break;
        case challenge_error:
            if (!mMenuSys.isActive()) {
                mMenuSys.pushMenu(&mOccupantsMenu);
                mState = present_room;
            }
            break;
        case login_account_error:
            if (!mMenuSys.isActive()) {
                mState = login_method;
                mMenuSys.pushMenu(&mLoginMenu);
            }
            break;
        case create_account_error:
            if (!mMenuSys.isActive()) {
                mState = login_method;
                mMenuSys.pushMenu(&mLoginMenu);
            }
            break;
        case connection_error:
        case disconnected_error:
            if (!mMenuSys.isActive())
                mState = initialize_network;
            break;
        case persona_error:
            if (!mMenuSys.isActive()) {
                mPersonaMenu.setpersonas(LobbyMan_mLobbyMan);
                mMenuSys.pushMenu(&mPersonaMenu);
                mState = select_persona;
            }
            break;
        case room_error:
            if (!mMenuSys.isActive()) {
                mMenuSys.pushMenu(&mRoomMenu);
                mState = select_room;
            }
            break;
        case challenge_response:
            if (mMenuSys.getMenuDepth() == 0)
                mMenuSys.pushMenu(&mChallengedMenu);
            break;
        case select_persona:
            if (mMenuSys.getMenuDepth() == 0)
                mMenuSys.pushMenu(&mPersonaMenu);
            break;
        case select_room:
            if (mMenuSys.getMenuDepth() == 0)
                mMenuSys.pushMenu(&mRoomMenu);
            mRoomMenu.updaterooms(LobbyMan_mLobbyMan);
            break;
        case present_room:
            if (mMenuSys.getMenuDepth() == 0) {
                LobbyMan_mLobbyMan->joinRoomAt(-1, 0);      // leaves the room
                mState = wait_room_select;
            } else {
                mOccupantsMenu.updateusers(LobbyMan_mLobbyMan);
            }
            break;
        case login_method:
            if (mMenuSys.getMenuDepth() == 0)
                mMenuSys.pushMenu(&mLoginMenu);
            break;
        case compose_chat:
            if (mMenuSys.getMenuDepth() == 0) {
                mState = present_room;
                mMenuSys.pushMenu(&mOccupantsMenu);
            }
            break;
        case play_game:
            if (cCommSystem_mCommSystem->isChannelConnected(mGameChannel)) {
                cGameComm_construct(mGameChannel, LobbyMan_mLobbyMan->mIsHost);
                SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
                int localAddr[4];
                cCommSystem_mCommSystem->netConnLocalAddr(localAddr);
                VoipMan->connect(localAddr[0]);
                VoipMan->turnVoiceOn();
            }
            break;
        }
    } while (mState != state);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", startOnlineRace__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/** Sets up a free ride for two and opens the channel to the other console. */
void cDebugLobbyScreen::startOnlineRace()
{
    cBENewRaceInterface* pNewRaceInt = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    pNewRaceInt->setGamePath(kGAMEPATH_SINGLEEVENT);
    pNewRaceInt->setGameMode(kGAMEMODE_FREERIDE);
    pNewRaceInt->setNumberAI(0);
    pNewRaceInt->setLocationID(kLOCATION_ARA1);
    pNewRaceInt->submit();
    cBENewPlayerInterface* pNewPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    for (int i = 2; i < 6; i++) {
        pNewPlayerInt->setRiderCtrlID(i, -1);
        pNewPlayerInt->setRiderCharID(i, 0);
    }
    pNewPlayerInt->setPlayerCtrlID(0, 0);
    pNewPlayerInt->setPlayerCtrlID(1, -1);
    pNewPlayerInt->submit();
    cBENetworkInterface* pNetworkInt = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    pNetworkInt->setIsNetworkGame(true);
    cBENetworkInterface_networkOpt.bIsHost = LobbyMan_mLobbyMan->mIsHost;
    pNetworkInt->submit();
    unsigned int addr;
    if (pNetworkInt->getIsHost())
        addr = LobbyMan_mLobbyMan->mOppoAddr;
    else
        addr = LobbyMan_mLobbyMan->mHostAddr;
    char addrText[256];
    sprintf(addrText, "%d.%d.%d.%d", addr >> 24, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF, addr & 0xFF);
    mGameChannel = cCommSystem_openDSockChannel(cCommSystem_mCommSystem, addrText, pNetworkInt->getPort(),
                                                pNetworkInt->getIsHost());
    mState = play_game;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", createAccount__17cDebugLobbyScreenPCcT1);
#ifdef SKIP_ASM
/** The menus' answers from here on. A new account gets the same made-up person. */
void cDebugLobbyScreen::createAccount(const char* userName, const char* password)
{
    mMenuSys.popAll();
    mUserName = userName;
    mPassword = password;
    mState = wait_create_account;
    LobbyMan* pLobbyMan = LobbyMan_mLobbyMan;
    pLobbyMan->mNewAccount.mName = userName;
    pLobbyMan->mNewAccount.mPassword = password;
    pLobbyMan->mNewAccount.mConfirmPassword = password;
    pLobbyMan->mNewAccount.mMail = str_pleaseat_get_lost;
    pLobbyMan->mNewAccount.mBornYear = 1950;
    pLobbyMan->mNewAccount.mGender = 1;
    pLobbyMan->mNewAccount.mBornMonth = 1;
    pLobbyMan->mNewAccount.mSpam[1] = 0;
    pLobbyMan->mNewAccount.mSpam[0] = 0;
    pLobbyMan->mNewAccount.mBornDay = 1;
    LobbyMan_mLobbyMan->createAccount(&pLobbyMan->mNewAccount);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", login__17cDebugLobbyScreenPCcT1);
#ifdef SKIP_ASM
void cDebugLobbyScreen::login(const char* userName, const char* password)
{
    mMenuSys.popAll();
    mUserName = userName;
    mPassword = password;
    mState = wait_login_account;
    LobbyMan_mLobbyMan->mUserName = mUserName.Str;
    LobbyMan_mLobbyMan->mPassword = mPassword.Str;
    LobbyMan_mLobbyMan->authenticate();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", createPersona__17cDebugLobbyScreenPCc);
#ifdef SKIP_ASM
void cDebugLobbyScreen::createPersona(const char* persona)
{
    mMenuSys.popAll();
    mState = wait_create_persona;
    LobbyMan_mLobbyMan->createPersona(persona);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", deletePersona__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
void cDebugLobbyScreen::deletePersona(int persona)
{
    mMenuSys.popAll();
    mState = wait_delete_persona;
    LobbyMan_mLobbyMan->deletePersona(persona);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", selectPersona__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
void cDebugLobbyScreen::selectPersona(int persona)
{
    mMenuSys.popAll();
    mState = wait_select_persona;
    LobbyMan_mLobbyMan->selectPersonaAt(persona);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", joinRoom__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
void cDebugLobbyScreen::joinRoom(int room)
{
    mMenuSys.popAll();
    mState = wait_room_select;
    LobbyMan_mLobbyMan->joinRoomAt(room, 0);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", selectOccupant__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/** Waits for the answer to a challenge, but sends none (the menu tells whom, to no use). */
void cDebugLobbyScreen::selectOccupant()
{
    mMenuSys.popAll();
    mState = wait_challenge_response;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", openChatMenu__17cDebugLobbyScreen);
#ifdef SKIP_ASM
void cDebugLobbyScreen::openChatMenu()
{
    mMenuSys.popAll();
    mState = compose_chat;
    mMenuSys.pushMenu(&mChatMenu);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", sendChatLine__17cDebugLobbyScreenPCc);
#ifdef SKIP_ASM
void cDebugLobbyScreen::sendChatLine(const char* message)
{
    mMenuSys.popAll();
    mMenuSys.pushMenu(&mOccupantsMenu);
    mState = present_room;
    LobbyMan_mLobbyMan->sendChatMessage(message);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", acceptChallenge__17cDebugLobbyScreen);
#ifdef SKIP_ASM
void cDebugLobbyScreen::acceptChallenge()
{
    mMenuSys.popAll();
    mState = wait_challenge_response;
    LobbyMan_mLobbyMan->lockChallenge(mChallenger.Str, 0);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", declineChallenge__17cDebugLobbyScreen);
#ifdef SKIP_ASM
void cDebugLobbyScreen::declineChallenge()
{
    mMenuSys.popAll();
    mMenuSys.pushMenu(&mOccupantsMenu);
    mState = present_room;
    LobbyMan_mLobbyMan->sendDecline(mChallenger.Str);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", abortChallenge__17cDebugLobbyScreen);
#ifdef SKIP_ASM
void cDebugLobbyScreen::abortChallenge()
{
    mMenuSys.popAll();
    mMenuSys.pushMenu(&mOccupantsMenu);
    mState = present_room;
    LobbyMan_mLobbyMan->cancelChallenge(1, 0);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", draw__17cDebugLobbyScreen);
#ifdef SKIP_ASM
static inline void drawRole(cFont* pFont, float y, int isHost)
{
    pFont->righttext(isHost ? "Host" : "Client", 530.0f, y);
}

// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/** Draws what it waits for or what went wrong, the game's details once there is one, the open menu and our address. */
void cDebugLobbyScreen::draw()
{
    cFont* pFont = SSXApp->getDebugFE()->getFont();
    switch (mState) {
    case initialize_network:
    case wait_network:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 200.0f, str_Connecting_to_network);
        break;
    case wait_lobby_connect:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 200.0f, str_Connecting_to_lobby);
        break;
    case wait_create_account:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 200.0f, str_Creating_account);
        break;
    case wait_login_account:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 200.0f, str_Authenticating_account);
        break;
    case wait_create_persona:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 200.0f, str_Creating_Persona);
        break;
    case wait_delete_persona:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 200.0f, str_Deleting_Persona);
        break;
    case wait_select_persona:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 200.0f, str_Selecting_Persona);
        break;
    case wait_room_select:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 200.0f, str_Selecting_Room);
        break;
    case wait_challenge_response:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Waiting_for_reponse);
        break;
    case challenge_declined:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Challenge_Declined);
        break;
    case connection_error:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Error_Connecting);
        pFont->setScale(0.8f, 0.8f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.9f));
        pFont->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    case disconnected_error:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Disconnected_from_server);
        pFont->setScale(0.8f, 0.8f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.9f));
        pFont->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    case create_account_error:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Error_Creating_Account);
        pFont->setScale(0.8f, 0.8f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.9f));
        pFont->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    case persona_error:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Persona_Error);
        pFont->setScale(0.8f, 0.8f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.9f));
        pFont->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    case login_account_error:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Error_Authenticating_Account);
        pFont->setScale(0.8f, 0.8f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.9f));
        pFont->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    case room_error:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Error_Entering_room);
        pFont->setScale(0.8f, 0.8f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.9f));
        pFont->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    case challenge_error:
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Error_Issueing_Challenge);
        pFont->setScale(0.8f, 0.8f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.9f));
        pFont->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    case play_game: {
        pFont->setScale(1.5f, 1.5f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.2f, 0.2f));
        pFont->centertext(320.0f, 100.0f, str_Play_Game);
        pFont->setScale(0.7f, 0.7f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.6f));
        float y = 200.0f;
        pFont->text(110.0f, y, "Game:");
        pFont->righttext(LobbyMan_mLobbyMan->mMatch.mGameName.Str, 530.0f, y);
        y += 20.0f;
        pFont->text(110.0f, y, "Opponent:");
        pFont->righttext(LobbyMan_mLobbyMan->mOpponent.Str, 530.0f, y);
        y += 20.0f;
        pFont->text(110.0f, y, "Host/Client:");
        drawRole(pFont, y, LobbyMan_mLobbyMan->mIsHost);
        y += 20.0f;
        pFont->text(110.0f, y, str_Host_Address);
        unsigned int hostAddr = LobbyMan_mLobbyMan->mHostAddr;
        pFont->righttextf(530.0f, y, "%d.%d.%d.%d", hostAddr >> 24, (hostAddr >> 16) & 0xFF, (hostAddr >> 8) & 0xFF,
                          hostAddr & 0xFF);
        y += 20.0f;
        pFont->text(110.0f, y, str_Client_Address);
        unsigned int clientAddr = LobbyMan_mLobbyMan->mOppoAddr;
        pFont->righttextf(530.0f, y, "%d.%d.%d.%d", clientAddr >> 24, (clientAddr >> 16) & 0xFF,
                          (clientAddr >> 8) & 0xFF, clientAddr & 0xFF);
        y += 20.0f;
        pFont->text(110.0f, y, "Seed:");
        pFont->righttextf(530.0f, y, "%d", LobbyMan_mLobbyMan->mSeed);
        break;
    }
    }
    pFont->setScale(0.9f, 0.9f);
    if (mMenuSys.getActiveMenu() != 0)
        mMenuSys.render();
    if (cCommSystem_mCommSystem->isNetConnConnected()) {
        unsigned int addr;
        cCommSystem_mCommSystem->netConnLocalAddr((int*)&addr);
        pFont->setScale(0.8f, 0.8f);
        pFont->setColor(tARGB(1.0f, 0.9f, 0.9f, 0.2f));
        pFont->centertextf(320.0f, 420.0f, "%d.%d.%d.%d", addr >> 24, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF,
                           addr & 0xFF);
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", update__10cHeartBeat);
#ifdef SKIP_ASM
/** Two steps a frame. The point swings on two sines, each at a speed that swings itself. */
void cHeartBeat::update()
{
    for (int i = 0; i < 2; i++) {
        t2Vector step(fSin(Phase.x), fSin(Phase.y));
        step += t2Vector(1.9f, 1.9f);
        step *= 0.032f;
        Phase += t2Vector(0.005f, 0.009f);
        Angle += step;
        Phase.x = minradian(Phase.x);
        Phase.y = minradian(Phase.y);
        Angle.x = minradian(Angle.x);
        Angle.y = minradian(Angle.y);
        HistoryIdx = (HistoryIdx + 1) % 64;
        t2Vector pos(fSin(Angle.x) * 20.0f + 550.0f, fSin(Angle.y) * 20.0f + 420.0f);
        History[HistoryIdx] = pos;
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", draw__10cHeartBeati);
#ifdef SKIP_ASM
/** Draws the trail, brighter the newer it is, and the point. */
void cHeartBeat::draw(int tid)
{
    GrMan->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_GREATER, 13);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    GrMan->SetDepthMask(1);
    t2Vector size(6.0f, 6.0f);
    GrMan->SetTexture(tid, 0);
    for (int i = 1; i < 64; i++) {
        t2Vector& pos = History[(HistoryIdx + i) % 64];
        float age = i * (1.0f / 64.0f);
        G2D->drawRect(pos - size * 0.5f, pos + size * 0.5f,
                      tARGB(age * age * 0.15f, 0.5f, age * 0.2f + 0.3f, age * (age * 0.5f)), 0.0f);
    }
    G2D->drawRect(History[HistoryIdx] - size, History[HistoryIdx] + size, tARGB(0.5f, 0.25f, 0.25f, 0.5f), 0.0f);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __8cDebugFE);
#ifdef SKIP_ASM
inline cHeartBeat::cHeartBeat() : Angle(0.0f, 0.0f), Phase(0.0f, 0.0f), HistoryIdx(0)
{
    MEM_fill(History, 0, sizeof(History));
}

cDebugFE::cDebugFE()
{
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", _$_8cDebugFE);
#ifdef SKIP_ASM
cDebugFE::~cDebugFE()
{
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", load__8cDebugFE);
#ifdef SKIP_ASM
/** Loads the font and the two textures and makes the two screens. AutoLobby starts in the lobby. */
void cDebugFE::load()
{
    GrMan->InitTextures(0);
    Font = new ("DebugFont", 0, 0) cFont("data/fonts/debugfnt.sfn", 0);
    Font->setBaseScale(t2Vector(1.6f, 1.6f));
    Font->clearScale();
    ParticleTID = -1;
    SHAPEFILE* pShapeFile = (SHAPEFILE*)FILE_loadz("data/textures/dot.ssh", 0x100);
    if (pShapeFile) {
        SHAPE* pShape = INLINESHAPE_pointer(pShapeFile, 0);
        if (pShape)
            ParticleTID = cGraphicsMan_TheGraphicsMan->AddTexture(pShape, "part", 0, 1, -1);
        cMemMan_free(pShapeFile);
    }
    pShapeFile = (SHAPEFILE*)FILE_load("data/fonts/menu.ssh", 0x100);
    BoxTID = GrMan->AddTexture(INLINESHAPE_pointer(pShapeFile, 0), "menu", 0, 1, -1);
    if (pShapeFile)
        cMemMan_free(pShapeFile);
    for (int i = 0; i < 2; i++)
        Screens[i] = 0;
    ActiveScreen = Screens[0] = new ("DebugMenu", 0, 0) cDebugMenuScreen;
    Screens[1] = new ("LobbyMenu", 0, 0) cDebugLobbyScreen;
    if (SSXApp->AutoLobby)
        ActiveScreen = Screens[1];
    else
        ActiveScreen = Screens[0];
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", gainFocus__8cDebugFE);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void cDebugFE::gainFocus()
{
    GrMan->UploadTextures();
    cDepthFog::Enable() = 0;
    GrMan->SetScreenClearColour(tRGB(0.0f, 0.0f, 0.0f));
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", loseFocus__8cDebugFE);
#ifdef SKIP_ASM
bool cDebugFE::loseFocus()
{
    return cFadeScreen::loseFocus() != 0;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", purge__8cDebugFE);
#ifdef SKIP_ASM
void cDebugFE::purge()
{
    for (int i = 0; i < 2; i++)
        delete Screens[i];
    SSXApp->endFE();
    if (BoxTID >= 0)
        GrMan->RemoveTexture(BoxTID);
    if (ParticleTID >= 0)
        GrMan->RemoveTexture(ParticleTID);
    delete Font;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", update__8cDebugFE);
#ifdef SKIP_ASM
void cDebugFE::update()
{
    cFadeScreen::update();
    if (!SSXApp->isLoading())
        ActiveScreen->update();
    HeartBeat.update();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", render__8cDebugFE);
#ifdef SKIP_ASM
bool cDebugFE::render()
{
    if (!GrMan->IsRenderReady())
        return false;
    if (!drawFade()) {
        GrMan->SetScreenClearColour(tRGB(tARGB(1.0f, 0.0f, 0.0f, 0.0f)));
        GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, -1.0f, 1.0f, 0, 0);
        GrMan->SetView1(t4mat_Identity);
        GrMan->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_GREATER, 13);
        GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
        GrMan->SetDepthMask(1);
        HeartBeat.draw(ParticleTID);
        GrMan->SetDrawLayer(GM_DRAWLAYER_OVERLAY0);
        ActiveScreen->draw();
    }
    GrMan->DrawFrame();
    return true;
}
#endif
