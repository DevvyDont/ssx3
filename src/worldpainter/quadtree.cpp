#include "common.h"
#include "worldpainter/quadtree.h"
#include "worldpainter/worldpainterquery.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/surfprop.h"
#include "util/bxmemcard.h"
#include "util/bxps2memcard.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "fe/ovstate.h"
#include "libc.h"

//100%
INCLUDE_ASM("worldpainter/quadtree", setLeafNode__13tQuadTreeNodeii);
#ifdef SKIP_ASM
/**
 * Makes a node a leaf: stores @p key in m_key (+0x4) and @p data in m_data (+0x0). cQuadTree::cQuadTree uses it for the
 * root.
 *
 * @param key  the leaf key (the region index)
 * @param data  the leaf data pointer
 */
void tQuadTreeNode::setLeafNode(int key, int data)
{
    m_leaf.m_key = key;
    *(int*)&m_leaf = data;
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", tQuadTreeNode_setSubNodes);
#ifdef SKIP_ASM
/**
 * Makes a node an inner node with four children: stores each child index shifted left by one, the first with bit 0 set
 * (the sub-node flag) and the other three keeping their old bit 0.
 *
 * cQuadTree::exportTree uses it to renumber the children of exported nodes.
 *
 * @param node  the node (as its four 16-bit words)
 * @param subA  the first child's node index
 * @param subB  the second child's node index
 * @param subC  the third child's node index
 * @param subD  the fourth child's node index
 */
extern "C" void tQuadTreeNode_setSubNodes(unsigned short* node, unsigned short subA, unsigned short subB, unsigned short subC, unsigned short subD)
{
    node[0] = (subA << 1) | 1;
    node[1] = (subB << 1) | (node[1] & 1);
    node[2] = (subC << 1) | (node[2] & 1);
    node[3] = (subD << 1) | (node[3] & 1);
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", init__13tQuadTreeNode);
#ifdef SKIP_ASM
/**
 * Clears a quad-tree node: zeroes both of its words (a leaf with key 0 and no data).
 *
 */
void tQuadTreeNode::init()
{
    (*(int*)&m_leaf) = 0;
    m_leaf.m_key = 0;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("worldpainter/quadtree", __9cQuadTreeiifff);
#ifdef SKIP_ASM
extern "C" void setLeafNode__13tQuadTreeNodeii(int, int, int);

/**
 * Constructs an empty quad tree over a square area whose whole area is one leaf.
 *
 * Clears m_numUsedNodes, m_numNodes, m_nodes and m_freeNodes, stores the area's minimum x / y in m_offsetX / m_offsetY
 * and 32768 / width in m_scale, takes the root node from cQuadTree::getFreeNode (which allocates the first 1024 nodes),
 * clears m_pad and makes the root a leaf with the default key and data (tQuadTreeNode::setLeafNode), which
 * m_defaultNode also keeps (getLeaf returns it for positions outside the grid).
 *
 * @param defaultKey  the key of the whole area (and of positions outside it)
 * @param defaultData  the data pointer of the whole area
 * @param fparg0  the area's minimum x in world units
 * @param fparg1  the area's minimum y in world units
 * @param fparg2  the area's width (and height) in world units
 */
cQuadTree::cQuadTree(int defaultKey, int defaultData, float fparg0, float fparg1, float fparg2)
{
    m_freeNodes = 0;
    m_nodes = 0;
    m_numNodes = 0;
    m_numUsedNodes = 0;
    m_offsetX = fparg0;
    m_offsetY = fparg1;
    m_scale = (float) (32768.0f / fparg2);
    m_root = getFreeNode();
    (*(short*)&m_pad) = 0;
    setLeafNode__13tQuadTreeNodeii(((int)m_nodes) + ((m_root) * 8), defaultKey, defaultData);
    m_defaultNode.m_key = defaultKey;
    (*(int*)&m_defaultNode) = defaultData;
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", resolve__9cQuadTree);
#ifdef SKIP_ASM
/**
 * Points m_nodes and m_freeNodes at the node array stored right after the 0x28-byte tree in streamed world-painter data
 * (this + 0x28). cWorldPainterLayer::resolve calls it.
 */
void cQuadTree::resolve()
{
    void* nodes = (char*)this + 0x28;
    m_nodes = (tQuadTreeNode*)nodes;
    m_freeNodes = (tQuadTreeNode*)nodes;
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", getFreeNode__9cQuadTree);
#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void func_0041605C(void* dst, void* src, int n);



// PORT: node index computed from pointers cast to unsigned int
static inline unsigned short getNodeId_17D0(cQuadTree* self, tQuadTreeNode* node)
{
    return ((unsigned int)node - (unsigned int)(self->m_nodes)) >> 3;
}

/**
 * Takes a node from the quad tree's free list, growing the node array by 1024 when the list is empty.
 *
 * Growing allocates a new "QuadTreeNodeList" array, copies the old nodes over, chains the new nodes into the
 * free list (index 0 ends it) and frees the old array. The taken node is counted in m_numUsedNodes.
 *
 * @return the index of the node taken
 */
unsigned short cQuadTree::getFreeNode()
{
    unsigned short ret;
    if (m_freeNodes == m_nodes) {
        tQuadTreeNode* newnodelist = new ("QuadTreeNodeList", 0, 0) tQuadTreeNode[m_numNodes + 1024];
        if (m_nodes != 0) {
            func_0041605C(newnodelist, m_nodes, m_numNodes * sizeof(tQuadTreeNode));
        }
        int i;
        for (i = m_numNodes; i < m_numNodes + 1023; i++) {
            newnodelist[i].setNext(i + 1);
        }
        newnodelist[m_numNodes + 1023].setNext(0);
        m_freeNodes = &newnodelist[m_numNodes];
        m_numNodes += 1024;
        if (m_nodes != 0) {
            cMemMan_free(m_nodes);
        }
        m_nodes = newnodelist;
    }
    ret = getNodeId_17D0(this, m_freeNodes);
    m_freeNodes = &m_nodes[m_freeNodes->getNext()];
    m_numUsedNodes++;
    return ret;
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", setFreeNodes__9cQuadTreeUsUsUsUs);
#ifdef SKIP_ASM
/**
 * Returns four sibling nodes to the free chain: chains @p nodeid0, @p nodeid1, @p nodeid2, @p nodeid3 in front of the old head (the first
 * short of *m_freeNodes), makes @p nodeid0 the head and lowers m_numUsedNodes by 4.
 *
 * @param nodeid0  the first node index (On Tour nodeid0)
 * @param nodeid1  the second (On Tour nodeid1)
 * @param nodeid2  the third (On Tour nodeid2)
 * @param nodeid3  the fourth (On Tour nodeid3)
 */
void cQuadTree::setFreeNodes(unsigned short nodeid0, unsigned short nodeid1, unsigned short nodeid2,
                             unsigned short nodeid3)
{
    char *arr = (char*)m_nodes;
    *(unsigned short *)(arr + (nodeid0 << 3)) = nodeid1;
    *(unsigned short *)(arr + (nodeid1 << 3)) = nodeid2;
    *(unsigned short *)(arr + (nodeid2 << 3)) = nodeid3;
    *(unsigned short *)(arr + (nodeid3 << 3)) = *(unsigned short*)m_freeNodes;
    *(unsigned short*)m_freeNodes = nodeid0;
    m_numUsedNodes = m_numUsedNodes - 4;
}
#endif
//100%
INCLUDE_ASM("worldpainter/quadtree", setData__9cQuadTreeiifff);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Stores a key and data pointer for a square area of the quad tree.
 *
 * Maps @p fx / @p fz to grid coordinates ((v - m_offsetX / m_offsetY) * m_scale) and @p fsize to grid units (*
 * m_scale); when either coordinate falls outside 0..0x7FFF it does nothing. Otherwise it passes the root node (m_nodes
 * + m_root), the coordinates doubled, 0x8000 / size and the key and data to setNodeData, which walks down and splits
 * nodes. Nothing in retail calls it (trees come pre-built from the world-painter data).
 *
 * @param leafKey  the leaf key to store (the region index)
 * @param leafData  the leaf data pointer to store
 * @param fx  the area's minimum x in world units
 * @param fz  the area's minimum y (the tree's second axis) in world units
 * @param fsize  the area's width in world units
 */
void cQuadTree::setData(int leafKey, int leafData, float fx, float fz, float fsize)
{
    int x = (int)((fx - m_offsetX) * *(float*)this);
    int z = (int)((fz - m_offsetY) * *(float*)this);
    fsize = fsize * *(float*)this;
    if ((unsigned int)x > 0x7FFF || (unsigned int)z > 0x7FFF) {
        return;
    }
    int size = 0x8000 / (int)fsize;
    setNodeData(&m_nodes[m_root], x << 1, z << 1, size, leafKey, leafData);
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", func_002C1A00);
#ifdef SKIP_ASM
/**
 * Stores a key and data in the square of the tree that @p x and @p y lead to: splits the leaves on the way down, and
 * on the way back up makes four equal leaves one again.
 *
 * @param node  the node to go down from
 * @param x  the position in it: the top bit picks the half, the others lead on down
 * @param y
 * @param size  how many of the wanted squares fit along the node's side (1: it is the one)
 * @param key  the leaf key
 * @param data  the leaf data pointer
 */
void cQuadTree::setNodeData(tQuadTreeNode* node, unsigned short x, unsigned short y, int size, int key, int data)
{
    unsigned short nodeId = getNodeId_17D0(this, node);
    if (size >= 2) {
        int nodeOffset = nodeId * sizeof(tQuadTreeNode);
        int childX, childY, childSize;
        int halfX = x >> 15;
        int halfY = y >> 15;
        childX = x << 1;
        childY = y << 1;
        childSize = size >> 1;
        if (!node->isBranch()) {
            unsigned short children[4];
            int oldKey = node->m_leaf.m_key;
            int oldData = (int)node->m_leaf.m_data;
            children[0] = getFreeNode();
            children[1] = getFreeNode();
            children[2] = getFreeNode();
            children[3] = getFreeNode();
            node = (tQuadTreeNode*)((char*)m_nodes + nodeOffset);   // getFreeNode may have moved the nodes
            tQuadTreeNode_setSubNodes(node->m_sub.m_children, children[0], children[1], children[2], children[3]);
            for (int i = 0; i < 4; i++)
                m_nodes[node->getChild(i)].setLeafNode(oldKey, oldData);
        }
        setNodeData(&m_nodes[node->getChild(halfX << 1 | halfY)], childX, childY, childSize, key, data);
        node = (tQuadTreeNode*)((char*)m_nodes + nodeOffset);
    } else {
        if (node->isBranch())
            setFreeNodes(node->getChild(0), node->getChild(1), node->getChild(2), node->getChild(3));
        node->setLeafNode(key, data);
    }
    if (node->isBranch()) {
        if (m_nodes[node->getChild(0)].m_leaf == m_nodes[node->getChild(1)].m_leaf
            && m_nodes[node->getChild(0)].m_leaf == m_nodes[node->getChild(2)].m_leaf
            && m_nodes[node->getChild(0)].m_leaf == m_nodes[node->getChild(3)].m_leaf) {
            setFreeNodes(node->getChild(0), node->getChild(1), node->getChild(2), node->getChild(3));
            node->setLeafNode(key, data);
        }
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", cQuadTree_getLeaf);
#ifdef SKIP_ASM
/**
 * Returns the leaf covering a world position: m_defaultNode (+0x18) outside the grid, else the leaf found from
 * m_root.
 *
 * The position becomes 15-bit grid coordinates ((p - offset) * m_scale); each branch level (bit 0 of the node's first
 * short set) takes the child picked by the next x and z bits. The final `return 0` for a branch node cannot be
 * reached.
 *
 * @param fx  the world x (On Tour x)
 * @param fz  the world z (On Tour y)
 * @return the leaf node (On Tour const tQuadTreeLeafNode*)
 */
void* cQuadTree::getLeaf(float fx, float fz)
{
    int x = (int)((fx - m_offsetX) * *(float*)this);
    int z = (int)((fz - m_offsetY) * *(float*)this);
    if ((unsigned int)x > 0x7FFF || (unsigned int)z > 0x7FFF) {
        return &m_defaultNode;
    }
    unsigned short ux = x << 1;
    unsigned short uz = z << 1;
    tQuadTreeNode* nodes = m_nodes;
    tQuadTreeNode* node = &nodes[m_root];
    while (node->m_sub.m_children[0] & 1) {
        int idx = ((ux >> 15) << 1) | (uz >> 15);
        ux <<= 1;
        uz <<= 1;
        node = &nodes[node->m_sub.m_children[idx] >> 1];
    }
    if (node->m_sub.m_children[0] & 1) {
        return 0;
    }
    return node;
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", exportTree__9cQuadTreePPcPiPvPFPvf_fPFiPv_iPFUsPv_Us);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern "C" void exportNode__9cQuadTreeP13tQuadTreeNodePiT2T1(cQuadTree* self, tQuadTreeNode* out, int* count, int* map, tQuadTreeNode* node);

/**
 * Writes a quad tree into a new flat buffer ("QuadTreeOutputBuffer"), remapping node links and converting
 * byte order.
 *
 * Probably an editor or tool export. The output is pre-filled with 0xDEADBEEF; the "QuadTreeRemapTable" it
 * allocates is never freed.
 *
 * @param out  receives the new buffer (On Tour char*& buffer)
 * @param size  receives the buffer size in bytes
 * @param ctx  passed to the converters (On Tour bool isBigEndian)
 * @param fixFloat  float converter (On Tour convertFloat)
 * @param fixInt  int converter (On Tour convertInt)
 * @param fixShort  unsigned short converter
 */
void cQuadTree::exportTree(char** out, int* size, void* ctx, float (*fixFloat)(void*, float), int (*fixInt)(int,
                           void*), unsigned short (*fixShort)(unsigned short, void*))
{
    int i;
    *size = m_numUsedNodes * 8 + 40;
    int* map = new ("QuadTreeRemapTable", 0, 0) int[m_numNodes];
    for (i = 0; i < m_numNodes; i++)
        map[i] = -1;
    *out = new ("QuadTreeOutputBuffer", 0, 0) char[*size];
    memset(*out, 0xDEADBEEF, *size);
    // ORIGINAL-PTR: the buffer is the streamed tree record (the 0x28-byte object followed by its nodes, which
    // cQuadTree::resolve finds at this + 0x28), and On Tour's exportTree converts with int (*convertInt)(), so the
    // leaf data pointers (void* m_data in On Tour) go through it as ints.
    cQuadTree* header = (cQuadTree*)*out;
    *header = *this;
    int cnt = 0;
    tQuadTreeNode* nodeData = (tQuadTreeNode*)(header + 1);
    this->exportNode(nodeData, &cnt, map, &m_nodes[m_root]);
    for (i = 0; i < cnt; i++, nodeData++) {
        unsigned short* children = nodeData->m_sub.m_children;
        if (children[0] & 1) {
            tQuadTreeNode_setSubNodes(children, map[children[0] >> 1], map[children[1] >> 1], map[children[2] >> 1],
                                      map[children[3] >> 1]);
            children[0] = fixShort(children[0], ctx);
            children[1] = fixShort(children[1], ctx);
            children[2] = fixShort(children[2], ctx);
            children[3] = fixShort(children[3], ctx);
        } else {
            nodeData->m_leaf.m_data = (void*)fixInt((int)nodeData->m_leaf.m_data, ctx);
            nodeData->m_leaf.m_key = fixInt(nodeData->m_leaf.m_key, ctx);
        }
    }
    header->m_numNodes = 0;
    header->m_freeNodes = 0;
    header->m_defaultNode.m_key = fixInt((int)m_defaultNode.m_key, ctx);
    header->m_defaultNode.m_data = (void*)fixInt((int)m_defaultNode.m_data, ctx);
    header->m_scale = fixFloat(ctx, header->m_scale);
    header->m_offsetX = fixFloat(ctx, header->m_offsetX);
    header->m_offsetY = fixFloat(ctx, header->m_offsetY);
    header->m_numUsedNodes = fixInt(header->m_numUsedNodes, ctx);
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", exportNode__9cQuadTreeP13tQuadTreeNodePiT2T1);
#ifdef SKIP_ASM
/**
 * Copies a node and, for a branch, its four subtrees depth first into an export list, recording each node's new
 * index.
 *
 * out[*count] gets the node's two words, map[the node's index in m_nodes] gets *count, and *count grows by one per
 * node.
 *
 * @param out  the export node list (On Tour filenodelist)
 * @param count  in/out: nodes exported so far (On Tour int& numexportednodes)
 * @param map  the old-to-new index table (On Tour remaptable)
 * @param node  the node to export
 */
// PORT: node index computed from pointers cast to unsigned int
void cQuadTree::exportNode(tQuadTreeNode* out, int* count, int* map, tQuadTreeNode* node)
{
    int i;
    unsigned short* childPtr;
    out[*count].m_leaf.m_key = node->m_leaf.m_key;
    out[*count].m_leaf.m_data = node->m_leaf.m_data;
    map[(unsigned short)(((unsigned int)node - (unsigned int)m_nodes) >> 3)] = (*count)++;
    if (node->m_sub.m_children[0] & 1) {
        childPtr = node->m_sub.m_children;
        for (i = 0; i < 4; i++) {
            exportNode(out, count, map, &m_nodes[*childPtr++ >> 1]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/quadtree", calcUsedNodes__9cQuadTreePUs);
#ifdef SKIP_ASM
/**
 * Counts the nodes in a subtree: 1 for @p node plus, for a branch, its four children's counts.
 *
 * A null @p node also counts 1.
 *
 * @param node  the subtree's root
 * @return the node count
 */
int cQuadTree::calcUsedNodes(unsigned short *node)
{
    int count = 1;
    if (node != 0) {
        if (*node & 1) {
            unsigned short *childPtr = node;
            int i = 3;
            do {
                unsigned short childRef = *childPtr;
                childPtr += 1;
                i -= 1;
                count += calcUsedNodes(&m_nodes[childRef >> 1].m_sub.m_children[0]);
            } while (i >= 0);
        }
    }
    return count;
}
#endif
