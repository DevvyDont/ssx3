#include "common.h"
#include "libc.h"
#include "pc_hook.h"
#include "be/be.h"
#include "be/beintecon.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/fecustom.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatebigradio.h"
#include "ealib/ustr.h"
#include "fe/festatecharequip.h"
#include "fe/ovstatehud.h"
#include "fe/uistatebuypopup.h"
#include "main/ssxapp.h"
#include "mem/memfill.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uitext.h"
#include "util/locale.h"
#include "util/string16.h"

// (ours) An assert the release build compiles to nothing: its empty loop still changes the order of the code after it.
#define RELEASE_ASSERT(condition) do { } while (0)

//100%
INCLUDE_ASM("fe/festatebigradio", __19cFEStateRequestLineP9cUIEngineSci);
#ifdef SKIP_ASM
/**
 * Opens the playlist of @p userNum's character.
 *
 * @param inStore  opened from the lodge's shop: songs can be bought
 */
cFEStateRequestLine::cFEStateRequestLine(cUIEngine* engine, signed char userNum, int inStore) : cFEState(engine)
{
    setHashName(kStateID);
    setUserNum(userNum);
    if (mpEngine->mpCustom != 0)
        setAllCtrlBits(((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum));
    MEM_fill(mSongOrder, 0, sizeof(mSongOrder));
    mNumSongs = 0;
    mFirstVisibleSong = 0;
    mpRadioMenu = 0;
    for (int row = 0; row < kNumVisibleSongs; row++)
    {
        mpSongTitles[row] = 0;
        mpCheckMarks[row] = 0;
    }
    mpCurSongTitle = 0;
    mpCurSongArtist = 0;
    for (int i = kNumFreeSongs - 1; i >= 0; i--)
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
    mpCheckBox = mpEngine->getElement("checkbox");
    mpEmptyBox = mpEngine->getElement("empty box");
    mpDollarSign = mpEngine->getElement("yell_dollar sign");
    mCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getPlayerCharID(mUserNum);
    mMoney = ((cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy))->getMoney(mUserNum, mCharID);
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    mOwnedSong = rewards->getOwnedSongList(mUserNum, mCharID);
    PC_HOOK(music_owned_songs, &mOwnedSong); // PC: the packs' songs owned, in the store too (pc/packmusic.cpp)
    mPlaylist = rewards->getPlayList(mUserNum, mCharID);
    PC_HOOK(music_playlist_load, &mPlaylist); // PC: the song packs' ticked songs (pc/packmusic.cpp)
    mNumSongs = cAudioInterface::bxAudio()->mNumFESongs;
    generatePlayList();
    PC_HOOK(music_list_order, mSongOrder, mNumSongs); // PC: the packs' songs after SSX 3's (pc/packmusic.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onCreateScreen__19cFEStateRequestLine);
#ifdef SKIP_ASM
/** Opens the screen: the front end's, or in an event the PDA's, and there the HUD goes away meanwhile. */
void cFEStateRequestLine::onCreateScreen()
{
    const char* screenName = "16radio";
    if (SSXApp->Game != 0) {
        screenName = "143radio_pda";
        cUIState* hud = mpEngine->mStateStack.findState(GetHashValue32("hud"));
        if (hud != 0) {
            hud->handleEvent(cOVStateHUD1P::HUD_HIDEOV, 0);
        }
    }
    cUIScreen* screen = mpEngine->addScreen(this, screenName);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mpRadioMenu->setScrollableMenu(mNumSongs);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onDestroyScreen__19cFEStateRequestLine);
#ifdef SKIP_ASM
/** Closes the screen; in an event the HUD comes back. */
void cFEStateRequestLine::onDestroyScreen()
{
    if (SSXApp->Game != 0) {
        cUIState* hud = mpEngine->mStateStack.findState(GetHashValue32("hud"));
        if (hud != 0) {
            hud->handleEvent(cOVStateHUD1P::HUD_SHOWOV, 0);
        }
    }
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onGainFocus__19cFEStateRequestLineP8cUIState);
#ifdef SKIP_ASM
/** Shows the list from its top. */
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
/** Brings the arrows, buttons and help up to date as the screen comes in. */
bool cFEStateRequestLine::onGainTransition(bool bFirstTime)
{
    if (bFirstTime) {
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
/** Keeps the screen's widgets by their names, and hides what this visit does not need. */
void cFEStateRequestLine::onWidgetCreate(cUIThing* pWidget)
{
    int hash = pWidget->getHashName();
    if (hash == GetHashValue32("CurrentSong")) {
        mpCurSongTitle = (cUIText*)pWidget;
        mpCurSongTitle->setAsciiString("");
    } else if (hash == GetHashValue32("CurrentArtist")) {
        mpCurSongArtist = (cUIText*)pWidget;
        mpCurSongArtist->setAsciiString("");
    } else if (hash == GetHashValue32("helptext")) {
        mpHelpText = (cUIText*)pWidget;
    } else if (hash == GetHashValue32("arr_up")) {
        mpArrowUp = (cUIIcon*)pWidget;
    } else if (hash == GetHashValue32("arr_down")) {
        mpArrowDown = (cUIIcon*)pWidget;
    } else if (hash == GetHashValue32("num_songs")) {
        pWidget->setVisible(false);
    } else if (hash == GetHashValue32("song list")) {
        unsigned short* format = SSXApp->FELocale->getString("kT_OVRCMNSongsInList");
        int size = USTR_length(format) + kMaxNumberLength;
        unsigned short* text = new ("cFEStateRequestLine", 0x100, 0) unsigned short[size];
        sprintf1(text, format, getNumSongsInPlaylist());
        mpNumSongs = (cUIText*)pWidget;
        mpNumSongs->setUnicodeString(text);
        if (text != 0) {
            cMemMan_free(text);
        }
    } else if (hash == GetHashValue32("singer")) {
        pWidget->setVisible(false);
    } else if (hash == GetHashValue32("song by")) {
        mpArtist = (cUIText*)pWidget;
        pWidget->setVisible(false);
    } else if (hash == GetHashValue32("cost")) {
        if (!isInStore()) {
            pWidget->setVisible(false);
        }
        mpCostText = (cUIText*)pWidget;
    } else if (hash == GetHashValue32("cost_answer")) {
        mpCost = (cUIText*)pWidget;
        mpCost->setAsciiString("");
        if (!isInStore()) {
            pWidget->setVisible(false);
        }
    } else if (hash == GetHashValue32("you have")) {
        if (!isInStore()) {
            pWidget->setVisible(false);
        }
    } else if (hash == GetHashValue32("you have_answer")) {
        mpCash = (cUIText*)pWidget;
        mpCash->setAsciiString(getDollarString(mMoney));
        if (!isInStore()) {
            pWidget->setVisible(false);
        }
    } else if (hash == GetHashValue32("free songs")) {
        if (!isInStore() || getNumOwnedSongs() >= kNumFreeSongs) {
            pWidget->setVisible(false);
        }
    } else if (hash == GetHashValue32("Menu0000")) {
        mpRadioMenu = (cUIMenu*)pWidget;
    } else if (hash == GetHashValue32("btext_select")) {
        mpSelectButtonText = (cUIText*)pWidget;
        pWidget->setVisible(false);
    } else if (hash == GetHashValue32("btext_preview")) {
        mpPreviewButtonText = (cUIText*)pWidget;
        pWidget->setVisible(true);
    } else if (hash == GetHashValue32(selectIconName)) {
        mpSelectButtonIcon = (cUIIcon*)pWidget;
        mpSelectButtonText->setVisible(false);      // (the text once more, not the icon)
    } else if (hash == GetHashValue32(previewIconName)) {
        mpPreviewButtonIcon = (cUIIcon*)pWidget;
        pWidget->setVisible(true);
    } else {
        int i;
        for (i = 0; i < kNumVisibleSongs; i++) {
            if (hash == GetHashValue32(songTitleWidgetNameTable[i])) {
                mpSongTitles[i] = (cUIText*)pWidget;
                pWidget->setVisible(false);
                break;
            }
            if (hash == GetHashValue32(checkMarkWidgetNameTable[i])) {
                mpCheckMarks[i] = (cUIIcon*)pWidget;
                pWidget->setVisible(false);
                break;
            }
        }
        if (i < kNumVisibleSongs) {
            pWidget->setMiscData(i);
            return;
        }
        for (i = 0; i < kNumFreeSongs; i++) {
            if (hash == GetHashValue32(freeSongWidgetNameTable[i])) {
                mpFreeSongMarker[i] = (cUIIcon*)pWidget;
                if (isInStore() && kNumFreeSongs - i > getNumOwnedSongs()) {
                    pWidget->setVisible(true);
                } else {
                    pWidget->setVisible(false);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onWidgetEvent__19cFEStateRequestLineP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * A song was picked, highlighted, or the screen left.
 *
 * Picking an owned song puts it in the playlist or takes it out (the last one stays); in the store a song that is not
 * owned opens the buy popup. Leaving stores both lists and hands the radio the playlist.
 */
void cFEStateRequestLine::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0) {
        return;
    }
    switch (Event) {
    case kONNEXT: {
        int row = mFirstVisibleSong + pWidget->getMiscData();
        if (row >= mNumSongs) {
            return;
        }
        int song = mSongOrder[row];
        if (!isSongOwned(song)) {
            if (isInStore()) {
                if (mMoney >= getSongCost(song) || getNumOwnedSongs() < kNumFreeSongs) {
                    showBuyPopup(song);
                }
            }
        } else if (isEmptyPlaylist() || !isOnlySongInPlaylist(song)) {
            if (isSongSelected(song)) {
                unselectSong(song);
            } else {
                selectSong(song);
            }
            updatePlayListCheckMarks();
            updatePlayListCounter();
        }
        updateButtonsText(song);
        break;
    }
    case kONPREV: {
        cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
        PC_HOOK(music_playlist_save, &mPlaylist); // PC: the packs' ticks saved (pc/packmusic.cpp)
        rewards->setPlayList(mUserNum, mCharID, SONG_PROFILE(mPlaylist));
        rewards->setOwnedSongList(mUserNum, mCharID, SONG_PROFILE(mOwnedSong));
        cAudioInterface::bxAudio()->SetRadioPlayList(mPlaylist);
        if (isInStore()) {
            cAudioInterface::bxAudio()->SendMusicEvent(10);
        }
        if (SSXApp->Game != 0) {
            mpEngine->mStateStack.pop(1);
        } else {
            cUIState* audioOptions =
                new ("cFEStateAudioOptions", 0, 0) cFEStateAudioOptions(mpEngine, mUserNum, mInStore);
            if (audioOptions != 0) {
                mpEngine->mStateStack.push(audioOptions);
            }
        }
        break;
    }
    case kONGAINFOCUS: {
        int song = mSongOrder[mFirstVisibleSong + pWidget->getMiscData()];
        updateHilightedSongInfo(song);
        updateHelpText(song);
        updateButtonsText(song);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onWidgetMenu__19cFEStateRequestLineP7cUIMenuUiUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** Scrolls the list, plays the row's song on kONOPTION, and answers whether kONNEXT may do anything with it. */
int cFEStateRequestLine::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    switch (Event) {
    case cUIMenu::kONNEXT: {
        int song = mSongOrder[mFirstVisibleSong + index];
        if (isOnlySongInPlaylist(song)) {
            if (isInStore() && !isSongOwned(song)) {
                return cUIMenu::kREPLY_DEFAULT;
            }
            return cUIMenu::kREPLY_ERRORSOUND;
        }
        if (!isInStore()) {
            if (!isSongOwned(song)) {
                goto refuse;
            }
        } else if (mMoney < getSongCost(song) && getNumOwnedSongs() >= kNumFreeSongs) {
            goto refuse;
        }
        break;
    }
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_NOTHING;
    case cUIMenu::kONOPTION: {
        int row;
        int song;
        row = mFirstVisibleSong + index;
        if (row < mNumSongs) {
            song = mSongOrder[row];
            if (SSXApp->Game != 0) {
                if (!isSongOwned(song)) {
                refuse:
                    return cUIMenu::kREPLY_ERRORSOUND;
                }
                cAudioInterface::bxAudio()->setCurrentSongNum(song);
                cAudioInterface::bxAudio()->StartLocationMusic(0, 0, -1, 1);
                updateCurrentlyPlaying();
            } else {
                cAudioInterface::bxAudio()->PreviewSong(song);
            }
        }
        break;
    }
    case cUIMenu::kSCROLLUPDATE:
        mFirstVisibleSong = index;
        updatePlayList();
        break;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", onPopupEvent__19cFEStateRequestLineP8cUIStateUi);
#ifdef SKIP_ASM
/** Hides the list under any popup but the buy popup, and buys the song that one was accepted for. */
void cFEStateRequestLine::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (Event) {
    case kONPOPUPCREATE:
        if (pPopup->getHashName() != cUIStateBuyPopup::kStateID) {
            setVisible(false);
        }
        break;
    case kONPOPUPDESTROY:
        if (!isVisible()) {
            setVisible(true);
        }
        if (pPopup->getHashName() == cUIStateBuyPopup::kStateID && ((cUIStateBuyPopup*)pPopup)->mbAccept) {
            int song = mSongOrder[mFirstVisibleSong + mpRadioMenu->mpSelected->getMiscData()];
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
/** Orders the list: the owned songs first, then the others. */
void cFEStateRequestLine::generatePlayList()
{
    int row = 0;
    for (int song = 0; song < mNumSongs; song++) {
        if (isSongOwned(song)) {
            mSongOrder[row++] = song;
        }
    }
    for (int song = 0; song < mNumSongs; song++) {
        if (!isSongOwned(song)) {
            mSongOrder[row++] = song;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayList__19cFEStateRequestLine);
#ifdef SKIP_ASM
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
void cFEStateRequestLine::updatePlayListSongTitles()
{
    for (int row = 0; row < kNumVisibleSongs; row++) {
        int index = mFirstVisibleSong + row;
        if (index < mNumSongs) {
            int song = mSongOrder[index];
            mpSongTitles[row]->setVisible(true);
            mpSongTitles[row]->setAsciiString(getSongTitle(song));
        } else {
            mpSongTitles[row]->setVisible(false);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayListCheckMarks__19cFEStateRequestLine);
#ifdef SKIP_ASM
static inline void show(cUIThing* widget, int visible)
{
    widget->setVisible(visible);
}

/** Gives each visible row its box: ticked in the playlist, empty when only owned, a dollar sign when for sale. */
void cFEStateRequestLine::updatePlayListCheckMarks()
{
    for (int row = 0; row < kNumVisibleSongs; row++) {
        show(mpCheckMarks[row], false);
        int index = mFirstVisibleSong + row;
        if (index < mNumSongs) {
            int song = mSongOrder[index];
            show(mpCheckMarks[row], true);
            if (isSongSelected(song)) {
                mpCheckMarks[row]->setElement(mpCheckBox);
            } else if (isSongOwned(song)) {
                mpCheckMarks[row]->setElement(mpEmptyBox);
            } else {
                mpCheckMarks[row]->setElement(mpDollarSign);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayListArrows__19cFEStateRequestLine);
#ifdef SKIP_ASM
/** Shows the arrows only where there is more of the list. */
void cFEStateRequestLine::updatePlayListArrows()
{
    if (mFirstVisibleSong == 0) {
        mpArrowUp->setVisible(false);
    } else {
        mpArrowUp->setVisible(true);
    }
    if (mFirstVisibleSong + kNumVisibleSongs >= mNumSongs) {
        mpArrowDown->setVisible(false);
    } else {
        mpArrowDown->setVisible(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateCurrentlyPlaying__19cFEStateRequestLine);
#ifdef SKIP_ASM
/** Writes the "now playing" title and artist, or hides a line whose song has none. */
void cFEStateRequestLine::updateCurrentlyPlaying()
{
    if (mpCurSongTitle == 0 || mpCurSongArtist == 0) {
        return;
    }
    int song = cAudioInterface::bxAudio()->MUSIC_GetCurrentSongNum();
    if (song < cAudioInterface::bxAudio()->mNumFESongs) {
        const char* title = cAudioInterface::bxAudio()->GetSongTitle(song);
        const char* artist = cAudioInterface::bxAudio()->GetSongArtist(song);
        if ((int)strlen(title) != 0) {
            mpCurSongTitle->setVisible(true);
            unsigned short* format = SSXApp->FELocale->getString("kT_16NowPlaying");
            int size = USTR_length(format) + (int)strlen(title) + 1;
            unsigned short* text = new ("cFEStateRequestLine", 0x100, 0) unsigned short[size];
            sprintf1(text, format, title);
            mpCurSongTitle->setUnicodeString(text);
            if (text != 0) {
                cMemMan_free(text);
            }
        } else {
            mpCurSongTitle->setVisible(false);
        }
        if ((int)strlen(artist) != 0) {
            mpCurSongArtist->setVisible(true);
            unsigned short* format = SSXApp->FELocale->getString("kT_16Artist");
            int size = USTR_length(format) + (int)strlen(artist) + 1;
            unsigned short* text = new ("cFEStateRequestLine", 0x100, 0) unsigned short[size];
            sprintf1(text, format, artist);
            mpCurSongArtist->setUnicodeString(text);
            if (text != 0) {
                cMemMan_free(text);
            }
        } else {
            mpCurSongArtist->setVisible(false);
        }
    } else {
        mpCurSongTitle->setVisible(false);
        mpCurSongArtist->setVisible(false);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updatePlayListCounter__19cFEStateRequestLine);
#ifdef SKIP_ASM
void cFEStateRequestLine::updatePlayListCounter()
{
    unsigned short* format = SSXApp->FELocale->getString("kT_OVRCMNSongsInList");
    int size = USTR_length(format) + kMaxNumberLength;
    unsigned short* text = new ("disconnected_from_serverErrorString", 0x100, 0) unsigned short[size];
    sprintf1(text, format, getNumSongsInPlaylist());
    mpNumSongs->setUnicodeString(text);
    if (text != 0) {
        cMemMan_free(text);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateHelpText__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/** Says what can be done with @p song, or why nothing can. */
void cFEStateRequestLine::updateHelpText(int song)
{
    if (mpHelpText == 0) {
        return;
    }
    if (isSongOwned(song)) {
        if (isOnlySongInPlaylist(song)) {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPAudio1SongMin"));
        } else {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPAUDIOAddRem"));
        }
    } else if (isInStore()) {
        if (mMoney >= getSongCost(song) || getNumOwnedSongs() < kNumFreeSongs) {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_HELPAUDIOAvailBuy"));
        } else {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_16SaveMoreCarsh"));
        }
    } else {
        cBE::getBE()->getInterface(kInt_Newrace);
        if (cBENewRaceInterface::getGamePath() == 0) {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_FAQRADIOBA"));
        } else {
            mpHelpText->setUnicodeStringByID(GetHashValue32("kT_CMNHELPBuySongCTM"));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateButtonsText__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/** Labels the select button with what it does to @p song, and hides the buttons that do nothing. */
void cFEStateRequestLine::updateButtonsText(int song)
{
    if (mpSelectButtonText != 0) {
        bool32 canSelect = false;
        mpSelectButtonText->setAsciiString(" ");
        mpSelectButtonText->setVisible(false);
        mpSelectButtonIcon->setVisible(false);
        if (isSongOwned(song)) {
            tSongMask otherSongs = mPlaylist;
            RELEASE_ASSERT(song < kMaxSongs);
            otherSongs &= ~SONG_BIT(song);
            bool isOnlySong = otherSongs == 0;
            if (!isOnlySong) {
                if (isSongSelected(song)) {
                    canSelect = true;
                    mpSelectButtonText->setUnicodeStringByID(GetHashValue32("kT_BTNRemSong"));
                } else {
                    canSelect = true;
                    mpSelectButtonText->setUnicodeStringByID(GetHashValue32("kT_BTNAddSong"));
                }
            } else if (!isSongSelected(song)) {
                canSelect = true;
                mpSelectButtonText->setUnicodeStringByID(GetHashValue32("kT_BTNAddSong"));
            }
        } else if (isInStore()) {
            if (mMoney >= getSongCost(song) || getNumOwnedSongs() < kNumFreeSongs) {
                canSelect = true;
                mpSelectButtonText->setUnicodeStringByID(GetHashValue32("kT_16BuyMusicTracks"));
            }
        }
        if (canSelect) {
            mpSelectButtonText->setVisible(true);
            mpSelectButtonIcon->setVisible(true);
        }
    }
    if (SSXApp->Game != 0 && !isSongOwned(song)) {
        mpPreviewButtonText->setVisible(false);
        mpPreviewButtonIcon->setVisible(false);
    } else {
        mpPreviewButtonText->setVisible(true);
        mpPreviewButtonIcon->setVisible(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateCash__19cFEStateRequestLine);
#ifdef SKIP_ASM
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
/** Shows one marker for each free song still to pick. */
void cFEStateRequestLine::updateFreeSongMarkers()
{
    int numOwned = getNumOwnedSongs();
    for (int i = 0; i < kNumFreeSongs; i++) {
        if (mpFreeSongMarker[i] != 0) {
            if (isInStore() && numOwned < kNumFreeSongs - i) {
                mpFreeSongMarker[i]->setVisible(true);
            } else {
                mpFreeSongMarker[i]->setVisible(false);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", updateHilightedSongInfo__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/** Writes the artist of @p song and what it costs: nothing when owned, "free" for the first six. */
void cFEStateRequestLine::updateHilightedSongInfo(int song)
{
    if (mpArtist != 0) {
        unsigned short* format = SSXApp->FELocale->getString("kT_OVRCMNSongBy");
        const char* artist = getSongArtist(song);
        int size = USTR_length(format) + (int)strlen(artist) + 1;
        unsigned short* text = new ("disconnected_from_serverErrorString", 0x100, 0) unsigned short[size];
        sprintf1(text, format, artist);
        mpArtist->setVisible(true);
        mpArtist->setUnicodeString(text);
        if (text != 0) {
            cMemMan_free(text);
        }
    }
    if (mpCost == 0) {
        return;
    }
    if (isSongOwned(song)) {
        mpCost->setAsciiString("");
        mpCostText->setVisible(false);
        return;
    }
    if (getNumOwnedSongs() < kNumFreeSongs) {
        mpCost->setUnicodeStringByID(GetHashValue32("kT_OVRCMNFree"));
        if (isInStore()) {
            mpCostText->setVisible(true);
        }
    } else {
        mpCost->setAsciiString(getDollarString(getSongCost(song)));
        if (isInStore()) {
            mpCostText->setVisible(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", buySong__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/** Makes @p song the character's own and puts it in the playlist; the first six cost nothing. */
void cFEStateRequestLine::buySong(int song)
{
    bool32 payForIt = getNumOwnedSongs() >= kNumFreeSongs;
    mMoney = ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->buySong(mUserNum, mCharID, song, payForIt);
    ownSong(song);
    selectSong(song);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", showBuyPopup__19cFEStateRequestLinei);
#ifdef SKIP_ASM
void cFEStateRequestLine::showBuyPopup(int song)
{
    cUIStateBuyPopup* popup = new ("cUIStateBuyPopup", 0, 0) cUIStateBuyPopup(mpEngine, this, mUserNum);
    int numOwned = getNumOwnedSongs();
    const char* title = getSongTitle(song);
    if (numOwned >= kNumFreeSongs) {
        popup->initBuySong(title, getSongCost(song), mMoney);
    } else {
        popup->initBuySongByCredit(title, kNumFreeSongs - numOwned);
    }
    mpEngine->mStateStack.pushPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", getSongTitle__19cFEStateRequestLinei);
#ifdef SKIP_ASM
const char* cFEStateRequestLine::getSongTitle(int song)
{
    return cAudioInterface::bxAudio()->GetSongTitle(song);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", getSongArtist__19cFEStateRequestLinei);
#ifdef SKIP_ASM
const char* cFEStateRequestLine::getSongArtist(int song)
{
    return cAudioInterface::bxAudio()->GetSongArtist(song);
}
#endif

//100%
INCLUDE_ASM("fe/festatebigradio", getSongCost__19cFEStateRequestLinei);
#ifdef SKIP_ASM
/** The price of @p song: every song costs the same. */
int cFEStateRequestLine::getSongCost(int song)
{
    return 5000;
}
#endif
