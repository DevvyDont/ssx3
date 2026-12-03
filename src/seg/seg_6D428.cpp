#include "common.h"
#include "camera/trigger/cameratriggeractions.h"

//100%
INCLUDE_ASM("seg/seg_6D428", readTrigger);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void get_uint(int, void*);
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
    get_uint(cursor, *trigger);
    get_uint(cursor, *trigger + 4);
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
INCLUDE_ASM("seg/seg_6D428", readVolume);
#ifdef SKIP_ASM
extern "C" int get_camvolume(void* reader, void** out);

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
INCLUDE_ASM("seg/seg_6D428", readBoundObj);
#ifdef SKIP_ASM
extern "C" int get_camboundobj(void* reader, void** out);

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
INCLUDE_ASM("seg/seg_6D428", readAction);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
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
