#ifndef UI_UIICON_H
#define UI_UIICON_H
#pragma interface

// cUIIcon: a UI object drawn as a textured sprite (record type 0x11). Size 0x88: cUIScreen::createObjectByStruct does
// operator new(0x88, "UIIcon") + the cUIThing ctor cUIThing_cUIThing, stores cUIIcon_vtbl (D_00494AA8), constructs mAttrIcon
// (tAttrIcon_tAttrIcon1 on this + 0x74), mTextureID = -1, mpTextureElem = 0. Default ctors cUIIcon::cUIIcon1 / cUIIcon::cUIIcon
// (ui/all_in_one_ui) do the same. Base: cUIThing (ui/uithing.h, 0x74) <- cListNode, written out flat below.
// Methods: vtable slots 0 ~cUIIcon (cUIIcon__cUIIcon__FPv), 9 setUIData (cUIIcon::setUIData, ui/uiicon), 16 render2D
// (cUIIcon::render2D = func_00398A78, ui/uiicon), 21 getType; out-of-line inline accessors in ui/all_in_one_ui
// 0x3A4EC8-0x3A4FB8; cUIIcon::setTextureByHashValue (ui/uiicon) looks a texture element up by id.
// EA's source file is not known (no uiicon.cpp in the preview's assert paths; On Tour: ui/all_in_one_ui.cpp).
//
// A real subclass of cUIThing (its own members FLAT), like main/game.h. Members: SSX On Tour's DWARF (class cUIIcon 0xA0: its cUIThing is 0x80, so each
// member sits 0xC later there), placed by [R] the constructors and [U] the accessors.
// mAttrIcon is EA's tAttrIcon (On Tour 1 byte: mIconTiled:1 mIconFlip:1 mIconRotate:2); retail reads and writes it as a
// word (lw/sw 0x74: isTiled bit 0, isFlipped bit 1, getRotate bits 2-3).

#include "layout.h"
#include "vtable.h"
#include "ui/uithing.h"
#include "bx/math3d.h"

struct cTextureElement;

// EA's tAttrIcon (On Tour: 1 byte). Retail accesses it as a 32-bit word, so the bitfield is unsigned int here.
struct tAttrIcon {
    unsigned int mIconTiled : 1;     // bit 0 [O]; [U] cUIIcon::isTiled (get), cUIIcon::setTiled (set)
    unsigned int mIconFlip : 1;      // bit 1 [O]; [U] cUIIcon::isIconFlip (get), cUIIcon::setIconFlip (set)
    unsigned int mIconRotate : 2;    // bits 2-3 [O]; [U] cUIIcon::isIconRotate (!= 0), cUIIcon::setIconRotate (set)
};

CHECK_SIZE(tAttrIcon, 0x4);

struct cUIIcon : public cUIThing {
    // cUIThing (ui/uithing.h, 0x74): the vptr at 0x008:
    //   [R] cUIIcon_vtbl D_00494AA8 (createObjectByStruct, cUIIcon::cUIIcon1, cUIIcon::cUIIcon, the dtor)
    // --- cUIIcon
    // cUIIcon's own slots ([R] cUIIcon_vtbl; types [O] On Tour's class cUIIcon):
    virtual char getType();               // 22
    tAttrIcon mAttrIcon;             // 0x074 [O] tAttrIcon; [R] its ctor tAttrIcon_tAttrIcon1 (cUIScreen::createObjectByStruct) /
                                     //       tAttrIcon_tAttrIcon clears the low nibble; [U] accessors cUIIcon::isTiled..cUIIcon::setIconRotate
                                     //       (lw/sw 0x74), cUIIcon::setUIData stores the record flags
    int mTextureID;                  // 0x078 [O]; [R] = -1; [U] cUIIcon::getTexture getTextureID (lw), cUIIcon::setTexture setTextureID
                                     //       (sw, clears mpTextureElem), cUIIcon::setElement stores -1; render2D
    const cTextureElement* mpTextureElem; // 0x07C [O]; [R] = 0; [U] cUIIcon::getElement getElement (lw), cUIIcon::setElement
                                     //       setElement (sw); cUIIcon::setTextureByHashValue / cUIIcon::setUIData look it up by id; render2D
    t2Vector mTileUV;                // 0x080 [O]; [U] cUIIcon::getTileUV getTileUV, cUIIcon::setTileUV /
                                     //       cUIIcon::setTileUV setTileUV (8-byte ldl/ldr copies); cUIIcon::setUIData;
                                     //       render2D

    virtual ~cUIIcon();   // g++'s own symbol _$_7cUIIcon (the retail label renamed)
    void setTextureByHashValue(int id);
    cUIIcon(cUIScreen* pScreen, cUIThing* pParent);
    void* cUIIcon1();
#if !RETAIL_VTABLES
    // Host build: the screen-less constructor; retail has only its out-of-line copy cUIIcon::cUIIcon1.
    cUIIcon();
#endif
    bool isTiled() const;
    void setTiled(bool tiled);
    bool isIconFlip() const;
    void setIconFlip(bool enable);
    bool isIconRotate() const;
    void setIconRotate(bool enable);
    const cTextureElement* getElement() const { return mpTextureElem; }
    void setElement(const cTextureElement* textureElem) { mTextureID = -1; mpTextureElem = textureElem; }
    int getTexture() const { return mTextureID; }
    void setTexture(int textureId) { mTextureID = textureId; mpTextureElem = 0; }
    t2Vector getTileUV();
    void setTileUV(t2Vector uv);
    void setTileUV(float x, float y);
    virtual void setUIData(tUIBaseObject* pObj);
    virtual void render2D(float x, float y);  // 17 ([R] cUIIcon_vtbl, ui/uiicon)
};

CHECK_OFFSET(cUIIcon, mAttrIcon, 0x074);
CHECK_OFFSET(cUIIcon, mTextureID, 0x078);
CHECK_OFFSET(cUIIcon, mpTextureElem, 0x07C);
CHECK_OFFSET(cUIIcon, mTileUV, 0x080);
CHECK_SIZE(cUIIcon, 0x88);
RETAIL_VTABLE_ALIAS("_vt$7cUIIcon", "cUIIcon_vtbl")

extern void* cUIIcon_vtbl[];

#endif /* UI_UIICON_H */
