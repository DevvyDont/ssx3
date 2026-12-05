// Host platform layer: plat/gfx, the PC renderer's world model cache (see modelcache.h). Never compiled by the PS2
// build.

#include <stdlib.h>
#include <string.h>

#include "modelcache.h"
#include "framepace.h"

#ifndef SKIP_ASM
#define SKIP_ASM 1
#endif
#ifndef HOST
#define HOST 1
#endif
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#pragma clang diagnostic pop

namespace {

/** A mesh context record (tMeshContextRecord, not laid out in world/worldrecords.h; RenderModel's sMeshCtx_RM). */
struct sMeshCtx {
    short mMaterial;
    unsigned short mFlags;
    int mDmaOffset;             ///< the context's chain, relative to the model's (or the instance's) DMA data
};

/** A growable array on the host heap. */
template <class tItem> struct sGrow {
    tItem* mData;
    int mCount, mMax;
    sGrow() : mData(0), mCount(0), mMax(0) {}
    ~sGrow() { free(mData); }
    tItem* add(int n)
    {
        if (mCount + n > mMax) {
            int m = mMax ? mMax : 256;
            while (m < mCount + n)
                m *= 2;
            tItem* d = (tItem*)realloc(mData, sizeof(tItem) * m);
            if (!d)
                return 0;
            mData = d, mMax = m;
        }
        tItem* p = mData + mCount;
        mCount += n;
        return p;
    }
};

/** What one batch's UNPACKs carried (pointers into the packet data), collected until its MSCAL. */
struct sBatch {
    const unsigned int* mHeader;    ///< V4-32 x 2: the GIF tag, then (nStrips, -, n, -)
    const unsigned char* mLengths;  ///< V2-8 x nStrips: the strip lengths (x of each)
    const short* mUv;               ///< V2-16 x n: texture coordinates, 4.12
    const short* mPos;              ///< V3-16 x n: positions, 1.15 of the vertex scale
    const short* mNormals;          ///< V3-16 x n (the model's chains): normals, 1.15
    const unsigned short* mColours; ///< V4-5 x n (the instances' chains): RGBA5551
    int mNumLengths, mNumUv, mNumPos, mNumNormals, mNumColours;
};

/** Receives each decoded batch (pass 1: ITOP 0) of a chain. */
struct sBatchSink {
    virtual ~sBatchSink() {}
    virtual void batch(const sBatch& b) = 0;
};

/**
 * Runs the VIF codes of @p n words as chain 3's packets use them (MODELS.md §4): the UNPACKs are recorded by format
 * into the current batch (no VU memory is modelled: each array is read where the packet holds it), and an MSCAL with
 * ITOP 0 hands the batch to @p sink (the shared pass-2 MSCALs run with ITOP 1). @return 0 on an unknown code
 */
struct sVif {
    int mCl, mWl, mItop;
    sBatch mBatch;
    sBatchSink* mSink;
    int mUnknown;

    explicit sVif(sBatchSink* sink) : mCl(1), mWl(1), mItop(0), mSink(sink), mUnknown(0)
    {
        memset(&mBatch, 0, sizeof mBatch);
    }

    void run(const unsigned int* w, int n)
    {
        for (int i = 0; i < n;) {
            unsigned int code = w[i++];
            unsigned int cmd = (code >> 24) & 0x7F, num = (code >> 16) & 0xFF, imm = code & 0xFFFF;
            if ((cmd & 0x60) == 0x60) {
                i += unpack(cmd, num, w + i);
                continue;
            }
            switch (cmd) {
            case 0x00: case 0x02: case 0x03: case 0x05: case 0x06: case 0x07: case 0x10: case 0x11: case 0x13:
                break;                          // NOP, OFFSET, BASE, STMOD, MSKPATH3, MARK, FLUSHE / FLUSH / FLUSHA
            case 0x01:
                mCl = (int)(imm & 0xFF), mWl = (int)(imm >> 8);
                break;
            case 0x04:
                mItop = (int)(imm & 0x3FF);
                break;
            case 0x14: case 0x15: case 0x17:    // MSCAL, MSCALF, MSCNT
                if (mItop == 0 && mBatch.mHeader)
                    mSink->batch(mBatch);
                memset(&mBatch, 0, sizeof mBatch);
                break;
            case 0x20:
                i += 1;                         // STMASK
                break;
            case 0x30: case 0x31:
                i += 4;                         // STROW, STCOL
                break;
            case 0x4A:
                i += 2 * (num ? (int)num : 256); // MPG
                break;
            case 0x50: case 0x51:
                i += 4 * (imm ? (int)imm : 0x10000); // DIRECT, DIRECTHL
                break;
            default:
                mUnknown++;
                return;
            }
        }
    }

    /** One UNPACK of @p num vectors from @p data: records it, returns the words it takes. */
    int unpack(unsigned int cmd, unsigned int num, const unsigned int* data)
    {
        int vn = (int)((cmd >> 2) & 3), vl = (int)(cmd & 3);
        int count = num ? (int)num : 256;
        int full = count;
        if (mWl > mCl && mWl > 0)
            full = (count / mWl) * mCl + (count % mWl < mCl ? count % mWl : mCl);
        int bytes = vn == 3 && vl == 3 ? full * 2 : full * (vn + 1) * (32 >> vl) / 8;
        int words = (bytes + 3) / 4;
        if (vn == 3 && vl == 0) {
            if (count >= 2)
                mBatch.mHeader = data;
        } else if (vn == 1 && vl == 2) {
            mBatch.mLengths = (const unsigned char*)data, mBatch.mNumLengths = full;
        } else if (vn == 1 && vl == 1) {
            mBatch.mUv = (const short*)data, mBatch.mNumUv = full;
        } else if (vn == 2 && vl == 1) {
            if (!mBatch.mPos)
                mBatch.mPos = (const short*)data, mBatch.mNumPos = full;
            else
                mBatch.mNormals = (const short*)data, mBatch.mNumNormals = full;
        } else if (vn == 3 && vl == 3) {
            mBatch.mColours = (const unsigned short*)data, mBatch.mNumColours = full;
        }
        return words;
    }
};

/**
 * Walks the DMA chain at @p tag (REF / CNT blocks up to RET or END; the tags' TTE words are VIF codes too) through
 * @p vif. @return 0 when the chain has an unexpected tag or no end within the limit
 */
int WalkChain(const unsigned char* tag, sVif* vif)
{
    for (int guard = 0; guard < 4096 && tag; guard++) {
        unsigned int lo, hi;
        memcpy(&lo, tag, 4);
        memcpy(&hi, tag + 4, 4);
        int id = (int)((lo >> 28) & 7), qwc = (int)(lo & 0xFFFF);
        vif->run((const unsigned int*)(tag + 8), 2);
        switch (id) {
        case 3:                                     // REF: the data elsewhere, the next tag follows
            vif->run((const unsigned int*)(unsigned long)(hi & 0x7FFFFFFFu), qwc * 4);
            tag += 16;
            break;
        case 1:                                     // CNT: the data follows the tag
            vif->run((const unsigned int*)(tag + 16), qwc * 4);
            tag += 16 + 16 * qwc;
            break;
        case 0:                                     // REFE
            vif->run((const unsigned int*)(unsigned long)(hi & 0x7FFFFFFFu), qwc * 4);
            return vif->mUnknown == 0;
        case 6:                                     // RET (the chain's own end)
        case 7:                                     // END
            vif->run((const unsigned int*)(tag + 16), qwc * 4);
            return vif->mUnknown == 0;
        default:
            return 0;
        }
        if (vif->mUnknown)
            return 0;
    }
    return 0;
}

/** True when the batch's arrays add up: n vertices in each, the strip lengths summing to n, the GIF NLOOP = n. */
int BatchValid(const sBatch& b, int* n, int needColours)
{
    if (!b.mHeader || !b.mLengths || !b.mUv || !b.mPos)
        return 0;
    int strips = (int)b.mHeader[4], verts = (int)b.mHeader[6];
    if (verts <= 0 || verts > 256 || strips <= 0 || strips != b.mNumLengths || (int)(b.mHeader[0] & 0x7FFF) != verts)
        return 0;
    if (b.mNumUv != verts || b.mNumPos != verts)
        return 0;
    if (needColours ? b.mNumColours != verts : (b.mNormals && b.mNumNormals != verts))
        return 0;
    int sum = 0;
    for (int k = 0; k < strips; k++)
        sum += b.mLengths[2 * k];
    if (sum != verts)
        return 0;
    *n = verts;
    return 1;
}

/** Collects a model context's batches: vertices and a triangle list (relative to the context's first vertex). */
struct sModelSink : sBatchSink {
    sGrow<sGfxModelVertex>* mVertices;
    sGrow<unsigned short>* mIndices;
    int mFirst;                 ///< the context's first vertex
    int mBad;

    virtual void batch(const sBatch& b)
    {
        int n;
        if (!BatchValid(b, &n, 0)) {
            mBad++;
            return;
        }
        int base = mVertices->mCount - mFirst;
        sGfxModelVertex* v = mVertices->add(n);
        if (!v)
            return;
        for (int i = 0; i < n; i++) {
            v[i].mX = b.mPos[3 * i] * (1.0f / 32768.0f);
            v[i].mY = b.mPos[3 * i + 1] * (1.0f / 32768.0f);
            v[i].mZ = b.mPos[3 * i + 2] * (1.0f / 32768.0f);
            v[i].mU = b.mUv[2 * i] * (1.0f / 4096.0f);
            v[i].mV = b.mUv[2 * i + 1] * (1.0f / 4096.0f);
            if (b.mNormals) {
                v[i].mNx = b.mNormals[3 * i] * (1.0f / 32768.0f);
                v[i].mNy = b.mNormals[3 * i + 1] * (1.0f / 32768.0f);
                v[i].mNz = b.mNormals[3 * i + 2] * (1.0f / 32768.0f);
            } else {
                v[i].mNx = v[i].mNy = v[i].mNz = 0.0f;
            }
        }
        // the GIF strip, restarted at each length (the program sets ADC on each piece's first two vertices);
        // alternate winding; zero-area (repeated position) triangles dropped
        int k = 0;
        for (int s = 0; s < b.mNumLengths; s++) {
            int len = b.mLengths[2 * s];
            for (int j = 2; j < len; j++) {
                int a = k + j - 2, c1 = k + j - 1, c = k + j;
                if (j & 1) {
                    int t = a;
                    a = c1, c1 = t;
                }
                const short* pa = b.mPos + 3 * a;
                const short* pb = b.mPos + 3 * c1;
                const short* pc = b.mPos + 3 * c;
                if (!memcmp(pa, pb, 6) || !memcmp(pb, pc, 6) || !memcmp(pa, pc, 6))
                    continue;
                unsigned short* ix = mIndices->add(3);
                if (!ix)
                    return;
                ix[0] = (unsigned short)(base + a), ix[1] = (unsigned short)(base + c1);
                ix[2] = (unsigned short)(base + c);
            }
            k += len;
        }
    }
};

/** Collects an instance context's colours (the VIF's V4-5 expansion: 5-bit channels << 3, the A bit << 7). */
struct sColourSink : sBatchSink {
    sGrow<unsigned char>* mRgba;
    int mBad;

    virtual void batch(const sBatch& b)
    {
        int n;
        if (!BatchValid(b, &n, 1)) {
            mBad++;
            return;
        }
        unsigned char* c = mRgba->add(4 * n);
        if (!c)
            return;
        for (int i = 0; i < n; i++, c += 4) {
            unsigned int h = b.mColours[i];
            c[0] = (unsigned char)((h & 31) << 3);
            c[1] = (unsigned char)(((h >> 5) & 31) << 3);
            c[2] = (unsigned char)(((h >> 10) & 31) << 3);
            c[3] = (unsigned char)(((h >> 15) & 1) << 7);
        }
    }
};

/** The instance's DMA data (+0x98 after resolveInstanceDma: RenderModel's chain base for an unlit instance). */
const unsigned char* InstanceDmaBase(const tInstanceRecord* instance)
{
    unsigned int base;
    memcpy(&base, instance->unk_098, 4);
    return (const unsigned char*)(unsigned long)base;
}

/** Mesh @p i's context @p j of @p model, or 0. */
const sMeshCtx* Context(const tModelRecord* model, int i, int j)
{
    const tMeshRecord* mesh = model->m_MeshHeirarchy[i].m_Mesh;
    if (!mesh || j >= mesh->m_iNumContexts)
        return 0;
    return ((const sMeshCtx* const*)mesh->m_pContexts)[j];
}

} // namespace

cPCModelCache& cPCModelCache::Get()
{
    static cPCModelCache* sCache;
    if (!sCache) {
        sCache = (cPCModelCache*)calloc(1, sizeof(cPCModelCache));
        new (sCache) cPCModelCache;
    }
    return *sCache;
}

/** An empty cache. */
cPCModelCache::cPCModelCache()
{
    memset(mModels, 0, sizeof mModels);
    memset(mColours, 0, sizeof mColours);
    mRetiredModels = 0;
    mRetiredColours = 0;
    mOldModels[0] = mOldModels[1] = mOldModels[2] = 0;
    mOldColours[0] = mOldColours[1] = mOldColours[2] = 0;
    memset(&mStats, 0, sizeof mStats);
}

/** The hash bucket of record address @p key. */
unsigned int cPCModelCache::bucketOf(const void* key)
{
    unsigned int k = (unsigned int)(unsigned long)key;
    k ^= k >> 13;
    k *= 0x9E3779B1u;
    return (k >> 16) & (kBuckets - 1);
}

cPCModelCache::sModelEntry* cPCModelCache::findModel(const void* model) const
{
    for (sModelEntry* e = mModels[bucketOf(model)]; e; e = e->mNext)
        if (e->mMesh.mSource == model)
            return e;
    return 0;
}

cPCModelCache::sColourEntry* cPCModelCache::findColours(const void* dmaBase) const
{
    for (sColourEntry* e = mColours[bucketOf(dmaBase)]; e; e = e->mNext)
        if (e->mColours.mDmaBase == dmaBase)
            return e;
    return 0;
}

/**
 * Converts @p model: each hierarchy mesh's contexts, in order, decoded from the patched chain at m_pDmaData + the
 * context's offset. One allocation holds the entry and its arrays. @return the new entry (cached), or 0
 */
cPCModelCache::sModelEntry* cPCModelCache::buildModel(const tModelRecord* model)
{
    if (!model || model->m_iNumMeshes <= 0 || !model->m_MeshHeirarchy || !model->m_pDmaData)
        return 0;
    int numMeshes = model->m_iNumMeshes;
    sGrow<sGfxModelVertex> verts;
    sGrow<unsigned short> indices;
    sGrow<sGfxModelContext> contexts;
    sGrow<int> first;
    int bad = 0;
    for (int i = 0; i < numMeshes; i++) {
        *first.add(1) = contexts.mCount;
        const tMeshRecord* mesh = model->m_MeshHeirarchy[i].m_Mesh;
        int n = mesh ? mesh->m_iNumContexts : 0;
        for (int j = 0; j < n; j++) {
            const sMeshCtx* ctx = Context(model, i, j);
            sGfxModelContext* c = contexts.add(1);
            if (!c)
                return 0;
            memset(c, 0, sizeof *c);
            c->mFirstVertex = verts.mCount;
            c->mFirstIndex = indices.mCount;
            if (!ctx)
                continue;
            c->mMaterial = ctx->mMaterial;
            c->mFlags = ctx->mFlags;
            sModelSink sink;
            sink.mVertices = &verts, sink.mIndices = &indices, sink.mFirst = verts.mCount, sink.mBad = 0;
            sVif vif(&sink);
            if (!WalkChain((const unsigned char*)model->m_pDmaData + ctx->mDmaOffset, &vif))
                sink.mBad++;
            bad += sink.mBad;
            c->mNumVertices = verts.mCount - c->mFirstVertex;
            c->mNumIndices = indices.mCount - c->mFirstIndex;
        }
    }
    *first.add(1) = contexts.mCount;
    size_t size = sizeof(sModelEntry) + sizeof(int) * (size_t)first.mCount
                  + sizeof(sGfxModelContext) * (size_t)contexts.mCount + sizeof(sGfxModelVertex) * (size_t)verts.mCount
                  + sizeof(unsigned short) * (size_t)indices.mCount;
    sModelEntry* e = (sModelEntry*)malloc(size);
    if (!e)
        return 0;
    char* p = (char*)(e + 1);
    sGfxModelMesh& m = e->mMesh;
    m.mSource = model;
    m.mId = model->m_RID;
    m.mNumMeshes = numMeshes;
    m.mFirstContext = (int*)p;
    memcpy(p, first.mData, sizeof(int) * first.mCount);
    p += sizeof(int) * first.mCount;
    m.mContexts = (sGfxModelContext*)p;
    m.mNumContexts = contexts.mCount;
    if (contexts.mCount)
        memcpy(p, contexts.mData, sizeof(sGfxModelContext) * contexts.mCount);
    p += sizeof(sGfxModelContext) * contexts.mCount;
    m.mVertices = (sGfxModelVertex*)p;
    m.mNumVertices = verts.mCount;
    if (verts.mCount)
        memcpy(p, verts.mData, sizeof(sGfxModelVertex) * verts.mCount);
    p += sizeof(sGfxModelVertex) * verts.mCount;
    m.mIndices = (unsigned short*)p;
    m.mNumIndices = indices.mCount;
    if (indices.mCount)
        memcpy(p, indices.mData, sizeof(unsigned short) * indices.mCount);
    m.mBadBatches = bad;
    unsigned int b = bucketOf(model);
    e->mNext = mModels[b];
    mModels[b] = e;
    mStats.mLiveModels++;
    if (mStats.mLiveModels > mStats.mPeakModels)
        mStats.mPeakModels = mStats.mLiveModels;
    mStats.mBadBatches += bad;
    mStats.mLiveVertices += verts.mCount;
    return e;
}

/**
 * Converts @p instance's colours for @p mesh: every context's chain at the instance's DMA data + the context's offset
 * (the order RenderModel walks). A context whose colour count differs from the mesh's leaves the whole entry without
 * colours (counted). @return the new entry (cached), or 0
 */
cPCModelCache::sColourEntry* cPCModelCache::buildColours(const tInstanceRecord* instance, const sGfxModelMesh* mesh)
{
    const unsigned char* base = InstanceDmaBase(instance);
    const tModelRecord* model = instance->m_Model;
    if (!base || !model || !mesh || mesh->mSource != model)
        return 0;
    sGrow<unsigned char> rgba;
    int ok = 1;
    for (int i = 0; i < mesh->mNumMeshes && ok; i++) {
        for (int c = mesh->mFirstContext[i]; c < mesh->mFirstContext[i + 1]; c++) {
            const sMeshCtx* ctx = Context(model, i, c - mesh->mFirstContext[i]);
            int before = rgba.mCount;
            if (ctx) {
                sColourSink sink;
                sink.mRgba = &rgba, sink.mBad = 0;
                sVif vif(&sink);
                if (!WalkChain(base + ctx->mDmaOffset, &vif))
                    sink.mBad++;
            }
            if (rgba.mCount - before != 4 * mesh->mContexts[c].mNumVertices) {
                ok = 0;
                break;
            }
        }
    }
    sColourEntry* e = (sColourEntry*)malloc(sizeof(sColourEntry) + (ok ? (size_t)rgba.mCount : 0));
    if (!e)
        return 0;
    e->mColours.mDmaBase = base;
    e->mColours.mModel = model;
    e->mColours.mModelId = model->m_RID;
    e->mColours.mNumVertices = ok ? rgba.mCount / 4 : 0;
    e->mColours.mRgba = ok ? (unsigned char*)(e + 1) : 0;
    if (ok && rgba.mCount)
        memcpy(e + 1, rgba.mData, (size_t)rgba.mCount);
    if (!ok)
        mStats.mColourMismatch++;
    unsigned int b = bucketOf(base);
    e->mNext = mColours[b];
    mColours[b] = e;
    mStats.mLiveColours++;
    if (mStats.mLiveColours > mStats.mPeakColours)
        mStats.mPeakColours = mStats.mLiveColours;
    return e;
}

/** Moves @p model's mesh to the retired list (freed by EndFrame), or counts an unknown unresolve. */
void cPCModelCache::retireModel(const void* model)
{
    for (sModelEntry** link = &mModels[bucketOf(model)]; *link; link = &(*link)->mNext) {
        sModelEntry* e = *link;
        if (e->mMesh.mSource != model)
            continue;
        *link = e->mNext;
        e->mNext = mRetiredModels;
        mRetiredModels = e;
        mStats.mLiveModels--;
        mStats.mLiveVertices -= e->mMesh.mNumVertices;
        mStats.mRetired++;
        return;
    }
    mStats.mModelsUnknown++;
}

/** Moves the colours keyed by @p dmaBase to the retired list (freed by EndFrame), or counts an unknown one. */
void cPCModelCache::retireColours(const void* dmaBase)
{
    for (sColourEntry** link = &mColours[bucketOf(dmaBase)]; *link; link = &(*link)->mNext) {
        sColourEntry* e = *link;
        if (e->mColours.mDmaBase != dmaBase)
            continue;
        *link = e->mNext;
        e->mNext = mRetiredColours;
        mRetiredColours = e;
        mStats.mLiveColours--;
        mStats.mRetired++;
        return;
    }
    mStats.mColoursUnknown++;
}

void cPCModelCache::ModelResolved(const tModelRecord* model)
{
    sModelEntry* e = findModel(model);
    if (e) {
        if (e->mMesh.mId == model->m_RID)
            return;                             // resolved again at the same address: the entry is current
        retireModel(model);
        mStats.mModelsStale++;
    }
    if (buildModel(model))
        mStats.mModelsBuilt++;
}

void cPCModelCache::ModelUnresolved(const tModelRecord* model)
{
    retireModel(model);
}

void cPCModelCache::InstanceResolved(const tInstanceRecord* instance)
{
    const unsigned char* base = InstanceDmaBase(instance);
    if (!base || !instance->m_Model)
        return;
    sColourEntry* e = findColours(base);
    if (e) {
        if (e->mColours.mModel == instance->m_Model && e->mColours.mModelId == instance->m_Model->m_RID)
            return;
        retireColours(base);
        mStats.mColoursStale++;
    }
    sModelEntry* m = findModel(instance->m_Model);
    if (!m || m->mMesh.mId != instance->m_Model->m_RID)
        return;                                 // its model is converted later; the colours at the first draw
    if (buildColours(instance, &m->mMesh))
        mStats.mColoursBuilt++;
}

void cPCModelCache::InstanceUnresolved(const tInstanceRecord* instance)
{
    const unsigned char* base = InstanceDmaBase(instance);
    if (base && findColours(base))
        retireColours(base);
    else
        mStats.mColoursUnknown++;
}

const sGfxModelMesh* cPCModelCache::Mesh(const tModelRecord* model)
{
    if (!model)
        return 0;
    sModelEntry* e = findModel(model);
    if (e && e->mMesh.mId == model->m_RID)
        return &e->mMesh;
    if (e) {
        retireModel(model);
        mStats.mModelsStale++;
    }
    e = buildModel(model);
    if (!e)
        return 0;
    mStats.mModelsLate++;
    return &e->mMesh;
}

const sGfxInstanceColours* cPCModelCache::Colours(const tInstanceRecord* instance, const sGfxModelMesh* mesh)
{
    const unsigned char* base = InstanceDmaBase(instance);
    if (!base || !mesh)
        return 0;
    sColourEntry* e = findColours(base);
    if (e && e->mColours.mModel == mesh->mSource && e->mColours.mModelId == mesh->mId)
        return &e->mColours;
    if (e) {
        retireColours(base);
        mStats.mColoursStale++;
    }
    e = buildColours(instance, mesh);
    if (!e)
        return 0;
    mStats.mColoursLate++;
    return &e->mColours;
}

void cPCModelCache::EndFrame()
{
    if (int keep = GfxPaceKeepFrames()) {   // round F1: the two ticks the paced pictures show may still use them
        sModelEntry* m = mOldModels[keep - 1];  // (round R1: three with the render thread)
        sColourEntry* c = mOldColours[keep - 1];
        for (int i = keep - 1; i > 0; i--) {
            mOldModels[i] = mOldModels[i - 1];
            mOldColours[i] = mOldColours[i - 1];
        }
        mOldModels[0] = mRetiredModels;
        mRetiredModels = m;
        mOldColours[0] = mRetiredColours;
        mRetiredColours = c;
    }
    if (mRetiredModels || mRetiredColours)
        GfxPaceCheckFree("the model cache's meshes or colours");
    while (sModelEntry* e = mRetiredModels) {
        mRetiredModels = e->mNext;
        GfxPacePoison(e);
        free(e);
        mStats.mModelsFreed++;
    }
    while (sColourEntry* e = mRetiredColours) {
        mRetiredColours = e->mNext;
        GfxPacePoison(e);
        free(e);
        mStats.mColoursFreed++;
    }
    mStats.mRetired = 0;
}

int GfxModelMeshQuad(const tInstanceRecord* instance, int mesh, float pos[4][3], float uv[4][2], float argb[4][4])
{
    const tModelRecord* model = instance ? instance->m_Model : 0;
    cPCModelCache& cache = cPCModelCache::Get();
    const sGfxModelMesh* m = cache.Mesh(model);
    if (!m || mesh < 0 || mesh >= m->mNumMeshes || m->mFirstContext[mesh] == m->mFirstContext[mesh + 1])
        return 0;
    const sGfxModelContext& c = m->mContexts[m->mFirstContext[mesh]];
    if (c.mNumVertices < 4)
        return 0;
    const sGfxInstanceColours* col = cache.Colours(instance, m);
    float scale[3];
    memcpy(scale, model->unk_018, sizeof scale);
    float k[3];
    for (int e = 0; e < 3; e++)
        k[e] = scale[e] * 3.0518509447574615e-05f;   // the PS2's 1 / 32767
    for (int i = 0; i < 4; i++) {
        const sGfxModelVertex& v = m->mVertices[c.mFirstVertex + i];
        // the int16s and 4.12s back from their exact float forms
        pos[i][0] = (float)(int)(v.mX * 32768.0f) * k[0];
        pos[i][1] = (float)(int)(v.mY * 32768.0f) * k[1];
        pos[i][2] = (float)(int)(v.mZ * 32768.0f) * k[2];
        uv[i][0] = (float)(int)(v.mU * 4096.0f) * 0.000244140625f;
        uv[i][1] = (float)(int)(v.mV * 4096.0f) * 0.000244140625f;
        const unsigned char* rgba = col && col->mRgba ? col->mRgba + 4 * (c.mFirstVertex + i) : 0;
        if (rgba) {
            argb[i][0] = (float)(rgba[3] >> 7);
            argb[i][1] = (float)(rgba[0] >> 3) * 0.032258063554763794f;
            argb[i][2] = (float)(rgba[1] >> 3) * 0.032258063554763794f;
            argb[i][3] = (float)(rgba[2] >> 3) * 0.032258063554763794f;
        } else {
            argb[i][0] = argb[i][1] = argb[i][2] = argb[i][3] = 0.0f;
        }
    }
    return 1;
}
