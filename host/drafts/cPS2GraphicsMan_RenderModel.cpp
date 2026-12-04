// A 4x4 matrix whose copies go through VU0 (lqc2 / sqc2 of the four rows): the scratchpad matrices and their stack
// temporaries.
struct sMat_RM {
    t4Vector r[4];
    sMat_RM() {}
    // PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
    sMat_RM(const sMat_RM& s)
    {
        Mat4CopyVolatile(this, &s);
    }
    // PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
    sMat_RM& operator=(const sMat_RM& s)
    {
        Mat4CopyVolatile(this, &s);
        return *this;
    }
};

// A t4Vector with constructors: from four floats, or from a three-float record vector plus w.
struct sVec_RM : t4Vector {
    sVec_RM() {}
    sVec_RM(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    sVec_RM(const tf3Vector& v, float aw)
    {
        x = v.m[0];
        y = v.m[1];
        z = v.m[2];
        w = aw;
    }
};

// A mesh's draw context (tMeshContextRecord, not laid out in world/worldrecords.h).
struct sMeshCtx_RM {
    short matIndex;                 // 0x0 index into the material block's record list
    unsigned short flags;           // 0x2 bit 3: adds 0x40000 to the material flags
    int dmaOffset;                  // 0x4 the context's DMA data, relative to the model's (or instance's) base
};

// A material record as RenderModel reads it (tMaterialRecord; +0xC is the flags word).
struct sMatRec_RM {
    short tex0;                     // 0x0 texture id for context 1
    short tex1;                     // 0x2 texture id for context 2
    char pad_0x4[0x8];
    unsigned int flags;             // 0xC blend (0x180000), reflection / env (0x660000) bits
};

// The texture key the defer manager files buckets under (two texture ids, passed as one int).
struct sTexKey_RM {
    short tex0;
    short tex1;
};

union uTexKey_RM {
    sTexKey_RM s;
    int i;
};

extern int cRenderToggles_m_DisableMeshes;
extern int cRenderToggles_m_DisableMeshReflection;
extern int cPS2ScratchPad_freeSpace;
extern t4Matrix t4mat_Identity;
extern sMat_RM D_00504760;
extern "C" void* getRealTimeLights_RM(const tInstanceRecord* obj) __asm__("getRealTimeLights");
extern "C" void vif_appendObjectConstants_RM(cPS2GraphicsMan* self, sMat_RM* mat, sMat_RM* hdr, t4Vector* scale,
                                             const t4Matrix* extraMat, void* src, int flags, char** pp)
    __asm__("vif_appendObjectConstants");
extern "C" unsigned int sDrawState_makeSortKey_RM(cDrawStateList* state, int key) __asm__("sDrawState_makeSortKey");

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void MulMat_RM(sMat_RM* d, const sMat_RM* a, const sMat_RM* b)
{
    Mat4MulVolatile(d, a, b);
}

static inline sMat_RM Mul_RM(const sMat_RM& a, const sMat_RM& b)
{
    sMat_RM d;
    MulMat_RM(&d, &a, &b);
    return d;
}

// PORT: PS2-only VU0 inline asm (scale the rows of a 4x4 matrix by a vector's x, y, z, w).
static inline sMat_RM ScaleRows_RM(const sMat_RM& m, const t4Vector& v)
{
    sMat_RM d;
    // PORT: each row times one component of v (row 0 by x, ..., row 3 by w).
    d.r[0] = Vec4Scale(m.r[0], v.x);
    d.r[1] = Vec4Scale(m.r[1], v.y);
    d.r[2] = Vec4Scale(m.r[2], v.z);
    d.r[3] = Vec4Scale(m.r[3], v.w);
    return d;
}

// PORT: PS2-only VU0 inline asm (4x4 matrix * vector).
static inline t4Vector MulVec_RM(const sMat_RM& m, const t4Vector& v)
{
    t4Vector r;
    r = Mat4MulVec((const t4Matrix*)&m, v);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4Vector Add_RM(const t4Vector& a, const t4Vector& b)
{
    t4Vector r;
    r = Vec4Add(a, b);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4Vector Sub_RM(const t4Vector& a, const t4Vector& b)
{
    t4Vector r;
    r = Vec4Sub(a, b);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4Vector Scale_RM(const t4Vector& v, float s)
{
    t4Vector r;
    int t;
    r = Vec4Scale(v, s);
    return r;
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt; all four components).
static inline t4Vector Norm_RM(const t4Vector& v)
{
    t4Vector r;
    r = Vec4Normalize(v);
    return r;
}

// Component-wise product.
static inline t4Vector MulV_RM(t4Vector a, const t4Vector& b)
{
    t4Vector r;
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    r.z = a.z * b.z;
    r.w = a.w * b.w;
    return r;
}

// PORT: PS2-only VU0 inline asm (net matrix * position, scaled and clamped by mSortZScale, read back from vi1 with
// cfc2.ni as in particle's Depth_A610).
static inline int Depth_RM(cPS2GraphicsMan* self, t4Vector v)
{
    long r;
    if (self->mMatricesValid == 0) {
        self->computeMatrices();
    }
    // PORT: the asm's math, as particle's Depth_A610 host branch: w of the net matrix times v, scaled by
    // mSortZScale.w, clamped to [0, mSortZScale.x], truncated; vmtir keeps the low 16 bits.
    t4Vector viewPoint = Mat4MulVec(&self->mNetMatrix, v);
    float depth = MinOf(MaxOf(viewPoint.w * self->mSortZScale.w, 0.0f), self->mSortZScale.x);
    r = (int)depth & 0xFFFF;
    return (int)r;
}

// Pushes the draw state: the new top is a copy of the current one.
static inline void PushDrawState_RM(cPS2GraphicsMan* self)
{
    sDrawState* ds = self->m_pCurrentDrawState;
    ds[1] = ds[0];
    self->m_pCurrentDrawState = ds + 1;
}

// Writes the depth from Depth_RM into the current draw state: word 1 bits 0-1 = 2, word 2 bits 10-28 = @p z.
static inline void SetDepth_RM(cPS2GraphicsMan* self, int z)
{
    self->m_pCurrentDrawState->m_bitGroups[1] = ((int)self->m_pCurrentDrawState->m_bitGroups[1] & ~3) | 2;
    self->m_pCurrentDrawState->m_bitGroups[2] =
        (self->m_pCurrentDrawState->m_bitGroups[2] & 0xE00003FF) | ((z << 10) & 0x1FFFFC00);
}

// Word 1 / word 2 of the current draw state: w = (w & keep) | set.
static inline void SetW1_RM(cPS2GraphicsMan* self, int keep, int set)
{
    self->m_pCurrentDrawState->m_bitGroups[1] = ((int)self->m_pCurrentDrawState->m_bitGroups[1] & keep) | set;
}

static inline void SetW2_RM(cPS2GraphicsMan* self, int keep, int set)
{
    self->m_pCurrentDrawState->m_bitGroups[2] = ((int)self->m_pCurrentDrawState->m_bitGroups[2] & keep) | set;
}

// The depth-sorted state: the object's depth (Depth_RM of the matrix position) and word 1 bits 0x800000, 0x300000
// and 0x14000.
static inline void SetDepthState_RM(cPS2GraphicsMan* self, const sMat_RM* m)
{
    SetDepth_RM(self, Depth_RM(self, m->r[3]));
    SetW1_RM(self, 0xFE7FFFFF, 0x800000);
    SetW1_RM(self, 0xFFCFFFFF, 0x300000);
    SetW1_RM(self, 0xFFF00FFF, 0x14000);
}

// Queues the packet [start, end) as a deferred draw of the current draw state (as RenderTriStrip's record).
static inline void QueueRecord_RM(cPS2GraphicsMan* self, unsigned int start, unsigned int end, int flag)
{
    cPS2DeferManager* ring = self->mpDeferMan;
    sDrawState* rs = self->m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 0xA28) {
        rs->m_bitGroups[2] = ((int)rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* e = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)ring->mSubmits | 0x30000000));
        e->mDrawState = *rs;
        e->mPacket = start;
        e->mViewIndex = key;
        e->mContinuation = flag;
        e->mTail = end;
    }
}

static inline int Hash8_RM(int k)
{
    return ((k << 5) + k) ^ ((((k >> 8) << 5) + k) >> 8) ^ ((((k >> 16) << 5) + k) >> 16)
        ^ ((((k >> 24) << 5) + k) >> 24);
}

/**
 * Draws a world model instance (slot 95, RenderModel): culls it, builds its matrices in the scratchpad and queues a
 * DMA call of each mesh context's packet data on the defer manager.
 *
 * Returns at once when cRenderToggles_m_DisableMeshes is set or @p opacity is 0. Unless @p flags has 0x400 the instance
 * box (+0x60 / +0x6C) is clipped (ClipBoundBox, slot 93) against mNetMatrix: outside returns; crossing retests against
 * mGuardBandMatrix, and any result but inside sets flags 0x20. A real-time lit instance (+0x8 bit 0x4000) sets flags 1
 * and takes getRealTimeLights's lights. Scratchpad layout (cPS2ScratchPad_freeSpace): +0x0 the scaled object matrix
 * sent to the VU, +0x40 the scale (model vertex scale * instance scale, w 1), +0x80 up to 24 bone matrices, +0x680
 * the unscaled matrix for the lights, +0x6C0 @p BMat (DeformMeshMatrix, slot 94, when +0x92 bit 0 is set), +0x700 the
 * mesh's world matrix, +0x740 the view (GetView, slot 35), +0x780 view * world and +0x7C0 the reflection texture
 * matrix (model flag 2). Without @p animmats, a model with more than one mesh or a non-identity first mesh matrix
 * builds its bone matrices from the mesh hierarchy. Model flag 8 draws every context depth-sorted in a pushed draw
 * state. Each context sets its textures, the blend bits from material flags 0x180000 and the state from flags
 * 0x660000 (some take a preset defer state when @p flags has 0x800), appends vif_appendObjectConstants and a DMA call
 * of its data, and is queued (a bucket for a preset state) or, below full opacity, queued twice (depth pass, then
 * the blended pass with alpha = opacity * 128).
 */
// PORT: uncached (0x30000000) packet pointers held in int; 64-bit DMA tags are `ulong`; VU0 asm in the helpers.
extern "C" void cPS2GraphicsMan_RenderModel(cPS2GraphicsMan* self, const tInstanceRecord* inst,
                                            const tMaterialBlockRecord* material, const t4Matrix& BMat, float opacity,
                                            const t4Matrix* animmats, const t4Matrix* texMat, int flags)
{
    if (cRenderToggles_m_DisableMeshes != 0) {
        return;
    }
    if (opacity == 0.0f) {
        return;
    }
    if (self->mMatricesValid == 0) {
        self->computeMatrices();
    }
    if (!(flags & 0x400)) {
        int clip = self->ClipBoundBox(sVec_RM(inst->m_fvMin.m[0], inst->m_fvMin.m[1], inst->m_fvMin.m[2], 1.0f),
                                     sVec_RM(inst->m_fvMax.m[0], inst->m_fvMax.m[1], inst->m_fvMax.m[2], 1.0f),
                                     self->mNetMatrix);
        if (clip == GM_CLIPCODE_OUTSIDE) {
            return;
        }
        if (clip == GM_CLIPCODE_CROSSING) {
            clip = self->ClipBoundBox(sVec_RM(inst->m_fvMin.m[0], inst->m_fvMin.m[1], inst->m_fvMin.m[2], 1.0f),
                                      sVec_RM(inst->m_fvMax.m[0], inst->m_fvMax.m[1], inst->m_fvMax.m[2], 1.0f),
                                      self->mGuardBandMatrix);
        }
        if (clip != GM_CLIPCODE_INSIDE) {
            flags |= 0x20;
        }
    }
    void* lights = 0;
    if (inst->m_iFlags & 0x4000) {
        flags |= 1;
        lights = getRealTimeLights_RM(inst);
    }
    sMat_RM* spadMat = (sMat_RM*)cPS2ScratchPad_freeSpace;
    t4Vector* scaleVec = (t4Vector*)(cPS2ScratchPad_freeSpace + 0x40);
    sMat_RM* bones = (sMat_RM*)(cPS2ScratchPad_freeSpace + 0x80);
    int lit = flags & 1;
    tModelRecord* model = inst->m_Model;
    unsigned int dmaBase;
    if (lit) {
        dmaBase = (unsigned int)model->m_pDmaData;
    } else {
        dmaBase = *(unsigned int*)inst->unk_098;
    }
    sMat_RM* litMat = bones + 24;
    sMat_RM* bmat = litMat + 1;
    sMat_RM* world = bmat + 1;
    sMatRec_RM** matList = (sMatRec_RM**)((char*)material + 4);
    const t4Matrix* mats = animmats;

    self->m_pCurrentDrawState->m_bitGroups[0] = ((int)self->m_pCurrentDrawState->m_bitGroups[0] & ~0x3C0) | 0xC0;
    self->m_pCurrentDrawState->m_bitGroups[3] &= 0xC0000000;

    float scale = inst->m_fScale;
    *scaleVec = sVec_RM(*(const float*)&model->unk_018[0] * scale, *(const float*)&model->unk_018[4] * scale,
                        *(const float*)&model->unk_018[8] * scale, 1.0f);
    *bmat = *(const sMat_RM*)&BMat;
    if (inst->m_sRenderFlags & 1) {
        self->DeformMeshMatrix(*(t4Matrix*)bmat);
    }
    *world = *bmat;

    if (mats == 0) {
        const tMeshHeirarchyRecord* bone = model->m_MeshHeirarchy;
        *spadMat = ScaleRows_RM(*world, *scaleVec);
        if (model->m_iNumMeshes > 1 || (void*)bone->m_pMeshMatrix != (void*)&t4mat_Identity) {
            float s = inst->m_fScale;
            sVec_RM sv(s, s, s, 1.0f);
            mats = (const t4Matrix*)bones;
            sMat_RM* out = bones;
            for (int i = 0; i < model->m_iNumMeshes; i++, bone++, out++) {
                const sMat_RM* m = (const sMat_RM*)bone->m_pMeshMatrix;
                if (bone->m_iParentID != -1) {
                    sMat_RM local;
                    local.r[0] = m->r[0];
                    local.r[1] = m->r[1];
                    local.r[2] = m->r[2];
                    local.r[3] = MulV_RM(m->r[3], sv);
                    *out = Mul_RM(bones[bone->m_iParentID], local);
                } else {
                    *out = *m;
                    out->r[3] = MulV_RM(out->r[3], sv);
                }
            }
        } else if (lit) {
            *litMat = *bmat;
        }
    }

    sMat_RM* view = world + 1;
    sMat_RM* viewWorld = view + 1;
    sMat_RM* reflMat = view + 2;
    *view = *(const sMat_RM*)self->GetView();
    int reflFlags = 0;
    if (model->unk_010 & 2) {
        sVec_RM mn(inst->m_fvMin, 1.0f);
        sVec_RM mx(inst->m_fvMax, 1.0f);
        sVec_RM origin(0.0f, 0.0f, 0.0f, 1.0f);
        t4Vector center = Scale_RM(Add_RM(mn, mx), 0.5f);
        t4Vector viewCenter = MulVec_RM(*view, center);
        t4Vector toEye = Sub_RM(origin, viewCenter);
        t4Vector a = Norm_RM(sVec_RM(0.0f, toEye.y, toEye.z, 0.0f));
        t4Vector b = Norm_RM(sVec_RM(toEye.x, 0.0f, toEye.z, 0.0f));
        sMat_RM rot;
        rot.r[0].x = b.z;
        rot.r[0].y = 0.0f;
        rot.r[0].z = -b.x;
        rot.r[0].w = 0.0f;
        rot.r[1].x = a.y * b.x;
        rot.r[1].y = a.z;
        rot.r[1].z = a.y * b.z;
        rot.r[1].w = 0.0f;
        rot.r[2].x = a.z * b.x;
        rot.r[2].y = -a.y;
        rot.r[2].z = a.z * b.z;
        rot.r[2].w = 0.0f;
        rot.r[3].x = 0.0f;
        rot.r[3].y = 0.0f;
        rot.r[3].z = 0.0f;
        rot.r[3].w = 1.0f;
        *view = Mul_RM(rot, *view);
        *viewWorld = Mul_RM(*view, *world);
        viewWorld->r[3] = sVec_RM(0.0f, 0.0f, 0.0f, 1.0f);
        *reflMat = Mul_RM(D_00504760, *viewWorld);
        reflFlags = 0x100;
    }
    if (model->unk_010 & 8) {
        PushDrawState_RM(self);
        self->m_pCurrentDrawState->m_bitGroups[2] = ((int)self->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0xE0;
        self->m_pCurrentDrawState->m_bitGroups[1] =
            (self->m_pCurrentDrawState->m_bitGroups[1] & 0xFFBFFFFF) | 0x400000;
    }

    const tMeshHeirarchyRecord* node = model->m_MeshHeirarchy;
    for (int i = 0; i < model->m_iNumMeshes; i++, node++) {
        tMeshRecord* mesh = node->m_Mesh;
        if (mesh == 0 || mesh->m_iNumContexts == 0) {
            continue;
        }
        if (mats != 0) {
            *world = Mul_RM(*bmat, ((const sMat_RM*)mats)[i]);
            if (model->unk_010 & 2) {
                *viewWorld = Mul_RM(*view, *world);
                viewWorld->r[3] = sVec_RM(0.0f, 0.0f, 0.0f, 1.0f);
                *reflMat = Mul_RM(D_00504760, *viewWorld);
            }
            if (lit) {
                *litMat = *world;
            }
            *spadMat = ScaleRows_RM(*world, *scaleVec);
        }
        if (model->m_iNumMeshes > 1 && (flags & 0x1020) == 0x1020) {
            sMat_RM clipMat = Mul_RM(*(const sMat_RM*)&self->mNetMatrix, *world);
            if (self->ClipBoundBox(sVec_RM(mesh->m_fvMin, 1.0f), sVec_RM(mesh->m_fvMax, 1.0f), *(t4Matrix*)&clipMat)
                == GM_CLIPCODE_OUTSIDE) {
                continue;
            }
        }
        for (int j = 0; j < mesh->m_iNumContexts; j++) {
            const sMeshCtx_RM* ctx = ((sMeshCtx_RM**)mesh->m_pContexts)[j];
            const sMatRec_RM* mat = matList[ctx->matIndex];
            unsigned int mflags = mat->flags;
            if (ctx->flags & 8) {
                mflags |= 0x40000;
            }
            self->m_pCurrentDrawState->m_textureState.m_texid[0] = mat->tex0;
            self->m_pCurrentDrawState->m_textureState.m_texid[1] = mat->tex1;
            const t4Matrix* ctxTexMat = texMat;
            int ctxFlags = flags;
            cDrawStateList* state = 0;
            if (cRenderToggles_m_DisableMeshReflection != 0) {
                mflags &= ~0x600000;
            }
            int usePreset = (flags >> 11) & 1;
            switch (mflags & 0x180000) {
            case 0x80000:
                usePreset = 0;
                self->m_pCurrentDrawState->m_bitGroups[0] = ((int)self->m_pCurrentDrawState->m_bitGroups[0] & ~0xC) | 8;
                break;
            case 0x100000:
                usePreset = 0;
                self->m_pCurrentDrawState->m_bitGroups[0] = ((int)self->m_pCurrentDrawState->m_bitGroups[0] & ~0xC) | 4;
                break;
            case 0x180000:
                usePreset = 0;
                self->m_pCurrentDrawState->m_bitGroups[0] = ((int)self->m_pCurrentDrawState->m_bitGroups[0] & ~0xC) | 0xC;
                break;
            default:
                self->m_pCurrentDrawState->m_bitGroups[0] = (int)self->m_pCurrentDrawState->m_bitGroups[0] & ~0xC;
                break;
            }
            if (model->unk_010 & 8) {
                SetW1_RM(self, ~0x7C, 0x1C);
                SetW1_RM(self, ~0xF80, 0x180);
                SetDepthState_RM(self, spadMat);
            } else {
                switch (mflags & 0x660000) {
                case 0x0:
                    if (usePreset) {
                        state = self->mpDeferMan->mpPresetStates[0];
                    } else {
                        SetW1_RM(self, ~0x7C, 4);
                        SetW1_RM(self, ~0xF80, 0x180);
                        SetW1_RM(self, ~3, 0);
                        SetW2_RM(self, 0xE00003FF, 0);
                        SetW1_RM(self, 0xFE7FFFFF, 0x800000);
                        SetW1_RM(self, 0xFFCFFFFF, 0);
                        SetW1_RM(self, 0xFFF00FFF, 0x14000);
                    }
                    break;
                case 0x20000:
                    if (usePreset) {
                        state = self->mpDeferMan->mpPresetStates[2];
                    } else {
                        SetW1_RM(self, ~0x7C, 0x14);
                        SetW1_RM(self, ~0xF80, 0x180);
                        SetW1_RM(self, ~3, 1);
                        SetW2_RM(self, 0xE00003FF, 0);
                        SetW1_RM(self, 0xFE7FFFFF, 0x800000);
                        SetW1_RM(self, 0xFFCFFFFF, 0x300000);
                        SetW1_RM(self, 0xFFF00FFF, 0x5C000);
                    }
                    break;
                case 0x40000:
                case 0x60000:
                    SetW1_RM(self, ~0x7C, 0x14);
                    SetW1_RM(self, ~0xF80, 0x180);
                    SetDepthState_RM(self, spadMat);
                    break;
                case 0x200000:
                    if (usePreset) {
                        state = self->mpDeferMan->mpPresetStates[1];
                    } else {
                        SetW1_RM(self, ~0x7C, 4);
                        SetW1_RM(self, ~0xF80, 0x100);
                        SetW1_RM(self, ~3, 0);
                        SetW2_RM(self, 0xE00003FF, 0);
                        SetW1_RM(self, 0xFE7FFFFF, 0x800000);
                        SetW1_RM(self, 0xFFCFFFFF, 0x300000);
                        SetW1_RM(self, 0xFFF00FFF, 0x14000);
                    }
                    ctxTexMat = (const t4Matrix*)reflMat;
                    ctxFlags = flags | reflFlags;
                    break;
                case 0x600000:
                    if (usePreset) {
                        state = self->mpDeferMan->mpPresetStates[0];
                    } else {
                        SetW1_RM(self, ~0x7C, 4);
                        SetW1_RM(self, ~0xF80, 0x880);
                        SetW1_RM(self, ~3, 0);
                        SetW2_RM(self, 0xE00003FF, 0);
                        SetW1_RM(self, 0xFE7FFFFF, 0x800000);
                        SetW1_RM(self, 0xFFCFFFFF, 0);
                        SetW1_RM(self, 0xFFF00FFF, 0x14000);
                    }
                    ctxTexMat = (const t4Matrix*)reflMat;
                    ctxFlags = flags | reflFlags;
                    break;
                case 0x620000:
                case 0x660000:
                    SetW1_RM(self, ~0x7C, 0x14);
                    SetW1_RM(self, ~0xF80, 0x880);
                    SetDepthState_RM(self, spadMat);
                    ctxTexMat = (const t4Matrix*)reflMat;
                    ctxFlags = flags | reflFlags;
                    break;
                case 0x220000:
                case 0x260000:
                    SetW1_RM(self, ~0x7C, 0x14);
                    SetW1_RM(self, ~0xF80, 0x100);
                    SetDepthState_RM(self, spadMat);
                    ctxTexMat = (const t4Matrix*)reflMat;
                    ctxFlags = flags | reflFlags;
                    break;
                default:
                    SetW1_RM(self, ~0x7C, 0x14);
                    SetW1_RM(self, ~0xF80, 0x180);
                    SetDepthState_RM(self, spadMat);
                    ctxTexMat = (const t4Matrix*)reflMat;
                    ctxFlags = flags | reflFlags;
                    break;
                }
            }

            unsigned int start = self->mVifCursor;
            char* pkt = (char*)(start | 0x30000000);
            vif_appendObjectConstants_RM(self, spadMat, litMat, scaleVec, ctxTexMat, lights, ctxFlags, &pkt);
            *(ulong*)pkt = ((ulong)(ctx->dmaOffset + dmaBase) << 32) | 0x50000000;
            *(ulong*)(pkt + 8) = 0;
            pkt += 0x10;
            unsigned int end = (unsigned int)pkt & 0x0FFFFFFF;
            if (opacity == 1.0f) {
                if (state != 0) {
                    uTexKey_RM key;
                    sTexKey_RM* kp = &key.s;
                    kp->tex0 = self->m_pCurrentDrawState->m_textureState.m_texid[0];
                    kp->tex1 = self->m_pCurrentDrawState->m_textureState.m_texid[1];
                    state->mDrawState.m_bitGroups[2] =
                        ((int)state->mDrawState.m_bitGroups[2] & ~0x1F) | (self->mpDeferMan->mActivePortIndex & 0x1F);
                    int k = key.i;
                    cPS2DeferManager* dm = self->mpDeferMan;
                    int viewIndex = dm->mActiveViewIndex;
                    int h = Hash8_RM((int)state ^ (key.s.tex0 | (((k >> 16) + 2) << 16))) & 0xFF;
                    tDeferBucket* bucket = dm->Find1(state, k, h, viewIndex);
                    if (bucket == 0) {
                        bucket = &dm->mBuckets[dm->mUsedStates++];
                        bucket->mViewIndex = viewIndex;
                        bucket->mpState = state;
                        bucket->mTexKey = k;
                        bucket->mPacket = 0;
                        bucket->mLinked = 0;
                        bucket->mpLink = 0;
                        unsigned int sortKey = sDrawState_makeSortKey_RM(state, k);
                        bucket->mpNext = dm->mBucketHash[h];
                        dm->mBucketHash[h] = bucket;
                        dm->mSortItems[dm->mNumSortItems].mKey = sortKey;
                        dm->mSortItems[dm->mNumSortItems++].mpBucket = bucket;
                    }
                    bucket->appendPacket(start, end);
                } else {
                    QueueRecord_RM(self, start, end, 0);
                }
                self->mVifCursor = end + 0x10;
            } else {
                // Translucent: a depth pass in a pushed state, then the blended pass with the opacity as alpha.
                PushDrawState_RM(self);
                SetDepth_RM(self, Depth_RM(self, spadMat->r[3]));
                self->m_pCurrentDrawState->m_bitGroups[1] = ((int)self->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C) | 0xC;
                self->m_pCurrentDrawState->m_bitGroups[1] =
                    ((int)self->m_pCurrentDrawState->m_bitGroups[1] & ~0xF80) | 0x180;
                QueueRecord_RM(self, start, end, 0);
                self->mVifCursor = end + 0x10;
                self->m_pCurrentDrawState--;
                PushDrawState_RM(self);
                self->m_pCurrentDrawState->m_bitGroups[1] =
                    (self->m_pCurrentDrawState->m_bitGroups[1] & 0xFE7FFFFF) | 0x800000;
                self->m_pCurrentDrawState->m_bitGroups[1] &= 0xFFCFFFFF;
                self->m_pCurrentDrawState->m_bitGroups[1] =
                    (self->m_pCurrentDrawState->m_bitGroups[1] & 0xFFF00FFF) | 0x14000;
                self->m_pCurrentDrawState->m_bitGroups[0] = (self->m_pCurrentDrawState->m_bitGroups[0] & 0xFFF00FFF)
                    | ((((int)(opacity * 128.0f)) & 0xFF) << 12 & 0xFF000);
                self->m_pCurrentDrawState->m_bitGroups[1] = ((int)self->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C) | 0x2C;
                QueueRecord_RM(self, start, end, 1);
                self->mVifCursor = end + 0x10;
                self->m_pCurrentDrawState--;
            }
        }
    }
    if (model->unk_010 & 8) {
        self->m_pCurrentDrawState--;
    }
}
