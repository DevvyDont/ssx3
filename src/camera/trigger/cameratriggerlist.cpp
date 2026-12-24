#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "scripter/scriptentitycam.h"
#include "camera/script/scriptalgorithms.h"
#include "camera/script/scriptcontroller.h"
#include "camera/camera.h"
#include "scripter/scriptobjcamera.h"
#include "camera/trigger/cameratriggerlist.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "units.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "camera/trigger/cameratriggeractions.h"
#include "bx/bx.h"
#include "camera/trigger/cameratriggerman.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "camera/trigger/triggeralgorithms.h"

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketFOV);
#ifdef SKIP_ASM
static inline float Clamp_0016BC88(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Clamps a field of view to [5, 80] (degrees) in place.
 *
 * @param fov  the value to clamp
 */
extern "C" void BracketFOV(float* fov)
{
    *fov = Clamp_0016BC88(*fov, 5.0f, 80.0f);
}
#endif
//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketLeadDist);
#ifdef SKIP_ASM
static inline float Clamp_0016BCB8(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Clamps a lead value to [-3000, 3000] in place.
 *
 * @param lead  the value to clamp
 */
extern "C" void BracketLeadDist(float* lead)
{
    *lead = Clamp_0016BCB8(*lead, -3000.0f, 3000.0f);
}
#endif
//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketHeadingRadians);
#ifdef SKIP_ASM
/**
 * Wraps an angle in radians into [-pi, pi) in place (subtracts the nearest multiple of 2 pi, rounding halves up).
 *
 * @param angle  the angle to wrap
 */
extern "C" void BracketHeadingRadians(float* angle)
{
    float radians = *angle;
    float n = FloorF(radians * (1.0f / 6.2831855f) + 0.5f);
    *angle = radians - n * 6.2831855f;
}
#endif
//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketPitchRadians);
#ifdef SKIP_ASM
static inline float Clamp_BD30(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

static inline float Wrap_BD30(float a)
{
    float n = FloorF(a * (1.0f / 6.2831855f) + 0.5f);
    return a - n * 6.2831855f;
}

/**
 * Wraps an angle in radians into [-pi, pi) and then clamps it to [-pi / 2, pi / 2], in place.
 *
 * @param angle  the angle to limit
 */
extern "C" void BracketPitchRadians(float* angle)
{
    float w = Wrap_BD30(*angle);
    *angle = w;
    *angle = Clamp_BD30(w, -1.5707964f, 1.5707964f);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketHeading);
#ifdef SKIP_ASM
/**
 * Wraps an angle in degrees into [-180, 180) in place (converts to radians, BracketHeadingRadians, converts back).
 *
 * @param angle  the angle to wrap
 */
extern "C" void BracketHeading(float* angle)
{
    float radians = deg2rad(*angle);
    BracketHeadingRadians(&radians);
    *angle = radians * 57.295776f;
}
#endif
//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketPitch);
#ifdef SKIP_ASM
/**
 * Wraps an angle in degrees into [-180, 180) and clamps it to [-90, 90], in place (through radians and
 * BracketPitchRadians).
 *
 * @param angle  the angle to limit
 */
extern "C" void BracketPitch(float* angle)
{
    float radians = deg2rad(*angle);
    BracketPitchRadians(&radians);
    *angle = radians * 57.295776f;
}
#endif
//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketRoll);
#ifdef SKIP_ASM
static inline float Clamp_0016BE30(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Clamps an angle in degrees to [-180, 180] in place.
 *
 * @param angle  the value to clamp
 */
extern "C" void BracketRoll(float* angle)
{
    *angle = Clamp_0016BE30(*angle, -180.0f, 180.0f);
}
#endif
//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketJitterFocus);
#ifdef SKIP_ASM
static inline float Clamp_0016BE60(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Clamps a jitter value to [0, 10] in place.
 *
 * @param jitter  the value to clamp
 */
extern "C" void BracketJitterFocus(float* jitter)
{
    *jitter = Clamp_0016BE60(*jitter, 0.0f, 10.0f);
}
#endif
//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketJitterRoll);
#ifdef SKIP_ASM
static inline float Clamp_0016BE90(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Clamps a jitter value to [0, 30] in place.
 *
 * @param jitter  the value to clamp
 */
extern "C" void BracketJitterRoll(float* jitter)
{
    *jitter = Clamp_0016BE90(*jitter, 0.0f, 30.0f);
}
#endif
//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", BracketTargetDistance);
#ifdef SKIP_ASM
static inline float Clamp_0016BEC0(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Clamps a distance to [-10000, 10000] in place.
 *
 * @param dist  the value to clamp
 */
extern "C" void BracketTargetDistance(float* dist)
{
    *dist = Clamp_0016BEC0(*dist, -10000.0f, 10000.0f);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_cCameraTriggerList__FPv);
#ifdef SKIP_ASM
/**
 * Constructs a camera trigger list with no trigger array.
 */
cCameraTriggerList::cCameraTriggerList()
{
    Triggers = 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", _$_18cCameraTriggerList);
#ifdef SKIP_ASM
/**
 * Destroys a camera trigger list: frees its memory with operator_delete when g++'s delete flag bit 0 is set; nothing
 * else.
 */
cCameraTriggerList::~cCameraTriggerList()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_init__FP18cCameraTriggerList);
#ifdef SKIP_ASM
/**
 * Initialises an empty camera trigger list.
 *
 * Clears the trigger array pointer, then resets the header fields with cCameraTriggerList_initHeader().
 */
void cCameraTriggerList::init()
{
    Triggers = 0;
    initHeader();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_reset);
#ifdef SKIP_ASM
void tCameraTrigger__tCameraTrigger(void* self, int flags) __asm__("_$_14tCameraTrigger");




/**
 * Frees every camera trigger and its parts, then re-initialises the header.
 *
 * For each trigger: frees its Volume, purges (cCTAction::purge, virtual slot 1) and frees its EnterAction and
 * ExitAction, then destroys and deletes the trigger itself.
 *
 */
void cCameraTriggerList::reset()
{
    cCameraTriggerList* self = this;
    for (int i = 0; i < self->NumTriggers; i++)
    {
        if (self->Triggers[i]->Volume)
        {
            operator_delete(((int*)self->Triggers[i]->Volume));
            self->Triggers[i]->Volume = 0;
        }
        if (self->Triggers[i]->EnterAction)
        {
            self->Triggers[i]->EnterAction->purge();
            operator_delete((int*)self->Triggers[i]->EnterAction);
            self->Triggers[i]->EnterAction = 0;
        }
        if (self->Triggers[i]->ExitAction)
        {
            self->Triggers[i]->ExitAction->purge();
            operator_delete((int*)self->Triggers[i]->ExitAction);
            self->Triggers[i]->ExitAction = 0;
        }
        delete self->Triggers[i];
        self->Triggers[i] = 0;
    }
    self->initHeader();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_purge);
#ifdef SKIP_ASM
/**
 * Empties a camera trigger list and releases its trigger array.
 *
 * Calls cCameraTriggerList_reset, then frees the trigger pointer array (+0x0) with cMemMan_free when it is set and
 * clears the pointer.
 */
void cCameraTriggerList::purge()
{
    reset();
    if (Triggers != 0) {
        cMemMan_free(Triggers);
        Triggers = 0;
    }
}
#endif

struct cCameraTriggerList2 {
    void** arr; // 0x0
    int count; // 0x4
};

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_findTrigger);
#ifdef SKIP_ASM
/**
 * Finds the camera trigger with a given ID.
 *
 * Walks the list's count trigger pointers (arr) and returns the first trigger whose first word (On Tour
 * tCameraTrigger::TriggerID) equals @p key. Nothing in the retail code calls it.
 *
 * @param key  the trigger ID to look for
 * @return the matching trigger, or 0
 */
int* cCameraTriggerList::findTrigger(int key)
{
    for (int i = 0; i < NumTriggers; i++) {
        int* entry = (int*)(void**)Triggers[i];
        if (*entry == key)
            return entry;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_insert__FP19cCameraTriggerList2Pvi);
#ifdef SKIP_ASM
/**
 * Stores a trigger in the list, either appended or written into a given slot.
 *
 * A negative @p idx appends the item when fewer than 120 are stored. A non-negative @p idx overwrites that slot
 * with no bounds check and does not change the count.
 *
 * @param list  list to modify
 * @param item  trigger to store
 * @param idx   slot to overwrite, or negative to append
 * @return false if an append found the list full, otherwise true
 */
bool cCameraTriggerList_insert(cCameraTriggerList2* list, void* item, int idx)
{
    if (idx < 0) {
        if (list->count >= 0x78) {
            return false;
        }
        list->arr[list->count] = item;
        list->count++;
    } else {
        list->arr[idx] = item;
    }
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_loadFromFile);
#ifdef SKIP_ASM
extern "C" void FILE_loadpackat(const char* name, void* buf, int size);
extern "C" int cCameraTriggerList_loadFromBuffer(cCameraTriggerList* self, void* buf);
// PORT: operator_new__FUi takes (size, tag, flags, align) here.

/**
 * Replaces the list's camera triggers with those loaded from a file.
 *
 * Returns 1 without changing anything if the file does not exist. Otherwise it clears the list with
 * cCameraTriggerList_reset(), reads the file into a "Read Buffer" (FILE_loadpackat unpacks it if packed),
 * parses it with cCameraTriggerList_loadFromBuffer() and frees the buffer. cCameraTriggerMan_loadTriggers()
 * passes a nonzero result on as an error.
 *
 * @param name  file to load
 * @return 0 on success, 1 if the file is missing, 2 if the buffer could not be allocated, otherwise the
 *         error from cCameraTriggerList_loadFromBuffer()
 */
int cCameraTriggerList::loadFromFile(const char* name)
{
    if (!BXFILE_exists(name))
        return 1;
    reset();
    int size = BXFILE_size(name);
    void* buf = operator_new(size, "Read Buffer", 0x100, 0);
    FILE_loadpackat(name, buf, size);
    if (buf != 0) {
        int status = loadFromBuffer(buf);
        cMemMan_free(buf);
        return status;
    }
    return 2;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_loadFromBuffer);
#ifdef SKIP_ASM
// readHeader is called with the expected version as a third argument here.
extern "C" int cCameraTriggerList_readHeader_K3(cCameraTriggerList* self, void* buffer, int version) __asm__("cCameraTriggerList_readHeader");
extern "C" int readTrigger_2(void* buffer, void* trigger, int version) __asm__("readTrigger");
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.
// PORT: operator_new__FUi takes (size, tag, flags, align) here.

struct tCameraTrigger_K3 {
    int f0;
    int f4;
    int f8;
    int fC;
    int f10;
    int pad[2];
    int f1C;
    int f20;
    tCameraTrigger_K3() { f1C = 4; f8 = 0; fC = 0; f10 = 0; f0 = 0; f4 = 3; }
};

/**
 * Parses a camera trigger file image into the list's trigger array.
 *
 * Reads the version cookie, which must be kCookie (7), and the header (including the trigger count). It then allocates
 * the "Camera Trigger Array" and reads each trigger with readTrigger(). A failed trigger is destroyed and its
 * error returned, leaving the triggers before it in place.
 *
 * @param buf    start of the file image
 * @return eCamLoadErrorNone on success, eCamLoadErrorCookieMismatch for a wrong version, otherwise readTrigger's
 *         error
 */
int cCameraTriggerList::loadFromBuffer(void* buf)
{
    cCameraTriggerList* self = (cCameraTriggerList*)this;
    void* cur = buf;
    self->initHeader();
    self->readCookie(&cur);
    if (self->Cookie != kCookie) {
        self->Cookie = kCookie;
        return eCamLoadErrorCookieMismatch;
    }
    int status = cCameraTriggerList_readHeader_K3(self, &cur, kCookie);
    if (status != eCamLoadErrorNone)
        return status;
    self->Triggers = (tCameraTrigger**)operator_new(self->NumTriggers * 4, "Camera Trigger Array", 0, 0);
    for (int i = 0; i < self->NumTriggers; i++) {
        tCameraTrigger_K3* newTrig = new ("Camera Trigger", 0, 0) tCameraTrigger_K3;
        status = readTrigger_2(&cur, &newTrig, self->Cookie);
        if (status != eCamLoadErrorNone) {
            if (newTrig != 0)
                tCameraTrigger__tCameraTrigger(newTrig, 3);
            return status;
        }
        cCameraTriggerList_insert((cCameraTriggerList2*)self, newTrig, i);
    }
    self->Cookie = kCookie;
    return eCamLoadErrorNone;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_headerSize);
#ifdef SKIP_ASM
/**
 * Returns 16, the size in bytes of a camera trigger list's header.
 *
 * The header words are the count (+0x4), the next id (+0x8), the version/cookie (+0xC) and the time (+0x10), the fields
 * cCameraTriggerList_initHeader resets. Nothing calls it.
 *
 * @return 16
 */
int cCameraTriggerList::headerSize() {
    return 0x10;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_initHeader__FP18cCameraTriggerList);
#ifdef SKIP_ASM
/**
 * Resets a camera trigger list's header fields.
 *
 * Sets the trigger count and the words at +0x08 and +0x10 to 0, and the version to 7. The array pointer at
 * +0x00 is left alone.
 */
void cCameraTriggerList::initHeader()
{
    NumTriggers = 0;
    Cookie = 7;
    NextID = 0;
    Time = 0;
}
#endif

extern "C" int get_uint(void* buffer, void* dest);

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_readCookie__FP18cCameraTriggerListPv);
#ifdef SKIP_ASM
/**
 * Reads a trigger file's version cookie into the list.
 *
 * Stores the next uint from the stream in Cookie (the format version); cCameraTriggerList_loadFromBuffer()
 * requires 7.
 *
 * @param buffer  pointer to the stream's read cursor
 */
void cCameraTriggerList::readCookie(void* buffer)
{
    get_uint(buffer, &Cookie);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", cCameraTriggerList_readHeader);
#ifdef SKIP_ASM
// The unit declares get_uint with C++ linkage; the target calls the unmangled symbol.
int get_uint_c(void* buffer, void* dest) __asm__("get_uint");

/**
 * Reads a trigger file's header fields into the list.
 *
 * Reads three uints, in order, into +0x10, the trigger count (+0x04) and +0x08.
 *
 * @param buffer  pointer to the stream's read cursor
 * @return always 0
 */
int cCameraTriggerList::readHeader(void* buffer)
{
    get_uint_c(buffer, &Time);
    get_uint_c(buffer, &NumTriggers);
    get_uint_c(buffer, &NextID);
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readTrigger);
#ifdef SKIP_ASM
extern "C" void get_uint_2(int, void*) __asm__("get_uint");
extern "C" int readVolume_C428(int, void*, int) __asm__("readVolume");
extern "C" int readAction_C428(int, void*, int) __asm__("readAction");

/**
 * Reads one camera trigger from a trigger-list buffer.
 *
 * Reads two uints into the trigger's first two words, then its volume (offset 8) with readVolume() and, while
 * each step returns 0, two actions (offsets 0xC and 0x10) with readAction(). The caller
 * cCameraTriggerList_loadFromBuffer() treats the result as an error code.
 *
 * @param cursor  pointer to the buffer's read cursor
 * @param trigger  pointer to the trigger being filled
 * @param cookie  the trigger list's format version (7), passed to each step
 * @return 0, or the first nonzero step result (4, 5 or 6)
 */
extern "C" int readTrigger(int cursor, char **trigger, int cookie) {
    int status;
    get_uint_2(cursor, *trigger);
    get_uint_2(cursor, *trigger + 4);
    status = readVolume_C428(cursor, *trigger + 8, cookie);
    if (status == 0) {
        status = readAction_C428(cursor, *trigger + 0xC, cookie);
        if (status == 0) {
            status = readAction_C428(cursor, *trigger + 0x10, cookie);
        }
    }
    return status;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readVolume);
#ifdef SKIP_ASM
/**
 * Reads a camera trigger volume as one step of readTrigger() (get_camvolume()).
 *
 * @param reader  pointer to the stream's read cursor
 * @param out  receives the new volume
 * @return 0 on success, or error code 4 when get_camvolume() fails
 */
extern "C" int readVolume(void* reader, void** out) {
    return (get_camvolume(reader, out) != 0) ? 0 : 4;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readBoundObj);
#ifdef SKIP_ASM
/**
 * Reads a camera bound object as one step of readAction() (get_camboundobj()).
 *
 * @param reader  pointer to the stream's read cursor
 * @param out  receives the new bounding object
 * @return 0 on success, or error code 5 when get_camboundobj() fails
 */
extern "C" int readBoundObj(void* reader, void** out) {
    return (get_camboundobj(reader, out) != 0) ? 0 : 5;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readAction);
#ifdef SKIP_ASM
extern "C" int get_camaction(int, cCTAction**, int);
extern "C" void get_camspline(int, cCTSpline**);
extern "C" int readBoundObj_C510(int, cCTBoundObj**, int) __asm__("readBoundObj");

/**
 * Reads one camera trigger action, including its bound object or spline.
 *
 * Reads the action with get_camaction(). A bounded action (type 1) then reads its bound object with
 * readBoundObj(); a spline action (type 2) reads its spline with get_camspline().
 *
 * @param cursor  pointer to the buffer's read cursor
 * @param actionOut  receives the new action
 * @param cookie  the trigger list's format version, passed through
 * @return 0 on success, readBoundObj()'s error code 5, or 6 when get_camaction() returns 0 (it always counts
 *         the 4-byte type word, so 6 looks unreachable)
 */
extern "C" int readAction(int cursor, cCTAction** actionOut, int cookie) {
    if (get_camaction(cursor, actionOut, cookie) == 0) {
        return 6;
    }
    cCTAction* action = *actionOut;
    if (action->Type == eCTActionBoundedCam) {
        return readBoundObj_C510(cursor, &static_cast<cCTActionBoundedCam*>(action)->BoundObj, cookie);
    }
    if (action->Type == eCTActionSpline) {
        get_camspline(cursor, &static_cast<cCTActionSpline*>(action)->Spline);
        return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", _$_14tCameraTrigger);
#ifdef SKIP_ASM
/**
 * Destroys a camera trigger: there is nothing to release.
 */
tCameraTrigger::~tCameraTrigger()
{
}
#endif
