#include "common.h"
#include "bx/bigfile.h"
#include "worldpainter/worldpainterquery.h"
#include "bx/bxstring.h"
#include "ai/rider.h"
#include "camera/cameraalgorithms.h"
#include "camera/script/scriptcontroller.h"
#include "camera/trigger/cameratriggeractions.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "camera/script/scriptalgorithms.h"
#include "fe/debugfe.h"
#include "camera/trigger/triggeralgorithms.h"
#include "camera/camera.h"
#include "fe/backgroundman.h"
#include "camera/race/allspinchasealgo.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "be/be.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "world/world.h"
#include "vtable.h"
#include "pc_hook.h"
#include "util/menusys.h"
#include "bx/math3d.h"
#include "be/beinterface.h"
#include "sound/ssxaudio.h"
#include "be/beintnetwork.h"
#include "online/commsystem.h"
#include "be/beintplayer.h"
#include "input/input.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "online/voipman.h"
#include "bx/mathconst.h"
#include "ealib/threads.h"
#include "main/crowdman2d.h"
#include "online/dnasman.h"
#include "sound/audiointerface.h"
#include "main/loadscreens.h"
#include "eefpu.h"
#include "ealib/shape.h"
#include "online/onlineevent.h"
#include "render/font.h"
#include "fe/debuglobbymenus.h"
#include "fe/screenkeyboard.h"
#include "fe/heartbeat.h"
#include "fe/feinput.h"
#include "render/playerlights.h"
#include "bx/ps2main.h"
#include "online/gamecomm.h"
#include "ui/uivector.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("fe/debugfe", cTrackFileMan_testWCBAMStartLocation);
#ifdef SKIP_ASM
/**
 * Tells whether a location can be a World Championship backcountry (WC BAM) start location.
 *
 * True when cBENewRaceInterface::getLocationType (On Tour cBENewRaceInterface::getLocationType) on the new-race interface
 * (cBE_getInterface 0) returns 1 for @p id, or when @p id is 14, 15 or 16.
 *
 * @param id  the location (On Tour eBELocationID)
 * @return true for a WC BAM start location, otherwise false
 */
bool cTrackFileMan::testWCBAMStartLocation(int id)
{
    if (((cBENewRaceInterface*)cBE::getBE()->getInterface(0))->getLocationType(id) == kLOCATIONTYPE_HUB) {
        return true;
    }
    if (id >= 0xE && id <= 0x10) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", getNextWCBAMStartLocation__13cTrackFileMani);
#ifdef SKIP_ASM
/**
 * Finds the next location after @p i that is a WC BAM start location, wrapping around.
 *
 * Returns -1 when the manager has no such locations (NumWCBAMStartLocations); otherwise steps forward modulo
 * NumLocations until an entry's WC-BAM-start flag (bIsWCBAMStart) is set. Loops forever if the
 * count is nonzero but no flag is set.
 *
 * @param i  the current location index
 * @return the next WC BAM start location index, or -1
 */
int cTrackFileMan::getNextWCBAMStartLocation(int i)
{
    if (NumWCBAMStartLocations == 0) {
        return -1;
    }
    i = (i + 1) % NumLocations;
    while (LocationInfo[i].bIsWCBAMStart == 0) {
        i = (i + 1) % NumLocations;
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", getPrevWCBAMStartLocation__13cTrackFileMani);
#ifdef SKIP_ASM
/**
 * Finds the previous location before @p i that is a WC BAM start location, wrapping around.
 *
 * Returns -1 when the manager has no such locations (NumWCBAMStartLocations); otherwise steps backward modulo
 * NumLocations until an entry's WC-BAM-start flag (bIsWCBAMStart) is set.
 *
 * @param i  the current location index
 * @return the previous WC BAM start location index, or -1
 */
int cTrackFileMan::getPrevWCBAMStartLocation(int i)
{
    if (NumWCBAMStartLocations == 0) {
        return -1;
    }
    i = (i + NumLocations - 1) % NumLocations;
    while (LocationInfo[i].bIsWCBAMStart == 0) {
        i = (i + NumLocations - 1) % NumLocations;
    }
    return i;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", legalTrackMode__13cTrackFileMani11eBEGameMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// PORT: the unit also declares this with a pointer third argument; defined under an asm label with its real type
/**
 * Tells whether a location may be raced in a game mode (debug menu track picker).
 *
 * Out-of-range @p idx gives 0. Otherwise the entry's location id (locationID) must fall in the mode's peak range:
 * mode 0 ids 0..4, 1 ids 5..7, 2 ids 8..10, 3 ids 11..13, 5 and 6 ids 14..16; mode 4 accepts any location for
 * which cBENewRaceInterface::getLocationType (On Tour cBENewRaceInterface::getLocationType) returns 0. Other modes give 0.
 *
 * @param idx   the location index
 * @param kind  the game mode (On Tour eBEGameMode)
 * @return true when the location is legal for the mode, otherwise false
 */
bool cTrackFileMan::legalTrackMode(int idx, eBEGameMode kind)
{
    if (idx >= 0 && idx < NumLocations) {
        unsigned int locationId = LocationInfo[idx].locationID;
        switch (kind) {
        case kGAMEMODE_RACE:
            if (locationId < 5) return true;
            break;
        case kGAMEMODE_SLOPESTYLE:
            if (locationId >= 5 && locationId < 8) return true;
            break;
        case kGAMEMODE_BIGAIR:
            if (locationId >= 8 && locationId < 11) return true;
            break;
        case kGAMEMODE_HALFPIPE:
            if (locationId >= 11 && locationId < 14) return true;
            break;
        case kGAMEMODE_TIMECHALLENGE:
        case kGAMEMODE_PNTSCHALLENGE:
            if (locationId >= 14 && locationId < 17) return true;
            break;
        case kGAMEMODE_FREERIDE:
            if (!((cBENewRaceInterface*)cBE::getBE()->getInterface(0))->getLocationType(locationId)) return true;
            break;
        }
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/debugfe", cTrackFileMan_getNextLocation);
#ifdef SKIP_ASM
extern "C" bool legalTrackMode__13cTrackFileMani11eBEGameMode(int* self, int i, void* key);

/**
 * Finds the next location after @p start that is legal for a game mode, wrapping around.
 *
 * Tries each index once, starting at (@p start + 1) mod NumLocations, with cTrackFileMan::legalTrackMode.
 *
 * @param start  the current location index
 * @param key    the game mode (On Tour eBEGameMode)
 * @return the next legal location index, or -1 when none is legal
 */
// Circular search: first index after `start` for which cTrackFileMan::legalTrackMode matches.
int cTrackFileMan::getNextLocation(int start, void* key)
{
    int n;
    int i = (start + 1) % (this)->NumLocations;
    for (n = 0; n < (this)->NumLocations; n++) {
        if (legalTrackMode__13cTrackFileMani11eBEGameMode(((int*)this), i, key))
            return i;
        i = (i + 1) % (this)->NumLocations;
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/debugfe", cTrackFileMan_getPrevLocation);
#ifdef SKIP_ASM
/**
 * Finds the previous location before @p start that is legal for a game mode, wrapping around.
 *
 * Tries each index once, starting at (@p start + NumLocations - 1) mod NumLocations, with
 * cTrackFileMan::legalTrackMode.
 *
 * @param start  the current location index
 * @param key    the game mode (On Tour eBEGameMode)
 * @return the previous legal location index, or -1 when none is legal
 */
// Circular search backwards: first index before `start` for which cTrackFileMan::legalTrackMode matches.
int cTrackFileMan::getPrevLocation(int start, void* key)
{
    int n;
    int i = (start + (this)->NumLocations - 1) % (this)->NumLocations;
    for (n = 0; n < (this)->NumLocations; n++) {
        if (legalTrackMode__13cTrackFileMani11eBEGameMode(((int*)this), i, key))
            return i;
        i = (i + (this)->NumLocations - 1) % (this)->NumLocations;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", scanTrackIndex__13cTrackFileManPCc);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" void* FILE_loadsizez(const char* name, int* size, int align);




/**
 * Adds the track files named in a text index file to the location table, skipping duplicates and files not on disc.
 *
 * Loads @p file whole (FILE_loadsizez, 0x100 alignment) and splits it into names: whitespace separates them, a leading
 * quote and a trailing quote are skipped, a name runs over letters, digits and "_.-/", a "\" or ":" restarts it
 * (dropping any path), and everything from the first "." on is dropped. For each non-empty name, made into a cBXString
 * (cBXString_cBXString3), cTrackFileMan::checkLocation is asked with the name as both location file and big file; when it says yes the name
 * is copied into the next entry's File (+0x0) and BigFile (+0x40) fields (0x8C-byte entries from +0x4), the entry's
 * location id (+0x80) is set to 22 (one past the built-in locations) and its BAM flag (+0x84) to 0, and the count
 * (+0x0) grows. There is no check against the 256-entry limit. The buffer is freed with MEM_free.
 *
 * Nothing in the ELF calls it.
 *
 * @param file  path of the index file
 */
void cTrackFileMan::scanTrackIndex(const char* file)
{
    cTrackFileMan* self = this;
    int size;
    char* buf = (char*)FILE_loadsizez(file, &size, 0x100);
    if (buf == 0)
        return;
    char* cursor = buf;
    for (;;) {
        while (cursor < buf + size) {
            int ws = 0;
            char curChar = *cursor;
            if (curChar == ' ' || curChar == '\t' || curChar == '\n' || curChar == '\r')
                ws = 1;
            if (!ws)
                break;
            cursor++;
        }
        if (!(cursor < buf + size))
            break;
        if (*cursor == '"' || *cursor == '\'')
            cursor++;
        if (!(cursor < buf + size))
            break;
        char* start = cursor;
        char* stop = 0;
        for (;;) {
            while (cursor < buf + size) {
                int ok = 0;
                char curChar = *cursor;
                if ((curChar >= 'a' && curChar <= 'z') || (curChar >= 'A' && curChar <= 'Z') || (curChar >= '0' && curChar <= '9') ||
                    curChar == '_' || curChar == '.' || curChar == '-' || curChar == '/')
                    ok = 1;
                if (!ok)
                    break;
                if (stop == 0 && *cursor == '.')
                    stop = cursor;
                cursor++;
            }
            if ((cursor < buf + size && *cursor == '\\') || *cursor == ':') {
                start = cursor + 1;
                stop = 0;
                cursor = start;
                continue;
            }
            break;
        }
        if (stop == 0)
            stop = cursor;
        if (cursor < buf + size && (*cursor == '"' || *cursor == '\''))
            cursor++;
        if (stop == start)
            continue;
        cBXString str(start, stop - start);
        if (self->checkLocation(str.Str, str.Str)) {
            strcpy(((&self->LocationInfo[0]))[self->NumLocations].File, str.Str);
            strcpy(((&self->LocationInfo[0]))[self->NumLocations].BigFile, str.Str);
            ((&self->LocationInfo[0]))[self->NumLocations].locationID = 22;
            ((&self->LocationInfo[0]))[self->NumLocations].bIsBAM = 0;
            self->NumLocations++;
        }
    }
    MEM_free(buf);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", scanLocations__13cTrackFileMan);
#ifdef SKIP_ASM
// One name looked up in the bigfile by isValidMap (found flag written back).
struct sCamName {
    char* name;
    int ok;
};

extern "C" void* MEM_fill(void* dst, int v, int n);
extern char* str_BAM_b[];

/**
 * Builds the debug menu's location table from the race locations present on disc.
 *
 * Zeroes NumLocations (+0x0), the BAM and WC-BAM-start counts and the 256-entry table (0x8C bytes each), asks
 * cTrackFileMan::checkLocation1 (On Tour checkLocation) which of the 0x16 location files (cBENewRaceInterface::getLocationFile)
 * exist, and for each one found copies its file name, records its location id, marks it a BAM location and,
 * when cTrackFileMan_testWCBAMStartLocation says so, a WC BAM start. On Tour's second pass for separate "%sBAM" files is not here.
 */
void cTrackFileMan::scanLocations()
{
    sCamName names[0x18];
    int i;
    NumLocations = 0;
    NumBAMLocations = 0;
    NumWCBAMStartLocations = 0;
    MEM_fill(((&LocationInfo[0])), 0, 35840);
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    for (i = 0; i < 22; i++)
        names[i].name = (char*)iface->getLocationFile(i);
    if (checkLocation1(22, names, (char*)str_BAM_b)) {
        int j;
        for (j = 0; j < 22 && NumLocations < 0x100; j++) {
            if (names[j].ok) {
                int* ip = &((&LocationInfo[0]))[0].locationID;
                int* ap = &((&LocationInfo[0]))[0].bIsBAM;
                strcpy(((&LocationInfo[0]))[NumLocations].File, (char*)iface->getLocationFile(j));
                *(char**)&LocationInfo[NumLocations].BigFile[0] = str_BAM_b[0];
                ip[NumLocations * 35] = j;
                ap[NumLocations * 35] = 1;
                NumBAMLocations++;
                if (testWCBAMStartLocation(ip[NumLocations * 35])) {
                    (&LocationInfo[0].bIsWCBAMStart)[NumLocations * 35] = 1;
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
struct cBXString;

/**
 * Tells whether a track location file can be added to the location table: it is not listed yet and its big file has
 * that section.
 *
 * Returns 0 when an entry of LocationInfo already has File == @p name and BigFile == @p tag (strcasecmp). Otherwise
 * opens the big file "data/worlds/<tag>.big" (str_data_worlds + @p tag + str_big, cBigFile flags 0x100) and asks
 * isValidMap whether section @p name exists in "data/worlds/<tag>"; the big file and the strings are destroyed again
 * before returning.
 *
 * Called by cTrackFileMan::scanTrackIndex.
 *
 * @param name  the location (section) file name (On Tour sLocationFile)
 * @param tag  the big file name (On Tour sBigFile)
 * @return 1 when the section exists and is not in the table yet, else 0
 */
int cTrackFileMan::checkLocation(const char* name, const char* tag)
{
    int i;
    for (i = 0; i < NumLocations; i++) {
        if (strcasecmp(name, LocationInfo[i].File) == 0 && strcasecmp(tag, LocationInfo[i].BigFile) == 0) {
            return 0;
        }
    }
    cBXString base = "data/worlds/" + cBXString(tag);
    cBigFile bf((base + ".big").Str, 0x100);
    tWorldSectionScan nm;
    nm.sectionName = name;
    int anyFound = isValidMap(base.Str, 1, &nm);
    int result = anyFound == 0 ? 0 : nm.bFound;
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", checkLocation1__13cTrackFileManiPvPc);
#ifdef SKIP_ASM
struct cBXString;


/**
 * Checks which of several track sections exist in a big file, unless all of them are already in the location table.
 *
 * If every one of the @p n names is already listed with BigFile == @p tag (strcasecmp), returns 0 without touching the
 * disc. Otherwise opens "data/worlds/<tag>.big" (cBigFile flags 0x100) and lets isValidMap set each name's found
 * flag from the "data/worlds/<tag>" section table; when none is found it returns 0. Names that are found but already
 * listed get their flag cleared again. Called by cTrackFileMan::scanLocations with the 22 built-in location files and
 * the big file "BAM".
 *
 * Quirk: it still returns 1 when every found name was already listed (all flags cleared).
 *
 * @param n  how many names to check (On Tour iNumSectionScan)
 * @param namesp  the names, each with a found flag (On Tour tWorldSectionScan: sectionName, bFound)
 * @param tag  the big file name (On Tour sBigFile)
 * @return 1 when at least one name was found in the big file, else 0
 */
int cTrackFileMan::checkLocation1(int n, void* namesp, char* tag)
{
    cTrackFileMan* self = this;
    tWorldSectionScan* names = (tWorldSectionScan*)namesp;
    int fail = 0;
    int i;
    int j;
    for (i = 0; i < n; i++) {
        int found = 0;
        for (j = 0; j < self->NumLocations; j++) {
            if (strcasecmp(((char*)names[i].sectionName), self->LocationInfo[j].File) == 0 &&
                strcasecmp(tag, self->LocationInfo[j].BigFile) == 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            fail = 1;
            break;
        }
    }
    if (!fail) {
        return 0;
    }
    cBXString base = "data/worlds/" + cBXString(tag);
    cBigFile bf((base + ".big").Str, 0x100);
    int anyFound = isValidMap(base.Str, n, names);
    if (anyFound == 0) {
        return 0;
    }
    for (int k = 0; k < n; k++) {
        if (names[k].bFound) {
            for (int entryIndex = 0; entryIndex < self->NumLocations; entryIndex++) {
                if (strcasecmp(((char*)names[k].sectionName), self->LocationInfo[entryIndex].File) == 0 &&
                    strcasecmp(tag, self->LocationInfo[entryIndex].BigFile) == 0) {
                    names[k].bFound = 0;
                    break;
                }
            }
        }
    }
    return anyFound;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __14cBackgroundMan);
#ifdef SKIP_ASM
/**
 * Constructs an empty background-image manager.
 *
 * Zeroes the texture id array (+0x0) and image count (+0x4) and sets the active image (+0x8) to -1 (none).
 */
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
/**
 * Destroys a background-image manager: releases its textures and the id array.
 *
 * For each of the count (+0x4) texture ids (+0x0) that is not negative, calls GrMan's virtual slot 50 (On Tour
 * RemoveTexture) with it, then frees the array with cMemMan_free and the object itself when g++'s delete flag bit 0 is
 * set.
 */
cBackgroundMan::~cBackgroundMan()
{
    if (mpiImageTID != 0)
    {
        for (int i = 0; i < miNumImage; i++)
        {
            int id = mpiImageTID[i];
            if (id >= 0)
            {
                cPS2GraphicsMan* obj = GrMan;
                obj->RemoveTexture(id);
            }
        }
        if (mpiImageTID != 0)
            cMemMan_free(mpiImageTID);
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", setActiveImage__14cBackgroundMani);
#ifdef SKIP_ASM
/**
 * Selects which background image to show.
 *
 * Sets the active image (+0x8) to @p i when 0 <= @p i < the image count (+0x4), otherwise to -1 (none). Called from
 * fe/debugfe.cpp.
 *
 * @param i  the image index
 * @return 1, always
 */
int cBackgroundMan::setActiveImage(int i)
{
    if (i >= 0 && i < miNumImage) {
        miActiveImage = i;
    } else {
        miActiveImage = -1;
    }
    return 1;
}
#endif

extern "C" int* FILE_loadz(const char* name, int flags);

//100%
INCLUDE_ASM("fe/debugfe", loadImages__14cBackgroundMan);
#ifdef SKIP_ASM
extern "C" void* SHAPE_unpack(void* shape);


struct sBgFile_17ACC8 {
    int f0;
    int f4;
    int count;
    int fC;
    int f10;
    struct {
        int offset;
        int f4;
    } shapes[1];
};


/**
 * Loads the background images from data/textures/backs.ssh and registers each one with the graphics manager.
 *
 * Allocates the texture-ID table ("BackTID") with one entry per shape, unpacks each shape, registers it as a
 * "back" texture (graphics manager vtable slot 46) and frees the unpacked copy and the file afterwards.
 *
 * @return true when the file was loaded, false if it could not be read
 */
bool cBackgroundMan::loadImages()
{
    sBgFile_17ACC8* file = (sBgFile_17ACC8*)((void*)FILE_loadz("data/textures/backs.ssh", 0x100));
    if (file == 0) {
        return false;
    }
    int n = file->count;
    miNumImage = n;
    mpiImageTID = (int*)operator_new(n * 4, "BackTID", 0, 0);
    for (int i = 0; i < miNumImage; i++) {
        char* shape = (char*)file + file->shapes[i].offset;
        void* img = SHAPE_unpack(shape);
        mpiImageTID[i] = GrMan->AddTexture((const SHAPE*)img, "back", 0, 1, -1);
        if (img != shape && img != 0) {
            cMemMan_free(img);
        }
    }
    if (file != 0) {
        cMemMan_free(file);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", renderImage__14cBackgroundMan);
#ifdef SKIP_ASM
struct sRS_AE00 {
    int f0;                     // 0x00
    unsigned int pad4a : 2;     // 0x04
    unsigned int mode : 5;
    unsigned int pad4b : 5;
    unsigned int func : 8;
    unsigned int test : 2;
    unsigned int pad4c : 1;
    unsigned int blend : 2;
    unsigned int pad4d : 7;
    unsigned int pad8a : 5;     // 0x08
    unsigned int alpha : 5;
    unsigned int pad8b : 22;
    int fC;                     // 0x0C
    short tex;                  // 0x10
    short pad12;
};

// GrMan's current draw state (cGraphicsMan::m_pCurrentDrawState), by the bits this function sets.
static inline sRS_AE00* drawState_AE00() { return (sRS_AE00*)GrMan->m_pCurrentDrawState; }

static inline void setAlpha_AE00(sRS_AE00* rs, int v) { rs->alpha = v; }
static inline void setBlend_AE00(sRS_AE00* rs, int v) { rs->blend = v; }
static inline void setTest_AE00(sRS_AE00* rs, int v) { rs->test = v; }
static inline void setFunc_AE00(sRS_AE00* rs, int v) { rs->func = v; }
static inline void setMode_AE00(sRS_AE00* rs, int v) { rs->mode = v; }
static inline int imageOf_AE00(cBackgroundMan* m) { return m->mpiImageTID[m->miActiveImage]; }

static inline void setState_AE00()
{
    setAlpha_AE00(drawState_AE00(), 9);
    setBlend_AE00(drawState_AE00(), 1);
    setTest_AE00(drawState_AE00(), 3);
    setFunc_AE00(drawState_AE00(), 0xD);
    setMode_AE00(drawState_AE00(), 5);
}

/**
 * Draws the background manager's active image as a full-screen textured quad.
 *
 * Does nothing unless the active index (+0x8) is in [0, count) (count at +0x4). Pushes viewport and view (GrMan slots
 * 21 and 31) and a copy of the draw state, sets the blend bits, the viewport rectangle (slot 26: 0, 0, 640x480, depth
 * 0-1) and t4mat_Identity (slot 34). Draws four vertices from (0, 0) to (640, 480) with texture coordinates 0-1, colour
 * 0x80 in all channels and q = 1 through RenderTriStrip (slot 71), with the image's texture id (images[active], from
 * the array at +0x0) as the state's texture (+0x10). Then pops the draw state, view and viewport (slots 32, 22).
 * cDebugMenuScreen_draw calls it for its popup instead of the menu.
 */
void cBackgroundMan::renderImage()
{
    if (miActiveImage < 0 || miActiveImage >= miNumImage) {
        return;
    }
    GrMan->PushViewport();
    GrMan->PushView();
    cPS2GraphicsMan* graphicsMan = GrMan;
    graphicsMan->m_pCurrentDrawState[1] = graphicsMan->m_pCurrentDrawState[0];
    graphicsMan->m_pCurrentDrawState++;
    setState_AE00();
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity);
    setState_AE00();
    tBxVertex verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].a = 0x80;
        verts[i].r = 0x80;
        verts[i].g = 0x80;
        verts[i].b = 0x80;
        verts[i].one = 1.0f;
    }
    t4Vector cornerPos;
    cornerPos.x = 0.0f;
    cornerPos.y = 0.0f;
    cornerPos.z = 0.0f;
    cornerPos.w = 1.0f;
    verts[0].p = cornerPos;
    cornerPos.x = 640.0f;
    cornerPos.y = 0.0f;
    cornerPos.z = 0.0f;
    cornerPos.w = 1.0f;
    verts[1].p = cornerPos;
    cornerPos.x = 0.0f;
    cornerPos.y = 480.0f;
    cornerPos.z = 0.0f;
    cornerPos.w = 1.0f;
    verts[2].p = cornerPos;
    cornerPos.x = 640.0f;
    cornerPos.y = 480.0f;
    cornerPos.z = 0.0f;
    cornerPos.w = 1.0f;
    verts[3].p = cornerPos;
    verts[0].u = 0.0f;
    verts[0].v = 0.0f;
    verts[1].u = 1.0f;
    verts[1].v = 0.0f;
    verts[2].u = 0.0f;
    verts[2].v = 1.0f;
    verts[3].u = 1.0f;
    verts[3].v = 1.0f;
    setAlpha_AE00(drawState_AE00(), 0x18);
    *(short*)((char*)drawState_AE00() + 0x10) = imageOf_AE00((this));
    GrMan->RenderTriStrip(4, verts, 0);
    GrMan->m_pCurrentDrawState--;
    GrMan->PopView();
    GrMan->PopViewport();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __16cDebugMenuScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void scanLocations__13cTrackFileMan(void*);
extern "C" void cCommSystem_netConnQuery_ls(int a, const char* b) __asm__("cCommSystem_netConnQuery");
extern "C" int cTrackFileMan_getNextWCBAMStartLocation_ls(void* self, int i) __asm__("getNextWCBAMStartLocation__13cTrackFileMani");


// Load-screen entry table (see cTrackFileMan::getNextWCBAMStartLocation: `count` at 0, entries' `active` flag).
// cTrackFileMan's tLocationInfo (fe/debugfe.h) as this unit reads it; bIsBAM and the two counts carry the [O] names.
struct sLSEntry_B1B0 {
    char name[0x80];
    int kind;                    // 0x80 tLocationInfo::locationID
    int bIsBAM;                  // 0x84 tLocationInfo::bIsBAM
    int active;                  // 0x88 tLocationInfo::bIsWCBAMStart
};                               // 0x8C

struct sLSSub_B1B0 {
    int count;
    sLSEntry_B1B0 e[256];        // 0x4
    int NumBAMLocations;         // 0x8C04 cTrackFileMan::NumBAMLocations
    int NumWCBAMStartLocations;  // 0x8C08 cTrackFileMan::NumWCBAMStartLocations
};                               // 0x8C0C

static inline int lsSubLoaded_B1B0(sLSSub_B1B0* s)
{
    return s->NumWCBAMStartLocations;
}

static inline char* lsEntryName_B1B0(sLSSub_B1B0* s, int i)
{
    return s->e[i].name;
}


/**
 * Constructs the debug front-end menu screen and sets up a default single-player race for it.
 *
 * Loads the background images (BackgroundMan, built as a member), sets one human, game mode 4 and event 12, clears the
 * network flag (and, with EnableOnline set, brings up the comm system using "mc0:"), selects the first active track
 * entry as the race location (a kLOCATION_DEBUG entry also gives the back end its debug location file), puts the cursor
 * on the track row (kTrackItem), sets the network defaults (port 3658, latency 1/60 s, not host), picks default riders
 * for both players and starts the menu sound.
 *
 */
// Load-screen constructor: sets up the race/player interfaces, picks the active entry and the sound entry.
cDebugMenuScreen::cDebugMenuScreen()
{
    scanLocations__13cTrackFileMan(&(*(sLSSub_B1B0*)&TrackFileMan));
    BackgroundMan.loadImages();
    cBENewRaceInterface* iface0 = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    cBEInterface* iface7 = SSXApp->BE->getInterface(7);
    CurrentBoard = 0;
    *(int*)cBE::getBE() = CurrentBoard;
    CurrentBoard = 0;
    iface0->setNumberHumans(1);
    for (int i = 0; i < 3; i++) {
        LastGamePathGameMode[i] = 4;
    }
    iface0->setGamePath(0);
    iface0->setGameMode(4);
    iface0->setGameEvent(0xC);
    currentLocation = 0;
    cBENetworkInterface_networkOpt.bIsNetworkGame = 0;
    if (EnableOnline != 0) {
        cVoipMan::destroyInstance();
        BuddyMan::destroyInstance();
        LobbyMan::destroyInstance();
        cCommSystem::destroy();
        cCommSystem_construct();
        cCommSystem_netConnQuery_ls((int)cCommSystem_mCommSystem, "mc0:");
        LobbyMan::createInstance();
        BuddyMan::createInstance();
        cVoipMan::createInstance();
    }
    if (lsSubLoaded_B1B0(&(*(sLSSub_B1B0*)&TrackFileMan)) != 0) {
        if ((*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].active == 0) {
            currentLocation =
                cTrackFileMan_getNextWCBAMStartLocation_ls(&(*(sLSSub_B1B0*)&TrackFileMan), currentLocation);
        }
    } else {
        setGamePath(1);
    }
    int idx = currentLocation;
    int kind = (*(sLSSub_B1B0*)&TrackFileMan).e[idx].kind;
    cBENewRaceInterface::bIsBamLocation = 1;
    cBENewRaceInterface_newRace.iLocationIdx = kind;
    if ((*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].bIsBAM == 0) {
        cBENewRaceInterface::bIsBamLocation = 0;
    }
    if (kind == kLOCATION_DEBUG) {
        iface0->setDebugLocationFile(lsEntryName_B1B0(&(*(sLSSub_B1B0*)&TrackFileMan), currentLocation));
    }
    SelectedItem = cDebugMenuScreen::kTrackItem;
    cBENetworkInterface_networkOpt.fLatency = 1.0f / 60.0f;
    cBENetworkInterface_networkOpt.iPort = 3658;
    cBENetworkInterface_networkOpt.bIsHost = 0;
    iface7->submit();
    NetworkMode = 0;
    CurrentPlaylist = 0;
    CurrentBack = -1;
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    iface1->setPlayerCtrlID(0, 0);
    iface1->setPlayerCtrlID(1, 1);
    CurrentChar = 2;
    iface1->setPlayerCharID(0, 2);
    CurrentMap = iface1->getControllerMapping(0);
    cSSXAudio* snd = cAudioInterface::bxAudio();
    snd->SelectPlayList(cAudioInterface::bxAudio()->mPlayListName[CurrentPlaylist]);
    iface1->submit();
    iface0->submit();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", update__16cDebugMenuScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).









int cInput_getState(void* pad, int button) __asm__("cInput_getState__FPvi");
extern "C" void connectDebugDirectLink_2(cDebugMenuScreen* self) __asm__("connectDebugDirectLink");
extern "C" int getMaxAIRiders__16cDebugMenuScreenii(cDebugMenuScreen* self, int quick, int mode, int event);
extern "C" int getPrevWCBAMStartLocation__13cTrackFileMani(sLSSub_B1B0* s, int i);
extern "C" int cTrackFileMan_legalTrackMode_2(sLSSub_B1B0* s, int i, int mode) __asm__("legalTrackMode__13cTrackFileMani11eBEGameMode");
extern "C" int cTrackFileMan_getNextLocation(sLSSub_B1B0* s, int i, int mode);
extern "C" int cTrackFileMan_getPrevLocation(sLSSub_B1B0* s, int i, int mode);
extern "C" int cTrackFileMan_getNextWCBAMStartLocation_b4(sLSSub_B1B0* s, int i) __asm__("getNextWCBAMStartLocation__13cTrackFileMani");
extern "C" void cBENewPlayerInterface_setFirstTimeOnTrack(void* self, int a1, int a2, int a3);


// cSSXApp (main/ssxapp.h) as cDebugMenuScreen::update reads it.
struct sApp_B4E0 {
    char pad[0x60];
    int UseRealFE;               // 0x60 cSSXApp::UseRealFE
    char pad64[0x78 - 0x64];
    int* be;                     // 0x78
    char pad7C[0x4];
    cDebugFE* DebugFE;           // 0x80 cSSXApp::DebugFE
    char pad84[0xB0 - 0x84];
    void* input;                 // 0xB0
};
extern sApp_B4E0* SSXApp_b4 __asm__("SSXApp");



static inline bool commIdle_B4E0(cCommSystem* commSystem)
{
    return commSystem->mNetConnState == 1;
}

static inline bool commBusy_B4E0(cCommSystem* commSystem)
{
    return commSystem->mNetConnState == 3 || commSystem->mNetConnState == 4;
}

static inline bool netOn_B4E0(int mode)
{
    return mode != 0 && mode < 3;
}

static inline int numSongs_B4E0()
{
    return cAudioInterface::bxAudio()->mNumPlayLists;
}

static inline void playSong_B4E0(cDebugMenuScreen* self)
{
    cSSXAudio* snd = cAudioInterface::bxAudio();
    snd->SelectPlayList(cAudioInterface::bxAudio()->mPlayListName[self->CurrentPlaylist]);
}

static inline int bgCount_B4E0(cBackgroundMan* bg)
{
    return bg->miNumImage;
}

/**
 * Runs one frame of the debug start menu: moves between its 15 items, changes the selected one and starts the game.
 *
 * Input state 0x65 saves the choices (connectDebugDirectLink) and starts: kRealFEItem sets the app's word +0x60 and moves to a
 * cPreFELoadScreen module (cPreFELoadScreen::cPreFELoadScreen), any other item to a cPreGameLoadScreen. Up / down
 * (cInput_getValue(.., 0x3D) kMenuKeyUp / kMenuKeyDown, only while no background is previewed, CurrentBack ==
 * cBackgroundMan::kNoImage) step the item (tItems), skipping kNetworkItem without a comm system and kLobbyItem without
 * a network connection. Left / right (kMenuKeyLeft / kMenuKeyRight) change the item: 0 game path (3 values; path 0
 * needs the track list and a WCBAM start location), 1 game mode (7), 2 game event (14), 3 the player's
 * first-time-on-track flag, 4 location (cTrackFileMan next / previous), 5 character (10), 6 a player flag
 * (cBENewPlayerInterface::setControllerMapping), 7 a one-value option stored in the BE's first word (always 0), 8 the
 * AI rider count up to getMaxAIRiders, 9 the background preview, 10 GrMan slot 8 toggled from slot 9, 11 the song, 12
 * the network mode (tNetworkMode kNetwork_Disabled .. kNetwork_DNAS; sets bIsNetworkGame / bIsHost and starts or stops
 * the comm system), 13 (on kMenuKeySelect) makes the lobby screen (DebugFE->Screens[1]) the active screen. Mode, event,
 * location and AI count are re-validated after each change.
 */
void cDebugMenuScreen::update()
{
    // PC: a race descriptor starts the game as Start does (pc/net/race.cpp)
    if (cInput_getState(SSXApp_b4->input, 101) || PC_HOOK_HANDLED(race_fe, this)) {
        connectDebugDirectLink_2(this);
        if (SelectedItem == kRealFEItem) {
            SSXApp_b4->UseRealFE = 1;
            SSXApp->setNextModule(new ("cPreFELoadScreen", 0x100, 0) cPreFELoadScreen);
        } else {
            SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
        }
    }
    int dir = (int)((cInput*)SSXApp_b4->input)->getValue(61);
    if (dir == kMenuKeyUp && CurrentBack == cBackgroundMan::kNoImage) {
        SelectedItem = (SelectedItem + 15 - 1) % 15;
        if (SelectedItem == kLobbyItem) {
            if (cCommSystem_mCommSystem == 0) {
                SelectedItem = (SelectedItem + 15 - 2) % 15;
            } else if (cCommSystem_mNumNetConn <= 0) {
                SelectedItem = (SelectedItem + 15 - 1) % 15;
            }
        }
        return;
    }
    if (dir == kMenuKeyDown && CurrentBack == cBackgroundMan::kNoImage) {
        SelectedItem = (SelectedItem + 1) % 15;
        if (SelectedItem == kNetworkItem && cCommSystem_mCommSystem == 0) {
            SelectedItem = (SelectedItem + 15 + 2) % 15;
        }
        if (SelectedItem == kLobbyItem) {
            if (cCommSystem_mCommSystem == 0 || cCommSystem_mNumNetConn <= 0) {
                SelectedItem = (SelectedItem + 15 + 1) % 15;
            }
        }
        return;
    }
    switch (SelectedItem) {
    case kGamePathItem: {
        cBENewRaceInterface* race = (cBENewRaceInterface*)((cBE*)SSXApp_b4->be)->getInterface(0);
        cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
        int quick = beRaceDB->cGamePath;
        if (dir == kMenuKeyRight) {
            quick = (quick + 1) % 3;
            if (quick == 0) {
                if (lsSubLoaded_B1B0(&(*(sLSSub_B1B0*)&TrackFileMan)) != 0) {
                    if ((*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].active == 0) {
                        currentLocation = cTrackFileMan_getNextWCBAMStartLocation_b4(&(*(sLSSub_B1B0*)&TrackFileMan),
                                currentLocation);
                    }
                    int kind = (*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].kind;
                    cBENewRaceInterface::bIsBamLocation = 1;
                    beRaceDB->iLocationIdx = kind;
                } else {
                    quick = (quick + 1) % 3;
                }
            }
            setGamePath(quick);
        } else if (dir == kMenuKeyLeft) {
            quick = (quick + 2) % 3;
            if (quick == 0) {
                if (lsSubLoaded_B1B0(&(*(sLSSub_B1B0*)&TrackFileMan)) != 0) {
                    if ((*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].active == 0) {
                        currentLocation = cTrackFileMan_getNextWCBAMStartLocation_b4(&(*(sLSSub_B1B0*)&TrackFileMan),
                                currentLocation);
                    }
                    int kind = (*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].kind;
                    cBENewRaceInterface::bIsBamLocation = 1;
                    beRaceDB->iLocationIdx = kind;
                } else {
                    quick = (quick + 2) % 3;
                }
            }
            setGamePath(quick);
        }
        int changed = 0;
        int mode = cBENewRaceInterface_newRace.cGameMode;
        do {
            while (!race->setGameMode(mode)) {
                mode = (mode + 1) % 7;
            }
            if (!cTrackFileMan_legalTrackMode_2(&(*(sLSSub_B1B0*)&TrackFileMan), currentLocation, mode)) {
                changed = 1;
                currentLocation = cTrackFileMan_getNextLocation(&(*(sLSSub_B1B0*)&TrackFileMan), currentLocation, mode);
            }
        } while (currentLocation < 0);
        if (changed) {
            int kind = (*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].kind;
            cBENewRaceInterface::bIsBamLocation = 1;
            cBENewRaceInterface_newRace.iLocationIdx = kind;
            if ((*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].bIsBAM == 0) {
                cBENewRaceInterface::bIsBamLocation = 0;
            }
            if (kind == kLOCATION_DEBUG) {
                race->setDebugLocationFile(lsEntryName_B1B0(&(*(sLSSub_B1B0*)&TrackFileMan),
                        currentLocation));
            }
        }
        race->submit();
        int ev = cBENewRaceInterface_newRace.cGameEvent;
        if (!race->setGameEvent(ev)) {
            ev = (ev + 1) % 14;
            while (!race->setGameEvent(ev)) {
                ev = (ev + 1) % 14;
            }
            race->submit();
        }
        int numAI = cBENewRaceInterface_newRace.iNumberAI;
        int maxAI = getMaxAIRiders__16cDebugMenuScreenii(this, cBENewRaceInterface_newRace.cGamePath,
                cBENewRaceInterface_newRace.cGameMode, cBENewRaceInterface_newRace.cGameEvent);
        if (maxAI < numAI) {
            race->setNumberAI(maxAI);
            race->submit();
        }
        break;
    }
    case kGameModeItem: {
        cBENewRaceInterface* race = (cBENewRaceInterface*)((cBE*)SSXApp_b4->be)->getInterface(0);
        cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
        if (beRaceDB->cGamePath == 0) {
            race->setGameMode(4);
            race->setNumberAI(0);
            race->submit();
            break;
        }
        int mode = beRaceDB->cGameMode;
        if (dir != kMenuKeyLeft && dir != kMenuKeyRight) {
            return;
        }
        int changed = 0;
        do {
            do {
                if (dir == kMenuKeyRight) {
                    mode = (mode + 1) % 7;
                } else if (dir == kMenuKeyLeft) {
                    mode = (mode + 6) % 7;
                }
            } while (!race->setGameMode(mode));
            if (!cTrackFileMan_legalTrackMode_2(&(*(sLSSub_B1B0*)&TrackFileMan), currentLocation, mode)) {
                changed = 1;
                currentLocation = cTrackFileMan_getNextLocation(&(*(sLSSub_B1B0*)&TrackFileMan), currentLocation, mode);
            }
        } while (currentLocation < 0);
        if (changed) {
            int kind = (*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].kind;
            cBENewRaceInterface::bIsBamLocation = 1;
            cBENewRaceInterface_newRace.iLocationIdx = kind;
            if ((*(sLSSub_B1B0*)&TrackFileMan).e[currentLocation].bIsBAM == 0) {
                cBENewRaceInterface::bIsBamLocation = 0;
            }
            if (kind == kLOCATION_DEBUG) {
                race->setDebugLocationFile(lsEntryName_B1B0(&(*(sLSSub_B1B0*)&TrackFileMan),
                        currentLocation));
            }
        }
        race->submit();
        int ev = cBENewRaceInterface_newRace.cGameEvent;
        if (!race->setGameEvent(ev)) {
            ev = (ev + 1) % 14;
            while (!race->setGameEvent(ev)) {
                ev = (ev + 1) % 14;
            }
            race->submit();
        }
        int numAI = cBENewRaceInterface_newRace.iNumberAI;
        int maxAI = getMaxAIRiders__16cDebugMenuScreenii(this, cBENewRaceInterface_newRace.cGamePath,
                cBENewRaceInterface_newRace.cGameMode, cBENewRaceInterface_newRace.cGameEvent);
        if (maxAI < numAI) {
            race->setNumberAI(maxAI);
            race->submit();
        }
        break;
    }
    case kGameEventItem: {
        cBENewRaceInterface* race = (cBENewRaceInterface*)((cBE*)SSXApp_b4->be)->getInterface(0);
        cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
        int ev = beRaceDB->cGameEvent;
        if (beRaceDB->cGamePath == 0) {
            race->setGameMode(4);
            race->setNumberAI(0);
        } else if (dir == kMenuKeyLeft || dir == kMenuKeyRight) {
            do {
                if (dir == kMenuKeyRight) {
                    ev = (ev + 1) % 14;
                } else if (dir == kMenuKeyLeft) {
                    ev = (ev + 13) % 14;
                }
            } while (!race->setGameEvent(ev));
        }
        race->submit();
        int numAI = cBENewRaceInterface_newRace.iNumberAI;
        int maxAI = getMaxAIRiders__16cDebugMenuScreenii(this, cBENewRaceInterface_newRace.cGamePath,
                cBENewRaceInterface_newRace.cGameMode, cBENewRaceInterface_newRace.cGameEvent);
        if (maxAI < numAI) {
            race->setNumberAI(maxAI);
            race->submit();
        }
        break;
    }
    case kFirstTimeWCItem: {
        ((cBE*)SSXApp_b4->be)->getInterface(0);
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)((cBE*)SSXApp_b4->be)->getInterface(1);
        int firstTimeOnTrack = player->isFirstTimeWC(0);
        if (cBENewRaceInterface_newRace.cGamePath != 0) {
            break;
        }
        if (dir != kMenuKeyLeft && dir != kMenuKeyRight) {
            return;
        }
        if (dir == kMenuKeyRight) {
            firstTimeOnTrack = 1;
        } else if (dir == kMenuKeyLeft) {
            firstTimeOnTrack = 0;
        }
        player->setIsFirstTimeWC(0, firstTimeOnTrack);
        cBENewPlayerInterface_setFirstTimeOnTrack(player, firstTimeOnTrack, 0, 14);
        player->submit();
        break;
    }
    case kTrackItem: {
        cBENewRaceInterface* race = (cBENewRaceInterface*)((cBE*)SSXApp_b4->be)->getInterface(0);
        if (dir != kMenuKeyLeft && dir != kMenuKeyRight) {
            return;
        }
        cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
        if (beRaceDB->cGamePath == 0) {
            if (dir == kMenuKeyRight) {
                currentLocation = cTrackFileMan_getNextWCBAMStartLocation_b4(&(*(sLSSub_B1B0*)&TrackFileMan),
                        currentLocation);
            } else if (dir == kMenuKeyLeft) {
                currentLocation = getPrevWCBAMStartLocation__13cTrackFileMani(&(*(sLSSub_B1B0*)&TrackFileMan),
                        currentLocation);
            }
        } else {
            int mode = beRaceDB->cGameMode;
            do {
                if (dir == kMenuKeyRight) {
                    currentLocation = cTrackFileMan_getNextLocation(&(*(sLSSub_B1B0*)&TrackFileMan), currentLocation,
                            cBENewRaceInterface_newRace.cGameMode);
                } else {
                    currentLocation = cTrackFileMan_getPrevLocation(&(*(sLSSub_B1B0*)&TrackFileMan), currentLocation,
                            cBENewRaceInterface_newRace.cGameMode);
                }
                if (currentLocation < 0) {
                    do {
                        mode = (mode + 1) % 7;
                    } while (!race->setGameMode(mode));
                }
            } while (currentLocation < 0);
            race->submit();
        }
        sLSSub_B1B0* sub = &(*(sLSSub_B1B0*)&TrackFileMan);
        int kind = sub->e[currentLocation].kind;
        cBENewRaceInterface::bIsBamLocation = 1;
        cBENewRaceInterface_newRace.iLocationIdx = kind;
        if (sub->e[currentLocation].bIsBAM == 0) {
            cBENewRaceInterface::bIsBamLocation = 0;
        }
        if (kind == kLOCATION_DEBUG) {
            race->setDebugLocationFile(lsEntryName_B1B0(sub, currentLocation));
        }
        race->submit();
        break;
    }
    case kBoardItem:
        // Wraps over a range of one value: both arms fold to 0 (the binary keeps both compares and one store).
        if (dir == kMenuKeyRight) {
            CurrentBoard = (CurrentBoard + 1) % 1;
        } else if (dir == kMenuKeyLeft) {
            CurrentBoard = (CurrentBoard + 1 - 1) % 1;
        }
        *SSXApp_b4->be = CurrentBoard;
        break;
    case kCharItem: {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        if (dir == kMenuKeyRight) {
            CurrentChar = (CurrentChar + 1) % 10;
        } else if (dir == kMenuKeyLeft) {
            CurrentChar = (CurrentChar + 9) % 10;
        }
        player->setPlayerCharID(0, CurrentChar);
        player->submit();
        break;
    }
    case kCtrlMapItem: {
        if (dir == kMenuKeyLeft || dir == kMenuKeyRight) {
            CurrentMap = !CurrentMap;
        }
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        player->setControllerMapping(0, CurrentMap);
        player->submit();
        break;
    }
    case kNumAIRidersItem: {
        cBENewRaceInterface* race = (cBENewRaceInterface*)((cBE*)SSXApp_b4->be)->getInterface(0);
        int numAI = cBENewRaceInterface_newRace.iNumberAI;
        int maxAI = getMaxAIRiders__16cDebugMenuScreenii(this, cBENewRaceInterface_newRace.cGamePath,
                cBENewRaceInterface_newRace.cGameMode, cBENewRaceInterface_newRace.cGameEvent);
        if (maxAI < numAI) {
            numAI = maxAI;
        }
        for (;;) {
            if (dir == kMenuKeyRight) {
                numAI = (cBENewRaceInterface_newRace.iNumberAI + 1) % (maxAI + 1);
            } else if (dir == kMenuKeyLeft) {
                numAI = (cBENewRaceInterface_newRace.iNumberAI + maxAI) % (maxAI + 1);
            }
            if (race->setNumberAI(numAI)) {
                break;
            }
            if (dir != kMenuKeyLeft && dir != kMenuKeyRight) {
                break;
            }
        }
        race->submit();
        break;
    }
    case kBackgroundItem:
        if (dir == kMenuKeyRight) {
            CurrentBack = (CurrentBack + 2) % (bgCount_B4E0((cBackgroundMan*)((char*)&BackgroundMan)) + 1) - 1;
        } else if (dir == kMenuKeyLeft) {
            CurrentBack = (CurrentBack + bgCount_B4E0((cBackgroundMan*)((char*)&BackgroundMan)) + 1) % (bgCount_B4E0((cBackgroundMan*)((char*)&BackgroundMan)) + 1) - 1;
        }
        BackgroundMan.setActiveImage(CurrentBack);
        break;
    case kDTVItem: {
        if (dir != kMenuKeyLeft && dir != kMenuKeyRight) {
            return;
        }
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->SetDTV(!ps2GraphicsMan->GetDTV());
        break;
    }
    case kPlaylistItem:
        if (dir == kMenuKeyRight) {
            CurrentPlaylist = (CurrentPlaylist + 1) % numSongs_B4E0();
            playSong_B4E0(this);
        } else if (dir == kMenuKeyLeft) {
            CurrentPlaylist = (CurrentPlaylist + numSongs_B4E0() - 1) % numSongs_B4E0();
            playSong_B4E0(this);
        }
        break;
    case kNetworkItem: {
        if (dir == kMenuKeySelect) {
            if (NetworkMode == kNetwork_NetGui) {
                netConfig_launchGui();
            }
            if (NetworkMode == kNetwork_DNAS) {
                dnasDebug_runAuth();
            }
        }
        if (cCommSystem_mCommSystem == 0) {
            return;
        }
        if (dir == kMenuKeyRight) {
            NetworkMode++;
            if (cCommSystem_mNumNetConn <= 0 && (NetworkMode == kNetwork_Host || NetworkMode == kNetwork_Join)) {
                NetworkMode = kNetwork_NetGui;
            }
        } else if (dir == kMenuKeyLeft) {
            NetworkMode--;
            if (cCommSystem_mNumNetConn <= 0 && (NetworkMode == kNetwork_Host || NetworkMode == kNetwork_Join)) {
                NetworkMode = kNetwork_Disabled;
            }
        }
        if (NetworkMode > kNetwork_DNAS) {
            NetworkMode = kNetwork_Disabled;
        }
        if (NetworkMode < kNetwork_Disabled) {
            NetworkMode = kNetwork_DNAS;
        }
        cBEInterface* net = ((cBE*)SSXApp_b4->be)->getInterface(7);
        cBENetworkInterface_networkOpt.bIsNetworkGame = netOn_B4E0(NetworkMode);
        cBENetworkInterface_networkOpt.bIsHost = NetworkMode == kNetwork_Host;
        net->submit();
        if (NetworkMode != kNetwork_Disabled) {
            if (NetworkMode != kNetwork_NetGui) {
                if (commIdle_B4E0(cCommSystem_mCommSystem)) {
                    cCommSystem_mCommSystem->netConnConnect(0);
                    while (commBusy_B4E0(cCommSystem_mCommSystem)) {
                        cCommSystem_mCommSystem->update();
                        SYNCTASK_run(0);
                        THREAD_yieldticks(1);
                    }
                }
            }
        } else {
            if (!commIdle_B4E0(cCommSystem_mCommSystem)) {
                cCommSystem_mCommSystem->netConnDisconnect();
            }
        }
        break;
    }
    case kLobbyItem:
        if (cCommSystem_mCommSystem == 0) {
            return;
        }
        if (cCommSystem_mNumNetConn <= 0) {
            return;
        }
        if (dir == kMenuKeySelect) {
            SSXApp_b4->DebugFE->ActiveScreen = SSXApp_b4->DebugFE->Screens[1];
        }
        break;
    case kRealFEItem:
        break;
    }
    if (dir == kMenuKeyLeft || dir == kMenuKeyRight) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        CurrentBoard = *SSXApp_b4->be;
        CurrentChar = player->getPlayerCharID(0);
    }
}
#endif

extern "C" void* MEM_fill(void* dst, int v, int n);

//100%
INCLUDE_ASM("fe/debugfe", cDebugMenuScreen_draw);
#ifdef SKIP_ASM
// FAKEMATCH: the first row reads self->cursor through an integer temp, `__SIZE_TYPE__ hi = (__SIZE_TYPE__)self +
// 0x8000;
// ... *(int*)(hi + 0xc1c)` (same address, same single load; the unflagged non-pointer base makes sched1's alias check
// keep the
// load after the 12 colour stores); plain form 97.65%. Byte-identical and behaves like the plain form; landed marked
// under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern int cBENewRaceInterface_bIsBamLocation;
extern char str_pct_d_b[];
extern char str_pct_s_pct_s_b[];
extern char str_Track[];
extern char str_Board[];
extern char* cDebugMenuScreen_boardNameTable[2];
extern char str_HDTV[];
extern char str_pct_s[];
extern char str_Lobby[];
extern char str_Game_Path[];
extern char str_Game_Mode[];
extern char str_Game_Event[];
extern char str_1st_Time_WC_Flag[];
extern char str_pct_s_pct_s_pct_s[];
extern char str_Character[];
extern char str_Control_Map[];
extern char str_Number_of_AI_riders[];
extern char str_Screen_Calibration[];
extern char str_On_480p[];
extern char str_Off_NTSC[];
extern char str_Playlist[];
extern char str_pct_d_pct_d_pct_d_pct_d[];
// The local mode-name table's initializer (five string pointers).
struct sModeNamesDbg { char* name[5]; };
extern sModeNamesDbg D_0045CFB8;
extern char str_Network_pct_s[];
extern char str_Real_Front_End[];
extern char str_press_start_to_play[];
extern char str_Anims_pct_d[];
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" char* getLocation__C19cBENewRaceInterface(void* iface);
extern "C" char* getEventName__C19cBENewRaceInterface(void* iface);
extern "C" char* getPathName__C19cBENewRaceInterface(void* iface);
extern "C" char* getModeName__C19cBENewRaceInterface(void* iface);
extern "C" int isFirstTimeWC__C21cBENewPlayerInterfacei(void* iface, int i);
extern "C" int getControllerMapping__C21cBENewPlayerInterfacei(void* iface, int i);
extern "C" char* getName__21cBECharacterInterfacei(void* iface, int i);
extern "C" void renderImage__14cBackgroundMan(void* self);
extern "C" void textf__5cFontffPCce(void* self, float x, float y, const char* fmt, ...);
extern "C" void textf1__5cFontffffPCce(void* self, float x, float y, float sx, float sy, const char* str, int n);
extern "C" void centertextf__5cFontffPCce(void* self, float x, float y, const char* fmt, ...);
extern "C" void righttextf__5cFontffPCce(void* self, float x, float y, const char* fmt, ...);
extern "C" void cCommSystem_netConnLocalAddr(void* comm, int* info);
extern "C" void text__5cFontffPCc(void* self, float x, float y, const char* str);
extern "C" void centertext__5cFontffPCc(void* self, float x, float y, const char* str);
extern "C" void cFont_righttext(void* self, const char* str, float x, float y);
extern "C" int sprintf(char* buf, const char* fmt, ...);

struct t2Vector_Dbg { float x, y; };
// cFont (On Tour layout).
struct cFont_Dbg {
    char pad0[0x14];
    int MaxCharHeight;          // 0x14
    char pad18[0x30 - 0x18];
    float BaseScaleX, BaseScaleY;   // 0x30
    float ScaleX, ScaleY;           // 0x38
    tARGB Color;                // 0x40
    void clearScale() { ScaleX = BaseScaleX; ScaleY = BaseScaleY; }
    float getMaxCharHeight() const { return (float)MaxCharHeight * BaseScaleY; }
    void setScale(float sx, float sy) { ScaleX = BaseScaleX * sx; ScaleY = BaseScaleY * sy; }
    void setColor(const tARGB& clr) { Color = clr; }
};


struct sDebugMenuScreen {
    char pad0[0x8C10];
    cBackgroundMan popup;            // 0x8C10
    int cursor;                 // 0x8C1C
    int pad8C20;
    int optFlag;                // 0x8C24
    int pad8C28[2];
    int optVal;                 // 0x8C30
    int optTrack;               // 0x8C34
    int pad8C38[3];
    int optMode;                // 0x8C44
};

/**
 * Draws the debug front end's race setup screen, or its open popup instead.
 *
 * Lists game path, mode and event, the first-time flag, track, character, control map, board, AI rider count,
 * screen calibration, HDTV, playlist and network (with the IP address), then the "Lobby" and "Real Front End"
 * entries, highlighting the cursor row. Also prints "press <start> to play" and an anims count.
 */
extern "C" void cDebugMenuScreen_draw(cDebugMenuScreen* self)
{
    cBackgroundMan* popup = &self->BackgroundMan;
    if (popup->miActiveImage >= 0) {
        renderImage__14cBackgroundMan(popup);
        return;
    }
    cFont_Dbg* font = (cFont_Dbg*)SSXApp->DebugFE->Font;
    void* newRace = cBE_getInterface_Fv(cBE_getBE(), 0);
    void* character = cBE_getInterface_Fv(cBE_getBE(), 2);
    void* intPlayer = cBE_getInterface_Fv(SSXApp->BE, 1);
    const float left = 60.0f;
    const float right = 580.0f;
    const float lineheight = font->getMaxCharHeight();
    font->setScale(1.0f, 1.0f);
    tARGB selectColor(1.0f, 0.7843137979507446f, 0.0f, 0.0f);
    tARGB normalColor(1.0f, 0.7843137979507446f, 0.7843137979507446f, 0.7843137979507446f);
    tARGB disabledColor(1.0f, 0.3921568989753723f, 0.3921568989753723f, 0.3921568989753723f);
    float y = 20.0f;
    char buf[0x80];

    __SIZE_TYPE__ hi = (__SIZE_TYPE__)self + 0x8000;
    font->setColor(*(int*)(hi + 0xc1c) == 0 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Game_Path);
    cFont_righttext(font, getPathName__C19cBENewRaceInterface(newRace), 580.0f, y);
    y += lineheight;
    font->setColor(self->SelectedItem == 1 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Game_Mode);
    cFont_righttext(font, getModeName__C19cBENewRaceInterface(newRace), 580.0f, y);
    y += lineheight;
    font->setColor(self->SelectedItem == 2 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Game_Event);
    cFont_righttext(font, getEventName__C19cBENewRaceInterface(newRace), 580.0f, y);
    y += lineheight;
    font->setColor(self->SelectedItem == 3 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_1st_Time_WC_Flag);
    righttextf__5cFontffPCce(font, 580.0f, y, str_pct_d_b, isFirstTimeWC__C21cBENewPlayerInterfacei(intPlayer, 0));
    y += lineheight;
    if (cBENewRaceInterface_bIsBamLocation != 0)
        sprintf(buf, str_pct_s_pct_s_pct_s, getLocation__C19cBENewRaceInterface(newRace) + 4, getLocation__C19cBENewRaceInterface(newRace) + 0x44, getLocation__C19cBENewRaceInterface(newRace) + 0x34);
    else
        sprintf(buf, str_pct_s_pct_s_b, getLocation__C19cBENewRaceInterface(newRace) + 0x34, getLocation__C19cBENewRaceInterface(newRace) + 0x34);
    font->setColor(self->SelectedItem == 4 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Track);
    cFont_righttext(font, buf, 580.0f, y);
    y += lineheight;
    font->setColor(self->SelectedItem == 5 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Character);
    cFont_righttext(font, getName__21cBECharacterInterfacei(character, 0), 580.0f, y);
    y += lineheight;
    font->setColor(self->SelectedItem == 6 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Control_Map);
    righttextf__5cFontffPCce(font, 580.0f, y, str_pct_d_b, getControllerMapping__C21cBENewPlayerInterfacei(intPlayer, 0));
    y += lineheight;
    font->setColor(self->SelectedItem == 7 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Board);
    cFont_righttext(font, cDebugMenuScreen_boardNameTable[self->CurrentBoard], 580.0f, y);
    y += lineheight;
    font->setColor(self->SelectedItem == 8 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Number_of_AI_riders);
    righttextf__5cFontffPCce(font, 580.0f, y, str_pct_d_b, cBENewRaceInterface_newRace.iNumberAI);
    y += lineheight;
    font->setColor(self->SelectedItem == 9 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Screen_Calibration);
    righttextf__5cFontffPCce(font, 580.0f, y, str_pct_d_b, self->CurrentBack);
    y += lineheight;
    font->setColor(self->SelectedItem == 10 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_HDTV);
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        righttextf__5cFontffPCce(font, 580.0f, y, str_pct_s, ps2GraphicsMan->GetDTV() ? str_On_480p : str_Off_NTSC);
    }
    y += lineheight;
    font->setColor(self->SelectedItem == 11 ? selectColor : normalColor);
    text__5cFontffPCc(font, 60.0f, y, str_Playlist);
    righttextf__5cFontffPCce(font, 580.0f, y, str_pct_s,
        ((char*)cAudioInterface::bxAudio()) + (self->CurrentPlaylist * 20 + 24740));
    y += lineheight;
    unsigned int ip = 0;
    if (cCommSystem_mCommSystem != 0)
        cCommSystem_netConnLocalAddr(cCommSystem_mCommSystem, (int*)&ip);
    char ipbuf[0x20];
    sprintf(ipbuf, str_pct_d_pct_d_pct_d_pct_d, ip >> 24, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
    sModeNamesDbg modes = D_0045CFB8;
    if (cCommSystem_mCommSystem != 0)
        font->setColor(self->SelectedItem == 12 ? selectColor : normalColor);
    else
        font->setColor(self->SelectedItem == 12 ? selectColor : disabledColor);
    textf__5cFontffPCce(font, 60.0f, y, str_Network_pct_s, ipbuf);
    righttextf__5cFontffPCce(font, 580.0f, y, str_pct_s, modes.name[self->NetworkMode]);
    y += lineheight;
    y += 5.0f;
    font->setColor(self->SelectedItem == 13 ? selectColor : disabledColor);
    centertextf__5cFontffPCce(font, 320.0f, y, str_Lobby);
    font->setColor(self->SelectedItem == 14 ? selectColor : normalColor);
    centertextf__5cFontffPCce(font, 320.0f, y + lineheight, str_Real_Front_End);
    if ((int)SSXApp->LoadingModule == 0) {
        tARGB promptColour;
        promptColour.A = 1.0f;
        promptColour.R = 0.9f;
        promptColour.G = 0.9f;
        promptColour.B = 0.0f;
        font->setColor(promptColour);
        centertext__5cFontffPCc(font, 320.0f, 420.0f, str_press_start_to_play);
    }
    tARGB animCountColour;
    animCountColour.A = 1.0f;
    animCountColour.R = 0.5f;
    animCountColour.G = 0.5f;
    animCountColour.B = 0.5f;
    font->setColor(animCountColour);
    textf1__5cFontffffPCce(font, 60.0f, 420.0f, 0.5f, 0.5f, str_Anims_pct_d, 7);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", setGamePath__16cDebugMenuScreeni);
#ifdef SKIP_ASM
/**
 * Debug menu: switches the new race to another game path, keeping a remembered game mode per path.
 *
 * Saves cBENewRaceInterface_newRace's current mode in the screen's mode table at the current path's index, sets
 * the new path with cBENewRaceInterface_setGamePath, selects the mode remembered for it with
 * cBENewRaceInterface_setGameMode and calls the interface's submit.
 *
 * @param idx  the game path to switch to (On Tour eBEGamePath)
 */
void cDebugMenuScreen::setGamePath(int idx)
{
    cBENewRaceInterface* iface = (cBENewRaceInterface*)SSXApp->BE->getInterface(0);
    LastGamePathGameMode[cBENewRaceInterface_newRace.cGamePath] = cBENewRaceInterface_newRace.cGameMode;
    iface->setGamePath(idx);
    iface->setGameMode(LastGamePathGameMode[idx]);
    iface->submit();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", connectDebugDirectLink);
#ifdef SKIP_ASM
extern "C" int cCommSystem_openDSockChannel(void* comm, const char* addr, int port, int host);

struct sNetCfg_D0A8 {
    int active;             // 0x0
    int f4;
    int host;               // 0x8
    unsigned short port;    // 0xC
};
extern sNetCfg_D0A8 cBENetworkInterface_networkOpt_D0A8 __asm__("cBENetworkInterface_networkOpt");

/**
 * Opens the debug direct link to a fixed partner console when a network game is set, then starts the game comm on it.
 *
 * Fetches the network interface (cBE_getInterface__Fv kind 7; the result is unused) and returns at once unless
 * cBENetworkInterface_networkOpt.bIsNetworkGame is set. Reads this console's address with cCommSystem_netConnLocalAddr: a console at
 * 10.10.53.25 (0x0A0A3519) dials "10.10.53.35" (str_10_10_53_35), any other dials "10.10.53.25" (str_10_10_53_25). Opens a
 * DirtySock channel with cCommSystem_openDSockChannel on networkOpt.iPort, as host or client by bIsHost, and spins
 * until the channel reports connected (cCommSystem::isChannelConnected), running the comm update cCommSystem::update, SYNCTASK_run(0) and
 * THREAD_yieldticks(1) on each pass. Then creates the game comm (cGameComm_construct with the channel and bIsHost) and
 * connects and enables voice chat on VoipMan (cVoipMan::connect, cVoipMan::turnVoiceOn). cDebugMenuScreen::update calls it when
 * the debug start menu starts a game.
 *
 * Likely bug: voice chat is given this console's own address (from cCommSystem_netConnLocalAddr), not the partner's; cGameConnMan::connect
 * passes the opponent's. The wait loop has no timeout.
 */
extern "C" void connectDebugDirectLink(void)
{
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt_D0A8.active == 0) {
        return;
    }
    char addr[32];
    int info[4];
    cCommSystem_mCommSystem->netConnLocalAddr(info);
    if (info[0] == 0x0A0A3519) {
        __builtin_memcpy(addr, "10.10.53.35", 12);
    } else {
        __builtin_memcpy(addr, "10.10.53.25", 12);
    }
    int ch;
    if (cBENetworkInterface_networkOpt_D0A8.host) {
        ch = cCommSystem_openDSockChannel(cCommSystem_mCommSystem, addr, cBENetworkInterface_networkOpt_D0A8.port, 1);
    } else {
        ch = cCommSystem_openDSockChannel(cCommSystem_mCommSystem, addr, cBENetworkInterface_networkOpt_D0A8.port, 0);
    }
    while (cCommSystem_mCommSystem->isChannelConnected(ch) == 0) {
        cCommSystem_mCommSystem->update();
        SYNCTASK_run(0);
        THREAD_yieldticks(1);
    }
    cGameComm_construct(ch, cBENetworkInterface_networkOpt_D0A8.host);
    ((cVoipMan*)VoipMan)->connect(info[0]);
    ((cVoipMan*)VoipMan)->turnVoiceOn();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", getMaxAIRiders__16cDebugMenuScreenii);
#ifdef SKIP_ASM
/**
 * Debug menu: the most AI riders a race may have for a game path and mode.
 *
 * Five by default (a six-rider race), four for kGAMEPATH_MULTIPLAYER; kGAMEMODE_RACE, kGAMEMODE_FREERIDE,
 * kGAMEMODE_TIMECHALLENGE and kGAMEMODE_PNTSCHALLENGE allow none and kGAMEMODE_SLOPESTYLE, kGAMEMODE_BIGAIR and
 * kGAMEMODE_HALFPIPE allow one.
 *
 * @param path  the game path (On Tour eBEGamePath)
 * @param mode  the game mode (On Tour eBEGameMode)
 * @return the maximum number of AI riders
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int cDebugMenuScreen::getMaxAIRiders(int path, int mode)
{
    int maxAIRiders = (path == kGAMEPATH_MULTIPLAYER) ? 4 : 5;
    switch (mode) {
    case kGAMEMODE_RACE: case kGAMEMODE_FREERIDE: case kGAMEMODE_TIMECHALLENGE: case kGAMEMODE_PNTSCHALLENGE:
        maxAIRiders = 0;
        break;
    case kGAMEMODE_SLOPESTYLE: case kGAMEMODE_BIGAIR: case kGAMEMODE_HALFPIPE:
        maxAIRiders = 1;
        break;
    }
    return maxAIRiders;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __12ContinueMenu);
#ifdef SKIP_ASM
extern char str_Continue[];

/**
 * Constructs the debug lobby's "Continue" menu: a cMenu with a single "Continue" command item, added as its only row.
 *
 * Its destructor is ContinueMenu__ContinueMenu. The debug lobby screen keeps it at +0x604 and pushes it under every
 * error and "declined" message.
 */
ContinueMenu::ContinueMenu() : mContinueItem(str_Continue)
{
    addItem(&mContinueItem, -1);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", dispatchLobbyEvent);
#ifdef SKIP_ASM
extern "C" void handleLobbyEvent__17cDebugLobbyScreenPQ26online5Event(cDebugLobbyScreen* self, online_Event* ev);

/**
 * Passes one lobby event to the debug lobby screen, when one exists, and then to the real front end.
 *
 * The lobby manager's update (LobbyMan::update) calls it for every event it pops from mEventList, with itself as @p
 * self (unused here). When the debug lobby screen pointer cDebugLobbyScreen::instance is set
 * (cDebugLobbyScreen::cDebugLobbyScreen sets it, cDebugLobbyScreen__cDebugLobbyScreen clears it)
 * the event goes to cDebugLobbyScreen::handleLobbyEvent; lobbyman_postEventToTopScreen then hands it to the real front end's top UI state.
 *
 * @param ev  the event (its type at +0x0)
 */
extern "C" void dispatchLobbyEvent(LobbyMan* self, void* ev)
{
    if (cDebugLobbyScreen::instance != 0)
        ((cDebugLobbyScreen*)cDebugLobbyScreen::instance)->handleLobbyEvent((online_Event*)ev);
    lobbyman_postEventToTopScreen((online::Event*)ev);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __17cDebugLobbyScreen);
#ifdef SKIP_ASM
/**
 * Constructs the debug front end's lobby screen (cDebugLobbyScreen in the July 2003 preview) with its eight menus.
 *
 * Zeroes the state mState, builds the menu system mMenuSys and the menus, each handed this screen as its callback
 * functor (one word, built on the stack and passed by reference): the account menu "Login Method" at +0x70 (Create
 * Account and Login), the "Continue" menu at +0x604, "Select Persona" at +0x74C (with Create Persona and Delete
 * Persona), "Select Room" at +0xD2C, "Room Occupants" at +0x1044 (occupants and Chat), the chat menu at +0x1534, the
 * "You've been Challenged!" menu at +0x18C0 (Accept and Decline) and the "Abort" menu at +0x1AAC. The three
 * cBXStrings at +0x1C04 (typed user name), +0x1C08 (typed password) and +0x1C0C (challenger's name) start empty. The
 * menu system's font, input and box texture are taken from the debug front end's font, SSXApp->Inputs[0] and its box
 * texture. Finally the screen registers itself in cDebugLobbyScreen::instance, which dispatchLobbyEvent uses to deliver
 * lobby events. cDebugFE::load allocates it (7192 bytes, "LobbyMenu") as its second screen.
 */
cDebugLobbyScreen::cDebugLobbyScreen()
    : mState(0), mLoginMenu(this, this), mPersonaMenu(this, this, this), mRoomMenu(this), mOccupantsMenu(this, this),
      mChatMenu(this), mChallengedMenu(this, this), mAbortMenu(this)
{
    cSSXApp* app = SSXApp;
    mMenuSys.Font = (cFont*)((int)app->DebugFE->Font);
    mMenuSys.Input = (cInput*)((int)app->Inputs[0]);
    mMenuSys.BoxTexture = app->DebugFE->BoxTID;
    cDebugLobbyScreen::instance = this;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", cDebugLobbyScreen__cDebugLobbyScreen);
#ifdef SKIP_ASM
extern "C" void cMenuItem__cMenuItem(void* self, int flags) __asm__("_$_9cMenuItem");
extern "C" void cMenu__cMenu(void* self, int flags) __asm__("_$_5cMenu");
extern "C" void _$_8cMenuSys(void* self, int flags);

struct sVE_17D3B0 {
    short delta;
    short index;
    void (*fn)(void*, int);
};

#define DTOR_ARR_17D3B0(base, n)                                  \
    if ((base) != 0) {                                            \
        char* p = (base) + (n) * 0x24;                            \
        while ((base) != p) {                                     \
            p -= 0x24;                                            \
            sVE_17D3B0* vt = *(sVE_17D3B0**)(p + 0x10);           \
            vt[1].fn(p + vt[1].delta, 0);                         \
        }                                                         \
    }

static inline void dtorA_17D3B0(char* sub)
{
    cMenuItem__cMenuItem(sub + 0x134, 2);
    cMenu__cMenu(sub, 2);
}

static inline void dtorB_17D3B0(char* sub)
{
    cMenuItem__cMenuItem(sub + 0x1C8, 2);
    cMenuItem__cMenuItem(sub + 0x1A4, 2);
    cMenuItem__cMenuItem(sub + 0x18C, 2);
    cMenuItem__cMenuItem(sub + 0x170, 2);
    cMenuItem__cMenuItem(sub + 0x154, 2);
    cMenuItem__cMenuItem(sub + 0x138, 2);
    cMenu__cMenu(sub, 2);
}

static inline void dtorC_17D3B0(char* sub)
{
    DTOR_ARR_17D3B0(sub + 0x194, 14)
    cMenuItem__cMenuItem(sub + 0x168, 2);
    cMenuItem__cMenuItem(sub + 0x150, 2);
    cMenuItem__cMenuItem(sub + 0x134, 2);
    cMenu__cMenu(sub, 2);
}

static inline void dtorD_17D3B0(char* sub)
{
    cMenuItem__cMenuItem(sub + 0x4CC, 2);
    DTOR_ARR_17D3B0(sub + 0x16C, 24)
    cMenuItem__cMenuItem(sub + 0x154, 2);
    cMenuItem__cMenuItem(sub + 0x138, 2);
    cMenu__cMenu(sub, 2);
}

static inline void dtorE_17D3B0(char* sub)
{
    DTOR_ARR_17D3B0(sub + 0x168, 12)
    cMenuItem__cMenuItem(sub + 0x150, 2);
    cMenuItem__cMenuItem(sub + 0x134, 2);
    cMenu__cMenu(sub, 2);
}

static inline void dtorF_17D3B0(char* sub)
{
    cMenuItem__cMenuItem(sub + 0x130, 2);
    cMenu__cMenu(sub, 2);
}

#if RETAIL_VTABLES
/**
 * Destroys the debug lobby screen: unregisters it, destroys its strings, menus and menu system, and frees it when
 * asked.
 *
 * Stores the vtable cDebugLobbyScreen_vtbl again, clears the screen pointer cDebugLobbyScreen::instance, destroys the
 * cBXStrings mChallenger, mPassword and mUserName, then the menus in reverse order: Abort (+0x1AAC), You've been
 * Challenged (+0x18C0), the chat menu (+0x1534, its 14 line items through their virtual destructors), Room Occupants
 * (+0x1044, 24 items), Select Room (+0xD2C, 12 items), Select Persona (+0x74C, PersonaMenu__PersonaMenu), Continue
 * (+0x604) and Login Method (+0x70, AccountMenu__AccountMenu), and the menu system (+0x8, cMenuSys::~cMenuSys). Ends
 * with cDebugScreen's vtable cDebugScreen_vtbl and operator_delete when bit 0 of @p flags is set. The item and menu
 * destructors run with flags 2 (no free).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the screen
 */
extern "C" void cDebugLobbyScreen__cDebugLobbyScreen(cDebugLobbyScreen* self, int flags)
{
    VPTR_OF(cDebugScreen, self) = cDebugLobbyScreen_vtbl;
    cDebugLobbyScreen::instance = 0;
    self->mChallenger.~cBXString();
    self->mPassword.~cBXString();
    self->mUserName.~cBXString();
    dtorA_17D3B0((char*)&self->mAbortMenu);
    dtorB_17D3B0((char*)&self->mChallengedMenu);
    dtorC_17D3B0((char*)&self->mChatMenu);
    dtorD_17D3B0((char*)&self->mOccupantsMenu);
    dtorE_17D3B0((char*)&self->mRoomMenu);
    PersonaMenu__PersonaMenu(&self->mPersonaMenu, 2);
    dtorF_17D3B0((char*)&self->mContinueMenu);
    AccountMenu__AccountMenu(&self->mLoginMenu, 2);
    _$_8cMenuSys(&self->mMenuSys, 2);
    VPTR_OF(cDebugScreen, self) = cDebugScreen_vtbl;
    if (flags & 1)
        operator_delete((int*)self);
}
#else
/**
 * Destroys the debug lobby screen: unregisters it (cDebugLobbyScreen::instance), then its strings, its menus in reverse
 * order and its menu system go with the members.
 */
cDebugLobbyScreen::~cDebugLobbyScreen()
{
    cDebugLobbyScreen::instance = 0;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("fe/debugfe", update__17cDebugLobbyScreen);
#ifdef SKIP_ASM
extern "C" void runStateMachine__17cDebugLobbyScreen(cDebugLobbyScreen* self);

// The menu on top of the menu system's stack, or 0 when no menu is open.
static inline cMenu* menuSysTop(cMenuSys* menuSys)
{
    if (menuSys->MenuDepth > 0)
        return menuSys->MenuStack[menuSys->MenuDepth - 1];
    return 0;
}

/**
 * Runs one frame of the debug lobby screen: the network and lobby updates, menu input and the screen's state machine.
 *
 * Calls the comm system update cCommSystem::update (cCommSystem_mCommSystem) and the lobby manager update LobbyMan::update
 * (LobbyMan_mLobbyMan), which delivers queued lobby events to cDebugLobbyScreen::handleLobbyEvent through dispatchLobbyEvent. When the menu system
 * mMenuSys has a menu open it runs its input (cMenuSys::input), then cDebugLobbyScreen::runStateMachine advances the state. cDebugFE::update
 * calls it through the active screen's virtual slot 2.
 */
void cDebugLobbyScreen::update()
{
    cCommSystem_mCommSystem->update();
    LobbyMan_mLobbyMan->update();
    if (menuSysTop(&mMenuSys) != 0)
        mMenuSys.input();
    this->runStateMachine();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", handleLobbyEvent__17cDebugLobbyScreenPQ26online5Event);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" void showLobbyError__17cDebugLobbyScreeni(cDebugLobbyScreen* self, int a1);
extern "C" void startOnlineRace__17cDebugLobbyScreen(cDebugLobbyScreen* self);
void LobbyMan_sendDecline(void* a, int b) __asm__("sendDecline__8LobbyManPCc");



/**
 * Handles one lobby event for the debug lobby screen: moves its state (+0x4) on and opens the menu for the next step.
 *
 * The event type is at +0x0 of @p ev and its argument at +0x8. SSXApp->unk_74 set (automatic lobby login) skips the
 * menus. By type:
 * - 277 (disconnected): closes all menus (cMenuSys::popMenu until the stack is empty); automatic mode restarts at state 0,
 *   otherwise state 19 with the Continue menu (+0x604).
 * - 258 (error): cDebugLobbyScreen::showLobbyError with the error code.
 * - 201 (connected to the lobby server): automatic mode copies SSXApp->UserName and Password into LobbyMan's mUserName
 *   and mPassword, logs in (LobbyMan::authenticate) and sets state 5; otherwise state 3 and the Login Method menu (+0x70).
 * - 203 (account created): state 5 and a login with the typed user name and password (+0x1C04, +0x1C08).
 * - 212 (logged in): automatic mode selects persona 0 (LobbyMan::selectPersonaAt, state 7); otherwise fills Select Persona (+0x74C)
 *   from the lobby (PersonaMenu::setpersonas), opens it and sets state 6.
 * - 218 (persona selected): automatic mode joins every room named "A.West" (LobbyMan::getnumrooms, LobbyMan::getRoomNameAt,
 *   strcmp, then LobbyMan::joinRoomAt, state 11); otherwise state 10 with Select Room (+0xD2C).
 * - 214, 216 (persona created or deleted): refills and opens Select Persona, state 6.
 * - 220 (room joined): Room Occupants (+0x1044) and state 12 when LobbyMan::isInRoom reports a current room, else
 * Select
 *   Room and state 10.
 * - 237, 240, 241 (challenge declined, ignored, ...): state 17, closes all menus and opens Continue.
 * - 239 (game ready): cDebugLobbyScreen::startOnlineRace sets up the race and opens the game channel; state 16.
 * - 236 (challenge received): in state 12 it closes all menus, sets state 15, copies the challenger's name (the event's
 *   cBXString at +0x8) into +0x1C0C, shows it as the third line of the challenge menu (+0x1A44) and opens that menu
 *   (+0x18C0); in any other state it declines at once (LobbyMan::sendDecline with the name).
 *
 * Likely bug: in automatic mode a lobby without an "A.West" room leaves the screen in state 7 ("Selecting Persona") for
 * good, and the room search does not stop at the first match.
 *
 * @param ev  the lobby event
 */
void cDebugLobbyScreen::handleLobbyEvent(online_Event* ev)
{
    cDebugLobbyScreen* self = this;
    switch (ev->mType) {
    case 277: {
        int* list = ((int*)&self->mMenuSys);
        while (*list != 0) {
            ((cMenuSys*)list)->popMenu();
        }
        if (SSXApp->AutoLobby != 0) {
            self->mState = initialize_network;
        } else {
            self->mState = disconnected_error;
            self->mMenuSys.pushMenu(&self->mContinueMenu);
        }
        break;
    }
    case 258:
        self->showLobbyError(((online_ErrorEvent*)ev)->mError);
        break;
    case 201:
        if (SSXApp->AutoLobby != 0) {
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, SSXApp->UserName.Str);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, SSXApp->Password.Str);
            LobbyMan_mLobbyMan->authenticate();
            self->mState = wait_login_account;
        } else {
            self->mState = login_method;
            self->mMenuSys.pushMenu(&self->mLoginMenu);
        }
        break;
    case 203:
        self->mState = wait_login_account;
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, self->mUserName.Str);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, self->mPassword.Str);
        LobbyMan_mLobbyMan->authenticate();
        break;
    case 212:
        if (SSXApp->AutoLobby != 0) {
            self->mState = wait_select_persona;
            LobbyMan_mLobbyMan->selectPersonaAt(0);
        } else {
            self->mPersonaMenu.setpersonas(LobbyMan_mLobbyMan);
            self->mMenuSys.pushMenu(&self->mPersonaMenu);
            self->mState = select_persona;
        }
        break;
    case 218:
        if (SSXApp->AutoLobby != 0) {
            int i;
            for (i = 0; i < LobbyMan_mLobbyMan->getnumrooms(); i++) {
                if (strcmp(LobbyMan_mLobbyMan->getRoomNameAt(i), "A.West") == 0) {
                    LobbyMan_mLobbyMan->joinRoomAt(i, 0);
                    self->mState = wait_room_select;
                }
            }
        } else {
            self->mMenuSys.pushMenu(&self->mRoomMenu);
            self->mState = select_room;
        }
        break;
    case 214:
    case 216:
        self->mPersonaMenu.setpersonas(LobbyMan_mLobbyMan);
        self->mMenuSys.pushMenu(&self->mPersonaMenu);
        self->mState = select_persona;
        break;
    case 220:
        if (LobbyMan_mLobbyMan->isInRoom() != 0) {
            self->mMenuSys.pushMenu(&self->mOccupantsMenu);
            self->mState = present_room;
        } else {
            self->mMenuSys.pushMenu(&self->mRoomMenu);
            self->mState = select_room;
        }
        break;
    case 237:
    case 0xF0:
    case 241: {
        self->mState = 17;
        int* list = ((int*)&self->mMenuSys);
        while (*list != 0) {
            ((cMenuSys*)list)->popMenu();
        }
        self->mMenuSys.pushMenu(&self->mContinueMenu);
        break;
    }
    case 239:
        self->startOnlineRace();
        self->mState = 0x10;
        break;
    case 236:
        if (self->mState == present_room) {
            int* list = ((int*)&self->mMenuSys);
            while (*list != 0) {
                ((cMenuSys*)list)->popMenu();
            }
            self->mState = challenge_response;
            cBXString_operatorE(&(*(int*)&self->mChallenger), (char*)ev + 8);
            (*(int*)&self->mChallengedMenu.mChallengerItem.Caption) = ((int)self->mChallenger.Str);
            self->mMenuSys.pushMenu(&self->mChallengedMenu);
        } else {
            LobbyMan_sendDecline(LobbyMan_mLobbyMan, *(int*)((char*)ev + 8));
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", showLobbyError__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline void SetMode0017DA30(void* vself, int mode)
{
    cDebugLobbyScreen* self = (cDebugLobbyScreen*)vself;
    self->mState = mode;
    self->mMenuSys.pushMenu(&self->mContinueMenu);
}
/**
 * Shows the error screen that fits the debug lobby screen's current step after a lobby error event.
 *
 * Stores @p errorCode at +0x1C14 (cDebugLobbyScreen::draw prints its text through LobbyMan::getErrorText) and, by the state at +0x4, moves to the
 * matching error state and opens the Continue menu (+0x604): 2 (connecting) goes to 18, 4 (creating account) to 20, 7,
 * 8 and 9 (persona steps) to 22, 11 (joining a room) to 23 and 13 (waiting on a challenge) to 24. In state 5
 * (authenticating) it goes to 21 unless SSXApp->unk_74 (automatic login) is set; then it copies SSXApp->UserName and
 * Password into LobbyMan again and resends the login (LobbyMan::authenticate), staying in state 5. Other states only keep the
 * code. cDebugLobbyScreen::handleLobbyEvent calls it for event 258.
 *
 * Likely bug: with automatic login a rejected login is retried at once with the same credentials, with no limit and no
 * error shown.
 *
 * @param errorCode  the lobby error code (a four-character tag)
 */
void cDebugLobbyScreen::showLobbyError(int errorCode)
{
    mErrorCode = errorCode;
    switch (mState) {
    case wait_lobby_connect:
        SetMode0017DA30(this, connection_error);
        break;
    case wait_create_account:
        SetMode0017DA30(this, 20);
        break;
    case wait_login_account:
        if (SSXApp->AutoLobby != 0) {
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, SSXApp->UserName.Str);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, SSXApp->Password.Str);
            LobbyMan_mLobbyMan->authenticate();
        } else {
            SetMode0017DA30(this, 21);
        }
        break;
    case wait_select_persona:
        SetMode0017DA30(this, 22);
        break;
    case wait_create_persona:
        SetMode0017DA30(this, 22);
        break;
    case wait_delete_persona:
        SetMode0017DA30(this, 22);
        break;
    case wait_room_select:
        SetMode0017DA30(this, 23);
        break;
    case wait_challenge_response:
        SetMode0017DA30(this, 0x18);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", runStateMachine__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/**
 * Advances the debug lobby screen's state machine, re-running it until the state (+0x4) stops changing.
 *
 * - 0: starts the network connection with config 0 (cCommSystem::netConnConnect) when the comm system is idle (mNetConnState 1), then
 *   state 1.
 * - 1: once mNetConnState is neither 3 nor 4, starts connecting to the lobby server (LobbyMan::connect) and sets state 2.
 * - 3, 6, 10, 15: reopens Login Method (+0x70), Select Persona (+0x74C), Select Room (+0xD2C) or the challenge menu
 *   (+0x18C0) when no menu is open (cMenuSys::pushMenu); state 10 also refreshes the room list (LobbyMenu::updaterooms) every pass.
 * - 12: with no menu open it joins the empty-named room (LobbyMan::joinRoomAt with index -1) and sets state 11; otherwise it
 *   refreshes the occupant list (RoomMenu::updateusers).
 * - 13: opens the Abort menu (+0x1AAC) when the menu system is inactive (cMenuSys::isActive).
 * - 14: with no menu open, state 12 and Room Occupants (+0x1044).
 * - After the Continue menu closes: 17 and 24 return to Room Occupants (state 12), 20 and 21 to Login Method (state 3),
 *   22 to a refilled Select Persona (state 6), 23 to Select Room (state 10), 18 and 19 to state 0.
 * - 16: once the game channel (+0x1C10) reports connected (cCommSystem::isChannelConnected) it creates the game comm (cGameComm_construct
 *   with LobbyMan's mIsHost), queues a new cPreGameLoadScreen as the next module and connects voice chat
 *   (cVoipMan::connect, cVoipMan::turnVoiceOn on VoipMan).
 *
 * Likely bugs: in state 1 the loop runs again at once after state 0, when mNetConnState is still 2 (connect requested),
 * so the lobby connect starts before the network is up (a failed connection, 6, does not stop it either); voice chat in
 * state 16 gets this console's own address (cCommSystem_netConnLocalAddr), not the opponent's.
 *
 */
void cDebugLobbyScreen::runStateMachine()
{
    cDebugLobbyScreen* self = this;
    unsigned int state;
    do {
        state = ((unsigned int)self->mState);
        switch (state) {
        case initialize_network: {
            cCommSystem* comm = cCommSystem_mCommSystem;
            bool busy = comm->mNetConnState != kNetConn_Idle;
            if (!busy) {
                comm->netConnConnect(0);
            }
            self->mState = wait_network;
            break;
        }
        case wait_network:
            if (cCommSystem_mCommSystem->mNetConnState != kNetConn_Starting &&
                cCommSystem_mCommSystem->mNetConnState != kNetConn_WaitingForAddress) {
                LobbyMan_mLobbyMan->connect(0);
                self->mState = wait_lobby_connect;
            }
            break;
        case wait_challenge_response:
            if (self->mMenuSys.isActive() == 0) {
                self->mMenuSys.pushMenu(&self->mAbortMenu);
            }
            break;
        case 17:
            if (self->mMenuSys.isActive() == 0) {
                self->mState = present_room;
                self->mMenuSys.pushMenu(&self->mOccupantsMenu);
            }
            break;
        case 24:
            if (self->mMenuSys.isActive() == 0) {
                self->mMenuSys.pushMenu(&self->mOccupantsMenu);
                self->mState = present_room;
            }
            break;
        case 21:
            if (self->mMenuSys.isActive() == 0) {
                self->mState = login_method;
                self->mMenuSys.pushMenu(&self->mLoginMenu);
            }
            break;
        case 20:
            if (self->mMenuSys.isActive() == 0) {
                self->mState = login_method;
                self->mMenuSys.pushMenu(&self->mLoginMenu);
            }
            break;
        case connection_error:
        case disconnected_error:
            if (self->mMenuSys.isActive() == 0) {
                self->mState = initialize_network;
            }
            break;
        case 22:
            if (self->mMenuSys.isActive() == 0) {
                self->mPersonaMenu.setpersonas(LobbyMan_mLobbyMan);
                self->mMenuSys.pushMenu(&self->mPersonaMenu);
                self->mState = select_persona;
            }
            break;
        case 23:
            if (self->mMenuSys.isActive() == 0) {
                self->mMenuSys.pushMenu(&self->mRoomMenu);
                self->mState = select_room;
            }
            break;
        case challenge_response: {
            int* menu = ((int*)&self->mMenuSys);
            if (*menu == 0) {
                ((cMenuSys*)menu)->pushMenu(&self->mChallengedMenu);
            }
            break;
        }
        case select_persona: {
            int* menu = ((int*)&self->mMenuSys);
            if (*menu == 0) {
                ((cMenuSys*)menu)->pushMenu(&self->mPersonaMenu);
            }
            break;
        }
        case select_room: {
            int* menu = ((int*)&self->mMenuSys);
            LobbyMenu* items = &self->mRoomMenu;
            if (*menu == 0) {
                ((cMenuSys*)menu)->pushMenu((cMenu*)items);
            }
            items->updaterooms(LobbyMan_mLobbyMan);
            break;
        }
        case present_room:
            if (self->mMenuSys.MenuDepth == 0) {
                LobbyMan_mLobbyMan->joinRoomAt(-1, 0);
                self->mState = wait_room_select;
            } else {
                self->mOccupantsMenu.updateusers(LobbyMan_mLobbyMan);
            }
            break;
        case login_method: {
            int* menu = ((int*)&self->mMenuSys);
            if (*menu == 0) {
                ((cMenuSys*)menu)->pushMenu(&self->mLoginMenu);
            }
            break;
        }
        case compose_chat: {
            int* menu = ((int*)&self->mMenuSys);
            if (*menu == 0) {
                self->mState = present_room;
                ((cMenuSys*)menu)->pushMenu(&self->mOccupantsMenu);
            }
            break;
        }
        case 16:
            if (cCommSystem_mCommSystem->isChannelConnected(self->mGameChannel) != 0) {
                int info[4];
                cGameComm_construct(self->mGameChannel, LobbyMan_mLobbyMan->mIsHost);
                SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
                cCommSystem_mCommSystem->netConnLocalAddr(info);
                ((cVoipMan*)VoipMan)->connect(info[0]);
                ((cVoipMan*)VoipMan)->turnVoiceOn();
            }
            break;
        }
    } while (((unsigned int)self->mState) != state);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", startOnlineRace__17cDebugLobbyScreen);
#ifdef SKIP_ASM
struct sNetCfg_17DE70 {
    int active;
    int f4;
    int host;
    unsigned short port;
};
extern sNetCfg_17DE70 cBENetworkInterface_networkOpt_cfg __asm__("cBENetworkInterface_networkOpt");


/**
 * Sets up the debug lobby's two-player online race and opens the game channel to the opponent.
 *
 * The new-race interface (cBE_getInterface__Fv kind 0) gets game path 1, game mode 4 and no AI riders, sets
 * cBENewRaceInterface_newRace.iLocationIdx (newRace.iLocationIdx) to 0 and cBENewRaceInterface_bIsBamLocation to 1, then applies them through the
 * interface's virtual slot 1. The player interface (kind 1) gets controller -1 and character 0 for riders 2..5,
 * controller 0 for player 0 and -1 for player 1, and is applied the same way. cBENetworkInterface_networkOpt gets
 * bIsNetworkGame 1 and bIsHost from LobbyMan's mIsHost (network interface, kind 7, applied). The address to dial is
 * mOppoAddr when hosting and mHostAddr otherwise; it is formatted as dotted decimal and passed to
 * cCommSystem_openDSockChannel with networkOpt.iPort and bIsHost. Stores the channel at +0x1C10 and sets state 16,
 * where cDebugLobbyScreen::runStateMachine waits for the connection. cDebugLobbyScreen::handleLobbyEvent calls it for event 239 (game ready).
 */
void cDebugLobbyScreen::startOnlineRace()
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    race->setGamePath(1);
    race->setGameMode(4);
    race->setNumberAI(0);
    cBENewRaceInterface_newRace.iLocationIdx = 0;
    cBENewRaceInterface_bIsBamLocation = 1;
    race->submit();
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    for (int i = 2; i < 6; i++) {
        player->setRiderCtrlID(i, -1);
        player->setRiderCharID(i, 0);
    }
    player->setPlayerCtrlID(0, 0);
    player->setPlayerCtrlID(1, -1);
    player->submit();
    cBEInterface* net = SSXApp->BE->getInterface(7);
    sNetCfg_17DE70* cfg = &cBENetworkInterface_networkOpt_cfg;
    cBENetworkInterface_networkOpt_cfg.active = 1;
    cfg->host = LobbyMan_mLobbyMan->mIsHost;
    net->submit();
    unsigned int ip;
    if (cfg->host) {
        ip = (unsigned int)LobbyMan_mLobbyMan->mOppoAddr;
    } else {
        ip = (unsigned int)LobbyMan_mLobbyMan->mHostAddr;
    }
    char buf[256];
    sprintf(buf, "%d.%d.%d.%d", ip >> 24, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
    mGameChannel = cCommSystem_openDSockChannel(cCommSystem_mCommSystem, buf, cBENetworkInterface_networkOpt_cfg.port, cBENetworkInterface_networkOpt_cfg.host);
    mState = 0x10;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", createAccount__17cDebugLobbyScreenPCcT1);
#ifdef SKIP_ASM
extern char str_pleaseat_get_lost[];


/**
 * Creates a lobby account from the debug "Create Account" menu: keeps the typed name and password and sends the
 * request.
 *
 * Closes all menus (cMenuSys::popMenu until the stack is empty), copies @p userName and @p password into the screen's
 * strings at +0x1C04 and +0x1C08 and sets state 4 ("Creating account"). Fills LobbyMan's mNewAccount form: mName @p
 * userName, mPassword and mConfirmPassword @p password, mMail "please@get.lost", born 1950-01-01 (mBornYear,
 * mBornMonth, mBornDay), mGender 1 (sent as 'F'), both mSpam flags 0, and sends it with LobbyMan::createAccount. On event 203
 * cDebugLobbyScreen::handleLobbyEvent then logs in with the same name and password. Called by the Create Account menu's command handler
 * AccountDetailsMenu::onCommand.
 *
 * @param userName  account name
 * @param password  password
 */
void cDebugLobbyScreen::createAccount(const char* userName, const char* password)
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    cBXString_operatorE1(&mUserName, userName);
    cBXString_operatorE1(&mPassword, password);
    mState = 0x4;
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    cBXString_operatorE1(&lobbyMan->mNewAccount.mName, userName);
    cBXString_operatorE1(&lobbyMan->mNewAccount.mPassword, password);
    cBXString_operatorE1(&lobbyMan->mNewAccount.mConfirmPassword, password);
    cBXString_operatorE1(&lobbyMan->mNewAccount.mMail, str_pleaseat_get_lost);
    lobbyMan->mNewAccount.mBornYear = 1950;
    lobbyMan->mNewAccount.mGender = 1;
    lobbyMan->mNewAccount.mBornMonth = 1;
    lobbyMan->mNewAccount.mSpam[1] = 0;
    lobbyMan->mNewAccount.mSpam[0] = 0;
    lobbyMan->mNewAccount.mBornDay = 1;
    LobbyMan_mLobbyMan->createAccount((tLobbyAccount*)&lobbyMan->mNewAccount.mName);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", login__17cDebugLobbyScreenPCcT1);
#ifdef SKIP_ASM
/**
 * Logs in from the debug "Login" menu: keeps the typed name and password and sends the lobby login.
 *
 * Closes all menus, copies @p userName and @p password into the screen's strings at +0x1C04 and +0x1C08, sets state 5
 * ("Authenticating account"), copies both into LobbyMan's mUserName and mPassword and sends the login (LobbyMan::authenticate).
 * Called by the Login menu's command handler AccountLoginMenu::onCommand.
 *
 * @param userName  account name
 * @param password  password
 */
void cDebugLobbyScreen::login(const char* userName, const char* password)
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    cBXString_operatorE1(&mUserName, userName);
    cBXString_operatorE1(&mPassword, password);
    mState = 0x5;
    cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, mUserName.Str);
    cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mPassword.Str);
    LobbyMan_mLobbyMan->authenticate();
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", createPersona__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
extern "C" void createPersona__8LobbyManPCc(void* a, int b);

/**
 * Creates a persona from the debug "Create Persona" menu.
 *
 * Closes all menus, sets state 8 ("Creating Persona") and sends the create-persona request (LobbyMan::createPersona). The menu's
 * command handler CreatePersonaMenu::onCommand passes the typed name buffer, although the parameter is declared int.
 *
 * @param persona  the new persona's name (a char pointer)
 */
void cDebugLobbyScreen::createPersona(int persona)
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mState = 0x8;
    createPersona__8LobbyManPCc(LobbyMan_mLobbyMan, persona);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", deletePersona__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
/**
 * Deletes a persona chosen in the debug "Delete Persona" menu.
 *
 * Closes all menus, sets state 9 ("Deleting Persona") and sends the delete-persona request for that index
 * (LobbyMan::deletePersona). Called by the menu's command handler DeletePersonaMenu::onCommand.
 *
 * @param persona  index of the persona in LobbyMan's list
 */
void cDebugLobbyScreen::deletePersona(int persona)
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mState = 0x9;
    LobbyMan_mLobbyMan->deletePersona(persona);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", selectPersona__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
/**
 * Selects the persona chosen in the debug "Select Persona" menu.
 *
 * Closes all menus, sets state 7 ("Selecting Persona") and selects the persona with LobbyMan::selectPersonaAt. Called by the menu's
 * command handler PersonaMenu::onCommand.
 *
 * @param persona  index of the persona in LobbyMan's list
 */
void cDebugLobbyScreen::selectPersona(int persona)
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mState = 0x7;
    LobbyMan_mLobbyMan->selectPersonaAt(persona);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", joinRoom__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
/**
 * Joins the room chosen in the debug "Select Room" menu.
 *
 * Closes all menus, sets state 11 ("Selecting Room") and joins the room without a password (LobbyMan::joinRoomAt). Called by
 * the menu's command handler LobbyMenu::onCommand.
 *
 * @param room  index in the lobby's room list
 */
void cDebugLobbyScreen::joinRoom(int room)
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mState = 11;
    LobbyMan_mLobbyMan->joinRoomAt(room, 0);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", selectOccupant__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/**
 * Handles picking a user in the debug "Room Occupants" menu: closes all menus and sets state 13 ("Waiting for
 * reponse").
 *
 * Likely bug: the menu's command handler RoomMenu::onCommand passes the chosen occupant's index as a second argument, but
 * this function ignores it and sends no challenge, so the screen waits for a reply that is never requested (the Abort
 * menu, cDebugLobbyScreen::abortChallenge, gets it out).
 */
void cDebugLobbyScreen::selectOccupant()
{
    int* list = (int*)(&mMenuSys);
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mState = 13;
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", openChatMenu__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/**
 * Opens the debug chat menu from "Room Occupants": closes all menus, sets state 14 and pushes the chat menu (+0x1534).
 */
void cDebugLobbyScreen::openChatMenu()
{
    int* list = (int*)(&mMenuSys);
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mState = 0xE;
    mMenuSys.pushMenu(&mChatMenu);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", sendChatLine__17cDebugLobbyScreeni);
#ifdef SKIP_ASM
extern "C" void sendChatMessage__8LobbyManPCc(void* a, int b);

/**
 * Sends a chat line chosen in the debug chat menu and returns to "Room Occupants".
 *
 * Closes all menus, pushes Room Occupants (+0x1044), sets state 12 and sends @p messageText as a lobby message with
 * LobbyMan::sendChatMessage ('mesg'). The chat menu's command handler ChatMenu::onCommand passes the item's caption.
 *
 * @param messageText  the line to send (a char pointer, declared int)
 */
void cDebugLobbyScreen::sendChatLine(int messageText)
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mMenuSys.pushMenu(&mOccupantsMenu);
    mState = 0xC;
    sendChatMessage__8LobbyManPCc(LobbyMan_mLobbyMan, messageText);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", acceptChallenge__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/**
 * Accepts a challenge from the debug "You've been Challenged!" menu.
 *
 * Closes all menus, sets state 13 ("Waiting for reponse") and locks the challenge with the challenger named in +0x1C0C
 * (LobbyMan::lockChallenge, match type 0). cDebugLobbyScreen::runStateMachine then shows the Abort menu. Called by the challenge menu's command
 * handler ChallengeResponseMenu::onCommand.
 */
void cDebugLobbyScreen::acceptChallenge()
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mState = 13;
    LobbyMan_mLobbyMan->lockChallenge(mChallenger.Str, 0);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", declineChallenge__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/**
 * Declines a challenge from the debug "You've been Challenged!" menu and returns to "Room Occupants".
 *
 * Closes all menus, pushes Room Occupants (+0x1044), sets state 12 and sends "decline" to the challenger named in
 * +0x1C0C (LobbyMan::sendDecline). Called by the challenge menu's command handler ChallengeResponseMenu::onCommand.
 */
void cDebugLobbyScreen::declineChallenge()
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mMenuSys.pushMenu(&mOccupantsMenu);
    mState = 0xC;
    LobbyMan_sendDecline(LobbyMan_mLobbyMan, (int)mChallenger.Str);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", abortChallenge__17cDebugLobbyScreen);
#ifdef SKIP_ASM
/**
 * Aborts the pending challenge from the debug "Abort" menu and returns to "Room Occupants".
 *
 * Closes all menus, pushes Room Occupants (+0x1044), sets state 12 and cancels the challenge with LobbyMan::cancelChallenge(..., 1,
 * 0): a type-238 event is posted and no "abortChal" is sent to the opponent. Called by the Abort menu's command handler
 * AbortMenu::onCommand.
 */
void cDebugLobbyScreen::abortChallenge()
{
    int* list = &mMenuSys.MenuDepth;
    while (*list != 0) {
        ((cMenuSys*)list)->popMenu();
    }
    mMenuSys.pushMenu(&mOccupantsMenu);
    mState = 0xC;
    LobbyMan_mLobbyMan->cancelChallenge(1, 0);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", draw__17cDebugLobbyScreen);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern char str_Connecting_to_network[];
extern char str_Connecting_to_lobby[];
extern char str_Creating_account[];
extern char str_Authenticating_account[];
extern char str_Creating_Persona[];
extern char str_Deleting_Persona[];
extern char str_Selecting_Persona[];
extern char str_Selecting_Room[];
extern char str_Waiting_for_reponse[];
extern char str_Challenge_Declined[];
extern char str_Error_Connecting[];
extern char str_Disconnected_from_server[];
extern char str_Error_Creating_Account[];
extern char str_Persona_Error[];
extern char str_Error_Authenticating_Account[];
extern char str_Error_Entering_room[];
extern char str_Error_Issueing_Challenge[];
extern char str_Play_Game[];
extern char str_Host_Address[];
extern char str_Client_Address[];

// The error text (LobbyMan::getErrorText) is returned by value through a hidden pointer and destroyed at the end of
// the full expression, so it shares its stack slot with the colour temporaries.

static inline void scale17E5C8(cFont* f, float s)
{
    f->Scale.x = f->BaseScale.x * s;
    f->Scale.y = f->BaseScale.y * s;
}

// The menu on top of the menu system's stack, or 0 when no menu is open. (cFont's Color is a tARGB stored as float[4]:
// the draw code below writes it through this unit's tARGB, the same four floats.)
static inline cMenu* top17E5C8(cMenuSys* menuSys)
{
    if (menuSys->MenuDepth > 0)
        return menuSys->MenuStack[menuSys->MenuDepth - 1];
    return 0;
}

// Kept as an inline helper: its end label splits the block, so the 530.0f
// constants after it are loaded again instead of being shared.
static inline void onOff17E5C8(void* font, int on, float x, float y)
{
    ((cFont*)font)->righttext(on ? "Host" : "Client", x, y);
}

static inline int isEq17E5C8(int a, int b) { return a == b; }

/**
 * Draws the debug lobby screen: a status line for the current state, the error text or game details, the menus and this
 * console's address.
 *
 * Uses the debug front end's font (SSXApp->DebugFE->Font), setting its Scale to BaseScale times a factor and its Color
 * (tARGB) before each part. By mState it centres a red (0.9, 0.2, 0.2) line at scale 1.5 (cFont::centertext):
 * "Connecting to network" (0, 1), "Connecting to lobby" (2), "Creating account" (4), "Authenticating account" (5),
 * "Selecting Persona" (7), "Creating Persona" (8), "Deleting Persona" (9) and "Selecting Room" (11) at (320, 200);
 * "Waiting for reponse" (13) and "Challenge Declined!" (17) at (320, 100). The error states 18 "Error Connecting!", 19
 * "Disconnected from server!", 20 "Error Creating Account!", 21 "Error Authenticating Account!", 22 "Persona Error!",
 * 23 "Error Entering room!" and 24 "Error Issueing Challenge!" add a light grey line at scale 0.8 and y 150: the text
 * LobbyMan::getErrorText builds for mErrorCode. State 16 shows "Play Game!" and, at scale 0.7 in pale yellow,
 * rows 20 apart from y 200 with labels at x 110 and values right-aligned at x 530: Game (LobbyMan mGameName), Opponent
 * (mOpponent), Host/Client ("Host" or "Client" by mIsHost), Host Address (mHostAddr) and Client Address (mOppoAddr) in
 * dotted form, and Seed (mSeed). Then, at scale 0.9, the menu system renders its top menu (cMenuSys::render) when one
 * is open, and while the comm system is connected (mNetConnState 5) this console's address
 * (cCommSystem_netConnLocalAddr) is centred in yellow at (320, 420), scale 0.8. cDebugFE::render calls it through the
 * active screen's virtual slot 3.
 */
void cDebugLobbyScreen::draw()
{
    cFont* font = SSXApp->DebugFE->Font;
    switch (mState) {
    case initialize_network:
    case wait_network:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 200.0f, str_Connecting_to_network);
        break;
    case wait_lobby_connect:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 200.0f, str_Connecting_to_lobby);
        break;
    case wait_create_account:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 200.0f, str_Creating_account);
        break;
    case wait_login_account:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 200.0f, str_Authenticating_account);
        break;
    case wait_create_persona:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 200.0f, str_Creating_Persona);
        break;
    case wait_delete_persona:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 200.0f, str_Deleting_Persona);
        break;
    case wait_select_persona:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 200.0f, str_Selecting_Persona);
        break;
    case wait_room_select:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 200.0f, str_Selecting_Room);
        break;
    case wait_challenge_response:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Waiting_for_reponse);
        break;
    case 17:
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Challenge_Declined);
        break;
    case connection_error: {
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Error_Connecting);
        scale17E5C8(font, 0.8f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.9f);
        font->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    }
    case disconnected_error: {
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Disconnected_from_server);
        scale17E5C8(font, 0.8f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.9f);
        font->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    }
    case 20: {
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Error_Creating_Account);
        scale17E5C8(font, 0.8f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.9f);
        font->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    }
    case 22: {
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Persona_Error);
        scale17E5C8(font, 0.8f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.9f);
        font->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    }
    case 21: {
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Error_Authenticating_Account);
        scale17E5C8(font, 0.8f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.9f);
        font->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    }
    case 23: {
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Error_Entering_room);
        scale17E5C8(font, 0.8f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.9f);
        font->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    }
    case 24: {
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Error_Issueing_Challenge);
        scale17E5C8(font, 0.8f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.9f);
        font->centertext(320.0f, 150.0f, LobbyMan_mLobbyMan->getErrorText(mErrorCode).Str);
        break;
    }
    case 16: {
        scale17E5C8(font, 1.5f);
        font->Color = tARGB(1.0f, 0.9f, 0.2f, 0.2f);
        font->centertext(320.0f, 100.0f, str_Play_Game);
        scale17E5C8(font, 0.7f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.6f);
        float y = 200.0f;
        font->text(110.0f, y, "Game:");
        font->righttext(LobbyMan_mLobbyMan->mMatch.mGameName.Str, 530.0f, y);
        y += 20.0f;
        font->text(110.0f, y, "Opponent:");
        font->righttext(LobbyMan_mLobbyMan->mOpponent.Str, 530.0f, y);
        y += 20.0f;
        font->text(110.0f, y, "Host/Client:");
        onOff17E5C8(font, LobbyMan_mLobbyMan->mIsHost, 530.0f, y);
        y += 20.0f;
        font->text(110.0f, y, str_Host_Address);
        unsigned int ip = (unsigned int)LobbyMan_mLobbyMan->mHostAddr;
        font->righttextf(530.0f, y, "%d.%d.%d.%d", ip >> 24, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
        y += 20.0f;
        font->text(110.0f, y, str_Client_Address);
        unsigned int ip2 = (unsigned int)LobbyMan_mLobbyMan->mOppoAddr;
        font->righttextf(530.0f, y, "%d.%d.%d.%d", ip2 >> 24, (ip2 >> 16) & 0xFF, (ip2 >> 8) & 0xFF, ip2 & 0xFF);
        y += 20.0f;
        font->text(110.0f, y, "Seed:");
        font->righttextf(530.0f, y, "%d", LobbyMan_mLobbyMan->mSeed);
        break;
    }
    }
    scale17E5C8(font, 0.9f);
    if (top17E5C8(&mMenuSys) != 0)
        mMenuSys.render();
    if (isEq17E5C8(cCommSystem_mCommSystem->mNetConnState, 5)) {
        unsigned int ip;
        cCommSystem_mCommSystem->netConnLocalAddr((int*)&ip);
        scale17E5C8(font, 0.8f);
        font->Color = tARGB(1.0f, 0.9f, 0.9f, 0.2f);
        unsigned int localAddr = ip;
        font->centertextf(320.0f, 420.0f, "%d.%d.%d.%d", localAddr >> 24, (localAddr >> 16) & 0xFF,
                          (localAddr >> 8) & 0xFF, localAddr & 0xFF);
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", update__10cHeartBeat);
#ifdef SKIP_ASM
struct sVec2_17F2D0 {
    float x, y;
    sVec2_17F2D0() {}
    sVec2_17F2D0(float ax, float ay) : x(ax), y(ay) {}
    sVec2_17F2D0& operator+=(const sVec2_17F2D0& o)
    {
        x += o.x;
        y += o.y;
        return *this;
    }
    sVec2_17F2D0& operator+=(float s)
    {
        x += s;
        y += s;
        return *this;
    }
    sVec2_17F2D0& operator*=(float s)
    {
        x *= s;
        y *= s;
        return *this;
    }
};


static inline float wrap_17F2D0(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

/**
 * Advances the debug front end's heartbeat doodle: a point wandering on sine curves, leaving a trail.
 *
 * Runs two steps: each adds (sin(phase) + 1.9) * 0.032 to the position, advances the phases by (0.005, 0.009),
 * wraps phases and position with the unit's wrap helper, and stores (sin(pos) * 20 + (550, 420)) as the next of
 * 64 trail points (head index mod 64).
 *
 */
void cHeartBeat::update()
{
    cHeartBeat* self = this;
    for (int i = 0; i < 2; i++) {
        sVec2_17F2D0 posStep(fSin((*(sVec2_17F2D0*)&self->Phase[0]).x), fSin((*(sVec2_17F2D0*)&self->Phase[0]).y));
        posStep += 1.9f;
        posStep *= 0.032f;
        {
            sVec2_17F2D0 phaseStep;
            phaseStep.x = 0.005f;
            phaseStep.y = 0.009f;
            (*(sVec2_17F2D0*)&self->Phase[0]).x += phaseStep.x;
            (*(sVec2_17F2D0*)&self->Phase[0]).y += phaseStep.y;
        }
        (*(sVec2_17F2D0*)&self->Angle[0]) += posStep;
        (*(sVec2_17F2D0*)&self->Phase[0]).x = wrap_17F2D0((*(sVec2_17F2D0*)&self->Phase[0]).x);
        (*(sVec2_17F2D0*)&self->Phase[0]).y = wrap_17F2D0((*(sVec2_17F2D0*)&self->Phase[0]).y);
        (*(sVec2_17F2D0*)&self->Angle[0]).x = wrap_17F2D0((*(sVec2_17F2D0*)&self->Angle[0]).x);
        (*(sVec2_17F2D0*)&self->Angle[0]).y = wrap_17F2D0((*(sVec2_17F2D0*)&self->Angle[0]).y);
        self->HistoryIdx = (self->HistoryIdx + 1) % 64;
        sVec2_17F2D0 pt(fSin((*(sVec2_17F2D0*)&self->Angle[0]).x) * 20.0f + 550.0f,
                        fSin((*(sVec2_17F2D0*)&self->Angle[0]).y) * 20.0f + 420.0f);
        ((sVec2_17F2D0*)&self->History[0][0])[self->HistoryIdx] = pt;
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", draw__10cHeartBeati);
#ifdef SKIP_ASM
static inline t2Vector operator*(const t2Vector& a, float s) { return t2Vector(a.x * s, a.y * s); }
static inline t2Vector operator-(const sVec2_17F2D0& a, const t2Vector& b);
static inline t2Vector operator+(const sVec2_17F2D0& a, const t2Vector& b);
static inline t2Vector operator-(const sVec2_17F2D0& a, const t2Vector& b) { return t2Vector(a.x - b.x, a.y - b.y); }
static inline t2Vector operator+(const sVec2_17F2D0& a, const t2Vector& b) { return t2Vector(a.x + b.x, a.y + b.y); }

struct sCol_17F500 {
    float a, r, g, b;
    sCol_17F500(float aa, const float& ar, float ag, float ab) : a(aa), r(ar), g(ag), b(ab) {}
};

// The quad routine takes its corners and colour by reference (pointers on the EE).
void c2DRender_drawRect4_r(void* self, const t2Vector& p0, const t2Vector& p1, const sCol_17F500& c, float z) __asm__("c2DRender_drawRect4");

static inline void set1_17F500(cPS2GraphicsMan* m, unsigned int mask, int shift, unsigned int v)
{
    sDrawState* top = m->m_pCurrentDrawState;
    top->m_bitGroups[1] = (top->m_bitGroups[1] & ~mask) | ((v << shift) & mask);
}


/**
 * Draws the debug front end's heartbeat doodle: its trail of 64 points as small quads, then a larger quad on the newest
 * point.
 *
 * Sets the same draw-state bits on GrMan's current draw state (+0xE84) as cDebugFE::render does and makes @p tex its
 * texture 0. For i = 1..63 it takes trail point (head + i) mod 64 (the History array at +0x10, head index at +0x210),
 * so the oldest point comes first, and with f = i/64 draws a 6x6 quad centred on it through the 2D renderer G2D
 * (c2DRender_drawRect4, z 0) in colour (0.15 f^2, 0.5, 0.3 + 0.2 f, 0.5 f^2) in the code's a, r, g, b order. The head point
 * gets a 12x12 quad in (0.5, 0.25, 0.25, 0.5). cDebugFE::render calls it on the heartbeat at +0x24 with the particle
 * texture (+0x1C).
 *
 * @param tex  texture id to draw with
 */
void cHeartBeat::draw(int tex)
{
    cHeartBeat* self = this;
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    set1_17F500(ps2GraphicsMan, 0x1800000, 23, 2);
    set1_17F500(ps2GraphicsMan, 0x300000, 20, 3);
    set1_17F500(ps2GraphicsMan, 0xFF000, 12, 13);
    set1_17F500(ps2GraphicsMan, 0x7C, 2, 5);
    set1_17F500(ps2GraphicsMan, 0x400000, 22, 1);
    t2Vector size(6.0f, 6.0f);
    (ps2GraphicsMan->m_pCurrentDrawState)->m_textureState.m_texid[0] = tex;
    for (int i = 1; i < 64; i++) {
        sVec2_17F2D0& pt = ((sVec2_17F2D0*)&self->History[0][0])[(self->HistoryIdx + i) % 64];
        float recency = (float)i * 0.015625f;
        c2DRender_drawRect4_r(G2D, pt - size * 0.5f, pt + size * 0.5f, sCol_17F500(recency * recency * 0.15f, 0.5f, recency * 0.2f + 0.3f, recency * (recency * 0.5f)), 0.0f);
    }
    // Head marker colour; named locals (not literals) so the inlined ctor stores sp-relative (CHEATSHEET).
    float hi = 0.5f;
    float lo = 0.25f;
    c2DRender_drawRect4_r(G2D, ((sVec2_17F2D0*)&self->History[0][0])[self->HistoryIdx] - size, ((sVec2_17F2D0*)&self->History[0][0])[self->HistoryIdx] + size, sCol_17F500(hi, lo, lo, hi), 0.0f);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", __8cDebugFE);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }


/**
 * Constructs the debug front end: the cFadeScreen base, cDebugFE's vtable and a zeroed heartbeat.
 *
 * After the base constructor (cFadeScreen) and the vtable cDebugFE_vtbl, zeroes the heartbeat (its two vectors, the
 * 64-point trail through MEM_fill and the head index). The screens, font and textures are set later by
 * cDebugFE::load. cSSXApp::startFELoad builds the 0x238-byte DebugFE with it.
 */
cDebugFE::cDebugFE()
{
    *(int*)&HeartBeat = 0;
    HeartBeat.Angle[1] = 0.0f;
    HeartBeat.Phase[0] = 0.0f;
    HeartBeat.Phase[1] = 0.0f;
    cHeartBeat* list = ((&HeartBeat));
    new (((t2Vector*)&list->History[0][0])) t2Vector[64];
    list->HistoryIdx = 0;
    MEM_fill(((t2Vector*)&list->History[0][0]), 0, 0x200);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", _$_8cDebugFE);
#ifdef SKIP_ASM
/**
 * Destroys the debug front end: nothing of its own (the inline base destructors store cAppModule's vtable).
 *
 * It does not free the screens, font or textures; cDebugFE::purge does that.
 */
cDebugFE::~cDebugFE()
{
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", load__8cDebugFE);
#ifdef SKIP_ASM
extern "C" int* FILE_loadz(const char* name, int flags);
extern "C" int* FILE_load(const char* name, int flags);


/**
 * Loads the debug front end: its font, the dot and menu textures, and the debug and lobby menu screens.
 *
 * Starts on the lobby menu when SSXApp->AutoLobby is set, otherwise on the debug menu screen.
 */
void cDebugFE::load()
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->InitTextures(0);
    Font = new ("DebugFont", 0, 0) cFont("data/fonts/debugfnt.sfn", 0);
    t2Vector sc(1.6f, 1.6f);
    // cFont keeps its t2Vectors (BaseScale, Scale) as float[2]: the same two floats.
    Font->BaseScale = sc;
    Font->Scale = Font->BaseScale;
    ParticleTID = -1;
    SHAPEFILE* data = (SHAPEFILE*)FILE_loadz("data/textures/dot.ssh", 0x100);
    // ORIGINAL-PTR: a shape file's table holds each shape's byte offset from the start of the file (a file blob)
    if (data) {
        char* payload = (char*)data + data->tbl[0].offset;
        if (payload) {
            cPS2GraphicsMan* theGraphicsMan = cGraphicsMan_TheGraphicsMan;
            ParticleTID = theGraphicsMan->AddTexture((const SHAPE*)payload, "part", 0, 1, -1);
        }
        cMemMan_free(data);
    }
    data = (SHAPEFILE*)FILE_load("data/fonts/menu.ssh", 0x100);
    cPS2GraphicsMan* graphicsMan = GrMan;
    BoxTID = graphicsMan->AddTexture((const SHAPE*)((char*)data + data->tbl[0].offset), "menu", 0, 1, -1);
    if (data) {
        cMemMan_free(data);
    }
    for (int i = 0; i < 2; i++) {
        Screens[i] = 0;
    }
    ActiveScreen = Screens[0] = new ("DebugMenu", 0, 0) cDebugMenuScreen;
    Screens[1] = new ("LobbyMenu", 0, 0) cDebugLobbyScreen;
    if (SSXApp->AutoLobby) {
        ActiveScreen = Screens[1];
    } else {
        ActiveScreen = Screens[0];
    }
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", gainFocus__8cDebugFE);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// A tRGB with a constructor (ours has none): the clear colour is passed as a temporary.
struct tRGBInit : tRGB {
    tRGBInit(float r, float g, float b) { R = r; G = g; B = b; }
};

/**
 * Gives the debug front end focus: uploads the textures, clears cDepthFog::m_Enable and sets a black clear colour.
 *
 * Calls cGraphicsMan::UploadTextures (On Tour cGraphicsMan::UploadTextures), then GrMan's SetScreenClearColour with
 * (0, 0, 0).
 */
void cDebugFE::gainFocus()
{
    GrMan->UploadTextures();
    cDepthFog::m_Enable = 0;
    cPS2GraphicsMan* graphicsMan = GrMan;
#if RETAIL_VTABLES
    // SetScreenClearColour (slot 15) by hand, its vptr and slot words read through plain pointers: retail's loads may
    // alias the cDepthFog::m_Enable store, so GrMan is loaded after it (member loads would let the load move up).
    sVEntry<void(void*, const tRGB&)>* vt = *(sVEntry<void(void*, const tRGB&)>**)&VPTR_OF(cGraphicsMan, graphicsMan);
    short* delta = &vt[15].delta;
    void (**fn)(void*, const tRGB&) = &vt[15].fn;
    (*fn)(vthis(graphicsMan, *delta), tRGBInit(0.0f, 0.0f, 0.0f));
#else
    graphicsMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
#endif /* RETAIL_VTABLES */
}
#endif

extern "C" void* loseFocus__11cFadeScreen(void* self);

//100%
INCLUDE_ASM("fe/debugfe", loseFocus__8cDebugFE);
#ifdef SKIP_ASM
/**
 * Takes focus from the debug front end: the fade screen's loseFocus result as a bool.
 *
 * @return true when cFadeScreen::loseFocus() reports the fade done
 */
bool cDebugFE::loseFocus()
{
    return (loseFocus__11cFadeScreen(this) != 0);
}
#endif

//100%
INCLUDE_ASM("fe/debugfe", purge__8cDebugFE);
#ifdef SKIP_ASM
/**
 * Releases the debug front end's screens, textures and font, and unregisters both front ends from the app.
 *
 * Deletes the two screens (Screens: debug menu and lobby menu) through their virtual destructors, zeroes
 * SSXApp->RealFE and SSXApp->DebugFE, frees the two texture ids loaded by cDebugFE::load (+0x20, +0x1C, when >= 0)
 * through GrMan slot 50, and deletes the font (+0x18) with cFont::~cFont(font, 3). The local view calls
 * the texture ids snd1C/snd20; they are On Tour's ParticleTID and BoxTID.
 */
void cDebugFE::purge()
{
    for (int i = 0; i < 2; i++)
    {
        delete Screens[i];
    }
    cSSXApp* app = SSXApp;
    app->RealFE = 0;
    app->DebugFE = 0;
    if (BoxTID >= 0)
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->RemoveTexture(BoxTID);
    }
    if (ParticleTID >= 0)
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->RemoveTexture(ParticleTID);
    }
    delete Font;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/debugfe", update__8cDebugFE);
#ifdef SKIP_ASM
/**
 * Runs one frame of the debug front end: the fade, the active screen and the heartbeat.
 *
 * Runs the fade (cFadeScreen::update); while the app has no module loading it updates the active screen (its
 * virtual update); then cHeartBeat::update (On Tour cHeartBeat::update) on the heartbeat.
 */
void cDebugFE::update()
{
    cFadeScreen::update();
    if ((int)SSXApp->LoadingModule == 0)
        ActiveScreen->update();
    HeartBeat.update();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/debugfe", render__8cDebugFE);
#ifdef SKIP_ASM
typedef void (*FnP_17FBF0)(void*, void*);
typedef void (*FnView_17FBF0)(void*, int, int, float, float, float, float, float, float);

struct sVec4_17FBF0 {
    float x, y, z, w;
    sVec4_17FBF0() {}
    sVec4_17FBF0(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

struct sRS_17FBF0 {
    int f0;
    unsigned int lo : 2;
    unsigned int b2 : 5;
    unsigned int b7 : 5;
    unsigned int b12 : 8;
    unsigned int b20 : 2;
    unsigned int b22 : 1;
    unsigned int b23 : 2;
    unsigned int hi : 7;
    unsigned int c0 : 5;
    unsigned int c5 : 5;
    unsigned int chi : 22;
};

static inline sRS_17FBF0* rs_17FBF0(cPS2GraphicsMan* m) { return (sRS_17FBF0*)m->m_pCurrentDrawState; }
static inline void setB23_17FBF0(sRS_17FBF0* r, int v) { r->b23 = v; }
static inline void setB20_17FBF0(sRS_17FBF0* r, int v) { r->b20 = v; }
static inline void setB12_17FBF0(sRS_17FBF0* r, int v) { r->b12 = v; }
static inline void setB2_17FBF0(sRS_17FBF0* r, int v) { r->b2 = v; }
static inline void setB22_17FBF0(sRS_17FBF0* r, int v) { r->b22 = v; }
static inline void setC5_17FBF0(sRS_17FBF0* r, int v) { r->c5 = v; }

/**
 * Draws the debug front end: a full-screen 640x480 view, the heartbeat and the active screen.
 *
 * Returns 0 at once when GrMan's slot 17 returns 0. Draws the fade overlay with cFadeScreen::drawFade (cFadeScreen's
 * render); unless that reports the screen fully faded it sets a black clear colour (slot 15), the 640x480 viewport
 * (slot 26), the identity matrix (slot 34) and the render-state bits, draws the heartbeat (cHeartBeat::draw on +0x24
 * with the texture at +0x1C) and calls the active screen's render virtual (+0x14, slot 3). Always ends with GrMan
 * slot 20.
 *
 * @return false when GrMan's slot 17 returns 0, otherwise true
 */
bool cDebugFE::render()
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    if (!ps2GraphicsMan->IsRenderReady()) {
        return false;
    }
    if (drawFade() == 0) {
        cPS2GraphicsMan* graphicsMan1 = GrMan;
#if RETAIL_VTABLES
        sVEntry<void>* vt1 = (sVEntry<void>*)VPTR_OF(cGraphicsMan, graphicsMan1);
        char* this1 = (char*)graphicsMan1 + vt1[15].delta;
        sVec4_17FBF0 pos;
        float one = 1.0f;
        sVec4_17FBF0 col(one, 0.0f, 0.0f, 0.0f);
        float zeroF = 0.0f;
        pos.x = zeroF;
        pos.y = zeroF;
        pos.z = zeroF;
        ((FnP_17FBF0)vt1[15].fn)(this1, &pos);
        cPS2GraphicsMan* graphicsMan2 = GrMan;
        sVEntry<void>* vt2 = (sVEntry<void>*)VPTR_OF(cGraphicsMan, graphicsMan2);
        ((FnView_17FBF0)vt2[26].fn)((char*)graphicsMan2 + vt2[26].delta, 0, 0, zeroF, zeroF, 640.0f, 480.0f, -1.0f, one);
        cPS2GraphicsMan* graphicsMan3 = GrMan;
        sVEntry<void>* vt3 = (sVEntry<void>*)VPTR_OF(cGraphicsMan, graphicsMan3);
        ((FnP_17FBF0)vt3[34].fn)((char*)graphicsMan3 + vt3[34].delta, &t4mat_Identity);
#else
        tRGB clearColour(0.0f, 0.0f, 0.0f);
        graphicsMan1->SetScreenClearColour(clearColour);
        cPS2GraphicsMan* graphicsMan2 = GrMan;
        graphicsMan2->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, -1.0f, 1.0f, 0, 0);
        cPS2GraphicsMan* graphicsMan3 = GrMan;
        graphicsMan3->SetView1(t4mat_Identity);
#endif /* RETAIL_VTABLES */
        cPS2GraphicsMan* graphicsMan4 = GrMan;
        setB23_17FBF0(rs_17FBF0(graphicsMan4), 2);
        setB20_17FBF0(rs_17FBF0(graphicsMan4), 3);
        setB12_17FBF0(rs_17FBF0(graphicsMan4), 13);
        setB2_17FBF0(rs_17FBF0(graphicsMan4), 5);
        setB22_17FBF0(rs_17FBF0(graphicsMan4), 1);
        HeartBeat.draw(ParticleTID);
        setC5_17FBF0(rs_17FBF0(GrMan), 9);
        ActiveScreen->draw();
    }
    cPS2GraphicsMan* graphicsMan5 = GrMan;
    graphicsMan5->DrawFrame();
    return true;
}
#endif
