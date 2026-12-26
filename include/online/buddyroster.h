#ifndef ONLINE_BUDDYROSTER_H
#define ONLINE_BUDDYROSTER_H

// The lists of the roster, for moveToRosterList and addRosterEntry (names ours).
enum eBuddyRosterList {
    kBuddyList_Buddies = 0,
    kBuddyList_Blocked = 1,
    kBuddyList_Temp = 2                 // strangers who wrote or sent a challenge: ten, then the first one goes
};

// What moveToRosterList and addRosterEntry report (names ours).
enum eBuddyRosterError {
    kBuddyRosterOk = 0,
    kBuddyRosterFull = 1,               // 40 buddies and blocked players
    kBuddyRosterTempFull = 2,
    kBuddyRosterSelf = 3                // the player's own persona
};

// Where a player is, the LOCID of the presence its game sends (names ours, after cFEStateNet::showBuddyPresence's
// texts).
enum eBuddyPresence {
    kPresence_Online = 0,
    kPresence_Offline = 1,
    kPresence_Lobby = 2,
    kPresence_Room = 3,
    kPresence_News = 4,
    kPresence_Stats = 5,
    kPresence_Selecting = 6,
    kPresence_Challenging = 7,
    kPresence_BeingChallenged = 8,
    kPresence_Racing = 9,
    kPresence_Messenger = 10
};

#endif
