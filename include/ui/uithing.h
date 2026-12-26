#ifndef UI_UITHING_H
#define UI_UITHING_H
#pragma interface

// cUIThing: the base of every object on a UI screen (cUIGroup, cUIText, cUIIcon, cUIMenu, cUIPair, cUIListBox,
// cUIProgress, cUIScroll, cUISlider, cUITextScroll, cUIVector). cUIScreen::createObjectByStruct builds each kind by
// calling the cUIThing constructor cUIThing_cUIThing(this, pScreen, pParent) and then storing the derived vtable; derived
// members all start at 0x74 (cUIGroup = 0x74 + a 0x1C cList = 0x90 bytes, tag "cUIGroup"), so cUIThing is 0x74 bytes.
//
// A real class: cUIThing : cListNode (util/list.h: mpPrev 0x0, mpNext 0x4, the vptr at 0x8), its own members at
// their retail offsets from 0xC. The derived widgets' headers still copy these fields (FLAT). cUIThing's vtable
// _vt$8cUIThing (cUIThing_vtbl) keeps cListNode's traverseFlat/traverseRecurse (cListNode::traverseFlat/cListNode::traverseRecurse) in
// slots 2-3. Objects are linked into their group's cList through mpPrev/mpNext.
//
// Member names are EA's, from SSX On Tour's PSP DWARF (class cUIThing), placed at retail offsets by:
//   [P] the July 2003 preview's inline accessors (getAnimation lw 0xC ... getScreen lw 0x68). Retail keeps their
//       out-of-line copies in the same order as the preview (cUIThing::isPlayingAnimation isPlayingAnimation ... func_003A4CB0 setSize,
//       in ui/all_in_one_ui), which places each one: unshifted up to mScale, then mpScreen moved in front of mSize;
//   [R] retail's constructor cUIThing_cUIThing (stores every field; pScreen -> 0x5C, pParent -> 0x40);
//   [U] how retail code uses the field;
//   [O] On Tour's member order alone, where the fields on both sides of it are placed by [P] or [R].
// Retail = On Tour - 4 from mColour on (On Tour aligns tARGB to 16), and has no field after mSound.
//
// The attribute word mAttr is EA's tAttrThing bitfield (On Tour, LSB first): mOrientation:1 mActive:1 mCached:1
// mEnabled:1 mFocused:1 mStatic:1 mVisible:1 mWrap:1 mLayer:5 mPivot:6 (struct tAttrThing below). Its unsigned int
// bit-fields are read and written as the whole word (lw/sw 0x14), as retail does.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/hashvalue.h"
#include "bool32.h"
#include "render/argb.h"
#include "util/list.h"

struct cUIAnimation;
struct cUIScreen;
struct tUIBaseObject;
struct cUIInput;
struct cUIRenderContext;
struct cUIEngine;

// EA's tAttrThing, the type of cUIThing::mAttr (On Tour struct tAttrThing, size 0x4, LSB first; every access is lw/sw
// 0x14). [R] tAttrThing::tAttrThing (the ctor: sets bits 0, 1, 3, 6, clears 2, 4, 5, 7,
// mLayer = 0, mPivot = 9); [P] the inline accessors isActive .. isWrap, get/setDrawLayer, get/setPivot.
struct tAttrThing {
    unsigned int mOrientation : 1;   // bit 0 [O]; [P] isHorizontal
    unsigned int mActive : 1;        // bit 1 [O]; [P] isActive / setActive
    unsigned int mCached : 1;        // bit 2 [O]; [P] isCached / setCached (vtable slot 5)
    unsigned int mEnabled : 1;       // bit 3 [O]; [P] isEnabled / setEnabled (slot 6)
    unsigned int mFocused : 1;       // bit 4 [O]; [P] isFocused / setFocus (slot 7); [U] cUIMenu::setFocus sets bit 4
    unsigned int mStatic : 1;        // bit 5 [O]; [P] isStatic / setStatic (slot 8)
    unsigned int mVisible : 1;       // bit 6 [O]; [P] isVisible / setVisible (slot 9)
    unsigned int mWrap : 1;          // bit 7 [O]; [P] isWrap
    unsigned int mLayer : 5;         // bits 8-12 [O]; [P] getDrawLayer / setDrawLayer
    unsigned int mPivot : 6;         // bits 13-18 [O]; [P] getPivot / setPivot; [U] cScreenPopup::changePivot and
                                     //       cUIVector::setChannelDataKCP channel 12 write bits 13-18

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    tAttrThing() __asm__("__10tAttrThing");

    // The bodies of cUIThing's inline bit accessors ([O] cUIThing isHorizontal .. isWrap, bool; [P] the preview's
    // inline accessors). They are placed on the bit struct because cUIThing's own isHorizontal .. isWrap are the
    // out-of-line copies retail keeps (cUIThing::isHorizontal .. cUIThing::isWrap); callers use these, which inline.
    bool isHorizontal() const { return mOrientation == 0; }   // 0: cUIThing::kORIENTATION_HORIZONTAL
    bool isVertical() const { return mOrientation != 0; }
    bool isCached() const { return mCached; }
    bool isEnabled() const { return mEnabled; }
    bool isFocused() const { return mFocused; }
    bool isStatic() const { return mStatic; }
    bool isVisible() const { return mVisible; }
    bool isWrap() const { return mWrap; }
};

struct t3Vector;

// The bits of tAttrThing::mPivot, the anchor a thing's position refers to (names ours). [U] cUIThing::applyPivot:
// with kPivotTop set it leaves y alone, with kPivotBottom it subtracts the height, otherwise (kPivotMiddle) half of it;
// with kPivotLeft it leaves x alone, with kPivotRight it subtracts the width, otherwise (kPivotCenter) half of it.
// [R] tAttrThing::tAttrThing sets kPivotTopLeft (9); [U] cScreenPopup::changePivot moves x by half a width between the
// left and centre anchors.
enum tUIPivot {
    kPivotTop = 1,
    kPivotMiddle = 2,
    kPivotBottom = 4,
    kPivotLeft = 8,
    kPivotCenter = 16,
    kPivotRight = 32,
    kPivotTopLeft = kPivotTop | kPivotLeft,
    kPivotMiddleLeft = kPivotMiddle | kPivotLeft,
    kPivotTopCenter = kPivotTop | kPivotCenter,
    kPivotMiddleCenter = kPivotMiddle | kPivotCenter
};

struct cUIThing : public cListNode {
    // cListNode (util/list.h): mpPrev 0x000 and mpNext 0x004 ([R] the constructor self-links them; [U] walked by the
    // cList code), the vptr 0x008 ([R] _vt$8cUIThing (cUIThing_vtbl), stored by cUIThing_cUIThing and cUIThing_cUIThing1)
    cUIAnimation* mpAnim;            // 0x00C [P] getAnimation/isPlayingAnimation (lw 0xC; retail cUIThing::getAnimation/cUIThing::isPlayingAnimation);
                                     //       [U] cUIThing::playAnimation stores it, cUIThing::deleteAnimation deletes
                                     //       it
    unsigned char mAnimPlaybackStatus; // 0x010 [O]; [R] = 0; [U] cUIThing::playAnimation stores the playback mode, cUIThing::update passes it on
    char unk_011[0x3];               // 0x011 padding
    tAttrThing mAttr;                // 0x014 [O] tAttrThing; [P] isActive..isWrap, get/setDrawLayer, get/setPivot
                                     //       (lw/sw 0x14; retail cUIThing::isHorizontal..cUIThing::getPivot,
                                     //       cUIThing::setActive..setVisible); [R] ctor sets it
    int mMiscData;                   // 0x018 [P] getMiscData/setMiscData (lw/sw 0x18; retail cUIThing::getMiscData/cUIThing_setMiscData); [R] = 0
    tARGB mColour;                   // 0x01C [P] setColour/getColour (0x1C; retail cUIThing::setColour, cUIThing_getColour/cUIThing::getColour1);
                                     //       [R] = {1,1,1,1}; [U] keyframe channels 13-16 (x 1/255) in cUIThing::setChannelData
    t3Vector mAngle;                 // 0x02C [O]; [P] getRadAngle/setRadAngle = mAngle.z (lwc1/swc1 0x34; retail cUIThing::getRadAngle/cUIThing::setRadAngle);
                                     //       [R] = t3vect_Zero; [U] channels 3-5 (degrees -> radians)
    int mHashName;                   // 0x038 [P] getHashName/setHashName (lw/sw 0x38; retail cUIThing::getHashName/cUIThing::setHashName);
                                     //       [U] compared by cUIThing::getObjectByHashName; set from the object record (cUIScreen::createAllObjects)
    // Keyframe channels (names ours). [U] cUIThing::setChannelData / setChannelDataKCP: position, angle in degrees,
    // size, scale in percent, the pivot bits of mAttr and the colour in 0-255; cUIVector::setChannelData takes the
    // channels from kUIChannel_FirstVertex on as vertex data and passes the rest here.
    // [O] cUIThing::tOrientation, the value of tAttrThing::mOrientation (setOrientation's parameter).
    enum tOrientation { kORIENTATION_HORIZONTAL = 0, kORIENTATION_VERTICAL = 1 };
    enum eUIChannel {
        kUIChannel_PosX = 0, kUIChannel_PosY = 1, kUIChannel_AngleX = 3, kUIChannel_AngleY = 4,
        kUIChannel_AngleZ = 5, kUIChannel_SizeX = 6, kUIChannel_SizeY = 7, kUIChannel_ScaleX = 9,
        kUIChannel_ScaleY = 10, kUIChannel_Pivot = 12, kUIChannel_Alpha = 13, kUIChannel_Red = 14,
        kUIChannel_Green = 15, kUIChannel_Blue = 16, kUIChannel_FirstVertex = 21
    };
    unsigned short* mpEvents;        // 0x03C [O]; [R] = 0; [U] keyframer event per index, 0xFFFF = none (cUIThing::getKeyframerEvent);
                                     //       cUIThing::setUIData points it after the object record
    cUIThing* mpParent;              // 0x040 [P] getParent/setParent (lw/sw 0x40; retail cUIThing::getParent/cUIThing::setParent); [R] = pParent;
                                     //       [U] cUIThing::getAbsPosition sums mPosition up the parent chain
    t3Vector mPosition;              // 0x044 [P] getPosition/setPosition (retail cUIThing::getPosition/cUIThing::setPosition); [U] channels 0-1
    t3Vector mScale;                 // 0x050 [P] getScale/setScale (retail cUIThing::getScale/cUIThing::setScale); [R] = {1,1,1}; [U] channels 9-10 (x 0.01)
    cUIScreen* mpScreen;             // 0x05C [P] getScreen (preview lw 0x68; retail cUIThing::getScreen lw 0x5C); [R] = pScreen
    t3Vector mSize;                  // 0x060 [P] getSize/setSize (preview 0x5C; retail cUIThing_getSize/setSize, vtable slots 20/21);
                                     //       [U] channels 6-7; cUIText wraps at mSize.x
    int mSound[2];                   // 0x06C [O] (On Tour: int mSound[2]); [R] = {4, 6}; [U] cUIThing::getSound/cUIThing::setSound get/set by index

    // EA's inline accessor ([P] the preview's setMiscData, sw 0x18; retail's out-of-line copy cUIThing_setMiscData).
    void setMiscData(int data) { mMiscData = data; }
    // EA's inline draw-layer accessors, bits 8-12 of mAttr ([P] the preview's getDrawLayer / setDrawLayer; retail's
    // out-of-line copies cUIThing_getDrawLayer / cUIThing_setDrawLayer; inlined in cScreenPopup::adjustLayer).
    int getDrawLayer() { return mAttr.mLayer; }
    void setDrawLayer(int layer) { mAttr.mLayer = layer; }

    // Virtuals. Slots [R] cUIThing_vtbl (slots 2-3 are cListNode's traverseFlat / traverseRecurse, not overridden),
    // names and order [O] (On Tour class cUIThing); parameter types from the retail implementations (the bool
    // parameters are words: cUIThing::setActive(cUIThing*, int)), pointers where On Tour passes references
    // (but setColour takes a const tARGB&: [P] setColour__8cUIThingRC5tARGB). Slot 22 is
    // getType: pure here ([R] cUIThing_vtbl[22] = __pure_virtual; On Tour's DWARF drops pure entries), and every
    // subclass vtable fills it with its own <class>_getType ([O] each subclass declares virtual char getType()).
    virtual ~cUIThing();          // 1  g++'s own symbol _$_8cUIThing (the retail label renamed)
    virtual void setActive(bool a);                                        // 4  cUIThing::setActive
    virtual void setCached(bool a);                                        // 5  cUIThing::setCached
    virtual void setEnabled(bool a);                                       // 6  cUIThing::setEnabled
    virtual void setFocus(int a);                                         // 7  cUIThing::setFocus
    virtual void setStatic(int a);                                        // 8  cUIThing::setStatic
    virtual void setVisible(int a);                                       // 9  cUIThing::setVisible
    virtual void setUIData(tUIBaseObject* pObj);                                        // 10 cUIThing::setUIData
    virtual void setColour(const tARGB& colour);                          // 11 cUIThing::setColour
    virtual void setChannelData(unsigned short channel, float data);      // 12 cUIThing::setChannelData
    virtual void setChannelDataKCP(unsigned int NumChannels, short* pPtr); // 13 cUIThing::setChannelDataKCP
    virtual cUIThing* getObjectByHashName(unsigned int hashname);         // 14 cUIThing::getObjectByHashName
    virtual bool onInput(const cUIInput* pInput);                         // 15 cUIThing::onInput
    virtual void updateLocale();                                          // 16 cUIThing::updateLocale
    virtual void render2D(float x, float y);                              // 17 cUIThing::render2D
    virtual void render3D(cUIRenderContext* pRenCon);                     // 18 cUIThing::render3D
    virtual void update(unsigned short FrameNum);                         // 19 cUIThing::update
    virtual void getSize(t3Vector* vec)
        __asm__("cUIThing_getSize");                                  // 20 cUIThing_getSize
    virtual void setSize(const t3Vector& size);                            // 21 cUIThing::setSize
    virtual char getType() = 0;                                           // 22 __pure_virtual

    // Methods bound to their retail symbols by asm labels.
    // callers pass 3-float positions and sizes (mPosition / mSize copies); only x and y are used
    void applyPivot(t3Vector* pos, const t3Vector& size);
    void playAnimation(cUIAnimation* pAnim, unsigned char playback, unsigned short FrameNum, bool bExpire);
    void deleteAnimation();
    void setFrameByPercent(float fraction);
    int isLastAnimFrame();
    cUIEngine* getEngine();
    unsigned short getKeyframerEvent(char x);
    bool playKeyframerEvent(signed char idx);
    void getAbsPosition(t3Vector* out);
    int getSound(char soundIndex) const;
    void setSound(char soundIndex, int sound);
    // the constructor: out of line ([R] cUIThing_cUIThing, a C function: it inlines tAttrThing's constructor); the
    // engine-less copies cUIIcon::cUIIcon1, ... pass (0, 0)
    cUIThing(cUIScreen* pScreen = 0, cUIThing* pParent = 0) __asm__("cUIThing_cUIThing");
    void* cUIThing1() __asm__("cUIThing_cUIThing1");
#if !RETAIL_VTABLES
    // Retail's bare constructor (no screen or parent; nothing calls it): the host defines the C copy above as it.
    cUIThing() __asm__("cUIThing_cUIThing1");
#endif /* !RETAIL_VTABLES */
    bool isPlayingAnimation();
    cUIAnimation* getAnimation();
    bool isHorizontal() const;
    bool isVertical() const;
    bool isActive() const { return mAttr.mActive; }
    bool isCached() const;
    bool isEnabled() const { return mAttr.mEnabled; }
    bool isFocused() const { return mAttr.mFocused; }
    bool isStatic() const { return mAttr.mStatic; }
    bool isVisible() const { return mAttr.mVisible; }
    bool isWrap() const;
    void setWrap(bool enable) { mAttr.mWrap = enable != 0; }
    int getMiscData() const { return mMiscData; }
    void setOrientation(int orientation) __asm__("cUIThing_setOrientation");
    void getColour1(tARGB& out);
    void setRadAngle(float fparg0);
    float getRadAngle() const;
    void setPivot(unsigned char pivot) { mAttr.mPivot = pivot; }
    int getPivot() const { return mAttr.mPivot; }
    void setHashName(unsigned int hashName) { mHashName = hashName; }
    int getHashName() const { return mHashName; }
    bool32 isNamed(const char* name) const        // (name ours)
    {
        int hashName = mHashName;
        return hashName == GetHashValue32(name);
    }
    void setParent(cUIThing* parent);
    cUIThing* getParent() { return mpParent; }
    void getPosition(t3Vector& out) const { out = mPosition; }
    void setPosition(const t3Vector& position) { mPosition = position; }
    void getScale(t3Vector& out) const { out = mScale; }
    void setScale(const t3Vector& scale) { mScale = scale; }
    cUIScreen* getScreen() { return mpScreen; }
};

CHECK_SIZE(tAttrThing, 0x4);

CHECK_OFFSET(cUIThing, mpAnim, 0x00C);
CHECK_OFFSET(cUIThing, mAnimPlaybackStatus, 0x010);
CHECK_OFFSET(cUIThing, mAttr, 0x014);
CHECK_OFFSET(cUIThing, mMiscData, 0x018);
CHECK_OFFSET(cUIThing, mColour, 0x01C);
CHECK_OFFSET(cUIThing, mAngle, 0x02C);
CHECK_OFFSET(cUIThing, mHashName, 0x038);
CHECK_OFFSET(cUIThing, mpEvents, 0x03C);
CHECK_OFFSET(cUIThing, mpParent, 0x040);
CHECK_OFFSET(cUIThing, mPosition, 0x044);
CHECK_OFFSET(cUIThing, mScale, 0x050);
CHECK_OFFSET(cUIThing, mpScreen, 0x05C);
CHECK_OFFSET(cUIThing, mSize, 0x060);
CHECK_OFFSET(cUIThing, mSound, 0x06C);
CHECK_SIZE(cUIThing, 0x74);
RETAIL_VTABLE_ALIAS("_vt$8cUIThing", "cUIThing_vtbl")

extern char cUIThing_vtbl[];

#endif /* UI_UITHING_H */
