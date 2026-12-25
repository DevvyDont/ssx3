#include "common.h"
#include "ealib/shape.h"
#include "fe/ovstatehud.h"
#include "ui/uiscreen.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "ui/uitexturebank.h"
#include "ui/uilistbox.h"
#include "ui/uiicon.h"
#include "render/ps2graphicsman.h"
#include "util/locale.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/festaterewards.h"
#include "libc.h"

//100%
INCLUDE_ASM("ui/uitexturebank", _$_14cUITextureBank);
#ifdef SKIP_ASM
/**
 * Destroys a UI texture bank: releases its textures through the graphics manager and frees its arrays.
 *
 * Each of the mNumTextureIDs ids in mpTexturesIDs goes to the graphics manager's RemoveTexture; the id array and the
 * element array are freed. The engine's destructor runs it on its mTextureBank.
 */
cUITextureBank::~cUITextureBank()
{
    int i;
    for (i = 0; i < mNumTextureIDs; i++) {
        cPS2GraphicsMan* obj = (cPS2GraphicsMan*)((char*)GrMan);
        obj->RemoveTexture((mpTexturesIDs)[i]);
    }
    if (mpTexturesIDs != 0) {
        cMemMan_free(mpTexturesIDs);
    }
    if (mpElements != 0) {
        cMemMan_free(mpElements);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitexturebank", setData__14cUITextureBankPCcPc);
#ifdef SKIP_ASM
struct sUITexElem8138 {
    int mSourceShape;                // 0x00
    float mWidth;               // 0x04
    float mHeight;               // 0x08
    float mTop;               // 0x0C
    float mLeft;              // 0x10
    float mRight;              // 0x14
    float mBottom;              // 0x18
    int mHashID;                 // 0x1C
    sUITexElem8138()
    {
        mSourceShape = -1;
        mWidth = 1.0f;
        mHeight = 1.0f;
        mTop = 0.0f;
        mLeft = 0.0f;
        mRight = 1.0f;
        mBottom = 1.0f;
    }
};

struct sUITexData8138 {
    int count;                  // 0x00
    tUITextureTableEntry e[1];  // 0x04
};


struct sUIFshDir8138 {
    int offset;
    int pad;
};



extern "C" SHAPEFILE* FILE_loadpack(char* name, int flags);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");

/**
 * Loads the UI texture sheet "<name>_1.ssh" into the renderer and builds the bank's texture-element table.
 *
 * Every shape becomes a texture in the "UITPage" group (renderer slot 46); each element of @p vdata keeps its
 * texture coordinates and the texture ID of its shape.
 *
 * @param pShapeName  base name of the texture sheet
 * @param vdata  the UI file's texture-element block (On Tour pData)
 */
void cUITextureBank::setData(const char* pShapeName, char* vdata)
{
    cUITextureBank* self = this;
    sUITexData8138* data = (sUITexData8138*)vdata;
    char name[0x70];
    int i = 0;
    sprintf(name, "%s_1.ssh", pShapeName);
    SHAPEFILE* fsh = FILE_loadpack(name, 0x3000100);
    self->mNumTextureIDs = fsh->num;
    self->mpTexturesIDs = (int*)operator_new(self->mNumTextureIDs * 4, "UITextureIDs", 0, 0);
    memset(self->mpTexturesIDs, 0xFF, self->mNumTextureIDs * 4);
    for (; i < self->mNumTextureIDs; i++) {
        char* shape = (char*)fsh + ((sUIFshDir8138*)&fsh->tbl[0].offset)[i].offset;
        if (shape != 0) {
            self->mpTexturesIDs[i] = GrMan->AddTexture((const SHAPE*)shape, "UITPage", 0, 1, -1);
        }
    }
    MEM_free(fsh);
    tUITextureTableEntry* src = data->e;
    self->mpTextureTableHeader = (tUITextureTableHeader*)data;
    int n = data->count;
    self->mNumElements = n;
    sUITexElem8138*& slot = ((sUITexElem8138*&)self->mpElements);
    slot = new ("UITextureELs", 0, 0) sUITexElem8138[n];
    memset(((sUITexElem8138*)self->mpElements), 0xFF, self->mNumElements * 4);
    int j;
    for (j = 0; j < self->mNumElements; j++, src++) {
        ((sUITexElem8138*)self->mpElements)[j].mTop = src->mTopLeft.v;
        ((sUITexElem8138*)self->mpElements)[j].mLeft = src->mTopLeft.u;
        ((sUITexElem8138*)self->mpElements)[j].mBottom = src->mBottomRight.v;
        ((sUITexElem8138*)self->mpElements)[j].mRight = src->mBottomRight.u;
        ((sUITexElem8138*)self->mpElements)[j].mHashID = src->mHashID;
        ((sUITexElem8138*)self->mpElements)[j].mSourceShape = self->mpTexturesIDs[src->mTPageID];
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitexturebank", getElementByHashname__14cUITextureBankUi);
#ifdef SKIP_ASM
/**
 * Looks up a texture element by its hashed name.
 *
 * Scans the elements (mpElements, +0xC; mNumElements at +0x10; 0x20 bytes each) and returns the first whose mHashID
 * (+0x1C) equals @p id.
 *
 * @param id  hashed element name (On Tour hashname)
 * @return the element (On Tour cTextureElement), or 0
 */
cTextureElement* cUITextureBank::getElementByHashname(unsigned int id)
{
    int i;
    for (i = 0; i < mNumElements; i++) {
        cTextureElement* item = &mpElements[i];
        if (((int)item->mHashID) == id) {
            return item;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uitexturebank", getTextureByHashname__14cUITextureBanki);
#ifdef SKIP_ASM
/**
 * Returns the texture of the UI texture bank element with hash name @p key, or 0.
 *
 * Searches the bank's +0x10 elements (0x20 bytes each, from +0xC) for one whose +0x1C equals @p key and returns its
 * first word. Nothing in the retail code references it.
 *
 * @param key  the element hash name
 * @return the texture, or 0 when not found
 */
int cUITextureBank::getTextureByHashname(int key)
{
    int count = mNumElements;
    for (int i = 0; i < count; i++) {
        cTextureElement* entry = &mpElements[i];
        if (((int)entry->mHashID) == key) {
            return entry->mSourceShape;
        }
    }
    return 0;
}
#endif
