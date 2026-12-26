#ifndef BE_BEINTCHARACTER_H
#define BE_BEINTCHARACTER_H
#pragma interface

// cBECharacterInterface: the back end's character-bio interface - a rider's character name, short name, nickname,
// weight, stance (goofy), scale, blood type, sex, age, height, nationality and voice. The object holds no character
// data: like every BE interface it is a cBEInterface (three word bools + vptr, 0x10 bytes), and its methods ignore
// `this` and read the character table cBELibrary_characterDB (0x88-byte records; On Tour: cBELibrary::characterDB) through the
// rider's character ID. One instance,
// created on demand by cBECharacterInterface::getThis (`cMemMan_alloc(0x10, "BECharInt", 0, 0)`, bIsActive = 0,
// vtable cBECharacterInterface_vtbl) into cBECharacterInterface::instance (retail cBECharacterInterface_instance, D_004A1208); the
// rest of the game reaches it as cBE_getInterface(cBE_getBE(), 2). EA's source:
// d:/ssx/code/source/be/beintcharacter.cpp
// (preview assert string); in retail getThis and the name getters sit at the end of the be/beintcharacter unit, the
// rest
// in
// be/beintcharacter.
//
// Size 0x10 [R] (the allocation; the July 2003 preview's getThis allocates 0x10 too). [O] On Tour's
// cBECharacterInterface has no data members of its own (size 0x8 = its cBEInterface), and neither does retail's.
// Base cBEInterface, written out inline (the class itself: be/beinterface.h, whose virtuals give the slots): vtable
// cBECharacterInterface_vtbl (0x45AD38, unnamed in symbol_addrs), slot 1 submit = cBECharacterInterface::submit (empty), slot 2 discard
// =
// cBECharacterInterface::discard (empty), slots 3/4 cBEInterface::writeToReplayFrame /
// cBEInterface::readFromReplayFrame.
//
// Evidence tags:
//   [R] retail's getThis (the inlined constructor: allocation, bIsActive, vptr);
//   [P] the July 2003 preview (getThis allocates 0x10; submit__21cBECharacterInterface /
// discard__21cBECharacterInterface
//       are empty inline methods);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (class cBEInterface: bCanSubmit, bDataChanged, bIsActive, then the vptr; On Tour's bools
//       are 1 byte, retail's are words).
// be/beintcharacter.cpp already has a local `struct cBECharacterInterface` with exactly these four members.

#include "layout.h"
#include "be/beinterface.h"

struct cBECharacterInterface : public cBEInterface {
    // cBEInterface (0x00-0x0F, be/beinterface.h):
    //   bIsActive: [R] getThis sets 0; [U] cBEPreRaceState::onEnter/onExit, cBEPostRaceState::onEnter/onExit set 0/1
    //   the vptr (0x0C): [R] getThis stores cBECharacterInterface_vtbl; no virtual call through it seen

    bool getIsGoofyFoot(int riderIndex) const;
    float getScale(int riderIndex) const;
    void* getBloodType(int riderIndex);
    bool getIsFemale(int riderIndex) const;
    int getAge(int riderIndex);
    void* getHeight(int riderIndex);
    void* getNationality(int riderIndex);
    int getVoiceID(int riderIndex);
    const char* getName(int rider);
    const char* getShortName(int rider);
    const char* getShortNameByCharacter(int player, int index);
    void* getNickName(int rider);
    int getWeight(int riderIndex) const;
    virtual void submit();
    virtual void discard();
    static void* getThis();
};

extern cBECharacterInterface* cBECharacterInterface_instance;

CHECK_SIZE(cBECharacterInterface, 0x10);

// The one character interface (On Tour: cBECharacterInterface::instance), created by cBECharacterInterface::getThis.

// tBECharacterDB: one character's fixed data, a record of the table cBELibrary_characterDB. [O] On Tour struct
// tBECharacterDB (0x88) and the static cBELibrary::characterDB; [R] retail's cBELibrary_characterDB (0x00530970) has
// 0x88-byte records (the getters below and in be/beintcharacter index it by character * 0x88).
struct tBECharacterDB {
    char cName[32];                 // 0x00 [O]
    char cShortName[16];            // 0x20 [O]; [U] cBECharacterInterface::getShortName returns it
    char cNickName[16];             // 0x30 [O]; [U] cBECharacterInterface::getNickName returns it
    int iWeight;                    // 0x40 [O]; [U] cBECharacterInterface::getWeight returns it
    int bIsGoofyFoot;               // 0x44 [O]
    int fScale;                     // 0x48 [O] (an int); [U] cBECharacterInterface::getScale returns it / 100
    char cBloodType[16];            // 0x4C [O]; [U] cBECharacterInterface::getBloodType returns it
    int bIsFemale;                  // 0x5C [O]
    int iAge;                       // 0x60 [O]
    char cHeight[16];               // 0x64 [O]; [U] cBECharacterInterface::getHeight returns it
    char cNationality[16];          // 0x74 [O]; [U] cBECharacterInterface::getNationality returns it
    int iVoiceID;                   // 0x84 [O]
};

CHECK_OFFSET(tBECharacterDB, cName, 0x00);
CHECK_OFFSET(tBECharacterDB, cShortName, 0x20);
CHECK_OFFSET(tBECharacterDB, cNickName, 0x30);
CHECK_OFFSET(tBECharacterDB, iWeight, 0x40);
CHECK_OFFSET(tBECharacterDB, bIsGoofyFoot, 0x44);
CHECK_OFFSET(tBECharacterDB, fScale, 0x48);
CHECK_OFFSET(tBECharacterDB, cBloodType, 0x4C);
CHECK_OFFSET(tBECharacterDB, bIsFemale, 0x5C);
CHECK_OFFSET(tBECharacterDB, iAge, 0x60);
CHECK_OFFSET(tBECharacterDB, cHeight, 0x64);
CHECK_OFFSET(tBECharacterDB, cNationality, 0x74);
CHECK_OFFSET(tBECharacterDB, iVoiceID, 0x84);
CHECK_SIZE(tBECharacterDB, 0x88);

extern void* cBECharacterInterface_vtbl[16];

#endif /* BE_BEINTCHARACTER_H */
