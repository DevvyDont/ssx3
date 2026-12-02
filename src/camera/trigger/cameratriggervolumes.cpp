#include "vtable.h"
#include "common.h"
#include "camera/trigger/cameratriggerman.h"
#include "camera/trigger/cameratriggerlist.h"

void operator_delete(int* ptr);

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", _$_14tCameraTrigger);
#ifdef SKIP_ASM
/**
 * Destroys a camera trigger: there is nothing to release.
 */
tCameraTrigger::~tCameraTrigger()
{
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void tCameraTrigger__tCameraTrigger(tCameraTrigger* self, int flags) __asm__("_$_14tCameraTrigger");
extern "C" void tCameraTrigger__tCameraTrigger(tCameraTrigger* self, int flags)
{
    self->tCameraTrigger::~tCameraTrigger();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cActiveTriggerList_cActiveTriggerList__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty active camera-trigger list: clears its head pointer.
 *
 * cCameraTriggerMan::cCameraTriggerMan runs it on both of the camera trigger manager's active lists (+0x14, +0x18).
 */
cActiveTriggerList::cActiveTriggerList()
{
    Head = 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", _$_18cActiveTriggerList);
#ifdef SKIP_ASM
struct cActiveTriggerList;

/**
 * Destroys an active camera-trigger list: empties it with cActiveTriggerList_purge() and, if asked, frees it.
 */
cActiveTriggerList::~cActiveTriggerList()
{
    purge();
}
#endif

