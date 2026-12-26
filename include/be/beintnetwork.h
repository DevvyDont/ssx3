#ifndef BE_BEINTNETWORK_H
#define BE_BEINTNETWORK_H
#pragma interface

// cBENetworkInterface: the back end's network-game interface. Its object carries no network data of its own: like
// every BE interface it is a cBEInterface (three bools + vptr, 0x10 bytes), and its accessors read and write the
// static tBENetworkDB networkOpt below (network game / ranked / host flags, port, latency, names, the two riders'
// character IDs and stats). One instance, created on demand by cBENetworkInterface_getThis
// (`cMemMan_alloc(0x10, "BENetworkInt", 0, 0)`, bIsActive = 0, vtable cBENetworkInterface_vtbl) into cBENetworkInterface::instance
// (retail cBENetworkInterface_instance); the rest of the game reaches it as cBE_getInterface(SSXApp->BE, 7). EA's source:
// d:/ssx/code/source/be/beintnetwork.cpp (the preview build's assert string).
//
// Size 0x10 [R] (the allocation above; the preview's getThis allocates 0x10 too). Base cBEInterface, written out
// inline exactly as in be/beintreward.h (whose virtual slots (be/beinterface.h) applies here: slot 1 submit = cBENetworkInterface::submit
// copies networkOpt into cBELibrary::networkDB, slot 2 discard = cBENetworkInterface::discard copies it back, slots 3/4 are
// cBEInterface's replay-frame hooks).
//
// Statics (retail addresses; names from On Tour's symbol table):
//   cBENetworkInterface::instance       cBENetworkInterface_instance
//   cBENetworkInterface::networkOpt     cBENetworkInterface_networkOpt  tBENetworkDB (0x4B0; read by ~20 units; size:0x4B0 in
//                                                   config/symbol_addrs.txt, so splat writes its fields as
//                                                   networkOpt + off, no longer as D_00534B34 ... D_00534FD8)
//   cBELibrary::networkDB               cBELibrary_networkDB  tBENetworkDB (submit/discard's other side; On Tour has both)
//   cBENetworkInterface::BackupPlayerDB cBENetworkInterface_BackupPlayerDB  6 player records of 0x1C (backupCharProfile cBENetworkInterface::backupCharProfile /
//                                                   restoreCharProfile cBENetworkInterface::restoreCharProfile; On Tour: cBEPlayerDB[4])
//
// Evidence tags:
//   [R] retail's own code: getThis (allocation, vptr, bIsActive), the constructor cBENetworkInterface::cBENetworkInterface (vptr), and the
//       out-of-line accessors cBENetworkInterface::purgeInterface..cBENetworkInterface::getOverallOpponentLevel
//       (be/all_in_one_be), each of which reads or writes one
//       tBENetworkDB field;
//   [P] the July 2003 preview's inline accessors (getIsNetworkGame ... setOpponentStats), which address networkOpt
//       (preview base 0x5B5358) at the same offsets as retail up to OpponentStats (preview 0x3D8, retail 0x3DC:
//       tRiderStats grew from 0xA8 to 0xAC bytes);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (class cBEInterface / cBENetworkInterface, struct tBENetworkDB, size 0x330): member
//       names and order; On Tour's bools are 1 byte, retail's are words, and On Tour drops the character IDs and
//       stats (it adds bDisabledPlayers[4] and nPlayerID for 4 players).
// Unnamed fields are unk_XXX; rename only with evidence.

#include "layout.h"
#include "vtable.h"
#include "be/beinterface.h"
#include "ai/ridermetrix.h"             // tRiderStats (0xAC)
#include "be/beintplayer.h"

// tBENetworkDB: the network-game options (cBENetworkInterface::networkOpt / cBELibrary::networkDB), 0x4B0 bytes
// ([R] submit/discard copy 0x4B0 bytes).
struct tBENetworkDB {
    int bIsNetworkGame;              // 0x000 [O]; [P] get/setIsNetworkGame; [R] cBENetworkInterface::setIsNetworkGame / cBENetworkInterface::getIsNetworkGame;
                                     //       [U] tested by ~20 units ("is this an online race")
    int bIsRankedGame;               // 0x004 [O]; [P] get/setIsRankedGame; [R] cBENetworkInterface::setIsRankedGame / cBENetworkInterface::getIsRankedGame
    int bIsHost;                     // 0x008 [O]; [P] get/setIsHost; [R] cBENetworkInterface::setIsHost / cBENetworkInterface::getIsHost (D_00534B38);
                                     //       [U] cGameComm::syncGame / syncWait / gameExit, setSyncData (cBENetworkInterface::setSyncData),
                                     //       preInitBE (cBENetworkInterface::preInitBE) and the results report pick the host side by it
    int iPort;                       // 0x00C [O]; [P] get/setPort; [R] cBENetworkInterface::setPort / cBENetworkInterface::getPort (D_00534B3C);
                                     //       [U] debugfe (cDebugMenuScreen::connectDirectLink, cDebugLobbyScreen::startOnlineRace) and tagsunk cGameConnMan::connect read
                                     //       it as an unsigned short (lhu) for openDSockChannel
    float fLatency;                  // 0x010 [O]; [P] get/setLatency (float); [R] cBENetworkInterface::setLatency / cBENetworkInterface::getLatency
                                     //       (D_00534B40); [U] cGameComm::syncGame stores cGameComm::mLatency, cGame::load
                                     //       sizes cInputSync from it
    char strLocalAddr[256];          // 0x014 [O] (On Tour 0x00C, same size); the 0x200 bytes between fLatency and
    char strRemoteAddr[256];         // 0x114 [O]  iClientID (both builds); no retail access except whole-struct copies
    int iClientID;                   // 0x214 [O]; [P] get/setClientID (preview +0x214); [R] cBENetworkInterface::setClientID / cBENetworkInterface::getClientID
                                     //       (D_00534D44)
    char strHostName[120];           // 0x218 [O] (size 120); [P] get/setHostName; [R] cBENetworkInterface::setHostName (strcpy) /
                                     //       cBENetworkInterface::getHostName (D_00534D48)
    char strGameName[120];           // 0x290 [O]; [P] get/setGameName; [R] cBENetworkInterface::setGameName / cBENetworkInterface::getGameName (D_00534DC0)
    char strPassword[30];            // 0x308 [O] (size 30); [P] get/setPassword; [R] cBENetworkInterface::setPassword / cBENetworkInterface::getPassword
                                     //       (D_00534E38)
    char unk_326[0x2];               // 0x326 padding
    int MyCharacterID;               // 0x328 [P] get/setMyCharacterID (field name from the accessor; not in On Tour);
                                     //       [R] cBENetworkInterface::setMyCharacterID / cBENetworkInterface::getMyCharacterID (D_00534E58); "CHARACTER0" in the report
    int OpponentCharacterID;         // 0x32C [P] get/setOpponentCharacterID; [R] cBENetworkInterface::setOpponentCharacterID / cBENetworkInterface::getOpponentCharacterID (D_00534E5C)
    tRiderStats MyStats;             // 0x330 [P] get/setMyStats(tRiderStats const&); [R] setter cBENetworkInterface::setMyStats copies 0xAC
                                     //       bytes, getter cBENetworkInterface::getMyStats (D_00534E60); tRiderStats is 0xAC
                                     //       (ai/ridermetrix.h; views group D: sBEBlk_C418 is this record)
    tRiderStats OpponentStats;       // 0x3DC [P] get/setOpponentStats; [R] cBENetworkInterface::setOpponentStats / cBENetworkInterface::getOpponentStats (D_00534F0C)
    char strMyName[0x10];            // 0x488 (name ours, after MyStats) [R] cBENetworkInterface::setMyName (strcpy) / cBENetworkInterface::getMyName
                                     //       (D_00534FB8); [U] this player's name (from the lobby session +0x80,
                                     //       lobbyman_startRaceConnection); prefixes our own chat lines (ovstatetrophy cOVState_PRIVATEMESSAGE::addChatLine)
    char strOpponentName[0x10];      // 0x498 (name ours, after OpponentStats) [R] cBENetworkInterface::setOpponentName / cBENetworkInterface::getOpponentName
                                     //       (D_00534FC8); [U] the opponent's name (lobby session +0x98); prefixes
                                     //       received chat (cOVState::onUpdate_HandleIncomingChat), shown by
                                     //       cOVState_PRIVATEMESSAGE::onCreateScreen
    unsigned char oppCharacterAttributes[7]; // 0x4A8 [O] (On Tour 0x326); [R] setOpponentAttributes cBENetworkInterface::setOpponentAttributes
                                     //       copies 7 bytes, getOpponentAttributes cBENetworkInterface::getOpponentAttributes, getOverallOpponentLevel
                                     //       cBENetworkInterface::getOverallOpponentLevel sums them / 35 (D_00534FD8)
    char unk_4AF[0x1];               // 0x4AF padding
};

struct tRiderStats;

struct cBENetworkInterface : public cBEInterface {
    // cBEInterface (0x00-0x0F, be/beinterface.h):
    //   bIsActive: [R] getThis sets 0; [U] setNetworkActive (cBENetworkInterface::setNetworkActive, static:
    //       instance->bIsActive = arg); set 0/1 with every BE interface
    //       (cBEPostRaceState::onExit/cBEPostRaceState::onEnter/cBEPreRaceState::onExit/cBEPreRaceState::onEnter)
    //   the vptr (0x0C): [R] cBENetworkInterface_vtbl (getThis, ctor cBENetworkInterface::cBENetworkInterface); [P] the
    //       preview ctor __19cBENetworkInterface stores _vt$19cBENetworkInterface at 0xC; [U] lobbyman_startRaceConnection calls slot
    //       1 (submit) through it

    // Methods bound to their retail symbols by asm labels.
    cBENetworkInterface();
    void setIsNetworkGame(bool isNetworkGame);
    void setIsRankedGame(bool isRanked);
    void setIsHost(bool isHost);
    void setPort(int port);
    void setClientID(int clientID);
    void setHostName(const char* name);
    void setGameName(const char* name);
    void setPassword(const char* name);
    void setMyCharacterID(int characterID);
    void setOpponentCharacterID(int characterID);
    void setMyStats(const tRiderStats& src);
    void setOpponentStats(const tRiderStats& src);
    void copyProfile(int srcProfile, int destProfile);
    void preInitBE();
    void postInitBE();
    void backupCharProfile(int idx);
    void restoreCharProfile(int idx);
    int getSyncDataSize() const;
    void getSyncData(int player, void* data) const;
    void setSyncData(int player, void* data);
    void setOpponentAttributes(const unsigned char* attributes);
    void setOpponentName(const char* src);
    void setMyName(const char* src);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void discard();
    virtual void submit();
    static void purgeInterface();
    static int getIsNetworkGame();
    static int getIsRankedGame();
    static int getIsHost();
    static int getPort();
    static void setLatency(float latency);
    static float getLatency();
    static int getClientID();
    static void* getHostName();
    static void* getGameName();
    static void* getPassword();
    static void setNetworkActive(bool isActive);
    static int getMyCharacterID();
    static int getOpponentCharacterID();
    static tRiderStats* getMyStats();
    static tRiderStats* getOpponentStats();
    static void* getOpponentName();
    static void* getMyName();
    static unsigned char* getOpponentAttributes();
    static int getRankedGameCharacterLevel();
    static int getOverallOpponentLevel();
    static void swapBraggingRecords();

    static cBEPlayerDB BackupPlayerDB[] __asm__("cBENetworkInterface_BackupPlayerDB");
};

CHECK_OFFSET(tBENetworkDB, bIsNetworkGame, 0x000);
CHECK_OFFSET(tBENetworkDB, bIsRankedGame, 0x004);
CHECK_OFFSET(tBENetworkDB, bIsHost, 0x008);
CHECK_OFFSET(tBENetworkDB, iPort, 0x00C);
CHECK_OFFSET(tBENetworkDB, fLatency, 0x010);
CHECK_OFFSET(tBENetworkDB, strLocalAddr, 0x014);
CHECK_OFFSET(tBENetworkDB, strRemoteAddr, 0x114);
CHECK_OFFSET(tBENetworkDB, iClientID, 0x214);
CHECK_OFFSET(tBENetworkDB, strHostName, 0x218);
CHECK_OFFSET(tBENetworkDB, strGameName, 0x290);
CHECK_OFFSET(tBENetworkDB, strPassword, 0x308);
CHECK_OFFSET(tBENetworkDB, unk_326, 0x326);
CHECK_OFFSET(tBENetworkDB, MyCharacterID, 0x328);
CHECK_OFFSET(tBENetworkDB, OpponentCharacterID, 0x32C);
CHECK_OFFSET(tBENetworkDB, MyStats, 0x330);
CHECK_OFFSET(tBENetworkDB, OpponentStats, 0x3DC);
CHECK_OFFSET(tBENetworkDB, strMyName, 0x488);
CHECK_OFFSET(tBENetworkDB, strOpponentName, 0x498);
CHECK_OFFSET(tBENetworkDB, oppCharacterAttributes, 0x4A8);
CHECK_OFFSET(tBENetworkDB, unk_4AF, 0x4AF);
CHECK_SIZE(tBENetworkDB, 0x4B0);

CHECK_SIZE(cBENetworkInterface, 0x10);
RETAIL_VTABLE_ALIAS("_vt$19cBENetworkInterface", "cBENetworkInterface_vtbl")

// The one network interface (On Tour: cBENetworkInterface::instance), created by cBENetworkInterface_getThis,
// and its static network options (cBENetworkInterface::networkOpt).
extern cBENetworkInterface* cBENetworkInterface_instance;
extern tBENetworkDB cBENetworkInterface_networkOpt;

extern void* cBENetworkInterface_vtbl[16];

void* cBENetworkInterface_getThis();

inline void cBENetworkInterface::setIsNetworkGame(bool isNetworkGame)
{
    cBENetworkInterface_networkOpt.bIsNetworkGame = isNetworkGame;
}
inline void cBENetworkInterface::setIsHost(bool isHost)
{
    cBENetworkInterface_networkOpt.bIsHost = isHost;
}
inline void cBENetworkInterface::setPort(int port)
{
    cBENetworkInterface_networkOpt.iPort = port;
}
inline void cBENetworkInterface::setLatency(float latency) {
    cBENetworkInterface_networkOpt.fLatency = latency;
}

inline int cBENetworkInterface::getIsNetworkGame() {
    return cBENetworkInterface_networkOpt.bIsNetworkGame;
}
inline int cBENetworkInterface::getIsHost() {
    return cBENetworkInterface_networkOpt.bIsHost;
}
inline int cBENetworkInterface::getPort() {
    return cBENetworkInterface_networkOpt.iPort;
}

#endif /* BE_BEINTNETWORK_H */
