#ifndef VISUALFX_AVALANCHE_H
#define VISUALFX_AVALANCHE_H
#pragma interface

// The avalanches: objects of the track that roll down it along the paths recorded for them.
//
// The world scripts add the objects (addAvalancheNode) and start an avalanche (triggerAvalanche). The paths come from
// the course's data file; EA's debug menu worked them out (calculate) and saved them.
//   tAvalanche, tAvalancheNode               an avalanche and one of its objects, with its recorded history
//   tActiveAvalanche, tActiveAvalancheNode   the same while it is going
//
// The names are EA's, from SSX On Tour's debug data. Where the sizes come from: docs/classes/avalanche.md.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/matrixvu.h"
#include "render/particle.h"   /* cDynamicColourEmitter */
#include "visualfx/visualeffectsman.h"   /* cVisualEffect */
#include "bx/memory.h"

struct cBxReplayFrame;
struct cReplayFramePtr;
struct tActiveAvalancheNode;
struct tAvalanche;
struct tAvalancheNode;
struct tInstanceRecord;
struct tParticleData;

// What the nodes near a position add up to (0x20).
struct tAvalanchePositionalData {
    t4Vector m_averagePosition;              // 0x000
    float m_averageScale;                    // 0x010
    float m_distance;                        // 0x014 the nearest object's
    int m_numNodes;                          // 0x018
    bool32 m_isRockAvalanche;                // 0x01C some of them stay for good (kBase_Permanent)
};

CHECK_SIZE(tAvalanchePositionalData, 0x20);

// One frame of an object's history, as it is in the data file.
struct tAvalanchePackedFrameData {
    signed char m_x;                         // 0x000 from the frame before (times kAvalancheResolutionUnits)
    signed char m_y;                         // 0x001
    signed char m_z;                         // 0x002
    unsigned char m_r;                       // 0x003 128 is the colour as it is
    unsigned char m_g;                       // 0x004
    unsigned char m_b;                       // 0x005
    signed char m_rx;                        // 0x006 the axis of its turn in the frame, times 127
    signed char m_ry;                        // 0x007
    signed char m_rz;                        // 0x008
    unsigned char m_rs;                      // 0x009 how far it turns: 255 is 120 degrees (kMaxTurnInFrame)

    void setPositionOffset(float x, float y, float z);
    void setColour(float r, float g, float b);
    void setRotation(float x, float y, float z, float speed);
};

CHECK_OFFSET(tAvalanchePackedFrameData, m_x, 0x000);
CHECK_OFFSET(tAvalanchePackedFrameData, m_y, 0x001);
CHECK_OFFSET(tAvalanchePackedFrameData, m_z, 0x002);
CHECK_OFFSET(tAvalanchePackedFrameData, m_r, 0x003);
CHECK_OFFSET(tAvalanchePackedFrameData, m_g, 0x004);
CHECK_OFFSET(tAvalanchePackedFrameData, m_b, 0x005);
CHECK_OFFSET(tAvalanchePackedFrameData, m_rx, 0x006);
CHECK_OFFSET(tAvalanchePackedFrameData, m_ry, 0x007);
CHECK_OFFSET(tAvalanchePackedFrameData, m_rz, 0x008);
CHECK_OFFSET(tAvalanchePackedFrameData, m_rs, 0x009);
CHECK_SIZE(tAvalanchePackedFrameData, 0x00A);

// Where an object is, which colour the snow has there and how it is turned.
struct tAvalancheFrameData {
    t4Vector m_position;                     // 0x000
    t4Vector m_colour;                       // 0x010
    t4MatrixVU m_rotation;                   // 0x020
};

CHECK_OFFSET(tAvalancheFrameData, m_position, 0x00);
CHECK_OFFSET(tAvalancheFrameData, m_colour, 0x10);
CHECK_OFFSET(tAvalancheFrameData, m_rotation, 0x20);
CHECK_SIZE(tAvalancheFrameData, 0x60);

struct tAvalancheCollision {
    float m_time;                            // 0x000 seconds
    tInstanceRecord* m_inst;                 // 0x004
};

CHECK_OFFSET(tAvalancheCollision, m_time, 0x000);
CHECK_OFFSET(tAvalancheCollision, m_inst, 0x004);
CHECK_SIZE(tAvalancheCollision, 0x008);

struct tAvalancheGroundCollision {
    unsigned short m_time;                   // 0x000 in frames
    unsigned short m_nodeId;                 // 0x002 its place in the avalanche's list
};

CHECK_OFFSET(tAvalancheGroundCollision, m_time, 0x000);
CHECK_OFFSET(tAvalancheGroundCollision, m_nodeId, 0x002);
CHECK_SIZE(tAvalancheGroundCollision, 0x004);

struct tAvalanche {
    int m_id;                                // 0x000
    tAvalancheNode* m_nodeList;              // 0x004
    tAvalanche* m_next;                      // 0x008
    unsigned short m_numCollisions;          // 0x00C
    unsigned short m_numGroundCollisions;    // 0x00E
    tAvalancheCollision m_collisions[32];    // 0x010 the objects it hits, by time
    tAvalancheGroundCollision m_groundCollisions[64];// 0x110 where it hits the ground, by time

    void init(int id)
    {
        m_id = id;
        m_next = 0;
        m_numCollisions = 0;
        m_numGroundCollisions = 0;
        m_nodeList = 0;
    }
    void calculate();
    tAvalancheNode* getNode(tInstanceRecord* inst);
    void addGroundCollision(int time, tAvalancheNode* node);
};

CHECK_OFFSET(tAvalanche, m_id, 0x000);
CHECK_OFFSET(tAvalanche, m_nodeList, 0x004);
CHECK_OFFSET(tAvalanche, m_next, 0x008);
CHECK_OFFSET(tAvalanche, m_numCollisions, 0x00C);
CHECK_OFFSET(tAvalanche, m_numGroundCollisions, 0x00E);
CHECK_OFFSET(tAvalanche, m_collisions, 0x010);
CHECK_OFFSET(tAvalanche, m_groundCollisions, 0x110);
CHECK_SIZE(tAvalanche, 0x210);

// One object of an avalanche.
struct tAvalancheNode {
    tParticleData m_data;                    // 0x000 the powder
    char unk_0D8[0x8];                       // 0x0D8 to a multiple of 16
    t4Vector m_start;                        // 0x0E0
    // What becomes of the object (names ours). One that stays for good has no powder and does not fade out.
    enum eBaseType { kBase_Bounce = 0, kBase_NoBounce = 1, kBase_Permanent = 2 };
    // The type the world scripts give; the others do not bounce either.
    enum { kScriptType_Bounce = 2, kScriptType_Permanent = 5 };
    unsigned short m_baseType;               // 0x0F0 eBaseType
    unsigned char m_hasEmitter;              // 0x0F2
    unsigned char m_historyDeleteable;       // 0x0F3 m_history is its own, not in the data file
    tAvalancheNode* m_next;                  // 0x0F4
    tInstanceRecord* m_instance;             // 0x0F8 the object
    tAvalanchePackedFrameData* m_history;    // 0x0FC a frame every 1/30 second
    float m_life;                            // 0x100 in frames, as the fades
    float m_fadein;                          // 0x104
    float m_fadeout;                         // 0x108
    float m_speed;                           // 0x10C
    float m_radius;                          // 0x110
    tActiveAvalancheNode* m_activeNode;      // 0x114 while it is going
    char unk_118[0x8];                       // 0x118 to a multiple of 16

    void calculate(tAvalanche* avalanche);
    void fixVelocity(t4Vector& velocity);
};

CHECK_OFFSET(tAvalancheNode, m_data, 0x000);
CHECK_OFFSET(tAvalancheNode, unk_0D8, 0x0D8);
CHECK_OFFSET(tAvalancheNode, m_start, 0x0E0);
CHECK_OFFSET(tAvalancheNode, m_baseType, 0x0F0);
CHECK_OFFSET(tAvalancheNode, m_hasEmitter, 0x0F2);
CHECK_OFFSET(tAvalancheNode, m_historyDeleteable, 0x0F3);
CHECK_OFFSET(tAvalancheNode, m_next, 0x0F4);
CHECK_OFFSET(tAvalancheNode, m_instance, 0x0F8);
CHECK_OFFSET(tAvalancheNode, m_history, 0x0FC);
CHECK_OFFSET(tAvalancheNode, m_life, 0x100);
CHECK_OFFSET(tAvalancheNode, m_fadein, 0x104);
CHECK_OFFSET(tAvalancheNode, m_fadeout, 0x108);
CHECK_OFFSET(tAvalancheNode, m_speed, 0x10C);
CHECK_OFFSET(tAvalancheNode, m_radius, 0x110);
CHECK_OFFSET(tAvalancheNode, m_activeNode, 0x114);
CHECK_OFFSET(tAvalancheNode, unk_118, 0x118);
CHECK_SIZE(tAvalancheNode, 0x120);

// An avalanche that is going.
struct tActiveAvalanche {
    tAvalanche* m_avalanche;                 // 0x000 0: a free slot
    tActiveAvalancheNode* m_activeNodeList;  // 0x004
    tActiveAvalancheNode** m_activeNodeArray; // 0x008 by number; 0 for one that has ended
    int m_frame;                             // 0x00C unused
    int m_nextCollision;                     // 0x010
    int m_nextGroundCollision;               // 0x014
    float m_currTime;                        // 0x018 seconds

    bool isActive() { return m_avalanche != 0; }
    void buildArray();
    void render();
    void update();
    void end();
};

CHECK_OFFSET(tActiveAvalanche, m_avalanche, 0x000);
CHECK_OFFSET(tActiveAvalanche, m_activeNodeList, 0x004);
CHECK_OFFSET(tActiveAvalanche, m_activeNodeArray, 0x008);
CHECK_OFFSET(tActiveAvalanche, m_frame, 0x00C);
CHECK_OFFSET(tActiveAvalanche, m_nextCollision, 0x010);
CHECK_OFFSET(tActiveAvalanche, m_nextGroundCollision, 0x014);
CHECK_OFFSET(tActiveAvalanche, m_currTime, 0x018);
CHECK_SIZE(tActiveAvalanche, 0x01C);

// An object on its way.
struct tActiveAvalancheNode {
    int m_lastKeyFrame;                      // 0x000
    char unk_004[0xC];                       // 0x004 to a multiple of 16
    t4Vector m_lastKeyFramePosition;         // 0x010
    t4MatrixVU m_lastKeyFrameRotation;       // 0x020
    t4Vector m_position;                     // 0x060
    t4MatrixVU m_rotation;                   // 0x070
    float m_objectScale;                     // 0x0B0
    float m_emitterAlphaScale;               // 0x0B4
    char unk_0B8[0x8];                       // 0x0B8 to a multiple of 16
    t4Vector m_colour;                       // 0x0C0
    cDynamicColourEmitter m_emitter;         // 0x0D0
    tAvalancheNode* m_node;                  // 0x2E0 0: a free slot
    tActiveAvalancheNode* m_next;            // 0x2E4
    unsigned int m_endFrame;                 // 0x2E8 unused
    int m_updateEmitters;                    // 0x2EC the powder goes along to the first frame (a replay's restore)

    void calculateScale(float currTime);
    void rewind(tAvalancheNode* node)
    {
        m_lastKeyFrame = 0;
        m_lastKeyFramePosition = node->m_start;
        m_lastKeyFrameRotation = t4mat_Identity;
    }
    // Where the node is at a time. Goes there from the last frame it was asked for, frame by frame.
    tAvalancheFrameData getFrameData(float time);
    bool update(float currTime);
    void end(bool forceEnd);
    void renderLines();

    ~tActiveAvalancheNode();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

HOST_OWN_LAYOUT(tActiveAvalancheNode); // runtime-only (the replay saves ids / times); polymorphic m_emitter
CHECK_OFFSET(tActiveAvalancheNode, m_lastKeyFrame, 0x000);
CHECK_OFFSET(tActiveAvalancheNode, unk_004, 0x004);
CHECK_OFFSET(tActiveAvalancheNode, m_lastKeyFramePosition, 0x010);
CHECK_OFFSET(tActiveAvalancheNode, m_lastKeyFrameRotation, 0x020);
CHECK_OFFSET(tActiveAvalancheNode, m_position, 0x060);
CHECK_OFFSET(tActiveAvalancheNode, m_rotation, 0x070);
CHECK_OFFSET(tActiveAvalancheNode, m_objectScale, 0x0B0);
CHECK_OFFSET(tActiveAvalancheNode, m_emitterAlphaScale, 0x0B4);
CHECK_OFFSET(tActiveAvalancheNode, unk_0B8, 0x0B8);
CHECK_OFFSET(tActiveAvalancheNode, m_colour, 0x0C0);
CHECK_OFFSET(tActiveAvalancheNode, m_emitter, 0x0D0);
CHECK_OFFSET(tActiveAvalancheNode, m_node, 0x2E0);
CHECK_OFFSET(tActiveAvalancheNode, m_next, 0x2E4);
CHECK_OFFSET(tActiveAvalancheNode, m_endFrame, 0x2E8);
CHECK_OFFSET(tActiveAvalancheNode, m_updateEmitters, 0x2EC);
CHECK_SIZE(tActiveAvalancheNode, 0x2F0);

// Everything is static: the object is only there for its virtual functions.
struct cAvalanche : cVisualEffect {
    // Names ours but for the first. kNotTriggered: what triggerAvalanche gives when it did not start one.
    // kInstance_AvalancheNode is a bit of tInstanceRecord::m_sRenderFlags; the node's number is in the bits from 8.
    enum {
        kAvalancheCookie = 0x2BEEF00,       // the data file's first word
        kNodeCookie = 0xBEEF,               // and the first of each object's
        kMaxActiveNodes = 64,
        kMaxActiveAvalanches = 16,
        kNotTriggered = (int)0x80000000,
        kInstance_AvalancheNode = 2
    };

    cAvalanche() { cAvalanche::init(); }
    virtual ~cAvalanche();
    virtual void update();
    virtual void render();
    virtual void init();
    static void reset();
    static void readFromReplayFrame(cReplayFramePtr* frame);
    static tAvalanchePositionalData getAvalancheDataByPosition(t3Vector position);
    static t4Vector getColour(tInstanceRecord* inst);
    static void SaveData();
    static void SaveData(bool littleEndian, const char* extension);
    static int writeData(bool littleEndian, int handle, int offset, char* data, int size, int count);
    static void LoadData();
    static void resolve(void* file);
    static void addAvalancheNode(int avalancheId, tInstanceRecord* inst, float life, float fadein, float fadeout,
                                 float speed, int type);
    static void setAvalancheNodeEmitterData(tInstanceRecord* inst, tParticleData* data);
    static void calculate();
    static int triggerAvalanche(int id);
    static void end();
    static void getTransform(tInstanceRecord* inst, t4Matrix& mat);
    static void writeToReplayFrame(cReplayFramePtr* frame);
    static void resolveDataPointers();
    // For the debug menu.
    static int& Enable() { return m_Enable; }
    static int& Recalc() { return m_Recalc; }
    static float& Brightness() { return m_Brightness; }
    static int& UseLightMapColour() { return m_UseLightMapColour; }
    static int& UseEndColour() { return m_UseEndColour; }
    static int& SquareLerp() { return m_SquareLerp; }
    static int& Save() { return m_Save; }
    static int& Load() { return m_Load; }
    static float& MinImpactVelocity() { return m_MinImpactVelocity; }
    static int& RenderEmitters() { return m_RenderEmitters; }
    static int& RenderLines() { return m_RenderLines; }
    static int& Trigger() { return m_Trigger; }
    static int& Update() { return m_Update; }
    static float& UpdateTimeStep() { return m_UpdateTimeStep; }
    static float& RotationalVelocityScale() { return m_RotationalVelocityScale; }
    static float& RandomBounceChance() { return m_RandomBounceChance; }
    static float& RandomBounceVelocityScaleXY() { return m_RandomBounceVelocityScaleXY; }
    static float& RandomBounceVelocityScaleZ() { return m_RandomBounceVelocityScaleZ; }
    static float& RandomBounceVelocityScale() { return m_RandomBounceVelocityScale; }
    static int& AvalancheId() { return m_AvalancheId; }
    static float& Gravity() { return m_Gravity; }
    static float& VelocityDamping() { return m_VelocityDamping; }
    static float& NormalVelocityScale() { return m_NormalVelocityScale; }
    static float& ForwardVelocityScale() { return m_ForwardVelocityScale; }
    static float& NormalToForwardScale() { return m_NormalToForwardScale; }
    static float& MaxVelocity() { return m_MaxVelocity; }
    static float& Damping() { return m_Damping; }
    static int& NumParticles() { return m_NumParticles; }
    static float& DefaultSize() { return m_DefaultSize; }
    static float& PatchColourScale() { return m_PatchColourScale; }
    static float& Seed() { return m_Seed; }
    static float& PatchColourScale2() { return m_PatchColourScale2; }

    static void unresolve() { reset(); }
    static int fileDataDeleteable() { return m_fileDataDeleteable; }
    static int isBadCookie() { return m_badCookie; }

    static float m_Brightness __asm__("cAvalanche_m_Brightness");
    static float m_Damping __asm__("cAvalanche_m_Damping");
    static float m_DefaultSize __asm__("cAvalanche_m_DefaultSize");
    static float m_ForwardVelocityScale __asm__("cAvalanche_m_ForwardVelocityScale");
    static float m_Gravity __asm__("cAvalanche_m_Gravity");
    static float m_MaxVelocity __asm__("cAvalanche_m_MaxVelocity");
    static float m_MinImpactVelocity __asm__("cAvalanche_m_MinImpactVelocity");
    static float m_NormalToForwardScale __asm__("cAvalanche_m_NormalToForwardScale");
    static float m_NormalVelocityScale __asm__("cAvalanche_m_NormalVelocityScale");
    static float m_PatchColourScale __asm__("cAvalanche_m_PatchColourScale");
    static float m_PatchColourScale2 __asm__("cAvalanche_m_PatchColourScale2");
    static float m_RandomBounceChance __asm__("cAvalanche_m_RandomBounceChance");
    static float m_RandomBounceVelocityScale __asm__("cAvalanche_m_RandomBounceVelocityScale");
    static float m_RandomBounceVelocityScaleXY __asm__("cAvalanche_m_RandomBounceVelocityScaleXY");
    static float m_RandomBounceVelocityScaleZ __asm__("cAvalanche_m_RandomBounceVelocityScaleZ");
    static float m_RotationalVelocityScale __asm__("cAvalanche_m_RotationalVelocityScale");
    static float m_Seed __asm__("cAvalanche_m_Seed");
    static float m_UpdateTimeStep __asm__("cAvalanche_m_UpdateTimeStep");
    static float m_VelocityDamping __asm__("cAvalanche_m_VelocityDamping");
    static int m_AvalancheId __asm__("cAvalanche_m_AvalancheId");
    static int m_Enable __asm__("cAvalanche_m_Enable");
    static int m_Load __asm__("cAvalanche_m_Load");
    static int m_NumParticles __asm__("cAvalanche_m_NumParticles");
    static int m_Recalc __asm__("cAvalanche_m_Recalc");
    static int m_RenderEmitters __asm__("cAvalanche_m_RenderEmitters");
    static int m_RenderLines __asm__("cAvalanche_m_RenderLines");
    static int m_Save __asm__("cAvalanche_m_Save");
    static int m_SquareLerp __asm__("cAvalanche_m_SquareLerp");
    static int m_Trigger __asm__("cAvalanche_m_Trigger");
    static int m_Update __asm__("cAvalanche_m_Update");
    static int m_UseEndColour __asm__("cAvalanche_m_UseEndColour");
    static int m_UseLightMapColour __asm__("cAvalanche_m_UseLightMapColour");
    static int m_badCookie __asm__("cAvalanche_m_badCookie");
    static int m_fileDataDeleteable __asm__("cAvalanche_m_fileDataDeleteable");
    static int m_numNodes __asm__("cAvalanche_m_numNodes");
    static int m_resolved __asm__("cAvalanche_m_resolved");
    static tActiveAvalancheNode m_activeNodes[kMaxActiveNodes] __asm__("cAvalanche_m_activeNodes");
    static tActiveAvalanche m_activeAvalanches[kMaxActiveAvalanches] __asm__("cAvalanche_m_activeAvalanches");
    static tAvalancheNode* m_nodeList[256] __asm__("cAvalanche_m_nodeList");
    static tAvalanche* m_avalancheList __asm__("cAvalanche_m_avalancheList");
    static void* m_filedata __asm__("cAvalanche_m_filedata");
};

CHECK_SIZE(cAvalanche, 0x004);
RETAIL_VTABLE_ALIAS("_vt$10cAvalanche", "cAvalanche_vtbl")

extern void* cAvalanche_vtbl[];

#endif /* VISUALFX_AVALANCHE_H */
