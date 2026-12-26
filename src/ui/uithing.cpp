#include "vtable.h"
#include "common.h"
#include "ui/uistate.h"
#include "ui/uianimation.h"
#include "ui/uidata.h"
#include "ui/uithing.h"
#include "ui/uiscreen.h"
#include "bx/math3d.h"
#include "ui/uitext.h"
#include "ui/uiengine.h"
#include "util/locale.h"

#ifdef SKIP_ASM
struct cListNode;
#endif

//100%
INCLUDE_ASM("ui/uithing", func_0039FB08);
#ifdef SKIP_ASM
/**
 * Copies the first 8 bytes of each of four 16-byte blocks (offsets 0x0, 0x10, 0x20, 0x30) from @p src to @p dst.
 *
 * Nothing in the retail code references it.
 *
 * @param dst  the destination
 * @param src  the source
 */
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern "C" void func_0039FB08(void *dst, void *src) {
    (*(long long *)((char*)(dst) + (0))) = (long long) (*(long long *)((char*)(src) + (0)));
    (*(long long *)((char*)(dst) + (0x10))) = (long long) (*(long long *)((char*)(src) + (0x10)));
    (*(long long *)((char*)(dst) + (0x20))) = (long long) (*(long long *)((char*)(src) + (0x20)));
    (*(long long *)((char*)(dst) + (0x30))) = (long long) (*(long long *)((char*)(src) + (0x30)));
}
#endif

//100%
INCLUDE_ASM("ui/uithing", cUIThing_cUIThing);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
struct cUIThing_cUIThing_sVec3 {
    float x;
    float y;
    float z;
};

extern cUIThing_cUIThing_sVec3 t3vect_Zero;


/**
 * Constructs the base UI widget object.
 *
 * Installs cUIThing_vtbl, sets the enabled/visible flags (bits 0, 1, 3, 6) and clears the rest, sets the alignment to
 * 9, makes the list node point at itself, clears +0xC, +0x10, +0x18, +0x38 and +0x3C, sets the colour to (1, 1, 1, 1),
 * the position, rotation and offset to zero and the scale to 1, and stores 4 and 6 at +0x6C and +0x70.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 * @return this
 */
extern "C" cUIThing* cUIThing_cUIThing(cUIThing* self, cUIScreen* pScreen, cUIThing* pParent)
{
    VPTR_OF(cListNode, self) = (void**)cUIThing_vtbl;
    self->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    self->mAttr.mWrap = false;
    self->mAttr.mLayer = 0;
    self->mAttr.mStatic = false;
    self->mAttr.mFocused = false;
    self->mAttr.mCached = false;
    self->mAttr.mActive = true;
    self->mAttr.mEnabled = true;
    self->mAttr.mVisible = true;
    self->mAttr.mPivot = kPivotTopLeft;
    self->mpNext = (cListNode*)(self);
    self->mpPrev = (cListNode*)(self);
    self->mpAnim = 0;
    self->mAnimPlaybackStatus = 0;
    self->mMiscData = 0;
    self->mColour.A = 1.0f;
    self->mColour.R = 1.0f;
    self->mColour.G = 1.0f;
    self->mColour.B = 1.0f;
    (*(cUIThing_cUIThing_sVec3*)&self->mAngle) = t3vect_Zero;
    self->mpParent = pParent;
    self->mHashName = 0;
    self->mpEvents = 0;
    (*(cUIThing_cUIThing_sVec3*)&self->mPosition) = t3vect_Zero;
    self->mScale.x = 1.0f;
    self->mScale.y = 1.0f;
    self->mScale.z = 1.0f;
    self->mpScreen = pScreen;
    (*(cUIThing_cUIThing_sVec3*)&self->mSize) = t3vect_Zero;
    self->mSound[0] = 4;
    self->mSound[1] = 6;
    return (self);
}
#else
extern t3Vector t3vect_Zero;

/**
 * Constructs the base UI widget object: the enabled / visible / active attribute bits set and the rest clear, the
 * pivot top-left, the list node linked to itself, no animation, misc data or events, the colour (1, 1, 1, 1), the
 * position, rotation and size zero and the scale 1, and the default sounds 4 and 6.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUIThing::cUIThing(cUIScreen* pScreen, cUIThing* pParent)
{
    mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    mAttr.mWrap = false;
    mAttr.mLayer = 0;
    mAttr.mStatic = false;
    mAttr.mFocused = false;
    mAttr.mCached = false;
    mAttr.mActive = true;
    mAttr.mEnabled = true;
    mAttr.mVisible = true;
    mAttr.mPivot = kPivotTopLeft;
    mpNext = this;
    mpPrev = this;
    mpAnim = 0;
    mAnimPlaybackStatus = 0;
    mMiscData = 0;
    mColour.A = 1.0f;
    mColour.R = 1.0f;
    mColour.G = 1.0f;
    mColour.B = 1.0f;
    mAngle = t3vect_Zero;
    mpParent = pParent;
    mHashName = 0;
    mpEvents = 0;
    mPosition = t3vect_Zero;
    mScale.x = 1.0f;
    mScale.y = 1.0f;
    mScale.z = 1.0f;
    mpScreen = pScreen;
    mSize = t3vect_Zero;
    mSound[0] = 4;
    mSound[1] = 6;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uithing", _$_8cUIThing);
#ifdef SKIP_ASM
/**
 * Destroys a UI thing: deletes its animation (mpAnim, when there is one); the cListNode base then unlinks it.
 */
cUIThing::~cUIThing()
{
    delete mpAnim;
}
#endif

//100%
INCLUDE_ASM("ui/uithing", playAnimation__8cUIThingP12cUIAnimationUcUsb);
#ifdef SKIP_ASM
extern "C" void deleteAnimation__8cUIThing(cUIThing* self);

/**
 * Starts an animation on the UI thing, deleting the previous animation when it is a different one.
 *
 * Stores the playback mode in mAnimPlaybackStatus and the animation in mpAnim, then calls cUIAnimation::start().
 * On Tour's version also takes an expire flag, which this one does not.
 *
 * @param anim  the animation to play (On Tour cUIAnimation* pAnim)
 * @param mode  playback mode (On Tour playback)
 * @param frameNum     frame to start from (On Tour FrameNum)
 */
void cUIThing::playAnimation(void* anim, unsigned char mode, unsigned short frameNum)
{
    if ((void*)mpAnim != anim) {
        deleteAnimation();
    }
    mAnimPlaybackStatus = mode;
    mpAnim = (cUIAnimation*)anim;
    ((cUIAnimation*)anim)->start(mAnimPlaybackStatus, frameNum);
}
#endif

//100%
INCLUDE_ASM("ui/uithing", deleteAnimation__8cUIThing);
#ifdef SKIP_ASM
/**
 * Deletes the UI thing's animation (mpAnim) and clears mpAnim.
 *
 * Does nothing when there is no animation.
 */
void cUIThing::deleteAnimation()
{
    if (mpAnim != 0) {
        delete mpAnim;
        mpAnim = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uithing", setFrameByPercent__8cUIThingf);
#ifdef SKIP_ASM
/**
 * Sets a UI thing's animation frame (+0xA of mpAnim) to its frame count times @p fraction, truncated.
 *
 * Does nothing without an animation. The count comes from cUIAnimation::getNumFrames.
 *
 * @param fraction  the position in the animation, 0..1
 */
void cUIThing::setFrameByPercent(float fraction)
{
    cUIAnimation* obj = mpAnim;
    if (obj != 0) {
        float frame = (float)obj->getNumFrames() * fraction;
        mpAnim->mFrameNum = (short)frame;
    }
}
#endif
//100%
INCLUDE_ASM("ui/uithing", isLastAnimFrame__8cUIThing);
#ifdef SKIP_ASM
extern "C" bool isLastFrame__12cUIAnimation(int);

/**
 * Returns whether a UI thing's animation (mpAnim) is on its last frame; false without an animation.
 *
 * Uses cUIAnimation::isLastFrame.
 *
 * @return 1 at the last frame, else 0
 */
int cUIThing::isLastAnimFrame()
{
    int temp_4;
    int var_2;

    temp_4 = ((int)mpAnim);
    var_2 = 0;
    if (temp_4 != 0) {
        var_2 = isLastFrame__12cUIAnimation(temp_4);
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("ui/uithing", setUIData__8cUIThingP13tUIBaseObject);
#ifdef SKIP_ASM
/**
 * Initialises a UI object from its screen-data record: hash name, layer, flags, visibility and event table.
 *
 * Copies the record's mHashID to mHashName and the low 5 bits of its mBaseFlags to the draw layer; the orientation
 * and wrap bits come from bits 6 and 7 of mBaseFlags and the visibility from bit 9, through the virtual setVisible.
 * mpEvents points at the record's mEventAnims.
 *
 * @param pObj  the object's record in the screen data (On Tour pObj)
 */
void cUIThing::setUIData(tUIBaseObject* pObj)
{
    mHashName = pObj->mHashID;
    mAttr.mLayer = pObj->mBaseFlagBits.mLayer;
    mAttr.mOrientation = ((int)pObj->mBaseFlags >> 6) & 1;
    setVisible(((int)pObj->mBaseFlags >> 9) & 1);
    mAttr.mWrap = pObj->mBaseFlagBits.mWrap;
    mpEvents = pObj->mEventAnims;
}
#endif

//100%
INCLUDE_ASM("ui/uithing", applyPivot__8cUIThingP8t3VectorRC8t3Vector);
#ifdef SKIP_ASM
// The thing's pivot bits (tAttrThing::mPivot), read through an inline call as retail's register use has it.
static inline unsigned int pivotOf(cUIThing* thing)
{
    return thing->mAttr.mPivot;
}

/**
 * Moves a widget's draw position so that its alignment pivot lands on the given position.
 *
 * Unless alignment bit 0 (top) is set, y moves up by the full height (bit 2, bottom) or half of it (centre). Unless bit
 * 3 (left) is set, x moves left by the full width (bit 5, right) or half of it.
 *
 * @param pos   the position to adjust in place (On Tour pNewPosition)
 * @param size  the widget's size
 */
void cUIThing::applyPivot(t3Vector* pos, const t3Vector& size)
{
    unsigned int align = pivotOf(this);
    if ((align & kPivotTop) == 0) {
        if (align & kPivotBottom) {
            float height = size.y;
            pos->y -= height;
        } else {
            pos->y -= size.y * 0.5f;
        }
    }
    if ((align & kPivotLeft) == 0) {
        if (align & kPivotRight) {
            pos->x -= size.x;
        } else {
            pos->x -= size.x * 0.5f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uithing", getEngine__8cUIThing);
#ifdef SKIP_ASM
/**
 * Returns the UI engine a widget belongs to.
 *
 * Follows the widget's mpScreen to the screen's mpState and returns that state's mpEngine.
 *
 * @return the UI engine
 */
cUIEngine* cUIThing::getEngine()
{
    return mpScreen->mpState->mpEngine;
}
#endif

//100%
INCLUDE_ASM("ui/uithing", getObjectByHashName__8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Returns this UI thing when its hash name matches; the base version does not search any children.
 *
 * @param hashname  the hash name to look for
 * @return this object when its mHashName equals @p hashname, otherwise 0
 */
cUIThing* cUIThing::getObjectByHashName(unsigned int hashname)
{
    return mHashName == hashname ? this : 0;
}
#endif

//100%
INCLUDE_ASM("ui/uithing", getKeyframerEvent__8cUIThingc);
#ifdef SKIP_ASM
/**
 * Returns the keyframer event id stored at an index.
 *
 * @param x  event index; only its low 8 bits are used, as a signed value
 * @return mEvents[x], or 0xFFFF when the thing has no event table
 */
unsigned short cUIThing::getKeyframerEvent(char x)
{
    signed char idx = (signed char)x;
    if (mpEvents != 0) {
        return mpEvents[idx];
    }
    return 0xFFFF;
}
#endif

//100%
INCLUDE_ASM("ui/uithing", playKeyframerEvent__8cUIThingSc);
#ifdef SKIP_ASM

/**
 * Plays the object's keyframer event @p idx on its screen (cUIScreen::playFrame(.., event, 1)).
 *
 * Nothing happens when the object has no event table, the event is cUIScreen::kNoFrame (0xFFFF, none) or there is no
 * screen.
 *
 * @param idx  the event index (On Tour char e)
 * @return true when the event was played, else false (On Tour returns bool)
 */
bool cUIThing::playKeyframerEvent(signed char idx)
{
    if (mpEvents != 0 && mpEvents[idx] != cUIScreen::kNoFrame) {
        cUIScreen* scr = mpScreen;
        if (scr != 0) {
            scr->playFrame(mpEvents[idx], 1);
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uithing", update__8cUIThingUs);
#ifdef SKIP_ASM

/**
 * Advances the UI thing's current animation, if any, through cUIAnimation::updateThing() and _updateFrame().
 *
 * @param ev  the animation frame number, passed to cUIAnimation::updateThing() (On Tour FrameNum)
 */
void cUIThing::update(unsigned short ev)
{
    cUIAnimation* anim = mpAnim;
    if (anim != 0) {
        anim->updateThing(this, mAnimPlaybackStatus, ev);
        mpAnim->updateFrame(mAnimPlaybackStatus);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uithing", setChannelData__8cUIThingUsf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Sets one animatable property of a widget from a keyframe value.
 *
 * Channels (eUIChannel): 0-1 position, 3-5 rotation in degrees, 6-7 size, 9-10 scale in percent, 12 frame, 13-16 alpha
 * and RGB in 0-255. Other channels are ignored.
 *
 * @param key  the channel (On Tour channel)
 * @param data  the value in the channel's units
 */
void cUIThing::setChannelData(unsigned short key, float data)
{
    switch (key) {
    case cUIThing::kUIChannel_PosX:
        mPosition.x = data;
        break;
    case cUIThing::kUIChannel_PosY:
        mPosition.y = data;
        break;
    case cUIThing::kUIChannel_ScaleX:
        mScale.x = data * 0.01f;
        break;
    case cUIThing::kUIChannel_ScaleY:
        mScale.y = data * 0.01f;
        break;
    case cUIThing::kUIChannel_AngleX:
        mAngle.x = data * 0.017444445f;
        break;
    case cUIThing::kUIChannel_AngleY:
        mAngle.y = data * 0.017444445f;
        break;
    case cUIThing::kUIChannel_AngleZ:
        mAngle.z = data * 0.017444445f;
        break;
    case cUIThing::kUIChannel_Pivot:
        mAttr.mPivot = (int)data;
        break;
    case cUIThing::kUIChannel_Alpha:
        mColour.A = data * (1.0f / 255.0f);
        break;
    case cUIThing::kUIChannel_Red:
        mColour.R = data * (1.0f / 255.0f);
        break;
    case cUIThing::kUIChannel_Green:
        mColour.G = data * (1.0f / 255.0f);
        break;
    case cUIThing::kUIChannel_Blue:
        mColour.B = data * (1.0f / 255.0f);
        break;
    case cUIThing::kUIChannel_SizeX:
        mSize.x = data;
        break;
    case cUIThing::kUIChannel_SizeY:
        mSize.y = data;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uithing", setChannelDataKCP__8cUIThingUiPs);
#ifdef SKIP_ASM
/**
 * Applies a list of animation key values to the UI thing, one channel per pair.
 *
 * Each pair is a channel ID (eUIChannel) and a value: 0 and 1 position x/y, 3 to 5 angle x/y/z (degrees), 6 and 7 size
 * x/y, 9 and 10 scale x/y (percent), 12 attribute bits 13-18, 13 to 16 colour alpha, red, green and blue (0-255). Other
 * IDs are ignored.
 *
 * @param count  the number of pairs
 * @param pPtr      the pairs, as shorts: channel ID, then value
 */
void cUIThing::setChannelDataKCP(unsigned int count, short*pPtr)
{
    unsigned int i = 0;

    if (count != 0) {
        do {
            float data = (float)pPtr[1];
            short id = pPtr[0];
            switch (id) {
            case cUIThing::kUIChannel_PosX:
                mPosition.x = data;
                break;
            case cUIThing::kUIChannel_PosY:
                mPosition.y = data;
                break;
            case cUIThing::kUIChannel_ScaleX:
                mScale.x = data * 0.01f;
                break;
            case cUIThing::kUIChannel_ScaleY:
                mScale.y = data * 0.01f;
                break;
            case cUIThing::kUIChannel_AngleX:
                mAngle.x = data * 0.017444445f;
                break;
            case cUIThing::kUIChannel_AngleY:
                mAngle.y = data * 0.017444445f;
                break;
            case cUIThing::kUIChannel_AngleZ:
                mAngle.z = data * 0.017444445f;
                break;
            case cUIThing::kUIChannel_Pivot:
                mAttr.mPivot = (int)data;
                break;
            case cUIThing::kUIChannel_Alpha:
                mColour.A = data * (1.0f / 255.0f);
                break;
            case cUIThing::kUIChannel_Red:
                mColour.R = data * (1.0f / 255.0f);
                break;
            case cUIThing::kUIChannel_Green:
                mColour.G = data * (1.0f / 255.0f);
                break;
            case cUIThing::kUIChannel_Blue:
                mColour.B = data * (1.0f / 255.0f);
                break;
            case cUIThing::kUIChannel_SizeX:
                mSize.x = data;
                break;
            case cUIThing::kUIChannel_SizeY:
                mSize.y = data;
                break;
            }
            i++;
            pPtr += 2;
        } while (i < count);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uithing", getAbsPosition__8cUIThingP8t3Vector);
#ifdef SKIP_ASM


/**
 * Writes the UI thing's absolute position, its mPosition plus the mPosition of every ancestor up the mpParent chain, to
 * @p out.
 *
 * The reward galleries (cFEStateRewardGalleryBase::onGainFocus, cFEStateRewardGalleryBase::updateHighlither), the
 * uber-trick menu and the async-file screens use it to place a highlight or another widget over a nested widget.
 *
 * @param out  receives the summed position (x, y, z)
 */
void cUIThing::getAbsPosition(t3Vector* out)
{
    *out = mPosition;
    for (cUIThing* ancestor = mpParent; ancestor != 0; ancestor = ancestor->mpParent) {
        t3Vector ancestorPos = ancestor->mPosition;
        out->x += ancestorPos.x;
        out->y += ancestorPos.y;
        out->z += ancestorPos.z;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uithing", getSound__C8cUIThingc);
#ifdef SKIP_ASM
/**
 * Returns the UI thing's sound id number @p soundIndex (mSound[soundIndex]; the index is taken as a signed char).
 *
 * cUIMenu::onInput and cUIListBox::onInput fetch sound 0 or 1 of the selected widget with it when the selection moves
 * or is confirmed.
 *
 * @param soundIndex  which of the two sounds (0 or 1)
 * @return the sound id stored there (the cUIThing constructor stores 4 and 6)
 */
int cUIThing::getSound(char soundIndex) const
{
    return mSound[(signed char)soundIndex];
}
#endif

//100%
INCLUDE_ASM("ui/uithing", setSound__8cUIThingci);
#ifdef SKIP_ASM
/**
 * Stores @p sound as the UI thing's sound number @p soundIndex (mSound[soundIndex]; the index is taken as a signed
 * char).
 *
 * cFEStateTitle::onWidgetCreate uses it to set a menu item's first sound to 0.
 *
 * @param soundIndex  which of the two sounds (0 or 1)
 * @param sound  the sound id to store
 */
void cUIThing::setSound(char soundIndex, int sound)
{
    mSound[(signed char)soundIndex] = sound;
}
#endif
