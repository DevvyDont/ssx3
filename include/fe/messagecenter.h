#ifndef FE_MESSAGECENTER_H
#define FE_MESSAGECENTER_H
#pragma interface

// The message center: the messages the other riders, the DJ and the game send in the career, and the FAQ.
// cOVState_MESSAGECENTER lists them, cOVState_ViewPopup shows one. The queue...Message functions send them.
// docs/classes/messagecenter.md has the evidence for the layout and the names.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/ovstate.h"

struct cListNode;
struct cTextureElement;
struct cUIEngine;
struct cUIIcon;
struct cUIMenu;
struct cUIScreen;
struct cUIState;
struct cUIText;
struct cUITextScroll;
struct cUIThing;

// The group type of the FAQ folders (name ours): the message center lists them after the messages, and none is deleted.
enum { kMessageGroupFAQ = 4 };

// The message groups: an index of messageCenter_groupTable and, for the player's career, the flag "sent" (or, for a FAQ
// folder, "open"). Names ours, after what each queue...Message function sends; [R] the numbers of messages are
// initMessageGroups'. The rivals are the three of the peaks' last courses: Mac, Nate and Psymon.
enum eMessageGroup {
    kGROUP_RIVALRACE1 = 1, kGROUP_RIVALRACE2 = 2, kGROUP_RIVALRACE3 = 3,        // a rival's challenge, 6 each: ...
    kGROUP_RIVALJAM1 = 4, kGROUP_RIVALJAM2 = 5, kGROUP_RIVALJAM3 = 6,           // ... 3, and 3 for a player who is them
    kGROUP_FAQ1 = 7,                    // 7 .. 11: the FAQ folders. The first one's flag: the help was seen
    kGROUP_AGGRESSION = 12,             // 12 .. 21: from the character 0 .. 9, who has had enough of the player
    kGROUP_RIVALRACERESULT1 = 22, kGROUP_RIVALRACERESULT2 = 23, kGROUP_RIVALRACERESULT3 = 24,       // 4 each
    kGROUP_RIVALJAMRESULT1 = 25, kGROUP_RIVALJAMRESULT2 = 26, kGROUP_RIVALJAMRESULT3 = 27,
    kGROUP_FORESHADOW1 = 28, kGROUP_FORESHADOW1_SELF = 29,          // somebody talks of a peak's rival, 16 each
    kGROUP_FORESHADOW2 = 30, kGROUP_FORESHADOW2_SELF = 31,
    kGROUP_FORESHADOW3 = 32, kGROUP_FORESHADOW3_SELF = 33,
    kGROUP_PEAKRACE1 = 34, kGROUP_PEAKJAM1 = 35, kGROUP_PEAKRACE2 = 36, // a peak challenge's result, 2 each: lost, won
    kGROUP_PEAKJAM2 = 37, kGROUP_PEAKRACE3 = 38, kGROUP_PEAKJAM3 = 39,
    // No messages, flags only: the result that sendPendingChallengeMessages is to send, and the same won.
    kFLAG_PEAKRACE1 = 40, kFLAG_PEAKRACE1_WON = 41, kFLAG_PEAKJAM1 = 42, kFLAG_PEAKJAM1_WON = 43,
    kFLAG_PEAKRACE2 = 44, kFLAG_PEAKRACE2_WON = 45, kFLAG_PEAKJAM2 = 46, kFLAG_PEAKJAM2_WON = 47,
    kFLAG_PEAKRACE3 = 48, kFLAG_PEAKRACE3_WON = 49, kFLAG_PEAKJAM3 = 50, kFLAG_PEAKJAM3_WON = 51,
    kGROUP_EARNINGS1 = 52, kGROUP_EARNINGS2 = 53,       // enough money for the next peak, 1 message from here on
    kGROUP_TROPHIES1 = 54, kGROUP_TROPHIES2 = 55,       // the same with trophies
    kGROUP_CONQUERED = 56,
    kGROUP_PEAKDONE1 = 57, kGROUP_PEAKDONE2 = 58, kGROUP_PEAKDONE3 = 59,
    kGROUP_MOUNTAINDONE = 60,
    kGROUP_NUM = 61
};

// The messages the code sends by number (an index of messageCenter_messageTable: the first of their groups).
enum eMessage {
    kMESSAGE_RIVALRACE1 = 0, kMESSAGE_RIVALRACE2 = 6, kMESSAGE_RIVALRACE3 = 12,
    kMESSAGE_RIVALJAM1 = 18, kMESSAGE_RIVALJAM2 = 24, kMESSAGE_RIVALJAM3 = 30,
    kMESSAGE_HELP = 37,
    kMESSAGE_RIVALRACERESULT1 = 115, kMESSAGE_RIVALRACERESULT2 = 119, kMESSAGE_RIVALRACERESULT3 = 123,
    kMESSAGE_RIVALJAMRESULT1 = 127, kMESSAGE_RIVALJAMRESULT2 = 131, kMESSAGE_RIVALJAMRESULT3 = 135,
    kMESSAGE_EARNINGS1 = 247, kMESSAGE_EARNINGS2 = 248, kMESSAGE_TROPHIES1 = 249, kMESSAGE_TROPHIES2 = 250,
    kMESSAGE_CONQUERED = 251, kMESSAGE_PEAKDONE1 = 252, kMESSAGE_PEAKDONE2 = 253, kMESSAGE_PEAKDONE3 = 254,
    kMESSAGE_MOUNTAINDONE = 255,
    kMESSAGE_NUM = 256
};

// A rival's messages: of a challenge, three for anybody and three for a player who is the rival; of a result, lost and
// won for each of the two.
enum { kRivalMessages = 3, kRivalSelf = 3 };
enum { kRivalResult_Lost = 0, kRivalResult_Won = 1, kRivalResult_SelfLost = 2, kRivalResult_SelfWon = 3 };

enum { kNoMessage = -1, kNoVariant = 0xFF };

// The message center's data (fe/messagecenter): the static tables messageCenter_groupTable (61 groups) and
// messageCenter_messageTable (256 messages), and the human rider's message list (getMessageList). EA's struct and
// member names are unknown (no On Tour DWARF, no preview accessor): the struct names below are ours (helper structs,
// `s` prefix) and each member is named from its retail use.

// One message group of messageCenter_groupTable (0x14; struct and member names ours).
struct sMessageGroup {
    int type;       // 0x00 [U] runTimedMessageHooks delivers the groups of one type; kMessageGroupFAQ for the FAQ
                    //      folders (countMessageRows / getMessageForRow, cOVState_ViewPopup)
    int start;      // 0x04 [U] the group's first message (messageCenter_messageTable index): initMessageGroups sums the
                    //      counts into it; the queue*Message functions queue start + n
    int count;      // 0x08 [U] its message count (initMessageGroups); pickForeshadowMessage picks from start .. +count
    // The categories whose subject has variants (names ours).
    enum { kRivalResult = 3, kForeshadow = 4, kAggression = 5, kPeakResult = 8 };
    int category;   // 0x0C [U] isMessageInCategory / isMessageGroupInCategory compare it
    int isFolder;   // 0x10 [U] getMessageForRow and cOVState_MESSAGECENTER::fillRow: a folder row (+ / - / > marks)
};
CHECK_OFFSET(sMessageGroup, type, 0x00);
CHECK_OFFSET(sMessageGroup, start, 0x04);
CHECK_OFFSET(sMessageGroup, count, 0x08);
CHECK_OFFSET(sMessageGroup, category, 0x0C);
CHECK_OFFSET(sMessageGroup, isFolder, 0x10);
CHECK_SIZE(sMessageGroup, 0x14);

// One message of messageCenter_messageTable (0x18; struct and member names ours).
struct sMessage {
    char unk_00[0x4];   // 0x00 no access seen
    int groupIndex;     // 0x04 [U] its group in messageCenter_groupTable (removeGroupMessages, the row and popup code)
    enum { kKind_Plain = 0, kKind_Variants = 1 };
    int kind;           // 0x08 [U] 1: the subject has a variant (queueMessage picks one, setSubject / fillRow print
                        //      it); cOVState_ViewPopup::setBody shows the body for 0 and 1
    // A character (kCHAR_*, be/bedbprofile.h) or one of these (names ours).
    enum { kSender_Game = 10, kSender_DJ = 11, kSender_FAQ = 12 };
    int sender;         // 0x0C [U] the sender: pickForeshadowMessage tests it with isSameCharacterId, fillRow /
                        //      fillMessage show getMessageSenderName(sender)
    int subject;        // 0x10 [U] the subject's text id (cUIText::setUnicodeStringByID in setSubject / fillRow)
    int body;           // 0x14 [U] the body's text id (cOVState_ViewPopup::setBody)
};
CHECK_OFFSET(sMessage, groupIndex, 0x04);
CHECK_OFFSET(sMessage, kind, 0x08);
CHECK_OFFSET(sMessage, sender, 0x0C);
CHECK_OFFSET(sMessage, subject, 0x10);
CHECK_OFFSET(sMessage, body, 0x14);
CHECK_SIZE(sMessage, 0x18);

// One entry of the message list (0x8; struct and member names ours).
struct sMessageListEntry {
    int messageId;          // 0x0 [U] the queued message (messageCenter_messageTable index): queueMessage,
                            //     getListMessageId
    unsigned char variant;  // 0x4 [U] its subject variant (queueMessage's flag or pickMessageVariant;
                            //     getListMessageVariant returns it, 0xFF for none)
    char unk_05[0x3];       // 0x5 padding
};
CHECK_SIZE(sMessageListEntry, 0x8);

// The human rider's message list (struct and member names ours): getMessageList returns it (a record inside the rider's
// career data, cBENewPlayerInterface::getRiderMessages).
struct sMessageList {
    enum { kMaxMessages = 25 };
    sMessageListEntry entries[kMaxMessages]; // 0x00 the newest last
    int readMask;                   // 0xC8 [U] bit i set: entry i was read (queueMessage clears the new entry's bit,
                                    //      fillRow shows the unread-mail icon while it is clear)
    unsigned char count;            // 0xCC [U] the number of entries (queueMessage, getMessageCount)
};
CHECK_OFFSET(sMessageList, entries, 0x00);
CHECK_OFFSET(sMessageList, readMask, 0xC8);
CHECK_OFFSET(sMessageList, count, 0xCC);

extern sMessageGroup messageCenter_groupTable[];
extern sMessage messageCenter_messageTable[];
// getMessageList takes a parameter it never reads: callers pass one (cOVState_MESSAGECENTER::fillRow its this) or none.
sMessageList* getMessageList() __asm__("getMessageList");
sMessageList* getMessageList(void*) __asm__("getMessageList");

struct cOVState_MESSAGECENTER : public cOVState {
    // (cUIState's miMiscData is how it was opened: kOPEN_*.)
    enum { kNumRows = 8 };
    cUIThing* mpUnreadMail[kNumRows];           // 0x09C "UnreadMail%d", a row each
    cUIIcon* mpFAQIcon[kNumRows];               // 0x0BC "FAQIcon%d": a folder, open or closed, or a question mark
    cUIText* mpFrom[kNumRows];                  // 0x0DC "From%d"; its misc data is the message
    cUIText* mpSubject[kNumRows];               // 0x0FC "Subject%d"
    cUIText* mpNumber[kNumRows];                // 0x11C "Number%d"
    cUIText* mpTotalMessagesLabel;              // 0x13C
    cUIText* mpUnreadMessagesLabel;             // 0x140
    cUIMenu* mpMenu;                            // 0x144 "MenuFroms": the rows, scrolling
    cUIThing* mpNoMessage;                      // 0x148 "NoMessage"; the constructor leaves it unset
    cUIThing* mpButtonSquare;                   // 0x14C with mpButtonText3: delete a message
    cUIThing* mpButtonText3;                    // 0x150
    cUIThing* mpButtonCross;                    // 0x154 with mpButtonText1: view, expand or collapse
    cUIText* mpButtonText1;                     // 0x158
    cUIThing* mpArrowUp;                        // 0x15C shown while there is more above
    cUIThing* mpArrowDown;                      // 0x160 and below
    const cTextureElement* mpFolderElem;        // 0x164
    const cTextureElement* mpMinusFolderElem;   // 0x168
    const cTextureElement* mpQuestionMarkElem;  // 0x16C
    int mbMessageDeleted;                       // 0x170 the last square button deleted one (for the menu's sound)
    int mScrollOffset;                          // 0x174 the first row shown
    int unk_178;                                // 0x178
    cUIScreen* mpMessageScreen;                 // 0x17C "112messagecenter"

    // Methods bound to their retail symbols by asm labels.
    cOVState_MESSAGECENTER(cUIEngine* engine, tOVStateEnum id)
        __asm__("__22cOVState_MESSAGECENTERP9cUIEngine12tOVStateEnum");
    virtual ~cOVState_MESSAGECENTER() {}
    virtual void onCreateScreen();
    virtual void onDestroyScreen();
    virtual void onWidgetCreate(cUIThing* widget);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual void onGainFocus(cUIState*);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int value);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    void updateButtons();
    void updateScrollArrows();
    void showMessageCounts();
    void hideWidget(cUIThing* widget);
    void showWidget(cUIThing* widget);
    void fillRows();
    int getFAQSubjectVariant(int messageIndex);
    void fillRow(int listIndex, int row, int messageIndex, unsigned char variant);
    void setRowSubject(int row, int messageIndex, unsigned char variant);
    void openViewPopup(int messageIndex, int messageNumber);
    void deleteMessage(int listIndex);

    static char* crossButtonWidgetName __asm__("cOVState_MESSAGECENTER_crossButtonWidgetName");
    static char* squareButtonName __asm__("cOVState_MESSAGECENTER_squareButtonName");
    static int expandFoldersFlag __asm__("cOVState_MESSAGECENTER_expandFoldersFlag");
    static int openFlag __asm__("cOVState_MESSAGECENTER_openFlag");
    // The message the overlay is asked to open with; the game opens it with the next tick (main/game.inl).
    enum { kNoRequest = 0xFFFFFFFF };
    static unsigned int openRequest __asm__("cOVState_MESSAGECENTER_openRequest");
    static bool isOpenRequested() { return openRequest != kNoRequest; }
};

CHECK_OFFSET(cOVState_MESSAGECENTER, mpUnreadMail, 0x9C);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpFAQIcon, 0xBC);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpFrom, 0xDC);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpSubject, 0xFC);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpNumber, 0x11C);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpTotalMessagesLabel, 0x13C);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpUnreadMessagesLabel, 0x140);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpMenu, 0x144);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpNoMessage, 0x148);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpButtonSquare, 0x14C);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpButtonText3, 0x150);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpButtonCross, 0x154);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpButtonText1, 0x158);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpArrowUp, 0x15C);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpArrowDown, 0x160);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpFolderElem, 0x164);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpMinusFolderElem, 0x168);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpQuestionMarkElem, 0x16C);
CHECK_OFFSET(cOVState_MESSAGECENTER, mbMessageDeleted, 0x170);
CHECK_OFFSET(cOVState_MESSAGECENTER, mScrollOffset, 0x174);
CHECK_OFFSET(cOVState_MESSAGECENTER, unk_178, 0x178);
CHECK_OFFSET(cOVState_MESSAGECENTER, mpMessageScreen, 0x17C);
CHECK_SIZE(cOVState_MESSAGECENTER, 0x180);
RETAIL_VTABLE_ALIAS("_vt$22cOVState_MESSAGECENTER", "cOVState_MESSAGECENTER_vtbl")

struct cOVState_ViewPopup : public cUIState {
    cUIText* mpNumberLabel;                     // 0x048
    cUIText* mpNumber;                          // 0x04C
    cUIText* mpFrom;                            // 0x050
    cUIText* mpSubject;                         // 0x054
    cUIText* mpMessageLine0;                    // 0x058 the text
    cUIThing* mpButtonSquare;                   // 0x05C with mpDeleteMessage: not for a FAQ message
    cUIThing* mpDeleteMessage;                  // 0x060
    cUIText* mpKeepMessage;                     // 0x064
    int miMessage;                              // 0x068 an index of messageCenter_messageTable
    int miNumber;                               // 0x06C its row, from 1

    // Methods bound to their retail symbols by asm labels.
    cOVState_ViewPopup() : cUIState(0) {}
    cOVState_ViewPopup(cUIEngine* engine, cOVState_MESSAGECENTER* owner, int message, int number)
        __asm__("__18cOVState_ViewPopupP9cUIEngineP22cOVState_MESSAGECENTERii");
    virtual ~cOVState_ViewPopup() {}
    virtual void onCreateScreen();
    virtual bool onGainTransition(bool on);
    virtual void onWidgetCreate(cUIThing* widget);
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int);
    void fillMessage();
    void setSubject(int messageIndex);
    void setVariantSubject(int messageIndex);
    void setBody(int messageIndex);
    void showNextMessage();
    unsigned char getSubjectVariant(int messageIndex);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual bool onLoseTransition();
    virtual void onUpdate() __asm__("cOVState_ViewPopup_onUpdate__FPv");
};

CHECK_OFFSET(cOVState_ViewPopup, mpNumberLabel, 0x48);
CHECK_OFFSET(cOVState_ViewPopup, mpNumber, 0x4C);
CHECK_OFFSET(cOVState_ViewPopup, mpFrom, 0x50);
CHECK_OFFSET(cOVState_ViewPopup, mpSubject, 0x54);
CHECK_OFFSET(cOVState_ViewPopup, mpMessageLine0, 0x58);
CHECK_OFFSET(cOVState_ViewPopup, mpButtonSquare, 0x5C);
CHECK_OFFSET(cOVState_ViewPopup, mpDeleteMessage, 0x60);
CHECK_OFFSET(cOVState_ViewPopup, mpKeepMessage, 0x64);
CHECK_OFFSET(cOVState_ViewPopup, miMessage, 0x68);
CHECK_OFFSET(cOVState_ViewPopup, miNumber, 0x6C);
CHECK_SIZE(cOVState_ViewPopup, 0x70);
RETAIL_VTABLE_ALIAS("_vt$18cOVState_ViewPopup", "cOVState_ViewPopup_vtbl")

extern "C" void trimAndRestoreTextScroll(cUITextScroll* list, int keep, unsigned int sel, int total, int pos,
                                         int selIndex, int scrollToEnd, int trim);

// How the message center was opened (cUIState's miMiscData; names ours): by the help, or by the player.
enum { kOPEN_HELPAGAIN = 0, kOPEN_HELP = 1, kOPEN_LIST = 2 };

// How many texts the subject of a message with variants has (kT_MSGSubject...0 on; names ours).
enum {
    kNumRivalResultVariants = 10, kNumAggressionVariants = 11, kNumForeshadowVariants = 10, kNumPeakResultVariants = 4
};

extern int messageCenter_groupsInitFlag;
extern int messageCenter_timedMessageTick;

extern "C" bool isMessageFlagSet(int group);
extern "C" bool isMessageInCategory(int category, int i);
extern "C" bool isSameCharacterId(int x, int y);
extern "C" int countMessageRows(int type, int all);
extern "C" int countUnreadMessages();
extern "C" int findMessage(int id);
extern "C" int findUnreadMessage(int* out);
extern "C" int getAggressionGroup(int x);
extern "C" int getListMessageId(int idx);
extern "C" int getMessageForRow(int type, int idx, int mode);
extern "C" int getMessagePositionInCategory(int idx);
extern "C" int getMessageSenderName(int kind);
extern "C" int getNextMessageInGroup(int i);
extern "C" unsigned char getListMessageVariant(int idx);
extern "C" unsigned char getMessageRow(int id);
extern "C" unsigned char pickMessageVariant(int i);
extern "C" void flagForeshadowGroups(int which);
extern "C" void initMessageGroups();
extern "C" void queueAggressionMessage(int charID, int level);
extern "C" void queueEarningsMessages(int rider, int amt);
extern "C" void queueForeshadowMessage(int which);
extern "C" void queueMessage(int id, unsigned char flag);
extern "C" void queueMountainCompletedMessage();
extern "C" void queueMountainConqueredMessage();
extern "C" void queuePeakCompletedMessage(int which);
extern "C" void queuePointsChallengeMessage(int which, int flag);
extern "C" void queueRivalChallengeMessages();
extern "C" void queueRivalPointsResultMessage(int locationID, int raceResult);
extern "C" void queueRivalResultMessage(int gameEvent, int locationID, int raceResult);
extern "C" void queueRivalTimeResultMessage(int locationID, int raceResult);
extern "C" bool canOpenMessageCenter(unsigned int titleId, unsigned int msgId);
extern "C" void requestMessageCenter(unsigned int titleId, unsigned int msgId);
extern "C" void queueTimeChallengeMessage(int which, int flag);
extern "C" void queueTrophyMessages(int player);
extern "C" void removeGroupMessages(int type);
extern "C" void removeMessage(int id);
extern "C" void removeMessageAt(int idx);
extern "C" void runTimedMessageHooks(int type);
extern "C" void sendPendingChallengeMessages();
extern "C" void setMessageFlag(int flagIndex, int enabled);
extern "C" void updateTimedMessages();
// (The parameter is never read, and the callers leave it out.)
unsigned char getMessageCount(void*) __asm__("getMessageCount__FPv");
unsigned char getMessageCount() __asm__("getMessageCount__FPv");
void func_001E1548(int group) __asm__("func_001E1548__FPv");

#endif /* FE_MESSAGECENTER_H */
