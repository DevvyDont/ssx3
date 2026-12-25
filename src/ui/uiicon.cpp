#include "common.h"
#include "eeasm.h"
#include "render/2drender.h"
#include "ui/uidata.h"
#include "bx/math3d.h"
#include "fe/ovstatehud.h"
#include "ui/uiscreen.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uithing.h"
#include "ui/uilistbox.h"
#include "ui/uiicon.h"
#include "render/ps2graphicsman.h"
#include "util/locale.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "fe/festaterewards.h"
#include "render/graphicsman.h"

//100%
INCLUDE_ASM("ui/uiicon", setUIData__7cUIIconP13tUIBaseObject);
#ifdef SKIP_ASM
/**
 * Sets an icon up from its screen-data record: clip and alignment bits, its texture element and its size.
 *
 * The record's mIconFlags bit 2 goes to mAttrIcon.mIconFlip and bits 0-1 to mIconRotate; the element is the texture
 * bank's mTextureID entry. The size (mTiledU, mTiledV) is stored in hundredths in the record.
 *
 * @param pObj  the icon's record (On Tour tUIBaseObject* pUIBase)
 */
void cUIIcon::setUIData(tUIBaseObject* pObj)
{
    tUIIcon* data = (tUIIcon*)pObj;
    cUIThing::setUIData(pObj);
    mAttrIcon.mIconFlip = data->mIconFlags >> 2;
    mAttrIcon.mIconRotate = (unsigned char)data->mIconFlags;
    mpTextureElem = (const cTextureElement*)mpScreen->mpState->mpEngine->mTextureBank.getElementByHashname(
        data->mTextureID);
    mTileUV = t2Vector(data->mTiledU * 0.01f, data->mTiledV * 0.01f);
}
#endif

//100%
INCLUDE_ASM("ui/uiicon", SwapFloats__FPvT0);
#ifdef SKIP_ASM
/**
 * Swaps two floats.
 *
 * cUIIcon::render2D uses it to flip a quad's u or v coordinates.
 *
 * @param first  the first float
 * @param second  the second float
 */
void SwapFloats(void* first, void* second)
{
    float saved = *(float*)first;
    *(float*)first = *(float*)second;
    *(float*)second = saved;
}
#endif

//100%
INCLUDE_ASM("ui/uiicon", render2D__7cUIIconff);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

struct sV3_8A78 {
    float x, y, z;
    sV3_8A78() {}
    sV3_8A78(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
    sV3_8A78 operator+(const sV3_8A78& o) const { return sV3_8A78(x + o.x, y + o.y, z + o.z); }
};
struct sV4_8A78 {
    float x, y, z, w;
    sV4_8A78() {}
    sV4_8A78(const float& ax, const float& ay, const float& az, const float& aw) : x(ax), y(ay), z(az), w(aw) {}
    void Set(float ax, float ay, float az)
    {
        x = ax;
        y = ay;
        z = az;
    }
} __attribute__((aligned(16)));
struct sM33_8A78 {
    float m[3][3];
};
extern sM33_8A78 t3mat_Identity_8a78 __asm__("t3mat_Identity");

// PORT: PS2-only VU0 inline asm (a += b).
static inline void vu0AddEq_8A78(sV4_8A78& a, const sV4_8A78& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

// Texture of the current draw state (sTextureState::kNoTexture = untextured).
static inline void SetTexture_8A78(cPS2GraphicsMan* gfx, int id)
{
    gfx->m_pCurrentDrawState->m_textureState.m_texid[0] = id;
}

// Number of quarter turns applied to the texture coordinates: tAttrIcon::mIconRotate, read as retail does (the whole
// word, shifted; the bitfield read is scheduled differently).
static inline int GetTurns_8A78(cUIIcon* icon)
{
    return (*(unsigned int*)&icon->mAttrIcon >> 2) & 3;
}

// The draw layer (tAttrThing::mLayer, bits 8-12 of mAttr), read as retail does: the byte at +0x15 (lbu), where the
// bitfield and getDrawLayer() read the word.
static inline int GetLayer_8A78(cUIThing* thing)
{
    return ((unsigned char*)&thing->mAttr)[1] & 0x1F;
}

// Pushes a copy of the current draw state.
static inline void PushRS_8A78()
{
    cPS2GraphicsMan* gfx = GrMan;
    gfx->m_pCurrentDrawState[1] = gfx->m_pCurrentDrawState[0];
    gfx->m_pCurrentDrawState++;
}

static inline void PopRS_8A78()
{
    GrMan->m_pCurrentDrawState--;
}

// m = r * m for a rotation of `angle` about `axis`.
static inline void Rotate_8A78(sM33_8A78& m, const sV3_8A78& axis, float angle)
{
    sM33_8A78 r;
    float s;
    float c;
    fSinCos(angle, s, c);
    float t = 1.0f - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.m[0][0] = tx * x + c;
    r.m[1][0] = tx * y + sz;
    r.m[2][0] = tx * z - sy;
    r.m[0][1] = ty * x - sz;
    r.m[1][1] = ty * y + c;
    r.m[2][1] = ty * z + sx;
    r.m[0][2] = tz * x + sy;
    r.m[1][2] = tz * y - sx;
    r.m[2][2] = tz * z + c;
    sM33_8A78 a = m;
    m.m[0][0] = a.m[0][0] * r.m[0][0] + a.m[1][0] * r.m[0][1] + a.m[2][0] * r.m[0][2];
    m.m[1][0] = a.m[0][0] * r.m[1][0] + a.m[1][0] * r.m[1][1] + a.m[2][0] * r.m[1][2];
    m.m[2][0] = a.m[0][0] * r.m[2][0] + a.m[1][0] * r.m[2][1] + a.m[2][0] * r.m[2][2];
    m.m[0][1] = a.m[0][1] * r.m[0][0] + a.m[1][1] * r.m[0][1] + a.m[2][1] * r.m[0][2];
    m.m[1][1] = a.m[0][1] * r.m[1][0] + a.m[1][1] * r.m[1][1] + a.m[2][1] * r.m[1][2];
    m.m[2][1] = a.m[0][1] * r.m[2][0] + a.m[1][1] * r.m[2][1] + a.m[2][1] * r.m[2][2];
    m.m[0][2] = a.m[0][2] * r.m[0][0] + a.m[1][2] * r.m[0][1] + a.m[2][2] * r.m[0][2];
    m.m[1][2] = a.m[0][2] * r.m[1][0] + a.m[1][2] * r.m[1][1] + a.m[2][2] * r.m[1][2];
    m.m[2][2] = a.m[0][2] * r.m[2][0] + a.m[1][2] * r.m[2][1] + a.m[2][2] * r.m[2][2];
}

// Transforms the point (v.x, v.y) by the upper two rows of m.
static inline sV4_8A78 Xform_8A78(const sM33_8A78& m, const sV4_8A78& v)
{
    sV4_8A78 r;
    r.x = m.m[0][0] * v.x + m.m[1][0] * v.y;
    r.y = m.m[0][1] * v.x + m.m[1][1] * v.y;
    r.z = m.m[0][2] * v.x + m.m[1][2] * v.y;
    r.w = v.w;
    return r;
}

/**
 * Draws an icon as a textured, tinted quad, flipped, turned and rotated as set, at its position plus the
 * given offset.
 *
 * Uses its texture element, else a whole texture by ID, else no texture. Rotation is about the icon's
 * position.
 *
 * @param x  parent x offset
 * @param y  parent y offset
 */
void cUIIcon::render2D(float x, float y)
{
    tBxVertex verts[4];
    cPS2GraphicsMan* gfx = GrMan;
    if (mpTextureElem != 0) {
        SetTexture_8A78(gfx, mpTextureElem->mSourceShape);
        verts[0].u = mpTextureElem->mLeft;
        verts[0].v = mpTextureElem->mTop;
        verts[1].u = mpTextureElem->mRight;
        verts[1].v = mpTextureElem->mTop;
        verts[2].u = mpTextureElem->mLeft;
        verts[2].v = mpTextureElem->mBottom;
        verts[3].u = mpTextureElem->mRight;
        verts[3].v = mpTextureElem->mBottom;
    } else if (mTextureID > 0) {
        SetTexture_8A78(gfx, mTextureID);
        verts[0].u = 0.0f;
        verts[0].v = 0.0f;
        verts[1].u = 1.0f;
        verts[1].v = 0.0f;
        verts[2].u = 0.0f;
        verts[2].v = 1.0f;
        verts[3].u = 1.0f;
        verts[3].v = 1.0f;
    } else {
        SetTexture_8A78(gfx, sTextureState::kNoTexture);
    }
    if (mAttrIcon.mIconFlip) {
        SwapFloats(&verts[0].u, &verts[1].u);
        SwapFloats(&verts[0].v, &verts[1].v);
        SwapFloats(&verts[2].u, &verts[3].u);
        SwapFloats(&verts[2].v, &verts[3].v);
    }
    for (char i = 0; i < GetTurns_8A78(this); i++) {
        float swapUV = verts[0].u;
        verts[0].u = verts[2].u;
        verts[2].u = verts[3].u;
        verts[3].u = verts[1].u;
        verts[1].u = swapUV;
        swapUV = verts[0].v;
        verts[0].v = verts[2].v;
        verts[2].v = verts[3].v;
        verts[3].v = verts[1].v;
        verts[1].v = swapUV;
    }
    t3Vector pos = mPosition;
    t3Vector size;
    t3Vector scale = mScale;
    getSize(&size);
    size.x *= scale.x;
    size.y *= scale.y;
    applyPivot(&pos, size);
    pos.x += x;
    pos.y += y;
    sM33_8A78 rotMat = t3mat_Identity_8a78;
    if (mAngle.x != 0.0f) {
        sV3_8A78 axis(1.0f, 0.0f, 0.0f);
        Rotate_8A78(rotMat, axis, mAngle.x);
    }
    if (mAngle.y != 0.0f) {
        sV3_8A78 axis(0.0f, 1.0f, 0.0f);
        Rotate_8A78(rotMat, axis, mAngle.y);
    }
    if (mAngle.z != 0.0f) {
        sV3_8A78 axis(0.0f, 0.0f, 1.0f);
        Rotate_8A78(rotMat, axis, mAngle.z);
    }
    sV3_8A78 minCorner(pos.x - mPosition.x, pos.y - mPosition.y, pos.z - mPosition.z);
    sV3_8A78 maxCorner;
    {
        sV3_8A78 end = sV3_8A78(pos.x, pos.y, pos.z) + sV3_8A78(size.x, size.y, size.z);
        maxCorner.x = end.x - mPosition.x;
        maxCorner.y = end.y - mPosition.y;
        maxCorner.z = end.z - mPosition.z;
    }
    (*(sV4_8A78*)&verts[0].p) = Xform_8A78(rotMat, sV4_8A78(minCorner.x, minCorner.y, 0.0f, 1.0f));
    (*(sV4_8A78*)&verts[1].p) = Xform_8A78(rotMat, sV4_8A78(maxCorner.x, minCorner.y, 0.0f, 1.0f));
    (*(sV4_8A78*)&verts[2].p) = Xform_8A78(rotMat, sV4_8A78(minCorner.x, maxCorner.y, 0.0f, 1.0f));
    (*(sV4_8A78*)&verts[3].p) = Xform_8A78(rotMat, sV4_8A78(maxCorner.x, maxCorner.y, 0.0f, 1.0f));
    vu0AddEq_8A78((*(sV4_8A78*)&verts[0].p), sV4_8A78(mPosition.x, mPosition.y, mPosition.z, 0.0f));
    vu0AddEq_8A78((*(sV4_8A78*)&verts[1].p), sV4_8A78(mPosition.x, mPosition.y, mPosition.z, 0.0f));
    vu0AddEq_8A78((*(sV4_8A78*)&verts[2].p), sV4_8A78(mPosition.x, mPosition.y, mPosition.z, 0.0f));
    vu0AddEq_8A78((*(sV4_8A78*)&verts[3].p), sV4_8A78(mPosition.x, mPosition.y, mPosition.z, 0.0f));
    for (int i = 0; i < 4; i++) {
        (*(sV4_8A78*)&verts[i].p).Set((*(sV4_8A78*)&verts[i].p).x, (*(sV4_8A78*)&verts[i].p).y, 0.0f);
        verts[i].a = (int)(mColour.A * 128.0f);
        verts[i].r = (int)(mColour.R * 128.0f);
        verts[i].g = (int)(mColour.G * 128.0f);
        verts[i].b = (int)(mColour.B * 128.0f);
        verts[i].one = 1.0f;
    }
    PushRS_8A78();
    cPS2GraphicsMan* rc = GrMan;
    rc->m_pCurrentDrawState->m_bitGroups[0] |= 0xC;
    unsigned int* w = &rc->m_pCurrentDrawState->m_bitGroups[2];
    *w = ((int)*w & ~0x3E0) | (((GetLayer_8A78(this) + 9) << 5) & 0x3E0);
    rc->RenderTriStrip(4, verts, 0);
    PopRS_8A78();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uiicon", setTextureByHashValue__7cUIIconi);
#ifdef SKIP_ASM
/**
 * Points the icon at a texture by name hash: mpTextureElem from the engine's texture bank (engine + 0x58,
 * cUITextureBank::getElementByHashname).
 *
 * The engine is the one of the screen's state. mTextureID is left as it was.
 *
 * @param id  the texture's name hash (On Tour int hashVal)
 */
void cUIIcon::setTextureByHashValue(int id)
{
    cUIScreen* screen = mpScreen;
    cUIState* state = screen->mpState;
    cUIEngine* engine = state->mpEngine;
    mpTextureElem = (const cTextureElement*)engine->mTextureBank.getElementByHashname(id);
}
#endif
