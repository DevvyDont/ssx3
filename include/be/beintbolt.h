#ifndef BE_BEINTBOLT_H
#define BE_BEINTBOLT_H

// cBEBoltInterface: the back end's bolt-on (equipment item) interface - BE interface 9 (kInt_Bolt): a character's
// owned / equipped bolt flags in its career record (cBELibrary_profileLib[profile][character],
// cBECharProfileDB::mBolts), buying bolts, the bolts' model / icon file names, and access to the bolt database
// (cBEBoltDB, be/bedbbolt.h). The object holds no bolt data: like every BE interface it is a cBEInterface (three word
// bools + vptr, 0x10 bytes), and its methods ignore `this` and work on cBELibrary_profileLib and the bolt database
// (cBELibrary_boltDB). One instance, created on demand by cBEBoltInterface::getThis
// (`cMemMan_alloc(0x10, "BEBoltInt", 0, 0)`, bIsActive = 0, vtable cBEInterface_vtbl) into cBEBoltInterface::instance
// (retail cBEBoltInterface_instance, D_004A11C8); cBELibrary's constructor creates it with the other interfaces and
// its destructor deletes it; the rest of the game reaches it as cBE_getInterface(cBE_getBE(), 9).
// EA's source: d:/ssx/code/source/be/beintbolt.cpp (July 2003 preview assert path; the header name is ours, after
// be/beintnewrace.h etc.).
//
// Size 0x10: [R] the allocation in cBEBoltInterface::getThis; the July 2003 preview's getThis (0x148220) allocates 0x10
// "BEBoltInt" too, clears +0x8 and stores a vtable at +0xC.
// Base cBEInterface (be/beinterface.h). cBEBoltInterface overrides no virtual: retail's getThis
// stores cBEInterface's own vtable cBEInterface_vtbl (0x45AE88: slots 1-4 cBEInterface::submit / _discard /
// _writeToReplayFrame / _readFromReplayFrame, all empty), the same one cBERewardInterface_getThis stores.
// [O] SSX On Tour has no bolt interface (no class of that name in its DWARF); its cBEInterface gives the base members.
//
// Derives from the real cBEInterface, as cBERewardInterface does (getThis keeps storing cBEInterface_vtbl by hand).
// Evidence tags:
//   [R] retail's getThis (allocation, bIsActive, vptr);
//   [P] the preview's methods (0x1482F0 ...) start with `lw v1, 8(a0)` and assert
//       `bIsActive == true && "The bolt interface is not active!"` (beintbolt.cpp); retail compiled the asserts out,
//       so no retail method reads `this`;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's cBEInterface (bCanSubmit, bDataChanged, bIsActive, then the vptr; bools are 1 byte there, words
//       in retail).

#include "layout.h"
#include "be/beinterface.h"

struct tBEProfileBolt;          // be/bedbprofile.h

struct tBEBoltDef;
struct cBEBoltDB;                // be/bedbbolt.h
struct cBECharProfileDB;         // be/bedbprofile.h

struct cBEBoltInterface;
struct cBEBoltInterface : public cBEInterface {
    // cBEInterface (0x00-0x0F, be/beinterface.h):
    //   bCanSubmit, bDataChanged: no retail access seen
    //   bIsActive: [P] the preview's method asserts read it at +0x8; [R] getThis sets 0; [U] through
    //       cBEBoltInterface_instance: cBEPreRaceState::onExit / cBERaceState::onExit clear it, cBERaceState::onEnter /
    //       cBEPostRaceState::onEnter set it
    //   the vptr (0x0C): [R] getThis stores cBEInterface_vtbl; [U] cBE::writeToReplayFrame / cBE::readFromReplayFrame
    //       call slots 3 / 4 through it (interface 9)

    // Methods bound to their retail symbols by asm labels.
    int getProfileAndCharacter(int rider, int* outChar);
    void restoreBolts(int profileIndex, int characterId, void* src);
    void buildBoltList(int profileIndex, int characterId);
    cBECharProfileDB* getCharProfile(int profileIndex, int characterId);
    cBECharProfileDB* getRiderCharProfile(int rider);
    void* getBoltEntry(int profileIndex, int characterId, int slot);
    void* getRiderBoltEntry(int rider, int slot);
    void* getBolts(int profileIndex, int characterId, int* out);
    void* getRiderBolts(int rider, int* out);
    void storeVisibleFlags(int profileIndex, int characterId);
    bool trySetBoltVisible(int profileIndex, int characterId, int idx, int on);
    void toggleBoltVisible(int profileIndex, int characterId, int idx);
    void hasBoltFlags(int profileIndex, int characterId, int boltId, int flagMask);
    void riderHasBoltFlags(int rider, int boltId, int flagMask);
    int countBoltsWithFlags(int profileIndex, int characterId, unsigned int mask);
    int getBoltsWithFlags(int profileIndex, int characterId, unsigned int mask, tBEProfileBolt* out);
    int getUsedEquipPoints(int profileIndex, int characterId);
    int buyBolt(int profileIndex, int characterId, int key, int flag);
    char* getBigIconFileName(unsigned int x);
    int getVisibleModelFiles(int profile, int ch, char* out);
    int getRiderVisibleModelFiles(int rider, char* out);
    void* loadBoltDB();
    void refreshVisibleBolts();
    bool buildBoltModelFileName(int profileIndex, int characterId, tBEBoltDef* boltDef, char* out);
    int buildRiderBoltModelFileName(int rider, tBEBoltDef* def, char* out);
    static cBEBoltDB* getBoltDB();
    int func_0014B2F8(int characterId) __asm__("func_0014B2F8");
    int func_0014B378(int characterId, tBEBoltDef* out) __asm__("func_0014B378");
    int func_0014BC18(int profile, int ch, char* out) __asm__("func_0014BC18");
    static cBEBoltInterface* getThis();
    static signed char getCharacterID(int rider);
    static int getProfileIndex(int rider);
    void restoreVisibleFlags();
    static void setBoltModelPart(int groupId, int boltId, int value);
    static void setBoltEquipPoints(int groupId, int boltId, int value);
};

CHECK_SIZE(cBEBoltInterface, 0x10);

// The interface singleton (On Tour pattern: `static cBEBoltInterface* instance`), created by cBEBoltInterface::getThis.
extern cBEBoltInterface* cBEBoltInterface_instance;

#endif /* BE_BEINTBOLT_H */
