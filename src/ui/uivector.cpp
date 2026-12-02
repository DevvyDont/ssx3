#include "vtable.h"
#include "common.h"
#include "ui/uiengine.h"
#include "ui/uidata.h"
#include "bx/math3d.h"
#include "ui/uianimation.h"
#include "ui/uitextscroll.h"
#include "ui/uistate.h"
#include "ui/uislider.h"
#include "ui/uiscrollbar.h"
#include "ui/uiscreen.h"
#include "ui/uiprogress.h"
#include "ui/uipair.h"
#include "ui/uilistbox.h"
#include "ui/uiicon.h"
#include "ui/uigroup.h"
#include "util/list.h"
#include "ui/uivector.h"
#include "ui/uimenu.h"
#include "render/ps2graphicsman.h"
#include "ui/uitext.h"
#include "ui/uithing.h"
#include "render/graphicsman.h"
#include "render/2drender.h"
#include "placementnew.h"

// Flag words at cUIVector + 0x14 and + 0x74. The setters take an int and store it into a
// bool bitfield: that int->bool conversion is the `sltu` in their asm.
//100%
INCLUDE_ASM("ui/uivector", cUIVector_setUIData);
#ifdef SKIP_ASM
extern char str_UIVectorClr[];
extern char str_UIVectorVtx[];
extern char str_UIVectorVtxRdr[];
extern char str_UIVectorLine[];

// The vertex arrays' element types: the real records with the empty constructors retail's new[] runs per element,
// allocated through the tagged operator_new__FUi.
struct tARGBElem : public tARGB {
    tARGBElem() {}
    void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
};

struct t3VectorElem : public t3Vector {
    t3VectorElem() {}
    void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
};

struct tBxVertexElem : public tBxVertex {
    tBxVertexElem() {}
    void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
};

extern t3Vector t3vect_Zero;

/**
 * Sets up a UI vector shape from its record in the screen data.
 *
 * After the base cUIThing setup it copies the fill and loop flags and the triangle and vertex counts, points
 * the triangle list just past the record, and allocates the vertex colour, position (zeroed) and
 * render-position arrays. An unfilled (line) shape also gets an array of 0x30-byte line vertices.
 *
 * @param pUIBase  its record (On Tour tUIBaseObject*)
 */
void cUIVector::setUIData(tUIBaseObject* pUIBase)
{
    cUIVector* self = this;
    cUIThing::setUIData(pUIBase);
    tUIVector* pIYFVector = (tUIVector*)pUIBase;
    self->mAttrVector.mFill = pIYFVector->mFlags & 1;
    self->mAttrVector.mLoop = pIYFVector->mFlags & 2;
    self->mAttrVector.mNumTriangles = pIYFVector->mNumTriangles;
    if (self->mAttrVector.mNumTriangles)
        self->mpTriangles = (unsigned char*)&pIYFVector[1]; // the triangle list follows the record
    self->mAttrVector.mNumVertices = pIYFVector->mNumVertices;
    if (pIYFVector->mNumVertices)
    {
        tARGB** pa = &self->mpVertexColour;
        *pa = new (str_UIVectorClr, 0x100, 0) tARGBElem[pIYFVector->mNumVertices];
        t3Vector** pb = &self->mpVertexPosition;
        *pb = new (str_UIVectorVtx, 0x100, 0) t3VectorElem[pIYFVector->mNumVertices];
        t3Vector** pc = &self->mpVertexPositionRender;
        *pc = new (str_UIVectorVtxRdr, 0x100, 0) t3VectorElem[pIYFVector->mNumVertices];
        for (int i = 0; i < pIYFVector->mNumVertices; i++)
            self->mpVertexPosition[i] = t3vect_Zero;
    }
    if (!self->mAttrVector.mFill)
    {
        tBxVertex** pd = &self->mpVertices;
        *pd = new (str_UIVectorLine, 0x100, 0) tBxVertexElem[self->mAttrVector.mNumVertices];
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIVector_setChannelData);
#ifdef SKIP_ASM
extern "C" void cUIThing_setChannelData(void* self, unsigned short key, float v);

/**
 * Sets one animated channel of a UI vector shape.
 *
 * Channels below kUIChannel_FirstVertex (21) go to cUIThing_setChannelData(). Higher channels address vertex data,
 * kVertexChannels (nine) per vertex: x, y, z, u, v and the four colour components in tARGB order. Does nothing at all,
 * even for base channels, while the shape has no vertex positions; vertex channels past the last vertex are ignored.
 *
 * @param key  channel number (On Tour channel)
 * @param data    the channel's new value
 */
void cUIVector::setChannelData(unsigned short key, float data)
{
    if ((mpVertexPosition) == 0) {
        return;
    }
    if (key >= cUIThing::kUIChannel_FirstVertex) {
        key -= cUIThing::kUIChannel_FirstVertex;
        unsigned short idx = key / cUIVector::kVertexChannels;
        if (idx >= mAttrVector.mNumVertices) {
            return;
        }
        switch ((unsigned short)(key % cUIVector::kVertexChannels)) {
        case cUIVector::kVertexChannel_X: mpVertexPosition[idx].x = data; break;
        case cUIVector::kVertexChannel_Y: mpVertexPosition[idx].y = data; break;
        case cUIVector::kVertexChannel_Z: mpVertexPosition[idx].z = data; break;
        case cUIVector::kVertexChannel_U: mpUV[idx].x = data; break;
        case cUIVector::kVertexChannel_V: mpUV[idx].y = data; break;
        case cUIVector::kVertexChannel_Alpha: mpVertexColour[idx].A = data; break;
        case cUIVector::kVertexChannel_Red: mpVertexColour[idx].R = data; break;
        case cUIVector::kVertexChannel_Green: mpVertexColour[idx].G = data; break;
        case cUIVector::kVertexChannel_Blue: mpVertexColour[idx].B = data; break;
        }
    } else {
        cUIThing_setChannelData(this, key, data);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIVector_setChannelDataKCP);
#ifdef SKIP_ASM
/**
 * Applies a list of keyframed (channel, value) pairs to a UI vector shape.
 *
 * Vertex channels (21 and up) set position or colour like cUIVector_setChannelData() (no UVs). Base channels
 * are handled here: 0/1 position, 6/7 size, 9/10 scale in percent, 12 the 6-bit attribute field at bits 13-18
 * (mPivot in On Tour's tAttrThing), 13-16 the colour components divided by 255. Nothing happens while the
 * shape has no vertex positions.
 *
 * @param n     number of pairs (On Tour NumChannels)
 * @param keys  the pairs, two shorts each (channel, value)
 */
void cUIVector::setChannelDataKCP(unsigned int n, short* keys)
{
    if ((mpVertexPosition) == 0) {
        return;
    }
    for (unsigned int i = 0; i < n; i++, keys += 2) {
        float data = (float)keys[1];
        int key = keys[0];
        if (key >= cUIThing::kUIChannel_FirstVertex) {
            key -= cUIThing::kUIChannel_FirstVertex;
            unsigned short idx = key / cUIVector::kVertexChannels;
            if (idx >= mAttrVector.mNumVertices) {
                continue;
            }
            switch (key % cUIVector::kVertexChannels) {
            case cUIVector::kVertexChannel_X: mpVertexPosition[idx].x = data; break;
            case cUIVector::kVertexChannel_Y: mpVertexPosition[idx].y = data; break;
            case cUIVector::kVertexChannel_Z: mpVertexPosition[idx].z = data; break;
            case cUIVector::kVertexChannel_Alpha: mpVertexColour[idx].A = data; break;
            case cUIVector::kVertexChannel_Red: mpVertexColour[idx].R = data; break;
            case cUIVector::kVertexChannel_Green: mpVertexColour[idx].G = data; break;
            case cUIVector::kVertexChannel_Blue: mpVertexColour[idx].B = data; break;
            }
        } else {
            switch (key) {
            case cUIThing::kUIChannel_PosX: mPosition.x = data; break;
            case cUIThing::kUIChannel_PosY: mPosition.y = data; break;
            case cUIThing::kUIChannel_ScaleX: mScale.x = data * 0.01f; break;
            case cUIThing::kUIChannel_ScaleY: mScale.y = data * 0.01f; break;
            case cUIThing::kUIChannel_Pivot: mAttr.mPivot = (int)data; break;
            case cUIThing::kUIChannel_Alpha: mColour.A = data * (1.0f / 255.0f); break;
            case cUIThing::kUIChannel_Red: mColour.R = data * (1.0f / 255.0f); break;
            case cUIThing::kUIChannel_Green: mColour.G = data * (1.0f / 255.0f); break;
            case cUIThing::kUIChannel_Blue: mColour.B = data * (1.0f / 255.0f); break;
            case cUIThing::kUIChannel_SizeX: mSize.x = data; break;
            case cUIThing::kUIChannel_SizeY: mSize.y = data; break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIVector_render2D);
#ifdef SKIP_ASM
// PORT: fptoui is libgcc's __fixunssfsi (float -> unsigned); called by its address name.
extern "C" unsigned int fptoui(float f);


// The draw layer as retail reads it: one byte, bits 8-12 of mAttr (lbu 0x15; every word-level read of
// tAttrThing::mLayer compiles to lw / srl).
struct sFlags14_3A39F8 {
    unsigned char b14;
    unsigned char layer : 5;
};

// Colour component k of a line vertex (r, g, b, a are consecutive: 0 r .. 3 a), halved into the GS 0-128 range.
static inline void SetCol_3A39F8(tBxVertex& vtx, int k, float v)
{
    (&vtx.r)[k] = fptoui(v * 0.5f);
}

static inline void AddX_3A39F8(t4Vector& p, float d)
{
    p.x += d;
}

static inline void AddY_3A39F8(t4Vector& p, float d)
{
    p.y += d;
}

/**
 * Draws a UI vector shape at its position plus an offset.
 *
 * Scales the vertex positions by mScale, sets the draw layer from the thing's attributes, then either draws
 * the filled triangles through graphics manager slot 72 or, for an outline, builds the line vertices (offset
 * positions, colours halved into the GS 0-128 range) and draws them through slot 73.
 *
 * @param x  horizontal offset added to the position
 * @param y  vertical offset added to the position
 */
void cUIVector::render2D(float x, float y)
{
    if (mpVertexPosition == 0)
        return;
    for (unsigned int i = 0; i < mAttrVector.mNumVertices; i++)
    {
        mpVertexPositionRender[i] = mpVertexPosition[i];
        mpVertexPositionRender[i].x *= mScale.x;
        mpVertexPositionRender[i].y *= mScale.y;
    }
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0)
                         | ((((sFlags14_3A39F8*)&mAttr)->layer + 9) << 5 & 0x3E0);
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = -1;
    if (mAttrVector.mFill)
    {
        float pos[3];
        pos[0] = mPosition.x + x;
        pos[1] = mPosition.y + y;
        pos[2] = 0.0f;
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->RenderIndexedTriList(mAttrVector.mNumTriangles, mAttrVector.mNumVertices,
                                             mpTriangles, mpVertexPositionRender, 0, mpVertexColour,
                                             *(const t3Vector*)pos);
        return;
    }
    if (mpVertices == 0)
        return;
    for (unsigned int i = 0; i < mAttrVector.mNumVertices; i++)
    {
        t4Vector tt;
        tt.x = mpVertexPositionRender[i].x;
        tt.y = mpVertexPositionRender[i].y;
        tt.z = mpVertexPositionRender[i].z;
        tt.w = 1.0f;
        mpVertices[i].p = tt;
        AddX_3A39F8(mpVertices[i].p, mPosition.x + x);
        AddY_3A39F8(mpVertices[i].p, mPosition.y + y);
        mpVertices[i].one = 1.0f;
        mpVertices[i].u = 0.0f;
        mpVertices[i].v = 0.0f;
        SetCol_3A39F8(mpVertices[i], 3, mpVertexColour[i].A);
        SetCol_3A39F8(mpVertices[i], 0, mpVertexColour[i].R);
        SetCol_3A39F8(mpVertices[i], 1, mpVertexColour[i].G);
        SetCol_3A39F8(mpVertices[i], 2, mpVertexColour[i].B);
    }
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->RenderLineStrip(mAttrVector.mNumVertices, mpVertices, 0);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIVector_update);
#ifdef SKIP_ASM
extern "C" void cUIAnimation_updateThing(void*, void*, unsigned char, unsigned short);
extern "C" void cUIAnimation_updateFrame(void*, unsigned char);

/**
 * Advances a UI vector shape's animation, if it has one, to a frame.
 *
 * @param ev  the frame number (On Tour FrameNum)
 */
void cUIVector::update(unsigned short ev)
{
    void* anim = mpAnim;
    if (anim != 0) {
        cUIAnimation_updateThing(anim, this, mAnimPlaybackStatus, ev);
        cUIAnimation_updateFrame(mpAnim, mAnimPlaybackStatus);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIVector_getSize);
#ifdef SKIP_ASM

extern t3Vector t3vect_Zero;

/**
 * Returns a UI vector shape's size: the width and height of its vertices' bounding box.
 *
 * z is 0. The box starts from +/-1000, so vertices further out are not measured correctly. @p out is left
 * untouched when there are no vertex positions.
 *
 * @param out  receives the size
 */
void cUIVector::getSize(t3Vector* out)
{
    if (mpVertexPosition == 0) {
        return;
    }
    *out = t3vect_Zero;
    float minX = 1000.0f;
    float maxX = -1000.0f;
    float minY = 1000.0f;
    float maxY = -1000.0f;
    unsigned int i;
    for (i = 0; i < mAttrVector.mNumVertices; i++) {
        t3Vector* vertexPos = &mpVertexPosition[i];
        if (vertexPos->x < minX) {
            minX = vertexPos->x;
        }
        if (maxX < vertexPos->x) {
            maxX = vertexPos->x;
        }
        if (vertexPos->y < minY) {
            minY = vertexPos->y;
        }
        if (maxY < vertexPos->y) {
            maxY = vertexPos->y;
        }
    }
    out->x = maxX - minX;
    out->y = maxY - minY;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIVector_setSize);
#ifdef SKIP_ASM

/**
 * Sets a UI vector's size, rebuilding its corners when it is a four-vertex quad.
 *
 * With exactly four vertices, vertex 0 stays put and the others become v0 + (x, 0), v0 + (x, y) and v0 + (0, y),
 * in order 1, 2, 3; the z offset is ignored. mSize is set to @p off whatever the vertex count.
 *
 * @param off  new width and height (x, y); z is only copied into mSize
 */
void cUIVector::setSize(const t3Vector& off)
{
    if (mAttrVector.mNumVertices == cUIVector::kQuadVertices) {
        signed char i;
        for (i = 1; i < cUIVector::kQuadVertices; i++) {
            mpVertexPosition[i] = mpVertexPosition[0];
        }
        mpVertexPosition[1].x += off.x;
        mpVertexPosition[3].y += off.y;
        mpVertexPosition[2].x += off.x;
        mpVertexPosition[2].y += off.y;
    }
    mSize = off;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", func_003A3F08);
#ifdef SKIP_ASM
/**
 * Returns its first argument unchanged.
 *
 * A variadic function: it spills the remaining integer and float argument registers to its stack frame and uses none of
 * them. Nothing in retail calls or references it.
 *
 * @return the first argument
 */
extern "C" void* func_003A3F08(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", __sti__all_in_one_ui_cpp);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.

void* cUISoundInterface_cUISoundInterface(void* self) __asm__("cUISoundInterface_cUISoundInterface__FPv");
extern void* cUISoundInterface_vtbl[];
#if RETAIL_VTABLES
extern void* gUISoundNull;
#else
extern cUISoundInterface gUISoundNull;
#endif /* RETAIL_VTABLES */

extern t2Vector kDefaultShadowOffset;

extern tARGB cfm_sav_Render_Halo_SUN_kSunColour_29;
extern tARGB cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_29;
extern tARGB cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_29;
extern tARGB cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_29;
extern tARGB cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_29;
extern tARGB cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_29;
extern tARGB D_00508430;
extern tARGB D_00508440;
extern tARGB D_00508450;
extern tARGB D_00508460;
extern tARGB D_00508470;
extern tARGB D_00508480;
extern tARGB D_00508490;
extern tARGB D_005084A0;
extern tARGB D_005084B0;
extern tARGB D_005084C0;
extern tARGB D_005084D0;
extern tARGB D_005084E0;
extern tARGB D_005084F0;
extern tARGB D_00508500;
extern tARGB D_00508510;
extern tARGB D_00508520;
extern tARGB D_00508530;
extern tARGB D_00508540;
extern tARGB D_00508550;
extern tARGB D_00508560;
extern tARGB D_00508570;
extern tARGB D_00508580;
extern tARGB D_00508590;
extern tARGB D_005085A0;
extern tARGB D_005085B0;
extern tARGB D_005085C0;
extern tARGB D_005085D0;
extern tARGB D_005085E0;
extern tARGB D_005085F0;
extern tARGB D_00508600;
extern tARGB D_00508610;
extern tARGB D_00508620;
extern tARGB D_00508630;
extern tARGB D_00508640;
extern tARGB D_00508650;
extern tARGB D_00508660;
extern tARGB D_00508670;
extern tARGB D_00508680;
extern tARGB D_00508690;
extern tARGB D_005086A0;
extern tARGB D_005086B0;
extern tARGB D_005086C0;
extern tARGB D_005086D0;
extern tARGB D_005086E0;
extern tARGB D_005086F0;
extern tARGB D_00508700;
extern tARGB D_00508710;
extern tARGB D_00508720;
extern tARGB D_00508730;
extern tARGB D_00508740;

// The unit declares __sti__all_in_one_ui_cpp later as returning void*; bind this body by asm label.
extern "C" void __sti__all_in_one_ui_cpp_impl(int initialize, int priority) __asm__("__sti__all_in_one_ui_cpp");

/**
 * Constructs or tears down the UI module's static objects (g++'s static initialisation and destruction routine).
 *
 * Only when @p priority is 0xFFFF: with @p initialize set it constructs 59 tARGB colour constants (cfm_sav_Render_Halo_SUN_kSunColour_29 ..
 * D_00508740, A/R/G/B, many 1/1/1/1 or 1/0/0/0), constructs the null UI sound interface gUISoundNull with
 * cUISoundInterface_cUISoundInterface and sets kDefaultShadowOffset, the default text shadow offset that uitext copies into each
 * font, to (2, 2). With @p initialize clear it only puts the base sound-interface vtable cUISoundInterface_vtbl back
 * into gUISoundNull (its destructor). The static initialiser func_003A6648 calls it with (1, 0xFFFF), the static
 * destructor func_003A6668 with (0, 0xFFFF).
 *
 * @param initialize  non-zero to construct, zero to destroy
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void __sti__all_in_one_ui_cpp_impl(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY) {
        if (initialize != 0) {
        new (&cfm_sav_Render_Halo_SUN_kSunColour_29) tARGB(1.0f, 1.0f, 1.0f, 0.5f);
        new (&cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_29) tARGB(0.4998680055141449f, 1.0f, 1.0f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_29) tARGB(0.12951700389385223f, 1.0f, 1.0f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_29) tARGB(0.22426900267601013f, 0.9402310252189636f, 0.5425059795379639f, 0.0004030000127386302f);
        new (&cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_29) tARGB(0.4652079939842224f, 0.32170501351356506f, 0.9943439960479736f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_29) tARGB(0.17792600393295288f, 1.0f, 1.0f, 0.0f);
        new (&D_00508430) tARGB(0.4411740005016327f, 0.41388601064682007f, 0.3211260139942169f, 0.4398239850997925f);
        new (&D_00508440) tARGB(0.500997006893158f, 0.24849599599838257f, 1.0f, 1.0f);
        new (&D_00508450) tARGB(0.27687299251556396f, 0.6395620107650757f, 0.13423900306224823f, 0.0f);
        new (&D_00508460) tARGB(0.8936439752578735f, 0.5263469815254211f, 0.5051450133323669f, 0.8687300086021423f);
        new (&D_00508470) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_00508480) tARGB(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_00508490) tARGB(1.0f, 0.550000011920929f, 0.5350000262260437f, 0.550000011920929f);
        new (&D_005084A0) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_005084B0) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_005084C0) tARGB(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_005084D0) tARGB(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_005084E0) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_005084F0) tARGB(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_00508500) tARGB(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_00508510) tARGB(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_00508520) tARGB(1.0f, 0.7828119993209839f, 0.06171900033950806f, 0.03984399884939194f);
        new (&D_00508530) tARGB(1.0f, 1.0f, 0.7988259792327881f, 0.0f);
        new (&D_00508540) tARGB(0.9886710047721863f, 0.9230499863624573f, 0.34311699867248535f, 0.0f);
        new (&D_00508550) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_00508560) tARGB(1.0f, 1.0f, 0.7976430058479309f, 0.0f);
        new (&D_00508570) tARGB(1.0f, 0.9222670197486877f, 0.34179699420928955f, 0.0f);
        new (&D_00508580) tARGB(1.0f, 0.7847639918327332f, 0.06054700165987015f, 0.04062499850988388f);
        new (&D_00508590) tARGB(1.0f, 0.800000011920929f, 0.44999998807907104f, 1.0f);
        new (&D_005085A0) tARGB(1.0f, 0.3281260132789612f, 1.0f, 0.3539060056209564f);
        new (&D_005085B0) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_005085C0) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_005085D0) tARGB(1.0f, 0.8613290190696716f, 0.38124799728393555f, 0.0f);
        new (&D_005085E0) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_005085F0) tARGB(1.0f, 0.3244380056858063f, 1.0f, 0.0f);
        new (&D_00508600) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_00508610) tARGB(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_00508620) tARGB(0.7007060050964355f, 0.0f, 0.0f, 0.0f);
        new (&D_00508630) tARGB(1.0f, 0.7828530073165894f, 0.06140600144863129f, 0.04146299883723259f);
        new (&D_00508640) tARGB(1.0f, 0.32487601041793823f, 1.0f, 0.35280099511146545f);
        new (&D_00508650) tARGB(1.0f, 1.0f, 0.7977359890937805f, 0.0f);
        new (&D_00508660) tARGB(1.0f, 0.4937489926815033f, 1.0f, 0.49179700016975403f);
        new (&D_00508670) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_00508680) tARGB(1.0f, 0.800000011920929f, 1.0f, 0.800000011920929f);
        new (&D_00508690) tARGB(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_005086A0) tARGB(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_005086B0) tARGB(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_005086C0) tARGB(1.0f, 0.3273420035839081f, 1.0f, 0.35390499234199524f);
        new (&D_005086D0) tARGB(1.0f, 1.0f, 0.061000000685453415f, 0.039000000804662704f);
        new (&D_005086E0) tARGB(1.0f, 1.0f, 0.7999979853630066f, 0.0f);
        new (&D_005086F0) tARGB(1.0f, 0.9589840173721313f, 0.6143789887428284f, 0.0f);
        new (&D_00508700) tARGB(1.0f, 0.9285150170326233f, 0.3399839997291565f, 0.0f);
        new (&D_00508710) tARGB(1.0f, 0.8738250136375427f, 0.24931700527668f, 0.017578000202775f);
        new (&D_00508720) tARGB(1.0f, 0.7843739986419678f, 0.06132800132036209f, 0.03945299983024597f);
        new (&D_00508730) tARGB(1.0f, 0.0f, 1.0f, 0.0f);
        new (&D_00508740) tARGB(1.0f, 1.0f, 0.0f, 0.0f);
#if RETAIL_VTABLES
            cUISoundInterface_cUISoundInterface(&gUISoundNull);
#else
            new (&gUISoundNull) cUISoundInterface;
#endif /* RETAIL_VTABLES */
            new (&kDefaultShadowOffset) t2Vector(2.0f, 2.0f);
        } else {
#if RETAIL_VTABLES
            gUISoundNull = cUISoundInterface_vtbl;
#else
            gUISoundNull.~cUISoundInterface();
#endif /* RETAIL_VTABLES */
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIAnimation_cUIAnimation1);
#ifdef SKIP_ASM
/**
 * Constructs a cUIAnimation with no data: only its vptr is set.
 *
 * Unlike cUIAnimation(tUIAnimation*) it sets no animation header or channels. Nothing in retail calls it.
 */
cUIAnimation::cUIAnimation()
{
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIAnimation_getHashName);
#ifdef SKIP_ASM
/**
 * Returns the animation's hash name: the word at +0x8 of the animation header its first member points to.
 *
 * @return the header's hash id
 */
int cUIAnimation::getHashName()
{
    return mpAnimHeader->mHashID;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIAnimation_setFrameNumber);
#ifdef SKIP_ASM
/**
 * Sets the animation's current frame number (the short at +0xA) to @p frame.
 *
 * @param frame  the frame number
 */
void cUIAnimation::setFrameNumber(short frame)
{
    mFrameNum = frame;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cListOperator__cListOperator);
#ifdef SKIP_ASM
void operator_delete(int* ptr);

extern void* cListOperator_vtbl[];

/**
 * Destroys a list operator: restores cListOperator's vtable pointer, then frees the object when asked to.
 *
 * List operators are the functor objects the UI applies to each node of a list (cUIGroup_setFocus uses a
 * cListOpSetFocus).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cListOperator__cListOperator(cListOperator* self, int flags)
{
#if RETAIL_VTABLES
    *(void***)self = cListOperator_vtbl;
#else
    self->cListOperator::~cListOperator();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cListNode_cListNode);
#ifdef SKIP_ASM
extern void* cListNode_vtbl[];

/**
 * Constructs a list node linked to itself (mpNext = mpPrev = the node) with cListNode_vtbl.
 *
 * @param self  the node being constructed (the this pointer)
 * @return @p self
 */
extern "C" void *cListNode_cListNode(cListNode* self) {
#if RETAIL_VTABLES
    self->mpNext = self;
    VPTR_OF(cListNode, self) = cListNode_vtbl;
    self->mpPrev = self;
    return ((void*)self);
#else
    return new (self) cListNode;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cListNode__cListNode);
#ifdef SKIP_ASM
void operator_delete(int* ptr);
extern "C" void cListNode_destroyListNode(cListNode* self);

extern void* cListNode_vtbl[];

/**
 * Destroys a list node: restores cListNode_vtbl, unlinks it (cListNode_destroyListNode, cListNode::~cListNode) and frees it when
 * bit 0 of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cListNode__cListNode(cListNode* self, int flags)
{
#if RETAIL_VTABLES
    VPTR_OF(cListNode, self) = cListNode_vtbl;
    self->destroyListNode();
#else
    self->cListNode::~cListNode();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

extern "C" void cListNode_removeFromList(void*);

//100%
INCLUDE_ASM("ui/uivector", cListNode_prev);
#ifdef SKIP_ASM
/**
 * Returns the list node's previous node (mpPrev).
 *
 * @param node  the cListNode
 * @return mpPrev
 */
extern "C" int cListNode_prev(int *node) {
    return *node;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cListNode_next);
#ifdef SKIP_ASM
/**
 * Returns the list node's next node (mpNext).
 *
 * @return mpNext
 */
cListNode* cListNode::next()
{
    return mpNext;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cListNode_setPrev);
#ifdef SKIP_ASM
/**
 * Sets the list node's previous node (mpPrev) to @p prev.
 *
 * @param node  the cListNode
 * @param prev  the new previous node
 */
extern "C" void cListNode_setPrev(int *node, int prev) {
    *node = prev;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cListNode_setNext);
#ifdef SKIP_ASM
/**
 * Sets the list node's next node (mpNext) to @p next.
 *
 * @param next  the new next node
 */
void cListNode::setNext(cListNode* next)
{
    mpNext = next;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cListNode_destroyListNode);
#ifdef SKIP_ASM
/**
 * Unlinks the node from its list (cListNode_removeFromList).
 */
void cListNode::destroyListNode()
{
    cListNode_removeFromList(this);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cList__cList);
#ifdef SKIP_ASM
extern "C" void* cList_destroyList(void*);
extern void* cList_vtbl[];
extern void* cListNode_vtbl[];

/**
 * Destroys a list: restores cList's vtable, destroys its nodes, then unlinks its end and start sentinel
 * nodes.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cList__cList(cList* self, int flags)
{
#if RETAIL_VTABLES
    VPTR_OF(cList, self) = cList_vtbl;
    cList_destroyList(self);
    VPTR_OF(cListNode, &self->mEnd) = cListNode_vtbl;
    self->mEnd.destroyListNode();
    VPTR_OF(cListNode, &self->mStart) = cListNode_vtbl;
    ((cListNode*)self)->destroyListNode();
#else
    self->cList::~cList();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_cUIThing1);
#ifdef SKIP_ASM
extern "C" tAttrThing* __10tAttrThing(tAttrThing* f);
extern void* cUIThing_vtbl[];

/**
 * Constructs a bare cUIThing: links the node to itself (mpPrev = mpNext = this), stores cUIThing_vtbl and constructs
 * the tAttrThing word mAttr with tAttrThing::tAttrThing; no other member is set.
 *
 * Unlike cUIThing_cUIThing it takes no screen or parent. Nothing in retail calls it.
 *
 * @return the object
 */
#if RETAIL_VTABLES
void* cUIThing::cUIThing1()
{
    mpNext = (cListNode*)this;
    mpPrev = (cListNode*)this;
    VPTR_OF(cListNode, this) = cUIThing_vtbl;
    __10tAttrThing(&mAttr);
    return ((char*)this);
}
#else
/**
 * Constructs a bare cUIThing: the list node linked to itself (cListNode::cListNode) and the tAttrThing word mAttr; no
 * other member is set. Unlike cUIThing::cUIThing(pScreen, pParent) it takes no screen or parent. Nothing calls it.
 */
cUIThing::cUIThing()
{
}
#endif /* RETAIL_VTABLES */
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isPlayingAnimation);
#ifdef SKIP_ASM
/**
 * Returns whether the UI thing has an animation attached (mpAnim is not null).
 *
 * @return true when mpAnim is set, else false
 */
bool cUIThing::isPlayingAnimation()
{
    return mpAnim != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getAnimation);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's current animation (mpAnim).
 *
 * @return mpAnim
 */
cUIAnimation* cUIThing::getAnimation()
{
    return mpAnim;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isHorizontal);
#ifdef SKIP_ASM
/**
 * Returns whether the UI thing is horizontal: 1 when the orientation bit (mAttr bit 0) is clear.
 *
 * @return 1 for horizontal, 0 for vertical
 */
bool cUIThing::isHorizontal()
{
    return mAttr.mOrientation == kORIENTATION_HORIZONTAL;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isVertical);
#ifdef SKIP_ASM
/**
 * Returns whether the UI thing is vertical: the orientation bit (mAttr bit 0).
 *
 * @return 1 for vertical, 0 for horizontal
 */
bool cUIThing::isVertical()
{
    return mAttr.mOrientation == kORIENTATION_VERTICAL;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isActive);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's active flag (mAttr bit 1).
 *
 * @return 1 when active, else 0
 */
bool cUIThing::isActive()
{
    return mAttr.mActive;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isCached);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's cached flag (mAttr bit 2).
 *
 * @return 1 when cached, else 0
 */
bool cUIThing::isCached()
{
    return mAttr.mCached;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isEnabled);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's enabled flag (mAttr bit 3).
 *
 * @return 1 when enabled, else 0
 */
bool cUIThing::isEnabled()
{
    return mAttr.mEnabled;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isFocused);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's focused flag (mAttr bit 4).
 *
 * @return 1 when focused, else 0
 */
bool cUIThing::isFocused()
{
    return mAttr.mFocused;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isStatic);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's static flag (mAttr bit 5).
 *
 * @return 1 when static, else 0
 */
bool cUIThing::isStatic()
{
    return mAttr.mStatic;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isVisible);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's visible flag (mAttr bit 6).
 *
 * @return 1 when visible, else 0
 */
bool cUIThing::isVisible()
{
    return mAttr.mVisible;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_isWrap);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's wrap flag (mAttr bit 7).
 *
 * @return 1 when wrapping is on, else 0
 */
bool cUIThing::isWrap()
{
    return mAttr.mWrap;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setActive);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as active or not.
 *
 * Sets mActive, bit 1 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setActive(int enable)
{
    mAttr.mActive = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setCached);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as cached or not.
 *
 * Sets mCached, bit 2 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setCached(int enable)
{
    mAttr.mCached = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setEnabled);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as enabled or not.
 *
 * Sets mEnabled, bit 3 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setEnabled(int enable)
{
    mAttr.mEnabled = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setFocus);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as focused or not.
 *
 * Sets mFocused, bit 4 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setFocus(int enable)
{
    mAttr.mFocused = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setStatic);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as static or not.
 *
 * Sets mStatic, bit 5 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setStatic(int enable)
{
    mAttr.mStatic = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setVisible);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as visible or not.
 *
 * Sets mVisible, bit 6 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setVisible(int enable)
{
    mAttr.mVisible = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setWrap);
#ifdef SKIP_ASM
/**
 * Sets the wrap flag (mWrap, bit 7 of mAttr).
 *
 * @param enable  non-zero to wrap
 */
void cUIThing::setWrap(int enable)
{
    mAttr.mWrap = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getMiscData);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's caller-defined data word (mMiscData).
 *
 * @return mMiscData
 */
int cUIThing::getMiscData()
{
    return (mMiscData);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_setMiscData);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's caller-defined data word (mMiscData) to @p miscData.
 *
 * @param uiThing  the cUIThing
 * @param miscData  the value to store
 */
extern "C" void cUIThing_setMiscData(cUIThing* uiThing, int miscData) {
    uiThing->mMiscData = miscData;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_setOrientation);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's orientation bit (mAttr bit 0) to the low bit of @p orientation (0 horizontal, 1 vertical).
 *
 * @param orientation  0 for horizontal, 1 for vertical
 */
void cUIThing::setOrientation(int orientation)
{
    mAttr.mOrientation = orientation;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setColour);
#ifdef SKIP_ASM

/**
 * Sets the UI thing's colour by copying a 16-byte tARGB value into mColour.
 *
 * @param in  colour to copy
 */
void cUIThing::setColour(const tARGB& in)
{
    mColour = in;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_getColour);
#ifdef SKIP_ASM
/**
 * Returns the address of the UI thing's colour (mColour).
 *
 * @param uiThing  the cUIThing (as an address)
 * @return a pointer to mColour
 */
extern "C" int cUIThing_getColour(int uiThing) {
    return uiThing + 0x1C;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getColour1);
#ifdef SKIP_ASM
/**
 * Copies the UI thing's colour (mColour) into @p out.
 *
 * @param out  receives the colour (a, r, g, b)
 */
void cUIThing::getColour1(tARGB* out)
{
    *out = *(&mColour);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_setRadAngle);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's rotation in radians (mAngle.z) to @p fparg0.
 *
 * @param fparg0  the angle in radians
 */
void cUIThing::setRadAngle(float fparg0)
{
    mAngle.z = fparg0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getRadAngle);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's rotation in radians (mAngle.z).
 *
 * @return mAngle.z
 */
float cUIThing::getRadAngle()
{
    return (mAngle.z);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getDrawLayer);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's draw layer (mAttr bits 8-12, 0..31).
 *
 * @param uiThing  the cUIThing
 * @return the draw layer
 */
extern "C" int cUIThing_getDrawLayer(cUIThing* uiThing) {
    return uiThing->mAttr.mLayer;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_setDrawLayer);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's draw layer (mAttr bits 8-12) to the low 5 bits of @p layer.
 *
 * @param uiThing  the cUIThing
 * @param layer  the draw layer (0..31)
 */
extern "C" void cUIThing_setDrawLayer(cUIThing* uiThing, int layer) {
    uiThing->mAttr.mLayer = layer;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_setPivot);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's pivot (mAttr bits 13-18) to the low 6 bits of @p pivot.
 *
 * @param pivot  the pivot code (0..63; tAttrThing::tAttrThing starts it at 9)
 */
void cUIThing::setPivot(int pivot)
{
    mAttr.mPivot = pivot;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getPivot);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's pivot (mAttr bits 13-18, 0..63).
 *
 * @return the pivot code
 */
int cUIThing::getPivot()
{
    return mAttr.mPivot;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_setHashName);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's hash name (mHashName) to @p hashName.
 *
 * @param hashName  the hashed name
 */
void cUIThing::setHashName(int hashName)
{
    mHashName = hashName;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getHashName);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's hash name (mHashName).
 *
 * @return mHashName
 */
int cUIThing::getHashName()
{
    return (mHashName);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_onInput__FPv);
#ifdef SKIP_ASM
/**
 * Does no input handling for a UI thing and reports the input as not handled.
 *
 * @return always 0
 */
bool cUIThing::onInput(const cUIInput*)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_updateLocale__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cUIThing's updateLocale has an empty body.
 */
void cUIThing::updateLocale()
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_render2D__FPv);
#ifdef SKIP_ASM
/**
 * Draws nothing: cUIThing's render2D has an empty body.
 */
void cUIThing::render2D(float, float)
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_render3D__FPv);
#ifdef SKIP_ASM
/**
 * Draws nothing: cUIThing's render3D has an empty body.
 */
void cUIThing::render3D(cUIRenderContext*)
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setParent);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's parent (mpParent, at +0x40) to @p parent.
 *
 * @param parent  the new parent thing
 */
void cUIThing::setParent(cUIThing* parent)
{
    mpParent = parent;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getParent);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's parent (mpParent).
 *
 * @return mpParent
 */
cUIThing* cUIThing::getParent()
{
    return mpParent;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getPosition);
#ifdef SKIP_ASM
/**
 * Copies mPosition into @p out.
 *
 * @param out  receives the position
 */
void cUIThing::getPosition(t3Vector* out)
{
    *out = *(&mPosition);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_setPosition);
#ifdef SKIP_ASM
/**
 * Sets mPosition from @p out.
 *
 * @param out  the new position (read, despite its name; On Tour vec)
 */
void cUIThing::setPosition(t3Vector* out)
{
    *(&mPosition) = *out;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getScale);
#ifdef SKIP_ASM
/**
 * Copies mScale into @p out.
 *
 * @param out  receives the scale
 */
void cUIThing::getScale(t3Vector* out)
{
    *out = *(&mScale);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_setScale);
#ifdef SKIP_ASM
/**
 * Sets mScale from @p out.
 *
 * @param out  the new scale (read, despite its name; On Tour vec)
 */
void cUIThing::setScale(t3Vector* out)
{
    *(&mScale) = *out;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIThing_getScreen);
#ifdef SKIP_ASM
/**
 * Returns the screen the UI thing belongs to (mpScreen).
 *
 * @return mpScreen
 */
cUIScreen* cUIThing::getScreen()
{
    return mpScreen;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_getSize);
#ifdef SKIP_ASM

/**
 * Copies the UI thing's size (mSize) into a caller-supplied vector.
 *
 * @param out  receives the size
 */
void cUIThing::getSize(t3Vector*out)
{
    *out = *(&mSize);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIThing_setSize);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's size by copying a vector into mSize.
 *
 * @param size  new size
 */
void cUIThing::setSize(const t3Vector& size)
{
    mSize = size;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cListOpOnInput__cListOpOnInput);
#ifdef SKIP_ASM
void operator_delete(int* ptr);

extern void* cListOperator_vtbl[];

/**
 * Destroys an on-input list operator: restores the base cListOperator vtable, then frees the object when asked
 * to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cListOpOnInput__cListOpOnInput(cListOpOnInput* self, int flags)
{
#if RETAIL_VTABLES
    *(void***)self = cListOperator_vtbl;
#else
    self->cListOpOnInput::~cListOpOnInput();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cListOpOnInput_onListNode);
#ifdef SKIP_ASM

/**
 * Offers the operator's controller input to one list node.
 *
 * Calls the node's onInput with the operator's input (mpInput).
 *
 * @param pNode  list node (a UI thing) to try
 * @return @p pNode when it handled the input, 0 otherwise
 */
void* cListOpOnInput::onListNode(cListNode* pNode)
{
    if (!static_cast<cUIThing*>(pNode)->onInput(mpInput)) {
        return 0;
    }
    return pNode;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cListOpSetFocus__cListOpSetFocus);
#ifdef SKIP_ASM
void operator_delete(int* ptr);

extern void* cListOperator_vtbl[];

/**
 * Destroys a set-focus list operator: restores the base cListOperator vtable, then frees the object when asked
 * to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cListOpSetFocus__cListOpSetFocus(cListOpSetFocus* self, int flags)
{
#if RETAIL_VTABLES
    *(void***)self = cListOperator_vtbl;
#else
    self->cListOpSetFocus::~cListOpSetFocus();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cListOpSetFocus_onListNode);
#ifdef SKIP_ASM
/**
 * List operator callback that sets the focus state of one UI node.
 *
 * Calls the node's setFocus with the operator's state (mbState).
 *
 * @param pNode  the node visited (a UI thing)
 * @return 0, so the traversal continues to every node
 */
void* cListOpSetFocus::onListNode(cListNode* pNode)
{
    static_cast<cUIThing*>(pNode)->setFocus(mbState);
    return 0;
}
#endif

extern void* cUIIcon_vtbl[];
extern "C" void* cUIThing__cUIThing(void*) __asm__("_$_8cUIThing");

//100%
INCLUDE_ASM("ui/uivector", cUISoundInterface__cUISoundInterface1);
#ifdef SKIP_ASM
void operator_delete(int* ptr);

extern void* cUISoundInterface_vtbl[];

/**
 * Destroys a UI sound interface: puts back the base sound-interface vtable cUISoundInterface_vtbl and frees the object with
 * operator_delete when bit 0 of @p flags is set.
 *
 * The same code as cUISoundInterface__cUISoundInterface (fe/fepopupmisc), which cUISoundInterface_vtbl's slot points to; nothing in
 * retail references this copy.
 *
 * @param flags  bit 0 set to free the memory
 */
extern "C" void cUISoundInterface__cUISoundInterface1(cUISoundInterface* self, int flags)
{
#if RETAIL_VTABLES
    *(void***)self = cUISoundInterface_vtbl;
#else
    self->cUISoundInterface::~cUISoundInterface();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUISoundInterface_playSound1);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function: the base UI sound interface's play-sound method, a copy of
 * cUISoundInterface_playSound__FPv). Nothing in retail references this copy.
 */
extern "C" void cUISoundInterface_playSound1(void) {

}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUISoundInterface_soundInitialize1);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function: the base UI sound interface's initialise method, a copy of
 * cUISoundInterface_soundInitialize__FPv). Nothing in retail references this copy.
 */
extern "C" void cUISoundInterface_soundInitialize1(void) {

}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUISoundInterface_soundShutdown1);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function: the base UI sound interface's shutdown method, a copy of
 * cUISoundInterface_soundShutdown__FPv). Nothing in retail references this copy.
 */
extern "C" void cUISoundInterface_soundShutdown1(void) {

}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_cUIIcon1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern "C" void* tAttrIcon_tAttrIcon1(void* p);
extern void* cUIIcon_vtbl[];

/**
 * Constructs a cUIIcon with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIIcon_vtbl and constructs
 * the tAttrIcon word mAttrIcon (+0x74) with tAttrIcon_tAttrIcon1.
 *
 * Unlike cUIIcon_cUIIcon it leaves mTextureID and mpTextureElem unset. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUIIcon::cUIIcon1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUIIcon_vtbl;
    tAttrIcon_tAttrIcon1(&mAttrIcon);
    return ((char*)this);
#else
    return new (this) cUIIcon;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUIIcon, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0), then
 * the attribute word (tAttrIcon_tAttrIcon1); the texture is left unset. Nothing calls it.
 */
cUIIcon::cUIIcon() : cUIThing(0, 0)
{
    tAttrIcon_tAttrIcon1(&mAttrIcon);
}
#endif /* !RETAIL_VTABLES */
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_cUIIcon);
#ifdef SKIP_ASM
extern "C" void* tAttrIcon_tAttrIcon1(void* p);

/**
 * Constructs a UI icon: the cUIThing constructor (cUIThing_cUIThing) with the screen and parent, cUIIcon_vtbl, the
 * icon attributes at +0x74 (tAttrIcon_tAttrIcon1), mTextureID -1 and mpTextureElem 0.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUIIcon::cUIIcon(cUIScreen* pScreen, cUIThing* pParent) : cUIThing(pScreen, pParent)
{
    tAttrIcon_tAttrIcon1(&mAttrIcon);
    mTextureID = -1;
    mpTextureElem = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", _$_7cUIIcon);
#ifdef SKIP_ASM
/**
 * Destroys an icon widget; it owns nothing of its own, so its cUIThing part does the work and frees it when asked.
 */
cUIIcon::~cUIIcon()
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIIcon_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of an icon.
 *
 * @return always 0x11 (groups return 0x10, menus 0x13)
 */
char cUIIcon::getType()
{
    return 17;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", tAttrIcon_tAttrIcon);
#ifdef SKIP_ASM
/**
 * Clears the low four bits (mIconTiled, mIconFlip, mIconRotate) of a cUIIcon's tAttrIcon byte and returns it: the
 * tAttrIcon constructor.
 *
 * cUIIcon's constructors use tAttrIcon_tAttrIcon1 for the same job; nothing in retail calls this copy.
 *
 * @param attr  the tAttrIcon (cUIIcon + 0x74)
 * @return @p attr
 */
extern "C" unsigned char *tAttrIcon_tAttrIcon(unsigned char *attr) {
    *attr &= 0xF0;
    return attr;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_isTiled);
#ifdef SKIP_ASM
/**
 * Returns whether the icon is drawn tiled (mAttrIcon bit 0, mIconTiled).
 *
 * @return 1 when tiled, else 0
 */
bool cUIIcon::isTiled()
{
    return mAttrIcon.mIconTiled;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_setTiled);
#ifdef SKIP_ASM
/**
 * Sets the icon's tiled flag (mAttrIcon bit 0, mIconTiled) to @p tiled != 0.
 *
 * @param tiled  non-zero to draw the texture tiled
 */
void cUIIcon::setTiled(int tiled)
{
    mAttrIcon.mIconTiled = tiled != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_isIconFlip);
#ifdef SKIP_ASM
/**
 * Returns the icon's flip flag (mAttrIcon bit 1, mIconFlip).
 *
 * @return 1 when flipped, else 0
 */
bool cUIIcon::isIconFlip()
{
    return mAttrIcon.mIconFlip;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_setIconFlip);
#ifdef SKIP_ASM
/**
 * Sets the icon's flip flag (mAttrIcon bit 1, mIconFlip) to the low bit of @p enable.
 *
 * @param enable  1 to flip the icon, 0 not to
 */
void cUIIcon::setIconFlip(int enable)
{
    mAttrIcon.mIconFlip = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_isIconRotate);
#ifdef SKIP_ASM
/**
 * Returns whether the icon is drawn rotated: whether its 2-bit rotate field (mAttrIcon bits 2-3, mIconRotate) is
 * non-zero.
 *
 * @return true when rotated, else false
 */
bool cUIIcon::isIconRotate()
{
    return mAttrIcon.mIconRotate != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_setIconRotate);
#ifdef SKIP_ASM
/**
 * Sets the icon's rotate field (mAttrIcon bits 2-3, mIconRotate) to 1 when @p enable is non-zero, else to 0 (the field
 * is written through a bool bitfield, so the value 2 is never stored).
 *
 * @param enable  non-zero to draw the icon rotated
 */
void cUIIcon::setIconRotate(int enable)
{
    mAttrIcon.mIconRotate = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_getElement);
#ifdef SKIP_ASM
/**
 * Returns the icon's texture element (mpTextureElem; null when the icon draws by texture id).
 *
 * @return mpTextureElem
 */
const cTextureElement* cUIIcon::getElement()
{
    return mpTextureElem;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_setElement);
#ifdef SKIP_ASM
/**
 * Makes the icon draw the texture element @p textureElem: stores it in mpTextureElem and sets mTextureID to -1.
 *
 * @param textureElem  the cTextureElement to draw
 */
void cUIIcon::setElement(const cTextureElement* textureElem)
{
    mpTextureElem = textureElem;
    mTextureID = -1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_getTexture);
#ifdef SKIP_ASM
/**
 * Returns the icon's texture id (mTextureID; -1 when it draws a texture element instead).
 *
 * @return mTextureID
 */
int cUIIcon::getTexture()
{
    return (mTextureID);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_setTexture);
#ifdef SKIP_ASM
/**
 * Makes the icon draw texture @p textureId: stores it in mTextureID and clears mpTextureElem.
 *
 * @param textureId  the texture id
 */
void cUIIcon::setTexture(int textureId)
{
    mTextureID = textureId;
    mpTextureElem = 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_getTileUV);
#ifdef SKIP_ASM
/**
 * Returns the icon's tile counts (mTileUV, two floats: repeats across and down).
 *
 * @return the tile counts (u, v)
 */
t2Vector cUIIcon::getTileUV()
{
    return mTileUV;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_setTileUV);
#ifdef SKIP_ASM
/**
 * Sets the icon's tile counts (mTileUV) from @p uv (repeats across, repeats down).
 *
 * @param uv  the new tile counts (u, v)
 */
void cUIIcon::setTileUV(t2Vector uv)
{
    mTileUV = uv;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIIcon_setTileUV1);
#ifdef SKIP_ASM
/**
 * Sets the icon's tile counts (mTileUV) to @p x across and @p y down.
 *
 * @param x  how many times the texture repeats across
 * @param y  how many times the texture repeats down
 */
void cUIIcon::setTileUV(float x, float y)
{
    t2Vector tileUv;
    tileUv.x = x;
    tileUv.y = y;
    mTileUV = tileUv;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIGroup_cUIGroup1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern "C" void* cList_cList(void* p);
extern void* cUIGroup_vtbl[];

/**
 * Constructs a cUIGroup with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIGroup_vtbl and
 * constructs the child list mList (+0x74) with cList_cList.
 *
 * Nothing in retail calls it; cUIScreen_createObjectByStruct uses cUIGroup_cUIGroup.
 *
 * @return the object
 */
void* cUIGroup::cUIGroup1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUIGroup_vtbl;
    cList_cList(&mList);
    return ((char*)this);
#else
    return new (this) cUIGroup;
#endif /* RETAIL_VTABLES */
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIGroup_cUIGroup);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cUIThing_cUIThing_self(void* self) __asm__("cUIThing_cUIThing");
extern "C" void* cList_cList(void* p);
extern void* cUIGroup_vtbl[];

/**
 * Constructs a UI group: the cUIThing constructor (cUIThing_cUIThing; the screen and parent pass through in $a1 / $a2),
 * cUIGroup_vtbl and its child list at +0x74 (cList::cList).
 *
 * @return @p self
 */
#if RETAIL_VTABLES
extern "C" void* cUIGroup_cUIGroup(cUIGroup* self)
{
    cUIThing_cUIThing_self(((char*)self));
    VPTR_OF(cListNode, self) = cUIGroup_vtbl;
    cList_cList(&self->mList);
    return ((char*)self);
}
#else
/**
 * Builds a group in @p self with cUIGroup's inline constructor (retail's out-of-line copy of it, whose screen and
 * parent arguments pass straight through to cUIThing's constructor).
 *
 * @param pScreen  the screen that owns the group
 * @param pParent  the parent widget, or 0
 * @return @p self
 */
extern "C" void* cUIGroup_cUIGroup(cUIGroup* self, cUIScreen* pScreen, cUIThing* pParent)
{
    return new (self) cUIGroup(pScreen, pParent);
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIGroup__cUIGroup);
#ifdef SKIP_ASM
extern void* cUIGroup_vtbl[];
extern void* cList_vtbl[];
extern void* cListNode_vtbl[];
// PORT: called here for its side effect only; declared void so the scheduling matches.
extern "C" void cList_destroyList_v(void* p) __asm__("cList_destroyList");
extern "C" void cListNode_destroyListNode(cListNode* p);
// PORT: the unit declares cUIThing__cUIThing with one argument; the dtor chain passes the delete flag too.
extern "C" void cUIThing__cUIThing_2(void* self, int flag) __asm__("_$_8cUIThing");

/**
 * Destroys a UI group: destroys its child list (+0x74) and the list's sentinel nodes, then the cUIThing part.
 *
 * @param flag  g++ destructor flags, passed to cUIThing's destructor (bit 0 frees the object)
 */
extern "C" void cUIGroup__cUIGroup(cUIGroup* self, int flag)
{
#if RETAIL_VTABLES
    VPTR_OF(cListNode, self) = cUIGroup_vtbl;
    VPTR_OF(cList, &self->mList) = cList_vtbl;
    cList_destroyList_v(&self->mList);
    VPTR_OF(cListNode, &self->mList.mEnd) = cListNode_vtbl;
    self->mList.mEnd.destroyListNode();
    VPTR_OF(cListNode, &self->mList.mStart) = cListNode_vtbl;
    cListNode_destroyListNode((cListNode*)(&self->mList));
    cUIThing__cUIThing_2(((char*)self), flag);
#else
    self->cUIGroup::~cUIGroup();
    if (flag & 1) {
        operator_delete((int*)self);
    }
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIGroup_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a group.
 *
 * @return always 0x10 (vectors return 0x18)
 */
char cUIGroup::getType()
{
    return 0x10;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIGroup_first);
#ifdef SKIP_ASM
extern "C" void cList_first__FP5cList(int);

/**
 * Returns the group's first child: cList_first__FP5cList on its child list mList (+0x74), whose result is passed back.
 *
 * @param group  the cUIGroup (as an address)
 */
extern "C" void cUIGroup_first(int group) {
    cList_first__FP5cList(group + 116);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIGroup_last);
#ifdef SKIP_ASM
extern "C" void cList_last(int);

/**
 * Returns the group's last child: cList_last (the list's last node) on its child list mList (+0x74), whose result is
 * passed back.
 *
 * @param group  the cUIGroup (as an address)
 */
extern "C" void cUIGroup_last(int group) {
    cList_last(group + 116);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIGroup_getByIndex);
#ifdef SKIP_ASM
extern "C" void cList_getByIndex(int);

/**
 * Returns the group's child at an index: cList_getByIndex on its child list mList (+0x74). The index the caller passes
 * in the second argument register goes through untouched, and the list's result is passed back.
 *
 * @param group  the cUIGroup (as an address)
 */
extern "C" void cUIGroup_getByIndex(int group) {
    cList_getByIndex(group + 116);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIGroup_addToFront);
#ifdef SKIP_ASM
extern "C" void cList_addToFront__FP5cListP9cListNode(int);

/**
 * Links a node at the front of the group's child list: cList_addToFront__FP5cListP9cListNode on mList (+0x74), with the
 * node the caller passes in the second argument register going through untouched.
 *
 * @param group  the cUIGroup (as an address)
 */
extern "C" void cUIGroup_addToFront(int group) {
    cList_addToFront__FP5cListP9cListNode(group + 116);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIGroup_addToEnd);
#ifdef SKIP_ASM
extern "C" void cList_addToEnd__FP5cListP9cListNode(int);

/**
 * Links a node at the end of the group's child list: cList_addToEnd__FP5cListP9cListNode on mList (+0x74), with the
 * node the caller passes in the second argument register going through untouched.
 *
 * @param group  the cUIGroup (as an address)
 */
extern "C" void cUIGroup_addToEnd(int group) {
    cList_addToEnd__FP5cListP9cListNode(group + 116);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIGroup_traverseFlat);
#ifdef SKIP_ASM
/**
 * Applies a list operator to the group itself, without visiting its children.
 *
 * Returns the operator's onListNode for the group, the same as cListNode's own traverseFlat.
 *
 * @param pOperator  the list operator (On Tour: pOperator)
 * @return the operator's onListNode result
 */
void* cUIGroup::traverseFlat(cListOperator* pOperator)
{
    return pOperator->onListNode(this);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIGroup_traverseRecurse);
#ifdef SKIP_ASM
/**
 * Runs a list operator on a UI group and then, recursively, on its children.
 *
 * Stops at the group itself when the operator's onListNode returns nonzero; otherwise traverses the child list
 * (mList) with cList::traverseRecurse.
 *
 * @param pOperator  the list operator (On Tour cListOperator*)
 * @return the node the operator stopped at, or 0 if none
 */
void* cUIGroup::traverseRecurse(cListOperator* pOperator)
{
    if (pOperator->onListNode(this) != 0) {
        return ((void*)this);
    }
    return mList.traverseRecurse(pOperator);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIMenu_cUIMenu);
#ifdef SKIP_ASM

/**
 * Constructs an empty menu.
 *
 * Runs the cUIGroup constructor (inline: the cUIThing constructor cUIThing_cUIThing with the screen and parent,
 * cUIGroup_vtbl, the item list at +0x74), then stores cUIMenu_vtbl, constructs mAttrMenu (tAttrMenu::tAttrMenu), sets
 * mStoredIndex 0xFF and clears mScrollItemCurrent, mScrollItemNum, mScrollItemNumVisible, mScrollItemOffset,
 * mpScrollBar and mpSelected.
 *
 * @param pScreen  the screen that owns the menu (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUIMenu::cUIMenu(cUIScreen* pScreen, cUIThing* pParent) : cUIGroup(pScreen, pParent)
{
    mStoredIndex = 0xFF;
    mScrollItemCurrent = 0;
    mScrollItemNum = 0;
    mScrollItemNumVisible = 0;
    mScrollItemOffset = 0;
    mpScrollBar = 0;
    mpSelected = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIMenu__cUIMenu);
#ifdef SKIP_ASM
extern void* cUIGroup_vtbl[];
extern void* cList_vtbl[];
extern void* cListNode_vtbl[];
// PORT: called here for its side effect only; declared void so the scheduling matches.
extern "C" void cList_destroyList_v(void* p) __asm__("cList_destroyList");
extern "C" void cListNode_destroyListNode(cListNode* p);
// PORT: the unit declares cUIThing__cUIThing with one argument; the dtor chain passes the delete flag too.
extern "C" void cUIThing__cUIThing_2(void* self, int flag) __asm__("_$_8cUIThing");

/**
 * Destroys a UI menu: the cUIGroup destructor's work, with cUIGroup's vtable stored.
 *
 * cUIMenu has nothing of its own to destroy, so this is cUIGroup__cUIGroup inlined.
 *
 * @param flag  g++ destructor flags, passed to cUIThing's destructor (bit 0 frees the object)
 */
extern "C" void cUIMenu__cUIMenu(cUIMenu* self, int flag)
{
#if RETAIL_VTABLES
    VPTR_OF(cListNode, self) = cUIGroup_vtbl;
    VPTR_OF(cList, &self->mList) = cList_vtbl;
    cList_destroyList_v(&self->mList);
    VPTR_OF(cListNode, &self->mList.mEnd) = cListNode_vtbl;
    self->mList.mEnd.destroyListNode();
    VPTR_OF(cListNode, &self->mList.mStart) = cListNode_vtbl;
    cListNode_destroyListNode((cListNode*)(&self->mList));
    cUIThing__cUIThing_2(((char*)self), flag);
#else
    self->cUIMenu::~cUIMenu();
    if (flag & 1) {
        operator_delete((int*)self);
    }
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIMenu_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a menu.
 *
 * @return always 0x13 (icons return 0x11, pairs 0x15)
 */
char cUIMenu::getType()
{
    return 19;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", __9tAttrMenu);
#ifdef SKIP_ASM
/**
 * Clears the low four bits of a cUIMenu's tAttrMenu byte (mCreateThread, mFlipInput, mScrollMenu, mDisableDirSound) and
 * returns it: the tAttrMenu constructor, run on cUIMenu + 0x90.
 */
tAttrMenu::tAttrMenu()
{
    *(unsigned char*)this &= 0xf0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIMenu_isFlipInput);
#ifdef SKIP_ASM
/**
 * Returns the menu's flip-input flag (mAttrMenu bit 1, mFlipInput).
 *
 * @return 1 when input is flipped, else 0
 */
bool cUIMenu::isFlipInput()
{
    return mAttrMenu.mFlipInput;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_setFlipInput);
#ifdef SKIP_ASM
/**
 * Sets the menu's flip-input flag (mAttrMenu bit 1, mFlipInput) to the low bit of @p enable.
 *
 * @param enable  1 to flip the menu's input directions, 0 not to
 */
void cUIMenu::setFlipInput(int enable)
{
    mAttrMenu.mFlipInput = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_isDisableDirSound);
#ifdef SKIP_ASM
/**
 * Returns the menu's disable-direction-sound flag (mAttrMenu bit 3, mDisableDirSound): when set the menu stays silent
 * as the selection moves.
 *
 * @return 1 when the direction sound is off, else 0
 */
bool cUIMenu::isDisableDirSound()
{
    return mAttrMenu.mDisableDirSound;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_setDisableDirSound);
#ifdef SKIP_ASM
/**
 * Stores bit 0 of @p enable in mAttrMenu.mDisableDirSound (no sound when the selection moves).
 *
 * @param enable  nonzero (odd) to silence direction changes (On Tour bool a)
 */
void cUIMenu::setDisableDirSound(int enable)
{
    mAttrMenu.mDisableDirSound = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_isCreateThead);
#ifdef SKIP_ASM
/**
 * Returns the menu's create-thread flag (mAttrMenu bit 0, mCreateThread), which cUIMenu_onInputChangeItem passes on to
 * cUIMenu_setSelected.
 *
 * @return 1 when set, else 0
 */
bool cUIMenu::isCreateThead()
{
    return mAttrMenu.mCreateThread;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_setCreateThread);
#ifdef SKIP_ASM
/**
 * Sets the menu's create-thread flag (mAttrMenu bit 0, mCreateThread) to @p createThread != 0.
 *
 * @param createThread  non-zero to set the flag
 */
void cUIMenu::setCreateThread(int createThread)
{
    mAttrMenu.mCreateThread = createThread != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_getScrollIndex);
#ifdef SKIP_ASM
/**
 * Returns the menu's current item index (mScrollItemCurrent).
 *
 * @return mScrollItemCurrent
 */
unsigned char cUIMenu::getScrollIndex()
{
    return (mScrollItemCurrent);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_getScrollOffset);
#ifdef SKIP_ASM
/**
 * Returns the menu's scroll offset (mScrollItemOffset), the first item shown.
 *
 * @return mScrollItemOffset
 */
unsigned char cUIMenu::getScrollOffset()
{
    return (mScrollItemOffset);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_getScrollNum);
#ifdef SKIP_ASM
/**
 * Returns the menu's item count (mScrollItemNum).
 *
 * @return mScrollItemNum
 */
unsigned char cUIMenu::getScrollNum()
{
    return (mScrollItemNum);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_setScrollIndex);
#ifdef SKIP_ASM
/**
 * Sets the menu's current item index (mScrollItemCurrent) to @p scrollItemCurrent, without touching the selection.
 *
 * @param scrollItemCurrent  the new index
 */
void cUIMenu::setScrollIndex(signed char scrollItemCurrent)
{
    mScrollItemCurrent = scrollItemCurrent;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_setScrollNum);
#ifdef SKIP_ASM
/**
 * Sets the menu's item count (mScrollItemNum) to @p scrollItemNum.
 *
 * @param scrollItemNum  the new count
 */
void cUIMenu::setScrollNum(signed char scrollItemNum)
{
    mScrollItemNum = scrollItemNum;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_setScrollOffset);
#ifdef SKIP_ASM
/**
 * Sets the menu's scroll offset (mScrollItemOffset, the first item shown) to @p scrollItemOffset.
 *
 * @param scrollItemOffset  the new offset
 */
void cUIMenu::setScrollOffset(signed char scrollItemOffset)
{
    mScrollItemOffset = scrollItemOffset;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_getSelected);
#ifdef SKIP_ASM
/**
 * Returns the menu's selected item (mpSelected).
 *
 * @return mpSelected
 */
cUIThing* cUIMenu::getSelected()
{
    return mpSelected;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIMenu_getSelectedIndex);
#ifdef SKIP_ASM
/**
 * Returns the menu's selected item index (mScrollItemCurrent, the same byte cUIMenu_getScrollIndex returns).
 *
 * @return mScrollItemCurrent
 */
unsigned char cUIMenu::getSelectedIndex()
{
    return (mScrollItemCurrent);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIPair_cUIPair1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern "C" void* __9tAttrPair(tAttrPair* p);
extern void* cUIPair_vtbl[];

/**
 * Constructs a cUIPair with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIPair_vtbl and constructs
 * mAttrPair (+0x74) with tAttrPair::tAttrPair.
 *
 * Unlike cUIPair_cUIPair it leaves mpEntry / mpWidget unset. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUIPair::cUIPair1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUIPair_vtbl;
    __9tAttrPair(&mAttrPair);
    return ((char*)this);
#else
    return new (this) cUIPair;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUIPair, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0) and the
 * attribute word (tAttrPair's constructor); the entry and widget are left unset. Nothing calls it.
 */
cUIPair::cUIPair() : cUIThing(0, 0)
{
}
#endif /* !RETAIL_VTABLES */
//100%
INCLUDE_ASM("ui/uivector", cUIPair_cUIPair);
#ifdef SKIP_ASM

/**
 * Constructs a UI pair: the cUIThing constructor (cUIThing_cUIThing) with the screen and parent, cUIPair_vtbl, its tAttrPair (tAttrPair::tAttrPair), no entry or widget, and sets mActive (bit 1 of mAttr).
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUIPair::cUIPair(cUIScreen* pScreen, cUIThing* pParent) : cUIThing(pScreen, pParent)
{
    mpEntry = 0;
    mpWidget = 0;
    mAttr.mActive = true;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", _$_7cUIPair);
#ifdef SKIP_ASM
// PORT: the unit declares cUIThing__cUIThing with one parameter; the real body is a
// destructor taking (self, flags). Bound to the same symbol with an asm label.
extern "C" void* cUIThing__cUIThing_dtor(void* self, int flags) __asm__("_$_8cUIThing");

/**
 * Destroys a pair widget: destroys its two halves (destroyPair); the cUIThing part does the rest and frees it when
 * asked.
 */
cUIPair::~cUIPair()
{
    destroyPair();
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIPair_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a pair.
 *
 * @return always 0x15 (menus return 0x13, vectors 0x18)
 */
char cUIPair::getType()
{
    return 21;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", __9tAttrPair);
#ifdef SKIP_ASM
/**
 * Clears the two 6-bit pivot fields of a cUIPair's tAttrPair (mEntryPivot in byte 0, mWidgetPivot in byte 1) and
 * returns it: the tAttrPair constructor, run on cUIPair + 0x74.
 */
tAttrPair::tAttrPair()
{
    mWidgetPivot = 0;
    mEntryPivot = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIPair_getEntry);
#ifdef SKIP_ASM
/**
 * Returns the pair's entry (label) object (mpEntry).
 *
 * @return mpEntry
 */
cUIThing* cUIPair::getEntry()
{
    return mpEntry;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIPair_setEntry);
#ifdef SKIP_ASM

/**
 * Replaces the pair's entry object: destroys the old one through its virtual destructor (slot 1, flags 3) and stores
 * @p obj.
 *
 * @param obj  the new entry (On Tour pWidget)
 */
void cUIPair::setEntry(cUIThing* obj)
{
    cUIThing* old = mpEntry;
    delete old;
    mpEntry = (cUIThing*)obj;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIPair_getWidget);
#ifdef SKIP_ASM
/**
 * Returns the pair's widget (value) object (mpWidget).
 *
 * @return mpWidget
 */
cUIThing* cUIPair::getWidget()
{
    return mpWidget;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIPair_setWidget);
#ifdef SKIP_ASM

/**
 * Replaces the pair's widget object: destroys the old one through its virtual destructor (slot 1, flags 3) and stores
 * @p obj.
 *
 * @param obj  the new widget (On Tour pWidget)
 */
void cUIPair::setWidget(cUIThing* obj)
{
    cUIThing* old = mpWidget;
    delete old;
    mpWidget = (cUIThing*)obj;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIListBox_cUIListBox1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern "C" unsigned char *tAttrListBox_tAttrListBox(unsigned char *arg0);
extern "C" void *__13tListBoxEntry(tListBoxEntry* arg0);
extern void* cUIListBox_vtbl[];

/**
 * Constructs a cUIListBox with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIListBox_vtbl,
 * constructs mAttrListBox (+0x74) with tAttrListBox_tAttrListBox and each of the 32 mpEntries (0x14 bytes from +0x98) with
 * tListBoxEntry::tListBoxEntry.
 *
 * Unlike cUIListBox_cUIListBox it leaves mNumEntries, mCurrentEntry and the colours unset. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUIListBox::cUIListBox1()
{
#if RETAIL_VTABLES
    int i;
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUIListBox_vtbl;
    tAttrListBox_tAttrListBox((unsigned char*)(&mAttrListBox));
    char* entry = (char*)&mpEntries[0];
    for (i = 0x1F; i != -1; i--) {
        __13tListBoxEntry((tListBoxEntry*)entry);
        entry += 0x14;
    }
    return ((char*)this);
#else
    return new (this) cUIListBox;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUIListBox, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0), the
 * attribute word (tAttrListBox_tAttrListBox) and the 32 entries (tListBoxEntry's constructor). Nothing calls it.
 */
cUIListBox::cUIListBox() : cUIThing(0, 0)
{
    tAttrListBox_tAttrListBox((unsigned char*)&mAttrListBox);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("ui/uivector", _$_10cUIListBox);
#ifdef SKIP_ASM
// PORT: the unit declares cUIThing__cUIThing with one parameter; the real body is a
// destructor taking (self, flags). Bound to the same symbol with an asm label.
extern "C" void* cUIThing__cUIThing_dtor(void* self, int flags) __asm__("_$_8cUIThing");

/**
 * Destroys a list box: deletes all its entries (deleteAllEntries); the cUIThing part does the rest and frees it when
 * asked.
 */
cUIListBox::~cUIListBox()
{
    deleteAllEntries();
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIListBox_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a list box object.
 *
 * Virtual slot 22, as for every cUIThing type (cUIIcon_getType returns 0x11).
 *
 * @return always 0x12 (18)
 */
char cUIListBox::getType()
{
    return 18;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIListBox_setFontIndex);
#ifdef SKIP_ASM
/**
 * Sets the list box's font index (mAttrListBox bits 0-1, mFont) to the low two bits of @p font.
 *
 * @param font  the font index (0..3)
 */
void cUIListBox::setFontIndex(int font)
{
    mAttrListBox.mFont = font;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIListBox_hasShadow);
#ifdef SKIP_ASM
/**
 * Returns whether the list box draws its text with a shadow (mAttrListBox bit 2, mShadow).
 *
 * @return 1 when shadowed, else 0
 */
bool cUIListBox::hasShadow()
{
    return mAttrListBox.mShadow;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIListBox_setShadow);
#ifdef SKIP_ASM
/**
 * Sets the shadow flag (mShadow, bit 2 of mAttrListBox).
 *
 * @param enable  non-zero to draw a shadow
 */
void cUIListBox::setShadow(int enable)
{
    mAttrListBox.mShadow = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIListBox_getUseStaticColour);
#ifdef SKIP_ASM
/**
 * Returns whether the list box uses its static colour (mAttrListBox bit 5, mStaticColour).
 *
 * @return 1 when set, else 0
 */
bool cUIListBox::getUseStaticColour()
{
    return mAttrListBox.mStaticColour;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIListBox_setUseStaticColour);
#ifdef SKIP_ASM
/**
 * Sets the static-colour flag (mStaticColour, bit 5 of mAttrListBox).
 *
 * @param enable  non-zero to draw in mStaticColour
 */
void cUIListBox::setUseStaticColour(int enable)
{
    mAttrListBox.mStaticColour = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIListBox_isWrapping);
#ifdef SKIP_ASM
/**
 * Returns whether the list box wraps around at its ends: the cUIThing wrap flag (mAttr bit 7).
 *
 * @return 1 when wrapping, else 0
 */
bool cUIListBox::isWrapping()
{
    return mAttr.mWrap;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIListBox_setWrapping);
#ifdef SKIP_ASM
/**
 * Sets the list box's wrap flag (cUIThing mAttr bit 7) to the low bit of @p enable.
 *
 * @param enable  1 to wrap around at the ends, 0 not to
 */
void cUIListBox::setWrapping(int enable)
{
    mAttr.mWrap = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIListBox_setShadowColour);
#ifdef SKIP_ASM
/**
 * Copies @p in into mShadowColour.
 *
 * @param in  the shadow colour (On Tour pSColour)
 */
void cUIListBox::setShadowColour(tARGB* in)
{
    *(&mShadowColour) = *in;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIListBox_setStaticColour);
#ifdef SKIP_ASM
/**
 * Copies @p in into mStaticColour.
 *
 * @param in  the static colour (On Tour pSColour)
 */
void cUIListBox::setStaticColour(tARGB* in)
{
    *(&mStaticColour) = *in;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIListBox_getCurrentEntryIndex);
#ifdef SKIP_ASM
/**
 * Returns the index of the list box's current entry (mCurrentEntry).
 *
 * @return mCurrentEntry
 */
unsigned char cUIListBox::getCurrentEntryIndex()
{
    return (mCurrentEntry);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIListBox_getNumEntries);
#ifdef SKIP_ASM
/**
 * Returns the number of entries in the list box (mNumEntries).
 *
 * @return mNumEntries
 */
unsigned char cUIListBox::getNumEntries()
{
    return (mNumEntries);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_cUIState2);
#ifdef SKIP_ASM
extern "C" void* cList_cList(void* p);
extern "C" void* __10tAttrState(tAttrState* p);
extern void* cUIState_vtbl[];

/**
 * Constructs a bare cUIState: links the node to itself (mpPrev = mpNext = this), stores the cUIState vtable cUIState_vtbl,
 * constructs the tAttrState word mAttrState with tAttrState::tAttrState (visible, first time, mode 2) and the screen list
 * mScreens with cList_cList.
 *
 * Unlike cUIState_cUIState / cUIState_cUIState1 it sets no engine, parent, controller or user fields. Nothing in retail calls
 * it.
 *
 * @return the object
 */
#if RETAIL_VTABLES
void* cUIState::cUIState2()
{
    mpNext = (cListNode*)this;
    mpPrev = (cListNode*)this;
    VPTR_OF(cListNode, this) = cUIState_vtbl;
    __10tAttrState((tAttrState*)(&mAttrState));
    cList_cList(&mScreens);
    return ((char*)this);
}
#else
/**
 * Constructs a bare cUIState (the symbol cUIState_cUIState2): the list node links to itself, the tAttrState word
 * mAttrState gets tAttrState's constructor (visible, first time, mode 2) and mScreens is an empty list. No engine,
 * parent, controller or user fields are set. Nothing in retail calls it.
 */
cUIState::cUIState()
{
    new (&mAttrState) tAttrState;
}
#endif /* RETAIL_VTABLES */
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setHashName);
#ifdef SKIP_ASM
/**
 * Sets the state's hash name (mHashName, the state id) to @p hashName.
 *
 * @param hashName  the hashed name
 */
void cUIState::setHashName(int hashName)
{
    mHashName = hashName;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getHashName);
#ifdef SKIP_ASM
/**
 * Returns the state's hash name (mHashName, the state id).
 *
 * @return mHashName
 */
int cUIState::getHashName()
{
    return (mHashName);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getEngine);
#ifdef SKIP_ASM
/**
 * Returns the UI engine that owns the state (mpEngine).
 *
 * @return mpEngine
 */
cUIEngine* cUIState::getEngine()
{
    return mpEngine;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setCurrentCtrl);
#ifdef SKIP_ASM
/**
 * Sets the state's current controller (mCurrentCtrl) to @p currentCtrl.
 *
 * @param currentCtrl  the controller index (-1 for none)
 */
void cUIState::setCurrentCtrl(signed char currentCtrl)
{
    mCurrentCtrl = currentCtrl;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getCurrentCtrl);
#ifdef SKIP_ASM
/**
 * Returns the state's current controller (mCurrentCtrl, sign-extended; -1 for none).
 *
 * @return mCurrentCtrl
 */
signed char cUIState::getCurrentCtrl()
{
    return (mCurrentCtrl);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setAllCtrlBits);
#ifdef SKIP_ASM
/**
 * Sets the state's whole controller bit mask (mCtrlBits) to @p ctrlBits.
 *
 * @param ctrlBits  one bit per controller that may drive the state
 */
void cUIState::setAllCtrlBits(signed char ctrlBits)
{
    mCtrlBits = ctrlBits;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getCtrlBitMask);
#ifdef SKIP_ASM
/**
 * Returns the state's controller bit mask (mCtrlBits).
 *
 * @return mCtrlBits
 */
unsigned char cUIState::getCtrlBitMask()
{
    return (mCtrlBits);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getMiscData);
#ifdef SKIP_ASM
/**
 * Returns the state's caller-defined data word (miMiscData).
 *
 * @return miMiscData
 */
int cUIState::getMiscData()
{
    return (miMiscData);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setMiscData);
#ifdef SKIP_ASM
/**
 * Sets the state's caller-defined data word (miMiscData) to @p miscData.
 *
 * @param miscData  the value to store
 */
void cUIState::setMiscData(int miscData)
{
    miMiscData = miscData;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getMode);
#ifdef SKIP_ASM
/**
 * Returns the state's mode (mAttrState bits 8-13, read from byte +0x1D; the constructors start it at 2).
 *
 * @return the mode (0..63)
 */
int cUIState::getMode()
{
    return (*(unsigned char *)((char*)(this) + (0x1D))) & 0x3F;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setMode);
#ifdef SKIP_ASM
/**
 * Sets the state's mode (mAttrState bits 8-13) to the low six bits of @p mode.
 *
 * @param mode  the mode (0..63)
 */
void cUIState::setMode(int mode)
{
    mAttrState = (int) (((mAttrState) & ~0x3F00) | ((mode & 0x3F) << 8));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_isFirstTime);
#ifdef SKIP_ASM
/**
 * Returns the state's first-time flag (mAttrState bit 4).
 *
 * @return 1 when set, else 0
 */
int cUIState::isFirstTime()
{
    return ((int) (mAttrState) >> 4) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setFirstTime);
#ifdef SKIP_ASM
/**
 * Sets the state's first-time flag (mAttrState bit 4) to the low bit of @p firstTime.
 *
 * @param firstTime  1 to set the flag, 0 to clear it
 */
void cUIState::setFirstTime(int firstTime)
{
    mAttrState = (int) (((mAttrState) & ~0x10) | ((firstTime & 1) * 0x10));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_isEnabled);
#ifdef SKIP_ASM
/**
 * Returns the state's enabled flag (mAttrState bit 5).
 *
 * @return 1 when enabled, else 0
 */
int cUIState::isEnabled()
{
    return ((int) (mAttrState) >> 5) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setEnabled);
#ifdef SKIP_ASM
/**
 * Sets the state's enabled flag (mAttrState bit 5) to the low bit of @p enabled.
 *
 * @param enabled  1 to enable the state, 0 to disable it
 */
void cUIState::setEnabled(int enabled)
{
    mAttrState = (int) (((mAttrState) & ~0x20) | ((enabled & 1) << 5));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_isPushCheck);
#ifdef SKIP_ASM
/**
 * Returns the state's push-check flag (mAttrState bit 14).
 *
 * @return 1 when set, else 0
 */
int cUIState::isPushCheck()
{
    return ((int) (mAttrState) >> 0xE) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setPushCheck);
#ifdef SKIP_ASM
/**
 * Sets the state's push-check flag (mAttrState bit 14) to the low bit of @p pushCheck.
 *
 * @param pushCheck  1 to set the flag, 0 to clear it
 */
void cUIState::setPushCheck(int pushCheck)
{
    mAttrState = (int) (((mAttrState) & ~0x4000) | ((pushCheck & 1) << 0xE));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_isPopFloor);
#ifdef SKIP_ASM
/**
 * Returns the state's pop-floor flag (mAttrState bit 15).
 *
 * @return 1 when set, else 0
 */
int cUIState::isPopFloor()
{
    return ((int) (mAttrState) >> 0xF) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setPopFloor);
#ifdef SKIP_ASM
/**
 * Sets the state's pop-floor flag (mAttrState bit 15) to the low bit of @p popFloor.
 *
 * @param popFloor  1 to set the flag, 0 to clear it
 */
void cUIState::setPopFloor(int popFloor)
{
    mAttrState = (int) (((mAttrState) & 0xFFFF7FFF) | ((popFloor & 1) << 0xF));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_isExplicit);
#ifdef SKIP_ASM
/**
 * Returns the state's explicit flag (mAttrState bit 6).
 *
 * @return 1 when set, else 0
 */
int cUIState::isExplicit()
{
    return ((int) (mAttrState) >> 6) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setExplicit);
#ifdef SKIP_ASM
/**
 * Sets the state's explicit flag (mAttrState bit 6) to the low bit of @p isExplicit.
 *
 * @param isExplicit  1 to set the flag, 0 to clear it
 */
void cUIState::setExplicit(int isExplicit)
{
    mAttrState = (int) (((mAttrState) & ~0x40) | ((isExplicit & 1) << 6));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_isPendingDelete);
#ifdef SKIP_ASM
/**
 * Returns the state's pending-delete flag (mAttrState bit 7).
 *
 * @return 1 when set, else 0
 */
int cUIState::isPendingDelete()
{
    int pendingBits = mAttrState >> 7;
    return pendingBits & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setPendingDelete);
#ifdef SKIP_ASM
/**
 * Sets the state's pending-delete flag (mAttrState bit 7) to the low bit of @p pendingDelete.
 *
 * @param pendingDelete  1 to set the flag, 0 to clear it
 */
void cUIState::setPendingDelete(int pendingDelete)
{
    mAttrState = (int) (((mAttrState) & ~0x80) | ((pendingDelete & 1) << 7));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_hasPopup);
#ifdef SKIP_ASM
/**
 * Returns whether the state has a popup open: whether its 2-bit popup count (mAttrState bits 1-2) is non-zero.
 *
 * @return true when the count is non-zero, else false
 */
bool cUIState::hasPopup()
{
    return ((mAttrState) & 6) != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_numPopup);
#ifdef SKIP_ASM
/**
 * Returns the state's popup count (mAttrState bits 1-2, 0..3).
 *
 * @return the popup count
 */
int cUIState::numPopup()
{
    return ((unsigned int) ((unsigned int)mAttrState) >> 1) & 3;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setHasPopup);
#ifdef SKIP_ASM
/**
 * Sets the state's popup count (mAttrState bits 1-2) to the low two bits of @p popupCount.
 *
 * @param popupCount  the count (0..3)
 */
void cUIState::setHasPopup(int popupCount)
{
    mAttrState = (int) (((mAttrState) & ~6) | ((popupCount & 3) * 2));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_incrementPopup);
#ifdef SKIP_ASM
struct sUIVecMode1C {
    unsigned int bit0 : 1;
    unsigned int mode : 2;
};
/**
 * Increments the state's popup count (mHasPopup, the 2-bit field at bits 1-2 of mAttrState). It wraps from 3 to 0.
 */
void cUIState::incrementPopup()
{
    sUIVecMode1C* attr = (sUIVecMode1C*)(&mAttrState);
    attr->mode = attr->mode + 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_decrementPopup);
#ifdef SKIP_ASM
/**
 * Decrements the state's popup count (mHasPopup, bits 1-2 of mAttrState) when it is non-zero.
 */
void cUIState::decrementPopup()
{
    sUIVecMode1C* attr = (sUIVecMode1C*)(&mAttrState);
    if (attr->mode != 0)
        attr->mode = attr->mode - 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_isPopup);
#ifdef SKIP_ASM
/**
 * Returns whether the state is a popup (mAttrState bit 0).
 *
 * @return 1 for a popup, else 0
 */
int cUIState::isPopup()
{
    return (mAttrState) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setPopup);
#ifdef SKIP_ASM
/**
 * Sets the state's popup flag (mAttrState bit 0) to the low bit of @p isPopup.
 *
 * @param isPopup  1 to mark the state as a popup, 0 not to
 */
void cUIState::setPopup(int isPopup)
{
    mAttrState = (int) (((mAttrState) & ~1) | (isPopup & 1));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_isVisible);
#ifdef SKIP_ASM
/**
 * Returns the state's visible flag (mAttrState bit 3).
 *
 * @return 1 when visible, else 0
 */
int cUIState::isVisible()
{
    return ((int) (mAttrState) >> 3) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setVisible);
#ifdef SKIP_ASM
/**
 * Sets the state's visible flag (mAttrState bit 3) to the low bit of @p visible.
 *
 * @param visible  1 to show the state, 0 to hide it
 */
void cUIState::setVisible(int visible)
{
    mAttrState = (int) (((mAttrState) & ~8) | ((visible & 1) * 8));
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onCreateScreen__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base cUIState's create-screen handler (vtable slot 4), which states override to set up their
 * screens.
 */
void cUIState::onCreateScreen()
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onGainTransition__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing for the base UI state's gain transition.
 *
 * @return always 0
 */
bool cUIState::onGainTransition(int)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onInputBegin__FPv);
#ifdef SKIP_ASM
/**
 * Default hook called before input is routed to a state's screens; does not consume it.
 *
 * @return 0 (input not handled)
 */
bool cUIState::onInputBegin(cUIInput*)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Default hook for a state's losing-focus transition; reports nothing to play.
 *
 * @return 0
 */
bool cUIState::onLoseTransition()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Default handler for a state losing focus; does nothing.
 */
void cUIState::onLoseFocus(cUIState*)
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onPreRender2D__FPv);
#ifdef SKIP_ASM
/**
 * Default hook called before a state's screens are drawn; does nothing.
 */
void cUIState::onPreRender2D()
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onScreenEvent__FPv);
#ifdef SKIP_ASM
/**
 * Default handler for an event raised by one of a state's screens; does not handle it.
 *
 * @return 0 (event not handled)
 */
bool cUIState::onScreenEvent(cUIScreen*, unsigned int)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_setParentState);
#ifdef SKIP_ASM
/**
 * Sets the state's parent state (mpParentState) to @p parentState.
 *
 * @param parentState  the new parent state
 */
void cUIState::setParentState(cUIState* parentState)
{
    mpParentState = parentState;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getParentState);
#ifdef SKIP_ASM
/**
 * Returns the state's parent state (mpParentState).
 *
 * @return mpParentState
 */
cUIState* cUIState::getParentState()
{
    return mpParentState;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getScreen);
#ifdef SKIP_ASM
/**
 * Returns the state's screen (mpScreen).
 *
 * @return mpScreen
 */
cUIScreen* cUIState::getScreen()
{
    return mpScreen;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_setUserNum);
#ifdef SKIP_ASM
/**
 * Sets the user (player) number the state belongs to (mUserNum) to @p userNum.
 *
 * @param userNum  the user number (-1 for none)
 */
void cUIState::setUserNum(signed char userNum)
{
    mUserNum = userNum;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIState_getUserNum);
#ifdef SKIP_ASM
/**
 * Returns the user (player) number the state belongs to (mUserNum, sign-extended; -1 for none).
 *
 * @return mUserNum
 */
signed char cUIState::getUserNum()
{
    return (mUserNum);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onPopupEvent__FPv);
#ifdef SKIP_ASM
/**
 * Ignores popup events: the base UI state's onPopupEvent has an empty body.
 */
void cUIState::onPopupEvent(cUIState*, unsigned int)
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onWidgetCreate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base UI state's onWidgetCreate has an empty body.
 */
void cUIState::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onWidgetEvent__FPv);
#ifdef SKIP_ASM
/**
 * Ignores widget events: the base UI state's onWidgetEvent has an empty body.
 */
void cUIState::onWidgetEvent(cUIThing*, unsigned int)
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onWidgetMenu__FPv);
#ifdef SKIP_ASM
/**
 * Default handler for a menu widget event; returns the default result.
 *
 * @return 0x101, the default result
 */
int cUIState::onWidgetMenu(cUIMenu*, unsigned int, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onWidgetPair__FPv);
#ifdef SKIP_ASM
/**
 * Default handler for a pair widget event; returns the default result.
 *
 * @return 0x101, the default result
 */
int cUIState::onWidgetPair(cUIPair*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_onWidgetListBox__FPv);
#ifdef SKIP_ASM
/**
 * Default handler for a list box widget event; returns the default result.
 *
 * @return 0x101, the default result
 */
int cUIState::onWidgetListBox(cUIListBox*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_getData__FPv);
#ifdef SKIP_ASM
/**
 * Returns no data for the base UI state.
 *
 * @return always 0
 */
void* cUIState::getData(int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIState_handleEvent__FPv);
#ifdef SKIP_ASM
/**
 * Handles no event for the base UI state and reports it as not handled.
 *
 * @return always 0
 */
int cUIState::handleEvent(int, void*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", _$_9cUIThread);
#ifdef SKIP_ASM
void operator_delete(int* ptr);
extern "C" void cListNode_destroyListNode(cListNode* self);

extern void* cListNode_vtbl[];

/**
 * Destroys a UI animation thread; it owns nothing, so the cListNode part unlinks it from its screen's list.
 */
cUIThread::~cUIThread()
{
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIScreen_cUIScreen1);
#ifdef SKIP_ASM
extern "C" void* tAttrScreen_tAttrScreen(void* self);
extern "C" void* cList_cList(void* p);
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern void* cUIScreen_vtbl[];

/**
 * Constructs a bare cUIScreen: links the node to itself, stores cUIScreen_vtbl, constructs mAttrScreen
 * (tAttrScreen_tAttrScreen), the thread list mThreads (cList_cList at +0x18) and the root group mRootGroup
 * (cUIThing_cUIThing on +0x40 with no screen or parent, cUIGroup_vtbl at +0x48, its child list at +0xB4).
 *
 * Unlike cUIScreen_cUIScreen it sets no state, buffer or record pointers. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUIScreen::cUIScreen1()
{
#if RETAIL_VTABLES
    mpNext = (cListNode*)this;
    mpPrev = (cListNode*)this;
    VPTR_OF(cListNode, this) = cUIScreen_vtbl;
    tAttrScreen_tAttrScreen(&mAttrScreen);
    cList_cList(&mThreads);
    cUIThing_cUIThing(&mRootGroup, 0, 0);
    VPTR_OF(cListNode, &mRootGroup) = cUIGroup_vtbl;
    cList_cList(&mRootGroup.mList);
    return ((char*)this);
#else
    return new (this) cUIScreen;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUIScreen, the form retail's out-of-line cX1 copy builds: the self-linked list
 * node, the attribute word (tAttrScreen_tAttrScreen), the thread list mThreads and the root group mRootGroup
 * (cUIGroup(0, 0)); the buffers and the state are left unset. Nothing calls it.
 */
cUIScreen::cUIScreen()
{
    tAttrScreen_tAttrScreen(&mAttrScreen);
}
#endif /* !RETAIL_VTABLES */
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_cUIScreen);
#ifdef SKIP_ASM
extern "C" void* tAttrScreen_tAttrScreen(void* self);
extern "C" void* cList_cList(void* p);
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern void* cUIScreen_vtbl[];

/**
 * Constructs a UI screen for a state (On Tour cUIScreen(cUIState* pState)).
 *
 * Self-links its list node, clears mpBuffer and mpScreenHeader, stores cUIScreen_vtbl, constructs its attributes at
 * +0x14 (tAttrScreen_tAttrScreen) and the thread list (+0x18), clears the keyframe and object blocks and the object list, and
 * builds the root group in place (cUIThing constructor at +0x40 with no screen or parent, cUIGroup_vtbl, its cList at
 * +0xB4). Then mpState = @p pState.
 *
 * @param pState  the owning cUIState
 * @return @p self
 */
#if RETAIL_VTABLES
extern "C" void* cUIScreen_cUIScreen(cUIScreen* self, cUIState* pState)
{
    self->mpNext = (cListNode*)self;
    self->mpPrev = (cListNode*)self;
    self->mpBuffer = 0;
    self->mpScreenHeader = 0;
    VPTR_OF(cListNode, self) = cUIScreen_vtbl;
    tAttrScreen_tAttrScreen(&self->mAttrScreen);
    cList_cList(&self->mThreads);
    self->mpKeyframeBlock = 0;
    self->mpObjectBlock = 0;
    self->mppObjectList = 0;
    cUIThing_cUIThing(&self->mRootGroup, 0, 0);
    VPTR_OF(cListNode, &self->mRootGroup) = cUIGroup_vtbl;
    cList_cList(&self->mRootGroup.mList);
    self->mpState = pState;
    return ((char*)self);
}
#else
/**
 * Constructs a UI screen for a state (On Tour cUIScreen(cUIState* pState)): the list node links to itself, no data
 * buffer or screen header, the attribute word (tAttrScreen_tAttrScreen), an empty thread list, no keyframe or object
 * blocks and no object list, and the root group built with no screen or parent; then the owning state.
 *
 * @param pState  the owning cUIState
 */
cUIScreen::cUIScreen(cUIState* pState)
{
    mpBuffer = 0;
    mpScreenHeader = 0;
    tAttrScreen_tAttrScreen(&mAttrScreen);
    mpKeyframeBlock = 0;
    mpObjectBlock = 0;
    mppObjectList = 0;
    mpState = pState;
}
#endif /* RETAIL_VTABLES */
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_getHashName);
#ifdef SKIP_ASM
/**
 * Returns the screen's hash name: the first word of its screen record (mpScreenHeader).
 *
 * @return the record's hash name
 */
int cUIScreen::getHashName()
{
    return *((int*)mpScreenHeader);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", tAttrScreen_tAttrScreen1);
#ifdef SKIP_ASM
/**
 * Sets bit 0 (mFocused) and clears bit 1 (mBufferAlloc) of a cUIScreen's 16-bit tAttrScreen word and returns it: the
 * tAttrScreen constructor, a copy of tAttrScreen_tAttrScreen. Nothing in retail calls this copy.
 *
 * @param attr  the tAttrScreen (cUIScreen + 0x14)
 * @return @p attr
 */
extern "C" unsigned short *tAttrScreen_tAttrScreen1(unsigned short *attr) {
    *attr = (*attr | 1) & 0xFFFD;
    return attr;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_hasFocus);
#ifdef SKIP_ASM
/**
 * Returns whether the screen has focus (mAttrScreen bit 0).
 *
 * @return 1 when focused, else 0
 */
int cUIScreen::hasFocus()
{
    return (mAttrScreen) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_setFocus);
#ifdef SKIP_ASM
/**
 * Sets the screen's focus flag (mAttrScreen bit 0) to @p focused != 0.
 *
 * @param focused  non-zero to give the screen focus
 */
void cUIScreen::setFocus(int focused)
{
    mAttrScreen = (int) (((mAttrScreen) & ~1) | (focused != 0));
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_rootGroupPushBack);
#ifdef SKIP_ASM
extern "C" void cList_addToEnd__FP5cListP9cListNode(int);

/**
 * Appends a UI object to the screen's root group: cList_addToEnd__FP5cListP9cListNode on mRootGroup's child list
 * (+0xB4), with the object the caller passes in the second argument register going through untouched.
 *
 * @param screen  the cUIScreen (as an address)
 */
extern "C" void cUIScreen_rootGroupPushBack(int screen) {
    cList_addToEnd__FP5cListP9cListNode(screen + 180);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_getRootGroup);
#ifdef SKIP_ASM
/**
 * Returns the address of the screen's root group (mRootGroup, +0x40).
 *
 * @param screen  the cUIScreen (as an address)
 * @return a pointer to mRootGroup
 */
extern "C" int cUIScreen_getRootGroup(int screen) {
    return screen + 0x40;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_setVisible);
#ifdef SKIP_ASM
/**
 * Shows or hides the screen through its root group's visible flag (bit 6 of +0x54).
 *
 * @param enable  non-zero to show (On Tour b)
 */
void cUIScreen::setVisible(int enable)
{
    mRootGroup.mAttr.mVisible = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_isVisible);
#ifdef SKIP_ASM
/**
 * Returns whether the screen is visible: the visible bit (bit 6) of its root group's mAttr (+0x54).
 *
 * @return 1 when visible, else 0
 */
bool cUIScreen::isVisible()
{
    return mRootGroup.mAttr.mVisible;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_getEngine);
#ifdef SKIP_ASM
/**
 * Returns the UI engine of the screen's state (mpState's mpEngine).
 *
 * @return the state's engine
 */
cUIEngine* cUIScreen::getEngine()
{
    return mpState->mpEngine;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScreen_getParentState);
#ifdef SKIP_ASM
/**
 * Returns the state that owns the screen (mpState).
 *
 * @return mpState
 */
cUIState* cUIScreen::getParentState()
{
    return mpState;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIText_cUIText1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern "C" unsigned char* tAttrText_tAttrText(unsigned char* p);
extern void* cUIText_vtbl[];

/**
 * Constructs a cUIText with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIText_vtbl and constructs
 * the tAttrText word mAttrText (+0x74) with tAttrText_tAttrText.
 *
 * Unlike cUIText_cUIText it leaves the colours and the string members unset. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUIText::cUIText1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUIText_vtbl;
    tAttrText_tAttrText((unsigned char*)(&mAttrText));
    return ((char*)this);
#else
    return new (this) cUIText;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUIText, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0) and the
 * attribute word (tAttrText_tAttrText); the text is left unset. Nothing calls it.
 */
cUIText::cUIText() : cUIThing(0, 0)
{
    tAttrText_tAttrText((unsigned char*)&mAttrText);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("ui/uivector", _$_7cUIText);
#ifdef SKIP_ASM
// PORT: the unit declares cUIThing__cUIThing with one parameter; the real body is a
// destructor taking (self, flags). Bound to the same symbol with an asm label.
extern "C" void* cUIThing__cUIThing_dtor(void* self, int flags) __asm__("_$_8cUIThing");

/**
 * Destroys a text widget: frees its text and line table (deleteText); the cUIThing part does the rest and frees it when
 * asked.
 */
cUIText::~cUIText()
{
    deleteText();
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIText_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a text object.
 *
 * Virtual slot 22, as for every cUIThing type (cUIIcon_getType returns 0x11).
 *
 * @return always 0x17 (23)
 */
char cUIText::getType()
{
    return 23;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIText_setFontIndex);
#ifdef SKIP_ASM
/**
 * Sets the text's font index (mAttrText bits 0-1, mFont) to the low two bits of @p fontIndex.
 *
 * @param fontIndex  the font index (0..3)
 */
void cUIText::setFontIndex(int fontIndex)
{
    mAttrText.mFont = fontIndex;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIText_hasShadow);
#ifdef SKIP_ASM
/**
 * Returns whether the text is drawn with a shadow (mAttrText bit 2, mShadow).
 *
 * @return 1 when shadowed, else 0
 */
bool cUIText::hasShadow()
{
    return mAttrText.mShadow;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIText_isUnicode);
#ifdef SKIP_ASM
/**
 * Returns whether the text holds a Unicode (UCS-2) string (mAttrText bit 3, mUnicode).
 *
 * @return 1 for Unicode, else 0
 */
bool cUIText::isUnicode()
{
    return mAttrText.mUnicode;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIText_getUseStaticColour);
#ifdef SKIP_ASM
/**
 * Returns whether the text uses its static colour (mAttrText bit 4), which cUIText_render2D applies when the thing is
 * static.
 *
 * @return 1 when set, else 0
 */
bool cUIText::getUseStaticColour()
{
    return mAttrText.mStaticColour;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIText_getUseDisabledColour);
#ifdef SKIP_ASM
/**
 * Returns whether the text uses its disabled colour (mAttrText bit 5), which cUIText_render2D applies when the thing is
 * not enabled.
 *
 * @return 1 when set, else 0
 */
bool cUIText::getUseDisabledColour()
{
    return mAttrText.mDisabledColour;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIText_isEllipses);
#ifdef SKIP_ASM
/**
 * Returns the text's ellipses flag (mAttrText bit 6).
 *
 * @return 1 when set, else 0
 */
bool cUIText::isEllipses()
{
    return mAttrText.mEllipses;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIText_setShadow);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 2 of a text object's attributes (+0x74): whether the text draws a drop shadow.
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setShadow(int enable)
{
    mAttrText.mShadow = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIText_setUnicode);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 3 of a text object's attributes (+0x74): whether the text holds a Unicode string.
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setUnicode(int enable)
{
    mAttrText.mUnicode = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIText_setUseStaticColour);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 4 of a text object's attributes (+0x74): whether the text uses its static colour while
 * the thing is static.
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setUseStaticColour(int enable)
{
    mAttrText.mStaticColour = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIText_setUseDisabledColour);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 5 of a text object's attributes (+0x74): whether the text uses its disabled colour while
 * the thing is disabled.
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setUseDisabledColour(int enable)
{
    mAttrText.mDisabledColour = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIText_setEllipses);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 6 of a text object's attributes (+0x74): whether the text draws only its first line
 * followed by "...".
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setEllipses(int enable)
{
    mAttrText.mEllipses = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIText_setShadowColour);
#ifdef SKIP_ASM
/**
 * Copies @p in into mShadowColour.
 *
 * @param in  the shadow colour (On Tour pSColour)
 */
void cUIText::setShadowColour(tARGB* in)
{
    *(&mShadowColour) = *in;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIText_setStaticColour);
#ifdef SKIP_ASM
/**
 * Copies @p in into mStaticColour.
 *
 * @param in  the static colour (On Tour pSColour)
 */
void cUIText::setStaticColour(tARGB* in)
{
    *(&mStaticColour) = *in;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIText_getStringID);
#ifdef SKIP_ASM
/**
 * Returns the text's string-table id (mStringID; 0 when the text was set directly).
 *
 * @return mStringID
 */
int cUIText::getStringID()
{
    return (mStringID);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_cUIScrollBar1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern void* cUIScrollBar_vtbl[];

/**
 * Constructs a cUIScrollBar with no screen or parent: runs cUIThing_cUIThing(this, 0, 0) and stores cUIScrollBar_vtbl;
 * no scroll-bar member is set. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUIScrollBar::cUIScrollBar1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUIScrollBar_vtbl;
    return ((char*)this);
#else
    return new (this) cUIScrollBar;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUIScrollBar, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0)
 * only. Nothing calls it.
 */
cUIScrollBar::cUIScrollBar() : cUIThing(0, 0)
{
}
#endif /* !RETAIL_VTABLES */
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_cUIScrollBar);
#ifdef SKIP_ASM

/**
 * Constructs a UI scroll bar: the cUIThing constructor (cUIThing_cUIThing) with the screen and parent,
 * cUIScrollBar_vtbl, no background, knob, arrows or hide-on-empty object, meHideState, mValue, mNumValues and
 * mPage 0, and empty up / down animation names.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUIScrollBar::cUIScrollBar(cUIScreen* pScreen, cUIThing* pParent) : cUIThing(pScreen, pParent)
{
    mpObjBackground = 0;
    mpObjKnob = 0;
    mpUpArrow = 0;
    mpDownArrow = 0;
    mpHideOnEmpty = 0;
    meHideState = 0;
    mValue = 0;
    mNumValues = 0;
    mPage = 0;
    mszUpAnimation[0] = 0;
    mszDownAnimation[0] = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a scroll bar object.
 *
 * Virtual slot 22, as for every cUIThing type (cUIIcon_getType returns 0x11).
 *
 * @return always 0x21 (33)
 */
char cUIScrollBar::getType()
{
    return 33;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_setBackgroundObject);
#ifdef SKIP_ASM
/**
 * Sets the scroll bar's background object (mpObjBackground) to @p background.
 *
 * @param background  the background UI object
 */
void cUIScrollBar::setBackgroundObject(cUIThing* background)
{
    mpObjBackground = background;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_setKnobObject);
#ifdef SKIP_ASM
/**
 * Sets the scroll bar's knob object (mpObjKnob) to @p knob.
 *
 * @param knob  the knob UI object
 */
void cUIScrollBar::setKnobObject(cUIThing* knob)
{
    mpObjKnob = knob;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_setUpArrowObject);
#ifdef SKIP_ASM
/**
 * Sets the scroll bar's up-arrow object (mpUpArrow) to @p upArrow.
 *
 * @param upArrow  the up-arrow UI object
 */
void cUIScrollBar::setUpArrowObject(cUIThing* upArrow)
{
    mpUpArrow = upArrow;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_setDownArrowObject);
#ifdef SKIP_ASM
/**
 * Sets the scroll bar's down-arrow object (mpDownArrow) to @p downArrow.
 *
 * @param downArrow  the down-arrow UI object
 */
void cUIScrollBar::setDownArrowObject(cUIThing* downArrow)
{
    mpDownArrow = downArrow;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_setHideOnEmpty);
#ifdef SKIP_ASM
/**
 * Sets the object the scroll bar hides when there is nothing to scroll (mpHideOnEmpty) to @p hideOnEmpty.
 *
 * @param hideOnEmpty  the UI object to hide
 */
void cUIScrollBar::setHideOnEmpty(cUIThing* hideOnEmpty)
{
    mpHideOnEmpty = hideOnEmpty;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_setHideState);
#ifdef SKIP_ASM
/**
 * Sets the scroll bar's hide mode (meHideState) to @p hideState.
 *
 * @param hideState  the eScrollBarHide value
 */
void cUIScrollBar::setHideState(int hideState)
{
    meHideState = hideState;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_setUpAnimationName);
#ifdef SKIP_ASM
extern "C" unsigned int strlen(const char*);
extern "C" char* strcpy(char*, const char*);

/**
 * Copies @p str into the scroll bar's up-animation name (mszUpAnimation, 25 bytes); a name of 25 or more characters is
 * not copied and the name is set to empty instead.
 *
 * @param str  the animation name
 */
void cUIScrollBar::setUpAnimationName(char* str)
{
    if (strlen(str) >= 25U) {
        *(mszUpAnimation) = 0;
        return;
    }
    strcpy(mszUpAnimation, str);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_setDownAnimationName);
#ifdef SKIP_ASM
extern "C" unsigned int strlen(const char*);
extern "C" char* strcpy(char*, const char*);

/**
 * Copies @p str into the scroll bar's down-animation name (mszDownAnimation, 25 bytes); a name of 25 or more characters
 * is not copied and the name is set to empty instead.
 *
 * @param str  the animation name
 */
void cUIScrollBar::setDownAnimationName(char* str)
{
    if (strlen(str) >= 25U) {
        mszDownAnimation[0] = 0;
        return;
    }
    strcpy(mszDownAnimation, str);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIScrollBar_getValue);
#ifdef SKIP_ASM
/**
 * Returns the scroll bar's current position (mValue).
 *
 * @return mValue
 */
int cUIScrollBar::getValue()
{
    return (mValue);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIProgress_cUIProgress1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern void* cUIProgress_vtbl[];

/**
 * Constructs a cUIProgress with no screen or parent: runs cUIThing_cUIThing(this, 0, 0) and stores cUIProgress_vtbl; no
 * progress-bar member is set. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUIProgress::cUIProgress1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUIProgress_vtbl;
    return ((char*)this);
#else
    return new (this) cUIProgress;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUIProgress, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0)
 * only. Nothing calls it.
 */
cUIProgress::cUIProgress() : cUIThing(0, 0)
{
}
#endif /* !RETAIL_VTABLES */
//100%
INCLUDE_ASM("ui/uivector", cUIProgress_cUIProgress);
#ifdef SKIP_ASM

/**
 * Constructs a UI progress bar: the cUIThing constructor (cUIThing_cUIThing) with the screen and parent,
 * cUIProgress_vtbl, no background or knob, mValue, mNumValues and mBackWidth 0.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUIProgress::cUIProgress(cUIScreen* pScreen, cUIThing* pParent) : cUIThing(pScreen, pParent)
{
    mpObjBackground = 0;
    mpObjKnob = 0;
    mValue = 0;
    mNumValues = 0;
    mBackWidth = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIProgress_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a progress bar.
 *
 * @return always 0x19 (vectors return 0x18)
 */
char cUIProgress::getType()
{
    return 25;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIProgress_setBackgroundObject);
#ifdef SKIP_ASM
/**
 * Sets the progress bar's background object (mpObjBackground) to @p background.
 *
 * @param background  the background UI object
 */
void cUIProgress::setBackgroundObject(cUIThing* background)
{
    mpObjBackground = background;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIProgress_setKnobObject);
#ifdef SKIP_ASM
/**
 * Sets the progress bar's knob object (mpObjKnob) to @p knob.
 *
 * @param knob  the knob UI object
 */
void cUIProgress::setKnobObject(cUIThing* knob)
{
    mpObjKnob = knob;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIProgress_getValue);
#ifdef SKIP_ASM
/**
 * Returns the progress bar's value (mValue).
 *
 * @return mValue
 */
int cUIProgress::getValue()
{
    return (mValue);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIProgress_setNumValues);
#ifdef SKIP_ASM
/**
 * Sets the progress bar's number of steps (mNumValues) to @p numValues.
 *
 * @param numValues  the step count
 */
void cUIProgress::setNumValues(int numValues)
{
    mNumValues = numValues;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUISlider_cUISlider1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern void* cUISlider_vtbl[];

/**
 * Constructs a cUISlider with no screen or parent: runs cUIThing_cUIThing(this, 0, 0) and stores cUISlider_vtbl; no
 * slider member is set. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUISlider::cUISlider1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUISlider_vtbl;
    return ((char*)this);
#else
    return new (this) cUISlider;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUISlider, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0) only.
 * Nothing calls it.
 */
cUISlider::cUISlider() : cUIThing(0, 0)
{
}
#endif /* !RETAIL_VTABLES */
//100%
INCLUDE_ASM("ui/uivector", cUISlider_cUISlider);
#ifdef SKIP_ASM

/**
 * Constructs a UI slider: the cUIThing constructor (cUIThing_cUIThing) with the screen and parent, cUISlider_vtbl, mValue, mNumValues, mStartPixel and mBackWidth 0, no background or knob.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUISlider::cUISlider(cUIScreen* pScreen, cUIThing* pParent) : cUIThing(pScreen, pParent)
{
    mValue = 0;
    mNumValues = 0;
    mStartPixel = 0;
    mBackWidth = 0;
    mpObjBackground = 0;
    mpObjKnob = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUISlider_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns 22, the UI object type of a slider (cUISlider vtable slot 21).
 *
 * @return 22
 */
char cUISlider::getType()
{
    return 22;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUISlider_getValue);
#ifdef SKIP_ASM
/**
 * Returns the slider's value (mValue).
 *
 * @return mValue
 */
int cUISlider::getValue()
{
    return (mValue);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUISlider_setValue);
#ifdef SKIP_ASM
/**
 * Sets the slider's value (mValue) to @p value, with no range check.
 *
 * @param value  the new value
 */
void cUISlider::setValue(int value)
{
    mValue = value;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUISlider_setNumValues);
#ifdef SKIP_ASM
/**
 * Sets the slider's number of steps (mNumValues) to @p numValues.
 *
 * @param numValues  the step count
 */
void cUISlider::setNumValues(int numValues)
{
    mNumValues = numValues;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUISlider_setBackgroundObject);
#ifdef SKIP_ASM
/**
 * Sets the slider's background object (mpObjBackground) to @p background.
 *
 * @param background  the background UI object
 */
void cUISlider::setBackgroundObject(cUIThing* background)
{
    mpObjBackground = background;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUISlider_setKnobObject);
#ifdef SKIP_ASM
/**
 * Sets the slider's knob object (mpObjKnob) to @p knob.
 *
 * @param knob  the knob UI object
 */
void cUISlider::setKnobObject(cUIThing* knob)
{
    mpObjKnob = knob;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_cUITextScroll1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern "C" void* cList_cList(void* p);
extern "C" unsigned char* tAttrTextScroll_tAttrTextScroll(unsigned char* p);
extern void* cUITextScroll_vtbl[];

/**
 * Constructs a cUITextScroll with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUITextScroll_vtbl,
 * constructs the tAttrTextScroll byte mAttrTextScroll (+0x74) with tAttrTextScroll_tAttrTextScroll and the line list mList (+0x8C) with
 * cList_cList.
 *
 * Unlike cUITextScroll_cUITextScroll it sets no colours, input map or line state. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUITextScroll::cUITextScroll1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUITextScroll_vtbl;
    tAttrTextScroll_tAttrTextScroll((unsigned char*)(&mAttrTextScroll));
    cList_cList(&mList);
    return ((char*)this);
#else
    return new (this) cUITextScroll;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUITextScroll, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0),
 * the attribute word (tAttrTextScroll_tAttrTextScroll) and the line list mList. Nothing calls it.
 */
cUITextScroll::cUITextScroll() : cUIThing(0, 0)
{
    tAttrTextScroll_tAttrTextScroll((unsigned char*)&mAttrTextScroll);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("ui/uivector", cUITextScroll__cUITextScroll);
#ifdef SKIP_ASM
extern void* cUITextScroll_vtbl[];
extern void* cList_vtbl[];
extern void* cListNode_vtbl[];
extern "C" void cListNode_destroyListNode(cListNode* self);
extern "C" void cUITextScroll_clearBuffer(void* self);
// PORT: the unit declares cList_destroyList as returning void*; its body (util/list) is void.
extern "C" void cList_destroyList_v(void* self) __asm__("cList_destroyList");
// PORT: the unit declares cUIThing__cUIThing with one parameter; the real body is a
// destructor taking (self, flags). Bound to the same symbol with an asm label.
extern "C" void* cUIThing__cUIThing_dtor(void* self, int flags) __asm__("_$_8cUIThing");

/**
 * Destroys a text scroll: frees its text buffer (cUITextScroll_clearBuffer), destroys mList with its end and start nodes, then
 * runs the cUIThing destructor.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object (handled by the cUIThing destructor)
 */
#if RETAIL_VTABLES
extern "C" void cUITextScroll__cUITextScroll(cUITextScroll* self, int flags)
{
    VPTR_OF(cListNode, self) = cUITextScroll_vtbl;
    cUITextScroll_clearBuffer(self);
    VPTR_OF(cList, &self->mList) = cList_vtbl;
    cList_destroyList_v((char*)&self->mList);
    VPTR_OF(cListNode, &self->mList.mEnd) = cListNode_vtbl;
    self->mList.mEnd.destroyListNode();
    VPTR_OF(cListNode, &self->mList.mStart) = cListNode_vtbl;
    cListNode_destroyListNode((cListNode*)&self->mList);
    cUIThing__cUIThing_dtor(self, flags);
}
#else
/**
 * Destroys a text scroll: frees its text buffer (clearBuffer); the line list mList and the cUIThing part are then
 * destroyed by their own destructors.
 */
cUITextScroll::~cUITextScroll()
{
    clearBuffer();
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a scrolling text object.
 *
 * Virtual slot 22, as for every cUIThing type (cUIIcon_getType returns 0x11).
 *
 * @return always 0x20 (32)
 */
char cUITextScroll::getType()
{
    return 0x20;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setFontIndex);
#ifdef SKIP_ASM
/**
 * Sets the text scroll's font index (mAttrTextScroll bits 1-2, mFont) to the low two bits of @p font.
 *
 * @param font  the font index (0..3)
 */
void cUITextScroll::setFontIndex(int font)
{
    mAttrTextScroll.mFont = font;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_hasShadow);
#ifdef SKIP_ASM
/**
 * Returns whether the text scroll draws its text with a shadow (mAttrTextScroll bit 3, mShadow).
 *
 * @return 1 when shadowed, else 0
 */
bool cUITextScroll::hasShadow()
{
    return mAttrTextScroll.mShadow;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_isUnicode);
#ifdef SKIP_ASM
/**
 * Returns whether the text scroll's lines are Unicode (mAttrTextScroll bit 4, mUnicode).
 *
 * @return 1 for Unicode, else 0
 */
bool cUITextScroll::isUnicode()
{
    return mAttrTextScroll.mUnicode;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setShadow);
#ifdef SKIP_ASM
/**
 * Sets the shadow flag (mShadow, bit 3 of mAttrTextScroll).
 *
 * @param enable  non-zero to draw a shadow
 */
void cUITextScroll::setShadow(int enable)
{
    mAttrTextScroll.mShadow = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setUnicode);
#ifdef SKIP_ASM
/**
 * Sets the Unicode flag (mUnicode, bit 4 of mAttrTextScroll).
 *
 * @param enable  non-zero when the text is UTF-16
 */
void cUITextScroll::setUnicode(int enable)
{
    mAttrTextScroll.mUnicode = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setShadowColour);
#ifdef SKIP_ASM
/**
 * Copies @p in into mShadowColour.
 *
 * @param in  the shadow colour (On Tour pSColour)
 */
void cUITextScroll::setShadowColour(tARGB* in)
{
    *(&mShadowColour) = *in;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_first);
#ifdef SKIP_ASM
extern "C" void cList_first__FP5cList(int);

/**
 * Returns the text scroll's first line object: cList_first__FP5cList on its list mList (+0x8C), whose result is passed
 * back.
 *
 * @param textScroll  the cUITextScroll (as an address)
 */
extern "C" void cUITextScroll_first(int textScroll) {
    cList_first__FP5cList(textScroll + 140);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_last);
#ifdef SKIP_ASM
extern "C" void cList_last(int);

/**
 * Returns the text scroll's last line object: cList_last (the list's last node) on its list mList (+0x8C), whose
 * result is passed back.
 *
 * @param textScroll  the cUITextScroll (as an address)
 */
extern "C" void cUITextScroll_last(int textScroll) {
    cList_last(textScroll + 140);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_getByIndex);
#ifdef SKIP_ASM
extern "C" void cList_getByIndex(int);

/**
 * Returns the text scroll's line object at an index: cList_getByIndex on its list mList (+0x8C). The index the caller
 * passes in the second argument register goes through untouched, and the list's result is passed back.
 *
 * @param textScroll  the cUITextScroll (as an address)
 */
extern "C" void cUITextScroll_getByIndex(int textScroll) {
    cList_getByIndex(textScroll + 140);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_addToFront);
#ifdef SKIP_ASM
extern "C" void cList_addToFront__FP5cListP9cListNode(int);

/**
 * Links a node at the front of the text scroll's list: cList_addToFront__FP5cListP9cListNode on mList (+0x8C), with the
 * node the caller passes in the second argument register going through untouched.
 *
 * @param textScroll  the cUITextScroll (as an address)
 */
extern "C" void cUITextScroll_addToFront(int textScroll) {
    cList_addToFront__FP5cListP9cListNode(textScroll + 140);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_addToEnd);
#ifdef SKIP_ASM
extern "C" void cList_addToEnd__FP5cListP9cListNode(int);

/**
 * Links a node at the end of the text scroll's list: cList_addToEnd__FP5cListP9cListNode on mList (+0x8C), with the
 * node the caller passes in the second argument register going through untouched.
 *
 * @param textScroll  the cUITextScroll (as an address)
 */
extern "C" void cUITextScroll_addToEnd(int textScroll) {
    cList_addToEnd__FP5cListP9cListNode(textScroll + 140);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setChatWindowMode);
#ifdef SKIP_ASM
/**
 * Puts the text scroll into chat-window mode: sets mAttrTextScroll bit 0 (mMode). There is no way here to clear it.
 *
 */
void cUITextScroll::setChatWindowMode()
{
    mAttrTextScroll.mMode = 1;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_isChatWindowMode);
#ifdef SKIP_ASM
/**
 * Returns whether the text scroll is in chat-window mode (mAttrTextScroll bit 0, mMode).
 *
 * @return 1 in chat-window mode, else 0
 */
bool cUITextScroll::isChatWindowMode()
{
    return mAttrTextScroll.mMode;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setSelectedColour);
#ifdef SKIP_ASM
/**
 * Copies the colour @p in into the text scroll's selected-line colour (mSelectedColour), which cUITextScroll_render2D
 * uses for the selected line.
 *
 * @param in  the colour (a, r, g, b)
 */
void cUITextScroll::setSelectedColour(tARGB* in)
{
    *(&mSelectedColour) = *in;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setScrollBar);
#ifdef SKIP_ASM
/**
 * Sets the scroll bar the text scroll drives (mpScrollBar) to @p scrollBar.
 *
 * @param scrollBar  the cUIScrollBar
 */
void cUITextScroll::setScrollBar(cUIThing* scrollBar)
{
    mpScrollBar = scrollBar;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setLineOffset);
#ifdef SKIP_ASM
/**
 * Sets the text scroll's first visible line (mLinesOffset) to @p linesOffset.
 *
 * @param linesOffset  the line index
 */
void cUITextScroll::setLineOffset(short linesOffset)
{
    mLinesOffset = linesOffset;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_getLineOffset);
#ifdef SKIP_ASM
/**
 * Returns the text scroll's first visible line (mLinesOffset).
 *
 * @return mLinesOffset
 */
unsigned short cUITextScroll::getLineOffset()
{
    return (mLinesOffset);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_getLineSize);
#ifdef SKIP_ASM
/**
 * Returns the number of lines in the text scroll (mLineSize).
 *
 * @return mLineSize
 */
unsigned short cUITextScroll::getLineSize()
{
    return (mLineSize);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_setSelectedIndex);
#ifdef SKIP_ASM
/**
 * Sets the text scroll's selected line (mSelectedIndex) to @p selectedIndex.
 *
 * @param selectedIndex  the line index
 */
void cUITextScroll::setSelectedIndex(short selectedIndex)
{
    mSelectedIndex = selectedIndex;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUITextScroll_getSelectedIndex);
#ifdef SKIP_ASM
/**
 * Returns the text scroll's selected line (mSelectedIndex).
 *
 * @return mSelectedIndex
 */
unsigned short cUITextScroll::getSelectedIndex()
{
    return (mSelectedIndex);
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cUIVector_cUIVector1);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern "C" void* __11tAttrVector(tAttrVector* p);
extern void* cUIVector_vtbl[];

/**
 * Constructs a cUIVector with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIVector_vtbl and
 * constructs the tAttrVector word mAttrVector (+0x74) with tAttrVector::tAttrVector (no fill, no loop, no vertices).
 *
 * Unlike cUIVector_cUIVector it leaves the colour and vertex arrays unset. Nothing in retail calls it.
 *
 * @return the object
 */
void* cUIVector::cUIVector1()
{
#if RETAIL_VTABLES
    cUIThing_cUIThing(((char*)this), 0, 0);
    VPTR_OF(cListNode, this) = cUIVector_vtbl;
    __11tAttrVector(&mAttrVector);
    return ((char*)this);
#else
    return new (this) cUIVector;
#endif /* RETAIL_VTABLES */
}
#endif

#if !RETAIL_VTABLES
/**
 * The host's screen-less constructor of cUIVector, the form retail's out-of-line cX1 copy builds: cUIThing(0, 0) and
 * the attribute word (tAttrVector's constructor); the colour and vertex arrays are left unset. Nothing calls it.
 */
cUIVector::cUIVector() : cUIThing(0, 0)
{
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("ui/uivector", cUIVector_getType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a vector.
 *
 * @return always 0x18 (groups return 0x10)
 */
char cUIVector::getType()
{
    return 0x18;
}
#endif

extern "C" void* __sti__all_in_one_ui_cpp(int, int);

//100%
INCLUDE_ASM("ui/uivector", __10tAttrThing);
#ifdef SKIP_ASM
/**
 * Constructs a cUIThing's tAttrThing word and returns it: sets bit 0 (orientation: vertical), bit 1 (active), bit 3
 * (enabled) and bit 6 (visible), clears bit 2 (cached), bit 4 (focused), bit 5 (static), bit 7 (wrap) and the 5-bit
 * draw layer (bits 8-12), and sets the 6-bit pivot (bits 13-18) to 9.
 *
 * cUIThing_cUIThing1 runs it on mAttr (+0x14).
 */
tAttrThing::tAttrThing()
{
    mOrientation = 1;
    mWrap = 0;
    mLayer = 0;
    mStatic = 0;
    mFocused = 0;
    mCached = 0;
    mActive = 1;
    mEnabled = 1;
    mVisible = 1;
    mPivot = 9;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", tAttrListBox_tAttrListBox);
#ifdef SKIP_ASM
/**
 * Constructs a cUIListBox's tAttrListBox byte and returns it: sets mShadow (bit 2) and clears mFont (bits 0-1),
 * mUnicode (bit 3), mCallback (bit 4) and mStaticColour (bit 5); bits 6-7 are kept.
 *
 * cUIListBox_cUIListBox1 runs it on mAttrListBox (+0x74).
 *
 * @param attr  the tAttrListBox (cUIListBox + 0x74)
 * @return @p attr
 */
extern "C" unsigned char *tAttrListBox_tAttrListBox(unsigned char *attr) {
    *attr = (*attr | 4) & 0xC4;
    return attr;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", __13tListBoxEntry);
#ifdef SKIP_ASM
/**
 * Constructs one list-box entry (tListBoxEntry, 0x14 bytes) and returns it: zeroes mStringID, mpString, mpAsciiString,
 * mpData and the byte mUnicodeBufferSize.
 *
 * cUIListBox_cUIListBox1 runs it on each of a cUIListBox's 32 mpEntries.
 */
tListBoxEntry::tListBoxEntry()
{
    mStringID = 0;
    mpString = 0;
    mpAsciiString = 0;
    mpData = 0;
    mUnicodeBufferSize = 0;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", __10tAttrState);
#ifdef SKIP_ASM
/**
 * Constructs a cUIState's tAttrState and returns it: stores 0x218 in the 16-bit word, i.e. visible (bit 3) and first
 * time (bit 4) set, mode (bits 8-13) 2 and every other flag and the popup count clear.
 *
 * cUIState_cUIState2 runs it on mAttrState (+0x1C).
 */
tAttrState::tAttrState()
{
    *(short*)this = 536;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", tAttrText_tAttrText);
#ifdef SKIP_ASM
/**
 * Constructs a cUIText's tAttrText byte and returns it: sets mShadow (bit 2) and clears mUnicode (bit 3), mStaticColour
 * (bit 4), mDisabledColour (bit 5) and mEllipses (bit 6); the font index (bits 0-1) and bit 7 are kept.
 *
 * cUIText_cUIText1 runs it on mAttrText (+0x74).
 *
 * @param attr  the tAttrText (cUIText + 0x74)
 * @return @p attr
 */
extern "C" unsigned char *tAttrText_tAttrText(unsigned char *attr) {
    *attr = (*attr | 4) & 0x87;
    return attr;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", tAttrTextScroll_tAttrTextScroll);
#ifdef SKIP_ASM
/**
 * Constructs a cUITextScroll's tAttrTextScroll byte and returns it: clears mMode (bit 0), mShadow (bit 3), mUnicode
 * (bit 4) and mStaticColour (bit 5); the font index (bits 1-2) and bits 6-7 are kept.
 *
 * cUITextScroll_cUITextScroll1 runs it on mAttrTextScroll (+0x74).
 *
 * @param attr  the tAttrTextScroll (cUITextScroll + 0x74)
 * @return @p attr
 */
extern "C" unsigned char *tAttrTextScroll_tAttrTextScroll(unsigned char *attr) {
    *attr &= 0xC6;
    return attr;
}
#endif
//100%
INCLUDE_ASM("ui/uivector", __11tAttrVector);
#ifdef SKIP_ASM
/**
 * Constructs a cUIVector's tAttrVector word and returns it: clears mFill (bit 0), mLoop (bit 1) and the 15-bit vertex
 * count mNumVertices (bits 17-31); the triangle count (bits 2-16) is left as it was.
 *
 * cUIVector_cUIVector1 runs it on mAttrVector (+0x74).
 */
tAttrVector::tAttrVector()
{
    mFill = 0;
    mLoop = 0;
    mNumVertices = 0;
}
#endif

//99.38%
INCLUDE_ASM("ui/uivector", func_003A6648__FPv);
#ifdef SKIP_ASM
/**
 * Runs the UI module's static constructors: __sti__all_in_one_ui_cpp(1, 0xFFFF) (g++'s static initialiser for this unit).
 *
 * @return whatever __sti__all_in_one_ui_cpp leaves in the return register (it returns nothing)
 */
void* func_003A6648(void* self)
{
    return __sti__all_in_one_ui_cpp(1, 0xffff);
}
#endif

extern "C" void* __sti__all_in_one_ui_cpp(int, int);

//99.38%
INCLUDE_ASM("ui/uivector", func_003A6668__FPv);
#ifdef SKIP_ASM
/**
 * Runs the UI module's static destructors: __sti__all_in_one_ui_cpp(0, 0xFFFF) (g++'s static destructor for this unit).
 *
 * @return whatever __sti__all_in_one_ui_cpp leaves in the return register (it returns nothing)
 */
void* func_003A6668(void* self)
{
    return __sti__all_in_one_ui_cpp(0, 0xffff);
}
#endif

