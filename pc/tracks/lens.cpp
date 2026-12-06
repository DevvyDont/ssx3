// pc/tracks/lens.cpp: SSX Tricky's per-light lens effect (LensFX) on imported tracks (round R2K; notes/tracks/TRICKY.md
// 38, COMPILER.md 34). Host build only.
//
// A compiled world may carry data/worlds/<world>.lfx (tools/tracks/ptcmember.py lens_member): the light types' world
// radius and pull, three sprites on quarters of PARTICLE.SSH's `lens` image (a ring, a glow, a star) with the world's
// alpha scales and size terms, the view depth limit, the entries kept per view, the depth sample's size, the flagged
// lights (position, normalised colour) and the image (converted at convert time from the user's disc).
// Tricky's rules (SLUS_203.26, read only; described, not transcribed; TRICKY.md 38):
//  - per view and frame the lights inside the view (the clip test) and nearer than the depth limit (view depth) are
//    gathered, keeping the nearest `per_view` (0x2006e8 / 0x1cc088: a full list drops its farthest for a nearer one);
//  - each is tested against the depth buffer: the sample's pixels around its screen point (clamped inside the view)
//    against the depth of the light moved `pull` towards the camera; visible = the share of pixels behind it, or
//    max((visible - half) / half, 0) when the sample was clamped (0x1ea520);
//  - three camera-facing sprites at the light (0x1cc190): half size radius x (base + gain x k^4), k = (sqrt 2 - the
//    screen point's distance from the view's centre, -1..1 units) / sqrt 2; the star turns with the screen x
//    (x pi/2); colour the light's, normalised; alpha (1, falling from half the depth limit to 0 at it) x visible x
//    the sprite's alpha scale; additive, no depth test or write (0x1eab90).
// The port runs this on SSX 3's own lens machinery: the light halos' draw state (cLensFxMan::beginDrawFrame, the
// sampled halo's bits of cLightHalo::Render), their depth reads (cLensFxMan::sampleZBuffer: the renderer's depth
// sample, a frame or more late; the last answer is kept meanwhile, as cLensFxMan_SampleLens does) and its sprites
// (DrawSprite / DrawRotatedSprite in the view: re-projected between ticks at an uncapped frame rate). It is drawn from
// hook track_lens_render (cGame::render, after SSX 3's light halos, per view).
// Presentation only: host memory, nothing read back by the game, no random numbers.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "main/game.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "ui/uithing.h"
#include "visualfx/lensfx.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* malloc(unsigned long size);
extern "C" void free(void* p);

namespace {

const unsigned int kHeader = 44;        ///< "PCTL", version, 8 counts / sizes, the depth limit (LFX_HEAD)
const unsigned int kType = 12, kSprite = 24, kLight = 28;
const unsigned int kMaxMember = 2u << 20;
const int kTypes = 3, kSprites = 4, kViews = 2, kMaxPerView = 32;
const float kRoot2 = 1.4142199754714966f;      ///< 0x1cc7a4: the view's half diagonal in -1..1 units
const float kInvRoot2 = 0.7071035504341125f;   ///< 0x1cc7b8
const float kHalfPi = 1.5707963705062866f;

struct Type {
    unsigned int flag;
    float radius, pull;
};

struct Sprite {
    int u, v, w, h;
    float alpha, base, gain;
    int spin;
};

struct Light {
    int type;               ///< index into sLf.type
    t4Vector pos;           ///< w = 1
    float rgb[3];           ///< normalised
};

/** One gathered light of a view: the light and its view depth (the add's list). */
struct Entry {
    int light;
    float depth;
};

struct State {
    int loaded;
    unsigned char* member;
    int nTypes, nSprites, nLights, w, h, perView, sampleW, sampleH;
    float maxDepth;
    Type type[kTypes];
    Sprite sprite[kSprites];
    Light* light;
    const unsigned char* px;
    int tex;                ///< the image as a texture (the first draw after the load), -1 before
    cHalo* halo;            ///< [view][light]: the depth reads' rectangles (the key of each light's answers)
    float* seen;            ///< [view][light]: the last visibility answer
    int drawn, frames;      ///< the log (SSX3_TRACK_LENS_LOG=1): sprites drawn, hook calls
};
State sLf;

unsigned int Le32(const unsigned char* p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24; }
int Le16(const unsigned char* p) { return p[0] | p[1] << 8; }
float LeF(const unsigned char* p)
{
    unsigned int u = Le32(p);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

int Log(void)
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_TRACK_LENS_LOG");
        on = e && *e == '1';
    }
    return on;
}

/** The view depth of @p p through view matrix @p v (row vectors: the third column). */
float ViewDepth(const t4Matrix& v, const t4Vector& p)
{
    return p.x * v.row[0].z + p.y * v.row[1].z + p.z * v.row[2].z + v.row[3].z;
}

/** Gathers the lights inside the view and nearer than the depth limit into @p out: up to sLf.perView, as the add
 *  keeps them (in the lights' order). @return their number */
int Gather(cPS2GraphicsMan* gfx, const t4Matrix& v, Entry* out)
{
    int n = 0;
    for (int i = 0; i < sLf.nLights; i++) {
        const Light& l = sLf.light[i];
        if (gfx->GetOutCode(l.pos))
            continue;
        const float z = ViewDepth(v, l.pos);
        if (!(z < sLf.maxDepth))
            continue;
        if (n < sLf.perView) {
            out[n].light = i, out[n].depth = z;
            n++;
            continue;
        }
        float far = 0.0f;                   // the add's search: the first farthest, from 0
        int at = -1;
        for (int k = 0; k < n; k++)
            if (far < out[k].depth)
                far = out[k].depth, at = k;
        if (at >= 0 && z < far)
            out[at].light = i, out[at].depth = z;
    }
    return n;
}

/** The image as a texture (on the first draw after the load; removed by Clear). */
void MakeTexture(cPS2GraphicsMan* gfx)
{
    if (sLf.tex >= 0)
        return;
    sLf.tex = gfx->AddTexture1((const char*)sLf.px, "lens", (unsigned int)sLf.w, (unsigned int)sLf.h, 0,
                               GM_TEXEL_ARGB8888, 0, 0, 0, 1, -1);
    if (Log())
        HostLog("tracks", "lens: image %d x %d is texture %d", sLf.w, sLf.h, sLf.tex);
}

/**
 * Light @p i's visibility in view @p view: its depth read (the sample around its screen point @p scr, clamped inside
 * the view as Tricky clamps it, against the depth of the light moved its type's pull towards the camera) asked of the
 * lens manager, or the last answer while none has come back.
 */
float Visibility(cPS2GraphicsMan* gfx, cLensFxMan* lm, int view, int i, const t4Vector& scr, const tRect& vp,
                 const t4Matrix& v)
{
    const Light& l = sLf.light[i];
    cHalo* h = &sLf.halo[view * sLf.nLights + i];
    const float sw = (float)sLf.sampleW, sh = (float)sLf.sampleH;
    h->mZRect.X = (float)(int)(scr.x - sw * 0.5f);
    h->mZRect.Y = (float)(int)(scr.y - sh * 0.5f);
    h->mZRect.W = sw;
    h->mZRect.H = sh;
    float x = h->mZRect.X, y = h->mZRect.Y;
    const float xMax = vp.X + vp.W - sw, yMax = vp.X + vp.H - sh;   // Tricky's y bound adds the view's x (TRICKY 38)
    x = x < 0.0f ? 0.0f : (xMax < x ? xMax : x);
    y = y < 0.0f ? 0.0f : (yMax < y ? yMax : y);
    h->mZSRect.X = x, h->mZSRect.Y = y, h->mZSRect.W = sw, h->mZSRect.H = sh;
    const float pull = sLf.type[l.type].pull;
    t4Vector moved;
    moved.x = l.pos.x - v.row[0].z * pull;
    moved.y = l.pos.y - v.row[1].z * pull;
    moved.z = l.pos.z - v.row[2].z * pull;
    moved.w = 1.0f;
    h->mZDist = gfx->GetScreenCoord(moved).z;
    float vis = 0.0f;
    float& seen = sLf.seen[view * sLf.nLights + i];
    if (lm->sampleZBuffer(h, &vis))
        seen = vis;
    return seen;
}

/** Draws gathered light @p e's sprites in view @p view, in the current (lens) draw state. */
void Draw(cPS2GraphicsMan* gfx, cLensFxMan* lm, int view, const Entry& e, const tRect& vp, const t4Matrix& v)
{
    const Light& l = sLf.light[e.light];
    const t4Vector scr = gfx->GetScreenCoord(l.pos);
    const float vis = Visibility(gfx, lm, view, e.light, scr, vp, v);
    const float half = sLf.maxDepth * 0.5f;
    const float fade = half < e.depth ? (half - (e.depth - half)) / half : 1.0f;
    if (vis == 0.0f || fade <= 0.0f)
        return;
    const float nx = (scr.x - vp.X) * 2.0f / vp.W - 1.0f, ny = (scr.y - vp.Y) * 2.0f / vp.H - 1.0f;
    float k = (kRoot2 - __builtin_sqrtf(nx * nx + ny * ny)) * kInvRoot2;
    k = k * k;
    k = k * k;
    // the star turns by -(screen x) pi/2 against the view's axes; on a screen whose y runs against the view's y the
    // sprite's own turn is the opposite (TRICKY 38: the corners C +- A +- B of 0x1cc190)
    t4Vector up;
    up.x = l.pos.x + v.row[0].y * e.depth, up.y = l.pos.y + v.row[1].y * e.depth;
    up.z = l.pos.z + v.row[2].y * e.depth, up.w = 1.0f;
    const float turn = (gfx->GetScreenCoord(up).y < scr.y ? 1.0f : -1.0f) * nx * kHalfPi;
    const float radius = sLf.type[l.type].radius;
    for (int s = 0; s < sLf.nSprites; s++) {
        const Sprite& sp = sLf.sprite[s];
        const float a = fade * vis * sp.alpha;
        if (a <= 0.0f)
            continue;
        const float r = radius * (sp.base + sp.gain * k);
        const tARGB col(a, l.rgb[0], l.rgb[1], l.rgb[2]);
        // Tricky's v runs against the view's y (its sprites' second corner is towards -y): v0 / v1 swapped
        const t2Vector uv0((float)sp.u / (float)sLf.w, (float)(sp.v + sp.h - 1) / (float)sLf.h);
        const t2Vector uv1((float)(sp.u + sp.w - 1) / (float)sLf.w, (float)sp.v / (float)sLf.h);
        if (sp.spin)
            gfx->DrawRotatedSprite(l.pos, t2Vector(r, r), uv0, uv1, col, turn, 2);
        else
            gfx->DrawSprite(l.pos, t2Vector(r, r), uv0, uv1, col);
        sLf.drawn++;
    }
}

}  // namespace

/**
 * Reads world @p world's lens member from the big at overlay path @p path (from PcTracksSoundsLoad). A world without
 * one has no lens effect; a malformed one stops the game (HostFatal).
 */
extern "C" void PcTracksLensLoad(const char* world, const char* path)
{
    PcTracksLensClear();
    char want[48];
    unsigned int off = 0, len = 0;
    snprintf(want, sizeof want, "data/worlds/%s.lfx", world);
    if (!PcTracksBigMember(path, want, &off, &len))
        return;
    unsigned char* b = len >= kHeader && len <= kMaxMember ? (unsigned char*)malloc(len) : 0;
    if (!b || PlatOverlayReadPath(path, off, b, len, 0) != (long)len || memcmp(b, "PCTL", 4) != 0 || Le32(b + 4) != 1)
        HostFatal("tracks", "%s: %s is not a version-1 lens member: recompile the track (tools/tracks/compile.py)",
                  world, want);
    sLf.member = b;
    sLf.nTypes = (int)Le32(b + 8), sLf.nSprites = (int)Le32(b + 12), sLf.nLights = (int)Le32(b + 16);
    sLf.w = (int)Le32(b + 20), sLf.h = (int)Le32(b + 24), sLf.perView = (int)Le32(b + 28);
    sLf.sampleW = (int)Le32(b + 32), sLf.sampleH = (int)Le32(b + 36), sLf.maxDepth = LeF(b + 40);
    const unsigned long need = kHeader + kType * (unsigned long)sLf.nTypes + kSprite * (unsigned long)sLf.nSprites +
                               kLight * (unsigned long)sLf.nLights + 4ul * (unsigned long)sLf.w * (unsigned long)sLf.h;
    if (sLf.nTypes < 1 || sLf.nTypes > kTypes || sLf.nSprites < 1 || sLf.nSprites > kSprites || sLf.nLights < 1 ||
        sLf.w < 2 || sLf.h < 2 || sLf.w > 1024 || sLf.h > 1024 || sLf.perView < 1 || sLf.perView > kMaxPerView ||
        sLf.sampleW < 1 || sLf.sampleW > 64 || sLf.sampleH < 1 || sLf.sampleH > 64 || !(sLf.maxDepth > 0.0f) ||
        need != len)
        HostFatal("tracks", "%s: %s: bad counts", world, want);
    const unsigned char* p = b + kHeader;
    for (int i = 0; i < sLf.nTypes; i++, p += kType)
        sLf.type[i].flag = Le32(p), sLf.type[i].radius = LeF(p + 4), sLf.type[i].pull = LeF(p + 8);
    for (int i = 0; i < sLf.nSprites; i++, p += kSprite) {
        Sprite& s = sLf.sprite[i];
        s.u = Le16(p), s.v = Le16(p + 2), s.w = Le16(p + 4), s.h = Le16(p + 6);
        s.alpha = LeF(p + 8), s.base = LeF(p + 12), s.gain = LeF(p + 16), s.spin = Le32(p + 20) != 0;
        if (s.w < 1 || s.h < 1 || s.u + s.w > sLf.w || s.v + s.h > sLf.h)
            HostFatal("tracks", "%s: %s: sprite %d is outside the image", world, want, i);
    }
    sLf.light = (Light*)malloc(sizeof(Light) * (unsigned long)sLf.nLights);
    sLf.halo = (cHalo*)malloc(sizeof(cHalo) * (unsigned long)(kViews * sLf.nLights));
    sLf.seen = (float*)malloc(sizeof(float) * (unsigned long)(kViews * sLf.nLights));
    if (!sLf.light || !sLf.halo || !sLf.seen)
        HostFatal("tracks", "lens: out of memory");
    for (int i = 0; i < sLf.nLights; i++, p += kLight) {
        Light& l = sLf.light[i];
        const unsigned int flag = Le32(p);
        l.type = -1;
        for (int t = 0; t < sLf.nTypes; t++)
            if (sLf.type[t].flag == flag)
                l.type = t;
        if (l.type < 0)
            HostFatal("tracks", "%s: %s: light %d has type 0x%x", world, want, i, flag);
        l.pos.x = LeF(p + 4), l.pos.y = LeF(p + 8), l.pos.z = LeF(p + 12), l.pos.w = 1.0f;
        l.rgb[0] = LeF(p + 16), l.rgb[1] = LeF(p + 20), l.rgb[2] = LeF(p + 24);
    }
    for (int i = 0; i < kViews * sLf.nLights; i++) {
        memset((void*)&sLf.halo[i], 0, sizeof(cHalo));     // no record: the read is keyed by the halo itself
        sLf.seen[i] = 0.0f;
    }
    sLf.px = p;
    sLf.tex = -1;
    sLf.loaded = 1;
    HostLog("tracks", "%s: lens: %d lights, %d sprites, %d per view, depth %.0f", world, sLf.nLights, sLf.nSprites,
            sLf.perView, sLf.maxDepth);
}

/** Forgets the lens effect (a world picked or left): the texture, the member. */
extern "C" void PcTracksLensClear(void)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (sLf.loaded && sLf.tex >= 0 && gfx)
        gfx->RemoveTexture(sLf.tex);
    if (sLf.loaded && Log())
        HostLog("tracks", "lens: %d sprites drawn in %d views this visit", sLf.drawn, sLf.frames);
    free(sLf.member);
    free(sLf.light);
    free(sLf.halo);
    free(sLf.seen);
    memset(&sLf, 0, sizeof sLf);
    sLf.tex = -1;
}

/** Hook track_lens_render (cGame::render, after SSX 3's light halos): the lens effect of view @p view. */
extern "C" void PcHook_track_lens_render(struct cGame* game, int view)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    cLensFxMan* lm = game ? game->LensFxMan : 0;
    if (!sLf.loaded || !gfx || !lm || view < 0 || view >= kViews)
        return;
    const t4Matrix v = *gfx->GetView();
    const tRect vp = gfx->GetViewportWindow();
    Entry e[kMaxPerView];
    const int n = Gather(gfx, v, e);
    const int before = sLf.drawn;
    if (n) {
        MakeTexture(gfx);
        lm->beginDrawFrame();           // SSX 3's lens state: additive, no depth write, layer 7
        sDrawState* ds = gfx->m_pCurrentDrawState;
        ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~0x1800000u) | (2u << 23);  // no depth test (cLightHalo::
        ds->m_bitGroups[1] &= ~0x300000u;                                       // Render's sampled halo)
        ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~0xFF000u) | (20u << 12);
        *ds->m_textureState.m_texid = sLf.tex;
        for (int k = 0; k < n; k++)
            Draw(gfx, lm, view, e[k], vp, v);
        lm->endDrawFrame();
    }
    if (Log() && ++sLf.frames % 120 == 0)
        HostLog("tracks", "lens: view %d: %d lights gathered, %d sprites drawn (%d in all)", view, n,
                sLf.drawn - before, sLf.drawn);
}
