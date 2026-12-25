#include "common.h"
#include "eefpu.h"
#include "bx/math3d.h"
#include "world/instancerecord.h"
#include "intersect/bxnash.h"
#include "sound/ssxaudio.h"
#include "main/game.h"
#include "sound/icepick/worldsound.h"
#include "ai/rider.h"
#include "object/instancenode.h"
#include "world/world.h"
#include "world/worldview.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "sound/audiointerface.h"

//100%
INCLUDE_ASM("sound/icepick/worldsound", __11cWorldSoundb);
#ifdef SKIP_ASM
/**
 * Constructs a cWorldSound: empties its two viewport overlap lists (count 0, last position zero).
 *
 * The game load allocates it (cMemMan_alloc(592, "cWorldSound")) and passes 0 as a second argument the C declaration
 * does not take.
 */
cWorldSound::cWorldSound(bool)
{
    cAudioOverlapList* overlapList = ((&m_OverlapLists[0]));
    for (int i = 1; i != -1; i--, overlapList++) {
        overlapList->numoverlaps = 0;
        overlapList->lastposition = t4vect_Zero;
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", _$_11cWorldSound);
#ifdef SKIP_ASM
/**
 * Destroys a cWorldSound: nothing to release; deletes the object when bit 0 of flags is set.
 *
 * The game unload calls it with 3.
 */
cWorldSound::~cWorldSound()
{
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", InitWorldAudioFile__11cWorldSoundPc);
#ifdef SKIP_ASM
/**
 * Registers a loaded world audio file: passes it to ResolveAudioFile when @p icePickData is set; returns 1.
 *
 * The world view calls it with the file data and its resource id when a world audio file loads.
 *
 * @param icePickData  the world audio file data, or 0
 * @return 1
 */
int cWorldSound::InitWorldAudioFile(char* icePickData)
{
    if (icePickData != 0) {
        ResolveAudioFile(icePickData);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", PurgeWorldAudioFile__11cWorldSoundPc);
#ifdef SKIP_ASM
/**
 * Releases a world audio file before it is purged: calls cWorldSound::DesolveAudioFile when @p icePickData is set.
 *
 * The world view calls it for type-13 resources (world audio files).
 *
 * @param icePickData  the world audio file data, or 0
 */
void cWorldSound::PurgeWorldAudioFile(char* icePickData)
{
    if (icePickData != 0) {
        DesolveAudioFile(icePickData);
    }
}
#endif

#ifdef SKIP_ASM
// The head of a world audio (IcePick) file (name ours): On Tour's CreateAudioGrid takes the same list and count.
struct sIcePickData {
    signed char mWrongEndian;       // 0x00 [O] On Tour logs "World Audio Data File is the wrong endian!" when set
    char unk_001[0xB];              // 0x01 not read here
    int mNumInstAudio;              // 0x0C [U] the count of the records
    tInstanceAudio mInstAudio[1];   // 0x10 [U] the records
};
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", func_002B6B50);
#ifdef SKIP_ASM
/**
 * Resolves a loaded world audio file: each record's data offset becomes a pointer and its resource id the instance (0
 * when that is not loaded), which points back at the record; then files the records in the grid (CreateAudioGrid).
 *
 * @param pIcePickData  the world audio file data
 * @return CreateAudioGrid's 1, or 0 when there is no data or it is of the wrong endian
 */
int cWorldSound::ResolveAudioFile(char* pIcePickData)
{
    if (pIcePickData == 0) {
        return 0;
    }
    sIcePickData* file = (sIcePickData*)pIcePickData;
    if (file->mWrongEndian != 0) {
        return 0;
    }
    int n = file->mNumInstAudio;
    tInstanceAudio* list = file->mInstAudio;
    tInstanceAudio* e = list;
    for (int i = 0; i < n; i++, e++) {
        e->mpAudioData = (tAudioData*)(pIcePickData + (int)e->mpAudioData);
        tResourceID rid((unsigned int)e->mpInstance);    // PORT: the file holds an id where the pointer goes
        if (rid != tResourceID::Invalid()) {
            e->mpInstance = cWorld::getTheWorld()->getInstanceResource(rid);
        } else {
            e->mpInstance = 0;
        }
        if (e->mpInstance != 0) {
            e->mpInstance->m_pInstanceAudio = e;
        }
    }
    return CreateAudioGrid(pIcePickData, list, n);
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", DesolveAudioFile__11cWorldSoundPc);
#ifdef SKIP_ASM
/**
 * Removes every active audio instance of a world audio file from the audio grid (RemoveInstanceFromGrid).
 *
 * @param pIcePickData  the world audio file data (On Tour pIcePickData)
 * @return true
 */
bool cWorldSound::DesolveAudioFile(char* pIcePickData)
{
    sIcePickData* list = (sIcePickData*)pIcePickData;
    int n = list->mNumInstAudio;
    tInstanceAudio* entries = list->mInstAudio;
    for (int i = 0; i < n; i++) {
        tInstanceAudio* entry = &entries[i];
        if (entry->mpInstance != 0) {
            RemoveInstanceFromGrid(entry);
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", CreateAudioGrid__11cWorldSoundPcP14tInstanceAudioi);
#ifdef SKIP_ASM
extern "C" void AddInstanceToGrid__11cWorldSoundP14tInstanceAudio(cWorldSound* self, tInstanceAudio* e);

/**
 * Adds every active audio instance in a list to the audio grid (cWorldSound::AddInstanceToGrid); returns 1.
 *
 * @param icePickData  the world audio file data (not used)
 * @param entries  the 0x18-byte audio instances
 * @param n  their count
 * @return 1
 */
int cWorldSound::CreateAudioGrid(char* icePickData, tInstanceAudio* entries, int n)
{
    for (int i = 0; i < n; i++) {
        if (entries[i].mpInstance != 0) {
            AddInstanceToGrid(&entries[i]);
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", CalcInstAudioBoundingBox__11cWorldSoundP14tInstanceAudioR8t3VectorT2);
#ifdef SKIP_ASM
/**
 * Computes an audio instance's world bounding box from its audio volumes (CalcAudioVolumeBox) and its object position.
 *
 * Starts from +-10000, merges each volume record's box (the records follow the collision triggers after the
 * tAudioData header; 0x1C, 0x30, 0x30 or 0x18 bytes by type) and offsets both corners by the instance's position
 * (mpInstance's transform).
 *
 * @param entry  the audio instance
 * @param lo  receives the minimum corner
 * @param hi  receives the maximum corner
 */
void cWorldSound::CalcInstAudioBoundingBox(tInstanceAudio* entry, t3Vector& lo, t3Vector& hi)
{
    lo = t3Vector(10000.0f, 10000.0f, 10000.0f);
    hi = t3Vector(-10000.0f, -10000.0f, -10000.0f);
    tAudioData* info = entry->mpAudioData;
    char* base = (char*)&info[1]; // the collision triggers follow the header
    char* cursor = base + info->m_iNumCollisionTriggers * 4;
    for (int i = 0; i < info->m_iNumVolumes; i++) {
        t3Vector recMin;
        t3Vector recMax;
        CalcAudioVolumeBox((tAudioVolume*)cursor, recMin, recMax);
        if (recMin.x < lo.x) lo.x = recMin.x;
        if (recMin.y < lo.y) lo.y = recMin.y;
        if (recMin.z < lo.z) lo.z = recMin.z;
        if (recMax.x > hi.x) hi.x = recMax.x;
        if (recMax.y > hi.y) hi.y = recMax.y;
        if (recMax.z > hi.z) hi.z = recMax.z;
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
    tInstanceRecord* obj = entry->mpInstance;
    lo.x += obj->m_fmTransform.m[3][0];
    lo.y += obj->m_fmTransform.m[3][1];
    lo.z += obj->m_fmTransform.m[3][2];
    hi.x += obj->m_fmTransform.m[3][0];
    hi.y += obj->m_fmTransform.m[3][1];
    hi.z += obj->m_fmTransform.m[3][2];
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", CalcAudioVolumeBox__11cWorldSoundP12tAudioVolumeR8t3VectorT2);
#ifdef SKIP_ASM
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

/**
 * Computes the local bounding box of one audio volume record by its type.
 *
 * Spheres, cones and ambient volumes (kAUDIO_VOLUME_SPHERE, _CONE and _AMBIENT) use centre +- radius; an ellipse
 * (kAUDIO_VOLUME_ELLIPSE) builds an orthonormal basis from its axis (m_f3dir) and the z axis and extends the centre by
 * its three half-extents along it.
 *
 * @param pAVol  the volume record (tAudioVolumeSphere / Ellipse / Cone / Ambient by m_eType)
 * @param t3min  receives the minimum corner
 * @param t3max  receives the maximum corner
 */
void cWorldSound::CalcAudioVolumeBox(tAudioVolume* pAVol, t3Vector& t3min, t3Vector& t3max)
{
    switch (pAVol->m_eType)
    {
    case kAUDIO_VOLUME_SPHERE:
    {
        tAudioVolumeSphere* sphere = (tAudioVolumeSphere*)pAVol;
        t3min.x = sphere->m_f3pos[0] - sphere->m_fRadius;
        t3min.y = sphere->m_f3pos[1] - sphere->m_fRadius;
        t3min.z = sphere->m_f3pos[2] - sphere->m_fRadius;
        t3max.x = sphere->m_f3pos[0] + sphere->m_fRadius;
        t3max.y = sphere->m_f3pos[1] + sphere->m_fRadius;
        t3max.z = sphere->m_f3pos[2] + sphere->m_fRadius;
        break;
    }
    case kAUDIO_VOLUME_ELLIPSE:
    {
        tAudioVolumeEllipse* ellipse = (tAudioVolumeEllipse*)pAVol;
        t3Vector axisDir;
        t3Vector sideDir;
        t3Vector upDir;
        t3Vector z;
        axisDir = t3Vector(ellipse->m_f3dir[0], ellipse->m_f3dir[1], ellipse->m_f3dir[2]);
        z = t3Vector(0.0f, 0.0f, 1.0f);
        sideDir = Cross_2B6F40(z, axisDir);
        sideDir = sideDir * (1.0f / SqrtF(sideDir.x * sideDir.x + sideDir.y * sideDir.y + sideDir.z * sideDir.z));
        upDir = Cross_2B6F40(axisDir, sideDir);
        t3min = t3Vector(ellipse->m_f3pos[0], ellipse->m_f3pos[1], ellipse->m_f3pos[2]);
        t3max = t3Vector(ellipse->m_f3pos[0], ellipse->m_f3pos[1], ellipse->m_f3pos[2]);
        t3min -= axisDir * ellipse->m_f3radius[0] + sideDir * ellipse->m_f3radius[1] + upDir * ellipse->m_f3radius[2];
        t3max += axisDir * ellipse->m_f3radius[0] + sideDir * ellipse->m_f3radius[1] + upDir * ellipse->m_f3radius[2];
        break;
    }
    case kAUDIO_VOLUME_CONE:
    {
        tAudioVolumeCone* cone = (tAudioVolumeCone*)pAVol;
        t3min.x = cone->m_f3pos[0] - cone->m_fRadius;
        t3min.y = cone->m_f3pos[1] - cone->m_fRadius;
        t3min.z = cone->m_f3pos[2] - cone->m_fRadius;
        t3max.x = cone->m_f3pos[0] + cone->m_fRadius;
        t3max.y = cone->m_f3pos[1] + cone->m_fRadius;
        t3max.z = cone->m_f3pos[2] + cone->m_fRadius;
        break;
    }
    case kAUDIO_VOLUME_AMBIENT:
    {
        tAudioVolumeAmbient* ambient = (tAudioVolumeAmbient*)pAVol;
        t3min.x = ambient->m_f3pos[0] - ambient->m_fRadius;
        t3min.y = ambient->m_f3pos[1] - ambient->m_fRadius;
        t3min.z = ambient->m_f3pos[2] - ambient->m_fRadius;
        t3max.x = ambient->m_f3pos[0] + ambient->m_fRadius;
        t3max.y = ambient->m_f3pos[1] + ambient->m_fRadius;
        t3max.z = ambient->m_f3pos[2] + ambient->m_fRadius;
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", AddInstanceToGrid__11cWorldSoundP14tInstanceAudio);
#ifdef SKIP_ASM
struct sWtCell_7318 {
    int level;
    int x, y, z;
};
struct sWtRoot_7318 {
    sWtCell_7318 cell;
    void* node;
};

extern "C" void nash_Nash_findkey(void* out, const void* box);

static inline void insert_7318(char* w, void* item, const tBoundBox* box)
{
    sWtCell_7318 c;
    nash_Nash_findkey(&c, box);
    sWtRoot_7318* r = (sWtRoot_7318*)w;
    sWtRoot_7318* rx = c.x < 0 ? r + 4 : r;
    sWtRoot_7318* ry = c.y < 0 ? rx + 2 : rx;
    nash_Octant* rz = (nash_Octant*)(c.z < 0 ? ry + 1 : ry);
    rz->addnode(2, (nash_Node*)item, (nash_CellKey*)&c);
}

/**
 * Inserts an audio instance into the world octree (the game's BXNash) by its bounding box, tagging its space node as
 * type 5 (kSNT_AudioVolume).
 *
 * Skips null, inactive or volume-less instances; the box comes from cWorldSound::CalcInstAudioBoundingBox and the cell from nash_Nash_findkey.
 *
 * @param entry  the audio instance
 */
void cWorldSound::AddInstanceToGrid(tInstanceAudio* entry)
{
    tInstanceAudio* trig = entry;
    if (trig == 0 || trig->mpInstance == 0 || trig->mpAudioData->m_iNumVolumes == 0) {
        return;
    }
    t3Vector min;
    t3Vector max;
    CalcInstAudioBoundingBox(trig, min, max);
    char* w = (char*)cAudioInterface::getGame()->BXNash;
    trig->mSpaceNode.type = 5; // kSNT_AudioVolume
    float one = 1.0f;
    tBoundBox box;
    box.MinPoint.x = min.x;
    box.MinPoint.y = min.y;
    box.MinPoint.z = min.z;
    box.MinPoint.w = one;
    box.MaxPoint.x = max.x;
    box.MaxPoint.y = max.y;
    box.MaxPoint.z = max.z;
    box.MaxPoint.w = one;
    insert_7318(w, trig, &box);
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldsound", RemoveInstanceFromGrid__11cWorldSoundP14tInstanceAudio);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

static inline void GetCell_2B7410(nash_CellKey* key, tBoundBox* box)
{
    nash_Nash_findkey(key, box);
}
static inline void Remove_2B7410(nash_Octant* octant, tInstanceAudio* e, nash_CellKey* key)
{
    octant->rootcell->remnode(2, (nash_Node*)e, key, &octant->rootkey);
}
// The octant on one axis of the key: the first for a coordinate >= 0, else the one @p step octants on.
static inline nash_Octant* Child_2B7410(nash_Octant* octant, int coord, int step)
{
    return coord > -1 ? octant : octant + step;
}

/**
 * Removes an audio instance from the world octree and from both viewport overlap lists (cWorldSound::RemoveInstanceFromOverlapList).
 *
 * Skips null, inactive or volume-less instances; frees a cell's item list when it becomes empty.
 *
 * @param instAudio  the audio instance
 */
void cWorldSound::RemoveInstanceFromGrid(tInstanceAudio* instAudio)
{
    if (instAudio == 0) return;
    if (instAudio->mpInstance == 0) return;
    if (instAudio->mpAudioData->m_iNumVolumes == 0) return;
    t3Vector lo;
    t3Vector hi;
    CalcInstAudioBoundingBox(instAudio, lo, hi);
    cBXNash* base = cAudioInterface::getGame()->BXNash;
    tBoundBox box;
    box.MinPoint.x = lo.x;
    box.MinPoint.y = lo.y;
    box.MinPoint.z = lo.z;
    box.MinPoint.w = 1.0f;
    box.MaxPoint.x = hi.x;
    box.MaxPoint.y = hi.y;
    box.MaxPoint.z = hi.z;
    box.MaxPoint.w = 1.0f;
    base->deletecount++;
    nash_CellKey cell;
    GetCell_2B7410(&cell, &box);
    nash_Octant* octant = Child_2B7410(Child_2B7410(Child_2B7410(&base->octant[0][0][0], cell.x, 4), cell.y, 2), cell.z,
            1);
    Remove_2B7410(octant, instAudio, &cell);
    if (octant->rootcell->empty()) {
        operator_delete((int*)octant->rootcell);
        octant->rootcell = 0;
    }
    RemoveInstanceFromOverlapList(instAudio);
}
#endif
