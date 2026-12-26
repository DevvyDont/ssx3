#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "render/font.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "util/menusys.h"
#include "ui/uiinput.h"
#include "input/input.h"
#include "input/inputpad.h"
#include "render/ps2graphicsman.h"
#include "util/menu.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "camera/camera.h"
#include "bx/bxstring.h"
#include "placementnew.h"
#include "online/usbkeyboard.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "seg/libgcc.h"
#include "wscript/wscriptman.h"

//100%
INCLUDE_ASM("util/menu", __9cMenuItemi);
#ifdef SKIP_ASM
cMenuItem::cMenuItem(int id) : Flags(kActive), ID(id), Arg(0)
{
}
#endif

//100%
INCLUDE_ASM("util/menu", _$_9cMenuItem);
#ifdef SKIP_ASM
cMenuItem::~cMenuItem()
{
}
#endif
#if !RETAIL_VTABLES
// Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
extern "C" void cMenuItem__cMenuItem(cMenuItem* self, int flags) __asm__("_$_9cMenuItem");
extern "C" void cMenuItem__cMenuItem(cMenuItem* self, int flags)
{
    self->cMenuItem::~cMenuItem();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("util/menu", input__9cMenuItem);
#ifdef SKIP_ASM
// Returns the base menu navigation for the current key (cMenuItem::getKey): Back pops this menu, Cancel exits all
// menus, Up moves to the previous item and Down to the next, anything else gives MIR_Null.
int cMenuItem::input()
{
    switch (getKey()) {
    case kMenuKeyBack:
        return MIR_PopMenu;
    case kMenuKeyCancel:
        return MIR_ExitMenu;
    case kMenuKeyUp:
        return MIR_PrevItem;
    case kMenuKeyDown:
        return MIR_NextItem;
    }
    return MIR_Null;
}
#endif

//100%
INCLUDE_ASM("util/menu", canHaveFocus__9cMenuItem);
#ifdef SKIP_ASM
// Tells whether a menu item can take the focus.
int cMenuItem::canHaveFocus()
{
    return isActive() && !isLocked();
}
#endif

//100%
INCLUDE_ASM("util/menu", gainFocus__9cMenuItem12tMIGainFocus);
#ifdef SKIP_ASM
void cMenuItem::gainFocus(tMIGainFocus)
{
}
#endif

//100%
INCLUDE_ASM("util/menu", loseFocus__9cMenuItem);
#ifdef SKIP_ASM
void cMenuItem::loseFocus()
{
}
#endif

//100%
INCLUDE_ASM("util/menu", isActive__9cMenuItem);
#ifdef SKIP_ASM
int cMenuItem::isActive()
{
    return Flags & kActive;
}
#endif

//100%
INCLUDE_ASM("util/menu", activate__9cMenuItemi);
#ifdef SKIP_ASM
void cMenuItem::activate(int enable)
{
    if (enable) {
        Flags |= kActive;
    } else {
        Flags &= ~kActive;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", isLocked__9cMenuItem);
#ifdef SKIP_ASM
int cMenuItem::isLocked()
{
    return Flags & kLocked;
}
#endif

//100%
INCLUDE_ASM("util/menu", lock__9cMenuItemi);
#ifdef SKIP_ASM
// (a locked item ignores value changes)
void cMenuItem::lock(int enable)
{
    if (enable) {
        Flags |= kLocked;
    } else {
        Flags &= ~kLocked;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", getKey__9cMenuItem);
#ifdef SKIP_ASM
int cMenuItem::getKey()
{
    return Menu->MenuSys->getKey();
}
#endif

//100%
INCLUDE_ASM("util/menu", getLeft__9cMenuItem);
#ifdef SKIP_ASM
float cMenuItem::getLeft()
{
    return Menu->MenuSys->getLeft();
}
#endif

//100%
INCLUDE_ASM("util/menu", getRight__9cMenuItem);
#ifdef SKIP_ASM
float cMenuItem::getRight()
{
    return Menu->MenuSys->getRight();
}
#endif

//100%
INCLUDE_ASM("util/menu", getUp__9cMenuItem);
#ifdef SKIP_ASM
float cMenuItem::getUp()
{
    return Menu->MenuSys->getUp();
}
#endif

//100%
INCLUDE_ASM("util/menu", getDown__9cMenuItem);
#ifdef SKIP_ASM
float cMenuItem::getDown()
{
    return Menu->MenuSys->getDown();
}
#endif

//100%
INCLUDE_ASM("util/menu", getLeftShift__9cMenuItem);
#ifdef SKIP_ASM
bool cMenuItem::getLeftShift()
{
    return Menu->MenuSys->getLeftShift();
}
#endif

//100%
INCLUDE_ASM("util/menu", getRightShift__9cMenuItem);
#ifdef SKIP_ASM
bool cMenuItem::getRightShift()
{
    return Menu->MenuSys->getRightShift();
}
#endif

//100%
INCLUDE_ASM("util/menu", textPreRender__9cMenuItemPCcN21);
#ifdef SKIP_ASM
static inline cFont* fontOf(cMenuItem* item)
{
    return item->Menu->MenuSys->Font;
}

static inline float textWidth(cMenuItem* item, const char* s)
{
    cFont* f = fontOf(item);
    return f->textExtent(s, 0, 0, f->Scale.x, f->Scale.y);
}

static inline float textWidthOr0(cMenuItem* item, const char* s)
{
    float w;
    if (s)
        w = textWidth(item, s);
    else
        w = 0.0f;
    return w;
}

#define MAX_OF(a, b) ((a) > (b) ? (a) : (b))

// Measures a menu row made of up to three texts (left, centre, right) and returns its rect, by value.
tRect cMenuItem::textPreRender(const char* left, const char* center, const char* right)
{
    tRect rect;
    t2Vector sc;
    float zero = 0.0f;
    rect.Y = zero;
    rect.X = zero;
    cFont* font = fontOf(this);
    float lineHeight = (float)font->MaxCharHeight * font->BaseScale.y;
    float sx = font->Scale.x / font->BaseScale.x;
    float sy = font->Scale.y / font->BaseScale.y;
    sc.x = sx;
    sc.y = sy;
    rect.H = lineHeight * sy;
    if (left && center && right) {
        rect.W = textWidth(this, center) + MAX_OF(textWidth(this, left), textWidth(this, right)) * 2.0f +
                 32.0f;
    } else {
        float w = textWidthOr0(this, left);
        if (center) {
            w += textWidth(this, center);
        }
        if (right) {
            w += textWidth(this, right);
        }
        rect.W = w;
        if ((left && (center || right)) || (center && right)) {
            rect.W += 16.0f;
        }
    }
    rect.H += 12.0f;
    rect.W = MaxOf(rect.W, 100.0f) + 32.0f;
    return rect;
}
#endif

//100%
INCLUDE_ASM("util/menu", textRender__9cMenuItemRC5tRectPCcN22RC5tARGBT5);
#ifdef SKIP_ASM
// Draws a menu row: its box in style, then up to three texts in colour color.
void cMenuItem::textRender(const tRect& rect, const char* left, const char* center, const char* right,
                           const tARGB& style, const tARGB& color)
{
    Menu->drawBox(rect, style);
    fontOf(this)->Color = color;
    cFont* font = fontOf(this);
    t2Vector sc(2.0f, 2.0f);
    font->ShadowOffset = sc;
    if (left) {
        fontOf(this)->text(rect.X + 16.0f, rect.Y + 6.0f - 1.0f, left);
    }
    if (center) {
        cFont* measureFont = fontOf(this);
        float w = measureFont->textExtent(center, 0, 0, measureFont->Scale.x, measureFont->Scale.y);
        fontOf(this)->text(rect.X + (rect.W - w) * 0.5f, rect.Y + 6.0f - 1.0f, center);
    }
    if (right) {
        cFont* measureFont = fontOf(this);
        float w = measureFont->textExtent(right, 0, 0, measureFont->Scale.x, measureFont->Scale.y);
        fontOf(this)->text(rect.X + (rect.W - w) - 16.0f, rect.Y + 6.0f - 1.0f, right);
    }
    fontOf(this)->ShadowOffset = t2Vector(0.0f, 0.0f);
}
#endif

//100%
INCLUDE_ASM("util/menu", textRender1__9cMenuItemRC5tRectPCcN22);
#ifdef SKIP_ASM
// (on the text's own tARGB the opacity is always 1)
struct tRGB {
    float R, G, B;
};
extern tRGB kTextSelectedColor;
extern tRGB kTextUnselectedColor;

// Draws a menu row in the focused or normal colours, through cMenuItem::textRender.
void cMenuItem::textRender1(const tRect& rect, const char* left, const char* center, const char* right)
{
    int focused = this == Menu->getFocusItem();
    const tARGB* style = focused ? &kBoxSelectedColor : &kBoxUnselectedColor;
    tRGB* textRgb = focused ? &kTextSelectedColor : &kTextUnselectedColor;
    tARGB textColor;
    textColor.A = 1.0f;
    textColor.R = textRgb->R;
    textColor.G = textRgb->G;
    textColor.B = textRgb->B;
    textRender(rect, left, center, right, *style, textColor);
}
#endif

//100%
INCLUDE_ASM("util/menu", __5cMenu);
#ifdef SKIP_ASM
cMenu::cMenu() : NumItems(0), FocusItem(0), TopItem(0), MenuSys(0)
{
}
#endif

//100%
INCLUDE_ASM("util/menu", _$_5cMenu);
#ifdef SKIP_ASM
cMenu::~cMenu()
{
}
#endif
#if !RETAIL_VTABLES
// Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
extern "C" void cMenu__cMenu(cMenu* self, int flags) __asm__("_$_5cMenu");
extern "C" void cMenu__cMenu(cMenu* self, int flags)
{
    self->cMenu::~cMenu();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("util/menu", checkFocus__5cMenu);
#ifdef SKIP_ASM
// Moves focus off the focused item when that item can no longer hold it.
void cMenu::checkFocus()
{
    cMenuItem* item = Items[FocusItem];
    if (item->canHaveFocus() == 0) {
        nextFocus();
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", nextFocus__5cMenu);
#ifdef SKIP_ASM
// Moves the menu's focus forward to the next item that can take it, wrapping past the last item.
void cMenu::nextFocus()
{
    int start = FocusItem;
    do {
        FocusItem = (FocusItem + 1) % NumItems;
        if (FocusItem == start) {
            return;
        }
    } while (!Items[FocusItem]->canHaveFocus());
    Items[start]->loseFocus();
    Items[FocusItem]->gainFocus(MIGF_FromAbove);
}
#endif

//100%
INCLUDE_ASM("util/menu", prevFocus__5cMenu);
#ifdef SKIP_ASM
// Moves the menu's focus back to the previous item that can take it, wrapping past the first item.
void cMenu::prevFocus()
{
    int start = FocusItem;
    do {
        FocusItem = (FocusItem + NumItems - 1) % NumItems;
        if (FocusItem == start) {
            return;
        }
    } while (!Items[FocusItem]->canHaveFocus());
    Items[start]->loseFocus();
    Items[FocusItem]->gainFocus(MIGF_FromBelow);
}
#endif

//100%
INCLUDE_ASM("util/menu", input__5cMenu);
#ifdef SKIP_ASM
// Runs one frame of menu input.
int cMenu::input()
{
    checkFocus();
    cMenuItem* item = Items[FocusItem];
    int inputResult = item->input();
    switch (inputResult) {
    case MIR_NextItem:
        nextFocus();
        return MIR_Null;
    case MIR_PrevItem:
        prevFocus();
        return MIR_Null;
    }
    return inputResult;
}
#endif

//100%
INCLUDE_ASM("util/menu", onCommand__5cMenuP9cMenuItemi);
#ifdef SKIP_ASM
// Handles no command for the base menu and reports it as not handled.
int cMenu::onCommand(cMenuItem*, int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", onChange__5cMenuP9cMenuItem);
#ifdef SKIP_ASM
// Default notification that a menu item's value changed; does nothing.
void cMenu::onChange(cMenuItem*)
{
}
#endif

//100%
INCLUDE_ASM("util/menu", render__5cMenu);
#ifdef SKIP_ASM
static const float kScreenGapY = 53.0f;
static const float kArrowWidth = 22.0f;
static const float kArrowEdgeOffset = 32.0f;
static const float kArrowHeight = 15.0f;

// Draws a menu: its background, scroll arrows and visible items.
void cMenu::render()
{
    tMenuRect total;
    tMenuRect item[70];
    int i;
    total.X = total.Y = total.W = total.H = 0.0f;
    for (i = 0; i < NumItems; i++) {
        if (Items[i]->isActive()) {
            (tRect&)item[i] = Items[i]->preRender();
            total.H += item[i].H;
            if (item[i].W > total.W) {
                total.W = item[i].W;
            }
        } else {
            item[i].W = item[i].H = 0.0f;
        }
    }
    total.X = (MenuSys->getDisplayWidth() - total.W) * 0.5f;
    if (total.H > MenuSys->MenuYOffset + MenuSys->getDisplayHeight() - kScreenGapY * 2) {
        if (FocusItem < TopItem) {
            TopItem = FocusItem;
        }
        float th = 0.0f;
        for (int i = TopItem; i <= FocusItem; i++) {
            th += item[i].H;
        }
        while (TopItem < FocusItem && th > MenuSys->getDisplayHeight() - kScreenGapY * 2) {
            th -= item[TopItem].H;
            TopItem++;
        }
        total.Y = kScreenGapY;
    } else {
        TopItem = 0;
        total.Y = (MenuSys->getDisplayHeight() - total.H) * 0.5f;
    }
    preRender();
    for (i = TopItem; i < NumItems; i++) {
        if (Items[i]->isActive()) {
            if (i != FocusItem && total.Y + item[i].H > MenuSys->getDisplayHeight() - kScreenGapY) {
                break;
            }
            item[i].X = total.X;
            item[i].Y = MenuSys->MenuYOffset + total.Y;
            item[i].W = total.W;
            total.Y += item[i].H;
            Items[i]->render(&item[i]);
        }
    }
    if (TopItem) {
        tMenuRect up;
        up.Y = MenuSys->MenuYOffset + kArrowEdgeOffset;
        up.X = (MenuSys->getDisplayWidth() - kArrowWidth) * 0.5f;
        up.W = kArrowWidth;
        up.H = kArrowHeight;
        renderUpArrow(up);
    }
    if (i != NumItems) {
        tMenuRect down;
        down.X = (MenuSys->getDisplayWidth() - kArrowWidth) * 0.5f;
        down.Y = MenuSys->MenuYOffset + MenuSys->getDisplayHeight() - kArrowHeight - kArrowEdgeOffset;
        down.W = kArrowWidth;
        down.H = kArrowHeight;
        renderDownArrow(down);
    }
    postRender();
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__5cMenu);
#ifdef SKIP_ASM
// Sets up the 2D state for drawing a menu: pushes a draw state, the viewport and the view, then a 640x480 screen.
void cMenu::preRender()
{
    GrMan->PushDrawState();
    GrMan->PushViewport();
    GrMan->PushView();
    GrMan->SetDrawLayer((eGMDrawLayer)(GM_DRAWLAYER_OVERLAY0 + 8));
    GrMan->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_GREATER, 20);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity);
}
#endif

//100%
INCLUDE_ASM("util/menu", postRender__5cMenu);
#ifdef SKIP_ASM
// Undoes cMenu::preRender: pops the view and the viewport and drops the pushed draw state.
void cMenu::postRender()
{
    GrMan->PopView();
    GrMan->PopViewport();
    GrMan->PopDrawState();
}
#endif

//100%
INCLUDE_ASM("util/menu", drawTexturedScreenQuad);
#ifdef SKIP_ASM
// Draws one textured screen quad: rect screenRect with texture window texRect, as a 4-vertex strip.
extern "C" void drawTexturedScreenQuad(tBxVertex* quadVerts, float* screenRect, float* texRect)
{
    quadVerts[0].p = t4Vector(screenRect[0], screenRect[1], 0.0f, 1.0f);
    quadVerts[0].u = texRect[0];
    quadVerts[0].v = texRect[1];
    quadVerts[1].p = t4Vector(screenRect[0] + screenRect[2], screenRect[1], 0.0f, 1.0f);
    quadVerts[1].u = texRect[0] + texRect[2];
    quadVerts[1].v = texRect[1];
    quadVerts[2].p = t4Vector(screenRect[0], screenRect[1] + screenRect[3], 0.0f, 1.0f);
    quadVerts[2].u = texRect[0];
    quadVerts[2].v = texRect[1] + texRect[3];
    quadVerts[3].p = t4Vector(screenRect[0] + screenRect[2], screenRect[1] + screenRect[3], 0.0f, 1.0f);
    quadVerts[3].u = texRect[0] + texRect[2];
    quadVerts[3].v = texRect[1] + texRect[3];
    GrMan->RenderTriStrip(4, quadVerts, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", drawBox__5cMenuRC5tRectRC5tARGB);
#ifdef SKIP_ASM
static inline int getLayer()
{
    return GrMan->m_pCurrentDrawState->drawLayer();
}

static inline void setLayer(int layer)
{
    if (layer < 0)
        layer = 0;
    GrMan->SetDrawLayer((eGMDrawLayer)layer);
}

// Draws a menu box in colour col: the menu system's box texture stretched as a nine-piece frame over rect.
void cMenu::drawBox(const tRect& rect, const tARGB& col)
{
    tBxVertex quadVerts[4];
    int i;
    for (i = 0; i < 4; i++) {
        quadVerts[i].a = (int)(col.A * 128.0f);
        quadVerts[i].r = (int)(col.R * 128.0f);
        quadVerts[i].g = (int)(col.G * 128.0f);
        quadVerts[i].b = (int)(col.B * 128.0f);
        quadVerts[i].one = 1.0f;
    }
    int layer = getLayer();
    setLayer(layer - 2);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    GrMan->SetTexture(MenuSys->BoxTexture, 0);
    float pieceRect[4];
    float pieceUv[4];
    float left = rect.X + 5.0f;
    float top = rect.Y + 5.0f;
    float right = rect.X + rect.W - 5.0f;
    float bot = rect.Y + rect.H - 5.0f;
    float w = rect.W - 10.0f;
    float innerHeight = rect.H - 10.0f;
    pieceRect[0] = rect.X; pieceRect[1] = rect.Y; pieceRect[2] = 5.0f; pieceRect[3] = 5.0f;
    pieceUv[0] = 0.0f; pieceUv[1] = 0.0f; pieceUv[2] = 0.25f; pieceUv[3] = 0.25f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    pieceRect[0] = right; pieceRect[1] = rect.Y; pieceRect[2] = 5.0f; pieceRect[3] = 5.0f;
    pieceUv[0] = 0.75f; pieceUv[1] = 0.0f; pieceUv[2] = 0.25f; pieceUv[3] = 0.25f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    pieceRect[0] = right; pieceRect[1] = bot; pieceRect[2] = 5.0f; pieceRect[3] = 5.0f;
    pieceUv[0] = 0.75f; pieceUv[1] = 0.75f; pieceUv[2] = 0.25f; pieceUv[3] = 0.25f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    pieceRect[0] = rect.X; pieceRect[1] = bot; pieceRect[2] = 5.0f; pieceRect[3] = 5.0f;
    pieceUv[0] = 0.0f; pieceUv[1] = 0.75f; pieceUv[2] = 0.25f; pieceUv[3] = 0.25f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    pieceRect[0] = left; pieceRect[1] = rect.Y; pieceRect[2] = w; pieceRect[3] = 5.0f;
    pieceUv[0] = 0.25f; pieceUv[1] = 0.0f; pieceUv[2] = 0.5f; pieceUv[3] = 0.25f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    pieceRect[0] = left; pieceRect[1] = bot; pieceRect[2] = w; pieceRect[3] = 5.0f;
    pieceUv[0] = 0.25f; pieceUv[1] = 0.75f; pieceUv[2] = 0.5f; pieceUv[3] = 0.25f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    pieceRect[0] = rect.X; pieceRect[1] = top; pieceRect[2] = 5.0f; pieceRect[3] = innerHeight;
    pieceUv[0] = 0.0f; pieceUv[1] = 0.25f; pieceUv[2] = 0.25f; pieceUv[3] = 0.5f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    pieceRect[0] = right; pieceRect[1] = top; pieceRect[2] = 5.0f; pieceRect[3] = innerHeight;
    pieceUv[0] = 0.75f; pieceUv[1] = 0.25f; pieceUv[2] = 0.25f; pieceUv[3] = 0.5f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    pieceRect[0] = left; pieceRect[1] = top; pieceRect[2] = w; pieceRect[3] = innerHeight;
    pieceUv[0] = 0.25f; pieceUv[1] = 0.25f; pieceUv[2] = 0.5f; pieceUv[3] = 0.5f;
    drawTexturedScreenQuad(quadVerts, pieceRect, pieceUv);
    setLayer(layer);
}
#endif

//100%
INCLUDE_ASM("util/menu", cMenu_drawBox1);
#ifdef SKIP_ASM
// Draws a menu box in the selected or normal colour: the virtual drawBox (cMenu::drawBox for cMenu) with rect and
// kBoxSelectedColor when on is nonzero, else kBoxUnselectedColor.
void cMenu::drawBox1(tRect* rect, bool on)
{
    drawBox(*rect, *(on ? &kBoxSelectedColor : &kBoxUnselectedColor));
}
#endif

//100%
INCLUDE_ASM("util/menu", renderUpArrow__5cMenuRC5tRect);
#ifdef SKIP_ASM
// Draws the menu's "more above" arrow: a box in the selected colour with an upward chevron in it.
void cMenu::renderUpArrow(const tRect& rect)
{
    drawBox(rect, kBoxSelectedColor);
    GrMan->SetTexture(-1, 0);
    GrMan->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    tBxVertex arrowVerts[6];
    int i;
    for (i = 0; i < 6; i++) {
        arrowVerts[i].a = 128;
        arrowVerts[i].r = (int)(kTextSelectedColor.R * 128.0f);
        arrowVerts[i].g = (int)(kTextSelectedColor.G * 128.0f);
        arrowVerts[i].b = (int)(kTextSelectedColor.B * 128.0f);
        arrowVerts[i].u = 0;
        arrowVerts[i].v = 0;
        arrowVerts[i].one = 1.0f;
    }
    float bot = rect.Y + rect.H - 4.0f;
    float left = rect.X + 6.0f;
    float right = rect.X + rect.W - 6.0f;
    float mid = rect.X + rect.W * 0.5f;
    float top = rect.Y + 3.0f;
    t4Vector vertexPos;
    vertexPos.x = left; vertexPos.y = bot; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[0].p = vertexPos;
    vertexPos.x = left; vertexPos.y = bot - 3.0f; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[1].p = vertexPos;
    vertexPos.x = mid; vertexPos.y = top + 3.0f; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[2].p = vertexPos;
    vertexPos.x = mid; vertexPos.y = top; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[3].p = vertexPos;
    vertexPos.x = right; vertexPos.y = bot; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[4].p = vertexPos;
    vertexPos.x = right; vertexPos.y = bot - 3.0f; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[5].p = vertexPos;
    GrMan->RenderTriStrip(6, arrowVerts, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", renderDownArrow__5cMenuRC5tRect);
#ifdef SKIP_ASM
// Draws the menu's "more below" arrow: a box in the selected colour with a downward chevron in it.
void cMenu::renderDownArrow(const tRect& rect)
{
    drawBox(rect, kBoxSelectedColor);
    GrMan->SetTexture(-1, 0);
    GrMan->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    tBxVertex arrowVerts[6];
    int i;
    for (i = 0; i < 6; i++) {
        arrowVerts[i].a = 128;
        arrowVerts[i].r = (int)(kTextSelectedColor.R * 128.0f);
        arrowVerts[i].g = (int)(kTextSelectedColor.G * 128.0f);
        arrowVerts[i].b = (int)(kTextSelectedColor.B * 128.0f);
        arrowVerts[i].u = 0;
        arrowVerts[i].v = 0;
        arrowVerts[i].one = 1.0f;
    }
    float top = rect.Y + 3.0f;
    float left = rect.X + 6.0f;
    float right = rect.X + rect.W - 6.0f;
    float mid = rect.X + rect.W * 0.5f;
    float bot = rect.Y + rect.H - 4.0f;
    t4Vector vertexPos;
    vertexPos.x = left; vertexPos.y = top; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[0].p = vertexPos;
    vertexPos.x = left; vertexPos.y = top + 3.0f; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[1].p = vertexPos;
    vertexPos.x = mid; vertexPos.y = bot - 3.0f; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[2].p = vertexPos;
    vertexPos.x = mid; vertexPos.y = bot; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[3].p = vertexPos;
    vertexPos.x = right; vertexPos.y = top; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[4].p = vertexPos;
    vertexPos.x = right; vertexPos.y = top + 3.0f; vertexPos.z = 0.0f; vertexPos.w = 1.0f;
    arrowVerts[5].p = vertexPos;
    GrMan->RenderTriStrip(6, arrowVerts, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", addItem__5cMenuP9cMenuItemi);
#ifdef SKIP_ASM
// Inserts an item into the menu at an index, shifting later items up.
void cMenu::addItem(cMenuItem* item, int index)
{
    item->Menu = this;
    if (index < 0) {
        index = NumItems;
    }
    for (int i = NumItems; index < i; i--) {
        Items[i] = Items[i - 1];
    }
    Items[index] = item;
    if (MenuSys != 0 && FocusItem >= index && NumItems != 0) {
        FocusItem++;
    }
    NumItems++;
}
#endif

//100%
INCLUDE_ASM("util/menu", remItem__5cMenui);
#ifdef SKIP_ASM
// Removes the item at index from a menu, closing the gap in Items and keeping the focus valid.
void cMenu::remItem(int index)
{
    for (int i = index; i < NumItems - 1; i++) {
        Items[i] = Items[i + 1];
    }
    NumItems--;
    if (index < FocusItem) {
        FocusItem--;
    }
    if (FocusItem >= NumItems) {
        FocusItem = NumItems - 1;
    }
    if (index == FocusItem) {
        checkFocus();
    }
    if (FocusItem < 0) {
        FocusItem = 0;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", remAllItems__5cMenu);
#ifdef SKIP_ASM
// Empties a menu: sets FocusItem and NumItems to 0 (TopItem and the Items pointers stay).
void cMenu::remAllItems()
{
    FocusItem = 0;
    NumItems = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", sortItems__5cMenuPFii_i);
#ifdef SKIP_ASM
void qsort_view(void* base, int n, int size, int (*cmp)(const void*, const void*)) __asm__("qsort");

extern "C" int cMenu_compareSortItems(const void*, const void*);

// Sorts a menu's items with cmp, then re-checks the focus.
void cMenu::sortItems(int (*cmp)(int, int))
{
    cMenu::sortCompareFunc = cmp;
    qsort_view(&Items[0], NumItems, 4, cMenu_compareSortItems);
    cMenu::sortCompareFunc = 0;
    checkFocus();
}
#endif

//100%
INCLUDE_ASM("util/menu", setFocus__5cMenui);
#ifdef SKIP_ASM
// Gives focus to the item at an index, notifying the old and new items.
void cMenu::setFocus(int index)
{
    if (index < 0) {
        index += NumItems;
    }
    if (index != FocusItem) {
        Items[FocusItem]->loseFocus();
        FocusItem = index;
        Items[index]->gainFocus(MIGF_FromOutside);
        checkFocus();
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", getFocus__5cMenu);
#ifdef SKIP_ASM
int cMenu::getFocus()
{
    checkFocus();
    return FocusItem;
}
#endif

//100%
INCLUDE_ASM("util/menu", getFocusItem__5cMenu);
#ifdef SKIP_ASM
cMenuItem* cMenu::getFocusItem()
{
    return Items[getFocus()];
}
#endif

//100%
INCLUDE_ASM("util/menu", onGainFocus__5cMenuP8cMenuSys);
#ifdef SKIP_ASM
// Activates the menu: records its owner, clamps the focus index and tells the focused item it has focus.
void cMenu::onGainFocus(cMenuSys* menuSys)
{
    MenuSys = menuSys;
    if (FocusItem >= NumItems) {
        FocusItem = NumItems - 1;
    }
    Items[FocusItem]->gainFocus(MIGF_FromOutside);
    checkFocus();
}
#endif

//100%
INCLUDE_ASM("util/menu", onLoseFocus__5cMenu);
#ifdef SKIP_ASM
// Deactivates the menu: tells its focused item it lost focus, then forgets the owning menu system.
void cMenu::onLoseFocus()
{
    Items[FocusItem]->loseFocus();
    MenuSys = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", __8cMenuSys);
#ifdef SKIP_ASM
cMenuSys::cMenuSys()
{
    MenuDepth = 0;
    init();
}
#endif

//100%
INCLUDE_ASM("util/menu", _$_8cMenuSys);
#ifdef SKIP_ASM
cMenuSys::~cMenuSys()
{
}
#endif

//100%
INCLUDE_ASM("util/menu", init__8cMenuSys);
#ifdef SKIP_ASM
// Resets the debug menu system's state.
void cMenuSys::init()
{
    Font = 0;
    Active = 0;
    MenuDepth = 0;
    MenuYOffset = 0;
    VKey = -1;
    Key = 11;
    AsciiKey = -1;
}
#endif

//100%
INCLUDE_ASM("util/menu", isActive__8cMenuSys);
#ifdef SKIP_ASM
int cMenuSys::isActive()
{
    int active = 0;
    if (MenuDepth != 0) {
        active = Active != 0;
    }
    return active;
}
#endif

//100%
INCLUDE_ASM("util/menu", activate__8cMenuSysi);
#ifdef SKIP_ASM
// Switches the menu system on or off: stores val in its active flag.
void cMenuSys::activate(int val)
{
    Active = val;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__8cMenuSys);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// The menu system's input is usable: it has a pad, and the pad has buttons.
static inline int padHasButtons(cInput* input)
{
    return input->Pad != 0 && input->Pad->NumButtons != 0;
}

// Reads this frame's menu key and lets the top menu handle it; pops one menu or all of them as the menu asks.
void cMenuSys::input()
{
    if (MenuDepth == 0) {
        return;
    }
    if (!padHasButtons(Input)) {
        return;
    }
    int menuKey = (int)Input->getValue(kIS_MenuKey);
    int* key = &VKey;
    int* chr = &AsciiKey;
    *key = kNoKey;
    *chr = kNoKey;
    Key = menuKey;
    if (menuKey == kNoKey && Keyboard != 0 && Keyboard->readKey(0, key, chr) != 0) {
        if (AsciiKey < 0x20) {
            AsciiKey = menuKey;
        }
        switch (VKey) {
        case kVK_Up: Key = kMenuKeyUp; break;
        case kVK_Down: Key = kMenuKeyDown; break;
        case kVK_Left: Key = kMenuKeyLeft; break;
        case kVK_Right: Key = kMenuKeyRight; break;
        case kVK_Insert: Key = kMenuKeyOpt1; break;
        case kVK_Delete: Key = kMenuKeyOpt2; break;
        case kVK_Return: Key = kMenuKeySelect; break;
        case kVK_Escape: Key = kMenuKeyCancel; break;
        }
    }
    switch (MenuStack[MenuDepth - 1]->input()) {
    case MIR_PopMenu:
        popMenu();
        break;
    case MIR_ExitMenu:
        while (MenuDepth != 0) {
            popMenu();
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", getKey__8cMenuSys);
#ifdef SKIP_ASM
int cMenuSys::getKey()
{
    return Key;
}
#endif

//100%
INCLUDE_ASM("util/menu", getVKey__8cMenuSys);
#ifdef SKIP_ASM
int cMenuSys::getVKey()
{
    return VKey;
}
#endif

//100%
INCLUDE_ASM("util/menu", getAsciiKey__8cMenuSys);
#ifdef SKIP_ASM
int cMenuSys::getAsciiKey()
{
    return AsciiKey;
}
#endif

//100%
INCLUDE_ASM("util/menu", getLeft__8cMenuSys);
#ifdef SKIP_ASM
float cMenuSys::getLeft()
{
    return Input->getValue(kIS_MenuLeft);
}
#endif

//100%
INCLUDE_ASM("util/menu", getRight__8cMenuSys);
#ifdef SKIP_ASM
float cMenuSys::getRight()
{
    return Input->getValue(kIS_MenuRight);
}
#endif

//100%
INCLUDE_ASM("util/menu", getUp__8cMenuSys);
#ifdef SKIP_ASM
float cMenuSys::getUp()
{
    return Input->getValue(kIS_MenuUp);
}
#endif

//100%
INCLUDE_ASM("util/menu", getDown__8cMenuSys);
#ifdef SKIP_ASM
float cMenuSys::getDown()
{
    return Input->getValue(kIS_MenuDown);
}
#endif

//100%
INCLUDE_ASM("util/menu", getLeftShift__8cMenuSys);
#ifdef SKIP_ASM
bool cMenuSys::getLeftShift()
{
    return Input->getValue(kIS_MenuLeftShift) != 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", getRightShift__8cMenuSys);
#ifdef SKIP_ASM
bool cMenuSys::getRightShift()
{
    return Input->getValue(kIS_MenuRightShift) != 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", render__8cMenuSys);
#ifdef SKIP_ASM
// Draws the menu system's top menu with the font scaled to 0.85 of its base size.
void cMenuSys::render()
{
    t2Vector scale(0.85f, 0.85f);
    cFont* font = Font;
    font->Scale.x = font->BaseScale.x * scale.x;
    font->Scale.y = font->BaseScale.y * scale.y;
    MenuStack[MenuDepth - 1]->render();
}
#endif

//100%
INCLUDE_ASM("util/menu", pushMenu__8cMenuSysP5cMenu);
#ifdef SKIP_ASM
// Opens a menu: pushes item on top of the menu stack and activates the menu system.
void cMenuSys::pushMenu(cMenu* item)
{
    if (MenuDepth != 0) {
        MenuStack[MenuDepth - 1]->onLoseFocus();
    }
    MenuStack[MenuDepth++] = item;
    MenuStack[MenuDepth - 1]->onGainFocus(this);
    activate(1);
}
#endif

//100%
INCLUDE_ASM("util/menu", popMenu__8cMenuSys);
#ifdef SKIP_ASM
// Closes the top menu of the menu system and deactivates the system when none is left.
void cMenuSys::popMenu()
{
    MenuDepth--;
    MenuStack[MenuDepth]->onLoseFocus();
    if (MenuDepth != 0) {
        MenuStack[MenuDepth - 1]->onGainFocus(this);
        if (MenuDepth != 0) {
            return;
        }
    }
    activate(0);
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cBoolMenuItemiPiPCcN23);
#ifdef SKIP_ASM
cBoolMenuItem::cBoolMenuItem(int id, int* flag, const char* caption, const char* onText, const char* offText)
    : cMenuItem(id)
{
    Caption = caption;
    OnText = onText;
    OffText = offText;
    Flag = flag;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__13cBoolMenuItem);
#ifdef SKIP_ASM
int cBoolMenuItem::input()
{
    int baseResult = cMenuItem::input();
    if (!isLocked() && baseResult == 0) {
        if ((OnText != 0 && OffText != 0
             && (getKey() == kMenuKeyLeft || getKey() == kMenuKeyRight))
            || getKey() == kMenuKeySelect) {
            *Flag ^= 1;
            Menu->onChange(this);
        }
    }
    return baseResult;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__13cBoolMenuItem);
#ifdef SKIP_ASM
tRect cBoolMenuItem::preRender()
{
    if (OnText != 0 && OffText != 0) {
        tRect trueRect;
        tRect falseRect;
        trueRect = textPreRender(Caption, 0, OnText);
        falseRect = textPreRender(Caption, 0, OffText);
        return (trueRect.W > falseRect.W) ? trueRect : falseRect;
    } else {
        return textPreRender(0, Caption, 0);
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", cBoolMenuItem_render);
#ifdef SKIP_ASM
void cBoolMenuItem::render(tRect* rect)
{
    const char* trueText = OnText;
    const char* falseText;
    if (trueText != 0 && (falseText = OffText) != 0) {
        textRender1(*rect, Caption, 0, *Flag ? trueText : falseText);
    } else {
        textRender1(*rect, 0, Caption, 0);
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cEnumMenuItem);
#ifdef SKIP_ASM
cEnumMenuItem::cEnumMenuItem() : cMenuItem(-1)
{
    Caption = 0;
    Enum = 0;
    NumTags = 0;    // (the entry table pointer, Tags, is left unset)
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cEnumMenuItemi);
#ifdef SKIP_ASM
cEnumMenuItem::cEnumMenuItem(int id) : cMenuItem(id)
{
    Caption = 0;
    Enum = 0;
    NumTags = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cEnumMenuItemiPiPCciPC11tCFMEnumTag);
#ifdef SKIP_ASM
cEnumMenuItem::cEnumMenuItem(int id, int* value, const char* caption, int numTags, const tCFMEnumTag* tags)
    : cMenuItem(id)
{
    Caption = caption;
    Enum = value;
    NumTags = numTags;
    Tags = tags;
}
#endif

//100%
INCLUDE_ASM("util/menu", cEnumMenuItem_setEnumTagsNullTerm);
#ifdef SKIP_ASM
// The table ends at the first entry without a text.
void cEnumMenuItem::setEnumTagsNullTerm(int *table)
{
    int index;

    Tags = (const tCFMEnumTag*)table;
    NumTags = 0;
    if (*table != 0) {
        do {
            index = NumTags + 1;
            NumTags = index;
        } while (table[index * 2] != 0);
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", input__13cEnumMenuItem);
#ifdef SKIP_ASM
// Left takes the value before this one, right the one after; from a value that is not in the list they take the first
// and the last.
int cEnumMenuItem::input()
{
    int result = cMenuItem::input();
    if (isLocked()) {
        return result;
    }
    if (result != MIR_Null) {
        return result;
    }
    if (getKey() == kMenuKeySelect) {
        result = Menu->onCommand(this, 0);
    } else {
        int n = NumTags;
        int i = 0;
        while (true) {
            if (i == n) {
                if (getKey() == kMenuKeyLeft || getKey() == kMenuKeyUp) {
                    *Enum = Tags[0].Value;
                    Menu->onChange(this);
                } else if (getKey() == kMenuKeyRight || getKey() == kMenuKeyDown) {
                    *Enum = Tags[NumTags - 1].Value;
                    Menu->onChange(this);
                }
                break;
            }
            if (*Enum == Tags[i].Value) {
                if (getKey() == kMenuKeyLeft || getKey() == kMenuKeyUp) {
                    *Enum = Tags[(i + NumTags - 1) % NumTags].Value;
                    Menu->onChange(this);
                } else if (getKey() == kMenuKeyRight || getKey() == kMenuKeyDown) {
                    *Enum = Tags[(i + 1) % NumTags].Value;
                    Menu->onChange(this);
                }
                break;
            }
            i++;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__13cEnumMenuItem);
#ifdef SKIP_ASM
extern char str_Invalid_b[];

// Measures a list-choice item: the caption on the left with the widest of "Invalid" (str_Invalid_b) and every entry
// name on the right (cMenuItem::textPreRender for each).
tRect cEnumMenuItem::preRender()
{
    tRect best;
    best = textPreRender(Caption, 0, str_Invalid_b);
    for (int i = 0; i < NumTags; i++) {
        tRect measured = textPreRender(Caption, 0, Tags[i].Text);
        if (measured.W > best.W) {
            best = measured;
        }
    }
    return best;
}
#endif

//100%
INCLUDE_ASM("util/menu", cEnumMenuItem_render);
#ifdef SKIP_ASM
void cEnumMenuItem::render(tRect* rect)
{
    int i = 0;
    for (;;) {
        if (i == NumTags) {
            textRender1(*rect, Caption, 0, str_Invalid_b);
            break;
        }
        if (*Enum == Tags[i].Value) {
            textRender1(*rect, Caption, 0, Tags[i].Text);
            return;
        }
        i++;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", __12cSubMenuItemP5cMenuPCc);
#ifdef SKIP_ASM
cSubMenuItem::cSubMenuItem(cMenu* sub, const char* caption) : cMenuItem(-1)
{
    Caption = caption;
    Sub = sub;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__12cSubMenuItem);
#ifdef SKIP_ASM
int cSubMenuItem::input()
{
    int result = cMenuItem::input();
    if (!isLocked() && result == 0 && getKey() == kMenuKeySelect) {
        Menu->MenuSys->pushMenu(Sub);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__12cSubMenuItem);
#ifdef SKIP_ASM
tRect cSubMenuItem::preRender()
{
    return textPreRender(0, Caption, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", cSubMenuItem_render__FPvi);
#ifdef SKIP_ASM
void cSubMenuItem::render(tRect* rect)
{
    textRender1(*rect, 0, Caption, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", __12cPopMenuItemPCc);
#ifdef SKIP_ASM
cPopMenuItem::cPopMenuItem(const char* caption) : cMenuItem(-1)
{
    Caption = caption;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__12cPopMenuItem);
#ifdef SKIP_ASM
int cPopMenuItem::input()
{
    int result = cMenuItem::input();
    if (!isLocked() && result == 0 && getKey() == kMenuKeySelect) {
        Menu->MenuSys->popMenu();
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__12cPopMenuItem);
#ifdef SKIP_ASM
tRect cPopMenuItem::preRender()
{
    return textPreRender(0, Caption, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", cPopMenuItem_render__FPvi);
#ifdef SKIP_ASM
void cPopMenuItem::render(tRect* rect)
{
    textRender1(*rect, 0, Caption, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", __16cCommandMenuItem);
#ifdef SKIP_ASM
cCommandMenuItem::cCommandMenuItem() : cMenuItem(-1)
{
    Caption = 0;
    CmdArg = 0;
    Data = 0;
    State = 0;      // no right-hand state text
}
#endif

//100%
INCLUDE_ASM("util/menu", __16cCommandMenuItemi);
#ifdef SKIP_ASM
cCommandMenuItem::cCommandMenuItem(int id) : cMenuItem(id)
{
    Caption = 0;
    CmdArg = 0;
    Data = 0;
    State = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", __16cCommandMenuItemiPCci);
#ifdef SKIP_ASM
cCommandMenuItem::cCommandMenuItem(int id, const char* caption, int commandArg) : cMenuItem(id)
{
    Caption = caption;
    CmdArg = commandArg;
    Data = 0;
    State = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", init__16cCommandMenuItemPCci);
#ifdef SKIP_ASM
void cCommandMenuItem::init(const char* label, int commandArg)
{
    Caption = label;
    CmdArg = commandArg;
    State = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__16cCommandMenuItem);
#ifdef SKIP_ASM
int cCommandMenuItem::input()
{
    int baseResult = cMenuItem::input();
    if (!isLocked() && baseResult == 0
        && getKey() == kMenuKeySelect) {
        baseResult = Menu->onCommand(this, CmdArg);
    }
    return baseResult;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__16cCommandMenuItem);
#ifdef SKIP_ASM
tRect cCommandMenuItem::preRender()
{
    const char* rightText = State;
    if (rightText != 0) {
        return textPreRender(Caption, 0, rightText);
    } else {
        return textPreRender(0, Caption, 0);
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", cCommandMenuItem_render);
#ifdef SKIP_ASM
void cCommandMenuItem::render(tRect* rect)
{
    const char* rightText = State;
    if (rightText != 0) {
        textRender1(*rect, Caption, 0, rightText);
    } else {
        textRender1(*rect, 0, Caption, 0);
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", __17cCallbackMenuItem);
#ifdef SKIP_ASM
cCallbackMenuItem::cCallbackMenuItem() : cMenuItem(-1)
{
    Caption = 0;
    Callback = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", __17cCallbackMenuItemiPCcPFv_v);
#ifdef SKIP_ASM
cCallbackMenuItem::cCallbackMenuItem(int id, const char* caption, void (*callback)()) : cMenuItem(id)
{
    Caption = caption;
    Callback = callback;
}
#endif

//100%
INCLUDE_ASM("util/menu", init__17cCallbackMenuItemPCcPFv_v);
#ifdef SKIP_ASM
void cCallbackMenuItem::init(const char* label, void (*callback)())
{
    Caption = label;
    Callback = callback;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__17cCallbackMenuItem);
#ifdef SKIP_ASM
int cCallbackMenuItem::input()
{
    int result = cMenuItem::input();
    if (!isLocked() && result == 0 && getKey() == kMenuKeySelect) {
        Callback();
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__17cCallbackMenuItem);
#ifdef SKIP_ASM
extern char str_Callback_on_Select[];

// Measures a callback item: its caption on the left and "[Callback on Select]" (str_Callback_on_Select) on the right
// (cMenuItem::textPreRender).
tRect cCallbackMenuItem::preRender()
{
    return textPreRender(Caption, 0, str_Callback_on_Select);
}
#endif

//100%
INCLUDE_ASM("util/menu", cCallbackMenuItem_render__FPvi);
#ifdef SKIP_ASM
void cCallbackMenuItem::render(tRect* rect)
{
    textRender1(*rect, Caption, 0, str_Callback_on_Select);
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cNullMenuItemPCc);
#ifdef SKIP_ASM
cNullMenuItem::cNullMenuItem(const char* caption) : cMenuItem(-1)
{
    Caption = caption;
}
#endif

//100%
INCLUDE_ASM("util/menu", canHaveFocus__13cNullMenuItem);
#ifdef SKIP_ASM
int cNullMenuItem::canHaveFocus()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__13cNullMenuItem);
#ifdef SKIP_ASM
tRect cNullMenuItem::preRender()
{
    return textPreRender(0, Caption, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", cNullMenuItem_render__FPvi);
#ifdef SKIP_ASM
void cNullMenuItem::render(tRect* rect)
{
    textRender1(*rect, 0, Caption, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", __14cSpaceMenuItemi);
#ifdef SKIP_ASM
cSpaceMenuItem::cSpaceMenuItem(int space) : cMenuItem(-1)
{
    Space = space;
}
#endif

//100%
INCLUDE_ASM("util/menu", canHaveFocus__14cSpaceMenuItem);
#ifdef SKIP_ASM
int cSpaceMenuItem::canHaveFocus()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__14cSpaceMenuItem);
#ifdef SKIP_ASM
tRect cSpaceMenuItem::preRender()
{
    tRect rect;
    rect.X = rect.Y = rect.W = 0.0f;
    rect.H = (float)Space;
    return rect;
}
#endif

//100%
INCLUDE_ASM("util/menu", cSpaceMenuItem_render__FPv);
#ifdef SKIP_ASM
void cSpaceMenuItem::render(tRect*)
{
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cCharMenuItem);
#ifdef SKIP_ASM
cCharMenuItem::cCharMenuItem() : cMenuItem(-1)
{
    Caption = 0;
    Value = 0;
    Min = 0;
    Max = 0;
    AccelDir = 0;
    AccelCount = 0;
    Fraction = 0.0f;    // no sub-step accumulated
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cCharMenuItemi);
#ifdef SKIP_ASM
cCharMenuItem::cCharMenuItem(int id) : cMenuItem(id)
{
    Caption = 0;
    Value = 0;
    Min = 0;
    Max = 0;
    AccelDir = 0;
    AccelCount = 0;
    Fraction = 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cCharMenuItemiPScScScPCc);
#ifdef SKIP_ASM
cCharMenuItem::cCharMenuItem(int id, signed char* value, signed char minValue, signed char maxValue,
                             const char* caption)
    : cMenuItem(id)
{
    Caption = caption;
    Value = value;
    Min = minValue;
    Max = maxValue;
    AccelDir = 0;
    AccelCount = 0;
    Fraction = 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", setMinMax__13cCharMenuItemii);
#ifdef SKIP_ASM
void cCharMenuItem::setMinMax(int lo, int hi)
{
    Max = hi;
    Min = lo;
    if (Value != 0) {
        if (*Value < Min)
            *Value = lo;
        if (*Value > Max)
            *Value = Max;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", zeroValue__13cCharMenuItem);
#ifdef SKIP_ASM
void cCharMenuItem::zeroValue()
{
    if (Min <= 0) {
        *Value = 0;
    } else {
        *Value = Min;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", input__13cCharMenuItem);
#ifdef SKIP_ASM
// Handles input for a signed-byte item: left and right step the value, faster the longer one direction is held.
int cCharMenuItem::input()
{
    int result = cMenuItem::input();
    if (isLocked()) {
        return result;
    }
    if (result != 0) {
        return result;
    }
    float step = getRight() - getLeft();
    int dir;
    if (step <= -0.1f || step >= 0.1f) {
        dir = 1;
        if (step < 0.0f) {
            dir = -1;
        }
    } else {
        dir = 0;
    }
    if (dir == AccelDir) {
        AccelCount++;
    } else {
        AccelCount = 0;
        AccelDir = dir;
        Fraction = (float)dir;
    }
    if (dir != 0) {
        int n = AccelCount;
        step *= 0.1f;
        step *= (float)(n * n / 288);
        float div = 1.0f;
        if (getLeftShift() && getRightShift()) {
            div = 50.0f;
        } else if (getLeftShift()) {
            div = 20.0f;
        } else if (getRightShift()) {
            div = 5.0f;
        }
        step = step / div;
        Fraction += step;
        step = Fraction;
        signed char* valuePtr = Value;
        int cur = *valuePtr;
        int newValue = (int)FloorF((float)cur + step);
        int lo = Min;
        int hi = Max;
        if (newValue < lo) {
            newValue = lo;
        }
        if (hi < newValue) {
            newValue = hi;
        }
        Fraction = step + (float)(cur - newValue);
        *valuePtr = newValue;
        Menu->onChange(this);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__13cCharMenuItem);
#ifdef SKIP_ASM
tRect cCharMenuItem::preRender()
{
    return textPreRender(Caption, 0, "-99999999");
}
#endif

//100%
INCLUDE_ASM("util/menu", cCharMenuItem_render);
#ifdef SKIP_ASM
void cCharMenuItem::render(tRect* rect)
{
    char buf[112];
    sprintf(buf, "%d", *Value);
    textRender1(*rect, Caption, 0, buf);
}
#endif

//100%
INCLUDE_ASM("util/menu", __12cIntMenuItem);
#ifdef SKIP_ASM
cIntMenuItem::cIntMenuItem() : cMenuItem(-1)
{
    Caption = 0;
    Value = 0;
    Min = 0;
    Max = 0;
    AccelDir = 0;
    AccelCount = 0;
    Fraction = 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", __12cIntMenuItemi);
#ifdef SKIP_ASM
cIntMenuItem::cIntMenuItem(int id) : cMenuItem(id)
{
    Caption = 0;
    Value = 0;
    Min = 0;
    Max = 0;
    AccelDir = 0;
    AccelCount = 0;
    Fraction = 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", __12cIntMenuItemiPiiiPCc);
#ifdef SKIP_ASM
cIntMenuItem::cIntMenuItem(int id, int* value, int minValue, int maxValue, const char* caption) : cMenuItem(id)
{
    Caption = caption;
    Value = value;
    Min = minValue;
    Max = maxValue;
    AccelDir = 0;
    AccelCount = 0;
    Fraction = 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", setMinMax__12cIntMenuItemii);
#ifdef SKIP_ASM
void cIntMenuItem::setMinMax(int minValue, int maxValue)
{
    Max = maxValue;
    Min = minValue;
    if (Value != 0) {
        if (*Value < minValue) {
            *Value = minValue;
        }
        if (*Value > Max) {
            *Value = Max;
        }
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", zeroValue__12cIntMenuItem);
#ifdef SKIP_ASM
void cIntMenuItem::zeroValue()
{
    int* valuePtr = Value;
    int minValue = Min;
    if (minValue <= 0) {
        *valuePtr = 0;
    } else {
        *valuePtr = minValue;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", input__12cIntMenuItem);
#ifdef SKIP_ASM
// Handles input for an int item: left and right step the value, faster the longer the direction is held.
int cIntMenuItem::input()
{
    int result = cMenuItem::input();
    if (isLocked()) {
        return result;
    }
    if (result != 0) {
        return result;
    }
    float side = getRight() - getLeft();
    int dir;
    if (side <= -0.1f || side >= 0.1f) {
        dir = 1;
        if (side < 0.0f) {
            dir = -1;
        }
    } else {
        dir = 0;
    }
    if (dir == AccelDir) {
        AccelCount++;
    } else {
        AccelCount = 0;
        AccelDir = dir;
        Fraction = (float)dir;
    }
    if (dir != 0) {
        int n = AccelCount;
        side *= 0.1f;
        side *= (float)(n * n / 288);
        float div = 1.0f;
        if (getLeftShift() && getRightShift()) {
            div = 50.0f;
        } else if (getLeftShift()) {
            div = 20.0f;
        } else if (getRightShift()) {
            div = 5.0f;
        }
        side = side / div;
        Fraction += side;
        side = Fraction;
        int* valuePtr = Value;
        int cur = *valuePtr;
        int newValue = (int)FloorF((float)cur + side);
        int lo = Min;
        int hi = Max;
        if (newValue < lo) {
            newValue = lo;
        }
        if (hi < newValue) {
            newValue = hi;
        }
        Fraction = side + (float)(cur - newValue);
        *valuePtr = newValue;
        Menu->onChange(this);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__12cIntMenuItem);
#ifdef SKIP_ASM
tRect cIntMenuItem::preRender()
{
    return textPreRender(Caption, 0, "-99999999");
}
#endif

//100%
INCLUDE_ASM("util/menu", cIntMenuItem_render);
#ifdef SKIP_ASM
void cIntMenuItem::render(tRect* rect)
{
    char buf[112];
    sprintf(buf, "%d", *Value);
    textRender1(*rect, Caption, 0, buf);
}
#endif

//100%
INCLUDE_ASM("util/menu", __14cFloatMenuItem);
#ifdef SKIP_ASM
cFloatMenuItem::cFloatMenuItem() : cMenuItem(-1)
{
    ValueScale = 1.0f;
    Caption = 0;
    Value = 0;
    Min = 0.0f;
    Max = 0.0f;
    AccelDir = 0;
    AccelCount = 0;
    ValueOffset = 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", __14cFloatMenuItemiPfffPCc);
#ifdef SKIP_ASM
cFloatMenuItem::cFloatMenuItem(int id, float* value, float minValue, float maxValue, const char* caption)
    : cMenuItem(id)
{
    Caption = caption;
    Value = value;
    Min = minValue;
    Max = maxValue;
    ValueScale = 1.0f;
    AccelDir = 0;
    AccelCount = 0;
    ValueOffset = 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__14cFloatMenuItem);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Handles input for a float item: left and right move the value by a fraction of its range, faster while held.
int cFloatMenuItem::input()
{
    int result = cMenuItem::input();
    if (isLocked()) {
        return result;
    }
    if (result != 0) {
        return result;
    }
    float side = getRight() - getLeft();
    int dir;
    if (side <= -0.1f || side >= 0.1f) {
        dir = 1;
        if (side < 0.0f) {
            dir = -1;
        }
    } else {
        dir = 0;
    }
    if (dir == AccelDir) {
        AccelCount++;
    } else {
        AccelCount = 0;
        AccelDir = dir;
    }
    if (dir != 0) {
        float div = 1.0f;
        if (getLeftShift() && getRightShift()) {
            div = 50.0f;
        } else if (getLeftShift()) {
            div = 20.0f;
        } else if (getRightShift()) {
            div = 5.0f;
        }
        int n = AccelCount;
        float k = (float)(n * n) * 50.0f;
        k /= div;
        k *= 1.0f / 14400.0f;
        k = MaxOf(k, 1.0f);
        float step = 0.00005f;
        step = k * step;
        step /= div;
        float* valuePtr = Value;
        float value = ValueScale * *valuePtr + ValueOffset;
        value += side * step * (Max - Min);
        if (value < Min) {
            value = Min;
        }
        if (Max < value) {
            value = Max;
        }
        *Value = (value - ValueOffset) / ValueScale;
        Menu->onChange(this);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", zeroValue__14cFloatMenuItem);
#ifdef SKIP_ASM
void cFloatMenuItem::zeroValue()
{
    float* valuePtr = Value;
    float minValue = Min;
    if (minValue <= 0.0f) {
        *valuePtr = 0.0f;
    } else {
        *valuePtr = minValue;
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__14cFloatMenuItem);
#ifdef SKIP_ASM
tRect cFloatMenuItem::preRender()
{
    return textPreRender(Caption, 0, "-9999999999.999");
}
#endif

//100%
INCLUDE_ASM("util/menu", prettyFloat);
#ifdef SKIP_ASM
// Formats a float as a string with fewer decimals the larger it is.
cBXString prettyFloat(float value)
{
    float logValue = logf(value) / logf(10.0f) + 4.343162e-5f;
    float logFloor;
    logFloor = TruncF(logValue);
    if (logValue < logFloor) logFloor -= 1.0f;
    int n = (int)logFloor;
    const char* fmt;
    if (n < 0) {
        fmt = "%.4f";
    } else if (n < 1) {
        fmt = "%.3f";
    } else if (n < 2) {
        fmt = "%.2f";
    } else if (n < 3) {
        fmt = "%.1f";
    } else if (n < 7) {
        fmt = "%.0f";
    } else {
        fmt = "%.3g";
    }
    cBXString formatted;
    cBXString_printf(&formatted, fmt, (double)(value));
    return formatted;
}
#endif

//100%
INCLUDE_ASM("util/menu", cFloatMenuItem_render);
#ifdef SKIP_ASM
void cFloatMenuItem::render(tRect* rect)
{
    textRender1(*rect, Caption, 0, prettyFloat(*Value * ValueScale + ValueOffset).Str);
}
#endif

//100%
INCLUDE_ASM("util/menu", __14cAngleMenuItemiPfPCcff);
#ifdef SKIP_ASM
cAngleMenuItem::cAngleMenuItem(int id, float* value, const char* caption, float minValue, float maxValue)
    : cMenuItem(id)
{
    Caption = caption;
    Value = value;
    Min = minValue;
    Max = maxValue;
    AccelDir = 0;
    AccelCount = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__14cAngleMenuItem);
#ifdef SKIP_ASM
// Handles input for an angle item: left and right move the angle by a fraction of its range, faster while held.
int cAngleMenuItem::input()
{
    int result = cMenuItem::input();
    if (isLocked()) {
        return result;
    }
    if (result != 0) {
        return result;
    }
    float side = getRight() - getLeft();
    int dir;
    if (side <= -0.1f || side >= 0.1f) {
        dir = 1;
        if (side < 0.0f) {
            dir = -1;
        }
    } else {
        dir = 0;
    }
    if (dir == AccelDir) {
        AccelCount++;
    } else {
        AccelCount = 0;
        AccelDir = dir;
    }
    if (dir != 0) {
        int n = AccelCount;
        float k = (float)(n * n) * 0.0034722222f;
        k = MaxOf(k, 1.0f);
        float step = 0.00005f;
        step = k * step;
        float* valuePtr = Value;
        *valuePtr = *valuePtr + side * step * (Max - Min);
        if (*Value < Min) {
            *Value = Min;
        }
        if (Max < *Value) {
            *Value = Max;
        }
        Menu->onChange(this);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__14cAngleMenuItem);
#ifdef SKIP_ASM
tRect cAngleMenuItem::preRender()
{
    return textPreRender(Caption, 0, "-9999999999.999");
}
#endif

//100%
INCLUDE_ASM("util/menu", cAngleMenuItem_render);
#ifdef SKIP_ASM
void cAngleMenuItem::render(tRect* rect)
{
    char buf[112];
    sprintf(buf, "%3.2f", (double)(*Value * 57.295776f));
    textRender1(*rect, Caption, 0, buf);
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cTextMenuItemPCcT1);
#ifdef SKIP_ASM
cTextMenuItem::cTextMenuItem(const char* caption, const char* text) : cMenuItem(-1)
{
    Caption = caption;
    CursorPos = 0;
    strncpy(Text, text, 0xF);
    Text[0xF] = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__13cTextMenuItem);
#ifdef SKIP_ASM
static inline int validChar_E488(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '!';
}

// Steps *c by step until it is a valid name character. (cTextMenuItem::input passes &Text[CursorPos]: an inline
// function's argument keeps retail's address order, index + this, then + 0x18.)
static inline void stepChar_E488(char* c, int step)
{
    do {
        *c += step;
    } while (!validChar_E488(*c));
}

// Handles input for a text-entry item: moves the cursor, cycles, inserts and deletes characters, and takes typed
// keys.
int cTextMenuItem::input()
{
    int result = cMenuItem::input();
    if (result == 0) {
    int len = strlen(Text);
    int mod = len + 1;
    if (mod >= 16) {
        mod = 15;
    }
    int key = getKey();
    if (key == kMenuKeyLeft) {
        CursorPos = (CursorPos + mod - 1) % mod;
    } else if (key == kMenuKeyRight) {
        CursorPos = (CursorPos + 1) % mod;
    } else if (key == kMenuKeyLeftShift) {
        stepChar_E488(&Text[CursorPos], -1);
    } else if (key == kMenuKeyRightShift) {
        stepChar_E488(&Text[CursorPos], 1);
    } else if (key == kMenuKeyOpt1) {
        if (len < 14) {
            for (int i = CursorPos; i < len; i++) {
                Text[i + 1] = Text[i];
            }
            Text[CursorPos] = '_';
        }
    } else if (key == kMenuKeyOpt2) {
        if (len != 0 && CursorPos < len) {
            for (int i = CursorPos; i < len - 1; i++) {
                Text[i] = Text[i + 1];
            }
            Text[len - 1] = 0;
        }
    } else if (key == kMenuKeySelect) {
        result = MIR_NextItem;
    } else {
        int code = Menu->MenuSys->getVKey();
        int ch = Menu->MenuSys->getAsciiKey();
        if (code == kVK_Back) {
            if (len != 0 && CursorPos > 0) {
                for (int i = CursorPos; i < len - 1; i++) {
                    Text[i] = Text[i + 1];
                }
                Text[len - 1] = 0;
                CursorPos--;
            }
        } else if (validChar_E488(ch)) {
            if (len < 14) {
                for (int i = CursorPos; i < len; i++) {
                    Text[i + 1] = Text[i];
                }
                Text[CursorPos++] = ch;
            }
        }
    }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__13cTextMenuItem);
#ifdef SKIP_ASM
tRect cTextMenuItem::preRender()
{
    char buf[0x20];
    char* name = Text;
    int focused = this == Menu->getFocusItem();
    strcpy(buf, name);
    int len = strlen(name);
    if (focused && CursorPos == len && CursorPos < 15) {
        strcat(buf, "_");
    }
    tRect rowRect;
    tRect measured = textPreRender(Caption, 0, buf);
    rowRect = measured;
    return rowRect;
}
#endif

//100%
INCLUDE_ASM("util/menu", cTextMenuItem_render);
#ifdef SKIP_ASM
void cTextMenuItem::render(tRect* rect)
{
    char buf[0x20];
    char* name = Text;
    int focused = this == Menu->getFocusItem();
    strcpy(buf, name);
    int len = strlen(name);
    if (focused && CursorPos == len && CursorPos < 15) {
        strcat(buf, "_");
    }
    {
        cMenu* menu = Menu;
        menu->drawBox(*rect, *(focused ? &kBoxSelectedColor : &kBoxUnselectedColor));
    }
    tRGB* col = this == Menu->getFocusItem() ? &kTextSelectedColor : &kTextUnselectedColor;
    tARGB textColor;
    textColor.A = 1.0f;
    textColor.R = col->R;
    textColor.G = col->G;
    textColor.B = col->B;
    Menu->MenuSys->Font->Color = textColor;
    Menu->MenuSys->Font->ShadowOffset = t2Vector(2.0f, 2.0f);
    char* label = (char*)Caption;
    if (label) {
        Menu->MenuSys->Font->text(rect->X + 16.0f, rect->Y + 6.0f - 1.0f, label);
    }
    cFont* font = Menu->MenuSys->Font;
    float w = font->textExtent(buf, 0, 0, font->Scale.x, font->Scale.y);
    Menu->MenuSys->Font->text(rect->X + (rect->W - w) - 16.0f, rect->Y + 6.0f - 1.0f, buf);
    if (focused) {
        font = Menu->MenuSys->Font;
        float w1 = font->textExtent(buf + CursorPos, 0, 0, font->Scale.x, font->Scale.y);
        font = Menu->MenuSys->Font;
        char* next = buf + 1;
        float w2 = font->textExtent(next + CursorPos, 0, 0, font->Scale.x, font->Scale.y);
        float x1 = rect->X + (rect->W - w1) - 16.0f;
        float bot = rect->Y + rect->H - 6.0f;
        float x2 = rect->X + (rect->W - w2) - 16.0f;
        float y1 = bot - 4.0f;
        float y2 = bot - 1.0f;
        tBxVertex cursorVerts[4];
        float zero = 0.0f;
        float one = 1.0f;
        t4Vector vertexPos;
        vertexPos.x = x1;
        vertexPos.y = y1;
        vertexPos.z = zero;
        vertexPos.w = one;
        cursorVerts[0].v = zero;
        cursorVerts[0].u = zero;
        cursorVerts[0].one = one;
        cursorVerts[0].r = (int)(textColor.R * 127.0f);
        cursorVerts[0].g = (int)(textColor.G * 127.0f);
        cursorVerts[0].b = (int)(textColor.B * 127.0f);
        cursorVerts[0].a = 0x7F;
        cursorVerts[0].p = vertexPos;
        vertexPos.x = x1;
        vertexPos.y = y2;
        vertexPos.z = zero;
        vertexPos.w = one;
        cursorVerts[1] = cursorVerts[0];
        cursorVerts[1].p = vertexPos;
        vertexPos.x = x2;
        vertexPos.y = y1;
        vertexPos.z = zero;
        vertexPos.w = one;
        cursorVerts[2] = cursorVerts[0];
        cursorVerts[2].p = vertexPos;
        vertexPos.x = x2;
        vertexPos.y = y2;
        vertexPos.z = zero;
        vertexPos.w = one;
        cursorVerts[3] = cursorVerts[0];
        cursorVerts[3].p = vertexPos;
        GrMan->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
        GrMan->SetTexture(-1, 0);
        GrMan->RenderTriStrip(4, cursorVerts, 0);
    }
    Menu->MenuSys->Font->ShadowOffset = t2Vector(0.0f, 0.0f);
}
#endif

//100%
INCLUDE_ASM("util/menu", __14cColorMenuItemP5tARGBi);
#ifdef SKIP_ASM
cColorMenuItem::cColorMenuItem(tARGB* color, int adjust) : cMenuItem(-1)
{
    Color = color;
    Adjust = adjust;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__14cColorMenuItem);
#ifdef SKIP_ASM
// Handles input for a colour-channel item: left and right move the channel between 0 and 1, faster while held.
int cColorMenuItem::input()
{
    int result = cMenuItem::input();
    if (isLocked()) {
        return result;
    }
    if (result != 0) {
        return result;
    }
    float side = getRight() - getLeft();
    int dir;
    if (side <= -0.1f || side >= 0.1f) {
        dir = 1;
        if (side < 0.0f) {
            dir = -1;
        }
    } else {
        dir = 0;
    }
    if (dir == AccelDir) {
        AccelCount++;
    } else {
        AccelCount = 0;
        AccelDir = dir;
    }
    if (dir != 0) {
        int n = AccelCount;
        int accel = MaxOf(n * n / 288, 1);
        // channel Adjust of the colour (A, R, G, B in order)
        float* chanPtr = &(&Color->A)[Adjust];
        float step = 0.000390625f;
        step = (float)accel * step;
        float value = *chanPtr;
        value += side * step;
        if (value < 0.0f) {
            value = 0.0f;
        }
        if (1.0f < value) {
            value = 1.0f;
        }
        *chanPtr = value;
        Menu->onChange(this);
    }
    return result;
}
#endif

// One of a colour's A, R, G and B.
static inline float& getChannel(tARGB* color, int adjust)
{
    return (&color->A)[adjust];
}

//100%
INCLUDE_ASM("util/menu", preRender__14cColorMenuItem);
#ifdef SKIP_ASM
tRect cColorMenuItem::preRender()
{
    tRect rect;
    char buf[64];
    sprintf(buf, "%.3f   999", (double)getChannel(Color, Adjust));
    rect.X = rect.Y = 0.0f;
    cFont* font = fontOf(this);
    rect.H = (float)font->MaxCharHeight * font->BaseScale.y + 12.0f;
    rect.W = MAX_OF(MAX_OF(textWidth(this, ColorNames[0]), textWidth(this, ColorNames[1])),
                    textWidth(this, ColorNames[2]));
    rect.W = rect.W + textWidth(this, buf) + 144.0f;
    return rect;
}
#endif

//100%
INCLUDE_ASM("util/menu", cColorMenuItem_render);
#ifdef SKIP_ASM
// Draws a colour-channel item: its channel name, its value and a gradient bar with a marker at the value.
void cColorMenuItem::render(tRect* rect)
{
    {
        // Through the entry: a virtual call would keep &entry live across getFocusItem (retail keeps the vptr).
        cMenu* menu = Menu;
        menu->drawBox1(rect, this == menu->getFocusItem());
    }
    float barX = rect->X + rect->W - 16.0f - 80.0f;
    float textX = barX - 16.0f;
    tRGB* col = this == Menu->getFocusItem() ? &kTextSelectedColor : &kTextUnselectedColor;
    tARGB textClr;
    textClr.A = 1.0f;
    textClr.R = col->R;
    textClr.G = col->G;
    textClr.B = col->B;
    Menu->MenuSys->Font->Color = textClr;
    Menu->MenuSys->Font->ShadowOffset = t2Vector(2.0f, 2.0f);
    Menu->MenuSys->Font->text(rect->X + 16.0f, rect->Y + 6.0f - 1.0f, ColorNames[Adjust]);
    char buf[0x10];
    sprintf(buf, "%.3f  %03d",
            (double)(getChannel(Color, Adjust)),
            (int)(getChannel(Color, Adjust) * 255.99f));
    cFont* font = Menu->MenuSys->Font;
    float w = font->textExtent(buf, 0, 0, font->Scale.x, font->Scale.y);
    font->text(textX - w, rect->Y + 6.0f - 1.0f, buf);

    tARGB rampStart = *Color;
    tARGB rampEnd = *Color;
    getChannel(&rampStart, Adjust) = 0.0f;
    getChannel(&rampEnd, Adjust) = 1.0f;
    tRect barRect;
    barRect.X = barX;
    barRect.Y = rect->Y + rect->H - 6.0f - 10.0f;
    barRect.W = 80.0f;
    barRect.H = 10.0f;
    tBxVertex verts[4];
    float zero = 0.0f;
    float one = 1.0f;
    t4Vector vertPos;
    verts[0].r = (int)(rampStart.R * 128.0f);
    verts[0].g = (int)(rampStart.G * 128.0f);
    verts[0].b = (int)(rampStart.B * 128.0f);
    verts[0].a = 128;
    verts[0].v = zero;
    verts[0].u = zero;
    verts[0].one = one;
    vertPos.x = barRect.X;
    vertPos.y = barRect.Y;
    vertPos.z = zero;
    vertPos.w = one;
    verts[0].p = vertPos;
    verts[1].r = (int)(rampStart.R * 128.0f);
    verts[1].g = (int)(rampStart.G * 128.0f);
    verts[1].b = (int)(rampStart.B * 128.0f);
    verts[1].a = 128;
    verts[1].v = zero;
    verts[1].u = zero;
    verts[1].one = one;
    vertPos.x = barRect.X;
    vertPos.y = barRect.Y + barRect.H;
    vertPos.z = zero;
    vertPos.w = one;
    verts[1].p = vertPos;
    verts[2].r = (int)(rampEnd.R * 128.0f);
    verts[2].g = (int)(rampEnd.G * 128.0f);
    verts[2].b = (int)(rampEnd.B * 128.0f);
    verts[2].a = 128;
    verts[2].v = zero;
    verts[2].u = zero;
    verts[2].one = one;
    vertPos.x = barRect.X + barRect.W;
    vertPos.y = barRect.Y;
    vertPos.z = zero;
    vertPos.w = one;
    verts[2].p = vertPos;
    verts[3].r = (int)(rampEnd.R * 128.0f);
    verts[3].g = (int)(rampEnd.G * 128.0f);
    verts[3].b = (int)(rampEnd.B * 128.0f);
    verts[3].a = 128;
    verts[3].v = zero;
    verts[3].u = zero;
    verts[3].one = one;
    vertPos.x = barRect.X + barRect.W;
    vertPos.y = barRect.Y + barRect.H;
    vertPos.z = zero;
    vertPos.w = one;
    verts[3].p = vertPos;
    if (Color->A != 1.0f) {
        GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    } else {
        GrMan->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    }
    GrMan->SetTexture(-1, 0);
    GrMan->RenderTriStrip(4, verts, 0);

    float mx = barRect.X + barRect.W * getChannel(Color, Adjust);
    verts[0].r = (int)(textClr.R * 128.0f);
    verts[0].g = (int)(textClr.G * 128.0f);
    verts[0].b = (int)(textClr.B * 128.0f);
    vertPos.x = mx - 5.0f; vertPos.y = barRect.Y - 7.0f; vertPos.z = 0.0f; vertPos.w = 1.0f;
    verts[0].p = vertPos;
    verts[1].r = (int)(textClr.R * 128.0f);
    verts[1].g = (int)(textClr.G * 128.0f);
    verts[1].b = (int)(textClr.B * 128.0f);
    vertPos.x = mx; vertPos.y = barRect.Y - 2.0f; vertPos.z = 0.0f; vertPos.w = 1.0f;
    verts[1].p = vertPos;
    verts[2].r = (int)(textClr.R * 128.0f);
    verts[2].g = (int)(textClr.G * 128.0f);
    verts[2].b = (int)(textClr.B * 128.0f);
    vertPos.x = mx + 5.0f; vertPos.y = barRect.Y - 7.0f; vertPos.z = 0.0f; vertPos.w = 1.0f;
    verts[2].p = vertPos;
    GrMan->RenderTriStrip(3, verts, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", onCommand__19cExpandMenuItemMenuP9cMenuItemi);
#ifdef SKIP_ASM
// Passes a command from an expandable item's inner menu on to the menu that holds the expandable item.
int cExpandMenuItemMenu::onCommand(cMenuItem* item, int commandArg)
{
    return Item->onCommand(item, commandArg);
}
#endif

//100%
INCLUDE_ASM("util/menu", onChange__19cExpandMenuItemMenuP9cMenuItem);
#ifdef SKIP_ASM
// Reports a value change in an expandable item's inner menu to the menu that holds the expandable item.
void cExpandMenuItemMenu::onChange(cMenuItem* item)
{
    Item->onChange(item);
}
#endif

//100%
INCLUDE_ASM("util/menu", __15cExpandMenuItem);
#ifdef SKIP_ASM
cExpandMenuItem::cExpandMenuItem() : cMenuItem(-1), Title(0)
{
    ExpandMenu.Item = this;
}
#endif

//100%
INCLUDE_ASM("util/menu", __15cExpandMenuItemiP9cMenuItem);
#ifdef SKIP_ASM
cExpandMenuItem::cExpandMenuItem(int id, cMenuItem* title) : cMenuItem(id), Title(title)
{
    ExpandMenu.Item = this;
    if (Title != 0) {
        addItem(Title, -1);
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", zeroValue__15cExpandMenuItem);
#ifdef SKIP_ASM
void cExpandMenuItem::zeroValue()
{
    ExpandMenu.getFocusItem()->zeroValue();
}
#endif

//100%
INCLUDE_ASM("util/menu", addItem__15cExpandMenuItemP9cMenuItemi);
#ifdef SKIP_ASM
// Adds an item to an expandable menu item's embedded sub-menu (cMenu::addItem).
void cExpandMenuItem::addItem(cMenuItem* item, int index)
{
    ExpandMenu.addItem(item, index);
}
#endif

//100%
INCLUDE_ASM("util/menu", remItem__15cExpandMenuItemi);
#ifdef SKIP_ASM
// Removes an item from an expandable item's sub-menu: forwards to cMenu::remItem on the embedded menu.
void cExpandMenuItem::remItem(int index)
{
    ExpandMenu.remItem(index);
}
#endif

//100%
INCLUDE_ASM("util/menu", remAllItems__15cExpandMenuItem);
#ifdef SKIP_ASM
// Empties an expandable item's sub-menu (cMenu::remAllItems on +0x18), then adds the title item back to it, when
// there is one.
void cExpandMenuItem::remAllItems()
{
    ExpandMenu.remAllItems();
    cMenuItem* item = Title;
    if (item != 0) {
        addItem(item, -1);
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", setTitle__15cExpandMenuItemP9cMenuItem);
#ifdef SKIP_ASM
// Replaces an expandable item's title: removes the old title from the sub-menu if it is there, stores
void cExpandMenuItem::setTitle(cMenuItem* item)
{
    for (int i = 0; i < ExpandMenu.NumItems; i++) {
        if (ExpandMenu.Items[i] == Title) {
            ExpandMenu.remItem(i);
            break;
        }
    }
    Title = item;
    addItem(item, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", input__15cExpandMenuItem);
#ifdef SKIP_ASM
int cExpandMenuItem::input()
{
    ExpandMenu.checkFocus();
    int prev = ExpandMenu.FocusItem;
    int key = ExpandMenu.Items[prev]->input();
    if (isLocked()) {
        return key;
    }
    switch (key) {
    case MIR_NextItem:
        ExpandMenu.nextFocus();
        if (prev < ExpandMenu.FocusItem) {
            return 0;
        }
        ExpandMenu.setFocus(prev);
        return MIR_NextItem;
    case MIR_PrevItem:
        ExpandMenu.prevFocus();
        if (ExpandMenu.FocusItem < prev) {
            return 0;
        }
        ExpandMenu.setFocus(prev);
        return MIR_PrevItem;
    }
    return key;
}
#endif

//100%
INCLUDE_ASM("util/menu", onCommand__15cExpandMenuItemP9cMenuItemi);
#ifdef SKIP_ASM
// Passes a command from an item inside an expandable menu item on to the menu that owns it: returns the parent menu's
// onCommand with item and commandArg.
int cExpandMenuItem::onCommand(cMenuItem* item, int commandArg)
{
    return Menu->onCommand(item, commandArg);
}
#endif

//100%
INCLUDE_ASM("util/menu", onChange__15cExpandMenuItemP9cMenuItem);
#ifdef SKIP_ASM
// Tells the parent menu that this expandable menu item's value changed (its onChange with this item); the inner item
// that changed goes no further.
void cExpandMenuItem::onChange(cMenuItem*)
{
    Menu->onChange(this);
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__15cExpandMenuItem);
#ifdef SKIP_ASM
tRect cExpandMenuItem::preRender()
{
    tRect total;
    float zero = 0.0f;
    total.H = zero;
    total.W = zero;
    total.Y = zero;
    total.X = zero;
    ExpandMenu.MenuSys = Menu->MenuSys;
    for (int i = 0; i < ExpandMenu.NumItems; i++) {
        if (ExpandMenu.Items[i]->isActive()) {
            ItemRect[i] = ExpandMenu.Items[i]->preRender();
            if (this == Menu->getFocusItem() || ExpandMenu.Items[i] == Title) {
                total.H += ItemRect[i].H;
            }
            float itemWidth = ItemRect[i].W;
            if (ExpandMenu.Items[i] != Title) {
                itemWidth += 20.0f;
            }
            if (total.W < itemWidth) {
                total.W = itemWidth;
            }
        } else {
            tRect none;
            none.X = 0;
            none.Y = 0;
            none.W = 0;
            none.H = 0;
            ItemRect[i] = none;
        }
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("util/menu", cExpandMenuItem_render);
#ifdef SKIP_ASM
// cMenu::getItem as an inline (the 2003 preview's; retail's own out-of-line copy is cMenu::getItem).
static inline cMenuItem* menuItemAt(cMenu* menu, int i)
{
    return menu->Items[i];
}

// Draws an expandable menu item: its title and, while it has the focus, its sub-items.
void cExpandMenuItem::render(tRect* rect)
{
    tRect pos = *rect;
    for (int i = 0; i < ExpandMenu.NumItems; i++) {
        if (menuItemAt(&ExpandMenu, i)->isActive() == 0) {
            continue;
        }
        if (this == Menu->getFocusItem() || menuItemAt(&ExpandMenu, i) == Title) {
            int off = menuItemAt(&ExpandMenu, i) == Title ? 0 : 20;
            ItemRect[i].X = pos.X + (float)off;
            ItemRect[i].Y = pos.Y;
            ItemRect[i].W = pos.W - (float)off;
            menuItemAt(&ExpandMenu, i)->render(&ItemRect[i]);
            pos.Y += ItemRect[i].H;
        }
    }
}
#endif

//100%
INCLUDE_ASM("util/menu", gainFocus__15cExpandMenuItem12tMIGainFocus);
#ifdef SKIP_ASM
// Gives an expandable menu item the focus and selects the sub-item matching the direction it was entered from.
void cExpandMenuItem::gainFocus(tMIGainFocus from)
{
    cMenuItem::gainFocus(from);
    switch (from) {
    case MIGF_FromAbove:
        ExpandMenu.setFocus(0);
        break;
    case MIGF_FromBelow:
        ExpandMenu.setFocus(-1);
        break;
    }
    ExpandMenu.onGainFocus(Menu->MenuSys);
}
#endif

//100%
INCLUDE_ASM("util/menu", loseFocus__15cExpandMenuItem);
#ifdef SKIP_ASM
// Takes the focus away from an expandable menu item and its sub-menu.
void cExpandMenuItem::loseFocus()
{
    cMenuItem::loseFocus();
    ExpandMenu.onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("util/menu", __17cRGBTitleMenuItemPCcP5tARGB);
#ifdef SKIP_ASM
cRGBTitleMenuItem::cRGBTitleMenuItem(const char* caption, tARGB* color) : cMenuItem(-1)
{
    Color = color;
    Caption = caption;
}
#endif

//100%
INCLUDE_ASM("util/menu", canHaveFocus__17cRGBTitleMenuItem);
#ifdef SKIP_ASM
int cRGBTitleMenuItem::canHaveFocus()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__17cRGBTitleMenuItem);
#ifdef SKIP_ASM
tRect cRGBTitleMenuItem::preRender()
{
    tRect rect = textPreRender(Caption, 0, 0);
    rect.W += 36.0f;
    rect.H = MaxOf(rect.H, 29.0f);
    return rect;
}
#endif

//100%
INCLUDE_ASM("util/menu", cRGBTitleMenuItem_render);
#ifdef SKIP_ASM
void cRGBTitleMenuItem::render(tRect* rect)
{
    textRender1(*rect, Caption, 0, 0);
    tBxVertex verts[4];
    tRect rc;
    rc.W = 20.0f;
    rc.H = 17.0f;
    rc.X = rect->X + rect->W - 16.0f - rc.W;
    rc.Y = rect->Y + 6.0f + 2.0f;
    float x2 = rc.X + rc.W;
    float y2 = rc.Y + rc.H;
    tARGB* colour = Color;
    float zeroF = 0.0f;
    float one = 1.0f;
    verts[0].r = (int)(colour->R * 128.0f);
    verts[0].g = (int)(colour->G * 128.0f);
    verts[0].b = (int)(colour->B * 128.0f);
    verts[0].a = (int)(colour->A * 128.0f);
    verts[0].v = zeroF;
    verts[0].u = zeroF;
    verts[0].one = one;
    verts[0].p = t4Vector(rc.X, rc.Y, zeroF, one);
    verts[1].r = (int)(colour->R * 128.0f);
    verts[1].g = (int)(colour->G * 128.0f);
    verts[1].b = (int)(colour->B * 128.0f);
    verts[1].a = (int)(colour->A * 128.0f);
    verts[1].v = zeroF;
    verts[1].u = zeroF;
    verts[1].one = one;
    verts[1].p = t4Vector(rc.X, y2, zeroF, one);
    verts[2].r = (int)(colour->R * 128.0f);
    verts[2].g = (int)(colour->G * 128.0f);
    verts[2].b = (int)(colour->B * 128.0f);
    verts[2].a = (int)(colour->A * 128.0f);
    verts[2].v = zeroF;
    verts[2].u = zeroF;
    verts[2].one = one;
    verts[2].p = t4Vector(x2, rc.Y, zeroF, one);
    verts[3].r = (int)(colour->R * 128.0f);
    verts[3].g = (int)(colour->G * 128.0f);
    verts[3].b = (int)(colour->B * 128.0f);
    verts[3].a = (int)(colour->A * 128.0f);
    verts[3].v = zeroF;
    verts[3].u = zeroF;
    verts[3].one = one;
    verts[3].p = t4Vector(x2, y2, zeroF, one);
    if (colour->A != 1.0f) {
        GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    } else {
        GrMan->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    }
    GrMan->SetTexture(-1, 0);
    GrMan->RenderTriStrip(4, verts, 0);
}
#endif

//100%
INCLUDE_ASM("util/menu", __13cARGBMenuItemiPCcP5tARGB);
#ifdef SKIP_ASM
cARGBMenuItem::cARGBMenuItem(int id, const char* caption, tARGB* color)
    : cExpandMenuItem(id, &TitleItem), Color(color), Alpha(color, 0), Red(color, 1), Green(color, 2), Blue(color, 3),
      TitleItem(caption, color)
{
    addItem(&Alpha, -1);
    addItem(&Red, -1);
    addItem(&Green, -1);
    addItem(&Blue, -1);
}
#endif

//99.29%
INCLUDE_ASM("util/menu", input__13cARGBMenuItem);
#ifdef SKIP_ASM
int cARGBMenuItem::input()
{
    return cExpandMenuItem::input();
}
#endif

//100%
INCLUDE_ASM("util/menu", __20cVectorTitleMenuItemPCcP8t3Vector);
#ifdef SKIP_ASM
cVectorTitleMenuItem::cVectorTitleMenuItem(const char* caption, t3Vector* vector) : cMenuItem(-1)
{
    Vector = vector;
    Caption = caption;
}
#endif

//100%
INCLUDE_ASM("util/menu", canHaveFocus__20cVectorTitleMenuItem);
#ifdef SKIP_ASM
int cVectorTitleMenuItem::canHaveFocus()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__20cVectorTitleMenuItem);
#ifdef SKIP_ASM
tRect cVectorTitleMenuItem::preRender()
{
    char buf[0x80];
    const char* fmt = "%.2f, %.2f, %.2f";
    double x = (double)(Vector->x);
    double y = (double)(Vector->y);
    double z = (double)(Vector->z);
    sprintf(buf, fmt, x, y, z);
    return textPreRender(Caption, 0, buf);
}
#endif

//100%
INCLUDE_ASM("util/menu", cVectorTitleMenuItem_render);
#ifdef SKIP_ASM
void cVectorTitleMenuItem::render(tRect* rect)
{
    char buf[0x80];
    const char* fmt = "%.2f, %.2f, %.2f";
    double x = (double)(Vector->x);
    double y = (double)(Vector->y);
    double z = (double)(Vector->z);
    sprintf(buf, fmt, x, y, z);
    textRender1(*rect, Caption, 0, buf);
}
#endif

//100%
INCLUDE_ASM("util/menu", __15cVectorMenuItemiP8t3VectorPCcff);
#ifdef SKIP_ASM
extern char str_X[];
extern char str_Y_b[];
extern char str_Z[];

cVectorMenuItem::cVectorMenuItem(int id, t3Vector* vector, const char* caption, float minValue, float maxValue)
    : cExpandMenuItem(id, &TitleItem), Vector(vector), X(0, &vector->x, minValue, maxValue, str_X),
      Y(1, &vector->y, minValue, maxValue, str_Y_b), Z(2, &vector->z, minValue, maxValue, str_Z),
      TitleItem(caption, vector)
{
    addItem(&X, -1);
    addItem(&Y, -1);
    addItem(&Z, -1);
    Normalize = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__15cVectorMenuItem);
#ifdef SKIP_ASM
// The float a cFloatMenuItem edits, read and written through the item (like its inline setValue(float), out of line in
// util/all_in_one_util as cFloatMenuItem::setValue1); retail forms each item's address once and keeps it for the write
// back.
static inline float itemValue(cFloatMenuItem* item)
{
    return *item->Value;
}

static inline void setItemValue(cFloatMenuItem* item, float value)
{
    *item->Value = value;
}

static inline void normalize(t3Vector& out, const t3Vector& v)
{
    float d = v.x * v.x + v.y * v.y + v.z * v.z;
    float len;
    len = SqrtF(d);
    if (len != 0.0f) {
        float inv = 1.0f / len;
        out.x = v.x * inv;
        out.y = v.y * inv;
        out.z = v.z * inv;
    } else {
        out.x = v.x;
        out.y = v.y;
        out.z = v.z;
    }
}

// Handles input for a vector editor menu item, keeping the vector normalised when its channels are linked.
int cVectorMenuItem::input()
{
    int ret = cExpandMenuItem::input();
    if (Normalize != 0) {
        t3Vector n;
        t3Vector vec(X.ValueScale * itemValue(&X) + X.ValueOffset,
                        Y.ValueScale * itemValue(&Y) + Y.ValueOffset,
                        Z.ValueScale * itemValue(&Z) + Z.ValueOffset);
        normalize(n, vec);
        setItemValue(&X, n.x);
        setItemValue(&Y, n.y);
        setItemValue(&Z, n.z);
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("util/menu", __14cGraphMenuItemiiiiP8t2VectorN25);
#ifdef SKIP_ASM
extern void* str_Hello_there[];

// Constructs a graph item: an editable curve of numPoints points with per-point axis locks, a slope rule and a range.
cGraphMenuItem::cGraphMenuItem(int numPoints, int xLockBits, int yLockBits, int slope, t2Vector* points,
                               t2Vector* minPoint, t2Vector* maxPoint)
    : cMenuItem(-1)
{
    NumPoints = numPoints;
    Points = points;
    XLock = (unsigned int)xLockBits;
    YLock = (unsigned int)yLockBits;
    Slope = slope;
    *(t2Vector*)&MinPoint[0] = *minPoint;
    *(t2Vector*)&MaxPoint[0] = *maxPoint;
    Caption = (const char*)str_Hello_there;
    OnPoint = 0;
    IsEditMode = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", gainFocus__14cGraphMenuItem12tMIGainFocus);
#ifdef SKIP_ASM
// Gives a graph item the focus: runs the base cMenuItem gainFocus and leaves edit mode.
void cGraphMenuItem::gainFocus(tMIGainFocus from)
{
    cMenuItem::gainFocus(from);
    IsEditMode = 0;
}
#endif

//100%
INCLUDE_ASM("util/menu", input__14cGraphMenuItem);
#ifdef SKIP_ASM
int cGraphMenuItem::input()
{
    int result = 0;
    if (!isLocked()) {
    int changed = 0;
    if (getKey() == kMenuKeySelect) {
        IsEditMode ^= 1;
    }
    if (IsEditMode != 0) {
        if (getKey() == kMenuKeyBack) {
            IsEditMode = 0;
        } else if (getKey() == kMenuKeyCancel) {
            IsEditMode = 0;
        } else if (IsEditMode != 0) {
            if (getKey() == kMenuKeyLeftShift) {
                if (OnPoint > 0) {
                    OnPoint--;
                    changed = 1;
                }
            } else if (getKey() == kMenuKeyRightShift) {
                if (OnPoint < NumPoints - 1) {
                    OnPoint++;
                    changed = 1;
                }
            }
            float step = (MaxPoint[0] - MinPoint[0]) / (float)(NumPoints * 2 > 49 ? NumPoints * 2 : 50);
            float dy = getUp() - getDown();
            if (dy != 0.0f && (YLock & (1 << OnPoint)) == 0) {
                Points[OnPoint].y += dy * (MaxPoint[1] - MinPoint[1]) * (1.0f / 120.0f);
                changed = 1;
                if (MaxPoint[1] < Points[OnPoint].y) {
                    Points[OnPoint].y = MaxPoint[1];
                }
                if (Points[OnPoint].y < MinPoint[1]) {
                    Points[OnPoint].y = MinPoint[1];
                }
                if (OnPoint < NumPoints - 1) {
                    if (Slope > 0 && Points[OnPoint + 1].y < Points[OnPoint].y) {
                        Points[OnPoint].y = Points[OnPoint + 1].y;
                    } else if (Slope < 0 && Points[OnPoint].y < Points[OnPoint + 1].y) {
                        Points[OnPoint].y = Points[OnPoint + 1].y;
                    }
                }
                if (OnPoint > 0) {
                    if (Slope > 0 && Points[OnPoint].y < Points[OnPoint - 1].y) {
                        Points[OnPoint].y = Points[OnPoint - 1].y;
                    } else if (Slope < 0 && Points[OnPoint - 1].y < Points[OnPoint].y) {
                        Points[OnPoint].y = Points[OnPoint - 1].y;
                    }
                }
            }
            float dx = getRight() - getLeft();
            if (dx != 0.0f && (XLock & (1 << OnPoint)) == 0) {
                Points[OnPoint].x += dx * (MaxPoint[0] - MinPoint[0]) * (1.0f / 120.0f);
                changed = 1;
                if (MaxPoint[0] < Points[OnPoint].x) {
                    Points[OnPoint].x = MaxPoint[0];
                }
                if (Points[OnPoint].x < MinPoint[0]) {
                    Points[OnPoint].x = MinPoint[0];
                }
                if (OnPoint < NumPoints - 1) {
                    if (Points[OnPoint + 1].x - step < Points[OnPoint].x) {
                        Points[OnPoint].x = Points[OnPoint + 1].x - step;
                    }
                }
                if (OnPoint > 0) {
                    if (Points[OnPoint].x < Points[OnPoint - 1].x + step) {
                        Points[OnPoint].x = Points[OnPoint - 1].x + step;
                    }
                }
            }
        } else {
            result = cMenuItem::input();
        }
    } else {
        result = cMenuItem::input();
    }
    if (changed) {
        Menu->onChange(this);
    }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("util/menu", preRender__14cGraphMenuItem);
#ifdef SKIP_ASM
// One line, or a taller box while the graph is edited.
tRect cGraphMenuItem::preRender()
{
    int graphWidth = 100;
    int isEdited = 0;
    if (this == Menu->getFocusItem()) {
        isEdited = IsEditMode != 0;
    }
    int graphHeight = isEdited ? 80 : 20;
    cFont* font = fontOf(this);
    float lineHeight = (float)font->MaxCharHeight * font->BaseScale.y;
    float width = font->textExtent(Caption, 0, 0, font->Scale.x, font->Scale.y);
    float pointWidth = textWidth(this, "9.999,9.999");
    if (width < pointWidth)
        width = pointWidth;
    tRect rect;
    rect.X = rect.Y = 0.0f;
    if (isEdited) {
        float height = lineHeight + lineHeight + 6.0f;
        float minHeight = (float)graphHeight;
        if (height < minHeight) {
            height = minHeight + 24.0f;
        } else {
            height = height + 24.0f;
        }
        rect.H = height;
    } else {
        rect.H = (float)fontOf(this)->MaxCharHeight * fontOf(this)->BaseScale.y + 12.0f;
    }
    rect.W = (float)graphWidth + width + 64.0f;
    return rect;
}
#endif

//100%
INCLUDE_ASM("util/menu", cGraphMenuItem_render);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern tARGB kGraphBackColor;
extern tARGB kGraphLineColor;
extern tARGB kGraphCursorColor;

// A point of the graph on the screen.
static inline float graphX(const t2Vector& point, float scale, float offset)
{
    return point.x * scale + offset;
}

static inline float graphY(const t2Vector& point, float scale, float offset)
{
    return point.y * scale + offset;
}

static inline void setLayerAbove(int base, int steps)
{
    int layer = base + steps;
    if (layer > 31)
        layer = 31;
    GrMan->SetDrawLayer((eGMDrawLayer)layer);
}

// Draws a graph item: its box and caption, the selected point's "x,y" readout while edited, and a 100-wide plot of
// the points at the right of the row.
void cGraphMenuItem::render(tRect* rect)
{
    int focused = this == Menu->getFocusItem();
    Menu->drawBox1(rect, focused);
    cFont* font = Menu->MenuSys->Font;
    float lineH = (float)font->MaxCharHeight * font->BaseScale.y;
    tRGB* col = this == Menu->getFocusItem() ? &kTextSelectedColor : &kTextUnselectedColor;
    tARGB textColor;
    textColor.A = 1.0f;
    textColor.R = col->R;
    textColor.G = col->G;
    textColor.B = col->B;
    Menu->MenuSys->Font->Color = textColor;
    Menu->MenuSys->Font->ShadowOffset = t2Vector(2.0f, 2.0f);
    Menu->MenuSys->Font->text(rect->X + 16.0f, rect->Y + 6.0f - 1.0f, Caption);
    if (IsEditMode && focused) {
        cBXString str = prettyFloat(Points[OnPoint].x) + ","
            + prettyFloat(Points[OnPoint].y);
        Menu->MenuSys->Font->text(rect->X + 32.0f, rect->Y + 12.0f - 1.0f + lineH, str.Str);
    }
    float graphHeight;
    if (focused && IsEditMode) {
        graphHeight = rect->H - 24.0f;
    } else {
        graphHeight = rect->H - 12.0f;
    }
    tRect graph;
    graph.W = 100.0f;
    graph.H = graphHeight;
    graph.Y = rect->Y + (rect->H - graphHeight) * 0.5f;
    graph.X = rect->X + rect->W - 16.0f - graph.W;
    int layer = getLayer();
    tBxVertex quadVerts[4];
    int i;
    for (i = 0; i < 4; i++) {
        quadVerts[i].a = (int)(kGraphBackColor.A * 128.0f);
        quadVerts[i].r = (int)(kGraphBackColor.R * 128.0f);
        quadVerts[i].g = (int)(kGraphBackColor.G * 128.0f);
        quadVerts[i].b = (int)(kGraphBackColor.B * 128.0f);
        quadVerts[i].one = 1.0f;
    }
    GrMan->SetTexture(-1, 0);
    {
        float fullUv[4];
        fullUv[0] = 0.0f;
        fullUv[1] = 0.0f;
        fullUv[2] = 1.0f;
        fullUv[3] = 1.0f;
        drawTexturedScreenQuad(quadVerts, &graph.X, fullUv);
    }
    float sx = graph.W / (MaxPoint[0] - MinPoint[0]);
    float sy = graph.H / (MinPoint[1] - MaxPoint[1]);
    float ox = graph.X - MinPoint[0] * sx;
    float oy = graph.Y - MaxPoint[1] * sy;
    if ((MinPoint[1] >= 0.0f) != (MaxPoint[1] > 0.0f)) {
        setLayerAbove(layer, 1);
        for (i = 0; i < 2; i++) {
            quadVerts[i].a = (int)(kBoxSelectedColor.A * 128.0f);
            quadVerts[i].r = (int)(kBoxSelectedColor.R * 128.0f);
            quadVerts[i].g = (int)(kBoxSelectedColor.G * 128.0f);
            quadVerts[i].b = (int)(kBoxSelectedColor.B * 128.0f);
        }
        t4Vector vertexPos;
        vertexPos.x = graph.X;
        vertexPos.y = oy;
        vertexPos.z = 0.0f;
        vertexPos.w = 1.0f;
        quadVerts[0].p = vertexPos;
        vertexPos.x = graph.X + graph.W;
        vertexPos.y = oy;
        vertexPos.z = 0.0f;
        vertexPos.w = 1.0f;
        quadVerts[1].p = vertexPos;
        cGraphicsMan_TheGraphicsMan->RenderLineStrip(2, quadVerts, 0);
    }
    setLayerAbove(layer, 2);
    for (i = 0; i < 2; i++) {
        quadVerts[i].a = (int)(kGraphLineColor.A * 128.0f);
        quadVerts[i].r = (int)(kGraphLineColor.R * 128.0f);
        quadVerts[i].g = (int)(kGraphLineColor.G * 128.0f);
        quadVerts[i].b = (int)(kGraphLineColor.B * 128.0f);
    }
    for (i = 1; i < NumPoints; i++) {
        float x0 = graphX(Points[i - 1], sx, ox);
        float y0 = graphY(Points[i - 1], sy, oy);
        float x1 = graphX(Points[i], sx, ox);
        float y1 = graphY(Points[i], sy, oy);
        t4Vector vertexPos;
        vertexPos.x = x0;
        vertexPos.y = y0;
        vertexPos.z = 0.0f;
        vertexPos.w = 1.0f;
        quadVerts[0].p = vertexPos;
        vertexPos.x = x1;
        vertexPos.y = y1;
        vertexPos.z = 0.0f;
        vertexPos.w = 1.0f;
        quadVerts[1].p = vertexPos;
        cGraphicsMan_TheGraphicsMan->RenderLineStrip(2, quadVerts, 0);
    }
    if (IsEditMode) {
        setLayerAbove(layer, 3);
        for (i = 0; i < 4; i++) {
            quadVerts[i].a = (int)(kGraphCursorColor.A * 128.0f);
            quadVerts[i].r = (int)(kGraphCursorColor.R * 128.0f);
            quadVerts[i].g = (int)(kGraphCursorColor.G * 128.0f);
            quadVerts[i].b = (int)(kGraphCursorColor.B * 128.0f);
        }
        float markerRect[4];
        float tt[4];
        float px = graphX(Points[OnPoint], sx, ox);
        float py = graphY(Points[OnPoint], sy, oy);
        markerRect[0] = px - 2.0f;
        markerRect[1] = py - 2.0f;
        markerRect[2] = 5.0f;
        markerRect[3] = 5.0f;
        tt[0] = 0.0f;
        tt[1] = 0.0f;
        tt[2] = 1.0f;
        tt[3] = 1.0f;
        drawTexturedScreenQuad(quadVerts, markerRect, tt);
    }
    GrMan->SetDrawLayer((eGMDrawLayer)layer);
}
#endif

//100%
INCLUDE_ASM("util/menu", __10cErrorMenu);
#ifdef SKIP_ASM
cErrorMenu::cErrorMenu() : Error(0), Space(10), Ok(0)
{
    addItem(&Error, -1);
    addItem(&Space, -1);
    addItem(&Ok, -1);
}
#endif

//100%
INCLUDE_ASM("util/menu", __10cErrorMenuPCcT1);
#ifdef SKIP_ASM
cErrorMenu::cErrorMenu(const char* text, const char* okText) : Error(text), Space(30), Ok(okText)
{
    addItem(&Error, -1);
    addItem(&Space, -1);
    addItem(&Ok, -1);
}
#endif
