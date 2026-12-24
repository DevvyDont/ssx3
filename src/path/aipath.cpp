#include "common.h"
#include "minmax.h"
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

//100%
INCLUDE_ASM("path/aipath", cAIPath_populateDataWithDefaults__FPv);
#ifdef SKIP_ASM
/**
 * Gives an AI path its default attributes before the path file's data is read.
 *
 * Path attributes (+0x38) = 0x2E and the reset-path flag (+0x3C) = 1 (On Tour PathAttributes, IsResetPath);
 * cAIPath_populateData overwrites them from the file.
 */
void cAIPath::populateDataWithDefaults()
{
    PathAttributes = 46;
    IsResetPath = 1;
}
#endif

//100%
INCLUDE_ASM("path/aipath", cAIPath_populateData);
#ifdef SKIP_ASM
/**
 * Reads one attribute of an AI path from the path file's data.
 *
 * Id kFieldPathAttributes reads the path attributes (+0x38) and kFieldIsResetPath the reset-path flag (+0x3C) with
 * pathREAD_tInt32; other ids are ignored.
 *
 * @param src  the field's data in the path file (On Tour p)
 * @param fieldId  the field id (eDataField)
 * @param size  the field's size in bytes (unused)
 */
void cAIPath::populateData(char* src, int fieldId, int size)
{
    if (fieldId == kFieldPathAttributes) {
        pathREAD_tInt32(&PathAttributes, src);
    } else if (fieldId == kFieldIsResetPath) {
        pathREAD_tInt32(&IsResetPath, src);
    }
}
#endif

//100%
INCLUDE_ASM("path/aipath", cAIPath_getResetPos);
#ifdef SKIP_ASM
extern "C" t4Vector cPath_getPathPos(cPath* self, int* inRange, float pathParam);



/**
 * Finds where on an AI path a rider should be reset to, near a path position, and returns that point.
 *
 * Starting from *@p pathParam + 50 for both bounds, every range of the path's list that contains *@p pathParam adjusts
 * them: a jump (PE_Jump) raises the upper bound to its end, a reset zone's start (PE_ResetZoneStart) lowers the lower
 * bound to its start, a reset zone's end (PE_ResetZoneEnd) raises the lower bound to its end. *@p pathParam becomes the
 * lower bound unless that equals *@p pathParam, then the upper one, and cPath_getPathPos gives the position.
 *
 * @param path  the AI path (this); starts with its range list
 * @param pathParam  in: the rider's path position; out: the reset position (On Tour param)
 * @return the reset point on the path
 */
extern "C" t4Vector cAIPath_getResetPos(cPath* path, float* pathParam)
{
    cPath* list = path;
    float hi = *pathParam + 50.0f;
    float lo = hi;
    int i;
    for (i = 0; i < list->NumEvents; i++) {
        tPathEventNode* pathEvent = &list->Events[i];
        if (*pathParam < pathEvent->ParamStart)
            continue;
        if (pathEvent->ParamEnd < *pathParam)
            continue;
        if (pathEvent->Type == PE_Jump)
            hi = MaxOf(pathEvent->ParamEnd, hi);
        else if (pathEvent->Type == PE_ResetZoneStart)
            lo = MinOf(pathEvent->ParamStart, lo);
        else if (pathEvent->Type == PE_ResetZoneEnd)
            lo = MaxOf(pathEvent->ParamEnd, lo);
    }
    if (lo != *pathParam)
        *pathParam = lo;
    else
        *pathParam = hi;
    return path->getPathPos(0, *pathParam);
}
#endif

//100%
INCLUDE_ASM("path/aipath", cAIPath_isResetPermitted);
#ifdef SKIP_ASM
/**
 * Returns whether a reset is allowed at position @p x along an AI path: not inside any PE_DisableReset event.
 *
 * Walks the path's events (count +0x0, 16-byte events at +0x4) for a PE_DisableReset one whose range [+0x8, +0xC]
 * contains @p x. Nothing in the C calls it.
 *
 * @param table  the AI path
 * @param x  the position along the path
 * @return true when a reset is allowed
 */
bool cAIPath::isResetPermitted(cPath* table, float x) {
    int i;
    for (i = 0; i < table->NumEvents; i++) {
        tPathEventNode* entry = &(table->Events)[i];
        if (!(x < entry->ParamStart) && !(entry->ParamEnd < x) && entry->Type == PE_DisableReset)
            return false;
    }
    return true;
}
#endif
