#include "common.h"
#include "bx/boundbox.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "intersect/nash.h"

extern "C" void MEM_fill(void* p, int v, int n);

inline nash::Cell::Cell()
{
    MEM_fill(children, 0, sizeof(children));
}

inline nash::Cell::Cell(const CellKey& childkey, Cell* child, const CellKey& mykey)
{
    int ix = childkey.x - mykey.x * 2;
    int iy = childkey.y - mykey.y * 2;
    int iz = childkey.z - mykey.z * 2;
    MEM_fill(children, 0, sizeof(children));
    children[ix][iy][iz] = child;
}

//100%
INCLUDE_ASM("intersect/nash", proximitytest__CQ24nash7CellKeyRC9tBoundBox);
#ifdef SKIP_ASM
// Meant to say inside for a box around the whole cell, but the last three tests have the box's low corner against the
// cell's high one (and y twice, z never), so a box that touches the cell always crosses it. QueryHelper::helpX then
// goes through the children one by one: slower, with the same result.
nash::ProximityResult nash::CellKey::proximitytest(const tBoundBox& box) const
{
    float cellsize = ipow2f(level);
    float minx = (x - 0.2f) * cellsize;
    if (box.MaxPoint.x < minx) return outside;
    float miny = (y - 0.2f) * cellsize;
    if (box.MaxPoint.y < miny) return outside;
    float minz = (z - 0.2f) * cellsize;
    if (box.MaxPoint.z < minz) return outside;
    float maxx = (x + 1 + 0.2f) * cellsize;
    if (maxx < box.MinPoint.x) return outside;
    float maxy = (y + 1 + 0.2f) * cellsize;
    if (maxy < box.MinPoint.y) return outside;
    float maxz = (z + 1 + 0.2f) * cellsize;
    if (maxz < box.MinPoint.z) return outside;
    if (maxx < box.MaxPoint.x) return crossing;
    if (maxy < box.MaxPoint.y) return crossing;
    if (maxz < box.MaxPoint.z) return crossing;
    if (box.MinPoint.x < maxx) return crossing;
    if (box.MinPoint.y < maxy) return crossing;
    if (box.MinPoint.y < maxy) return crossing;
    return inside;
}
#endif

//100%
INCLUDE_ASM("intersect/nash", remnode__Q24nash4CellQ24nash8NodeTypePQ24nash4NodeRCQ24nash7CellKeyT3);
#ifdef SKIP_ASM
void nash::Cell::remnode(NodeType type, Node* node, const CellKey& key, const CellKey& mykey)
{
    if (key.level == mykey.level) {
        nodesinside[type].remove(node);
        return;
    }
    int up = mykey.level - key.level - 1;
    int ix = (key.x >> up) - mykey.x * 2;
    int iy = (key.y >> up) - mykey.y * 2;
    int iz = (key.z >> up) - mykey.z * 2;
    CellKey childkey;
    childkey.level = mykey.level - 1;
    childkey.x = mykey.x * 2 + ix;
    childkey.y = mykey.y * 2 + iy;
    childkey.z = mykey.z * 2 + iz;
    Cell*& child = children[ix][iy][iz];
    child->remnode(type, node, key, childkey);
    if (child->empty()) {
        delete child;
        child = 0;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/nash", addnode__Q24nash4CellQ24nash8NodeTypePQ24nash4NodeRCQ24nash7CellKeyT3);
#ifdef SKIP_ASM
void nash::Cell::addnode(NodeType type, Node* node, const CellKey& key, const CellKey& mykey)
{
    Cell* cell = this;
    CellKey cellkey = mykey;
    while (cellkey.level != key.level) {
        int up = cellkey.level - key.level - 1;
        cellkey.level--;
        int ix = (key.x >> up) - cellkey.x * 2;
        int iy = (key.y >> up) - cellkey.y * 2;
        int iz = (key.z >> up) - cellkey.z * 2;
        cellkey.x = cellkey.x * 2 + ix;
        cellkey.y = cellkey.y * 2 + iy;
        cellkey.z = cellkey.z * 2 + iz;
        Cell*& child = cell->children[ix][iy][iz];
        if (!child) child = new ("Cell", 0x20000000, 0) Cell;
        cell = child;
    }
    cell->nodesinside[type].prepend(node);
}
#endif

//100%
INCLUDE_ASM("intersect/nash", movenode__Q24nash4CellQ24nash8NodeTypePQ24nash4NodeRCQ24nash7CellKeyN23);
#ifdef SKIP_ASM
void nash::Cell::movenode(NodeType type, Node* node, const CellKey& oldkey, const CellKey& newkey, const CellKey& mykey)
{
    if (newkey.level == mykey.level) {
        remnode(type, node, oldkey, mykey);
        nodesinside[type].prepend(node);
        return;
    }
    if (oldkey.level == mykey.level) {
        nodesinside[type].remove(node);
        addnode(type, node, newkey, mykey);
        return;
    }
    int oldup = mykey.level - oldkey.level - 1;
    int oldix = (oldkey.x >> oldup) - mykey.x * 2;
    int oldiy = (oldkey.y >> oldup) - mykey.y * 2;
    int oldiz = (oldkey.z >> oldup) - mykey.z * 2;
    int newup = mykey.level - newkey.level - 1;
    int newix = (newkey.x >> newup) - mykey.x * 2;
    int newiy = (newkey.y >> newup) - mykey.y * 2;
    int newiz = (newkey.z >> newup) - mykey.z * 2;
    if (oldix == newix && oldiy == newiy && oldiz == newiz) {
        CellKey childkey;
        childkey.level = mykey.level - 1;
        childkey.x = mykey.x * 2 + newix;
        childkey.y = mykey.y * 2 + newiy;
        childkey.z = mykey.z * 2 + newiz;
        Cell*& child = children[newix][newiy][newiz];
        child->movenode(type, node, oldkey, newkey, childkey);
        return;
    }
    CellKey oldchildkey;
    oldchildkey.level = mykey.level - 1;
    oldchildkey.x = mykey.x * 2 + oldix;
    oldchildkey.y = mykey.y * 2 + oldiy;
    oldchildkey.z = mykey.z * 2 + oldiz;
    Cell*& oldchild = children[oldix][oldiy][oldiz];
    oldchild->remnode(type, node, oldkey, oldchildkey);
    if (oldchild->empty()) {
        delete oldchild;
        oldchild = 0;
    }
    CellKey newchildkey;
    newchildkey.level = mykey.level - 1;
    newchildkey.x = mykey.x * 2 + newix;
    newchildkey.y = mykey.y * 2 + newiy;
    newchildkey.z = mykey.z * 2 + newiz;
    Cell*& newchild = children[newix][newiy][newiz];
    if (!newchild) newchild = new ("Cell", 0x20000000, 0) Cell;
    newchild->addnode(type, node, newkey, newchildkey);
}
#endif

//100%
INCLUDE_ASM("intersect/nash", addnode__Q24nash6OctantQ24nash8NodeTypePQ24nash4NodeRCQ24nash7CellKey);
#ifdef SKIP_ASM
void nash::Octant::addnode(NodeType type, Node* node, const CellKey& key)
{
    if (!rootcell) {
        rootkey = key;
        rootcell = new ("Cell", 0x20000000, 0) Cell;
        rootcell->nodesinside[type].prepend(node);
        return;
    }
    // The root moves up until the node's cell is below it.
    while (!rootkey.ischildorself(key)) {
        CellKey newrootkey = rootkey.parent();
        Cell* newroot = new ("Cell", 0x20000000, 0) Cell(rootkey, rootcell, newrootkey);
        rootkey = newrootkey;
        rootcell = newroot;
    }
    rootcell->addnode(type, node, key, rootkey);
}
#endif

//100%
INCLUDE_ASM("intersect/nash", findkey__Q24nash4NashRQ24nash7CellKeyRC9tBoundBox);
#ifdef SKIP_ASM
// The smallest cell that holds a box: a level where its longest side goes into 1.4 widths, and from there up.
void nash::Nash::findkey(CellKey& key, const tBoundBox& box)
{
    t4Vector size = box.MaxPoint - box.MinPoint;
    t4Vector center = box.MinPoint + size * 0.5f;
    float maxsize = size.x;
    if (maxsize < size.y) maxsize = size.y;
    if (maxsize < size.z) maxsize = size.z;
    union {
        float f;
        int i;
    } bits;
    bits.f = maxsize * 0.71428573f;
    key.level = ((bits.i >> 23) & 0xFF) - 127;
    if (key.level < kLeafLevel) key.level = kLeafLevel;
    float cellsize = ipow2f(key.level);
    key.x = FloorToInt(center.x / cellsize);
    key.y = FloorToInt(center.y / cellsize);
    key.z = FloorToInt(center.z / cellsize);
    while (!key.isboxinside(box)) key = key.parent();
}
#endif

//100%
INCLUDE_ASM("intersect/nash", movenode__Q24nash4NashQ24nash8NodeTypePQ24nash4NodeRC9tBoundBoxT3);
#ifdef SKIP_ASM
void nash::Nash::movenode(NodeType type, Node* node, const tBoundBox& newbox, const tBoundBox& oldbox)
{
    CellKey oldkey;
    CellKey newkey;
    findkey(oldkey, oldbox);
    findkey(newkey, newbox);
    if (newkey == oldkey) return;
    int newix = newkey.x < 0;
    int newiy = newkey.y < 0;
    int newiz = newkey.z < 0;
    int oldix = oldkey.x < 0;
    int oldiy = oldkey.y < 0;
    int oldiz = oldkey.z < 0;
    if (newix != oldix || newiy != oldiy || newiz != oldiz) {
        octant[oldix][oldiy][oldiz].remnode(type, node, oldkey);
        octant[newix][newiy][newiz].addnode(type, node, newkey);
    } else {
        octant[newix][newiy][newiz].movenode(type, node, oldkey, newkey);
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
