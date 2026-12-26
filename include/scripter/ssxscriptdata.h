#ifndef SCRIPTER_SSXSCRIPTDATA_H
#define SCRIPTER_SSXSCRIPTDATA_H

// What SSX's sequence scripts are made of, as the files have it: the tables that say which script to play, the header
// of a script and of each entity in it, and an entity's values in one frame (scripter/scriptdbobject.h reads them).
//
// The names are EA's, from SSX On Tour's debug data, but where it says "ours".
// Where the offsets come from: docs/classes/ssxscriptengine.md.

#include "layout.h"
#include "inseq/scriptplayerchannel.h"   // tInSeqObject, tInSeqBlock

struct tSound;                           // scripter/scriptobjevent.h
struct tSpeechEvent;

// ---- the tables ("hive" is EA's word)

union tSSXHiveScriptNameDebug {
    const char* pScriptName;
    unsigned int scriptNameOffset;      // in the file; InitOnce makes it a pointer
};

// A script in the master table. A script index is a place in that table.
struct tSSXHiveScriptMaster {
    int numTimesPlayed;                 // 0x0 the least played ones are chosen first
    unsigned int hashID;                // 0x4
    tSSXHiveScriptNameDebug debugNamePtr; // 0x8
};

CHECK_OFFSET(tSSXHiveScriptMaster, numTimesPlayed, 0x0);
CHECK_OFFSET(tSSXHiveScriptMaster, hashID, 0x4);
CHECK_OFFSET(tSSXHiveScriptMaster, debugNamePtr, 0x8);
CHECK_SIZE(tSSXHiveScriptMaster, 0xC);

struct tSSXHiveScriptMasterTableHeader {
    int numScripts;                     // 0x0
    tSSXHiveScriptMaster masterTableStart; // 0x4 the first of numScripts
};

CHECK_OFFSET(tSSXHiveScriptMasterTableHeader, numScripts, 0x0);
CHECK_OFFSET(tSSXHiveScriptMasterTableHeader, masterTableStart, 0x4);
CHECK_SIZE(tSSXHiveScriptMasterTableHeader, 0x10);

// A script of a category, and whom it wants in each part: a mask of characters (kCharacterMappingTable) for each
// eSSXScriptSubject, 0 for anybody.
struct tSSXHiveScriptFilter {
    int scriptIndex;                    // 0x00
    short charFilters[21];              // 0x04
};

CHECK_OFFSET(tSSXHiveScriptFilter, scriptIndex, 0x00);
CHECK_OFFSET(tSSXHiveScriptFilter, charFilters, 0x04);
CHECK_SIZE(tSSXHiveScriptFilter, 0x30);

union tSSXHiveScriptFilterPtr {
    tSSXHiveScriptFilter* pScriptFilter;
    unsigned int scriptFilterOffset;    // in the file, from its start
};

struct tSSXHiveScriptFilterCategory {
    int numScripts;                     // 0x0
    tSSXHiveScriptFilterPtr scriptFilterPtr; // 0x4
};

CHECK_OFFSET(tSSXHiveScriptFilterCategory, numScripts, 0x0);
CHECK_OFFSET(tSSXHiveScriptFilterCategory, scriptFilterPtr, 0x4);
CHECK_SIZE(tSSXHiveScriptFilterCategory, 0x8);

// Each course has its own table of categories.
struct tSSXHiveScriptFilterTableHeader {
    int numScriptCategories;            // 0x0
    tSSXHiveScriptFilterCategory scriptFilterCategoryStart; // 0x4 the first, by eSSXScriptCategory
};

CHECK_OFFSET(tSSXHiveScriptFilterTableHeader, numScriptCategories, 0x0);
CHECK_OFFSET(tSSXHiveScriptFilterTableHeader, scriptFilterCategoryStart, 0x4);
CHECK_SIZE(tSSXHiveScriptFilterTableHeader, 0xC);

// ---- the headers

// Of a script. Times are in frames of 1/60 s; "to" goes into the transition, "from" out of it.
struct tSSXScriptHeader {
    signed char isTransport;            // 0x00 plays in the section of the helicopter and the gondola
    signed char padding[3];             // 0x01
    int track;                          // 0x04
    signed char startTransitionType;    // 0x08 eScriptTransition
    signed char startTransitionColour;  // 0x09 eScriptTransitionColour
    short startFadeToTransitionFrames;  // 0x0A
    short startHoldTransitionFrames;    // 0x0C
    short startFadeFromTransitionFrames; // 0x0E
    signed char endTransitionType;      // 0x10
    signed char endTransitionColour;    // 0x11
    short endFadeToTransitionFrames;    // 0x12
    short endHoldTransitionFrames;      // 0x14
    short endFadeFromTransitionFrames;  // 0x16
    int scriptIndex;                    // 0x18 in the master table
    int bankNum;                        // 0x1C the bank it was loaded from, set when it is attached
};

CHECK_OFFSET(tSSXScriptHeader, isTransport, 0x00);
CHECK_OFFSET(tSSXScriptHeader, track, 0x04);
CHECK_OFFSET(tSSXScriptHeader, startTransitionType, 0x08);
CHECK_OFFSET(tSSXScriptHeader, startTransitionColour, 0x09);
CHECK_OFFSET(tSSXScriptHeader, startFadeToTransitionFrames, 0x0A);
CHECK_OFFSET(tSSXScriptHeader, startHoldTransitionFrames, 0x0C);
CHECK_OFFSET(tSSXScriptHeader, startFadeFromTransitionFrames, 0x0E);
CHECK_OFFSET(tSSXScriptHeader, endTransitionType, 0x10);
CHECK_OFFSET(tSSXScriptHeader, endTransitionColour, 0x11);
CHECK_OFFSET(tSSXScriptHeader, endFadeToTransitionFrames, 0x12);
CHECK_OFFSET(tSSXScriptHeader, endHoldTransitionFrames, 0x14);
CHECK_OFFSET(tSSXScriptHeader, endFadeFromTransitionFrames, 0x16);
CHECK_OFFSET(tSSXScriptHeader, scriptIndex, 0x18);
CHECK_OFFSET(tSSXScriptHeader, bankNum, 0x1C);
CHECK_SIZE(tSSXScriptHeader, 0x20);

// An entity's type (tInSeqEntityHeader::type); the names are ours.
enum eSSXEntityType {
    keSSXEntityType_CameraManual = 0,
    keSSXEntityType_CameraTarget = 1,
    keSSXEntityType_CameraSubject = 2,
    keSSXEntityType_CameraAlgorithmic = 3,
    keSSXEntityType_CameraManager = 4,
    keSSXEntityType_Actor = 5,
    keSSXEntityType_GameStateManager = 6,
    keSSXEntityType_GameEvent = 7
};

// Whom a script means (cSSXScriptEngine::GetSubjectRider); the names are ours.
enum eSSXScriptSubject {
    keSSXSubject_MainChar = 0,
    keSSXSubject_SupportChar0 = 1,
    keSSXSubject_SupportChar1 = 2,
    keSSXSubject_Player0 = 3,
    keSSXSubject_Player1 = 4,
    keSSXSubject_Computer0 = 5,
    keSSXSubject_Computer1 = 6,
    keSSXSubject_Computer2 = 7,
    keSSXSubject_Computer3 = 8,
    keSSXSubject_Computer4 = 9,
    keSSXSubject_Actor0 = 10,
    keSSXSubject_Actor1 = 11,
    keSSXSubject_Actor2 = 12,
    keSSXSubject_Actor3 = 13,
    keSSXSubject_Actor4 = 14,
    keSSXSubject_Rider0 = 15,
    keSSXSubject_Rider1 = 16,
    keSSXSubject_Rider2 = 17,
    keSSXSubject_Rider3 = 18,
    keSSXSubject_Rider4 = 19,
    keSSXSubject_Rider5 = 20,
    keSSXSubject_Num = 21
};

// What an entity's place is relative to (anchorPos; cSSXScriptEngine::GetAnchorOrientation); the names are ours. The
// numbers without a name are objects that the section's anchor table lists; which ones, only the scripts say.
enum eSSXScriptAnchor {
    kAnchor_World = 0,
    kAnchor_StartPoint = 1,                 // the start gate of rider keSSXSubject_Player0, and so on
    kAnchor_StartPointLast = 18,
    kAnchor_PodiumFirst = 20,               // a step of the podium: first, second, third
    kAnchor_PodiumLast = 22,
    kAnchor_Podium = 23,                    // the ground under it
    kAnchor_Rider = 40,                     // rider keSSXSubject_MainChar, and so on, where they are now
    kAnchor_RiderLast = 60
};

// Of an actor, who is a rider.
struct tSSXHeaderActor {
    signed char role;                   // 0x00 kRoleToFilterEnumMappingTable makes it an eSSXScriptSubject
    signed char anchorPos;              // 0x01 eSSXScriptAnchor
    short character;                    // 0x02 a mask of characters this variation is for, 0 for all
    signed char hidden;                 // 0x04
    signed char scriptEndLocation;      // 0x05 where the rider is put at the end (cRider::GetNISEndPosition)
    signed char hideIllegalBoltOn;      // 0x06
    signed char isRidingBoard;          // 0x07
    float basePosX;                     // 0x08
    float basePosY;                     // 0x0C
    float basePosZ;                     // 0x10
    float baseRotZ;                     // 0x14 degrees; the angles turn about Z, Y and X in this order
    float baseRotY;                     // 0x18
    float baseRotX;                     // 0x1C
};

CHECK_OFFSET(tSSXHeaderActor, role, 0x00);
CHECK_OFFSET(tSSXHeaderActor, anchorPos, 0x01);
CHECK_OFFSET(tSSXHeaderActor, character, 0x02);
CHECK_OFFSET(tSSXHeaderActor, hidden, 0x04);
CHECK_OFFSET(tSSXHeaderActor, scriptEndLocation, 0x05);
CHECK_OFFSET(tSSXHeaderActor, hideIllegalBoltOn, 0x06);
CHECK_OFFSET(tSSXHeaderActor, isRidingBoard, 0x07);
CHECK_OFFSET(tSSXHeaderActor, basePosX, 0x08);
CHECK_OFFSET(tSSXHeaderActor, basePosY, 0x0C);
CHECK_OFFSET(tSSXHeaderActor, basePosZ, 0x10);
CHECK_OFFSET(tSSXHeaderActor, baseRotZ, 0x14);
CHECK_OFFSET(tSSXHeaderActor, baseRotY, 0x18);
CHECK_OFFSET(tSSXHeaderActor, baseRotX, 0x1C);
CHECK_SIZE(tSSXHeaderActor, 0x20);

// Of a camera that a script moves by hand, that circles a point, and that looks at a rider.
struct tSSXHeaderCameraManual {
    float nearPlane;                    // 0x00
    float farPlane;                     // 0x04
    float basePosX;                     // 0x08
    float basePosY;                     // 0x0C
    float basePosZ;                     // 0x10
    float baseRotZ;                     // 0x14 degrees; the angles turn about Z, Y and X in this order
    float baseRotY;                     // 0x18
    float baseRotX;                     // 0x1C
    signed char anchorPos;              // 0x20 eSSXScriptAnchor
    signed char subType;                // 0x21 which of the camera manager's nine cameras
    signed char padding[2];             // 0x22
};

CHECK_OFFSET(tSSXHeaderCameraManual, anchorPos, 0x20);
CHECK_OFFSET(tSSXHeaderCameraManual, subType, 0x21);
CHECK_SIZE(tSSXHeaderCameraManual, 0x24);

struct tSSXHeaderCameraTarget {
    float nearPlane;                    // 0x00
    float farPlane;                     // 0x04
    float basePosX;                     // 0x08
    float basePosY;                     // 0x0C
    float basePosZ;                     // 0x10
    float baseRotZ;                     // 0x14 degrees; the angles turn about Z, Y and X in this order
    float baseRotY;                     // 0x18
    float baseRotX;                     // 0x1C
    signed char anchorPos;              // 0x20 eSSXScriptAnchor
    signed char subType;                // 0x21 which of the camera manager's nine cameras
    signed char areAnglesWorldRelative; // 0x22
    signed char padding;                // 0x23
};

CHECK_OFFSET(tSSXHeaderCameraTarget, anchorPos, 0x20);
CHECK_OFFSET(tSSXHeaderCameraTarget, subType, 0x21);
CHECK_SIZE(tSSXHeaderCameraTarget, 0x24);

struct tSSXHeaderCameraSubject {
    float nearPlane;                    // 0x00
    float farPlane;                     // 0x04
    float basePosX;                     // 0x08
    float basePosY;                     // 0x0C
    float basePosZ;                     // 0x10
    float baseRotZ;                     // 0x14 degrees; the angles turn about Z, Y and X in this order
    float baseRotY;                     // 0x18
    float baseRotX;                     // 0x1C
    signed char anchorPos;              // 0x20 eSSXScriptAnchor
    signed char subType;                // 0x21 which of the camera manager's nine cameras
    signed char subject;                // 0x22 eSSXScriptSubject
    signed char padding;                // 0x23
};

CHECK_OFFSET(tSSXHeaderCameraSubject, anchorPos, 0x20);
CHECK_OFFSET(tSSXHeaderCameraSubject, subType, 0x21);
CHECK_SIZE(tSSXHeaderCameraSubject, 0x24);

// Of a camera that follows a rider.
struct tSSXHeaderCameraAlgorithmic {
    float nearPlane;                    // 0x00
    float farPlane;                     // 0x04
    float baseRotZ;                     // 0x08 degrees; the angles turn about Z, Y and X in this order
    float baseRotY;                     // 0x0C
    float baseRotX;                     // 0x10
    float stickiness;                   // 0x14 0 to 1, how much of the way to its place it goes in a frame
    float maxSpeed;                     // 0x18 a second
    signed char subType;                // 0x1C which of the camera manager's nine cameras
    signed char subject;                // 0x1D eSSXScriptSubject
    signed char areAnglesWorldRelative; // 0x1E or relative to where the rider looks
    signed char unk_01F;                // 0x1F padding
};

CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, nearPlane, 0x00);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, farPlane, 0x04);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, baseRotZ, 0x08);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, baseRotY, 0x0C);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, baseRotX, 0x10);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, stickiness, 0x14);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, maxSpeed, 0x18);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, subType, 0x1C);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, subject, 0x1D);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, areAnglesWorldRelative, 0x1E);
CHECK_OFFSET(tSSXHeaderCameraAlgorithmic, unk_01F, 0x1F);
CHECK_SIZE(tSSXHeaderCameraAlgorithmic, 0x20);

// Of the entity that chooses among the cameras.
struct tSSXHeaderCameraManager {
    signed char musicSync;              // 0x0 cut on the beat of the music
    signed char padding[3];             // 0x1
};

CHECK_OFFSET(tSSXHeaderCameraManager, musicSync, 0x0);
CHECK_SIZE(tSSXHeaderCameraManager, 0x4);

// ---- the frames

struct tTagCustomMainAnim {
    signed char isFlipped;              // 0x0
    signed char alignBody;              // 0x1
    signed char applySGOffsets;         // 0x2
    signed char padding;                // 0x3
};

CHECK_OFFSET(tTagCustomMainAnim, isFlipped, 0x0);
CHECK_OFFSET(tTagCustomMainAnim, alignBody, 0x1);
CHECK_OFFSET(tTagCustomMainAnim, applySGOffsets, 0x2);
CHECK_OFFSET(tTagCustomMainAnim, padding, 0x3);
CHECK_SIZE(tTagCustomMainAnim, 0x4);

struct tTagCustomSound {
    signed char volume;                 // 0x0 0 to 127
    signed char padding[3];             // 0x1
};

CHECK_OFFSET(tTagCustomSound, volume, 0x0);
CHECK_OFFSET(tTagCustomSound, padding, 0x1);
CHECK_SIZE(tTagCustomSound, 0x4);

struct tTagCustomSpeechEvent {
    signed char subject;                // 0x0 eSSXScriptSubject
    signed char padding[3];             // 0x1
};

CHECK_OFFSET(tTagCustomSpeechEvent, subject, 0x0);
CHECK_OFFSET(tTagCustomSpeechEvent, padding, 0x1);
CHECK_SIZE(tTagCustomSpeechEvent, 0x4);

struct tMainAnim {
    tInSeqObject data;                  // 0x00
    tTagCustomMainAnim* pCustom;        // 0x1C
    tMainAnim* pNext;                   // 0x20
};

CHECK_OFFSET(tMainAnim, data, 0x00);
CHECK_OFFSET(tMainAnim, pCustom, 0x1C);
CHECK_OFFSET(tMainAnim, pNext, 0x20);
CHECK_SIZE(tMainAnim, 0x24);

// Of an actor.
struct tSSXFrameActor {
    int numMainAnim;                    // 0x00
    tMainAnim* pMainAnimList;           // 0x04
    int numSound;                       // 0x08
    tSound* pSoundList;                 // 0x0C
    int numSpeechEvent;                 // 0x10
    tSpeechEvent* pSpeechEventArray;    // 0x14
    float posX;                         // 0x18 from the anchor
    float posY;                         // 0x1C
    float posZ;                         // 0x20
    float rotX;                         // 0x24 degrees
    float rotY;                         // 0x28
    float rotZ;                         // 0x2C
};

CHECK_OFFSET(tSSXFrameActor, numMainAnim, 0x00);
CHECK_OFFSET(tSSXFrameActor, pMainAnimList, 0x04);
CHECK_OFFSET(tSSXFrameActor, numSound, 0x08);
CHECK_OFFSET(tSSXFrameActor, pSoundList, 0x0C);
CHECK_OFFSET(tSSXFrameActor, numSpeechEvent, 0x10);
CHECK_OFFSET(tSSXFrameActor, pSpeechEventArray, 0x14);
CHECK_OFFSET(tSSXFrameActor, posX, 0x18);
CHECK_OFFSET(tSSXFrameActor, posY, 0x1C);
CHECK_OFFSET(tSSXFrameActor, posZ, 0x20);
CHECK_OFFSET(tSSXFrameActor, rotX, 0x24);
CHECK_OFFSET(tSSXFrameActor, rotY, 0x28);
CHECK_OFFSET(tSSXFrameActor, rotZ, 0x2C);
CHECK_SIZE(tSSXFrameActor, 0x30);

struct tGameState;

// Of a game-state manager.
struct tSSXFrameGameStateManager {
    int numGameState;                   // 0x00
    tGameState* pGameStateList;         // 0x04
};

CHECK_OFFSET(tSSXFrameGameStateManager, numGameState, 0x00);
CHECK_OFFSET(tSSXFrameGameStateManager, pGameStateList, 0x04);
CHECK_SIZE(tSSXFrameGameStateManager, 0x8);

struct tTagCustomActiveCamera {
    signed char transitionIn;           // 0x0 eScriptTransition
    signed char transitionColour;       // 0x1 eScriptTransitionColour
    short transitionHoldFrames;         // 0x2
    short transitionOutFrames;          // 0x4
    signed char padding[2];             // 0x6
};

CHECK_OFFSET(tTagCustomActiveCamera, transitionIn, 0x0);
CHECK_OFFSET(tTagCustomActiveCamera, transitionColour, 0x1);
CHECK_OFFSET(tTagCustomActiveCamera, transitionHoldFrames, 0x2);
CHECK_OFFSET(tTagCustomActiveCamera, transitionOutFrames, 0x4);
CHECK_SIZE(tTagCustomActiveCamera, 0x8);

struct tActiveCamera {
    tInSeqBlock data;                   // 0x00 value: which camera; track: the blend's side, 0 or 1
    tTagCustomActiveCamera* pCustom;    // 0x14
    tActiveCamera* pNext;               // 0x18
};

CHECK_OFFSET(tActiveCamera, data, 0x00);
CHECK_OFFSET(tActiveCamera, pCustom, 0x14);
CHECK_OFFSET(tActiveCamera, pNext, 0x18);
CHECK_SIZE(tActiveCamera, 0x1C);

// Of a camera manager. (The cameras' own frames: camera/script/scriptalgorithms.h.)
struct tSSXFrameCameraManager {
    int numActiveCamera;                // 0x00
    tActiveCamera* pActiveCameraList;   // 0x04
};

CHECK_OFFSET(tSSXFrameCameraManager, numActiveCamera, 0x00);
CHECK_OFFSET(tSSXFrameCameraManager, pActiveCameraList, 0x04);
CHECK_SIZE(tSSXFrameCameraManager, 0x8);

#endif // SCRIPTER_SSXSCRIPTDATA_H
