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
INCLUDE_ASM("camera/trigger/cameratriggerlist", __18cCameraTriggerList);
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
INCLUDE_ASM("camera/trigger/cameratriggerlist", init__18cCameraTriggerList);
#ifdef SKIP_ASM
/**
 * Initialises an empty camera trigger list.
 *
 * Clears the trigger array pointer, then resets the header fields with cCameraTriggerList::initHeader().
 */
void cCameraTriggerList::init()
{
    Triggers = 0;
    initHeader();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", reset__18cCameraTriggerList);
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
INCLUDE_ASM("camera/trigger/cameratriggerlist", purge__18cCameraTriggerList);
#ifdef SKIP_ASM
/**
 * Empties a camera trigger list and releases its trigger array.
 *
 * Calls cCameraTriggerList::reset, then frees the trigger pointer array (+0x0) with cMemMan_free when it is set and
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

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", findTrigger__18cCameraTriggerListi);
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
INCLUDE_ASM("camera/trigger/cameratriggerlist", insert__18cCameraTriggerListP14tCameraTriggeri);
#ifdef SKIP_ASM
// Puts a trigger into a slot, or with a negative one after the last.
bool cCameraTriggerList::insert(tCameraTrigger* trigger, int index)
{
    if (index < 0) {
        if (NumTriggers >= kMaxTriggers) return false;
        Triggers[NumTriggers] = trigger;
        NumTriggers++;
    } else {
        Triggers[index] = trigger;
    }
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/trigger/cameratriggerlist", loadFromFile__18cCameraTriggerListPCc);
#ifdef SKIP_ASM
extern "C" void FILE_loadpackat(const char* name, void* buf, int size);
// PORT: operator_new__FUi takes (size, tag, flags, align) here.

/**
 * Replaces the list's camera triggers with those loaded from a file.
 *
 * Returns 1 without changing anything if the file does not exist. Otherwise it clears the list with
 * cCameraTriggerList::reset(), reads the file into a "Read Buffer" (FILE_loadpackat unpacks it if packed),
 * parses it with loadFromBuffer() and frees the buffer. cCameraTriggerMan::loadTriggers()
 * passes a nonzero result on as an error.
 *
 * @param name  file to load
 * @return 0 on success, 1 if the file is missing, 2 if the buffer could not be allocated, otherwise the
 *         error from loadFromBuffer()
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
        int status = loadFromBuffer((char*)buf);
        cMemMan_free(buf);
        return status;
    }
    return 2;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", loadFromBuffer__18cCameraTriggerListPc);
#ifdef SKIP_ASM
extern "C" int get_uint(char** src, unsigned int& value);        // util/commdata.cpp
int readTrigger(char** src, tCameraTrigger*& trigger, int cookie);
int readVolume(char** src, cCTVolume*& vol, int cookie);
int readAction(char** src, cCTAction*& action, int cookie);
int readBoundObj(char** src, cCTBoundObj*& bound, int cookie);

// A trigger that cannot be read ends it with its error; the ones before it stay.
int cCameraTriggerList::loadFromBuffer(char* buffer)
{
    char* src = buffer;
    initHeader();
    readCookie(&src);
    if (Cookie != kCookie) {
        Cookie = kCookie;
        return eCamLoadErrorCookieMismatch;
    }
    int status = readHeader(&src, kCookie);
    if (status != eCamLoadErrorNone) return status;
    Triggers = new ("Camera Trigger Array", 0, 0) tCameraTrigger*[NumTriggers];
    for (int i = 0; i < NumTriggers; i++) {
        tCameraTrigger* trigger = new ("Camera Trigger", 0, 0) tCameraTrigger;
        status = readTrigger(&src, trigger, Cookie);
        if (status != eCamLoadErrorNone) {
            if (trigger) delete trigger;
            return status;
        }
        insert(trigger, i);
    }
    Cookie = kCookie;
    return eCamLoadErrorNone;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", headerSize__18cCameraTriggerList);
#ifdef SKIP_ASM
/**
 * Returns 16, the size in bytes of a camera trigger list's header.
 *
 * The header words are the count (+0x4), the next id (+0x8), the version/cookie (+0xC) and the time (+0x10), the fields
 * cCameraTriggerList::initHeader resets. Nothing calls it.
 *
 * @return 16
 */
int cCameraTriggerList::headerSize() {
    return 0x10;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", initHeader__18cCameraTriggerList);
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


//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readCookie__18cCameraTriggerListPPc);
#ifdef SKIP_ASM
void cCameraTriggerList::readCookie(char** src)
{
    get_uint(src, (unsigned int&)Cookie);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readHeader__18cCameraTriggerListPPci);
#ifdef SKIP_ASM
int cCameraTriggerList::readHeader(char** src, int cookie)
{
    get_uint(src, (unsigned int&)Time);
    get_uint(src, (unsigned int&)NumTriggers);
    get_uint(src, NextID);
    return eCamLoadErrorNone;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readTrigger__FPPcRP14tCameraTriggeri);
#ifdef SKIP_ASM
// They give one of eCamLoadErrorStatus. Only the first of them uses the version of the file, to hand it on.
int readTrigger(char** src, tCameraTrigger*& trigger, int cookie)
{
    int status;
    get_uint(src, trigger->TriggerID);
    get_uint(src, trigger->GameMode);
    status = readVolume(src, trigger->Volume, cookie);
    if (status == eCamLoadErrorNone) {
        status = readAction(src, trigger->EnterAction, cookie);
        if (status == eCamLoadErrorNone) status = readAction(src, trigger->ExitAction, cookie);
    }
    return status;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readVolume__FPPcRP9cCTVolumei);
#ifdef SKIP_ASM
int readVolume(char** src, cCTVolume*& vol, int cookie)
{
    return get_camvolume(src, vol) != 0 ? eCamLoadErrorNone : eCamLoadErrorInvalidVolumeType;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readBoundObj__FPPcRP11cCTBoundObji);
#ifdef SKIP_ASM
int readBoundObj(char** src, cCTBoundObj*& bound, int cookie)
{
    return get_camboundobj(src, bound) != 0 ? eCamLoadErrorNone : eCamLoadErrorInvalidBoundObjType;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerlist", readAction__FPPcRP9cCTActioni);
#ifdef SKIP_ASM
int readAction(char** src, cCTAction*& action, int cookie)
{
    if (get_camaction(src, action) == 0) return eCamLoadErrorInvalidActionType;
    if (action->Type == eCTActionBoundedCam)
        return readBoundObj(src, static_cast<cCTActionBoundedCam*>(action)->BoundObj, cookie);
    if (action->Type == eCTActionSpline) get_camspline(src, static_cast<cCTActionSpline*>(action)->Spline);
    return eCamLoadErrorNone;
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
