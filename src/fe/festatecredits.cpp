#include "common.h"
#include "be/beintbagt.h"
#include "ui/uimenu.h"
#include "bx/math3d.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/uistatebuypopup.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "be/beintnewrace.h"
#include "fe/festatecredits.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/festateubertrick.h"
#include "main/ssxapp.h"
#include "ai/rideranim.h"
#include "be/beintplayer.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/festaterewards.h"
#include "render/2drender.h"
#include "render/font.h"
#include "fe/festate.h"
#include "fe/festateload.h"
#include "ui/uitextscroll.h"
#include "ui/uiicon.h"
#include "ui/uiinput.h"
#include "render/ps2graphicsman.h"
#include "libc.h"

//100%
INCLUDE_ASM("fe/festatecredits", __15cFEStateCreditsP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the credits state (allocated as "cFEOptionsCredits", 104 bytes).
 *
 * Runs cUIState's constructor (cUIState_cUIState) with @p engine, stores cFEStateCredits_vtbl and mHashName 36, sets
 * +0x60 to -100 and +0x64 to 1 (On Tour mPixelOffset, mPixelDelta) and clears +0x48, +0x58 and +0x5C (On Tour mpWidget,
 * mpDolbyIcon, mpTextScroll).
 *
 * @param engine  the UI engine
 */
cFEStateCredits::cFEStateCredits(cUIEngine* engine) : cFEState(engine)
{
    mPixelOffset = -100;
    mPixelDelta = 1;
    mHashName = 36;
    mpDolbyIcon = 0;
    mpTextScroll = 0;
    mpWidget = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatecredits", _$_15cFEStateCredits);
#ifdef SKIP_ASM
/**
 * Destroys the credits screen; it owns nothing of its own, so its cFEState and cUIState parts do the work and free it
 * when asked.
 */
cFEStateCredits::~cFEStateCredits()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatecredits", onCreateScreen__15cFEStateCredits);
#ifdef SKIP_ASM
/**
 * Opens the credits screen ("26credits") and hides its two bitmaps, keeping the second as the Dolby icon.
 *
 * Sets bit 3 of "Menu0000"'s menu attributes (tAttrMenu mDisableDirSound). "Bitmap0000" and then "Bitmap0001"
 * are stored at 0x58 (On Tour mpDolbyIcon) and hidden, so 0x58 ends up holding "Bitmap0001".
 */
void cFEStateCredits::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("26credits"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIMenu* menu = (cUIMenu*)((char*)mpScreen->getObjectByHashName(GetHashValue32("Menu0000")));
    if (((char*)menu) != 0)
        *(int*)&menu->mAttrMenu |= 8;
    cUIThing* bitmap = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("Bitmap0000"));
    mpDolbyIcon = (cUIIcon*)bitmap;
    if (((char*)bitmap) != 0) {
        bitmap->setVisible(0);
    }
    bitmap = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("Bitmap0001"));
    mpDolbyIcon = (cUIIcon*)bitmap;
    if (((char*)bitmap) != 0) {
        bitmap->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecredits", onGainFocus__15cFEStateCreditsP8cUIState);
#ifdef SKIP_ASM
/**
 * Loads the credits text into the "TextScroll" widget, then gives the state focus.
 *
 * Keeps the widget at 0x5C (On Tour mpTextScroll), sets its width to 600, hides it (onRender2D() draws the
 * lines) and adds kT_CREDITS000 to kT_CREDITS167 by string ID (cUITextScroll::addUnicodeStringByID) with 006a, 006b and 074a,
 * leaving out 047-048, 081-086, 089, 146 and 149. Ends with cFEState::onGainFocus().
 *
 * @param pPrevState  the state that had focus before, passed on to cFEState::onGainFocus()
 */
void cFEStateCredits::onGainFocus(cUIState* pPrevState)
{
    // "TextScroll" is the credits' text scroll (cUITextScroll::addUnicodeStringByID below)
    cUITextScroll* textScroll =
        static_cast<cUITextScroll*>(mpScreen->getObjectByHashName(GetHashValue32("TextScroll")));
    mpTextScroll = textScroll;
    if (textScroll != 0)
    {
        t3Vector size;
        char buf[0x20];
        int i;
        textScroll->getSize(&size);
        size.x = 600.0f;
        mpTextScroll->setSize(size);
        mpTextScroll->setVisible(0);
        for (i = 0; i < 7; i++)
        {
            sprintf(buf, "kT_CREDITS%03d", i);
            mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        }
        mpTextScroll->addUnicodeStringByID(GetHashValue32("kT_CREDITS006a"));
        mpTextScroll->addUnicodeStringByID(GetHashValue32("kT_CREDITS006b"));
        for (i = 7; i < 47; i++)
        {
            sprintf(buf, "kT_CREDITS%03d", i);
            mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        }
        for (i = 49; i < 75; i++)
        {
            sprintf(buf, "kT_CREDITS%03d", i);
            mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        }
        mpTextScroll->addUnicodeStringByID(GetHashValue32("kT_CREDITS074a"));
        for (i = 75; i < 81; i++)
        {
            sprintf(buf, "kT_CREDITS%03d", i);
            mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        }
        mpTextScroll->addUnicodeStringByID(GetHashValue32("kT_CREDITS087"));
        mpTextScroll->addUnicodeStringByID(GetHashValue32("kT_CREDITS088"));
        for (i = 90; i < 146; i++)
        {
            sprintf(buf, "kT_CREDITS%03d", i);
            mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        }
        mpTextScroll->addUnicodeStringByID(GetHashValue32("kT_CREDITS147"));
        mpTextScroll->addUnicodeStringByID(GetHashValue32("kT_CREDITS148"));
        sprintf(buf, "kT_CREDITS%03d", 150);
        mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        sprintf(buf, "kT_CREDITS%03d", 151);
        mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        sprintf(buf, "kT_CREDITS%03d", 152);
        mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        sprintf(buf, "kT_CREDITS%03d", 153);
        mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        for (i = 154; i < 168; i++)
        {
            sprintf(buf, "kT_CREDITS%03d", i);
            mpTextScroll->addUnicodeStringByID(GetHashValue32(buf));
        }
    }
    ((cFEState*)this)->cFEState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festatecredits", onRender2D__15cFEStateCredits);
#ifdef SKIP_ASM
extern "C" unsigned short* getStringByIndex__13cUITextScrolli(void* self, int idx);





struct sRS_185F40 {
    int f0;
    int f4;
    int pad : 5;
    int mode : 5;
};

static inline void DrawText_185F40(char* vfont, unsigned short* s, float x, float y, const t2Vector& sc)
{
    cFont* font = (cFont*)vfont;
    font->Scale.x = font->BaseScale.x * sc.x;
    font->Scale.y = font->BaseScale.y * sc.y;
    font->text1(x, y, s);
    font->Scale = font->BaseScale;
}

/**
 * Draws the visible credits lines centred on the 640-pixel-wide screen, then renders the screens.
 *
 * Line spacing is the text scroll's font height x scale + 3; the first line and pixel offset come from the
 * scroll position (0x60). A line starting with '~' places the Dolby icon (0x58) there instead; '^' draws in
 * white at the scroll's scale, other lines in its colour at a scale 0.1 smaller. The position wraps from one
 * end to the other in the scroll direction (0x64). Ends with the base state render cUIState::onRender2D().
 */
void cFEStateCredits::onRender2D()
{
    cUITextScroll* textScroll = mpTextScroll;
    if (((char*)textScroll) != 0)
    {
        t3Vector pos = *(&textScroll->mPosition);
        t3Vector size = *(&textScroll->mScale);
        tARGB box;
        ((cUIThing*)textScroll)->getSize((t3Vector*)&box);
        cFont* font = (cFont*)mpTextScroll->getFont();
        if (((char*)font) != 0)
        {
            float lineH = (float)font->MaxCharHeight * font->BaseScale.y;
            int any = 0;
            tARGB white;
            white.A = 1.0f;
            white.R = 1.0f;
            white.G = 1.0f;
            white.B = 1.0f;
            float scaledHeight = size.y * lineH;
            float bh = box.R;
            tARGB save = *(&mpTextScroll->mColour);
            ((sRS_185F40*)GrMan->m_pCurrentDrawState)->mode = 21;
            signed char rows = (int)scaledHeight + 3;
            int scroll = mPixelOffset;
            int first = scroll / rows;
            int rem = scroll % rows;
            signed char count = (int)(bh / (float)rows);
            if (rem < 0)
                rem = -scroll % rows;
            for (int i = 0; i < count; i++)
            {
                unsigned short* line = getStringByIndex__13cUITextScrolli(mpTextScroll, i + first);
                float frows = (float)rows;
                if (line != 0)
                {
                    float frem = (float)rem;
                    while (*line == ' ')
                        line++;
                    t3Vector newPos = pos;
                    if (mPixelOffset > 0)
                        newPos.y -= frem;
                    else
                        newPos.y += frem;
                    if (*line == '~' && mpDolbyIcon != 0)
                    {
                        tARGB iconSize;
                        any = 1;
                        ((cUIThing*)mpDolbyIcon)->getSize((t3Vector*)&iconSize);
                        newPos.x = (640.0f - iconSize.A) * 0.5f;
                        *(t3Vector*)((char*)mpDolbyIcon + 0x44) = newPos;
                        ((cUIThing*)mpDolbyIcon)->setVisible(1);
                    }
                    else
                    {
                        t2Vector sz;
                        sz.x = size.x;
                        sz.y = size.y;
                        if (*line == '^')
                        {
                            font->Color = white;
                            line++;
                        }
                        else
                        {
                            font->Color = save;
                            sz.x -= 0.1f;
                            sz.y -= 0.1f;
                        }
                        tRect textRect;
                        font->textExtent1(line, &textRect, 0, sz.x, sz.y);
                        newPos.x = (640.0f - textRect.W) * 0.5f;
                        DrawText_185F40(((char*)font), line, newPos.x, newPos.y, sz);
                    }
                }
                pos.y += frows;
            }
            if (!any)
            {
                if (mpDolbyIcon != 0)
                    ((cUIThing*)mpDolbyIcon)->setVisible(0);
            }
            int total = count * rows;
            int lim = mpTextScroll->mLineSize * rows + total;
            if (mPixelOffset < -total && mPixelDelta < 0)
                mPixelOffset = lim;
            if (lim < mPixelOffset && mPixelDelta > 0)
                mPixelOffset = -total;
        }
    }
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/festatecredits", onUpdate__15cFEStateCredits);
#ifdef SKIP_ASM
/**
 * Scrolls the credits by one step, then runs the base UI state update.
 *
 * Adds the scroll speed (+0x64, which input moves between -8 and 8) to the scroll position (+0x60), then calls
 * cUIState::onUpdate().
 */
void cFEStateCredits::onUpdate()
{
    mPixelOffset += mPixelDelta;
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatecredits", onInputBegin__15cFEStateCreditsP8cUIInput);
#ifdef SKIP_ASM
/**
 * Changes the credits scroll speed with up and down.
 *
 * Up (input slot 17) lowers the speed (0x64, On Tour mPixelDelta) down to -8 and down (slot 18) raises it up
 * to 8.
 *
 * @param pInput  the controller input (cUIInput)
 * @return true when up or down was pressed
 */
bool cFEStateCredits::onInputBegin(cUIInput* pInput)
{
    if (pInput->isUp()) {
        if (mPixelDelta >= -7) {
            mPixelDelta -= 1;
        }
        return true;
    }
    if (pInput->isDown()) {
        if (mPixelDelta < 8) {
            mPixelDelta += 1;
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatecredits", onWidgetMenu__15cFEStateCreditsP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the credits menu's events: 0x100 for next, option and misc (6, 8, 9), 0x101 for the rest.
 *
 * cUIMenu::onInput() sends 6 for the next button, 7 for previous, 8 for option and 9 for misc. Bit 0x100 plays
 * the selected item's feedback frame and bit 0 also plays its mSound[1], so a 0x100 answer leaves the button
 * silent.
 *
 * @param pMenu  the menu that sent the event (unused; On Tour pMenu)
 * @param Event  the menu event
 * @return 0x100 for kONNEXT, kONOPTION and kONMISC, otherwise 0x101
 */
int cFEStateCredits::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return 0x100;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatecredits", onWidgetEvent__15cFEStateCreditsP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Leaves the credits on back, pushing the custom interface's getPrevState state for data 0x24.
 *
 * @param item  the widget that sent the event; nothing happens when null
 * @param msg  the widget event (only 6, back, is handled)
 */
void cFEStateCredits::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) != 0 && msg == cUIState::kONPREV) {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, 36);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
    }
}
#endif
