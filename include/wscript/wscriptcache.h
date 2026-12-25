#ifndef WSCRIPT_WSCRIPTCACHE_H
#define WSCRIPT_WSCRIPTCACHE_H

// cWScriptCache: the world's per-section Luno script cache (cWorld::m_pWScriptCache; cWorld::cWorld allocates it as
// cWScriptCache::cWScriptCache(cMemMan_alloc(0x10, "cWScriptCache"), this)). Methods in world/wscriptcache.
// Size 0x10 [R] (the retail allocation; On Tour's is the same). A FLAT layout, like main/game.h: member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
// the comment).

#include "layout.h"
#include "bx/memory.h"

struct cBXString;

struct cWorld;
struct tCollideRecord;          // world/worldrecords.h
struct tWScriptGlobalData;      // [O] 4 bytes (not laid out)
struct tWScriptProcessData;     // [O] 0x40 (laid out below; resolve's view sRec40_CCD8)
struct tWScriptTaskData;        // [O] 0x38 (laid out below)

// One instance's event scripts in a section's script file (On Tour tWScriptInstanceData, 0x18).
// A world-script process's data in the resolved script file (On Tour struct tWScriptProcessData, 0x40; same offsets;
// the base of tWScriptMissionData, 0x54). [O] On Tour's cWScriptProcess(cWScriptMan*, unsigned int sectionId, const
// tWScriptProcessData* data); [U] cWScriptProcess_cWScriptProcess (src/wscript/wscriptprocess.cpp, view sDef_307598):
// ProcessId -> ProcessId, NumTasks -> NumTasks and the Tasks new[] count, the 0x38-byte task records at TaskData to
// cWScriptTask_initTask, the script ids through cWScriptMan_getScriptCode.
struct tWScriptProcessData {
    unsigned int ProcessId;         // 0x00 [O]; [U] -> cWScriptProcess::ProcessId
    int NumTasks;                   // 0x04 [O]; [U] -> NumTasks; the new[] count
    union {                         // 0x08 [O] On Tour's anonymous union { TaskData, TaskDataOff } (its member names
                                    //      from the DWARF entry's children)
        tWScriptTaskData* TaskData; // [O]; [U] the NumTasks task records (0x38 each) handed to cWScriptTask_initTask
        int TaskDataOff;            // [O] the file offset the load turns into TaskData
    };
    unsigned int ProcessScriptId[3]; // 0x0C [O] tResourceID[3]; [U] -> ProcessScriptCode[i] (getScriptCode)
    unsigned int EventScriptId[10]; // 0x18 [O] tResourceID[10]; [U] -> EventScriptCode[j] (getScriptCode)
};

CHECK_OFFSET(tWScriptProcessData, ProcessId, 0x00);
CHECK_OFFSET(tWScriptProcessData, NumTasks, 0x04);
CHECK_OFFSET(tWScriptProcessData, TaskData, 0x08);
CHECK_OFFSET(tWScriptProcessData, ProcessScriptId, 0x0C);
CHECK_OFFSET(tWScriptProcessData, EventScriptId, 0x18);
CHECK_SIZE(tWScriptProcessData, 0x40);

// A world-script task's data in the resolved script file (On Tour struct tWScriptTaskData, 0x38; same offsets).
// [U] tWScriptProcessData::TaskData points at NumTasks of them; cWScriptTask::initTask copies TaskId and turns each
// script id into its script code (cWScriptProcess_getScriptCode).
struct tWScriptTaskData {
    unsigned int TaskId;            // 0x00 [O]; [U] -> cWScriptTask::TaskId
    unsigned int TaskScriptId[3];   // 0x04 [O] tResourceID[3]; [U] -> TaskScriptCode[i]
    unsigned int EventScriptId[10]; // 0x10 [O] tResourceID[10]; [U] -> EventScriptCode[j]
};

CHECK_OFFSET(tWScriptTaskData, TaskId, 0x00);
CHECK_OFFSET(tWScriptTaskData, TaskScriptId, 0x04);
CHECK_OFFSET(tWScriptTaskData, EventScriptId, 0x10);
CHECK_SIZE(tWScriptTaskData, 0x38);

// A world-script mission's data (On Tour tWScriptMissionData, 0x54: a tWScriptProcessData plus the mission's script
// ids and scope). [O] the name, base and size; [U] cWorld::getMissionScripts returns a section's records and
// cWScriptMan_setupMissions steps them 0x54 apart; cWScriptMission_cWScriptMission (src/wscript/wscriptmission.cpp)
// reads the
// members below; resolve's view sRec54_CCD8.
struct tWScriptMissionData : tWScriptProcessData {
    unsigned int MissionScriptId[4]; // 0x40 (name ours, after ProcessScriptId) [U] tResourceID: the mission ctor
                                    //      passes each to cWScriptMan_getScriptCode for MissionScriptCode[i]
    int Scope;                      // 0x50 (name as cWScriptMission::Scope) [U] the mission ctor copies it there
};

CHECK_OFFSET(tWScriptMissionData, MissionScriptId, 0x40);
CHECK_OFFSET(tWScriptMissionData, Scope, 0x50);
CHECK_SIZE(tWScriptMissionData, 0x54);

// An instance's event script (tWScriptInstanceData::EventScriptId's index, getWScriptHeaderId's entry; names ours).
// [U] cWScriptMan's doOnInitScript, doOnFocusScript, doOnCollideScript, doOnLoseFocusScript, doOnExpireScript and
// doOnFrameUpdateScript run entries 0-5.
enum eWScriptInstanceScript {
    kInstScript_Init = 0,
    kInstScript_Focus = 1,
    kInstScript_Collide = 2,
    kInstScript_LoseFocus = 3,
    kInstScript_Expire = 4,
    kInstScript_FrameUpdate = 5
};

struct tWScriptInstanceData {
    unsigned int EventScriptId[6];  // 0x00 [O] tResourceID[6]; [U] cWScriptCacheEntry_getWScriptHeaderId returns
                                    //      InstanceScriptData[slot].EventScriptId[entry] (0x18 stride)
};

CHECK_OFFSET(tWScriptInstanceData, EventScriptId, 0x00);
CHECK_SIZE(tWScriptInstanceData, 0x18);

// One entry of the script file's script table (On Tour tWScriptScriptHeader, 4 bytes; its member's name is lost).
// [U] cWScriptCacheEntry_resolve adds the file's base to each entry (a file offset, then a pointer);
// cWScriptCacheEntry_getWScriptScript returns entry i as the script's code.
struct tWScriptScriptHeader {
    int ScriptCode;                 // 0x0 (name ours) [U] the script's code: an offset in the file until resolve
};

CHECK_OFFSET(tWScriptScriptHeader, ScriptCode, 0x0);
CHECK_SIZE(tWScriptScriptHeader, 0x4);

// One spline's script settings (On Tour tSplineData, 4 bytes).
struct tSplineData {
    short Flags;                    // 0x0 [O]; [U] cWScriptCacheEntry_resolve builds the spline record's m_iFlags
                                    //      from it
    short SurfaceType;              // 0x2 [O]; [U] resolve stores it (sign-extended) in the spline's m_eSurfaceType
};

CHECK_OFFSET(tSplineData, Flags, 0x0);
CHECK_OFFSET(tSplineData, SurfaceType, 0x2);
CHECK_SIZE(tSplineData, 0x4);

// A collision-handle table entry (On Tour tCollideRecordHandle, 2 bytes): an index into CollideRecordEntryTable.
struct tCollideRecordHandle {
    unsigned short RecordHandle;    // 0x0 [O]; [U] resolve reads CollideHandleTable[i] (lhu) to pick the record
};

CHECK_SIZE(tCollideRecordHandle, 0x2);

// A collide-record table entry (On Tour union tCollideRecordEntry, 4 bytes): an offset from CollideRecords in the
// file, a pointer after cWScriptCacheEntry_resolve.
union tCollideRecordEntry {
    tCollideRecord* Record;         // [O]; [U] resolve stores CollideRecords + offset; the handle loop reads it
    int RecordOffset;               // [O]; [U] the offset before the fix-up
};

CHECK_SIZE(tCollideRecordEntry, 0x4);

// A world section's script file (On Tour tScriptFileHeader, 0x5C): the header of the "WScriptFile" buffer that
// cWScriptCacheEntry::mpScriptHeader points at. The pointer members are offsets from the header in the file;
// cWScriptCacheEntry_resolve turns the ten of them into pointers once the cookie and the world checksum match. Union
// member names from the prx DIEs (types.json drops them).
struct tScriptFileHeader {
    // The file's cookie halfword (name ours). [U] cWScriptCacheEntry_resolve drops a file whose first halfword differs.
    enum { kCookie = 0x1000 };
    char Cookie[4];                 // 0x00 [O]; [U] resolve checks the first halfword against kCookie (0x1000)
    char unk_004[0x8];              // 0x04 [O] char Coldfusion[4], char ScriptCookie[4]
    int WorldCheckSum;              // 0x0C [O]; [U] resolve compares it with the world data header's m_uiCheckSum
    int NumGlobalScriptData;        // 0x10 [O]; [U] the cache's global-script count getter returns it
    union {
        tWScriptGlobalData* GlobalScriptData; // 0x14 [O]; [U] resolve fixes it up; the global-table getter returns it
        int GlobalScriptDataOff;    // 0x14 [O]
    };
    int unk_018;                    // 0x18 [O] NumInstanceScriptData
    union {
        tWScriptInstanceData* InstanceScriptData; // 0x1C [O]; [U] resolve fixes it up; getWScriptHeaderId indexes it
        int InstanceScriptDataOff;  // 0x1C [O]
    };
    int NumMissionScriptData;       // 0x20 [O]; [U] resolve's mission loop bound
    union {
        tWScriptMissionData* MissionScriptData; // 0x24 [O]; [U] resolve fixes it up and walks it (0x54 each)
        int MissionScriptDataOff;   // 0x24 [O]
    };
    int NumProcessScriptData;       // 0x28 [O]; [U] resolve's process loop bound; the cache's process-count getter
    union {
        tWScriptProcessData* ProcessScriptData; // 0x2C [O]; [U] resolve fixes it up and walks it (0x40 each)
        int ProcessScriptDataOff;   // 0x2C [O]
    };
    int unk_030;                    // 0x30 [O] NumTaskScriptData
    union {
        tWScriptTaskData* TaskScriptData; // 0x34 [O]; [U] resolve fixes it up
        int TaskScriptDataOff;      // 0x34 [O]
    };
    int NumWScriptScriptHeaders;    // 0x38 [O]; [U] resolve's script-header loop bound
    union {
        tWScriptScriptHeader* WScriptScriptHeaders; // 0x3C [O]; [U] resolve fixes up the table and each entry; the
                                    //      cache's script getter indexes it
        int WScriptScriptHeadersOff; // 0x3C [O]
    };
    union {
        tCollideRecord* CollideRecords; // 0x40 [O]; [U] resolve fixes it up; the entry table's offsets are from it
        int CollideRecordsOff;      // 0x40 [O]
    };
    int NumCollideHandleTable;      // 0x44 [O]; [U] resolve's handle loop bound
    union {
        tCollideRecordHandle* CollideHandleTable; // 0x48 [O]; [U] resolve fixes it up and reads the handles
        int CollideHandleTableOff;  // 0x48 [O]
    };
    int NumCollideRecords;          // 0x4C [O]; [U] resolve's entry loops
    union {
        tCollideRecordEntry* CollideRecordEntryTable; // 0x50 [O]; [U] resolve fixes it up, then each entry
        int CollideRecordEntryTableOff; // 0x50 [O]
    };
    int NumSplineData;              // 0x54 [O]; [U] resolve's spline loop bound
    union {
        tSplineData* SplineData;    // 0x58 [O]; [U] resolve fixes it up and reads one per spline
        int SplineDataOff;          // 0x58 [O]
    };
};

CHECK_OFFSET(tScriptFileHeader, Cookie, 0x00);
CHECK_OFFSET(tScriptFileHeader, unk_004, 0x04);
CHECK_OFFSET(tScriptFileHeader, WorldCheckSum, 0x0C);
CHECK_OFFSET(tScriptFileHeader, NumGlobalScriptData, 0x10);
CHECK_OFFSET(tScriptFileHeader, GlobalScriptData, 0x14);
CHECK_OFFSET(tScriptFileHeader, unk_018, 0x18);
CHECK_OFFSET(tScriptFileHeader, InstanceScriptData, 0x1C);
CHECK_OFFSET(tScriptFileHeader, NumMissionScriptData, 0x20);
CHECK_OFFSET(tScriptFileHeader, MissionScriptData, 0x24);
CHECK_OFFSET(tScriptFileHeader, NumProcessScriptData, 0x28);
CHECK_OFFSET(tScriptFileHeader, ProcessScriptData, 0x2C);
CHECK_OFFSET(tScriptFileHeader, unk_030, 0x30);
CHECK_OFFSET(tScriptFileHeader, TaskScriptData, 0x34);
CHECK_OFFSET(tScriptFileHeader, NumWScriptScriptHeaders, 0x38);
CHECK_OFFSET(tScriptFileHeader, WScriptScriptHeaders, 0x3C);
CHECK_OFFSET(tScriptFileHeader, CollideRecords, 0x40);
CHECK_OFFSET(tScriptFileHeader, NumCollideHandleTable, 0x44);
CHECK_OFFSET(tScriptFileHeader, CollideHandleTable, 0x48);
CHECK_OFFSET(tScriptFileHeader, NumCollideRecords, 0x4C);
CHECK_OFFSET(tScriptFileHeader, CollideRecordEntryTable, 0x50);
CHECK_OFFSET(tScriptFileHeader, NumSplineData, 0x54);
CHECK_OFFSET(tScriptFileHeader, SplineData, 0x58);
CHECK_SIZE(tScriptFileHeader, 0x5C);

// One world section's cached script (cWScriptCache::mpCache, one per section). Size 0xC [R]: cWScriptCache_init
// allocates the array with a 0xC stride (behind a 0x10-byte count header) and constructs each entry
// (cWScriptCacheEntry_cWScriptCacheEntry: mState 0, mAsyncHandle -1, no header). Member names are EA's ([O]); every
// retail access through `this` in its 13 methods falls on a member start.
struct tInstanceRecord;

// A cached section script's state (cWScriptCacheEntry::mState; names ours). [R] the ctor stores 0; [U]
// cWScriptCacheEntry_load stores 1 (loading), or 2 when the async load could not start; resolve stores 3 once the file
// is fixed up (or there is none); cWScriptMan's isFocusInstance / upFocusScript want 3, rebuildGlobalTables 2 or more.
enum eWScriptCacheState {
    kWSCacheState_Empty = 0,
    kWSCacheState_Loading = 1,
    kWSCacheState_Loaded = 2,
    kWSCacheState_Ready = 3
};


struct cWScriptCacheEntry {
    short mState;                   // 0x000 [O] eWScriptCacheState; [R] ctor 0
    short mStreamed;                // 0x002 [O]; [R] ctor 0
    int mAsyncHandle;               // 0x004 [O]; [R] ctor -1
    tScriptFileHeader* mpScriptHeader; // 0x008 [O]; [R] ctor 0

    // Methods bound to their retail symbols by asm labels.
    void load1(int index, int value) __asm__("cWScriptCacheEntry_load1");
    void resolve(cWorld* world, unsigned int index) __asm__("cWScriptCacheEntry_resolve");
    unsigned int getWScriptHeaderId(const tInstanceRecord* inst, int entry) const
        __asm__("cWScriptCacheEntry_getWScriptHeaderId");
    int getWScriptScript(unsigned int i) const __asm__("cWScriptCacheEntry_getWScriptScript");
    int getNumGlobalScripts() const __asm__("cWScriptCacheEntry_getNumGlobalScripts");
    int getGlobalScripts() const __asm__("cWScriptCacheEntry_getGlobalScripts");
    int getNumProcessScripts() const __asm__("cWScriptCacheEntry_getNumProcessScripts");
    int getProcessScripts() const __asm__("cWScriptCacheEntry_getProcessScripts");
    int getNumMissionScripts() const __asm__("cWScriptCacheEntry_getNumMissionScripts");
    int getMissionScripts() const __asm__("cWScriptCacheEntry_getMissionScripts");
    void load(const cBXString& fileName) __asm__("cWScriptCacheEntry_load");
    void unload() __asm__("cWScriptCacheEntry_unload");

    // Constructor (bound to its retail symbol) / destructor (g++ 2.95 names it _$_<n>cX).
    cWScriptCacheEntry() __asm__("cWScriptCacheEntry_cWScriptCacheEntry__FPv");
    ~cWScriptCacheEntry();
    static void operator delete(void* p) { operator_delete((int*)p); }
    // [R] cWScriptCache_init allocates the entries with operator_new__FUi (size, tag, flags, d), behind an array
    // cookie 0x10 bytes before them; delete[] frees the block with cMemMan_free.
    static void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
    static void operator delete[](void* p) { cMemMan_free(p); }
};

CHECK_OFFSET(cWScriptCacheEntry, mAsyncHandle, 0x004);
CHECK_OFFSET(cWScriptCacheEntry, mpScriptHeader, 0x008);
CHECK_SIZE(cWScriptCacheEntry, 0xC);


struct cWScriptCache {
    cWorld* mpWorld;                // 0x000 [O]
    cWScriptCacheEntry* mpCache;    // 0x004 [O]
    unsigned int mNumSections;      // 0x008 [O]
    int mNumLoading;                // 0x00C [O]

    bool isLoaded(unsigned int sectionId) const
    {
        return mpCache[sectionId].mState >= kWSCacheState_Loaded && mpCache[sectionId].mpScriptHeader != 0;
    }

    // Methods bound to their retail symbols by asm labels.
    void init(int count) __asm__("cWScriptCache_init");
    void update() __asm__("cWScriptCache_update");
    void load(unsigned int index, const cBXString& fileName) __asm__("cWScriptCache_load");
    void load1(int index, int value) __asm__("cWScriptCache_load1");
    tScriptFileHeader* getScriptBase(unsigned int sectionId) const __asm__("cWScriptCache_getScriptBase");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cWScriptCache(cWorld* world);
    ~cWScriptCache();
    static void operator delete(void* p) { operator_delete((int*)p); }

    static int mpWScriptCache __asm__("cWScriptCache_mpWScriptCache");
};

CHECK_OFFSET(cWScriptCache, mpWorld, 0x000);
CHECK_OFFSET(cWScriptCache, mpCache, 0x004);
CHECK_OFFSET(cWScriptCache, mNumSections, 0x008);
CHECK_OFFSET(cWScriptCache, mNumLoading, 0x00C);
CHECK_SIZE(cWScriptCache, 0x10);

extern "C" void cWScriptCacheEntry_update(void* self_);

#endif
