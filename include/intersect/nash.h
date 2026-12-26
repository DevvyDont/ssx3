#ifndef INTERSECT_NASH_H
#define INTERSECT_NASH_H

// nash: the loose octree that everything a rider can touch is filed in. Eight octants meet at the world's origin, each
// with a tree of cells below its root. A cell of level n is 2^n units wide and holds what fits in it widened by a fifth
// of its width on every side, so a thing that crosses a cell's edge still has one cell. The smallest cells are of level
// 11, 2048 units wide.
//
// A query is a callback and a shape: Nash::intersect(callback, shape) calls callback(cell) for each cell the shape
// touches; the callback goes through the lists of the cell. The shape says how a cell lies to it (ProximityResult).
// EA's names: docs/classes/nash.md.

#include "bx/boundbox.h"
#include "bx/memory.h"
#include "layout.h"

// 2 to the power of i, by the exponent of a float.
inline float ipow2f(int i)
{
    union {
        int i;
        float f;
    } bits;
    bits.i = (i + 127) << 23;
    return bits.f;
}

namespace nash {

enum ProximityResult { inside = 0, outside = 1, crossing = 2 };
enum NodeType { instance = 0, patch = 1, typed = 2, num_node_types = 3 };
enum { kLeafLevel = 11 };

// What a thing in the octree starts with: the link of its cell's list.
struct Node {
    Node* next;
    Node* prev;

    Node* getnextnode() { return next; }
};

struct NodeList {
    Node* head;

    NodeList() : head(0) {}
    Node* gethead() const { return head; }
    void prepend(Node* node)
    {
        if (head) head->prev = node;
        node->next = head;
        node->prev = 0;
        head = node;
    }
    void remove(Node* node)
    {
        if (node->next) node->next->prev = node->prev;
        if (node->prev) {
            node->prev->next = node->next;
        } else {
            head = node->next;
        }
    }
};

// Which cell: its level and its place in the grid of that level.
struct CellKey {
    int level;
    int x;
    int y;
    int z;

    bool operator==(const CellKey& c) const { return level == c.level && x == c.x && y == c.y && z == c.z; }
    CellKey parent() const
    {
        CellKey key;
        key.level = level + 1;
        key.x = x >> 1;
        key.y = y >> 1;
        key.z = z >> 1;
        return key;
    }
    // Whether key is this cell or one below it.
    bool ischildorself(const CellKey& key) const
    {
        int up = level - key.level;
        if (up < 0) return false;
        if (up == 0) return key.x == x && key.y == y && key.z == z;
        return key.x >> up == x && key.y >> up == y && key.z >> up == z;
    }
    bool isboxinside(const tBoundBox& box) const
    {
        float cellsize = ipow2f(level);
        return (x - 0.2f) * cellsize <= box.MinPoint.x && (y - 0.2f) * cellsize <= box.MinPoint.y
            && (z - 0.2f) * cellsize <= box.MinPoint.z && box.MaxPoint.x <= (x + 1 + 0.2f) * cellsize
            && box.MaxPoint.y <= (y + 1 + 0.2f) * cellsize && box.MaxPoint.z <= (z + 1 + 0.2f) * cellsize;
    }
    ProximityResult proximitytest(const tBoundBox& box) const;
};

struct Cell {
    Cell* children[2][2][2];
    NodeList nodesinside[num_node_types];

    Cell();
    // One level above child, the only cell in it.
    Cell(const CellKey& childkey, Cell* child, const CellKey& mykey);
    static void operator delete(void* p) { operator_delete((int*)p); }

    // Each makes and deletes cells as needed; key is the node's cell, mykey this one, at or above it.
    void addnode(NodeType type, Node* node, const CellKey& key, const CellKey& mykey);
    void movenode(NodeType type, Node* node, const CellKey& oldkey, const CellKey& newkey, const CellKey& mykey);
    void remnode(NodeType type, Node* node, const CellKey& key, const CellKey& mykey);
    bool empty()
    {
        if (children[0][0][0] || children[0][0][1] || children[0][1][0] || children[0][1][1] || children[1][0][0]
            || children[1][0][1] || children[1][1][0] || children[1][1][1]) {
            return false;
        }
        for (int i = 0; i < num_node_types; i++) {
            if (nodesinside[i].head) return false;
        }
        return true;
    }
    Cell* getchild(int x, int y, int z) const { return children[x][y][z]; }
    Node* getinsidehead(NodeType type) const { return nodesinside[type].gethead(); }

    // Calls oncell(cell) for this cell and all below it.
    template <class ONCELL> void descend(const ONCELL& oncell) const;
    template <class ONCROSS, class ONINSIDE, class TEST>
    void query(const ONCROSS& oncross, const ONINSIDE& oninside, const TEST& test, const CellKey& mykey) const;
};

struct Octant {
    CellKey rootkey;
    Cell* rootcell;

    Octant() : rootcell(0) {}
    ~Octant() {}

    void addnode(NodeType type, Node* node, const CellKey& key);
    void remnode(NodeType type, Node* node, const CellKey& key)
    {
        rootcell->remnode(type, node, key, rootkey);
        if (rootcell->empty()) {
            delete rootcell;
            rootcell = 0;
        }
    }
    void movenode(NodeType type, Node* node, const CellKey& oldkey, const CellKey& newkey)
    {
        if (!rootkey.ischildorself(newkey)) {
            remnode(type, node, oldkey);
            addnode(type, node, newkey);
        } else {
            rootcell->movenode(type, node, oldkey, newkey, rootkey);
        }
    }

    template <class ONCROSS, class ONINSIDE, class TEST>
    void query(const ONCROSS& oncross, const ONINSIDE& oninside, const TEST& test);
};

struct Nash {
    Octant octant[2][2][2];
    unsigned int deletecount;       // what still holds a list of nodes made before the last remnode may not use it

    Nash() : deletecount(0) {}

    // Files a node by its box. Whoever moves or removes it must give the box it was filed by.
    void addnode(NodeType type, Node* node, const tBoundBox& box)
    {
        CellKey key;
        findkey(key, box);
        octant[key.x < 0][key.y < 0][key.z < 0].addnode(type, node, key);
    }
    void movenode(NodeType type, Node* node, const tBoundBox& newbox, const tBoundBox& oldbox);
    void remnode(NodeType type, Node* node, const tBoundBox& box)
    {
        deletecount++;
        CellKey key;
        findkey(key, box);
        octant[key.x < 0][key.y < 0][key.z < 0].remnode(type, node, key);
    }
    static void findkey(CellKey& key, const tBoundBox& box);
    unsigned int getdeletecount() { return deletecount; }

    template <class ONINTERSECT, class TEST> void intersect(const ONINTERSECT& onintersect, const TEST& test);
    template <class ONCROSS, class ONINSIDE, class TEST>
    void query(const ONCROSS& oncross, const ONINSIDE& oninside, const TEST& test);
};

template <class ONCELL> inline void Cell::descend(const ONCELL& oncell) const
{
    oncell(*this);
    if (children[0][0][0]) children[0][0][0]->descend(oncell);
    if (children[0][0][1]) children[0][0][1]->descend(oncell);
    if (children[0][1][0]) children[0][1][0]->descend(oncell);
    if (children[0][1][1]) children[0][1][1]->descend(oncell);
    if (children[1][0][0]) children[1][0][0]->descend(oncell);
    if (children[1][0][1]) children[1][0][1]->descend(oncell);
    if (children[1][1][0]) children[1][1][0]->descend(oncell);
    if (children[1][1][1]) children[1][1][1]->descend(oncell);
}

namespace privy {

// How a shape's query goes through a cell and those below it. The shape is asked for each cell: test(key).
template <class ONCROSS, class ONINSIDE, class TEST> struct QueryHelper {
    void help(const ONCROSS& oncross, const ONINSIDE& oninside, const TEST& test, const Cell* cell,
              const CellKey& mykey);
};

template <class ONCROSS, class ONINSIDE, class TEST>
void QueryHelper<ONCROSS, ONINSIDE, TEST>::help(const ONCROSS& oncross, const ONINSIDE& oninside, const TEST& test,
                                                const Cell* cell, const CellKey& mykey)
{
    ProximityResult result = test(mykey);
    if (result == inside) {
        cell->descend(oninside);
    } else if (result == crossing) {
        oncross(*cell);
        if (mykey.level == kLeafLevel) return;
        CellKey key;
        key.level = mykey.level - 1;
        key.x = mykey.x * 2;
        key.y = mykey.y * 2;
        key.z = mykey.z * 2;
        if (cell->getchild(0, 0, 0)) help(oncross, oninside, test, cell->getchild(0, 0, 0), key);
        key.x++;
        if (cell->getchild(1, 0, 0)) help(oncross, oninside, test, cell->getchild(1, 0, 0), key);
        key.y++;
        if (cell->getchild(1, 1, 0)) help(oncross, oninside, test, cell->getchild(1, 1, 0), key);
        key.x--;
        if (cell->getchild(0, 1, 0)) help(oncross, oninside, test, cell->getchild(0, 1, 0), key);
        key.z++;
        if (cell->getchild(0, 1, 1)) help(oncross, oninside, test, cell->getchild(0, 1, 1), key);
        key.x++;
        if (cell->getchild(1, 1, 1)) help(oncross, oninside, test, cell->getchild(1, 1, 1), key);
        key.y--;
        if (cell->getchild(1, 0, 1)) help(oncross, oninside, test, cell->getchild(1, 0, 1), key);
        key.x--;
        if (cell->getchild(0, 0, 1)) help(oncross, oninside, test, cell->getchild(0, 0, 1), key);
    }
}

// The same for a box, which tests a cell's eight children at once: they are two by two by two, so six ranges say it
// all.
template <class ONCROSS, class ONINSIDE> struct QueryHelper<ONCROSS, ONINSIDE, tBoundBox> {
    void help(const ONCROSS& oncross, const ONINSIDE& oninside, const tBoundBox& test, const Cell* cell,
              const CellKey& mykey)
    {
        ProximityResult result = mykey.proximitytest(test);
        if (result == inside) {
            cell->descend(oninside);
        } else if (result == crossing) {
            helpX(oncross, oninside, test, cell, mykey);
        }
    }

    void helpX(const ONCROSS& oncross, const ONINSIDE& oninside, const tBoundBox& test, const Cell* cell,
               const CellKey& mykey);
};

template <class ONCROSS, class ONINSIDE>
void QueryHelper<ONCROSS, ONINSIDE, tBoundBox>::helpX(const ONCROSS& oncross, const ONINSIDE& oninside,
                                                      const tBoundBox& test, const Cell* cell, const CellKey& mykey)
{
    oncross(*cell);
    if (mykey.level == kLeafLevel) return;
    CellKey key;
    key.level = mykey.level - 1;
    key.x = mykey.x * 2;
    key.y = mykey.y * 2;
    key.z = mykey.z * 2;
    float cellsize = ipow2f(key.level);

    float minx0 = (key.x - 0.2f) * cellsize;
    float maxx0 = (key.x + 1 + 0.2f) * cellsize;
    bool crossx0 = test.MinPoint.x < maxx0 && minx0 < test.MaxPoint.x;
    float minx1 = (key.x + 1 - 0.2f) * cellsize;
    float maxx1 = (key.x + 2 + 0.2f) * cellsize;
    bool crossx1 = test.MinPoint.x < maxx1 && minx1 < test.MaxPoint.x;
    if (!crossx0 && !crossx1) return;
    float miny0 = (key.y - 0.2f) * cellsize;
    float maxy0 = (key.y + 1 + 0.2f) * cellsize;
    bool crossy0 = test.MinPoint.y < maxy0 && miny0 < test.MaxPoint.y;
    float miny1 = (key.y + 1 - 0.2f) * cellsize;
    float maxy1 = (key.y + 2 + 0.2f) * cellsize;
    bool crossy1 = test.MinPoint.y < maxy1 && miny1 < test.MaxPoint.y;
    if (!crossy0 && !crossy1) return;
    float minz0 = (key.z - 0.2f) * cellsize;
    float maxz0 = (key.z + 1 + 0.2f) * cellsize;
    bool crossz0 = test.MinPoint.z < maxz0 && minz0 < test.MaxPoint.z;
    float minz1 = (key.z + 1 - 0.2f) * cellsize;
    float maxz1 = (key.z + 2 + 0.2f) * cellsize;
    bool crossz1 = test.MinPoint.z < maxz1 && minz1 < test.MaxPoint.z;
    if (!crossz0 && !crossz1) return;

    bool insidex0 = test.MinPoint.x < minx0 && maxx0 < test.MaxPoint.x;
    bool insidex1 = test.MinPoint.x < minx1 && maxx1 < test.MaxPoint.x;
    bool insidey0 = test.MinPoint.y < miny0 && maxy0 < test.MaxPoint.y;
    bool insidey1 = test.MinPoint.y < miny1 && maxy1 < test.MaxPoint.y;
    bool insidez0 = test.MinPoint.z < minz0 && maxz0 < test.MaxPoint.z;
    bool insidez1 = test.MinPoint.z < minz1 && maxz1 < test.MaxPoint.z;

    const Cell* child = cell->getchild(0, 0, 0);
    if (child && crossx0 && crossy0 && crossz0) {
        if (insidex0 && insidey0 && insidez0) child->descend(oninside);
        else helpX(oncross, oninside, test, child, key);
    }
    key.z++;
    child = cell->getchild(0, 0, 1);
    if (child && crossx0 && crossy0 && crossz1) {
        if (insidex0 && insidey0 && insidez1) child->descend(oninside);
        else helpX(oncross, oninside, test, child, key);
    }
    key.y++;
    child = cell->getchild(0, 1, 1);
    if (child && crossx0 && crossy1 && crossz1) {
        if (insidex0 && insidey1 && insidez1) child->descend(oninside);
        else helpX(oncross, oninside, test, child, key);
    }
    key.z--;
    child = cell->getchild(0, 1, 0);
    if (child && crossx0 && crossy1 && crossz0) {
        if (insidex0 && insidey1 && insidez0) child->descend(oninside);
        else helpX(oncross, oninside, test, child, key);
    }
    key.x++;
    child = cell->getchild(1, 1, 0);
    if (child && crossx1 && crossy1 && crossz0) {
        if (insidex1 && insidey1 && insidez0) child->descend(oninside);
        else helpX(oncross, oninside, test, child, key);
    }
    key.z++;
    child = cell->getchild(1, 1, 1);
    if (child && crossx1 && crossy1 && crossz1) {
        if (insidex1 && insidey1 && insidez1) child->descend(oninside);
        else helpX(oncross, oninside, test, child, key);
    }
    key.y--;
    child = cell->getchild(1, 0, 1);
    if (child && crossx1 && crossy0 && crossz1) {
        if (insidex1 && insidey0 && insidez1) child->descend(oninside);
        else helpX(oncross, oninside, test, child, key);
    }
    key.z--;
    child = cell->getchild(1, 0, 0);
    if (child && crossx1 && crossy0 && crossz0) {
        if (insidex1 && insidey0 && insidez0) child->descend(oninside);
        else helpX(oncross, oninside, test, child, key);
    }
}

} // namespace privy

template <class ONCROSS, class ONINSIDE, class TEST>
inline void Cell::query(const ONCROSS& oncross, const ONINSIDE& oninside, const TEST& test, const CellKey& mykey) const
{
    privy::QueryHelper<ONCROSS, ONINSIDE, TEST> helper;
    helper.help(oncross, oninside, test, this, mykey);
}

template <class ONCROSS, class ONINSIDE, class TEST>
inline void Octant::query(const ONCROSS& oncross, const ONINSIDE& oninside, const TEST& test)
{
    if (rootcell) rootcell->query(oncross, oninside, test, rootkey);
}

template <class ONCROSS, class ONINSIDE, class TEST>
inline void Nash::query(const ONCROSS& oncross, const ONINSIDE& oninside, const TEST& test)
{
    octant[0][0][0].query(oncross, oninside, test);
    octant[0][0][1].query(oncross, oninside, test);
    octant[0][1][0].query(oncross, oninside, test);
    octant[0][1][1].query(oncross, oninside, test);
    octant[1][0][0].query(oncross, oninside, test);
    octant[1][0][1].query(oncross, oninside, test);
    octant[1][1][0].query(oncross, oninside, test);
    octant[1][1][1].query(oncross, oninside, test);
}

template <class ONINTERSECT, class TEST>
inline void Nash::intersect(const ONINTERSECT& onintersect, const TEST& test)
{
    query(onintersect, onintersect, test);
}

CHECK_SIZE(Node, 0x8);
CHECK_SIZE(NodeList, 0x4);
CHECK_SIZE(CellKey, 0x10);
CHECK_OFFSET(Cell, nodesinside, 0x20);
CHECK_SIZE(Cell, 0x2C);
CHECK_OFFSET(Octant, rootcell, 0x10);
CHECK_SIZE(Octant, 0x14);
CHECK_OFFSET(Nash, deletecount, 0xA0);
CHECK_SIZE(Nash, 0xA4);

} // namespace nash

#endif /* INTERSECT_NASH_H */
