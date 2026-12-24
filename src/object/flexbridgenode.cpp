#include "common.h"
#include "eefpu.h"
#include "render/particle.h"
#include "object/instancenode.h"
#include "world/instancerecord.h"
#include "bx/math3d.h"
#include "world/worldview.h"
#include "object/flexbridgenode.h"
#include "object/effectmodifier.h"
#include "render/ps2graphicsman.h"
#include "replay/bxreplayframe.h"
#include "ui/uithing.h"
#include "placementnew.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "util/objectinterface.h"
#include "vu0.h"
#include "intersect/worldinttypes.h"
#include "world/worldrecords.h"
#include "world/worldcache.h"
#include "render/ps2gridmesh.h"
#include "ai/rider.h"
#include "object/flexrailnode.h"
#include "render/simpletube.h"
#include "world/world.h"
#include "bx/memnew.h"
#include "bx/ps2main.h"

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_cFlexBridgeNode);
#ifdef SKIP_ASM
// t3Vector and tARGB with EA's empty default constructors (ours have none): retail builds the mesh-quad arrays with a
// constructor loop each.
struct t3VectorCtor : t3Vector {
    t3VectorCtor() {}
};
struct tARGBCtor : tARGB {
    tARGBCtor() {}
};


/**
 * Constructs a flexible bridge node for a world instance.
 *
 * Builds the spring chain (+0x50) from the bridge data and the length of the instance's first edge (the first
 * two mesh vertices, through graphics manager slot 97), then sets up the strip mesh, the spring nodes and the
 * first pose, and updates the instance's flag bits. Also sets +0x40 = 100 and +0x44 = 12 (meaning unknown).
 *
 * @param bucket  update bucket
 * @param pInst   the world instance (On Tour tInstanceRecord*)
 * @param tdata   the spring parameters: the head of the world script's tMakeFlexBridgeData (On Tour passes the
 *                tMakeFlexBridgeData*)
 */
cFlexBridgeNode::cFlexBridgeNode(int bucket, tInstanceRecord* pInst, tSpringData* tdata)
    : cInstanceNode(bucket, ATYPE_FLEXBRIDGE, pInst)
{
    TextureId = 12;
    RailHeight = 100.0f;
    t3VectorCtor pts[4];
    t2Vector uv[4];
    tARGBCtor col[4];
    cGraphicsMan_TheGraphicsMan->GetMeshQuad(Instance, 0, pts, uv, col);
    t3VectorCtor span;
    span.x = pts[1].x - pts[0].x;
    span.y = pts[1].y - pts[0].y;
    span.z = pts[1].z - pts[0].z;
    Mesh.setupSpring(tdata, SqrtF(span.x * span.x + span.y * span.y + span.z * span.z));
    setupGrid();
    initSpringNodes();
    updateGrid();
    unsigned int* flags = (unsigned int*)(&Instance->m_iFlags);
    *flags = (*flags & 0xFFFFFFFD) | 4;
    flags = (unsigned int*)(&Instance->m_iFlags);
    *flags = (*flags & 0xFFFFFFDF) | 0x40;
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_cFlexBridgeNode1);
#ifdef SKIP_ASM
/**
 * Constructs a flexible bridge node from a replay frame.
 *
 * Runs the cInstanceNode replay constructor, reads the spring chain (Mesh's replay constructor), sets up the strip
 * mesh, reads 0x30 bytes at +0x20 and poses the strip.
 *
 * @param bucket  update bucket
 * @param stream  the replay frame to read (On Tour cBxReplayFrame*)
 */
cFlexBridgeNode::cFlexBridgeNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream), Mesh(stream)
{
    void* payload = (char*)&BottomLeftOffset;
    setupGrid();
    stream->read((char*)payload, 0x30);
    updateGrid();
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", _$_15cFlexBridgeNode);
#ifdef SKIP_ASM
extern "C" void nash_Nash_movenode(void* world, int type, void* id, tBoundBox* box, tBoundBox* old);

/**
 * Destroys a flexible bridge node: frees its face, normal and vertex arrays, releases the strip mesh (GridMesh) and
 * puts its instance back into the Nash space hash with the instance's own bounding box; its spring chain (Mesh) and its
 * cInstanceNode part go after that, and the latter frees it when asked.
 */
cFlexBridgeNode::~cFlexBridgeNode()
{
    if (Faces != 0) {
        cMemMan_free(Faces);
    }
    if (FaceNorms != 0) {
        cMemMan_free(FaceNorms);
    }
    if (Verts != 0) {
        cMemMan_free(Verts);
    }
    tBoundBox* box = ((&BoundBox));
    cGraphicsMan_TheGraphicsMan->DeleteGridMesh(GridMesh);
    tBoundBox old = *(&BoundBox);
    tInstanceRecord* inst = Instance;
    t4Vector corner;
    corner.x = inst->m_fvMin.m[0];
    corner.y = inst->m_fvMin.m[1];
    corner.z = inst->m_fvMin.m[2];
    corner.w = 1.0f;
    *(t4Vector*)&BoundBox = corner;
    corner.x = inst->m_fvMax.m[0];
    corner.y = inst->m_fvMax.m[1];
    corner.z = inst->m_fvMax.m[2];
    corner.w = 1.0f;
    *(&BoundBox.MaxPoint) = corner;
    nash_Nash_movenode(cObjectInterface_getNash(), 0, inst, box, &old);
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_setupGrid);
#ifdef SKIP_ASM
extern "C" void nash_Nash_movenode(void* world, int type, void* node, tBoundBox* box, tBoundBox* old);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");

struct sGridV3 {
    float x, y, z;
    sGridV3() {}
    sGridV3(float a, float b, float c) : x(a), y(b), z(c) {}
};
inline sGridV3 operator-(const sGridV3& a, const sGridV3& b) { return sGridV3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline sGridV3 operator+(const sGridV3& a, const sGridV3& b) { return sGridV3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline sGridV3 operator*(const sGridV3& a, const float& s) { return sGridV3(a.x * s, a.y * s, a.z * s); }

struct sGridV2 {
    float x, y;
    sGridV2() {}
    sGridV2(float a, float b) : x(a), y(b) {}
};
inline sGridV2 operator-(const sGridV2& a, const sGridV2& b) { return sGridV2(a.x - b.x, a.y - b.y); }
inline sGridV2 operator+(const sGridV2& a, const sGridV2& b) { return sGridV2(a.x + b.x, a.y + b.y); }
inline sGridV2 operator*(const sGridV2& a, const float& s) { return sGridV2(a.x * s, a.y * s); }

// A t4Vector with the constructors setupGrid builds its points and box corners with.
struct sGridV4 : public t4Vector {
    sGridV4() {}
    sGridV4(const sGridV3& v, const float& ww) { x = v.x; y = v.y; z = v.z; w = ww; }
    sGridV4(const float& a, const float& b, const float& c, const float& d) { x = a; y = b; z = c; w = d; }
};

struct sGridCol {
    float a, r, g, b;
    sGridCol() {}
};

// PORT: PS2-only VU0 inline asm (d = a - b)
static inline void gridVecSub(t4Vector& d, const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(d)
        : "m"(a), "m"(b)
        : "memory");
#else
    d.x = a.x - b.x;
    d.y = a.y - b.y;
    d.z = a.z - b.z;
    d.w = a.w - b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (d = a + b)
static inline void gridVecAdd(t4Vector& d, const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(d)
        : "m"(a), "m"(b)
        : "memory");
#else
    d.x = a.x + b.x;
    d.y = a.y + b.y;
    d.z = a.z + b.z;
    d.w = a.w + b.w;
#endif /* EE_INLINE_ASM */
}

/**
 * Builds a flexible bridge's strip mesh: two rows of points along the instance's quad, with UVs, colours and
 * faces.
 *
 * Creates a dynamic mesh (graphics manager slot 76) and allocates the vertex ("BridgeVerts"), normal
 * ("BridgeNorms") and face ("BridgeFaces") arrays. The two rows interpolate the instance's four corners, UVs
 * and colours over the spring node count; the colours and UVs go to the mesh (its slot 6). The bounding box
 * is the instance's, grown by 100 on each side and moved in the Nash grid; each segment gets two triangles.
 */
void cFlexBridgeNode::setupGrid()
{
    cPS2GraphicsMan* world = cGraphicsMan_TheGraphicsMan;
    int n = Mesh.Width;
    int nverts = n * 2;
    int ntris = (n - 1) * 2;
    GridMesh = world->CreateGridMesh(n, 2, 0x20000000);
    t4Vector*& pts0 = Verts;
    pts0 = new ("BridgeVerts", 0x20000000, 0) sGridV4[nverts];
    t4Vector*& pts1 = FaceNorms;
    pts1 = new ("BridgeNorms", 0x20000000, 0) sGridV4[nverts];
    Faces = new ("BridgeFaces", 0x20000000, 0) unsigned char[ntris * 3];
    sGridV3 pos[4];
    sGridV2 uvs[4];
    sGridCol cols[4];
    sGridV2* uv = new ("TempBridgeUVs", 0x100, 0) sGridV2[nverts];
    sGridCol* col = new ("TempBridgeRGBs", 0x100, 0) sGridCol[nverts];
    world->GetMeshQuad(Instance, 0, (t3Vector*)pos, (t2Vector*)uvs, (tARGB*)cols);
    for (int i = 0; i < n; i++) {
        float floatIndex = (float)i;
        float inv = 1.0f / (float)(n - 1);
        Verts[i] = sGridV4(pos[0] + (pos[1] - pos[0]) * floatIndex * inv, 1.0f);
        Verts[n + i] = sGridV4(pos[2] + (pos[3] - pos[2]) * floatIndex * inv, 1.0f);
        uv[i] = uvs[0] + (uvs[1] - uvs[0]) * floatIndex * inv;
        uv[n + i] = uvs[2] + (uvs[3] - uvs[2]) * floatIndex * inv;
        col[i].a = 1.0f;
        col[i].r = cols[0].r + (cols[1].r - cols[0].r) * floatIndex * inv;
        col[i].g = cols[0].g + (cols[1].g - cols[0].g) * floatIndex * inv;
        col[i].b = cols[0].b + (cols[1].b - cols[0].b) * floatIndex * inv;
        col[n + i].a = 1.0f;
        col[n + i].r = cols[2].r + (cols[3].r - cols[2].r) * floatIndex * inv;
        col[n + i].g = cols[2].g + (cols[3].g - cols[2].g) * floatIndex * inv;
        col[n + i].b = cols[2].b + (cols[3].b - cols[2].b) * floatIndex * inv;
    }
    GridMesh->Update((float*)pos, (float*)col, (float*)uv);
    if (uv != 0) {
        cMemMan_free(uv);
    }
    if (col != 0) {
        cMemMan_free(col);
    }
    tInstanceRecord* def = Instance;
    BoundBox.MinPoint = sGridV4(def->m_fvMin.m[0], def->m_fvMin.m[1], def->m_fvMin.m[2], 1.0f);
    BoundBox.MaxPoint = sGridV4(def->m_fvMax.m[0], def->m_fvMax.m[1], def->m_fvMax.m[2], 1.0f);
    tBoundBox old = BoundBox;
    sGridV4 ext(100.0f, 100.0f, 100.0f, 0.0f);
    gridVecSub(BoundBox.MinPoint, BoundBox.MinPoint, ext);
    gridVecAdd(BoundBox.MaxPoint, BoundBox.MaxPoint, ext);
    tInstanceRecord* node = Instance;
    nash_Nash_movenode(cObjectInterface_getNash(), 0, node, &BoundBox, &old);
    int baseVertex = 0;
    int j = 0;
    for (int k = 0; k < ntris - 1; k += 2) {
        Faces[j + 0] = baseVertex;
        Faces[j + 1] = baseVertex + n;
        Faces[j + 2] = baseVertex + 1;
        Faces[j + 3] = baseVertex + n;
        Faces[j + 4] = baseVertex + n + 1;
        Faces[j + 5] = baseVertex + 1;
        baseVertex++;
        j += 6;
    }
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_initSpringNodes);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float subs).
static inline t4Vector flexVecSub(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float adds).
static inline t4Vector flexVecAdd(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Places the flex bridge's spring segments and records its end offsets.
 *
 * Each of the Mesh.Width spring nodes goes to the midpoint between Verts[i] and Verts[Width + i]. Then
 * BottomRightOffset is set to Verts[0] and BottomLeftOffset to Verts[Width], both relative to the first node's
 * position.
 */
void cFlexBridgeNode::initSpringNodes()
{
    int n = Mesh.Width;
    tSpringNode* seg = Mesh.Nodes;
    for (int i = 0; i < Mesh.Width; i++, seg++) {
        seg->P = flexVecAdd(Verts[i], Vec4ScaleNoReorder(flexVecSub(Verts[n + i], Verts[i]), 0.5f));
    }
    seg = Mesh.Nodes;
    BottomRightOffset = flexVecSub(Verts[0], seg->P);
    BottomLeftOffset = flexVecSub(Verts[n], seg->P);
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_applyForce);
#ifdef SKIP_ASM
static inline t4Vector Pos_6E38(const t4Matrix* m)
{
    return m->row[3];
}

static inline t4Vector ToLocal_6E38(const t4Matrix* m, const t4Vector& v)
{
    t4Vector r;
    t4Vector f = Vec4Sub(v, Vec4Scale(v.w, Pos_6E38(m)));
    r.x = m->row[0].x * f.x + m->row[0].y * f.y + m->row[0].z * f.z;
    r.y = m->row[1].x * f.x + m->row[1].y * f.y + m->row[1].z * f.z;
    r.z = m->row[2].x * f.x + m->row[2].y * f.y + m->row[2].z * f.z;
    r.w = v.w;
    return r;
}

static inline float Torque_6E38(float k, const t4Vector& a, const t4Vector& b)
{
    return k * Vec4Dot(a, b);
}

/**
 * Applies a force at a hit point of a flexible bridge to the segment that was hit.
 *
 * The segment is the hit triangle / 2. It gets the force in the bridge's local space times the linear factor,
 * and a torque from the force at the hit vertex times the angular factor, scaled by the hit's offset along
 * the bridge axis. Nothing happens for a hit with no triangle index.
 *
 * @param intInfo  the hit (On Tour tIntersectInfo): position and triangle index
 * @param force    the force to apply
 */
void cFlexBridgeNode::applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
{
    cFlexBridgeNode* data = this;
    if (intInfo.Face < 0) {
        return;
    }
    const t4Matrix* transform = getRootTransform();
    t4Vector relPos = Vec4Sub(intInfo.Ipos, Pos_6E38(transform));
    t4Vector y = Mat4MulVec(transform, Vec4Normalize(*(&data->BottomRightOffset)));
    t4Vector n = Mat4MulVec(transform, (data->FaceNorms)[intInfo.Face]);
    float yoffset = Vec4Dot(relPos, y);
    int seg = intInfo.Face / 2;
    tSpringNode* pNode = data->Mesh.Nodes;
    Vec4AddInPlaceSplitByValue(pNode[seg].F, Vec4Scale(data->Mesh.ForceScale, ToLocal_6E38(transform, force)));
    pNode[seg].T += Torque_6E38(data->Mesh.TorqueScale, n, force) * yoffset;
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_updateIntersectInfo);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm (4x4 matrix times vector).
static inline t4Vector vu0MtxMul_70D0(const t4Vector* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2         $vf8, %1\n"
        "lqc2         $vf4, 0x0(%2)\n"
        "lqc2         $vf5, 0x10(%2)\n"
        "lqc2         $vf6, 0x20(%2)\n"
        "lqc2         $vf7, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        : "=m"(r)
        : "m"(v), "r"(m));
    return r;
#else
    t4Vector r;
    r.x = m->x * v.x + m[1].x * v.y + m[2].x * v.z + m[3].x * v.w;
    r.y = m->y * v.x + m[1].y * v.y + m[2].y * v.z + m[3].y * v.w;
    r.z = m->z * v.x + m[1].z * v.y + m[2].z * v.z + m[3].z * v.w;
    r.w = m->w * v.x + m[1].w * v.y + m[2].w * v.z + m[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Adds the motion of the bridge segment that was hit to an intersection's velocities.
 *
 * For the segment (triangle index / 2) it adds the segment's velocity at the hit point to intInfo's v[2] and
 * its angular velocity to v[3], both turned into world space by the root transform (slot 24).
 *
 * @param intInfo  the hit (On Tour tIntersectInfo); nothing happens without a triangle index
 */
void cFlexBridgeNode::updateIntersectInfo(tIntersectInfo& intInfo)
{
    int idx = intInfo.Face;
    if (idx >= 0) {
        int pairIndex = idx / 2;
        tSpringNode* ents = Mesh.Nodes;
        t4Vector* matrix = (t4Vector*)getRootTransform();
        tSpringNode* entry = (tSpringNode*)(pairIndex * 0x50 + (int)ents);
        t4Vector axisVec = vu0MtxMul_70D0(matrix, Vec4ScaleOffsettableNoClobber(&t4vect_XAxis, entry->W));
        t4Vector arm = Vec4SubNoClobber(intInfo.Ipos, vu0MtxMul_70D0(matrix, entry->P));
        t4Vector pointVelocity = Vec4AddNoClobber(vu0MtxMul_70D0(matrix, entry->V), Vec3CrossNoClobber(arm, axisVec));
        Vec4AddInPlaceNoClobber(intInfo.Ivel, pointVelocity);
        Vec4AddInPlaceNoClobber(intInfo.Iangvel, axisVec);
    }
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_intersect);
#ifdef SKIP_ASM
// t4Vector with the constructors the original's vector class has (the hit position's scale is built in place).
struct t4VectorCtor : public t4Vector {
    t4VectorCtor() {}
    // t4vect::x()/y()/z()/w() in On Tour (component accessors returning a reference).
    float& X() { return x; }
    float& Y() { return y; }
    float& Z() { return z; }
    float& W() { return w; }
    t4VectorCtor(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

extern t4VectorCtor t4vect_Zero_v7268 __asm__("t4vect_Zero");







extern "C" int cWorldIntersectType_IsMeshInt(cWorldIntersectType* t, tPolyModelMesh* mesh, int flag, tIntersectInfo* out, int cap);

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorCtor Scale_7268(float s, const t4VectorCtor& v)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (m * v).
static inline t4VectorCtor MulVec_7268(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    r.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    r.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    r.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline t4VectorCtor Pos_7268(const t4Matrix* m)
{
    return *(const t4VectorCtor*)&m->row[3];
}

static inline t4VectorCtor Mul_7268(const t4Vector& a, const t4VectorCtor& b)
{
    return t4VectorCtor(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
}

static inline void Reset_7268(tIntersectInfo* h)
{
    h->Patch = 0;
    h->Inst = 0;
    h->Spline = 0;
    h->Mesh = -1;
    h->Face = -1;
    h->Seg = -1;
    h->HitType = 2;
    h->Stype = -1;
    h->Ivel = t4vect_Zero_v7268;
    h->Iangvel = t4vect_Zero_v7268;
    h->T = 0.0f;
    h->u = 0.0f;
    h->v = 0.0f;
}

// Orthonormal inverse in place: transpose the 3x3 part, position = R^T * -t.
static inline void TransposeInverse_7268(t4Matrix* t)
{
    float tmp;
    tmp = t->row[0].y; t->row[0].y = t->row[1].x; t->row[1].x = tmp;
    tmp = t->row[0].z; t->row[0].z = t->row[2].x; t->row[2].x = tmp;
    tmp = t->row[1].z; t->row[1].z = t->row[2].y; t->row[2].y = tmp;
    t4VectorCtor p = Scale_7268(-1.0f, Pos_7268(t));
    p.w = 0.0f;
    p = MulVec_7268(t, p);
    p.w = 1.0f;
    *(t4VectorCtor*)&t->row[3] = p;
}

/**
 * Tests a world query against a flexible bridge's current strip and returns the hits.
 *
 * Only runs when bit 1 of @p flags is set. Moves the tester into the bridge's local space (inverse transform
 * and 1 / scale), tests the strip's triangles (cWorldIntersectType_IsMeshInt), then turns each hit's position and normal back
 * into world space and fills in its type (1), owner and other fields.
 *
 * @param tester  the query (On Tour cWorldIntersectType)
 * @param out     receives the hits
 * @param cap     maximum number of hits
 * @param flags   query flags; bit 1 must be set
 * @return the number of hits
 */
int cFlexBridgeNode::intersect(cWorldIntersectType& tester, tIntersectInfo* out, int cap, int flags)
{
    if (!(flags & 2)) {
        return 0;
    }
    tPolyModelMesh mesh;
    mesh.NumFaces = (Mesh.Width - 1) * 2;
    mesh.NumVertices = Mesh.Width * 2;
    mesh.Face = (unsigned char(*)[3])Faces;
    mesh.Vertex = Verts;
    mesh.Normal = FaceNorms;
    t4Matrix* matrix = (t4Matrix*)getRootTransform();
    t4Matrix inv;
    Mat4CopyVolatile(&inv, matrix);
    TransposeInverse_7268(&inv);
    tester.Transform(inv, 1.0f / Instance->m_fScale);
    int n = cWorldIntersectType_IsMeshInt(&tester, &mesh, 1, out, cap);
    tester.UnTransform();
    for (int i = 0; i < n; i++) {
        tIntersectInfo* hit = &out[i];
        Reset_7268(hit);
        float dataScale = Instance->m_fScale;
        float one = 1.0f;
        hit->Ipos = MulVec_7268(matrix, Mul_7268(hit->Ipos, t4VectorCtor(dataScale, dataScale, dataScale, one)));
        hit->Inorm = MulVec_7268(matrix, hit->Inorm);
        hit->HitType = 1;
        hit->Inst = Instance;
        int k = Instance->m_Model->m_iNumMeshes - 1;
        hit->SphTree = 0;
        hit->Mesh = k;
        hit->Ivel = t4vect_Zero_v7268;
        hit->Iangvel = t4vect_Zero_v7268;
        hit->Stype = (Instance->m_pCollideRecord->Surfaces + k)->Stype;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_update);
#ifdef SKIP_ASM
extern "C" void cFlexBridgeNode_updateGrid(cFlexBridgeNode*);

/**
 * Updates a flexible bridge for one frame: steps its spring mesh (Mesh, +0x50), then rebuilds its grid.
 *
 * Calls cSpring_update() and then cFlexBridgeNode_updateGrid().
 */
void cFlexBridgeNode::update()
{
    Mesh.update();
    updateGrid();
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_updateGrid);
#ifdef SKIP_ASM
// PORT: the unit declares nash_Nash_movenode with sBox00348058 (defined later); bound by asm label.
extern "C" void nash_Nash_movenode_75D8(void* world, int type, void* node, void* box, void* old)
    __asm__("nash_Nash_movenode");

// t3Vector with an empty constructor and assignment from a t4Vector (x, y, z), as the grid's position array needs.
struct t3VectorFrom4 : public t3Vector {
    t3VectorFrom4() {}
    t3VectorFrom4& operator=(const t4Vector& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
};


// A vector's components read through a call (the bound-box loop's min / max need it: a plain member read schedules
// the float moves differently).
static inline float X_75D8(const t4Vector& v) { return v.x; }
static inline float Y_75D8(const t4Vector& v) { return v.y; }
static inline float Z_75D8(const t4Vector& v) { return v.z; }

/**
 * Re-poses a flexible bridge's strip from its spring nodes and updates the mesh and the space hash.
 *
 * Each node gives two points: its position plus the up and side offsets turned by the node's angle. Then the
 * per-triangle normals, the world bounding box (moved in the Nash grid) and the mesh positions (mesh slot 3).
 *
 * @param vself  the bridge node
 */
// Re-poses the bridge strip from its nodes: two rows of points (node pos +/- the rotated
// side/up offsets), per-triangle normals, the transformed bounding box and the mesh update.
void cFlexBridgeNode::updateGrid()
{
    cFlexBridgeNode* self = this;
    int n = self->Mesh.Width;
    t4Vector upRef = Vec4Scale(t4vect_ZAxis, Vec4Length(self->BottomRightOffset));
    t4Vector sideRef = Vec4Scale(t4vect_ZAxis, Vec4Length(self->BottomLeftOffset));
    int nverts = n * 2;
    int ntris = (n - 1) * 2;
    tSpringNode* node = self->Mesh.Nodes;
    int i;
    for (i = 0; i < n; i++) {
        float sinAngle, cosAngle;
        fSinCos(&sinAngle, &cosAngle, node->O);
        self->Verts[i] =
            Vec4Add(Vec4Add(node->P, Vec4Scale(self->BottomRightOffset, cosAngle)), Vec4Scale(upRef, sinAngle));
        self->Verts[n + i] =
            Vec4Sub(Vec4Add(node->P, Vec4Scale(self->BottomLeftOffset, cosAngle)), Vec4Scale(sideRef, sinAngle));
        node++;
    }
    int k;
    int j = 0;
    for (k = 0; k < ntris; k += 2) {
        self->FaceNorms[k] = Vec4Normalize(Vec3Cross(Vec4Sub(self->Verts[n + j + 1], self->Verts[j]),
                                                     Vec4Sub(self->Verts[n + j], self->Verts[j])));
        self->FaceNorms[k + 1] = Vec4Normalize(Vec3Cross(Vec4Sub(self->Verts[j + 1], self->Verts[j]),
                                                         Vec4Sub(self->Verts[n + j + 1], self->Verts[j])));
        j++;
    }
    tBoundBox* box = (&self->BoundBox);
    t3VectorFrom4 pos[32];
    float minX = 1e10f, minY = 1e10f, minZ = 1e10f;
    float maxX = -1e10f, maxY = -1e10f, maxZ = -1e10f;
    t4Matrix* matrix = (t4Matrix*)self->getRootTransform();
    for (int vertexIndex = 0; vertexIndex < nverts; vertexIndex++) {
        pos[vertexIndex] = self->Verts[vertexIndex];
        t4Vector w = Mat4MulVec(matrix, self->Verts[vertexIndex]);
        minX = X_75D8(w) < minX ? X_75D8(w) : minX;
        maxX = maxX < X_75D8(w) ? X_75D8(w) : maxX;
        minY = Y_75D8(w) < minY ? Y_75D8(w) : minY;
        maxY = maxY < Y_75D8(w) ? Y_75D8(w) : maxY;
        minZ = Z_75D8(w) < minZ ? Z_75D8(w) : minZ;
        maxZ = maxZ < Z_75D8(w) ? Z_75D8(w) : maxZ;
    }
    tBoundBox old = *(&self->BoundBox);
    t4Vector corner;
    corner.x = minX;
    corner.y = minY;
    corner.z = minZ;
    corner.w = 1.0f;
    self->BoundBox.MinPoint = corner;
    corner.x = maxX;
    corner.y = maxY;
    corner.z = maxZ;
    self->BoundBox.MaxPoint = corner;
    tInstanceRecord* inst = self->Instance;
    nash_Nash_movenode_75D8(cObjectInterface_getNash(), 0, inst, box, &old);
    self->GridMesh->Update((t3Vector*)pos);
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_render);
#ifdef SKIP_ASM
static inline int IsLoaded_7B80(tInstanceRecord* m)
{
    cWorldCache* wc = cWorld_m_pTheWorld->m_pWorldCache;
    if (m->m_SMap.m_uiSectionID == 0xFF)
        return 1;
    int ok = wc->m_WorldView.mp_SectionState[m->m_SMap.m_uiSectionID].state == 6;
    return ok ? wc->m_HullPages[m->m_SMap.m_iHullID].m_State == 3 : 0;
}

/**
 * Draws a flexible bridge: its strip mesh with the bridge's transform, or the instance model when there is no
 * strip.
 *
 * Skips instances that are not loaded and boxes the graphics manager's ClipBoundBox (slot 93) culls. Pushes a
 * copy of the render state with field 5 set for the draw and pops it afterwards.
 */
// Draws the bridge piece's model (through its handler if it has one) unless it is culled or not streamed in.
void cFlexBridgeNode::render()
{
    tInstanceRecord* model = Instance;
    if (!IsLoaded_7B80(model)) {
        return;
    }
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    {
        if (ctx->ClipBoundBox(BoundBox.MinPoint, BoundBox.MaxPoint, ctx->GetNetMatrix()) == GM_CLIPCODE_OUTSIDE) {
            return;
        }
    }
    const t4Matrix* mtx = getRootTransform();
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    sDrawState* state = ctx->m_pCurrentDrawState;
    ctx->m_pCurrentDrawState = state + 1;
    state[1].m_bitGroups[1] = ((int)state[1].m_bitGroups[1] & ~0x7C) | (5 << 2);
    cGridMesh* renderer = GridMesh;
    if (renderer != 0) {
        renderer->Render(mtx, Instance->m_MaterialBlock, 0);
    } else {
        ctx->RenderModel(Instance, 0, 0, 0);
    }
    ctx->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("object/flexbridgenode", cFlexBridgeNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a flexible bridge to a replay frame: the cInstanceNode data, its spring mesh, then 0x30 bytes from
 * +0x20.
 *
 * The spring (+0x50) is written by cSpring_writeToReplayFrame (On Tour cSpring::writeToReplayFrame); the last block goes
 * through the stream's virtual write (slot 1).
 *
 * @param stream  the replay frame stream to write to (On Tour cBxReplayFrame*)
 */
void cFlexBridgeNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
    Mesh.writeToReplayFrame(stream);
    stream->write((const char*)&BottomLeftOffset, 0x30);
}
#endif
