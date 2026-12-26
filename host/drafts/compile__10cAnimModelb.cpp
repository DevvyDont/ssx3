// PORT: PS2-only VU0 macro-mode asm; pointers held in int; 64-bit `ulong` masks.
extern char str_ModelRefs[];
extern char D_00489C90[];
extern char D_00489CA0[];
extern char D_00489CB0[];
extern char D_00489CC0[];
extern char D_00489CD0[];
extern char D_00489CE0[];
extern char D_00489CF0[];
extern char D_00489D08[];
extern char D_00489D18[];
extern char D_00489D30[];
extern char D_00489D40[];
extern t4Matrix t4mat_Identity;         // identity
extern sAnimModelBone tPose_Identity;   // rest bone
extern char* cGraphicsMan_TheGraphicsMan_raw __asm__("cGraphicsMan_TheGraphicsMan");
void cMemMan_free(void*);
// MEM_fill is memset; the fill value is passed as an unsigned int here.
extern "C" void MEM_fill_u(void* dst, unsigned int c, int n) __asm__("MEM_fill");
void func_00369890(void* gfx, int n, int items) __asm__("InitTextureFiles__12cGraphicsManiPPCc");
extern "C" void func_00418EF8(void* base, int n, int size, int (*cmp)(void*, void*)) __asm__("qsort");
void* MEM_copy_view(void* d, const void* s, int n) __asm__("MEM_copy");
// Defined in the unit when this draft was scored (now compareAnimModelPartIds).
extern "C" int func_0030DB90(void* self, void* a1) __asm__("compareAnimModelPartIds");
extern "C" void SHAPE_name(void* item, int j, void* out);
extern "C" void func_003696C8(void* gfx, void* in) __asm__("GetTextureID__12cGraphicsManPc");
extern "C" void func_003698A0(void* gfx) __asm__("ResetBlendedMatrixHistory__12cGraphicsMan");

// PORT: PS2-only VU0 inline asm (4x4 matrix copy).
static inline void CopyMat_comp(void* d, const void* s)
{
    Mat4CopyVolatile(d, s);
}

struct sMtx_comp {
    t4vect row[4];
    sMtx_comp() {}
    sMtx_comp(const sMtx_comp& o) { CopyMat_comp(this, &o); }
    sMtx_comp& operator=(const sMtx_comp& o)
    {
        CopyMat_comp(this, &o);
        return *this;
    }
};
struct sVec_comp {
    float x, y, z, w;
    sVec_comp() {}
} __attribute__((aligned(16)));
struct sBone_comp {
    t4Vector pos;
    t4Vector rot;
    sBone_comp() {}
};
// Bone record in a part's bone table (0x50 bytes).
struct sBoneRec_comp {
    char pad0[0x12];
    short parent;               // 0x12
    unsigned short flags;       // 0x14
    char pad16[0xA];
    sVec_comp pos;              // 0x20
    sVec_comp rot;              // 0x30
    char pad40[0x10];
};
struct sVE_comp {
    short delta;
    short index;
    void* fn;
};

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void MulMat_comp(void* d, const void* a, const void* b)
{
    Mat4MulVolatile(d, a, b);
}

// PORT: PS2-only VU0 macro-mode asm: rotation matrix from quaternion q, translation p.
static inline void QuatPos_comp(void* m, const void* q, const void* p)
{
    QuatPosToMat4Volatile(m, *(const t4Vector*)q, *(const t4Vector*)p);
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sMtx_comp operator*(const sMtx_comp& a, const sMtx_comp& b)
{
    sMtx_comp r;
    MulMat_comp(&r, &b, &a);
    return r;
}

static inline sVec_comp Scale_comp(sVec_comp v, float s)
{
    sVec_comp r;
    int t;
    *(t4Vector*)&r = Vec4Scale(*(const t4Vector*)&v, s);
    return r;
}

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline sVec_comp Apply_comp(const void* m, const sVec_comp& v)
{
    sVec_comp out;
    Mat4MulVecOut(*(t4Vector*)&out, *(const t4Vector*)&v, (const float*)m);
    return out;
}

static inline void SetW_comp(sVec_comp* v, float w)
{
    v->w = w;
}

static inline void Swap_comp(float* a, float* b)
{
    float t = *a;
    *a = *b;
    *b = t;
}

// Builds the bone, mask and draw-list tables after all LOD parts were added.
void cAnimModel::compile(bool allowVariance)
{
    cAnimModel* self = this;
    int perPart = allowVariance;
    char item[16];
    char buf[0x3000];
    int cnt;
    self->AllowVariance = perPart;
    if (self->NumModelParts < self->MaxModelParts) {
        tModelPartRef* old = self->ModelRefs;
        self->ModelRefs = (tModelPartRef*)new (str_ModelRefs, 0, 0) char[self->NumModelParts * sizeof(tModelPartRef)];
        for (int i = 0; i < self->NumModelParts; i++) {
            self->ModelRefs[i] = old[i];
        }
        self->MaxModelParts = self->NumModelParts;
        if (old) {
            cMemMan_free(old);
        }
    }
    int nb = 0;
    cnt = 0;
    func_00418EF8(self->ModelRefs, self->NumModelParts, sizeof(tModelPartRef), (int (*)(void*, void*))func_0030DB90);
    int total = 0;
    t4Matrix*& mats = self->SkelMatrices;
    t4Matrix*& mats2 = self->SkelMatricesScaled;
    sAnimModelBone*& bones = self->SkelPoses;
    t4Vector*& lpos = self->BoneOffset;
    tQuaternion*& lrot = self->BoneQuaternion;
    t4Matrix*& world = self->InvDefaultMatrices;
    self->MaxPartID = self->ModelRefs[self->NumModelParts - 1].PartID;
    int* first = new (D_00489C90, 0x100, 0) int[self->MaxPartID + 1];
    MEM_fill_u(first, 0xFFFFFFFF, (self->MaxPartID + 1) << 2);
    self->PartModelOffset = new (D_00489CA0, 0, 0) int[self->MaxPartID + 1];
    MEM_fill_u(self->PartModelOffset, 0xFFFFFFFF, (self->MaxPartID + 1) << 2);
    int ch = 0;
    for (int i = 0; i < self->NumModelParts; i++) {
        int n = self->ModelRefs[i].NumBones;
        self->ModelRefs[i].PartMask = (((ulong)-1 << (64 - n - nb)) >> (64 - n)) << nb;
        self->ModelRefs[i].PartBoneOffset = nb;
        self->ModelRefs[i].PartMorphOffset = total;
        first[self->ModelRefs[i].PartID] = nb;
        nb += n;
        self->PartModelOffset[self->ModelRefs[i].PartID] = i;
        total += self->ModelRefs[i].NumMorphTargs;
        if (self->ModelRefs[i].NumMorphTargs > 0) {
            self->ModelRefs[i].PartMorphIndex = ch++;
        } else {
            self->ModelRefs[i].PartMorphIndex = -1;
        }
    }
    self->AllEnabledPartsMask = 0;
    for (int i = 0; i < self->NumModelParts; i++) {
        if (self->ModelRefs[i].NumMorphTargs) {
            self->ModelRefs[i].PartMask |= (ulong)1 << (nb + self->ModelRefs[i].PartMorphIndex);
        }
        self->AllEnabledPartsMask |= self->ModelRefs[i].PartMask;
    }
    self->AnimMinPartsMask = 0;
    self->TotalBones = nb;
    mats = (t4Matrix*)new (D_00489CB0, 0, 0) sMtx_comp[nb];
    mats2 = (t4Matrix*)new (D_00489CB0, 0, 0) sMtx_comp[nb];
    bones = (sAnimModelBone*)new (D_00489CC0, 0, 0) sBone_comp[nb];
    for (int i = 0; i < nb; i++) {
        CopyMat_comp(&self->SkelMatrices[i], &t4mat_Identity);
        CopyMat_comp(&self->SkelMatricesScaled[i], &t4mat_Identity);
        self->SkelPoses[i] = tPose_Identity;
    }
    lpos = (t4Vector*)new (D_00489CD0, 0, 0) sVec_comp[nb];
    lrot = (tQuaternion*)new (D_00489CE0, 0, 0) sVec_comp[nb];
    self->BoneChannelOffset = new (D_00489CF0, 0, 0) int[nb];
    int chIdx = 0;
    for (int i = 0; i < self->NumModelParts; i++) {
        int n = self->ModelRefs[i].NumBones;
        sBoneRec_comp* rec = (sBoneRec_comp*)self->ModelRefs[i].Bones;
        for (int j = 0; j < n; j++) {
            self->BoneChannelOffset[self->ModelRefs[i].PartBoneOffset + j] = chIdx;
            unsigned short fl = rec[j].flags;
            if (fl & 1) {
                chIdx += 3;
            }
            if (fl & 2) {
                chIdx += 3;
            }
        }
    }
    if (total) {
        self->MorphChannels = (float*)new (D_00489D08, 0, 0) int[total];
    }
    char* gfx = cGraphicsMan_TheGraphicsMan_raw;
    // race round: the graphics manager through its class (the retail draft read the vptr at +0x10D8 and the
    // texture references at retail offsets; on the host the vptr is at 0)
    cGraphicsMan* gfxMan = (cGraphicsMan*)gfx;
    int nItems = *(int*)((char*)self + 0x60);
    if (nItems > 0) {
        char** items = (char**)((char*)self + 0x64);
        func_00369890(gfx, nItems, (int)items);
        if (self->AllowVariance != 0) {
            for (int k = 0; k < *(int*)((char*)self + 0x60); k++) {
                char** it = &items[k];
                int n = *(int*)(*it + 8);
                for (int j = 0; j < n; j++) {
                    SHAPE_name(*it, j, item);
                    func_003696C8(gfx, item);
                }
            }
        }
    }
    int lod = 0;
    do {
        int i = 0;
        func_003698A0(gfx);
        for (; i < self->NumModelParts; i++) {
            if (self->AllowVariance) {
                for (int r = 0; r < self->MaxModelVariants; r++) {
                    tModelPartVariant* ref = &self->ModelRefs[i].ModelLOD[lod].Variants[r];
                    char* part = (char*)ref->Header;
                    char* data = ref->Data;
                    if (part) {
                        int* extra = 0;
                        if (self->ModelRefs[i].PartMorphIndex >= 0) {
                            extra = (int*)self->MorphChannels + self->ModelRefs[i].PartMorphOffset;
                        }
                        gfxMan->ResolveCharModel((tMdfModelHeader*)part, data, first, cnt, (tMdfBlendedMatrix*)buf,
                                (float*)extra);
                        ref->BlendTable.NumEntries = cnt;
                        if (cnt) {
                            ref->BlendTable.Table = (tMdfBlendedMatrix*)new (D_00489D18, 0x20000000, 0) char[cnt * 12];
                            MEM_copy_view((void*)ref->BlendTable.Table, buf, cnt * 12);
                            cnt = 0;
                        }
                    }
                }
            } else {
                tModelPartVariant* ref = self->ModelRefs[i].ModelLOD[lod].Variants;
                char* part = (char*)ref->Header;
                char* data = ref->Data;
                if (part) {
                    int* extra = 0;
                    if (self->ModelRefs[i].PartMorphIndex >= 0) {
                        extra = (int*)self->MorphChannels + self->ModelRefs[i].PartMorphOffset;
                    }
                    gfxMan->ResolveCharModel((tMdfModelHeader*)part, data, first, cnt, (tMdfBlendedMatrix*)buf,
                            (float*)extra);
                }
            }
        }
        if (self->AllowVariance == 0) {
            self->MatrixTable[lod].NumEntries = cnt;
            if (cnt) {
                self->MatrixTable[lod].Table = (tMdfBlendedMatrix*)new (D_00489D18, 0x20000000, 0) char[cnt * 12];
                MEM_copy_view((void*)self->MatrixTable[lod].Table, buf, cnt * 12);
                cnt = 0;
            }
        }
        lod++;
        func_003698A0(gfx);
    } while (lod < 4);
    if (first) {
        cMemMan_free(first);
    }
    world = (t4Matrix*)new (D_00489D30, 0, 0) sMtx_comp[nb];
    for (int i = 0; i < self->NumModelParts; i++) {
        sBoneRec_comp* rec = (sBoneRec_comp*)self->ModelRefs[i].Bones;
        for (int j = 0; j < self->ModelRefs[i].NumBones; j++) {
            sVec_comp p = rec[j].pos;
            sVec_comp q = rec[j].rot;
            sMtx_comp m;
            QuatPos_comp(&m, &q, &p);
            int parent = rec[j].parent;
            if (parent >= 0) {
                ((sMtx_comp*)self->InvDefaultMatrices)[self->ModelRefs[i].PartBoneOffset + j] = m * ((sMtx_comp*)self->InvDefaultMatrices)[parent];
            } else {
                ((sMtx_comp*)self->InvDefaultMatrices)[self->ModelRefs[i].PartBoneOffset + j] = m;
            }
        }
    }
    for (int i = 0; i < nb; i++) {
        t4Matrix* m = &self->InvDefaultMatrices[i];
        Swap_comp(&m->row[0].y, &m->row[1].x);
        Swap_comp(&m->row[0].z, &m->row[2].x);
        Swap_comp(&m->row[1].z, &m->row[2].y);
        sVec_comp t = Scale_comp(*(sVec_comp*)&m->row[3], -1.0f);
        t.w = 0.0f;
        t = Apply_comp(m, t);
        SetW_comp(&t, 1.0f);
        *(sVec_comp*)&m->row[3] = t;
    }
    for (int k = 0; k < 4; k++) {
        for (int i = 0; i < self->NumModelParts; i++) {
            if (self->AllowVariance) {
                for (int r = 0; r < self->MaxModelVariants; r++) {
                    tModelPartVariant* ref = &self->ModelRefs[i].ModelLOD[k].Variants[r];
                    if (ref->Header) {
                        gfxMan->InitCharModelPart((tMdfModelHeader*)ref->Header, ref->BlendTable.NumEntries,
                                (tMdfBlendedMatrix*)ref->BlendTable.Table, 0);
                    }
                }
            } else {
                tModelPartVariant* ref = self->ModelRefs[i].ModelLOD[k].Variants;
                if (ref->Header) {
                    gfxMan->InitCharModelPart((tMdfModelHeader*)ref->Header, self->MatrixTable[k].NumEntries,
                            (tMdfBlendedMatrix*)self->MatrixTable[k].Table, 0);
                }
            }
        }
    }
    if (!self->AllowVariance) {
        *(int*)((char*)self + 0x12C) = gfxMan->mNumTexRefs;
        *(char**)((char*)self + 0x130) = new (D_00489D40, 0, 0) char[*(int*)((char*)self + 0x12C) * 12];
        for (int i = 0; i < *(int*)((char*)self + 0x12C); i++) {
            struct sT12 { int a, b, c; };
            ((sT12*)*(char**)((char*)self + 0x130))[i] = ((sT12*)gfxMan->mTexRefs)[i];
        }
    }
}
