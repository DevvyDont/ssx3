extern unsigned short cQuadTree_getFreeNode_1A00(void* self) __asm__("cQuadTree_getFreeNode");
extern "C" void func_002C16A8(void* node, int a, int b) __asm__("tQuadTreeNode_setLeafNode");
// Defined in the unit when this draft was scored (now cQuadTree_setFreeNodes).
extern "C" void func_002C18E8(char *self, unsigned short a, unsigned short b, unsigned short c, unsigned short d) __asm__("cQuadTree_setFreeNodes");
extern "C" void func_002C16B8(unsigned short* p, unsigned short a, unsigned short b, unsigned short c, unsigned short d) __asm__("tQuadTreeNode_setSubNodes");

struct sQTNode_2C1A00 {
    int b;      // 0x0
    int a;      // 0x4
};

static inline int QTNodeEqual_2C1A00(sQTNode_2C1A00* nodes, int i, int j)
{
    if (nodes[i].a != nodes[j].a) {
        return 0;
    }
    return nodes[i].b == nodes[j].b;
}

extern "C" void func_002C1A00_impl(char* self, unsigned short* node, unsigned short x, unsigned short y, int size, int a, int b) __asm__("func_002C1A00");
extern "C" void func_002C1A00_impl(char* self, unsigned short* node, unsigned short x, unsigned short y, int size, int a, int b)
{
    unsigned short idx = (unsigned int)((char*)node - *(char**)(self + 0x20)) >> 3;
    sQTNode_2C1A00* nodes;

    if (size >= 2) {
        int off = idx * sizeof(sQTNode_2C1A00);
        int x2;
        int y2;
        int half;
        int xb;
        int yb;

        xb = x >> 15;
        yb = y >> 15;
        x2 = x << 1;
        y2 = y << 1;
        half = size >> 1;

        if ((node[0] & 1) == 0) {
            unsigned short kids[4];
            int olda = ((sQTNode_2C1A00*)node)->a;
            int oldb = ((sQTNode_2C1A00*)node)->b;
            int i;

            kids[0] = cQuadTree_getFreeNode_1A00(self);
            kids[1] = cQuadTree_getFreeNode_1A00(self);
            kids[2] = cQuadTree_getFreeNode_1A00(self);
            kids[3] = cQuadTree_getFreeNode_1A00(self);
            node = (unsigned short*)(*(char**)(self + 0x20) + off);
            func_002C16B8(node, kids[0], kids[1], kids[2], kids[3]);
            for (i = 0; i < 4; i++) {
                func_002C16A8(&(*(sQTNode_2C1A00**)(self + 0x20))[node[i] >> 1], olda, oldb);
            }
        }
        func_002C1A00(self, (unsigned short*)&(*(sQTNode_2C1A00**)(self + 0x20))[*(unsigned short*)((char*)node + (((xb << 1) | yb) << 1)) >> 1],
                      x2, y2, half, a, b);
        node = (unsigned short*)(*(char**)(self + 0x20) + off);
    } else {
        if (node[0] & 1) {
            func_002C18E8(self, node[0] >> 1, node[1] >> 1, node[2] >> 1, node[3] >> 1);
        }
        func_002C16A8(node, a, b);
    }
    if (node[0] & 1) {
        nodes = *(sQTNode_2C1A00**)(self + 0x20);
        int c0 = node[0] >> 1;
        int c1 = node[1] >> 1;
        if (!QTNodeEqual_2C1A00(nodes, c0, c1)) {
            return;
        }
        int c2 = node[2] >> 1;
        if (!QTNodeEqual_2C1A00(nodes, c0, c2)) {
            return;
        }
        int c3 = node[3] >> 1;
        if (QTNodeEqual_2C1A00(nodes, c0, c3)) {
            func_002C18E8(self, c0, c1, c2, c3);
            func_002C16A8(node, a, b);
        }
    }
}
