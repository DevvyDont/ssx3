// Host platform layer: plat/gfx, the draw list's storage and the PS2 draw order (see gfxdraw.h).

#include <stdlib.h>
#include <string.h>

#include "gfxdraw.h"

const char* GfxGetEnv(const char* name)
{
    const char* v = getenv(name);
    return v && *v ? v : 0;
}

void GfxDrawListReset(sGfxDrawList* list)
{
    list->mNumVertices = 0;
    list->mNumDraws = 0;
}

void GfxDrawListFree(sGfxDrawList* list)
{
    free(list->mVertices);
    free(list->mDraws);
    list->mVertices = 0;
    list->mDraws = 0;
    list->mMaxVertices = list->mMaxDraws = 0;
    GfxDrawListReset(list);
}

sGfxVertex* GfxDrawListAdd(sGfxDrawList* list, const sGfxRenderState& state, int numVertices,
                           const unsigned int* sortState, int sortView)
{
    if (list->mNumVertices + numVertices > list->mMaxVertices) {
        int n = list->mMaxVertices ? list->mMaxVertices : 4096;
        while (n < list->mNumVertices + numVertices)
            n *= 2;
        sGfxVertex* v = (sGfxVertex*)realloc(list->mVertices, sizeof(sGfxVertex) * n);
        if (!v)
            return 0;
        list->mVertices = v;
        list->mMaxVertices = n;
    }
    if (list->mNumDraws + 1 > list->mMaxDraws) {
        int n = list->mMaxDraws ? list->mMaxDraws * 2 : 512;
        sGfxDraw* d = (sGfxDraw*)realloc(list->mDraws, sizeof(sGfxDraw) * n);
        if (!d)
            return 0;
        list->mDraws = d;
        list->mMaxDraws = n;
    }
    sGfxDraw* d = &list->mDraws[list->mNumDraws++];
    d->mState = state;
    d->mFirstVertex = list->mNumVertices;
    d->mNumVertices = numVertices;
    memcpy(d->mSortState, sortState, sizeof d->mSortState);
    d->mSortView = sortView;
    sGfxVertex* v = list->mVertices + list->mNumVertices;
    list->mNumVertices += numVertices;
    return v;
}

unsigned int GfxPs2SortKey(const unsigned int* s)
{
    // the draw layer (word 2 bits 5-9): layer 0 first
    unsigned int layerRank = 31 - ((s[2] & 0x3E0) >> 5);
    // the alpha-sort mode (word 1 bits 0-1): 0 first, then 1, then 2 by its sort key (word 2 bits 10-28, high first;
    // not masked to 10 bits, as in retail: a key above 0x3FF spills into the layer bits), then 3
    unsigned int alphaRank;
    switch (s[1] & 3) {
    case 0:
        alphaRank = 0x3FF;
        break;
    case 1:
        alphaRank = 0x3FE;
        break;
    case 2:
        alphaRank = (s[2] & 0x1FFFFC00) >> 10;
        break;
    default:
        alphaRank = 0;
        break;
    }
    // the VU1 program type (word 0 bits 6-9): snow 5, patches 2 / 1, models and strips 3, characters 6 / 7,
    // particles 4 / 8, then GS-direct 0 (sprites, text)
    unsigned int programRank;
    switch ((s[0] & 0x3C0) >> 6) {
    case 5:
        programRank = 6;
        break;
    case 2:
        programRank = 5;
        break;
    case 1:
        programRank = 4;
        break;
    case 3:
        programRank = 3;
        break;
    case 6:
    case 7:
        programRank = 2;
        break;
    case 4:
    case 8:
        programRank = 1;
        break;
    default:
        programRank = 0;
        break;
    }
    // the textures (sTextureState: context 1 in the low half, context 2 in the high half of word 4): higher id first
    int tex0 = (short)(s[4] & 0xFFFF);
    int tex1 = (int)s[4] >> 16;
    unsigned int texBits = 0;
    if (tex0 >= 0)
        texBits = (unsigned int)tex0;
    if (tex1 >= 0)
        texBits |= (unsigned int)(tex1 & 0xF) << 6;
    texBits &= 0x3FF;
    return (layerRank << 26) | (alphaRank << 16) | (programRank << 13) | (texBits << 3);
}

void GfxDrawListSortLikePs2(sGfxDrawList* list)
{
    int n = list->mNumDraws;
    if (n < 2)
        return;
    // buckets in creation order: the first draw of each, its key; bucket[i] for every draw
    int* bucketOf = (int*)malloc(sizeof(int) * n);
    int* firstDraw = (int*)malloc(sizeof(int) * n);
    unsigned int* key = (unsigned int*)malloc(sizeof(unsigned int) * n);
    int* order = (int*)malloc(sizeof(int) * n);
    sGfxDraw* sorted = (sGfxDraw*)malloc(sizeof(sGfxDraw) * n);
    if (!bucketOf || !firstDraw || !key || !order || !sorted) {
        free(bucketOf), free(firstDraw), free(key), free(order), free(sorted);
        return;
    }
    int buckets = 0;
    for (int i = 0; i < n; i++) {
        const sGfxDraw& d = list->mDraws[i];
        int b = 0;
        for (; b < buckets; b++) {
            const sGfxDraw& f = list->mDraws[firstDraw[b]];
            if (f.mSortView == d.mSortView && !memcmp(f.mSortState, d.mSortState, sizeof d.mSortState))
                break;
        }
        if (b == buckets) {
            firstDraw[buckets] = i;
            key[buckets] = GfxPs2SortKey(d.mSortState);
            order[buckets] = buckets;
            buckets++;
        }
        bucketOf[i] = b;
    }
    // stable: decreasing key, ties in creation order (the retail radix sort on the complemented key)
    for (int i = 1; i < buckets; i++) {
        int b = order[i], j = i;
        while (j > 0 && key[order[j - 1]] < key[b]) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = b;
    }
    int m = 0;
    for (int k = 0; k < buckets; k++)
        for (int i = firstDraw[order[k]]; i < n; i++)
            if (bucketOf[i] == order[k])
                sorted[m++] = list->mDraws[i];
    memcpy(list->mDraws, sorted, sizeof(sGfxDraw) * n);
    free(bucketOf), free(firstDraw), free(key), free(order), free(sorted);
}

// ---- cGfxTeeBackend ---------------------------------------------------------------------------------------------

cGfxTeeBackend::~cGfxTeeBackend()
{
    delete mFirst;
    delete mSecond;
}

void cGfxTeeBackend::CreateTexture(int id, int width, int height, const unsigned char* rgba)
{
    mFirst->CreateTexture(id, width, height, rgba);
    mSecond->CreateTexture(id, width, height, rgba);
}

void cGfxTeeBackend::DestroyTexture(int id)
{
    mFirst->DestroyTexture(id);
    mSecond->DestroyTexture(id);
}

void cGfxTeeBackend::BeginFrame(const sGfxDrawList& list)
{
    mFirst->BeginFrame(list);
    mSecond->BeginFrame(list);
}

void cGfxTeeBackend::Draw(const sGfxDrawList& list)
{
    mFirst->Draw(list);
    mSecond->Draw(list);
}

void cGfxTeeBackend::EndFrame(const sGfxDrawList& list)
{
    mFirst->EndFrame(list);
    mSecond->EndFrame(list);
}
