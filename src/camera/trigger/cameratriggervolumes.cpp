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
void cActiveTriggerList_purge(cActiveTriggerList* self);

/**
 * Destroys an active camera-trigger list: empties it with cActiveTriggerList_purge() and, if asked, frees it.
 */
cActiveTriggerList::~cActiveTriggerList()
{
    cActiveTriggerList_purge(this);
}
#endif

