#include "common.h"
#include "minmax.h"
#include "fe/festateonlineagreement.h"
#include "ui/uithing.h"
#include "ui/uimenu.h"
#include "ui/uistate.h"
#include "util/locale.h"
#include "be/beintreward.h"
#include "be/beintscore.h"
#include "be/bedbprofile.h"
#include "fe/ovstate.h"
#include "sound/ssxaudio.h"
#include "bx/appman.h"
#include "fe/ovstateeventresults.h"
#include "fe/fesound.h"
#include "fe/festateselectmp.h"
#include "fe/festatestats.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatetrophyroom.h"
#include "fe/festatenethelppopup.h"
#include "pc_hook.h"
#include "fe/festatevideoplayer.h"
#include "fe/festatebigradio.h"
#include "fe/festatecharequip.h"
#include "ui/uiinput.h"
#include "ui/uitextscroll.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiscreen.h"
#include "fe/festaterewardsroom.h"
#include "fe/festatepeakroom.h"
#include "fe/festatempcircuit.h"
#include "fe/fepopupvideocalibration.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "fe/fepopupscreenpos.h"
#include "fe/festateruleselect.h"
#include "fe/festateriderbio.h"
#include "fe/festatepreviewreward.h"
#include "fe/festatemountainroom.h"
#include "fe/festaterewards.h"
#include "fe/festatenet.h"
#include "fe/festatelogin.h"
#include "fe/festaterelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatenetchallenge.h"
#include "fe/festatenetaccount.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/messagecenter.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatechatroom.h"
#include "fe/festatereadmessagepopup.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "input/padcache.h"
#include "input/ps2pad.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "placementnew.h"
#include "units.h"
#include "be/be.h"
#include "be/beintecon.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "be/beintoption.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstatehud.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstatemap.h"
#include "fe/ovstatepause.h"
#include "fe/ovstates.h"
#include "libc.h"
#include "main/ssxappdtor.h"
#include "util/bxps2memcard.h"

#ifdef SKIP_ASM
struct cUIText;
struct cUIScreen;
inline void* operator new[](unsigned int, void* p) { return p; }
#endif

//100%
INCLUDE_ASM("fe/messagecenter", initMessageGroups);
#ifdef SKIP_ASM
#include "fakematch.h"
#include "ui/uitext.h"

struct sCount_12F0 {
    int f0;
    int start;
    int count;
    int fC;
    int f10;
};

struct sRun_12F0 {
    int start;
    int count;
    int f8;
    int fC;
    int f10;
};

/**
 * Fills in the message-group table messageCenter_groupTable: how many messages each of its 61 groups holds and where each group
 * starts.
 *
 * Each 0x14-byte group gets its message count (+0x8): 0 for group 0, 6 for groups 1-6, 11, 17, 7, 6 and 8 for groups
 * 7-11, 3 for groups 12-21, 4 for groups 22-27, 16 for groups 28-33, 2 for groups 34-39, 0 for groups 40-51 and 1 for
 * groups 52-60 (256 messages in all). Group 0 starts at message 0 and every later group's first message (+0x4) is the
 * previous group's start plus its count. updateTimedMessages runs it once.
 */
// FAKEMATCH: statement order (each run of equal counts is written with its first entry last, and the
// zero and one entries of the tail interleaved, so sched1 reproduces retail's store order) plus five
// FM_OPAQUE(n) after n = 1 (delays the ones by five cycles so d[52] issues after d[46]); plain form 99.82%
// (natural index order: 99.02%).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" void initMessageGroups(void)
{
    sCount_12F0* groupTable = (sCount_12F0*)messageCenter_groupTable;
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
    for (i = 1; i <= 60; i++) {
        sRun_12F0* groupRuns = (sRun_12F0*)&groupTable->start;
        groupRuns[i].start = groupRuns[i - 1].start + groupRuns[i - 1].count;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", func_001E1450);
#ifdef SKIP_ASM
/**
 * Does nothing: an empty function that returns at once. Nothing in the build references it.
 */
extern "C" void func_001E1450(void) {

}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/messagecenter", updateTimedMessages);
#ifdef SKIP_ASM
/**
 * Runs the message system's periodic check (called every frame by cGame::update).
 *
 * Skipped while the message center is open (cOVState_MESSAGECENTER::openFlag set). The first call fills in the
 * message-group table (initMessageGroups, guarded by messageCenter_groupsInitFlag). Whenever the app manager's counter
 * at +0x1C has moved more than 600 past messageCenter_timedMessageTick, calls runTimedMessageHooks(1) and stores the
 * counter in messageCenter_timedMessageTick.
 */
extern "C" void updateTimedMessages(void)
{
    if (cOVState_MESSAGECENTER::openFlag == 0) {
        if (messageCenter_groupsInitFlag == 0) {
            messageCenter_groupsInitFlag = 1;
            initMessageGroups();
        }
        int appTicks = cAppMan_TheAppMan->Tick;
        if (appTicks - messageCenter_timedMessageTick > 600) {
            runTimedMessageHooks(1);
            messageCenter_timedMessageTick = appTicks;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", runTimedMessageHooks);
#ifdef SKIP_ASM
/**
 * Runs the timed-delivery hook for every message group of a given type that has not been flagged yet.
 *
 * Calls func_001E1548 with the group index for each of the 61 groups whose message flag is clear (isMessageFlagSet) and
 * whose type (+0x0 of messageCenter_groupTable) is @p type or 5. func_001E1548 is empty, so this has no effect (and no group has type
 * 5).
 *
 * @param type  the group type to deliver (updateTimedMessages passes 1)
 */
extern "C" void runTimedMessageHooks(int type)
{
    int i;
    for (i = 0; i < 61; i++) {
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
/**
 * Does nothing: the per-group hook runTimedMessageHooks calls.
 *
 * @param group  the message group index (the symbol's mangling says void*)
 */
void func_001E1548(int group)
{
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueRivalChallengeMessages);
#ifdef SKIP_ASM
/**
 * Flags and queues the first message of the back-country groups 1-6 after a race, when the player has not yet earned
 * them.
 *
 * Skipped during replay playback (the replay's first word 1-9). For the first of groups 1, 2, 3 whose message flag is
 * clear (peak k = 0, 1, 2; later groups are not tried in the same call): when cBENewPlayerInterface_isRivalEventLocked(player interface, 0,
 * character, k, 1) and cBENewPlayerInterface::hasPlayedEvent(player interface, 0, 14 + k, 4) both return 0, sets the group's flag
 * (setMessageFlag) and queues a random one of the group's first three messages (queueMessage), or of its last three
 * when the human rider's character is 3, 7 or 8 respectively. Groups 4, 5, 6 are handled the same way, independently,
 * with cBENewPlayerInterface_isRivalEventLocked(..., k, 0) and event 5. cBEScoreInterface::processRiderRanking (race result) calls it except in modes 4 and 5.
 */
extern "C" void queueRivalChallengeMessages(void)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        int ch = iface->getRiderCharID(iface->getHumanRider(false));
        if (isMessageFlagSet(1) == 0) {
            if (iface->isRivalEventLocked(0, ch, 0, 1) == 0 && iface->hasPlayedEvent(0, 0xE, 4) == 0) {
                setMessageFlag(1, 1);
                if (ch != kCHAR_MAC) {
                    queueMessage(BXrand() % 3, 0);
                } else {
                    queueMessage(BXrand() % 3 + 3, 0);
                }
            }
        } else if (isMessageFlagSet(2) == 0) {
            if (iface->isRivalEventLocked(0, ch, 1, 1) == 0 && iface->hasPlayedEvent(0, 0xF, 4) == 0) {
                setMessageFlag(2, 1);
                if (ch != kCHAR_NATE) {
                    queueMessage(BXrand() % 3 + 6, 0);
                } else {
                    queueMessage(BXrand() % 3 + 9, 0);
                }
            }
        } else if (isMessageFlagSet(3) == 0) {
            if (iface->isRivalEventLocked(0, ch, 2, 1) == 0 && iface->hasPlayedEvent(0, 0x10, 4) == 0) {
                setMessageFlag(3, 1);
                if (ch != kCHAR_PSYMON) {
                    queueMessage(BXrand() % 3 + 0xC, 0);
                } else {
                    queueMessage(BXrand() % 3 + 0xF, 0);
                }
            }
        }
        if (isMessageFlagSet(4) == 0) {
            if (iface->isRivalEventLocked(0, ch, 0, 0) == 0 && iface->hasPlayedEvent(0, 0xE, 5) == 0) {
                setMessageFlag(4, 1);
                if (ch != kCHAR_MAC) {
                    queueMessage(BXrand() % 3 + 18, 0);
                } else {
                    queueMessage(BXrand() % 3 + 21, 0);
                }
            }
        } else if (isMessageFlagSet(5) == 0) {
            if (iface->isRivalEventLocked(0, ch, 1, 0) == 0 && iface->hasPlayedEvent(0, 0xF, 5) == 0) {
                setMessageFlag(5, 1);
                if (ch != kCHAR_NATE) {
                    queueMessage(BXrand() % 3 + 0x18, 0);
                } else {
                    queueMessage(BXrand() % 3 + 27, 0);
                }
            }
        } else if (isMessageFlagSet(6) == 0) {
            if (iface->isRivalEventLocked(0, ch, 2, 0) == 0 && iface->hasPlayedEvent(0, 0x10, 5) == 0) {
                setMessageFlag(6, 1);
                if (ch != kCHAR_PSYMON) {
                    queueMessage(BXrand() % 3 + 0x1E, 0);
                } else {
                    queueMessage(BXrand() % 3 + 33, 0);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", isSameCharacterId);
#ifdef SKIP_ASM
/**
 * Reports whether @p x is a character id (0-9) equal to @p y.
 *
 * @param x  the value to test (only 0-9 can match)
 * @param y  the character id to compare with
 * @return true on a match, else false
 */
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" bool isSameCharacterId(int x, int y)
{
    switch (x) {
    case kCHAR_MOBY: return y == kCHAR_MOBY;
    case kCHAR_KAORI: return y == kCHAR_KAORI;
    case kCHAR_ALLEGRA: return y == kCHAR_ALLEGRA;
    case kCHAR_MAC: return y == kCHAR_MAC;
    case kCHAR_ZOE: return y == kCHAR_ZOE;
    case kCHAR_GRIFF: return y == kCHAR_GRIFF;
    case kCHAR_ELISE: return y == kCHAR_ELISE;
    case kCHAR_NATE: return y == kCHAR_NATE;
    case kCHAR_PSYMON: return y == kCHAR_PSYMON;
    case kCHAR_VIGGO: return y == kCHAR_VIGGO;
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/messagecenter", pickForeshadowMessage);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label



/**
 * Picks a random message from a message group that is not about a given character and not already queued.
 *
 * Allocates a list (operator new, tag "AddForeshadowMessage"), collects the group's message indices i (from its first
 * message for its count) whose character (+0xC of messageCenter_messageTable[i]) does not match @p skipCharId (isSameCharacterId) and that are not
 * in the message list (findMessage returns -1), returns one of them at random (BXrand) and frees the list. Likely
 * bug: when nothing qualifies it returns 0x100 without freeing the list.
 *
 * @param messageGroup    the message group (a messageCenter_groupTable entry: +0x4 first message, +0x8 count)
 * @param skipCharId  the character whose messages are skipped
 * @return a message index, or 0x100 when none qualifies
 */
extern "C" int pickForeshadowMessage(sMessageGroup* messageGroup, int skipCharId)
{
    int* list = (int*)operator_new(messageGroup->count * 4, "AddForeshadowMessage", 0x100, 0);
    int n = 0;
    int i;
    for (i = messageGroup->start; i < messageGroup->count + messageGroup->start; i++) {
        if (isSameCharacterId(messageCenter_messageTable[i].sender, skipCharId) == 0 && findMessage(i) == -1) {
            list[n++] = i;
        }
    }
    if (n == 0)
        return 0x100;
    int id = list[BXrand() % n];
    if (list != 0)
        cMemMan_free(list);
    return id;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueForeshadowMessage);
#ifdef SKIP_ASM
/**
 * Queues a foreshadowing message for a peak.
 *
 * Skipped during replay playback and when either of the peak's two foreshadow groups (28/29, 30/31, 32/33) has its
 * message flag set. Uses the pair's second group when the human rider's character is 3, 7 or 8 (for peaks 0, 1, 2),
 * else the first, picks a message from it that is not about the human rider's character (pickForeshadowMessage) and queues it
 * (queueMessage) unless none was found. Sets no flag itself (flagForeshadowGroups does). Called by the reward interface after
 * a peak event.
 *
 * @param which  the peak (0-2)
 */
extern "C" void queueForeshadowMessage(int which)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        int ch = iface->getRiderCharID(iface->getHumanRider(false));
        int id;
        switch (which) {
        case kPEAK_1: {
            if (isMessageFlagSet(28) != 0) {
                break;
            }
            if (isMessageFlagSet(29) != 0) {
                break;
            }
            sMessageGroup* foreshadowGroup;
            if (ch != kCHAR_MAC) {
                sMessageGroup* tbl = messageCenter_groupTable;
                foreshadowGroup = &tbl[0x1C];
            } else {
                sMessageGroup* tbl = messageCenter_groupTable;
                foreshadowGroup = &tbl[29];
            }
            id = pickForeshadowMessage((sMessageGroup*)foreshadowGroup, ch);
            if (id != 0x100) {
                queueMessage(id, 0);
            }
            break;
        }
        case kPEAK_2: {
            if (isMessageFlagSet(30) != 0) {
                break;
            }
            if (isMessageFlagSet(31) != 0) {
                break;
            }
            sMessageGroup* foreshadowGroup;
            if (ch != kCHAR_NATE) {
                sMessageGroup* tbl = messageCenter_groupTable;
                foreshadowGroup = &tbl[0x1E];
            } else {
                sMessageGroup* tbl = messageCenter_groupTable;
                foreshadowGroup = &tbl[0x1F];
            }
            id = pickForeshadowMessage((sMessageGroup*)foreshadowGroup, ch);
            if (id != 0x100) {
                queueMessage(id, 0);
            }
            break;
        }
        case kPEAK_3: {
            if (isMessageFlagSet(32) != 0) {
                break;
            }
            if (isMessageFlagSet(33) != 0) {
                break;
            }
            sMessageGroup* foreshadowGroup;
            if (ch != kCHAR_PSYMON) {
                sMessageGroup* tbl = messageCenter_groupTable;
                foreshadowGroup = &tbl[0x20];
            } else {
                sMessageGroup* tbl = messageCenter_groupTable;
                foreshadowGroup = &tbl[33];
            }
            id = pickForeshadowMessage((sMessageGroup*)foreshadowGroup, ch);
            if (id != 0x100) {
                queueMessage(id, 0);
            }
            break;
        }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setChallengeMessagePending);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline int IsBusy001E1DD0()
{
    int n = *(int*)SSXApp->Game->Replay;
    return n != 0 && n < 10;
}
/**
 * Flags the follow-up message for an event mode 6-11 unless the player already has it.
 *
 * Skipped during replay playback. Mode 6, 7, 8, 9, 10, 11 maps to group 34, 36, 38, 35, 37, 39; when that group's
 * message flag is clear, sets pending flag 40, 44, 48, 42, 46 or 50 (one higher when @p alt is set) with setMessageFlag.
 * sendPendingChallengeMessages later turns the pending flags into messages. The first argument is not used (the reward interface
 * passes the peak).
 *
 * @param kind  the event mode (6-11; others do nothing)
 * @param alt   nonzero to set the pending flag one above (the reward interface passes 1 for medal 2, 0 for medal 3)
 */
extern "C" void setChallengeMessagePending(void* self, int kind, int alt)
{
    if (IsBusy001E1DD0()) return;
    int id = 0;
    switch (kind) {
    case kGAMEEVENT_TIME_PEAK1: id = isMessageFlagSet(34) == 0 ? 40 : 0; break;
    case kGAMEEVENT_TIME_PEAK2: id = isMessageFlagSet(36) == 0 ? 44 : 0; break;
    case kGAMEEVENT_TIME_PEAK3: id = isMessageFlagSet(38) == 0 ? 0x30 : 0; break;
    case kGAMEEVENT_POINTS_PEAK1: id = isMessageFlagSet(35) == 0 ? 42 : 0; break;
    case kGAMEEVENT_POINTS_PEAK2: id = isMessageFlagSet(37) == 0 ? 46 : 0; break;
    case kGAMEEVENT_POINTS_PEAK3: id = isMessageFlagSet(39) == 0 ? 50 : 0; break;
    }
    if (id != 0) {
        if (alt != 0) id++;
        setMessageFlag(id, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", sendPendingChallengeMessages);
#ifdef SKIP_ASM
/**
 * Queues the follow-up messages flagged by setChallengeMessagePending and clears their pending flags.
 *
 * Skipped during replay playback. For peaks 0-2, pending flag 40/44/48 calls queueTimeChallengeMessage(peak, 0) and 41/45/49 calls
 * queueTimeChallengeMessage(peak, 1); pending flag 42/46/50 calls queuePointsChallengeMessage(peak, 0) and 43/47/51 queuePointsChallengeMessage(peak, 1). Each
 * handled flag is cleared (setMessageFlag(flag, 0)); the second of a pair is only checked when the first is clear.
 * cBEScoreInterface::processRiderRanking (race result) calls it.
 */
extern "C" void sendPendingChallengeMessages(void)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        if (isMessageFlagSet(40) != 0) {
            queueTimeChallengeMessage(0, 0);
            setMessageFlag(40, 0);
        } else if (isMessageFlagSet(41) != 0) {
            queueTimeChallengeMessage(0, 1);
            setMessageFlag(41, 0);
        }
        if (isMessageFlagSet(44) != 0) {
            queueTimeChallengeMessage(1, 0);
            setMessageFlag(44, 0);
        } else if (isMessageFlagSet(45) != 0) {
            queueTimeChallengeMessage(1, 1);
            setMessageFlag(45, 0);
        }
        if (isMessageFlagSet(48) != 0) {
            queueTimeChallengeMessage(2, 0);
            setMessageFlag(0x30, 0);
        } else if (isMessageFlagSet(49) != 0) {
            queueTimeChallengeMessage(2, 1);
            setMessageFlag(49, 0);
        }
        if (isMessageFlagSet(42) != 0) {
            queuePointsChallengeMessage(0, 0);
            setMessageFlag(42, 0);
        } else if (isMessageFlagSet(43) != 0) {
            queuePointsChallengeMessage(0, 1);
            setMessageFlag(43, 0);
        }
        if (isMessageFlagSet(46) != 0) {
            queuePointsChallengeMessage(1, 0);
            setMessageFlag(46, 0);
        } else if (isMessageFlagSet(47) != 0) {
            queuePointsChallengeMessage(1, 1);
            setMessageFlag(47, 0);
        }
        if (isMessageFlagSet(50) != 0) {
            queuePointsChallengeMessage(2, 0);
            setMessageFlag(50, 0);
        } else if (isMessageFlagSet(51) != 0) {
            queuePointsChallengeMessage(2, 1);
            setMessageFlag(51, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queuePointsChallengeMessage);
#ifdef SKIP_ASM
/**
 * Queues the message of group 35, 37 or 39 for peak @p which unless that group's flag is set.
 *
 * Skipped during replay playback. Queues the group's first message (+0x4 of messageCenter_groupTable), or, when @p flag is set, sets
 * the group's flag and queues its second message.
 *
 * @param which  the peak (0-2; others do nothing)
 * @param flag   nonzero to send the second message and flag the group
 */
extern "C" void queuePointsChallengeMessage(int which, int flag)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        switch (which) {
        case kPEAK_1:
            if (isMessageFlagSet(35) == 0) {
                sMessageGroup* tbl = messageCenter_groupTable;
                if (flag) {
                    setMessageFlag(35, 1);
                    queueMessage(tbl[35].start + 1, 0);
                } else {
                    queueMessage(tbl[35].start, 0);
                }
            }
            break;
        case kPEAK_2:
            if (isMessageFlagSet(37) == 0) {
                sMessageGroup* tbl = messageCenter_groupTable;
                if (flag) {
                    setMessageFlag(37, 1);
                    queueMessage(tbl[37].start + 1, 0);
                } else {
                    queueMessage(tbl[37].start, 0);
                }
            }
            break;
        case kPEAK_3:
            if (isMessageFlagSet(39) == 0) {
                sMessageGroup* tbl = messageCenter_groupTable;
                if (flag) {
                    setMessageFlag(39, 1);
                    queueMessage(tbl[39].start + 1, 0);
                } else {
                    queueMessage(tbl[39].start, 0);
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
/**
 * Queues the message of group 34, 36 or 38 for peak @p which unless that group's flag is set.
 *
 * Skipped during replay playback. Queues the group's first message (+0x4 of messageCenter_groupTable), or, when @p flag is set, sets
 * the group's flag and queues its second message.
 *
 * @param which  the peak (0-2; others do nothing)
 * @param flag   nonzero to send the second message and flag the group
 */
extern "C" void queueTimeChallengeMessage(int which, int flag)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        switch (which) {
        case kPEAK_1:
            if (isMessageFlagSet(34) == 0) {
                sMessageGroup* tbl = messageCenter_groupTable;
                if (flag) {
                    setMessageFlag(34, 1);
                    queueMessage(tbl[34].start + 1, 0);
                } else {
                    queueMessage(tbl[34].start, 0);
                }
            }
            break;
        case kPEAK_2:
            if (isMessageFlagSet(36) == 0) {
                sMessageGroup* tbl = messageCenter_groupTable;
                if (flag) {
                    setMessageFlag(36, 1);
                    queueMessage(tbl[36].start + 1, 0);
                } else {
                    queueMessage(tbl[36].start, 0);
                }
            }
            break;
        case kPEAK_3:
            if (isMessageFlagSet(38) == 0) {
                sMessageGroup* tbl = messageCenter_groupTable;
                if (flag) {
                    setMessageFlag(38, 1);
                    queueMessage(tbl[38].start + 1, 0);
                } else {
                    queueMessage(tbl[38].start, 0);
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
/**
 * Sets the message flags of both foreshadow groups of a peak (28/29, 30/31 or 32/33), so queueForeshadowMessage sends no more.
 *
 * Skipped during replay playback. The reward interface calls it once a peak's events are all won.
 *
 * @param which  the peak (0-2; others do nothing)
 */
extern "C" void flagForeshadowGroups(int which)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        switch (which) {
        case kPEAK_1:
            setMessageFlag(0x1C, 1);
            setMessageFlag(29, 1);
            break;
        case kPEAK_2:
            setMessageFlag(0x1E, 1);
            setMessageFlag(0x1F, 1);
            break;
        case kPEAK_3:
            setMessageFlag(0x20, 1);
            setMessageFlag(33, 1);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queuePeakCompletedMessage);
#ifdef SKIP_ASM
/**
 * Queues the peak-award message for peak @p which once: message 252, 253 or 254, guarded by flag 57, 58 or 59.
 *
 * Skipped during replay playback. cBERewardInterface_awardUser calls it for award categories 2, 3 and 4. Likely bug:
 * for peak 1 it tests flag 58 but sets flag 57, so flag 58 is never set.
 *
 * @param which  the peak (0-2; others do nothing)
 */
extern "C" void queuePeakCompletedMessage(int which)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        switch (which) {
        case kPEAK_1:
            if (isMessageFlagSet(57) == 0) {
                setMessageFlag(57, 1);
                queueMessage(0xFC, 0);
            }
            break;
        case kPEAK_2:
            if (isMessageFlagSet(58) == 0) {
                setMessageFlag(57, 1);
                queueMessage(253, 0);
            }
            break;
        case kPEAK_3:
            if (isMessageFlagSet(59) == 0) {
                setMessageFlag(59, 1);
                queueMessage(0xFE, 0);
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueMountainCompletedMessage);
#ifdef SKIP_ASM
/**
 * Queues message 255 once (guarded by message flag 60).
 *
 * Skipped during replay playback. cBERewardInterface_awardUser calls it for award category 1.
 */
extern "C" void queueMountainCompletedMessage(void)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0 && isMessageFlagSet(60) == 0) {
        setMessageFlag(0x3C, 1);
        queueMessage(0xFF, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueMountainConqueredMessage);
#ifdef SKIP_ASM
/**
 * Queues message 251 once (guarded by message flag 56).
 *
 * Skipped during replay playback. cBERewardInterface_awardUser calls it for award category 0.
 */
extern "C" void queueMountainConqueredMessage(void)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0 && isMessageFlagSet(56) == 0) {
        setMessageFlag(0x38, 1);
        queueMessage(251, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueRivalResultMessage);
#ifdef SKIP_ASM
extern "C" void queueRivalTimeResultMessage(void* a, int b);
extern "C" void queueRivalPointsResultMessage(void* a, int b);

/**
 * Passes a back-country race result to the message system: mode 4 to queueRivalTimeResultMessage, mode 5 to queueRivalPointsResultMessage.
 *
 * Skipped during replay playback; other modes do nothing. cBEScoreInterface::processRiderRanking (race result) calls it with the game mode, the
 * event's location id and the result.
 *
 * @param key  the game mode
 * @param locationId   the event's location id (declared void*)
 * @param raceResult   the race result (0 = won)
 */
extern "C" void queueRivalResultMessage(int key, void* locationId, int raceResult)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        switch (key) {
        case kGAMEEVENT_RIVALTIME:
            queueRivalTimeResultMessage(locationId, raceResult);
            break;
        case kGAMEEVENT_RIVALPOINTS:
            queueRivalPointsResultMessage(locationId, raceResult);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueRivalTimeResultMessage);
#ifdef SKIP_ASM
// PORT: the unit declares queueRivalTimeResultMessage(void*, int); the first arg is really an int id.
extern "C" void queueRivalTimeResultMessage_impl(int which, int flag) __asm__("queueRivalTimeResultMessage");
/**
 * Queues the result message of a mode-4 back-country event at location 14, 15 or 16 (peak 0, 1, 2).
 *
 * Skipped during replay playback and when the location's group (22, 23, 24) is already flagged. First removes the
 * queued messages of groups 1/2/3 and 22/23/24 (removeGroupMessages). On a win (@p flag 0) sets the group's flag and queues
 * message 116, 120 or 124 (118, 122, 126 when the human rider's character is 3, 7 or 8 respectively); otherwise queues
 * 115, 119 or 123 (117, 121, 125) and leaves the flag clear.
 *
 * @param which  the location id (14-16; others do nothing)
 * @param flag   the race result (0 = won)
 */
extern "C" void queueRivalTimeResultMessage_impl(int which, int flag)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        int ch = iface->getRiderCharID(iface->getHumanRider(false));
        switch (which) {
        case kLOCATION_ABC1:
            if (isMessageFlagSet(22) != 0) {
                break;
            }
            removeGroupMessages(1);
            removeGroupMessages(22);
            if (flag == 0) {
                setMessageFlag(22, 1);
                if (ch != kCHAR_MAC) {
                    queueMessage(116, 0);
                } else {
                    queueMessage(118, 0);
                }
            } else {
                if (ch != kCHAR_MAC) {
                    queueMessage(115, 0);
                } else {
                    queueMessage(117, 0);
                }
            }
            break;
        case kLOCATION_DBC2:
            if (isMessageFlagSet(23) != 0) {
                break;
            }
            removeGroupMessages(2);
            removeGroupMessages(23);
            if (flag == 0) {
                setMessageFlag(23, 1);
                if (ch != kCHAR_NATE) {
                    queueMessage(0x78, 0);
                } else {
                    queueMessage(122, 0);
                }
            } else {
                if (ch != kCHAR_NATE) {
                    queueMessage(119, 0);
                } else {
                    queueMessage(121, 0);
                }
            }
            break;
        case kLOCATION_EBC3:
            if (isMessageFlagSet(24) != 0) {
                break;
            }
            removeGroupMessages(3);
            removeGroupMessages(0x18);
            if (flag == 0) {
                setMessageFlag(0x18, 1);
                if (ch != kCHAR_PSYMON) {
                    queueMessage(0x7C, 0);
                } else {
                    queueMessage(0x7E, 0);
                }
            } else {
                if (ch != kCHAR_PSYMON) {
                    queueMessage(123, 0);
                } else {
                    queueMessage(125, 0);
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
// PORT: the unit declares queueRivalPointsResultMessage(void*, int); the first arg is really an int id.
extern "C" void queueRivalPointsResultMessage_impl(int which, int flag) __asm__("queueRivalPointsResultMessage");
/**
 * Queues the result message of a mode-5 back-country event at location 14, 15 or 16 (peak 0, 1, 2).
 *
 * Skipped during replay playback and when the location's group (25, 26, 27) is already flagged. First removes the
 * queued messages of groups 4/5/6 and 25/26/27 (removeGroupMessages). On a win (@p flag 0) sets the group's flag and queues
 * message 128, 132 or 136 (130, 134, 138 when the human rider's character is 3, 7 or 8 respectively); otherwise queues
 * 127, 131 or 135 (129, 133, 137) and leaves the flag clear.
 *
 * @param which  the location id (14-16; others do nothing)
 * @param flag   the race result (0 = won)
 */
extern "C" void queueRivalPointsResultMessage_impl(int which, int flag)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy == 0) {
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        int ch = iface->getRiderCharID(iface->getHumanRider(false));
        switch (which) {
        case kLOCATION_ABC1:
            if (isMessageFlagSet(25) != 0) {
                break;
            }
            removeGroupMessages(4);
            removeGroupMessages(25);
            if (flag == 0) {
                setMessageFlag(25, 1);
                if (ch != kCHAR_MAC) {
                    queueMessage(0x80, 0);
                } else {
                    queueMessage(130, 0);
                }
            } else {
                if (ch != kCHAR_MAC) {
                    queueMessage(0x7F, 0);
                } else {
                    queueMessage(129, 0);
                }
            }
            break;
        case kLOCATION_DBC2:
            if (isMessageFlagSet(26) != 0) {
                break;
            }
            removeGroupMessages(5);
            removeGroupMessages(26);
            if (flag == 0) {
                setMessageFlag(26, 1);
                if (ch != kCHAR_NATE) {
                    queueMessage(132, 0);
                } else {
                    queueMessage(134, 0);
                }
            } else {
                if (ch != kCHAR_NATE) {
                    queueMessage(131, 0);
                } else {
                    queueMessage(133, 0);
                }
            }
            break;
        case kLOCATION_EBC3:
            if (isMessageFlagSet(27) != 0) {
                break;
            }
            removeGroupMessages(6);
            removeGroupMessages(27);
            if (flag == 0) {
                setMessageFlag(27, 1);
                if (ch != kCHAR_PSYMON) {
                    queueMessage(136, 0);
                } else {
                    queueMessage(138, 0);
                }
            } else {
                if (ch != kCHAR_PSYMON) {
                    queueMessage(135, 0);
                } else {
                    queueMessage(137, 0);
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
/**
 * Queues an aggression message about another character when the human rider's grudge against it runs high.
 *
 * Skipped during replay playback and when @p charID is the human rider's own character. The character's group is
 * getAggressionGroup(charID) (12-21). When the group is flagged, clears the flag once @p level falls below 5; otherwise,
 * when @p level exceeds 15 plus a random 0-7, queues a random message of the group and sets the flag.
 * cBEAggressionInterface::applyAggression calls it for rider 0.
 *
 * @param charID  the other rider's character id
 * @param level   the aggression ticks toward that rider
 */
extern "C" void queueAggressionMessage(int charID, int level)
{
    int n = *(int*)SSXApp->Game->Replay;
    int busy = n != 0 && n < 10;
    if (busy)
        return;
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    if (iface->getRiderCharID(iface->getHumanRider(false)) == charID)
        return;
    int id = getAggressionGroup(charID);
    sMessageGroup* aggressionGroup = &messageCenter_groupTable[id];
    PC_HOOK(career_rand, 0, 1); // PC: an online career's message pick: its stream (pc/ctm)
    if (isMessageFlagSet(id)) {
        if (level < 5)
            setMessageFlag(id, 0);
    } else if ((int)((BXrand() & 7) + 0xF) < level) {
        queueMessage(aggressionGroup->start + BXrand() % aggressionGroup->count, 0);
        setMessageFlag(id, 1);
    }
    PC_HOOK(career_rand, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getAggressionGroup);
#ifdef SKIP_ASM
/**
 * Returns the aggression message group of a character: 12 + @p x for characters 0-9, else 61.
 *
 * @param x  the character id
 * @return the message group index
 */
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int getAggressionGroup(int x)
{
    switch (x) {
    case 0: return 0xC;
    case 1: return 13;
    case 2: return 0xE;
    case 3: return 0xF;
    case 4: return 0x10;
    case 5: return 17;
    case 6: return 18;
    case 7: return 19;
    case 8: return 20;
    case 9: return 21;
    case 10:
    default:
        return 61;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", countMessageRows);
#ifdef SKIP_ASM
/**
 * Counts the message-center rows taken by all message groups of one type.
 *
 * A group of that type counts all its messages when @p all is set or when it is a folder (+0x10 set) whose flag is set
 * (expanded), else one row.
 *
 * @param type  the group type (+0x0 of messageCenter_groupTable; the message center uses 4, the FAQ groups 7-11)
 * @param all   nonzero to count every message
 * @return the number of rows
 */
extern "C" int countMessageRows(int type, int all)
{
    int total = 0;
    int i;
    for (i = 0; i < 61; i++) {
        sMessageGroup* groupEntry = &messageCenter_groupTable[i];
        if (groupEntry->type == type) {
            if (all != 0 || (groupEntry->isFolder != 0 && isMessageFlagSet(i) != 0)) {
                total += groupEntry->count;
            } else {
                total += 1;
            }
        }
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageGroupCount);
#ifdef SKIP_ASM
/**
 * Returns the number of messages in message group @p i (+0x8 of messageCenter_groupTable).
 *
 * @param i  the group index
 * @return its message count
 */
extern "C" int getMessageGroupCount(int i)
{
    return messageCenter_groupTable[i].count;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageForRow);
#ifdef SKIP_ASM
/**
 * Returns the message shown in row @p idx of the rows built from the message groups of one type.
 *
 * Walks the groups of that type; each takes all its messages when @p mode is 0, when it is not a folder (+0x10 clear)
 * or when its flag is set, else one row (its first message). Note that countMessageRows counts a non-folder group as one
 * row in its non-full mode; the two agree for type 4, whose groups (7-11) are all folders.
 *
 * @param type  the group type (+0x0 of messageCenter_groupTable)
 * @param idx   the row
 * @param mode  0 to list every message
 * @return the message index, or -1 past the last row
 */
extern "C" int getMessageForRow(int type, int idx, int mode)
{
    int base = 0;
    int result = -1;
    int i;
    for (i = 0; i < 61; i++) {
        sMessageGroup* groupEntry = &messageCenter_groupTable[i];
        if (groupEntry->type == type) {
            int n;
            if (mode == 0 || groupEntry->isFolder == 0 || isMessageFlagSet(i) != 0) {
                n = groupEntry->count;
            } else {
                n = 1;
            }
            n += base;
            if (idx < n) {
                result = groupEntry->start + (idx - base);
                goto done;
            }
            base = n;
        }
    }
done:
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", isMessageInCategory);
#ifdef SKIP_ASM
/**
 * Reports whether message @p i belongs to a group of category @p category (+0xC of its messageCenter_groupTable group).
 *
 * @param category  the category (3 back-country result, 4 foreshadow, 5 aggression, 8 peak awards, as the subject strings name
 *           them)
 * @param i  the message index
 * @return true when it does, else false
 */
extern "C" bool isMessageInCategory(int category, int i)
{
    sMessage* messageEntry = &messageCenter_messageTable[i];
    sMessageGroup* groupEntry = &messageCenter_groupTable[messageEntry->groupIndex];
    return groupEntry->category == category;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", isMessageGroupInCategory);
#ifdef SKIP_ASM
/**
 * Reports whether message group @p i has category @p category (+0xC of messageCenter_groupTable).
 *
 * @param category  the category
 * @param i  the group index
 * @return true when it does, else false
 */
extern "C" bool isMessageGroupInCategory(int category, int i)
{
    sMessageGroup* group = &messageCenter_groupTable[i];
    return group->category == category;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessagePositionInCategory);
#ifdef SKIP_ASM
/**
 * Returns message @p idx's 0-based position among all messages of the same category.
 *
 * Walks the messages from 0 a group at a time, adding the counts of earlier groups with that category and, for the
 * group holding @p idx, its offset within the group.
 *
 * @param idx  the message index
 * @return the position (the variant number cOVState_ViewPopup::getSubjectVariant and cOVState_MESSAGECENTER::getFAQSubjectVariant derive the subject from)
 */
extern "C" int getMessagePositionInCategory(int idx)
{
    sMessage* ta = &messageCenter_messageTable[idx];
    sMessageGroup* target = &messageCenter_groupTable[ta->groupIndex];
    int position = 0;
    int i = 0;
    while (i <= idx) {
        sMessage* messageEntry = &messageCenter_messageTable[i];
        sMessageGroup* groupEntry = &messageCenter_groupTable[messageEntry->groupIndex];
        int start = groupEntry->start;
        int count = groupEntry->count;
        if (start + count - 1 < idx) {
            if (groupEntry->category == target->category) position += count;
            i += count;
        } else {
            if (groupEntry->category == target->category) position += idx - start + 1;
            break;
        }
    }
    return position - 1;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getGroupMessageIndex);
#ifdef SKIP_ASM
/**
 * Returns the index of message @p n of message group @p i (the group's first message, +0x4, plus @p n).
 *
 * @param i  the group index
 * @param n  the offset within the group
 * @return the message index
 */
extern "C" int getGroupMessageIndex(int i, int n)
{
    return messageCenter_groupTable[i].start + n;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageSenderName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns the string hash of a message sender's name, shown in the message center's From column.
 *
 * Kinds 0-9 are the characters (kT_CHARMoby, Kaori, Allegra, Mac, Zoe, Griff, Elise, Nate, Psymon, Viggo), 10 the game
 * title (kT_CMNGameTitle), 11 DJ Atomica (kT_CMNDJAtomica) and 12 the FAQ folder (kT_FAQFolder).
 *
 * @param kind  the sender (+0xC of the messageCenter_messageTable message)
 * @return GetHashValue32 of the name's string id, or 0 for other kinds
 */
extern "C" int getMessageSenderName(int kind)
{
    switch ((unsigned int)kind) {
    case 0:
        return GetHashValue32("kT_CHARMoby");
    case 1:
        return GetHashValue32("kT_CHARKaori");
    case 2:
        return GetHashValue32("kT_CHARAllegra");
    case 3:
        return GetHashValue32("kT_CHARMac");
    case 4:
        return GetHashValue32("kT_CHARZoe");
    case 5:
        return GetHashValue32("kT_CHARGriff");
    case 6:
        return GetHashValue32("kT_CHARElise");
    case 7:
        return GetHashValue32("kT_CHARNate");
    case 8:
        return GetHashValue32("kT_CHARPsymon");
    case 9:
        return GetHashValue32("kT_CHARViggo");
    case 10:
        return GetHashValue32("kT_CMNGameTitle");
    case 11:
        return GetHashValue32("kT_CMNDJAtomica");
    case 12:
        return GetHashValue32("kT_FAQFolder");
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueMessage);
#ifdef SKIP_ASM
/**
 * Adds a message to the human rider's message list as unread and notifies the HUD.
 *
 * The list (getMessageList) holds up to 25 {message, variant byte} entries, a read mask at +0xC8 and a count byte at
 * +0xCC. When it is full the oldest entry is dropped first (removeMessageAt(0)). A message whose messageCenter_messageTable kind (+0x8)
 * is 1 gets a random variant from pickMessageVariant instead of @p flag. The new entry's read bit is cleared; then, when the
 * game has a UI, the "hud_b" state found on its state stack gets handleEvent (vtable entry 24) with event 8.
 *
 * @param id    the message index (messageCenter_messageTable)
 * @param flag  the variant byte stored with it
 */
extern "C" void queueMessage(int id, unsigned char flag)
{
    sMessageList* messageList = getMessageList();
    if (messageList->count == 25)
        removeMessageAt(0);
    PC_HOOK(career_rand, 0, 1); // PC: an online career's message variant: its stream (pc/ctm)
    if (messageCenter_messageTable[id].kind == 1)
        flag = pickMessageVariant(id);
    PC_HOOK(career_rand, 0, 0);
    messageList->entries[messageList->count].messageId = id;
    messageList->entries[messageList->count].variant = flag;
    messageList->readMask &= ~(1 << messageList->count);
    cUIEngine* gameUi = SSXApp->Game->UI;
    if (((char*)gameUi) != 0) {
        cUIState* obj = (cUIState*)((char*)gameUi->mStateStack.findState(GetHashValue32("hud")));
        if (((char*)obj) != 0) {
            obj->handleEvent(8, 0);
        }
    }
    messageList->count++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/messagecenter", pickMessageVariant);
#ifdef SKIP_ASM
/**
 * Picks a random subject variant for message @p i by its group's category.
 *
 * Category 3 gives 0-9, 5 gives 0-10, 8 gives 0-3 and 4 gives 0-9 (BXrand); any other category gives 0xFF.
 *
 * @param i  the message index
 * @return the variant, or 0xFF
 */
extern "C" unsigned char pickMessageVariant(int i)
{
    unsigned char pick = 0xFF;
    if (isMessageInCategory(3, i)) {
        pick = BXrand() % 10;
    } else if (isMessageInCategory(5, i)) {
        pick = BXrand() % 11;
    } else if (isMessageInCategory(8, i)) {
        pick = BXrand() % 4;
    } else if (isMessageInCategory(4, i)) {
        pick = BXrand() % 10;
    }
    return pick;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", removeMessageAt);
#ifdef SKIP_ASM
/**
 * Removes entry @p idx from the message list, moving later entries and their read bits down one place.
 *
 * The read bit of the old last slot is left as it was.
 *
 * @param idx  the list position to remove
 */
extern "C" void removeMessageAt(int idx)
{
    sMessageList* msgList = getMessageList();
    int i;
    for (i = idx; i < msgList->count - 1; i++) {
        msgList->entries[i] = msgList->entries[i + 1];
        int bit = 1 << (i + 1);
        if (msgList->readMask & bit) {
            msgList->readMask |= 1 << i;
        } else {
            msgList->readMask &= ~(1 << i);
        }
    }
    msgList->count--;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", removeMessage);
#ifdef SKIP_ASM
/**
 * Removes the first message-list entry holding message @p id, if any.
 *
 * @param id  the message index
 */
extern "C" void removeMessage(int id)
{
    sMessageList* msgList = getMessageList();
    int i;
    for (i = 0; i < msgList->count; i++) {
        if (id == msgList->entries[i].messageId) {
            removeMessageAt(i);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", removeGroupMessages);
#ifdef SKIP_ASM
/**
 * Removes every queued message that belongs to message group @p type.
 *
 * Likely bug: the loop compares an iteration count with the shrinking list count, so after each removal one entry at
 * the end of the list is never examined.
 *
 * @param type  the message group (messageCenter_groupTable index) whose messages are removed
 */
extern "C" void removeGroupMessages(int type)
{
    int n = 0;
    int j = 0;
    sMessageList* messageList = getMessageList();
    for (; n < messageList->count; n++) {
        sMessage* messageEntry = &messageCenter_messageTable[messageList->entries[j].messageId];
        if (type == messageEntry->groupIndex) {
            removeMessageAt(j);
        } else {
            j++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", findMessage);
#ifdef SKIP_ASM
/**
 * Returns the message-list position of message @p id.
 *
 * @param id  the message index
 * @return its position, or -1 when it is not queued
 */
extern "C" int findMessage(int id)
{
    sMessageList* msgList = getMessageList();
    int i;
    for (i = 0; i < msgList->count; i++) {
        if (id == msgList->entries[i].messageId) {
            return i;
        }
    }
    return -1;
}
#endif


//100%
INCLUDE_ASM("fe/messagecenter", getMessageCount__FPv);
#ifdef SKIP_ASM
/**
 * Returns how many messages the human rider's message list holds (its count byte at +0xCC).
 *
 * @return the message count
 */
unsigned char getMessageCount(void* self)
{
    return getMessageList()->count;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", countUnreadMessages);
#ifdef SKIP_ASM
/**
 * Counts the unread messages in the human rider's message list (entries whose read bit at +0xC8 is clear).
 *
 * The pause menu pulses its "NewMail" icon while this is nonzero; the message center prints it as the unread count.
 *
 * @return the number of unread messages
 */
extern "C" int countUnreadMessages()
{
    sMessageList* msgList = getMessageList();
    int n = 0;
    int i;
    for (i = 0; i < msgList->count; i++) {
        int bit = 1 << i;
        if (!(msgList->readMask & bit)) {
            n++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", findUnreadMessage);
#ifdef SKIP_ASM
/**
 * Finds the first unread message in the human rider's message list.
 *
 * @param out  receives the list position when one is found
 * @return its message index (getListMessageId), or -1 when every message is read
 */
extern "C" int findUnreadMessage(int* out)
{
    sMessageList* msgList = getMessageList();
    int i;
    for (i = 0; i < msgList->count; i++) {
        int bit = 1 << i;
        if (!(msgList->readMask & bit)) {
            *out = i;
            return getListMessageId(i);
        }
    }
    return -1;
}
#endif
//100%
INCLUDE_ASM("fe/messagecenter", getNextMessageInGroup);
#ifdef SKIP_ASM
/**
 * Returns the next message of the same group as message @p i: @p i + 1 when that message is in the same group.
 *
 * @param i  the message index
 * @return i + 1, or -1 when message i is the last of its group
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" int getNextMessageInGroup(int i)
{
    sMessage* currentEntry = &messageCenter_messageTable[i];
    int n = i + 1;
    sMessage* followingEntry = &messageCenter_messageTable[n];
    if (followingEntry->groupIndex == currentEntry->groupIndex)
        return n;
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", requestMessageCenter);
#ifdef SKIP_ASM
/**
 * Asks for the message center to open, from a world script (MessageCenterFunc, when not in a network game).
 *
 * When the new race's cGamePath (newRace.cGamePath) is 0, sets cOVState_MESSAGECENTER::openRequest to 0, so the game
 * update triggers overlay 0x22 (the message center) on its next pass, and sets player 0's flag through
 * cBENewPlayerInterface::setHelpDone(player interface, 0, 1); otherwise
 * does nothing.
 */
extern "C" void requestMessageCenter(void)
{
    if (PC_HOOK_HANDLED(freeroam_mission, -1)) // PC: no message center in a multi-rider free ride (pc/net)
        return;
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        cOVState_MESSAGECENTER::openRequest = 0;
        ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->setHelpDone(0, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", canOpenMessageCenter);
#ifdef SKIP_ASM
/**
 * Reports whether a world script may open the message center (ShowMessageIconFunc returns it to the script).
 *
 * Returns false when the new race's cGamePath is not kGAMEPATH_WORLDCIRCUIT or its cGameEvent is
 * kGAMEEVENT_TIME_PEAK1 or kGAMEEVENT_POINTS_PEAK1; otherwise true while player 0's flag read
 * by cBENewPlayerInterface::getHelpDone is still clear (requestMessageCenter sets it).
 *
 * @return true when the message center may be opened, else false
 */
extern "C" bool canOpenMessageCenter(void)
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_WORLDCIRCUIT) {
        return false;
    }
    if (cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_TIME_PEAK1
        || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_POINTS_PEAK1) {
        return false;
    }
    return ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getHelpDone(0) == 0;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageListEntry);
#ifdef SKIP_ASM
/**
 * Returns the address of message-list entry @p index (the list plus 8 bytes per entry).
 *
 * @param index  the entry's index
 * @return the entry's address
 */
extern "C" sMessageListEntry* getMessageListEntry(int index)
{
    return &getMessageList()->entries[index];
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getListMessageId);
#ifdef SKIP_ASM
/**
 * Returns the message index stored in message-list entry @p idx.
 *
 * @param idx  the list position
 * @return the message index (messageCenter_messageTable)
 */
extern "C" int getListMessageId(int idx)
{
    return getMessageList()->entries[idx].messageId;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getListMessageVariant);
#ifdef SKIP_ASM
/**
 * Returns the variant byte stored in message-list entry @p idx.
 *
 * @param idx  the list position
 * @return the subject variant (0xFF for none)
 */
extern "C" unsigned char getListMessageVariant(int idx)
{
    return getMessageList()->entries[idx].variant;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageRow);
#ifdef SKIP_ASM
// PORT: getMessageCount is declared (void*) but never reads its argument; called here with none
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");

/**
 * Returns the message-center row that shows message @p id.
 *
 * The rows list the queued messages newest first, then the FAQ rows (type 4, built by getMessageForRow with collapsed
 * folders as one row). Returns @p id unchanged when cOVState_MESSAGECENTER::expandFoldersFlag is set.
 *
 * @param id  the message index
 * @return the row, or 0xFF when the message is not shown
 */
extern "C" unsigned char getMessageRow(int id)
{
    if (cOVState_MESSAGECENTER::expandFoldersFlag != 0) {
        return id;
    }
    int faqRowCount = countMessageRows(4, 0);
    int queuedCount = getMessageCount_noarg();
    int i;
    for (i = 0; i < faqRowCount + queuedCount; i++) {
        int k = i + 1;
        int idx = queuedCount - k;
        if (idx >= 0) {
            if (getListMessageId(idx) == id) {
                return i;
            }
        } else if (idx + faqRowCount >= 0) {
            if (getMessageForRow(4, ~idx, 1) == id) {
                return i;
            }
        }
    }
    return 0xFF;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueEarningsMessages);
#ifdef SKIP_ASM
/**
 * Queues the earnings messages when an amount of career money would reach a peak's earnings target.
 *
 * Only for rider 0. When peak 1 is locked (cBENewPlayerInterface_isPeakLocked1) and the money earned so far plus @p amt
 * reaches cBERewardInterface::getEarningsTarget(.., 0), sets flag 52 and queues message 247 once; the same for peak 2
 * with target 1, flag 53 and message 248. cRiderMetrix::evAddCash calls it before crediting the money.
 *
 * @param rider  the rider's AI index (only 0 does anything)
 * @param amt    the money about to be credited
 */
extern "C" void queueEarningsMessages(int rider, int amt)
{
    if (rider == 0) {
        cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(11);
        cBERewardInterface* rew = (cBERewardInterface*)cBE::getBE()->getInterface(13);
        cBENewPlayerInterface* pl = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        if (pl->isPeakLocked1(0, 1)) {
            if ((unsigned)(econ->getTotalMoneyEarned1(0) + amt) >= (unsigned)rew->getEarningsTarget(0)
                && isMessageFlagSet(52) == 0) {
                setMessageFlag(52, 1);
                queueMessage(247, 0);
            }
        }
        if (pl->isPeakLocked1(rider, 2)) {
            if ((unsigned)(econ->getTotalMoneyEarned1(rider) + amt) >= (unsigned)rew->getEarningsTarget(1)
                && isMessageFlagSet(53) == 0) {
                setMessageFlag(53, 1);
                queueMessage(0xF8, 0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", queueTrophyMessages);
#ifdef SKIP_ASM
/**
 * Queues the trophy messages for the locked peaks once the human rider owns the needed trophy.
 *
 * Only for player 0. When peak 1 is locked and cBERewardInterface::isTrophyOwned(.., character, 0, 2) is true, sets
 * flag 54 and queues message 249 once; peak 2 with trophy (1, 2), flag 55 and message 250 likewise.
 * cBERewardInterface_awardUser calls it for award categories 11 and 12.
 *
 * @param player  the profile (only 0 does anything)
 */
extern "C" void queueTrophyMessages(int player)
{
    if (player == 0) {
        cBERewardInterface* stats = (cBERewardInterface*)cBE::getBE()->getInterface(13);
        cBENewPlayerInterface* np = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        int charID = np->getRiderCharID(np->getHumanRider(false));
        if (np->isPeakLocked1(player, 1)) {
            if (stats->isTrophyOwned(player, charID, 0, 2) && isMessageFlagSet(54) == 0) {
                setMessageFlag(54, 1);
                queueMessage(249, 0);
            }
        }
        if (np->isPeakLocked1(player, 2)) {
            if (stats->isTrophyOwned(player, charID, 1, 2) && isMessageFlagSet(55) == 0) {
                setMessageFlag(55, 1);
                queueMessage(250, 0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getMessageList);
#ifdef SKIP_ASM
/**
 * Returns the human rider's message list: cBENewPlayerInterface::getRiderMessages(player interface, 0), the character record at +0xE38.
 *
 * The list holds 25 {message, variant byte} entries, a read mask and a count byte (sMessageList). The parameter is
 * not used.
 *
 * @return the message list
 */
sMessageList* getMessageList(void*)
{
    return (sMessageList*)((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getRiderMessages(0);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", isMessageFlagSet);
#ifdef SKIP_ASM
extern "C" int getMessageGroupFlag__21cBENewPlayerInterfaceii(void* iface, int a1, int flag);

/**
 * Reports whether the human rider's message flag number @p group is set (cBENewPlayerInterface::getMessageGroupFlag on the player interface).
 *
 * The flags are the bits of the character record's words at +0xF08.
 *
 * @param group  the message group (flag) index
 * @return true when the flag is set, else false
 */
extern "C" bool isMessageFlagSet(int group)
{
    return getMessageGroupFlag__21cBENewPlayerInterfaceii(cBE::getBE()->getInterface(1), 0, group) != 0;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setMessageFlag);
#ifdef SKIP_ASM
/**
 * Sets or clears the human rider's message flag number @p flagIndex (cBENewPlayerInterface::setMessageGroupFlag on the player interface).
 *
 * @param flagIndex  the flag index
 * @param enabled  nonzero to set the flag, 0 to clear it
 */
extern "C" void setMessageFlag(int flagIndex, int enabled)
{
    ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->setMessageGroupFlag(0, flagIndex, enabled);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", vibratePad);
#ifdef SKIP_ASM
/**
 * Sets the two vibration levels of pad @p idx from two values.
 *
 * Uses PadCache's pad device @p idx. With x' = max(0, 0.91333 x - 18.5185) and y scaled by 0.99167,
 * when the device has 2 actuators (numActuators) sets actuator 0 to max((y - 0.5) / 100, (x' - 2) / 972.22, 0) and
 * actuator 1 to max((y - 70) / 160, (x' - 100) / 5000, 0). Same body as cFEStateOptionsController::vibratePad in
 * fe/festateoptions without its unused state argument. Likely bug: with PadCache null the device stays null and is
 * still called.
 *
 * @param idx  the pad (0 or 1)
 * @param x    the first level input
 * @param y    the second level input
 */
extern "C" void vibratePad(int idx, float x, float y)
{
    signed char i = idx;
    float adjusted = x * 0.91333336f - 18.518518f;
    float clamped = 0.0f;
    if (adjusted >= 0.0f) {
        clamped = adjusted;
    }
    y = y * 0.9916667f;
    cPadDevice* gamepad = 0;
    if (PadCache != 0) {
        gamepad = PadCache->PadDevices[i];
    }
    if (gamepad->numActuators() == cPadDevice::kDualShockActuators) {
        gamepad->setActuator(
            0, MaxOf(MaxOf((y - 0.5f) * 0.01f, (clamped - 2.0f) / kph2cps(35.0f)), 0.0f));
        gamepad->setActuator(
            1, MaxOf(MaxOf((y - 70.0f) * 0.00625f, (clamped - 100.0f) / 5000.0f), 0.0f));
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", __22cOVState_MESSAGECENTERP9cUIEngine12tOVStateEnum);
#ifdef SKIP_ASM
/**
 * Constructs the in-game message center overlay: clears its widget tables and looks up its folder icons.
 *
 * The inline cOVState constructor (fe/ovstate.h) runs cUIState's with @p engine, stores @p id in mOVID, clears
 * mDoneTransition, mAllowPauseMenu and mRemovePDA and copies " " into mszChatBuff. Then the eight-row widget tables
 * (unread mail, FAQ icon, from, subject, number) and the labels, menu, buttons and arrows (not mpNoMessage) are zeroed,
 * and the "folder", "minus folder" and "questmark" textures are looked up in the engine's texture bank
 * (cUITextureBank::getElementByHashname). miMiscData becomes the opening mode: 2 when
 * cOVState_MESSAGECENTER::openRequest is -1, else 0 or 1 by whether new-player hint 7 is set (isMessageFlagSet), which
 * it then sets (setMessageFlag(7, 1)).
 *
 * @param engine  the UI engine (On Tour pEngine)
 * @param id  the overlay's id (On Tour cOVState ctor tOVStateEnum id; the overlay factory passes 0x22)
 */
cOVState_MESSAGECENTER::cOVState_MESSAGECENTER(cUIEngine* engine, tOVStateEnum id) : cOVState(engine, id)
{
    int i;
    for (i = 0; i < 8; i++) {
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
    {
        cUIEngine* eng = mpEngine;
        int nameHash = GetHashValue32("folder");
        mpFolderElem = eng->mTextureBank.getElementByHashname(nameHash);
    }
    {
        cUIEngine* eng = mpEngine;
        int nameHash = GetHashValue32("minus folder");
        mpMinusFolderElem = eng->mTextureBank.getElementByHashname(nameHash);
    }
    {
        cUIEngine* eng = mpEngine;
        int nameHash = GetHashValue32("questmark");
        mpQuestionMarkElem = eng->mTextureBank.getElementByHashname(nameHash);
    }
    if (~cOVState_MESSAGECENTER::openRequest != 0) {
        if (isMessageFlagSet(7) != 0)
            miMiscData = 0;
        else
            miMiscData = 1;
        setMessageFlag(7, 1);
    } else {
        miMiscData = 2;
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onCreateScreen__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
// PORT: getMessageCount is declared (void*) but never reads its argument; called here with none
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");
extern "C" void fillRows__22cOVState_MESSAGECENTER(cOVState_MESSAGECENTER*);
extern "C" void showMessageCounts__22cOVState_MESSAGECENTER(cOVState_MESSAGECENTER*);
extern "C" void updateButtons__22cOVState_MESSAGECENTER(cOVState_MESSAGECENTER*);
extern "C" void updateScrollArrows__22cOVState_MESSAGECENTER(cOVState_MESSAGECENTER*);

/**
 * Creates the message center's screen and fills it (vtable entry 4, onCreateScreen).
 *
 * Adds the "112messagecenter" screen (cUIEngine_addScreenByHashName), keeps it in mpMessageScreen and plays its first
 * frame, runs cOVState::onCreateScreen, adds the PDA template in opening modes 0 and 1 (miMiscData), zeroes
 * mScrollOffset, sizes the menu to the queued messages plus every FAQ row (cUIMenu::setScrollableMenu), refreshes the
 * rows, labels, buttons and arrows (cOVState_MESSAGECENTER::fillRows, cOVState_MESSAGECENTER::showMessageCounts,
 * cOVState_MESSAGECENTER::updateButtons, cOVState_MESSAGECENTER::updateScrollArrows) and sets
 * cOVState_MESSAGECENTER::openFlag (message center open).
 */
void cOVState_MESSAGECENTER::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("112messagecenter"), 0);
    mpMessageScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    int mode = miMiscData;
    if (mode == 0) {
        goto add;
    }
    if (mode == 1) {
    add:
        cOVStateManager_addPDATemplate();
    }
    mScrollOffset = 0;
    int n = getMessageCount_noarg();
    n += countMessageRows(4, 1);
    mpMenu->setScrollableMenu((unsigned char)n);
    this->fillRows();
    this->showMessageCounts();
    this->updateButtons();
    this->updateScrollArrows();
    cOVState_MESSAGECENTER::openFlag = 1;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onDestroyScreen__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
/**
 * Closes the message center's screen (vtable entry 5, onDestroyScreen).
 *
 * In opening modes 0 and 1 (miMiscData) sets message flag 7 (mode 0) or clears it (mode 1), removes the PDA template
 * and restores cPauseState_Flags from the saved pause-state stack (cPauseState_Stack, cPauseState_StackIdx, cPauseState_FlagsTable); then runs
 * cOVState::onDestroyScreen.
 */
void cOVState_MESSAGECENTER::onDestroyScreen()
{
    int openMode = miMiscData;
    if (openMode == 1) {
        setMessageFlag(7, 0);
        cOVStateManager_removePDATemplate();
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
    } else if (openMode == 0) {
        setMessageFlag(7, 1);
        cOVStateManager_removePDATemplate();
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
    }
    cOVState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetCreate__22cOVState_MESSAGECENTERP8cUIThing);
#ifdef SKIP_ASM
/**
 * Binds the message center's widgets by their hashed names as the screen creates them (vtable entry 18,
 * onWidgetCreate).
 *
 * Stores "ps2sq", "btext3", "ps2x", "btext1", "TotalMessagesLabel", "UnreadMessagesLabel", "MenuFroms", "arr_down",
 * "arr_up" and "NoMessage" (hidden) in their fields, hides "MessageView", and fills the eight-row tables from
 * "UnreadMail%d", "FAQIcon%d", "From%d", "Subject%d" (also setEllipses(1), vtable entry 27) and "Number%d".
 *
 * @param w  the widget being created (matched by its mHashName)
 */
void cOVState_MESSAGECENTER::onWidgetCreate(cUIThing* w)
{
    char buf[32];
    int widgetHash = w->mHashName;
    if (widgetHash == GetHashValue32(cOVState_MESSAGECENTER::squareButtonName))
        mpButtonSquare = w;
    else if (widgetHash == GetHashValue32("btext3"))
        mpButtonText3 = w;
    if (widgetHash == GetHashValue32(cOVState_MESSAGECENTER::crossButtonWidgetName)) {
        mpButtonCross = w;
        return;
    }
    if (widgetHash == GetHashValue32("btext1")) {
        mpButtonText1 = (cUIText*)w;
        return;
    }
    if (widgetHash == GetHashValue32("TotalMessagesLabel")) {
        mpTotalMessagesLabel = (cUIText*)w;
        return;
    }
    if (widgetHash == GetHashValue32("UnreadMessagesLabel")) {
        mpUnreadMessagesLabel = (cUIText*)w;
        return;
    }
    if (widgetHash == GetHashValue32("MessageView")) {
        w->setVisible(0);
        return;
    }
    if (widgetHash == GetHashValue32("MenuFroms")) {
        mpMenu = (cUIMenu*)w;
        return;
    }
    if (widgetHash == GetHashValue32("arr_down")) {
        mpArrowDown = w;
        return;
    }
    if (widgetHash == GetHashValue32("arr_up")) {
        mpArrowUp = w;
        return;
    }
    if (widgetHash == GetHashValue32("NoMessage")) {
        mpNoMessage = w;
        w->setVisible(0);
        return;
    }
    for (int i = 0; i < 8; i++) {
        sprintf(buf, "UnreadMail%d", i);
        if (widgetHash == GetHashValue32(buf)) {
            mpUnreadMail[i] = w;
            break;
        }
        sprintf(buf, "FAQIcon%d", i);
        if (widgetHash == GetHashValue32(buf)) {
            mpFAQIcon[i] = w;
            return;
        }
        sprintf(buf, "From%d", i);
        if (widgetHash == GetHashValue32(buf)) {
            mpFrom[i] = (cUIText*)w;
            return;
        }
        sprintf(buf, "Subject%d", i);
        if (widgetHash == GetHashValue32(buf)) {
            mpSubject[i] = (cUIText*)w;
            ((cUIText*)w)->setEllipses(true);
            return;
        }
        sprintf(buf, "Number%d", i);
        if (widgetHash == GetHashValue32(buf)) {
            mpNumber[i] = (cUIText*)w;
            return;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/messagecenter", onGainFocus__22cOVState_MESSAGECENTERP8cUIState);
#ifdef SKIP_ASM
extern "C" void openViewPopup__22cOVState_MESSAGECENTERii(cOVState_MESSAGECENTER* self, int a1, int a2);


/**
 * Focuses the message center's menu and, when it opened by itself, shows message 37 (vtable entry 6, onGainFocus).
 *
 * In opening modes 0 and 1 (miMiscData) selects the row of message 37 (getMessageRow), focuses the menu (setFocus(1),
 * vtable entry 7) and opens the view popup for message 37 with number -1 (cOVState_MESSAGECENTER::openViewPopup); otherwise only focuses the
 * menu.
 */
void cOVState_MESSAGECENTER::onGainFocus(cUIState*)
{
    int state = miMiscData;
    if (state == 0) {
        goto reset;
    }
    if (state == 1) {
    reset:
        mpMenu->setSelectedByIndex(getMessageRow(37));
        cUIMenu* menu = mpMenu;
        menu->setFocus(1);
        this->openViewPopup(37, -1);
    } else {
        cUIMenu* menu = mpMenu;
        menu->setFocus(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetEvent__22cOVState_MESSAGECENTERP8cUIThingUi);
#ifdef SKIP_ASM
struct cUIScreen;

// PORT: getMessageCount is declared (void*) but never reads its argument; called here with none
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");
extern "C" void deleteMessage__22cOVState_MESSAGECENTERi(cOVState_MESSAGECENTER* self, int idx);

/**
 * Handles the message center's widget events (vtable entry 19, onWidgetEvent).
 *
 * kONNEXT (select): on a queued-message row marks it read and opens the view popup with its row number (cOVState_MESSAGECENTER::openViewPopup);
 * on a FAQ row either toggles the folder (when the row is a folder's first message: flips the group's message flag and
 * refreshes rows, arrows and buttons) or opens the view popup. kONOPTION: clears mbMessageDeleted and, on a queued row,
 * deletes that message (cOVState_MESSAGECENTER::deleteMessage) and sets mbMessageDeleted, then refreshes the buttons. kONPREV: plays the
 * screen's "TransitionOut" frame, calls cUIStateStack::pop(mpEngine + 0x18, 1) and clears
 * cOVState_MESSAGECENTER::openFlag. kONGAINFOCUS: calls setCached(0) on the eight subject texts. Ignores a null @p
 * widget.
 *
 * @param widget  the widget (a row's From text holds its message index in mMiscData)
 * @param event   the widget event
 */
void cOVState_MESSAGECENTER::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget == 0) {
        return;
    }
    sMessageList* list = getMessageList();
    int faqRowCount = countMessageRows(4, 1);
    int queuedCount = getMessageCount_noarg();
    switch (event) {
    case cUIState::kONNEXT:
        if (faqRowCount + queuedCount > 0) {
            int k = mpMenu->mScrollItemCurrent;
            int idx = queuedCount - k - 1;
            if (idx >= 0) {
                int id = getListMessageId(idx);
                list->readMask |= 1 << idx;
                this->openViewPopup(id, k + 1);
            } else if (idx + faqRowCount >= 0) {
                int w = widget->mMiscData;
                sMessage* messageEntry = &messageCenter_messageTable[w];
                sMessageGroup* groupEntry = &messageCenter_groupTable[messageEntry->groupIndex];
                if (groupEntry->isFolder != 0 && w == groupEntry->start) {
                    setMessageFlag(messageEntry->groupIndex, !isMessageFlagSet(messageEntry->groupIndex));
                    this->fillRows();
                    this->updateScrollArrows();
                    this->updateButtons();
                } else {
                    this->openViewPopup(w, k + 1);
                }
            }
        }
        break;
    case cUIState::kONOPTION:
        mbMessageDeleted = 0;
        if (queuedCount > 0) {
            int idx = queuedCount - mpMenu->mScrollItemCurrent - 1;
            if (idx >= 0) {
                this->deleteMessage(idx);
                mbMessageDeleted = 1;
            }
            this->updateButtons();
        }
        break;
    case cUIState::kONPREV: {
        int outFrame = mpMessageScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (outFrame != cUIScreen::kNoFrame) {
            mpMessageScreen->playFrame(outFrame, 1);
        }
        mpEngine->mStateStack.pop(1);
        cOVState_MESSAGECENTER::openFlag = 0;
        break;
    }
    case cUIState::kONGAINFOCUS: {
        int i;
        for (i = 0; i < 8; i++) {
            mpSubject[i]->setCached(false);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", updateButtons__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
// PORT: getMessageCount is declared (void*) but never reads its argument; called here with none
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");
extern "C" void hideWidget__22cOVState_MESSAGECENTERP8cUIThing(cOVState_MESSAGECENTER* self, cUIThing* obj);
extern "C" void showWidget__22cOVState_MESSAGECENTERP8cUIThing(cOVState_MESSAGECENTER* self, cUIThing* obj);


/**
 * Updates the message center's buttons for the selected row.
 *
 * On a queued-message row shows the square button and "btext3" and labels "btext1" kT_BTNView. On a FAQ row hides them
 * and labels "btext1" kT_BTNCollapse or kT_BTNExpand on a folder's first message (by the folder's message flag), else
 * kT_BTNView.
 */
void cOVState_MESSAGECENTER::updateButtons()
{
    int base = mpMenu->mScrollItemCurrent;
    int diff = getMessageCount_noarg() - base;
    if (diff - 1 >= 0) {
        showWidget(mpButtonSquare);
        showWidget(mpButtonText3);
        if (mpButtonText1 != 0)
            mpButtonText1->setUnicodeStringByID(GetHashValue32("kT_BTNView"));
    } else {
        hideWidget(mpButtonSquare);
        hideWidget(mpButtonText3);
        if (mpButtonText1 != 0) {
            int id = getMessageForRow(4, -diff, 1);
            sMessage* messageEntry = &messageCenter_messageTable[id];
            int groupIndex = messageEntry->groupIndex;
            sMessageGroup* groupEntry = &messageCenter_groupTable[groupIndex];
            if (id == groupEntry->start) {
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

/**
 * Answers the message center menu's events (vtable entry 20, onWidgetMenu).
 *
 * kSCROLLUPDATE stores @p value in mScrollOffset and refreshes arrows and rows; kSCROLLCHANGE refreshes the buttons;
 * kONOPTION reports whether mbMessageDeleted is set; kONNEXT and kONPREVIOUS return 1 and kONMISC returns 0.
 *
 * @param widget  the menu
 * @param event   the menu event
 * @param value   the event's value (the new scroll offset for kSCROLLUPDATE)
 * @return 257 for kSCROLLUPDATE, kSCROLLCHANGE and others, the answers above otherwise
 */
int cOVState_MESSAGECENTER::onWidgetMenu(cUIMenu* widget, unsigned int event, unsigned int value)
{
    switch (event) {
    case cUIMenu::kSCROLLUPDATE:
        mScrollOffset = value;
        this->updateScrollArrows();
        this->fillRows();
        break;
    case cUIMenu::kSCROLLCHANGE:
        this->updateButtons();
        return 257;
    case cUIMenu::kONMISC:
        return 0;
    case cUIMenu::kONOPTION:
        return mbMessageDeleted != 0;
    case cUIMenu::kONNEXT:
    case cUIMenu::kONPREVIOUS:
        return 1;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onPopupEvent__22cOVState_MESSAGECENTERP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Refreshes the message center when its view popup closes (vtable entry 17, onPopupEvent).
 *
 * On kONSCREENPOPUPPREV (sent by the view popup) refreshes the rows and the count labels (cOVState_MESSAGECENTER::fillRows, cOVState_MESSAGECENTER::showMessageCounts)
 * and calls cUIStateStack::pop(mpEngine + 0x18, 1).
 *
 * @param popup  the popup
 * @param event  the popup event
 */
void cOVState_MESSAGECENTER::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (event == cUIState::kONSCREENPOPUPPREV) {
        this->fillRows();
        this->showMessageCounts();
        mpEngine->mStateStack.pop(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", updateScrollArrows__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
// PORT: getMessageCount is declared (void*) but never reads its argument; called here with none
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");


/**
 * Shows or hides the message center's scroll arrows.
 *
 * mpArrowUp is shown while mScrollOffset is not 0; mpArrowDown while mScrollOffset + 8 is below the row count (the
 * queued messages plus the FAQ rows, every FAQ row when cOVState_MESSAGECENTER::expandFoldersFlag is set).
 */
void cOVState_MESSAGECENTER::updateScrollArrows()
{
    if (mScrollOffset == 0) {
        cUIThing* arrowWidget = mpArrowUp;
        arrowWidget->setVisible(0);
    } else {
        cUIThing* arrowWidget = mpArrowUp;
        arrowWidget->setVisible(1);
    }
    int n;
    if (cOVState_MESSAGECENTER::expandFoldersFlag != 0) {
        n = getMessageCount_noarg();
        n += countMessageRows(4, 1);
    } else {
        n = getMessageCount_noarg();
        n += countMessageRows(4, 0);
    }
    if (mScrollOffset + 8 >= n) {
        cUIThing* arrowWidget = mpArrowDown;
        arrowWidget->setVisible(0);
    } else {
        cUIThing* arrowWidget = mpArrowDown;
        arrowWidget->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", showMessageCounts__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
// PORT: getMessageCount is declared (void*) but never reads its argument; called here with none
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);


/**
 * Prints the message center's total and unread counts.
 *
 * Formats kT_OVRCMNTotalMsg with the queued message count and kT_OVRCMNUnread with the unread count (countUnreadMessages),
 * each looked up through the front-end locale (vtable entry 4) and written with sprintf1 into mpTotalMessagesLabel and
 * mpUnreadMessagesLabel when present.
 */
void cOVState_MESSAGECENTER::showMessageCounts()
{
    unsigned short buf[0x38];
    if (mpTotalMessagesLabel != 0) {
        cFELocale* locale = SSXApp->FELocale;
        unsigned short* fmt = locale->getStringByHash(GetHashValue32("kT_OVRCMNTotalMsg"));
        sprintf1(buf, fmt, getMessageCount_noarg());
        mpTotalMessagesLabel->setUnicodeString(buf);
    }
    if (mpUnreadMessagesLabel != 0) {
        cFELocale* locale = SSXApp->FELocale;
        unsigned short* fmt = locale->getStringByHash(GetHashValue32("kT_OVRCMNUnread"));
        sprintf1(buf, fmt, countUnreadMessages());
        mpUnreadMessagesLabel->setUnicodeString(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", hideWidget__22cOVState_MESSAGECENTERP8cUIThing);
#ifdef SKIP_ASM
/**
 * Hides a widget (vtable entry 9, setVisible, with 0); does nothing for null.
 *
 * @param obj  the widget
 */
void cOVState_MESSAGECENTER::hideWidget(cUIThing* obj)
{
    if (obj != 0) {
        obj->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", showWidget__22cOVState_MESSAGECENTERP8cUIThing);
#ifdef SKIP_ASM
/**
 * Shows a widget (vtable entry 9, setVisible, with 1); does nothing for null.
 *
 * @param obj  the widget
 */
void cOVState_MESSAGECENTER::showWidget(cUIThing* obj)
{
    if (obj != 0) {
        obj->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", fillRows__22cOVState_MESSAGECENTER);
#ifdef SKIP_ASM
// PORT: getMessageCount is declared (void*) but never reads its argument; called here with none
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");

/**
 * Rebuilds the message center's eight visible rows.
 *
 * With no rows hides the "MessageNumbers", "MessageFroms", "MessageSubjects", "UnreadMailBitmaps" and
 * "MessageHighlights" groups, shows "NoMessages" and hides the buttons. Otherwise shows them and fills the rows from
 * mScrollOffset: queued messages newest first (cOVState_MESSAGECENTER::fillRow with the list position and the entry's variant), then FAQ
 * rows (cOVState_MESSAGECENTER::fillRow with -1 and cOVState_MESSAGECENTER::getFAQSubjectVariant's variant), hiding a row's widgets past the end. Finally resets the
 * menu's item count (cUIMenu::setScrollableMenu) while keeping its selected row (+0x95) and stores the scroll offset's
 * low byte in the menu's +0x98.
 *
 */
void cOVState_MESSAGECENTER::fillRows()
{
    int online;
    if (cOVState_MESSAGECENTER::expandFoldersFlag) {
        online = countMessageRows(4, 1);
    } else {
        online = countMessageRows(4, 0);
    }
    int local = getMessageCount_noarg();
    int total = local + online;
    int sel;
    if (total == 0) {
        sel = 0;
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
        sel = total;
        showObjSafe("MessageFroms");
        showObjSafe("MessageSubjects");
        showObjSafe("UnreadMailBitmaps");
        hideObjSafe("NoMessages");
        showWidget(mpButtonCross);
        showWidget(mpButtonText1);
        for (int i = 0; i < 8; i++) {
            int n = i + 1;
            int k = local - mScrollOffset - n;
            if (k >= 0) {
                int messageIndex = getListMessageId(k);
                fillRow(k, i, messageIndex, getListMessageVariant(k));
            } else if (k + online >= 0) {
                int nk = ~k;
                int faqMessage;
                if (cOVState_MESSAGECENTER::expandFoldersFlag) {
                    faqMessage = getMessageForRow(4, nk, 0);
                } else {
                    faqMessage = getMessageForRow(4, nk, 1);
                }
                fillRow(-1, i, faqMessage, getFAQSubjectVariant(faqMessage));
            } else {
                hideWidget(mpUnreadMail[i]);
                hideWidget(mpFAQIcon[i]);
                hideWidget(mpFrom[i]);
                hideWidget(mpNumber[i]);
                hideWidget(mpSubject[i]);
            }
        }
    }
    unsigned char keep = mpMenu->mScrollItemCurrent;
    mpMenu->setScrollableMenu(sel);
    mpMenu->mScrollItemCurrent = keep;
    unsigned char scrollByte = mScrollOffset;
    mpMenu->mScrollItemOffset = scrollByte;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getFAQSubjectVariant__22cOVState_MESSAGECENTERi);
#ifdef SKIP_ASM
/**
 * Returns the subject variant of a FAQ-row message when cOVState_MESSAGECENTER::expandFoldersFlag is set.
 *
 * For a message of kind 1 (+0x8) takes its position in its category (getMessagePositionInCategory) and reduces it by the group's
 * category: 3 gives (position / 2) mod 10, 5 mod 11, 4 mod 10, 8 mod 4, others 0. Same rule as cOVState_ViewPopup::getSubjectVariant.
 *
 * @param idx  the message index
 * @return the variant, or 0xFF when cOVState_MESSAGECENTER::expandFoldersFlag is clear or the message is not of kind 1
 */
int cOVState_MESSAGECENTER::getFAQSubjectVariant(int idx)
{
    unsigned char variant = 0xFF;
    if (cOVState_MESSAGECENTER::expandFoldersFlag == 0) {
        return 0xFF;
    }
    sMessage* messageEntry = &messageCenter_messageTable[idx];
    if (messageEntry->kind == 1) {
        int position = getMessagePositionInCategory(idx);
        int div = 1;
        sMessageGroup* groupEntry = &messageCenter_groupTable[messageEntry->groupIndex];
        switch (groupEntry->category) {
        case 3:
            div = 10;
            position = position / 2;
            break;
        case 5:
            div = 11;
            break;
        case 4:
            div = 10;
            break;
        case 8:
            div = 4;
            break;
        }
        variant = position % div;
    }
    return variant;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/messagecenter", fillRow__22cOVState_MESSAGECENTERiiiUc);
#ifdef SKIP_ASM
extern "C" void setRowSubject__22cOVState_MESSAGECENTERiiUc(cOVState_MESSAGECENTER* self, int slot, int id, unsigned char sub);



static inline void setTexture_4C78(cUIIcon* icon, const cTextureElement* elem, int textureId)
{
    icon->mTextureID = textureId;
    icon->mpTextureElem = elem;
}

/**
 * Fills one row of the message center with a message.
 *
 * For a FAQ row (@p idx -1) hides the unread icon and shows the FAQ icon, textured (+0x7C) as a closed folder
 * (mpFolderElem), an open folder (mpMinusFolderElem, folder flag set) or a question mark (mpQuestionMarkElem, not a
 * folder's first message); for a queued message shows the unread icon while its read bit (+0xC8) is clear and hides the
 * FAQ icon. The number reads "+", "-" or " >" on folder rows, else "%d." with mScrollOffset + @p slot + 1. From gets
 * the sender's name (getMessageSenderName) and keeps @p id at +0x18. The subject is cOVState_MESSAGECENTER::setRowSubject's variant text for messages
 * of kind 1, else the message's subject id (+0x10).
 *
 * @param idx    the message-list position, or -1 for a FAQ row
 * @param slot   the row (0-7)
 * @param id     the message index (messageCenter_messageTable)
 * @param sub    the subject variant
 */
void cOVState_MESSAGECENTER::fillRow(int idx, int slot, int id, unsigned char sub)
{
    char buf[16];
    sMessage* messageEntry = &messageCenter_messageTable[id];
    sMessageGroup* groupEntry = &messageCenter_groupTable[messageEntry->groupIndex];
    sMessageList* messageList = getMessageList(this);
    if (idx == -1) {
        if (groupEntry->isFolder != 0) {
            if (id == groupEntry->start) {
                if (isMessageFlagSet(messageEntry->groupIndex) == 0)
                    setTexture_4C78((cUIIcon*)mpFAQIcon[slot], mpFolderElem, idx);
                else
                    setTexture_4C78((cUIIcon*)mpFAQIcon[slot], mpMinusFolderElem, idx);
            } else {
                setTexture_4C78((cUIIcon*)mpFAQIcon[slot], mpQuestionMarkElem, idx);
            }
        }
        hideWidget(mpUnreadMail[slot]);
        showWidget(mpFAQIcon[slot]);
    } else {
        int mask = 1 << idx;
        if (messageList->readMask & mask) {
            hideWidget(mpUnreadMail[slot]);
            hideWidget(mpFAQIcon[slot]);
        } else {
            showWidget(mpUnreadMail[slot]);
            hideWidget(mpFAQIcon[slot]);
        }
    }
    if (mpNumber[slot] != 0) {
        if (groupEntry->isFolder != 0) {
            if (id == groupEntry->start) {
                if (isMessageFlagSet(messageEntry->groupIndex) == 0)
                    sprintf(buf, "+");
                else
                    sprintf(buf, "-");
            } else {
                sprintf(buf, " >");
            }
        } else {
            sprintf(buf, "%d.", mScrollOffset + slot + 1);
        }
        mpNumber[slot]->setAsciiString(buf);
        mpNumber[slot]->setVisible(1);
    }
    if (mpFrom[slot] != 0) {
        mpFrom[slot]->setUnicodeStringByID(getMessageSenderName(messageEntry->sender));
        mpFrom[slot]->setVisible(1);
        mpFrom[slot]->mMiscData = id;
    }
    if (messageEntry->kind == 1) {
        setRowSubject(slot, id, sub);
    } else if (mpSubject[slot] != 0) {
        mpSubject[slot]->setUnicodeStringByID(messageEntry->subject);
        mpSubject[slot]->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setRowSubject__22cOVState_MESSAGECENTERiiUc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;
extern "C" unsigned char getSubjectVariant__18cOVState_ViewPopupi(cOVState_ViewPopup* self, int idx);



/**
 * Sets a message-center row's subject to the text for a message's variant.
 *
 * Builds the string id from the message's category: kT_MSGSubjectBCFinishLoss%d / Win%d (odd / even messages 115-138)
 * for category 3, Aggression%d (5), Foreshadow%d (4), BeatThePeak%d (8), formatted with @p lvl, and sets it on
 * mpSubject[@p slot] (GetHashValue32) and shows it. Likely bug: for any other message the buffer is hashed without
 * being written.
 *
 * @param slot  the row (0-7)
 * @param id    the message index
 * @param lvl   the variant number
 */
void cOVState_MESSAGECENTER::setRowSubject(int slot, int id, unsigned char lvl)
{
    char buf[48];
    if (isMessageInCategory(3, id)) {
        switch (id) {
        case 115: case 117: case 119: case 121: case 123: case 125: case 0x7F: case 129: case 131: case 133: case 135: case 137:
            sprintf(buf, "kT_MSGSubjectBCFinishLoss%d", lvl);
            break;
        case 116: case 118: case 0x78: case 122: case 0x7C: case 0x7E: case 0x80: case 130: case 132: case 134: case 136: case 138:
            sprintf(buf, "kT_MSGSubjectBCFinishWin%d", lvl);
            break;
        }
    } else if (isMessageInCategory(5, id)) {
        sprintf(buf, "kT_MSGSubjectAggression%d", lvl);
    } else if (isMessageInCategory(4, id)) {
        sprintf(buf, "kT_MSGSubjectForeshadow%d", lvl);
    } else if (isMessageInCategory(8, id)) {
        sprintf(buf, "kT_MSGSubjectBeatThePeak%d", lvl);
    }
    cOVState_MESSAGECENTER* view = this;
    if (view->mpSubject[slot] != 0) {
        (view->mpSubject[slot])->setUnicodeStringByID(GetHashValue32(buf));
        cUIText* textObj = view->mpSubject[slot];
        textObj->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", openViewPopup__22cOVState_MESSAGECENTERii);
#ifdef SKIP_ASM
extern "C" void* __18cOVState_ViewPopupP9cUIEngineP22cOVState_MESSAGECENTERii(cOVState_ViewPopup* self, cUIEngine* a1, cOVState_MESSAGECENTER* owner, int a3, int a4);

/**
 * Opens the view popup for a message.
 *
 * Allocates a cOVState_ViewPopup (0x70 bytes, cMemMan_alloc), constructs it (cOVState_ViewPopup::cOVState_ViewPopup
 * with mpEngine, this, @p messageIndex, @p messageNumber) and pushes it (cUIStateStack::pushPopup) on the state stack
 * of the engine of mpMessageScreen's state.
 *
 * @param messageIndex  the message index (the popup's miMessage)
 * @param messageNumber  the number to show (miNumber; -1 from onGainFocus)
 */
void cOVState_MESSAGECENTER::openViewPopup(int messageIndex, int messageNumber)
{
    void* item = new ("cOVState_ViewPopup", 0, 0) cOVState_ViewPopup(mpEngine, this, messageIndex, messageNumber);
    mpMessageScreen->mpState->mpEngine->mStateStack.pushPopup((cUIState*)item);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/messagecenter", deleteMessage__22cOVState_MESSAGECENTERi);
#ifdef SKIP_ASM
// PORT: getMessageCount is declared (void*) but never reads its argument; called here with none
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");

/**
 * Deletes a queued message from the message center and refreshes it.
 *
 * Removes list entry @p idx (removeMessageAt), moves the menu's selected row (mScrollItemCurrent) back by one when it is
 * now past the end, then refreshes the rows, labels and arrows.
 *
 * @param idx  the message-list position
 */
void cOVState_MESSAGECENTER::deleteMessage(int idx)
{
    removeMessageAt(idx);
    int cur = mpMenu->mScrollItemCurrent;
    int n = countMessageRows(4, 1);
    n += getMessageCount_noarg();
    if (cur >= n) {
        cur--;
    }
    mpMenu->mScrollItemCurrent = cur;
    fillRows();
    showMessageCounts();
    updateScrollArrows();
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", __18cOVState_ViewPopupP9cUIEngineP22cOVState_MESSAGECENTERii);
#ifdef SKIP_ASM
/**
 * Constructs the popup that shows one saved message (screen "113ViewMessage").
 *
 * Runs the cUIState constructor (cUIState_cUIState1), stores the message index and number, cOVState_ViewPopup_vtbl, and
 * zeroes every widget pointer.
 *
 * @param engine  the UI engine (the message center's mpEngine)
 * @param owner  the parent state (the cOVState_MESSAGECENTER)
 * @param message  the message's index in the saved list messageCenter_messageTable (miMessage)
 * @param number  the number shown for it (miNumber)
 */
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
/**
 * Opens the message view popup's "113ViewMessage" screen into mpScreen and plays its frame 0.
 */
void cOVState_ViewPopup::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("113ViewMessage"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif


//100%
INCLUDE_ASM("fe/messagecenter", cOVState_ViewPopup_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Runs one frame of the message view popup: only the cUIState update (cUIState::onUpdate).
 */
void cOVState::ViewPopup_onUpdate()
{
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onGainTransition__18cOVState_ViewPopupb);
#ifdef SKIP_ASM
extern "C" void fillMessage__18cOVState_ViewPopup(cOVState_ViewPopup* self);

/**
 * Fills the message view the first time it gains focus (cOVState_ViewPopup::fillMessage: number, sender, subject, body and buttons).
 *
 * @param on  nonzero on the first transition (On Tour bFirstTime)
 * @return always 0
 */
bool cOVState_ViewPopup::onGainTransition(bool on)
{
    if (on != 0) {
        this->fillMessage();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetCreate__18cOVState_ViewPopupP8cUIThing);
#ifdef SKIP_ASM
/**
 * Shows each of the message view's widgets as it is created and binds the ones it fills.
 *
 * Every widget is shown (setVisible, slot 9). "From", "Subject", "NumberLabel", "Number", "MV_KeepMessage", the square
 * button (cOVState_MESSAGECENTER::squareButtonName), "MV_DeleteMessage" and "MessageLine0" are stored in their
 * members; the menu "MenuDummy" gets mAttrMenu.mDisableDirSound (bit 3 of the word at 0x90).
 *
 * @param widget  the widget being created (On Tour pWidget)
 */
void cOVState_ViewPopup::onWidgetCreate(cUIThing* widget)
{
    int nameHash = widget->mHashName;
    widget->setVisible(1);
    if (nameHash == GetHashValue32("From")) {
        mpFrom = (cUIText*)widget;
    } else if (nameHash == GetHashValue32("Subject")) {
        mpSubject = (cUIText*)widget;
    } else if (nameHash == GetHashValue32("NumberLabel")) {
        mpNumberLabel = (cUIText*)widget;
    } else if (nameHash == GetHashValue32("Number")) {
        mpNumber = (cUIText*)widget;
    } else if (nameHash == GetHashValue32("MV_KeepMessage")) {
        mpKeepMessage = (cUIText*)widget;
    } else if (nameHash == GetHashValue32(cOVState_MESSAGECENTER::squareButtonName)) {
        mpButtonSquare = widget;
    } else if (nameHash == GetHashValue32("MV_DeleteMessage")) {
        mpDeleteMessage = widget;
    } else if (nameHash == GetHashValue32("MessageLine0")) {
        mpMessageLine0 = (cUIText*)widget;
    } else if (nameHash == GetHashValue32("MenuDummy")) {
        ((cUIMenu*)widget)->mAttrMenu.mDisableDirSound = 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/messagecenter", fillMessage__18cOVState_ViewPopup);
#ifdef SKIP_ASM
extern "C" void setSubject__18cOVState_ViewPopupi(cOVState_ViewPopup* self, int idx);
extern "C" void setBody__18cOVState_ViewPopupi(cOVState_ViewPopup* self, int idx);

/**
 * Fills the view popup with its message (miMessage).
 *
 * For a FAQ message (group type 4) hides the square button and mpDeleteMessage and sets mpKeepMessage to kT_BTNKeepMsg.
 * mpNumber shows kT_MSGFAQNumber with the message's position in its category (getMessagePositionInCategory) for FAQ messages, else
 * miNumber ("%d"). mpFrom gets the sender's name (getMessageSenderName); then the subject (cOVState_ViewPopup::setSubject) and the body
 * (cOVState_ViewPopup::setBody) are set.
 */
void cOVState_ViewPopup::fillMessage()
{
    sMessage* messageEntry = &messageCenter_messageTable[miMessage];
    sMessageGroup* groupEntry = &messageCenter_groupTable[messageEntry->groupIndex];
    if (groupEntry->type == kMessageGroupFAQ) {
        cUIThing* buttonWidget = mpButtonSquare;
        if (buttonWidget != 0) {
            buttonWidget->setVisible(0);
        }
        buttonWidget = mpDeleteMessage;
        if (buttonWidget != 0) {
            buttonWidget->setVisible(0);
        }
        if (mpKeepMessage != 0) {
            mpKeepMessage->setUnicodeStringByID(GetHashValue32("kT_BTNKeepMsg"));
        }
    }
    if (mpNumber != 0) {
        if (groupEntry->type == kMessageGroupFAQ) {
            unsigned short buf[0x18];
            cFELocale* mgr = SSXApp->FELocale;
            unsigned short* fmt = mgr->getStringByHash(GetHashValue32("kT_MSGFAQNumber"));
            sprintf1(buf, fmt, getMessagePositionInCategory(miMessage));
            mpNumber->setUnicodeString(buf);
        } else {
            char buf[0x30];
            sprintf(buf, "%d", miNumber);
            mpNumber->setAsciiString(buf);
        }
    }
    if (mpFrom != 0) {
        mpFrom->setUnicodeStringByID(getMessageSenderName(messageEntry->sender));
    }
    setSubject(miMessage);
    setBody(miMessage);
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setSubject__18cOVState_ViewPopupi);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void setVariantSubject__18cOVState_ViewPopupi(cOVState_ViewPopup* self, int idx);

/**
 * Sets the view popup's subject: the variant text (cOVState_ViewPopup::setVariantSubject) for messages of kind 1, else the subject id (+0x10).
 *
 * @param idx  the message index
 */
void cOVState_ViewPopup::setSubject(int idx)
{
    sMessage* messageEntry = &messageCenter_messageTable[idx];
    if (messageEntry->kind == 1) {
        setVariantSubject(idx);
    } else {
        cUIText* uiText = mpSubject;
        if (uiText != 0) {
            uiText->setUnicodeStringByID(messageEntry->subject);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setVariantSubject__18cOVState_ViewPopupi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Sets the view popup's subject to the text for a message's variant.
 *
 * The variant is cOVState_ViewPopup::getSubjectVariant's when cOVState_MESSAGECENTER::expandFoldersFlag is set, else
 * the one stored with the queued message (getListMessageVariant of
 * its list position). The string id is built as in cOVState_MESSAGECENTER::setRowSubject (BCFinishLoss / Win, Aggression, Foreshadow,
 * BeatThePeak) and set on mpSubject.
 *
 * @param id  the message index
 */
void cOVState_ViewPopup::setVariantSubject(int id)
{
    char buf[32];
    unsigned char lvl;
    if (cOVState_MESSAGECENTER::expandFoldersFlag != 0) {
        lvl = getSubjectVariant(id);
    } else {
        lvl = getListMessageVariant(findMessage(id));
    }
    if (isMessageInCategory(3, id)) {
        switch (id) {
        case 115: case 117: case 119: case 121: case 123: case 125: case 0x7F: case 129: case 131: case 133: case 135: case 137:
            sprintf(buf, "kT_MSGSubjectBCFinishLoss%d", lvl);
            break;
        case 116: case 118: case 0x78: case 122: case 0x7C: case 0x7E: case 0x80: case 130: case 132: case 134: case 136: case 138:
            sprintf(buf, "kT_MSGSubjectBCFinishWin%d", lvl);
            break;
        }
    } else if (isMessageInCategory(5, id)) {
        sprintf(buf, "kT_MSGSubjectAggression%d", lvl);
    } else if (isMessageInCategory(4, id)) {
        sprintf(buf, "kT_MSGSubjectForeshadow%d", lvl);
    } else if (isMessageInCategory(8, id)) {
        sprintf(buf, "kT_MSGSubjectBeatThePeak%d", lvl);
    }
    if (mpSubject != 0) {
        mpSubject->setUnicodeStringByID(GetHashValue32(buf));
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", setBody__18cOVState_ViewPopupi);
#ifdef SKIP_ASM
/**
 * Sets and shows the view popup's body text for messages of kind 0 or 1.
 *
 * Sets 0x80 in mpMessageLine0's attribute word (+0x14), gives it the message's body id (+0x14) and shows it; messages
 * of other kinds leave it unchanged.
 *
 * @param idx  the message index
 */
void cOVState_ViewPopup::setBody(int idx)
{
    sMessage* messageEntry = &messageCenter_messageTable[idx];
    int kind = messageEntry->kind;
    if (kind < 2) {
        if (kind >= 0) {
            mpMessageLine0->mAttr.mWrap = true;
            mpMessageLine0->setUnicodeStringByID(messageEntry->body);
            cUIText* obj = mpMessageLine0;
            obj->setVisible(1);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/messagecenter", onWidgetEvent__18cOVState_ViewPopupP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the message view's widget events: delete the message, or close the popup.
 *
 * kONOPTION deletes the shown message from the saved list (removeMessage) unless its type (messageCenter_groupTable[entry +0x4])
 * is kMessageGroupFAQ, in which case nothing happens; it then falls through to close. kONNEXT and kONPREV (and a
 * delete) tell the parent state's onPopupEvent (slot 17) kONSCREENPOPUPPREV (back) from this popup.
 *
 * @param pWidget  the widget (On Tour pWidget); not used
 * @param msg  the widget event (On Tour Event)
 */
void cOVState_ViewPopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONOPTION: {
        int id = miMessage;
        sMessage* popupEntry = &messageCenter_messageTable[id];
        sMessageGroup* typeEntry = &messageCenter_groupTable[popupEntry->groupIndex];
        if (typeEntry->type == kMessageGroupFAQ) {
            return;
        }
        removeMessage(id);
    }
    case cUIState::kONNEXT: {
        cUIState* parentState = mpParentState;
        parentState->onPopupEvent((cUIState*)this, cUIState::kONSCREENPOPUPPREV);
        break;
    }
    case cUIState::kONPREV: {
        cUIState* parentState = mpParentState;
        parentState->onPopupEvent((cUIState*)this, cUIState::kONSCREENPOPUPPREV);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", showNextMessage__18cOVState_ViewPopup);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// PORT: getMessageCount is declared (void*) but called with no argument here
unsigned char getMessageCount_noarg() __asm__("getMessageCount__FPv");

/**
 * Steps the view popup to the next message, or tells its parent to close it.
 *
 * For a FAQ message moves to the next message of the same folder (getNextMessageInGroup), adds 1 to miNumber and refills the
 * popup. Otherwise, while unread messages remain, shows the first unread one (findUnreadMessage), marks it read and sets
 * miNumber to its row number (count minus position). When there is nothing more it sends mpParentState onPopupEvent
 * (vtable entry 17) with this popup and kONSCREENPOPUPPREV.
 */
void cOVState_ViewPopup::showNextMessage()
{
    int id = miMessage;
    sMessage* messageEntry = &messageCenter_messageTable[id];
    sMessageGroup* groupEntry = &messageCenter_groupTable[messageEntry->groupIndex];
    if (groupEntry->type == kMessageGroupFAQ) {
        int n = getNextMessageInGroup(id);
        if (n == -1) {
            cUIState* parentState = mpParentState;
            parentState->onPopupEvent((cUIState*)this, cUIState::kONSCREENPOPUPPREV);
            return;
        }
        miMessage = n;
        miNumber = miNumber + 1;
        fillMessage();
    } else if (countUnreadMessages() > 0) {
        sMessageList* messageList = getMessageList();
        int idx;
        miMessage = findUnreadMessage(&idx);
        messageList->readMask |= 1 << idx;
        miNumber = getMessageCount_noarg() - idx;
        fillMessage();
    } else {
        cUIState* parentState = mpParentState;
        parentState->onPopupEvent((cUIState*)this, cUIState::kONSCREENPOPUPPREV);
    }
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", onWidgetMenu__18cOVState_ViewPopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the message view's menu events; kONOPTION asks whether the shown message can be deleted.
 *
 * @param pMenu  the menu (On Tour pMenu); not used
 * @param Event  the menu event (On Tour Event)
 * @return 1 for kONNEXT and kONPREVIOUS, 0 for kONMISC, for kONOPTION whether the message's type is not
 *         kMessageGroupFAQ, otherwise 0x101
 */
int cOVState_ViewPopup::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
    case cUIMenu::kONPREVIOUS:
        return 1;
    case cUIMenu::kONMISC:
        return 0;
    case cUIMenu::kONOPTION: {
        sMessage* popupEntry = &messageCenter_messageTable[miMessage];
        sMessageGroup* typeEntry = &messageCenter_groupTable[popupEntry->groupIndex];
        return typeEntry->type != kMessageGroupFAQ;
    }
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/messagecenter", getSubjectVariant__18cOVState_ViewPopupi);
#ifdef SKIP_ASM
/**
 * Returns a message's subject variant from its position in its category, when
 * cOVState_MESSAGECENTER::expandFoldersFlag is set.
 *
 * Category 3 gives (position / 2) mod 10, 5 mod 11, 4 mod 10, 8 mod 4, others 0 (position from getMessagePositionInCategory).
 *
 * @param idx  the message index
 * @return the variant, or 0xFF when cOVState_MESSAGECENTER::expandFoldersFlag is clear
 */
unsigned char cOVState_ViewPopup::getSubjectVariant(int idx)
{
    if (cOVState_MESSAGECENTER::expandFoldersFlag == 0) {
        return 0xFF;
    }
    int position = getMessagePositionInCategory(idx);
    int div = 1;
    sMessage* messageEntry = &messageCenter_messageTable[idx];
    sMessageGroup* groupEntry = &messageCenter_groupTable[messageEntry->groupIndex];
    switch (groupEntry->category) {
    case 3:
        div = 10;
        position = position / 2;
        break;
    case 5:
        div = 11;
        break;
    case 4:
        div = 10;
        break;
    case 8:
        div = 4;
        break;
    }
    return position % div;
}
#endif
