// Host platform layer: plat/gfx, the PC renderer's character cache (see charcache.h). Never compiled by the PS2
// build.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "charcache.h"
#include "framepace.h"
#include "gfxdraw.h"                     // GfxGetEnv
#include "../plat/hostlog.h"

namespace {

/** A 32-bit word of game data at @p p + @p off (the MPF header and tables are 32-bit little-endian). */
unsigned int Rd32(const void* p, int off)
{
    unsigned int v;
    memcpy(&v, (const char*)p + off, 4);
    return v;
}

/** A 16-bit word of game data at @p p + @p off. */
short Rd16(const void* p, int off)
{
    short v;
    memcpy(&v, (const char*)p + off, 2);
    return v;
}

/** A relocated pointer the game stored as a 32-bit word. */
const unsigned char* RdPtr(const void* p, int off)
{
    return (const unsigned char*)(unsigned long)Rd32(p, off);
}

// The relocated part header (cPS2GraphicsMan::ResolveCharModel's sMdl_66F0, DrawCharModel's sMdl_A610)
enum {
    kHdrChunks = 0x20,          ///< the chunk table's offset from the data
    kHdrLists = 0x3C,           ///< the matrix lists (relocated: count, shared blended-matrix ids)
    kHdrNumLists = 0x46,
    kHdrNumChunks = 0x48,
    kHdrWeights = 0x40,         ///< the morph weights (relocated: cAnimModel's morph channels for this part)
    kHdrNumTargets = 0x50,      ///< the morph-target count (short)
    kChunkSize = 0x14,          ///< flags, texture, env (short), alpha (short), sub-mesh count, sub-mesh table
    kSubSize = 8,               ///< key table, key count
    kKeySize = 8,               ///< the chain, the morph deltas (both relocated)
    kListSize = 8,              ///< count, index table
    kMaxBatchVertices = 512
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
    /** Hands the storage over (the caller frees it). */
    tItem* release()
    {
        tItem* d = mData;
        mData = 0, mCount = mMax = 0;
        return d;
    }
};

/** One batch's arrays as its UNPACKs carried them (pointers into the packet data). */
struct sCharBatch {
    const unsigned int* mHeader;    ///< V4-32 x (2 + nStrips): GIF tag, (nStrips, boneAddr, nrmAddr, n), lengths
    int mHeaderQw;
    const short* mUvbn;             ///< V4-16 x n: u, v (4.12), boneAddr, nrmAddr
    const short* mNormals;          ///< V3-16 x n: 1.15
    const float* mPos;              ///< V3-32 x n
    const unsigned int* mShadow;    ///< shadow batches: V4-32 x n right after the header: x, y, z, boneAddr
    int mNumUvbn, mNumNormals, mNumPos, mNumShadow;
};

/** What the converter collects for one chunk while its chains run. */
struct sChunkBuild {
    sGrow<sGfxCharVertex>* mVertices;
    sGrow<unsigned short> mDraw;    ///< relative to the chunk's first vertex
    sGrow<unsigned short> mEnv;
    sGrow<unsigned short> mShadow;  ///< the shadow batches' triangles, relative to the chunk's first vertex
    int mFirstVertex;
    const unsigned char* mList;     ///< the current sub-mesh's matrix list (count, ids), or 0
    sGfxCharMesh* mMesh;
};

/** The triangles one drawn batch added to its chunk (its index range in sChunkBuild::mDraw). */
struct sDrawn {
    int mFirst, mCount;             ///< -1: nothing drawn in that buffer yet
};

/**
 * Runs a chain's VIF codes as chain 6 uses them (MODELS.md §7, VU1.md §6). The UNPACKs (all TOPS-relative) fill the
 * pending batch of the current TOPS buffer; every MSCAL runs a program on that buffer, then the VIF flips TOPS:
 * 0x0 / 0x50 draw the pending batch (per-vertex / per-batch matrices), 0x30 re-draws (environment pass) the batch
 * last drawn in that buffer, 0x20 is the shadow program; the rest (0x40: a GS state kick) draw nothing here.
 */
struct sCharVif {
    int mCl, mWl;
    int mParity;
    unsigned int mLastProgram;
    sCharBatch mPending[2];
    sDrawn mDrawn[2];
    sChunkBuild* mBuild;
    int mUnknown;

    explicit sCharVif(sChunkBuild* build) : mCl(1), mWl(1), mParity(0), mLastProgram(0), mBuild(build), mUnknown(0)
    {
        memset(mPending, 0, sizeof mPending);
        mDrawn[0].mFirst = mDrawn[1].mFirst = -1;
        mDrawn[0].mCount = mDrawn[1].mCount = 0;
    }

    /** Runs @p n words of VIF codes at @p w (UNPACK data inline); stops at an unknown code (mUnknown). */
    void run(const unsigned int* w, int n)
    {
        for (int i = 0; i < n;) {
            unsigned int code = w[i++];
            unsigned int cmd = (code >> 24) & 0x7F, num = (code >> 16) & 0xFF, imm = code & 0xFFFF;
            if ((cmd & 0x60) == 0x60) {
                i += unpack(cmd, num, imm, w + i);
                continue;
            }
            switch (cmd) {
            case 0x00: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: case 0x10: case 0x11:
            case 0x13:
                break;                          // NOP, OFFSET, BASE, ITOP, STMOD, MSKPATH3, MARK, FLUSHE / FLUSH / A
            case 0x01:
                mCl = (int)(imm & 0xFF), mWl = (int)(imm >> 8);
                break;
            case 0x14: case 0x15:               // MSCAL, MSCALF
                program(imm * 8);
                break;
            case 0x17:                          // MSCNT: the program after the last one's E bit (none on this disc)
                program(mLastProgram);
                break;
            case 0x20:
                i += 1;                         // STMASK (the masks only fill the w lanes the converter ignores)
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

    /** One UNPACK of @p num vectors from @p data into the current buffer's pending batch; @return its words. */
    int unpack(unsigned int cmd, unsigned int num, unsigned int imm, const unsigned int* data)
    {
        int vn = (int)((cmd >> 2) & 3), vl = (int)(cmd & 3);
        int count = num ? (int)num : 256;
        int full = count;
        if (mWl > mCl && mWl > 0)
            full = (count / mWl) * mCl + (count % mWl < mCl ? count % mWl : mCl);
        int bytes = vn == 3 && vl == 3 ? full * 2 : full * (vn + 1) * (32 >> vl) / 8;
        int words = (bytes + 3) / 4;
        sCharBatch& b = mPending[mParity];
        if (!(imm & 0x8000))
            return words;                       // absolute (none in the chains)
        if (vn == 3 && vl == 0 && (imm & 0x3FF) == 0) {
            memset(&b, 0, sizeof b);            // a new batch starts with its header at TOPS
            b.mHeader = data, b.mHeaderQw = full;
        } else if (vn == 3 && vl == 1) {
            b.mUvbn = (const short*)data, b.mNumUvbn = full;
        } else if (vn == 2 && vl == 1) {
            b.mNormals = (const short*)data, b.mNumNormals = full;
        } else if (vn == 2 && vl == 0) {
            b.mPos = (const float*)data, b.mNumPos = full;
        } else if (vn == 3 && vl == 0 && b.mHeader && (int)(imm & 0x3FF) == b.mHeaderQw) {
            b.mShadow = (const unsigned int*)data, b.mNumShadow = full;
        }
        return words;
    }

    /** An MSCAL of @p entry on the current TOPS buffer, then the flip. */
    void program(unsigned int entry)
    {
        mLastProgram = entry;
        sDrawn& d = mDrawn[mParity];
        switch (entry) {
        case 0x0:
        case 0x50:
            draw(entry == 0x50);
            break;
        case 0x30:
            mBuild->mMesh->mEnvBatches++;
            if (d.mFirst >= 0) {
                unsigned short* ix = mBuild->mEnv.add(d.mCount);
                if (ix)
                    memcpy(ix, mBuild->mDraw.mData + d.mFirst, sizeof(unsigned short) * d.mCount);
            }
            break;
        case 0x20:
            mBuild->mMesh->mShadowBatches++;
            shadow();
            d.mFirst = -1;
            break;
        default:
            break;
        }
        mParity ^= 1;
    }

    /** Converts the pending batch of the current buffer (MSCAL 0x0 / 0x50, or a morph key's batch). */
    void draw(int headerBones)
    {
        sCharBatch& b = mPending[mParity];
        sDrawn& d = mDrawn[mParity];
        sGfxCharMesh* mesh = mBuild->mMesh;
        d.mFirst = -1;
        if (!b.mHeader)
            return;
        mesh->mBatches++;
        int n;
        if (!valid(b, &n)) {
            mesh->mBadBatches++;
            return;
        }
        const unsigned char* list = mBuild->mList;
        int listCount = list ? (int)Rd32(list, 0) : 0;
        const unsigned char* ids = list ? RdPtr(list, 4) : 0;
        int base = mBuild->mVertices->mCount - mBuild->mFirstVertex;
        if (base + n > 0x10000) {
            mesh->mBadBatches++;
            return;
        }
        // check every matrix slot first, so a bad batch adds nothing
        for (int i = 0; i < n; i++) {
            int boneAddr = headerBones ? (int)b.mHeader[5] : b.mUvbn[4 * i + 2];
            int nrmAddr = headerBones ? (int)b.mHeader[6] : b.mUvbn[4 * i + 3];
            int k = (boneAddr - 0x11) / 4, kn = (nrmAddr - 0x75) / 3;
            if (boneAddr < 0x11 || (boneAddr - 0x11) % 4 || k >= listCount || nrmAddr < 0x75 ||
                (nrmAddr - 0x75) % 3 || kn >= listCount) {
                mesh->mBadBatches++;
                return;
            }
        }
        sGfxCharVertex* v = mBuild->mVertices->add(n);
        if (!v)
            return;
        for (int i = 0; i < n; i++) {
            int boneAddr = headerBones ? (int)b.mHeader[5] : b.mUvbn[4 * i + 2];
            int nrmAddr = headerBones ? (int)b.mHeader[6] : b.mUvbn[4 * i + 3];
            int k = (boneAddr - 0x11) / 4, kn = (nrmAddr - 0x75) / 3;
            memcpy(&v[i].mX, b.mPos + 3 * i, 3 * sizeof(float));
            v[i].mNx = b.mNormals[3 * i] * (1.0f / 32768.0f);
            v[i].mNy = b.mNormals[3 * i + 1] * (1.0f / 32768.0f);
            v[i].mNz = b.mNormals[3 * i + 2] * (1.0f / 32768.0f);
            v[i].mU = b.mUvbn[4 * i] * (1.0f / 4096.0f);
            v[i].mV = b.mUvbn[4 * i + 1] * (1.0f / 4096.0f);
            v[i].mBone = (unsigned short)Rd32(ids, 4 * k);
            v[i].mNormalBone = (unsigned short)Rd32(ids, 4 * kn);
            if (v[i].mBone + 1 > mesh->mMaxPalette)
                mesh->mMaxPalette = v[i].mBone + 1;
            if (v[i].mNormalBone + 1 > mesh->mMaxPalette)
                mesh->mMaxPalette = v[i].mNormalBone + 1;
        }
        // the GIF strip restarted at each length (the program fails the first two vertices of each piece);
        // alternate winding; zero-area (repeated position) triangles dropped
        d.mFirst = mBuild->mDraw.mCount;
        int strips = (int)b.mHeader[4], k0 = 0;
        for (int s = 0; s < strips; s++) {
            int len = (int)b.mHeader[4 * (2 + s)];
            for (int j = 2; j < len; j++) {
                int a = k0 + j - 2, c1 = k0 + j - 1, c = k0 + j;
                if (j & 1) {
                    int t = a;
                    a = c1, c1 = t;
                }
                const float* pa = b.mPos + 3 * a;
                const float* pb = b.mPos + 3 * c1;
                const float* pc = b.mPos + 3 * c;
                if (!memcmp(pa, pb, 12) || !memcmp(pb, pc, 12) || !memcmp(pa, pc, 12))
                    continue;
                unsigned short* ix = mBuild->mDraw.add(3);
                if (!ix)
                    return;
                ix[0] = (unsigned short)(base + a), ix[1] = (unsigned short)(base + c1);
                ix[2] = (unsigned short)(base + c);
            }
            k0 += len;
        }
        d.mCount = mBuild->mDraw.mCount - d.mFirst;
    }

    /**
     * Converts the pending batch of the current buffer as a shadow batch (MSCAL 0x20, program 0xCB8: VU1.md §6): its
     * V4-32 vertices (position, boneAddr in w) and the header's strips (cut as draw's) into the shadow list.
     */
    void shadow()
    {
        sCharBatch& b = mPending[mParity];
        sGfxCharMesh* mesh = mBuild->mMesh;
        if (!b.mHeader || !b.mShadow || b.mHeaderQw < 2)
            return;
        int strips = (int)b.mHeader[4], n = (int)b.mHeader[7];
        int sum = 0;
        for (int s = 0; s < strips && s < b.mHeaderQw - 2; s++)
            sum += (int)b.mHeader[4 * (2 + s)];
        const unsigned char* list = mBuild->mList;
        int listCount = list ? (int)Rd32(list, 0) : 0;
        const unsigned char* ids = list ? RdPtr(list, 4) : 0;
        int base = mBuild->mVertices->mCount - mBuild->mFirstVertex;
        if (n <= 0 || n > kMaxBatchVertices || n != b.mNumShadow || strips != b.mHeaderQw - 2 || sum != n ||
            base + n > 0x10000) {
            mesh->mBadBatches++;
            return;
        }
        for (int i = 0; i < n; i++) {
            int boneAddr = (int)b.mShadow[4 * i + 3];
            if (boneAddr < 0x11 || (boneAddr - 0x11) % 4 || (boneAddr - 0x11) / 4 >= listCount) {
                mesh->mBadBatches++;
                return;
            }
        }
        sGfxCharVertex* v = mBuild->mVertices->add(n);
        if (!v)
            return;
        for (int i = 0; i < n; i++) {
            memset(&v[i], 0, sizeof v[i]);
            memcpy(&v[i].mX, b.mShadow + 4 * i, 3 * sizeof(float));
            v[i].mBone = v[i].mNormalBone = (unsigned short)Rd32(ids, 4 * (((int)b.mShadow[4 * i + 3] - 0x11) / 4));
            if (v[i].mBone + 1 > mesh->mMaxPalette)
                mesh->mMaxPalette = v[i].mBone + 1;
        }
        const float* pos = (const float*)b.mShadow;
        for (int s = 0, k0 = 0; s < strips; s++) {
            int len = (int)b.mHeader[4 * (2 + s)];
            for (int j = 2; j < len; j++) {
                int a = k0 + j - 2, c1 = k0 + j - 1, c = k0 + j;
                if (j & 1) {
                    int t = a;
                    a = c1, c1 = t;
                }
                if (!memcmp(pos + 4 * a, pos + 4 * c1, 12) || !memcmp(pos + 4 * c1, pos + 4 * c, 12) ||
                    !memcmp(pos + 4 * a, pos + 4 * c, 12))
                    continue;
                unsigned short* ix = mBuild->mShadow.add(3);
                if (!ix)
                    return;
                ix[0] = (unsigned short)(base + a), ix[1] = (unsigned short)(base + c1);
                ix[2] = (unsigned short)(base + c);
            }
            k0 += len;
        }
    }

    /** The batch's arrays add up: n vertices each, the strip lengths summing to n, the GIF NLOOP = n. */
    static int valid(const sCharBatch& b, int* n)
    {
        if (!b.mHeader || b.mHeaderQw < 2 || !b.mUvbn || !b.mNormals || !b.mPos)
            return 0;
        int strips = (int)b.mHeader[4], verts = (int)b.mHeader[7];
        if (verts <= 0 || verts > kMaxBatchVertices || strips <= 0 || strips != b.mHeaderQw - 2 ||
            (int)(b.mHeader[0] & 0x7FFF) != verts)
            return 0;
        if (b.mNumUvbn != verts || b.mNumNormals != verts || b.mNumPos != verts)
            return 0;
        int sum = 0;
        for (int s = 0; s < strips; s++)
            sum += (int)b.mHeader[4 * (2 + s)];
        if (sum != verts)
            return 0;
        *n = verts;
        return 1;
    }
};

/**
 * Walks the DMA chain at @p tag (CNT / REF blocks up to RET or END; the tags' TTE words are VIF codes too) through
 * @p vif. @return 0 on an unexpected tag, an unknown VIF code or no end within the limit
 */
int WalkChain(const unsigned char* tag, sCharVif* vif)
{
    for (int guard = 0; guard < 4096 && tag; guard++) {
        unsigned int lo = Rd32(tag, 0), hi = Rd32(tag, 4);
        int id = (int)((lo >> 28) & 7), qwc = (int)(lo & 0xFFFF);
        vif->run((const unsigned int*)(tag + 8), 2);
        switch (id) {
        case 3:                                     // REF
            vif->run((const unsigned int*)(unsigned long)(hi & 0x7FFFFFFFu), qwc * 4);
            tag += 16;
            break;
        case 1:                                     // CNT
            vif->run((const unsigned int*)(tag + 16), qwc * 4);
            tag += 16 + 16 * qwc;
            break;
        case 0:                                     // REFE
            vif->run((const unsigned int*)(unsigned long)(hi & 0x7FFFFFFFu), qwc * 4);
            return vif->mUnknown == 0;
        case 6:                                     // RET: the chain's end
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

} // namespace

int GfxCharMeshBuild(const tMdfModelHeader* header, const char* data, sGfxCharMesh* mesh)
{
    memset(mesh, 0, sizeof *mesh);
    mesh->mHeader = header;
    mesh->mData = data;
    memcpy(mesh->mName, header, sizeof mesh->mName);
    if (!data)
        return 0;
    int numChunks = Rd16(header, kHdrNumChunks), numLists = Rd16(header, kHdrNumLists);
    const unsigned char* chunks = (const unsigned char*)data + (int)Rd32(header, kHdrChunks);
    const unsigned char* lists = RdPtr(header, kHdrLists);
    if (numChunks <= 0 || numChunks > 256)
        return 0;
    mesh->mChunks = (sGfxCharChunk*)calloc((size_t)numChunks, sizeof(sGfxCharChunk));
    if (!mesh->mChunks)
        return 0;
    mesh->mNumChunks = numChunks;
    sGrow<sGfxCharVertex> vertices;
    sGrow<unsigned short> indices;
    sGrow<sGfxCharMorphKey> morphKeys;
    int matIdx = 0;
    for (int c = 0; c < numChunks; c++) {
        const unsigned char* chunk = chunks + kChunkSize * c;
        unsigned int flags = Rd32(chunk, 0);
        int numSubs = (int)Rd32(chunk, 0xC);
        const unsigned char* subs = RdPtr(chunk, 0x10);
        sGfxCharChunk& out = mesh->mChunks[c];
        out.mFlags = flags;
        out.mFirstVertex = vertices.mCount;
        sChunkBuild build;
        build.mVertices = &vertices;
        build.mFirstVertex = vertices.mCount;
        build.mMesh = mesh;
        if (flags & 0x101) {
            for (int s = 0; s < numSubs; s++) {
                const unsigned char* sub = subs + kSubSize * s;
                const unsigned char* keys = RdPtr(sub, 0);
                int numKeys = (int)Rd32(sub, 4);
                build.mList = matIdx + s < numLists && lists ? lists + kListSize * (matIdx + s) : 0;
                if (flags & 1) {
                    // DrawCharModel: a CALL of the first key's chain (its own MSCALs, RET at the end)
                    sCharVif vif(&build);
                    if (numKeys <= 0 || !WalkChain(RdPtr(keys, 0), &vif))
                        mesh->mBadChains++;
                } else {
                    // a morph chunk: each key is one batch, drawn by DrawCharModel's MSCAL 0x398 (per-vertex bones)
                    for (int k = 0; k < numKeys; k++) {
                        sCharVif vif(&build);
                        if (!WalkChain(RdPtr(keys, kKeySize * k), &vif)) {
                            mesh->mBadChains++;
                            continue;
                        }
                        mesh->mMorphBatches++;
                        int first = vertices.mCount;
                        vif.draw(0);
                        const unsigned char* deltas = RdPtr(keys, kKeySize * k + 4);
                        sGfxCharMorphKey* mk = vertices.mCount > first && deltas ? morphKeys.add(1) : 0;
                        if (mk)
                            mk->mFirstVertex = first, mk->mNumVertices = vertices.mCount - first, mk->mDeltas = deltas;
                    }
                }
            }
        }
        matIdx += numSubs;
        out.mNumVertices = vertices.mCount - out.mFirstVertex;
        out.mFirstIndex = indices.mCount;
        out.mNumIndices = build.mDraw.mCount;
        unsigned short* d = indices.add(build.mDraw.mCount);
        if (d && build.mDraw.mCount)
            memcpy(d, build.mDraw.mData, sizeof(unsigned short) * build.mDraw.mCount);
        out.mFirstEnvIndex = indices.mCount;
        out.mNumEnvIndices = build.mEnv.mCount;
        unsigned short* e = indices.add(build.mEnv.mCount);
        if (e && build.mEnv.mCount)
            memcpy(e, build.mEnv.mData, sizeof(unsigned short) * build.mEnv.mCount);
        out.mFirstShadowIndex = indices.mCount;
        out.mNumShadowIndices = build.mShadow.mCount;
        unsigned short* sh = indices.add(build.mShadow.mCount);
        if (sh && build.mShadow.mCount)
            memcpy(sh, build.mShadow.mData, sizeof(unsigned short) * build.mShadow.mCount);
    }
    mesh->mNumVertices = vertices.mCount;
    mesh->mVertices = vertices.release();
    mesh->mNumIndices = indices.mCount;
    mesh->mIndices = indices.release();
    mesh->mNumMorphKeys = morphKeys.mCount;
    mesh->mMorphKeys = morphKeys.release();
    return mesh->mNumVertices > 0;
}

void GfxCharMeshFree(sGfxCharMesh* mesh)
{
    free(mesh->mChunks);
    free(mesh->mVertices);
    free(mesh->mIndices);
    free(mesh->mMorphKeys);
    memset(mesh, 0, sizeof *mesh);
}

namespace {

/**
 * The records of one morph target's delta block @p block (MODELS.md §7): a RET tag whose qwc covers STCYCL 1,1, an
 * UNPACK V4-8 (signed) to TOPS + 0xB5 and MSCAL 0x2 (the morph program, jump-table slot 0x10), which applies them
 * before the next target's block; a target that moves none of the batch's vertices has a one-qw block with no UNPACK
 * (and MSCAL 0x8). The first record holds the count in x; each other is (dx, dy, dz, the vertex's offset in the batch:
 * 3 qw per vertex). @return the delta records' count (*@p records: the first; 0: none), or -1 on an unknown VIF code
 */
int MorphRecords(const unsigned char* block, const signed char** records)
{
    unsigned int tag = Rd32(block, 0);
    int words = 2 + 4 * (int)(tag & 0xFFFF);
    if (((tag >> 28) & 7) != 6)
        return -1;
    for (int i = 0; i < words;) {
        unsigned int code = Rd32(block, 8 + 4 * i);
        unsigned int cmd = (code >> 24) & 0x7F;
        if (cmd == 0x00 || cmd == 0x01 || cmd == 0x10 || cmd == 0x11 || cmd == 0x13 || cmd == 0x14) {
            i++;                                // NOP, STCYCL, FLUSHE, FLUSH, FLUSHA, MSCAL
            continue;
        }
        if ((cmd & 0x60) != 0x60)
            return -1;
        int num = (int)((code >> 16) & 0xFF), vn = (int)((cmd >> 2) & 3), vl = (int)(cmd & 3);
        num = num ? num : 256;
        int bytes = num * (vn + 1) * (32 >> vl) / 8;
        if ((cmd & 0x6F) == 0x6E && (code & 0x83FF) == 0x80B5) {
            const signed char* r = (const signed char*)block + 8 + 4 * (i + 1);
            int count = r[0];
            if (count < 0 || count > num - 1 || 8 + 4 * (i + 1) + 4 * (count + 1) > 16 + 16 * (words - 2) / 4)
                return -1;
            *records = r + 4;
            return count;
        }
        i += 1 + (bytes + 3) / 4;
    }
    return 0;                                   // no records: the target leaves this key's batch alone
}

} // namespace

const float* GfxCharMorph(const sGfxCharMesh* mesh, const tMdfModelHeader* header)
{
    static int sOn = -1, sBad;
    if (sOn < 0) {
        const char* e = GfxGetEnv("SSX3_CHAR_MORPH");
        sOn = !e || *e != '0';
    }
    if (!sOn || !mesh || mesh->mNumMorphKeys <= 0 || !header)
        return 0;
    int numTargets = Rd16(header, kHdrNumTargets);
    const float* w = (const float*)RdPtr(header, kHdrWeights);
    int on = 0;
    for (int j = 0; w && j < numTargets && !on; j++)
        on = w[j] > 0.01f;
    float* out = on ? (float*)GfxFrameAlloc(mesh->mNumVertices * 3 * (int)sizeof(float)) : 0;
    if (!out)
        return 0;
    for (int i = 0; i < mesh->mNumVertices; i++)
        memcpy(out + 3 * i, &mesh->mVertices[i].mX, 3 * sizeof(float));
    for (int k = 0; k < mesh->mNumMorphKeys; k++) {
        const sGfxCharMorphKey& key = mesh->mMorphKeys[k];
        const unsigned char* block = key.mDeltas;
        for (int j = 0; j < numTargets; j++, block += 16 * ((Rd32(block, 0) & 0xFFFF) + 1)) {
            float wj = j == 0 ? (w[0] < 0.0f ? 0.0f : w[0]) : w[j];
            if (j > 0 ? !(wj > 0.01f) : wj <= 0.0f)
                continue;
            const signed char* r = 0;
            int n = MorphRecords(block, &r);
            if (n < 0) {
                if (!sBad++)
                    HostLog("gfx", "morph: %.16s key %d target %d: not a delta block (tag %08x)", mesh->mName, k, j,
                            Rd32(block, 0));
                break;
            }
            float f = wj * (12800.0f / 32768.0f);
            for (int i = 0; i < n; i++, r += 4) {
                int off = (unsigned char)r[3], v = off / 3;
                if (off % 3 || v >= key.mNumVertices) {
                    if (!sBad++)
                        HostLog("gfx", "morph: %.16s key %d target %d: offset %d outside its %d vertices", mesh->mName,
                                k, j, off, key.mNumVertices);
                    continue;
                }
                float* p = out + 3 * (key.mFirstVertex + v);
                p[0] += r[0] * f, p[1] += r[1] * f, p[2] += r[2] * f;
            }
        }
    }
    return out;
}

// ---- the cache ----------------------------------------------------------------------------------------------------

cPCCharCache& cPCCharCache::Get()
{
    static cPCCharCache sCache;
    return sCache;
}

cPCCharCache::cPCCharCache() : mRetired(0), mRetiredOld()
{
    memset(mEntries, 0, sizeof mEntries);
    memset(&mStats, 0, sizeof mStats);
}

unsigned int cPCCharCache::bucketOf(const void* key)
{
    unsigned long k = (unsigned long)key;
    return (unsigned int)((k >> 4) ^ (k >> 13)) % kBuckets;
}

cPCCharCache::sEntry* cPCCharCache::find(const void* header) const
{
    for (sEntry* e = mEntries[bucketOf(header)]; e; e = e->mNext)
        if (e->mMesh.mHeader == header)
            return e;
    return 0;
}

/** Converts @p header into a new entry at the head of its bucket (0 on no memory). */
cPCCharCache::sEntry* cPCCharCache::build(const tMdfModelHeader* header, const char* data)
{
    sEntry* e = (sEntry*)calloc(1, sizeof(sEntry));
    if (!e)
        return 0;
    GfxCharMeshBuild(header, data, &e->mMesh);
    unsigned int b = bucketOf(header);
    e->mNext = mEntries[b];
    mEntries[b] = e;
    mStats.mLive++;
    mStats.mLiveVertices += e->mMesh.mNumVertices;
    if (mStats.mLive > mStats.mPeak)
        mStats.mPeak = mStats.mLive;
    return e;
}

/** Unlinks @p e (it must be linked) onto the retired list. */
void cPCCharCache::retire(sEntry* e)
{
    for (sEntry** link = &mEntries[bucketOf(e->mMesh.mHeader)]; *link; link = &(*link)->mNext) {
        if (*link == e) {
            *link = e->mNext;
            e->mNext = mRetired;
            mRetired = e;
            mStats.mLive--;
            mStats.mLiveVertices -= e->mMesh.mNumVertices;
            mStats.mRetired++;
            return;
        }
    }
}

void cPCCharCache::Resolved(const tMdfModelHeader* header, const char* data)
{
    sEntry* old = find(header);
    if (old) {
        mStats.mStale++;
        retire(old);
    }
    sEntry* e = build(header, data);
    if (!e)
        return;
    mStats.mBuilt++;
    // SSX3_CHAR_LOG=path: one line per conversion (the vertex-count check against model_convert.py char)
    static int sState = -1;
    static FILE* sLog;
    if (sState < 0) {
        const char* path = GfxGetEnv("SSX3_CHAR_LOG");
        sLog = path ? fopen(path, "w") : 0;
        sState = sLog ? 1 : 0;
    }
    if (sState) {
        const sGfxCharMesh& m = e->mMesh;
        int tris = 0, env = 0, shd = 0;
        for (int c = 0; c < m.mNumChunks; c++) {
            tris += m.mChunks[c].mNumIndices / 3, env += m.mChunks[c].mNumEnvIndices / 3;
            shd += m.mChunks[c].mNumShadowIndices / 3;
        }
        fprintf(sLog, "part %.16s size %u chunks %d verts %d tris %d envtris %d shadowtris %d batches %d env %d"
                " shadow %d morph %d bad %d badchains %d maxpal %d\n", m.mName, Rd32(header, 0x14), m.mNumChunks,
                m.mNumVertices, tris, env, shd, m.mBatches, m.mEnvBatches, m.mShadowBatches, m.mMorphBatches,
                m.mBadBatches, m.mBadChains, m.mMaxPalette);
        fflush(sLog);
    }
}

void cPCCharCache::Purged(const tMdfModelHeader* header)
{
    sEntry* e = find(header);
    if (e)
        retire(e);
    else
        mStats.mUnknown++;
}

void cPCCharCache::PurgedAll()
{
    for (int b = 0; b < kBuckets; b++)
        while (mEntries[b])
            retire(mEntries[b]);
}

const sGfxCharMesh* cPCCharCache::Mesh(const tMdfModelHeader* header, const char* data)
{
    sEntry* e = find(header);
    if (e && e->mMesh.mData == data && !memcmp(e->mMesh.mName, header, sizeof e->mMesh.mName))
        return &e->mMesh;
    if (e) {
        mStats.mStale++;
        retire(e);
    }
    mStats.mLate++;
    e = build(header, data);
    return e ? &e->mMesh : 0;
}

void cPCCharCache::EndFrame()
{
    if (int keep = GfxPaceKeepFrames()) {   // round F1: the two ticks the paced pictures show may still use them
        sEntry* e = mRetiredOld[keep - 1];  // (round R1: three with the render thread)
        for (int i = keep - 1; i > 0; i--)
            mRetiredOld[i] = mRetiredOld[i - 1];
        mRetiredOld[0] = mRetired;
        mRetired = e;
    }
    if (mRetired)
        GfxPaceCheckFree("the character cache's parts");
    while (mRetired) {
        sEntry* e = mRetired;
        mRetired = e->mNext;
        if (GfxPaceChecking()) {
            GfxPacePoison(e->mMesh.mChunks);
            GfxPacePoison(e->mMesh.mVertices);
            GfxPacePoison(e->mMesh.mIndices);
        }
        GfxCharMeshFree(&e->mMesh);
        free(e);
        mStats.mFreed++;
    }
}

// ---- the frame arena ----------------------------------------------------------------------------------------------

namespace {

/** One block of the frame arena: its storage follows, 16-aligned. */
struct sArenaBlock {
    sArenaBlock* mNext;
    int mUsed, mSize;
    int mPad[2];
};

sArenaBlock* gArenas[4];    ///< round F1: GfxPaceKeepFrames + 1 (the ticks shown, the one being built), else one
int gArenaIndex;

} // namespace

void* GfxFrameAlloc(int bytes)
{
    bytes = (bytes + 15) & ~15;
    sArenaBlock*& gArena = gArenas[gArenaIndex];
    sArenaBlock* b = gArena;
    for (; b; b = b->mNext)
        if (b->mSize - b->mUsed >= bytes)
            break;
    if (!b) {
        int size = bytes > (1 << 20) ? bytes : (1 << 20);
        b = (sArenaBlock*)malloc(sizeof(sArenaBlock) + 16 + (size_t)size);
        if (!b)
            return 0;
        b->mUsed = 0, b->mSize = size;
        b->mNext = gArena;
        gArena = b;
    }
    unsigned long start = ((unsigned long)(b + 1) + 15) & ~15ul;
    void* p = (char*)start + b->mUsed;
    b->mUsed += bytes;
    return p;
}

void GfxFrameArenaReset()
{
    if (int keep = GfxPaceKeepFrames())
        gArenaIndex = (gArenaIndex + 1) % (keep + 1);
    if (GfxPaceChecking() && gArenas[gArenaIndex]) {    // round R1: SSX3_RT_CHECK
        GfxPaceCheckFree("the frame arena");
        for (sArenaBlock* b = gArenas[gArenaIndex]; b; b = b->mNext)
            memset((void*)(((unsigned long)(b + 1) + 15) & ~15ul), kGfxPoisonByte, (size_t)b->mSize);
    }
    for (sArenaBlock* b = gArenas[gArenaIndex]; b; b = b->mNext)
        b->mUsed = 0;
}

void GfxFrameArenaDiscard()
{
    for (sArenaBlock* b = gArenas[gArenaIndex]; b; b = b->mNext)
        b->mUsed = 0;
}

void GfxBlendDump(const void* mats, const void* table, int n, const void* out)
{
    static int sState = -1, sCalls, sSkip;
    static FILE* sFile;
    if (sState < 0) {
        const char* path = GfxGetEnv("SSX3_BLEND_DUMP");
        const char* skip = GfxGetEnv("SSX3_BLEND_DUMP_SKIP");
        sSkip = skip ? atoi(skip) : 0;
        sFile = path ? fopen(path, "wb") : 0;
        sState = sFile ? 1 : 0;
    }
    if (!sState || sCalls++ < sSkip)
        return;
    if (sCalls > sSkip + 256) {
        fclose(sFile);
        sState = 0;
        return;
    }
    // the table: per entry a link count, the links (a 32-bit pointer), a pad word; a link: short weight, byte index
    const unsigned char* t = (const unsigned char*)table;
    int numBones = 0;
    for (int i = 0; i < n; i++) {
        int count = (int)Rd32(t, 12 * i);
        const unsigned char* links = (const unsigned char*)(unsigned long)Rd32(t, 12 * i + 4);
        for (int k = 0; k < count; k++)
            if (links[4 * k + 2] + 1 > numBones)
                numBones = links[4 * k + 2] + 1;
    }
    int head[2] = {n, numBones};
    fwrite(head, sizeof head, 1, sFile);
    fwrite(mats, 64, (size_t)numBones, sFile);
    for (int i = 0; i < n; i++) {
        int count = (int)Rd32(t, 12 * i);
        const unsigned char* links = (const unsigned char*)(unsigned long)Rd32(t, 12 * i + 4);
        fwrite(&count, 4, 1, sFile);
        fwrite(links, 4, (size_t)count, sFile);
    }
    fwrite(out, 64, (size_t)n, sFile);
    fflush(sFile);
}

double GfxNowMs()
{
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

int GfxCharsEnabled()
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* e = GfxGetEnv("SSX3_GFX_CHARS");
        sOn = !e || *e != '0';
    }
    return sOn;
}
