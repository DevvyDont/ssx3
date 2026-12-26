#ifndef SCRIPTER_SSXSCRIPTCATEGORY_H
#define SCRIPTER_SSXSCRIPTCATEGORY_H

// What a script is for; the script engine picks one of a category that suits the riders in it. The names and values are
// EA's, from SSX On Tour's debug data ("wc" is World Circuit).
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

// The videos, numbered on from the scripts: a tNISListEntry's category is of either enum (tNISList::IsVideo). EA's too.
enum eNISVideoCategory {
    keNISVideoCategory_WCStart = 29,
    keNISVideoCategory_FirstTimePeak2 = 30,
    keNISVideoCategory_FirstTimePeak3 = 31,
    keNISVideoCategory_Num = 32
};

#endif
