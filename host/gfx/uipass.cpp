// Host graphics: gfx/uipass, the pc/ui layer's draw pass (round UX2; see uipass.h). Never compiled by the PS2 build.
#include "uipass.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "gfxdraw.h"
#include "../plat/eekernel.h"
#include "../plat/hostlog.h"

namespace {

unsigned long long gCostNs, gCostMax;   ///< GfxUiPassCost's sums
unsigned int gCostCount;

/** Adds one present's pass cost (since @p t0). */
void Cost(unsigned long long t0)
{
    unsigned long long ns = HostMonotonicNs() - t0;
    gCostNs += ns;
    gCostMax = ns > gCostMax ? ns : gCostMax;
    gCostCount++;
}

sGfxUiQuad* gList;                      // the list shown (the lists are allocated at the first submit: nothing
                                        // in .bss, so the host's layout without pc/ui stays as it was)
int gCount;
/**
 * Round LS: a submitted list and the game frame (sGfxDrawList::mFrame) it was built in. The render thread takes a
 * tick before it draws the tick's first picture, and main goes on at once: when a picture is slow (a new world's
 * first pictures, a frame dump) main builds the next frame's list before that picture takes one. Taking "the last
 * submitted" showed the next frame's list a tick early and then none (a black picture where pc/ui is all of it: the
 * online loading screen's hand-over at fps above 60); each picture now takes its own frame's list.
 */
struct sPending {
    sGfxUiQuad* mQuads;                 // kGfxUiMaxQuads
    int mCount;
    sGfxUiText mText;                   // round H8: the text (the game's draws of it)
    int mFrame;                         // the frame built when it came (gBuilding)
};
const int kPending = 3;                 // main is at most two frames ahead of a picture (the pacer's fence)
sPending gPending[kPending];            // oldest first
int gNumPending;
int gBuilding;                          // the frame main builds: the last one DrawFrame ended, + 1 (main only)
int gHeldCount;                         // pictures that kept a later frame's list for its own picture (the log)
pthread_mutex_t gNextLock = PTHREAD_MUTEX_INITIALIZER;  // round H5B: gPending (main submits; the picture's drawer
                                                        // takes them: the render thread with render_thread = 1)
sGfxUiText gText;                       // the text shown (its runs: the kGfxUiText quads of gList)
int gShown;
const unsigned char* gAtlas;
int gAtlasVersion;
int gPicture[4], gBackW, gBackH, gHavePicture;
int gFrameSeen = -1;                    // the tick whose picture took the list (a tee back end presents twice)

inline float Clamp01(float v)
{
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

inline float Channel(unsigned int c, int k)
{
    return (float)((c >> (8 * k)) & 0xFF) / 255.0f;
}

/** The atlas at (@p u, @p v) (0..1), bilinear, clamped to the page: RGBA in @p out (0..1). */
void Sample(float u, float v, float out[4])
{
    const int n = kGfxUiAtlasSize, m = kGfxUiAtlasHeight;
    if (!gAtlas) {
        out[0] = out[1] = out[2] = out[3] = 0.0f;
        return;
    }
    float x = u * n - 0.5f, y = v * m - 0.5f;
    int x0 = (int)floorf(x), y0 = (int)floorf(y);
    float fx = x - x0, fy = y - y0;
    int xs[2] = {x0 < 0 ? 0 : x0 >= n ? n - 1 : x0, x0 + 1 < 0 ? 0 : x0 + 1 >= n ? n - 1 : x0 + 1};
    int ys[2] = {y0 < 0 ? 0 : y0 >= m ? m - 1 : y0, y0 + 1 < 0 ? 0 : y0 + 1 >= m ? m - 1 : y0 + 1};
    for (int k = 0; k < 4; k++) {
        float a = gAtlas[((size_t)ys[0] * n + xs[0]) * 4 + k], b = gAtlas[((size_t)ys[0] * n + xs[1]) * 4 + k];
        float c = gAtlas[((size_t)ys[1] * n + xs[0]) * 4 + k], d = gAtlas[((size_t)ys[1] * n + xs[1]) * 4 + k];
        out[k] = ((a + (b - a) * fx) * (1.0f - fy) + (c + (d - c) * fx) * fy) / 255.0f;
    }
}

/** Grows @p *p (@p *max items of @p size bytes) to at least @p need. @return 0 when there is no memory */
int Grow(void** p, int* max, int need, size_t size)
{
    if (need <= *max)
        return 1;
    int n = *max ? *max : 256;
    while (n < need)
        n *= 2;
    void* q = realloc(*p, size * (size_t)n);
    if (!q)
        return 0;
    *p = q;
    *max = n;
    return 1;
}

/** Copies text @p from into @p to (its arrays grown). @return 0 when there was no memory (@p to emptied) */
int CopyText(sGfxUiText* to, const sGfxUiText* from)
{
    to->mNumDraws = to->mNumVertices = 0;
    if (!from || from->mNumDraws <= 0)
        return 1;
    if (!Grow((void**)&to->mDraws, &to->mMaxDraws, from->mNumDraws, sizeof(sGfxDraw))
        || !Grow((void**)&to->mVertices, &to->mMaxVertices, from->mNumVertices, sizeof(sGfxVertex)))
        return 0;
    memcpy(to->mDraws, from->mDraws, sizeof(sGfxDraw) * (size_t)from->mNumDraws);
    memcpy(to->mVertices, from->mVertices, sizeof(sGfxVertex) * (size_t)from->mNumVertices);
    to->mNumDraws = from->mNumDraws, to->mNumVertices = from->mNumVertices;
    return 1;
}

} // namespace

float GfxUiCanvasWidth()
{
    float a = GfxDisplayAspect();
    return (float)kGfxUiCanvasHeight * (a < 4.0f / 3.0f ? 4.0f / 3.0f : a);
}

void GfxUiFrameBuilt(int frame)
{
    gBuilding = frame + 1;
}

void GfxUiSubmit(const sGfxUiQuad* quads, int count, const sGfxUiText* text)
{
    pthread_mutex_lock(&gNextLock);
    if (!gList) {
        bool ok = (gList = static_cast<sGfxUiQuad*>(malloc(sizeof(sGfxUiQuad) * kGfxUiMaxQuads))) != 0;
        for (int i = 0; i < kPending && ok; i++)
            ok = (gPending[i].mQuads = static_cast<sGfxUiQuad*>(malloc(sizeof(sGfxUiQuad) * kGfxUiMaxQuads))) != 0;
        if (!ok) {
            free(gList), gList = 0;
            for (int i = 0; i < kPending; i++)
                free(gPending[i].mQuads), gPending[i].mQuads = 0;
            pthread_mutex_unlock(&gNextLock);
            return;
        }
    }
    // a second list of the frame (or a re-simulated earlier frame's: online rollback) replaces the later ones
    while (gNumPending > 0 && gPending[gNumPending - 1].mFrame >= gBuilding)
        gNumPending--;
    if (gNumPending == kPending) {          // (not expected: the oldest goes)
        sPending first = gPending[0];
        memmove(&gPending[0], &gPending[1], sizeof(sPending) * (kPending - 1));
        gPending[kPending - 1] = first;
        gNumPending--;
    }
    sPending& p = gPending[gNumPending++];
    p.mFrame = gBuilding;
    p.mCount = count < 0 ? 0 : count > kGfxUiMaxQuads ? kGfxUiMaxQuads : count;
    if (p.mCount)
        memcpy(p.mQuads, quads, sizeof(sGfxUiQuad) * p.mCount);
    if (!CopyText(&p.mText, text))          // no memory for the text: its runs are skipped (no draws)
        p.mText.mNumDraws = 0;
    pthread_mutex_unlock(&gNextLock);
}

void GfxUiSetAtlas(const unsigned char* rgba, int version)
{
    gAtlas = rgba;
    gAtlasVersion = version;
}

int GfxUiPictureRect(int rect[4], int* backWidth, int* backHeight)
{
    for (int i = 0; i < 4; i++)
        rect[i] = gPicture[i];
    *backWidth = gBackW;
    *backHeight = gBackH;
    return gHavePicture;
}

void GfxUiFrame(const sGfxDrawList& list)
{
    // round H5B: the tick's first picture takes the list, whatever its number. With fps above the game's rate (the
    // pacer) every picture is one between the ticks (mSubFrame 1, 2, ...) and none is the tick's own (0): taking the
    // list only at 0 left pc/ui undrawn there (the hub opened on the bare backdrop)
    if (list.mFrame == gFrameSeen)
        return;                         // a later picture of the tick, or the tick's second back end: the same list
    gFrameSeen = list.mFrame;
    pthread_mutex_lock(&gNextLock);
    // round LS: the newest list built in this frame or before it (the older ones go); a later frame's stays for its
    // own picture. None: the frame drew no pc/ui
    int pick = -1;
    for (int i = 0; i < gNumPending; i++)
        if (gPending[i].mFrame <= list.mFrame)
            pick = i;
    gShown = pick >= 0 && gPending[pick].mCount > 0;
    if (gShown) {
        sGfxUiQuad* shown = gList;          // (swapped, not copied)
        gList = gPending[pick].mQuads, gPending[pick].mQuads = shown;
        gCount = gPending[pick].mCount;
        if (!CopyText(&gText, &gPending[pick].mText))
            gText.mNumDraws = 0;
    } else {
        gCount = 0;
        gText.mNumDraws = gText.mNumVertices = 0;
    }
    int held = gNumPending - (pick + 1);
    for (int n = pick + 1; n > 0; n--) {    // the taken list and the older ones to the end, free
        sPending first = gPending[0];
        memmove(&gPending[0], &gPending[1], sizeof(sPending) * (kPending - 1));
        gPending[kPending - 1] = first;
        gNumPending--;
    }
    int heldNow = held > 0 ? ++gHeldCount : 0;
    int nextFrame = held > 0 ? gPending[0].mFrame : 0;
    pthread_mutex_unlock(&gNextLock);
    if (heldNow > 0 && (heldNow <= 5 || heldNow % 600 == 0))
        HostLog("ui", "pc/ui: frame %d's picture kept frame %d's list for its own (main ahead of a slow picture; "
                "%d so far)", list.mFrame, nextFrame, heldNow);
    // round H8: the game's text in the frame is shown through the display copy (sGfxDrawList::mPresent: min(255,
    // C * k >> 7)); pc/ui draws over the shown picture, so its text takes the multiplier here. The font's texels are
    // grey 0x80 (cFont::downloadTexture), so MODULATE gives the vertex colour itself and this is the frame's result
    for (int i = 0; i < gText.mNumVertices; i++) {
        sGfxVertex& v = gText.mVertices[i];
        unsigned char* c[3] = {&v.mR, &v.mG, &v.mB};
        for (int k = 0; k < 3; k++) {
            unsigned int x = ((unsigned int)*c[k] * list.mPresent[k]) >> 7;
            *c[k] = (unsigned char)(x > 255 ? 255 : x);
        }
    }
}

unsigned int GfxUiPassCost(unsigned long long* totalNs, unsigned long long* maxNs)
{
    unsigned int n = gCostCount;
    *totalNs = gCostNs, *maxNs = gCostMax;
    gCostNs = gCostMax = 0, gCostCount = 0;
    return n;
}

int GfxUiShown()
{
    return gShown && gCount > 0;
}

void GfxUiShade(const sGfxUiQuad& q, float x, float y, float pixel, float out[4])
{
    float cx = 0.5f * (q.x0 + q.x1), cy = 0.5f * (q.y0 + q.y1);
    float hx = 0.5f * (q.x1 - q.x0), hy = 0.5f * (q.y1 - q.y0);
    float lx = x - cx + q.skew * (y - cy), ly = y - cy;     // the slant undone
    int kind = q.shape & kGfxUiKindMask;
    float d, w = pixel + q.soft, edge = 0.0f;
    float tex[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    if (kind == kGfxUiImage) {
        float s = hx > 0.0f ? Clamp01((lx + hx) / (2.0f * hx)) : 0.0f;
        float t = hy > 0.0f ? Clamp01((ly + hy) / (2.0f * hy)) : 0.0f;
        Sample(q.u0 + (q.u1 - q.u0) * s, q.v0 + (q.v1 - q.v0) * t, tex);
        if (q.shape & kGfxUiGrey)
            tex[0] = tex[1] = tex[2] = 0.299f * tex[0] + 0.587f * tex[1] + 0.114f * tex[2];
    }
    float ax = fabsf(lx), ay = fabsf(ly);
    if (kind == kGfxUiCircle) {
        d = sqrtf(lx * lx + ly * ly) - (hx < hy ? hx : hy);
    } else if (kind == kGfxUiHexagon) {
        const float kx = -0.866025404f, ky = 0.5f, kz = 0.577350269f;
        float r = hy < hx * 0.866025404f ? hy : hx * 0.866025404f;
        float px = ay, py = ax;                         // points left and right
        float k = 2.0f * fminf(kx * px + ky * py, 0.0f);
        px -= k * kx, py -= k * ky;
        float cxl = px < -kz * r ? -kz * r : px > kz * r ? kz * r : px;
        px -= cxl, py -= r;
        d = sqrtf(px * px + py * py) * (py < 0.0f ? -1.0f : 1.0f);
    } else if (q.radius >= 0.0f) {
        float r = q.radius < hx ? q.radius : hx;
        r = r < hy ? r : hy;
        float qx = ax - hx + r, qy = ay - hy + r;
        float mx = qx > 0.0f ? qx : 0.0f, my = qy > 0.0f ? qy : 0.0f;
        d = sqrtf(mx * mx + my * my) + fminf(fmaxf(qx, qy), 0.0f) - r;
    } else {
        float c = -q.radius;
        d = fmaxf(fmaxf(ax - hx, ay - hy), (fabsf(lx - ly) - (hx + hy - c)) * 0.707106781f);
    }
    edge = q.stroke > 0.0f ? Clamp01(0.5f + (d + q.stroke) / pixel) : 0.0f;
    float cover = Clamp01(0.5f - d / w);
    float t = (q.shape & kGfxUiVertical) ? (hy > 0.0f ? Clamp01((ly + hy) / (2.0f * hy)) : 0.0f)
                                         : (hx > 0.0f ? Clamp01((lx + hx) / (2.0f * hx)) : 0.0f);
    float c[4];
    for (int k = 0; k < 4; k++) {
        float f = Channel(q.fill, k) + (Channel(q.fill2, k) - Channel(q.fill, k)) * t;
        c[k] = (f + (Channel(q.line, k) - f) * edge) * tex[k];
    }
    float a = c[3] * cover;
    out[0] = c[0] * a, out[1] = c[1] * a, out[2] = c[2] * a, out[3] = a;
}

void GfxUiDrawRgba(unsigned char* rgba, int width, int height, int pitch, tGfxUiTextDraw text, void* backend)
{
    if (!GfxUiShown() || !rgba)
        return;
    float cw = GfxUiCanvasWidth(), sx = width / cw, sy = height / (float)kGfxUiCanvasHeight;
    float pixel = 1.0f / (sx < sy ? sx : sy);
    for (int i = 0; i < gCount; i++) {
        const sGfxUiQuad& q = gList[i];
        if ((q.shape & kGfxUiKindMask) == kGfxUiText) {     // round H8: a run of the game's text, its own drawing
            if (text && q.fill + q.fill2 <= (unsigned int)gText.mNumDraws)
                text(backend, gText.mDraws + q.fill, (int)q.fill2, gText.mVertices, gText.mNumVertices, 0);
            continue;
        }
        float m = q.soft + 2.0f * pixel;
        float slant = fabsf(q.skew) * 0.5f * (q.y1 - q.y0);
        int px0 = (int)floorf((q.x0 - m - slant) * sx), px1 = (int)ceilf((q.x1 + m + slant) * sx);
        int py0 = (int)floorf((q.y0 - m) * sy), py1 = (int)ceilf((q.y1 + m) * sy);
        px0 = px0 < 0 ? 0 : px0, py0 = py0 < 0 ? 0 : py0;
        px1 = px1 > width ? width : px1, py1 = py1 > height ? height : py1;
        for (int y = py0; y < py1; y++) {
            unsigned char* row = rgba + (size_t)y * pitch;
            for (int x = px0; x < px1; x++) {
                float c[4];
                GfxUiShade(q, (x + 0.5f) / sx, (y + 0.5f) / sy, pixel, c);
                if (c[3] <= 0.0f)
                    continue;
                unsigned char* p = row + (size_t)x * 4;
                for (int k = 0; k < 3; k++) {
                    float v = c[k] * 255.0f + p[k] * (1.0f - c[3]);
                    p[k] = (unsigned char)(v > 255.0f ? 255.0f : v + 0.5f);
                }
            }
        }
    }
}

#ifdef _WIN32
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

namespace {

/**
 * The pass's shaders. The vertex shader reads quad id / 6 from the buffer (four uint4s a quad: box, uv, colours and
 * shape, parameters), places the corner on the picture and hands the quad to the pixel shader, which is GfxUiShade.
 */
const char kShader[] =
    "Buffer<uint4> gQuads : register(t0);\n"
    "Texture2D<float4> gAtlas : register(t1);\n"
    "SamplerState gLinear : register(s0);\n"
    "cbuffer cMap : register(b0) { float4 gXf; float4 gInv; };\n"   // scale x, y, offset x, y; 1/w, 1/h, pixel, base
    "struct V { float4 pos : SV_Position; float2 c : CANVAS; nointerpolation float4 box : BOX;\n"
    "  nointerpolation float4 uv : UV; nointerpolation uint4 col : COL; nointerpolation float4 prm : PRM; };\n"
    "V vs(uint id : SV_VertexID)\n"
    "{\n"
    "    uint q = id / 6 + (uint)gInv.w, k = id % 6;\n"
    "    V o;\n"
    "    o.box = asfloat(gQuads.Load(q * 4));\n"
    "    o.uv = asfloat(gQuads.Load(q * 4 + 1));\n"
    "    o.col = gQuads.Load(q * 4 + 2);\n"
    "    o.prm = asfloat(gQuads.Load(q * 4 + 3));\n"
    "    float m = o.prm.z + 2.0 * gInv.z;\n"
    "    float cx = (k == 1 || k == 2 || k == 4) ? o.box.z + m : o.box.x - m;\n"
    "    float cy = (k == 2 || k == 4 || k == 5) ? o.box.w + m : o.box.y - m;\n"
    "    float mid = 0.5 * (o.box.y + o.box.w);\n"
    "    cx -= o.prm.w * (cy - mid);\n"
    "    o.c = float2(cx, cy);\n"
    "    float2 p = float2(cx, cy) * gXf.xy + gXf.zw;\n"
    "    o.pos = float4(p.x * gInv.x * 2.0 - 1.0, 1.0 - p.y * gInv.y * 2.0, 0.0, 1.0);\n"
    "    return o;\n"
    "}\n"
    "float4 unpack(uint c) { return float4(c & 255, (c >> 8) & 255, (c >> 16) & 255, c >> 24) / 255.0; }\n"
    "float4 ps(V i) : SV_Target\n"
    "{\n"
    "    float pixel = gInv.z;\n"
    "    float2 h = 0.5 * (i.box.zw - i.box.xy), ctr = 0.5 * (i.box.xy + i.box.zw);\n"
    "    float2 l = i.c - ctr;\n"
    "    l.x += i.prm.w * l.y;\n"
    "    uint kind = i.col.w & 255;\n"
    "    float w = pixel + i.prm.z, d, edge = 0.0;\n"
    "    float4 tex = 1.0;\n"
    "    if (kind == 4) {\n"
    "        float2 st = saturate((l + h) / (2.0 * max(h, 1e-5)));\n"
    "        tex = gAtlas.SampleLevel(gLinear, lerp(i.uv.xy, i.uv.zw, st), 0);\n"
    "        if (i.col.w & 512)\n"
    "            tex.rgb = dot(tex.rgb, float3(0.299, 0.587, 0.114));\n"
    "    }\n"
    "    {\n"
    "        float2 a = abs(l);\n"
    "        if (kind == 1) {\n"
    "            d = length(l) - min(h.x, h.y);\n"
    "        } else if (kind == 2) {\n"
    "            const float3 k = float3(-0.866025404, 0.5, 0.577350269);\n"
    "            float r = min(h.y, h.x * 0.866025404);\n"
    "            float2 p = a.yx;\n"
    "            p -= 2.0 * min(dot(k.xy, p), 0.0) * k.xy;\n"
    "            p -= float2(clamp(p.x, -k.z * r, k.z * r), r);\n"
    "            d = length(p) * (p.y < 0.0 ? -1.0 : 1.0);\n"
    "        } else if (i.prm.x >= 0.0) {\n"
    "            float r = min(i.prm.x, min(h.x, h.y));\n"
    "            float2 q = a - h + r;\n"
    "            d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;\n"
    "        } else {\n"
    "            d = max(max(a.x - h.x, a.y - h.y), (abs(l.x - l.y) - (h.x + h.y + i.prm.x)) * 0.707106781);\n"
    "        }\n"
    "        edge = i.prm.y > 0.0 ? saturate(0.5 + (d + i.prm.y) / pixel) : 0.0;\n"
    "    }\n"
    "    float cover = saturate(0.5 - d / w);\n"
    "    float t = (i.col.w & 256) ? saturate((l.y + h.y) / (2.0 * max(h.y, 1e-5)))\n"
    "                              : saturate((l.x + h.x) / (2.0 * max(h.x, 1e-5)));\n"
    "    float4 f = lerp(unpack(i.col.x), unpack(i.col.y), t);\n"
    "    float4 c = lerp(f, unpack(i.col.z), edge) * tex;\n"
    "    float al = c.a * cover;\n"
    "    return float4(c.rgb * al, al);\n"
    "}\n";

template <class T> void Release(T*& p)
{
    if (p)
        p->Release();
    p = 0;
}

/** The pipeline state the pass changes, saved and put back. */
struct sSaved {
    ID3D11RenderTargetView* rtv;
    ID3D11DepthStencilView* dsv;
    ID3D11BlendState* blend;
    FLOAT factor[4];
    UINT mask;
    ID3D11DepthStencilState* depth;
    UINT ref;
    ID3D11RasterizerState* raster;
    UINT numViewports;
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    ID3D11InputLayout* layout;
    D3D11_PRIMITIVE_TOPOLOGY topology;
    ID3D11VertexShader* vs;
    ID3D11PixelShader* ps;
    ID3D11ShaderResourceView* vsSrv;
    ID3D11ShaderResourceView* psSrv[2];
    ID3D11SamplerState* sampler;
    ID3D11Buffer* vsCb;
    ID3D11Buffer* psCb;
    void save(ID3D11DeviceContext* c)
    {
        c->OMGetRenderTargets(1, &rtv, &dsv);
        c->OMGetBlendState(&blend, factor, &mask);
        c->OMGetDepthStencilState(&depth, &ref);
        c->RSGetState(&raster);
        numViewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        c->RSGetViewports(&numViewports, viewports);
        c->IAGetInputLayout(&layout);
        c->IAGetPrimitiveTopology(&topology);
        c->VSGetShader(&vs, 0, 0);
        c->PSGetShader(&ps, 0, 0);
        c->VSGetShaderResources(0, 1, &vsSrv);
        c->PSGetShaderResources(0, 2, psSrv);
        c->PSGetSamplers(0, 1, &sampler);
        c->VSGetConstantBuffers(0, 1, &vsCb);
        c->PSGetConstantBuffers(0, 1, &psCb);
    }
    void restore(ID3D11DeviceContext* c)
    {
        c->OMSetRenderTargets(1, &rtv, dsv);
        c->OMSetBlendState(blend, factor, mask);
        c->OMSetDepthStencilState(depth, ref);
        c->RSSetState(raster);
        c->RSSetViewports(numViewports, viewports);
        c->IASetInputLayout(layout);
        c->IASetPrimitiveTopology(topology);
        c->VSSetShader(vs, 0, 0);
        c->PSSetShader(ps, 0, 0);
        c->VSSetShaderResources(0, 1, &vsSrv);
        c->PSSetShaderResources(0, 2, psSrv);
        c->PSSetSamplers(0, 1, &sampler);
        c->VSSetConstantBuffers(0, 1, &vsCb);
        c->PSSetConstantBuffers(0, 1, &psCb);
        Release(rtv), Release(dsv), Release(blend), Release(depth), Release(raster), Release(layout);
        Release(vs), Release(ps), Release(vsSrv), Release(psSrv[0]), Release(psSrv[1]), Release(sampler);
        Release(vsCb), Release(psCb);
    }
};

/** The pass's D3D11 objects (made on first use; never again after a failure). */
struct sPass {
    ID3D11Device* device;
    int failed;
    ID3D11VertexShader* vs;
    ID3D11PixelShader* ps;
    ID3D11BlendState* blend;
    ID3D11RasterizerState* raster;
    ID3D11SamplerState* sampler;
    ID3D11Buffer* quads;
    ID3D11ShaderResourceView* quadView;
    ID3D11Buffer* map;
    ID3D11Texture2D* atlas;
    ID3D11ShaderResourceView* atlasView;
    int atlasVersion;
} gPass;

ID3DBlob* gCompiled[2];                 // GfxUiPrecompile's vertex and pixel shaders (0: not compiled)

/** Compiles the pass's two shaders into gCompiled (d3dcompiler at run time). @return 1 when both compiled */
int Compile()
{
    if (gCompiled[0] && gCompiled[1])
        return 1;
    typedef HRESULT(WINAPI * tCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR,
                                       UINT, UINT, ID3DBlob**, ID3DBlob**);
    HMODULE dll = LoadLibraryA("d3dcompiler_47.dll");
    tCompile compile = dll ? (tCompile)(void*)GetProcAddress(dll, "D3DCompile") : 0;
    ID3DBlob *vs = 0, *ps = 0, *errors = 0;
    int ok = compile && SUCCEEDED(compile(kShader, sizeof kShader - 1, "ui", 0, 0, "vs", "vs_4_0", 0, 0, &vs, &errors))
             && SUCCEEDED(compile(kShader, sizeof kShader - 1, "ui", 0, 0, "ps", "ps_4_0", 0, 0, &ps, &errors));
    if (errors)
        HostLog("gfx", "D3D11: ui pass shader: %.400s", (const char*)errors->GetBufferPointer());
    Release(errors);
    if (!ok) {
        Release(vs), Release(ps);
        return 0;
    }
    gCompiled[0] = vs, gCompiled[1] = ps;
    return 1;
}

int Create(ID3D11Device* device)
{
    unsigned long long t0 = HostMonotonicNs();
    int compiled = gCompiled[0] && gCompiled[1];
    int ok = Compile()
             && SUCCEEDED(device->CreateVertexShader(gCompiled[0]->GetBufferPointer(), gCompiled[0]->GetBufferSize(), 0,
                                                     &gPass.vs))
             && SUCCEEDED(device->CreatePixelShader(gCompiled[1]->GetBufferPointer(), gCompiled[1]->GetBufferSize(), 0,
                                                    &gPass.ps));
    HostLog("gfx", "D3D11: ui pass: shaders %s (%.1f ms)",
            compiled ? "compiled ahead (GfxUiPrecompile)" : "compiled now", (HostMonotonicNs() - t0) / 1e6);
    if (ok) {
        D3D11_BLEND_DESC bd;
        memset(&bd, 0, sizeof bd);
        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;              // premultiplied
        bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
        bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
        bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        D3D11_RASTERIZER_DESC rd;
        memset(&rd, 0, sizeof rd);
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        rd.DepthClipEnable = TRUE;
        D3D11_SAMPLER_DESC sd;
        memset(&sd, 0, sizeof sd);
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        D3D11_BUFFER_DESC qd;
        memset(&qd, 0, sizeof qd);
        qd.ByteWidth = sizeof(unsigned int) * 16 * kGfxUiMaxQuads;
        qd.Usage = D3D11_USAGE_DYNAMIC;
        qd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        qd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        D3D11_SHADER_RESOURCE_VIEW_DESC vd;
        memset(&vd, 0, sizeof vd);
        vd.Format = DXGI_FORMAT_R32G32B32A32_UINT;
        vd.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
        vd.Buffer.FirstElement = 0;
        vd.Buffer.NumElements = 4 * kGfxUiMaxQuads;
        D3D11_BUFFER_DESC cd;
        memset(&cd, 0, sizeof cd);
        cd.ByteWidth = 32;
        cd.Usage = D3D11_USAGE_DYNAMIC;
        cd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        D3D11_TEXTURE2D_DESC td;
        memset(&td, 0, sizeof td);
        td.Width = kGfxUiAtlasSize;
        td.Height = kGfxUiAtlasHeight;
        td.MipLevels = td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        ok = SUCCEEDED(device->CreateBlendState(&bd, &gPass.blend))
             && SUCCEEDED(device->CreateRasterizerState(&rd, &gPass.raster))
             && SUCCEEDED(device->CreateSamplerState(&sd, &gPass.sampler))
             && SUCCEEDED(device->CreateBuffer(&qd, 0, &gPass.quads))
             && SUCCEEDED(device->CreateShaderResourceView(gPass.quads, &vd, &gPass.quadView))
             && SUCCEEDED(device->CreateBuffer(&cd, 0, &gPass.map))
             && SUCCEEDED(device->CreateTexture2D(&td, 0, &gPass.atlas))
             && SUCCEEDED(device->CreateShaderResourceView(gPass.atlas, 0, &gPass.atlasView));
    }
    if (!ok)
        HostLog("gfx", "D3D11: cannot make the ui pass: pc/ui is not drawn");
    gPass.atlasVersion = -1;
    return ok;
}

} // namespace

/** Binds the pass's pipeline state for drawing on @p target (@p width x @p height). */
static void Bind(ID3D11DeviceContext* context, ID3D11RenderTargetView* target, int width, int height)
{
    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)width, (float)height, 0.0f, 1.0f};
    static const FLOAT kNoFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    ID3D11ShaderResourceView* views[2] = {0, gPass.atlasView};
    context->OMSetRenderTargets(1, &target, 0);
    context->OMSetBlendState(gPass.blend, kNoFactor, 0xFFFFFFFFu);
    context->OMSetDepthStencilState(0, 0);
    context->RSSetState(gPass.raster);
    context->RSSetViewports(1, &vp);
    context->IASetInputLayout(0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(gPass.vs, 0, 0);
    context->PSSetShader(gPass.ps, 0, 0);
    context->VSSetShaderResources(0, 1, &gPass.quadView);
    context->PSSetShaderResources(0, 2, views);
    context->PSSetSamplers(0, 1, &gPass.sampler);
    context->VSSetConstantBuffers(0, 1, &gPass.map);
    context->PSSetConstantBuffers(0, 1, &gPass.map);
}

/** GfxUiDrawD3D11's work (see it). */
static void DrawPass(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target, int width,
                     int height, const int rect[4], tGfxUiTextDraw text, void* backend)
{
    for (int i = 0; i < 4; i++)
        gPicture[i] = rect[i];
    gBackW = width, gBackH = height, gHavePicture = 1;
    if (!GfxUiShown() || gPass.failed || !device || !context || !target || width <= 0 || height <= 0 || rect[2] <= 0
        || rect[3] <= 0)
        return;
    if (gPass.device != device) {
        gPass.device = device;
        if (!Create(device)) {
            gPass.failed = 1;
            return;
        }
    }
    if (gAtlas && gAtlasVersion != gPass.atlasVersion) {
        context->UpdateSubresource(gPass.atlas, 0, 0, gAtlas, kGfxUiAtlasSize * 4, 0);
        gPass.atlasVersion = gAtlasVersion;
    }
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(context->Map(gPass.quads, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    unsigned int* out = (unsigned int*)m.pData;
    for (int i = 0; i < gCount; i++, out += 16) {
        const sGfxUiQuad& q = gList[i];
        float f[4] = {q.x0, q.y0, q.x1, q.y1}, uv[4] = {q.u0, q.v0, q.u1, q.v1};
        float prm[4] = {q.radius, q.stroke, q.soft, q.skew};
        memcpy(out, f, 16);
        memcpy(out + 4, uv, 16);
        out[8] = q.fill, out[9] = q.fill2, out[10] = q.line, out[11] = (unsigned int)q.shape;
        memcpy(out + 12, prm, 16);
    }
    context->Unmap(gPass.quads, 0);
    float cw = GfxUiCanvasWidth();
    float sx = rect[2] / cw, sy = rect[3] / (float)kGfxUiCanvasHeight;
    float map[8] = {sx, sy, (float)rect[0], (float)rect[1], 1.0f / width, 1.0f / height, 1.0f / (sx < sy ? sx : sy),
                    0.0f};
    sSaved saved;
    saved.save(context);
    Bind(context, target, width, height);
    // the shapes in one draw call between text runs; each run is the back end's own 2D drawing (round H8)
    int start = 0;
    for (int i = 0; i <= gCount; i++) {
        int run = i < gCount && (gList[i].shape & kGfxUiKindMask) == kGfxUiText;
        if (i < gCount && !run)
            continue;
        if (i > start) {                // the run's first quad in the constants (SV_VertexID starts at 0 a draw)
            map[7] = (float)start;
            if (FAILED(context->Map(gPass.map, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
                break;
            memcpy(m.pData, map, sizeof map);
            context->Unmap(gPass.map, 0);
            context->Draw((UINT)(i - start) * 6, 0);
        }
        start = i + 1;
        if (run && text && gList[i].fill + gList[i].fill2 <= (unsigned int)gText.mNumDraws) {
            text(backend, gText.mDraws + gList[i].fill, (int)gList[i].fill2, gText.mVertices, gText.mNumVertices,
                 rect);
            Bind(context, target, width, height);
        }
    }
    saved.restore(context);
}

void GfxUiPrecompile()
{
    Compile();
}

void GfxUiDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target, int width,
                    int height, const int rect[4], tGfxUiTextDraw text, void* backend)
{
    unsigned long long t0 = HostMonotonicNs();
    DrawPass(device, context, target, width, height, rect, text, backend);
    if (GfxUiShown())
        Cost(t0);
}
#else
void GfxUiPrecompile()
{
}
#endif /* _WIN32 */
