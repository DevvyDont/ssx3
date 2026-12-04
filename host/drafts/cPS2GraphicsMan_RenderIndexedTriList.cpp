// A 4x4 matrix whose copies go through VU0 (lqc2 / sqc2 of the four rows): the scratchpad transform and its stack
// temporaries.
struct sMat_9BD0 {
    t4Vector r[4];
    sMat_9BD0() {}
    // PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
    sMat_9BD0(const sMat_9BD0& s)
    {
        Mat4CopyVolatile(this, &s);
    }
    // PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
    sMat_9BD0& operator=(const sMat_9BD0& s)
    {
        Mat4CopyVolatile(this, &s);
        return *this;
    }
};

// One deferred-draw record (cPS2DeferManager's submit list, 0x80 bytes), as in RenderTriStrip.
struct sPtEnt_9BD0 {
    sDrawState rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};

// A t4Vector with constructors: from four floats, or from a t3Vector plus w.
struct sVec_9BD0 : t4Vector {
    sVec_9BD0() {}
    sVec_9BD0(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    sVec_9BD0(const t3Vector& v, float aw)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = aw;
    }
};

union uFloatBits_9BD0 {
    float f;
    int i;
};

static inline int Bits_9BD0(float f)
{
    uFloatBits_9BD0 u;
    u.f = f;
    return u.i;
}

extern int cPS2ScratchPad_freeSpace;
extern t4Matrix t4mat_Identity;

// PORT: PS2-only VU0 inline asm (row 3 = m * v: translate in the matrix's own frame).
static inline void Translate_9BD0(sMat_9BD0* m, const t4Vector& v)
{
    m->r[3] = Mat4MulVec((const t4Matrix*)m, v);
}

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void MulMat_9BD0(sMat_9BD0* d, const sMat_9BD0* a, const sMat_9BD0* b)
{
    Mat4MulVolatile(d, a, b);
}

static inline sMat_9BD0 Mul_9BD0(const sMat_9BD0& a, const sMat_9BD0& b)
{
    sMat_9BD0 d;
    MulMat_9BD0(&d, &a, &b);
    return d;
}

// PORT: PS2-only VU0 inline asm (4x4 matrix * vector).
static inline t4Vector MulVec_9BD0(const sMat_9BD0* m, const t4Vector& v)
{
    t4Vector r;
    r = Mat4MulVec((const t4Matrix*)m, v);
    return r;
}

// PORT: PS2-only VU0 inline asm (in-place vector divided by a scalar: Q = 1 / s, v *= Q).
static inline void DivEq_9BD0(t4Vector& v, float s)
{
    int t;
    Vec4DivInPlace(v, s);
}

// Queues the packet [buf, next) as a deferred draw of the current draw state (same as RenderTriStrip's).
static inline void QueueRecord_9BD0(cPS2GraphicsMan* self, unsigned int buf, unsigned int next, int flag)
{
    cPS2DeferManager* ring = self->mpDeferMan;
    sDrawState* rs = self->m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 0xA28) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sPtEnt_9BD0* e = (sPtEnt_9BD0*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((sPtEnt_9BD0*)&ring->mSubmits[0]) | 0x30000000));
        e->rs = *rs;
        e->buf = buf;
        e->next = next;
        e->key = key;
        e->flag = flag;
    }
}

/**
 * Draws an indexed triangle list, transformed on the EE.
 *
 * Builds the transform in the scratchpad (cPS2ScratchPad_freeSpace): identity, translated by @p Offset, times mScreenWorld
 * (computed first by cPS2GraphicsMan_computeMatrices when mMatricesValid is 0). Each indexed vertex is transformed by it
 * and divided by w, and written at mVifCursor (uncached) as GIF REGLIST data after a DMA cnt tag, a VIF DIRECT and an
 * A+D GIF tag that sets PRIM (0x5B: Gouraud, blended, textured triangles; 0x4B untextured). With a texture in the top
 * draw state each of the @p NumTris entries writes ST (the UV floats), RGBAQ (the colour halved, Q = 1) and XYZ2; without
 * one, 3 * @p NumTris entries write RGBAQ (only alpha halved) and XYZ2. The packet is queued on the defer manager.
 * @p NumVerts is not read.
 */
// PORT: uncached (0x30000000) packet pointers held in int; 64-bit GS words are `ulong`; VU0 asm in the helpers.
extern "C" void cPS2GraphicsMan_RenderIndexedTriList(cPS2GraphicsMan* self, int NumTris, int NumVerts,
                                                     const unsigned char* Indices, const t3Vector* P,
                                                     const t2Vector* UV, const tARGB* Color, const t3Vector& Offset)
{
    self->m_pCurrentDrawState->m_bitGroups[0] = (((int)(self->m_pCurrentDrawState)->m_bitGroups[0]) & ~0x3C0) | 0xC0;
    (*(int*)&self->m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    if (self->mMatricesValid == 0) {
        self->computeMatrices();
    }
    sMat_9BD0* M = (sMat_9BD0*)cPS2ScratchPad_freeSpace;
    *M = *(sMat_9BD0*)&t4mat_Identity;
    float one = 1.0f;
    Translate_9BD0(M, sVec_9BD0(Offset.x, Offset.y, Offset.z, one));
    *M = Mul_9BD0(*(sMat_9BD0*)&self->mScreenWorld, *M);

    unsigned int buf = self->mVifCursor;
    unsigned long* packet = (unsigned long*)(buf | 0x30000000);
    if (self->m_pCurrentDrawState->m_textureState.m_texid[0] >= 0) {
        int qwords = (NumTris * 9) / 2 + (NumTris & 1);
        packet[0] = (qwords + 4) | 0x10000000;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = (unsigned long)((qwords + 3) | 0x50000000) << 32;
        packet[4] = ((unsigned long)0x10000000 << 32) | 1;
        packet[5] = 0xE;
        packet[6] = 0x5B;
        packet[7] = 0;
        packet[8] = (unsigned long)(NumTris | 0x8000) | ((unsigned long)0x9400 << 48);
        packet[9] = 0x512512512UL;
        packet += 10;
        float q = one;
        for (int i = 0; i < NumTris; i++) {
            int idx = Indices[i];
            const int* uv = (const int*)&UV[idx];
            const tARGB* col = &Color[idx];
            t4Vector s = MulVec_9BD0(M, sVec_9BD0(P[idx], q));
            DivEq_9BD0(s, s.w);
            packet[0] = (long)uv[0] | ((long)uv[1] << 32);
            packet[1] = (long)(int)(col->R * 0.5f) | ((long)(int)(col->G * 0.5f) << 8)
                    | ((long)(int)(col->B * 0.5f) << 16) | ((long)(int)(col->A * 0.5f) << 24) | ((long)Bits_9BD0(q) << 32);
            packet[2] = (long)(int)s.x | ((long)(int)s.y << 16) | ((long)(int)s.z << 32);
            packet += 3;
        }
        if (NumTris & 1) {
            *packet++ = 0;
        }
    } else {
        int n = NumTris * 3;
        packet[0] = (n + 4) | 0x10000000;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = (unsigned long)((n + 3) | 0x50000000) << 32;
        packet[4] = ((unsigned long)0x10000000 << 32) | 1;
        packet[5] = 0xE;
        packet[6] = 0x4B;
        packet[7] = 0;
        packet[8] = (unsigned long)(NumTris | 0x8000) | ((unsigned long)0x64 << 56);
        packet[9] = 0x515151;
        packet += 10;
        float q = one;
        for (int i = 0; i < n; i++) {
            int idx = Indices[i];
            const tARGB* col = &Color[idx];
            t4Vector s = MulVec_9BD0(M, sVec_9BD0(P[idx], q));
            DivEq_9BD0(s, s.w);
            packet[0] = (long)(int)col->R | ((long)(int)col->G << 8) | ((long)(int)col->B << 16)
                    | ((long)(int)(col->A * 0.5f) << 24) | ((long)Bits_9BD0(q) << 32);
            packet[1] = (long)(int)s.x | ((long)(int)s.y << 16) | ((long)(int)s.z << 32);
            packet += 2;
        }
    }
    unsigned int next = (unsigned int)packet & 0x0FFFFFFF;
    self->mVifCursor = next;
    QueueRecord_9BD0(self, buf, next, 0);
    self->mVifCursor += 0x10;
}
