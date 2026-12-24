#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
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
INCLUDE_ASM("bx/bxstringctor", cAIPath_populateDataWithDefaults__FPv);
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
INCLUDE_ASM("bx/bxstringctor", cAIPath_populateData);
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
INCLUDE_ASM("bx/bxstringctor", cAIPath_getResetPos);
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
INCLUDE_ASM("bx/bxstringctor", cAIPath_isResetPermitted);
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

//100%
INCLUDE_ASM("bx/bxstringctor", cTrackPath_populateDataWithDefaults__FPv);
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
INCLUDE_ASM("bx/bxstringctor", cTrackPath_populateData);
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
INCLUDE_ASM("bx/bxstringctor", cTrackPath_getEventsInRange);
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
INCLUDE_ASM("bx/bxstringctor", cTrackPath_isForkInPath);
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
INCLUDE_ASM("bx/bxstringctor", cTrackPath_getFinishLineParam);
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

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_initPath);
#ifdef SKIP_ASM
extern "C" void cPath_populateNode(cPath* self, char* src, tPathNode* dst);
extern "C" void cPath_populateEvent(cPath* self, char* src, int* dst);



/**
 * Initialises a path from its serialized data and returns how many bytes it read.
 *
 * Calls the virtual populateDataWithDefaults, then for each of the data's chunks passes (data, id, size) to the virtual
 * populateData and skips the chunk. Then reads the node count (+0x8) and event count (+0x0), the start point (+0xC) and
 * the bounds (+0x1C, +0x28) with pathREAD_t3Vector, and converts the 16-byte nodes (+0x18, cPath_populateNode) and
 * events (+0x4, cPath_populateEvent) in place in the data.
 *
 * The path-system loaders (cPathSys_loadTrackPaths, cPathSys_loadAIPaths) call it for each path.
 *
 * @param src  the serialized path data
 * @return the number of bytes read
 */
int cPath::initPath(char* src)
{
    char* start = src;
    int n;
    int chunkId;
    int itemSize;
    int itemCount;
    populateDataWithDefaults();
    pathREAD_tInt32(&n, src);
    src += 4;
    for (int i = 0; i < n; i++)
    {
        pathREAD_tInt32(&chunkId, src);
        src += 4;
        pathREAD_tInt32(&itemSize, src);
        src += 4;
        populateData(src, chunkId, itemSize);
        src += itemSize;
    }
    pathREAD_tInt32(&itemCount, src);
    src += 4;
    NumNodes = itemCount;
    pathREAD_tInt32(&itemCount, src);
    src += 4;
    NumEvents = itemCount;
    pathREAD_t3Vector(((char*)&Start[0]), src);
    src += 0xC;
    pathREAD_t3Vector(((char*)&MinBound[0]), src);
    src += 0xC;
    pathREAD_t3Vector(((char*)&MaxBound[0]), src);
    src += 0xC;
    Nodes = (tPathNode*)src;
    for (int i = 0; i < NumNodes; i++)
    {
        populateNode(src, &Nodes[i]);
        src += 16;
    }
    Events = (tPathEventNode*)src;
    for (int i = 0; i < NumEvents; i++)
    {
        populateEvent(src, &Events[i].Type);
        src += 16;
    }
    return src - start;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_populateNode);
#ifdef SKIP_ASM
/**
 * Reads one 16-byte path node: its direction (pathREAD_t3Vector) and its length at +0xC (pathREAD_float).
 *
 * cPath_initPath calls it with the same address for @p src and @p dst, converting the node in place.
 *
 * @param src  the node in the serialized data
 * @param dst  the node to fill
 */
void cPath::populateNode(char* src, tPathNode* dst)
{
    pathREAD_t3Vector(dst, src);
    pathREAD_float(&dst->Len, src + 0xC);
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_populateEvent);
#ifdef SKIP_ASM
/**
 * Reads one 16-byte path event: its type code, argument and start and end positions.
 *
 * The type code is looked up in the 21 codes of kEventTypeToUID and stored as its index (0 when not found); then the
 * argument (+0x4) and the two floats (+0x8, +0xC, pathREAD_float) follow. cPath_initPath converts the events in place
 * with it.
 *
 * @param src  the event in the serialized data
 * @param dst  the event to fill
 */
void cPath::populateEvent(char* src, int* dst)
{
    int key;
    int i;
    pathREAD_tInt32(&key, src);
    src += 4;
    *dst = 0;
    for (i = 0; i < 21; i++) {
        if (kEventTypeToUID[i] == key) {
            *dst = i;
            break;
        }
    }
    pathREAD_tInt32(dst + 1, src);
    src += 4;
    pathREAD_float(dst + 2, src);
    pathREAD_float(dst + 3, src + 4);
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_intersectPath);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sBXVec4_A428 {
    float x, y, z, w;
    sBXVec4_A428() {}
    sBXVec4_A428(const float& ax, const float& ay, const float& az, const float& aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));



// PORT: PS2-only VU0 inline asm (vector subtract).
static inline sBXVec4_A428 bxVu0Sub_A428(const sBXVec4_A428& a, const sBXVec4_A428& b)
{
#if EE_INLINE_ASM
    sBXVec4_A428 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    sBXVec4_A428 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float bxVu0Dot_A428(const sBXVec4_A428& a, const sBXVec4_A428& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "lqc2      $vf5, %3\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %1, $vf4\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(a), "m"(b));
    return r;
#else
    float r;
    r = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sBXVec4_A428 bxVu0Scale_A428(const sBXVec4_A428& v, float s)
{
#if EE_INLINE_ASM
    sBXVec4_A428 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sBXVec4_A428 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline sBXVec4_A428 bxVu0Add_A428(const sBXVec4_A428& a, const sBXVec4_A428& b)
{
#if EE_INLINE_ASM
    sBXVec4_A428 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    sBXVec4_A428 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add-assign).
static inline void bxVu0AddEq_A428(sBXVec4_A428& dst, sBXVec4_A428 b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(dst)
        : "m"(dst), "m"(b)
        : "memory");
#else
    dst.x += b.x;
    dst.y += b.y;
    dst.z += b.z;
    dst.w += b.w;
#endif /* EE_INLINE_ASM */
}

static inline float bxClamp_A428(float v, float lo, float hi)
{
    return lo <= v ? MinOf(v, hi) : lo;
}

/**
 * Finds the point of a path nearest to @p cursor and returns its position along the path.
 *
 * Walks the path's segments from its start (+0xC): for each node (+0x18, count +0x8) it projects @p cursor onto the segment,
 * clamped to its length, and keeps the closest point. With @p flat only X and Y count. The best point goes to @p outPos
 * and the horizontal (XY) distance to it, square-rooted, to @p outDist, even when the comparison was in 3D.
 *
 * The AI (ai/computer) uses it on track and AI paths, for example when the rider is in a pipe jump.
 *
 * @param cursor  the point to project
 * @param outPos  receives the nearest point on the path
 * @param outDist  receives the XY distance to it
 * @param flat  non-zero to measure in X and Y only
 * @return the position along the path of the nearest point
 */
extern "C" float cPath_intersectPath(cPath* self, const sBXVec4_A428& cursor, sBXVec4_A428* outPos,
                               float* outDist, int flat)
{
    float bestT = 0.0f;
    float bestDist = 0.0f;
    float along = 0.0f;
    float best = 1e37f;
    sBXVec4_A428 pos(self->Start[0], self->Start[1], self->Start[2], 1.0f);
    for (int i = 0; i < self->NumNodes; i++) {
        sBXVec4_A428 dir;
        dir.x = (self->Nodes)[i].Dir[0];
        dir.y = (self->Nodes)[i].Dir[1];
        dir.z = (self->Nodes)[i].Dir[2];
        dir.w = 0.0f;
        float len = (self->Nodes)[i].Len;
        sBXVec4_A428 delta = bxVu0Sub_A428(cursor, pos);
        float projLen;
        if (flat)
            projLen = delta.x * dir.x + delta.y * dir.y;
        else
            projLen = bxVu0Dot_A428(delta, dir);
        float tc = bxClamp_A428(projLen, 0.0f, len);
        sBXVec4_A428 nearPoint = bxVu0Add_A428(pos, bxVu0Scale_A428(dir, tc));
        delta = bxVu0Sub_A428(cursor, nearPoint);
        float distSq;
        if (flat)
            distSq = delta.x * delta.x + delta.y * delta.y;
        else
            distSq = bxVu0Dot_A428(delta, delta);
        if (distSq < best) {
            best = distSq;
            if (flat)
                bestDist = distSq;
            else
                bestDist = delta.x * delta.x + delta.y * delta.y;
            bestT = along + tc;
            *outPos = nearPoint;
        }
        along += len;
        bxVu0AddEq_A428(pos, bxVu0Scale_A428(dir, len));
    }
    *outDist = SqrtF(bestDist);
    return bestT;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_intersectPath1);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sBXVec4_A638 {
    float x, y, z, w;
    sBXVec4_A638() {}
    sBXVec4_A638(const float& ax, const float& ay, const float& az, const float& aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));



// PORT: PS2-only VU0 inline asm (vector subtract).
static inline sBXVec4_A638 bxVu0Sub_A638(const sBXVec4_A638& a, const sBXVec4_A638& b)
{
#if EE_INLINE_ASM
    sBXVec4_A638 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    sBXVec4_A638 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float bxVu0Dot_A638(const sBXVec4_A638& a, const sBXVec4_A638& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "lqc2      $vf5, %3\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %1, $vf4\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(a), "m"(b));
    return r;
#else
    float r;
    r = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sBXVec4_A638 bxVu0Scale_A638(const sBXVec4_A638& v, float s)
{
#if EE_INLINE_ASM
    sBXVec4_A638 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sBXVec4_A638 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline sBXVec4_A638 bxVu0Add_A638(const sBXVec4_A638& a, const sBXVec4_A638& b)
{
#if EE_INLINE_ASM
    sBXVec4_A638 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    sBXVec4_A638 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add-assign).
static inline void bxVu0AddEq_A638(sBXVec4_A638& dst, sBXVec4_A638 b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(dst)
        : "m"(dst), "m"(b)
        : "memory");
#else
    dst.x += b.x;
    dst.y += b.y;
    dst.z += b.z;
    dst.w += b.w;
#endif /* EE_INLINE_ASM */
}

static inline float bxClamp_A638(float v, float lo, float hi)
{
    return lo <= v ? MinOf(v, hi) : lo;
}


/**
 * Finds the point of a path nearest to @p cursor, starting from a cached segment, and returns its position along the path.
 *
 * Walks the path's segments from its start (+0xC): for each node (+0x18, count +0x8) it projects @p cursor onto the segment,
 * clamped to its length, and keeps the closest point. With @p flat only X and Y count. The best point goes to @p outPos
 * and the horizontal (XY) distance to it, square-rooted, to @p outDist, even when the comparison was in 3D.
 *
 * When @p cache holds a segment (+0x14 >= 0) the walk starts there from its saved start point (+0x0) and distance
 * (+0x10), gives up 3000 units further on, and stops at the first improvement whose projection did not need clamping.
 * Each improvement is written back to @p cache. The AI calls it every update with the rider's path hint.
 *
 * @param cursor  the point to project
 * @param outPos  receives the nearest point on the path
 * @param outDist  receives the XY distance to it
 * @param cache  the search hint: start point, distance and segment index of the last result
 * @param flat  non-zero to measure in X and Y only
 * @return the position along the path of the nearest point
 */
extern "C" float cPath_intersectPath1(cPath* self, const sBXVec4_A638& cursor, sBXVec4_A638* outPos,
                               float* outDist, tPathIntersectInfo* cache, int flat)
{
    float bestT = 0.0f;
    float bestDist = 0.0f;
    float best = 1e37f;
    float along;
    float limit;
    int i;
    sBXVec4_A638 pos;
    int cached = cache->NodeID >= 0;
    if (cached) {
        along = cache->Param;
        i = cache->NodeID;
        pos = (*(sBXVec4_A638*)&cache->Pos);
        limit = along + 3000.0f;
    } else {
        i = 0;
        along = 0.0f;
        limit = best;
        pos = sBXVec4_A638(self->Start[0], self->Start[1], self->Start[2], 1.0f);
    }
    for (; i < self->NumNodes; i++) {
        sBXVec4_A638 dir;
        dir.x = (self->Nodes)[i].Dir[0];
        dir.y = (self->Nodes)[i].Dir[1];
        dir.z = (self->Nodes)[i].Dir[2];
        dir.w = 0.0f;
        float len = (self->Nodes)[i].Len;
        sBXVec4_A638 delta = bxVu0Sub_A638(cursor, pos);
        float projLen;
        if (flat)
            projLen = delta.x * dir.x + delta.y * dir.y;
        else
            projLen = bxVu0Dot_A638(delta, dir);
        float tc = bxClamp_A638(projLen, 0.0f, len);
        sBXVec4_A638 nearPoint = bxVu0Add_A638(pos, bxVu0Scale_A638(dir, tc));
        delta = bxVu0Sub_A638(cursor, nearPoint);
        float distSq;
        if (flat)
            distSq = delta.x * delta.x + delta.y * delta.y;
        else
            distSq = bxVu0Dot_A638(delta, delta);
        if (distSq < best) {
            best = distSq;
            if (flat)
                bestDist = distSq;
            else
                bestDist = delta.x * delta.x + delta.y * delta.y;
            bestT = along + tc;
            *outPos = nearPoint;
            (*(sBXVec4_A638*)&cache->Pos) = pos;
            cache->Param = along;
            cache->NodeID = i;
            if (cached && tc == projLen)
                break;
        }
        if (limit < along)
            break;
        along += len;
        bxVu0AddEq_A638(pos, bxVu0Scale_A638(dir, len));
    }
    *outDist = SqrtF(bestDist);
    return bestT;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_getPathHeading);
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

/**
 * Returns the direction of the path at a given position along it.
 *
 * Subtracts segment lengths (+0xC of each 16-byte segment at +0x18) until @p pathParam falls inside one, or the last segment is
 * reached, and returns that segment's direction (x, y, z, 0).
 *
 * @param pathParam  the position along the path (On Tour param)
 * @return the direction
 */
cPath::tPathHeading cPath::getPathHeading(float pathParam)
{
    int i = 0;
    for (;;) {
        tPathNode* segment = &Nodes[i];
        if (i == NumNodes - 1 || pathParam <= segment->Len) {
            return tPathHeading(*segment);
        }
        pathParam -= segment->Len;
        i++;
    }
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_findEvent);
#ifdef SKIP_ASM
/**
 * Returns the path's first event whose type (+0x0) is @p firstKey and argument (+0x4) is @p secondKey.
 *
 * Walks the 16-byte events at +0x4 (count +0x0). Nothing in the C calls it.
 *
 * @param firstKey  the event type
 * @param secondKey  the event argument
 * @return the event, or null
 */
tPathEventNode* cPath::findEvent(int firstKey, int secondKey)
{
    int i = 0;
    tPathEventNode* entry = Events;
    while (i < NumEvents) {
        i++;
        if (entry->Type == firstKey && entry->Arg == secondKey)
            return entry;
        entry++;
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("bx/bxstringctor", cPath_findEvent1);
#ifdef SKIP_ASM
/**
 * Returns the path's first event whose type (+0x0) is @p key.
 *
 * Walks the 16-byte events at +0x4 (count +0x0). Nothing in the C calls it.
 *
 * @param key  the event type
 * @return the event, or null
 */
tPathEventNode* cPath::findEvent1(int key)
{
    int i = 0;
    tPathEventNode* entry = Events;
    while (i < NumEvents) {
        i++;
        if (entry->Type == key)
            return entry;
        entry++;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_getProximity);
#ifdef SKIP_ASM
/**
 * Returns how far a point is outside a path's bounding box: the largest per-axis distance, 0 inside.
 *
 * The box is +0x1C (minimum) to +0x28 (maximum). cPathSys_getNearAIPaths and cPathSys_getNearTrackPaths rank paths with it.
 *
 * @param point  the point (x, y, z)
 * @return the largest of the X, Y and Z distances to the box
 */
float cPath::getProximity(float* point) const
{
    float dx = 0.0f;
    float dy = 0.0f;
    float dz = 0.0f;
    if (point[0] < MinBound[0]) {
        dx = MinBound[0] - point[0];
    } else if (MaxBound[0] < point[0]) {
        dx = point[0] - MaxBound[0];
    }
    if (point[1] < MinBound[1]) {
        dy = MinBound[1] - point[1];
    } else if (MaxBound[1] < point[1]) {
        dy = point[1] - MaxBound[1];
    }
    if (point[2] < MinBound[2]) {
        dz = MinBound[2] - point[2];
    } else if (MaxBound[2] < point[2]) {
        dz = point[2] - MaxBound[2];
    }
    if (dy < dx) {
        if (dx < dz) {
            return dz;
        }
        return dx;
    }
    if (dy < dz) {
        return dz;
    }
    return dy;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_getEventsInRange);
#ifdef SKIP_ASM
/**
 * Collects the path events whose ranges overlap a stretch of the path.
 *
 * Returns 0 when @p hi < @p lo; otherwise copies each 16-byte event whose [min, max] overlaps [@p lo, @p hi] from the
 * list (count +0x0, entries +0x4), stopping at @p maxOut.
 *
 * @param lo  the start of the stretch (On Tour l)
 * @param hi  the end of the stretch (On Tour h)
 * @param out  receives the events (On Tour events)
 * @param maxOut  the most events to return (On Tour maxEvents)
 * @return the number of events written
 */
int cPath::getEventsInRange(float lo, float hi, tPathEventNode* out, int maxOut)
{
    int n;
    int i;
    if (hi < lo) {
        return 0;
    }
    n = 0;
    for (i = 0; i < NumEvents; i++) {
        if (!(hi < Events[i].ParamStart) && !(Events[i].ParamEnd < lo)) {
            *out++ = Events[i];
            n++;
            if (n == maxOut) {
                goto done;
            }
        }
    }
done:
    return n;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_getPathPos);
#ifdef SKIP_ASM
struct sBXPathSeg {
    float x, y, z;   // direction
    float len;       // 0xC
};


// PORT: PS2-only VU0 inline asm (direction times scalar).
static inline t4Vector bxVu0ScaleDir(const sBXPathSeg& seg, float s)
{
    t4Vector v;
    v.x = seg.x;
    v.y = seg.y;
    v.z = seg.z;
    v.w = 0.0f;
    t4Vector r;
    int t;
#if EE_INLINE_ASM
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
#else
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
#endif /* EE_INLINE_ASM */
    return r;
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4Vector bxVu0Add(const t4Vector& a, t4Vector b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    t4Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Returns the point at a given distance along the path.
 *
 * From the start point (+0xC, w = 1) adds each segment's direction times its length until @p pathParam falls inside a segment,
 * then returns start + direction * remainder. Past the last segment it returns the end point and clears *@p inRange. A
 * negative @p pathParam extrapolates backwards from the start and still reports on-path.
 *
 * @param inRange  optional; set to 1 when the position is on the path, 0 past its end (On Tour isOnPath)
 * @param pathParam  the distance along the path (On Tour param)
 * @return the position (w = 1)
 */
t4Vector cPath::getPathPos(int* inRange, float pathParam)
{
    t4Vector pos;
    pos.x = Start[0];
    pos.y = Start[1];
    pos.z = Start[2];
    pos.w = 1.0f;
    if (inRange) {
        *inRange = 1;
    }
    for (int i = 0;; ) {
        sBXPathSeg* seg = &((sBXPathSeg*)Nodes)[i];
        if (i == NumNodes) {
            if (inRange) {
                *inRange = 0;
            }
            return pos;
        }
        float len = seg->len;
        if (pathParam < len) {
            return bxVu0Add(pos, bxVu0ScaleDir(*seg, pathParam));
        }
        pathParam -= len;
        i++;
        Vec4AddInPlaceSplitByValue(pos, bxVu0ScaleDir(*seg, len));
    }
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_getLength);
#ifdef SKIP_ASM
/**
 * Returns the total length of the path.
 *
 * Sum of the length (+0xC) of each of the +0x8 segments at +0x18.
 *
 * @return the path length
 */
float cPath::getLength() const
{
    int n = NumNodes;
    float sum = 0.0f;
    int i;
    for (i = 0; i < n; i++) {
        sum += Nodes[i].Len;
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_isForkInPath);
#ifdef SKIP_ASM
/**
 * Tells whether a fork event lies within a stretch of the path.
 *
 * Scans the event list (count +0x0, entries +0x4) for a fork (PE_Fork or PE_UserFork) whose [min, max] overlaps
 * [@p lo, @p hi].
 *
 * @param lo  the start of the stretch (On Tour l)
 * @param hi  the end of the stretch (On Tour h)
 * @return true when a fork is found
 */
bool cPath::isForkInPath(float lo, float hi)
{
    int i;
    for (i = 0; i < NumEvents; i++) {
        if (!(hi < Events[i].ParamStart) && !(Events[i].ParamEnd < lo)) {
            if (Events[i].Type == PE_Fork || Events[i].Type == PE_UserFork) {
                return true;
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPath_isPathInBox);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Returns whether the XY rectangle [@p lo, @p hi] overlaps the XY extent of a path's bounding box (+0x1C to +0x28).
 *
 * Z is ignored. Nothing in the C calls it.
 *
 * @param lo  the rectangle minimum (x, y)
 * @param hi  the rectangle maximum (x, y)
 * @return true when they overlap
 */
bool cPath::isPathInBox(float* lo, float* hi) const
{
    if (hi[0] < MinBound[0])
        return false;
    if (hi[1] < MinBound[1])
        return false;
    if (lo[0] > MaxBound[0])
        return false;
    if (lo[1] > MaxBound[1])
        return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("bx/bxstringctor", cPathSys_loadInjectedPaths);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_removeInjectedPathFile__FPv);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_loadPaths);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_isPathfileLoaded);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_resolvePaths);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_appendPaths);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_purgePaths);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_getTrackPath);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_getAIPath);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_getNearResetPaths__FPv);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_getNearAIPaths);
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
INCLUDE_ASM("bx/bxstringctor", cPathSys_getNearTrackPaths);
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
