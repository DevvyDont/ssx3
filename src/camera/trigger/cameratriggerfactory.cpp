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

//100%
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_testWCBAMStartLocation);
#ifdef SKIP_ASM
/**
 * Tells whether a location can be a World Championship backcountry (WC BAM) start location.
 *
 * True when cBENewRaceInterface_getLocationType (On Tour cBENewRaceInterface::getLocationType) on the new-race interface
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_getNextWCBAMStartLocation);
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_getPrevWCBAMStartLocation);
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_legalTrackMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// PORT: the unit also declares this with a pointer third argument; defined under an asm label with its real type
/**
 * Tells whether a location may be raced in a game mode (debug menu track picker).
 *
 * Out-of-range @p idx gives 0. Otherwise the entry's location id (locationID) must fall in the mode's peak range:
 * mode 0 ids 0..4, 1 ids 5..7, 2 ids 8..10, 3 ids 11..13, 5 and 6 ids 14..16; mode 4 accepts any location for
 * which cBENewRaceInterface_getLocationType (On Tour cBENewRaceInterface::getLocationType) returns 0. Other modes give 0.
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_getNextLocation);
#ifdef SKIP_ASM
extern "C" bool cTrackFileMan_legalTrackMode(int* self, int i, void* key);

/**
 * Finds the next location after @p start that is legal for a game mode, wrapping around.
 *
 * Tries each index once, starting at (@p start + 1) mod NumLocations, with cTrackFileMan_legalTrackMode.
 *
 * @param start  the current location index
 * @param key    the game mode (On Tour eBEGameMode)
 * @return the next legal location index, or -1 when none is legal
 */
// Circular search: first index after `start` for which cTrackFileMan_legalTrackMode matches.
int cTrackFileMan::getNextLocation(int start, void* key)
{
    int n;
    int i = (start + 1) % (this)->NumLocations;
    for (n = 0; n < (this)->NumLocations; n++) {
        if (cTrackFileMan_legalTrackMode(((int*)this), i, key))
            return i;
        i = (i + 1) % (this)->NumLocations;
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_getPrevLocation);
#ifdef SKIP_ASM
/**
 * Finds the previous location before @p start that is legal for a game mode, wrapping around.
 *
 * Tries each index once, starting at (@p start + NumLocations - 1) mod NumLocations, with cTrackFileMan_legalTrackMode.
 *
 * @param start  the current location index
 * @param key    the game mode (On Tour eBEGameMode)
 * @return the previous legal location index, or -1 when none is legal
 */
// Circular search backwards: first index before `start` for which cTrackFileMan_legalTrackMode matches.
int cTrackFileMan::getPrevLocation(int start, void* key)
{
    int n;
    int i = (start + (this)->NumLocations - 1) % (this)->NumLocations;
    for (n = 0; n < (this)->NumLocations; n++) {
        if (cTrackFileMan_legalTrackMode(((int*)this), i, key))
            return i;
        i = (i + (this)->NumLocations - 1) % (this)->NumLocations;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_scanTrackIndex);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" void* FILE_loadsizez(const char* name, int* size, int align);




/**
 * Adds the track files named in a text index file to the location table, skipping duplicates and files not on disc.
 *
 * Loads @p file whole (FILE_loadsizez, 0x100 alignment) and splits it into names: whitespace separates them, a leading
 * quote and a trailing quote are skipped, a name runs over letters, digits and "_.-/", a "\" or ":" restarts it
 * (dropping any path), and everything from the first "." on is dropped. For each non-empty name, made into a cBXString
 * (cBXString_cBXString3), cTrackFileMan_checkLocation is asked with the name as both location file and big file; when it says yes the name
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_scanLocations);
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
 * cTrackFileMan_checkLocation1 (On Tour checkLocation) which of the 0x16 location files (cBENewRaceInterface_getLocationFile)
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_checkLocation);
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
 * Called by cTrackFileMan_scanTrackIndex.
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cTrackFileMan_checkLocation1);
#ifdef SKIP_ASM
struct cBXString;


/**
 * Checks which of several track sections exist in a big file, unless all of them are already in the location table.
 *
 * If every one of the @p n names is already listed with BigFile == @p tag (strcasecmp), returns 0 without touching the
 * disc. Otherwise opens "data/worlds/<tag>.big" (cBigFile flags 0x100) and lets isValidMap set each name's found
 * flag from the "data/worlds/<tag>" section table; when none is found it returns 0. Names that are found but already
 * listed get their flag cleared again. Called by cTrackFileMan_scanLocations with the 22 built-in location files and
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cBackgroundMan_cBackgroundMan__FPv);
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", _$_14cBackgroundMan);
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
INCLUDE_ASM("camera/trigger/cameratriggerfactory", cBackgroundMan_setActiveImage);
#ifdef SKIP_ASM
/**
 * Selects which background image to show.
 *
 * Sets the active image (+0x8) to @p i when 0 <= @p i < the image count (+0x4), otherwise to -1 (none). Called from
 * main/loadscreens.cpp.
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
