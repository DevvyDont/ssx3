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
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "libc.h"

//100%
INCLUDE_ASM("ui/all_in_one_ui", __sti__all_in_one_ui_cpp);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
extern void* gUISoundNull;
#else
extern cUISoundInterface gUISoundNull;
#endif /* RETAIL_VTABLES */


CFM_SAV_DECLARE(ui)


/**
 * Constructs or tears down the UI module's static objects (g++'s static initialisation and destruction routine).
 *
 * Only when @p priority is 0xFFFF: with @p initialize set it constructs 59 tARGB colour constants (cfm_sav_*, A/R/G/B,
 * many 1/1/1/1 or 1/0/0/0), constructs the null UI sound interface gUISoundNull with
 * cUISoundInterface::cUISoundInterface and sets kDefaultShadowOffset, the default text shadow offset that uitext copies
 * into each font, to (2, 2). With @p initialize clear it only puts the base sound-interface vtable
 * cUISoundInterface_vtbl back into gUISoundNull (its destructor). The static initialiser func_003A6648 calls it with
 * (1, 0xFFFF), the static destructor func_003A6668 with (0, 0xFFFF).
 *
 * @param initialize  non-zero to construct, zero to destroy
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void __sti__all_in_one_ui_cpp(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY) {
        if (initialize != 0) {
        CFM_SAV_CONSTRUCT(ui);
            new (&gUISoundNull) cUISoundInterface;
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
INCLUDE_ASM("ui/all_in_one_ui", __12cUIAnimation);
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
INCLUDE_ASM("ui/all_in_one_ui", getHashName__C12cUIAnimation);
#ifdef SKIP_ASM
/**
 * Returns the animation's hash name: the word at +0x8 of the animation header its first member points to.
 *
 * @return the header's hash id
 */
int cUIAnimation::getHashName() const
{
    return mpAnimHeader->mHashID;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setFrameNumber__12cUIAnimations);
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
INCLUDE_ASM("ui/all_in_one_ui", cListOperator__cListOperator);
#ifdef SKIP_ASM
/**
 * Destroys a list operator: restores cListOperator's vtable pointer, then frees the object when asked to.
 *
 * List operators are the functor objects the UI applies to each node of a list (cUIGroup::setFocus uses a
 * cListOpSetFocus).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cListOperator__cListOperator(cListOperator* self, int flags)
{
    self->cListOperator::~cListOperator();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", cListNode_cListNode);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", cListNode__cListNode);
#ifdef SKIP_ASM
extern "C" void cListNode_destroyListNode(cListNode* self);


/**
 * Destroys a list node: restores cListNode_vtbl, unlinks it (cListNode_destroyListNode, cListNode::~cListNode) and frees it when
 * bit 0 of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cListNode__cListNode(cListNode* self, int flags)
{
    self->cListNode::~cListNode();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif


//100%
INCLUDE_ASM("ui/all_in_one_ui", cListNode_prev);
#ifdef SKIP_ASM
/**
 * Returns the list node's previous node (mpPrev).
 *
 * @return mpPrev
 */
cListNode* cListNode::prev()
{
    return mpPrev;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cListNode_next);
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
INCLUDE_ASM("ui/all_in_one_ui", cListNode_setPrev);
#ifdef SKIP_ASM
/**
 * Sets the list node's previous node (mpPrev) to @p prev.
 *
 * @param prev  the new previous node
 */
void cListNode::setPrev(cListNode* prev)
{
    mpPrev = prev;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cListNode_setNext);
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
INCLUDE_ASM("ui/all_in_one_ui", cListNode_destroyListNode);
#ifdef SKIP_ASM
/**
 * Unlinks the node from its list (cListNode_removeFromList).
 */
void cListNode::destroyListNode()
{
    removeFromList();
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", cList__cList);
#ifdef SKIP_ASM
/**
 * Destroys a list: restores cList's vtable, destroys its nodes, then unlinks its end and start sentinel
 * nodes.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cList__cList(cList* self, int flags)
{
    self->cList::~cList();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIThing_cUIThing1);
#ifdef SKIP_ASM
extern "C" tAttrThing* __10tAttrThing(tAttrThing* f);
extern void* cUIThing_vtbl_view[] __asm__("cUIThing_vtbl");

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
    VPTR_OF(cListNode, this) = cUIThing_vtbl_view;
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
INCLUDE_ASM("ui/all_in_one_ui", isPlayingAnimation__8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", getAnimation__8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", isHorizontal__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns whether the UI thing is horizontal: 1 when the orientation bit (mAttr bit 0) is clear.
 *
 * @return 1 for horizontal, 0 for vertical
 */
bool cUIThing::isHorizontal() const
{
    return mAttr.mOrientation == kORIENTATION_HORIZONTAL;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isVertical__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns whether the UI thing is vertical: the orientation bit (mAttr bit 0).
 *
 * @return 1 for vertical, 0 for horizontal
 */
bool cUIThing::isVertical() const
{
    return mAttr.mOrientation == kORIENTATION_VERTICAL;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isActive__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's active flag (mAttr bit 1).
 *
 * @return 1 when active, else 0
 */
bool cUIThing::isActive() const
{
    return mAttr.mActive;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isCached__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's cached flag (mAttr bit 2).
 *
 * @return 1 when cached, else 0
 */
bool cUIThing::isCached() const
{
    return mAttr.mCached;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isEnabled__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's enabled flag (mAttr bit 3).
 *
 * @return 1 when enabled, else 0
 */
bool cUIThing::isEnabled() const
{
    return mAttr.mEnabled;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isFocused__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's focused flag (mAttr bit 4).
 *
 * @return 1 when focused, else 0
 */
bool cUIThing::isFocused() const
{
    return mAttr.mFocused;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isStatic__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's static flag (mAttr bit 5).
 *
 * @return 1 when static, else 0
 */
bool cUIThing::isStatic() const
{
    return mAttr.mStatic;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isVisible__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's visible flag (mAttr bit 6).
 *
 * @return 1 when visible, else 0
 */
bool cUIThing::isVisible() const
{
    return mAttr.mVisible;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isWrap__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's wrap flag (mAttr bit 7).
 *
 * @return 1 when wrapping is on, else 0
 */
bool cUIThing::isWrap() const
{
    return mAttr.mWrap;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setActive__8cUIThingb);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as active or not.
 *
 * Sets mActive, bit 1 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setActive(bool enable)
{
    mAttr.mActive = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setCached__8cUIThingb);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as cached or not.
 *
 * Sets mCached, bit 2 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setCached(bool enable)
{
    mAttr.mCached = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setEnabled__8cUIThingb);
#ifdef SKIP_ASM
/**
 * Marks a UI thing as enabled or not.
 *
 * Sets mEnabled, bit 3 of the attribute word mAttr, to @p enable != 0.
 *
 * @param enable  nonzero to set the flag, 0 to clear it
 */
void cUIThing::setEnabled(bool enable)
{
    mAttr.mEnabled = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setFocus__8cUIThingi);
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
INCLUDE_ASM("ui/all_in_one_ui", setStatic__8cUIThingi);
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
INCLUDE_ASM("ui/all_in_one_ui", setVisible__8cUIThingi);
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
INCLUDE_ASM("ui/all_in_one_ui", setWrap__8cUIThingb);
#ifdef SKIP_ASM
/**
 * Sets the wrap flag (mWrap, bit 7 of mAttr).
 *
 * @param enable  non-zero to wrap
 */
void cUIThing::setWrap(bool enable)
{
    mAttr.mWrap = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getMiscData__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's caller-defined data word (mMiscData).
 *
 * @return mMiscData
 */
int cUIThing::getMiscData() const
{
    return (mMiscData);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIThing_setMiscData);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIThing_setOrientation);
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
INCLUDE_ASM("ui/all_in_one_ui", setColour__8cUIThingRC5tARGB);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIThing_getColour);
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
INCLUDE_ASM("ui/all_in_one_ui", getColour1__8cUIThingR5tARGB);
#ifdef SKIP_ASM
/**
 * Copies the UI thing's colour (mColour) into @p out.
 *
 * @param out  receives the colour (a, r, g, b)
 */
void cUIThing::getColour1(tARGB& out)
{
    out = *(&mColour);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setRadAngle__8cUIThingf);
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
INCLUDE_ASM("ui/all_in_one_ui", getRadAngle__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's rotation in radians (mAngle.z).
 *
 * @return mAngle.z
 */
float cUIThing::getRadAngle() const
{
    return (mAngle.z);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIThing_getDrawLayer);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIThing_setDrawLayer);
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
INCLUDE_ASM("ui/all_in_one_ui", setPivot__8cUIThingUc);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's pivot (mAttr bits 13-18) to the low 6 bits of @p pivot.
 *
 * @param pivot  the pivot code (0..63; tAttrThing::tAttrThing starts it at 9)
 */
void cUIThing::setPivot(unsigned char pivot)
{
    mAttr.mPivot = pivot;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getPivot__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's pivot (mAttr bits 13-18, 0..63).
 *
 * @return the pivot code
 */
int cUIThing::getPivot() const
{
    return mAttr.mPivot;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setHashName__8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Sets the UI thing's hash name (mHashName) to @p hashName.
 *
 * @param hashName  the hashed name
 */
void cUIThing::setHashName(unsigned int hashName)
{
    mHashName = hashName;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getHashName__C8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's hash name (mHashName).
 *
 * @return mHashName
 */
int cUIThing::getHashName() const
{
    return (mHashName);
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onInput__8cUIThingPC8cUIInput);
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
INCLUDE_ASM("ui/all_in_one_ui", updateLocale__8cUIThing);
#ifdef SKIP_ASM
/**
 * Does nothing: cUIThing's updateLocale has an empty body.
 */
void cUIThing::updateLocale()
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", render2D__8cUIThingff);
#ifdef SKIP_ASM
/**
 * Draws nothing: cUIThing's render2D has an empty body.
 */
void cUIThing::render2D(float, float)
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", render3D__8cUIThingP16cUIRenderContext);
#ifdef SKIP_ASM
/**
 * Draws nothing: cUIThing's render3D has an empty body.
 */
void cUIThing::render3D(cUIRenderContext*)
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setParent__8cUIThingP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", getParent__8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", getPosition__C8cUIThingR8t3Vector);
#ifdef SKIP_ASM
/**
 * Copies mPosition into @p out.
 *
 * @param out  receives the position
 */
void cUIThing::getPosition(t3Vector& out) const
{
    out = *(&mPosition);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setPosition__8cUIThingRC8t3Vector);
#ifdef SKIP_ASM
/**
 * Sets mPosition from @p out.
 *
 * @param out  the new position (read, despite its name; On Tour vec)
 */
void cUIThing::setPosition(const t3Vector& out)
{
    *(&mPosition) = out;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getScale__C8cUIThingR8t3Vector);
#ifdef SKIP_ASM
/**
 * Copies mScale into @p out.
 *
 * @param out  receives the scale
 */
void cUIThing::getScale(t3Vector& out) const
{
    out = *(&mScale);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setScale__8cUIThingRC8t3Vector);
#ifdef SKIP_ASM
/**
 * Sets mScale from @p out.
 *
 * @param out  the new scale (read, despite its name; On Tour vec)
 */
void cUIThing::setScale(const t3Vector& out)
{
    *(&mScale) = out;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getScreen__8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIThing_getSize);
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
INCLUDE_ASM("ui/all_in_one_ui", setSize__8cUIThingRC8t3Vector);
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
INCLUDE_ASM("ui/all_in_one_ui", cListOpOnInput__cListOpOnInput);
#ifdef SKIP_ASM
/**
 * Destroys an on-input list operator: restores the base cListOperator vtable, then frees the object when asked
 * to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cListOpOnInput__cListOpOnInput(cListOpOnInput* self, int flags)
{
    self->cListOpOnInput::~cListOpOnInput();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", cListOpOnInput_onListNode);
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
INCLUDE_ASM("ui/all_in_one_ui", cListOpSetFocus__cListOpSetFocus);
#ifdef SKIP_ASM
/**
 * Destroys a set-focus list operator: restores the base cListOperator vtable, then frees the object when asked
 * to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cListOpSetFocus__cListOpSetFocus(cListOpSetFocus* self, int flags)
{
    self->cListOpSetFocus::~cListOpSetFocus();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", cListOpSetFocus_onListNode);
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


//100%
INCLUDE_ASM("ui/all_in_one_ui", cUISoundInterface__cUISoundInterface1);
#ifdef SKIP_ASM
/**
 * Destroys a UI sound interface: puts back the base sound-interface vtable cUISoundInterface_vtbl and frees the object with
 * operator_delete when bit 0 of @p flags is set.
 *
 * The same code as cUISoundInterface__cUISoundInterface (fe/all_in_one_festate), which cUISoundInterface_vtbl's slot
 * points to; nothing in
 * retail references this copy.
 *
 * @param flags  bit 0 set to free the memory
 */
extern "C" void cUISoundInterface__cUISoundInterface1(cUISoundInterface* self, int flags)
{
    self->cUISoundInterface::~cUISoundInterface();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUISoundInterface_playSound1);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function: the base UI sound interface's play-sound method, a copy of
 * cUISoundInterface::playSound). Nothing in retail references this copy.
 */
extern "C" void cUISoundInterface_playSound1(void) {

}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUISoundInterface_soundInitialize1);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function: the base UI sound interface's initialise method, a copy of
 * cUISoundInterface::soundInitialize). Nothing in retail references this copy.
 */
extern "C" void cUISoundInterface_soundInitialize1(void) {

}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUISoundInterface_soundShutdown1);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function: the base UI sound interface's shutdown method, a copy of
 * cUISoundInterface::soundShutdown). Nothing in retail references this copy.
 */
extern "C" void cUISoundInterface_soundShutdown1(void) {

}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIIcon1__7cUIIcon);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a, int b);
extern "C" void* tAttrIcon_tAttrIcon1(void* p);

/**
 * Constructs a cUIIcon with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIIcon_vtbl and constructs
 * the tAttrIcon word mAttrIcon (+0x74) with tAttrIcon_tAttrIcon1.
 *
 * Unlike cUIIcon::cUIIcon it leaves mTextureID and mpTextureElem unset. Nothing in retail calls it.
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
INCLUDE_ASM("ui/all_in_one_ui", __7cUIIconP9cUIScreenP8cUIThing);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", _$_7cUIIcon);
#ifdef SKIP_ASM
/**
 * Destroys an icon widget; it owns nothing of its own, so its cUIThing part does the work and frees it when asked.
 */
cUIIcon::~cUIIcon()
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", getType__7cUIIcon);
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
INCLUDE_ASM("ui/all_in_one_ui", tAttrIcon_tAttrIcon);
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
INCLUDE_ASM("ui/all_in_one_ui", isTiled__C7cUIIcon);
#ifdef SKIP_ASM
/**
 * Returns whether the icon is drawn tiled (mAttrIcon bit 0, mIconTiled).
 *
 * @return 1 when tiled, else 0
 */
bool cUIIcon::isTiled() const
{
    return mAttrIcon.mIconTiled;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setTiled__7cUIIconb);
#ifdef SKIP_ASM
/**
 * Sets the icon's tiled flag (mAttrIcon bit 0, mIconTiled) to @p tiled != 0.
 *
 * @param tiled  non-zero to draw the texture tiled
 */
void cUIIcon::setTiled(bool tiled)
{
    mAttrIcon.mIconTiled = tiled != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isIconFlip__C7cUIIcon);
#ifdef SKIP_ASM
/**
 * Returns the icon's flip flag (mAttrIcon bit 1, mIconFlip).
 *
 * @return 1 when flipped, else 0
 */
bool cUIIcon::isIconFlip() const
{
    return mAttrIcon.mIconFlip;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setIconFlip__7cUIIconb);
#ifdef SKIP_ASM
/**
 * Sets the icon's flip flag (mAttrIcon bit 1, mIconFlip) to the low bit of @p enable.
 *
 * @param enable  1 to flip the icon, 0 not to
 */
void cUIIcon::setIconFlip(bool enable)
{
    mAttrIcon.mIconFlip = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isIconRotate__C7cUIIcon);
#ifdef SKIP_ASM
/**
 * Returns whether the icon is drawn rotated: whether its 2-bit rotate field (mAttrIcon bits 2-3, mIconRotate) is
 * non-zero.
 *
 * @return true when rotated, else false
 */
bool cUIIcon::isIconRotate() const
{
    return mAttrIcon.mIconRotate != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setIconRotate__7cUIIconb);
#ifdef SKIP_ASM
/**
 * Sets the icon's rotate field (mAttrIcon bits 2-3, mIconRotate) to 1 when @p enable is non-zero, else to 0 (the field
 * is written through a bool bitfield, so the value 2 is never stored).
 *
 * @param enable  non-zero to draw the icon rotated
 */
void cUIIcon::setIconRotate(bool enable)
{
    mAttrIcon.mIconRotate = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getElement__C7cUIIcon);
#ifdef SKIP_ASM
/**
 * Returns the icon's texture element (mpTextureElem; null when the icon draws by texture id).
 *
 * @return mpTextureElem
 */
const cTextureElement* cUIIcon::getElement() const
{
    return mpTextureElem;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setElement__7cUIIconPC15cTextureElement);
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
INCLUDE_ASM("ui/all_in_one_ui", getTexture__C7cUIIcon);
#ifdef SKIP_ASM
/**
 * Returns the icon's texture id (mTextureID; -1 when it draws a texture element instead).
 *
 * @return mTextureID
 */
int cUIIcon::getTexture() const
{
    return (mTextureID);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setTexture__7cUIIconi);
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
INCLUDE_ASM("ui/all_in_one_ui", getTileUV__7cUIIcon);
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
INCLUDE_ASM("ui/all_in_one_ui", setTileUV__7cUIIconG8t2Vector);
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
INCLUDE_ASM("ui/all_in_one_ui", setTileUV__7cUIIconff);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIGroup1__8cUIGroup);
#ifdef SKIP_ASM
extern "C" void* cList_cList(void* p);
extern void* cUIGroup_vtbl_view[] __asm__("cUIGroup_vtbl");

/**
 * Constructs a cUIGroup with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIGroup_vtbl and
 * constructs the child list mList (+0x74) with cList_cList.
 *
 * Nothing in retail calls it; cUIScreen::createObjectByStruct uses cUIGroup_cUIGroup.
 *
 * @return the object
 */
void* cUIGroup::cUIGroup1()
{
    return new (this) cUIGroup;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIGroup_cUIGroup);
#ifdef SKIP_ASM
/**
 * Constructs a UI group: the cUIThing constructor (cUIThing_cUIThing; the screen and parent pass through in $a1 / $a2),
 * cUIGroup_vtbl and its child list at +0x74 (cList::cList).
 *
 * @return @p self
 */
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
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIGroup__cUIGroup);
#ifdef SKIP_ASM
// PORT: called here for its side effect only; declared void so the scheduling matches.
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
    VPTR_OF(cListNode, self) = cUIGroup_vtbl_view;
    VPTR_OF(cList, &self->mList) = cList_vtbl;
    self->mList.destroyList();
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
INCLUDE_ASM("ui/all_in_one_ui", getType__8cUIGroup);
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
INCLUDE_ASM("ui/all_in_one_ui", first__8cUIGroup);
#ifdef SKIP_ASM
/**
 * Returns the group's first child: cList_first__FP5cList on its child list mList (+0x74).
 *
 * @return the first node, or 0 when the list is empty
 */
cListNode* cUIGroup::first()
{
    return mList.first();
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", last__8cUIGroup);
#ifdef SKIP_ASM
/**
 * Returns the group's last child: cList_last (the list's last node) on its child list mList (+0x74).
 *
 * @return the last node, or 0 when the list is empty
 */
int* cUIGroup::last()
{
    return mList.last();
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getByIndex__8cUIGroupi);
#ifdef SKIP_ASM
/**
 * Returns the group's child at an index: cList_getByIndex on its child list mList (+0x74).
 *
 * @param index  zero-based position
 * @return the node, or 0 when the list is shorter
 */
cListNode* cUIGroup::getByIndex(int index)
{
    return mList.getByIndex(index);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", addToFront__8cUIGroupP9cListNode);
#ifdef SKIP_ASM
/**
 * Links a node at the front of the group's child list: cList_addToFront__FP5cListP9cListNode on mList (+0x74).
 *
 * @param node  the node to link
 */
void cUIGroup::addToFront(cListNode* node)
{
    mList.addToFront(node);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", addToEnd__8cUIGroupP9cListNode);
#ifdef SKIP_ASM
/**
 * Links a node at the end of the group's child list: cList_addToEnd__FP5cListP9cListNode on mList (+0x74).
 *
 * @param node  the node to link
 */
void cUIGroup::addToEnd(cListNode* node)
{
    mList.addToEnd(node);
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", traverseFlat__8cUIGroupP13cListOperator);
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
INCLUDE_ASM("ui/all_in_one_ui", traverseRecurse__8cUIGroupP13cListOperator);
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
INCLUDE_ASM("ui/all_in_one_ui", __7cUIMenuP9cUIScreenP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIMenu__cUIMenu);
#ifdef SKIP_ASM
// PORT: called here for its side effect only; declared void so the scheduling matches.
// PORT: the unit declares cUIThing__cUIThing with one argument; the dtor chain passes the delete flag too.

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
    VPTR_OF(cListNode, self) = cUIGroup_vtbl_view;
    VPTR_OF(cList, &self->mList) = cList_vtbl;
    self->mList.destroyList();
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
INCLUDE_ASM("ui/all_in_one_ui", getType__7cUIMenu);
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
INCLUDE_ASM("ui/all_in_one_ui", __9tAttrMenu);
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
INCLUDE_ASM("ui/all_in_one_ui", isFlipInput__C7cUIMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu's flip-input flag (mAttrMenu bit 1, mFlipInput).
 *
 * @return 1 when input is flipped, else 0
 */
bool cUIMenu::isFlipInput() const
{
    return mAttrMenu.mFlipInput;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setFlipInput__7cUIMenub);
#ifdef SKIP_ASM
/**
 * Sets the menu's flip-input flag (mAttrMenu bit 1, mFlipInput) to the low bit of @p enable.
 *
 * @param enable  1 to flip the menu's input directions, 0 not to
 */
void cUIMenu::setFlipInput(bool enable)
{
    mAttrMenu.mFlipInput = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isDisableDirSound__C7cUIMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu's disable-direction-sound flag (mAttrMenu bit 3, mDisableDirSound): when set the menu stays silent
 * as the selection moves.
 *
 * @return 1 when the direction sound is off, else 0
 */
bool cUIMenu::isDisableDirSound() const
{
    return mAttrMenu.mDisableDirSound;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setDisableDirSound__7cUIMenub);
#ifdef SKIP_ASM
/**
 * Stores bit 0 of @p enable in mAttrMenu.mDisableDirSound (no sound when the selection moves).
 *
 * @param enable  nonzero (odd) to silence direction changes (On Tour bool a)
 */
void cUIMenu::setDisableDirSound(bool enable)
{
    mAttrMenu.mDisableDirSound = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isCreateThead__C7cUIMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu's create-thread flag (mAttrMenu bit 0, mCreateThread), which cUIMenu::onInputChangeItem passes on to
 * cUIMenu::setSelected.
 *
 * @return 1 when set, else 0
 */
bool cUIMenu::isCreateThead() const
{
    return mAttrMenu.mCreateThread;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setCreateThread__7cUIMenui);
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
INCLUDE_ASM("ui/all_in_one_ui", getScrollIndex__C7cUIMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu's current item index (mScrollItemCurrent).
 *
 * @return mScrollItemCurrent
 */
unsigned char cUIMenu::getScrollIndex() const
{
    return (mScrollItemCurrent);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getScrollOffset__C7cUIMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu's scroll offset (mScrollItemOffset), the first item shown.
 *
 * @return mScrollItemOffset
 */
unsigned char cUIMenu::getScrollOffset() const
{
    return (mScrollItemOffset);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getScrollNum__C7cUIMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu's item count (mScrollItemNum).
 *
 * @return mScrollItemNum
 */
unsigned char cUIMenu::getScrollNum() const
{
    return (mScrollItemNum);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setScrollIndex__7cUIMenuUc);
#ifdef SKIP_ASM
/**
 * Sets the menu's current item index (mScrollItemCurrent) to @p scrollItemCurrent, without touching the selection.
 *
 * @param scrollItemCurrent  the new index
 */
void cUIMenu::setScrollIndex(unsigned char scrollItemCurrent)
{
    mScrollItemCurrent = scrollItemCurrent;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setScrollNum__7cUIMenuUc);
#ifdef SKIP_ASM
/**
 * Sets the menu's item count (mScrollItemNum) to @p scrollItemNum.
 *
 * @param scrollItemNum  the new count
 */
void cUIMenu::setScrollNum(unsigned char scrollItemNum)
{
    mScrollItemNum = scrollItemNum;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setScrollOffset__7cUIMenuUc);
#ifdef SKIP_ASM
/**
 * Sets the menu's scroll offset (mScrollItemOffset, the first item shown) to @p scrollItemOffset.
 *
 * @param scrollItemOffset  the new offset
 */
void cUIMenu::setScrollOffset(unsigned char scrollItemOffset)
{
    mScrollItemOffset = scrollItemOffset;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getSelected__C7cUIMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu's selected item (mpSelected).
 *
 * @return mpSelected
 */
cUIThing* cUIMenu::getSelected() const
{
    return mpSelected;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getSelectedIndex__C7cUIMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu's selected item index (mScrollItemCurrent, the same byte cUIMenu::getScrollIndex returns).
 *
 * @return mScrollItemCurrent
 */
unsigned char cUIMenu::getSelectedIndex() const
{
    return (mScrollItemCurrent);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIPair1__7cUIPair);
#ifdef SKIP_ASM
extern "C" void* __9tAttrPair(tAttrPair* p);

/**
 * Constructs a cUIPair with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIPair_vtbl and constructs
 * mAttrPair (+0x74) with tAttrPair::tAttrPair.
 *
 * Unlike cUIPair::cUIPair it leaves mpEntry / mpWidget unset. Nothing in retail calls it.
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
INCLUDE_ASM("ui/all_in_one_ui", __7cUIPairP9cUIScreenP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", _$_7cUIPair);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", getType__7cUIPair);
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
INCLUDE_ASM("ui/all_in_one_ui", __9tAttrPair);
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
INCLUDE_ASM("ui/all_in_one_ui", getEntry__C7cUIPair);
#ifdef SKIP_ASM
/**
 * Returns the pair's entry (label) object (mpEntry).
 *
 * @return mpEntry
 */
cUIThing* cUIPair::getEntry() const
{
    return mpEntry;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setEntry__7cUIPairP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", getWidget__C7cUIPair);
#ifdef SKIP_ASM
/**
 * Returns the pair's widget (value) object (mpWidget).
 *
 * @return mpWidget
 */
cUIThing* cUIPair::getWidget() const
{
    return mpWidget;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setWidget__7cUIPairP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIListBox1__10cUIListBox);
#ifdef SKIP_ASM
extern "C" void *__13tListBoxEntry(tListBoxEntry* arg0);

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
INCLUDE_ASM("ui/all_in_one_ui", _$_10cUIListBox);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", getType__10cUIListBox);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a list box object.
 *
 * Virtual slot 22, as for every cUIThing type (cUIIcon::getType returns 0x11).
 *
 * @return always 0x12 (18)
 */
char cUIListBox::getType()
{
    return 18;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setFontIndex__10cUIListBoxUc);
#ifdef SKIP_ASM
/**
 * Sets the list box's font index (mAttrListBox bits 0-1, mFont) to the low two bits of @p font.
 *
 * @param font  the font index (0..3)
 */
void cUIListBox::setFontIndex(unsigned char font)
{
    mAttrListBox.mFont = font;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", hasShadow__C10cUIListBox);
#ifdef SKIP_ASM
/**
 * Returns whether the list box draws its text with a shadow (mAttrListBox bit 2, mShadow).
 *
 * @return 1 when shadowed, else 0
 */
bool cUIListBox::hasShadow() const
{
    return mAttrListBox.mShadow;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setShadow__10cUIListBoxb);
#ifdef SKIP_ASM
/**
 * Sets the shadow flag (mShadow, bit 2 of mAttrListBox).
 *
 * @param enable  non-zero to draw a shadow
 */
void cUIListBox::setShadow(bool enable)
{
    mAttrListBox.mShadow = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", getUseStaticColour__C10cUIListBox);
#ifdef SKIP_ASM
/**
 * Returns whether the list box uses its static colour (mAttrListBox bit 5, mStaticColour).
 *
 * @return 1 when set, else 0
 */
bool cUIListBox::getUseStaticColour() const
{
    return mAttrListBox.mStaticColour;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setUseStaticColour__10cUIListBoxb);
#ifdef SKIP_ASM
/**
 * Sets the static-colour flag (mStaticColour, bit 5 of mAttrListBox).
 *
 * @param enable  non-zero to draw in mStaticColour
 */
void cUIListBox::setUseStaticColour(bool enable)
{
    mAttrListBox.mStaticColour = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", isWrapping__C10cUIListBox);
#ifdef SKIP_ASM
/**
 * Returns whether the list box wraps around at its ends: the cUIThing wrap flag (mAttr bit 7).
 *
 * @return 1 when wrapping, else 0
 */
bool cUIListBox::isWrapping() const
{
    return mAttr.mWrap;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setWrapping__10cUIListBoxb);
#ifdef SKIP_ASM
/**
 * Sets the list box's wrap flag (cUIThing mAttr bit 7) to the low bit of @p enable.
 *
 * @param enable  1 to wrap around at the ends, 0 not to
 */
void cUIListBox::setWrapping(bool enable)
{
    mAttr.mWrap = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setShadowColour__10cUIListBoxP5tARGB);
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
INCLUDE_ASM("ui/all_in_one_ui", setStaticColour__10cUIListBoxP5tARGB);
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
INCLUDE_ASM("ui/all_in_one_ui", getCurrentEntryIndex__C10cUIListBox);
#ifdef SKIP_ASM
/**
 * Returns the index of the list box's current entry (mCurrentEntry).
 *
 * @return mCurrentEntry
 */
unsigned char cUIListBox::getCurrentEntryIndex() const
{
    return (mCurrentEntry);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getNumEntries__10cUIListBox);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIState_cUIState2);
#ifdef SKIP_ASM
extern "C" void* __10tAttrState(tAttrState* p);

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
INCLUDE_ASM("ui/all_in_one_ui", setHashName__8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Sets the state's hash name (mHashName, the state id) to @p hashName.
 *
 * @param hashName  the hashed name
 */
void cUIState::setHashName(unsigned int hashName)
{
    mHashName = hashName;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getHashName__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's hash name (mHashName, the state id).
 *
 * @return mHashName
 */
int cUIState::getHashName() const
{
    return (mHashName);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getEngine__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", setCurrentCtrl__8cUIStatec);
#ifdef SKIP_ASM
/**
 * Sets the state's current controller (mCurrentCtrl) to @p currentCtrl.
 *
 * @param currentCtrl  the controller index (-1 for none)
 */
void cUIState::setCurrentCtrl(char currentCtrl)
{
    mCurrentCtrl = currentCtrl;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getCurrentCtrl__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", setAllCtrlBits__8cUIStateUc);
#ifdef SKIP_ASM
/**
 * Sets the state's whole controller bit mask (mCtrlBits) to @p ctrlBits.
 *
 * @param ctrlBits  one bit per controller that may drive the state
 */
void cUIState::setAllCtrlBits(unsigned char ctrlBits)
{
    mCtrlBits = ctrlBits;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getCtrlBitMask__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's controller bit mask (mCtrlBits).
 *
 * @return mCtrlBits
 */
unsigned char cUIState::getCtrlBitMask() const
{
    return (mCtrlBits);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getMiscData__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", setMiscData__8cUIStatei);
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
INCLUDE_ASM("ui/all_in_one_ui", getMode__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's mode (mAttrState bits 8-13, read from byte +0x1D; the constructors start it at 2).
 *
 * @return the mode (0..63)
 */
int cUIState::getMode() const
{
    return ((unsigned char*)&mAttrState)[1] & 0x3F; // byte 1 of the little-endian word: bits 8-15
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setMode__8cUIStateUc);
#ifdef SKIP_ASM
/**
 * Sets the state's mode (mAttrState bits 8-13) to the low six bits of @p mode.
 *
 * @param mode  the mode (0..63)
 */
void cUIState::setMode(unsigned char mode)
{
    mAttrState = (int) (((mAttrState) & ~0x3F00) | ((mode & 0x3F) << 8));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isFirstTime__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's first-time flag (mAttrState bit 4).
 *
 * @return 1 when set, else 0
 */
int cUIState::isFirstTime() const
{
    return ((int) (mAttrState) >> 4) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setFirstTime__8cUIStateb);
#ifdef SKIP_ASM
/**
 * Sets the state's first-time flag (mAttrState bit 4) to the low bit of @p firstTime.
 *
 * @param firstTime  1 to set the flag, 0 to clear it
 */
void cUIState::setFirstTime(bool firstTime)
{
    mAttrState = (int) (((mAttrState) & ~0x10) | ((firstTime & 1) * 0x10));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isEnabled__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's enabled flag (mAttrState bit 5).
 *
 * @return 1 when enabled, else 0
 */
int cUIState::isEnabled() const
{
    return ((int) (mAttrState) >> 5) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setEnabled__8cUIStateb);
#ifdef SKIP_ASM
/**
 * Sets the state's enabled flag (mAttrState bit 5) to the low bit of @p enabled.
 *
 * @param enabled  1 to enable the state, 0 to disable it
 */
void cUIState::setEnabled(bool enabled)
{
    mAttrState = (int) (((mAttrState) & ~0x20) | ((enabled & 1) << 5));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isPushCheck__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's push-check flag (mAttrState bit 14).
 *
 * @return 1 when set, else 0
 */
int cUIState::isPushCheck() const
{
    return ((int) (mAttrState) >> 0xE) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setPushCheck__8cUIStateb);
#ifdef SKIP_ASM
/**
 * Sets the state's push-check flag (mAttrState bit 14) to the low bit of @p pushCheck.
 *
 * @param pushCheck  1 to set the flag, 0 to clear it
 */
void cUIState::setPushCheck(bool pushCheck)
{
    mAttrState = (int) (((mAttrState) & ~0x4000) | ((pushCheck & 1) << 0xE));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isPopFloor__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", setPopFloor__8cUIStatei);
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
INCLUDE_ASM("ui/all_in_one_ui", isExplicit__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's explicit flag (mAttrState bit 6).
 *
 * @return 1 when set, else 0
 */
int cUIState::isExplicit() const
{
    return ((int) (mAttrState) >> 6) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setExplicit__8cUIStateb);
#ifdef SKIP_ASM
/**
 * Sets the state's explicit flag (mAttrState bit 6) to the low bit of @p isExplicit.
 *
 * @param isExplicit  1 to set the flag, 0 to clear it
 */
void cUIState::setExplicit(bool isExplicit)
{
    mAttrState = (int) (((mAttrState) & ~0x40) | ((isExplicit & 1) << 6));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isPendingDelete__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's pending-delete flag (mAttrState bit 7).
 *
 * @return 1 when set, else 0
 */
int cUIState::isPendingDelete() const
{
    int pendingBits = mAttrState >> 7;
    return pendingBits & 1;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setPendingDelete__8cUIStateb);
#ifdef SKIP_ASM
/**
 * Sets the state's pending-delete flag (mAttrState bit 7) to the low bit of @p pendingDelete.
 *
 * @param pendingDelete  1 to set the flag, 0 to clear it
 */
void cUIState::setPendingDelete(bool pendingDelete)
{
    mAttrState = (int) (((mAttrState) & ~0x80) | ((pendingDelete & 1) << 7));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", hasPopup__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns whether the state has a popup open: whether its 2-bit popup count (mAttrState bits 1-2) is non-zero.
 *
 * @return true when the count is non-zero, else false
 */
bool cUIState::hasPopup() const
{
    return ((mAttrState) & 6) != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", numPopup__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's popup count (mAttrState bits 1-2, 0..3).
 *
 * @return the popup count
 */
int cUIState::numPopup() const
{
    return ((unsigned int) ((unsigned int)mAttrState) >> 1) & 3;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setHasPopup__8cUIStateUc);
#ifdef SKIP_ASM
/**
 * Sets the state's popup count (mAttrState bits 1-2) to the low two bits of @p popupCount.
 *
 * @param popupCount  the count (0..3)
 */
void cUIState::setHasPopup(unsigned char popupCount)
{
    mAttrState = (int) (((mAttrState) & ~6) | ((popupCount & 3) * 2));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", incrementPopup__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", decrementPopup__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", isPopup__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns whether the state is a popup (mAttrState bit 0).
 *
 * @return 1 for a popup, else 0
 */
int cUIState::isPopup() const
{
    return (mAttrState) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setPopup__8cUIStateb);
#ifdef SKIP_ASM
/**
 * Sets the state's popup flag (mAttrState bit 0) to the low bit of @p isPopup.
 *
 * @param isPopup  1 to mark the state as a popup, 0 not to
 */
void cUIState::setPopup(bool isPopup)
{
    mAttrState = (int) (((mAttrState) & ~1) | (isPopup & 1));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isVisible__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the state's visible flag (mAttrState bit 3).
 *
 * @return 1 when visible, else 0
 */
int cUIState::isVisible() const
{
    return ((int) (mAttrState) >> 3) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setVisible__8cUIStateb);
#ifdef SKIP_ASM
/**
 * Sets the state's visible flag (mAttrState bit 3) to the low bit of @p visible.
 *
 * @param visible  1 to show the state, 0 to hide it
 */
void cUIState::setVisible(bool visible)
{
    mAttrState = (int) (((mAttrState) & ~8) | ((visible & 1) * 8));
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onCreateScreen__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", onGainTransition__8cUIStateb);
#ifdef SKIP_ASM
/**
 * Does nothing for the base UI state's gain transition.
 *
 * @return always 0
 */
bool cUIState::onGainTransition(bool)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onInputBegin__8cUIStateP8cUIInput);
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
INCLUDE_ASM("ui/all_in_one_ui", onLoseTransition__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", onLoseFocus__8cUIStateP8cUIState);
#ifdef SKIP_ASM
/**
 * Default handler for a state losing focus; does nothing.
 */
void cUIState::onLoseFocus(cUIState*)
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onPreRender2D__8cUIState);
#ifdef SKIP_ASM
/**
 * Default hook called before a state's screens are drawn; does nothing.
 */
void cUIState::onPreRender2D()
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onScreenEvent__8cUIStateP9cUIScreenUi);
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
INCLUDE_ASM("ui/all_in_one_ui", setParentState__8cUIStateP8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", getParentState__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", getScreen__8cUIState);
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
INCLUDE_ASM("ui/all_in_one_ui", setUserNum__8cUIStatec);
#ifdef SKIP_ASM
/**
 * Sets the user (player) number the state belongs to (mUserNum) to @p userNum.
 *
 * @param userNum  the user number (-1 for none)
 */
void cUIState::setUserNum(char userNum)
{
    mUserNum = userNum;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getUserNum__C8cUIState);
#ifdef SKIP_ASM
/**
 * Returns the user (player) number the state belongs to (mUserNum, sign-extended; -1 for none).
 *
 * @return mUserNum
 */
signed char cUIState::getUserNum() const
{
    return (mUserNum);
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onPopupEvent__8cUIStateP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Ignores popup events: the base UI state's onPopupEvent has an empty body.
 */
void cUIState::onPopupEvent(cUIState*, unsigned int)
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onWidgetCreate__8cUIStateP8cUIThing);
#ifdef SKIP_ASM
/**
 * Does nothing: the base UI state's onWidgetCreate has an empty body.
 */
void cUIState::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onWidgetEvent__8cUIStateP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Ignores widget events: the base UI state's onWidgetEvent has an empty body.
 */
void cUIState::onWidgetEvent(cUIThing*, unsigned int)
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", onWidgetMenu__8cUIStateP7cUIMenuUiUi);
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
INCLUDE_ASM("ui/all_in_one_ui", onWidgetPair__8cUIStateP7cUIPairUi);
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
INCLUDE_ASM("ui/all_in_one_ui", onWidgetListBox__8cUIStateP10cUIListBoxUi);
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
INCLUDE_ASM("ui/all_in_one_ui", getData__8cUIStatei);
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
INCLUDE_ASM("ui/all_in_one_ui", handleEvent__8cUIStateiPv);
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
INCLUDE_ASM("ui/all_in_one_ui", _$_9cUIThread);
#ifdef SKIP_ASM
/**
 * Destroys a UI animation thread; it owns nothing, so the cListNode part unlinks it from its screen's list.
 */
cUIThread::~cUIThread()
{
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIScreen1__9cUIScreen);
#ifdef SKIP_ASM
extern "C" void* tAttrScreen_tAttrScreen(void* self);
extern void* cUIScreen_vtbl_view[] __asm__("cUIScreen_vtbl");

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
    VPTR_OF(cListNode, this) = cUIScreen_vtbl_view;
    tAttrScreen_tAttrScreen(&mAttrScreen);
    cList_cList(&mThreads);
    cUIThing_cUIThing(&mRootGroup, 0, 0);
    VPTR_OF(cListNode, &mRootGroup) = cUIGroup_vtbl_view;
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
INCLUDE_ASM("ui/all_in_one_ui", cUIScreen_cUIScreen);
#ifdef SKIP_ASM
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
    VPTR_OF(cListNode, self) = cUIScreen_vtbl_view;
    tAttrScreen_tAttrScreen(&self->mAttrScreen);
    cList_cList(&self->mThreads);
    self->mpKeyframeBlock = 0;
    self->mpObjectBlock = 0;
    self->mppObjectList = 0;
    cUIThing_cUIThing(&self->mRootGroup, 0, 0);
    VPTR_OF(cListNode, &self->mRootGroup) = cUIGroup_vtbl_view;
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
INCLUDE_ASM("ui/all_in_one_ui", getHashName__C9cUIScreen);
#ifdef SKIP_ASM
/**
 * Returns the screen's hash name: the first word of its screen record (mpScreenHeader).
 *
 * @return the record's hash name
 */
int cUIScreen::getHashName() const
{
    return *((int*)mpScreenHeader);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", tAttrScreen_tAttrScreen1);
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
INCLUDE_ASM("ui/all_in_one_ui", hasFocus__C9cUIScreen);
#ifdef SKIP_ASM
/**
 * Returns whether the screen has focus (mAttrScreen bit 0).
 *
 * @return 1 when focused, else 0
 */
int cUIScreen::hasFocus() const
{
    return (mAttrScreen) & 1;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setFocus__9cUIScreenb);
#ifdef SKIP_ASM
/**
 * Sets the screen's focus flag (mAttrScreen bit 0) to @p focused != 0.
 *
 * @param focused  non-zero to give the screen focus
 */
void cUIScreen::setFocus(bool focused)
{
    mAttrScreen = (int) (((mAttrScreen) & ~1) | (focused != 0));
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", rootGroupPushBack__9cUIScreenP8cUIThing);
#ifdef SKIP_ASM
/**
 * Appends a UI object to the screen's root group: cList_addToEnd__FP5cListP9cListNode on mRootGroup's child list
 * (+0xB4).
 *
 * @param thing  the UI object to append
 */
void cUIScreen::rootGroupPushBack(cUIThing* thing)
{
    mRootGroup.mList.addToEnd(thing);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIScreen_getRootGroup);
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
INCLUDE_ASM("ui/all_in_one_ui", setVisible__9cUIScreenb);
#ifdef SKIP_ASM
/**
 * Shows or hides the screen through its root group's visible flag (bit 6 of +0x54).
 *
 * @param enable  non-zero to show (On Tour b)
 */
void cUIScreen::setVisible(bool enable)
{
    mRootGroup.mAttr.mVisible = enable != 0;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isVisible__C9cUIScreen);
#ifdef SKIP_ASM
/**
 * Returns whether the screen is visible: the visible bit (bit 6) of its root group's mAttr (+0x54).
 *
 * @return 1 when visible, else 0
 */
bool cUIScreen::isVisible() const
{
    return mRootGroup.mAttr.mVisible;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getEngine__9cUIScreen);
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
INCLUDE_ASM("ui/all_in_one_ui", getParentState__9cUIScreen);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIText1__7cUIText);
#ifdef SKIP_ASM
/**
 * Constructs a cUIText with no screen or parent: runs cUIThing_cUIThing(this, 0, 0), stores cUIText_vtbl and constructs
 * the tAttrText word mAttrText (+0x74) with tAttrText_tAttrText.
 *
 * Unlike cUIText::cUIText it leaves the colours and the string members unset. Nothing in retail calls it.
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
INCLUDE_ASM("ui/all_in_one_ui", _$_7cUIText);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", getType__7cUIText);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a text object.
 *
 * Virtual slot 22, as for every cUIThing type (cUIIcon::getType returns 0x11).
 *
 * @return always 0x17 (23)
 */
char cUIText::getType()
{
    return 23;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setFontIndex__7cUITextUc);
#ifdef SKIP_ASM
/**
 * Sets the text's font index (mAttrText bits 0-1, mFont) to the low two bits of @p fontIndex.
 *
 * @param fontIndex  the font index (0..3)
 */
void cUIText::setFontIndex(unsigned char fontIndex)
{
    mAttrText.mFont = fontIndex;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", hasShadow__C7cUIText);
#ifdef SKIP_ASM
/**
 * Returns whether the text is drawn with a shadow (mAttrText bit 2, mShadow).
 *
 * @return 1 when shadowed, else 0
 */
bool cUIText::hasShadow() const
{
    return mAttrText.mShadow;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isUnicode__C7cUIText);
#ifdef SKIP_ASM
/**
 * Returns whether the text holds a Unicode (UCS-2) string (mAttrText bit 3, mUnicode).
 *
 * @return 1 for Unicode, else 0
 */
bool cUIText::isUnicode() const
{
    return mAttrText.mUnicode;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getUseStaticColour__C7cUIText);
#ifdef SKIP_ASM
/**
 * Returns whether the text uses its static colour (mAttrText bit 4), which cUIText::render2D applies when the thing is
 * static.
 *
 * @return 1 when set, else 0
 */
bool cUIText::getUseStaticColour() const
{
    return mAttrText.mStaticColour;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getUseDisabledColour__C7cUIText);
#ifdef SKIP_ASM
/**
 * Returns whether the text uses its disabled colour (mAttrText bit 5), which cUIText::render2D applies when the thing
 * is not enabled.
 *
 * @return 1 when set, else 0
 */
bool cUIText::getUseDisabledColour() const
{
    return mAttrText.mDisabledColour;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isEllipses__C7cUIText);
#ifdef SKIP_ASM
/**
 * Returns the text's ellipses flag (mAttrText bit 6).
 *
 * @return 1 when set, else 0
 */
bool cUIText::isEllipses() const
{
    return mAttrText.mEllipses;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setShadow__7cUITextb);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 2 of a text object's attributes (+0x74): whether the text draws a drop shadow.
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setShadow(bool enable)
{
    mAttrText.mShadow = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setUnicode__7cUITextb);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 3 of a text object's attributes (+0x74): whether the text holds a Unicode string.
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setUnicode(bool enable)
{
    mAttrText.mUnicode = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setUseStaticColour__7cUITexti);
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
INCLUDE_ASM("ui/all_in_one_ui", setUseDisabledColour__7cUITextb);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 5 of a text object's attributes (+0x74): whether the text uses its disabled colour while
 * the thing is disabled.
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setUseDisabledColour(bool enable)
{
    mAttrText.mDisabledColour = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setEllipses__7cUITextb);
#ifdef SKIP_ASM
/**
 * Sets or clears bit 6 of a text object's attributes (+0x74): whether the text draws only its first line
 * followed by "...".
 *
 * @param enable  nonzero sets the bit, 0 clears it
 */
void cUIText::setEllipses(bool enable)
{
    mAttrText.mEllipses = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setShadowColour__7cUITextP5tARGB);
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
INCLUDE_ASM("ui/all_in_one_ui", setStaticColour__7cUITextP5tARGB);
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
INCLUDE_ASM("ui/all_in_one_ui", getStringID__C7cUIText);
#ifdef SKIP_ASM
/**
 * Returns the text's string-table id (mStringID; 0 when the text was set directly).
 *
 * @return mStringID
 */
int cUIText::getStringID() const
{
    return (mStringID);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", cUIScrollBar1__12cUIScrollBar);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", __12cUIScrollBarP9cUIScreenP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", getType__12cUIScrollBar);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a scroll bar object.
 *
 * Virtual slot 22, as for every cUIThing type (cUIIcon::getType returns 0x11).
 *
 * @return always 0x21 (33)
 */
char cUIScrollBar::getType()
{
    return 33;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setBackgroundObject__12cUIScrollBarP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", setKnobObject__12cUIScrollBarP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", setUpArrowObject__12cUIScrollBarP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", setDownArrowObject__12cUIScrollBarP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", setHideOnEmpty__12cUIScrollBarP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", setHideState__12cUIScrollBari);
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
INCLUDE_ASM("ui/all_in_one_ui", setUpAnimationName__12cUIScrollBarPc);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", setDownAnimationName__12cUIScrollBarPc);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", getValue__12cUIScrollBar);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIProgress1__11cUIProgress);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", __11cUIProgressP9cUIScreenP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", getType__11cUIProgress);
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
INCLUDE_ASM("ui/all_in_one_ui", setBackgroundObject__11cUIProgressP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", setKnobObject__11cUIProgressP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", getValue__C11cUIProgress);
#ifdef SKIP_ASM
/**
 * Returns the progress bar's value (mValue).
 *
 * @return mValue
 */
int cUIProgress::getValue() const
{
    return (mValue);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setNumValues__11cUIProgressi);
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
INCLUDE_ASM("ui/all_in_one_ui", cUISlider1__9cUISlider);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", __9cUISliderP9cUIScreenP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", getType__9cUISlider);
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
INCLUDE_ASM("ui/all_in_one_ui", getValue__C9cUISlider);
#ifdef SKIP_ASM
/**
 * Returns the slider's value (mValue).
 *
 * @return mValue
 */
int cUISlider::getValue() const
{
    return (mValue);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setValue__9cUISlideri);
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
INCLUDE_ASM("ui/all_in_one_ui", setNumValues__9cUISlideri);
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
INCLUDE_ASM("ui/all_in_one_ui", setBackgroundObject__9cUISliderP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", setKnobObject__9cUISliderP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", cUITextScroll1__13cUITextScroll);
#ifdef SKIP_ASM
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
INCLUDE_ASM("ui/all_in_one_ui", cUITextScroll__cUITextScroll);
#ifdef SKIP_ASM
// PORT: the unit declares cUIThing__cUIThing with one parameter; the real body is a
// destructor taking (self, flags). Bound to the same symbol with an asm label.
extern "C" void* cUIThing__cUIThing_dtor(void* self, int flags) __asm__("_$_8cUIThing");

/**
 * Destroys a text scroll: frees its text buffer (cUITextScroll::clearBuffer), destroys mList with its end and start nodes, then
 * runs the cUIThing destructor.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object (handled by the cUIThing destructor)
 */
#if RETAIL_VTABLES
extern "C" void cUITextScroll__cUITextScroll(cUITextScroll* self, int flags)
{
    VPTR_OF(cListNode, self) = cUITextScroll_vtbl;
    self->clearBuffer();
    VPTR_OF(cList, &self->mList) = cList_vtbl;
    self->mList.destroyList();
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
INCLUDE_ASM("ui/all_in_one_ui", getType__13cUITextScroll);
#ifdef SKIP_ASM
/**
 * Returns the UI type id of a scrolling text object.
 *
 * Virtual slot 22, as for every cUIThing type (cUIIcon::getType returns 0x11).
 *
 * @return always 0x20 (32)
 */
char cUITextScroll::getType()
{
    return 0x20;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setFontIndex__13cUITextScrollUc);
#ifdef SKIP_ASM
/**
 * Sets the text scroll's font index (mAttrTextScroll bits 1-2, mFont) to the low two bits of @p font.
 *
 * @param font  the font index (0..3)
 */
void cUITextScroll::setFontIndex(unsigned char font)
{
    mAttrTextScroll.mFont = font;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", hasShadow__C13cUITextScroll);
#ifdef SKIP_ASM
/**
 * Returns whether the text scroll draws its text with a shadow (mAttrTextScroll bit 3, mShadow).
 *
 * @return 1 when shadowed, else 0
 */
bool cUITextScroll::hasShadow() const
{
    return mAttrTextScroll.mShadow;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", isUnicode__C13cUITextScroll);
#ifdef SKIP_ASM
/**
 * Returns whether the text scroll's lines are Unicode (mAttrTextScroll bit 4, mUnicode).
 *
 * @return 1 for Unicode, else 0
 */
bool cUITextScroll::isUnicode() const
{
    return mAttrTextScroll.mUnicode;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setShadow__13cUITextScrollb);
#ifdef SKIP_ASM
/**
 * Sets the shadow flag (mShadow, bit 3 of mAttrTextScroll).
 *
 * @param enable  non-zero to draw a shadow
 */
void cUITextScroll::setShadow(bool enable)
{
    mAttrTextScroll.mShadow = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setUnicode__13cUITextScrollb);
#ifdef SKIP_ASM
/**
 * Sets the Unicode flag (mUnicode, bit 4 of mAttrTextScroll).
 *
 * @param enable  non-zero when the text is UTF-16
 */
void cUITextScroll::setUnicode(bool enable)
{
    mAttrTextScroll.mUnicode = enable != 0;
}
#endif

//100%
INCLUDE_ASM("ui/all_in_one_ui", setShadowColour__13cUITextScrollP5tARGB);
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
INCLUDE_ASM("ui/all_in_one_ui", first__13cUITextScroll);
#ifdef SKIP_ASM
/**
 * Returns the text scroll's first line object: cList_first__FP5cList on its list mList (+0x8C).
 *
 * @return the first node, or 0 when the list is empty
 */
cListNode* cUITextScroll::first()
{
    return mList.first();
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", last__13cUITextScroll);
#ifdef SKIP_ASM
/**
 * Returns the text scroll's last line object: cList_last (the list's last node) on its list mList (+0x8C).
 *
 * @return the last node, or 0 when the list is empty
 */
int* cUITextScroll::last()
{
    return mList.last();
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", getByIndex__13cUITextScrolli);
#ifdef SKIP_ASM
/**
 * Returns the text scroll's line object at an index: cList_getByIndex on its list mList (+0x8C).
 *
 * @param index  zero-based position
 * @return the node, or 0 when the list is shorter
 */
cListNode* cUITextScroll::getByIndex(int index)
{
    return mList.getByIndex(index);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", addToFront__13cUITextScrollP9cListNode);
#ifdef SKIP_ASM
/**
 * Links a node at the front of the text scroll's list: cList_addToFront__FP5cListP9cListNode on mList (+0x8C).
 *
 * @param node  the node to link
 */
void cUITextScroll::addToFront(cListNode* node)
{
    mList.addToFront(node);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", addToEnd__13cUITextScrollP9cListNode);
#ifdef SKIP_ASM
/**
 * Links a node at the end of the text scroll's list: cList_addToEnd__FP5cListP9cListNode on mList (+0x8C).
 *
 * @param node  the node to link
 */
void cUITextScroll::addToEnd(cListNode* node)
{
    mList.addToEnd(node);
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setChatWindowMode__13cUITextScroll);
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
INCLUDE_ASM("ui/all_in_one_ui", isChatWindowMode__C13cUITextScroll);
#ifdef SKIP_ASM
/**
 * Returns whether the text scroll is in chat-window mode (mAttrTextScroll bit 0, mMode).
 *
 * @return 1 in chat-window mode, else 0
 */
bool cUITextScroll::isChatWindowMode() const
{
    return mAttrTextScroll.mMode;
}
#endif
//100%
INCLUDE_ASM("ui/all_in_one_ui", setSelectedColour__13cUITextScrollP5tARGB);
#ifdef SKIP_ASM
/**
 * Copies the colour @p in into the text scroll's selected-line colour (mSelectedColour), which cUITextScroll::render2D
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
INCLUDE_ASM("ui/all_in_one_ui", setScrollBar__13cUITextScrollP8cUIThing);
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
INCLUDE_ASM("ui/all_in_one_ui", setLineOffset__13cUITextScrolls);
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
INCLUDE_ASM("ui/all_in_one_ui", getLineOffset__13cUITextScroll);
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
INCLUDE_ASM("ui/all_in_one_ui", getLineSize__13cUITextScroll);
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
INCLUDE_ASM("ui/all_in_one_ui", setSelectedIndex__13cUITextScrolls);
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
INCLUDE_ASM("ui/all_in_one_ui", getSelectedIndex__13cUITextScroll);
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
INCLUDE_ASM("ui/all_in_one_ui", cUIVector1__9cUIVector);
#ifdef SKIP_ASM
extern "C" void* __11tAttrVector(tAttrVector* p);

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
INCLUDE_ASM("ui/all_in_one_ui", getType__9cUIVector);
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

extern "C" void __sti__all_in_one_ui_cpp(int, int);

//100%
INCLUDE_ASM("ui/all_in_one_ui", __10tAttrThing);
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
INCLUDE_ASM("ui/all_in_one_ui", tAttrListBox_tAttrListBox);
#ifdef SKIP_ASM
/**
 * Constructs a cUIListBox's tAttrListBox byte and returns it: sets mShadow (bit 2) and clears mFont (bits 0-1),
 * mUnicode (bit 3), mCallback (bit 4) and mStaticColour (bit 5); bits 6-7 are kept.
 *
 * cUIListBox::cUIListBox1 runs it on mAttrListBox (+0x74).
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
INCLUDE_ASM("ui/all_in_one_ui", __13tListBoxEntry);
#ifdef SKIP_ASM
/**
 * Constructs one list-box entry (tListBoxEntry, 0x14 bytes) and returns it: zeroes mStringID, mpString, mpAsciiString,
 * mpData and the byte mUnicodeBufferSize.
 *
 * cUIListBox::cUIListBox1 runs it on each of a cUIListBox's 32 mpEntries.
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
INCLUDE_ASM("ui/all_in_one_ui", __10tAttrState);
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
INCLUDE_ASM("ui/all_in_one_ui", tAttrText_tAttrText);
#ifdef SKIP_ASM
/**
 * Constructs a cUIText's tAttrText byte and returns it: sets mShadow (bit 2) and clears mUnicode (bit 3), mStaticColour
 * (bit 4), mDisabledColour (bit 5) and mEllipses (bit 6); the font index (bits 0-1) and bit 7 are kept.
 *
 * cUIText::cUIText1 runs it on mAttrText (+0x74).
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
INCLUDE_ASM("ui/all_in_one_ui", tAttrTextScroll_tAttrTextScroll);
#ifdef SKIP_ASM
/**
 * Constructs a cUITextScroll's tAttrTextScroll byte and returns it: clears mMode (bit 0), mShadow (bit 3), mUnicode
 * (bit 4) and mStaticColour (bit 5); the font index (bits 1-2) and bits 6-7 are kept.
 *
 * cUITextScroll::cUITextScroll1 runs it on mAttrTextScroll (+0x74).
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
INCLUDE_ASM("ui/all_in_one_ui", __11tAttrVector);
#ifdef SKIP_ASM
/**
 * Constructs a cUIVector's tAttrVector word and returns it: clears mFill (bit 0), mLoop (bit 1) and the 15-bit vertex
 * count mNumVertices (bits 17-31); the triangle count (bits 2-16) is left as it was.
 *
 * cUIVector::cUIVector1 runs it on mAttrVector (+0x74).
 */
tAttrVector::tAttrVector()
{
    mFill = 0;
    mLoop = 0;
    mNumVertices = 0;
}
#endif

//99.38%
INCLUDE_ASM("ui/all_in_one_ui", func_003A6648__FPv);
#ifdef SKIP_ASM
/**
 * Runs the UI module's static constructors: __sti__all_in_one_ui_cpp(1, 0xFFFF) (g++'s static initialiser for this unit).
 */
void func_003A6648(void* self)
{
    __sti__all_in_one_ui_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("ui/all_in_one_ui", func_003A6668__FPv);
#ifdef SKIP_ASM
/**
 * Runs the UI module's static destructors: __sti__all_in_one_ui_cpp(0, 0xFFFF) (g++'s static destructor for this unit).
 */
void func_003A6668(void* self)
{
    __sti__all_in_one_ui_cpp(0, 0xffff);
}
#endif
