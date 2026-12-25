#ifdef SKIP_ASM
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for.
#pragma implementation "objnode.h"
#endif
#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "object/bucketman.h"
#include "object/effectmodifier.h"
#include "render/particle.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "world/instancerecord.h"
#include "object/modifierblock.h"
#include "world/worldrecords.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animobject.h"
#include "object/animnode.h"
#include "object/objnode.h"
#include "object/flexrailnode.h"
#include "object/animcombonode.h"
#include "world/worldview.h"
#include "object/uvscrollmodifier.h"
#include "object/transformmodifier.h"
#include "object/texflipmodifier.h"
#include "object/splinemodifier.h"
#include "object/railmodifier.h"
#include "replay/bxreplayframe.h"
#include "object/raillink.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/movenode.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/effectlink.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "object/instancenode.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/lightman.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("object/all_in_one_object", func_0035FDD0);
#ifdef SKIP_ASM
/**
 * Returns its first argument and does nothing else.
 *
 * It is variadic: the prologue only spills the remaining argument registers. Nothing references it.
 *
 * @return self
 */
extern "C" void* func_0035FDD0(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", __sti__all_in_one_object_cpp);
#ifdef SKIP_ASM
struct sV4_FE10 {
    float x, y, z, w;
    sV4_FE10(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
    sV4_FE10(float ax, const t3Vector& v) : x(ax), y(v.x), z(v.y), w(v.z) {}
    // Placement form without throw(): g++ then adds no null check (the original was a global's ctor call).
    void* operator new(unsigned int, void* p) { return p; }
};

// CatmullRom: a Catmull-Rom basis matrix
struct sMat_FE10 {
    float m[16];
    // arguments are the rows of the basis; stored transposed (column-major)
    sMat_FE10(const float& a00, const float& a01, const float& a02, const float& a03,
              const float& a10, const float& a11, const float& a12, const float& a13,
              const float& a20, const float& a21, const float& a22, const float& a23,
              const float& a30, const float& a31, const float& a32, const float& a33)
    {
        m[0] = a00; m[4] = a01; m[8] = a02; m[12] = a03;
        m[1] = a10; m[5] = a11; m[9] = a12; m[13] = a13;
        m[2] = a20; m[6] = a21; m[10] = a22; m[14] = a23;
        m[3] = a30; m[7] = a31; m[11] = a32; m[15] = a33;
    }
    void* operator new(unsigned int, void* p) { return p; }
};

void* cBucketMan_cBucketMan(void* self) __asm__("__10cBucketMan");

CFM_SAV_DECLARE(object)
extern sMat_FE10 CatmullRom_m __asm__("CatmullRom");
extern sV4_FE10 D_004FFB00_v __asm__("D_004FFB00");
extern tARGB D_004FFB10_v __asm__("D_004FFB10");

// Static initialisation of the unit's colour globals cfm_sav_*, the spline basis CatmullRom,
// D_004FFB00/D_004FFB10 and the list gBucketMan (g++ __static_initialization_and_destruction_0).
/**
 * Runs the railmodifier unit's static initialisation: builds its global vectors and matrices and the bucket manager.
 *
 * Only for priority DEFAULT_INIT_PRIORITY with initialize set. Constructs the colour/parameter vectors
 * cfm_sav_*, the Catmull-Rom basis CatmullRom used for rail segment matrices, D_004FFB00/D_004FFB10, and
 * gBucketMan (cBucketMan::cBucketMan).
 *
 * @param initialize  nonzero for construction
 * @param priority  init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void __sti__all_in_one_object_cpp(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(object);
        new (&CatmullRom_m) sMat_FE10(-0.5f, 1.5f, -1.5f, 0.5f,
                                      1.0f, -2.5f, 2.0f, -0.5f,
                                      -0.5f, 0.0f, 0.5f, 0.0f,
                                      0.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FFB00_v) sV4_FE10(1.0f, t3Vector(0.23f, 0.28f, 0.5f));
        new (&D_004FFB10_v) tARGB(cfm_sav_Render_Sky_kSkyColor_object);
        cBucketMan_cBucketMan(&gBucketMan);
    }
}
#endif

HEADER_INCLUDE_ASM("object/all_in_one_object", cObjNode_cObjNode2);

//100%
INCLUDE_ASM("object/all_in_one_object", update__8cObjNode);
#ifdef SKIP_ASM
/**
 * Does nothing: cObjNode's update has an empty body.
 */
void cObjNode::update()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", apply__8cObjNode);
#ifdef SKIP_ASM
/**
 * Does nothing: cObjNode's apply has an empty body.
 */
void cObjNode::apply()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", render__8cObjNode);
#ifdef SKIP_ASM
/**
 * Draws nothing: cObjNode's render has an empty body.
 */
void cObjNode::render()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", renderModel__8cObjNodePC8t4Matrixi);
#ifdef SKIP_ASM
/**
 * Draws nothing: cObjNode's renderModel has an empty body.
 */
void cObjNode::renderModel(const t4Matrix*, int)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", compare__C8cObjNodeP8cObjNode);
#ifdef SKIP_ASM
/**
 * Reports that a plain object node never sorts before another one.
 *
 * @return 0 (false)
 */
bool cObjNode::compare(cObjNode*) const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", equal__C8cObjNodeP8cObjNode);
#ifdef SKIP_ASM
/**
 * Reports that a plain object node never equals another one in sort order.
 *
 * @return 0 (false)
 */
bool cObjNode::equal(cObjNode*) const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getSortIndex__C8cObjNode);
#ifdef SKIP_ASM
/**
 * Returns a plain object node's sort index, which is always 0.
 *
 * @return 0
 */
unsigned int cObjNode::getSortIndex() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasParent__C8cObjNode);
#ifdef SKIP_ASM
/**
 * Reports that the object node has no parent.
 *
 * @return always 0
 */
bool cObjNode::hasParent() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isType__C8cObjNodei);
#ifdef SKIP_ASM
/**
 * Reports that the object node is not of the queried type.
 *
 * @return always 0
 */
bool cObjNode::isType(int) const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getSectionId__8cObjNode);
#ifdef SKIP_ASM
/**
 * Returns the world section of a plain object node, which has none.
 *
 * @return 0xFFFFFFFF (no section)
 */
unsigned int cObjNode::getSectionId()
{
    return 0xFFFFFFFFU;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", writeToReplayFrame__8cObjNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes nothing to the replay frame: cObjNode's writeToReplayFrame has an empty body.
 */
void cObjNode::writeToReplayFrame(cBxReplayFrame*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", readFromReplayFrame__8cObjNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads nothing from the replay frame: cObjNode's readFromReplayFrame has an empty body.
 */
void cObjNode::readFromReplayFrame(cBxReplayFrame*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", update__12cTypeObjNode);
#ifdef SKIP_ASM
/**
 * Does nothing: cTypeObjNode's update has an empty body.
 */
void cTypeObjNode::update()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", render__12cTypeObjNode);
#ifdef SKIP_ASM
/**
 * Draws nothing: cTypeObjNode's render has an empty body.
 */
void cTypeObjNode::render()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", shouldRebound__12cTypeObjNode);
#ifdef SKIP_ASM
/**
 * Reports that a typed object node should rebound.
 *
 * @return always true
 */
bool cTypeObjNode::shouldRebound()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isType__C12cTypeObjNodei);
#ifdef SKIP_ASM
/**
 * Tells whether an object node has a given type (the short at +0x10).
 *
 * @param type  node type to compare with
 * @return true when the types match
 */
bool cTypeObjNode::isType(int type) const
{
    return ObjNodeType == type;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getType__C12cTypeObjNode);
#ifdef SKIP_ASM
/**
 * Returns a typed object node's ObjNodeType (+0x10, tObjNodeType).
 *
 * @return ObjNodeType
 */
short cTypeObjNode::getType() const
{
    return (ObjNodeType);
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", setRootTransformDirty__12cTypeObjNode);
#ifdef SKIP_ASM
/**
 * Sets the RootTransformDirty bit (bit 0 of Flags, +0x12) of a typed object node.
 *
 */
void cTypeObjNode::setRootTransformDirty()
{
    Flags = (unsigned short) ((Flags) | 1);
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", isRootTransformDirty__C12cTypeObjNode);
#ifdef SKIP_ASM
/**
 * Tests the RootTransformDirty bit (bit 0 of Flags, +0x12) of a typed object node.
 *
 * @return that bit (0 or 1)
 */
int cTypeObjNode::isRootTransformDirty() const
{
    return (Flags) & 1;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", resetRootTransformDirty__12cTypeObjNode);
#ifdef SKIP_ASM
/**
 * Clears the RootTransformDirty bit (bit 0 of Flags, +0x12) of a typed object node.
 *
 */
void cTypeObjNode::resetRootTransformDirty()
{
    Flags = (unsigned short) (Flags & 0xFFFE);
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getObjNodeCount__12cTypeObjNode12tObjNodeType);
#ifdef SKIP_ASM
/**
 * Returns how many object nodes of a type are alive (cTypeObjNode::ObjNodeCount[idx]).
 *
 * cTypeObjNode::ObjNodeCount is the per-type count the cTypeObjNode constructors increment and its destructor
 * decrements (src/object/objnode.cpp); On Tour has 23 types (kNumObjNodeType).
 *
 * @param idx  node type (tObjNodeType)
 * @return the live count for that type
 */
int cTypeObjNode::getObjNodeCount(tObjNodeType idx)
{
    return cTypeObjNode::ObjNodeCount[idx];
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", compare__C12cSortObjNodeP8cObjNode);
#ifdef SKIP_ASM
/**
 * Orders two sort nodes: tells whether @p obj sorts at or after this node.
 *
 * Compares obj's virtual getSortIndex() (vtable slot 8) with this node's SortIndex (+0x14), unsigned.
 *
 * @param obj  the other node (On Tour cObjNode*)
 * @return true when obj's sort index is greater than or equal to this node's
 */
bool cSortObjNode::compare(cObjNode* obj) const
{
    return obj->getSortIndex() >= SortIndex;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", equal__C12cSortObjNodeP8cObjNode);
#ifdef SKIP_ASM
/**
 * Tells whether another node has the same sort index as this one.
 *
 * Compares this node's SortIndex (+0x14) with obj's virtual getSortIndex() (vtable slot 8).
 *
 * @param obj  the other node (On Tour cObjNode*)
 * @return true when the two sort indices are equal
 */
bool cSortObjNode::equal(cObjNode* obj) const
{
    return SortIndex == obj->getSortIndex();
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getSortIndex__C12cSortObjNode);
#ifdef SKIP_ASM
/**
 * Returns the node's sort index, the word at +0x14 (cSortObjNodeState::SortIndex).
 *
 * @return the sort index
 */
unsigned int cSortObjNode::getSortIndex() const
{
    return (int)SortIndex;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", init__12cSortObjNode);
#ifdef SKIP_ASM
/**
 * Resets both sort-index counters (cSortObjNode::ObjNodeSortIndex, cSortObjNode::ObjNodeNoSortIndex) to 1.
 */
void cSortObjNode::init()
{
    cSortObjNode::ObjNodeSortIndex = 1;
    cSortObjNode::ObjNodeNoSortIndex = 1;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", nextSortIndex__12cSortObjNode);
#ifdef SKIP_ASM
/**
 * Hands out the next sort index (cSortObjNode::ObjNodeSortIndex, post-increment).
 *
 * @return the index before the increment
 */
int cSortObjNode::nextSortIndex()
{
    return cSortObjNode::ObjNodeSortIndex++;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", nextNoSortIndex__12cSortObjNode);
#ifdef SKIP_ASM
/**
 * Hands out the next no-sort index (cSortObjNode::ObjNodeNoSortIndex, post-increment).
 *
 * @return the index before the increment
 */
int cSortObjNode::nextNoSortIndex()
{
    return cSortObjNode::ObjNodeNoSortIndex++;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getStaticSortIndex__12cSortObjNode);
#ifdef SKIP_ASM
/**
 * Returns the current sort-index counter, cSortObjNode::ObjNodeSortIndex.
 *
 * @return cSortObjNode::ObjNodeSortIndex
 */
int cSortObjNode::getStaticSortIndex() {
    return cSortObjNode::ObjNodeSortIndex;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getStaticNoSortIndex__12cSortObjNode);
#ifdef SKIP_ASM
/**
 * Returns the current no-sort-index counter, cSortObjNode::ObjNodeNoSortIndex.
 *
 * @return cSortObjNode::ObjNodeNoSortIndex
 */
int cSortObjNode::getStaticNoSortIndex() {
    return cSortObjNode::ObjNodeNoSortIndex;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", setStaticSortIndex__12cSortObjNodei);
#ifdef SKIP_ASM
/**
 * Sets the sort-index counter, cSortObjNode::ObjNodeSortIndex.
 *
 * @param sortIndex  new counter value
 */
void cSortObjNode::setStaticSortIndex(int sortIndex) {
    cSortObjNode::ObjNodeSortIndex = sortIndex;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", setStaticNoSortIndex__12cSortObjNodei);
#ifdef SKIP_ASM
/**
 * Sets the no-sort-index counter, cSortObjNode::ObjNodeNoSortIndex.
 *
 * @param noSortIndex  new counter value
 */
void cSortObjNode::setStaticNoSortIndex(int noSortIndex) {
    cSortObjNode::ObjNodeNoSortIndex = noSortIndex;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", update__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Updates an instance node by calling its virtual updateNode() (vtable slot 15).
 */
void cInstanceNode::update()
{
    updateNode();
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateNode__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Does no per-node update and reports success.
 *
 * @return always true
 */
bool cInstanceNode::updateNode()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isMoveNode__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Reports that an instance node is not a move node.
 *
 * @return always 0 (cMoveNode returns 1)
 */
bool cInstanceNode::isMoveNode()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getSectionId__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Returns the world section of an instance node: the low byte of its instance's id (Instance +0x78).
 *
 * @return the section number
 */
unsigned int cInstanceNode::getSectionId()
{
    return (unsigned char)Instance->m_RID;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isComplete__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Reports an instance node as complete.
 *
 * @return always true
 */
bool cInstanceNode::isComplete()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", throwMe__13cInstanceNodeRC8t4Vector);
#ifdef SKIP_ASM
/**
 * Does nothing: cInstanceNode's throwMe has an empty body.
 */
void cInstanceNode::throwMe(const t4Vector&)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getNodeState__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Reports that an instance node has no node state.
 *
 * @return always 0
 */
void* cInstanceNode::getNodeState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasFocusCount__C13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Reports that an instance node keeps no focus count.
 *
 * @return always 0
 */
bool cInstanceNode::hasFocusCount() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", incFocusCount__13cInstanceNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Does not change any focus count; an instance node keeps none.
 *
 * @return always 0
 */
int cInstanceNode::incFocusCount(tInstanceRecord*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", decFocusCount__13cInstanceNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Does not change any focus count; an instance node keeps none.
 *
 * @return always 0
 */
int cInstanceNode::decFocusCount(tInstanceRecord*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getFocusCount__C13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Returns a focus count of zero; an instance node keeps none.
 *
 * @return always 0
 */
int cInstanceNode::getFocusCount() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getInstance__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Returns an instance node's Instance (+0x18).
 *
 * @return Instance
 */
tInstanceRecord* cInstanceNode::getInstance()
{
    return Instance;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Returns an instance node's root transform: the matrix at Instance +0x10.
 *
 * @return pointer to the instance's matrix
 */
const t4Matrix* cInstanceNode::getRootTransform()
{
    return (const t4Matrix*)&Instance->m_fmTransform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform1__13cInstanceNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Returns an instance node's root transform for an instance: always the matrix at its own Instance +0x10.
 *
 * The instance argument of the slot is not used.
 *
 * @return pointer to the node's instance matrix
 */
const t4Matrix* cInstanceNode::getRootTransform1(tInstanceRecord*)
{
    return (const t4Matrix*)&Instance->m_fmTransform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasAnimMats__C13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Reports that an instance node has no animation matrices.
 *
 * @return always 0
 */
bool cInstanceNode::hasAnimMats() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimMats__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Returns an instance node's animation matrices: none.
 *
 * @return 0
 */
const t4Matrix* cInstanceNode::getAnimMats()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getInstAnimMats__13cInstanceNodeP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Returns an instance node's animation matrices for an instance: none.
 *
 * @return 0
 */
const t4Matrix* cInstanceNode::getInstAnimMats(tInstanceRecord*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimMat__13cInstanceNodei);
#ifdef SKIP_ASM
/**
 * Returns one animation matrix of an instance node: none.
 *
 * @return 0
 */
const t4Matrix* cInstanceNode::getAnimMat(int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimFrame__C13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Returns animation frame zero; an instance node is not animated.
 *
 * @return always 0.0f
 */
float cInstanceNode::getAnimFrame() const
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimDir__C13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Returns an animation direction of zero for an instance node.
 *
 * @return always 0
 */
int cInstanceNode::getAnimDir() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", frameUpdateEvent__13cInstanceNodef);
#ifdef SKIP_ASM
/**
 * Handles no frame-update event and reports nothing done.
 *
 * @return always 0
 */
int cInstanceNode::frameUpdateEvent(float)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", signal__13cInstanceNodeif);
#ifdef SKIP_ASM
/**
 * Ignores the signal: cInstanceNode's signal has an empty body.
 */
void cInstanceNode::signal(int, float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", makeActive__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Does nothing: cInstanceNode's makeActive has an empty body.
 */
void cInstanceNode::makeActive()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasIntersect__C13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Reports that an instance node has no intersection geometry.
 *
 * @return always 0
 */
bool cInstanceNode::hasIntersect() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", intersect__13cInstanceNodeR19cWorldIntersectTypeP14tIntersectInfoii);
#ifdef SKIP_ASM
/**
 * Reports no intersection for an instance node.
 *
 * @return always 0
 */
int cInstanceNode::intersect(cWorldIntersectType&, tIntersectInfo*, int, int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", onCollide__13cInstanceNodePC12tCollideInfoPC14tIntersectInfoP6cBeing);
#ifdef SKIP_ASM
/**
 * Ignores collisions: cInstanceNode's onCollide has an empty body.
 */
void cInstanceNode::onCollide(const tCollideInfo*, const tIntersectInfo*, cBeing*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setDebounce__13cInstanceNodef);
#ifdef SKIP_ASM
/**
 * Does nothing: cInstanceNode's setDebounce has an empty body.
 */
void cInstanceNode::setDebounce(float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateIntersectInfo__13cInstanceNodeR14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Does nothing: cInstanceNode's updateIntersectInfo has an empty body.
 */
void cInstanceNode::updateIntersectInfo(tIntersectInfo&)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", applyForce__13cInstanceNodeRC14tIntersectInfoRC8t4Vector);
#ifdef SKIP_ASM
/**
 * Ignores the force: cInstanceNode's applyForce has an empty body.
 */
void cInstanceNode::applyForce(const tIntersectInfo&, const t4Vector&)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasBoundBox__13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Reports that an instance node has no bounding box.
 *
 * @return always 0
 */
bool cInstanceNode::hasBoundBox()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Returns an instance node's bound box: none.
 *
 * @return 0
 */
const tBoundBox* cInstanceNode::getBoundBox() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isFlexRail__C13cInstanceNode);
#ifdef SKIP_ASM
/**
 * Reports that an instance node is not a flex rail.
 *
 * @return always 0
 */
bool cInstanceNode::isFlexRail() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_9cDeadNode);
#ifdef SKIP_ASM
/**
 * Destroys a dead node; it owns nothing of its own, so its cInstanceNode part does the work and frees it when asked.
 */
cDeadNode::~cDeadNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", expire__9cDeadNodeb);
#ifdef SKIP_ASM
/**
 * Does nothing: cDeadNode's expire has an empty body.
 */
void cDeadNode::expire(bool)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", loseFocus__9cDeadNode);
#ifdef SKIP_ASM
/**
 * Does nothing: cDeadNode's loseFocus has an empty body.
 */
void cDeadNode::loseFocus()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", signal__9cDeadNodeif);
#ifdef SKIP_ASM
/**
 * Ignores the signal: cDeadNode's signal has an empty body.
 */
void cDeadNode::signal(int, float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", signal__13cDeadFadeNodeif);
#ifdef SKIP_ASM
/**
 * Ignores signals: cDeadFadeNode's signal has an empty body.
 */
void cDeadFadeNode::signal(int, float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_9cHideNode);
#ifdef SKIP_ASM
/**
 * Destroys a hide node; it owns nothing of its own, so its cInstanceNode part does the work and frees it when asked.
 */
cHideNode::~cHideNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", expire__9cHideNodeb);
#ifdef SKIP_ASM
/**
 * Does nothing when a hide node expires.
 */
void cHideNode::expire(bool)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", loseFocus__9cHideNode);
#ifdef SKIP_ASM
/**
 * Does nothing when a hide node loses focus.
 */
void cHideNode::loseFocus()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", signal__9cHideNodeif);
#ifdef SKIP_ASM
/**
 * Ignores signals sent to a hide node.
 */
void cHideNode::signal(int, float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", onCollide__9cHideNodePC12tCollideInfoPC14tIntersectInfoP6cBeing);
#ifdef SKIP_ASM
/**
 * Ignores collisions with a hide node.
 */
void cHideNode::onCollide(const tCollideInfo*, const tIntersectInfo*, cBeing*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_12cRestoreNode);
#ifdef SKIP_ASM
/**
 * Destroys a restore node; it owns nothing of its own, so its cInstanceNode part does the work and frees it when asked.
 */
cRestoreNode::~cRestoreNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", expire__12cRestoreNodeb);
#ifdef SKIP_ASM
/**
 * Does nothing when a restore node expires.
 */
void cRestoreNode::expire(bool)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", signal__12cRestoreNodeif);
#ifdef SKIP_ASM
/**
 * Ignores signals sent to a restore node.
 */
void cRestoreNode::signal(int, float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", boostStart__10cBoostNode);
#ifdef SKIP_ASM
/**
 * Hook called when a boost starts: does nothing.
 */
void cBoostNode::boostStart()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", boostEnd__10cBoostNode);
#ifdef SKIP_ASM
/**
 * Hook called when a boost ends: does nothing.
 */
void cBoostNode::boostEnd()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cTransformModifier__cTransformModifier);
#ifdef SKIP_ASM
/**
 * Destroys the transform-modifier base: restores cTransformModifier_vtbl and frees the object when bit 0 of
 * @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cTransformModifier__cTransformModifier(cTransformModifier* self, int flags)
{
    self->cTransformModifier::~cTransformModifier();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", update__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Base cTransformModifier::update: does nothing.
 */
void cTransformModifier::update()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateRootTransform__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Does nothing: a transform modifier's root-transform update hook.
 */
void cTransformModifier::updateRootTransform()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", postUpdate__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Does nothing: cTransformModifier's postUpdate has an empty body.
 */
void cTransformModifier::postUpdate()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", signal__18cTransformModifierif);
#ifdef SKIP_ASM
/**
 * Ignores the signal: cTransformModifier's signal has an empty body.
 */
void cTransformModifier::signal(int, float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isComplete__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Reports a transform modifier as not complete.
 *
 * @return always 0
 */
bool cTransformModifier::isComplete()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", clearComplete__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Does nothing: cTransformModifier's clearComplete has an empty body.
 */
void cTransformModifier::clearComplete()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", shouldRebound__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Reports that a transform modifier should rebound.
 *
 * @return always true (cRollerModifier returns false)
 */
bool cTransformModifier::shouldRebound()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", runCollide__18cTransformModifieri);
#ifdef SKIP_ASM
/**
 * Reports that collision should run for a transform modifier.
 *
 * @return always true (cRollerModifier returns false)
 */
bool cTransformModifier::runCollide(int)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", collide__18cTransformModifierPC12tCollideInfoPC14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Does nothing: cTransformModifier's collide has an empty body.
 */
void cTransformModifier::collide(const tCollideInfo*, const tIntersectInfo*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", render__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Draws nothing: cTransformModifier's render has an empty body.
 */
void cTransformModifier::render()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Base cTransformModifier::getBoundBox: no bound box.
 *
 * @return 0 (On Tour returns const tBoundBox*)
 */
const tBoundBox* cTransformModifier::getBoundBox() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setBoundBox__18cTransformModifierRC9tBoundBox);
#ifdef SKIP_ASM
/**
 * Base cTransformModifier::setBoundBox: does nothing (On Tour takes const tBoundBox& boundbox, not declared here).
 */
void cTransformModifier::setBoundBox(const tBoundBox&)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRadius__C18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Base cTransformModifier::getRadius: no radius.
 *
 * @return 0.0
 */
float cTransformModifier::getRadius() const
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setRadius__18cTransformModifierf);
#ifdef SKIP_ASM
/**
 * Base cTransformModifier::setRadius: does nothing (On Tour takes float radius, not declared here).
 */
void cTransformModifier::setRadius(float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getMesh__C18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Reports that a transform modifier has no mesh.
 *
 * @return always 0
 */
int cTransformModifier::getMesh() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isRootTransformDirty__C18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Reports the transform modifier's root transform as clean.
 *
 * @return always 0
 */
bool cTransformModifier::isRootTransformDirty() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Returns 0: a plain transform modifier has no root transform of its own.
 *
 * @return 0
 */
const t4Matrix* cTransformModifier::getRootTransform()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform1__18cTransformModifierP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Reports that a transform modifier has no root transform.
 *
 * @return always 0
 */
const t4Matrix* cTransformModifier::getRootTransform1(tInstanceRecord*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasIntersect__C18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Reports that a transform modifier has no intersection geometry.
 *
 * @return always 0
 */
bool cTransformModifier::hasIntersect() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", intersect__18cTransformModifierR19cWorldIntersectTypeP14tIntersectInfoii);
#ifdef SKIP_ASM
/**
 * Reports no intersection for a transform modifier.
 *
 * @return always 0
 */
int cTransformModifier::intersect(cWorldIntersectType&, tIntersectInfo*, int, int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateIntersectInfo__18cTransformModifierR14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Does nothing: cTransformModifier's updateIntersectInfo has an empty body.
 */
void cTransformModifier::updateIntersectInfo(tIntersectInfo&)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimMats__18cTransformModifierP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Reports that a transform modifier has no animation matrices.
 *
 * @return always 0
 */
const t4Matrix* cTransformModifier::getAnimMats(tInstanceRecord*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateOverlapSystem__18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Does nothing: cTransformModifier's updateOverlapSystem has an empty body.
 */
void cTransformModifier::updateOverlapSystem()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getParent__C18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Reports that a transform modifier has no parent.
 *
 * @return always 0
 */
cMoveNode* cTransformModifier::getParent() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getTransformType__C18cTransformModifier);
#ifdef SKIP_ASM
/**
 * Returns the transform-modifier type id of cTransformModifier: kTransform_None (0).
 *
 * Callers use the id to tell the modifier kinds apart (On Tour returns the same value).
 *
 * @return kTransform_None
 */
int cTransformModifier::getTransformType() const
{
    return cTransformModifier::kTransform_None;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", writeToReplayFrame__18cTransformModifierP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Base-class default for saving a transform modifier into a replay frame: writes nothing.
 *
 * Subclasses with state override slot 27 (cPositionModifier::writeToReplayFrame,
 * cAvaSplineModifier::writeToReplayFrame).
 */
void cTransformModifier::writeToReplayFrame(cBxReplayFrame*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cPhysicsModifier1__16cPhysicsModifier);
#ifdef SKIP_ASM
/**
 * Constructs a physics modifier: installs cPhysicsModifier_vtbl and sets Active to 1.
 *
 * @return physicsModifier
 */
void * cPhysicsModifier::cPhysicsModifier1()
{
    return new (this) cPhysicsModifier;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cPhysicsModifier__cPhysicsModifier);
#ifdef SKIP_ASM
/**
 * Destroys a physics modifier: restores cPhysicsModifier's vtable at +0x4, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cPhysicsModifier__cPhysicsModifier(cPhysicsModifier* self, int flags)
{
    self->cPhysicsModifier::~cPhysicsModifier();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", update__16cPhysicsModifier);
#ifdef SKIP_ASM
/**
 * Does nothing: cPhysicsModifier's update has an empty body.
 */
void cPhysicsModifier::update()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", signal__16cPhysicsModifierif);
#ifdef SKIP_ASM
/**
 * Ignores the signal: cPhysicsModifier's signal has an empty body.
 */
void cPhysicsModifier::signal(int, float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isActive__16cPhysicsModifier);
#ifdef SKIP_ASM
/**
 * Tells whether the physics modifier is active: returns its first word (+0x0).
 *
 * @return the active flag (nonzero when active)
 */
int cPhysicsModifier::isActive()
{
    return Active;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getPhysicsType__16cPhysicsModifier);
#ifdef SKIP_ASM
/**
 * Returns the base physics modifier's physics type id.
 *
 * @return always kPhysics_None (cBoostModifier returns kPhysics_Boost)
 */
int cPhysicsModifier::getPhysicsType()
{
    return cPhysicsModifier::kPhysics_None;
}
#endif

extern "C" void _$_25cBaseClass_DynamicEmitter(cBaseClass_DynamicEmitter* self, int flags);

//100%
INCLUDE_ASM("object/all_in_one_object", cDynamicEmitter__cDynamicEmitter__FPv);
#ifdef SKIP_ASM
/**
 * Destroys a dynamic emitter through its base-class destructor: the out-of-line copy of cDynamicEmitter's implicit
 * destructor (slot 4 of cDynamicEmitter_vtbl; g++ stores no vptr in it).
 *
 * Calls _$_25cBaseClass_DynamicEmitter (~cBaseClass_DynamicEmitter) with the destructor flags.
 *
 * @param flags  g++ destructor flags, passed on
 */
void cDynamicEmitter__cDynamicEmitter(void* vself, int flags)
{
    cDynamicEmitter* self = (cDynamicEmitter*)vself;
    _$_25cBaseClass_DynamicEmitter(self, flags);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cEffectLink__cEffectLink);
#ifdef SKIP_ASM
/**
 * Destroys an effect link: restores its vtable at +0x8, unlinks it from its list, then frees it when asked to.
 *
 * cEffectLink::unlink() joins the link's neighbours and clears its next/prev pointers.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cEffectLink__cEffectLink(cEffectLink* self, int flags)
{
    self->cEffectLink::~cEffectLink();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getType__11cEffectLink);
#ifdef SKIP_ASM
/**
 * Returns the type of a plain effect link, 1.
 *
 * tModifierBlock::remHaloModifier compares this slot's result with 3 (the halo modifier) to find halo links.
 *
 * @return 1
 */
int cEffectLink::getType()
{
    return 0x1;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", fadeEffect__11cEffectLink);
#ifdef SKIP_ASM
/**
 * Does nothing: cEffectLink's fadeEffect has an empty body.
 */
void cEffectLink::fadeEffect()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", writeToReplayFrame__11cEffectLinkP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes nothing to the replay frame: cEffectLink's writeToReplayFrame has an empty body.
 */
void cEffectLink::writeToReplayFrame(cBxReplayFrame*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", update__15cEffectModifier);
#ifdef SKIP_ASM
/**
 * Does nothing: cEffectModifier's update has an empty body.
 */
void cEffectModifier::update()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", render__15cEffectModifier);
#ifdef SKIP_ASM
/**
 * Draws nothing: cEffectModifier's render has an empty body.
 */
void cEffectModifier::render()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", signal__15cEffectModifierif);
#ifdef SKIP_ASM
/**
 * Ignores the signal: cEffectModifier's signal has an empty body.
 */
void cEffectModifier::signal(int, float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getEffectCount__15cEffectModifier);
#ifdef SKIP_ASM
/**
 * Returns the number of live effect modifiers, cEffectModifier::EffectCount.
 *
 * src/object/effectlink.cpp's cEffectModifier constructors increment cEffectModifier::EffectCount and its destructor
 * decrements it.
 *
 * @return cEffectModifier::EffectCount
 */
int cEffectModifier::getEffectCount() {
    return cEffectModifier::EffectCount;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getType__17cParticleModifier);
#ifdef SKIP_ASM
/**
 * Returns the effect type id of a particle modifier.
 *
 * @return always kEffect_Particle (dynamic particle modifiers return kEffect_DynamicParticle, halo modifiers
 *         kEffect_Halo)
 */
int cParticleModifier::getType()
{
    return cEffectLink::kEffect_Particle;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getType__24cDynamicParticleModifier);
#ifdef SKIP_ASM
/**
 * Returns the effect type id of a dynamic particle modifier.
 *
 * @return always kEffect_DynamicParticle (particle modifiers return kEffect_Particle, halo modifiers kEffect_Halo)
 */
int cDynamicParticleModifier::getType()
{
    return cEffectLink::kEffect_DynamicParticle;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getDynamicParticleCount__24cDynamicParticleModifier);
#ifdef SKIP_ASM
/**
 * Returns the number of live dynamic particle modifiers, cDynamicParticleModifier::DynamicParticleCount.
 *
 * src/object/effectlink.cpp's dynamic-particle constructors increment cDynamicParticleModifier::DynamicParticleCount
 * and the destructor decrements it.
 *
 * @return cDynamicParticleModifier::DynamicParticleCount
 */
int cDynamicParticleModifier::getDynamicParticleCount() {
    return cDynamicParticleModifier::DynamicParticleCount;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getType__13cHaloModifier);
#ifdef SKIP_ASM
/**
 * Returns the effect type id of a halo modifier.
 *
 * @return always kEffect_Halo (particle modifiers return kEffect_Particle, dynamic particle modifiers
 *         kEffect_DynamicParticle)
 */
int cHaloModifier::getType()
{
    return cEffectLink::kEffect_Halo;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cRailLink__cRailLink);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Destroys a rail link: restores its vtable at +0x8, unlinks it from its list, then frees it when asked to.
 *
 * cRailLink::unlink() joins the link's neighbours and clears its next/prev pointers.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cRailLink__cRailLink(cRailLink* self, int flags)
{
    VPTR_OF(cRailLink, self) = cRailLink_vtbl;
    self->unlink();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a rail link: unlinks it from its list (unlink joins its neighbours and clears its links).
 */
cRailLink::~cRailLink()
{
    unlink();
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", writeToReplayFrame__9cRailLinkP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes nothing to the replay frame: cRailLink's writeToReplayFrame has an empty body.
 */
void cRailLink::writeToReplayFrame(cBxReplayFrame*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getSplineId__13cRailModifier);
#ifdef SKIP_ASM
/**
 * Returns a rail modifier's SplineId (+0x30).
 *
 * @return SplineId
 */
int cRailModifier::getSplineId()
{
    return ((int)SplineId);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", apply__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Applies a move node by calling its virtual updateOverlapSystem() (vtable slot 50).
 */
void cMoveNode::apply()
{
    updateOverlapSystem();
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateAnimState__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Does nothing: cMoveNode's updateAnimState has an empty body.
 */
void cMoveNode::updateAnimState()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isMoveNode__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Reports that this node is a move node.
 *
 * @return always true (cInstanceNode returns false)
 */
bool cMoveNode::isMoveNode()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateRootTransform__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Marks a move node's root transform as up to date by clearing bit 0 of its flags (+0x12).
 */
void cMoveNode::updateRootTransform()
{
    unsigned short* nodeFlags = (unsigned short*)((char*)&Flags);
    *nodeFlags &= 0xFFFE;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getParentMesh__C9cMoveNode);
#ifdef SKIP_ASM
/**
 * Returns the mesh a move node's transform modifier follows, or 0.
 *
 * Calls the getMesh slot (vtable word 33, cTransformModifier::getMesh by default) of the transform modifier at
 * ModifierBlock +0x0; returns 0 when there is no modifier block or no transform modifier.
 *
 * @return the modifier's mesh index, or 0
 */
int cMoveNode::getParentMesh() const
{
    tModifierBlock* holder = ModifierBlock;
    if (holder != 0) {
        cTransformModifier* obj = holder->RootTransform;
        if (obj != 0) {
            return obj->getMesh();
        }
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getTransformModifier__C9cMoveNode);
#ifdef SKIP_ASM
/**
 * Returns the node's transform modifier: the first word of its modifier block.
 *
 * @return the transform modifier, or 0 when the node has no modifier block
 */
int cMoveNode::getTransformModifier() const
{
    int* modBlock = (int*)ModifierBlock;
    if (modBlock != 0) {
        return *modBlock;
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", hasTextureMat__C9cMoveNode);
#ifdef SKIP_ASM
/**
 * Tells whether a move node has a UV-scroll modifier (the source of its texture matrix).
 *
 * True when ModifierBlock exists and its UV-scroll slot (+0x4) is set; cMoveNode::getTextureMat reads the matrix from
 * that modifier.
 *
 * @return 1 if it has one, else 0
 */
int cMoveNode::hasTextureMat() const
{
    int has;
    tModifierBlock* modBlock;

    modBlock = ModifierBlock;
    has = 0;
    if (modBlock != 0) {
        has = modBlock->UVScroll != 0;
    }
    return has;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", hasMaterialBlock__C9cMoveNode);
#ifdef SKIP_ASM
/**
 * Tells whether a move node has a texture-flip modifier (the source of its material block).
 *
 * True when ModifierBlock exists and its texture-flip slot (+0x8) is set.
 *
 * @return 1 if it has one, else 0
 */
int cMoveNode::hasMaterialBlock() const
{
    int has;
    tModifierBlock* modBlock;

    modBlock = ModifierBlock;
    has = 0;
    if (modBlock != 0) {
        has = modBlock->TexFlip != 0;
    }
    return has;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getMaterialBlock__C9cMoveNode);
#ifdef SKIP_ASM
/**
 * Returns the node's material block: the texture-flip modifier's MaterialBlock (+0x24) when it has one, else its
 * instance's (+0x94).
 *
 * @return the material block record (On Tour const tMaterialBlockRecord*)
 */
const tMaterialBlockRecord* cMoveNode::getMaterialBlock() const
{
    int cond;
    tModifierBlock* modBlock = ModifierBlock;
    cond = 0;
    if (modBlock != 0) {
        cond = modBlock->TexFlip != 0;
    }
    if (cond != 0) {
        cTexFlipModifier* texFlip = modBlock->TexFlip;
        if (texFlip != 0) {
            // the modifier's block extends tMaterialBlockRecord (On Tour tTexFlipMaterialBlockRecord)
            return (const tMaterialBlockRecord*)&texFlip->MaterialBlock;
        }
        return 0;
    }
    return Instance->m_MaterialBlock;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getTextureMat__C9cMoveNodeR8t4Matrix);
#ifdef SKIP_ASM
/**
 * Returns the node's texture matrix from its UV-scroll modifier (cUVScrollModifier::getTextureMat), when it has one.
 *
 * @param mat  where the matrix goes
 * @return the matrix, or 0 when the node has no UV-scroll modifier
 */
t4Matrix* cMoveNode::getTextureMat(t4Matrix& mat) const
{
    tModifierBlock* modBlock = ModifierBlock;
    int cond = 0;
    if (modBlock != 0) {
        cond = modBlock->UVScroll != 0;
    }
    if (cond != 0) {
        cUVScrollModifier* uvScroll = modBlock->UVScroll;
        if (uvScroll != 0) {
            return uvScroll->getTextureMat(mat);
        }
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", remTransformModifier__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Removes a move node's transform modifier (tModifierBlock::remTransformModifier), if it has a modifier block.
 *
 */
void cMoveNode::remTransformModifier()
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        modBlock->remTransformModifier();
    }
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", remUVScrollModifier__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Removes a move node's UV-scroll modifier (tModifierBlock::remUVScrollModifier), if it has a modifier block.
 *
 */
void cMoveNode::remUVScrollModifier()
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        modBlock->remUVScrollModifier();
    }
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", remTexFlipModifier__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Removes a move node's texture-flip modifier (tModifierBlock::remTexFlipModifier), if it has a modifier block.
 *
 */
void cMoveNode::remTexFlipModifier()
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        modBlock->remTexFlipModifier();
    }
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", remPhysicsModifier__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Removes a move node's physics modifier (tModifierBlock::remPhysicsModifier), if it has a modifier block.
 *
 */
void cMoveNode::remPhysicsModifier()
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        modBlock->remPhysicsModifier();
    }
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", remHaloModifier__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Removes a move node's halo effects (tModifierBlock::remHaloModifier), if it has a modifier block.
 *
 */
void cMoveNode::remHaloModifier()
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        modBlock->remHaloModifier();
    }
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", remEffectModifier__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Removes a move node's effect modifiers (tModifierBlock::remEffectModifier), if it has a modifier block.
 *
 */
void cMoveNode::remEffectModifier()
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        modBlock->remEffectModifier();
    }
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", fadeEffectModifier__9cMoveNode);
#ifdef SKIP_ASM
/**
 * Fades out a move node's effects (tModifierBlock::fadeEffectModifier), if it has a modifier block.
 *
 */
void cMoveNode::fadeEffectModifier()
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        modBlock->fadeEffectModifier();
    }
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_11cObjectNode);
#ifdef SKIP_ASM
/**
 * Destroys an object node; it owns nothing of its own, so its cMoveNode part does the work and frees it when asked.
 */
cObjectNode::~cObjectNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateNode__9cAnimNode);
#ifdef SKIP_ASM
/**
 * Reports that an animated node's per-frame update keeps the node alive.
 *
 * @return 1
 */
bool cAnimNode::updateNode()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimFrame__C9cAnimNode);
#ifdef SKIP_ASM
/**
 * Returns the animation position in frames: the float at +0x0 times 30.
 *
 * The stored value is probably a time in seconds, converted at 30 frames per second.
 *
 * @return the float at +0x0 multiplied by 30
 */
float cAnimNode::getAnimFrame() const
{
    float input = CurrTime;
    return input * 30.0f;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimSpeed__9cAnimNode);
#ifdef SKIP_ASM
/**
 * Returns an animated node's animation speed, which is 0 for the base class.
 *
 * @return 0.0f
 */
float cAnimNode::getAnimSpeed()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasAnimMats__C9cAnimNode);
#ifdef SKIP_ASM
/**
 * Reports that an animated node has animation matrices.
 *
 * @return always 1
 */
bool cAnimNode::hasAnimMats() const
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimMats__9cAnimNode);
#ifdef SKIP_ASM
/**
 * Returns the animation matrix array, first refreshing the root transform when it is dirty.
 *
 * When bit 0 (RootTransformDirty) of the embedded node's Flags (+0x26) is set, calls that node's (+0x14)
 * virtual slot 51, updateRootTransform in the cMoveNode family's vtables.
 *
 * @return the matrix array pointer stored at +0x44
 */
const t4Matrix* cAnimNode::getAnimMats()
{
    if (Flags & 1) {
        updateRootTransform();
    }
    return AnimMats;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimMat__9cAnimNodei);
#ifdef SKIP_ASM
/**
 * Returns one animation matrix, first refreshing the root transform when it is dirty.
 *
 * The refresh is the same as cAnimNode::getAnimMats(): virtual slot 51 of the embedded node at +0x14 when bit 0
 * of its Flags (+0x26) is set.
 *
 * @param i  index of the matrix in the array at +0x44 (0x40-byte matrices)
 * @return the address of matrix @p i
 */
const t4Matrix* cAnimNode::getAnimMat(int i)
{
    cMoveNode* obj = this;
    if (Flags & 1) {
        obj->updateRootTransform();
    }
    return &AnimMats[i];
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", clearFrameEvent__9cAnimNode);
#ifdef SKIP_ASM
/**
 * Clears an animated node's two frame-event times (+0x8, +0xC) by setting them to 1e10.
 *
 * The animated-node update functions (cAnimComboNode::updateNode, cAnimDeltaNode::updateNode) store the same 1e10 into these fields of their
 * embedded animated node.
 *
 */
void cAnimNode::clearFrameEvent()
{
    FrameStart = 1e10f;
    FrameEnd = 1e10f;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getNodeState__15cAnimObjectNode);
#ifdef SKIP_ASM
/**
 * Returns an animated object node's state block, which is the node itself.
 *
 * @return this node
 */
void* cAnimObjectNode::getNodeState()
{
    return ((void*)this);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimSpeed__15cAnimObjectNode);
#ifdef SKIP_ASM
/**
 * Returns an animated object node's speed (+0x10), or 0 once it is complete (+0x8 set).
 *
 * @return the speed, or 0.0f
 */
float cAnimObjectNode::getAnimSpeed()
{
    return !AnimComplete ? AnimSpeed : 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimDir__C15cAnimObjectNode);
#ifdef SKIP_ASM
/**
 * Returns an animated object node's play direction: 1 when its speed (+0x10) is >= 0, else -1.
 *
 * @return 1 or -1
 */
int cAnimObjectNode::getAnimDir() const
{
    int direction = -1;
    if (AnimSpeed >= 0.0f) {
        direction = 1;
    }
    return direction;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isComplete__15cAnimObjectNode);
#ifdef SKIP_ASM
/**
 * Tells whether the animated object node has finished: returns the word at +0x8 of the object it is called on.
 *
 * @return the completion flag (nonzero when complete)
 */
bool cAnimObjectNode::isComplete()
{
    return AnimComplete;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cAnimFrame1__10cAnimFrame);
#ifdef SKIP_ASM
/**
 * Constructs an empty animation frame: installs cAnimFrame_vtbl (+0x84) and resets it with cAnimFrame::init.
 *
 * @return self
 */
void* cAnimFrame::cAnimFrame1()
{
    return new (this) cAnimFrame;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cAnimFrame__cAnimFrame);
#ifdef SKIP_ASM
/**
 * Destroys an animation frame: restores cAnimFrame's vtable at +0x84, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAnimFrame__cAnimFrame(cAnimFrame* self, int flags)
{
    self->cAnimFrame::~cAnimFrame();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAngles__C10cAnimFrameR8t4Vector);
#ifdef SKIP_ASM
/**
 * Returns an animation frame's angles: the values at +0x50..+0x58 negated, with w = 0.
 *
 * @param out  receives the angles
 */
void cAnimFrame::getAngles(t4Vector& out) const
{
    t4Vector negated;
    negated.x = -Vals[3];
    negated.y = -Vals[4];
    negated.z = -Vals[5];
    negated.w = 0.0f;
    out = negated;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", cMeshAnimFrame1__14cMeshAnimFrame);
#ifdef SKIP_ASM
extern "C" void init__14cMeshAnimFrame(cMeshAnimFrame*);

/**
 * Constructs an empty mesh animation frame.
 *
 * Builds the cAnimFrame part (cAnimFrame_vtbl, cAnimFrame::init), installs cMeshAnimFrame_vtbl and sets FrameMatrix
 * (+0x90) to identity with cMeshAnimFrame::init.
 *
 * @return self
 */
void* cMeshAnimFrame::cMeshAnimFrame1()
{
    return new (this) cMeshAnimFrame;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_14cMeshAnimFrame);
#ifdef SKIP_ASM
/**
 * Destroys a mesh animation frame: the cMeshAnimFrame part has nothing to destroy; the inline ~cAnimFrame stores the
 * base cAnimFrame vtable.
 */
cMeshAnimFrame::~cMeshAnimFrame()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", init__14cMeshAnimFrame);
#ifdef SKIP_ASM
/**
 * Resets a mesh animation frame's FrameMatrix (+0x90) to t4mat_Identity.
 */
void cMeshAnimFrame::init()
{
    Mat4CopySetReorderVolatile(&FrameMatrix, &t4mat_Identity);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cMeshAnimFrame_getFrameMatrix);
#ifdef SKIP_ASM
/**
 * Returns a mesh animation frame's FrameMatrix (frame + 0x90).
 *
 * @param frame  the mesh animation frame
 * @return pointer to FrameMatrix
 */
extern "C" int cMeshAnimFrame_getFrameMatrix(int frame) {
    return frame + 144;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", cCamAnimFrame1__13cCamAnimFrame);
#ifdef SKIP_ASM
/**
 * Constructs an empty camera animation frame: the cAnimFrame part (cAnimFrame_vtbl, cAnimFrame::init), then cCamAnimFrame_vtbl.
 *
 * @return self
 */
void* cCamAnimFrame::cCamAnimFrame1()
{
    return new (this) cCamAnimFrame;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_13cCamAnimFrame);
#ifdef SKIP_ASM
/**
 * Destroys a camera animation frame: nothing of its own (the inline ~cAnimFrame reinstalls cAnimFrame_vtbl).
 */
cCamAnimFrame::~cCamAnimFrame()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setAnimRecord__13cCamAnimFramePC11tAnimRecord);
#ifdef SKIP_ASM
/**
 * Sets a camera animation frame's animation record (+0x40).
 *
 * @param source  the animation record
 */
void cCamAnimFrame::setAnimRecord(const tAnimRecord* source)
{
    AnimRecord = source;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getPosition__C13cCamAnimFrameR8t4Vector);
#ifdef SKIP_ASM
/**
 * Returns a camera animation frame's position: the values at +0x44..+0x4C with w = 1.
 *
 * @param out  receives the position
 */
void cCamAnimFrame::getPosition(t4Vector& out) const
{
    t4Vector result;
    result.x = Vals[0];
    result.y = Vals[1];
    result.z = Vals[2];
    result.w = 1.0f;
    out = result;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getAngles__C13cCamAnimFrameR8t3Vector);
#ifdef SKIP_ASM
/**
 * Returns a camera animation frame's angles: the three values at +0x50..+0x58.
 *
 * @param out  receives the angles
 */
void cCamAnimFrame::getAngles(t3Vector& out) const
{
    t3Vector result;
    result.x = Vals[3];
    result.y = Vals[4];
    result.z = Vals[5];
    out = result;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", getFocalLength__C13cCamAnimFrameRf);
#ifdef SKIP_ASM
/**
 * Returns a camera animation frame's focal length (+0x70) through out.
 *
 * @param out  receives the focal length
 */
void cCamAnimFrame::getFocalLength(float& out) const
{
    out = Vals[11];
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_15cAnimTeeterNode);
#ifdef SKIP_ASM
/**
 * Destroys a teeter animation node; it owns nothing of its own, so its cAnimNode part does the work, and the node
 * frees itself when asked.
 */
cAnimTeeterNode::~cAnimTeeterNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getNodeState__15cAnimTeeterNode);
#ifdef SKIP_ASM
/**
 * Returns a teeter animation node's state block, which is the node itself.
 *
 * @return this node
 */
void* cAnimTeeterNode::getNodeState()
{
    return ((void*)this);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimDir__C15cAnimTeeterNode);
#ifdef SKIP_ASM
/**
 * Returns a teeter animation node's play direction: 1 when the value at +0x4 is >= 0, else -1.
 *
 * @return 1 or -1
 */
int cAnimTeeterNode::getAnimDir() const
{
    int direction = -1;
    if (AnimSpeed >= 0.0f) {
        direction = 1;
    }
    return direction;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_14cBoostModifier);
#ifdef SKIP_ASM
/**
 * Destroys a boost modifier; it owns nothing of its own, so its cPhysicsModifier part does the work and frees it when
 * asked.
 */
cBoostModifier::~cBoostModifier()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getPhysicsType__14cBoostModifier);
#ifdef SKIP_ASM
/**
 * Returns the boost modifier's physics type id.
 *
 * @return always kPhysics_Boost (the base cPhysicsModifier returns kPhysics_None)
 */
int cBoostModifier::getPhysicsType()
{
    return cPhysicsModifier::kPhysics_Boost;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", boostStart__14cBoostModifier);
#ifdef SKIP_ASM
/**
 * Does nothing when a boost starts; the body is empty.
 */
void cBoostModifier::boostStart()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", boostEnd__14cBoostModifier);
#ifdef SKIP_ASM
/**
 * Does nothing when a boost ends; the body is empty.
 */
void cBoostModifier::boostEnd()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_13cDebounceNode);
#ifdef SKIP_ASM
/**
 * Destroys a debounce node; it owns nothing of its own, so its cMoveNode part does the work and frees it when asked.
 */
cDebounceNode::~cDebounceNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", onCollide__13cDebounceNodePC12tCollideInfoPC14tIntersectInfoP6cBeing);
#ifdef SKIP_ASM
/**
 * Ignores collisions: cDebounceNode's onCollide has an empty body.
 */
void cDebounceNode::onCollide(const tCollideInfo*, const tIntersectInfo*, cBeing*)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_13cConveyorNode);
#ifdef SKIP_ASM
/**
 * Destroys the conveyor node; it owns nothing of its own, so its cInstanceNode part does the work and frees it when
 * asked.
 */
cConveyorNode::~cConveyorNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getNodeState__13cConveyorNode);
#ifdef SKIP_ASM
/**
 * Returns a conveyor node's state block (this + 0x1C).
 *
 * @return pointer to the state
 */
void* cConveyorNode::getNodeState()
{
    return (char*)&Vel;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_12cCounterNode);
#ifdef SKIP_ASM
/**
 * Destroys the counter node; it owns nothing of its own, so its cInstanceNode part does the work and frees it when
 * asked.
 */
cCounterNode::~cCounterNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getNodeState__15cFlexBridgeNode);
#ifdef SKIP_ASM
/**
 * Returns the flex bridge node itself as its node state.
 *
 * @return this node
 */
void* cFlexBridgeNode::getNodeState()
{
    return ((void*)this);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasIntersect__C15cFlexBridgeNode);
#ifdef SKIP_ASM
/**
 * Reports that a flex bridge node has intersection geometry.
 *
 * @return always true
 */
bool cFlexBridgeNode::hasIntersect() const
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasBoundBox__15cFlexBridgeNode);
#ifdef SKIP_ASM
/**
 * Reports that a flex bridge node has a bounding box.
 *
 * @return always true
 */
bool cFlexBridgeNode::hasBoundBox()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C15cFlexBridgeNode);
#ifdef SKIP_ASM
/**
 * Returns the flex bridge's bounding box, stored at +0x90.
 *
 * @return the address of the bound box (On Tour const tBoundBox*)
 */
const tBoundBox* cFlexBridgeNode::getBoundBox() const
{
    return &BoundBox;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateNodes__13cFlexRailNode);
#ifdef SKIP_ASM
/**
 * Does nothing: a flex rail's per-frame node update.
 */
void cFlexRailNode::updateNodes()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateMats__13cFlexRailNode);
#ifdef SKIP_ASM
/**
 * Does nothing: a flex rail's segment-matrix update.
 */
void cFlexRailNode::updateMats()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", applyForce__13cFlexRailNodeRC14tIntersectInfoRC8t4Vector);
#ifdef SKIP_ASM
/**
 * Ignores forces applied to a flex rail.
 */
void cFlexRailNode::applyForce(const tIntersectInfo&, const t4Vector&)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateIntersectInfo__13cFlexRailNodeR14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Does nothing: a flex rail's intersect-info update.
 */
void cFlexRailNode::updateIntersectInfo(tIntersectInfo&)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getMesh__13cFlexRailNodei);
#ifdef SKIP_ASM
/**
 * Returns the mesh of a flex rail segment: always 0.
 *
 * @return 0
 */
int cFlexRailNode::getMesh(int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isFlexRail__C13cFlexRailNode);
#ifdef SKIP_ASM
/**
 * Reports that the node is a flex rail.
 *
 * @return true
 */
bool cFlexRailNode::isFlexRail() const
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getMesh__14cFloatRailNodei);
#ifdef SKIP_ASM
/**
 * Returns the mesh of a float rail segment: the int at +0x44 of that segment's entry in the 0x50-byte node array
 * (+0x70).
 *
 * @param segIndex  segment index
 * @return the segment mesh index
 */
int cFloatRailNode::getMesh(int segIndex)
{
    tFloatRailNode* railNodes = Nodes;
    return railNodes[segIndex].Mesh;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getMesh__15cSpringRailNodei);
#ifdef SKIP_ASM
/**
 * Returns the mesh of a spring rail segment: the int at +0x54 of that segment's entry in the 0x60-byte node array
 * (+0x70).
 *
 * @param segIndex  segment index
 * @return the segment mesh index
 */
int cSpringRailNode::getMesh(int segIndex)
{
    tSpringRailNode* railNodes = Nodes;
    return railNodes[segIndex].Mesh;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cFlexRailNode_updateMat);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).



typedef int tMmiQuad __attribute__((mode(TI)));

// PORT: hand-written MMI 4x4 transpose in place (lq/pextlw/pextuw/pcpyld/pcpyud/sq: no gcc 2.95 pattern); a port
// swaps m[i][j] and m[j][i] in plain C.
#if EE_INLINE_ASM
#define MMI_TRANSPOSE4(m)                                                                                              \
    {                                                                                                                  \
        tMmiQuad r0_, r1_, r2_, r3_, t0_, t1_, t2_, t3_;                                                               \
        __asm__ __volatile__(                                                                                          \
            "lq      %0, 0x0(%8)\n"                                                                                    \
            "lq      %1, 0x10(%8)\n"                                                                                   \
            "lq      %2, 0x20(%8)\n"                                                                                   \
            "lq      %3, 0x30(%8)\n"                                                                                   \
            "pextlw  %4, %1, %0\n"                                                                                     \
            "pextuw  %5, %1, %0\n"                                                                                     \
            "pextlw  %6, %3, %2\n"                                                                                     \
            "pextuw  %7, %3, %2\n"                                                                                     \
            "pcpyld  %0, %6, %4\n"                                                                                     \
            "pcpyud  %1, %4, %6\n"                                                                                     \
            "pcpyld  %2, %7, %5\n"                                                                                     \
            "pcpyud  %3, %5, %7\n"                                                                                     \
            "sq      %0, 0x0(%8)\n"                                                                                    \
            "sq      %1, 0x10(%8)\n"                                                                                   \
            "sq      %2, 0x20(%8)\n"                                                                                   \
            "sq      %3, 0x30(%8)\n"                                                                                   \
            : "=&r"(r0_), "=&r"(r1_), "=&r"(r2_), "=&r"(r3_), "=&r"(t0_), "=&r"(t1_), "=&r"(t2_), "=&r"(t3_)          \
            : "r"(m)                                                                                                   \
            : "memory");                                                                                               \
    }
#else
// The host transposes through a plain array: element (i, j) of the result is element (j, i) of the input.
#define MMI_TRANSPOSE4(m)                                                                                              \
    {                                                                                                                  \
        float in_[4][4], out_[4][4];                                                                                   \
        __builtin_memcpy(in_, (m), sizeof(in_));                                                                       \
        for (int i_ = 0; i_ < 4; i_++)                                                                                 \
            for (int j_ = 0; j_ < 4; j_++)                                                                             \
                out_[i_][j_] = in_[j_][i_];                                                                            \
        __builtin_memcpy((m), out_, sizeof(out_));                                                                     \
    }
#endif /* EE_INLINE_ASM */

/**
 * Builds a rail segment's cubic coefficient matrix from four control points.
 *
 * For each axis (x, y, z) multiplies the four control points' components by the Catmull-Rom basis CatmullRom, giving
 * the x, y and z coefficient rows 0-2 with (0, 0, 0, 1) as row 3, then transposes out in place. Nothing in retail calls
 * it.
 *
 * @param out  receives the matrix
 * @param ctrlPoint0  first control point
 * @param ctrlPoint1  second control point
 * @param ctrlPoint2  third control point
 * @param ctrlPoint3  fourth control point
 */
// PORT: hand-written MMI 4x4 transpose (MMI_TRANSPOSE4: lq/pextlw/pextuw/pcpyld/pcpyud/sq, no gcc 2.95 pattern;
// retail's registers differ per call site, so an operand asm) plus VU0 macro asm; a port replaces them with a
// plain C transpose and a C vector-matrix product.
void cFlexRailNode::updateMat(t4Matrix* out, const float* ctrlPoint0, const float* ctrlPoint1, const float* ctrlPoint2,
                              const float* ctrlPoint3)
{
    t4Matrix coeffMat;
    t4Vector zCoeffs;
    coeffMat.row[1].x = ctrlPoint0[0]; coeffMat.row[1].y = ctrlPoint1[0]; coeffMat.row[1].z = ctrlPoint2[0]; coeffMat.row[1].w = ctrlPoint3[0];
    Mat4MulVecOut(coeffMat.row[2], coeffMat.row[1], CatmullRom);
    coeffMat.row[0] = coeffMat.row[2];
    coeffMat.row[2].x = ctrlPoint0[1]; coeffMat.row[2].y = ctrlPoint1[1]; coeffMat.row[2].z = ctrlPoint2[1]; coeffMat.row[2].w = ctrlPoint3[1];
    Mat4MulVecOut(coeffMat.row[3], coeffMat.row[2], CatmullRom);
    coeffMat.row[1] = coeffMat.row[3];
    coeffMat.row[3].x = ctrlPoint0[2]; coeffMat.row[3].y = ctrlPoint1[2]; coeffMat.row[3].z = ctrlPoint2[2]; coeffMat.row[3].w = ctrlPoint3[2];
    Mat4MulVecOut(zCoeffs, coeffMat.row[3], CatmullRom);
    coeffMat.row[2] = zCoeffs;
    coeffMat.row[3].x = 0.0f; coeffMat.row[3].y = 0.0f; coeffMat.row[3].z = 0.0f; coeffMat.row[3].w = 1.0f;
    *out = coeffMat;
    MMI_TRANSPOSE4(out);
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", Empty__8cFlagSet);
#ifdef SKIP_ASM
/**
 * Tells whether a flag set holds no flags: its flag count (+0x5C) is 0.
 *
 * @return true if empty
 */
bool cFlagSet::Empty()
{
    return (mCurrentNumInstances) == 0;
}
#endif
//100%
INCLUDE_ASM("object/all_in_one_object", GetWindFactor__12cFlagManager);
#ifdef SKIP_ASM
/**
 * Returns a flag manager's current wind factor (+0x10).
 *
 * @return the wind factor
 */
float cFlagManager::GetWindFactor()
{
    return (mCurrentWindFactor);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getNodeState__13cFloatingNode);
#ifdef SKIP_ASM
/**
 * Returns the floating node's state block, which starts at +0x2C.
 *
 * @return the address of the node state
 */
void* cFloatingNode::getNodeState()
{
    return &this->ZSpring;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasBoundBox__13cFloatingNode);
#ifdef SKIP_ASM
/**
 * Reports that a floating node has a bounding box.
 *
 * @return always 1
 */
bool cFloatingNode::hasBoundBox()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C13cFloatingNode);
#ifdef SKIP_ASM
/**
 * Returns a floating node's bounding box: its modifier block's when it has one (+0x1C), otherwise its info
 * block (+0x78).
 *
 * @return the bounding box (On Tour const tBoundBox*), or 0 if neither exists
 */
const tBoundBox* cFloatingNode::getBoundBox() const
{
    tModifierBlock* modBlock = ModifierBlock;
    if (modBlock != 0) {
        return modBlock->getBoundBox();
    }
    return &Info->BoundBox;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasAnimMats__C13cFloatingNode);
#ifdef SKIP_ASM
/**
 * Reports that a floating node has animation matrices.
 *
 * @return always true
 */
bool cFloatingNode::hasAnimMats() const
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimMats__13cFloatingNode);
#ifdef SKIP_ASM
/**
 * Returns the floating node's animation matrices, first refreshing the root transform when it is dirty.
 *
 * When bit 0 (RootTransformDirty) of Flags (+0x12) is set, calls the virtual updateRootTransform() (slot 51,
 * cFloatingNode::updateRootTransform).
 *
 * @return the matrix array pointer stored at +0x74
 */
const t4Matrix* cFloatingNode::getAnimMats()
{
    if (Flags & 1) {
        updateRootTransform();
    }
    return AnimMats;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimMat__13cFloatingNodei);
#ifdef SKIP_ASM
/**
 * Returns one of the floating node's animation matrices, first refreshing the root transform when it is dirty.
 *
 * The refresh is the same as cFloatingNode::getAnimMats(): updateRootTransform() (slot 51) when Flags bit 0 is
 * set.
 *
 * @param i  index of the matrix in the array at +0x74 (0x40-byte matrices)
 * @return the address of matrix @p i
 */
const t4Matrix* cFloatingNode::getAnimMat(int i)
{
    if (Flags & 1) {
        updateRootTransform();
    }
    return &AnimMats[i];
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", updateRootTransform__13cFloatingNode);
#ifdef SKIP_ASM
/**
 * Rebuilds a floating node's part matrices and clears its dirty bit.
 *
 * Calls makeAnimMats (slot 33) with the root transform (slot 24) and the matrix array at +0x74.
 */
void cFloatingNode::updateRootTransform()
{
    makeAnimMats(getRootTransform(), AnimMats);
    Flags &= ~1;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cPositionModifier__cPositionModifier);
#ifdef SKIP_ASM
/**
 * Destroys a position modifier: restores the cTransformModifier base vtable (cTransformModifier_vtbl) and frees the object when
 * bit 0 of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cPositionModifier__cPositionModifier(cPositionModifier* self, int flags)
{
    self->cPositionModifier::~cPositionModifier();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", update__17cPositionModifier);
#ifdef SKIP_ASM
/**
 * The position modifier's update virtual: an empty stub (a fixed position needs no per-frame work).
 */
void cPositionModifier::update()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isRootTransformDirty__C17cPositionModifier);
#ifdef SKIP_ASM
/**
 * Returns a position modifier's RootTransformDirty (+0x44).
 *
 * @return RootTransformDirty
 */
bool cPositionModifier::isRootTransformDirty() const
{
    return RootTransformDirty;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getTransformType__C17cPositionModifier);
#ifdef SKIP_ASM
/**
 * Returns the transform-modifier type id of cPositionModifier: kTransform_Position (3).
 *
 * Callers use the id to tell the modifier kinds apart (On Tour returns the same value).
 *
 * @return kTransform_Position
 */
int cPositionModifier::getTransformType() const
{
    return cTransformModifier::kTransform_Position;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C17cPositionModifier);
#ifdef SKIP_ASM
/**
 * Returns a position modifier's BoundBox (this + 0x10).
 *
 * @return pointer to BoundBox
 */
const tBoundBox* cPositionModifier::getBoundBox() const
{
    return &this->BoundBox;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setBoundBox__17cPositionModifierRC9tBoundBox);
#ifdef SKIP_ASM
/**
 * Copies a bound box (minimum and maximum points) into the position modifier's BoundBox.
 *
 * @param boundbox  the new bound box
 */
void cPositionModifier::setBoundBox(const tBoundBox& boundbox)
{
    BoundBox.MinPoint = boundbox.MinPoint;
    BoundBox.MaxPoint = boundbox.MaxPoint;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRadius__C17cPositionModifier);
#ifdef SKIP_ASM
/**
 * Returns a position modifier's Radius (+0x40).
 *
 * @return Radius
 */
float cPositionModifier::getRadius() const
{
    return Radius;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setRadius__17cPositionModifierf);
#ifdef SKIP_ASM
/**
 * Sets a position modifier's Radius (+0x40).
 *
 * @param val  new radius
 */
void cPositionModifier::setRadius(float val)
{
    Radius = val;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform__17cPositionModifier);
#ifdef SKIP_ASM
/**
 * Returns the position modifier's root transform (Transform, +0x50), first rebuilding it (slot 3,
 * updateRootTransform) when RootTransformDirty is set.
 *
 * @return the transform matrix
 */
const t4Matrix* cPositionModifier::getRootTransform()
{
    if (RootTransformDirty != 0) {
        updateRootTransform();
    }
    return &Transform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_15cParentModifier);
#ifdef SKIP_ASM
/**
 * Destroys a parent modifier; it owns nothing of its own, so its cPositionModifier and cTransformModifier parts do the
 * work and free it when asked.
 */
cParentModifier::~cParentModifier()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", update__15cParentModifier);
#ifdef SKIP_ASM
/**
 * The parent modifier's update virtual: marks the root transform dirty (+0x44) so it follows the parent every
 * frame.
 */
void cParentModifier::update()
{
    RootTransformDirty = true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getMesh__C15cParentModifier);
#ifdef SKIP_ASM
/**
 * Returns the parent mesh index the modifier follows (Mesh, +0x90).
 *
 * @return the mesh index within the parent instance
 */
int cParentModifier::getMesh() const
{
    return Mesh;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getTransformType__C15cParentModifier);
#ifdef SKIP_ASM
/**
 * Returns the transform-modifier type id of cParentModifier: kTransform_Parent (4).
 *
 * Callers use the id to tell the modifier kinds apart (On Tour returns the same value).
 *
 * @return kTransform_Parent
 */
int cParentModifier::getTransformType() const
{
    return cTransformModifier::kTransform_Parent;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setParent__15cParentModifierP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Sets a parent modifier's ParentInst (+0xA0). Nothing in retail calls it.
 *
 * @param parentInst  instance record to follow
 */
void cParentModifier::setParent(tInstanceRecord* parentInst)
{
    ParentInst = parentInst;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * Destroys a magnet modifier; it owns nothing of its own, so its cTransformModifier part does the work and frees it
 * when asked.
 */
cMagnetModifier::~cMagnetModifier()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isRootTransformDirty__C15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * Tells whether the magnet's transform changed since it was last rebuilt (RootTransformDirty, +0x50).
 *
 * @return true when dirty
 */
bool cMagnetModifier::isRootTransformDirty() const
{
    return (RootTransformDirty != 0);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", hasIntersect__C15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * The magnet modifier's hasIntersect virtual: always 1 (the magnet object takes part in rider intersection).
 *
 * @return always true
 */
bool cMagnetModifier::hasIntersect() const
{
    return true;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * Returns the magnet modifier's bound box (BoundBox, +0x20).
 *
 * @return a pointer to the bound box (On Tour returns tBoundBox&)
 */
const tBoundBox* cMagnetModifier::getBoundBox() const
{
    return &this->BoundBox;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setBoundBox__15cMagnetModifierRC9tBoundBox);
#ifdef SKIP_ASM
/**
 * Copies a bound box (min and max, two quadwords) into the magnet modifier's BoundBox.
 *
 * @param boundbox  the new bound box (On Tour const tBoundBox& boundbox)
 */
void cMagnetModifier::setBoundBox(const tBoundBox& boundbox)
{
    BoundBox.MinPoint = boundbox.MinPoint;
    BoundBox.MaxPoint = boundbox.MaxPoint;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRadius__C15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * Returns the magnet modifier's radius (Radius, +0x40).
 *
 * @return the radius
 */
float cMagnetModifier::getRadius() const
{
    return Radius;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setRadius__15cMagnetModifierf);
#ifdef SKIP_ASM
/**
 * The magnet modifier's setRadius virtual: an empty stub, so the radius set by the constructor never changes (On
 * Tour setRadius(float radius); the float is ignored).
 */
void cMagnetModifier::setRadius(float)
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getTransformType__C15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * Returns the transform-modifier type id of cMagnetModifier: kTransform_Magnet (6).
 *
 * Callers use the id to tell the modifier kinds apart (On Tour returns the same value).
 *
 * @return kTransform_Magnet
 */
int cMagnetModifier::getTransformType() const
{
    return cTransformModifier::kTransform_Magnet;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform__15cMagnetModifier);
#ifdef SKIP_ASM
/**
 * Returns the magnet modifier's root transform (Transform, +0x60), first rebuilding it (slot 3, updateRootTransform)
 * when RootTransformDirty is set.
 *
 * @return the transform matrix
 */
const t4Matrix* cMagnetModifier::getRootTransform()
{
    if (RootTransformDirty != 0) {
        updateRootTransform();
    }
    return &Transform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_18cAvaSplineModifier);
#ifdef SKIP_ASM
/**
 * Destroys an avalanche spline modifier; it owns nothing of its own, so its cTransformModifier part does the work and
 * frees it when asked.
 */
cAvaSplineModifier::~cAvaSplineModifier()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C18cAvaSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the avalanche spline modifier's bound box (BoundBox, +0x10).
 *
 * @return a pointer to the bound box (On Tour returns tBoundBox&)
 */
const tBoundBox* cAvaSplineModifier::getBoundBox() const
{
    return &this->BoundBox;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setBoundBox__18cAvaSplineModifierRC9tBoundBox);
#ifdef SKIP_ASM
/**
 * Copies a bound box (min and max, two quadwords) into the avalanche spline modifier's BoundBox.
 *
 * @param boundbox  the new bound box (On Tour const tBoundBox& boundbox)
 */
void cAvaSplineModifier::setBoundBox(const tBoundBox& boundbox)
{
    BoundBox.MinPoint = boundbox.MinPoint;
    BoundBox.MaxPoint = boundbox.MaxPoint;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRadius__C18cAvaSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the avalanche spline modifier's radius (Radius, +0x30).
 *
 * @return the radius
 */
float cAvaSplineModifier::getRadius() const
{
    return Radius;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setRadius__18cAvaSplineModifierf);
#ifdef SKIP_ASM
/**
 * Sets the avalanche spline modifier's radius (Radius, +0x30).
 *
 * @param val  the new radius (On Tour radius)
 */
void cAvaSplineModifier::setRadius(float val)
{
    Radius = val;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getTransformType__C18cAvaSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the transform-modifier type id of cAvaSplineModifier: kTransform_AvaSpline (7).
 *
 * Callers use the id to tell the modifier kinds apart (On Tour returns the same value).
 *
 * @return kTransform_AvaSpline
 */
int cAvaSplineModifier::getTransformType() const
{
    return cTransformModifier::kTransform_AvaSpline;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform__18cAvaSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the address of the modifier's Transform matrix (+0x40).
 *
 * @return the root transform
 */
const t4Matrix* cAvaSplineModifier::getRootTransform()
{
    return &this->Transform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_15cSplineModifier);
#ifdef SKIP_ASM
/**
 * Destroys a spline modifier; it owns nothing of its own, so its cTransformModifier part does the work and frees it
 * when asked.
 */
cSplineModifier::~cSplineModifier()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isComplete__15cSplineModifier);
#ifdef SKIP_ASM
/**
 * Tells whether the spline modifier has completed: returns the flag at +0x50.
 *
 * @return the completion flag (nonzero when complete)
 */
bool cSplineModifier::isComplete()
{
    return Complete;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", clearComplete__15cSplineModifier);
#ifdef SKIP_ASM
/**
 * Clears the spline modifier's completion flag at +0x50.
 */
void cSplineModifier::clearComplete()
{
    Complete = false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C15cSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the spline modifier's bounding box, stored at +0x10.
 *
 * @return the address of the bound box (On Tour const tBoundBox*)
 */
const tBoundBox* cSplineModifier::getBoundBox() const
{
    return &this->BoundBox;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setBoundBox__15cSplineModifierRC9tBoundBox);
#ifdef SKIP_ASM
/**
 * Sets a spline modifier's bounding box (+0x10 min, +0x20 max).
 *
 * @param boundbox  the new box (On Tour const tBoundBox&)
 */
void cSplineModifier::setBoundBox(const tBoundBox& boundbox)
{
    BoundBox.MinPoint = boundbox.MinPoint;
    BoundBox.MaxPoint = boundbox.MaxPoint;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRadius__C15cSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the spline modifier's radius, the float at +0x4C.
 *
 * @return the radius
 */
float cSplineModifier::getRadius() const
{
    return Radius;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setRadius__15cSplineModifierf);
#ifdef SKIP_ASM
/**
 * Sets the spline modifier's radius, the float at +0x4C.
 *
 * @param val  the new radius
 */
void cSplineModifier::setRadius(float val)
{
    Radius = val;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isRootTransformDirty__C15cSplineModifier);
#ifdef SKIP_ASM
/**
 * Tells whether the spline modifier's root transform needs rebuilding: returns the flag at +0x58.
 *
 * @return the dirty flag (nonzero when the root transform is out of date)
 */
bool cSplineModifier::isRootTransformDirty() const
{
    return RootTransformDirty;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform__15cSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the spline modifier's root transform, rebuilding it first when it is dirty.
 *
 * When the dirty flag at +0x58 is set, calls the virtual updateRootTransform() (slot 3).
 *
 * @return the address of the root transform matrix at +0x60
 */
const t4Matrix* cSplineModifier::getRootTransform()
{
    if (RootTransformDirty != 0) {
        updateRootTransform();
    }
    return &Transform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getTransformType__C15cSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the transform type id of a spline modifier.
 *
 * @return always kTransform_Spline (multi-spline modifiers return kTransform_MultiSpline, roller modifiers
 *         kTransform_Roller)
 */
int cSplineModifier::getTransformType() const
{
    return cTransformModifier::kTransform_Spline;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C20cMultiSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the multi-spline modifier's bounding box, held 0x30 bytes into its first spline segment.
 *
 * The segment array (0x60-byte elements) is the pointer at +0x3C, allocated by
 * cMultiSplineModifier::allocNodes().
 *
 * @return the address of the bound box (On Tour const tBoundBox*)
 */
const tBoundBox* cMultiSplineModifier::getBoundBox() const
{
    return &Nodes->BoundBox;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setBoundBox__20cMultiSplineModifierRC9tBoundBox);
#ifdef SKIP_ASM
/**
 * Sets a multi-spline modifier's bounding box, stored in the record at +0x3C (+0x30 min, +0x40 max).
 *
 * @param boundbox  the new box (On Tour const tBoundBox&)
 */
void cMultiSplineModifier::setBoundBox(const tBoundBox& boundbox)
{
    tMultiNode* nodes = Nodes;
    nodes->BoundBox.MinPoint = boundbox.MinPoint;
    nodes->BoundBox.MaxPoint = boundbox.MaxPoint;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getFocusCount__C20cMultiSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns a multi-spline modifier's FocusCount.
 *
 * @return FocusCount
 */
int cMultiSplineModifier::getFocusCount() const
{
    return (FocusCount);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRadius__C20cMultiSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the multi-spline modifier's radius, the float at +0x18.
 *
 * @return the radius
 */
float cMultiSplineModifier::getRadius() const
{
    return Radius;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setRadius__20cMultiSplineModifierf);
#ifdef SKIP_ASM
/**
 * Sets the multi-spline modifier's radius, the float at +0x18.
 *
 * @param val  the new radius
 */
void cMultiSplineModifier::setRadius(float val)
{
    Radius = val;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform__20cMultiSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the root transform of the modifier's first instance, rebuilding the transforms first when dirty.
 *
 * When the dirty flag at +0x30 is set, calls the virtual updateRootTransform() (slot 3). The result is +0x10 of
 * the first entry in the instance array at +0x44 (an instance record's root transform).
 *
 * @return the address of the first instance's root transform matrix
 */
const t4Matrix* cMultiSplineModifier::getRootTransform()
{
    if (RootTransformDirty != 0) {
        updateRootTransform();
    }
    return (const t4Matrix*)&NodeInst[0]->m_fmTransform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getTransformType__C20cMultiSplineModifier);
#ifdef SKIP_ASM
/**
 * Returns the transform type id of a multi-spline modifier.
 *
 * @return always kTransform_MultiSpline (spline modifiers return kTransform_Spline, roller modifiers
 *         kTransform_Roller)
 */
int cMultiSplineModifier::getTransformType() const
{
    return cTransformModifier::kTransform_MultiSpline;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Destroys a roller modifier; it owns nothing of its own, so its cTransformModifier part does the work and frees it
 * when asked.
 */
cRollerModifier::~cRollerModifier()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", shouldRebound__15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Reports that a roller modifier should not rebound.
 *
 * @return always 0 (the base cTransformModifier returns 1)
 */
bool cRollerModifier::shouldRebound()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", isComplete__15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Tells whether the rolling object has reached the end of its life.
 *
 * Compares Life with 17.0; On Tour names this limit kMaxRollerDeath.
 *
 * @return true when Life >= 17.0
 */
bool cRollerModifier::isComplete()
{
    return Life >= 17.0f;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", collide__15cRollerModifierPC12tCollideInfoPC14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Handles a new collision on a roller (cTransformModifier's collide, vtable slot 10): resets its Life (+0x20) to 0
 * and runs cRollerModifier::Collision() with the collision info.
 *
 * @param tc  the collision info
 * @param ti  what was hit
 */
void cRollerModifier::collide(const tCollideInfo* tc, const tIntersectInfo* ti)
{
    Life = 0.0f;
    Collision(tc, ti);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", runCollide__15cRollerModifieri);
#ifdef SKIP_ASM
/**
 * Reports that collision should not run for a roller modifier.
 *
 * @return always 0 (the base cTransformModifier returns 1)
 */
bool cRollerModifier::runCollide(int)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setBoundBox__15cRollerModifierRC9tBoundBox);
#ifdef SKIP_ASM
/**
 * Sets a roller modifier's bounding box.
 *
 * @param bb  the new box (On Tour const tBoundBox&)
 */
void cRollerModifier::setBoundBox(const tBoundBox& bb)
{
    boundbox.MinPoint = bb.MinPoint;
    boundbox.MaxPoint = bb.MaxPoint;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getBoundBox__C15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Returns the roller's bounding box, boundbox at +0x220.
 *
 * @return the address of the bound box
 */
const tBoundBox* cRollerModifier::getBoundBox() const
{
    return &this->boundbox;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRadius__C15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Returns the roller's radius, Radius at +0x24.
 *
 * @return the radius
 */
float cRollerModifier::getRadius() const
{
    return Radius;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", setRadius__15cRollerModifierf);
#ifdef SKIP_ASM
/**
 * Sets the roller's radius, Radius at +0x24.
 *
 * @param val  the new radius
 */
void cRollerModifier::setRadius(float val)
{
    Radius = val;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform__15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Returns the roller's root transform, the matrix Transform at +0x240.
 *
 * @return the address of the transform matrix
 */
const t4Matrix* cRollerModifier::getRootTransform()
{
    return &this->Transform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getRootTransform1__15cRollerModifierP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Returns the roller's root transform for an instance; every instance gets the same matrix, Transform at
 * +0x240.
 *
 * On Tour's overload takes a tInstanceRecord*, which this body ignores.
 *
 * @return the address of the transform matrix
 */
const t4Matrix* cRollerModifier::getRootTransform1(tInstanceRecord*)
{
    return &this->Transform;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getTransformType__C15cRollerModifier);
#ifdef SKIP_ASM
/**
 * Returns the transform type id of a roller modifier.
 *
 * @return always kTransform_Roller (spline modifiers return kTransform_Spline, multi-spline modifiers
 *         kTransform_MultiSpline)
 */
int cRollerModifier::getTransformType() const
{
    return cTransformModifier::kTransform_Roller;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", func_00361D48);
#ifdef SKIP_ASM
/**
 * Returns the int at +0x10 of its argument. Nothing in retail calls it.
 *
 * @param object  the object to read (name ours)
 * @return that int
 */
extern "C" int func_00361D48(void *object) {
    return (*(int *)((char*)(object) + 0x10));
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_13cParticleNode);
#ifdef SKIP_ASM
/**
 * Destroys a particle node; it owns nothing of its own, so its cMoveNode part does the work and frees it when asked.
 */
cParticleNode::~cParticleNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", cRailManNode_getSectionId);
#ifdef SKIP_ASM
/**
 * Returns the rail manager node's section id, which is always all bits set.
 *
 * @return always 0xFFFFFFFF
 */
extern "C" unsigned int cRailManNode_getSectionId()
{
    return 0xFFFFFFFFU;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getNodeState__14cAnimComboNode);
#ifdef SKIP_ASM
/**
 * Returns an anim combo node's state block, which is the node itself.
 *
 * @return this node
 */
void* cAnimComboNode::getNodeState()
{
    return ((void*)this);
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getAnimDir__C14cAnimComboNode);
#ifdef SKIP_ASM
/**
 * Returns an anim combo node's play direction from its active speed.
 *
 * While the second range is active (+0x14) the sign of its step (+0x0) decides, otherwise the sign of the base speed
 * (+0x28): 1 when >= 0, else -1.
 *
 * @return 1 or -1
 */
int cAnimComboNode::getAnimDir() const
{
    int direction;
    if (AnimActive2 != 0) {
        direction = -1;
        if (AnimSpeed2 >= 0.0f) {
            direction = 1;
        }
        return direction;
    }
    direction = -1;
    if (AnimSpeed >= 0.0f) {
        direction = 1;
    }
    return direction;
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", _$_14cAnimDeltaNode);
#ifdef SKIP_ASM
/**
 * Destroys an anim delta node; it owns nothing of its own, so its cAnimObjectNode part does the work and frees it when
 * asked.
 */
cAnimDeltaNode::~cAnimDeltaNode()
{
}
#endif

//100%
INCLUDE_ASM("object/all_in_one_object", getNodeState__14cAnimDeltaNode);
#ifdef SKIP_ASM
/**
 * Returns an anim delta node's state block, which is the node itself.
 *
 * @return this node
 */
void* cAnimDeltaNode::getNodeState()
{
    return ((void*)this);
}
#endif

extern "C" void __sti__all_in_one_object_cpp(int, int);

//99.38%
INCLUDE_ASM("object/all_in_one_object", func_00361E10__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static initialisation: __sti__all_in_one_object_cpp with initialize 1 and priority 0xFFFF.
 *
 * The argument is not used.
 */
void func_00361E10(void* self)
{
    __sti__all_in_one_object_cpp(1, 0xffff);
}
#endif
