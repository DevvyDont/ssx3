#ifndef ANIMATION_ANIMMODEL_H
#define ANIMATION_ANIMMODEL_H

// cAnimModel: a model with bones, a rider or a character of the front end. It is put together from parts (body, head,
// board, equipment), each at up to four levels of detail. The names are EA's, from SSX On Tour's debug data
// (docs/classes/animmodel.md).

#include "common.h"
#include "bx/memory.h"
#include "layout.h"
#include "bx/math3d.h"
#include "bx/matrixvu.h"

struct tARGB;
struct tMdfBlendedMatrix;
struct tMdfBone;
struct tMdfHotSpot;
struct tMdfModelHeader;
struct tMdfMorphTargetInfo;
struct tTextureRef;             // render/ps2graphicsman.h

// The matrices of the vertices that follow more than one bone.
struct tBlendedMatrixTable {
    int NumEntries;                 // 0x0
    tMdfBlendedMatrix* Table;       // 0x4
};

// A part's geometry, one of several to choose from.
struct tModelPartVariant {
    tMdfModelHeader* Header;        // 0x0
    char* Data;                     // 0x4 what the header's offsets are from
    tBlendedMatrixTable BlendTable; // 0x8 if the model has variants to choose from (AllowVariance)
};

// A part at one level of detail.
struct tModelPartData {
    bool used;                      // 0x0 enabled
    tModelPartVariant* Variants;    // 0x4 MaxModelVariants of them (name ours)
};

// Part of a model: the body, the head, the board, a piece of equipment.
struct tModelPartRef {
    enum { kNumLODs = 4 };
    enum { kPartBoots = 1, kPartBoard = 2 };        // (names ours)

    int PartID;                     // 0x00
    int PartBoneOffset;             // 0x04 its first bone among the model's
    int PartMorphOffset;            // 0x08 its first weight in MorphChannels
    int PartMorphIndex;             // 0x0C -1: it does not morph
    ulong PartMask;                 // 0x10 its bones' bits, and after all the bones' one for its morphing
    tModelPartData ModelLOD[kNumLODs]; // 0x18
    tMdfBone* Bones;                // 0x38
    tMdfHotSpot* HotSpots;          // 0x3C
    tMdfMorphTargetInfo* MorphTargInfo; // 0x40
    int NumBones;                   // 0x44
    int NumHotSpots;                // 0x48
    int NumMorphTargs;              // 0x4C
    int ActiveVariant;              // 0x50
    int unk_54;
};

// 0x20 bytes per bone (cAnimModel::bones).
struct sAnimModelBone {
    t4Vector pos;               // 0x00 translated with the model (cAnimModel::applyOffset)
    t4Vector rot;               // 0x10 a quaternion x, y, z, w (cRider::checkRailBoardCollisions)
};

struct t4Vector;

struct cBxReplayFrame;

struct tAnimBlendFrame;    // animation/animsequencer.h

struct cAnimModel {
    int MaxModelParts;              // 0x000
    int MaxModelVariants;           // 0x004
    int NumModelParts;              // 0x008
    tModelPartRef* ModelRefs;       // 0x00C after compile by PartID
    int TotalBones;                 // 0x010
    int MaxPartID;                  // 0x014
    int AllowVariance;              // 0x018 each part is drawn as one of its variants, else all of them together
    int* PartModelOffset;           // 0x01C by PartID: where it is in ModelRefs, -1 for none
    int* BoneChannelOffset;         // 0x020 by bone: its first channel in an animation
    t4Vector* BoneOffset;           // 0x024 by bone: where it is from its parent
    tQuaternion* BoneQuaternion;    // 0x028 and how it is turned
    sAnimModelBone* SkelPoses;      // 0x02C by bone: both, in the world
    t4Matrix* SkelMatrices;         // 0x030 the same as a matrix
    t4Matrix* SkelMatricesScaled;   // 0x034 with ScaleVect on it
    t4Matrix* InvDefaultMatrices;   // 0x038 from the model as it was made to a bone's own space
    float* MorphChannels;           // 0x03C how much of each morph target there is
    tBlendedMatrixTable MatrixTable[tModelPartRef::kNumLODs]; // 0x040 without AllowVariance
    int NumTextureFiles;            // 0x060
    const char* TextureFiles[50];   // 0x064
    int NumTextureRefs;             // 0x12C
    tTextureRef* TextureRefs;       // 0x130
    char unk_134[0xC];              // 0x134
    t4Vector ScaleVect;             // 0x140 along a bone, and across it twice
    ulong AllEnabledPartsMask;      // 0x150 tModelPartRef::PartMask of what is enabled
    ulong AnimMinPartsMask;         // 0x158 and of what moves when only the least does

    t4Matrix* getSkelMatrices() const { return SkelMatrices; }
    // A bone in the world (names ours), and with the model's scale on it.
    const t4MatrixVU& getBone(int bone) const { return static_cast<const t4MatrixVU&>(SkelMatrices[bone]); }
    const t4MatrixVU& getScaledBone(int bone) const
    {
        return static_cast<const t4MatrixVU&>(SkelMatricesScaled[bone]);
    }
    t4Vector getBonePosition(int bone) const { return getBone(bone).getOffset(); }
    tPose* getSkelPose() { return (tPose*)SkelPoses; }      // one for each bone
    /** Where a bone sits from its parent, at the model's size. */
    t4Vector getBoneOffset(int bone) const
    {
        return t4Vector(BoneOffset[bone].x * ScaleVect.x, BoneOffset[bone].y * ScaleVect.y,
                        BoneOffset[bone].z * ScaleVect.z, BoneOffset[bone].w * ScaleVect.w);
    }
    const tQuaternion& getBoneQuaternion(int bone) const { return (const tQuaternion&)BoneQuaternion[bone]; }
    tPose& getSkelPose(int bone) { return ((tPose*)SkelPoses)[bone]; }
    const tPose& getSkelPose(int bone) const { return ((tPose*)SkelPoses)[bone]; }

    /** Where a frame of an animation has the root bone of part @p partID (the identity when it has no such part). */
    tPose getFrameRoot(const tAnimBlendFrame& frame, int partID);

    void addModelPartLOD(int lod, tMdfModelHeader* modelPart, int variant);
    bool isPartEnabled(int partID, int lod) const;
    bool isPartEnabled(int partID) const { return isPartEnabled(partID, 0); }
    void addAnimMinPart(int partID);
    void buildSkelMatrices();
    void applyOffset(const t4Vector& offset);
    int getBoneSkelIndex(int partID, const char* name);
    ulong getGraftMask(int partID, const char* names);
    void setModelPartVariant(int partID, int variant);
    void render(int lod, bool additiveBoard, int additivePlayer);
    void rendershadow(int lod, const tARGB& boardcol, const tARGB& shdwcol);
    void readFromReplayFrame(cBxReplayFrame* data);
    void setScale(float lengthScale, float widthScale);
    void setSkelMatrix(int boneidx, sAnimModelBone* pose);
    void blend(int numFrames, const tAnimBlendFrame* frames, int animMinParts);
    void transform(const tPose* roots);
    void writeToReplayFrame(cBxReplayFrame* data);
    void init(int maxModels, int maxModelVariants);
    void addTextureFile(const void* data);
    void enablePart(int partID, int lod);
    void disablePart(int partID, int lod);
    void disablePart(int partID) { disablePart(partID, -1); }        // at every level of detail
    void compile(bool allowVariance);
    void disableAllParts();

    cAnimModel();
    ~cAnimModel();
    static void operator delete(void* p) { operator_delete((int*)p); }
    t4Vector transformHotSpot(int partID, int index);
};

CHECK_OFFSET(tBlendedMatrixTable, NumEntries, 0x0);
CHECK_OFFSET(tBlendedMatrixTable, Table, 0x4);
CHECK_SIZE(tBlendedMatrixTable, 0x8);
CHECK_OFFSET(tModelPartVariant, BlendTable, 0x8);
CHECK_OFFSET(tModelPartRef, PartMorphOffset, 0x08);
CHECK_OFFSET(tModelPartRef, PartMorphIndex, 0x0C);
CHECK_OFFSET(tModelPartRef, PartMask, 0x10);
CHECK_OFFSET(tModelPartRef, ModelLOD, 0x18);
CHECK_OFFSET(tModelPartRef, Bones, 0x38);
CHECK_OFFSET(tModelPartRef, MorphTargInfo, 0x40);
CHECK_OFFSET(tModelPartRef, NumBones, 0x44);
CHECK_OFFSET(tModelPartRef, NumHotSpots, 0x48);
CHECK_OFFSET(tModelPartRef, NumMorphTargs, 0x4C);
CHECK_OFFSET(tModelPartRef, ActiveVariant, 0x50);
CHECK_OFFSET(cAnimModel, MaxModelParts, 0x0);
CHECK_OFFSET(cAnimModel, MaxModelVariants, 0x4);
CHECK_OFFSET(cAnimModel, NumModelParts, 0x8);
CHECK_OFFSET(cAnimModel, ModelRefs, 0xC);
CHECK_OFFSET(cAnimModel, TotalBones, 0x10);
CHECK_OFFSET(cAnimModel, MaxPartID, 0x14);
CHECK_OFFSET(cAnimModel, AllowVariance, 0x18);
CHECK_OFFSET(cAnimModel, PartModelOffset, 0x1C);
CHECK_OFFSET(cAnimModel, BoneChannelOffset, 0x20);
CHECK_OFFSET(cAnimModel, BoneOffset, 0x24);
CHECK_OFFSET(cAnimModel, BoneQuaternion, 0x28);
CHECK_OFFSET(cAnimModel, SkelPoses, 0x2C);
CHECK_OFFSET(cAnimModel, SkelMatrices, 0x30);
CHECK_OFFSET(cAnimModel, SkelMatricesScaled, 0x34);
CHECK_OFFSET(cAnimModel, InvDefaultMatrices, 0x38);
CHECK_OFFSET(cAnimModel, MatrixTable, 0x40);
CHECK_OFFSET(cAnimModel, NumTextureFiles, 0x60);
CHECK_OFFSET(cAnimModel, TextureFiles, 0x64);
CHECK_OFFSET(cAnimModel, NumTextureRefs, 0x12C);
CHECK_OFFSET(cAnimModel, TextureRefs, 0x130);
CHECK_OFFSET(cAnimModel, ScaleVect, 0x140);
CHECK_OFFSET(cAnimModel, AllEnabledPartsMask, 0x150);
CHECK_OFFSET(cAnimModel, AnimMinPartsMask, 0x158);
CHECK_SIZE(tModelPartRef, 0x58);
typedef char check_sAnimModelBone_size[(sizeof(sAnimModelBone) == 0x20) ? 1 : -1];
CHECK_SIZE(tModelPartVariant, 0x10);

#endif
