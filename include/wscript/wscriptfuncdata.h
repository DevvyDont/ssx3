#ifndef WSCRIPT_WSCRIPTFUNCDATA_H
#define WSCRIPT_WSCRIPTFUNCDATA_H

// What the script functions (wscript/wscriptfunc.cpp) take: a block each, with SSX On Tour's names, that is filled from
// the script's arguments. The blocks the nodes and modifiers keep are in object/. An instance id of -1 means the instance
// the script is about.

#include "object/flexbridgenode.h"
#include "object/particlenode.h"
#include "object/spring.h"
#include "world/instancerecord.h"

struct tMakeObjectData {
    tResourceID InstId;             // 0x00
    int Solid;                      // 0x04
    int ForceVisible;               // 0x08
    WScriptNullType null;           // 0x0C

    tMakeObjectData() {}
    tMakeObjectData(tResourceID _InstId, int _Solid, int _ForceVisible,
                    const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Solid(_Solid), ForceVisible(_ForceVisible), null(_null)
    {
    }
};

CHECK_SIZE(tMakeObjectData, 0x10);

struct tMakeFlexBridgeData : public tSpringData {
    tResourceID InstId;             // 0x20
    WScriptNullType null;           // 0x24

    tMakeFlexBridgeData() {}
    tMakeFlexBridgeData(float _LSpring, float _LDamp, float _ASpring, float _ADamp, float _ForceScale,
                        float _TorqueScale, float _LengthScale, int _Width, tResourceID _InstId,
                        const WScriptNullType& _null = WScriptNullType())
        : tSpringData(_LSpring, _LDamp, _ASpring, _ADamp, _ForceScale, _TorqueScale, _LengthScale, _Width),
          InstId(_InstId), null(_null)
    {
    }
};

CHECK_SIZE(tMakeFlexBridgeData, 0x28);

struct tMakeMeshAnimData {
    tResourceID InstId;             // 0x00
    int Type;                       // 0x04
    float Drag;                     // 0x08
    float VelScale;                 // 0x0C
    float Life;                     // 0x10
    float DisperseX;                // 0x14
    float DisperseY;                // 0x18
    float DisperseZ;                // 0x1C
    float VelX;                     // 0x20
    float VelY;                     // 0x24
    float VelZ;                     // 0x28
    float AngVel;                   // 0x2C
    float FadeTime;                 // 0x30
    tResourceID RootInstId;         // 0x34
    int RootMesh;                   // 0x38
    WScriptNullType null;           // 0x3C

    tMakeMeshAnimData() {}
    tMakeMeshAnimData(tResourceID _InstId, int _Type, float _Drag, float _VelScale, float _Life,
                      float _DisperseX, float _DisperseY, float _DisperseZ, float _VelX, float _VelY,
                      float _VelZ, float _AngVel, float _FadeTime, tResourceID _RootInstId, int _RootMesh,
                      const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), Drag(_Drag), VelScale(_VelScale), Life(_Life), DisperseX(_DisperseX),
          DisperseY(_DisperseY), DisperseZ(_DisperseZ), VelX(_VelX), VelY(_VelY), VelZ(_VelZ), AngVel(_AngVel),
          FadeTime(_FadeTime), RootInstId(_RootInstId), RootMesh(_RootMesh), null(_null)
    {
    }
};

CHECK_SIZE(tMakeMeshAnimData, 0x40);

struct tMakeParticleData : public tParticleData {
    tResourceID InstId;             // 0xD8
    WScriptNullType null;           // 0xDC

    tMakeParticleData() {}
    tMakeParticleData(int _NumParticles, int _NumBlur, float _Duration, float _Damp, float _Size, float _Life,
                      float _SizeR, float _LifeR, float _BlurStep, float _OffX, float _OffY, float _OffZ,
                      float _R0X, float _R0Y, float _R0Z, float _R1X, float _R1Y, float _R1Z, float _VelX,
                      float _VelY, float _VelZ, float _R0VX, float _R0VY, float _R0VZ, float _R1VX, float _R1VY,
                      float _R1VZ, float _R2VX, float _R2VY, float _R2VZ, float _ForceX, float _ForceY,
                      float _ForceZ, float _StartColA, float _StartColR, float _StartColG, float _StartColB,
                      float _EndColA, float _EndColR, float _EndColG, float _EndColB, float _R0A, float _R0R,
                      float _R0G, float _R0B, float _R1A, float _R1R, float _R1G, float _R1B, int _TextureId,
                      int _BlendMode, float _SizeFinal, int _NumFlipTextures, float _FlipTextureRate,
                      tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : tParticleData(_NumParticles, _NumBlur, _Duration, _Damp, _Size, _Life, _SizeR, _LifeR, _BlurStep,
          _OffX, _OffY, _OffZ, _R0X, _R0Y, _R0Z, _R1X, _R1Y, _R1Z, _VelX, _VelY, _VelZ, _R0VX, _R0VY, _R0VZ,
          _R1VX, _R1VY, _R1VZ, _R2VX, _R2VY, _R2VZ, _ForceX, _ForceY, _ForceZ, _StartColA, _StartColR,
          _StartColG, _StartColB, _EndColA, _EndColR, _EndColG, _EndColB, _R0A, _R0R, _R0G, _R0B, _R1A, _R1R,
          _R1G, _R1B, _TextureId, _BlendMode, _SizeFinal, _NumFlipTextures, _FlipTextureRate), InstId(_InstId),
          null(_null)
    {
    }
};

CHECK_SIZE(tMakeParticleData, 0xE0);

struct tAddRiderPositionData {
    tResourceID InstId;             // 0x00
    int Being;                      // 0x04
    float OffsetX;                  // 0x08
    float OffsetY;                  // 0x0C
    float OffsetZ;                  // 0x10
    WScriptNullType null;           // 0x14

    tAddRiderPositionData() {}
    tAddRiderPositionData(tResourceID _InstId, int _Being, float _OffsetX, float _OffsetY, float _OffsetZ,
                          const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Being(_Being), OffsetX(_OffsetX), OffsetY(_OffsetY), OffsetZ(_OffsetZ), null(_null)
    {
    }
};

CHECK_SIZE(tAddRiderPositionData, 0x18);

struct tAddParentData {
    tResourceID InstId;
    tResourceID ParentId;
    int Mesh;
    float OffsetX;
    float OffsetY;
    float OffsetZ;
    WScriptNullType null;

    tAddParentData() {}
    tAddParentData(unsigned int _InstId, unsigned int _ParentId, int _Mesh, float _OffsetX, float _OffsetY,
                   float _OffsetZ,
                   const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), ParentId(_ParentId), Mesh(_Mesh), OffsetX(_OffsetX), OffsetY(_OffsetY), OffsetZ(_OffsetZ),
                null(_null)
    {
    }
};
CHECK_SIZE(tAddParentData, 0x1C);

struct tAddChildData {
    tResourceID InstId;             // 0x00
    tResourceID ChildId;            // 0x04
    int Mesh;                       // 0x08
    float OffsetX;                  // 0x0C
    float OffsetY;                  // 0x10
    float OffsetZ;                  // 0x14
    WScriptNullType null;           // 0x18

    tAddChildData() {}
    tAddChildData(tResourceID _InstId, tResourceID _ChildId, int _Mesh, float _OffsetX, float _OffsetY,
                  float _OffsetZ, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), ChildId(_ChildId), Mesh(_Mesh), OffsetX(_OffsetX), OffsetY(_OffsetY),
          OffsetZ(_OffsetZ), null(_null)
    {
    }
};

CHECK_SIZE(tAddChildData, 0x1C);

struct tAddUVScrollData {
    tResourceID InstId;             // 0x00
    int Type;                       // 0x04
    float UStart;                   // 0x08
    float VStart;                   // 0x0C
    float UScroll;                  // 0x10
    float VScroll;                  // 0x14
    float TimeOn;                   // 0x18
    float TimeOff;                  // 0x1C
    float AngVel;                   // 0x20
    float AxisX;                    // 0x24
    float AxisY;                    // 0x28
    float AxisZ;                    // 0x2C
    WScriptNullType null;           // 0x30

    tAddUVScrollData() {}
    tAddUVScrollData(tResourceID _InstId, int _Type, float _UStart, float _VStart, float _UScroll,
                     float _VScroll, float _TimeOn, float _TimeOff, float _AngVel, float _AxisX, float _AxisY,
                     float _AxisZ, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), UStart(_UStart), VStart(_VStart), UScroll(_UScroll), VScroll(_VScroll),
          TimeOn(_TimeOn), TimeOff(_TimeOff), AngVel(_AngVel), AxisX(_AxisX), AxisY(_AxisY), AxisZ(_AxisZ),
          null(_null)
    {
    }
};

CHECK_SIZE(tAddUVScrollData, 0x34);

struct tAddParticleData : public tParticleData {
    tResourceID InstId;             // 0xD8
    WScriptNullType null;           // 0xDC

    tAddParticleData() {}
    tAddParticleData(int _NumParticles, int _NumBlur, float _Duration, float _Damp, float _Size, float _Life,
                     float _SizeR, float _LifeR, float _BlurStep, float _OffX, float _OffY, float _OffZ,
                     float _R0X, float _R0Y, float _R0Z, float _R1X, float _R1Y, float _R1Z, float _VelX,
                     float _VelY, float _VelZ, float _R0VX, float _R0VY, float _R0VZ, float _R1VX, float _R1VY,
                     float _R1VZ, float _R2VX, float _R2VY, float _R2VZ, float _ForceX, float _ForceY,
                     float _ForceZ, float _StartColA, float _StartColR, float _StartColG, float _StartColB,
                     float _EndColA, float _EndColR, float _EndColG, float _EndColB, float _R0A, float _R0R,
                     float _R0G, float _R0B, float _R1A, float _R1R, float _R1G, float _R1B, int _TextureId,
                     int _BlendMode, float _SizeFinal, int _NumFlipTextures, float _FlipTextureRate,
                     tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : tParticleData(_NumParticles, _NumBlur, _Duration, _Damp, _Size, _Life, _SizeR, _LifeR, _BlurStep,
          _OffX, _OffY, _OffZ, _R0X, _R0Y, _R0Z, _R1X, _R1Y, _R1Z, _VelX, _VelY, _VelZ, _R0VX, _R0VY, _R0VZ,
          _R1VX, _R1VY, _R1VZ, _R2VX, _R2VY, _R2VZ, _ForceX, _ForceY, _ForceZ, _StartColA, _StartColR,
          _StartColG, _StartColB, _EndColA, _EndColR, _EndColG, _EndColB, _R0A, _R0R, _R0G, _R0B, _R1A, _R1R,
          _R1G, _R1B, _TextureId, _BlendMode, _SizeFinal, _NumFlipTextures, _FlipTextureRate), InstId(_InstId),
          null(_null)
    {
    }
};

CHECK_SIZE(tAddParticleData, 0xE0);

struct tAddDynamicParticleData : public tParticleData {
    tResourceID InstId;             // 0xD8
    int Mesh;                       // 0xDC
    float OffsetX;                  // 0xE0
    float OffsetY;                  // 0xE4
    float OffsetZ;                  // 0xE8
    WScriptNullType null;           // 0xEC

    tAddDynamicParticleData() {}
    tAddDynamicParticleData(int _NumParticles, int _NumBlur, float _Duration, float _Damp, float _Size,
                            float _Life, float _SizeR, float _LifeR, float _BlurStep, float _OffX, float _OffY,
                            float _OffZ, float _R0X, float _R0Y, float _R0Z, float _R1X, float _R1Y, float _R1Z,
                            float _VelX, float _VelY, float _VelZ, float _R0VX, float _R0VY, float _R0VZ,
                            float _R1VX, float _R1VY, float _R1VZ, float _R2VX, float _R2VY, float _R2VZ,
                            float _ForceX, float _ForceY, float _ForceZ, float _StartColA, float _StartColR,
                            float _StartColG, float _StartColB, float _EndColA, float _EndColR, float _EndColG,
                            float _EndColB, float _R0A, float _R0R, float _R0G, float _R0B, float _R1A,
                            float _R1R, float _R1G, float _R1B, int _TextureId, int _BlendMode, float _SizeFinal,
                            int _NumFlipTextures, float _FlipTextureRate, tResourceID _InstId, int _Mesh,
                            float _OffsetX, float _OffsetY, float _OffsetZ,
                            const WScriptNullType& _null = WScriptNullType())
        : tParticleData(_NumParticles, _NumBlur, _Duration, _Damp, _Size, _Life, _SizeR, _LifeR, _BlurStep,
                        _OffX, _OffY, _OffZ, _R0X, _R0Y, _R0Z, _R1X, _R1Y, _R1Z, _VelX, _VelY, _VelZ, _R0VX,
                        _R0VY, _R0VZ, _R1VX, _R1VY, _R1VZ, _R2VX, _R2VY, _R2VZ, _ForceX, _ForceY, _ForceZ,
                        _StartColA, _StartColR, _StartColG, _StartColB, _EndColA, _EndColR, _EndColG, _EndColB,
                        _R0A, _R0R, _R0G, _R0B, _R1A, _R1R, _R1G, _R1B, _TextureId, _BlendMode, _SizeFinal,
                        _NumFlipTextures, _FlipTextureRate),
          InstId(_InstId), Mesh(_Mesh), OffsetX(_OffsetX), OffsetY(_OffsetY), OffsetZ(_OffsetZ), null(_null)
    {
    }
};

CHECK_SIZE(tAddDynamicParticleData, 0xF0);

struct tAIEventData {
    int Being;                      // 0x00
    int EventId;                    // 0x04
    float Arg;                      // 0x08
    WScriptNullType null;           // 0x0C

    tAIEventData() {}
    tAIEventData(int _Being, int _EventId, float _Arg, const WScriptNullType& _null = WScriptNullType())
        : Being(_Being), EventId(_EventId), Arg(_Arg), null(_null)
    {
    }
};

CHECK_SIZE(tAIEventData, 0x10);

struct tSignalData {
    tResourceID InstId;             // 0x00
    int Signal;                     // 0x04
    float Arg;                      // 0x08
    WScriptNullType null;           // 0x0C

    tSignalData() {}
    tSignalData(tResourceID _InstId, int _Signal, float _Arg, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Signal(_Signal), Arg(_Arg), null(_null)
    {
    }
};

CHECK_SIZE(tSignalData, 0x10);

struct tHideInstanceData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tHideInstanceData() {}
    tHideInstanceData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tHideInstanceData, 0x8);

struct tShowInstanceData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tShowInstanceData() {}
    tShowInstanceData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tShowInstanceData, 0x8);

struct tPlayAudioData {
    tResourceID InstId;             // 0x00
    unsigned int SoundId;           // 0x04
    WScriptNullType null;           // 0x08

    tPlayAudioData() {}
    tPlayAudioData(tResourceID _InstId, unsigned int _SoundId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), SoundId(_SoundId), null(_null)
    {
    }
};

CHECK_SIZE(tPlayAudioData, 0xC);

struct tAttachAudioData {
    tResourceID InstId;             // 0x00
    unsigned int SoundId;           // 0x04
    int Mesh;                       // 0x08
    WScriptNullType null;           // 0x0C

    tAttachAudioData() {}
    tAttachAudioData(tResourceID _InstId, unsigned int _SoundId, int _Mesh,
                     const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), SoundId(_SoundId), Mesh(_Mesh), null(_null)
    {
    }
};

CHECK_SIZE(tAttachAudioData, 0x10);

struct tDetachAudioData {
    tResourceID InstId;             // 0x00
    unsigned int SoundId;           // 0x04
    int Mesh;                       // 0x08
    WScriptNullType null;           // 0x0C

    tDetachAudioData() {}
    tDetachAudioData(tResourceID _InstId, unsigned int _SoundId, int _Mesh,
                     const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), SoundId(_SoundId), Mesh(_Mesh), null(_null)
    {
    }
};

CHECK_SIZE(tDetachAudioData, 0x10);

struct tExpireData {
    tResourceID InstId;             // 0x00
    int Type;                       // 0x04
    WScriptNullType null;           // 0x08

    tExpireData() {}
    tExpireData(tResourceID _InstId, int _Type, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), null(_null)
    {
    }
};

CHECK_SIZE(tExpireData, 0xC);

struct tLoseFocusData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tLoseFocusData() {}
    tLoseFocusData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tLoseFocusData, 0x8);

struct tTransportData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tTransportData() {}
    tTransportData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tTransportData, 0x8);

struct tSetupMissionRiderData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tSetupMissionRiderData() {}
    tSetupMissionRiderData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tSetupMissionRiderData, 0x8);

struct tRailData {
    tResourceID SplineId;           // 0x00
    int Cmd;                        // 0x04
    WScriptNullType null;           // 0x08

    tRailData() {}
    tRailData(tResourceID _SplineId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : SplineId(_SplineId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tRailData, 0xC);

struct tNISData {
    unsigned int ScriptId;          // 0x00
    int Cmd;                        // 0x04
    WScriptNullType null;           // 0x08

    tNISData() {}
    tNISData(unsigned int _ScriptId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : ScriptId(_ScriptId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tNISData, 0xC);

struct tCollectPoolData {
    unsigned int PoolId;            // 0x00
    int PoolSize;                   // 0x04
    WScriptNullType null;           // 0x08

    tCollectPoolData() {}
    tCollectPoolData(unsigned int _PoolId, int _PoolSize, const WScriptNullType& _null = WScriptNullType())
        : PoolId(_PoolId), PoolSize(_PoolSize), null(_null)
    {
    }
};

CHECK_SIZE(tCollectPoolData, 0xC);

struct tCollectInstData {
    unsigned int PoolId;            // 0x00
    tResourceID InstId1;            // 0x04
    tResourceID InstId2;            // 0x08
    tResourceID InstId3;            // 0x0C
    tResourceID InstId4;            // 0x10
    tResourceID InstId5;            // 0x14
    tResourceID InstId6;            // 0x18
    tResourceID InstId7;            // 0x1C
    tResourceID InstId8;            // 0x20
    tResourceID InstId9;            // 0x24
    tResourceID InstId10;           // 0x28
    tResourceID InstId11;           // 0x2C
    tResourceID InstId12;           // 0x30
    tResourceID InstId13;           // 0x34
    tResourceID InstId14;           // 0x38
    tResourceID InstId15;           // 0x3C
    tResourceID InstId16;           // 0x40
    tResourceID InstId17;           // 0x44
    tResourceID InstId18;           // 0x48
    tResourceID InstId19;           // 0x4C
    tResourceID InstId20;           // 0x50
    WScriptNullType null;           // 0x54

    tCollectInstData() {}
    tCollectInstData(unsigned int _PoolId, tResourceID _InstId1, tResourceID _InstId2, tResourceID _InstId3,
                     tResourceID _InstId4, tResourceID _InstId5, tResourceID _InstId6, tResourceID _InstId7,
                     tResourceID _InstId8, tResourceID _InstId9, tResourceID _InstId10, tResourceID _InstId11,
                     tResourceID _InstId12, tResourceID _InstId13, tResourceID _InstId14, tResourceID _InstId15,
                     tResourceID _InstId16, tResourceID _InstId17, tResourceID _InstId18, tResourceID _InstId19,
                     tResourceID _InstId20, const WScriptNullType& _null = WScriptNullType())
        : PoolId(_PoolId), InstId1(_InstId1), InstId2(_InstId2), InstId3(_InstId3), InstId4(_InstId4),
          InstId5(_InstId5), InstId6(_InstId6), InstId7(_InstId7), InstId8(_InstId8), InstId9(_InstId9),
          InstId10(_InstId10), InstId11(_InstId11), InstId12(_InstId12), InstId13(_InstId13),
          InstId14(_InstId14), InstId15(_InstId15), InstId16(_InstId16), InstId17(_InstId17),
          InstId18(_InstId18), InstId19(_InstId19), InstId20(_InstId20), null(_null)
    {
    }
};

CHECK_SIZE(tCollectInstData, 0x58);

struct tCollectData {
    unsigned int PoolId;            // 0x00
    tResourceID InstId;             // 0x04
    WScriptNullType null;           // 0x08

    tCollectData() {}
    tCollectData(unsigned int _PoolId, tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : PoolId(_PoolId), InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tCollectData, 0xC);

struct tMissionData {
    unsigned int MissionId;         // 0x00
    int Cmd;                        // 0x04
    WScriptNullType null;           // 0x08

    tMissionData() {}
    tMissionData(unsigned int _MissionId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : MissionId(_MissionId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tMissionData, 0xC);

struct tMovieData {
    tResourceID InstId;             // 0x00
    int Cmd;                        // 0x04
    WScriptNullType null;           // 0x08

    tMovieData() {}
    tMovieData(tResourceID _InstId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Cmd(_Cmd), null(_null)
    {
    }
};
CHECK_SIZE(tMovieData, 0xC);

struct tCollectCountData {
    unsigned int PoolId;            // 0x00
    WScriptNullType null;           // 0x04

    tCollectCountData() {}
    tCollectCountData(unsigned int _PoolId, const WScriptNullType& _null = WScriptNullType())
        : PoolId(_PoolId), null(_null)
    {
    }
};
CHECK_SIZE(tCollectCountData, 0x8);

struct tAnimFrameData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tAnimFrameData() {}
    tAnimFrameData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tAnimFrameData, 0x8);

struct tAnimDirData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tAnimDirData() {}
    tAnimDirData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tAnimDirData, 0x8);

struct tFrameUpdateEventData {
    tResourceID InstId;             // 0x00
    float Frame;                    // 0x04
    WScriptNullType null;           // 0x08

    tFrameUpdateEventData() {}
    tFrameUpdateEventData(tResourceID _InstId, float _Frame, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Frame(_Frame), null(_null)
    {
    }
};

CHECK_SIZE(tFrameUpdateEventData, 0xC);

struct tGotoTaskData {
    unsigned int TaskId;            // 0x00
    WScriptNullType null;           // 0x04

    tGotoTaskData() {}
    tGotoTaskData(unsigned int _TaskId, const WScriptNullType& _null = WScriptNullType())
        : TaskId(_TaskId), null(_null)
    {
    }
};
CHECK_SIZE(tGotoTaskData, 0x8);

struct tAdvanceToTaskData {
    unsigned int TaskId;            // 0x00
    WScriptNullType null;           // 0x04

    tAdvanceToTaskData() {}
    tAdvanceToTaskData(unsigned int _TaskId, const WScriptNullType& _null = WScriptNullType())
        : TaskId(_TaskId), null(_null)
    {
    }
};
CHECK_SIZE(tAdvanceToTaskData, 0x8);

struct tRiderInVolumeData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tRiderInVolumeData() {}
    tRiderInVolumeData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tRiderInVolumeData, 0x8);

struct tSetGamePathData {
    int Path;                       // 0x00
    WScriptNullType null;           // 0x04

    tSetGamePathData() {}
    tSetGamePathData(int _Path, const WScriptNullType& _null = WScriptNullType())
        : Path(_Path), null(_null)
    {
    }
};
CHECK_SIZE(tSetGamePathData, 0x8);

struct tSetGameModeData {
    int Mode;                       // 0x00
    int Cmd;                        // 0x04
    WScriptNullType null;           // 0x08

    tSetGameModeData() {}
    tSetGameModeData(int _Mode, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : Mode(_Mode), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tSetGameModeData, 0xC);

// From peak3project's fork (github.com/peak3project/ssx3).
struct tSectionData {
    int Location;                   // 0x00
    int Cmd;                        // 0x04
    int Mode;                       // 0x08
    WScriptNullType null;           // 0x0C

    tSectionData() {}
    tSectionData(int _Location, int _Cmd, int _Mode, const WScriptNullType& _null = WScriptNullType())
        : Location(_Location), Cmd(_Cmd), Mode(_Mode), null(_null)
    {
    }
};

CHECK_SIZE(tSectionData, 0x10);

struct tRemoveModifierData {
    tResourceID InstId;             // 0x00
    int Type;                       // 0x04
    WScriptNullType null;           // 0x08

    tRemoveModifierData() {}
    tRemoveModifierData(tResourceID _InstId, int _Type, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), null(_null)
    {
    }
};

CHECK_SIZE(tRemoveModifierData, 0xC);

struct tIsGamePathData {
    int Path;                       // 0x00
    WScriptNullType null;           // 0x04

    tIsGamePathData() {}
    tIsGamePathData(int _Path, const WScriptNullType& _null = WScriptNullType()) : Path(_Path), null(_null) {}
};
CHECK_SIZE(tIsGamePathData, 0x8);

struct tIsGameModeData {
    int Mode;                       // 0x00
    WScriptNullType null;           // 0x04

    tIsGameModeData() {}
    tIsGameModeData(int _Mode, const WScriptNullType& _null = WScriptNullType()) : Mode(_Mode), null(_null) {}
};
CHECK_SIZE(tIsGameModeData, 0x8);

struct tIsGameEventData {
    int Event;                      // 0x00
    WScriptNullType null;           // 0x04

    tIsGameEventData() {}
    tIsGameEventData(int _Event, const WScriptNullType& _null = WScriptNullType()) : Event(_Event), null(_null) {}
};
CHECK_SIZE(tIsGameEventData, 0x8);

struct tSetCurrentInstanceData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tSetCurrentInstanceData() {}
    tSetCurrentInstanceData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tSetCurrentInstanceData, 0x8);

struct tProcessData {
    unsigned int ProcessId;         // 0x00
    int Cmd;                        // 0x04
    WScriptNullType null;           // 0x08

    tProcessData() {}
    tProcessData(unsigned int _ProcessId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : ProcessId(_ProcessId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tProcessData, 0xC);

struct tEndMissionData {
    unsigned int MissionId;         // 0x00
    WScriptNullType null;           // 0x04

    tEndMissionData() {}
    tEndMissionData(unsigned int _MissionId, const WScriptNullType& _null = WScriptNullType())
        : MissionId(_MissionId), null(_null)
    {
    }
};
CHECK_SIZE(tEndMissionData, 0x8);

struct tEndProcessData {
    unsigned int ProcessId;         // 0x00
    WScriptNullType null;           // 0x04

    tEndProcessData() {}
    tEndProcessData(unsigned int _ProcessId, const WScriptNullType& _null = WScriptNullType())
        : ProcessId(_ProcessId), null(_null)
    {
    }
};
CHECK_SIZE(tEndProcessData, 0x8);

struct tEndTaskData {
    unsigned int ProcessId;         // 0x00
    WScriptNullType null;           // 0x04

    tEndTaskData() {}
    tEndTaskData(unsigned int _ProcessId, const WScriptNullType& _null = WScriptNullType())
        : ProcessId(_ProcessId), null(_null)
    {
    }
};
CHECK_SIZE(tEndTaskData, 0x8);

// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct tRiderActionData {
    int Type;                       // 0x00
    WScriptNullType null;           // 0x04

    tRiderActionData() {}
    tRiderActionData(int _Type, const WScriptNullType& _null = WScriptNullType())
        : Type(_Type), null(_null)
    {
    }
};
CHECK_SIZE(tRiderActionData, 0x8);

struct tAIRandomData {
    float Lo;                       // 0x00
    float Hi;                       // 0x04
    WScriptNullType null;           // 0x08

    tAIRandomData() {}
    tAIRandomData(float _Lo, float _Hi, const WScriptNullType& _null = WScriptNullType())
        : Lo(_Lo), Hi(_Hi), null(_null)
    {
    }
};
CHECK_SIZE(tAIRandomData, 0xC);

struct tCurrentTrickData {
    int Cmd;                        // 0x00
    WScriptNullType null;           // 0x04

    tCurrentTrickData() {}
    tCurrentTrickData(int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : Cmd(_Cmd), null(_null)
    {
    }
};
CHECK_SIZE(tCurrentTrickData, 0x8);

// From peak3project's fork (github.com/peak3project/ssx3).
struct tRiderMetricData {
    int Cmd;                        // 0x00
    WScriptNullType null;           // 0x04

    tRiderMetricData() {}
    tRiderMetricData(int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : Cmd(_Cmd), null(_null)
    {
    }
};
CHECK_SIZE(tRiderMetricData, 0x8);

struct tCrowd3dData {
    tResourceID InstId;             // 0x00
    int Cmd;                        // 0x04
    WScriptNullType null;           // 0x08

    tCrowd3dData() {}
    tCrowd3dData(tResourceID _InstId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tCrowd3dData, 0xC);

struct tCrowd2dData {
    tResourceID InstId;             // 0x00
    int Cmd;                        // 0x04
    int Mesh;                       // 0x08
    int Context;                    // 0x0C
    WScriptNullType null;           // 0x10

    tCrowd2dData() {}
    tCrowd2dData(tResourceID _InstId, int _Cmd, int _Mesh, int _Context,
                 const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Cmd(_Cmd), Mesh(_Mesh), Context(_Context), null(_null)
    {
    }
};

CHECK_SIZE(tCrowd2dData, 0x14);

struct tUpdateDisplayPointsData {
    int Points;                     // 0x00
    int Goal;                       // 0x04
    WScriptNullType null;           // 0x08

    tUpdateDisplayPointsData() {}
    tUpdateDisplayPointsData(int _Points, int _Goal, const WScriptNullType& _null = WScriptNullType())
        : Points(_Points), Goal(_Goal), null(_null)
    {
    }
};

CHECK_SIZE(tUpdateDisplayPointsData, 0xC);

struct tUpdateDisplayCountData {
    int Count;                      // 0x00
    int Max;                        // 0x04
    WScriptNullType null;           // 0x08

    tUpdateDisplayCountData() {}
    tUpdateDisplayCountData(int _Count, int _Max, const WScriptNullType& _null = WScriptNullType())
        : Count(_Count), Max(_Max), null(_null)
    {
    }
};

CHECK_SIZE(tUpdateDisplayCountData, 0xC);

struct tUpdateDisplayTicksData {
    int Ticks;                      // 0x00
    int Dir;                        // 0x04
    WScriptNullType null;           // 0x08

    tUpdateDisplayTicksData() {}
    tUpdateDisplayTicksData(int _Ticks, int _Dir, const WScriptNullType& _null = WScriptNullType())
        : Ticks(_Ticks), Dir(_Dir), null(_null)
    {
    }
};

CHECK_SIZE(tUpdateDisplayTicksData, 0xC);

// From peak3project's fork (github.com/peak3project/ssx3).
struct tUpdateDisplayHeightData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tUpdateDisplayHeightData() {}
    tUpdateDisplayHeightData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tUpdateDisplayHeightData, 0x8);

struct tPassthroughGateData {
    int GateId;                     // 0x00
    WScriptNullType null;           // 0x04

    tPassthroughGateData() {}
    tPassthroughGateData(int _GateId, const WScriptNullType& _null = WScriptNullType())
        : GateId(_GateId), null(_null)
    {
    }
};
CHECK_SIZE(tPassthroughGateData, 0x8);

struct tUpdateDisplayTrickData {
    int Rail;                       // 0x00
    int RailSpin;                   // 0x04
    int TakeOff;                    // 0x08
    int Orient;                     // 0x0C
    int Spin;                       // 0x10
    int Reps;                       // 0x14
    int Flip;                       // 0x18
    int Special;                    // 0x1C
    int PostSpin;                   // 0x20
    int UberGrind;                  // 0x24
    int Grab;                       // 0x28
    int ToLate;                     // 0x2C
    int LateGrab;                   // 0x30
    int HandPlant;                  // 0x34
    int Land;                       // 0x38
    int Press;                      // 0x3C
    WScriptNullType null;           // 0x40

    tUpdateDisplayTrickData() {}
    tUpdateDisplayTrickData(int _Rail, int _RailSpin, int _TakeOff, int _Orient, int _Spin, int _Reps, int _Flip,
                            int _Special, int _PostSpin, int _UberGrind, int _Grab, int _ToLate, int _LateGrab,
                            int _HandPlant, int _Land, int _Press,
                            const WScriptNullType& _null = WScriptNullType())
        : Rail(_Rail), RailSpin(_RailSpin), TakeOff(_TakeOff), Orient(_Orient), Spin(_Spin), Reps(_Reps),
          Flip(_Flip), Special(_Special), PostSpin(_PostSpin), UberGrind(_UberGrind), Grab(_Grab),
          ToLate(_ToLate), LateGrab(_LateGrab), HandPlant(_HandPlant), Land(_Land), Press(_Press), null(_null)
    {
    }
};

CHECK_SIZE(tUpdateDisplayTrickData, 0x44);

struct tReplayData {
    int Cmd;                        // 0x00
    WScriptNullType null;           // 0x04

    tReplayData() {}
    tReplayData(int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : Cmd(_Cmd), null(_null)
    {
    }
};
CHECK_SIZE(tReplayData, 0x8);

struct tRiderHeightData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tRiderHeightData() {}
    tRiderHeightData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tRiderHeightData, 0x8);

struct tCameraData {
    int Cmd;                        // 0x00
    int Type;                       // 0x04
    WScriptNullType null;           // 0x08

    tCameraData() {}
    tCameraData(int _Cmd, int _Type, const WScriptNullType& _null = WScriptNullType())
        : Cmd(_Cmd), Type(_Type), null(_null)
    {
    }
};

CHECK_SIZE(tCameraData, 0xC);

// From peak3project's fork (github.com/peak3project/ssx3).
struct tCameraShakeData {
    int Type;                       // 0x00
    int Proximity;                  // 0x04
    tResourceID InstId;             // 0x08
    float Scale;                    // 0x0C
    WScriptNullType null;           // 0x10

    tCameraShakeData() {}
    tCameraShakeData(int _Type, int _Proximity, tResourceID _InstId, float _Scale,
                     const WScriptNullType& _null = WScriptNullType())
        : Type(_Type), Proximity(_Proximity), InstId(_InstId), Scale(_Scale), null(_null)
    {
    }
};

CHECK_SIZE(tCameraShakeData, 0x14);

struct tAddMagnetData {
    tResourceID InstId;             // 0x00
    float Radius;                   // 0x04
    float Speed;                    // 0x08
    WScriptNullType null;           // 0x0C

    tAddMagnetData() {}
    tAddMagnetData(tResourceID _InstId, float _Radius, float _Speed,
                   const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Radius(_Radius), Speed(_Speed), null(_null)
    {
    }
};

CHECK_SIZE(tAddMagnetData, 0x10);

struct tLightningData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tLightningData() {}
    tLightningData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tLightningData, 0x8);

// From peak3project's fork (github.com/peak3project/ssx3).
// Up to eight instances for an avalanche; an invalid id skips the place. (EA's later function is empty: the names are
// those of the arguments of cAvalanche::addAvalancheNode.)
struct tMiniAvalancheData {
    int AvalancheId;                // 0x00
    tResourceID InstId1;            // 0x04
    tResourceID InstId2;            // 0x08
    tResourceID InstId3;            // 0x0C
    tResourceID InstId4;            // 0x10
    tResourceID InstId5;            // 0x14
    tResourceID InstId6;            // 0x18
    tResourceID InstId7;            // 0x1C
    tResourceID InstId8;            // 0x20
    int Type[8];                    // 0x24
    float Life[8];                  // 0x44
    float FadeIn[8];                // 0x64
    float FadeOut[8];               // 0x84
    float Speed[8];                 // 0xA4
    WScriptNullType null;           // 0xC4

    tMiniAvalancheData() {}
    tMiniAvalancheData(int _AvalancheId, tResourceID _InstId, int _Type, float _Life, float _FadeIn, float _FadeOut,
                       float _Speed, const WScriptNullType& _null = WScriptNullType())
        : AvalancheId(_AvalancheId), InstId1(_InstId), InstId2(_InstId), InstId3(_InstId), InstId4(_InstId),
          InstId5(_InstId), InstId6(_InstId), InstId7(_InstId), InstId8(_InstId)
    {
        Type[7] = Type[6] = Type[5] = Type[4] = Type[3] = Type[2] = Type[1] = Type[0] = _Type;
        Life[7] = Life[6] = Life[5] = Life[4] = Life[3] = Life[2] = Life[1] = Life[0] = _Life;
        FadeIn[7] = FadeIn[6] = FadeIn[5] = FadeIn[4] = FadeIn[3] = FadeIn[2] = FadeIn[1] = FadeIn[0] = _FadeIn;
        FadeOut[7] = FadeOut[6] = FadeOut[5] = FadeOut[4] = FadeOut[3] = FadeOut[2] = FadeOut[1] = FadeOut[0] =
                _FadeOut;
        Speed[7] = Speed[6] = Speed[5] = Speed[4] = Speed[3] = Speed[2] = Speed[1] = Speed[0] = _Speed;
        null = _null;
    }
};
CHECK_OFFSET(tMiniAvalancheData, InstId1, 0x04);
CHECK_OFFSET(tMiniAvalancheData, Speed, 0xA4);
CHECK_OFFSET(tMiniAvalancheData, null, 0xC4);
CHECK_SIZE(tMiniAvalancheData, 0xC8);

struct tTriggerMiniAvalancheData {
    int AvalancheId;                // 0x00
    WScriptNullType null;           // 0x04

    tTriggerMiniAvalancheData() {}
    tTriggerMiniAvalancheData(int _AvalancheId, const WScriptNullType& _null = WScriptNullType())
        : AvalancheId(_AvalancheId), null(_null)
    {
    }
};
CHECK_SIZE(tTriggerMiniAvalancheData, 0x8);

struct tAddAvaSplineData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tAddAvaSplineData() {}
    tAddAvaSplineData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tAddAvaSplineData, 0x8);

struct tIsIconEnabledData {
    int Type;                       // 0x00
    WScriptNullType null;           // 0x04

    tIsIconEnabledData() {}
    tIsIconEnabledData(int _Type, const WScriptNullType& _null = WScriptNullType()) : Type(_Type), null(_null) {}
};
CHECK_SIZE(tIsIconEnabledData, 0x8);

struct tMessageCenterData {
    unsigned int TitleId;           // 0x00
    unsigned int MsgId;             // 0x04
    WScriptNullType null;           // 0x08

    tMessageCenterData() {}
    tMessageCenterData(unsigned int _TitleId, unsigned int _MsgId,
                       const WScriptNullType& _null = WScriptNullType())
        : TitleId(_TitleId), MsgId(_MsgId), null(_null)
    {
    }
};

CHECK_SIZE(tMessageCenterData, 0xC);

struct tDangerStartData {
    tResourceID InstId;             // 0x00
    float Radius;                   // 0x04
    float Delay;                    // 0x08
    WScriptNullType null;           // 0x0C

    tDangerStartData() {}
    tDangerStartData(tResourceID _InstId, float _Radius, float _Delay,
                     const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Radius(_Radius), Delay(_Delay), null(_null)
    {
    }
};

CHECK_SIZE(tDangerStartData, 0x10);

struct tDangerEndData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tDangerEndData() {}
    tDangerEndData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tDangerEndData, 0x8);

struct tEnableDangerZoneData {
    tResourceID InstId;             // 0x00
    int Level;                      // 0x04
    WScriptNullType null;           // 0x08

    tEnableDangerZoneData() {}
    tEnableDangerZoneData(tResourceID _InstId, int _Level, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Level(_Level), null(_null)
    {
    }
};

CHECK_SIZE(tEnableDangerZoneData, 0xC);

struct tDisableDangerZoneData {
    tResourceID InstId;             // 0x00
    WScriptNullType null;           // 0x04

    tDisableDangerZoneData() {}
    tDisableDangerZoneData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tDisableDangerZoneData, 0x8);

struct tMultiParticleData : public tParticleData {
    int Id;                         // 0xD8
    int MaxInst;                    // 0xDC
    WScriptNullType null;           // 0xE0

    tMultiParticleData() {}
    tMultiParticleData(int _NumParticles, int _NumBlur, float _Duration, float _Damp, float _Size, float _Life,
                       float _SizeR, float _LifeR, float _BlurStep, float _OffX, float _OffY, float _OffZ,
                       float _R0X, float _R0Y, float _R0Z, float _R1X, float _R1Y, float _R1Z, float _VelX,
                       float _VelY, float _VelZ, float _R0VX, float _R0VY, float _R0VZ, float _R1VX, float _R1VY,
                       float _R1VZ, float _R2VX, float _R2VY, float _R2VZ, float _ForceX, float _ForceY,
                       float _ForceZ, float _StartColA, float _StartColR, float _StartColG, float _StartColB,
                       float _EndColA, float _EndColR, float _EndColG, float _EndColB, float _R0A, float _R0R,
                       float _R0G, float _R0B, float _R1A, float _R1R, float _R1G, float _R1B, int _TextureId,
                       int _BlendMode, float _SizeFinal, int _NumFlipTextures, float _FlipTextureRate, int _Id,
                       int _MaxInst, const WScriptNullType& _null = WScriptNullType())
        : tParticleData(_NumParticles, _NumBlur, _Duration, _Damp, _Size, _Life, _SizeR, _LifeR, _BlurStep,
                        _OffX, _OffY, _OffZ, _R0X, _R0Y, _R0Z, _R1X, _R1Y, _R1Z, _VelX, _VelY, _VelZ, _R0VX,
                        _R0VY, _R0VZ, _R1VX, _R1VY, _R1VZ, _R2VX, _R2VY, _R2VZ, _ForceX, _ForceY, _ForceZ,
                        _StartColA, _StartColR, _StartColG, _StartColB, _EndColA, _EndColR, _EndColG, _EndColB,
                        _R0A, _R0R, _R0G, _R0B, _R1A, _R1R, _R1G, _R1B, _TextureId, _BlendMode, _SizeFinal,
                        _NumFlipTextures, _FlipTextureRate),
          Id(_Id), MaxInst(_MaxInst), null(_null)
    {
    }
};

CHECK_SIZE(tMultiParticleData, 0xE4);

struct tMultiParticleInstData {
    int Id;                         // 0x00
    tResourceID InstId;             // 0x04
    int Cmd;                        // 0x08
    WScriptNullType null;           // 0x0C

    tMultiParticleInstData() {}
    tMultiParticleInstData(int _Id, tResourceID _InstId, int _Cmd,
                           const WScriptNullType& _null = WScriptNullType())
        : Id(_Id), InstId(_InstId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tMultiParticleInstData, 0x10);

struct tCheckGateData {
    tResourceID InstId1;            // 0x00
    tResourceID InstId2;            // 0x04
    tResourceID InstId3;            // 0x08
    WScriptNullType null;           // 0x0C

    tCheckGateData() {}
    tCheckGateData(tResourceID _InstId1, tResourceID _InstId2, tResourceID _InstId3,
                   const WScriptNullType& _null = WScriptNullType())
        : InstId1(_InstId1), InstId2(_InstId2), InstId3(_InstId3), null(_null)
    {
    }
};

CHECK_SIZE(tCheckGateData, 0x10);

struct tShowMessageIconData {
    unsigned int TitleId;           // 0x00
    unsigned int MsgId;             // 0x04
    WScriptNullType null;           // 0x08

    tShowMessageIconData() {}
    tShowMessageIconData(unsigned int _TitleId, unsigned int _MsgId,
                         const WScriptNullType& _null = WScriptNullType())
        : TitleId(_TitleId), MsgId(_MsgId), null(_null)
    {
    }
};

CHECK_SIZE(tShowMessageIconData, 0xC);

#endif // WSCRIPT_WSCRIPTFUNCDATA_H
