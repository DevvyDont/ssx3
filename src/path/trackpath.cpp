#include "common.h"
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
INCLUDE_ASM("path/trackpath", populateDataWithDefaults__10cTrackPath);
#ifdef SKIP_ASM
/**
 * Gives a track path its default attribute before the path file's data is read.
 *
 * +0x38 = 0 (On Tour stores the float 0.0).
 */
void cTrackPath::populateDataWithDefaults()
{
    BaseDistanceLeft = 0.0f;
}
#endif


//100%
INCLUDE_ASM("path/trackpath", populateData__10cTrackPathPcii);
#ifdef SKIP_ASM
/**
 * Reads a track path's attribute from the path file's data.
 *
 * Only field id 0 is used: pathREAD_float (On Tour pathREAD_float) reads the base distance left (+0x38).
 *
 * @param src  the field's data in the path file (On Tour p)
 * @param fieldId  the field id; only 0 is read
 * @param size  the field's size in bytes (unused)
 */
void cTrackPath::populateData(char* src, int fieldId, int size)
{
    if (fieldId == 0) {
        pathREAD_float(&BaseDistanceLeft, src);
    }
}
#endif

//100%
INCLUDE_ASM("path/trackpath", getEventsInRange__10cTrackPathffP14tPathEventNodei);
#ifdef SKIP_ASM
/**
 * Collects the track path's events between two distances from the finish.
 *
 * Calls cPath::getEventsInRange with base - @p ldist and base - @p hdist, where base is the path's distance left at
 * its start (+0x38).
 *
 * @param ldist  the first distance from the finish (On Tour ldist)
 * @param hdist  the second distance from the finish (On Tour hdist)
 * @param out  receives the events (On Tour events)
 * @param maxOut  the most events to return (On Tour maxEvents)
 * @return the number of events written
 */
int cTrackPath::getEventsInRange(float ldist, float hdist, tPathEventNode* out, int maxOut)
{
    float base = BaseDistanceLeft;
    return cPath::getEventsInRange(base - ldist, base - hdist, out, maxOut);
}
#endif

//100%
INCLUDE_ASM("path/trackpath", isForkInPath__10cTrackPathff);
#ifdef SKIP_ASM
/**
 * Tells whether the track path forks between two distances from the finish.
 *
 * Low = base (+0x38) - @p ldist, or 0 when @p ldist is negative; high = base - @p hdist, or getLength (the path length)
 * when @p hdist is negative; then cPath::isForkInPath.
 *
 * @param ldist  the first distance from the finish; negative for the path start (On Tour ldist)
 * @param hdist  the second distance from the finish; negative for the path end (On Tour hdist)
 * @return true when there is a fork in that stretch
 */
bool cTrackPath::isForkInPath(float ldist, float hdist)
{
    float lo;
    float hi;
    if (ldist >= 0.0f)
        lo = BaseDistanceLeft - ldist;
    else
        lo = 0.0f;
    if (hdist < 0.0f)
        hi = getLength();
    else
        hi = BaseDistanceLeft - hdist;
    return cPath::isForkInPath(lo, hi);
}
#endif

//100%
INCLUDE_ASM("path/trackpath", getFinishLineParam__10cTrackPathP5cPath);
#ifdef SKIP_ASM
/**
 * Returns the start position (+0x8) of a track path's first finish-line event (PE_FinishLine), or -1 when it has none.
 *
 * Walks the path's events (count +0x0, 16-byte events at +0x4). The AI uses it to find the first track path that has
 * one.
 *
 * @param table  the track path
 * @return the position along the path, or -1.0
 */
float cTrackPath::getFinishLineParam(cPath* table)
{
    int i;
    for (i = 0; i < table->NumEvents; i++) {
        tPathEventNode* entry = &(table->Events)[i];
        if (entry->Type == PE_FinishLine)
            return entry->ParamStart;
    }
    return -1.0f;
}
#endif
