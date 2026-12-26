#ifndef FE_FESTATEBIGRADIO_H
#define FE_FESTATEBIGRADIO_H
#pragma interface

// cFEStateRequestLine: the radio's playlist screen. Eight rows of the song list with their check boxes, what is
// playing now and, opened from the lodge's shop, what a song costs and the player's cash. A character keeps two sets of
// songs, one bit each: the owned ones and the playlist. docs/classes/festatebigradio.md has the evidence for the
// layout and the names.

#include "common.h"
#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"
#include "sound/songmask.h"    // tSongMask, kMaxSongs (128 songs on the host)

struct cUIEngine;
struct cUIText;
struct cUIIcon;
struct cUIMenu;
struct cTextureElement;

struct cFEStateRequestLine : public cFEState {
    enum { kStateID = 17 };
    enum { kNumVisibleSongs = 8, kNumFreeSongs = 6 };       // (names ours) a character's first six songs cost nothing
    enum { kMaxNumberLength = 5 };      // (name ours) the room a text gets for its number

    int mCharID;                        // 0x048
    int mSongOrder[kMaxSongs];          // 0x04C the list: the owned songs, then the others
    int mNumSongs;                      // 0x14C
    int mFirstVisibleSong;              // 0x150 the top row's place in the list
    int mNumSongsInPlayList;            // 0x154 never used
    tSongMask mPlaylist;                // 0x158
    tSongMask mOwnedSong;               // 0x160
    int mMoney;                         // 0x168
    int mInStore;                       // 0x16C opened from the lodge's shop
    cUIMenu* mpRadioMenu;               // 0x170
    cUIText* mpSongTitles[kNumVisibleSongs];    // 0x174
    cUIIcon* mpCheckMarks[kNumVisibleSongs];    // 0x194
    cUIText* mpCurSongTitle;            // 0x1B4 what is playing now
    cUIText* mpCurSongArtist;           // 0x1B8
    cUIIcon* mpFreeSongMarker[kNumFreeSongs];   // 0x1BC one for each free song still to pick
    cUIText* mpArtist;                  // 0x1D4 the highlighted song's
    cUIText* mpCost;                    // 0x1D8
    cUIText* mpCostText;                // 0x1DC
    cUIText* mpCash;                    // 0x1E0
    cUIText* mpNumSongs;                // 0x1E4
    cUIText* mpHelpText;                // 0x1E8
    cUIIcon* mpArrowUp;                 // 0x1EC
    cUIIcon* mpArrowDown;               // 0x1F0
    cUIText* mpSelectButtonText;        // 0x1F4
    cUIIcon* mpSelectButtonIcon;        // 0x1F8
    cUIText* mpPreviewButtonText;       // 0x1FC
    cUIIcon* mpPreviewButtonIcon;       // 0x200
    cTextureElement* mpCheckBox;        // 0x204
    cTextureElement* mpEmptyBox;        // 0x208
    cTextureElement* mpDollarSign;      // 0x20C

    cFEStateRequestLine() : cFEState(0) {}
    cFEStateRequestLine(cUIEngine* engine, signed char userNum, int inStore);
    virtual ~cFEStateRequestLine() {}

    int isInStore() { return mInStore; }
    int countBits(tSongMask songs)
    {
        int count = 0;
        for (int song = 0; song < kMaxSongs; song++)
            count += (songs >> song) & 1;
        return count;
    }
    void selectSong(int song) { mPlaylist |= SONG_BIT_S64(song); }
    void unselectSong(int song) { mPlaylist &= ~SONG_BIT_S64(song); }
    bool isEmptyPlaylist() { return SONG_S64(mPlaylist) == 0; }
    bool isOnlySongInPlaylist(int song) { return (SONG_S64(mPlaylist) & ~SONG_BIT_S64(song)) == 0; }
    int isSongSelected(int song) { return (mPlaylist >> song) & 1; }
    int getNumSongsInPlaylist() { return countBits(mPlaylist); }
    int isSongOwned(int song) { return (mOwnedSong >> song) & 1; }
    void ownSong(int song) { mOwnedSong |= SONG_BIT_S64(song); }
    int getNumOwnedSongs() { return countBits(SONG_STORE(mOwnedSong)); }

    void generatePlayList();
    void updatePlayList();
    void updatePlayListSongTitles();
    void updatePlayListCheckMarks();
    void updatePlayListArrows();
    void updateCurrentlyPlaying();
    void updatePlayListCounter();
    void updateHelpText(int song);
    void updateButtonsText(int song);
    void updateCash();
    void updateFreeSongMarkers();
    void updateHilightedSongInfo(int song);
    void buySong(int song);
    void showBuyPopup(int song);
    const char* getSongTitle(int song);
    const char* getSongArtist(int song);
    int getSongCost(int song);

    virtual void onCreateScreen();
    virtual void onDestroyScreen();
    virtual bool onGainTransition(bool bFirstTime);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual void onGainFocus(cUIState* pPrevState);
    virtual void onWidgetCreate(cUIThing* pWidget);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index);

    static char* checkMarkWidgetNameTable[] __asm__("cFEStateRequestLine_checkMarkWidgetNameTable");
    static char* freeSongWidgetNameTable[] __asm__("cFEStateRequestLine_freeSongWidgetNameTable");
    static char* previewIconName __asm__("cFEStateRequestLine_previewIconName");
    static char* selectIconName __asm__("cFEStateRequestLine_selectIconName");
    static char* songTitleWidgetNameTable[] __asm__("cFEStateRequestLine_songTitleWidgetNameTable");
};

CHECK_OFFSET(cFEStateRequestLine, mCharID, 0x048);
CHECK_OFFSET(cFEStateRequestLine, mSongOrder, 0x04C);
CHECK_OFFSET(cFEStateRequestLine, mNumSongs, 0x14C);
CHECK_OFFSET(cFEStateRequestLine, mFirstVisibleSong, 0x150);
CHECK_OFFSET(cFEStateRequestLine, mNumSongsInPlayList, 0x154);
CHECK_OFFSET(cFEStateRequestLine, mPlaylist, 0x158);
CHECK_OFFSET(cFEStateRequestLine, mOwnedSong, 0x160);
CHECK_OFFSET(cFEStateRequestLine, mMoney, 0x168);
CHECK_OFFSET(cFEStateRequestLine, mInStore, 0x16C);
CHECK_OFFSET(cFEStateRequestLine, mpRadioMenu, 0x170);
CHECK_OFFSET(cFEStateRequestLine, mpSongTitles, 0x174);
CHECK_OFFSET(cFEStateRequestLine, mpCheckMarks, 0x194);
CHECK_OFFSET(cFEStateRequestLine, mpCurSongTitle, 0x1B4);
CHECK_OFFSET(cFEStateRequestLine, mpCurSongArtist, 0x1B8);
CHECK_OFFSET(cFEStateRequestLine, mpFreeSongMarker, 0x1BC);
CHECK_OFFSET(cFEStateRequestLine, mpArtist, 0x1D4);
CHECK_OFFSET(cFEStateRequestLine, mpCost, 0x1D8);
CHECK_OFFSET(cFEStateRequestLine, mpCostText, 0x1DC);
CHECK_OFFSET(cFEStateRequestLine, mpCash, 0x1E0);
CHECK_OFFSET(cFEStateRequestLine, mpNumSongs, 0x1E4);
CHECK_OFFSET(cFEStateRequestLine, mpHelpText, 0x1E8);
CHECK_OFFSET(cFEStateRequestLine, mpArrowUp, 0x1EC);
CHECK_OFFSET(cFEStateRequestLine, mpArrowDown, 0x1F0);
CHECK_OFFSET(cFEStateRequestLine, mpSelectButtonText, 0x1F4);
CHECK_OFFSET(cFEStateRequestLine, mpSelectButtonIcon, 0x1F8);
CHECK_OFFSET(cFEStateRequestLine, mpPreviewButtonText, 0x1FC);
CHECK_OFFSET(cFEStateRequestLine, mpPreviewButtonIcon, 0x200);
CHECK_OFFSET(cFEStateRequestLine, mpCheckBox, 0x204);
CHECK_OFFSET(cFEStateRequestLine, mpEmptyBox, 0x208);
CHECK_OFFSET(cFEStateRequestLine, mpDollarSign, 0x20C);
CHECK_SIZE(cFEStateRequestLine, 0x210);
RETAIL_VTABLE_ALIAS("_vt$19cFEStateRequestLine", "cFEStateRequestLine_vtbl")

#endif /* FE_FESTATEBIGRADIO_H */
