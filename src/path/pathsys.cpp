#include "common.h"
#include "eefpu.h"
#include "bx/math3d.h"
#include "ai/rider.h"
#include "online/privatemessage.h"
#include "path/trackpath.h"
#include "online/buddyman.h"
#include "path/aipath.h"
#include "path/basepath.h"
#include "path/pathsys.h"
#include "online/onlineevent.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "main/sectionman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "ealib/mem.h"

#ifdef SKIP_ASM
// A path segment's direction as a vector (x, y, z, 0). Returning one constructs it in the caller's result.
struct cPath::tPathHeading : tPathNode {
    tPathHeading(const tPathNode& segment)
    {
        Dir[0] = segment.Dir[0];
        Dir[1] = segment.Dir[1];
        Dir[2] = segment.Dir[2];
        Len = 0.0f;
    }
};
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_loadInjectedPaths);
#ifdef SKIP_ASM
extern "C" void cPathSys_resolvePaths(cPathSys* self);

/**
 * Installs path data that is already in memory: stores it (+0x48), marks the path file loaded (+0x4C) and parses it
 * (cPathSys_resolvePaths).
 *
 * cAI_swaploadInjectedPathFile calls it on gPaths after cPathSys_purgePaths.
 *
 * @param data  the path data
 * @return 1
 */
int cPathSys::loadInjectedPaths(char* data)
{
    Data = data;
    m_bIsFileLoaded = 1;
    resolvePaths();
    return 1;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_removeInjectedPathFile__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body).
 *
 * cAI_removeInjectedFile calls it on gPaths when a chunk with injected AI paths is unloaded.
 */
void cPathSys::removeInjectedPathFile()
{
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_loadPaths);
#ifdef SKIP_ASM
extern "C" char* FILE_loadpack(const char* name, int flags);

/**
 * Loads a path file: stores the pack (FILE_loadpack) at +0x48, marks it loaded (+0x4C) and parses it (cPathSys_resolvePaths).
 *
 * cAI_swaploadPathFile calls it on gPaths after cPathSys_purgePaths; cPathSys_appendPaths calls it when no file is loaded yet.
 *
 * @param name  the path file name
 */
void cPathSys::loadPaths(const char* name)
{
    Data = FILE_loadpack(name, 0);
    m_bIsFileLoaded = 1;
    resolvePaths();
}
#endif
//100%
INCLUDE_ASM("path/pathsys", cPathSys_isPathfileLoaded);
#ifdef SKIP_ASM
/**
 * Returns the path system's loaded flag (+0x4C).
 *
 * cPathSys_loadInjectedPaths and cPathSys_loadPaths set it.
 *
 * @return non-zero when a path file is loaded
 */
int cPathSys::isPathfileLoaded()
{
    return (m_bIsFileLoaded);
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_resolvePaths);
#ifdef SKIP_ASM
/**
 * Parses the loaded path data (+0x48) into the path system's startpoints, AI paths, track paths and checkpoints.
 *
 * Clears the startpoint, AI path and track path counts (+0x0, +0x8, +0x10), skips a header word, then runs
 * cPathSys_loadAIPaths, cPathSys_loadTrackPaths, cPathSys_loadCheckpoints and cPathSys_loadStartpoints in turn, each starting where the
 * previous one stopped. cPathSys_loadInjectedPaths and cPathSys_loadPaths call it.
 */
void cPathSys::resolvePaths()
{
    int header;
    char* cursor = Data;
    NumAIPaths = 0;
    NumTrackPaths = 0;
    NumStartpoints = 0;
    pathREAD_tInt32(&header, cursor);
    cursor += 4;
    cursor += loadAIPaths(cursor);
    cursor += loadTrackPaths(cursor);
    cursor += loadCheckpoints(cursor);
    loadStartpoints(cursor);
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_appendPaths);
#ifdef SKIP_ASM
/**
 * Loads a further path file and parses only its AI and track paths into the path system.
 *
 * Frees the current data (+0x48) when there is one; when there is none it first loads the same file with cPathSys_loadPaths,
 * whose buffer is then dropped without being freed. Then it loads the file again with FILE_loadpack, stores it at
 * +0x48, skips a header word and runs cPathSys_loadAIPaths and cPathSys_loadTrackPaths. Nothing in the C calls it.
 *
 * @param name  the path file name
 */
void cPathSys::appendPaths(const char* name)
{
    int header;
    void* old = Data;
    if (old != 0) {
        cMemMan_free(old);
    } else {
        loadPaths(name);
    }
    Data = 0;
    char* cursor = FILE_loadpack(name, 0);
    Data = cursor;
    pathREAD_tInt32(&header, cursor);
    cursor += 4;
    cursor += loadAIPaths(cursor);
    loadTrackPaths(cursor);
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_purgePaths);
#ifdef SKIP_ASM
/**
 * Frees the loaded path data of the path system.
 *
 * Deletes the arrays at +0xC and +0x14 if present and the one at +0x48 if present and owned (+0x4C), then nulls them
 * and clears +0x4C.
 */
void cPathSys::purgePaths()
{
    if (AIPaths != 0)
        cMemMan_free(AIPaths);
    AIPaths = 0;
    if (TrackPaths != 0)
        cMemMan_free(TrackPaths);
    TrackPaths = 0;
    if (Data != 0 && m_bIsFileLoaded != 0)
        cMemMan_free(Data);
    Data = 0;
    m_bIsFileLoaded = 0;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getTrackPath);
#ifdef SKIP_ASM
/**
 * Returns track path @p pathIndex: entry pathIndex (0x3C bytes each) of TrackPaths (+0x14).
 *
 * The AI stores the result as the rider's track path (+0xAB4).
 *
 * @param pathIndex  the track path index
 * @return the track path
 */
cTrackPath* cPathSys::getTrackPath(int pathIndex)
{
    return &TrackPaths[pathIndex];
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getAIPath);
#ifdef SKIP_ASM
/**
 * Returns AI path @p index: entry index (0x40 bytes each) of AIPaths (+0xC).
 *
 * The AI stores the result as the rider's AI path (+0xAB8).
 *
 * @param index  the AI path index
 * @return the AI path
 */
cAIPath* cPathSys::getAIPath(int index)
{
    return &AIPaths[index];
}
#endif


//100%
INCLUDE_ASM("path/pathsys", cPathSys_getNearResetPaths__FPv);
#ifdef SKIP_ASM
/**
 * Lists the reset paths nearest to a position.
 *
 * cPathSys_getNearAIPaths with the last argument 1. The C definition is cPathSys_getNearResetPaths_impl, bound to the
 * symbol cPathSys_getNearResetPaths__FPv by asm label because the mangled name says (void *).
 *
 * @param position  the position (On Tour pos)
 * @param out  receives the paths (On Tour pathList)
 * @param maxOut  the most paths to return (On Tour maxListLen)
 * @return the number of paths written
 */
int cPathSys::getNearResetPaths(const t4Vector& position, void** out, int maxOut)
{
    return getNearAIPaths((float*)&position, (cAIPath**)out, maxOut, true);
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getNearAIPaths);
#ifdef SKIP_ASM
/**
 * Lists the AI paths nearest to a position, those containing it first.
 *
 * Proximity of each path comes from cPath_getProximity; with @p onlyResetPaths a path whose +0x3C flag is clear gets 1e37.
 * Paths at proximity 0 (containing @p pos) are listed first; the list is then filled with the remaining nearest paths.
 * Likely bugs: the fill loop does not skip the 1e37 entries, so it can return non-reset paths and repeat paths already
 * listed when fewer suitable paths exist than requested; the proximity buffer is a fixed 200 floats with no check
 * against the path count.
 *
 * @param pos  the position
 * @param pathList  receives the paths
 * @param maxListLen  the most paths to return; clamped to the path count
 * @param onlyResetPaths  nonzero to consider only reset paths
 * @return the number of paths written
 */
int cPathSys::getNearAIPaths(float* pos, cAIPath** pathList, int maxListLen, bool onlyResetPaths)
{
    int i;
    int listLen = 0;
    float prox[200];
    if (NumAIPaths < maxListLen) {
        maxListLen = NumAIPaths;
    }
    for (i = 0; i < NumAIPaths; i++) {
        prox[i] = AIPaths[i].getProximity(pos);
        if (onlyResetPaths && AIPaths[i].IsResetPath == 0) {
            prox[i] = 1.0e37f;
        }
        if (prox[i] == 0.0f) {
            prox[i] = 1.0e37f;
            pathList[listLen++] = &AIPaths[i];
            if (listLen == maxListLen) {
                break;
            }
        }
    }
    while (listLen < maxListLen) {
        float bestProx = prox[0];
        int bestI = 0;
        for (i = 1; i < NumAIPaths; i++) {
            if (prox[i] < bestProx) {
                bestProx = prox[i];
                bestI = i;
            }
        }
        prox[bestI] = 1.0e37f;
        pathList[listLen++] = &AIPaths[bestI];
    }
    return listLen;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getNearTrackPaths);
#ifdef SKIP_ASM
static inline int minB178(int a, int b)
{
    return a < b ? a : b;
}

/**
 * Collects up to @p max track paths nearest to @p pos into @p out, nearest first, and returns how many.
 *
 * Paths whose box contains the point (cPath_getProximity gives 0) come first, in index order; the rest follow by increasing
 * cPath_getProximity distance. The paths are the 0x3C-byte entries at +0x14 (count +0x10); the distances live in a fixed
 * 52-entry stack array, so more than 52 paths would overflow it.
 *
 * @param pos  the point
 * @param out  receives the path pointers
 * @param max  the most paths to return
 * @return the number of paths written
 */
int cPathSys::getNearTrackPaths(float* pos, cTrackPath** out, int max)
{
    float dist[52];
    int n = 0;
    int want = minB178(NumTrackPaths, max);
    int i;
    for (i = 0; i < NumTrackPaths; i++) {
        dist[i] = ((cPath*)&TrackPaths[i])->getProximity(pos);
        if (dist[i] == 0.0f) {
            dist[i] = 1e37f;
            out[n++] = &TrackPaths[i];
            if (n == want) {
                break;
            }
        }
    }
    while (n < want) {
        float best = dist[0];
        int bi = 0;
        for (i = 1; i < NumTrackPaths; i++) {
            if (dist[i] < best) {
                best = dist[i];
                bi = i;
            }
        }
        dist[bi] = 1e37f;
        out[n] = &TrackPaths[bi];
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_loadTrackPaths);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }


/**
 * Loads the track paths ("TrackPaths") from the level's path data (On Tour's loadTrackPaths; this was once named
 * resolvePaths, which in On Tour is a separate void(this) function).
 *
 * @param data  the serialized data: a count, then each path
 * @return number of bytes read
 */
int cPathSys::loadTrackPaths(char* data)
{
    int count;
    cTrackPath** slot = &TrackPaths;
    char* start = data;
    pathREAD_tInt32(&count, data);
    data += 4;
    NumTrackPaths = count;
    *slot = new (operator_new(count * sizeof(cTrackPath), "TrackPaths", 0, 0)) cTrackPath[count];
    for (int i = 0; i < NumTrackPaths; i++) {
        data += TrackPaths[i].initPath(data);
    }
    return data - start;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_loadAIPaths);
#ifdef SKIP_ASM
/**
 * Loads the AI paths ("AIPaths") from the level's path data.
 *
 * @param data  the serialized data: a count, then each path
 * @return number of bytes read
 */
int cPathSys::loadAIPaths(char* data)
{
    int count;
    cAIPath** slot = &AIPaths;
    char* start = data;
    pathREAD_tInt32(&count, data);
    data += 4;
    NumAIPaths = count;
    *slot = new (operator_new(count * sizeof(cAIPath), "AIPaths", 0, 0)) cAIPath[count];
    for (int i = 0; i < NumAIPaths; i++) {
        data += AIPaths[i].initPath(data);
    }
    return data - start;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getTrackPathIndex);
#ifdef SKIP_ASM
/**
 * Returns the index of track path @p entry in the path system's track path array (+0x14, 0x3C bytes each), or -1.
 *
 * Searches the first count (+0x10) entries by address; a null @p entry or one not in the array gives -1.
 * cRiderHandler_writeToReplayFrame stores the rider's track path (+0xAB4) this way, and the read side turns the index
 * back into a pointer with cPathSys_getTrackPath.
 *
 * @param entry  the track path to look up
 * @return its index, or -1
 */
int cPathSys::getTrackPathIndex(const cTrackPath* entry) const
{
    int i;
    if (entry != 0) {
        for (i = 0; i < NumTrackPaths; i++) {
            if (&TrackPaths[i] == entry) {
                return i;
            }
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getAIPathIndex);
#ifdef SKIP_ASM
/**
 * Returns the index of AI path @p entry in the path system's AI path array (+0xC, 0x40 bytes each), or -1.
 *
 * Searches the first count (+0x8) entries by address; a null @p entry or one not in the array gives -1.
 * cRiderHandler_writeToReplayFrame stores the rider's AI path (+0xAB8) this way, and the read side turns the index back
 * into a pointer with cPathSys_getAIPath.
 *
 * @param entry  the AI path to look up
 * @return its index, or -1
 */
int cPathSys::getAIPathIndex(const cAIPath* entry) const
{
    int i;
    if (entry != 0) {
        for (i = 0; i < NumAIPaths; i++) {
            if (&AIPaths[i] == entry) {
                return i;
            }
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_isStartpoint);
#ifdef SKIP_ASM
/**
 * Reports whether the path data has a startpoint of a given type and id.
 *
 * Scans the startpoints (count and 0x28-byte entries) for one whose type (+0x4) equals @p type and id (+0x0) equals
 * @p startpointId. The map screen uses it with kPATH_START_Session to list the track's sessions.
 *
 * @param type  the startpoint type (tPathStartType)
 * @param startpointId  the startpoint id (a session or rider index)
 * @return true if such a startpoint exists
 */
bool cPathSys::isStartpoint(tPathStartType type, int startpointId) const
{
    int i;
    int count = NumStartpoints;
    for (i = 0; i < count; i++) {
        if (Startpoints[i].Type == type && Startpoints[i].Arg == startpointId) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getStartpoint);
#ifdef SKIP_ASM
struct sPathEntry {
    int id;                 // 0x0
    int type;               // 0x4
    char pad_0x8[0x20];
};

struct sPathEntryList {
    int count;              // 0x0
    sPathEntry* entries;    // 0x4
};

/**
 * Finds a startpoint by type and id, falling back to the first startpoint.
 *
 * Returns the first 0x28-byte entry whose type (+0x4) and id (+0x0) match; when none matches it returns entry 0, or
 * null if there are no startpoints at all, so callers always get a position when any exists. Used to place riders
 * (cRider_putAtStartpoint, cRider_GetNISEndPosition) and by the map screen.
 *
 * @param list  the path system (the startpoint count +0x0 and array +0x4 come first)
 * @param type  the startpoint type (On Tour tPathStartType: 1 and 2 are used)
 * @param id    the startpoint id
 * @return the matching startpoint, else the first one, else null
 */
extern "C" sPathEntry* cPathSys_getStartpoint(sPathEntryList* list, int type, int id)
{
    int i;
    for (i = 0; i < list->count; i++) {
        if (list->entries[i].type == type && list->entries[i].id == id) {
            return &list->entries[i];
        }
    }
    if (list->count > 0) {
        return list->entries;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getStartpointByIndex);
#ifdef SKIP_ASM
/**
 * Returns startpoint @p index of the path system (0x28-byte records at +0x4), or 0 when out of range.
 *
 * Returns 0 when the startpoint count (+0x0) is not positive, or @p index is negative or not below it.
 *
 * @param index  the startpoint index
 * @return the startpoint, or 0
 */
tPathStartpoint* cPathSys::getStartpointByIndex(int index)
{
    int temp_2;

    temp_2 = NumStartpoints;
    if ((temp_2 <= 0) || (index >= temp_2) || (index < 0)) {
        return 0;
    }
    return &Startpoints[index];
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_getNearestSessionPoint);
#ifdef SKIP_ASM
struct sPathVec3 {
    float x, y, z;
    sPathVec3() {}
    sPathVec3(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
};

static inline sPathVec3 operator-(const sPathVec3& a, const sPathVec3& b)
{
    return sPathVec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

struct sPathNearEntry {
    int id;             // 0x0
    int type;           // 0x4
    sPathVec3 pos;      // 0x8
    char pad_0x14[0x14];
};

struct sPathNearList {
    int count;                  // 0x0
    sPathNearEntry* entries;    // 0x4
};


static inline float pathLen(const sPathVec3& v)
{
    return SqrtF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/**
 * Finds the session startpoint nearest a position, for the map screen's initial selection.
 *
 * Among the startpoints of type kPATH_START_Session with a non-zero id, keeps those that the mission interface (BE
 * interface 10, cBEMissionInterface_isSessionPoint) accepts for the current location (the section manager's +0x1BC) and
 * returns the id of the closest one; the search starts at a distance of 1e7. Returns -1 when none qualifies.
 *
 * @param list  the path system (the startpoint count +0x0 and array +0x4 come first)
 * @param pos   the position to measure from (the rider's)
 * @return the nearest session point's id, or -1
 */
extern "C" int cPathSys_getNearestSessionPoint(sPathNearList* list, sPathVec3* pos)
{
    int i;
    float best = 10000000.0f;
    int bestId = -1;
    for (i = 0; i < list->count; i++) {
        if (list->entries[i].type == kPATH_START_Session && list->entries[i].id != 0) {
            if (((cBEMissionInterface*)cBE::getBE()->getInterface(10))->isSessionPoint(list->entries[i].id,
                    SSXApp->Game->SectionMan->mBELocationID) != 0) {
                sPathVec3 difference = list->entries[i].pos - *pos;
                float dist = pathLen(difference);
                if (dist < best) {
                    best = dist;
                    bestId = list->entries[i].id;
                }
            }
        }
    }
    return bestId;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_loadCheckpoints);
#ifdef SKIP_ASM
/**
 * Reads the path file's checkpoint table into the path system's checkpoint list (+0x18, 8 bytes each).
 *
 * Reads the count, then per checkpoint a float into the second word (On Tour DistanceLeft) with pathREAD_float and an
 * int into the first (On Tour TimeBonusSec) with pathREAD_tInt32. cPathSys_resolvePaths calls it after the AI and track
 * paths. Likely bug: the count is not limited to the list's 6 slots (On Tour skips entries past 6), so a larger count
 * would write over the data pointer at +0x48 and beyond.
 *
 * @param cursor  the file data at the checkpoint count
 * @return the number of bytes consumed
 */
int cPathSys::loadCheckpoints(char* cursor)
{
    int count;
    char* start = cursor;
    pathREAD_tInt32(&count, cursor);
    cursor += 4;
    for (int i = 0; i < count; i++) {
        pathREAD_float(&CheckpointList[i].DistanceLeft, cursor);
        cursor += 4;
        pathREAD_tInt32(&CheckpointList[i].TimeBonusSec, cursor);
        cursor += 4;
    }
    return cursor - start;
}
#endif

//100%
INCLUDE_ASM("path/pathsys", cPathSys_loadStartpoints);
#ifdef SKIP_ASM
/**
 * Reads the path file's startpoints in place: points the startpoint array (+0x4) into the file and fills each record.
 *
 * Reads the count into +0x0, then for each 0x28-byte startpoint its arg (+0x0), a type code, its position (+0x8) and
 * direction (+0x14) with pathREAD_t3Vector, and an AI path index and a track path index. The type (+0x4) becomes the
 * position of the code in kPathStartToUID {-1, 0, 1} (else 0), and the indices become pointers into the AI path array
 * (+0xC, 0x40 bytes each; stored at +0x24) and the track path array (+0x14, 0x3C bytes each; stored at +0x20), so it
 * must run after those are loaded. cPathSys_resolvePaths calls it last.
 *
 * @param cursor  the file data at the startpoint count
 * @return the number of bytes consumed
 */
int cPathSys::loadStartpoints(char* cursor)
{
    int fileWord;
    int aiPathIndex;
    int trackPathIndex;
    char* start = cursor;
    pathREAD_tInt32(&fileWord, cursor);
    cursor += 4;
    Startpoints = (tPathStartpoint*)cursor;
    NumStartpoints = fileWord;
    for (int i = 0; i < NumStartpoints; i++) {
        pathREAD_tInt32(&Startpoints[i].Arg, cursor);
        cursor += 4;
        pathREAD_tInt32(&fileWord, cursor);
        cursor += 4;
        pathREAD_t3Vector(((char*)&Startpoints[i].Pos), cursor);
        cursor += 0xC;
        pathREAD_t3Vector(((char*)&Startpoints[i].Dir), cursor);
        cursor += 0xC;
        pathREAD_tInt32(&aiPathIndex, cursor);
        cursor += 4;
        pathREAD_tInt32(&trackPathIndex, cursor);
        cursor += 4;
        Startpoints[i].Type = 0;
        for (int j = 0; j < 3; j++) {
            if (kPathStartToUID[j] == fileWord) {
                Startpoints[i].Type = j;
                break;
            }
        }
        Startpoints[i].InitAIPath = &AIPaths[aiPathIndex];
        Startpoints[i].InitTrackPath = &TrackPaths[trackPathIndex];
    }
    return cursor - start;
}
#endif


//100%
INCLUDE_ASM("path/pathsys", pathREAD_t3Vector);
#ifdef SKIP_ASM
/**
 * Copies a 12-byte vector (three floats) from the path file at @p src to @p dst, unless they are the same address.
 *
 * Used by cPathSys_loadStartpoints for startpoint positions and directions and by the path readers for nodes and bounds.
 *
 * @param dst  the destination vector
 * @param src  the file data
 */
extern "C" void pathREAD_t3Vector(void* dst, void* src)
{
    if (dst != src) {
        MEM_copy(dst, src, 0xc);
    }
}
#endif

//100%
INCLUDE_ASM("path/pathsys", pathREAD_tInt32);
#ifdef SKIP_ASM
/**
 * Reads one 32-bit integer from (possibly unaligned) path data.
 *
 * Copies 4 bytes from @p src to @p dst with MEM_copy, skipping the copy when they are the same address. The path
 * loaders use it for counts and ids.
 *
 * @param dst  where to store the integer (On Tour dest)
 * @param src  the serialized data
 */
extern "C" void pathREAD_tInt32(void* dst, void* src)
{
    if (dst != src) {
        MEM_copy(dst, src, 0x4);
    }
}
#endif

//100%
INCLUDE_ASM("path/pathsys", pathREAD_float);
#ifdef SKIP_ASM
/**
 * Copies a 4-byte float from the path file at @p src to @p dst, unless they are the same address.
 *
 * Used for float fields of the path data (cTrackPath_populateData's base distance at +0x38, cPathSys_loadCheckpoints's
 * checkpoint distances).
 *
 * @param dst  the destination float
 * @param src  the file data
 */
extern "C" void pathREAD_float(void* dst, void* src)
{
    if (dst != src) {
        MEM_copy(dst, src, 0x4);
    }
}
#endif

//100%
INCLUDE_ASM("path/pathsys", func_0026BAA8);
#ifdef SKIP_ASM
/**
 * Returns its first argument and ignores the rest.
 *
 * A variadic do-nothing: it only spills the remaining argument registers (a1-a7, f12-f18) into its frame. Nothing in
 * the build calls it.
 *
 * @return @p self
 */
extern "C" void* func_0026BAA8(void* self, ...)
{
    return self;
}
#endif
