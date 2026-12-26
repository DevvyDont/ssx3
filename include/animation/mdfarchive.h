#ifndef ANIMATION_MDFARCHIVE_H
#define ANIMATION_MDFARCHIVE_H

// cMdfArchive: an animation (MDF) archive in memory: the raw archive, its header, the model headers and the model data.
// Methods in animation/mdfarchive and animation/mdfarchive.
//
// Size 0x10 (On Tour's; retail's methods reach Data at size - 4). Member names, order and offsets are EA's, from SSX On
// Tour's PSP DWARF ([O]), and every retail access through `this` falls on a member start (tools/gen/self_offsets.py).

#include "layout.h"
#include "bx/math3d.h"
#include "bx/memory.h"

struct tMdfArchive;
struct tMdfModelHeader;

// The header of a loaded MDF (model) archive (On Tour struct tMdfArchive, 0xC). [O] cMdfArchive::linkArchive(const
// tMdfArchive* archive); [U] cMdfArchive_linkArchive: ModelHeaders = archive + mHeaderOffset (lh +0x6), Data = archive +
// mBodyOffset (lw +0x8); cMdfArchive::findModelPart / getModelPartPtr loop over mNumModels (lh +0x4).
struct tMdfArchive {
    int unk_00;                     // 0x0 [O] mCookie (not read in retail)
    short mNumModels;               // 0x4 [O]; [U] findModelPart / getModelPartPtr loop bound
    short mHeaderOffset;            // 0x6 [O]; [U] linkArchive: ModelHeaders = archive + it
    int mBodyOffset;                // 0x8 [O]; [U] linkArchive: Data = archive + it
};

CHECK_OFFSET(tMdfArchive, unk_00, 0x0);
CHECK_OFFSET(tMdfArchive, mNumModels, 0x4);
CHECK_OFFSET(tMdfArchive, mHeaderOffset, 0x6);
CHECK_OFFSET(tMdfArchive, mBodyOffset, 0x8);
CHECK_SIZE(tMdfArchive, 0xC);

// One model part's header in an MDF archive (On Tour struct tMdfModelHeader : tMsfModelHeader, 0x50 there; 0x60 here).
// cMdfArchive::ModelHeaders points at an array of them. [U] cMdfArchive::getModelPartByIndex copies the 0x60-byte
// header of part i (stride 0x60), tags the copy "MdfModel <mName>" and unpacks mDataSize bytes from Data + mDataOffset
// behind it (view sMdfPart_00314CB0); cAnimModel::addModelPartLOD takes the bone and hot-spot tables at data +
// mOffsetBones / mOffsetHotSpots. Retail agrees with On Tour through 0x1C; its counts sit 8 bytes later than On Tour's
// (numBones at 0x4A, not 0x42), so the rest is not placed. [Staged by views2 group A.]
struct tMdfBlendedMatrix;
struct tMpfMatrixBlock;

struct tMdfModelHeader {
    char mName[16];                 // 0x00 [O]; [U] getModelPartByIndex: the "MdfModel %s" tag
    int mDataOffset;                // 0x10 [O]; [U] getModelPartByIndex: Data + it
    int mDataSize;                  // 0x14 [O]; [U] getModelPartByIndex: the unpacked size (0: no data)
    int mOffsetBones;               // 0x18 [O]; [U] addModelPartLOD: the tMdfBone table (sAnimModelPart::boneNames)
    int mOffsetHotSpots;            // 0x1C [O]; [U] addModelPartLOD: the tMdfHotSpot table (sAnimModelPart +0x3C)
    // The rest, by its use in the renderer (names ours; On Tour's mOffsetMorphTargs .. mFlags are laid out
    // differently). [U] cPS2GraphicsMan::ResolveCharModel turns the offsets into the pointers.
    int mOffsetMeshes;              // 0x20 the tMdfMesh table
    char unk_024[0x8];              // 0x24
    int mOffsetMorphTargs;          // 0x2C [O]; [U] addModelPartLOD: the tMdfMorphTargetInfo table
    int mOffsetMatrixBlocks;        // 0x30
    int mOffsetBlendedMatrices;     // 0x34
    tMdfBlendedMatrix* mBlendedMatrices; // 0x38
    tMpfMatrixBlock* mMatrixBlocks; // 0x3C
    float* mMorphWeights;           // 0x40 [O] ResolveCharModel's morphWeights: one for each morph target
    short mNumBlendedMatrices;      // 0x44
    short mNumMatrixBlocks;         // 0x46
    short mNumMeshes;               // 0x48
    short mNumBones;                // 0x4A
    char unk_04C[0x2];              // 0x4C
    short mNumHotSpots;             // 0x4E
    short mNumMorphTargets;         // 0x50
    signed char mPartID;            // 0x52
    char unk_053[0xD];              // 0x53
};

CHECK_OFFSET(tMdfModelHeader, mName, 0x00);
CHECK_OFFSET(tMdfModelHeader, mDataOffset, 0x10);
CHECK_OFFSET(tMdfModelHeader, mDataSize, 0x14);
CHECK_OFFSET(tMdfModelHeader, mOffsetBones, 0x18);
CHECK_OFFSET(tMdfModelHeader, mOffsetHotSpots, 0x1C);
CHECK_OFFSET(tMdfModelHeader, mOffsetMeshes, 0x20);
CHECK_OFFSET(tMdfModelHeader, mOffsetMatrixBlocks, 0x30);
CHECK_OFFSET(tMdfModelHeader, mBlendedMatrices, 0x38);
CHECK_OFFSET(tMdfModelHeader, mMorphWeights, 0x40);
CHECK_OFFSET(tMdfModelHeader, mNumBlendedMatrices, 0x44);
CHECK_OFFSET(tMdfModelHeader, mNumBones, 0x4A);
CHECK_OFFSET(tMdfModelHeader, mNumMorphTargets, 0x50);
CHECK_SIZE(tMdfModelHeader, 0x60);

// One bone of a model part (On Tour struct tMdfBone, 0x50). [U] cAnimModel::transform walks a part's bone table (stride
// 0x50) and reads the parent index at 0x12 (view sAmBoneInfo_0200); cAnimModel::getBoneSkelIndex / getGraftMask compare
// the names. [Staged by views2 group A.]
struct tMdfBone {
    char mName[16];                 // 0x00 [O]; [U] getBoneSkelIndex compares it
    short mParentPartId;            // 0x10 [O] [U] -1: the root of the skeleton
    short mParentId;                // 0x12 [O]; [U] cAnimModel::transform: the parent bone (lh 0x12)
    // [O] the rest; [U] cAnimModel::getFrameRoot and blend. The mFlip members mirror a pose for a rider who rides the
    // other way round (tAnimBlendFrame::IsFlipped).
    enum { kChan_Offset = 1, kChan_Quaternion = 2 };        // (names ours)
    unsigned short mChanMask;       // 0x14 what its animations have for it
    short mFlipSourceChanID;        // 0x16 whose channels the flipped bone takes
    unsigned char mFlipQuat[4];     // 0x18 for x, y, z, w: which component to take, 4 more: negated
    char unk_01C[0x4];              // 0x1C padding
    t4Vector mOffset;               // 0x20 at rest
    tQuaternion mQuaternion;        // 0x30 at rest
    t4Vector mFlipOffsetScale;      // 0x40
};

CHECK_OFFSET(tMdfBone, mName, 0x00);
CHECK_OFFSET(tMdfBone, mParentPartId, 0x10);
CHECK_OFFSET(tMdfBone, mParentId, 0x12);
CHECK_OFFSET(tMdfBone, mChanMask, 0x14);
CHECK_OFFSET(tMdfBone, mFlipQuat, 0x18);
CHECK_OFFSET(tMdfBone, mFlipOffsetScale, 0x40);
CHECK_SIZE(tMdfBone, 0x50);

// What follows is the geometry of a part, packed for the PS2: [U] cPS2GraphicsMan::ResolveCharModel, DrawCharModel and
// DrawCharShadowModel. tMpfMatrixBlock is EA's name ([P] SetBlendMatrices), the other names are ours.

// The matrices a batch of vertices is skinned with.
struct tMpfMatrixBlock {
    int mNumMatrices;               // 0x0
    int* mMatrixIds;                // 0x4 into the model's blended matrices
};

// A piece of a packet, to be called: the vertices at rest, or for a mesh with morph targets what they add.
struct tMpfPacket {
    char* mPacket;                  // 0x0
    unsigned short* mMorphs;        // 0x4 one block after the other for the targets, each with its size in quadwords
};

struct tMpfBatch {
    tMpfPacket* mPackets;           // 0x0
    int mNumPackets;                // 0x4
};

// The part of a model that has one material.
struct tMdfMesh {
    enum { kSkinned = 0x1, kMorphed = 0x100, kTransparent = 0x8000 };

    unsigned int mFlags;            // 0x00
    int mTexture;                   // 0x04 which tMdfMaterial until ResolveCharModel, then the texture's id
    short mEnvironment;             // 0x08 which environment map (cGraphicsMan::mCharSpecTexID)
    short mGloss;                   // 0x0A how much of it, 0 to 128
    int mNumBatches;                // 0x0C
    tMpfBatch* mBatches;            // 0x10
};

CHECK_SIZE(tMpfMatrixBlock, 0x8);
CHECK_SIZE(tMpfPacket, 0x8);
CHECK_SIZE(tMpfBatch, 0x8);
CHECK_SIZE(tMdfMesh, 0x14);

struct tMdfMaterial {
    char mTexture[16];              // 0x00
    char mEnvironment[4];           // 0x10 "env0" to "env9", or empty
    float mGloss;                   // 0x14
    char unk_18[0x8];               // 0x18
};

CHECK_SIZE(tMdfMaterial, 0x20);

// A morph target.
struct tMdfMorphTargetInfo {
    int mFlipSourceChanID;          // 0x00 [O] whose weight the flipped one takes
};

// One hot spot of a model part (On Tour struct tMdfHotSpot, 0x10: a point fixed to a bone). [U]
// cAnimModel::transformHotSpot reads entry index of the part's table (index << 4): the offset x, y, z and the bone
// (view sAmPoint_0458). [Staged by views2 group A.]
struct tMdfHotSpot {
    t3Vector mOffset;               // 0x00 [O]; [U] transformHotSpot: the point in the bone's space
    int mBoneId;                    // 0x0C [O]; [U] transformHotSpot: the bone it is fixed to
};

CHECK_OFFSET(tMdfHotSpot, mOffset, 0x00);
CHECK_OFFSET(tMdfHotSpot, mBoneId, 0x0C);
CHECK_SIZE(tMdfHotSpot, 0x10);


struct cMdfArchive {
    void* Archive;                  // 0x000 [O]
    tMdfArchive* ArchiveHeader;     // 0x004 [O]
    tMdfModelHeader* ModelHeaders;  // 0x008 [O]
    char* Data;                     // 0x00C [O]

    // Methods bound to their retail symbols by asm labels.
    short getNumModelParts();
    void purge();
    bool findModelPart(const char* name);
    char* getModelPartPtr(const char* name);
    char* getModelPart(const char* name) const;
    int getModelPartPtrByIndex(int index);
    void* getModelPartByIndex(int i) const;
    void linkArchive(char* data) __asm__("cMdfArchive_linkArchive");
    void attachArchive(void* data) __asm__("cMdfArchive_attachArchive__FPvi");
    void attachConstArchive(char* data);
    void loadArchive(int name, int flags);

    // Constructor (bound to its retail symbol) / destructor (g++ 2.95 names it _$_<n>cX).
    cMdfArchive();
    ~cMdfArchive();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(cMdfArchive, Archive, 0x000);
CHECK_OFFSET(cMdfArchive, ArchiveHeader, 0x004);
CHECK_OFFSET(cMdfArchive, ModelHeaders, 0x008);
CHECK_OFFSET(cMdfArchive, Data, 0x00C);
CHECK_SIZE(cMdfArchive, 0x10);

#endif
