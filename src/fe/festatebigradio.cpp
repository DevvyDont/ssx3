#include "vtable.h"
#include "common.h"
#include "pc_hook.h"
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
#include "be/be.h"
#include "be/beintecon.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "sound/audiointerface.h"
#include "util/locale.h"
#include "fe/uistatebuypopup.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "bx/memory.h"
#include "ealib/ustr.h"
#include "fe/festatecharequip.h"
#include "libc.h"

//100%
INCLUDE_ASM("fe/festatebigradio", cFEStateRequestLine_cFEStateRequestLine);
#ifdef SKIP_ASM
extern "C" void* cUIState_cUIState(void* self);
extern "C" void MEM_fill(void* p, int c, int n);
extern "C" int getElementByHashname__14cUITextureBankUi(void* list, int hash);

static inline cTextureElement* Find_196B90(cUIEngine* mgr, int hash)
{
    return (cTextureElement*)getElementByHashname__14cUITextureBankUi(&mgr->mTextureBank, hash);
}

#if RETAIL_VTABLES
/**
 * Constructs a request-line (playlist) state for a user.
 *
 * Runs the cUIState constructor cUIState_cUIState (the engine reaches it in the second argument register), sets the state
 * id (mHashName) to 17, stores cFEStateRequestLine_vtbl and the user (mUserNum), and copies the user's control mask
 * from the custom interface (cFECustom::getPlayerCtrlMask) into mCtrlBits when there is one. Zeroes mSongOrder and the
 * widget pointers, keeps @p inStore in mInStore, finds the "checkbox", "empty_box" and "yell_dollar_sign" texture
 * elements (mpCheckBox, mpEmptyBox, mpDollarSign), reads the user's character (mCharID,
 * cBENewPlayerInterface::getPlayerCharID), money (mMoney, cBEEconInterface_getMoney) and the two 64-bit song masks of
 * BE interface 13 (cBERewardInterface::getOwnedSongList into mOwnedSong, cBERewardInterface::getPlayList into
 * mPlaylist), copies the audio object's mNumFESongs into mNumSongs and runs cFEStateRequestLine::generatePlayList.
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
        self->mCtrlBits = ((cFECustom*)self->mpEngine->mpCustom)->getPlayerCtrlMask(idx);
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
        self->mpCheckBox = Find_196B90(mgr, GetHashValue32("checkbox"));
    }
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpEmptyBox = Find_196B90(mgr, GetHashValue32("empty box"));
    }
    {
        cUIEngine* mgr = self->mpEngine;
        self->mpDollarSign = Find_196B90(mgr, GetHashValue32("yell_dollar sign"));
    }
    self->mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(self->mUserNum);
    self->mMoney = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(self->mUserNum, self->mCharID);
    cBERewardInterface* ifc = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    self->mOwnedSong = ifc->getOwnedSongList(self->mUserNum, self->mCharID);
    PC_HOOK(music_owned_songs, &self->mOwnedSong); // PC: the packs' songs owned, in the store too (pc/packmusic.cpp)
    self->mPlaylist = ifc->getPlayList(self->mUserNum, self->mCharID);
    PC_HOOK(music_playlist_load, &self->mPlaylist); // PC: the song packs' ticked songs (pc/packmusic.cpp)
    self->mNumSongs = cAudioInterface::bxAudio()->mNumFESongs;
    self->generatePlayList();
    PC_HOOK(music_list_order, self->mSongOrder, self->mNumSongs); // PC: packs' songs after SSX 3's (pc/packmusic.cpp)
    return self;
}
#else
/**
 * Constructs a request-line (playlist) state for a user.
 *
 * Sets the state id (mHashName) to 17 and the user (mUserNum), and copies the user's control mask from the custom
 * interface (cFECustom::getPlayerCtrlMask) into mCtrlBits when there is one. Zeroes mSongOrder and the widget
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
        mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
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
    mpCheckBox = Find_196B90(mpEngine, GetHashValue32("checkbox"));
    mpEmptyBox = Find_196B90(mpEngine, GetHashValue32("empty box"));
    mpDollarSign = Find_196B90(mpEngine, GetHashValue32("yell_dollar sign"));
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
    mMoney = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMoney(mUserNum, mCharID);
    cBERewardInterface* ifc = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    mOwnedSong = ifc->getOwnedSongList(mUserNum, mCharID);
    PC_HOOK(music_owned_songs, &mOwnedSong); // PC: the packs' songs owned, in the store too (pc/packmusic.cpp)
    mPlaylist = ifc->getPlayList(mUserNum, mCharID);
    PC_HOOK(music_playlist_load, &mPlaylist); // PC: the song packs' ticked songs (pc/packmusic.cpp)
    mNumSongs = cAudioInterface::bxAudio()->mNumFESongs;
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
INCLUDE_ASM("fe/festatebigradio", onCreateScreen__19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Creates the request-line screen: "16radio" in the front end, or "143radio_pda" in game with the HUD told to
 * hide (3).
 *
 * Then makes the song menu scrollable over the song count (+0x14C).
 */
void cFEStateRequestLine::onCreateScreen()
{
    char* name = "16radio";
    if ((void*)SSXApp->Game != 0) {
        name = "143radio_pda";
        cUIStateStack* list = &mpEngine->mStateStack;
        cUIState* obj = (cUIState*)((char*)list->findState(GetHashValue32("hud")));
        if (((char*)obj) != 0) {
            obj->handleEvent(3, 0);
        }
    }
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32(name), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mpRadioMenu->setScrollableMenu(*(unsigned char*)&mNumSongs);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onDestroyScreen__19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Destroys the request-line screen, first telling the in-game HUD to come back (4) when a game is running.
 */
void cFEStateRequestLine::onDestroyScreen()
{
    if ((int)SSXApp->Game != 0) {
        cUIState* obj = (cUIState*)mpEngine->mStateStack.findState(GetHashValue32("hud"));
        if (((void*)obj) != 0) {
            obj->handleEvent(4, 0);
        }
    }
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onGainFocus__19cFEStateRequestLineP8cUIState);
#ifdef SKIP_ASM
/**
 * Gives the request-line state focus and redraws its play list from the top.
 *
 * Runs the base cFEState::onGainFocus(), resets the list's first visible song (0x150) to 0, then refreshes the
 * play list, the now-playing title and artist texts (cFEStateRequestLine::updateCurrentlyPlaying()), the button texts and the help text.
 *
 * @param pPrevState  the state that had focus before, passed on to cFEState::onGainFocus()
 */
void cFEStateRequestLine::onGainFocus(cUIState* pPrevState)
{
    cFEState::onGainFocus(pPrevState);
    mFirstVisibleSong = 0;
    updatePlayList();
    updateCurrentlyPlaying();
    updateButtonsText(0);
    updateHelpText(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onGainTransition__19cFEStateRequestLineb);
#ifdef SKIP_ASM
/**
 * Refreshes the request line's list arrows, button texts and help text when its gain transition starts.
 *
 * Does the refresh only when @p bFirstTime is nonzero, and returns 0 like the base cUIState::onGainTransition().
 *
 * @param bFirstTime  the state's first-time flag as passed by the state stack; nonzero on the transition's first call
 * @return always 0
 */
bool cFEStateRequestLine::onGainTransition(bool bFirstTime)
{
    if (bFirstTime != 0) {
        updatePlayListArrows();
        updateButtonsText(0);
        updateHelpText(0);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onWidgetCreate__19cFEStateRequestLineP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, int n);
// getDollarString formats a money amount (defined below).


static inline void show_6F98(cUIThing* w, int on)
{
    w->setVisible(on);
}

static inline int countBits_6F98(tSongMask v)
{
    int n = 0;
    for (int i = 0; i < kMaxSongs; i++) {
        n += (v >> i) & 1;
    }
    return n;
}

/**
 * Binds the request-line screen's named widgets to their fields and sets their first state.
 *
 * Keeps the song/artist texts, help text, arrows, menu, buttons, the 8 song rows ("songs%d") and check boxes
 * ("%dbox", misc data = row) and the 6 "%dfree" markers. The playlist counter gets kT_OVRCMNSongsInList with
 * the playlist size; the cost/cash widgets show only in the store (mInStore), the cash (mMoney) as dollars.
 *
 * @param w  the widget being created; matched by its hash name
 */
void cFEStateRequestLine::onWidgetCreate(cUIThing* w)
{
    int hash = w->mHashName;
    if (hash == GetHashValue32("CurrentSong")) {
        mpCurSongTitle = (cUIText*)w;
        ((cUIText*)w)->setAsciiString("");
    } else if (hash == GetHashValue32("CurrentArtist")) {
        mpCurSongArtist = (cUIText*)w;
        ((cUIText*)w)->setAsciiString("");
    } else if (hash == GetHashValue32("helptext")) {
        mpHelpText = (cUIText*)w;
    } else if (hash == GetHashValue32("arr_up")) {
        mpArrowUp = (cUIIcon*)w;
    } else if (hash == GetHashValue32("arr_down")) {
        mpArrowDown = (cUIIcon*)w;
    } else if (hash == GetHashValue32("num_songs")) {
        show_6F98(w, 0);
    } else if (hash == GetHashValue32("song list")) {
        cFELocale* db = SSXApp->FELocale;
        unsigned short* fmt = db->getStringByHash(GetHashValue32("kT_OVRCMNSongsInList"));
        int len = USTR_length(fmt) + 5;
        unsigned short* buf = (unsigned short*)operator_new(len * 2, "cFEStateRequestLine", 0x100, 0);
        sprintf1(buf, fmt, countBits_6F98(mPlaylist));
        mpNumSongs = (cUIText*)w;
        ((cUIText*)w)->setUnicodeString(buf);
        if (buf != 0) {
            cMemMan_free(buf);
        }
    } else if (hash == GetHashValue32("singer")) {
        show_6F98(w, 0);
    } else if (hash == GetHashValue32("song by")) {
        mpArtist = (cUIText*)w;
        show_6F98(w, 0);
    } else if (hash == GetHashValue32("cost")) {
        if (mInStore == 0) {
            show_6F98(w, 0);
        }
        mpCostText = (cUIText*)w;
    } else if (hash == GetHashValue32("cost_answer")) {
        mpCost = (cUIText*)w;
        ((cUIText*)w)->setAsciiString("");
        if (mInStore == 0) {
            show_6F98(w, 0);
        }
    } else if (hash == GetHashValue32("you have")) {
        if (mInStore == 0) {
            show_6F98(w, 0);
        }
    } else if (hash == GetHashValue32("you have_answer")) {
        mpCash = (cUIText*)w;
        mpCash->setAsciiString(getDollarString(mMoney));
        if (mInStore == 0) {
            show_6F98(w, 0);
        }
    } else if (hash == GetHashValue32("free songs")) {
        if (mInStore == 0 || countBits_6F98(SONG_STORE(mOwnedSong)) >= 6) {
            show_6F98(w, 0);
        }
    } else if (hash == GetHashValue32("Menu0000")) {
        mpRadioMenu = (cUIMenu*)w;
    } else if (hash == GetHashValue32("btext_select")) {
        mpSelectButtonText = (cUIText*)w;
        show_6F98(w, 0);
    } else if (hash == GetHashValue32("btext_preview")) {
        mpPreviewButtonText = (cUIText*)w;
        show_6F98(w, 1);
    } else if (hash == GetHashValue32(cFEStateRequestLine::selectIconName)) {
        mpSelectButtonIcon = (cUIIcon*)w;
        show_6F98(mpSelectButtonText, 0);
    } else if (hash == GetHashValue32(cFEStateRequestLine::previewIconName)) {
        mpPreviewButtonIcon = (cUIIcon*)w;
        show_6F98(w, 1);
    } else {
        int i;
        for (i = 0; i < 8; i++) {
            if (hash == GetHashValue32(cFEStateRequestLine::songTitleWidgetNameTable[i])) {
                mpSongTitles[i] = (cUIText*)w;
                show_6F98(w, 0);
                break;
            }
            if (hash == GetHashValue32(cFEStateRequestLine::checkMarkWidgetNameTable[i])) {
                mpCheckMarks[i] = (cUIIcon*)w;
                show_6F98(w, 0);
                break;
            }
        }
        if (i < 8) {
            w->mMiscData = i;
            return;
        }
        for (i = 0; i < 6; i++) {
            if (hash == GetHashValue32(cFEStateRequestLine::freeSongWidgetNameTable[i])) {
                mpFreeSongMarker[i] = (cUIIcon*)w;
                if (mInStore != 0 && 6 - i > countBits_6F98(SONG_STORE(mOwnedSong))) {
                    show_6F98(w, 1);
                } else {
                    show_6F98(w, 0);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onWidgetEvent__19cFEStateRequestLineP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void updatePlayListCheckMarks__19cFEStateRequestLine(cFEStateRequestLine* self);
extern "C" void updatePlayListCounter__19cFEStateRequestLine(cFEStateRequestLine* self);
extern "C" void updateHilightedSongInfo__19cFEStateRequestLinei(cFEStateRequestLine* self, int idx);
extern "C" void updateHelpText__19cFEStateRequestLinei(cFEStateRequestLine* self, int idx);
extern "C" void updateButtonsText__19cFEStateRequestLinei(cFEStateRequestLine* self, int idx);

static inline int isSet_7500(tSongMask m, int i)
{
    return (m >> i) & 1;
}

static inline int onlyBit_7500(tSongMask m, int i)
{
    tSongMask rest = m & ~SONG_BIT(i);
    return rest == 0;
}

static inline int countSel_7500(cFEStateRequestLine* self)
{
    int n = 0;
    for (int i = 0; i < kMaxSongs; i++) {
        n += (SONG_STORE(self->mOwnedSong) >> i) & 1;
    }
    return n;
}

/**
 * Handles highlight, select and back on the song request list.
 *
 * Song masks: mPlaylist = songs in the playlist, mOwnedSong = owned songs; mMoney is the cash, mInStore the in-store
 * flag.
 *
 * kONNEXT on a song: an unowned song opens the buy popup when in the store and affordable or free; an owned
 * song toggles in the playlist unless it is the last one. kONPREV saves both masks (back-end interface 13),
 * hands the playlist to the sound manager and pops (in game) or opens cFEStateAudioOptions. kONGAINFOCUS updates
 * the song info, help and button texts.
 *
 * @param item  the widget; its misc data (+0x18) is the row
 * @param msg  UI event code (1, 5 or 6)
 */
// Request-line widget events: 1 hilights a song, 5 toggles it (done/selected masks), 6 saves the masks and leaves.
void cFEStateRequestLine::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    cFEStateRequestLine* self = (cFEStateRequestLine*)this;
    if (((void*)item) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        int k = self->mFirstVisibleSong + item->mMiscData;
        if (k >= self->mNumSongs) {
            return;
        }
        int idx = self->mSongOrder[k];
        if (!isSet_7500(self->mOwnedSong, idx)) {
            if (self->mInStore != 0) {
                if (self->mMoney >= self->getSongCost(idx) || countSel_7500(self) < 6) {
                    self->showBuyPopup(idx);
                }
            }
        } else {
            tSongMask done = self->mPlaylist;
            int empty = done == 0;
            if (empty || !onlyBit_7500(done, idx)) {
                if (isSet_7500(done, idx)) {
                    self->mPlaylist = done & ~SONG_BIT(idx);
                } else {
                    self->mPlaylist = done | SONG_BIT(idx);
                }
                self->updatePlayListCheckMarks();
                self->updatePlayListCounter();
            }
        }
        self->updateButtonsText(idx);
        break;
    }
    case cUIState::kONPREV: {
        cBERewardInterface* iface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
        PC_HOOK(music_playlist_save, &self->mPlaylist); // PC: the packs' ticks saved (pc/packmusic.cpp)
        iface->setPlayList(self->mUserNum, self->mCharID, SONG_PROFILE(self->mPlaylist));
        iface->setOwnedSongList(self->mUserNum, self->mCharID, SONG_PROFILE(self->mOwnedSong));
        cAudioInterface::bxAudio()->SetRadioPlayList(self->mPlaylist);
        if (self->mInStore != 0) {
            cSSXAudio* pl = cAudioInterface::bxAudio();
            cMusicSys& obj = *pl;
            pl->SendMusicEvent(10);
        }
        if ((int)SSXApp->Game != 0) {
            self->mpEngine->mStateStack.pop(1);
        } else {
            void* nextState = new ("cFEStateAudioOptions", 0, 0)
                cFEStateAudioOptions(self->mpEngine, self->mUserNum, self->mInStore);
            if (nextState != 0) {
                self->mpEngine->mStateStack.push((cUIState*)nextState);
            }
        }
        break;
    }
    case cUIState::kONGAINFOCUS: {
        int idx = self->mSongOrder[self->mFirstVisibleSong + item->mMiscData];
        self->updateHilightedSongInfo(idx);
        self->updateHelpText(idx);
        self->updateButtonsText(idx);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onWidgetMenu__19cFEStateRequestLineP7cUIMenuUiUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).




/**
 * Handles menu keys on the song request list.
 *
 * kONNEXT returns 0x10 (refuse) for the last playlist song, for an unowned song outside the store, and in the
 * store when there is no free credit and too little cash. kONOPTION plays an owned song in game (sound manager
 * +0x508, cSSXAudio::StartLocationMusic) or previews it in the front end (cMusicSys::PreviewSong); kSCROLLUPDATE scrolls the list to the row;
 * kONMISC gives 0.
 *
 * @param item  the menu (unused)
 * @param msg  menu key/event code (4, 6, 8 or 9)
 * @param k  row index in the menu
 * @return 0x10 to refuse, 0 for kONMISC, else 0x101
 */
int cFEStateRequestLine::onWidgetMenu(cUIMenu* item, unsigned int msg, unsigned int k)
{
    cFEStateRequestLine* self = (cFEStateRequestLine*)this;
    switch (msg) {
    case cUIMenu::kONNEXT: {
        int idx = self->mSongOrder[self->mFirstVisibleSong + k];
        if (onlyBit_7500(self->mPlaylist, idx)) {
            if (self->mInStore != 0) {
                if (!isSet_7500(self->mOwnedSong, idx))
                    return 257;
            }
            return 0x10;
        }
        if (self->mInStore == 0) {
            if (isSet_7500(self->mOwnedSong, idx))
                return 257;
        } else {
            if (self->mMoney < self->getSongCost(idx)) {
                if (countSel_7500(self) >= 6)
                    goto ret10;
            }
            break;
        }
        goto ret10;
    }
    case cUIMenu::kONMISC:
        return 0;
    case cUIMenu::kONOPTION: {
        int n;
        int idx;
        n = self->mFirstVisibleSong + k;
        if (n < self->mNumSongs) {
            idx = self->mSongOrder[n];
            if ((int)SSXApp->Game != 0) {
                if (!isSet_7500(self->mOwnedSong, idx)) {
                ret10:
                    return 0x10;
                }
                cAudioInterface::bxAudio()->mCurrentSongNum = idx;
                cAudioInterface::bxAudio()->StartLocationMusic(0, 0, -1, 1);
                self->updateCurrentlyPlaying();
            } else {
                cAudioInterface::bxAudio()->PreviewSong(idx);
            }
        }
        break;
    }
    case cUIMenu::kSCROLLUPDATE:
        self->mFirstVisibleSong = k;
        self->updatePlayList();
        break;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onPopupEvent__19cFEStateRequestLineP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void buySong__19cFEStateRequestLinei(cFEStateRequestLine* self, int idx);
extern "C" void updatePlayList__19cFEStateRequestLine(cFEStateRequestLine* self);
extern "C" void updateCash__19cFEStateRequestLine(cFEStateRequestLine* self);
extern "C" void updateFreeSongMarkers__19cFEStateRequestLine(cFEStateRequestLine* self);


/**
 * Hides the request line while another popup is up and completes song purchases.
 *
 * kONPOPUPCREATE clears the visible bit (bit 3 of mAttrState) unless the popup's id (+0xC) is
 * cUIStateBuyPopup::kStateID (the buy popup); kONPOPUPDESTROY sets it again and, for a confirmed buy popup (+0x6C),
 * buys the selected song (cFEStateRequestLine::buySong, probably buySong) and refreshes the list, song info, cash, free
 * markers, buttons and help.
 *
 * @param item  the popup state
 * @param msg  popup event code (kONPOPUPCREATE or kONPOPUPDESTROY)
 */
void cFEStateRequestLine::onPopupEvent(cUIState* item, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONPOPUPCREATE:
        if (item->mHashName != cUIStateBuyPopup::kStateID) {
            mAttrState &= ~8;
        }
        break;
    case cUIState::kONPOPUPDESTROY:
        if (((mAttrState >> 3) & 1) == 0) {
            mAttrState |= 8;
        }
        if (item->mHashName == cUIStateBuyPopup::kStateID && ((cUIStateBuyPopup*)item)->mbAccept != 0) {
            int song = mSongOrder[mFirstVisibleSong + mpRadioMenu->mpSelected->mMiscData];
            buySong(song);
            updatePlayList();
            updateHilightedSongInfo(song);
            updateCash();
            updateFreeSongMarkers();
            updateButtonsText(song);
            updateHelpText(song);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", generatePlayList__19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Builds the request line's song order: the owned songs first, then the rest, each group in index order.
 *
 * Walks songs 0 to mNumSongs (+0x14C) twice, writing into mSongOrder (+0x4C): first every song whose bit is set in the
 * owned-songs mask (+0x160), then every song whose bit is clear.
 */
void cFEStateRequestLine::generatePlayList()
{
    cFEStateRequestLine* msgCenter = this;
    int i;
    int j;
    int n = 0;
    for (i = 0; i < msgCenter->mNumSongs; i++) {
        if ((int)((msgCenter->mOwnedSong >> i) & 1)) {
            msgCenter->mSongOrder[n++] = i;
        }
    }
    for (j = 0; j < msgCenter->mNumSongs; j++) {
        if (!(int)((msgCenter->mOwnedSong >> j) & 1)) {
            msgCenter->mSongOrder[n++] = j;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayList__19cFEStateRequestLine);
#ifdef SKIP_ASM
extern "C" void updatePlayListSongTitles__19cFEStateRequestLine(cFEStateRequestLine* self);
extern "C" void updatePlayListArrows__19cFEStateRequestLine(cFEStateRequestLine* self);

/**
 * Refreshes the request-line play list: song titles, check marks, arrows and counter, in that order.
 */
void cFEStateRequestLine::updatePlayList()
{
    updatePlayListSongTitles();
    updatePlayListCheckMarks();
    updatePlayListArrows();
    updatePlayListCounter();
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayListSongTitles__19cFEStateRequestLine);
#ifdef SKIP_ASM
extern "C" void* getSongTitle__19cFEStateRequestLinei(cFEStateRequestLine* self, int i);

/**
 * Writes the song titles into the 8 visible playlist rows.
 *
 * Row i shows the title of mSongOrder[mFirstVisibleSong + i] (getSongTitle) and is hidden past the end of the list.
 */
void cFEStateRequestLine::updatePlayListSongTitles()
{
    cFEStateRequestLine* requestLine = this;
    int i;
    for (i = 0; i < 8; i++) {
        int idx = requestLine->mFirstVisibleSong + i;
        if (idx < requestLine->mNumSongs) {
            int id = requestLine->mSongOrder[idx];
            requestLine->mpSongTitles[i]->setVisible(1);
            (requestLine->mpSongTitles[i])->setAsciiString((const char*)getSongTitle(id));
        } else {
            requestLine->mpSongTitles[i]->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayListCheckMarks__19cFEStateRequestLine);
#ifdef SKIP_ASM
// cUIIcon::setElement, inline: the texture id goes to -1 and the element is stored.
static inline void setElement_97CA0(cUIIcon* icon, const cTextureElement* elem)
{
    icon->mTextureID = -1;
    icon->mpTextureElem = elem;
}

static inline int isSongSelected_97CA0(cFEStateRequestLine* s, int id)
{
    return (int)((s->mPlaylist >> id) & 1);
}

static inline int isSongOwned_97CA0(cFEStateRequestLine* s, int id)
{
    return (int)((s->mOwnedSong >> id) & 1);
}

static inline void setVisible_97CA0(cUIIcon* icon, int v)
{
    icon->setVisible(v);
}

/**
 * Shows and colours the check box of each visible playlist row.
 *
 * A song in the playlist (mPlaylist) gets mpCheckBox, an owned one (mOwnedSong) mpEmptyBox, any other
 * mpDollarSign; rows past the end are hidden.
 */
void cFEStateRequestLine::updatePlayListCheckMarks()
{
    cFEStateRequestLine* requestLine = this;
    int i;
    for (i = 0; i < 8; i++) {
        setVisible_97CA0(requestLine->mpCheckMarks[i], 0);
        int idx = requestLine->mFirstVisibleSong + i;
        if (idx < requestLine->mNumSongs) {
            int id = requestLine->mSongOrder[idx];
            setVisible_97CA0(requestLine->mpCheckMarks[i], 1);
            if (isSongSelected_97CA0(requestLine, id)) {
                setElement_97CA0(requestLine->mpCheckMarks[i], requestLine->mpCheckBox);
            } else if (isSongOwned_97CA0(requestLine, id)) {
                setElement_97CA0(requestLine->mpCheckMarks[i], requestLine->mpEmptyBox);
            } else {
                setElement_97CA0(requestLine->mpCheckMarks[i], requestLine->mpDollarSign);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayListArrows__19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Shows or hides the play list's scroll arrows.
 *
 * The up arrow (+0x1EC) shows when the list is scrolled (+0x150 above 0); the down arrow (+0x1F0) shows while
 * more than 8 rows lie below the scroll position (+0x150 + 8 below the count at +0x14C).
 */
void cFEStateRequestLine::updatePlayListArrows()
{
    if (mFirstVisibleSong == 0) {
        mpArrowUp->setVisible(0);
    } else {
        mpArrowUp->setVisible(1);
    }
    if (mFirstVisibleSong + 8 >= mNumSongs) {
        mpArrowDown->setVisible(0);
    } else {
        mpArrowDown->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateCurrentlyPlaying__19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Shows the title and artist of the song now playing on the request line.
 *
 * Returns at once unless both now-playing texts exist (mpCurSongTitle, mpCurSongArtist). When the audio object's
 * current song (+0x508 of cAudioInterface::bxAudio) is below its song count (+0x504), takes that song's title
 * (cMusicSys::GetSongTitle) and artist (cMusicSys::GetSongArtist) from the music list at +0x118. A non-empty title shows the title text
 * (setVisible) and sets it to the localised "NowPlaying" format (FELocale, hash of str_kT_16NowPlaying) printed with
 * the title through sprintf1 into a temporary 16-bit buffer (operator new tagged "cFEStateRequestLine", freed after
 * cUIText::setUnicodeString); an empty title hides it. The artist text gets the same treatment with the "Artist"
 * format.
 * With no current song both texts are hidden.
 *
 */
void cFEStateRequestLine::updateCurrentlyPlaying()
{
    cFEStateRequestLine* self = this;
    if (self->mpCurSongTitle == 0 || self->mpCurSongArtist == 0) {
        return;
    }
    int cur = cAudioInterface::bxAudio()->mCurrentSongNum;
    if (cur < cAudioInterface::bxAudio()->mNumFESongs) {
        char* name = (char*)cAudioInterface::bxAudio()->GetSongTitle(cur);
        char* artist = (char*)cAudioInterface::bxAudio()->GetSongArtist(cur);
        if ((int)strlen(name) != 0) {
            self->mpCurSongTitle->setVisible(1);
            cFELocale* db = SSXApp->FELocale;
            unsigned short* fmt = db->getStringByHash(GetHashValue32("kT_16NowPlaying"));
            int len = USTR_length(fmt) + (int)strlen(name) + 1;
            unsigned short* buf = (unsigned short*)operator_new(len * 2, "cFEStateRequestLine", 0x100, 0);
            // PORT: the format argument is a string pointer passed through an int parameter
            sprintf1(buf, fmt, (int)name);
            self->mpCurSongTitle->setUnicodeString(buf);
            if (buf != 0) {
                cMemMan_free(buf);
            }
        } else {
            self->mpCurSongTitle->setVisible(0);
        }
        if ((int)strlen(artist) != 0) {
            self->mpCurSongArtist->setVisible(1);
            cFELocale* db = SSXApp->FELocale;
            unsigned short* fmt = db->getStringByHash(GetHashValue32("kT_16Artist"));
            int len = USTR_length(fmt) + (int)strlen(artist) + 1;
            unsigned short* buf = (unsigned short*)operator_new(len * 2, "cFEStateRequestLine", 0x100, 0);
            // PORT: the format argument is a string pointer passed through an int parameter
            sprintf1(buf, fmt, (int)artist);
            self->mpCurSongArtist->setUnicodeString(buf);
            if (buf != 0) {
                cMemMan_free(buf);
            }
        } else {
            self->mpCurSongArtist->setVisible(0);
        }
    } else {
        self->mpCurSongTitle->setVisible(0);
        self->mpCurSongArtist->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayListCounter__19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Shows how many songs are in the playlist (kT_OVRCMNSongsInList).
 *
 * Counts the bits of the playlist mask (+0x158) and writes the formatted text to the counter widget (+0x1E4).
 *
 */
void cFEStateRequestLine::updatePlayListCounter()
{
    cFEStateRequestLine* self = this;
    cFELocale* db = SSXApp->FELocale;
    unsigned short* fmt = db->getStringByHash(GetHashValue32("kT_OVRCMNSongsInList"));
    unsigned short* buf = (unsigned short*)operator_new((USTR_length(fmt) + 5) * 2,
                                                            "disconnected_from_serverErrorString", 0x100, 0);
    int n = 0;
    int j;
    for (j = 0; j < kMaxSongs; j++) {
        n += (int)((self->mPlaylist >> j) & 1);
    }
    sprintf1(buf, fmt, n);
    self->mpNumSongs->setUnicodeString(buf);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateHelpText__19cFEStateRequestLinei);
#ifdef SKIP_ASM
static inline int countSel_001981F8(cFEStateRequestLine* self)
{
    int n = 0;
    for (int i = 0; i < kMaxSongs; i++) {
        n += (SONG_STORE(self->mOwnedSong) >> i) & 1;
    }
    return n;
}

/**
 * Picks the help text for the highlighted song.
 *
 * Owned: kT_HELPAudio1SongMin if it is the only playlist song, else kT_HELPAUDIOAddRem. In the store:
 * kT_HELPAUDIOAvailBuy when affordable or free, else kT_16SaveMoreCarsh. Otherwise kT_FAQRADIOBA or
 * kT_CMNHELPBuySongCTM by cBENewRaceInterface_newRace.cGamePath.
 *
 * @param idx  song index
 */
void cFEStateRequestLine::updateHelpText(int idx)
{
    cFEStateRequestLine* self = this;
    if (self->mpHelpText == 0) {
        return;
    }
    int on = (self->mOwnedSong >> idx) & 1;
    if (on) {
        tSongMask bit = SONG_BIT(idx);
        int only = (self->mPlaylist & ~bit) == 0;
        if (only) {
            self->mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPAudio1SongMin"));
        } else {
            self->mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPAUDIOAddRem"));
        }
    } else if (self->mInStore != 0) {
        if (self->mMoney >= self->getSongCost(idx) || countSel_001981F8(self) < 6) {
            self->mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPAUDIOAvailBuy"));
        } else {
            self->mpHelpText->setUnicodeStringByID(GetHashValue32("kT_16SaveMoreCarsh"));
        }
    } else {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == 0) {
            self->mpHelpText->setUnicodeStringByID(GetHashValue32("kT_FAQRADIOBA"));
        } else {
            self->mpHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNHELPBuySongCTM"));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateButtonsText__19cFEStateRequestLinei);
#ifdef SKIP_ASM
// cFEStateRequestLine (fe/festatebigradio.h) under its [O] member names.
// Release-build assert: expands to an empty do { } while (0). The empty loop still leaves loop notes in the
// RTL, which is what keeps the done-mask copy scheduled where the target has it.
#define ASSERT_UBT(cond) do { } while (0)

static inline int isSet_UBT(tSongMask m, int i)
{
    return (m >> i) & 1;
}

static inline int countSel_UBT(cFEStateRequestLine* self)
{
    int n = 0;
    for (int i = 0; i < kMaxSongs; i++) {
        n += (SONG_STORE(self->mOwnedSong) >> i) & 1;
    }
    return n;
}

/**
 * Sets the action label for one song on the request line screen and shows or hides the buttons.
 *
 * For an owned song (its bit set in mOwnedSong), the label is "kT_BTNRemSong" when it is in mPlaylist with other
 * songs, or "kT_BTNAddSong" when it is not in the play list. For any other song, in the store (mInStore), the label
 * is "kT_16BuyMusicTracks" if mMoney is at least the 5000 price or fewer than 6 songs are owned. In a game
 * (SSXApp->Game set), the preview buttons hide for songs that are not owned.
 *
 * @param idx  the song index (bit number in the masks)
 */
// Updates the action button label of the selected request line and shows or hides the buttons.
void cFEStateRequestLine::updateButtonsText(int idx)
{
    if (mpSelectButtonText != 0) {
        int shown = 0;
        mpSelectButtonText->setAsciiString(" ");
        mpSelectButtonText->setVisible(0);
        mpSelectButtonIcon->setVisible(0);
        int on = (mOwnedSong >> idx) & 1;
        if (on) {
            tSongMask rest = mPlaylist;
            ASSERT_UBT(idx < kMaxSongs);
            rest &= ~SONG_BIT(idx);
            int only = rest == 0;
            if (!only) {
                if (isSet_UBT(mPlaylist, idx)) {
                    shown = 1;
                    mpSelectButtonText->setUnicodeStringByID(GetHashValue32("kT_BTNRemSong"));
                } else {
                    shown = 1;
                    mpSelectButtonText->setUnicodeStringByID(GetHashValue32("kT_BTNAddSong"));
                }
            } else if (!isSet_UBT(mPlaylist, idx)) {
                shown = 1;
                mpSelectButtonText->setUnicodeStringByID(GetHashValue32("kT_BTNAddSong"));
            }
        } else if (mInStore != 0) {
            if (mMoney >= getSongCost(idx) || countSel_UBT(this) < 6) {
                shown = 1;
                mpSelectButtonText->setUnicodeStringByID(GetHashValue32("kT_16BuyMusicTracks"));
            }
        }
        if (shown) {
            mpSelectButtonText->setVisible(1);
            mpSelectButtonIcon->setVisible(1);
        }
    }
    if ((int)SSXApp->Game != 0 && !isSet_UBT(mOwnedSong, idx)) {
        mpPreviewButtonText->setVisible(0);
        mpPreviewButtonIcon->setVisible(0);
    } else {
        mpPreviewButtonText->setVisible(1);
        mpPreviewButtonIcon->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateCash__19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Shows the player's cash (+0x168) in the cash text (+0x1E0) through getDollarString(), when the text exists.
 */
void cFEStateRequestLine::updateCash()
{
    if (mpCash != 0) {
        mpCash->setAsciiString(getDollarString(mMoney));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateFreeSongMarkers__19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Shows one marker per free song still to pick.
 *
 * Marker i is shown in the store while fewer than 6 - i songs are owned (6 songs are free).
 */
void cFEStateRequestLine::updateFreeSongMarkers()
{
    cFEStateRequestLine* requestLine = this;
    int n = 0;
    int i;
    int j;
    for (j = 0; j < kMaxSongs; j++) {
        n += (int)((SONG_STORE(requestLine->mOwnedSong) >> j) & 1);
    }
    for (i = 0; i < 6; i++) {
        if (requestLine->mpFreeSongMarker[i] != 0) {
            if (requestLine->mInStore != 0 && n < 6 - i) {
                requestLine->mpFreeSongMarker[i]->setVisible(1);
            } else {
                requestLine->mpFreeSongMarker[i]->setVisible(0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateHilightedSongInfo__19cFEStateRequestLinei);
#ifdef SKIP_ASM
extern "C" void* getSongArtist__19cFEStateRequestLinei(cFEStateRequestLine* self, int i);

/**
 * Shows the highlighted song's artist line and its price.
 *
 * "song by" gets kT_OVRCMNSongBy with the artist (cFEStateRequestLine::getSongArtist). The cost text is empty for an owned song,
 * kT_OVRCMNFree while fewer than 6 are owned, else the price (cFEStateRequestLine::getSongCost, always $5000); the cost icon
 * shows only in the store.
 *
 * @param idx  song index
 */
void cFEStateRequestLine::updateHilightedSongInfo(int idx)
{
    cFEStateRequestLine* self = this;
    if (self->mpArtist != 0) {
        cFELocale* db = SSXApp->FELocale;
        unsigned short* fmt = db->getStringByHash(GetHashValue32("kT_OVRCMNSongBy"));
        char* name = (char*)self->getSongArtist(idx);
        int len = USTR_length(fmt) + (int)strlen(name) + 1;
        unsigned short* buf = (unsigned short*)operator_new(len * 2, "disconnected_from_serverErrorString", 0x100,
                                                                0);
        // PORT: the format argument is a string pointer passed through an int parameter
        sprintf1(buf, fmt, (int)name);
        self->mpArtist->setVisible(1);
        self->mpArtist->setUnicodeString(buf);
        if (buf != 0) {
            cMemMan_free(buf);
        }
    }
    if (self->mpCost == 0) {
        return;
    }
    tSongMask mask = self->mOwnedSong;
    if ((int)((mask >> idx) & 1)) {
        self->mpCost->setAsciiString("");
        self->mpCostText->setVisible(0);
        return;
    }
    int n = 0;
    for (int j = 0; j < kMaxSongs; j++) {
        n += (int)((SONG_STORE(mask) >> j) & 1);
    }
    if (n < 6) {
        self->mpCost->setUnicodeStringByID(GetHashValue32("kT_OVRCMNFree"));
        if (self->mInStore) {
            self->mpCostText->setVisible(1);
        }
    } else {
        self->mpCost->setAsciiString(getDollarString(self->getSongCost(idx)));
        if (self->mInStore) {
            self->mpCostText->setVisible(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", buySong__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/**
 * Buys a song on the request line: marks it owned for the character, charges for it unless it is one of the free six,
 * and adds it to the playlist.
 *
 * Counts the bits of the owned-songs mask (+0x160); with 6 or more already owned the purchase costs money.
 * cBERewardInterface::buySong on back-end interface 13 sets the song's owned bit for the user (+0x44) and character (+0x48) and, when
 * charging, takes 5000 from the character's cash (cBEEconInterface_reduceMoney); its result, the cash left (from
 * cBEEconInterface_getMoney), is stored at +0x168. Finally sets the song's bit in both the owned mask (+0x160) and the
 * playlist mask (+0x158).
 *
 * @param idx  the song index (bit number in both masks)
 */
void cFEStateRequestLine::buySong(int idx)
{
    cFEStateRequestLine* requestLine = this;
    int n = 0;
    int j;
    for (j = 0; j < kMaxSongs; j++) {
        n += (int)((SONG_STORE(requestLine->mOwnedSong) >> j) & 1);
    }
    int full = n >= 6;
    requestLine->mMoney = ((cBERewardInterface*)cBE::getBE()->getInterface(13))->buySong(requestLine->mUserNum,
            requestLine->mCharID, idx, full);
    tSongMask bit = SONG_BIT(idx);
    requestLine->mOwnedSong |= bit;
    requestLine->mPlaylist |= bit;
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", showBuyPopup__19cFEStateRequestLinei);
#ifdef SKIP_ASM
extern "C" void initBuySong__13cBuyPopupInfoPCcii(cBuyPopupInfo* self, void* a1, int a2, int a3);
extern "C" void initBuySongByCredit__13cBuyPopupInfoPCci(cBuyPopupInfo* self, void* song, int credit);

/**
 * Opens the buy popup (cUIStateBuyPopup) for a song.
 *
 * With 6 or more songs owned it is a cash purchase (price from cFEStateRequestLine::getSongCost, cash mMoney);
 * otherwise it uses one of the remaining free credits (6 - owned).
 *
 * @param idx  song index
 */
void cFEStateRequestLine::showBuyPopup(int idx)
{
    cUIStateBuyPopup* popup = new ("cUIStateBuyPopup", 0, 0) cUIStateBuyPopup(mpEngine, this, mUserNum);
    int n = 0;
    for (int i = 0; i < kMaxSongs; i++) {
        n += (int)((SONG_STORE(mOwnedSong) >> i) & 1);
    }
    void* song = getSongTitle(idx);
    if (n >= 6) {
        int cost = getSongCost(idx);
        initBuySong__13cBuyPopupInfoPCcii(&popup->mInfo, song, cost, mMoney);
    } else {
        initBuySongByCredit__13cBuyPopupInfoPCci(&popup->mInfo, song, 6 - n);
    }
    mpEngine->mStateStack.pushPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", getSongTitle__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/**
 * Returns a song title from the audio object's music list (gSSXAudio + 0x118) through cMusicSys::GetSongTitle().
 *
 * @param i  the song index
 * @return the song title
 */
void* cFEStateRequestLine::getSongTitle(int i)
{
    return cAudioInterface::bxAudio()->GetSongTitle(i);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", getSongArtist__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/**
 * Returns the artist of a request-line song from the audio object's music list (cAudioInterface::bxAudio + 0x118) through
 * cMusicSys::GetSongArtist.
 *
 * @param i  the song index
 * @return the artist string
 */
void* cFEStateRequestLine::getSongArtist(int i)
{
    return cAudioInterface::bxAudio()->GetSongArtist(i);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", getSongCost__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/**
 * Returns the price of a request-line song: always 5000 points.
 *
 * @param songIndex  the song (On Tour songIndex); not used
 * @return 5000
 */
int cFEStateRequestLine::getSongCost(int songIndex)
{
    return 5000;
}
#endif
