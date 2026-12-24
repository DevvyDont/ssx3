#include "common.h"
#include "eefpu.h"
#include "bx/math3d.h"
#include "world/instancerecord.h"
#include "intersect/bxnash.h"
#include "sound/ssxaudio.h"
#include "main/game.h"
#include "sound/icepick/worldsound.h"
#include "sound/icepick/worldtriggermanager.h"
#include "ai/rider.h"
#include "object/instancenode.h"
#include "bx/cubicspline.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "sound/audiointerface.h"

#ifdef SKIP_ASM
extern "C" void cWorldSound_GetAudioVolumeTriggers(cWorldSound* self, tInstanceRecord* obj, int* o0, int* o1, int* o2,
    int* o3);
static inline t3Vector operator*(const t3Vector& v, float s)
{
    return t3Vector(v.x * s, v.y * s, v.z * s);
}

static inline t3Vector operator+(const t3Vector& a, const t3Vector& b)
{
    return t3Vector(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline void operator-=(t3Vector& a, const t3Vector& b)
{
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
}

static inline void operator+=(t3Vector& a, const t3Vector& b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
}

static inline t3Vector Cross_2B6F40(const t3Vector& a, const t3Vector& b)
{
    return t3Vector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

extern "C" void cWorldSound_RemoveInstanceFromOverlapList(cWorldSound* self, tInstanceAudio* pInst);
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtrigger", cAudioOverlapList_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The 4-float vector these functions pass and build by value: t4Vector plus the two constructors (as in peak3project's
// fork).
struct tWtVector4 : t4Vector {
    tWtVector4() {}
    tWtVector4(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};





// PORT: PS2-only VU0 inline asm (vector subtract).
static inline tWtVector4 Sub_75D0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    tWtVector4 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    tWtVector4 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
// The result's mtc1 is its own statement (as in peak3project's fork): cWorldSound_TriggerGridAudioNode schedules the next lwc1 between
// mtc1 and its abs.s, which one block forbids; a C union pun instead of the mtc1 costs cAudioOverlapList_update its v1 (99.92).
static inline float Length_75D0(const t4Vector& v)
{
    float r;
#if EE_INLINE_ASM
    int t;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %0, $vi22\n"
        : "=r"(t)
        : "m"(v));
    __asm__("mtc1      %1, %0" : "=f"(r) : "r"(t));
#else
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
#endif /* EE_INLINE_ASM */
    return r;
}

/**
 * Refreshes a viewport's overlap list when the position moved more than 10 units (or on first use).
 *
 * Clears the count and queries the eight octree roots (game +0x20) around pos with nash_privy_QueryHelper_help1, then stores pos as
 * the last position. Called by cWorldSound_TriggerWorldAudio.
 *
 * @param pos  the listener position
 */
void cAudioOverlapList::update(const t4Vector& pos)
{
    if (lastposition.w == 0.0f || Length_75D0(Sub_75D0(pos, lastposition)) > 10.0f) {
        numoverlaps = 0;
        nash_Octant* root = (nash_Octant*)cAudioInterface_getGame()->BXNash;
        cAudioOverlapList* selfList[1];
        selfList[0] = (this);
        const t4Vector* posPtr = &pos;
        cAudioOverlapList** pl = selfList;
        const t4Vector** pp = &posPtr;
        nash_privy_QueryHelper octantQuery0, octantQuery1, octantQuery2, octantQuery3, octantQuery4, octantQuery5, octantQuery6, octantQuery7;
        nash_Octant* k;
        if (((void*)root[0].rootcell)) octantQuery0.help1((AudioOverlapCallback*)pl, (AudioOverlapCallback*)pl,
                                                          (PointProximityTest*)pp, root[0].rootcell,
                                                          (nash_CellKey*)&root[0]);
        k = &root[1];
        if (((void*)root[1].rootcell)) octantQuery1.help1((AudioOverlapCallback*)pl, (AudioOverlapCallback*)pl,
                                                          (PointProximityTest*)pp, k->rootcell, (nash_CellKey*)k);
        k = &root[2];
        if (((void*)root[2].rootcell)) octantQuery2.help1((AudioOverlapCallback*)pl, (AudioOverlapCallback*)pl,
                                                          (PointProximityTest*)pp, k->rootcell, (nash_CellKey*)k);
        k = &root[3];
        if (((void*)root[3].rootcell)) octantQuery3.help1((AudioOverlapCallback*)pl, (AudioOverlapCallback*)pl,
                                                          (PointProximityTest*)pp, k->rootcell, (nash_CellKey*)k);
        k = &root[4];
        if (((void*)root[4].rootcell)) octantQuery4.help1((AudioOverlapCallback*)pl, (AudioOverlapCallback*)pl,
                                                          (PointProximityTest*)pp, k->rootcell, (nash_CellKey*)k);
        k = &root[5];
        if (((void*)root[5].rootcell)) octantQuery5.help1((AudioOverlapCallback*)pl, (AudioOverlapCallback*)pl,
                                                          (PointProximityTest*)pp, k->rootcell, (nash_CellKey*)k);
        k = &root[6];
        if (((void*)root[6].rootcell)) octantQuery6.help1((AudioOverlapCallback*)pl, (AudioOverlapCallback*)pl,
                                                          (PointProximityTest*)pp, k->rootcell, (nash_CellKey*)k);
        k = &root[7];
        if (((void*)root[7].rootcell)) octantQuery7.help1((AudioOverlapCallback*)pl, (AudioOverlapCallback*)pl,
                                                          (PointProximityTest*)pp, k->rootcell, (nash_CellKey*)k);
        lastposition = pos;
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtrigger", cWorldSound_RemoveInstanceFromOverlapList);
#ifdef SKIP_ASM
// On Tour cAudioOverlapList::getoverlap(int i).
static inline tInstanceAudio* getOverlap(cAudioOverlapList* list, int j)
{
    return list->overlaps[j];
}

static inline void clearOverlap(cAudioOverlapList* list, int j)
{
    list->overlaps[j] = 0;
}

/**
 * Removes an audio instance from both viewport overlap lists by clearing its entries.
 *
 * @param pInst  the audio instance
 */
void cWorldSound::RemoveInstanceFromOverlapList(tInstanceAudio* pInst)
{
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < m_OverlapLists[i].numoverlaps; j++) {
            if (getOverlap(&m_OverlapLists[i], j) == pInst) {
                clearOverlap(&m_OverlapLists[i], j);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtrigger", cWorldSound_TriggerWorldAudio);
#ifdef SKIP_ASM
/**
 * Fires the world audio triggers around a position for one viewport.
 *
 * Refreshes the viewport's overlap list (slot @p k, 0x120 bytes each) for @p pos with cAudioOverlapList_update, then calls
 * TriggerGridAudioNode for every non-zero trigger id in it.
 *
 * @param pos  world position to trigger around (On Tour wpos)
 * @param k  viewport index (On Tour ViewPort)
 */
void cWorldSound::TriggerWorldAudio(const t4Vector& pos, int k)
{
    m_OverlapLists[k].update(pos);
    for (int i = 0; i < m_OverlapLists[k].numoverlaps; i++) {
        if (getOverlap(&m_OverlapLists[k], i) != 0) {
            TriggerGridAudioNode(pos, k, getOverlap(&m_OverlapLists[k], i));
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtrigger", cWorldSound_TriggerGridAudioNode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline t3Vector operator-(const t3Vector& a, const t3Vector& b)
{
    return t3Vector(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline void operator*=(t3Vector& a, float s)
{
    a.x *= s;
    a.y *= s;
    a.z *= s;
}

static inline float Dot_7908(const t3Vector& a, const t3Vector& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Builds the orthonormal frame of a box trigger from its axis.
static inline void Basis_7908(const tAudioVolumeEllipse* s, t3Vector& a, t3Vector& b, t3Vector& c)
{
    t3Vector z;
    a = t3Vector(s->m_f3dir[0], s->m_f3dir[1], s->m_f3dir[2]);
    z = t3Vector(0.0f, 0.0f, 1.0f);
    b = Cross_2B6F40(z, a);
    b = b * (1.0f / SqrtF(b.x * b.x + b.y * b.y + b.z * b.z));
    c = Cross_2B6F40(a, b);
}

extern "C" void wtSet_7908(void* mgr, void* obj, int i, int c, int id, int flag, float v, const t3Vector& pos)
    __asm__("cWorldTriggerManager_HandleTrigger");

static inline float Acos_7908(float x)
{
    return 1.5707964f - func_0031C128(x);
}


/**
 * Fires the audio volumes of one grid audio instance that contain the listener position.
 *
 * For each volume record, at the object position plus its centre: type 0 (sphere) inside the radius, type 1 (ellipsoid
 * along its axis basis) inside 1, type 2 (cone) inside the radius and the cone angle, type 3 inside the radius (volume
 * 1.0 up to 0.9, then 10 x (1 - distance)). The volume comes from cWorldSound_CalculateVolume with the record's decay curve; hits go
 * to cWorldTriggerManager_HandleTrigger (positional except type 3). Called by cWorldSound_TriggerWorldAudio for each instance in the overlap
 * list.
 *
 * @param listener  the listener position
 * @param viewPort  the viewport
 * @param instAudio  the audio instance
 */
void cWorldSound::TriggerGridAudioNode(const t4Vector& listener, int viewPort, tInstanceAudio* instAudio)
{
    t3Vector org;
    tAudioVolume* recs[4];
    t3Vector pos;
    t3Vector toListener;
    int i;
    float dist;
    float volume;

    org = t3Vector(instAudio->mpInstance->m_fmTransform.m[3][0], instAudio->mpInstance->m_fmTransform.m[3][1],
        instAudio->mpInstance->m_fmTransform.m[3][2]);
    tAudioData* info = instAudio->mpAudioData;
    char* base = (char*)&info[1]; // the collision triggers follow the header
    char* shapeCursor = base + (info->m_iNumCollisionTriggers << 2);
    int n = info->m_iNumVolumes;

    for (int j = 0; j < n; j++) {
        recs[j] = (tAudioVolume*)shapeCursor;
        switch (*(int*)shapeCursor) {
        case kAUDIO_VOLUME_SPHERE:
            shapeCursor += 0x1C;
            break;
        case kAUDIO_VOLUME_ELLIPSE:
            shapeCursor += 0x30;
            break;
        case kAUDIO_VOLUME_CONE:
            shapeCursor += 0x30;
            break;
        case kAUDIO_VOLUME_AMBIENT:
            shapeCursor += 0x18;
            break;
        }
    }

    for (i = 0; i < n; i++) {
        tAudioVolume* shapeRec = recs[i];
        switch (shapeRec->m_eType) {
        case kAUDIO_VOLUME_SPHERE: {
            tAudioVolumeSphere* sphere = (tAudioVolumeSphere*)shapeRec;
            pos = org + t3Vector(sphere->m_f3pos[0], sphere->m_f3pos[1], sphere->m_f3pos[2]);
            tWtVector4 diff = Sub_75D0(listener, tWtVector4(pos.x, pos.y, pos.z, 0.0f));
            toListener.x = diff.x;
            toListener.y = diff.y;
            toListener.z = diff.z;
            dist = __builtin_fabsf(SqrtF(toListener.x * toListener.x + toListener.y * toListener.y +
                                         toListener.z * toListener.z));
            if (dist < sphere->m_fRadius) {
                wtSet_7908(gWorldTriggerManager, instAudio->mpInstance, i, viewPort, sphere->m_eTrigger, 1,
                        CalculateVolume(sphere->m_fDecayRate, dist / sphere->m_fRadius), pos);
            }
            break;
        }
        case kAUDIO_VOLUME_ELLIPSE: {
            tAudioVolumeEllipse* ellipse = (tAudioVolumeEllipse*)shapeRec;
            pos = org + t3Vector(ellipse->m_f3pos[0], ellipse->m_f3pos[1], ellipse->m_f3pos[2]);
            {
                tWtVector4 diff = Sub_75D0(listener, tWtVector4(pos.x, pos.y, pos.z, 0.0f));
                toListener.x = diff.x;
                toListener.y = diff.y;
                toListener.z = diff.z;
            }
            t3Vector axisDir;
            t3Vector sideDir;
            t3Vector cc;
            Basis_7908(ellipse, axisDir, sideDir, cc);
            float da = Dot_7908(axisDir, toListener);
            float db = Dot_7908(sideDir, toListener);
            float dc = Dot_7908(cc, toListener);
            float ta = ellipse->m_f3radius[0] != 0.0f ? (da * da) / (ellipse->m_f3radius[0] * ellipse->m_f3radius[0])
                    : 0.0f;
            float tb = ellipse->m_f3radius[1] != 0.0f ? (db * db) / (ellipse->m_f3radius[1] * ellipse->m_f3radius[1])
                    : 0.0f;
            float tc = ellipse->m_f3radius[2] != 0.0f ? (dc * dc) / (ellipse->m_f3radius[2] * ellipse->m_f3radius[2])
                    : 0.0f;
            dist = ta + tb + tc;
            if (dist < 1.0f) {
                wtSet_7908(gWorldTriggerManager, instAudio->mpInstance, i, viewPort, ellipse->m_eTrigger, 1,
                        CalculateVolume(ellipse->m_fDecayRate, dist), pos);
            }
            break;
        }
        case kAUDIO_VOLUME_CONE: {
            tAudioVolumeCone* coneRec = (tAudioVolumeCone*)shapeRec;
            pos = org + t3Vector(coneRec->m_f3pos[0], coneRec->m_f3pos[1], coneRec->m_f3pos[2]);
            t3Vector dir = t3Vector(listener.x, listener.y, listener.z) - pos;
            dist = __builtin_fabsf(SqrtF(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z));
            if (dist < coneRec->m_fRadius) {
                dir *= 1.0f / dist;
                float dot = Dot_7908(dir, t3Vector(coneRec->m_f3dir[0], coneRec->m_f3dir[1], coneRec->m_f3dir[2]));
                if (dot > coneRec->m_fcoscone) {
                    volume = CalculateVolume(coneRec->m_fDecayRate, dist / coneRec->m_fRadius);
                    float cone = Acos_7908(coneRec->m_fcoscone);
                    volume *= CalculateVolume(coneRec->m_fDropOff, Acos_7908(dot) / cone);
                    wtSet_7908(gWorldTriggerManager, instAudio->mpInstance, i, viewPort, coneRec->m_eTrigger, 1,
                            volume, pos);
                }
            }
            break;
        }
        case kAUDIO_VOLUME_AMBIENT: {
            tAudioVolumeAmbient* ambient = (tAudioVolumeAmbient*)shapeRec;
            pos = org + t3Vector(ambient->m_f3pos[0], ambient->m_f3pos[1], ambient->m_f3pos[2]);
            tWtVector4 diff = Sub_75D0(listener, tWtVector4(pos.x, pos.y, pos.z, 0.0f));
            dist = __builtin_fabsf(Length_75D0(diff));
            if (dist < ambient->m_fRadius) {
                if (dist <= 0.9f) {
                    volume = 1.0f;
                } else {
                    volume = 1.0f - dist;
                    volume *= 10.0f;
                }
                wtSet_7908(gWorldTriggerManager, instAudio->mpInstance, i, viewPort, ambient->m_eTrigger, 0, volume,
                        pos);
            }
            break;
        }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtrigger", cWorldSound_GetAudioVolumeTriggers);
#ifdef SKIP_ASM
/**
 * Returns the trigger numbers of an object's (up to four) audio volumes through id0..id3 (0 when absent).
 *
 * Walks the object's audio data (m_pInstanceAudio->mpAudioData) record by record.
 *
 * @param obj  the instance record
 * @param id0  receives the first trigger
 * @param id1  receives the second
 * @param id2  receives the third
 * @param id3  receives the fourth
 */
void cWorldSound::GetAudioVolumeTriggers(tInstanceRecord* obj, int& id0, int& id1, int& id2, int& id3)
{
    tAudioData* hdr = obj->m_pInstanceAudio->mpAudioData;
    char* base = (char*)&hdr[1]; // the collision triggers follow the header
    char* cursor = base + (hdr->m_iNumCollisionTriggers << 2);
    int n = hdr->m_iNumVolumes;
    int* recs[4];
    int i;
    int j;

    for (i = 0; i < n; i++) {
        recs[i] = (int*)cursor;
        switch (*(int*)cursor) {
        case kAUDIO_VOLUME_SPHERE:
            cursor += 0x1C;
            break;
        case kAUDIO_VOLUME_ELLIPSE:
            cursor += 0x30;
            break;
        case kAUDIO_VOLUME_CONE:
            cursor += 0x30;
            break;
        case kAUDIO_VOLUME_AMBIENT:
            cursor += 0x18;
            break;
        }
    }

    id0 = 0;
    id1 = 0;
    id2 = 0;
    id3 = 0;

    for (j = 0; j < n; j++) {
        int recId;
        switch (*recs[0]) {
        case kAUDIO_VOLUME_SPHERE:
            recId = recs[j][1];
            break;
        case kAUDIO_VOLUME_ELLIPSE:
            recId = recs[j][1];
            break;
        case kAUDIO_VOLUME_CONE:
            recId = recs[j][1];
            break;
        case kAUDIO_VOLUME_AMBIENT:
            recId = recs[j][1];
            break;
        default:
            recId = recs[j][1];
            break;
        }
        switch (j) {
        case 0:
            id0 = recId;
            break;
        case 1:
            id1 = recId;
            break;
        case 2:
            id2 = recId;
            break;
        case 3:
            id3 = recId;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtrigger", cWorldSound_CalculateVolume);
#ifdef SKIP_ASM
/**
 * Maps a distance ratio (0..1) to a volume with decay curve type 0-5; other types give 0.
 *
 * 0: 1 - r^2; 1: 1 - r / (1.5 - r / 2); 2: 1 - r; 3: (1 - r) / (1.5 - (1 - r) / 2); 4: (1 - r)^2; 5: 1 up to 0.7, then
 * (1 - r) x 3.33. The curve arrives as a float. Called by cWorldSound_TriggerGridAudioNode.
 *
 * @param curve  the decay curve type
 * @param ratio  the distance ratio
 * @return the volume
 */
// From peak3project's fork (github.com/peak3project/ssx3).
float cWorldSound::CalculateVolume(float curve, float ratio)
{
    switch ((int)curve) {
    case 0:
        ratio = ratio * ratio;
        ratio = 1.0f - ratio;
        break;
    case 1:
        ratio = ratio / (1.5f - ratio * 0.5f);
        ratio = 1.0f - ratio;
        break;
    case 2:
        ratio = 1.0f - ratio;
        break;
    case 3:
        ratio = 1.0f - ratio;
        ratio = ratio / (1.5f - ratio * 0.5f);
        break;
    case 4:
        ratio = 1.0f - ratio;
        ratio = ratio * ratio;
        break;
    case 5:
        if (ratio <= 0.7f) {
            ratio = 1.0f;
        } else {
            ratio = 1.0f - ratio;
            ratio = ratio * 3.3333333f;
        }
        break;
    default:
        ratio = 0.0f;
        break;
    }
    return ratio;
}
#endif
