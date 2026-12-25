#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "world/worldview.h"
#include "intersect/bxnash.h"
#include "object/rollermodifier.h"
#include "bx/math3d.h"
#include "render/ps2graphicsman.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/lightman.h"

//100%
INCLUDE_ASM("intersect/nash", proximitytest__12nash_CellKeyP9tBoundBox);
#ifdef SKIP_ASM
/**
 * Classifies an octree cell against a bounding box: outside (1), crossing (2) or inside (0).
 *
 * The cell spans [x - 0.2, x + 1.2] x 2^level on each axis (level, x, y, z from @p cell). It returns 1 when the box
 * misses that span on any axis. The remaining tests are likely buggy: it returns 2 when the box's maximum exceeds the
 * cell's upper bound on an axis, or when the box's minimum is below the cell's UPPER bound (x, then y twice; z is never
 * tested), which holds for practically every box that is not outside. 0 therefore only comes back when the box's
 * minimum sits exactly on the upper corner. Callers walk a 0 cell whole (for camera triggers descend) and a 2
 * cell child by child (nash_privy_QueryHelper_helpX), so in practice every overlapping cell takes the crossing path.
 *
 * Called once per root cell by cCameraTriggerMan::checkCollisions (camera triggers) and the octree queries
 * cOverlapList::getinstances, cOverlapList::gettyped, cOverlapList::getpatchesandinstances, cOverlapList_geteverything, cBXNash::terrainIntersect, cBXNash::staticObjectIntersect and cBXNash::splineIntersect.
 *
 * @param box  the query box: min at +0x0, max at +0x10
 * @return 1 outside, 2 crossing, 0 inside (On Tour ProximityResult)
 */
int nash_CellKey::proximitytest(tBoundBox* box)
{
    union {
        int i;
        float f;
    } expBits;
    expBits.i = (level + 0x7F) << 23;
    float scale = expBits.f;
    float x0 = ((float)x - 0.2f) * scale;
    if (box->MaxPoint.x < x0) {
        return 1;
    }
    float y0 = ((float)y - 0.2f) * scale;
    if (box->MaxPoint.y < y0) {
        return 1;
    }
    float z0 = ((float)z - 0.2f) * scale;
    if (box->MaxPoint.z < z0) {
        return 1;
    }
    float x1 = ((float)(x + 1) + 0.2f) * scale;
    if (x1 < box->MinPoint.x) {
        return 1;
    }
    float y1 = ((float)(y + 1) + 0.2f) * scale;
    if (y1 < box->MinPoint.y) {
        return 1;
    }
    float z1 = ((float)(z + 1) + 0.2f) * scale;
    if (z1 < box->MinPoint.z) {
        return 1;
    }
    if (x1 < box->MaxPoint.x) {
        return 2;
    }
    if (y1 < box->MaxPoint.y) {
        return 2;
    }
    if (z1 < box->MaxPoint.z) {
        return 2;
    }
    if (box->MinPoint.x < x1) {
        return 2;
    }
    if (box->MinPoint.y < y1) {
        return 2;
    }
    if (box->MinPoint.y < y1) {
        return 2;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("intersect/nash", remnode__9nash_CelliP9nash_NodePC12nash_CellKeyT3);
#ifdef SKIP_ASM
/**
 * Removes a node from the spatial hash cell that holds it, freeing cells that become empty.
 *
 * When this cell is at the key's level, unlinks @p item from the list for its type. Otherwise picks the child octant
 * from the key's coordinate bits, recurses into it and deletes the child when it no longer holds anything.
 *
 * @param idx     the node type (On Tour NodeType)
 * @param item    the node to remove
 * @param target  the node's cell key
 * @param cur     this cell's key
 */
void nash_Cell::remnode(int idx, nash_Node* item, const nash_CellKey* target, const nash_CellKey* cur)
{
    int lv = cur->level;
    if (target->level == lv) {
        nodesinside[idx].remove(item);
        return;
    }
    int sh = lv - target->level - 1;
    int dx = (target->x >> sh) - cur->x * 2;
    int dy = (target->y >> sh) - cur->y * 2;
    int dz = (target->z >> sh) - cur->z * 2;
    nash_CellKey childKey;
    childKey.x = cur->x * 2 + dx;
    childKey.level = --lv;
    childKey.y = cur->y * 2 + dy;
    childKey.z = cur->z * 2 + dz;
    nash_Cell** ch = &children[dx][dy][dz];
    (*ch)->remnode(idx, item, target, &childKey);
    if ((*ch)->empty()) {
        operator_delete((int*)*ch);
        *ch = 0;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/nash", addnode__9nash_CelliP9nash_NodeP12nash_CellKeyPC12nash_CellKey);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's operator new(size, tag, flags, align).
extern "C" void MEM_fill(void* p, int v, int n);

// A new Cell (On Tour Cell::Cell()): the base clears the three node lists, then the children are cleared.
struct tCellNew : nash_Cell {
    tCellNew() { MEM_fill(children, 0, sizeof(children)); }
};

/**
 * Adds a node to the spatial hash below this cell, creating the cells on the way.
 *
 * Steps from @p mykey down to the target key's level, choosing the child octant from the key's coordinate bits and
 * allocating (memory tag "Cell", children cleared) any child that does not exist, then pushes @p item on the reached
 * cell's list for its type.
 *
 * @param idx     the node type (On Tour NodeType)
 * @param item    the node to add
 * @param target  the cell key the node belongs in
 * @param mykey   this cell's key
 */
void nash_Cell::addnode(int idx, nash_Node* item, nash_CellKey* target, const nash_CellKey* mykey)
{
    nash_Cell* cell = this;
    nash_CellKey cur = *mykey;
    while (cur.level != target->level) {
        int sh = cur.level - target->level - 1;
        cur.level--;
        int dx = (target->x >> sh) - cur.x * 2;
        int dy = (target->y >> sh) - cur.y * 2;
        int dz = (target->z >> sh) - cur.z * 2;
        cur.x = cur.x * 2 + dx;
        cur.y = cur.y * 2 + dy;
        cur.z = cur.z * 2 + dz;
        nash_Cell** childSlot = &cell->children[dx][dy][dz];
        if (*childSlot == 0) {
            *childSlot = new ("Cell", 0x20000000, 0) tCellNew;
        }
        cell = *childSlot;
    }
    cell->nodesinside[idx].prepend(item);
}
#endif

//100%
INCLUDE_ASM("intersect/nash", movenode__9nash_CelliP9nash_NodeP12nash_CellKeyN23);
#ifdef SKIP_ASM
/**
 * Moves a node from one spatial hash cell to another, touching only the part of the octree that changes.
 *
 * When the new key is at this cell's level, removes the node from its old place (nash_Cell::remnode from this cell) and
 * links it here; when the old key is at this level, unlinks it here and adds it below (nash_Cell::addnode). Otherwise,
 * when both keys lead into the same child octant it recurses into that child; else it removes the node through the old
 * child (deleting that child when it becomes empty) and adds it through the new child, allocating the new child if
 * needed.
 *
 * @param type    the node type (On Tour NodeType)
 * @param item    the node to move
 * @param oldkey  the cell key it was in
 * @param newkey  the cell key it moves to
 * @param mykey   this cell's key
 */
void nash_Cell::movenode(int type, nash_Node* item, nash_CellKey* oldkey, nash_CellKey* newkey, nash_CellKey* mykey)
{
    if (newkey->level == mykey->level) {
        remnode(type, (nash_Node*)item, oldkey, mykey);
        nodesinside[type].prepend(item);
        return;
    }
    if (oldkey->level == mykey->level) {
        nodesinside[type].remove((nash_Node*)item);
        this->addnode(type, item, newkey, mykey);
        return;
    }
    int olds = mykey->level - oldkey->level - 1;
    int oldcx = (oldkey->x >> olds) - mykey->x * 2;
    int oldcy = (oldkey->y >> olds) - mykey->y * 2;
    int oldcz = (oldkey->z >> olds) - mykey->z * 2;
    int news = mykey->level - newkey->level - 1;
    int newcx = (newkey->x >> news) - mykey->x * 2;
    int newcy = (newkey->y >> news) - mykey->y * 2;
    int newcz = (newkey->z >> news) - mykey->z * 2;
    if (oldcx == newcx && oldcy == newcy && oldcz == newcz) {
        nash_CellKey childkey;
        childkey.level = mykey->level - 1;
        childkey.x = mykey->x * 2 + newcx;
        childkey.y = mykey->y * 2 + newcy;
        childkey.z = mykey->z * 2 + newcz;
        nash_Cell*& child = children[newcx][newcy][newcz];
        child->movenode(type, item, oldkey, newkey, &childkey);
        return;
    }
    nash_CellKey oldchildkey;
    oldchildkey.level = mykey->level - 1;
    oldchildkey.x = mykey->x * 2 + oldcx;
    oldchildkey.y = mykey->y * 2 + oldcy;
    oldchildkey.z = mykey->z * 2 + oldcz;
    nash_Cell*& oldchild = children[oldcx][oldcy][oldcz];
    oldchild->remnode(type, (nash_Node*)item, oldkey, (&oldchildkey));
    if (oldchild->empty()) {
        operator_delete((int*)oldchild);
        oldchild = 0;
    }
    nash_CellKey newchildkey;
    newchildkey.level = mykey->level - 1;
    newchildkey.x = mykey->x * 2 + newcx;
    newchildkey.y = mykey->y * 2 + newcy;
    newchildkey.z = mykey->z * 2 + newcz;
    nash_Cell*& newchild = children[newcx][newcy][newcz];
    if (newchild == 0) {
        newchild = new ("Cell", 0x20000000, 0) tCellNew;
    }
    newchild->addnode(type, item, newkey, &newchildkey);
}
#endif

//100%
INCLUDE_ASM("intersect/nash", addnode__11nash_OctantiP9nash_NodeP12nash_CellKey);
#ifdef SKIP_ASM
// A new root Cell one level up (On Tour Cell::Cell(childkey, child, mykey)): the base clears the three node lists,
// then the children are cleared and the old root becomes the child at its octant.
struct tCellWrap : nash_Cell {
    tCellWrap(const nash_CellKey& childkey, nash_Cell* child, const nash_CellKey& mykey)
    {
        int dx = childkey.x - mykey.x * 2;
        int dy = childkey.y - mykey.y * 2;
        int dz = childkey.z - mykey.z * 2;
        MEM_fill(children, 0, sizeof(children));
        children[dx][dy][dz] = child;
    }
};


static inline int Contains_8C20(const nash_CellKey& a, const nash_CellKey& b)
{
    int d = a.level - b.level;
    if (d < 0) {
        return 0;
    }
    if (d == 0) {
        return b.x == a.x && b.y == a.y && b.z == a.z;
    }
    return (b.x >> d) == a.x && (b.y >> d) == a.y && (b.z >> d) == a.z;
}

static inline nash_CellKey Parent_8C20(const nash_CellKey& c)
{
    nash_CellKey r;
    r.level = c.level + 1;
    r.x = c.x >> 1;
    r.y = c.y >> 1;
    r.z = c.z >> 1;
    return r;
}

/**
 * Adds a node to one octant of the spatial hash, growing the octant's root cell as needed.
 *
 * With no root cell yet, the root becomes a new cell (memory tag "Cell") at the node's key holding the node. Otherwise,
 * while the root's key does not contain the node's key, wraps the root in a new parent cell one level up (coordinates
 * halved) with the old root as its matching child; then adds the node below the root with nash_Cell::addnode.
 *
 * @param idx   the node type (On Tour NodeType)
 * @param item  the node to add
 * @param cell  the node's cell key
 */
void nash_Octant::addnode(int idx, nash_Node* item, nash_CellKey* cell)
{
    nash_Cell** pn = &rootcell;
    if (rootcell == 0) {
        rootkey = *cell;
        nash_Cell* n = new ("Cell", 0x20000000, 0) tCellNew;
        *pn = n;
        rootcell->nodesinside[idx].prepend(item);
        return;
    }
    while (!Contains_8C20(rootkey, *cell)) {
        nash_CellKey nc = Parent_8C20(rootkey);
        nash_Cell* n = new ("Cell", 0x20000000, 0) tCellWrap(rootkey, rootcell, nc);
        rootkey = nc;
        rootcell = n;
    }
    rootcell->addnode(idx, item, cell, &rootkey);
}
#endif

//100%
INCLUDE_ASM("intersect/nash", nash_Nash_findkey);
#ifdef SKIP_ASM
static inline nash_CellKey Parent_8F28(const nash_CellKey& c)
{
    nash_CellKey r;
    r.level = c.level + 1;
    r.x = c.x >> 1;
    r.y = c.y >> 1;
    r.z = c.z >> 1;
    return r;
}

/**
 * Works out which spatial hash cell a bounding box belongs in.
 *
 * Takes the box's size and centre, chooses the cell level from the largest of the x, y and z extents and stores
 * the level and the centre's cell coordinates at that level in @p key.
 *
 * @param key  out: the cell key
 * @param box  the bounding box
 */
extern "C" void nash_Nash_findkey(nash_CellKey* key, tBoundBox* box)
{
    t4Vector size = (box->MaxPoint) - (box->MinPoint);
    t4Vector center = (box->MinPoint) + size * 0.5f;
    float maxExtent = size.x;
    if (maxExtent < size.y) {
        maxExtent = size.y;
    }
    if (maxExtent < size.z) {
        maxExtent = size.z;
    }
    union {
        float f;
        int i;
    } extentBits;
    extentBits.f = maxExtent * 0.71428573f;
    key->level = ((extentBits.i >> 23) & 0xFF) - 0x7F;
    if (key->level < 11) {
        key->level = 11;
    }
    union {
        int i;
        float f;
    } scaleBits;
    scaleBits.i = (key->level + 0x7F) << 23;
    float scale = scaleBits.f;
    key->x = FloorToInt(center.x / scale);
    key->y = FloorToInt(center.y / scale);
    key->z = FloorToInt(center.z / scale);
    for (;;) {
        scaleBits.i = (key->level + 0x7F) << 23;
        scale = scaleBits.f;
        int ok = 0;
        if (((float)key->x - 0.2f) * scale <= (box->MinPoint).x && ((float)key->y - 0.2f) * scale <= (box->MinPoint).y
                && ((float)key->z - 0.2f) * scale <= (box->MinPoint).z
            && (box->MaxPoint).x <= ((float)(key->x + 1) + 0.2f) * scale
                    && (box->MaxPoint).y <= ((float)(key->y + 1) + 0.2f) * scale
                    && (box->MaxPoint).z <= ((float)(key->z + 1) + 0.2f) * scale) {
            ok = 1;
        }
        if (ok) {
            break;
        }
        *key = Parent_8F28(*key);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/nash", nash_Nash_movenode);
#ifdef SKIP_ASM
static inline int Equal_91E0(const nash_CellKey& a, const nash_CellKey& b)
{
    return a.level == b.level && a.x == b.x && a.y == b.y && a.z == b.z;
}

static inline void Remove_91E0(nash_Octant* root, int idx, nash_Node* item, nash_CellKey* from)
{
    root->rootcell->remnode(idx, (nash_Node*)item, from, (nash_CellKey*)root);
    if (root->rootcell->empty()) {
        operator_delete((int*)root->rootcell);
        root->rootcell = 0;
    }
}

static inline void Move_91E0(nash_Octant* root, int idx, nash_Node* item, nash_CellKey* from, nash_CellKey* to)
{
    if (!Contains_8C20(root->rootkey, *(nash_CellKey*)to)) {
        Remove_91E0(root, idx, item, from);
        root->addnode(idx, item, (nash_CellKey*)to);
    } else {
        root->rootcell->movenode(idx, item, from, to, (nash_CellKey*)root);
    }
}

/**
 * Moves a node in the spatial hash (On Tour nash::Nash) after its bounding box has changed.
 *
 * Computes the cell keys of the old and new boxes; nothing happens when they are equal. The signs of the key's
 * x, y and z pick one of eight octant roots: when the octant changes the node is removed from the old one and
 * added to the new one, otherwise it is moved within its octant.
 *
 * @param roots   the eight octant roots, indexed by the key's sign bits
 * @param idx     the node type (On Tour nash::NodeType)
 * @param item    the node (On Tour nash::Node*)
 * @param box     the node's new bounding box
 * @param oldBox  the node's previous bounding box
 */
extern "C" void nash_Nash_movenode(nash_Octant (*roots)[2][2], int idx, nash_Node* item, tBoundBox* box,
                              tBoundBox* oldBox)
{
    nash_CellKey oc;
    nash_CellKey nc;
    nash_Nash_findkey(&oc, oldBox);
    nash_Nash_findkey(&nc, box);
    if (Equal_91E0(nc, oc)) {
        return;
    }
    unsigned int nx = (unsigned int)nc.x >> 31;
    unsigned int ny = (unsigned int)nc.y >> 31;
    unsigned int nz = (unsigned int)nc.z >> 31;
    unsigned int ox = (unsigned int)oc.x >> 31;
    unsigned int oy = (unsigned int)oc.y >> 31;
    unsigned int oz = (unsigned int)oc.z >> 31;
    if (nx != ox || ny != oy || nz != oz) {
        Remove_91E0(&roots[ox][oy][oz], idx, item, &oc);
        roots[nx][ny][nz].addnode(idx, item, (nash_CellKey*)&nc);
    } else {
        Move_91E0(&roots[nx][ny][nz], idx, item, &oc, &nc);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/nash", gIsBoxSphereInt);
#ifdef SKIP_ASM
/**
 * Tests a sphere against an axis-aligned box face by face and returns the shallowest face contact.
 *
 * For each axis whose cross-section (the other two axes within [@p mn, @p mx]) contains the centre @p point, the depths
 * past the low and high faces are (point - mn) + margin and (mx - point) + margin; when both are non-negative the
 * shallower face that beats the best so far sets @p hp (the centre moved onto that face), @p nrm (the face's outward
 * axis, from t4vect_XAxis/YAxis/ZAxis) and *@p outDist. Contacts at the box's edges or corners, where the centre lies
 * outside every cross-section, are not found.
 *
 * Called by cWorldSphere::IsBoxInt, cRiderSphereTree_IsBoxCollision and SphereTree_isBoxCollision.
 *
 * @param mn  the box minimum (On Tour bMin)
 * @param mx  the box maximum (On Tour bMax)
 * @param point  the sphere's centre (On Tour cen)
 * @param hp  out: the contact point (On Tour ipos)
 * @param nrm  out: the face normal (On Tour inorm)
 * @param outDist  out: the depth, 1e30 when there is none (On Tour param)
 * @param margin  the sphere's radius (On Tour rad)
 * @return true when a face was found, else false
 */
extern "C" bool gIsBoxSphereInt(const t4Vector* mn, const t4Vector* mx, const t4Vector* point, t4Vector* hp,
                                t4Vector* nrm, float* outDist, float margin)
{
    *outDist = 1e30f;
    if (mn->y <= point->y && point->y <= mx->y && point->z >= mn->z && point->z <= mx->z) {
        float distMin = (point->x - mn->x) + margin;
        float distMax = (mx->x - point->x) + margin;
        if (0.0f <= distMin && 0.0f <= distMax) {
            if (distMin < *outDist) {
                *hp = *point;
                hp->x = mn->x;
                *outDist = distMin;
                t4Vector n = t4vect_XAxis * -1.0f;
                *nrm = n;
            }
            if (distMax < *outDist) {
                *hp = *point;
                hp->x = mx->x;
                *outDist = distMax;
                *nrm = t4vect_XAxis;
            }
        }
    }
    if (point->x >= mn->x && point->x <= mx->x && point->z >= mn->z && point->z <= mx->z) {
        float distMin = (point->y - mn->y) + margin;
        float distMax = (mx->y - point->y) + margin;
        if (0.0f <= distMin && 0.0f <= distMax) {
            if (distMin < *outDist) {
                *hp = *point;
                hp->y = mn->y;
                *outDist = distMin;
                t4Vector n = t4vect_YAxis * -1.0f;
                *nrm = n;
            }
            if (distMax < *outDist) {
                *hp = *point;
                hp->y = mx->y;
                *outDist = distMax;
                *nrm = t4vect_YAxis;
            }
        }
    }
    if (point->y >= mn->y && point->y <= mx->y && point->x >= mn->x && point->x <= mx->x) {
        float distMin = (point->z - mn->z) + margin;
        float distMax = (mx->z - point->z) + margin;
        if (0.0f <= distMin && 0.0f <= distMax) {
            if (distMin < *outDist) {
                *hp = *point;
                hp->z = mn->z;
                *outDist = distMin;
                t4Vector n = t4vect_ZAxis * -1.0f;
                *nrm = n;
            }
            if (distMax < *outDist) {
                *hp = *point;
                hp->z = mx->z;
                *outDist = distMax;
                *nrm = t4vect_ZAxis;
            }
        }
    }
    return *outDist != 1e30f;
}
#endif
