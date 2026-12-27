#include "common.h"
#include "fakematch.h"
#include "libc.h"
#include "pc_hook.h"
#include "units.h"
#include "minmax.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/bedbprofile.h"
#include "be/beintecon.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "be/belocationid.h"
#include "be/bepeakid.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/messagecenter.h"
#include "fe/ovstatemanager.h"
#include "input/padcache.h"
#include "input/ps2pad.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/pausestate.h"
#include "replay/replay.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiinput.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "ui/uitext.h"
#include "util/locale.h"
#include "util/string16.h"

// The messages belong to the career: none while a replay runs.
static inline bool isReplaying()
{
    return SSXApp->getGame()->getReplay()->isPlayback();
}

//100%
INCLUDE_ASM("fe/messagecenter", initMessageGroups);
#ifdef SKIP_ASM
#include "fakematch.h"
#include "ui/uitext.h"

// How many messages each group has, and so where each starts in messageCenter_messageTable.
// FAKEMATCH: statement order (each run of equal counts is written with its first entry last, and the
// zero and one entries of the tail interleaved, so sched1 reproduces retail's store order) plus five
// FM_OPAQUE(n) after n = 1 (delays the ones by five cycles so d[52] issues after d[46]); plain form 99.82%
// (natural index order: 99.02%).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" void initMessageGroups()
{
    sMessageGroup* groupTable = messageCenter_groupTable;
    int i;
    int n;

    n = 6;
    groupTable[2].count = n;
    groupTable[3].count = n;
    groupTable[4].count = n;
    groupTable[5].count = n;
    groupTable[6].count = n;
    groupTable[1].count = n;
    groupTable[0].count = 0;
    n = 11;
    groupTable[7].count = n;
    n = 17;
    groupTable[8].count = n;
    n = 7;
    groupTable[9].count = n;
    n = 6;
    groupTable[10].count = n;
    n = 8;
    groupTable[11].count = n;
    n = 3;
    groupTable[13].count = n;
    groupTable[14].count = n;
    groupTable[15].count = n;
    groupTable[16].count = n;
    groupTable[17].count = n;
    groupTable[18].count = n;
    groupTable[19].count = n;
    groupTable[20].count = n;
    groupTable[21].count = n;
    groupTable[12].count = n;
    n = 4;
    groupTable[23].count = n;
    groupTable[24].count = n;
    groupTable[25].count = n;
    groupTable[26].count = n;
    groupTable[27].count = n;
    groupTable[22].count = n;
    n = 16;
    groupTable[28].count = n;
    groupTable[29].count = n;
    groupTable[30].count = n;
    groupTable[31].count = n;
    groupTable[32].count = n;
    groupTable[33].count = n;
    groupTable[40].count = 0;
    n = 2;
    groupTable[35].count = n;
    groupTable[36].count = n;
    groupTable[37].count = n;
    groupTable[38].count = n;
    groupTable[39].count = n;
    groupTable[34].count = n;
    groupTable[41].count = 0;
    groupTable[42].count = 0;
    groupTable[43].count = 0;
    groupTable[44].count = 0;
    groupTable[45].count = 0;
    groupTable[46].count = 0;
    groupTable[47].count = 0;
    n = 1;
    FM_OPAQUE(n);
    FM_OPAQUE(n);
    FM_OPAQUE(n);
    FM_OPAQUE(n);
    FM_OPAQUE(n);
    groupTable[53].count = n;
    groupTable[48].count = 0;
    groupTable[54].count = n;
    groupTable[49].count = 0;
    groupTable[55].count = n;
    groupTable[50].count = 0;
    groupTable[56].count = n;
    groupTable[51].count = 0;
    groupTable[57].count = n;
    groupTable[0].start = 0;
    groupTable[58].count = n;
    groupTable[59].count = n;
    groupTable[60].count = n;
    groupTable[52].count = n;
    for (i = 1; i < kGROUP_NUM; i++) {
        messageCenter_groupTable[i].start =
            messageCenter_groupTable[i - 1].start + messageCenter_groupTable[i - 1].count;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", func_001E1450);
#ifdef SKIP_ASM
extern "C" void func_001E1450()
{
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", updateTimedMessages);
#ifdef SKIP_ASM
// Once a tick. (runTimedMessageHooks does nothing in retail: no message comes by the clock.)
extern "C" void updateTimedMessages()
{
    enum { kHookTicks = 600 };
    if (cOVState_MESSAGECENTER::openFlag == 0) {
        if (messageCenter_groupsInitFlag == 0) {
            messageCenter_groupsInitFlag = 1;
            initMessageGroups();
        }
        int tick = cAppMan_TheAppMan->Tick;
        if (tick - messageCenter_timedMessageTick > kHookTicks) {
            runTimedMessageHooks(1);
            messageCenter_timedMessageTick = tick;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", runTimedMessageHooks);
#ifdef SKIP_ASM
extern "C" void runTimedMessageHooks(int type)
{
    for (int i = 0; i < kGROUP_NUM; i++) {
        if (isMessageFlagSet(i) == 0) {
            int groupType = messageCenter_groupTable[i].type;
            if (groupType == type || groupType == 5) {
                func_001E1548(i);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", func_001E1548__FPv);
#ifdef SKIP_ASM
void func_001E1548(int)
{
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueRivalChallengeMessages);
#ifdef SKIP_ASM
// A peak's rival writes as soon as the player may race them, one after another.
extern "C" void queueRivalChallengeMessages()
{
    if (!isReplaying()) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        int character = player->getRiderCharID(player->getHumanRider(false));
        if (isMessageFlagSet(kGROUP_RIVALRACE1) == 0) {
            if (player->isRivalEventLocked(0, character, kPEAK_1, 1) == 0
                && player->hasPlayedEvent(0, kLOCATION_ABC1, kGAMEEVENT_RIVALTIME) == 0) {
                setMessageFlag(kGROUP_RIVALRACE1, 1);
                if (character != kCHAR_MAC) {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALRACE1, 0);
                } else {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALRACE1 + kRivalSelf, 0);
                }
            }
        } else if (isMessageFlagSet(kGROUP_RIVALRACE2) == 0) {
            if (player->isRivalEventLocked(0, character, kPEAK_2, 1) == 0
                && player->hasPlayedEvent(0, kLOCATION_DBC2, kGAMEEVENT_RIVALTIME) == 0) {
                setMessageFlag(kGROUP_RIVALRACE2, 1);
                if (character != kCHAR_NATE) {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALRACE2, 0);
                } else {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALRACE2 + kRivalSelf, 0);
                }
            }
        } else if (isMessageFlagSet(kGROUP_RIVALRACE3) == 0) {
            if (player->isRivalEventLocked(0, character, kPEAK_3, 1) == 0
                && player->hasPlayedEvent(0, kLOCATION_EBC3, kGAMEEVENT_RIVALTIME) == 0) {
                setMessageFlag(kGROUP_RIVALRACE3, 1);
                if (character != kCHAR_PSYMON) {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALRACE3, 0);
                } else {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALRACE3 + kRivalSelf, 0);
                }
            }
        }
        if (isMessageFlagSet(kGROUP_RIVALJAM1) == 0) {
            if (player->isRivalEventLocked(0, character, kPEAK_1, 0) == 0
                && player->hasPlayedEvent(0, kLOCATION_ABC1, kGAMEEVENT_RIVALPOINTS) == 0) {
                setMessageFlag(kGROUP_RIVALJAM1, 1);
                if (character != kCHAR_MAC) {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALJAM1, 0);
                } else {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALJAM1 + kRivalSelf, 0);
                }
            }
        } else if (isMessageFlagSet(kGROUP_RIVALJAM2) == 0) {
            if (player->isRivalEventLocked(0, character, kPEAK_2, 0) == 0
                && player->hasPlayedEvent(0, kLOCATION_DBC2, kGAMEEVENT_RIVALPOINTS) == 0) {
                setMessageFlag(kGROUP_RIVALJAM2, 1);
                if (character != kCHAR_NATE) {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALJAM2, 0);
                } else {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALJAM2 + kRivalSelf, 0);
                }
            }
        } else if (isMessageFlagSet(kGROUP_RIVALJAM3) == 0) {
            if (player->isRivalEventLocked(0, character, kPEAK_3, 0) == 0
                && player->hasPlayedEvent(0, kLOCATION_EBC3, kGAMEEVENT_RIVALPOINTS) == 0) {
                setMessageFlag(kGROUP_RIVALJAM3, 1);
                if (character != kCHAR_PSYMON) {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALJAM3, 0);
                } else {
                    queueMessage(BXrand() % kRivalMessages + kMESSAGE_RIVALJAM3 + kRivalSelf, 0);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", isSameCharacterId);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" bool isSameCharacterId(int sender, int character)
{
    switch (sender) {
    case kCHAR_MOBY:
        return character == kCHAR_MOBY;
    case kCHAR_KAORI:
        return character == kCHAR_KAORI;
    case kCHAR_ALLEGRA:
        return character == kCHAR_ALLEGRA;
    case kCHAR_MAC:
        return character == kCHAR_MAC;
    case kCHAR_ZOE:
        return character == kCHAR_ZOE;
    case kCHAR_GRIFF:
        return character == kCHAR_GRIFF;
    case kCHAR_ELISE:
        return character == kCHAR_ELISE;
    case kCHAR_NATE:
        return character == kCHAR_NATE;
    case kCHAR_PSYMON:
        return character == kCHAR_PSYMON;
    case kCHAR_VIGGO:
        return character == kCHAR_VIGGO;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", pickForeshadowMessage);
#ifdef SKIP_ASM
// One of the group's messages that is not in the list yet and not from the player's own character.
extern "C" int pickForeshadowMessage(sMessageGroup* group, int character)
{
    int* messages = (int*)operator_new(group->count * sizeof(int), "AddForeshadowMessage", 0x100, 0);
    int numMessages = 0;
    for (int i = group->start; i < group->count + group->start; i++) {
        if (!isSameCharacterId(messageCenter_messageTable[i].sender, character) && findMessage(i) == kNoMessage) {
            messages[numMessages++] = i;
        }
    }
    if (numMessages == 0)
        return kMESSAGE_NUM;    // (and leaks the list)
    int message = messages[BXrand() % numMessages];
    if (messages != 0)
        cMemMan_free(messages);
    return message;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueForeshadowMessage);
#ifdef SKIP_ASM
// Somebody warns the player of the peak's rival.
extern "C" void queueForeshadowMessage(int peak)
{
    if (!isReplaying()) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        int character = player->getRiderCharID(player->getHumanRider(false));
        int message;
        sMessageGroup* group;
        switch (peak) {
        case kPEAK_1:
            if (isMessageFlagSet(kGROUP_FORESHADOW1) != 0) {
                break;
            }
            if (isMessageFlagSet(kGROUP_FORESHADOW1_SELF) != 0) {
                break;
            }
            if (character != kCHAR_MAC) {
                sMessageGroup* groups = messageCenter_groupTable;
                group = &groups[kGROUP_FORESHADOW1];
            } else {
                sMessageGroup* groups = messageCenter_groupTable;
                group = &groups[kGROUP_FORESHADOW1_SELF];
            }
            message = pickForeshadowMessage(group, character);
            if (message != kMESSAGE_NUM) {
                queueMessage(message, 0);
            }
            break;
        case kPEAK_2:
            if (isMessageFlagSet(kGROUP_FORESHADOW2) != 0) {
                break;
            }
            if (isMessageFlagSet(kGROUP_FORESHADOW2_SELF) != 0) {
                break;
            }
            if (character != kCHAR_NATE) {
                sMessageGroup* groups = messageCenter_groupTable;
                group = &groups[kGROUP_FORESHADOW2];
            } else {
                sMessageGroup* groups = messageCenter_groupTable;
                group = &groups[kGROUP_FORESHADOW2_SELF];
            }
            message = pickForeshadowMessage(group, character);
            if (message != kMESSAGE_NUM) {
                queueMessage(message, 0);
            }
            break;
        case kPEAK_3:
            if (isMessageFlagSet(kGROUP_FORESHADOW3) != 0) {
                break;
            }
            if (isMessageFlagSet(kGROUP_FORESHADOW3_SELF) != 0) {
                break;
            }
            if (character != kCHAR_PSYMON) {
                sMessageGroup* groups = messageCenter_groupTable;
                group = &groups[kGROUP_FORESHADOW3];
            } else {
                sMessageGroup* groups = messageCenter_groupTable;
                group = &groups[kGROUP_FORESHADOW3_SELF];
            }
            message = pickForeshadowMessage(group, character);
            if (message != kMESSAGE_NUM) {
                queueMessage(message, 0);
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setChallengeMessagePending);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Notes a peak challenge's result; the message goes out later (sendPendingChallengeMessages).
extern "C" void setChallengeMessagePending(int, int gameEvent, int bWon)
{
    if (isReplaying())
        return;
    int flag = 0;
    switch (gameEvent) {
    case kGAMEEVENT_TIME_PEAK1:
        flag = isMessageFlagSet(kGROUP_PEAKRACE1) == 0 ? kFLAG_PEAKRACE1 : 0;
        break;
    case kGAMEEVENT_TIME_PEAK2:
        flag = isMessageFlagSet(kGROUP_PEAKRACE2) == 0 ? kFLAG_PEAKRACE2 : 0;
        break;
    case kGAMEEVENT_TIME_PEAK3:
        flag = isMessageFlagSet(kGROUP_PEAKRACE3) == 0 ? kFLAG_PEAKRACE3 : 0;
        break;
    case kGAMEEVENT_POINTS_PEAK1:
        flag = isMessageFlagSet(kGROUP_PEAKJAM1) == 0 ? kFLAG_PEAKJAM1 : 0;
        break;
    case kGAMEEVENT_POINTS_PEAK2:
        flag = isMessageFlagSet(kGROUP_PEAKJAM2) == 0 ? kFLAG_PEAKJAM2 : 0;
        break;
    case kGAMEEVENT_POINTS_PEAK3:
        flag = isMessageFlagSet(kGROUP_PEAKJAM3) == 0 ? kFLAG_PEAKJAM3 : 0;
        break;
    }
    if (flag != 0) {
        if (bWon != 0)
            flag++;
        setMessageFlag(flag, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", sendPendingChallengeMessages);
#ifdef SKIP_ASM
extern "C" void sendPendingChallengeMessages()
{
    if (!isReplaying()) {
        if (isMessageFlagSet(kFLAG_PEAKRACE1) != 0) {
            queueTimeChallengeMessage(kPEAK_1, 0);
            setMessageFlag(kFLAG_PEAKRACE1, 0);
        } else if (isMessageFlagSet(kFLAG_PEAKRACE1_WON) != 0) {
            queueTimeChallengeMessage(kPEAK_1, 1);
            setMessageFlag(kFLAG_PEAKRACE1_WON, 0);
        }
        if (isMessageFlagSet(kFLAG_PEAKRACE2) != 0) {
            queueTimeChallengeMessage(kPEAK_2, 0);
            setMessageFlag(kFLAG_PEAKRACE2, 0);
        } else if (isMessageFlagSet(kFLAG_PEAKRACE2_WON) != 0) {
            queueTimeChallengeMessage(kPEAK_2, 1);
            setMessageFlag(kFLAG_PEAKRACE2_WON, 0);
        }
        if (isMessageFlagSet(kFLAG_PEAKRACE3) != 0) {
            queueTimeChallengeMessage(kPEAK_3, 0);
            setMessageFlag(kFLAG_PEAKRACE3, 0);
        } else if (isMessageFlagSet(kFLAG_PEAKRACE3_WON) != 0) {
            queueTimeChallengeMessage(kPEAK_3, 1);
            setMessageFlag(kFLAG_PEAKRACE3_WON, 0);
        }
        if (isMessageFlagSet(kFLAG_PEAKJAM1) != 0) {
            queuePointsChallengeMessage(kPEAK_1, 0);
            setMessageFlag(kFLAG_PEAKJAM1, 0);
        } else if (isMessageFlagSet(kFLAG_PEAKJAM1_WON) != 0) {
            queuePointsChallengeMessage(kPEAK_1, 1);
            setMessageFlag(kFLAG_PEAKJAM1_WON, 0);
        }
        if (isMessageFlagSet(kFLAG_PEAKJAM2) != 0) {
            queuePointsChallengeMessage(kPEAK_2, 0);
            setMessageFlag(kFLAG_PEAKJAM2, 0);
        } else if (isMessageFlagSet(kFLAG_PEAKJAM2_WON) != 0) {
            queuePointsChallengeMessage(kPEAK_2, 1);
            setMessageFlag(kFLAG_PEAKJAM2_WON, 0);
        }
        if (isMessageFlagSet(kFLAG_PEAKJAM3) != 0) {
            queuePointsChallengeMessage(kPEAK_3, 0);
            setMessageFlag(kFLAG_PEAKJAM3, 0);
        } else if (isMessageFlagSet(kFLAG_PEAKJAM3_WON) != 0) {
            queuePointsChallengeMessage(kPEAK_3, 1);
            setMessageFlag(kFLAG_PEAKJAM3_WON, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queuePointsChallengeMessage);
#ifdef SKIP_ASM
extern "C" void queuePointsChallengeMessage(int peak, int bWon)
{
    if (!isReplaying()) {
        switch (peak) {
        case kPEAK_1:
            if (isMessageFlagSet(kGROUP_PEAKJAM1) == 0) {
                sMessageGroup* groups = messageCenter_groupTable;
                if (bWon) {
                    setMessageFlag(kGROUP_PEAKJAM1, 1);
                    queueMessage(groups[kGROUP_PEAKJAM1].start + 1, 0);
                } else {
                    queueMessage(groups[kGROUP_PEAKJAM1].start, 0);
                }
            }
            break;
        case kPEAK_2:
            if (isMessageFlagSet(kGROUP_PEAKJAM2) == 0) {
                sMessageGroup* groups = messageCenter_groupTable;
                if (bWon) {
                    setMessageFlag(kGROUP_PEAKJAM2, 1);
                    queueMessage(groups[kGROUP_PEAKJAM2].start + 1, 0);
                } else {
                    queueMessage(groups[kGROUP_PEAKJAM2].start, 0);
                }
            }
            break;
        case kPEAK_3:
            if (isMessageFlagSet(kGROUP_PEAKJAM3) == 0) {
                sMessageGroup* groups = messageCenter_groupTable;
                if (bWon) {
                    setMessageFlag(kGROUP_PEAKJAM3, 1);
                    queueMessage(groups[kGROUP_PEAKJAM3].start + 1, 0);
                } else {
                    queueMessage(groups[kGROUP_PEAKJAM3].start, 0);
                }
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueTimeChallengeMessage);
#ifdef SKIP_ASM
extern "C" void queueTimeChallengeMessage(int peak, int bWon)
{
    if (!isReplaying()) {
        switch (peak) {
        case kPEAK_1:
            if (isMessageFlagSet(kGROUP_PEAKRACE1) == 0) {
                sMessageGroup* groups = messageCenter_groupTable;
                if (bWon) {
                    setMessageFlag(kGROUP_PEAKRACE1, 1);
                    queueMessage(groups[kGROUP_PEAKRACE1].start + 1, 0);
                } else {
                    queueMessage(groups[kGROUP_PEAKRACE1].start, 0);
                }
            }
            break;
        case kPEAK_2:
            if (isMessageFlagSet(kGROUP_PEAKRACE2) == 0) {
                sMessageGroup* groups = messageCenter_groupTable;
                if (bWon) {
                    setMessageFlag(kGROUP_PEAKRACE2, 1);
                    queueMessage(groups[kGROUP_PEAKRACE2].start + 1, 0);
                } else {
                    queueMessage(groups[kGROUP_PEAKRACE2].start, 0);
                }
            }
            break;
        case kPEAK_3:
            if (isMessageFlagSet(kGROUP_PEAKRACE3) == 0) {
                sMessageGroup* groups = messageCenter_groupTable;
                if (bWon) {
                    setMessageFlag(kGROUP_PEAKRACE3, 1);
                    queueMessage(groups[kGROUP_PEAKRACE3].start + 1, 0);
                } else {
                    queueMessage(groups[kGROUP_PEAKRACE3].start, 0);
                }
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", flagForeshadowGroups);
#ifdef SKIP_ASM
// The peak's rival is beaten: no more warnings.
extern "C" void flagForeshadowGroups(int peak)
{
    if (!isReplaying()) {
        switch (peak) {
        case kPEAK_1:
            setMessageFlag(kGROUP_FORESHADOW1, 1);
            setMessageFlag(kGROUP_FORESHADOW1_SELF, 1);
            break;
        case kPEAK_2:
            setMessageFlag(kGROUP_FORESHADOW2, 1);
            setMessageFlag(kGROUP_FORESHADOW2_SELF, 1);
            break;
        case kPEAK_3:
            setMessageFlag(kGROUP_FORESHADOW3, 1);
            setMessageFlag(kGROUP_FORESHADOW3_SELF, 1);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queuePeakCompletedMessage);
#ifdef SKIP_ASM
extern "C" void queuePeakCompletedMessage(int peak)
{
    if (!isReplaying()) {
        switch (peak) {
        case kPEAK_1:
            if (isMessageFlagSet(kGROUP_PEAKDONE1) == 0) {
                setMessageFlag(kGROUP_PEAKDONE1, 1);
                queueMessage(kMESSAGE_PEAKDONE1, 0);
            }
            break;
        case kPEAK_2:
            if (isMessageFlagSet(kGROUP_PEAKDONE2) == 0) {
                setMessageFlag(kGROUP_PEAKDONE1, 1);    // (retail's slip: this one can come again)
                queueMessage(kMESSAGE_PEAKDONE2, 0);
            }
            break;
        case kPEAK_3:
            if (isMessageFlagSet(kGROUP_PEAKDONE3) == 0) {
                setMessageFlag(kGROUP_PEAKDONE3, 1);
                queueMessage(kMESSAGE_PEAKDONE3, 0);
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueMountainCompletedMessage);
#ifdef SKIP_ASM
extern "C" void queueMountainCompletedMessage()
{
    if (!isReplaying() && isMessageFlagSet(kGROUP_MOUNTAINDONE) == 0) {
        setMessageFlag(kGROUP_MOUNTAINDONE, 1);
        queueMessage(kMESSAGE_MOUNTAINDONE, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueMountainConqueredMessage);
#ifdef SKIP_ASM
extern "C" void queueMountainConqueredMessage()
{
    if (!isReplaying() && isMessageFlagSet(kGROUP_CONQUERED) == 0) {
        setMessageFlag(kGROUP_CONQUERED, 1);
        queueMessage(kMESSAGE_CONQUERED, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueRivalResultMessage);
#ifdef SKIP_ASM
extern "C" void queueRivalResultMessage(int gameEvent, int locationID, int raceResult)
{
    if (!isReplaying()) {
        switch (gameEvent) {
        case kGAMEEVENT_RIVALTIME:
            queueRivalTimeResultMessage(locationID, raceResult);
            break;
        case kGAMEEVENT_RIVALPOINTS:
            queueRivalPointsResultMessage(locationID, raceResult);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueRivalTimeResultMessage);
#ifdef SKIP_ASM
// The rival answers for the race; their challenge and older answers go. Once beaten, they write no more.
extern "C" void queueRivalTimeResultMessage(int locationID, int place)
{
    if (!isReplaying()) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        int character = player->getRiderCharID(player->getHumanRider(false));
        switch (locationID) {
        case kLOCATION_ABC1:
            if (isMessageFlagSet(kGROUP_RIVALRACERESULT1) != 0) {
                break;
            }
            removeGroupMessages(kGROUP_RIVALRACE1);
            removeGroupMessages(kGROUP_RIVALRACERESULT1);
            if (place == 0) {
                setMessageFlag(kGROUP_RIVALRACERESULT1, 1);
                if (character != kCHAR_MAC) {
                    queueMessage(kMESSAGE_RIVALRACERESULT1 + kRivalResult_Won, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALRACERESULT1 + kRivalResult_SelfWon, 0);
                }
            } else {
                if (character != kCHAR_MAC) {
                    queueMessage(kMESSAGE_RIVALRACERESULT1 + kRivalResult_Lost, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALRACERESULT1 + kRivalResult_SelfLost, 0);
                }
            }
            break;
        case kLOCATION_DBC2:
            if (isMessageFlagSet(kGROUP_RIVALRACERESULT2) != 0) {
                break;
            }
            removeGroupMessages(kGROUP_RIVALRACE2);
            removeGroupMessages(kGROUP_RIVALRACERESULT2);
            if (place == 0) {
                setMessageFlag(kGROUP_RIVALRACERESULT2, 1);
                if (character != kCHAR_NATE) {
                    queueMessage(kMESSAGE_RIVALRACERESULT2 + kRivalResult_Won, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALRACERESULT2 + kRivalResult_SelfWon, 0);
                }
            } else {
                if (character != kCHAR_NATE) {
                    queueMessage(kMESSAGE_RIVALRACERESULT2 + kRivalResult_Lost, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALRACERESULT2 + kRivalResult_SelfLost, 0);
                }
            }
            break;
        case kLOCATION_EBC3:
            if (isMessageFlagSet(kGROUP_RIVALRACERESULT3) != 0) {
                break;
            }
            removeGroupMessages(kGROUP_RIVALRACE3);
            removeGroupMessages(kGROUP_RIVALRACERESULT3);
            if (place == 0) {
                setMessageFlag(kGROUP_RIVALRACERESULT3, 1);
                if (character != kCHAR_PSYMON) {
                    queueMessage(kMESSAGE_RIVALRACERESULT3 + kRivalResult_Won, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALRACERESULT3 + kRivalResult_SelfWon, 0);
                }
            } else {
                if (character != kCHAR_PSYMON) {
                    queueMessage(kMESSAGE_RIVALRACERESULT3 + kRivalResult_Lost, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALRACERESULT3 + kRivalResult_SelfLost, 0);
                }
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueRivalPointsResultMessage);
#ifdef SKIP_ASM
extern "C" void queueRivalPointsResultMessage(int locationID, int place)
{
    if (!isReplaying()) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        int character = player->getRiderCharID(player->getHumanRider(false));
        switch (locationID) {
        case kLOCATION_ABC1:
            if (isMessageFlagSet(kGROUP_RIVALJAMRESULT1) != 0) {
                break;
            }
            removeGroupMessages(kGROUP_RIVALJAM1);
            removeGroupMessages(kGROUP_RIVALJAMRESULT1);
            if (place == 0) {
                setMessageFlag(kGROUP_RIVALJAMRESULT1, 1);
                if (character != kCHAR_MAC) {
                    queueMessage(kMESSAGE_RIVALJAMRESULT1 + kRivalResult_Won, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALJAMRESULT1 + kRivalResult_SelfWon, 0);
                }
            } else {
                if (character != kCHAR_MAC) {
                    queueMessage(kMESSAGE_RIVALJAMRESULT1 + kRivalResult_Lost, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALJAMRESULT1 + kRivalResult_SelfLost, 0);
                }
            }
            break;
        case kLOCATION_DBC2:
            if (isMessageFlagSet(kGROUP_RIVALJAMRESULT2) != 0) {
                break;
            }
            removeGroupMessages(kGROUP_RIVALJAM2);
            removeGroupMessages(kGROUP_RIVALJAMRESULT2);
            if (place == 0) {
                setMessageFlag(kGROUP_RIVALJAMRESULT2, 1);
                if (character != kCHAR_NATE) {
                    queueMessage(kMESSAGE_RIVALJAMRESULT2 + kRivalResult_Won, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALJAMRESULT2 + kRivalResult_SelfWon, 0);
                }
            } else {
                if (character != kCHAR_NATE) {
                    queueMessage(kMESSAGE_RIVALJAMRESULT2 + kRivalResult_Lost, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALJAMRESULT2 + kRivalResult_SelfLost, 0);
                }
            }
            break;
        case kLOCATION_EBC3:
            if (isMessageFlagSet(kGROUP_RIVALJAMRESULT3) != 0) {
                break;
            }
            removeGroupMessages(kGROUP_RIVALJAM3);
            removeGroupMessages(kGROUP_RIVALJAMRESULT3);
            if (place == 0) {
                setMessageFlag(kGROUP_RIVALJAMRESULT3, 1);
                if (character != kCHAR_PSYMON) {
                    queueMessage(kMESSAGE_RIVALJAMRESULT3 + kRivalResult_Won, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALJAMRESULT3 + kRivalResult_SelfWon, 0);
                }
            } else {
                if (character != kCHAR_PSYMON) {
                    queueMessage(kMESSAGE_RIVALJAMRESULT3 + kRivalResult_Lost, 0);
                } else {
                    queueMessage(kMESSAGE_RIVALJAMRESULT3 + kRivalResult_SelfLost, 0);
                }
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueAggressionMessage);
#ifdef SKIP_ASM
// A character whom the player has hit too often says so, once, until they have calmed down.
extern "C" void queueAggressionMessage(int character, int level)
{
    if (isReplaying())
        return;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    if (player->getRiderCharID(player->getHumanRider(false)) == character)
        return;
    int groupIndex = getAggressionGroup(character);
    sMessageGroup* group = &messageCenter_groupTable[groupIndex];
    PC_HOOK(career_rand, 0, 1); // PC: an online career's message pick: its stream (pc/ctm)
    if (isMessageFlagSet(groupIndex)) {
        if (level < 5)
            setMessageFlag(groupIndex, 0);
    } else if ((int)((BXrand() & 7) + 15) < level) {
        queueMessage(group->start + BXrand() % group->count, 0);
        setMessageFlag(groupIndex, 1);
    }
    PC_HOOK(career_rand, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getAggressionGroup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int getAggressionGroup(int character)
{
    switch (character) {
    case kCHAR_MOBY:
        return kGROUP_AGGRESSION;
    case kCHAR_KAORI:
        return kGROUP_AGGRESSION + 1;
    case kCHAR_ALLEGRA:
        return kGROUP_AGGRESSION + 2;
    case kCHAR_MAC:
        return kGROUP_AGGRESSION + 3;
    case kCHAR_ZOE:
        return kGROUP_AGGRESSION + 4;
    case kCHAR_GRIFF:
        return kGROUP_AGGRESSION + 5;
    case kCHAR_ELISE:
        return kGROUP_AGGRESSION + 6;
    case kCHAR_NATE:
        return kGROUP_AGGRESSION + 7;
    case kCHAR_PSYMON:
        return kGROUP_AGGRESSION + 8;
    case kCHAR_VIGGO:
        return kGROUP_AGGRESSION + 9;
    case kCHAR_NUM:
    default:
        return kGROUP_NUM;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", countMessageRows);
#ifdef SKIP_ASM
// How many rows the groups of a type take: a closed folder takes one, unless bExpanded.
extern "C" int countMessageRows(int type, int bExpanded)
{
    int numRows = 0;
    for (int i = 0; i < kGROUP_NUM; i++) {
        sMessageGroup* group = &messageCenter_groupTable[i];
        if (group->type == type) {
            if (bExpanded != 0 || (group->isFolder != 0 && isMessageFlagSet(i) != 0)) {
                numRows += group->count;
            } else {
                numRows += 1;
            }
        }
    }
    return numRows;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageGroupCount);
#ifdef SKIP_ASM
extern "C" int getMessageGroupCount(int groupIndex)
{
    return messageCenter_groupTable[groupIndex].count;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageForRow);
#ifdef SKIP_ASM
// The message in a row of the type's groups. bFolders: closed folders take one row.
extern "C" int getMessageForRow(int type, int row, int bFolders)
{
    int firstRow = 0;
    int message = kNoMessage;
    for (int i = 0; i < kGROUP_NUM; i++) {
        sMessageGroup* group = &messageCenter_groupTable[i];
        if (group->type == type) {
            int nextRow;
            if (bFolders == 0 || group->isFolder == 0 || isMessageFlagSet(i) != 0) {
                nextRow = group->count;
            } else {
                nextRow = 1;
            }
            nextRow += firstRow;
            if (row < nextRow) {
                message = group->start + (row - firstRow);
                goto done;    // (break is laid out otherwise)
            }
            firstRow = nextRow;
        }
    }
done:
    return message;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", isMessageInCategory);
#ifdef SKIP_ASM
extern "C" bool isMessageInCategory(int category, int messageIndex)
{
    sMessage* message = &messageCenter_messageTable[messageIndex];
    sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
    return group->category == category;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", isMessageGroupInCategory);
#ifdef SKIP_ASM
extern "C" bool isMessageGroupInCategory(int category, int groupIndex)
{
    sMessageGroup* group = &messageCenter_groupTable[groupIndex];
    return group->category == category;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessagePositionInCategory);
#ifdef SKIP_ASM
// Which one of its category's messages it is, from 0.
extern "C" int getMessagePositionInCategory(int messageIndex)
{
    sMessage* message = &messageCenter_messageTable[messageIndex];
    sMessageGroup* messageGroup = &messageCenter_groupTable[message->groupIndex];
    int position = 0;
    int i = 0;
    while (i <= messageIndex) {
        sMessage* first = &messageCenter_messageTable[i];
        sMessageGroup* group = &messageCenter_groupTable[first->groupIndex];
        int start = group->start;
        int count = group->count;
        if (start + count - 1 < messageIndex) {
            if (group->category == messageGroup->category)
                position += count;
            i += count;
        } else {
            if (group->category == messageGroup->category)
                position += messageIndex - start + 1;
            break;
        }
    }
    return position - 1;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getGroupMessageIndex);
#ifdef SKIP_ASM
extern "C" int getGroupMessageIndex(int groupIndex, int i)
{
    return messageCenter_groupTable[groupIndex].start + i;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageSenderName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The name's text id.
extern "C" int getMessageSenderName(int sender)
{
    switch ((unsigned int)sender) {
    case kCHAR_MOBY:
        return GetHashValue32("kT_CHARMoby");
    case kCHAR_KAORI:
        return GetHashValue32("kT_CHARKaori");
    case kCHAR_ALLEGRA:
        return GetHashValue32("kT_CHARAllegra");
    case kCHAR_MAC:
        return GetHashValue32("kT_CHARMac");
    case kCHAR_ZOE:
        return GetHashValue32("kT_CHARZoe");
    case kCHAR_GRIFF:
        return GetHashValue32("kT_CHARGriff");
    case kCHAR_ELISE:
        return GetHashValue32("kT_CHARElise");
    case kCHAR_NATE:
        return GetHashValue32("kT_CHARNate");
    case kCHAR_PSYMON:
        return GetHashValue32("kT_CHARPsymon");
    case kCHAR_VIGGO:
        return GetHashValue32("kT_CHARViggo");
    case sMessage::kSender_Game:
        return GetHashValue32("kT_CMNGameTitle");
    case sMessage::kSender_DJ:
        return GetHashValue32("kT_CMNDJAtomica");
    case sMessage::kSender_FAQ:
        return GetHashValue32("kT_FAQFolder");
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueMessage);
#ifdef SKIP_ASM
// Puts a message at the end of the player's list (the oldest one goes when it is full) and has the HUD say so.
extern "C" void queueMessage(int message, unsigned char variant)
{
    sMessageList* list = getMessageList();
    if (list->count == sMessageList::kMaxMessages)
        removeMessageAt(0);
    PC_HOOK(career_rand, 0, 1); // PC: an online career's message variant: its stream (pc/ctm)
    if (messageCenter_messageTable[message].kind == sMessage::kKind_Variants)
        variant = pickMessageVariant(message);
    PC_HOOK(career_rand, 0, 0);
    list->entries[list->count].messageId = message;
    list->entries[list->count].variant = variant;
    list->readMask &= ~(1 << list->count);
    cUIEngine* engine = SSXApp->getGame()->getUI();
    if (engine != 0) {
        cUIState* hud = engine->mStateStack.findState(GetHashValue32("hud"));
        if (hud != 0) {
            hud->handleEvent(8, 0);
        }
    }
    list->count++;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", pickMessageVariant);
#ifdef SKIP_ASM
extern "C" unsigned char pickMessageVariant(int message)
{
    unsigned char variant = kNoVariant;
    if (isMessageInCategory(sMessageGroup::kRivalResult, message)) {
        variant = BXrand() % kNumRivalResultVariants;
    } else if (isMessageInCategory(sMessageGroup::kAggression, message)) {
        variant = BXrand() % kNumAggressionVariants;
    } else if (isMessageInCategory(sMessageGroup::kPeakResult, message)) {
        variant = BXrand() % kNumPeakResultVariants;
    } else if (isMessageInCategory(sMessageGroup::kForeshadow, message)) {
        variant = BXrand() % kNumForeshadowVariants;
    }
    return variant;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", removeMessageAt);
#ifdef SKIP_ASM
extern "C" void removeMessageAt(int index)
{
    sMessageList* list = getMessageList();
    for (int i = index; i < list->count - 1; i++) {
        list->entries[i] = list->entries[i + 1];
        int nextBit = 1 << (i + 1);
        if (list->readMask & nextBit) {
            list->readMask |= 1 << i;
        } else {
            list->readMask &= ~(1 << i);
        }
    }
    list->count--;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", removeMessage);
#ifdef SKIP_ASM
extern "C" void removeMessage(int message)
{
    sMessageList* list = getMessageList();
    for (int i = 0; i < list->count; i++) {
        if (message == list->entries[i].messageId) {
            removeMessageAt(i);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", removeGroupMessages);
#ifdef SKIP_ASM
// (Counts up to the list's own shrinking count, so after a removal the last entries can go unseen.)
extern "C" void removeGroupMessages(int groupIndex)
{
    int numSeen = 0;
    int i = 0;
    sMessageList* list = getMessageList();
    for (; numSeen < list->count; numSeen++) {
        sMessage* message = &messageCenter_messageTable[list->entries[i].messageId];
        if (groupIndex == message->groupIndex) {
            removeMessageAt(i);
        } else {
            i++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", findMessage);
#ifdef SKIP_ASM
// Its place in the list, or kNoMessage.
extern "C" int findMessage(int message)
{
    sMessageList* list = getMessageList();
    for (int i = 0; i < list->count; i++) {
        if (message == list->entries[i].messageId) {
            return i;
        }
    }
    return kNoMessage;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageCount__FPv);
#ifdef SKIP_ASM
unsigned char getMessageCount(void*)
{
    return getMessageList()->count;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", countUnreadMessages);
#ifdef SKIP_ASM
extern "C" int countUnreadMessages()
{
    sMessageList* list = getMessageList();
    int numUnread = 0;
    for (int i = 0; i < list->count; i++) {
        int bit = 1 << i;
        if (!(list->readMask & bit)) {
            numUnread++;
        }
    }
    return numUnread;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", findUnreadMessage);
#ifdef SKIP_ASM
// The first unread message; *index gets its place in the list.
extern "C" int findUnreadMessage(int* index)
{
    sMessageList* list = getMessageList();
    for (int i = 0; i < list->count; i++) {
        int bit = 1 << i;
        if (!(list->readMask & bit)) {
            *index = i;
            return getListMessageId(i);
        }
    }
    return kNoMessage;
}
#endif
//100%
INCLUDE_ASM("fe/messagecenter", getNextMessageInGroup);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" int getNextMessageInGroup(int messageIndex)
{
    sMessage* message = &messageCenter_messageTable[messageIndex];
    int nextIndex = messageIndex + 1;
    sMessage* next = &messageCenter_messageTable[nextIndex];
    if (next->groupIndex == message->groupIndex)
        return nextIndex;
    return kNoMessage;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", requestMessageCenter);
#ifdef SKIP_ASM
// A world script's: opens the message center at its help, in the career only. The message the script names is not read.
extern "C" void requestMessageCenter(unsigned int titleId, unsigned int msgId)
{
    if (PC_HOOK_HANDLED(freeroam_mission, -1)) // PC: no message center in a multi-rider free ride (pc/net)
        return;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
        cOVState_MESSAGECENTER::openRequest = 0;
        ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->setHelpDone(0, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", canOpenMessageCenter);
#ifdef SKIP_ASM
extern "C" bool canOpenMessageCenter(unsigned int titleId, unsigned int msgId)
{
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (newRace->getGamePath() != kGAMEPATH_WORLDCIRCUIT) {
        return false;
    }
    if (newRace->getGameEvent() == kGAMEEVENT_TIME_PEAK1 || newRace->getGameEvent() == kGAMEEVENT_POINTS_PEAK1) {
        return false;
    }
    return ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getHelpDone(0) == 0;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageListEntry);
#ifdef SKIP_ASM
extern "C" sMessageListEntry* getMessageListEntry(int index)
{
    return &getMessageList()->entries[index];
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getListMessageId);
#ifdef SKIP_ASM
extern "C" int getListMessageId(int index)
{
    return getMessageList()->entries[index].messageId;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getListMessageVariant);
#ifdef SKIP_ASM
extern "C" unsigned char getListMessageVariant(int index)
{
    return getMessageList()->entries[index].variant;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageRow);
#ifdef SKIP_ASM
// The message center's row of a message: the player's messages, the newest first, then the FAQ.
extern "C" unsigned char getMessageRow(int message)
{
    if (cOVState_MESSAGECENTER::expandFoldersFlag != 0) {
        return message;
    }
    int numFAQRows = countMessageRows(kMessageGroupFAQ, 0);
    int numMessages = getMessageCount();
    for (int row = 0; row < numFAQRows + numMessages; row++) {
        int number = row + 1;
        int index = numMessages - number;
        if (index >= 0) {
            if (getListMessageId(index) == message) {
                return row;
            }
        } else if (index + numFAQRows >= 0) {
            if (getMessageForRow(kMessageGroupFAQ, ~index, 1) == message) {
                return row;
            }
        }
    }
    return 0xFF;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueEarningsMessages);
#ifdef SKIP_ASM
// The next peak is still locked, and with these earnings the player reaches its price.
extern "C" void queueEarningsMessages(int player, int amount)
{
    if (player == 0) {
        cBEEconInterface* economy = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
        cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
        cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        if (players->isPeakLocked1(0, kPEAK_2)) {
            if ((unsigned int)(economy->getTotalMoneyEarned1(0) + amount) >= (unsigned int)reward->getEarningsTarget(0)
                && isMessageFlagSet(kGROUP_EARNINGS1) == 0) {
                setMessageFlag(kGROUP_EARNINGS1, 1);
                queueMessage(kMESSAGE_EARNINGS1, 0);
            }
        }
        if (players->isPeakLocked1(player, kPEAK_3)) {
            if ((unsigned int)(economy->getTotalMoneyEarned1(player) + amount)
                        >= (unsigned int)reward->getEarningsTarget(1)
                && isMessageFlagSet(kGROUP_EARNINGS2) == 0) {
                setMessageFlag(kGROUP_EARNINGS2, 1);
                queueMessage(kMESSAGE_EARNINGS2, 0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueTrophyMessages);
#ifdef SKIP_ASM
extern "C" void queueTrophyMessages(int player)
{
    if (player == 0) {
        cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
        cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        int character = players->getRiderCharID(players->getHumanRider(false));
        if (players->isPeakLocked1(player, kPEAK_2)) {
            if (reward->isTrophyOwned(player, character, kPEAK_1, 2) && isMessageFlagSet(kGROUP_TROPHIES1) == 0) {
                setMessageFlag(kGROUP_TROPHIES1, 1);
                queueMessage(kMESSAGE_TROPHIES1, 0);
            }
        }
        if (players->isPeakLocked1(player, kPEAK_3)) {
            if (reward->isTrophyOwned(player, character, kPEAK_2, 2) && isMessageFlagSet(kGROUP_TROPHIES2) == 0) {
                setMessageFlag(kGROUP_TROPHIES2, 1);
                queueMessage(kMESSAGE_TROPHIES2, 0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageList);
#ifdef SKIP_ASM
sMessageList* getMessageList(void*)
{
    return (sMessageList*)((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getRiderMessages(0);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", isMessageFlagSet);
#ifdef SKIP_ASM
extern "C" bool isMessageFlagSet(int group)
{
    return ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getMessageGroupFlag(0, group) != 0;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setMessageFlag);
#ifdef SKIP_ASM
extern "C" void setMessageFlag(int group, int enabled)
{
    ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->setMessageGroupFlag(0, group, enabled);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", vibratePad);
#ifdef SKIP_ASM
// x drives the large motor from about 20 on, y the small one from 70 on; both fade in.
extern "C" void vibratePad(int padIndex, float x, float y)
{
    signed char pad = padIndex;
    float large = x * 0.91333336f - 18.518518f;
    float strength = 0.0f;
    if (large >= 0.0f) {
        strength = large;
    }
    y = y * 0.9916667f;
    cPadDevice* device = 0;
    if (PadCache != 0) {
        device = PadCache->PadDevices[pad];
    }
    if (device->numActuators() == cPadDevice::kDualShockActuators) {
        device->setActuator(0, MaxOf(MaxOf((y - 0.5f) * 0.01f, (strength - 2.0f) / kph2cps(35.0f)), 0.0f));
        device->setActuator(1, MaxOf(MaxOf((y - 70.0f) * 0.00625f, (strength - 100.0f) / 5000.0f), 0.0f));
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", __22cOVState_MESSAGECENTERP9cUIEngine12tOVStateEnum);
#ifdef SKIP_ASM
cOVState_MESSAGECENTER::cOVState_MESSAGECENTER(cUIEngine* engine, tOVStateEnum id) : cOVState(engine, id)
{
    for (int i = 0; i < kNumRows; i++) {
        mpUnreadMail[i] = 0;
        mpFAQIcon[i] = 0;
        mpFrom[i] = 0;
        mpSubject[i] = 0;
        mpNumber[i] = 0;
    }
    mpTotalMessagesLabel = 0;
    mpUnreadMessagesLabel = 0;
    mpMenu = 0;
    mpButtonSquare = 0;
    mpButtonText3 = 0;
    mpButtonCross = 0;
    mpButtonText1 = 0;
    mpArrowUp = 0;
    mpArrowDown = 0;
    mpFolderElem = getEngine()->getElement(GetHashValue32("folder"));
    mpMinusFolderElem = getEngine()->getElement(GetHashValue32("minus folder"));
    mpQuestionMarkElem = getEngine()->getElement(GetHashValue32("questmark"));
    if (isOpenRequested()) {
        if (isMessageFlagSet(kGROUP_FAQ1) != 0)
            miMiscData = kOPEN_HELPAGAIN;
        else
            miMiscData = kOPEN_HELP;
        setMessageFlag(kGROUP_FAQ1, 1);
    } else {
        miMiscData = kOPEN_LIST;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onCreateScreen__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::onCreateScreen()
{
    mpMessageScreen = getEngine()->addScreenByHashName(this, GetHashValue32("112messagecenter"), 0);
    if (mpMessageScreen != 0) {
        mpMessageScreen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    if (getMiscData() == kOPEN_HELPAGAIN || getMiscData() == kOPEN_HELP) {
        cOVStateManager::addPDATemplate();
    }
    mScrollOffset = 0;
    int numRows = getMessageCount();
    numRows += countMessageRows(kMessageGroupFAQ, 1);
    mpMenu->setScrollableMenu((unsigned char)numRows);
    fillRows();
    showMessageCounts();
    updateButtons();
    updateScrollArrows();
    openFlag = 1;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onDestroyScreen__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
// The first FAQ folder is left closed after the first help.
void cOVState_MESSAGECENTER::onDestroyScreen()
{
    int openMode = miMiscData;
    if (openMode == kOPEN_HELP) {
        setMessageFlag(kGROUP_FAQ1, 0);
        cOVStateManager::removePDATemplate();
        cPauseState::pop();
    } else if (openMode == kOPEN_HELPAGAIN) {
        setMessageFlag(kGROUP_FAQ1, 1);
        cOVStateManager::removePDATemplate();
        cPauseState::pop();
    }
    cOVState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetCreate__22cOVState_MESSAGECENTERP8cUIThing);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::onWidgetCreate(cUIThing* widget)
{
    char name[32];
    int hash = widget->getHashName();
    if (hash == GetHashValue32(squareButtonName))
        mpButtonSquare = widget;
    else if (hash == GetHashValue32("btext3"))
        mpButtonText3 = widget;
    if (hash == GetHashValue32(crossButtonWidgetName)) {
        mpButtonCross = widget;
        return;
    }
    if (hash == GetHashValue32("btext1")) {
        mpButtonText1 = (cUIText*)widget;
        return;
    }
    if (hash == GetHashValue32("TotalMessagesLabel")) {
        mpTotalMessagesLabel = (cUIText*)widget;
        return;
    }
    if (hash == GetHashValue32("UnreadMessagesLabel")) {
        mpUnreadMessagesLabel = (cUIText*)widget;
        return;
    }
    if (hash == GetHashValue32("MessageView")) {
        widget->setVisible(false);
        return;
    }
    if (hash == GetHashValue32("MenuFroms")) {
        mpMenu = (cUIMenu*)widget;
        return;
    }
    if (hash == GetHashValue32("arr_down")) {
        mpArrowDown = widget;
        return;
    }
    if (hash == GetHashValue32("arr_up")) {
        mpArrowUp = widget;
        return;
    }
    if (hash == GetHashValue32("NoMessage")) {
        mpNoMessage = widget;
        widget->setVisible(false);
        return;
    }
    for (int i = 0; i < kNumRows; i++) {
        sprintf(name, "UnreadMail%d", i);
        if (hash == GetHashValue32(name)) {
            mpUnreadMail[i] = widget;
            break;
        }
        sprintf(name, "FAQIcon%d", i);
        if (hash == GetHashValue32(name)) {
            mpFAQIcon[i] = (cUIIcon*)widget;
            return;
        }
        sprintf(name, "From%d", i);
        if (hash == GetHashValue32(name)) {
            mpFrom[i] = (cUIText*)widget;
            return;
        }
        sprintf(name, "Subject%d", i);
        if (hash == GetHashValue32(name)) {
            mpSubject[i] = (cUIText*)widget;
            ((cUIText*)widget)->setEllipses(true);
            return;
        }
        sprintf(name, "Number%d", i);
        if (hash == GetHashValue32(name)) {
            mpNumber[i] = (cUIText*)widget;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onGainFocus__22cOVState_MESSAGECENTERP8cUIState);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::onGainFocus(cUIState*)
{
    if (getMiscData() == kOPEN_HELPAGAIN || getMiscData() == kOPEN_HELP) {
        mpMenu->setSelectedByIndex(getMessageRow(kMESSAGE_HELP));
        mpMenu->setFocus(true);
        openViewPopup(kMESSAGE_HELP, -1);
    } else {
        mpMenu->setFocus(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetEvent__22cOVState_MESSAGECENTERP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget == 0) {
        return;
    }
    sMessageList* list = getMessageList();
    int numFAQRows = countMessageRows(kMessageGroupFAQ, 1);
    int numMessages = getMessageCount();
    switch (event) {
    case kONNEXT:
        if (numFAQRows + numMessages > 0) {
            int row = mpMenu->mScrollItemCurrent;
            int listIndex = numMessages - row - 1;
            if (listIndex >= 0) {
                int messageIndex = getListMessageId(listIndex);
                list->readMask |= 1 << listIndex;
                openViewPopup(messageIndex, row + 1);
            } else if (listIndex + numFAQRows >= 0) {
                int messageIndex = widget->mMiscData;
                sMessage* message = &messageCenter_messageTable[messageIndex];
                sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
                if (group->isFolder != 0 && messageIndex == group->start) {
                    setMessageFlag(message->groupIndex, !isMessageFlagSet(message->groupIndex));
                    fillRows();
                    updateScrollArrows();
                    updateButtons();
                } else {
                    openViewPopup(messageIndex, row + 1);
                }
            }
        }
        break;
    case kONOPTION:
        mbMessageDeleted = 0;
        if (numMessages > 0) {
            int listIndex = numMessages - mpMenu->mScrollItemCurrent - 1;
            if (listIndex >= 0) {
                deleteMessage(listIndex);
                mbMessageDeleted = 1;
            }
            updateButtons();
        }
        break;
    case kONPREV: {
        int outFrame = mpMessageScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (outFrame != cUIScreen::kNoFrame) {
            mpMessageScreen->playFrame(outFrame, 1);
        }
        getEngine()->mStateStack.pop(1);
        openFlag = 0;
        break;
    }
    case kONGAINFOCUS:
        for (int i = 0; i < kNumRows; i++) {
            mpSubject[i]->setCached(false);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", updateButtons__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
// A message can be read and deleted, a FAQ folder opened and closed.
void cOVState_MESSAGECENTER::updateButtons()
{
    int row = mpMenu->mScrollItemCurrent;
    int rowsLeft = getMessageCount() - row;
    if (rowsLeft - 1 >= 0) {
        showWidget(mpButtonSquare);
        showWidget(mpButtonText3);
        if (mpButtonText1 != 0)
            mpButtonText1->setUnicodeStringByID(GetHashValue32("kT_BTNView"));
    } else {
        hideWidget(mpButtonSquare);
        hideWidget(mpButtonText3);
        if (mpButtonText1 != 0) {
            int messageIndex = getMessageForRow(kMessageGroupFAQ, -rowsLeft, 1);
            sMessage* message = &messageCenter_messageTable[messageIndex];
            int groupIndex = message->groupIndex;
            sMessageGroup* group = &messageCenter_groupTable[groupIndex];
            if (messageIndex == group->start) {
                if (isMessageFlagSet(groupIndex))
                    mpButtonText1->setUnicodeStringByID(GetHashValue32("kT_BTNCollapse"));
                else
                    mpButtonText1->setUnicodeStringByID(GetHashValue32("kT_BTNExpand"));
            } else {
                mpButtonText1->setUnicodeStringByID(GetHashValue32("kT_BTNView"));
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetMenu__22cOVState_MESSAGECENTERP7cUIMenuUiUi);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
int cOVState_MESSAGECENTER::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int value)
{
    switch (event) {
    case cUIMenu::kSCROLLUPDATE:
        mScrollOffset = value;
        updateScrollArrows();
        fillRows();
        break;
    case cUIMenu::kSCROLLCHANGE:
        updateButtons();
        return cUIMenu::kREPLY_DEFAULT;
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_NOTHING;
    case cUIMenu::kONOPTION:
        return mbMessageDeleted != 0;   // (kREPLY_SELECTSOUND or kREPLY_NOTHING)
    case cUIMenu::kONNEXT:
    case cUIMenu::kONPREVIOUS:
        return cUIMenu::kREPLY_SELECTSOUND;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onPopupEvent__22cOVState_MESSAGECENTERP8cUIStateUi);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::onPopupEvent(cUIState*, unsigned int event)
{
    if (event == kONSCREENPOPUPPREV) {
        fillRows();
        showMessageCounts();
        getEngine()->mStateStack.pop(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", updateScrollArrows__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::updateScrollArrows()
{
    if (mScrollOffset == 0) {
        mpArrowUp->setVisible(false);
    } else {
        mpArrowUp->setVisible(true);
    }
    int numRows;
    if (expandFoldersFlag != 0) {
        numRows = getMessageCount();
        numRows += countMessageRows(kMessageGroupFAQ, 1);
    } else {
        numRows = getMessageCount();
        numRows += countMessageRows(kMessageGroupFAQ, 0);
    }
    if (mScrollOffset + kNumRows >= numRows) {
        mpArrowDown->setVisible(false);
    } else {
        mpArrowDown->setVisible(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", showMessageCounts__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::showMessageCounts()
{
    unsigned short text[56];
    if (mpTotalMessagesLabel != 0) {
        const unsigned short* format = SSXApp->getFELocale()->getString("kT_OVRCMNTotalMsg");
        sprintf1(text, format, getMessageCount());
        mpTotalMessagesLabel->setUnicodeString(text);
    }
    if (mpUnreadMessagesLabel != 0) {
        const unsigned short* format = SSXApp->getFELocale()->getString("kT_OVRCMNUnread");
        sprintf1(text, format, countUnreadMessages());
        mpUnreadMessagesLabel->setUnicodeString(text);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", hideWidget__22cOVState_MESSAGECENTERP8cUIThing);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::hideWidget(cUIThing* widget)
{
    if (widget != 0) {
        widget->setVisible(false);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", showWidget__22cOVState_MESSAGECENTERP8cUIThing);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::showWidget(cUIThing* widget)
{
    if (widget != 0) {
        widget->setVisible(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", fillRows__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::fillRows()
{
    int numFAQRows;
    if (expandFoldersFlag) {
        numFAQRows = countMessageRows(kMessageGroupFAQ, 1);
    } else {
        numFAQRows = countMessageRows(kMessageGroupFAQ, 0);
    }
    int numMessages = getMessageCount();
    int total = numMessages + numFAQRows;
    int numRows;
    if (total == 0) {
        numRows = 0;
        hideObjSafe("MessageNumbers");
        hideObjSafe("MessageFroms");
        hideObjSafe("MessageSubjects");
        hideObjSafe("UnreadMailBitmaps");
        hideObjSafe("MessageHighlights");
        showObjSafe("NoMessages");
        hideWidget(mpButtonCross);
        hideWidget(mpButtonText1);
        hideWidget(mpButtonSquare);
        hideWidget(mpButtonText3);
    } else {
        showObjSafe("MessageNumbers");
        numRows = total;
        showObjSafe("MessageFroms");
        showObjSafe("MessageSubjects");
        showObjSafe("UnreadMailBitmaps");
        hideObjSafe("NoMessages");
        showWidget(mpButtonCross);
        showWidget(mpButtonText1);
        for (int row = 0; row < kNumRows; row++) {
            int number = row + 1;
            int listIndex = numMessages - mScrollOffset - number;
            if (listIndex >= 0) {
                int messageIndex = getListMessageId(listIndex);
                fillRow(listIndex, row, messageIndex, getListMessageVariant(listIndex));
            } else if (listIndex + numFAQRows >= 0) {
                int faqRow = ~listIndex;
                int messageIndex;
                if (expandFoldersFlag) {
                    messageIndex = getMessageForRow(kMessageGroupFAQ, faqRow, 0);
                } else {
                    messageIndex = getMessageForRow(kMessageGroupFAQ, faqRow, 1);
                }
                fillRow(-1, row, messageIndex, getFAQSubjectVariant(messageIndex));
            } else {
                hideWidget(mpUnreadMail[row]);
                hideWidget(mpFAQIcon[row]);
                hideWidget(mpFrom[row]);
                hideWidget(mpNumber[row]);
                hideWidget(mpSubject[row]);
            }
        }
    }
    // setScrollableMenu starts over: put the place back.
    unsigned char current = mpMenu->mScrollItemCurrent;
    mpMenu->setScrollableMenu(numRows);
    mpMenu->mScrollItemCurrent = current;
    unsigned char offset = mScrollOffset;
    mpMenu->mScrollItemOffset = offset;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getFAQSubjectVariant__22cOVState_MESSAGECENTERi);
#ifdef SKIP_ASM
int cOVState_MESSAGECENTER::getFAQSubjectVariant(int messageIndex)
{
    unsigned char variant = kNoVariant;
    if (expandFoldersFlag == 0) {
        return kNoVariant;
    }
    sMessage* message = &messageCenter_messageTable[messageIndex];
    if (message->kind == sMessage::kKind_Variants) {
        int position = getMessagePositionInCategory(messageIndex);
        int numVariants = 1;
        sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
        switch (group->category) {
        case sMessageGroup::kRivalResult:
            numVariants = kNumRivalResultVariants;
            position = position / 2;    // (lost and won in turn)
            break;
        case sMessageGroup::kAggression:
            numVariants = kNumAggressionVariants;
            break;
        case sMessageGroup::kForeshadow:
            numVariants = kNumForeshadowVariants;
            break;
        case sMessageGroup::kPeakResult:
            numVariants = kNumPeakResultVariants;
            break;
        }
        variant = position % numVariants;
    }
    return variant;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", fillRow__22cOVState_MESSAGECENTERiiiUc);
#ifdef SKIP_ASM
// A row's icon, number, sender and subject. listIndex: the message's place in the player's list, -1 for a FAQ row.
void cOVState_MESSAGECENTER::fillRow(int listIndex, int row, int messageIndex, unsigned char variant)
{
    char text[16];
    sMessage* message = &messageCenter_messageTable[messageIndex];
    sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
    sMessageList* list = getMessageList(this);
    if (listIndex == -1) {
        if (group->isFolder != 0) {
            if (messageIndex == group->start) {
                if (isMessageFlagSet(message->groupIndex) == 0)
                    mpFAQIcon[row]->setElement(mpFolderElem);
                else
                    mpFAQIcon[row]->setElement(mpMinusFolderElem);
            } else {
                mpFAQIcon[row]->setElement(mpQuestionMarkElem);
            }
        }
        hideWidget(mpUnreadMail[row]);
        showWidget(mpFAQIcon[row]);
    } else {
        int bit = 1 << listIndex;
        if (list->readMask & bit) {
            hideWidget(mpUnreadMail[row]);
            hideWidget(mpFAQIcon[row]);
        } else {
            showWidget(mpUnreadMail[row]);
            hideWidget(mpFAQIcon[row]);
        }
    }
    if (mpNumber[row] != 0) {
        if (group->isFolder != 0) {
            if (messageIndex == group->start) {
                if (isMessageFlagSet(message->groupIndex) == 0)
                    sprintf(text, "+");
                else
                    sprintf(text, "-");
            } else {
                sprintf(text, " >");
            }
        } else {
            sprintf(text, "%d.", mScrollOffset + row + 1);
        }
        mpNumber[row]->setAsciiString(text);
        mpNumber[row]->setVisible(true);
    }
    if (mpFrom[row] != 0) {
        mpFrom[row]->setUnicodeStringByID(getMessageSenderName(message->sender));
        mpFrom[row]->setVisible(true);
        mpFrom[row]->mMiscData = messageIndex;
    }
    if (message->kind == sMessage::kKind_Variants) {
        setRowSubject(row, messageIndex, variant);
    } else if (mpSubject[row] != 0) {
        mpSubject[row]->setUnicodeStringByID(message->subject);
        mpSubject[row]->setVisible(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setRowSubject__22cOVState_MESSAGECENTERiiUc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cOVState_MESSAGECENTER::setRowSubject(int row, int messageIndex, unsigned char variant)
{
    char textID[48];
    if (isMessageInCategory(sMessageGroup::kRivalResult, messageIndex)) {
        // The rivals' results from kMESSAGE_RIVALRACERESULT1 on, lost and won in turn.
        switch (messageIndex) {
        case 115: case 117: case 119: case 121: case 123: case 125:
        case 127: case 129: case 131: case 133: case 135: case 137:
            sprintf(textID, "kT_MSGSubjectBCFinishLoss%d", variant);
            break;
        case 116: case 118: case 120: case 122: case 124: case 126:
        case 128: case 130: case 132: case 134: case 136: case 138:
            sprintf(textID, "kT_MSGSubjectBCFinishWin%d", variant);
            break;
        }
    } else if (isMessageInCategory(sMessageGroup::kAggression, messageIndex)) {
        sprintf(textID, "kT_MSGSubjectAggression%d", variant);
    } else if (isMessageInCategory(sMessageGroup::kForeshadow, messageIndex)) {
        sprintf(textID, "kT_MSGSubjectForeshadow%d", variant);
    } else if (isMessageInCategory(sMessageGroup::kPeakResult, messageIndex)) {
        sprintf(textID, "kT_MSGSubjectBeatThePeak%d", variant);
    }
    if (mpSubject[row] != 0) {
        mpSubject[row]->setUnicodeStringByID(GetHashValue32(textID));
        mpSubject[row]->setVisible(true);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", openViewPopup__22cOVState_MESSAGECENTERii);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::openViewPopup(int messageIndex, int messageNumber)
{
    cOVState_ViewPopup* popup =
        new ("cOVState_ViewPopup", 0, 0) cOVState_ViewPopup(mpEngine, this, messageIndex, messageNumber);
    mpMessageScreen->mpState->getEngine()->mStateStack.pushPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", deleteMessage__22cOVState_MESSAGECENTERi);
#ifdef SKIP_ASM
void cOVState_MESSAGECENTER::deleteMessage(int listIndex)
{
    removeMessageAt(listIndex);
    int current = mpMenu->mScrollItemCurrent;
    int numRows = countMessageRows(kMessageGroupFAQ, 1);
    numRows += getMessageCount();
    if (current >= numRows) {
        current--;
    }
    mpMenu->mScrollItemCurrent = current;
    fillRows();
    showMessageCounts();
    updateScrollArrows();
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", __18cOVState_ViewPopupP9cUIEngineP22cOVState_MESSAGECENTERii);
#ifdef SKIP_ASM
cOVState_ViewPopup::cOVState_ViewPopup(cUIEngine* engine, cOVState_MESSAGECENTER* owner, int message, int number)
    : cUIState(engine, owner)
{
    miMessage = message;
    miNumber = number;
    mpNumberLabel = 0;
    mpNumber = 0;
    mpFrom = 0;
    mpSubject = 0;
    mpButtonSquare = 0;
    mpDeleteMessage = 0;
    mpKeepMessage = 0;
    mpMessageLine0 = 0;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onCreateScreen__18cOVState_ViewPopup);
#ifdef SKIP_ASM
void cOVState_ViewPopup::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("113ViewMessage"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", cOVState_ViewPopup_onUpdate__FPv);
#ifdef SKIP_ASM
void cOVState_ViewPopup::onUpdate()
{
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onGainTransition__18cOVState_ViewPopupb);
#ifdef SKIP_ASM
bool cOVState_ViewPopup::onGainTransition(bool on)
{
    if (on != 0) {
        fillMessage();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetCreate__18cOVState_ViewPopupP8cUIThing);
#ifdef SKIP_ASM
void cOVState_ViewPopup::onWidgetCreate(cUIThing* widget)
{
    int hash = widget->getHashName();
    widget->setVisible(true);
    if (hash == GetHashValue32("From")) {
        mpFrom = (cUIText*)widget;
    } else if (hash == GetHashValue32("Subject")) {
        mpSubject = (cUIText*)widget;
    } else if (hash == GetHashValue32("NumberLabel")) {
        mpNumberLabel = (cUIText*)widget;
    } else if (hash == GetHashValue32("Number")) {
        mpNumber = (cUIText*)widget;
    } else if (hash == GetHashValue32("MV_KeepMessage")) {
        mpKeepMessage = (cUIText*)widget;
    } else if (hash == GetHashValue32(cOVState_MESSAGECENTER::squareButtonName)) {
        mpButtonSquare = widget;
    } else if (hash == GetHashValue32("MV_DeleteMessage")) {
        mpDeleteMessage = widget;
    } else if (hash == GetHashValue32("MessageLine0")) {
        mpMessageLine0 = (cUIText*)widget;
    } else if (hash == GetHashValue32("MenuDummy")) {
        ((cUIMenu*)widget)->mAttrMenu.mDisableDirSound = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", fillMessage__18cOVState_ViewPopup);
#ifdef SKIP_ASM
void cOVState_ViewPopup::fillMessage()
{
    sMessage* message = &messageCenter_messageTable[miMessage];
    sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
    if (group->type == kMessageGroupFAQ) {
        if (mpButtonSquare != 0) {
            mpButtonSquare->setVisible(false);
        }
        if (mpDeleteMessage != 0) {
            mpDeleteMessage->setVisible(false);
        }
        if (mpKeepMessage != 0) {
            mpKeepMessage->setUnicodeStringByID(GetHashValue32("kT_BTNKeepMsg"));
        }
    }
    if (mpNumber != 0) {
        if (group->type == kMessageGroupFAQ) {
            unsigned short text[24];
            const unsigned short* format = SSXApp->getFELocale()->getString("kT_MSGFAQNumber");
            sprintf1(text, format, getMessagePositionInCategory(miMessage));
            mpNumber->setUnicodeString(text);
        } else {
            char text[48];
            sprintf(text, "%d", miNumber);
            mpNumber->setAsciiString(text);
        }
    }
    if (mpFrom != 0) {
        mpFrom->setUnicodeStringByID(getMessageSenderName(message->sender));
    }
    setSubject(miMessage);
    setBody(miMessage);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setSubject__18cOVState_ViewPopupi);
#ifdef SKIP_ASM
void cOVState_ViewPopup::setSubject(int messageIndex)
{
    sMessage* message = &messageCenter_messageTable[messageIndex];
    if (message->kind == sMessage::kKind_Variants) {
        setVariantSubject(messageIndex);
    } else if (mpSubject != 0) {
        mpSubject->setUnicodeStringByID(message->subject);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setVariantSubject__18cOVState_ViewPopupi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cOVState_ViewPopup::setVariantSubject(int messageIndex)
{
    char textID[32];
    unsigned char variant;
    if (cOVState_MESSAGECENTER::expandFoldersFlag != 0) {
        variant = getSubjectVariant(messageIndex);
    } else {
        variant = getListMessageVariant(findMessage(messageIndex));
    }
    if (isMessageInCategory(sMessageGroup::kRivalResult, messageIndex)) {
        // The rivals' results from kMESSAGE_RIVALRACERESULT1 on, lost and won in turn.
        switch (messageIndex) {
        case 115: case 117: case 119: case 121: case 123: case 125:
        case 127: case 129: case 131: case 133: case 135: case 137:
            sprintf(textID, "kT_MSGSubjectBCFinishLoss%d", variant);
            break;
        case 116: case 118: case 120: case 122: case 124: case 126:
        case 128: case 130: case 132: case 134: case 136: case 138:
            sprintf(textID, "kT_MSGSubjectBCFinishWin%d", variant);
            break;
        }
    } else if (isMessageInCategory(sMessageGroup::kAggression, messageIndex)) {
        sprintf(textID, "kT_MSGSubjectAggression%d", variant);
    } else if (isMessageInCategory(sMessageGroup::kForeshadow, messageIndex)) {
        sprintf(textID, "kT_MSGSubjectForeshadow%d", variant);
    } else if (isMessageInCategory(sMessageGroup::kPeakResult, messageIndex)) {
        sprintf(textID, "kT_MSGSubjectBeatThePeak%d", variant);
    }
    if (mpSubject != 0) {
        mpSubject->setUnicodeStringByID(GetHashValue32(textID));
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setBody__18cOVState_ViewPopupi);
#ifdef SKIP_ASM
void cOVState_ViewPopup::setBody(int messageIndex)
{
    sMessage* message = &messageCenter_messageTable[messageIndex];
    switch (message->kind) {
    case sMessage::kKind_Plain:
    case sMessage::kKind_Variants:
        mpMessageLine0->mAttr.mWrap = true;
        mpMessageLine0->setUnicodeStringByID(message->body);
        mpMessageLine0->setVisible(true);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetEvent__18cOVState_ViewPopupP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_ViewPopup::onWidgetEvent(cUIThing*, unsigned int event)
{
    switch (event) {
    case kONOPTION: {
        int messageIndex = miMessage;
        sMessage* message = &messageCenter_messageTable[messageIndex];
        sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
        if (group->type == kMessageGroupFAQ) {
            return;
        }
        removeMessage(messageIndex);
        // fall through
    }
    case kONNEXT:
        mpParentState->onPopupEvent(this, kONSCREENPOPUPPREV);
        break;
    case kONPREV:
        mpParentState->onPopupEvent(this, kONSCREENPOPUPPREV);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", showNextMessage__18cOVState_ViewPopup);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// The folder's next message, or the player's next unread one; the popup closes after the last.
void cOVState_ViewPopup::showNextMessage()
{
    int messageIndex = miMessage;
    sMessage* message = &messageCenter_messageTable[messageIndex];
    sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
    if (group->type == kMessageGroupFAQ) {
        int next = getNextMessageInGroup(messageIndex);
        if (next == kNoMessage) {
            mpParentState->onPopupEvent(this, kONSCREENPOPUPPREV);
            return;
        }
        miMessage = next;
        miNumber = miNumber + 1;
        fillMessage();
    } else if (countUnreadMessages() > 0) {
        sMessageList* list = getMessageList();
        int listIndex;
        miMessage = findUnreadMessage(&listIndex);
        list->readMask |= 1 << listIndex;
        miNumber = getMessageCount() - listIndex;
        fillMessage();
    } else {
        mpParentState->onPopupEvent(this, kONSCREENPOPUPPREV);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetMenu__18cOVState_ViewPopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cOVState_ViewPopup::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    switch (event) {
    case cUIMenu::kONNEXT:
    case cUIMenu::kONPREVIOUS:
        return cUIMenu::kREPLY_SELECTSOUND;
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_NOTHING;
    case cUIMenu::kONOPTION: {
        sMessage* message = &messageCenter_messageTable[miMessage];
        sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
        return group->type != kMessageGroupFAQ;     // (kREPLY_SELECTSOUND or kREPLY_NOTHING)
    }
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getSubjectVariant__18cOVState_ViewPopupi);
#ifdef SKIP_ASM
unsigned char cOVState_ViewPopup::getSubjectVariant(int messageIndex)
{
    if (cOVState_MESSAGECENTER::expandFoldersFlag == 0) {
        return kNoVariant;
    }
    int position = getMessagePositionInCategory(messageIndex);
    int numVariants = 1;
    sMessage* message = &messageCenter_messageTable[messageIndex];
    sMessageGroup* group = &messageCenter_groupTable[message->groupIndex];
    switch (group->category) {
    case sMessageGroup::kRivalResult:
        numVariants = kNumRivalResultVariants;
        position = position / 2;    // (lost and won in turn)
        break;
    case sMessageGroup::kAggression:
        numVariants = kNumAggressionVariants;
        break;
    case sMessageGroup::kForeshadow:
        numVariants = kNumForeshadowVariants;
        break;
    case sMessageGroup::kPeakResult:
        numVariants = kNumPeakResultVariants;
        break;
    }
    return position % numVariants;
}
#endif
