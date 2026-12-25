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
#include "bx/memory.h"

#ifdef SKIP_ASM
extern "C" t4Vector cPath_getPathPos(cPath* self, int* inRange, float pathParam);
#endif

//100%
INCLUDE_ASM("path/basepath", initPath__5cPathPc);
#ifdef SKIP_ASM
extern "C" void populateNode__5cPathPcP9tPathNode(cPath* self, char* src, tPathNode* dst);
extern "C" void cPath_populateEvent(cPath* self, char* src, int* dst);



/**
 * Initialises a path from its serialized data and returns how many bytes it read.
 *
 * Calls the virtual populateDataWithDefaults, then for each of the data's chunks passes (data, id, size) to the virtual
 * populateData and skips the chunk. Then reads the node count (+0x8) and event count (+0x0), the start point (+0xC) and
 * the bounds (+0x1C, +0x28) with pathREAD_t3Vector, and converts the 16-byte nodes (+0x18, cPath::populateNode) and
 * events (+0x4, cPath_populateEvent) in place in the data.
 *
 * The path-system loaders (cPathSys::loadTrackPaths, cPathSys::loadAIPaths) call it for each path.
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
INCLUDE_ASM("path/basepath", populateNode__5cPathPcP9tPathNode);
#ifdef SKIP_ASM
/**
 * Reads one 16-byte path node: its direction (pathREAD_t3Vector) and its length at +0xC (pathREAD_float).
 *
 * cPath::initPath calls it with the same address for @p src and @p dst, converting the node in place.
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
INCLUDE_ASM("path/basepath", cPath_populateEvent);
#ifdef SKIP_ASM
/**
 * Reads one 16-byte path event: its type code, argument and start and end positions.
 *
 * The type code is looked up in the 21 codes of kEventTypeToUID and stored as its index (0 when not found); then the
 * argument (+0x4) and the two floats (+0x8, +0xC, pathREAD_float) follow. cPath::initPath converts the events in place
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
INCLUDE_ASM("path/basepath", cPath_intersectPath);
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
INCLUDE_ASM("path/basepath", cPath_intersectPath1);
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
INCLUDE_ASM("path/basepath", getPathHeading__5cPathf);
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
INCLUDE_ASM("path/basepath", findEvent__5cPathii);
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
INCLUDE_ASM("path/basepath", findEvent1__5cPathi);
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
INCLUDE_ASM("path/basepath", cPath_getProximity);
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
INCLUDE_ASM("path/basepath", getEventsInRange__5cPathffP14tPathEventNodei);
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
INCLUDE_ASM("path/basepath", cPath_getPathPos);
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
t4Vector cPath::getPathPos(float pathParam, int* inRange)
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
        pos += bxVu0ScaleDir(*seg, len);
    }
}
#endif

//100%
INCLUDE_ASM("path/basepath", getLength__C5cPath);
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
INCLUDE_ASM("path/basepath", isForkInPath__5cPathff);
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
INCLUDE_ASM("path/basepath", cPath_isPathInBox);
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
