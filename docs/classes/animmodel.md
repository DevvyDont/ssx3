# cAnimModel: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/animation/animmodel.h)

cAnimModel: a skinned model made of parts, each with up to 4 LOD slots, plus a bone array and bone
matrices. cRider::mAnimModel points to one.

This is a FLAT layout built from how the matched methods in animation/animmodel use each offset
(2026-10-17). It replaces 43 per-function overlay structs. Unlike ai/rider.h there is no preview evidence:
the July preview has no accessors for this class. Only "cAnimModel", "ModelPart" and "LOD" are EA's own
words (cAnimModel::addModelPartLOD, cAnimModel::compile). Every other name is ours, from usage, and the
comment says which function shows it. Unknown size; only the fields below are known.

## Member by member

### `cAnimModel`

| Offset | Member | Evidence |
|---|---|---|
|  | `MaxModelParts` | *[O]* cAnimModel::MaxModelParts (init(int maxModels, int maxModelVariants)); *[R]* cAnimModel::init stores its count here and allocates count * 0x58 parts (view cAnimModel_init_sPool count) [lstruct L2] |
|  | `AllowVariance` | *[O]* cAnimModel::AllowVariance (bool there); *[R]* cAnimModel::compile stores its second argument here (On Tour compile(bool allowVariance)); *[U]* nonzero: draw each part's current variant, else one call with MatrixTable (cAnimModel::render) |
|  | `MorphChannels` | *[O]* float*; *[R]* cAnimModel::compile allocates it ("MorphChannels") |
|  | `NumTextureFiles` | *[O]* cAnimModel::NumTextureFiles; *[R]* cAnimModel::init zeroes it (view cAnimModel_init_sPool field_0x60); *[U]* cAnimModel_addTextureFile appends at TextureFiles[NumTextureFiles++] (view sAnimModelList count) [lstruct L2] |
|  | `TextureFiles` | *[O]* cAnimModel::TextureFiles (const char*[50]; 0xC8 bytes end exactly at NumTextureRefs 0x12C, as in On Tour); *[U]* addTextureFile stores its data argument (view sAnimModelList items) [lstruct L2] |
|  | `NumTextureRefs` | *[O]* cAnimModel::NumTextureRefs (+0x78C there, 0x14 before ScaleVect, as here); *[R]* cAnimModel::cAnimModel clears it between NumModelParts and BoneOffset, the same store order as On Tour's ctor (NumModelParts, NumTextureRefs, TextureRefs, BoneOffset) |
|  | `TextureRefs` | *[O]* cAnimModel::TextureRefs (+0x790); *[R]* cAnimModel::cAnimModel clears it (see NumTextureRefs) |
