#include "vtable.h"
#include "common.h"
#include "pc_hook.h"
#include "be/beinterface.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uitext.h"
#include "sound/ssxaudio.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatebigradio.h"
#include "ui/uithing.h"
#include "main/ssxapp.h"
#include "ui/uimenu.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("fe/festateaudiooptions", cFEStateAudioOptions_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_0box[];
extern char str_1box[];
extern char str_2box[];
extern char str_3box[];
extern char str_radio_big[];
extern char str_big_mountain[];
extern char str_request_line[];
extern char str_edit_req[];
extern char str_playlist[];

static inline void SetText_6540(void* vw, int text)
{
    cUIIcon* w = (cUIIcon*)vw;
    w->mTextureID = -1;
    w->mpTextureElem = (const cTextureElement*)text;
}

/**
 * Binds the audio options' widgets: the four music-mode boxes, coloured by the current mode, and the menu
 * entries.
 *
 * The entries are numbered 0 radio big, 1 request line, 2 big mountain, 3 playlist and 4 edit requests. The
 * "2box"
 * test appears twice; the second is unreachable.
 *
 * @param w  the widget being created
 */
void cFEStateAudioOptions::onWidgetCreate(cUIThing* w)
{
    int id = w->mHashName;
    if (id == GetHashValue32(str_0box))
    {
        mpChecks[0] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_RADIO)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32(str_1box))
    {
        mpChecks[2] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_MOUNTAIN)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32(str_2box))
    {
        mpChecks[1] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_REQUESTLINE)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32(str_2box))
    {
        mpChecks[1] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_REQUESTLINE)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32(str_3box))
    {
        mpChecks[3] = (cUIIcon*)((void*)w);
        if (mRadioMode == kRADIOMODE_PLAYLIST)
            SetText_6540(w, (int)mpCheckBox);
        else
            SetText_6540(w, (int)mpEmptyBox);
    }
    else if (id == GetHashValue32(str_radio_big))
    {
        w->mMiscData = 0;
    }
    else if (id == GetHashValue32(str_big_mountain))
    {
        w->mMiscData = 2;
    }
    else if (id == GetHashValue32(str_request_line))
    {
        mpRequestLineOption = (cUIText*)((void*)w);
        w->mMiscData = 1;
    }
    else if (id == GetHashValue32(str_edit_req))
    {
        mpEditRequestOption = (cUIText*)((void*)w);
        w->mMiscData = 4;
    }
    else if (id == GetHashValue32(str_playlist))
    {
        mpPlaylistOption = (cUIText*)((void*)w);
        w->mMiscData = 3;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", cFEStateAudioOptions_onWidgetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* self, int hash);
extern "C" void cBERewardInterface_setRadioMode(void* iface, int player, int a2, int a3);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_SetRadioMode(void* audio, int a1);
extern "C" void* cFEStateRequestLine_cFEStateRequestLine(cFEStateRequestLine* p, cUIEngine* a1, signed char idx,
        int a3);
extern "C" void cUIStateStack_pop(void* stack, int a1);
extern char str_cFEStateRequestLine[];
extern char str_helptext[];
extern char str_kT_HELPAUDIORadioBig[];
extern char str_kT_HELPAUDIOBMA[];
extern char str_kT_HELPAUDIOCreateInLodge[];
extern char str_kT_HELPAUDIOCreate[];
extern char str_kT_HELPAUDIOCreateInCTM[];
extern char str_kT_FEHELPCustPlayDJ[];
extern char str_kT_FEHELPCustPlayNoDJ[];
extern char str_kT_HELPAUDIOEditReq[];

static inline int online_AOWE()
{
    return (int)SSXApp->Game;
}

// Shows a texture-bank element on a mode's check icon (cUIIcon::setElement's stores: no texture id, the element).
static inline void showCheck_AOWE(cUIIcon* check, cTextureElement* elem)
{
    check->mTextureID = -1;
    check->mpTextureElem = elem;
}

static inline void setText_AOWE(cUIText* t, char* str)
{
    t->setUnicodeStringByID(GetHashValue32(str));
}

static inline void applyMode_AOWE(cFEStateAudioOptions* state)
{
    cBERewardInterface_setRadioMode(cBE_getInterface_Fv(cBE_getBE(), 0xD), state->mUserNum, state->mCharID,
            state->mRadioMode);
    cSSXAudio_SetRadioMode(cAudioInterface_bxAudio(), state->mRadioMode);
}

/**
 * Handles the audio options menu: select a music mode, open the request-line editor, leave, or show help
 * text.
 *
 * Selecting a mode moves the check box (mpCheckBox on the new mode's icon, mpEmptyBox on the old one) and stores it
 * (per player in the reward interface, and in the audio system); the request-line and playlist modes need a custom
 * list (mCreatedRequestList). Entry kRowEditRequests opens a cFEStateRequestLine. Leaving stores the mode too and goes
 * to the custom interface's previous state (popped in game). Highlight help depends on whether a list exists and
 * whether this is the in-game pause menu; in game only the highlighted request option, and only while it has no list,
 * stays enabled (cUIThing::setEnabled).
 *
 * @param w  the menu entry (its id in mMiscData), or 0
 * @param event  widget event number (On Tour Event)
 */
void cFEStateAudioOptions::onWidgetEvent(cUIThing* w, unsigned int event)
{
    if (w == 0)
        return;
    switch (event) {
    case cUIState::kONNEXT: {
        int idx = w->mMiscData;
        if (idx != kRADIOMODE_RADIO && idx != kRADIOMODE_MOUNTAIN) {
            if (idx != kRADIOMODE_REQUESTLINE && idx != kRADIOMODE_PLAYLIST)
                goto other;
            if (mCreatedRequestList == 0)
                return;
        }
        showCheck_AOWE(mpChecks[mRadioMode], mpEmptyBox);
        mRadioMode = w->mMiscData;
        showCheck_AOWE(mpChecks[mRadioMode], mpCheckBox);
        applyMode_AOWE(this);
        break;
    other:
        if (idx != cFEStateAudioOptions::kRowEditRequests)
            return;
        if (mInStore == 0 && mCreatedRequestList == 0)
            return;
        cFEStateRequestLine* popup = (cFEStateRequestLine*)cFEStateRequestLine_cFEStateRequestLine(
                (cFEStateRequestLine*)cMemMan_alloc(sizeof(cFEStateRequestLine), str_cFEStateRequestLine, 0, 0),
                mpEngine, mUserNum, mInStore);
        if (online_AOWE()) {
            popup->mAttrState = (popup->mAttrState & ~0x3F00) | 0x100;
            mpEngine->mStateStack.pushSpecial(popup, 0, 0);
        } else {
            mpEngine->mStateStack.push(popup);
        }
        break;
    }
    case cUIState::kONPREV:
        applyMode_AOWE(this);
        if (online_AOWE()) {
            cUIStateStack_pop(&mpEngine->mStateStack, 1);
        } else {
            cUIState* nextState = mpEngine->mpCustom->getPrevState(this, w->mMiscData);
            if (nextState != 0)
                mpEngine->mStateStack.push(nextState);
        }
        break;
    case cUIState::kONGAINFOCUS: {
        cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_helptext));
        if (text == 0)
            return;
        bool isOnline = false;
        bool toggle2Enabled = false;
        bool toggle1Enabled = false;
        switch (w->mMiscData) {
        case kRADIOMODE_RADIO:
            setText_AOWE(text, str_kT_HELPAUDIORadioBig);
            break;
        case kRADIOMODE_MOUNTAIN:
            setText_AOWE(text, str_kT_HELPAUDIOBMA);
            break;
        case kRADIOMODE_REQUESTLINE:
            if (mCreatedRequestList == 0) {
                toggle1Enabled = online_AOWE();
                if (online_AOWE())
                    setText_AOWE(text, str_kT_HELPAUDIOCreateInLodge);
                else if (mInStore == 0)
                    setText_AOWE(text, str_kT_HELPAUDIOCreateInCTM);
                else
                    setText_AOWE(text, str_kT_HELPAUDIOCreate);
            } else
                setText_AOWE(text, str_kT_FEHELPCustPlayDJ);
            break;
        case kRADIOMODE_PLAYLIST:
            if (mCreatedRequestList == 0) {
                toggle2Enabled = online_AOWE();
                if (online_AOWE())
                    setText_AOWE(text, str_kT_HELPAUDIOCreateInLodge);
                else if (mInStore == 0)
                    setText_AOWE(text, str_kT_HELPAUDIOCreateInCTM);
                else
                    setText_AOWE(text, str_kT_HELPAUDIOCreate);
            } else
                setText_AOWE(text, str_kT_FEHELPCustPlayNoDJ);
            break;
        case cFEStateAudioOptions::kRowEditRequests:
            if (mInStore == 0 && mCreatedRequestList == 0) {
                isOnline = online_AOWE();
                if (online_AOWE())
                    setText_AOWE(text, str_kT_HELPAUDIOCreateInLodge);
                else
                    setText_AOWE(text, str_kT_HELPAUDIOCreateInCTM);
            } else
                setText_AOWE(text, str_kT_HELPAUDIOEditReq);
            break;
        }
        if (online_AOWE()) {
            mpEditRequestOption->setEnabled(isOnline);
            mpRequestLineOption->setEnabled(toggle1Enabled);
            mpPlaylistOption->setEnabled(toggle2Enabled);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", cFEStateAudioOptions_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Refuses kONNEXT on the request-line, big-mountain or edit entries when they are unavailable, and blocks
 * kONOPTION and kONMISC.
 *
 * @param pMenu  the menu
 * @param Event  menu event number
 * @param index  the menu item index
 * @return 0x10 for a refused kONNEXT, 0 for kONOPTION and kONMISC, otherwise 0x101
 */
int cFEStateAudioOptions::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    if (Event == cUIMenu::kONNEXT && (index == 2 || index == 3 || index == 4)) {
        if (index == 2 && mCreatedRequestList == 0) {
            goto ok;
        }
        if (index == 3 && mCreatedRequestList == 0) {
            goto ok;
        }
        if (index == 4 && mInStore == 0 && mCreatedRequestList == 0) {
        ok:
            return 0x10;
        }
    } else if (Event == cUIMenu::kONOPTION || Event == cUIMenu::kONMISC) {
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", cFEStateRequestLine_cFEStateRequestLine);
#ifdef SKIP_ASM
extern "C" void* cUIState_cUIState(void* self);
extern "C" unsigned char cFECustom_getPlayerCtrlMask(void* self, signed char a1);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void MEM_fill(void* p, int c, int n);
extern "C" int cUITextureBank_getElementByHashname(void* list, int hash);
extern "C" int cBEEconInterface_getMoney(void* iface, int idx, int ch);
extern "C" int64_t cBERewardInterface_getOwnedSongList(void* iface, int idx, int ch);
extern "C" int64_t cBERewardInterface_getPlayList(void* iface, int idx, int ch);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cFEStateRequestLine_generatePlayList(void* self);
extern void* cFEStateRequestLine_vtbl[];
extern char str_checkbox[];
extern char str_empty_box[];
extern char str_yell_dollar_sign[];

static inline cTextureElement* Find_196B90(cUIEngine* mgr, int hash)
{
    return (cTextureElement*)cUITextureBank_getElementByHashname(&mgr->mTextureBank, hash);
}

#if RETAIL_VTABLES
/**
 * Constructs a request-line (playlist) state for a user.
 *
 * Runs the cUIState constructor cUIState_cUIState (the engine reaches it in the second argument register), sets the state
 * id (mHashName) to 17, stores cFEStateRequestLine_vtbl and the user (mUserNum), and copies the user's control mask
 * from the custom interface (cFECustom_getPlayerCtrlMask) into mCtrlBits when there is one. Zeroes mSongOrder and the
 * widget pointers, keeps @p inStore in mInStore, finds the "checkbox", "empty_box" and "yell_dollar_sign" texture
 * elements (mpCheckBox, mpEmptyBox, mpDollarSign), reads the user's character (mCharID,
 * cBENewPlayerInterface_getPlayerCharID), money (mMoney, cBEEconInterface_getMoney) and the two 64-bit song masks of BE
 * interface 13 (cBERewardInterface_getOwnedSongList into mOwnedSong, cBERewardInterface_getPlayList into mPlaylist),
 * copies the audio object's mNumFESongs into mNumSongs and runs cFEStateRequestLine_generatePlayList.
 *
 * @param requestLine    the state's memory (528 bytes)
 * @param uiEngine   the UI engine (not read here; see above)
 * @param idx  the user
 * @param inStore   nonzero when opened from the store (cFECustom_getNextState passes gInLodge)
 * @return @p requestLine
 */
extern "C" void* cFEStateRequestLine_cFEStateRequestLine(cFEStateRequestLine* requestLine, cUIEngine* uiEngine,
        signed char idx, int inStore)
{
    cFEStateRequestLine* self = requestLine;
    cUIState_cUIState(self);
    self->mHashName = 17;
    VPTR_OF(cListNode, self) = cFEStateRequestLine_vtbl;
    self->mUserNum = idx;
    if (self->mpEngine->mpCustom != 0)
        self->mCtrlBits = cFECustom_getPlayerCtrlMask(self->mpEngine->mpCustom, idx);
    MEM_fill(self->mSongOrder, 0, 0x100);
    self->mNumSongs = 0;
    self->mFirstVisibleSong = 0;
    self->mpRadioMenu = 0;
    for (int i = 0; i < 8; i++)
    {
        self->mpSongTitles[i] = 0;
        self->mpCheckMarks[i] = 0;
    }
    self->mpCurSongTitle = 0;
    self->mpCurSongArtist = 0;
    for (int i = 5; i >= 0; i--)
        self->mpFreeSongMarker[i] = 0;
    self->mInStore = inStore;
    self->mpArtist = 0;
    self->mpCostText = 0;
    self->mpCost = 0;
    self->mpCash = 0;
    self->mpNumSongs = 0;
    self->mpHelpText = 0;
    self->mpArrowUp = 0;
    self->mpArrowDown = 0;
    self->mpSelectButtonText = 0;
    self->mpSelectButtonIcon = 0;
    self->mpPreviewButtonText = 0;
    self->mpPreviewButtonIcon = 0;
    self->mPlaylist = 0;
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpCheckBox = Find_196B90(mgr, GetHashValue32(str_checkbox));
    }
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpEmptyBox = Find_196B90(mgr, GetHashValue32(str_empty_box));
    }
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpDollarSign = Find_196B90(mgr, GetHashValue32(str_yell_dollar_sign));
    }
    self->mCharID = cBENewPlayerInterface_getPlayerCharID(cBE_getInterface_Fv(cBE_getBE(), 1), self->mUserNum);
    self->mMoney = cBEEconInterface_getMoney(cBE_getInterface_Fv(cBE_getBE(), 11), self->mUserNum, self->mCharID);
    void* ifc = cBE_getInterface_Fv(cBE_getBE(), 13);
    self->mOwnedSong = cBERewardInterface_getOwnedSongList(ifc, self->mUserNum, self->mCharID);
    PC_HOOK(music_owned_songs, &self->mOwnedSong); // PC: the packs' songs owned, in the store too (pc/packmusic.cpp)
    self->mPlaylist = cBERewardInterface_getPlayList(ifc, self->mUserNum, self->mCharID);
    PC_HOOK(music_playlist_load, &self->mPlaylist); // PC: the song packs' ticked songs (pc/packmusic.cpp)
    self->mNumSongs = cAudioInterface_bxAudio()->mNumFESongs;
    cFEStateRequestLine_generatePlayList(self);
    PC_HOOK(music_list_order, self->mSongOrder, self->mNumSongs); // PC: packs' songs after SSX 3's (pc/packmusic.cpp)
    return self;
}
#else
/**
 * Constructs a request-line (playlist) state for a user.
 *
 * Sets the state id (mHashName) to 17 and the user (mUserNum), and copies the user's control mask from the custom
 * interface (cFECustom_getPlayerCtrlMask) into mCtrlBits when there is one. Zeroes mSongOrder and the widget
 * pointers, keeps @p inStore in mInStore, finds the "checkbox", "empty_box" and "yell_dollar_sign" texture elements
 * (mpCheckBox, mpEmptyBox, mpDollarSign), reads the user's character (mCharID), money (mMoney) and the two 64-bit song
 * masks of BE interface 13 (mOwnedSong, mPlaylist), copies the audio object's mNumFESongs into mNumSongs and
 * generates the playlist.
 *
 * @param engine   the UI engine
 * @param userNum  the user
 * @param inStore  nonzero when opened from the store (cFECustom_getNextState passes gInLodge)
 */
cFEStateRequestLine::cFEStateRequestLine(cUIEngine* engine, signed char userNum, int inStore) : cFEState(engine)
{
    mHashName = 17;
    mUserNum = userNum;
    if (mpEngine->mpCustom != 0)
        mCtrlBits = cFECustom_getPlayerCtrlMask(mpEngine->mpCustom, userNum);
    MEM_fill(mSongOrder, 0, sizeof(mSongOrder));
    mNumSongs = 0;
    mFirstVisibleSong = 0;
    mpRadioMenu = 0;
    for (int i = 0; i < 8; i++)
    {
        mpSongTitles[i] = 0;
        mpCheckMarks[i] = 0;
    }
    mpCurSongTitle = 0;
    mpCurSongArtist = 0;
    for (int i = 5; i >= 0; i--)
        mpFreeSongMarker[i] = 0;
    mInStore = inStore;
    mpArtist = 0;
    mpCostText = 0;
    mpCost = 0;
    mpCash = 0;
    mpNumSongs = 0;
    mpHelpText = 0;
    mpArrowUp = 0;
    mpArrowDown = 0;
    mpSelectButtonText = 0;
    mpSelectButtonIcon = 0;
    mpPreviewButtonText = 0;
    mpPreviewButtonIcon = 0;
    mPlaylist = 0;
    mpCheckBox = Find_196B90(mpEngine, GetHashValue32(str_checkbox));
    mpEmptyBox = Find_196B90(mpEngine, GetHashValue32(str_empty_box));
    mpDollarSign = Find_196B90(mpEngine, GetHashValue32(str_yell_dollar_sign));
    mCharID = cBENewPlayerInterface_getPlayerCharID(cBE_getInterface_Fv(cBE_getBE(), 1), mUserNum);
    mMoney = cBEEconInterface_getMoney(cBE_getInterface_Fv(cBE_getBE(), 11), mUserNum, mCharID);
    void* ifc = cBE_getInterface_Fv(cBE_getBE(), 13);
    mOwnedSong = cBERewardInterface_getOwnedSongList(ifc, mUserNum, mCharID);
    PC_HOOK(music_owned_songs, &mOwnedSong); // PC: the packs' songs owned, in the store too (pc/packmusic.cpp)
    mPlaylist = cBERewardInterface_getPlayList(ifc, mUserNum, mCharID);
    PC_HOOK(music_playlist_load, &mPlaylist); // PC: the song packs' ticked songs (pc/packmusic.cpp)
    mNumSongs = cAudioInterface_bxAudio()->mNumFESongs;
    generatePlayList();
    PC_HOOK(music_list_order, mSongOrder, mNumSongs); // PC: the packs' songs after SSX 3's (pc/packmusic.cpp)
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C callers (the audio options' and the front end's
 * request-line popups).
 *
 * @param requestLine  the state's memory
 * @param uiEngine     the UI engine
 * @param idx          the user
 * @param inStore      nonzero when opened from the store
 * @return the state (@p requestLine)
 */
extern "C" void* cFEStateRequestLine_cFEStateRequestLine(cFEStateRequestLine* requestLine, cUIEngine* uiEngine,
        signed char idx, int inStore)
{
    return new (requestLine) cFEStateRequestLine(uiEngine, idx, inStore);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festateaudiooptions", cFEStateRequestLine_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cUIMenu_setScrollableMenu(void* self, int a1);
extern "C" void* cUIStateStack_findState(void* self, int id);
extern char str_hud[];
extern char str_16radio[];
extern char str_143radio_pda[];


/**
 * Creates the request-line screen: "16radio" in the front end, or "143radio_pda" in game with the HUD told to
 * hide (3).
 *
 * Then makes the song menu scrollable over the song count (+0x14C).
 */
void cFEStateRequestLine::onCreateScreen()
{
    char* name = str_16radio;
    if ((void*)SSXApp->Game != 0) {
        name = str_143radio_pda;
        void* list = (char*)&mpEngine->mStateStack;
        cUIState* obj = (cUIState*)((char*)cUIStateStack_findState(list, GetHashValue32(str_hud)));
        if (((char*)obj) != 0) {
            obj->handleEvent(3, 0);
        }
    }
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(name), 0);
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    cUIMenu_setScrollableMenu(mpRadioMenu, *(unsigned char*)&mNumSongs);
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", cFEStateRequestLine_onDestroyScreen);
#ifdef SKIP_ASM

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void* cUIStateStack_findState(void* self, int id);
extern char str_hud[];

/**
 * Destroys the request-line screen, first telling the in-game HUD to come back (4) when a game is running.
 */
void cFEStateRequestLine::onDestroyScreen()
{
    if ((int)SSXApp->Game != 0) {
        cUIState* obj = (cUIState*)cUIStateStack_findState(&mpEngine->mStateStack, GetHashValue32(str_hud));
        if (((void*)obj) != 0) {
            obj->handleEvent(4, 0);
        }
    }
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", cFEStateRequestLine_onGainFocus);
#ifdef SKIP_ASM
extern "C" void cFEStateRequestLine_updatePlayList(void* self);
extern "C" void cFEStateRequestLine_updateCurrentlyPlaying(void* self);
extern "C" void cFEStateRequestLine_updateButtonsText(void* self, int a1);
extern "C" void cFEStateRequestLine_updateHelpText(void* self, int a1);

/**
 * Gives the request-line state focus and redraws its play list from the top.
 *
 * Runs the base cFEState::onGainFocus(), resets the list's first visible song (0x150) to 0, then refreshes the
 * play list, the now-playing title and artist texts (cFEStateRequestLine_updateCurrentlyPlaying()), the button texts and the help text.
 *
 * @param pPrevState  the state that had focus before, passed on to cFEState::onGainFocus()
 */
void cFEStateRequestLine::onGainFocus(cUIState* pPrevState)
{
    cFEState::onGainFocus(pPrevState);
    mFirstVisibleSong = 0;
    cFEStateRequestLine_updatePlayList(this);
    cFEStateRequestLine_updateCurrentlyPlaying(this);
    cFEStateRequestLine_updateButtonsText(this, 0);
    cFEStateRequestLine_updateHelpText(this, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festateaudiooptions", cFEStateRequestLine_onGainTransition);
#ifdef SKIP_ASM
extern "C" void cFEStateRequestLine_updatePlayListArrows(void* self);
extern "C" void cFEStateRequestLine_updateButtonsText(void* self, int a1);
extern "C" void cFEStateRequestLine_updateHelpText(void* self, int a1);

/**
 * Refreshes the request line's list arrows, button texts and help text when its gain transition starts.
 *
 * Does the refresh only when @p bFirstTime is nonzero, and returns 0 like the base cUIState_onGainTransition().
 *
 * @param bFirstTime  the state's first-time flag as passed by the state stack; nonzero on the transition's first call
 * @return always 0
 */
bool cFEStateRequestLine::onGainTransition(int bFirstTime)
{
    if (bFirstTime != 0) {
        cFEStateRequestLine_updatePlayListArrows(this);
        cFEStateRequestLine_updateButtonsText(this, 0);
        cFEStateRequestLine_updateHelpText(this, 0);
    }
    return false;
}
#endif

