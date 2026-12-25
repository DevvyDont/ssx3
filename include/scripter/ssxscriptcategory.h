#ifndef SCRIPTER_SSXSCRIPTCATEGORY_H
#define SCRIPTER_SSXSCRIPTCATEGORY_H

// A script entry's category (tNISListEntry::category below 29; 29 and up are video categories, tNISList::IsVideo).
// [O] On Tour's enum eSSXScriptCategory, names and values. [U] retail uses them as On Tour names them:
// cSSXScriptEngine::PlayTransportSequence queues the heli (12-15) or gondola (18-21) leave, in-transit start and loop
// scripts, the loop's mp variant when more than one player is allocated; EndTransportSequence and
// IsInTransportSequence pair 12/18, 13/19 and 14/20; AppendStartSequence queues 4 and 5 (race start gate, frame);
// AppendEndEventSequence picks 9 or 10 (champion, cheat character) for the podium and 24 / 25 for the rider
// challenge; tNISList::AddByScriptIndex stores keSSXScriptCategory_Num as "no category".
enum eSSXScriptCategory {
    keSSXScriptCategory_wcentryfirsttimearrive = 0,
    keSSXScriptCategory_wcentryfirsttimeunload = 1,
    keSSXScriptCategory_wcracestartestablish = 2,
    keSSXScriptCategory_wcracestartentrance = 3,
    keSSXScriptCategory_wcracestartgate = 4,
    keSSXScriptCategory_wcracestartframe = 5,
    keSSXScriptCategory_wcraceendpodiumplacenone = 6,
    keSSXScriptCategory_wcraceendpodiumplace2 = 7,
    keSSXScriptCategory_wcraceendpodiumplace3 = 8,
    keSSXScriptCategory_wcraceendpodiumchampion = 9,
    keSSXScriptCategory_wcraceendpodiumchampioncheat = 10,
    keSSXScriptCategory_wctransportstart = 11,
    keSSXScriptCategory_wctransporthelileave = 12,
    keSSXScriptCategory_wctransportheliintransitstart = 13,
    keSSXScriptCategory_wctransportheliintransitloop = 14,
    keSSXScriptCategory_wctransportheliintransitloopmp = 15,
    keSSXScriptCategory_wctransporthelibcarrive = 16,
    keSSXScriptCategory_wctransporthelibcunload = 17,
    keSSXScriptCategory_wctransportgondolaleave = 18,
    keSSXScriptCategory_wctransportgondolaintransitstart = 19,
    keSSXScriptCategory_wctransportgondolaintransitloop = 20,
    keSSXScriptCategory_wctransportgondolaintransitloopmp = 21,
    keSSXScriptCategory_wclodgearrive = 22,
    keSSXScriptCategory_wclodgeleave = 23,
    keSSXScriptCategory_wcriderchallengeoneventendintro = 24,
    keSSXScriptCategory_wcriderchallengeoneventendmain = 25,
    keSSXScriptCategory_wcriderchallengeonbc = 26,
    keSSXScriptCategory_wcfirsttimeintrobc = 27,
    keSSXScriptCategory_Num = 28
};

#endif
