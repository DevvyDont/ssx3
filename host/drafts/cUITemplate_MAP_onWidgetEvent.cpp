extern "C" void* cBE_getBE();
extern "C" void* getLocation__C19cBENewRaceInterface(void* iface);
extern char str_SP_PeakList[];
extern "C" void* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
extern "C" void cUIState_hideObjSafe(void* self, char* name) __asm__("hideObjSafe__8cUIStatePc");
extern "C" void cUIState_showObjSafe(void* self, char* name) __asm__("showObjSafe__8cUIStatePc");
#include "main/game.h"
#include "pc_hook.h"
// Declarations the unit gave this draft when it was scored (retyped or renamed since), bound by asm labels.
extern "C" void cUITemplate_MAP_setShowInfo_raw(void* self, int show) __asm__("cUITemplate_MAP_setShowInfo");
extern "C" void cUITemplate_MAP_setupLayout_raw(void* self) __asm__("setupLayout__15cUITemplate_MAP");
extern "C" void cUITemplate_MAP_setupMapPic_raw(void* self) __asm__("setupMapPic__15cUITemplate_MAP");
extern "C" void cUITemplate_MAP_setupMenuFocus_raw(void* self, int focus) __asm__("setupMenuFocus__15cUITemplate_MAPi");
extern "C" void cUITemplate_MAP_setupPeakInfo_raw(void* self) __asm__("setupPeakInfo__15cUITemplate_MAP");
extern "C" void cUITemplate_MAP_setupPopup_raw(char* self) __asm__("setupPopup__15cUITemplate_MAP");
extern char cBENewRaceInterface_newRace_raw[] __asm__("cBENewRaceInterface_newRace");
extern "C" void func_00201868(void* self) __asm__("setupScreenExit__15cUITemplate_MAP");
extern "C" void* func_0028B180(void) __asm__("bxAudio__15cAudioInterface");
extern "C" void func_0028F678(void* mgr, int a) __asm__("LeaveMapScreen__9cSSXAudioi");

void* cBE_getInterface_Fv_raw(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBE_setState(int state) __asm__("setState__3cBEi");
extern "C" int cBENewRaceInterface_setGameMode(void* iface, int mode);
extern "C" int cBENewRaceInterface_setGameEvent(void* iface, int event);
extern "C" void cGameModeMan_initGameMode(void* man, int event) __asm__("initGameMode__12cGameModeMani");
extern "C" void func_00231250(void* self, int a, int b, int refresh) __asm__("cGame_setState");
extern "C" void cGame_exit(void* game, int a);
extern "C" int func_00145D38(void* iface, int a, int b) __asm__("cBENewPlayerInterface_isFirstTimeOnTrack");
extern "C" void MEM_fill(void* dst, int c, int n);
extern "C" void func_0028F520(void* mgr) __asm__("StopRadioSong__9cSSXAudio");
extern "C" void func_0028F558(void* mgr, int a) __asm__("SetTransportTrack__9cSSXAudio13eBELocationID");
extern "C" void func_002083D8(void* self, void* obj, int on) __asm__("cUITemplate_MAP_setWidgetHiliteColor");
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void cUITemplate_MAP_setWidgetUnHiliteColor(void* self, void* obj, int on);

struct sRewardDesc_0388_18A8 {
    int w[0x6C / 4];
};
extern sRewardDesc_0388_18A8 D_00478D38_18A8[][8] __asm__("kPeakFreerideLocations");
extern "C" sRewardDesc_0388_18A8 func_00200388(int a, int b, int kind) __asm__("getPeakMapLocation");

// Host copy: the sound, race-interface and widget calls go through the real classes (cUISoundInterface::playSound,
// cBEInterface::submit, cUIThing::setColour). The draft's vtable views numbered g++ 2.95 slots, and a host vtable
// holds two destructor entries: snd->v02 ran cFESound's deleting destructor (the real-FE crash after Select Peak).

struct sMapTmpl_2018A8 {
    int showInfo;                 // 0x0
    int peakUnlocked[3];          // 0x4
    int goalUnlocked[4];          // 0x10
    int eventUnlocked[3][3][8];   // 0x20 [peak][goal][event]
    char pad140[0x120];
    sRewardDesc_0388_18A8 desc;        // 0x260 (w[1] mode, w[2] event)
    int popup;                    // 0x2CC
    int mode;                     // 0x2D0
    int pic;                      // 0x2D4
    int file;                     // 0x2D8
    int f2DC;
    int f2E0;
    void* map;                    // 0x2E4
    void* screen;                 // 0x2E8
    char* owner;                  // 0x2EC
};

struct sV3_2018A8 {
    float x, y, z;
};

extern cUISoundInterface gUISoundNull;
extern int cUITemplate_MAP_mSelectedEvent;
extern int cUITemplate_MAP_mPeak;
extern int cBENewRaceInterface_bIsBamLocation;
extern int cBENewRaceInterface_mNextLocation;
extern int cOVStateManager_mStatus;
extern int cPauseState_Flags;
extern int cPauseState_StackIdx;
extern int cPauseState_FlagsTable[];
extern int cPauseState_Stack[];
extern char cBERules_mRules[];
extern char str_SPG_Peakpct_dGoals[];
extern char str_ConfirmMenu_Yes_x[];
extern char str_ConfirmMenu_No_x[];
extern char str_ConfirmMenu_Yes_a[];
extern char str_ConfirmMenu_No_a[];
extern char str_ConfirmMenu_Yes_na[];
extern char str_ConfirmMenu_No_na[];
extern char D_004A25F8[];
extern char str_ehl[];
extern tARGB kMAPCOLOR_HIGHLIGHTED;


struct sGameState_2018A8 {
    char pad[0x40];
    int event;              // 0x40
    char pad44[4];
    signed char mode;       // 0x48
};

static inline sGameState_2018A8* GS_2018A8()
{
    return (sGameState_2018A8*)cBENewRaceInterface_newRace_raw;
}

static inline bool modeIs_2018A8(int m)
{
    return GS_2018A8()->mode == m;
}

static inline void raiseMarker_2018A8(sMapTmpl_2018A8* self, char* item, char* name)
{
    char* o = (char*)cUIScreen_getObjectByHashName(self->screen, GetHashValue32(name));
    if (o != 0) {
        sV3_2018A8 a = *(sV3_2018A8*)(item + 0x44);
        sV3_2018A8 b = *(sV3_2018A8*)(o + 0x44);
        b.y = a.y + 100.0f;
        *(sV3_2018A8*)(o + 0x44) = b;
    }
}

// PORT: later in the unit cUITemplate_MAP_onWidgetEvent is declared (void*); the body takes (self, item, input).
/**
 * Round K5: the map's Transport in an online career's world segment (ctm_transport took it: a career command): the
 * map closes as the offline Yes closes it (the overlay's exit; from the pause menu, its pause state popped), with no
 * travel of its own: the segment's boundary brings the next segment.
 */
static void MapCloseCareer()
{
    cOVStateManager_mStatus = 3;
    if (cUITemplate_MAP::mMapStyle == 2) {
        cPauseState_StackIdx--;
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[cPauseState_StackIdx]];
    }
}

extern "C" int cUITemplate_MAP_onWidgetEvent_r(sMapTmpl_2018A8* self, char* item, int input) __asm__("cUITemplate_MAP_onWidgetEvent");

extern "C" int cUITemplate_MAP_onWidgetEvent_r(sMapTmpl_2018A8* self, char* item, int input)
{
    cUISoundInterface* snd = &gUISoundNull;
    void* iface0 = cBE_getInterface_Fv_raw(cBE_getBE(), 0);
    void* iface1 = cBE_getInterface_Fv_raw(cBE_getBE(), 1);
    cUISoundInterface* p = *(cUISoundInterface**)(*(char**)(self->owner + 0x10) + 0x14);
    if (p != 0)
        snd = p;
    if (item == 0)
        return 0;
    switch (input) {
    case 5:
        switch (cUITemplate_MAP::mMapState) {
        case 0:
            if (self->popup == 0) {
                if (*(int*)(item + 0x18) < 3 && self->peakUnlocked[*(int*)(item + 0x18)] != 0) {
                    snd->playSound(6);
                    int check = 0;
                    int arg = 0xF;
                    if (*(int*)(item + 0x18) == 1) {
                        check = 1;
                    } else if (*(int*)(item + 0x18) == 2) {
                        check = 1;
                        arg = 0x10;
                    }
                    if (check && func_00145D38(iface1, 0, arg) != 0 && cUITemplate_MAP::mMapStyle >= 2) {
                        int i = *(int*)(item + 0x18);
                        if (i == 1) {
                            self->desc = D_00478D38_18A8[i][4];
                        } else {
                            self->desc = D_00478D38_18A8[i][0];
                        }
                        self->popup = 1;
                        cUITemplate_MAP_setShowInfo_raw(self, 0);
                        cUITemplate_MAP_setupPeakInfo_raw(self);
                        cUITemplate_MAP_setupMenuFocus_raw(self, cUITemplate_MAP::mMapState);
                        cUITemplate_MAP_setupLayout_raw(self);
                        cUITemplate_MAP_setupPopup_raw((char*)self);
                    } else {
                        cUITemplate_MAP_mPeak = *(int*)(item + 0x18);
                        cUITemplate_MAP_setupMenuFocus_raw(self, 1);
                        cUITemplate_MAP_setupLayout_raw(self);
                        cUITemplate_MAP_setupMapPic_raw(self);
                    }
                } else {
                    snd->playSound(4);
                }
            } else {
                snd->playSound(6);
                if (*(int*)(item + 0x18) == 0 && PC_HOOK_HANDLED(ctm_transport, self->desc.w[0], 0)) {
                    MapCloseCareer();   // PC: an online career's world segment: a career command (pc/ctm/world.cpp)
                } else if (*(int*)(item + 0x18) == 0) {
                    cBEInterface* race = (cBEInterface*)cBE_getInterface_Fv_raw(*(void**)((char*)SSXApp + 0x78), 0);
                    void* gm = *(void**)((char*)SSXApp + 0xC0);
                    cBE_setState(0);
                    cBENewRaceInterface_mNextLocation = self->desc.w[0];
                    cBENewRaceInterface_setGameMode(race, 4);
                    cBENewRaceInterface_setGameEvent(race, 0xC);
                    race->submit();
                    cGameModeMan_initGameMode(gm, 0xC);
                    cGame* game = SSXApp->Game;
                    if (game->mCurrentStateID == kGFSM_UserSelect) {
                        cGFUserSelectState* st = (cGFUserSelectState*)game->mCurrentState;
                        st->mOverlayDone = 1;
                        st->mNextLocation = self->desc.w[0];
                    } else {
                        func_00231250(game, kGFSM_UserSelect, 1, 0);
                        SSXApp->Game->mCurrentState->mOverlayDone = 1;
                    }
                    cOVStateManager_mStatus = 3;
                    if (cUITemplate_MAP::mMapStyle == 2) {
                        cPauseState_StackIdx--;
                        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[cPauseState_StackIdx]];
                    }
                    func_0028F520(func_0028B180());
                    func_0028F558(func_0028B180(), self->desc.w[0]);
                } else {
                    self->popup = 0;
                    cUITemplate_MAP_setupMenuFocus_raw(self, cUITemplate_MAP::mMapState);
                    cUITemplate_MAP_setupLayout_raw(self);
                    cUITemplate_MAP_setupPopup_raw((char*)self);
                }
            }
            return 0;
        case 1:
            if (self->goalUnlocked[*(int*)(item + 0x18)] != 0) {
                snd->playSound(6);
                cUITemplate_MAP_mSelectedEvent = *(int*)(item + 0x18);
                cUITemplate_MAP_setupMenuFocus_raw(self, 2);
                cUITemplate_MAP_setupLayout_raw(self);
                cUITemplate_MAP_setupMapPic_raw(self);
            } else {
                snd->playSound(4);
            }
            return 0;
        case 2:
            if (cUITemplate_MAP::mMapStyle < 2 && self->eventUnlocked[cUITemplate_MAP_mPeak][cUITemplate_MAP_mSelectedEvent][*(int*)(item + 0x18)] != 0) {
                cBEInterface* race = (cBEInterface*)cBE_getInterface_Fv_raw(*(void**)((char*)SSXApp + 0x78), 0);
                snd->playSound(6);
                if (cUITemplate_MAP::mMapStyle == 1)
                    cBE_setState(0);
                sRewardDesc_0388_18A8 desc = func_00200388(cUITemplate_MAP_mPeak, *(int*)(item + 0x18), cUITemplate_MAP_mSelectedEvent);
                sGameState_2018A8* gs = GS_2018A8();
                gs->event = desc.w[0];
                signed char old = gs->mode;
                cBENewRaceInterface_bIsBamLocation = 1;
                cBENewRaceInterface_setGameMode(race, desc.w[1]);
                cBENewRaceInterface_setGameEvent(race, desc.w[2]);
                race->submit();
                if (cUITemplate_MAP::mMapStyle == 1) {
                    if (old != gs->mode)
                        MEM_fill(cBERules_mRules, 0, 0x20);
                    cGame_exit(*(void**)((char*)SSXApp + 0x84), 1);
                }
                func_00201868(self);
                return 1;
            }
            if (self->popup != 0) {
                snd->playSound(6);
                // PC: an online career's world segment: a career command (pc/ctm/world.cpp) with the entry's event
                // + 1 (1 a Race; round K3e: 5-12 the backcountry events 4-11)
                if (*(int*)(item + 0x18) == 0 && PC_HOOK_HANDLED(ctm_transport, self->desc.w[0], self->desc.w[2] + 1)) {
                    MapCloseCareer();
                    func_00201868(self);
                    break;
                }
                if (*(int*)(item + 0x18) == 0) {
                    if ((unsigned int)(self->desc.w[1] - 5) < 2) {
                        cBEInterface* race = (cBEInterface*)cBE_getInterface_Fv_raw(*(void**)((char*)SSXApp + 0x78), 0);
                        cBE_setState(0);
                        cBENewRaceInterface_setGameMode(race, self->desc.w[1]);
                        cBENewRaceInterface_setGameEvent(race, self->desc.w[2]);
                        race->submit();
                    } else if (!modeIs_2018A8(4)) {
                        cBEInterface* race = (cBEInterface*)cBE_getInterface_Fv_raw(*(void**)((char*)SSXApp + 0x78), 0);
                        cBE_setState(0);
                        cBENewRaceInterface_setGameMode(race, 4);
                        cBENewRaceInterface_setGameEvent(race, 0xC);
                        race->submit();
                    }
                    if (cUITemplate_MAP::mMapStyle - 3 < 2) {
                        cGame* game = SSXApp->Game;
                        if (game->mCurrentStateID == kGFSM_UserSelect) {
                            cGFUserSelectState* st = (cGFUserSelectState*)game->mCurrentState;
                            st->mOverlayDone = 1;
                            st->mNextLocation = self->desc.w[0];
                            cBENewRaceInterface_mNextLocation = self->desc.w[0];
                        }
                        cOVStateManager_mStatus = 3;
                    } else {
                        cGame* game = SSXApp->Game;
                        cBENewRaceInterface_mNextLocation = self->desc.w[0];
                        func_00231250(game, kGFSM_UserSelect, 1, 0);
                        cGameState* st = SSXApp->Game->mCurrentState;
                        cOVStateManager_mStatus = 3;
                        cPauseState_StackIdx--;
                        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[cPauseState_StackIdx]];
                        st->mOverlayDone = 1;
                    }
                    if ((unsigned int)(self->desc.w[1] - 5) < 2)
                        cGameModeMan_initGameMode(*(void**)((char*)SSXApp + 0xC0), self->desc.w[2]);
                    func_00201868(self);
                    func_0028F520(func_0028B180());
                    func_0028F558(func_0028B180(), self->desc.w[0]);
                    break;
                }
                self->popup = 0;
                cUITemplate_MAP_setupMenuFocus_raw(self, cUITemplate_MAP::mMapState);
                cUITemplate_MAP_setupLayout_raw(self);
                cUITemplate_MAP_setupPopup_raw((char*)self);
                break;
            }
            if (self->eventUnlocked[cUITemplate_MAP_mPeak][cUITemplate_MAP_mSelectedEvent][*(int*)(item + 0x18)] != 0) {
                sRewardDesc_0388_18A8* d = &self->desc;
                snd->playSound(6);
                self->popup = 1;
                cUITemplate_MAP_setShowInfo_raw(self, 0);
                *d = func_00200388(cUITemplate_MAP_mPeak, *(int*)(item + 0x18), cUITemplate_MAP_mSelectedEvent);
                cUITemplate_MAP_setupMenuFocus_raw(self, cUITemplate_MAP::mMapState);
                cUITemplate_MAP_setupLayout_raw(self);
                cUITemplate_MAP_setupPopup_raw((char*)self);
                break;
            }
            snd->playSound(4);
            break;
        }
        break;
    case 6:
        if (self->popup != 0) {
            self->popup = 0;
            cUITemplate_MAP_setupMenuFocus_raw(self, cUITemplate_MAP::mMapState);
            cUITemplate_MAP_setupLayout_raw(self);
            cUITemplate_MAP_setupPopup_raw((char*)self);
            break;
        }
        if (cUITemplate_MAP::mMapStyle == 3 && cUITemplate_MAP::mMapState == 0) {
            cGFUserSelectState* st = (cGFUserSelectState*)SSXApp->Game->mCurrentState;
            st->mOverlayDone = 1;
            st->mNextLocation = *(int*)getLocation__C19cBENewRaceInterface(iface0);
            func_0028F678(func_0028B180(), 1);
            func_00201868(self);
            return 1;
        }
        if (cUITemplate_MAP::mMapState == 1) {
            cUITemplate_MAP_setupMenuFocus_raw(self, 0);
            cUITemplate_MAP_setupLayout_raw(self);
            cUITemplate_MAP_setupMapPic_raw(self);
            break;
        }
        if (cUITemplate_MAP::mMapState == 2) {
            cUITemplate_MAP_setupMenuFocus_raw(self, 1);
            cUITemplate_MAP_setupLayout_raw(self);
            break;
        }
        if (cUITemplate_MAP::mMapStyle == 4)
            break;
        func_00201868(self);
        return 1;
    case 7:
        if (cUITemplate_MAP::mMapStyle < 2)
            break;
        if (self->popup != 0)
            break;
        if (cUITemplate_MAP::mMapState == 0) {
            int state = 0;
            char* o = (char*)cUIScreen_getObjectByHashName(self->screen, GetHashValue32(str_SP_PeakList));
            if (o != 0)
                state = *(unsigned char*)(o + 0x95);
            if (state != 3) {
                cUITemplate_MAP_setShowInfo_raw(self, self->showInfo ^ 1);
                snd->playSound(6);
            }
        } else if (cUITemplate_MAP::mMapState == 1) {
            char buf[32];
            sprintf(buf, str_SPG_Peakpct_dGoals, cUITemplate_MAP_mPeak + 1);
            char* o = (char*)cUIScreen_getObjectByHashName(self->screen, GetHashValue32(buf));
            int state = 0;
            if (o != 0)
                state = *(unsigned char*)(o + 0x95);
            if (state != 3) {
                cUITemplate_MAP_setShowInfo_raw(self, self->showInfo ^ 1);
                snd->playSound(6);
            }
        } else {
            cUITemplate_MAP_setShowInfo_raw(self, self->showInfo ^ 1);
            snd->playSound(6);
        }
        cUITemplate_MAP_setupLayout_raw(self);
        cUITemplate_MAP_setupMapPic_raw(self);
        break;
    case 1:
        if (self->popup != 0) {
            func_002083D8(self, item, 1);
            if (*(int*)(item + 0x18) == 0) {
                cUIState_showObjSafe(self->owner, str_ConfirmMenu_Yes_x);
                cUIState_hideObjSafe(self->owner, str_ConfirmMenu_No_x);
                cUIState_showObjSafe(self->owner, str_ConfirmMenu_Yes_a);
                cUIState_hideObjSafe(self->owner, str_ConfirmMenu_No_a);
                cUIState_showObjSafe(self->owner, str_ConfirmMenu_Yes_na);
                cUIState_hideObjSafe(self->owner, str_ConfirmMenu_No_na);
            } else {
                cUIState_showObjSafe(self->owner, str_ConfirmMenu_No_x);
                cUIState_hideObjSafe(self->owner, str_ConfirmMenu_Yes_x);
                cUIState_showObjSafe(self->owner, str_ConfirmMenu_No_a);
                cUIState_hideObjSafe(self->owner, str_ConfirmMenu_Yes_a);
                cUIState_showObjSafe(self->owner, str_ConfirmMenu_No_na);
                cUIState_hideObjSafe(self->owner, str_ConfirmMenu_Yes_na);
            }
            break;
        }
        switch (cUITemplate_MAP::mMapState) {
        case 0:
            func_002083D8(self, item, self->peakUnlocked[*(int*)(item + 0x18)]);
            break;
        case 1: {
            func_002083D8(self, item, self->goalUnlocked[*(int*)(item + 0x18)]);
            raiseMarker_2018A8(self, item, D_004A25F8);
            break;
        }
        case 2: {
            func_002083D8(self, item, self->eventUnlocked[cUITemplate_MAP_mPeak][cUITemplate_MAP_mSelectedEvent][*(int*)(item + 0x18)]);
            raiseMarker_2018A8(self, item, str_ehl);
            break;
        }
        default:
            ((cUIThing*)item)->setColour(kMAPCOLOR_HIGHLIGHTED);
            break;
        }
        break;
    case 2:
        if (self->popup != 0) {
            cUITemplate_MAP_setWidgetUnHiliteColor(self, item, 1);
            break;
        }
        switch (cUITemplate_MAP::mMapState) {
        case 0:
            cUITemplate_MAP_setWidgetUnHiliteColor(self, item, self->peakUnlocked[*(int*)(item + 0x18)]);
            break;
        case 1:
            cUITemplate_MAP_setWidgetUnHiliteColor(self, item, self->goalUnlocked[*(int*)(item + 0x18)]);
            break;
        case 2:
            cUITemplate_MAP_setWidgetUnHiliteColor(self, item, self->eventUnlocked[cUITemplate_MAP_mPeak][cUITemplate_MAP_mSelectedEvent][*(int*)(item + 0x18)]);
            break;
        default:
            ((cUIThing*)item)->setColour(kMAPCOLOR_HIGHLIGHTED);
            break;
        }
        break;
    }
    return 0;
}
