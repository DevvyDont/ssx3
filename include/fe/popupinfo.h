#ifndef FE_POPUPINFO_H
#define FE_POPUPINFO_H
#pragma interface

// cPopupInfo: the description of one cScreenPopup (type, message, title, entry-box texts, up to 5 option names and
// confirmations, layer offset, the id reported back to the owner, layout flags). Every cScreenPopup embeds one at
// 0xBC (`info`, fe/screenpopup.h; getPopupInfo cScreenPopup_getPopupInfo returns it); the online states fill it after
// cFEStateNet's createPopup (cFEStateNet::createPopup) and show the popup with cFEStateNet::showPopup.
//
// Size 0xCC: the members end at 0xC8 and the vptr follows (retail _vt$10cPopupInfo cPopupInfo_vtbl, 1 slot: the destructor
// _$_10cPopupInfo), as fe/screenpopup.h records; cScreenPopup's next member starts at 0x188 = 0xBC + 0xCC.
// Methods (retail fe/fepopup 0x1C55F8-0x1C58D0; EA's source: all_in_one_fe.cpp in On Tour):
//   cPopupInfo::cPopupInfo cPopupInfo() (stores the vptr, calls clear), cPopupInfo::clear clear(), _$_10cPopupInfo ~cPopupInfo(),
//   cPopupInfo::setPopupOptionNames/cPopupInfo::setPopupOptionNames1/cPopupInfo::setPopupOptionNames2 setPopupOptionNames(int, const char* / const unsigned short* /
//   unsigned int) (eType 2/1/3), cPopupInfo::setPopupOptionNames3 setPopupOptionNames(int, const tPopupElement*),
//   cPopupInfo::getPopupOptionNames getPopupOptionNames(int), cPopupInfo::setPopupConfirmation/cPopupInfo::setPopupConfirmation1/cPopupInfo::setPopupConfirmation2 setPopupConfirmation(int,
//   const char* / const unsigned short* / unsigned int, int iDefault) (eType 2/1/3), cPopupInfo::clearPopupConfirmation
//   clearPopupConfirmation(int), cPopupInfo::setPopupConfirmation3 setPopupConfirmation(int, const tConfirmElement*), cPopupInfo::getPopupConfirmation
//   getPopupConfirmation(int). The other accessors (setPopupType, setPopupMessage ...) are inlined at every call site.
//
// A real C++ class (`#pragma interface`; the equate binds g++'s _vt$10cPopupInfo to cPopupInfo_vtbl). Member names
// and order are EA's, from SSX On Tour's DWARF (class cPopupInfo, size
// 0xC4: its bools are 1 byte; retail's are words, so the members after mbPassUpdate sit at different offsets there).
// Evidence tags:
//   [P] the July 2003 preview's inline accessors (setPopupMessage..setPopupPostPending sw 4..0x50, getLayerOffset lw
//       0x90, getMiscData lw 0x94, getPassUpdate lw 0x98, getOffset/setOffset 0x9C, getReceivePrevCommand lw 0xA8,
//       getDefaultOption lw 0xAC, getPopupType lw 0x0); tools/layout_xlate.py measures no shift up to 0xA4;
//   [R] retail clear (cPopupInfo::clear): memsets every tPopupElement / tConfirmElement, stores 0 to 0x0, 0x90, 0x94, 0x98,
//       0xB0, 0xB4, 0xB8, 0xC0, 1 to 0xA8 and 0xBC, -1 to 0xAC and t3vect_Zero to 0x9C (not 0xC4); the constructor
//       and destructor store the vptr at 0xC8;
//   [U] how retail code uses the field: cScreenPopup's initScreenPopup/FillOptions copy them (fe/screenpopup.h's
//       comments: info + 0x90/0xA8/0xAC/0xB0/0xB8/0xBC/0xC0/0xC4), the online states store them;
//   [O] On Tour's member order and types.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/memman.h"              // __builtin_delete (the destructor's delete)

// EA's popup enums (On Tour, names and values). [O] enum ePopupType: cPopupInfo::meType / cScreenPopup::meType, the
// number of option buttons (-1 a text-entry popup); [U] cScreenPopup::initScreenPopup / handleEntryBox test
// ePopupType_EntryBox, cScreenPopup::onWidgetEvent ignores option picks for ePopupType_NoButton.
enum ePopupType {
    ePopupType_EntryBox = -1,
    ePopupType_NoButton = 0,
    ePopupType_1Option = 1,
    ePopupType_2Option = 2,
    ePopupType_3Option = 3,
    ePopupType_4Option = 4,
    ePopupType_5Option = 5
};

// [O] enum ePopupStringType: tPopupElement::eType; [U] cScreenPopup::setTextString1 / setTextString2 / getStringSize
// read the union as a unicode string, an ASCII string or a localisation hash id (GetHashValue32) by it.
enum ePopupStringType {
    ePopupStringType_Invalid = 0,
    ePopupStringType_Unicode = 1,
    ePopupStringType_Ascii = 2,
    ePopupStringType_ID = 3
};

// [O] enum ePopupBackground: cPopupInfo::meBackgroundType / cScreenPopup::meBackgroundType; [U]
// cScreenPopup::setupBackgroundType shows the widgets of one style, and cScreenPopup::onGainTransition grows the frame
// of the blue one (ePopupBackground_Blue) frame by frame.
enum ePopupBackground {
    ePopupBackground_Online = 0,
    ePopupBackground_Blue = 1,
    ePopupBackground_Black = 2
};

// tPopupElement (On Tour: size 0x8): a string given as unicode (eType 1), ascii (2) or a localisation hash id (3);
// 0 = none (ePopupStringType). The preview's setters store eType and the union in one go (setPopupMessage(PCUs) li 1).
struct tPopupElement {
    int eType;                      // 0x0 [O] ePopupStringType (Invalid 0, Unicode 1, Ascii 2, ID 3); [P] the setters
    union {                         // 0x4 [O] an anonymous union in On Tour (member names not kept); named after
        const unsigned short* pustr; //     On Tour's setter parameters (pustrMessage, pszOptionNames, uiOptionNames)
        const char* psz;
        unsigned int ui;
    };

    void setAscii(const char* text) { psz = text; eType = ePopupStringType_Ascii; }
    void setID(unsigned int id) { ui = id; eType = ePopupStringType_ID; }
};

CHECK_OFFSET(tPopupElement, eType, 0x0);
CHECK_OFFSET(tPopupElement, pustr, 0x4);
CHECK_SIZE(tPopupElement, 0x8);

// One option's confirmation request (On Tour: tConfirmElement, 0xC bytes: a tPopupElement base + iDefaultOption).
// The base's eType: [R] setPopupConfirmation stores 1/2/3, clearPopupConfirmation (cPopupInfo::clearPopupConfirmation)
// 0; [U] non-zero = ask for confirmation. Its union: [R] setPopupConfirmation stores the string / id.
struct tConfirmElement : tPopupElement {
    int iDefaultOption;             // 0x8 [O]; [R] setPopupConfirmation's iDefault; [U] copied to the confirmation
                                    //     popup's default option
};

CHECK_OFFSET(tConfirmElement, eType, 0x0);
CHECK_OFFSET(tConfirmElement, pustr, 0x4);
CHECK_OFFSET(tConfirmElement, iDefaultOption, 0x8);
CHECK_SIZE(tConfirmElement, 0xC);

struct cPopupInfo {
    enum { kMaxOptions = 5 };

    int meType;                     // 0x000 [O] ePopupType (EntryBox -1, NoButton 0, 1..5 options); [P] getPopupType/
                                    //       setPopupType lw/sw 0x0; [R] clear stores 0; [U] cScreenPopup::meType
    tPopupElement mtMessage;        // 0x004 [O]; [P] setPopupMessage (eType 0x4, value 0x8), getPopupMessage = this + 4
    tPopupElement mtTitle;          // 0x00C [O]; [P] setPopupTitle 0xC/0x10
    tPopupElement mtEntryBoxTitle;  // 0x014 [O]; [P] setPopupEntryBoxTitle 0x14/0x18
    tPopupElement mtEntryBoxInitial; // 0x01C [O]; [P] setPopupEntryBoxInitial 0x1C/0x20
    tPopupElement mtOptionNames[5]; // 0x024 [O]; [R] setPopupOptionNames cPopupInfo::setPopupOptionNames.. (0x24 + 8 * i), clear
    tPopupElement mtPostPending;    // 0x04C [O]; [P] setPopupPostPending 0x4C/0x50
    tConfirmElement mtConfirmation[5]; // 0x054 [O]; [R] setPopupConfirmation cPopupInfo::setPopupConfirmation.. (0x54 + 0xC * i), clear
    int miLayerOffset;              // 0x090 [O]; [P] getLayerOffset/setLayerOffset lw/sw 0x90; [R] clear 0
    int miMiscData;                 // 0x094 [O]; [P] getMiscData/setMiscData lw/sw 0x94; [R] clear 0; [U] the online
                                    //       states store the popup's message id (0x806..0x83E), seen again in onPopupEvent
    int mbPassUpdate;               // 0x098 [O] (On Tour: bool); [P] getPassUpdate/setPassUpdate lw/sw 0x98; [R] clear 0
    t3Vector mvOffset;              // 0x09C [O]; [P] getOffset/setOffset 0x9C..0xA4; [R] clear copies t3vect_Zero
    int mbReceivePrev;              // 0x0A8 [O] (bool); [P] getReceivePrevCommand/setReceivePrevCommand lw/sw 0xA8;
                                    //       [R] clear 1
    int miDefaultOption;            // 0x0AC [O]; [P] getDefaultOption/setDefaultOption lw/sw 0xAC; [R] clear -1
    float mfMinSize;                // 0x0B0 [O]; [R] clear stores 0 (sw $0); [U] cScreenPopup::mfMinSize copies it
    int mbDeferEventsFlag;          // 0x0B4 [O] (bool); [R] clear 0; [U] cFEStateNet::showDisconnectPopup and other online states set 1
    int mbCenterOptions;            // 0x0B8 [O] (bool); [R] clear 0; [U] cScreenPopup::mbCenterOptions copies it
    int mbCenterText;               // 0x0BC [O] (bool); [R] clear 1; [U] createPopup (cFEStateNet::createPopup) stores 0;
                                    //       cScreenPopup::mbCenterText copies it
    int meBackgroundType;           // 0x0C0 [O] ePopupBackground (Online 0, Blue 1, Black 2); [R] clear 0;
                                    //       [U] cScreenPopup::meBackgroundType copies it
    int miMaxChars;                 // 0x0C4 [O]; [U] cScreenPopup::miMaxChars copies it (not touched by clear)
    //   the vptr 0x0C8 [R] _vt$10cPopupInfo cPopupInfo_vtbl, stored by the ctor and the dtor

    cPopupInfo();
    virtual ~cPopupInfo();          // 1 (_$_10cPopupInfo)
    void clear();
    void setPopupType(ePopupType popupType) { meType = popupType; }
    int getPopupType() { return meType; }
    tPopupElement* getPopupOptionNames(int iEntryNum);
    void clearPopupConfirmation(int iEntryNum);
    tConfirmElement* getPopupConfirmation(int iEntryNum);
    void setMiscData(int miscData) { miMiscData = miscData; }
    int getMiscData() { return (miMiscData); }
    void setPassUpdate(bool passUpdate) { mbPassUpdate = passUpdate; }
    int getPassUpdate() { return (mbPassUpdate); }
    void setDefaultOption(int defaultOption) { miDefaultOption = defaultOption; }
    int getDefaultOption() { return (miDefaultOption); }
    void setReceivePrevCommand(bool receivePrev) { mbReceivePrev = receivePrev; }
    int getReceivePrevCommand() { return (mbReceivePrev); }
    void setLayerOffset(int layerOffset) { miLayerOffset = layerOffset; }
    int getLayerOffset() { return (miLayerOffset); }
    void setBackgroundType(ePopupBackground backgroundType) { meBackgroundType = backgroundType; }
    int getBackgroundType() { return (meBackgroundType); }
    void setMaxCharacters(int maxChars) { miMaxChars = maxChars; }
    int getMaxCharacters() { return (miMaxChars); }
    void setMinBackgroundSize(float fparg0) { mfMinSize = fparg0; }
    float getMinBackgroundSize() { return (mfMinSize); }
    void setUseCenterAlignedOptions(int centerOptions) { mbCenterOptions = centerOptions; }
    int getUseCenterAlignedOptions() { return (mbCenterOptions); }
    void setUseCenterAlignedText(int centerText) { mbCenterText = centerText; }
    int getUseCenterAlignedText() { return (mbCenterText); }
    void setDeferEventsFlag(int deferEvents) { mbDeferEventsFlag = deferEvents; }
    int getDeferEventsFlag() { return (mbDeferEventsFlag); }
    void setPopupOptionNames(int index, const char* value);
    void setPopupOptionNames1(int option, const unsigned short* unicodeName);
    void setPopupOptionNames2(int option, unsigned int nameId);
    void setPopupOptionNames3(int i, const tPopupElement* src);
    void setPopupConfirmation(int i, const char* value, int extra);
    void setPopupConfirmation1(int index, const unsigned short* value, int extra);
    void setPopupConfirmation2(int index, int value, int extra);
    void setPopupConfirmation3(int i, const tConfirmElement* src);
    void setPopupMessage(unsigned int message)
    {
        mtMessage.ui = message;
        mtMessage.eType = 2;
    }
    void setPopupMessage1(unsigned int message)
    {
        mtMessage.ui = message;
        mtMessage.eType = 1;
    }
    void setPopupMessage2(unsigned int messageId)
    {
        mtMessage.ui = messageId;
        mtMessage.eType = 3;
    }
    void setPopupMessage3(const tPopupElement* src) { mtMessage = *src; }
    void setPopupTitle(unsigned int title)
    {
        mtTitle.ui = title;
        mtTitle.eType = 2;
    }
    void setPopupTitle1(unsigned int title)
    {
        mtTitle.ui = title;
        mtTitle.eType = 1;
    }
    void setPopupTitle2(unsigned int titleId)
    {
        mtTitle.ui = titleId;
        mtTitle.eType = 3;
    }
    void setPopupTitle3(const tPopupElement* src) { mtTitle = *src; }
    void setPopupEntryBoxTitle(unsigned int entryBoxTitle)
    {
        mtEntryBoxTitle.ui = entryBoxTitle;
        mtEntryBoxTitle.eType = 2;
    }
    void setPopupEntryBoxTitle1(unsigned int entryBoxTitle)
    {
        mtEntryBoxTitle.ui = entryBoxTitle;
        mtEntryBoxTitle.eType = 1;
    }
    void setPopupEntryBoxTitle2(unsigned int entryBoxTitleId)
    {
        mtEntryBoxTitle.ui = entryBoxTitleId;
        mtEntryBoxTitle.eType = 3;
    }
    void setPopupEntryBoxTitle3(const tPopupElement* src) { mtEntryBoxTitle = *src; }
    void setPopupEntryBoxInitial(unsigned int entryBoxInitial)
    {
        mtEntryBoxInitial.ui = entryBoxInitial;
        mtEntryBoxInitial.eType = 2;
    }
    void setPopupEntryBoxInitial1(unsigned int entryBoxInitial)
    {
        mtEntryBoxInitial.ui = entryBoxInitial;
        mtEntryBoxInitial.eType = 1;
    }
    void setPopupEntryBoxInitial2(unsigned int entryBoxInitialId)
    {
        mtEntryBoxInitial.ui = entryBoxInitialId;
        mtEntryBoxInitial.eType = 3;
    }
    void setPopupEntryBoxInitial3(const tPopupElement* src) { mtEntryBoxInitial = *src; }
    void setPopupPostPending(unsigned int postPending)
    {
        mtPostPending.ui = postPending;
        mtPostPending.eType = 2;
    }
    void setPopupPostPending1(unsigned int postPending)
    {
        mtPostPending.ui = postPending;
        mtPostPending.eType = 1;
    }
    void setPopupPostPending2(unsigned int postPendingId)
    {
        mtPostPending.ui = postPendingId;
        mtPostPending.eType = 3;
    }
    void setPopupPostPending3(const tPopupElement* src) { mtPostPending = *src; }
    void setOffset(t3Vector offset) { mvOffset = offset; }
    t3Vector getOffset() __asm__("cPopupInfo_getOffset");
    tPopupElement* getPopupMessage() __asm__("cPopupInfo_getPopupMessage");
    tPopupElement* getPopupTitle() __asm__("cPopupInfo_getPopupTitle");
    tPopupElement* getPopupEntryBoxTitle() __asm__("cPopupInfo_getPopupEntryBoxTitle");
    tPopupElement* getPopupEntryBoxInitial() __asm__("cPopupInfo_getPopupEntryBoxInitial");
    tPopupElement* getPopupPostPending() __asm__("cPopupInfo_getPopupPostPending");
};

inline t3Vector cPopupInfo::getOffset() { return mvOffset; }
inline tPopupElement* cPopupInfo::getPopupMessage() { return &mtMessage; }
inline tPopupElement* cPopupInfo::getPopupTitle() { return &mtTitle; }
inline tPopupElement* cPopupInfo::getPopupEntryBoxTitle() { return &mtEntryBoxTitle; }
inline tPopupElement* cPopupInfo::getPopupEntryBoxInitial() { return &mtEntryBoxInitial; }
inline tPopupElement* cPopupInfo::getPopupPostPending() { return &mtPostPending; }

CHECK_OFFSET(cPopupInfo, meType, 0x000);
CHECK_OFFSET(cPopupInfo, mtMessage, 0x004);
CHECK_OFFSET(cPopupInfo, mtTitle, 0x00C);
CHECK_OFFSET(cPopupInfo, mtEntryBoxTitle, 0x014);
CHECK_OFFSET(cPopupInfo, mtEntryBoxInitial, 0x01C);
CHECK_OFFSET(cPopupInfo, mtOptionNames, 0x024);
CHECK_OFFSET(cPopupInfo, mtPostPending, 0x04C);
CHECK_OFFSET(cPopupInfo, mtConfirmation, 0x054);
CHECK_OFFSET(cPopupInfo, miLayerOffset, 0x090);
CHECK_OFFSET(cPopupInfo, miMiscData, 0x094);
CHECK_OFFSET(cPopupInfo, mbPassUpdate, 0x098);
CHECK_OFFSET(cPopupInfo, mvOffset, 0x09C);
CHECK_OFFSET(cPopupInfo, mbReceivePrev, 0x0A8);
CHECK_OFFSET(cPopupInfo, miDefaultOption, 0x0AC);
CHECK_OFFSET(cPopupInfo, mfMinSize, 0x0B0);
CHECK_OFFSET(cPopupInfo, mbDeferEventsFlag, 0x0B4);
CHECK_OFFSET(cPopupInfo, mbCenterOptions, 0x0B8);
CHECK_OFFSET(cPopupInfo, mbCenterText, 0x0BC);
CHECK_OFFSET(cPopupInfo, meBackgroundType, 0x0C0);
CHECK_OFFSET(cPopupInfo, miMaxChars, 0x0C4);
CHECK_SIZE(cPopupInfo, 0xCC);
RETAIL_VTABLE_ALIAS("_vt$10cPopupInfo", "cPopupInfo_vtbl")

#endif /* FE_POPUPINFO_H */
