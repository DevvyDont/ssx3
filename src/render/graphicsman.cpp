#include "vtable.h"
#include "common.h"
#include "eeasm.h"
#include "bx/math3d.h"
#include "render/bxps2tex.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "visualfx/splashfx.h"
#include "vu0.h"
#include "visualfx/transitionman.h"
#include "world/instancerecord.h"
#include "render/2drender.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "ui/uithing.h"
#include "render/particle.h"
#include "render/ps2gridmesh.h"
#include "ealib/threads.h"
#include "render/garbageman.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_cGraphicsMan);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, unsigned int value, int size);

struct sTexPair_691F8 {
    short s[2];
    sTexPair_691F8() { for (unsigned int i = 0; i < 2; i++) s[i] = -1; }
};

struct sRS_691F8 {
    int f0;                     // 0x00
    int flagsA;                 // 0x04
    int flagsB;                 // 0x08
    int fC;                     // 0x0C
    sTexPair_691F8 tex;         // 0x10
    sRS_691F8() { memset(this, 0, 0x10); }
};

struct sGfxPair_691F8 {
    int a, b;
    sGfxPair_691F8() {}
};

struct sGfxState_691F8 {
    sRS_691F8* top;                 // 0x00 (0xE84)
    sRS_691F8 stack[4];             // 0x04 (0xE88)
    sRS_691F8 cur;                  // 0x54 (0xED8)
    int pad68;                      // 0x68 (0xEEC)
    sTexPair_691F8 texs[4];         // 0x6C (0xEF0)
    sTexPair_691F8 tex;             // 0x7C (0xF00)
    sGfxPair_691F8 p0[2];           // 0x80 (0xF04)
    sGfxPair_691F8 p1[2];           // 0x90 (0xF14)
    sGfxState_691F8() {}
};


extern sRS_691F8 sDrawState_s_defaultDrawState;
extern sTexPair_691F8 cGraphicsMan_noTexturePair[];

static inline void gfxSet0_691F8(sRS_691F8* r, int v, int mask, int shift)
{
    r->f0 = (r->f0 & ~(mask << shift)) | ((v << shift) & (mask << shift));
}

static inline void gfxSetA_691F8(sRS_691F8* r, int v, int mask, int shift)
{
    r->flagsA = (r->flagsA & ~(mask << shift)) | ((v << shift) & (mask << shift));
}

static inline void gfxSetB_691F8(sRS_691F8* r, int v, int mask, int shift)
{
    r->flagsB = (r->flagsB & ~(mask << shift)) | ((v << shift) & (mask << shift));
}

static inline void gfxSetC_691F8(sRS_691F8* r, int v, int mask, int shift)
{
    r->fC = (r->fC & ~(mask << shift)) | ((v << shift) & (mask << shift));
}

static inline void gfxSetTex_691F8(sRS_691F8* r, const sTexPair_691F8& t)
{
    r->tex = t;
}

#if RETAIL_VTABLES
/**
 * Constructs the base graphics manager and publishes it in cGraphicsMan_TheGraphicsMan.
 *
 * Stores cGraphicsMan_vtbl at +0x10D8, builds the default draw state sDrawState_s_defaultDrawState (depth, alpha, blend and texture
 * fields; texture ids -1), copies it into all 4 draw-state stack entries (+0xE88) and makes the first current, fills
 * the 86-entry effect texture map (+0xF50) with -1 and sets mNumViews (+0x270) to 1.
 *
 * @return @p self
 */
extern "C" void* cGraphicsMan_cGraphicsMan(cGraphicsMan* self)
{
    VPTR_OF(cGraphicsMan, self) = cGraphicsMan_vtbl;
    new ((char*)&self->m_pCurrentDrawState) sGfxState_691F8;
    self->mSkipNextPageFlip = 0;
    cGraphicsMan_TheGraphicsMan = (cPS2GraphicsMan*)(self);
    for (unsigned int i = 0; i < 2; i++) cGraphicsMan_noTexturePair[0].s[i] = -1;
    memset(&sDrawState_s_defaultDrawState, 0, 0x10);
    gfxSetA_691F8(&sDrawState_s_defaultDrawState, 1, 3, 23);
    gfxSetA_691F8(&sDrawState_s_defaultDrawState, 0, 1, 22);
    gfxSetA_691F8(&sDrawState_s_defaultDrawState, 3, 3, 20);
    gfxSetA_691F8(&sDrawState_s_defaultDrawState, 0, 0xFF, 12);
    gfxSetA_691F8(&sDrawState_s_defaultDrawState, 0, 3, 0);
    gfxSetB_691F8(&sDrawState_s_defaultDrawState, 4, 0x1F, 5);
    gfxSetB_691F8(&sDrawState_s_defaultDrawState, 0, 0x1F, 0);
    gfxSet0_691F8(&sDrawState_s_defaultDrawState, 0, 3, 0);
    gfxSet0_691F8(&sDrawState_s_defaultDrawState, 0, 3, 10);
    gfxSet0_691F8(&sDrawState_s_defaultDrawState, 0, 0xF, 6);
    gfxSetC_691F8(&sDrawState_s_defaultDrawState, 0, 0x3FFFFFFF, 0);
    for (unsigned int k = 0; k < 2; k++) {
        gfxSetA_691F8(&sDrawState_s_defaultDrawState, 5, 0x1F, 2 + k * 5);
        gfxSet0_691F8(&sDrawState_s_defaultDrawState, 0, 0xFF, 12 + k * 8);
    }
    for (unsigned int k = 0; k < 2; k++) {
        gfxSet0_691F8(&sDrawState_s_defaultDrawState, 0, 3, 2 + k * 2);
    }
    gfxSetTex_691F8(&sDrawState_s_defaultDrawState, cGraphicsMan_noTexturePair[0]);
    for (int k = 0; k < 4; k++) {
        ((sRS_691F8*)(&self->m_drawStateStack[0]))[k] = sDrawState_s_defaultDrawState;
    }
    self->m_pCurrentDrawState = (sDrawState*)((sRS_691F8*)(&self->m_drawStateStack[0]));
    *(t2Vector*)self = t2vect_Zero[0];
    self->m_AIUpdatesPerRender = 0;
    MEM_fill(&self->_EffectTexMap[0], 0xFFFFFFFF, 344);
    self->mNumViews = 1;
    self->mFarPlane = 0.0f;
    self->mViewIndex = 0;
    self->m_blendedMatrixHistory = 0;
    self->m_blendedMatrixHistorySize = 0;
    return ((char*)self);
}
#else
// The default draw state and the no-texture pair under their real types (the views above are the PS2 code's).
extern sDrawState sDrawState_defaultState __asm__("sDrawState_s_defaultDrawState");
extern sTextureState cGraphicsMan_noTextureState __asm__("cGraphicsMan_noTexturePair");

// sTextureState's constructor (inline in retail): no texture in either GS context.
static inline void initTextureState(sTextureState& state)
{
    for (unsigned int i = 0; i < 2; i++) {
        state.m_texid[i] = sTextureState::kNoTexture;
    }
}

// sDrawState's constructor (inline in retail): its texture state's constructor, then the bit groups cleared.
static inline void initDrawState(sDrawState& state)
{
    initTextureState(state.m_textureState);
    memset(state.m_bitGroups, 0, sizeof(state.m_bitGroups));
}

// Sets the field (mask << shift) of a draw state's bit group to value.
static inline void setDrawStateBits(sDrawState& state, int group, int value, int mask, int shift)
{
    state.m_bitGroups[group] = (state.m_bitGroups[group] & ~(mask << shift)) | ((value << shift) & (mask << shift));
}

/**
 * Constructs the base graphics manager and publishes it in cGraphicsMan_TheGraphicsMan.
 *
 * Constructs the draw-state and texture-state stacks (bits cleared, texture ids kNoTexture), builds the default draw
 * state sDrawState_s_defaultDrawState (depth, alpha, blend and texture fields; texture ids kNoTexture), copies it into
 * all 4 draw-state stack entries and makes the first current, zeroes the screen offset, fills the effect texture map
 * with -1 and sets one view with no far plane and no blended matrix history.
 */
cGraphicsMan::cGraphicsMan()
{
    for (int i = 0; i < 4; i++) {
        initDrawState(m_drawStateStack[i]);
    }
    initDrawState(m_activeDrawState);
    for (int i = 0; i < 4; i++) {
        initTextureState(m_textureStateStack[i]);
    }
    initTextureState(m_activeTextureState);
    mSkipNextPageFlip = 0;
    cGraphicsMan_TheGraphicsMan = (cPS2GraphicsMan*)this;
    initTextureState(cGraphicsMan_noTextureState);
    memset(sDrawState_defaultState.m_bitGroups, 0, sizeof(sDrawState_defaultState.m_bitGroups));
    setDrawStateBits(sDrawState_defaultState, 1, 1, 3, 23);
    setDrawStateBits(sDrawState_defaultState, 1, 0, 1, 22);
    setDrawStateBits(sDrawState_defaultState, 1, 3, 3, 20);
    setDrawStateBits(sDrawState_defaultState, 1, 0, 0xFF, 12);
    setDrawStateBits(sDrawState_defaultState, 1, 0, 3, 0);
    setDrawStateBits(sDrawState_defaultState, 2, 4, 0x1F, 5);
    setDrawStateBits(sDrawState_defaultState, 2, 0, 0x1F, 0);
    setDrawStateBits(sDrawState_defaultState, 0, 0, 3, 0);
    setDrawStateBits(sDrawState_defaultState, 0, 0, 3, 10);
    setDrawStateBits(sDrawState_defaultState, 0, 0, 0xF, 6);
    setDrawStateBits(sDrawState_defaultState, 3, 0, 0x3FFFFFFF, 0);
    for (unsigned int k = 0; k < 2; k++) {
        setDrawStateBits(sDrawState_defaultState, 1, 5, 0x1F, 2 + k * 5);
        setDrawStateBits(sDrawState_defaultState, 0, 0, 0xFF, 12 + k * 8);
    }
    for (unsigned int k = 0; k < 2; k++) {
        setDrawStateBits(sDrawState_defaultState, 0, 0, 3, 2 + k * 2);
    }
    sDrawState_defaultState.m_textureState = cGraphicsMan_noTextureState;
    for (int k = 0; k < 4; k++) {
        m_drawStateStack[k] = sDrawState_defaultState;
    }
    m_pCurrentDrawState = &m_drawStateStack[0];
    m_screenOffset[0] = t2vect_Zero[0].x;
    m_screenOffset[1] = t2vect_Zero[0].y;
    m_AIUpdatesPerRender = 0;
    MEM_fill(_EffectTexMap, 0xFFFFFFFF, sizeof(_EffectTexMap));
    mNumViews = 1;
    mFarPlane = 0.0f;
    mViewIndex = 0;
    m_blendedMatrixHistory = 0;
    m_blendedMatrixHistorySize = 0;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("render/graphicsman", _$_12cGraphicsMan);
#ifdef SKIP_ASM
/**
 * Destroys the base graphics manager: clears the instance pointer cGraphicsMan_TheGraphicsMan and frees the object when
 * asked.
 */
cGraphicsMan::~cGraphicsMan()
{
    cGraphicsMan_TheGraphicsMan = 0;
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cGraphicsMan__cGraphicsMan(cGraphicsMan* self, int flags) __asm__("_$_12cGraphicsMan");
extern "C" void cGraphicsMan__cGraphicsMan(cGraphicsMan* self, int flags)
{
    self->cGraphicsMan::~cGraphicsMan();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_ForceActiveDrawState);
#ifdef SKIP_ASM
/**
 * Forces the whole draw state to be resent: the cached active state (+0xED8, 4 words) becomes ~mask so every field
 * differs, the cached texture ids become 0x7FFF, then virtual slot 62 applies @p mask.
 *
 * @param mask  the draw state to apply (4 words)
 */
void cGraphicsMan::ForceActiveDrawState(const sDrawState& mask)
{
    int i;
    unsigned int j;
    for (i = 0; i < 4; i++) {
        m_activeDrawState.m_bitGroups[i] = ~mask.m_bitGroups[i];
    }
    for (j = 0; j < 2; j++) {
        m_activeDrawState.m_textureState.m_texid[j] = 0x7FFF;
    }
    SetActiveDrawState(mask);
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_SetTextureRefs);
#ifdef SKIP_ASM
/**
 * Replaces the named-texture reference table: stores @p count in mNumTexRefs and copies @p count tTextureRefs (0xC
 * bytes each) from @p src into mTexRefs.
 *
 * cFERider_compileModel calls it on the graphics manager after clearing the texture file list (cGraphicsMan_InitTextureFiles).
 *
 * @param count  number of references
 * @param src  the tTextureRef array to copy
 */
void cGraphicsMan::SetTextureRefs(int count, tTextureRef* src)
{
    mNumTexRefs = count;
    MEM_copy(&mTexRefs[0], src, count * 0xC);
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_GetTextureID);
#ifdef SKIP_ASM
extern "C" SHAPE* SHAPE_locatez(void* src, const char* name);

/**
 * Returns the texture id for a short texture name, loading and caching the texture on first use.
 *
 * Uses up to the first 4 characters of @p name. Searches the texture-ref cache (On Tour mTexRefs: 256 entries of {id,
 * name[8]} at +0x280, count +0xE80) with strcmp (strcmp). On a miss it copies the name into the next entry and
 * asks each loaded texture file (+0x27C, count +0x278) for the shape (SHAPE_locatez); the first hit is added through
 * vtable slot 46 (cPS2GraphicsMan_AddTexture) as a "charshp" texture. A name no file has is cached with id -1. There is no check
 * against the 256-entry limit (On Tour asserts mNumTexRefs < arraysize(mTexRefs)): a 257th distinct name would
 * overwrite the count.
 *
 * @param graphicsMan  the graphics manager (this)
 * @param name   the texture name
 * @return the texture id, or -1 when no texture file has the shape
 */
// Look up (or load and cache) a texture by its 4-character name.
int cGraphicsMan::GetTextureID(char* name)
{
    cGraphicsMan* self = this;
    char buf[0x10];
    char* namePtr = name;
    if (*namePtr) {
        char* bufPtr = buf;
        do
            *bufPtr++ = *namePtr++;
        while (*namePtr && namePtr - name < 4);
    }
    buf[namePtr - name] = 0;
    for (int i = 0; i < self->mNumTexRefs; i++) {
        if (strcmp(buf, self->mTexRefs[i].Name) == 0)
            return self->mTexRefs[i].TextureID;
    }
    strcpy(self->mTexRefs[self->mNumTexRefs].Name, buf);
    for (int j = 0; j < self->mNumTextureFiles; j++) {
        SHAPE* shape = SHAPE_locatez(self->mTextureFiles[j], self->mTexRefs[self->mNumTexRefs].Name);
        if (shape != 0) {
            self->mTexRefs[self->mNumTexRefs].TextureID = self->AddTexture(shape, "charshp", 0, 1, -1);
            return self->mTexRefs[self->mNumTexRefs++].TextureID;
        }
    }
    self->mTexRefs[self->mNumTexRefs].TextureID = -1;
    return self->mTexRefs[self->mNumTexRefs++].TextureID;
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_InitTextureFiles__FPvii);
#ifdef SKIP_ASM
/**
 * Sets the list of texture files that cGraphicsMan_GetTextureID searches and clears the cached references.
 *
 * Stores @p fileNames in mTextureFiles and @p numFiles in mNumTextureFiles, and sets mNumTexRefs to 0.
 * cFERider_compileModel calls it with an empty list.
 *
 * @param numFiles  number of texture file names
 * @param fileNames  the array of file names (const char**, held as an int)
 */
void cGraphicsMan::InitTextureFiles(int numFiles, const char** fileNames)
{
    // ORIGINAL-PTR: the retail symbol cGraphicsMan_InitTextureFiles__FPvii mangles the file-name list as int, so the
    // original converted it back to the pointer too
    mTextureFiles = (void**)fileNames;
    mNumTextureFiles = numFiles;
    mNumTexRefs = 0;
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_ResetBlendedMatrixHistory);
#ifdef SKIP_ASM
/**
 * Empties the blended-matrix history: frees m_blendedMatrixHistory (if any) and zeroes it and
 * m_blendedMatrixHistorySize.
 *
 * cAnimModel_compile calls it; cGraphicsMan_AddBlendedMatrix fills the history again.
 */
void cGraphicsMan::ResetBlendedMatrixHistory()
{
    void* history = m_blendedMatrixHistory;
    if (history != 0) {
        cMemMan_free(history);
    }
    m_blendedMatrixHistory = 0;
    m_blendedMatrixHistorySize = 0;
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_AddBlendedMatrix);
#ifdef SKIP_ASM
/**
 * Adds a skinning blend matrix to the shared history, or reuses a near-identical one already there.
 *
 * The 512-entry "BlendedMatrixHistory" is allocated on first use: 512 records, then 512 x 3 components, each record's
 * m_matrixList pointing at its three. A match within areBlendedMatricesEqual's tolerances copies the stored weights
 * into @p blendedMatrix; otherwise it is appended, with no check against the 512 entries.
 *
 * @param blendedMatrix  the bone weights to add
 */
void cGraphicsMan::AddBlendedMatrix(tMdfBlendedMatrix* blendedMatrix)
{
    if (m_blendedMatrixHistory == 0) {
        tMdfBlendedMatrix* mem = (tMdfBlendedMatrix*)operator_new(0x3000, "BlendedMatrixHistory", 0x100, 0);
        m_blendedMatrixHistory = mem;
        // the components follow the 512 records in the same block
        tMdfBlendedMatrixComponent* w = (tMdfBlendedMatrixComponent*)&mem[0x200];
        for (int k = 0; k < 0x200; k++) {
            m_blendedMatrixHistory[k].m_matrixList = w;
            w += 3;
        }
    }
    tMdfBlendedMatrix* existing = m_blendedMatrixHistory;
    for (int i = 0; i < m_blendedMatrixHistorySize; i++, existing++) {
        if (areBlendedMatricesEqual(existing, blendedMatrix, 10, 20, 20)) {
            for (int j = 0; j < existing->m_iNumMatrices; j++) {
                blendedMatrix->m_matrixList[j].m_iWeight = existing->m_matrixList[j].m_iWeight;
            }
            return;
        }
    }
    m_blendedMatrixHistory[m_blendedMatrixHistorySize].m_iNumMatrices = blendedMatrix->m_iNumMatrices;
    for (int j = 0; j < blendedMatrix->m_iNumMatrices; j++) {
        m_blendedMatrixHistory[m_blendedMatrixHistorySize].m_matrixList[j] = blendedMatrix->m_matrixList[j];
    }
    m_blendedMatrixHistorySize++;
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", areBlendedMatricesEqual);
#ifdef SKIP_ASM
// A component's matrix id and part id as one halfword: retail compares the two bytes with a single lhu.
static inline unsigned short componentKey(const tMdfBlendedMatrixComponent* c)
{
    return *(const unsigned short*)&c->m_iMatrixId;
}

static inline int iabs_9A78(int v)
{
    return v < 0 ? -v : v;
}

/**
 * Returns 1 when two blended matrices name the same matrices with weights within the given tolerances, else 0.
 *
 * Each argument points at an 0xC-byte record laid out like On Tour's tMdfBlendedMatrix: a component count at +0 and a
 * pointer at +4 to up to three 4-byte components (a short weight, then the matrix id). The counts and the first ids
 * must be equal. Count 1 matches at once when the first weights are equal; count 2 when the first weights, second ids
 * and second weights are equal; counts other than 1 to 3 never match.
 *
 * Otherwise (count 3, or an inexact count 1 or 2) it compares second and third components: with the ids in the same
 * order every weight difference must be within @p tol0, @p tol1, @p tol2; with the second and third ids swapped the
 * weights are compared crosswise. Possible bug: an inexact count 1 or 2 falls into this test and reads components such
 * a record does not have (the third, and for count 1 also the second).
 *
 * Callers: cGraphicsMan_AddBlendedMatrix (10, 20, 20) and cPS2GraphicsMan_ResolveCharModel (0, 0, 0).
 *
 * @param ap  the first blended-matrix record
 * @param bp  the second blended-matrix record
 * @param tol0  largest allowed difference of the first weights
 * @param tol1  largest allowed difference of the second weights
 * @param tol2  largest allowed difference of the third weights
 * @return true when the two records are treated as the same blended matrix, else false
 */
extern "C" bool areBlendedMatricesEqual(void* ap, void* bp, int tol0, int tol1, int tol2)
{
    tMdfBlendedMatrix* lhs = (tMdfBlendedMatrix*)ap;
    tMdfBlendedMatrix* rhs = (tMdfBlendedMatrix*)bp;
    if (lhs->m_iNumMatrices != rhs->m_iNumMatrices)
        goto fail;
    if (componentKey(&lhs->m_matrixList[0]) != componentKey(&rhs->m_matrixList[0]))
        goto fail;
    switch (lhs->m_iNumMatrices) {
    case 1:
        if (lhs->m_matrixList[0].m_iWeight == rhs->m_matrixList[0].m_iWeight)
            return true;
        break;
    case 2:
        if (lhs->m_matrixList[0].m_iWeight == rhs->m_matrixList[0].m_iWeight
            && componentKey(&lhs->m_matrixList[1]) == componentKey(&rhs->m_matrixList[1])
            && lhs->m_matrixList[1].m_iWeight == rhs->m_matrixList[1].m_iWeight)
            return true;
        break;
    case 3:
        break;
    default:
        goto fail;
    }
    if (componentKey(&lhs->m_matrixList[1]) == componentKey(&rhs->m_matrixList[1])
        && componentKey(&lhs->m_matrixList[2]) == componentKey(&rhs->m_matrixList[2])) {
        if (iabs_9A78(lhs->m_matrixList[0].m_iWeight - rhs->m_matrixList[0].m_iWeight) > tol0
            || iabs_9A78(lhs->m_matrixList[1].m_iWeight - rhs->m_matrixList[1].m_iWeight) > tol1
            || iabs_9A78(lhs->m_matrixList[2].m_iWeight - rhs->m_matrixList[2].m_iWeight) > tol2)
            goto fail;
        return true;
    }
    if (componentKey(&lhs->m_matrixList[2]) == componentKey(&rhs->m_matrixList[1])
        && componentKey(&lhs->m_matrixList[1]) == componentKey(&rhs->m_matrixList[2])) {
        if (iabs_9A78(lhs->m_matrixList[0].m_iWeight - rhs->m_matrixList[0].m_iWeight) <= tol0
            && iabs_9A78(lhs->m_matrixList[2].m_iWeight - rhs->m_matrixList[1].m_iWeight) <= tol1
            && iabs_9A78(lhs->m_matrixList[1].m_iWeight - rhs->m_matrixList[2].m_iWeight) <= tol2)
            return true;
    }
fail:
    return false;
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_FlushRenderer);
#ifdef SKIP_ASM
/**
 * Spins until the renderer is idle: while virtual slot 18 returns 0, runs the app's execution manager's slot 11
 * (prepause), SYNCTASK_run(0), THREAD_yield(0) and its slot 12 (postpause).
 */
void cGraphicsMan::FlushRenderer()
{
    for (;;) {
        if (IsRenderIdle() != 0) break;
        cAppMan_TheAppMan->ExecutionMan->prepause();
        SYNCTASK_run(0);
        THREAD_yield(0);
        cAppMan_TheAppMan->ExecutionMan->postpause();
    }
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_RenderModel);
#ifdef SKIP_ASM
/**
 * Draws a model instance through vtable slot 95 (cPS2GraphicsMan_RenderModel) with a scale of 1.0.
 *
 * Passes @p obj, the word at @p obj + 0x94, the address @p obj + 0x10, then @p animMats, @p texMat, @p renderFlags and 1.0f. Slot 96 of
 * both cGraphicsMan_vtbl and cPS2GraphicsMan_vtbl.
 *
 * @param obj  the instance record handed to slot 95
 * @param animMats  passed through to slot 95 (animation matrices)
 * @param texMat  passed through to slot 95 (texture matrix)
 * @param renderFlags  passed through to slot 95 (render flags)
 */
void cGraphicsMan::RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                               int renderFlags)
{
    RenderModel(obj, obj->m_MaterialBlock, *(const t4Matrix*)&obj->m_fmTransform, 1.0f, animMats, texMat,
                renderFlags);
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_RenderIndexedTriList);
#ifdef SKIP_ASM
// t3Vector / t4Vector with the On Tour inline constructors used below (t3Vector(float, float, float), t4Vector(),
// t4Vector(float, float, float, float), t4Vector(const t3vect&, float)), and t3vect's operator+ ([O] t3Vector
// operator+(const t3vect&) const).
struct t3VectorInit : t3Vector {
    t3VectorInit(float ax, float ay, float az)
    {
        x = ax;
        y = ay;
        z = az;
    }
};

struct t4VectorInit : t4Vector {
    t4VectorInit() {}
    t4VectorInit(const float& ax, const float& ay, const float& az, const float& aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    t4VectorInit(const t3Vector& v, const float& aw)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = aw;
    }
};

static inline t3VectorInit operator+(const t3Vector& a, const t3Vector& b)
{
    return t3VectorInit(a.x + b.x, a.y + b.y, a.z + b.z);
}

/**
 * Draws an indexed triangle list one triangle at a time through virtual slot 71 (three vertices per call).
 *
 * Each vertex is @p Positions[index] + *Offset with w 1, its colour Color[index] halved into a, r, g, b, and its texture
 * coordinates UV[index] (or 0, 0 when @p UV is null). Indices are bytes, so at most 256 vertices can be addressed.
 * @p NumVerts is not used.
 *
 * @param NumTris  the number of triangles
 * @param NumVerts  the number of vertices (unused)
 * @param Indices  three byte indices per triangle
 * @param Positions  the vertex positions (On Tour P)
 * @param UV  the vertex texture coordinates, or null for none
 * @param Color  the vertex colours (a, r, g, b floats)
 * @param Offset  a translation added to every position
 */
void cGraphicsMan::RenderIndexedTriList(int NumTris, int NumVerts, const unsigned char* Indices,
                                        const t3Vector* Positions, const t2Vector* UV, const tARGB* Color,
                                        const t3Vector& Offset)
{
    tBxVertex verts[3];
    (*(t4Vector*)&verts[2].u).z = 1.0f;
    (*(t4Vector*)&verts[1].u).z = 1.0f;
    (*(t4Vector*)&verts[0].u).z = 1.0f;
    if (UV) {
        for (int i = 0; i < NumTris; i++) {
            for (int j = 0; j < 3; j++) {
                int Index = Indices[j];
                verts[j].p = t4VectorInit(Positions[Index] + Offset, 1.0f);
                verts[j].a = (int)(Color[Index].A * 0.5f);
                verts[j].r = (int)(Color[Index].R * 0.5f);
                verts[j].g = (int)(Color[Index].G * 0.5f);
                verts[j].b = (int)(Color[Index].B * 0.5f);
                (*(t4Vector*)&verts[j].u).x = UV[Index].X();
                (*(t4Vector*)&verts[j].u).y = UV[Index].Y();
            }
            Indices += 3;
            RenderTriStrip(3, verts, 0);
        }
    } else {
        for (int i = 0; i < NumTris; i++) {
            for (int j = 0; j < 3; j++) {
                int Index = Indices[j];
                verts[j].p = t4VectorInit(Positions[Index] + Offset, 1.0f);
                verts[j].a = (int)(Color[Index].A * 0.5f);
                verts[j].r = (int)(Color[Index].R * 0.5f);
                verts[j].g = (int)(Color[Index].G * 0.5f);
                verts[j].b = (int)(Color[Index].B * 0.5f);
                (*(t4Vector*)&verts[j].u).z = 1.0f;
                (*(t4Vector*)&verts[j].u).x = 0.0f;
                (*(t4Vector*)&verts[j].u).y = 0.0f;
            }
            Indices += 3;
            RenderTriStrip(3, verts, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_update__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * cPS2GraphicsMan_update calls it.
 */
void cGraphicsMan::update()
{
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_UploadTextures);
#ifdef SKIP_ASM
/**
 * Calls the graphics manager's virtual slot 121, PlatformUploadTextures (the platform texture upload).
 */
void cGraphicsMan::UploadTextures()
{
    PlatformUploadTextures();
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_PurgeTextures);
#ifdef SKIP_ASM
/**
 * Calls the graphics manager's virtual slot 120, PlatformPurgeTextures (the platform texture purge).
 */
void cGraphicsMan::PurgeTextures()
{
    PlatformPurgeTextures();
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_RenderSpline);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only VU0 inline asm (4x4 matrix times vector).
static inline t4VectorInit vu0MtxMul_A048(const t4Matrix* m, const t4VectorInit& v)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2         $vf8, %1\n"
        "lqc2         $vf4, %2\n"
        "lqc2         $vf5, %3\n"
        "lqc2         $vf6, %4\n"
        "lqc2         $vf7, %5\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        : "=m"(r)
        : "m"(v), "m"(m->row[0]), "m"(m->row[1]), "m"(m->row[2]), "m"(m->row[3])
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    r.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    r.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    r.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Draws a cubic spline as a strip of @p n points through virtual slot 73.
 *
 * Point i is (t^3, t^2, t, 1) * @p BezMat at t = i / (n - 1); every point gets texture coordinates (0, 0, 1) and the
 * colour @p color scaled by 128 (its R, G, B and A). The vertices live in a fixed 20-entry
 * local array, so @p n above 20 overruns the stack.
 *
 * @param BezMat  the Bezier basis matrix of the curve
 * @param color  the colour (A, R, G, B in 0..1)
 * @param n  the number of points (On Tour NumPoints); at most 20
 */
void cGraphicsMan::RenderSpline(const t4Matrix& BezMat, const tARGB& color, int n)
{
    float step = 1.0f / ((float)n - 1.0f);
    int red = (int)(color.R * 128.0f);
    int green = (int)(color.G * 128.0f);
    int blue = (int)(color.B * 128.0f);
    int alpha = (int)(color.A * 128.0f);
    float curveParam = 0.0f;
    t4VectorInit pos;
    tBxVertex verts[20];
    for (int i = 0; i < n; i++) {
        float curveParamSq = curveParam * curveParam;
        pos = vu0MtxMul_A048(&BezMat, t4VectorInit(curveParam * curveParamSq, curveParamSq, curveParam, 1.0f));
        verts[i].u = 0.0f;
        verts[i].v = 0.0f;
        verts[i].one = 1.0f;
        verts[i].r = red;
        verts[i].g = green;
        verts[i].b = blue;
        verts[i].a = alpha;
        verts[i].p = pos;
        curveParam += step;
    }
    RenderLineStrip(n, verts, 0);
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_DeleteGridMesh__FPvi);
#ifdef SKIP_ASM
/**
 * Queues a grid mesh for deferred deletion: calls its cGarbageMan::Trash.
 *
 * Slot 77 of cPS2GraphicsMan_vtbl, after CreateGridMesh at slot 76.
 *
 * @param gridMesh  the grid mesh object (a garbage-can node) to queue
 */
void cGraphicsMan::DeleteGridMesh(cGridMesh* gridMesh)
{
    gridMesh->Trash();
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_CreateScreenGrabTexture__FPvT0);
#ifdef SKIP_ASM
/**
 * The base cGraphicsMan::CreateScreenGrabTexture: marks the handle empty (no memory, texture id kNoScreenGrab).
 *
 * The width and height (On Tour's second and third parameters) are not used.
 *
 * @param screenGrabHandle  the handle to reset
 */
void cGraphicsMan::CreateScreenGrabTexture(tScreenGrabHandle& screenGrabHandle, unsigned int, unsigned int)
{
    screenGrabHandle.mMemory = 0;
    screenGrabHandle.mTextureId = tScreenGrabHandle::kNoScreenGrab;
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGarbageMan_Trash);
#ifdef SKIP_ASM
/**
 * Pushes the object onto the current deferred-delete list cGarbageMan::mCan[cGarbageMan::mCurCan].
 *
 * Stores the old list head in mNext and makes the object the head; Update later deletes it through the virtual
 * destructor.
 */
void cGarbageMan::Trash()
{
    cGarbageMan** head = &cGarbageMan::mCan[cGarbageMan::mCurCan];
    mNext = *head;
    *head = this;
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGarbageMan_Update);
#ifdef SKIP_ASM
/**
 * Advances to the next of the four deferred-delete lists and deletes every object on it.
 *
 * cGarbageMan::mCurCan = (cGarbageMan::mCurCan + 1) % 4; each object on cGarbageMan::mCan[cGarbageMan::mCurCan] is
 * deleted through its virtual destructor, then the list is cleared. An object queued by Trash is therefore deleted on
 * the fourth call after it was queued. cGame_render calls it once per frame.
 */
void cGarbageMan::Update()
{
    cGarbageMan::mCurCan = (cGarbageMan::mCurCan + 1) % 4;
    cGarbageMan* n = cGarbageMan::mCan[cGarbageMan::mCurCan];
    while (n != 0) {
        cGarbageMan* next = n->mNext;
        delete n;
        n = next;
    }
    cGarbageMan::mCan[cGarbageMan::mCurCan] = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/graphicsman", cGarbageMan_Purge);
#ifdef SKIP_ASM
/**
 * Empties all four deferred-delete lists by calling Update four times.
 *
 * cGame_purge calls it.
 */
void cGarbageMan::Purge()
{
    int i;
    for (i = 0; i < 4; i++)
        Update();
}
#endif

//100%
INCLUDE_ASM("render/graphicsman", cGraphicsMan_DeformMeshMatrix);
#ifdef SKIP_ASM
/**
 * Applies the NIS deformation to a mesh matrix: when m_isInNIS[6] is set, multiplies @p mat by the deformation matrix
 * that cPlants_getDeformationMatrix returns for the matrix's translation.
 *
 * @param mat  the mesh matrix, updated in place
 */
void cGraphicsMan::DeformMeshMatrix(t4Matrix& mat)
{
    if (m_isInNIS[6] != 0) {
        t4Matrix result;
        t4Vector pos = mat.row[3];
        t4Matrix product;
        t4Matrix* deform = cPlants_getDeformationMatrix((float*)(&pos));
        Mat4MulSetReorderVolatile(&product, &mat, deform);
        Mat4CopySetReorderVolatile(&result, &product);
        Mat4CopySetReorderVolatile(&mat, &result);
    }
}
#endif
