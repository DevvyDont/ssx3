#include "common.h"
#include "vu0.h"
#include "world/world.h"
#include "worldpainter/quadtree.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "ai/rider.h"
#include "sound/bankmanager.h"
#include "replay/frameptr.h"
#include "sound/ssxaudio.h"
#include "worldpainter/worldpainterquery.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterlayer.h"
#include "sound/songinstance.h"    // cMusicSys::MUSIC_SetDelay calls cSongInstance::ApplyDelay
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "render/graphicsman.h"
#include "bx/bxstring.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"
#include "ealib/refpack.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterLayer_resolve);
#ifdef SKIP_ASM
/**
 * Relocates a loaded world-painter layer in place: turns its file offsets into pointers.
 *
 * m_iQuadTreeOffset becomes m_pQuadTree (this + offset), which cQuadTree_resolve then resolves; m_iRegionOffset becomes
 * the region array pointer; each of the m_iNumRegions regions' m_iDataOffset becomes m_pData (this + offset), or 0
 * when the offset is tWPRegion::kNoOffset (-1).
 */
void cWorldPainterLayer::resolve()
{
    // ORIGINAL-PTR: a loaded file blob: the layer's quad tree, region table and region data sit at byte offsets from
    // the layer ([P] "m_iQuadTreeOffset >= 0", "m_iRegionOffset >= 0")
    m_pQuadTree = (cQuadTree*)((char*)this + m_iQuadTreeOffset);
    m_pQuadTree->resolve();
    m_pRegions = (tWPRegion*)((char*)this + m_iRegionOffset);
    tWPRegion* region = m_pRegions;
    int i;
    for (i = 0; i < m_iNumRegions; i++, region++) {
        int off = region->m_iDataOffset;
        if (off != tWPRegion::kNoOffset) {
            region->m_pData = (const tWPData*)((char*)this + off);
        } else {
            region->m_pData = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterLayer_getQuadTreeContents);
#ifdef SKIP_ASM
/**
 * Returns the contents word of the quad-tree leaf at a position in a world-painter layer.
 *
 * Calls cQuadTree_getLeaf on the layer's quad tree. Returns the leaf's second word, the region index
 * cWorldPainterQuery_lookupRegion uses (kNoRegion, -1, for none).
 *
 * @param fx  the position's x
 * @param fz  the position's z
 * @return the leaf's contents (a region index, or kNoRegion)
 */
int cWorldPainterLayer::getQuadTreeContents(float fx, float fz) const
{
    return ((tQuadTreeLeafNode*)m_pQuadTree->getLeaf(fx, fz))->m_key;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", func_002BAFB0);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Zeroed 8-byte header placed before the key table.
struct sPair_AFB0 {
    int a;
    int b;

    sPair_AFB0()
    {
        b = 0;
        a = 0;
    }
};

extern sPair_AFB0 kNullNameField_worldpainterlayer;
WPR_DECLARE(worldpainterlayer)

/**
 * Constructs a static table of fourteen 8-byte keys (kWPR_*) and zeroes its header kNullNameField_worldpainterlayer.
 *
 * Runs only when @p initialize is set and @p priority is DEFAULT_INIT_PRIORITY. Key n (0-13) gets n in its low byte and
 * n << 8 in the rest of its first word. func_002BB0E0 calls it from the constructor table.
 *
 * @param initialize  nonzero to construct (0 would be destruction; nothing is done then)
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
// Static initializer (initialize, priority) for the key table.
extern "C" void func_002BAFB0(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        new (&kNullNameField_worldpainterlayer) sPair_AFB0();
        WPR_CONSTRUCT(worldpainterlayer);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("bx/seg_1BA100", func_002BB0E0);
#ifdef SKIP_ASM
extern "C" void func_002BAFB0(int, int);

/**
 * Runs func_002BAFB0(1, 0xFFFF): the global constructor entry listed in the constructor table at 0x43CE88.
 */
extern "C" void func_002BB0E0(void) {
    func_002BAFB0(1, 0xFFFF);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPNameField_operatorNotEqual);
#ifdef SKIP_ASM
/**
 * Returns whether two world-painter name fields differ: 1 when either of the two words of m_nameId differs.
 *
 * @param rhs  the name field to compare with
 * @return 1 when they differ, else 0
 */
int tWPNameField::operatorNotEqual(tWPNameField* rhs)
{
    int var_6;

    var_6 = 0;
    if (((m_nameId[0]) != (rhs->m_nameId[0])) || ((m_nameId[1]) != (rhs->m_nameId[1]))) {
        var_6 = 1;
    }
    return var_6;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", __16cWorldPainterMan);
#ifdef SKIP_ASM
/**
 * Constructs the world painter manager: clears the word at +0x4.
 */
cWorldPainterMan::cWorldPainterMan()
{
    m_pCache = 0;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", _$_16cWorldPainterMan);
#ifdef SKIP_ASM
/**
 * Destroys the world-painter manager: destroys and frees its section cache.
 *
 * delete[] runs each section's destructor (flags 0) on m_pCache, last first, using the new[] count cookie 0x10 bytes
 * before the array, then frees the block with cMemMan_free.
 */
cWorldPainterMan::~cWorldPainterMan()
{
    delete[] m_pCache;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterMan_init);
#ifdef SKIP_ASM
/**
 * Sizes the section cache for a world: frees any old array and allocates @p n fresh sections.
 *
 * Destroys and frees the old m_pCache as the destructor does, stores @p n in m_uiNumSections and allocates n * 12 +
 * 0x10 bytes tagged "cWorldPainterMan" (count cookie in the first word), constructing each 12-byte section.
 *
 * @param n  the number of sections (On Tour iNumSections)
 */
// Reallocates the 12-byte element array (delete[] then new[] with a count cookie).
void cWorldPainterMan::init(int n)
{
    delete[] m_pCache;
    m_uiNumSections = (unsigned int)n;
    cWorldPainterSection*& cache = m_pCache;
    cache = new ("cWorldPainterMan", 0x20000000, 0) cWorldPainterSection[n];
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterMan_update);
#ifdef SKIP_ASM
extern "C" void cWorldPainterSection_update(cWorldPainterSection*);
/**
 * Updates every world-painter section: calls cWorldPainterSection_update on each of the m_uiNumSections entries of m_pCache.
 */
void cWorldPainterMan::update()
{
    unsigned i;
    for (i = 0; i < *(unsigned*)this; i++) {
        m_pCache[i].update();
    }
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterMan_load);
#ifdef SKIP_ASM
/**
 * Starts loading a section's world-painter file: m_pCache[@p sectionId].load(@p fileName) via cWorldPainterSection_load.
 *
 * @param sectionId  the section index into m_pCache (12-byte cWorldPainterSection entries)
 * @param fileName  the file name (a cBXString, passed through to cWorldPainterSection_load)
 */
void cWorldPainterMan::load(unsigned int sectionId, const cBXString& fileName)
{
    m_pCache[sectionId].load(fileName);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterMan_load1);
#ifdef SKIP_ASM
extern "C" void cWorldPainterSection_load1(cWorldPainterSection* section, int sectionId, tWPHeader* wpData);
/**
 * Installs already-loaded world-painter data for a section: m_pCache[@p sectionId] gets it through cWorldPainterSection_load1.
 *
 * @param sectionId  the section index into m_pCache
 * @param wpData  the section's world-painter data (a tWPHeader), kept in place (streamed)
 */
void cWorldPainterMan::load1(unsigned int sectionId, tWPHeader* wpData)
{
    m_pCache[sectionId].load1(sectionId, wpData);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterSection_cWorldPainterSection);
#ifdef SKIP_ASM
/**
 * Constructs a world-painter section: m_pWPHeader 0, m_iAsyncHandle -1, m_iState (kWPSection_Unloaded) and m_iStreamed
 * 0.
 */
cWorldPainterSection::cWorldPainterSection()
{
    m_pWPHeader = 0;
    m_iAsyncHandle = -1;
    m_iState = kWPSection_Unloaded;
    m_iStreamed = 0;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", _$_20cWorldPainterSection);
#ifdef SKIP_ASM
/**
 * Destroys a world-painter section: frees m_pWPHeader unless it is null or streamed data (m_iStreamed set).
 */
cWorldPainterSection::~cWorldPainterSection()
{
    void* wpHeader = m_pWPHeader;
    if (wpHeader != 0) {
        if (m_iStreamed == 0) {
            cMemMan_free(wpHeader);
        }
    }
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterSection_update);
#ifdef SKIP_ASM
extern "C" void unpack_B3F0(void* src, void* dst) __asm__("unpack");
/**
 * Finishes a section's file load once its async read completes (m_iState kWPSection_Loading).
 *
 * When ASYNCFILE_getstatus on m_iAsyncHandle returns 1 (the same value), releases the read (ASYNCFILE_release gives its
 * data and size) and, for a non-empty read, allocates m_pWPHeader with operator new (tag "WPFile", str_WPFile):
 * decompressed with unpack when unpacksizez reports a packed size, otherwise copied with MEM_copy; the read buffer is
 * then freed (MEM_free). Sets m_iState to 2 (kWPSection_Loaded) either way, so a failed read leaves m_pWPHeader 0.
 *
 */
void cWorldPainterSection::update()
{
    short st = m_iState;
    if (st == kWPSection_Loading && ASYNCFILE_getstatus(m_iAsyncHandle) == st) {
        void* packData = 0;
        int packSize = 0;
        ASYNCFILE_release(m_iAsyncHandle, (int*)(&packData), &packSize);
        if (packData != 0) {
            if (packSize > 0) {
                int unpackedSize = unpacksizez((unsigned char*)packData);
                if (unpackedSize > 0) {
                    void* header = operator_new(unpackedSize, "WPFile", 0x20000000, 0);
                    m_pWPHeader = (tWPHeader*)header;
                    unpack_B3F0(packData, header);
                } else {
                    void* header = operator_new(packSize, "WPFile", 0x20000000, 0);
                    m_pWPHeader = (tWPHeader*)header;
                    MEM_copy(header, packData, packSize);
                }
                MEM_free(packData);
            }
        }
        m_iState = 2;
    }
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterSection_load);
#ifdef SKIP_ASM
extern "C" int ASYNCFILE_load_B4D8(const char*, int) __asm__("ASYNCFILE_load");
/**
 * Starts an asynchronous load of a section's world-painter file.
 *
 * Clears m_iStreamed, builds the path str_bar_d + the name (cBXString_operatorPlus2), appends str_swp (".swp", cBXString_operatorPlus1)
 * and opens it with ASYNCFILE_load; the handle goes to m_iAsyncHandle. m_iState becomes 1 (loading, finished by
 * cWorldPainterSection_update) for a positive handle, else 2 (kWPSection_Loaded, with no data).
 *
 * @param fileName  the file name (a cBXString)
 */
void cWorldPainterSection::load(const cBXString& fileName)
{
    m_iStreamed = 0;
    m_iAsyncHandle = ASYNCFILE_load_B4D8(("|" + fileName + ".swp").Str, 0);
    int n = m_iAsyncHandle;
    m_iState = n <= 0 ? 2 : 1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterSection_load1);
#ifdef SKIP_ASM
extern "C" void cWorldPainterSection_resolve(cWorldPainterSection*);

/**
 * Installs already-loaded data in a section and resolves it.
 *
 * Sets m_iStreamed (the section does not own the data), m_iState to 2 (kWPSection_Loaded) and m_pWPHeader to
 * @p wpData, then relocates it with cWorldPainterSection_resolve. @p sectionId is not used.
 *
 * @param sectionId  the section index (unused)
 * @param wpData  the world-painter data (a tWPHeader)
 */
void cWorldPainterSection::load1(unsigned int sectionId, tWPHeader* wpData)
{
    m_iStreamed = 1;
    m_iState = 2;
    m_pWPHeader = wpData;
    resolve();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterSection_unload);
#ifdef SKIP_ASM
/**
 * Unloads a section: frees m_pWPHeader with cMemMan_free unless m_iStreamed is set, clears it, and sets m_iState to 0.
 *
 */
void cWorldPainterSection::unload()
{
    tWPHeader* header;

    header = m_pWPHeader;
    if (header != 0) {
        if ((m_iStreamed) == 0) {
            cMemMan_free(header);
        }
        m_pWPHeader = 0;
    }
    m_iState = 0;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterSection_resolve);
#ifdef SKIP_ASM
extern "C" void cWorldPainterLayer_resolve_B5F0(int p) __asm__("cWorldPainterLayer_resolve");

struct sReloc_B5F0 {
    int magic;          // 0x0 (0x10 once relocated)
    int count;          // 0x4
    int offs[1];        // 0x8
};


/**
 * Relocates a section's loaded data and marks it resolved.
 *
 * A header whose version word is not tWPHeader::kVersion is dropped (freed with cMemMan_free unless m_iStreamed). For a
 * valid header, each of its layer slots becomes header + offset and is resolved with cWorldPainterLayer_resolve, or
 * becomes 0 when the offset is tWPRegion::kNoOffset. m_iState is set to kWPSection_Resolved in every case, even with
 * no data.
 *
 * @param vself  the section
 */
// Relocates the loaded block's offset table (dropping it if it has the wrong magic) and marks it ready.
void cWorldPainterSection::resolve()
{
    cWorldPainterSection* self = this;
    if (((sReloc_B5F0*)self->m_pWPHeader) == 0) {
        self->m_iState = kWPSection_Resolved;
        return;
    }
    {
        if (((sReloc_B5F0*)self->m_pWPHeader)->magic != tWPHeader::kVersion) {
            if (self->m_iStreamed == 0) {
                cMemMan_free(((sReloc_B5F0*)self->m_pWPHeader));
            }
            self->m_pWPHeader = 0;
        }
        if (((sReloc_B5F0*)self->m_pWPHeader) != 0) {
            int* layerPtr = ((sReloc_B5F0*)self->m_pWPHeader)->offs;
            for (int i = 0; i < ((sReloc_B5F0*)self->m_pWPHeader)->count; i++, layerPtr++) {
                if (*layerPtr == tWPRegion::kNoOffset) {
                    *layerPtr = 0;
                } else {
                    *layerPtr = (int)((sReloc_B5F0*)self->m_pWPHeader) + *layerPtr;
                    cWorldPainterLayer_resolve_B5F0(*layerPtr);
                }
            }
        }
    }
    self->m_iState = kWPSection_Resolved;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterManRender);
#ifdef SKIP_ASM
extern "C" void cWorldPainterMan_render(cWorldPainterMan* man, void* world);

/**
 * Draws the world painter debug overlay of the current world.
 *
 * Calls cWorldPainterMan_render (cWorldPainterMan::render) on the painter manager stored at +0x8 of SSXApp->Game->World.
 */
extern "C" void cWorldPainterManRender(void) {
    cWorld* temp_5;

    temp_5 = (cWorld*)((void*)SSXApp->Game->World);
    cWorldPainterMan_render(temp_5->m_pWorldPainterMan, temp_5);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterMan_render);
#ifdef SKIP_ASM
// cWorldPainterMan::render() (On Tour name and locals): draws the active painter layer's quad tree.
#define MIN_B6E0(a, b) ((a) < (b) ? (a) : (b))
#define MAX_B6E0(a, b) ((a) > (b) ? (a) : (b))
struct tBxVertex_B6E0 {
    tBxVertex_B6E0() {}
    float x, y, z, w;
    int r, g, b, a;
    int pad[4];
};
// t4Vector with On Tour's t4vect accessors (x() ... w() return float&); the ctor stores through them.
struct t4Vector_B6E0 { float m_x, m_y, m_z, m_w;
    float& x() { return m_x; } float& y() { return m_y; } float& z() { return m_z; } float& w() { return m_w; }
    t4Vector_B6E0() {}
    t4Vector_B6E0(float ix, float iy, float iz, float iw) { x() = ix; y() = iy; z() = iz; w() = iw; } } __attribute__((aligned(16)));
struct cQuadTree_B6E0 { float scale; float minx; float miny; char pad0C[8]; unsigned short root; char pad16[10]; char* nodes; };
struct tWPLayer_B6E0 { cQuadTree_B6E0* tree; };
struct tWPHeader_B6E0 { int pad0; int numLayers; tWPLayer_B6E0* layers[1]; };
struct cWorldPainterSection_B6E0 { int pad0; int pad4; tWPHeader_B6E0* m_pWPHeader; };
struct cWorldPainterMan_B6E0 { unsigned int m_uiNumSections; cWorldPainterSection_B6E0* m_pCache; };

static inline int layerId_B6E0() { return cVisualEffectsTest::m_LayerId; }
// cWorldPainterMan::render(cQuadTree*, const tQuadTreeNode*, tBxVertex*, t4Vector&, t4Vector&)
extern "C" void cWorldPainterMan_render1_B6E0(cWorldPainterMan_B6E0*, cQuadTree_B6E0*, char*, tBxVertex_B6E0*, t4Vector_B6E0*, t4Vector_B6E0*) __asm__("cWorldPainterMan_render1");

extern "C" void cWorldPainterMan_render_impl(cWorldPainterMan_B6E0* self) __asm__("cWorldPainterMan_render");
/**
 * Debug-draws the quad tree of the current section's selected world-painter layer.
 *
 * Only while cVisualEffectsTest::m_Enable is set. Takes m_pCache[cWorldPainterMan::m_iCurrSection] and its layer
 * cVisualEffectsTest::m_LayerId (clamped to the header's layer count). If that layer has a quad tree, pushes a default
 * draw state on cGraphicsMan_TheGraphicsMan, fills five green opaque vertices, builds the tree's corner rectangle
 * (min = the tree's min x/y; max = min + 32768 / scale, all truncated to whole numbers) and walks the tree from its
 * root with cWorldPainterMan_render1, then pops the draw state.
 */
extern "C" void cWorldPainterMan_render_impl(cWorldPainterMan_B6E0* self) {
    if (cVisualEffectsTest::m_Enable) {
        cWorldPainterSection_B6E0* section = &self->m_pCache[cWorldPainterMan::m_iCurrSection];
        if (section) {
            tWPLayer_B6E0** layers = section->m_pWPHeader->layers;
            if (layers) {
                tWPLayer_B6E0* layer = layers[MIN_B6E0(MAX_B6E0(layerId_B6E0(), 0), section->m_pWPHeader->numLayers - 1)];
                if (layer) {
                    cQuadTree_B6E0* tree = layer->tree;
                    if (tree) {
                        cPS2GraphicsMan* gm = cGraphicsMan_TheGraphicsMan;
                        // PushDrawState + SetDefaultDrawState
                        (gm->m_pCurrentDrawState)[1] = (gm->m_pCurrentDrawState)[0];
                        (gm->m_pCurrentDrawState)++;
                        *(gm->m_pCurrentDrawState) = sDrawState::s_defaultDrawState;
                        tBxVertex_B6E0 quadVerts[5];
                        tBxVertex_B6E0* quadVert;
                        int i;
                        for (i = 0; i < 5; i++) {
                            quadVert = &quadVerts[i];
                            quadVert->a = 255;
                            quadVert->r = 0;
                            quadVert->g = 255;
                            quadVert->b = 0;
                            quadVert->z = 1.0f;
                            quadVert->w = 0;
                            quadVert->x = 0;
                            quadVert->y = 0;
                        }
                        t4Vector_B6E0 mincorner((float)(int)tree->minx, (float)(int)tree->miny, 0.0f, 1.0f);
                        t4Vector_B6E0 maxcorner((float)(int)(32768.0f / tree->scale + tree->minx),
                                                (float)(int)(32768.0f / tree->scale + tree->miny), 0.0f, 1.0f);
                        cWorldPainterMan_render1_B6E0(self, tree, tree->nodes + tree->root * 8, quadVerts, &mincorner, &maxcorner);
                        (gm->m_pCurrentDrawState)--;  // PopDrawState
                    }
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", cWorldPainterMan_render1);
#ifdef SKIP_ASM
/**
 * Draws a world-painter quad tree recursively: each leaf's rectangle as a five-point outline.
 *
 * An inner node (bit 0 of its first child word set) splits the rectangle (@p lo, @p hi) at its midpoint and recurses
 * into its four children (child index = word >> 1): lower-left (lo, mid), the left/top quarter, the bottom/right
 * quarter and upper-right (mid, hi). A leaf writes the rectangle's four corners plus the first again into @p verts at the
 * height (z) of the first AI rider's position (SSXApp->Game->AI; cBeing::getPosition, virtual slot 5 of its cBeing
 * base at +0x6C0), and submits the five vertices through virtual slot 73 of cGraphicsMan_TheGraphicsMan.
 *
 * @param ctx  the world-painter manager (passed down, otherwise unused)
 * @param tree  the quad tree (its node array m_nodes)
 * @param node  the node to draw
 * @param verts  the five-vertex scratch array (positions at +0x20 of each vertex)
 * @param lo  the rectangle's minimum corner
 * @param hi  the rectangle's maximum corner
 */
// Walks a quadtree: inner nodes split the rect (lo, hi) at its midpoint into four children;
// leaves submit the rect's outline as a 5-vertex strip at the camera's height.
void cWorldPainterMan::render1(cQuadTree* tree, const tQuadTreeNode* node, tBxVertex* verts, t4Vector& lo, t4Vector& hi)
{
    if (node->m_bits.m_flags[0] & 1) {
        t4Vector mid = Vec4Div(Vec4Add(lo, hi), 2.0f);
        t4Vector leftEdgeMid;
        leftEdgeMid.x = lo.x;
        leftEdgeMid.y = mid.y;
        leftEdgeMid.z = 0.0f;
        leftEdgeMid.w = 1.0f;
        t4Vector rightEdgeMid;
        rightEdgeMid.x = hi.x;
        rightEdgeMid.y = mid.y;
        rightEdgeMid.z = 0.0f;
        rightEdgeMid.w = 1.0f;
        t4Vector bottomEdgeMid;
        bottomEdgeMid.x = mid.x;
        bottomEdgeMid.y = lo.y;
        bottomEdgeMid.z = 0.0f;
        bottomEdgeMid.w = 1.0f;
        t4Vector topEdgeMid;
        topEdgeMid.x = mid.x;
        topEdgeMid.y = hi.y;
        topEdgeMid.z = 0.0f;
        topEdgeMid.w = 1.0f;
        render1(tree, (tree->m_nodes) + (node->m_sub.m_children[0] >> 1), verts, lo, mid);
        render1(tree, (tree->m_nodes) + (node->m_sub.m_children[1] >> 1), verts, leftEdgeMid,
                                 topEdgeMid);
        render1(tree, (tree->m_nodes) + (node->m_sub.m_children[2] >> 1), verts, bottomEdgeMid,
                                 rightEdgeMid);
        render1(tree, (tree->m_nodes) + (node->m_sub.m_children[3] >> 1), verts, mid, hi);
    } else {
        cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
        cRider& rider = *SSXApp->Game->AI->Players[0];
        cBeing& being = rider;
        t4Vector cam = *being.getPosition();
        t4Vector corner;
        corner.x = lo.x;
        corner.y = lo.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        (*(&verts[0].p)) = corner;
        corner.x = hi.x;
        corner.y = lo.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        (*(&verts[1].p)) = corner;
        corner.x = hi.x;
        corner.y = hi.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        (*(&verts[2].p)) = corner;
        corner.x = lo.x;
        corner.y = hi.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        (*(&verts[3].p)) = corner;
        corner.x = lo.x;
        corner.y = lo.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        (*(&verts[4].p)) = corner;
        ps2GraphicsMan->RenderLineStrip(5, verts, 0);
    }
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", func_002BBBF8);
#ifdef SKIP_ASM
/**
 * Returns its first argument and ignores the rest (a varargs stub, like a compiled-out debug print).
 *
 * @param first  the value returned
 * @return @p first
 */
extern "C" int func_002BBBF8(int first, ...) {
    return first;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", func_002BBC38);
#ifdef SKIP_ASM
extern tWPNameField kNullNameField_worldpainterman;
WPR_DECLARE(worldpainterman)

CFM_SAV_DECLARE(worldpainterman)

// The unit declares func_002BBC38 later as returning void*; bind this body by asm label.
extern "C" void func_002BBC38_impl(int initialize, int priority) __asm__("func_002BBC38");

/**
 * Constructs the world-painter manager unit's static constants (its static initializer).
 *
 * Runs only when @p initialize is set and @p priority is 0xFFFF. Zeroes the 8-byte name field at
 * kNullNameField_worldpainterman (On Tour has such per-unit copies of kNullNameField), builds the fourteen 8-byte
 * region-type keys kWPR_* with ids 0-13 (the kWPR_MusicTrigger..kWPR_Danger copies in On Tour's layout) and constructs
 * 56 float4 colour constants cfm_sav_* from literal values. func_002BC4E0 calls it from the constructor table.
 *
 * @param initialize  nonzero to construct (nothing is done for 0)
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_002BBC38_impl(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        kNullNameField_worldpainterman.m_nameId[1] = 0;
        kNullNameField_worldpainterman.m_nameId[0] = 0;
        WPR_CONSTRUCT(worldpainterman);
        CFM_SAV_CONSTRUCT(worldpainterman);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("bx/seg_1BA100", func_002BC4E0);
#ifdef SKIP_ASM
extern "C" void func_002BBC38(int, int);

/**
 * Runs func_002BBC38(1, 0xFFFF): a global constructor entry.
 */
extern "C" void func_002BC4E0(void) {
    func_002BBC38(1, 0xFFFF);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Type);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default Type, vtable slot 1 (tWPInGameData_MusicTrigger overrides it with tWPInGameData_MusicTrigger_Type).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::Type() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Value);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default Value, vtable slot 2 (tWPInGameData_MusicTrigger overrides it with tWPInGameData_MusicTrigger_Value).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::Value() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_MixPreset);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default MixPreset, vtable slot 3 (tWPInGameData_Mix overrides it with tWPInGameData_Mix_MixPreset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::MixPreset() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_BankID);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default BankID, vtable slot 4 (tWPInGameData_Ambience overrides it with tWPInGameData_Ambience_BankID).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::BankID() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SpeechID);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SpeechID, vtable slot 5 (tWPInGameData_Speech overrides it with tWPInGameData_Speech_SpeechID).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::SpeechID() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_DrawDistance);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default DrawDistance, vtable slot 6 (tWPInGameData_Camera overrides it with
 * tWPInGameData_Camera_DrawDistance).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::DrawDistance() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_FogDensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogDensity, vtable slot 7 (tWPInGameData_Fog overrides it with tWPInGameData_Fog_FogDensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogDensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_FogNear);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogNear, vtable slot 8 (tWPInGameData_Fog overrides it with tWPInGameData_Fog_FogNear).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogNear() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_FogFar);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogFar, vtable slot 9 (tWPInGameData_Fog overrides it with tWPInGameData_Fog_FogFar).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogFar() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_FogColourR);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogColourR, vtable slot 10 (tWPInGameData_Fog overrides it with tWPInGameData_Fog_FogColourR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogColourR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_FogColourG);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogColourG, vtable slot 11 (tWPInGameData_Fog overrides it with tWPInGameData_Fog_FogColourG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogColourG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_FogColourB);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogColourB, vtable slot 12 (tWPInGameData_Fog overrides it with tWPInGameData_Fog_FogColourB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogColourB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlowCutoff);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowCutoff, vtable slot 13 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow_LightGlowCutoff).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowCutoff() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlowCutoffScale);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowCutoffScale, vtable slot 14 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow_LightGlowCutoffScale).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowCutoffScale() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlowCopyIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowCopyIntensity, vtable slot 15 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow_LightGlowCopyIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowCopyIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlowSourceIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowSourceIntensity, vtable slot 16 (tWPInGameData_LightGlow overrides it
 * with tWPInGameData_LightGlow_LightGlowSourceIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowSourceIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlowFrameIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowFrameIntensity, vtable slot 17 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow_LightGlowFrameIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowFrameIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlowBlend2);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowBlend2, vtable slot 18 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow_LightGlowBlend2).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowBlend2() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlowBlend3);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowBlend3, vtable slot 19 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow_LightGlowBlend3).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowBlend3() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTintScaleR);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintScaleR, vtable slot 20 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint_ScreenTintScaleR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintScaleR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTintScaleG);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintScaleG, vtable slot 21 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint_ScreenTintScaleG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintScaleG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTintScaleB);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintScaleB, vtable slot 22 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint_ScreenTintScaleB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintScaleB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTintOffsetR);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintOffsetR, vtable slot 23 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint_ScreenTintOffsetR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintOffsetR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTintOffsetG);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintOffsetG, vtable slot 24 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint_ScreenTintOffsetG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintOffsetG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTintOffsetB);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintOffsetB, vtable slot 25 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint_ScreenTintOffsetB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintOffsetB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SkyBoxRotation);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SkyBoxRotation, vtable slot 26 (tWPInGameData_SkyBox overrides it with
 * tWPInGameData_SkyBox_SkyBoxRotation).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SkyBoxRotation() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SunPitchOffset);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunPitchOffset, vtable slot 27 (tWPInGameData_Sun overrides it with
 * tWPInGameData_Sun_SunPitchOffset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunPitchOffset() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SunYawOffset);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunYawOffset, vtable slot 28 (tWPInGameData_Sun overrides it with tWPInGameData_Sun_SunYawOffset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunYawOffset() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SunColorR);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunColorR, vtable slot 29 (tWPInGameData_Sun overrides it with tWPInGameData_Sun_SunColorR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunColorR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SunColorG);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunColorG, vtable slot 30 (tWPInGameData_Sun overrides it with tWPInGameData_Sun_SunColorG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunColorG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SunColorB);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunColorB, vtable slot 31 (tWPInGameData_Sun overrides it with tWPInGameData_Sun_SunColorB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunColorB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SunIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunIntensity, vtable slot 32 (tWPInGameData_Sun overrides it with tWPInGameData_Sun_SunIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SunType);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunType, vtable slot 33 (tWPInGameData_Sun overrides it with tWPInGameData_Sun_SunType).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::SunType() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LensIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LensIntensity, vtable slot 34 (tWPInGameData_Sun overrides it with tWPInGameData_Sun_LensIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LensIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SunRadius);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunRadius, vtable slot 35 (tWPInGameData_Sun overrides it with tWPInGameData_Sun_SunRadius).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunRadius() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowSparkleDensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowSparkleDensity, vtable slot 36 (tWPInGameData_Surface overrides it with
 * tWPInGameData_Surface_SnowSparkleDensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowSparkleDensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightIrradianceName);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightIrradianceName, vtable slot 37 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting_LightIrradianceName).
 *
 * @return a reference to address 0: the base holds no settings
 */
const tWPNameField& tWPInGameData::LightIrradianceName() const
{
    return tWPNoSetting<tWPNameField>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ShadowIrradianceName);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ShadowIrradianceName, vtable slot 38 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting_ShadowIrradianceName).
 *
 * @return a reference to address 0: the base holds no settings
 */
const tWPNameField& tWPInGameData::ShadowIrradianceName() const
{
    return tWPNoSetting<tWPNameField>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_TunnelIrradianceName);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default TunnelIrradianceName, vtable slot 39 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting_TunnelIrradianceName).
 *
 * @return a reference to address 0: the base holds no settings
 */
const tWPNameField& tWPInGameData::TunnelIrradianceName() const
{
    return tWPNoSetting<tWPNameField>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ObjectIrradianceName);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ObjectIrradianceName, vtable slot 40 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting_ObjectIrradianceName).
 *
 * @return a reference to address 0: the base holds no settings
 */
const tWPNameField& tWPInGameData::ObjectIrradianceName() const
{
    return tWPNoSetting<tWPNameField>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_AmbientLightIntensityOffset);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default AmbientLightIntensityOffset, vtable slot 41 (tWPInGameData_Lighting overrides it
 * with tWPInGameData_Lighting_AmbientLightIntensityOffset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::AmbientLightIntensityOffset() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_RimLightIntensityOffset);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default RimLightIntensityOffset, vtable slot 42 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting_RimLightIntensityOffset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::RimLightIntensityOffset() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowIntensity, vtable slot 43 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_FlakeSize);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FlakeSize, vtable slot 44 (tWPInGameData_Weather overrides it with tWPInGameData_Weather_FlakeSize).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FlakeSize() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_WindIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default WindIntensity, vtable slot 45 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_WindIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::WindIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_WindRotation);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default WindRotation, vtable slot 46 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_WindRotation).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::WindRotation() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_PlayerWindIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default PlayerWindIntensity, vtable slot 47 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_PlayerWindIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::PlayerWindIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Temperature);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default Temperature, vtable slot 48 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_Temperature).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::Temperature() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFlurries);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlurries, vtable slot 49 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFlurries).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlurries() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowGravityMultiplier);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowGravityMultiplier, vtable slot 50 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowGravityMultiplier).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowGravityMultiplier() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFluffItensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffItensity, vtable slot 51 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFluffItensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffItensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFluffWindIntensity);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffWindIntensity, vtable slot 52 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFluffWindIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffWindIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightningChance);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightningChance, vtable slot 53 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_LightningChance).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightningChance() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFlakeColourA);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlakeColourA, vtable slot 54 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFlakeColourA).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlakeColourA() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFlakeColourR);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlakeColourR, vtable slot 55 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFlakeColourR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlakeColourR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFlakeColourG);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlakeColourG, vtable slot 56 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFlakeColourG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlakeColourG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFlakeColourB);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlakeColourB, vtable slot 57 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFlakeColourB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlakeColourB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFluffColourA);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffColourA, vtable slot 58 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFluffColourA).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffColourA() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFluffColourR);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffColourR, vtable slot 59 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFluffColourR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffColourR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFluffColourG);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffColourG, vtable slot 60 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFluffColourG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffColourG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SnowFluffColourB);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffColourB, vtable slot 61 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather_SnowFluffColourB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffColourB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Level);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default Level, vtable slot 62 (tWPInGameData_Danger overrides it with tWPInGameData_Danger_Level).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::Level() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_PointRate);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default PointRate, vtable slot 63 (tWPInGameData_Danger overrides it with tWPInGameData_Danger_PointRate).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::PointRate() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_MusicTrigger_tWPInGameData_MusicTrigger);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_MusicTrigger: m_wpTravelDistance -99999.0f (no position yet), and m_Type, m_lastType,
 * m_Value and m_lastValue -1. Size 0x18 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag
 * "tWPIGD_MusicTrigger".
 */
tWPInGameData_MusicTrigger::tWPInGameData_MusicTrigger()
{
    m_wpTravelDistance = -99999.0f;
    m_lastType = -1;
    m_Type = -1;
    m_lastValue = -1;
    m_Value = -1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Mix_tWPInGameData_Mix);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Mix: m_wpTravelDistance -99999.0f (no position yet), and m_MixPreset and m_lastMixPreset
 * -1. Size 0x10 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag "tWPIGD_Mix".
 */
tWPInGameData_Mix::tWPInGameData_Mix()
{
    m_wpTravelDistance = -99999.0f;
    m_lastMixPreset = -1;
    m_MixPreset = -1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Ambience_tWPInGameData_Ambience);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Ambience: m_wpTravelDistance -99999.0f (no position yet), and m_BankID and m_lastBankID
 * -1. Size 0x10 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag "tWPIGD_Ambience".
 */
tWPInGameData_Ambience::tWPInGameData_Ambience()
{
    m_wpTravelDistance = -99999.0f;
    m_lastBankID = -1;
    m_BankID = -1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Speech_tWPInGameData_Speech);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Speech: m_wpTravelDistance -99999.0f (no position yet), and m_SpeechID and m_lastSpeechID
 * -1. Size 0x10 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag "tWPIGD_Speech".
 */
tWPInGameData_Speech::tWPInGameData_Speech()
{
    m_wpTravelDistance = -99999.0f;
    m_lastSpeechID = -1;
    m_SpeechID = -1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Camera_tWPInGameData_Camera);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Camera: m_wpTravelDistance -99999.0f (no position yet), and m_DrawDistance and
 * m_lastDrawDistance 30000.0f. Size 0x10 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag
 * "tWPIGD_Camera".
 */
tWPInGameData_Camera::tWPInGameData_Camera()
{
    m_lastDrawDistance = 30000.0f;
    m_wpTravelDistance = -99999.0f;
    m_DrawDistance = 30000.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Fog_tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Fog: m_wpTravelDistance -99999.0f (no position yet), and both the current and the last
 * values of m_FogDensity (0), m_FogNear (3000), m_FogFar (30000) and the fog colour (0.43, 0.55, 0.71). Size 0x38
 * bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag "tWPIGD_Fog".
 */
tWPInGameData_Fog::tWPInGameData_Fog()
{
    float zero = 0.0f;
    float fogNear = 3000.0f, fogFar = 30000.0f, fogRed = 0.43f, fogGreen = 0.55f, fogBlue = 0.71f;
    m_wpTravelDistance = -99999.0f;
    m_lastFogDensity = zero;
    m_lastFogNear = fogNear;
    m_lastFogFar = fogFar;
    m_lastFogColourR = fogRed;
    m_lastFogColourG = fogGreen;
    m_lastFogColourB = fogBlue;
    m_FogDensity = zero;
    m_FogNear = fogNear;
    m_FogFar = fogFar;
    m_FogColourR = fogRed;
    m_FogColourG = fogGreen;
    m_FogColourB = fogBlue;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlow_tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Constructs the blended light-glow values with their defaults.
 *
 * Stores -99999 in m_wpTravelDistance; sets the cutoff, cutoff scale, copy, source and frame intensities (and their
 * m_last copies) to 1, and m_LightGlowBlend2 / m_LightGlowBlend3 (and lasts) to 0.
 */
tWPInGameData_LightGlow::tWPInGameData_LightGlow()
{
    float one = 1.0f, zeroF = 0.0f;
    m_wpTravelDistance = -99999.0f;
    m_lastLightGlowCutoff = one;
    m_LightGlowCutoff = one;
    m_lastLightGlowCutoffScale = one;
    m_LightGlowCutoffScale = one;
    m_lastLightGlowCopyIntensity = one;
    m_LightGlowCopyIntensity = one;
    m_lastLightGlowSourceIntensity = one;
    m_LightGlowSourceIntensity = one;
    m_lastLightGlowFrameIntensity = one;
    m_LightGlowFrameIntensity = one;
    m_lastLightGlowBlend2 = zeroF;
    m_LightGlowBlend2 = zeroF;
    m_lastLightGlowBlend3 = zeroF;
    m_LightGlowBlend3 = zeroF;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTint_tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
/**
 * Constructs the blended screen-tint values with their defaults: scale RGB 1, offset RGB 0.
 *
 * Stores -99999 in m_wpTravelDistance; each m_last copy gets the same default.
 */
tWPInGameData_ScreenTint::tWPInGameData_ScreenTint()
{
    float one = 1.0f, zeroF = 0.0f;
    m_wpTravelDistance = -99999.0f;
    m_lastScreenTintScaleR = one;
    m_ScreenTintScaleR = one;
    m_lastScreenTintScaleG = one;
    m_ScreenTintScaleG = one;
    m_lastScreenTintScaleB = one;
    m_ScreenTintScaleB = one;
    m_lastScreenTintOffsetR = zeroF;
    m_ScreenTintOffsetR = zeroF;
    m_lastScreenTintOffsetG = zeroF;
    m_ScreenTintOffsetG = zeroF;
    m_lastScreenTintOffsetB = zeroF;
    m_ScreenTintOffsetB = zeroF;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SkyBox_tWPInGameData_SkyBox);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_SkyBox: m_wpTravelDistance -99999.0f (no position yet), and m_SkyBoxRotation and
 * m_lastSkyBoxRotation 0. Size 0x10 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag "tWPIGD_SkyBox".
 */
tWPInGameData_SkyBox::tWPInGameData_SkyBox()
{
    float zero = 0.0f;
    m_lastSkyBoxRotation = zero;
    m_wpTravelDistance = -99999.0f;
    m_SkyBoxRotation = zero;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Sun_tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Constructs the blended sun values with their defaults.
 *
 * Stores -99999 in m_wpTravelDistance; pitch and yaw offsets 0, colour RGB and intensity 1, m_SunType 0, lens intensity
 * and radius 1, each m_last copy the same.
 */
tWPInGameData_Sun::tWPInGameData_Sun()
{
    float one = 1.0f, zeroF = 0.0f;
    m_wpTravelDistance = -99999.0f;
    m_lastSunPitchOffset = zeroF;
    m_SunPitchOffset = zeroF;
    m_lastSunYawOffset = zeroF;
    m_SunYawOffset = zeroF;
    m_lastSunColorR = one;
    m_SunColorR = one;
    m_lastSunColorG = one;
    m_SunColorG = one;
    m_lastSunColorB = one;
    m_SunColorB = one;
    m_lastSunIntensity = one;
    m_SunIntensity = one;
    m_lastSunType = 0;
    m_SunType = 0;
    m_lastLensIntensity = one;
    m_LensIntensity = one;
    m_lastSunRadius = one;
    m_SunRadius = one;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Surface_tWPInGameData_Surface);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Surface: m_wpTravelDistance -99999.0f (no position yet), and m_SnowSparkleDensity and
 * m_lastSnowSparkleDensity 1.0f. Size 0x10 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag
 * "tWPIGD_Surface".
 */
tWPInGameData_Surface::tWPInGameData_Surface()
{
    float one = 1.0f;
    m_lastSnowSparkleDensity = one;
    m_wpTravelDistance = -99999.0f;
    m_SnowSparkleDensity = one;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Lighting_tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Lighting: m_wpTravelDistance -99999.0f (no position yet), the four irradiance names and
 * their m_last copies (eight tWPNameFields from m_LightIrradianceName on) zeroed word by word and then set to the null
 * name kNullNameField (which the worldpainterquery static initializer func_002C0B70 zeroes), and
 * m_AmbientLightIntensityOffset 1.0f and m_RimLightIntensityOffset 0.75f (current and last). Size 0x58 bytes;
 * cWorldPainterQuery_cWorldPainterQuery allocates it with tag "tWPIGD_Lighting".
 */
tWPInGameData_Lighting::tWPInGameData_Lighting()
{
    m_wpTravelDistance = -99999.0f;
    (&m_LightIrradianceName)[0].m_nameId[0] = (&m_LightIrradianceName)[0].m_nameId[1] = 0;
    (&m_LightIrradianceName)[1].m_nameId[0] = (&m_LightIrradianceName)[1].m_nameId[1] = 0;
    (&m_LightIrradianceName)[2].m_nameId[0] = (&m_LightIrradianceName)[2].m_nameId[1] = 0;
    (&m_LightIrradianceName)[3].m_nameId[0] = (&m_LightIrradianceName)[3].m_nameId[1] = 0;
    (&m_LightIrradianceName)[4].m_nameId[0] = (&m_LightIrradianceName)[4].m_nameId[1] = 0;
    (&m_LightIrradianceName)[5].m_nameId[0] = (&m_LightIrradianceName)[5].m_nameId[1] = 0;
    (&m_LightIrradianceName)[6].m_nameId[0] = (&m_LightIrradianceName)[6].m_nameId[1] = 0;
    (&m_LightIrradianceName)[7].m_nameId[0] = (&m_LightIrradianceName)[7].m_nameId[1] = 0;
    { tWPNameField nullName = kNullNameField_worldpainterquery;
      (&m_LightIrradianceName)[0] = (&m_LightIrradianceName)[1] = nullName; }
    { tWPNameField nullName = kNullNameField_worldpainterquery;
      (&m_LightIrradianceName)[2] = (&m_LightIrradianceName)[3] = nullName; }
    { tWPNameField nullName = kNullNameField_worldpainterquery;
      (&m_LightIrradianceName)[4] = (&m_LightIrradianceName)[5] = nullName; }
    { tWPNameField nullName = kNullNameField_worldpainterquery;
      (&m_LightIrradianceName)[6] = (&m_LightIrradianceName)[7] = nullName; }
    m_lastAmbientLightIntensityOffset = 1.0f;
    m_lastRimLightIntensityOffset = 0.75f;
    m_AmbientLightIntensityOffset = 1.0f;
    m_RimLightIntensityOffset = 0.75f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Weather_tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Weather: m_wpTravelDistance -99999.0f (no position yet), and both the current and the last
 * value of each weather field: m_SnowIntensity 0, m_FlakeSize 6, m_WindIntensity, m_WindRotation and
 * m_PlayerWindIntensity 0, m_Temperature 10, m_SnowFlurries and m_SnowGravityMultiplier 1, m_SnowFluffItensity,
 * m_SnowFluffWindIntensity and m_LightningChance 0, the snow-flake colour (A, R, G, B) all 1, and the snow-fluff colour
 * A 0.06 with R, G, B 1. Size 0xA0 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag "tWPIGD_Weather".
 */
tWPInGameData_Weather::tWPInGameData_Weather()
{
    m_wpTravelDistance = -99999.0f;
    m_SnowIntensity = m_lastSnowIntensity = 0.0f;
    m_FlakeSize = m_lastFlakeSize = 6.0f;
    m_WindIntensity = m_lastWindIntensity = 0.0f;
    m_WindRotation = m_lastWindRotation = 0.0f;
    m_PlayerWindIntensity = m_lastPlayerWindIntensity = 0.0f;
    m_Temperature = m_lastTemperature = 10.0f;
    m_SnowFlurries = m_lastSnowFlurries = 1.0f;
    m_SnowGravityMultiplier = m_lastSnowGravityMultiplier = 1.0f;
    m_SnowFluffItensity = m_lastSnowFluffItensity = 0.0f;
    m_SnowFluffWindIntensity = m_lastSnowFluffWindIntensity = 0.0f;
    m_LightningChance = m_lastLightningChance = 0.0f;
    m_SnowFlakeColourA = m_lastSnowFlakeColourA = 1.0f;
    m_SnowFlakeColourR = m_lastSnowFlakeColourR = 1.0f;
    m_SnowFlakeColourG = m_lastSnowFlakeColourG = 1.0f;
    m_SnowFlakeColourB = m_lastSnowFlakeColourB = 1.0f;
    m_SnowFluffColourA = m_lastSnowFluffColourA = 0.06f;
    m_SnowFluffColourR = m_lastSnowFluffColourR = 1.0f;
    m_SnowFluffColourG = m_lastSnowFluffColourG = 1.0f;
    m_SnowFluffColourB = m_lastSnowFluffColourB = 1.0f;
}
#undef F_CAF8
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Danger_tWPInGameData_Danger);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Danger: m_wpTravelDistance -99999.0f (no position yet), and m_Level, m_lastLevel,
 * m_PointRate and m_lastPointRate 0. Size 0x18 bytes; cWorldPainterQuery_cWorldPainterQuery allocates it with tag
 * "tWPIGD_Danger".
 */
tWPInGameData_Danger::tWPInGameData_Danger()
{
    float zero = 0.0f;
    m_lastLevel = 0;
    m_Level = 0;
    m_wpTravelDistance = -99999.0f;
    m_lastPointRate = zero;
    m_PointRate = zero;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_MusicTrigger_blend);
#ifdef SKIP_ASM
/**
 * Blends the music-trigger values towards a region's data.
 *
 * Squares the blend factor b, then m_Type = b * rhs.m_Type + (1 - b) * m_Type, likewise m_Value (both ints, computed
 * in float and truncated), and stores the targets in m_lastType / m_lastValue. Calls the empty virtual at vtable
 * +0x218 before and after.
 *
 * @param data  the region's tWPData_MusicTrigger (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_MusicTrigger::blend(const tWPData* data, float blendFactor)
{
    tWPData_MusicTrigger* rhs = (tWPData_MusicTrigger*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_Type = (int)(blendFactor * (float)rhs->m_Type + (1.0f - blendFactor) * (float)m_Type);
    m_lastType = rhs->m_Type;
    m_Value = (int)(blendFactor * (float)rhs->m_Value + (1.0f - blendFactor) * (float)m_Value);
    m_lastValue = rhs->m_Value;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Mix_blend);
#ifdef SKIP_ASM
/**
 * Blends the mix preset towards a region's data: with b = factor squared, m_MixPreset = b * target + (1 - b) *
 * current.
 *
 * The int is computed in float and truncated; the target is stored in m_lastMixPreset. Calls the empty virtual at
 * vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Mix (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Mix::blend(const tWPData* data, float blendFactor)
{
    tWPData_Mix* rhs = (tWPData_Mix*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_MixPreset = (int)(blendFactor * (float)rhs->m_MixPreset + (1.0f - blendFactor) * (float)m_MixPreset);
    m_lastMixPreset = rhs->m_MixPreset;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Ambience_blend);
#ifdef SKIP_ASM
/**
 * Blends the ambience bank id towards a region's data: with b = factor squared, m_BankID = b * target + (1 - b) * it.
 *
 * The int is computed in float and truncated, so a bank id is interpolated like a number; the target is stored in
 * m_lastBankID. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Ambience (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Ambience::blend(const tWPData* data, float blendFactor)
{
    tWPData_Ambience* rhs = (tWPData_Ambience*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_BankID = (int)(blendFactor * (float)rhs->m_BankID + (1.0f - blendFactor) * (float)m_BankID);
    m_lastBankID = rhs->m_BankID;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Speech_blend);
#ifdef SKIP_ASM
/**
 * Blends the speech id towards a region's data: with b = factor squared, m_SpeechID = b * target + (1 - b) * it.
 *
 * The int is computed in float and truncated; the target is stored in m_lastSpeechID. Calls the empty virtual at
 * vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Speech (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Speech::blend(const tWPData* data, float blendFactor)
{
    tWPData_Speech* rhs = (tWPData_Speech*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_SpeechID = (int)(blendFactor * (float)rhs->m_SpeechID + (1.0f - blendFactor) * (float)m_SpeechID);
    m_lastSpeechID = rhs->m_SpeechID;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Camera_blend);
#ifdef SKIP_ASM
/**
 * Blends the camera draw distance towards a region's data: with b = factor squared, b * target + (1 - b) * current.
 *
 * The target is stored in m_lastDrawDistance. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Camera (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Camera::blend(const tWPData* data, float blendFactor)
{
    tWPData_Camera* rhs = (tWPData_Camera*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_DrawDistance = blendFactor * rhs->m_DrawDistance + (1.0f - blendFactor) * m_DrawDistance;
    m_lastDrawDistance = rhs->m_DrawDistance;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Fog_blend);
#ifdef SKIP_ASM
/**
 * Blends the six fog values towards a region's data.
 *
 * With b = @p blendFactor squared, each of density, near, far and colour R/G/B becomes b * target + (1 - b) * current and its
 * m_last copy takes the target. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Fog values (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Fog::blend(const tWPData* data, float blendFactor)
{
    tWPData_Fog* src = (tWPData_Fog*)data;
    float inv;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    inv = 1.0f - blendFactor;
    m_FogDensity = blendFactor * src->m_FogDensity + inv * m_FogDensity;
    m_lastFogDensity = src->m_FogDensity;
    m_FogNear = blendFactor * src->m_FogNear + inv * m_FogNear;
    m_lastFogNear = src->m_FogNear;
    m_FogFar = blendFactor * src->m_FogFar + inv * m_FogFar;
    m_lastFogFar = src->m_FogFar;
    m_FogColourR = blendFactor * src->m_FogColourR + inv * m_FogColourR;
    m_lastFogColourR = src->m_FogColourR;
    m_FogColourG = blendFactor * src->m_FogColourG + inv * m_FogColourG;
    m_lastFogColourG = src->m_FogColourG;
    m_FogColourB = blendFactor * src->m_FogColourB + inv * m_FogColourB;
    m_lastFogColourB = src->m_FogColourB;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlow_blend);
#ifdef SKIP_ASM
/**
 * Blends the seven light-glow values towards a region's data.
 *
 * With b = @p blendFactor squared, cutoff, cutoff scale, copy, source and frame intensity, m_LightGlowBlend2 and
 * m_LightGlowBlend3 each become b * target + (1 - b) * current, and each m_last copy takes the target. Calls the
 * empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's light-glow values (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_LightGlow::blend(const tWPData* data, float blendFactor)
{
    tWPData_LightGlow* src = (tWPData_LightGlow*)data;
    float inv;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    inv = 1.0f - blendFactor;
    m_LightGlowCutoff = blendFactor * src->m_LightGlowCutoff + inv * m_LightGlowCutoff;
    m_lastLightGlowCutoff = src->m_LightGlowCutoff;
    m_LightGlowCutoffScale = blendFactor * src->m_LightGlowCutoffScale + inv * m_LightGlowCutoffScale;
    m_lastLightGlowCutoffScale = src->m_LightGlowCutoffScale;
    m_LightGlowCopyIntensity = blendFactor * src->m_LightGlowCopyIntensity + inv * m_LightGlowCopyIntensity;
    m_lastLightGlowCopyIntensity = src->m_LightGlowCopyIntensity;
    m_LightGlowSourceIntensity =
        blendFactor * src->m_LightGlowSourceIntensity + inv * m_LightGlowSourceIntensity;
    m_lastLightGlowSourceIntensity = src->m_LightGlowSourceIntensity;
    m_LightGlowFrameIntensity =
        blendFactor * src->m_LightGlowFrameIntensity + inv * m_LightGlowFrameIntensity;
    m_lastLightGlowFrameIntensity = src->m_LightGlowFrameIntensity;
    m_LightGlowBlend2 = blendFactor * src->m_LightGlowBlend2 + inv * m_LightGlowBlend2;
    m_lastLightGlowBlend2 = src->m_LightGlowBlend2;
    m_LightGlowBlend3 = blendFactor * src->m_LightGlowBlend3 + inv * m_LightGlowBlend3;
    m_lastLightGlowBlend3 = src->m_LightGlowBlend3;
    {
        debugBlend();
    }
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTint_blend);
#ifdef SKIP_ASM
/**
 * Blends the six screen-tint values (scale RGB, offset RGB) towards a region's data.
 *
 * With b = @p blendFactor squared, each becomes b * target + (1 - b) * current and its m_last copy takes the target. Calls the
 * empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_ScreenTint values (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_ScreenTint::blend(const tWPData* data, float blendFactor)
{
    tWPData_ScreenTint* src = (tWPData_ScreenTint*)data;
    float inv;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    inv = 1.0f - blendFactor;
    m_ScreenTintScaleR = blendFactor * src->m_ScreenTintScaleR + inv * m_ScreenTintScaleR;
    m_lastScreenTintScaleR = src->m_ScreenTintScaleR;
    m_ScreenTintScaleG = blendFactor * src->m_ScreenTintScaleG + inv * m_ScreenTintScaleG;
    m_lastScreenTintScaleG = src->m_ScreenTintScaleG;
    m_ScreenTintScaleB = blendFactor * src->m_ScreenTintScaleB + inv * m_ScreenTintScaleB;
    m_lastScreenTintScaleB = src->m_ScreenTintScaleB;
    m_ScreenTintOffsetR = blendFactor * src->m_ScreenTintOffsetR + inv * m_ScreenTintOffsetR;
    m_lastScreenTintOffsetR = src->m_ScreenTintOffsetR;
    m_ScreenTintOffsetG = blendFactor * src->m_ScreenTintOffsetG + inv * m_ScreenTintOffsetG;
    m_lastScreenTintOffsetG = src->m_ScreenTintOffsetG;
    m_ScreenTintOffsetB = blendFactor * src->m_ScreenTintOffsetB + inv * m_ScreenTintOffsetB;
    m_lastScreenTintOffsetB = src->m_ScreenTintOffsetB;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SkyBox_blend);
#ifdef SKIP_ASM
/**
 * Blends the sky-box rotation towards a region's data: with b = factor squared, b * target + (1 - b) * current.
 *
 * The target is stored in m_lastSkyBoxRotation. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_SkyBox (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_SkyBox::blend(const tWPData* data, float blendFactor)
{
    tWPData_SkyBox* rhs = (tWPData_SkyBox*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_SkyBoxRotation = blendFactor * rhs->m_SkyBoxRotation + (1.0f - blendFactor) * m_SkyBoxRotation;
    m_lastSkyBoxRotation = rhs->m_SkyBoxRotation;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Sun_blend);
#ifdef SKIP_ASM
/**
 * Blends the sun values towards a region's data.
 *
 * With b = @p blendFactor squared, pitch and yaw offsets, colour R/G/B, intensity, m_SunType (an int, computed in float and
 * truncated), lens intensity and radius each become b * target + (1 - b) * current, and each m_last copy takes the
 * target. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Sun values (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Sun::blend(const tWPData* data, float blendFactor)
{
    tWPData_Sun* src = (tWPData_Sun*)data;
    float inv;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    inv = 1.0f - blendFactor;
    m_SunPitchOffset = blendFactor * src->m_SunPitchOffset + inv * m_SunPitchOffset;
    m_lastSunPitchOffset = src->m_SunPitchOffset;
    m_SunYawOffset = blendFactor * src->m_SunYawOffset + inv * m_SunYawOffset;
    m_lastSunYawOffset = src->m_SunYawOffset;
    m_SunColorR = blendFactor * src->m_SunColorR + inv * m_SunColorR;
    m_lastSunColorR = src->m_SunColorR;
    m_SunColorG = blendFactor * src->m_SunColorG + inv * m_SunColorG;
    m_lastSunColorG = src->m_SunColorG;
    m_SunColorB = blendFactor * src->m_SunColorB + inv * m_SunColorB;
    m_lastSunColorB = src->m_SunColorB;
    m_SunIntensity = blendFactor * src->m_SunIntensity + inv * m_SunIntensity;
    m_lastSunIntensity = src->m_SunIntensity;
    m_SunType = (int)(blendFactor * src->m_SunType + inv * m_SunType);
    m_lastSunType = src->m_SunType;
    m_LensIntensity = blendFactor * src->m_LensIntensity + inv * m_LensIntensity;
    m_lastLensIntensity = src->m_LensIntensity;
    m_SunRadius = blendFactor * src->m_SunRadius + inv * m_SunRadius;
    m_lastSunRadius = src->m_SunRadius;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Surface_blend);
#ifdef SKIP_ASM
/**
 * Blends the snow sparkle density towards a region's data: with b = factor squared, b * target + (1 - b) * current.
 *
 * The target is stored in m_lastSnowSparkleDensity. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Surface (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Surface::blend(const tWPData* data, float blendFactor)
{
    tWPData_Surface* rhs = (tWPData_Surface*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_SnowSparkleDensity = blendFactor * rhs->m_SnowSparkleDensity + (1.0f - blendFactor) * m_SnowSparkleDensity;
    m_lastSnowSparkleDensity = rhs->m_SnowSparkleDensity;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Lighting_blend);
#ifdef SKIP_ASM
/**
 * Blends the lighting values towards a region's data.
 *
 * The four irradiance names (light, shadow, tunnel, object) are copied from the region as they are, not blended, and
 * their m_last copies are left alone. With b = factor squared, the ambient and rim light intensity offsets become b *
 * target + (1 - b) * current and their m_last copies take the targets. Calls the empty virtual at vtable +0x218
 * before and after.
 *
 * @param data  the region's tWPData_Lighting (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Lighting::blend(const tWPData* data, float blendFactor)
{
    tWPData_Lighting* rhs = (tWPData_Lighting*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_LightIrradianceName = rhs->m_LightIrradianceName;
    m_ShadowIrradianceName = rhs->m_ShadowIrradianceName;
    m_TunnelIrradianceName = rhs->m_TunnelIrradianceName;
    m_ObjectIrradianceName = rhs->m_ObjectIrradianceName;
    m_AmbientLightIntensityOffset = blendFactor * rhs->m_AmbientLightIntensityOffset +
            (1.0f - blendFactor) * m_AmbientLightIntensityOffset;
    m_lastAmbientLightIntensityOffset = rhs->m_AmbientLightIntensityOffset;
    m_RimLightIntensityOffset = blendFactor * rhs->m_RimLightIntensityOffset +
            (1.0f - blendFactor) * m_RimLightIntensityOffset;
    m_lastRimLightIntensityOffset = rhs->m_RimLightIntensityOffset;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Weather_blend);
#ifdef SKIP_ASM
// Environment property blend: w^2 blend of all 19 current values toward the
// incoming set, which is then stored as the target.
/**
 * Blends the 19 weather values towards a region's data.
 *
 * With b = factor squared, snow intensity, flake size, wind intensity and rotation, player wind, temperature,
 * flurries, snow gravity, fluff intensity and fluff wind, lightning chance and the snow-flake and fluff ARGB colours
 * each become b * target + (1 - b) * current, and each m_last copy takes the target. Calls the empty virtual at
 * vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Weather (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Weather::blend(const tWPData* data, float blendFactor)
{
    tWPData_Weather* rhs = (tWPData_Weather*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_SnowIntensity = blendFactor * rhs->m_SnowIntensity + (1.0f - blendFactor) * m_SnowIntensity;
    m_lastSnowIntensity = rhs->m_SnowIntensity;
    m_FlakeSize = blendFactor * rhs->m_FlakeSize + (1.0f - blendFactor) * m_FlakeSize;
    m_lastFlakeSize = rhs->m_FlakeSize;
    m_WindIntensity = blendFactor * rhs->m_WindIntensity + (1.0f - blendFactor) * m_WindIntensity;
    m_lastWindIntensity = rhs->m_WindIntensity;
    m_WindRotation = blendFactor * rhs->m_WindRotation + (1.0f - blendFactor) * m_WindRotation;
    m_lastWindRotation = rhs->m_WindRotation;
    m_PlayerWindIntensity = blendFactor * rhs->m_PlayerWindIntensity + (1.0f - blendFactor) * m_PlayerWindIntensity;
    m_lastPlayerWindIntensity = rhs->m_PlayerWindIntensity;
    m_Temperature = blendFactor * rhs->m_Temperature + (1.0f - blendFactor) * m_Temperature;
    m_lastTemperature = rhs->m_Temperature;
    m_SnowFlurries = blendFactor * rhs->m_SnowFlurries + (1.0f - blendFactor) * m_SnowFlurries;
    m_lastSnowFlurries = rhs->m_SnowFlurries;
    m_SnowGravityMultiplier = blendFactor * rhs->m_SnowGravityMultiplier +
            (1.0f - blendFactor) * m_SnowGravityMultiplier;
    m_lastSnowGravityMultiplier = rhs->m_SnowGravityMultiplier;
    m_SnowFluffItensity = blendFactor * rhs->m_SnowFluffItensity + (1.0f - blendFactor) * m_SnowFluffItensity;
    m_lastSnowFluffItensity = rhs->m_SnowFluffItensity;
    m_SnowFluffWindIntensity = blendFactor * rhs->m_SnowFluffWindIntensity +
            (1.0f - blendFactor) * m_SnowFluffWindIntensity;
    m_lastSnowFluffWindIntensity = rhs->m_SnowFluffWindIntensity;
    m_LightningChance = blendFactor * rhs->m_LightningChance + (1.0f - blendFactor) * m_LightningChance;
    m_lastLightningChance = rhs->m_LightningChance;
    m_SnowFlakeColourA = blendFactor * rhs->m_SnowFlakeColourA + (1.0f - blendFactor) * m_SnowFlakeColourA;
    m_lastSnowFlakeColourA = rhs->m_SnowFlakeColourA;
    m_SnowFlakeColourR = blendFactor * rhs->m_SnowFlakeColourR + (1.0f - blendFactor) * m_SnowFlakeColourR;
    m_lastSnowFlakeColourR = rhs->m_SnowFlakeColourR;
    m_SnowFlakeColourG = blendFactor * rhs->m_SnowFlakeColourG + (1.0f - blendFactor) * m_SnowFlakeColourG;
    m_lastSnowFlakeColourG = rhs->m_SnowFlakeColourG;
    m_SnowFlakeColourB = blendFactor * rhs->m_SnowFlakeColourB + (1.0f - blendFactor) * m_SnowFlakeColourB;
    m_lastSnowFlakeColourB = rhs->m_SnowFlakeColourB;
    m_SnowFluffColourA = blendFactor * rhs->m_SnowFluffColourA + (1.0f - blendFactor) * m_SnowFluffColourA;
    m_lastSnowFluffColourA = rhs->m_SnowFluffColourA;
    m_SnowFluffColourR = blendFactor * rhs->m_SnowFluffColourR + (1.0f - blendFactor) * m_SnowFluffColourR;
    m_lastSnowFluffColourR = rhs->m_SnowFluffColourR;
    m_SnowFluffColourG = blendFactor * rhs->m_SnowFluffColourG + (1.0f - blendFactor) * m_SnowFluffColourG;
    m_lastSnowFluffColourG = rhs->m_SnowFluffColourG;
    m_SnowFluffColourB = blendFactor * rhs->m_SnowFluffColourB + (1.0f - blendFactor) * m_SnowFluffColourB;
    m_lastSnowFluffColourB = rhs->m_SnowFluffColourB;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Danger_blend);
#ifdef SKIP_ASM
/**
 * Blends the danger values towards a region's data.
 *
 * With b = factor squared, m_Level (an int, computed in float and truncated) and m_PointRate become b * target + (1 -
 * b) * current, and m_lastLevel / m_lastPointRate take the targets. Calls the empty virtual at vtable +0x218 before
 * and after.
 *
 * @param data  the region's tWPData_Danger (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Danger::blend(const tWPData* data, float blendFactor)
{
    tWPData_Danger* rhs = (tWPData_Danger*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_Level = (int)(blendFactor * (float)rhs->m_Level + (1.0f - blendFactor) * (float)m_Level);
    m_lastLevel = rhs->m_Level;
    m_PointRate = blendFactor * rhs->m_PointRate + (1.0f - blendFactor) * m_PointRate;
    m_lastPointRate = rhs->m_PointRate;
    debugBlend();
}
#endif

/**
 * Does nothing: slot 67 of tWPInGameData_MusicTrigger's vtable tWPInGameData_MusicTrigger_vtbl, the slot the class's blend
 * (tWPInGameData_MusicTrigger_blend) calls before and after blending.
 */
void tWPInGameData_MusicTrigger::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl, the slot the class's blend
 * (tWPInGameData_Ambience_blend) calls before and after blending.
 */
void tWPInGameData_Ambience::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl, the slot the class's blend
 * (tWPInGameData_Camera_blend) calls before and after blending.
 */
void tWPInGameData_Camera::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Danger's vtable tWPInGameData_Danger_vtbl, the slot the class's blend
 * (tWPInGameData_Danger_blend) calls before and after blending.
 */
void tWPInGameData_Danger::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Fog's vtable tWPInGameData_Fog_vtbl, the slot the class's blend (tWPInGameData_Fog_blend)
 * calls before and after blending.
 */
void tWPInGameData_Fog::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_LightGlow's vtable tWPInGameData_LightGlow_vtbl, the slot the class's blend
 * (tWPInGameData_LightGlow_blend) calls before and after blending.
 */
void tWPInGameData_LightGlow::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Lighting's vtable tWPInGameData_Lighting_vtbl, the slot the class's blend
 * (tWPInGameData_Lighting_blend) calls before and after blending.
 */
void tWPInGameData_Lighting::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl, the slot the class's blend (tWPInGameData_Mix_blend)
 * calls before and after blending.
 */
void tWPInGameData_Mix::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_ScreenTint's vtable tWPInGameData_ScreenTint_vtbl, the slot the class's blend
 * (tWPInGameData_ScreenTint_blend) calls before and after blending.
 */
void tWPInGameData_ScreenTint::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl, the slot the class's blend
 * (tWPInGameData_SkyBox_blend) calls before and after blending.
 */
void tWPInGameData_SkyBox::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl, the slot the class's blend
 * (tWPInGameData_Speech_blend) calls before and after blending.
 */
void tWPInGameData_Speech::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Sun's vtable tWPInGameData_Sun_vtbl, the slot the class's blend (tWPInGameData_Sun_blend)
 * calls before and after blending.
 */
void tWPInGameData_Sun::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl, the slot the class's blend
 * (tWPInGameData_Surface_blend) calls before and after blending.
 */
void tWPInGameData_Surface::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Weather's vtable tWPInGameData_Weather_vtbl, the slot the class's blend
 * (tWPInGameData_Weather_blend) calls before and after blending.
 */
void tWPInGameData_Weather::debugBlend() {
}

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_MusicTrigger_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_Type and m_Value (ints) equal the region data's two values (at +4 and +8); the m_last copies are
 * not compared.
 *
 * Slot 68 of tWPInGameData_MusicTrigger's vtable tWPInGameData_MusicTrigger_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_MusicTrigger (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_MusicTrigger::isEqual(const tWPData* data)
{
    tWPData_MusicTrigger* rhs = (tWPData_MusicTrigger*)data;
    if ((m_Type) != (rhs->m_Type)) {
        return false;
    }
    return (m_Value) == (rhs->m_Value);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Mix_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_MixPreset equals the region data's preset (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Mix (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Mix::isEqual(const tWPData* data)
{
    tWPData_Mix* rhs = (tWPData_Mix*)data;
    return (m_MixPreset) == (rhs->m_MixPreset);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Ambience_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_BankID equals the region data's bank id (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Ambience (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Ambience::isEqual(const tWPData* data)
{
    tWPData_Ambience* rhs = (tWPData_Ambience*)data;
    return (m_BankID) == (rhs->m_BankID);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Speech_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_SpeechID equals the region data's speech id (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Speech (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Speech::isEqual(const tWPData* data)
{
    tWPData_Speech* rhs = (tWPData_Speech*)data;
    return (m_SpeechID) == (rhs->m_SpeechID);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Camera_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_DrawDistance equals the region data's draw distance (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Camera (its values start at +4, after tWPData's own word)
 * @return 1 if every value matches, else 0
 */
bool tWPInGameData_Camera::isEqual(const tWPData* data)
{
    tWPData_Camera* rhs = (tWPData_Camera*)data;
    int var_2;

    var_2 = 0;
    if ((m_DrawDistance) == (rhs->m_DrawDistance)) {
        var_2 = 1;
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Fog_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_FogDensity, m_FogNear, m_FogFar and m_FogColourR/G/B all equal the region data's six floats (from
 * +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Fog's vtable tWPInGameData_Fog_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Fog (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Fog::isEqual(const tWPData* data)
{
    tWPData_Fog* rhs = (tWPData_Fog*)data;
    if (m_FogDensity != rhs->m_FogDensity) return false;
    if (m_FogNear != rhs->m_FogNear) return false;
    if (m_FogFar != rhs->m_FogFar) return false;
    if (m_FogColourR != rhs->m_FogColourR) return false;
    if (m_FogColourG != rhs->m_FogColourG) return false;
    if (m_FogColourB != rhs->m_FogColourB) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlow_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether the seven current light-glow values (m_LightGlowCutoff .. m_LightGlowBlend3) all equal the region
 * data's (from +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_LightGlow's vtable tWPInGameData_LightGlow_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_LightGlow (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_LightGlow::isEqual(const tWPData* data)
{
    tWPData_LightGlow* rhs = (tWPData_LightGlow*)data;
    if (m_LightGlowCutoff != rhs->m_LightGlowCutoff) return false;
    if (m_LightGlowCutoffScale != rhs->m_LightGlowCutoffScale) return false;
    if (m_LightGlowCopyIntensity != rhs->m_LightGlowCopyIntensity) return false;
    if (m_LightGlowSourceIntensity != rhs->m_LightGlowSourceIntensity) return false;
    if (m_LightGlowFrameIntensity != rhs->m_LightGlowFrameIntensity) return false;
    if (m_LightGlowBlend2 != rhs->m_LightGlowBlend2) return false;
    if (m_LightGlowBlend3 != rhs->m_LightGlowBlend3) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTint_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_ScreenTintScaleR/G/B and m_ScreenTintOffsetR/G/B all equal the region data's six floats (from +4);
 * the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_ScreenTint's vtable tWPInGameData_ScreenTint_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_ScreenTint (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_ScreenTint::isEqual(const tWPData* data)
{
    tWPData_ScreenTint* rhs = (tWPData_ScreenTint*)data;
    if (m_ScreenTintScaleR != rhs->m_ScreenTintScaleR) return false;
    if (m_ScreenTintScaleG != rhs->m_ScreenTintScaleG) return false;
    if (m_ScreenTintScaleB != rhs->m_ScreenTintScaleB) return false;
    if (m_ScreenTintOffsetR != rhs->m_ScreenTintOffsetR) return false;
    if (m_ScreenTintOffsetG != rhs->m_ScreenTintOffsetG) return false;
    if (m_ScreenTintOffsetB != rhs->m_ScreenTintOffsetB) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SkyBox_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_SkyBoxRotation equals the region data's rotation (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_SkyBox (its values start at +4, after tWPData's own word)
 * @return 1 if every value matches, else 0
 */
bool tWPInGameData_SkyBox::isEqual(const tWPData* data)
{
    tWPData_SkyBox* rhs = (tWPData_SkyBox*)data;
    int var_2;

    var_2 = 0;
    if ((m_SkyBoxRotation) == (rhs->m_SkyBoxRotation)) {
        var_2 = 1;
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Sun_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether the nine current sun values (m_SunPitchOffset .. m_SunRadius; m_SunType compared as an int) all equal
 * the region data's (from +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Sun's vtable tWPInGameData_Sun_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Sun (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Sun::isEqual(const tWPData* data)
{
    tWPData_Sun* rhs = (tWPData_Sun*)data;
    if (m_SunPitchOffset != rhs->m_SunPitchOffset) return false;
    if (m_SunYawOffset != rhs->m_SunYawOffset) return false;
    if (m_SunColorR != rhs->m_SunColorR) return false;
    if (m_SunColorG != rhs->m_SunColorG) return false;
    if (m_SunColorB != rhs->m_SunColorB) return false;
    if (m_SunIntensity != rhs->m_SunIntensity) return false;
    if (m_SunType != rhs->m_SunType) return false;
    if (m_LensIntensity != rhs->m_LensIntensity) return false;
    if (m_SunRadius != rhs->m_SunRadius) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Surface_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_SnowSparkleDensity equals the region data's sparkle density (at +4); the m_last copies are not
 * compared.
 *
 * Slot 68 of tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Surface (its values start at +4, after tWPData's own word)
 * @return 1 if every value matches, else 0
 */
bool tWPInGameData_Surface::isEqual(const tWPData* data)
{
    tWPData_Surface* rhs = (tWPData_Surface*)data;
    int var_2;

    var_2 = 0;
    if ((m_SnowSparkleDensity) == (rhs->m_SnowSparkleDensity)) {
        var_2 = 1;
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Lighting_isEqual);
#ifdef SKIP_ASM
extern "C" int tWPNameField_operatorNotEqual_DE30(char *, char *) __asm__("tWPNameField_operatorNotEqual");
/**
 * Returns whether the four current irradiance names (compared with tWPNameField_operatorNotEqual, the tWPNameField inequality test,
 * against the region data's names at +4, +0xC, +0x14 and +0x1C) and m_AmbientLightIntensityOffset and
 * m_RimLightIntensityOffset (against +0x24 and +0x28) all match; the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Lighting's vtable tWPInGameData_Lighting_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Lighting (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Lighting::isEqual(const tWPData* data)
{
    tWPData_Lighting* rhs = (tWPData_Lighting*)data;
    if (tWPNameField_operatorNotEqual_DE30((char*)&m_LightIrradianceName, (char*)&rhs->m_LightIrradianceName)) return false;
    if (tWPNameField_operatorNotEqual_DE30((char*)&m_ShadowIrradianceName, (char*)&rhs->m_ShadowIrradianceName)) return false;
    if (tWPNameField_operatorNotEqual_DE30((char*)&m_TunnelIrradianceName, (char*)&rhs->m_TunnelIrradianceName)) return false;
    if (tWPNameField_operatorNotEqual_DE30((char*)&m_ObjectIrradianceName, (char*)&rhs->m_ObjectIrradianceName)) return false;
    if (m_AmbientLightIntensityOffset != rhs->m_AmbientLightIntensityOffset) return false;
    if (m_RimLightIntensityOffset != rhs->m_RimLightIntensityOffset) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Weather_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether all nineteen current weather values (m_SnowIntensity .. m_SnowFluffColourB) equal the region data's
 * (from +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Weather's vtable tWPInGameData_Weather_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Weather, viewed as rhs (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
// Environment property compare: all 19 current values against the incoming set.
bool tWPInGameData_Weather::isEqual(const tWPData* data)
{
    tWPData_Weather* rhs = (tWPData_Weather*)data;
    if ((m_SnowIntensity) != (rhs->m_SnowIntensity)) {
        return false;
    }
    if ((m_FlakeSize) != (rhs->m_FlakeSize)) {
        return false;
    }
    if ((m_WindIntensity) != (rhs->m_WindIntensity)) {
        return false;
    }
    if ((m_WindRotation) != (rhs->m_WindRotation)) {
        return false;
    }
    if ((m_PlayerWindIntensity) != (rhs->m_PlayerWindIntensity)) {
        return false;
    }
    if ((m_Temperature) != (rhs->m_Temperature)) {
        return false;
    }
    if ((m_SnowFlurries) != (rhs->m_SnowFlurries)) {
        return false;
    }
    if ((m_SnowGravityMultiplier) != (rhs->m_SnowGravityMultiplier)) {
        return false;
    }
    if ((m_SnowFluffItensity) != (rhs->m_SnowFluffItensity)) {
        return false;
    }
    if ((m_SnowFluffWindIntensity) != (rhs->m_SnowFluffWindIntensity)) {
        return false;
    }
    if ((m_LightningChance) != (rhs->m_LightningChance)) {
        return false;
    }
    if ((m_SnowFlakeColourA) != (rhs->m_SnowFlakeColourA)) {
        return false;
    }
    if ((m_SnowFlakeColourR) != (rhs->m_SnowFlakeColourR)) {
        return false;
    }
    if ((m_SnowFlakeColourG) != (rhs->m_SnowFlakeColourG)) {
        return false;
    }
    if ((m_SnowFlakeColourB) != (rhs->m_SnowFlakeColourB)) {
        return false;
    }
    if ((m_SnowFluffColourA) != (rhs->m_SnowFluffColourA)) {
        return false;
    }
    if ((m_SnowFluffColourR) != (rhs->m_SnowFluffColourR)) {
        return false;
    }
    if ((m_SnowFluffColourG) != (rhs->m_SnowFluffColourG)) {
        return false;
    }
    if ((m_SnowFluffColourB) != (rhs->m_SnowFluffColourB)) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Danger_isEqual);
#ifdef SKIP_ASM
/**
 * Returns whether m_Level (an int) and m_PointRate equal the region data's (at +4 and +8); the m_last copies are not
 * compared.
 *
 * Slot 68 of tWPInGameData_Danger's vtable tWPInGameData_Danger_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Danger (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Danger::isEqual(const tWPData* data)
{
    tWPData_Danger* rhs = (tWPData_Danger*)data;
    if ((m_Level) != (rhs->m_Level)) {
        return false;
    }
    if ((m_PointRate) != (rhs->m_PointRate)) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_MusicTrigger_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_Type and m_Value to -1; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_MusicTrigger's vtable tWPInGameData_MusicTrigger_vtbl.
 */
void tWPInGameData_MusicTrigger::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_Type = -1;
    m_Value = -1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Mix_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_MixPreset to -1; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl.
 */
void tWPInGameData_Mix::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_MixPreset = -1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Ambience_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_BankID to -1; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl.
 */
void tWPInGameData_Ambience::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_BankID = -1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Speech_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_SpeechID to -1; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl.
 */
void tWPInGameData_Speech::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_SpeechID = -1;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Camera_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_DrawDistance to 30000.0f; the m_last copies are left
 * alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl.
 */
void tWPInGameData_Camera::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_DrawDistance = 30000.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Fog_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_FogDensity to 0, m_FogNear to 3000, m_FogFar to 30000 and
 * the fog colour to (0.43, 0.55, 0.71); the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Fog's vtable tWPInGameData_Fog_vtbl.
 */
void tWPInGameData_Fog::setDefaults()
{
    m_FogNear = 3000.0f;
    m_FogFar = 30000.0f;
    m_FogColourR = 0.43f;
    m_FogColourG = 0.55f;
    m_FogColourB = 0.71f;
    m_FogDensity = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlow_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_LightGlowCutoff, m_LightGlowCutoffScale,
 * m_LightGlowCopyIntensity, m_LightGlowSourceIntensity and m_LightGlowFrameIntensity to 1.0f and m_LightGlowBlend2 and
 * m_LightGlowBlend3 to 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_LightGlow's vtable tWPInGameData_LightGlow_vtbl.
 */
void tWPInGameData_LightGlow::setDefaults()
{
    m_LightGlowCutoff = 1.0f;
    m_LightGlowCutoffScale = 1.0f;
    m_LightGlowCopyIntensity = 1.0f;
    m_LightGlowSourceIntensity = 1.0f;
    m_LightGlowFrameIntensity = 1.0f;
    m_LightGlowBlend2 = 0.0f;
    m_LightGlowBlend3 = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTint_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: the tint scale (R, G, B) to 1.0f and the tint offset (R, G,
 * B) to 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_ScreenTint's vtable tWPInGameData_ScreenTint_vtbl.
 */
void tWPInGameData_ScreenTint::setDefaults()
{
    m_ScreenTintScaleR = 1.0f;
    m_ScreenTintScaleG = 1.0f;
    m_ScreenTintScaleB = 1.0f;
    m_ScreenTintOffsetR = 0.0f;
    m_ScreenTintOffsetG = 0.0f;
    m_ScreenTintOffsetB = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SkyBox_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_SkyBoxRotation to 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl.
 */
void tWPInGameData_SkyBox::setDefaults()
{
    m_SkyBoxRotation = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Sun_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_SunPitchOffset and m_SunYawOffset to 0, the sun colour (R,
 * G, B), m_SunIntensity, m_LensIntensity and m_SunRadius to 1.0f, and m_SunType to 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Sun's vtable tWPInGameData_Sun_vtbl.
 */
void tWPInGameData_Sun::setDefaults()
{
    m_SunPitchOffset = 0.0f;
    m_SunYawOffset = 0.0f;
    m_SunColorR = 1.0f;
    m_SunColorG = 1.0f;
    m_SunColorB = 1.0f;
    m_SunIntensity = 1.0f;
    m_SunType = 0;
    m_LensIntensity = 1.0f;
    m_SunRadius = 1.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Surface_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_SnowSparkleDensity to 1.0f; the m_last copies are left
 * alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl.
 */
void tWPInGameData_Surface::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_SnowSparkleDensity = 1.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Lighting_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: the four irradiance names to the null name kNullNameField,
 * m_AmbientLightIntensityOffset to 1.0f and m_RimLightIntensityOffset to 0.75f; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Lighting's vtable tWPInGameData_Lighting_vtbl.
 */
void tWPInGameData_Lighting::setDefaults()
{
    (*(&m_LightIrradianceName)) = kNullNameField_worldpainterquery;
    (*(&m_ShadowIrradianceName)) = kNullNameField_worldpainterquery;
    (*(&m_TunnelIrradianceName)) = kNullNameField_worldpainterquery;
    (*(&m_ObjectIrradianceName)) = kNullNameField_worldpainterquery;
    m_AmbientLightIntensityOffset = 1.0f;
    m_RimLightIntensityOffset = 0.75f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Weather_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_FlakeSize 6, m_Temperature 10, m_SnowFlurries,
 * m_SnowGravityMultiplier and the snow-flake and snow-fluff colours 1 except m_SnowFluffColourA 0.06, and the other
 * weather values 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Weather's vtable tWPInGameData_Weather_vtbl.
 */
void tWPInGameData_Weather::setDefaults()
{
    m_SnowIntensity = 0.0f;
    m_FlakeSize = 6.0f;
    m_WindIntensity = 0.0f;
    m_WindRotation = 0.0f;
    m_PlayerWindIntensity = 0.0f;
    m_Temperature = 10.0f;
    m_SnowFlurries = 1.0f;
    m_SnowGravityMultiplier = 1.0f;
    m_SnowFluffItensity = 0.0f;
    m_SnowFluffWindIntensity = 0.0f;
    m_LightningChance = 0.0f;
    m_SnowFlakeColourA = 1.0f;
    m_SnowFlakeColourR = 1.0f;
    m_SnowFlakeColourG = 1.0f;
    m_SnowFlakeColourB = 1.0f;
    m_SnowFluffColourA = 0.06f;
    m_SnowFluffColourR = 1.0f;
    m_SnowFluffColourG = 1.0f;
    m_SnowFluffColourB = 1.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Danger_setDefaults);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_Level and m_PointRate to 0; the m_last copies are left
 * alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery_reset use -99999.0f). Slot 69 of
 * tWPInGameData_Danger's vtable tWPInGameData_Danger_vtbl.
 */
void tWPInGameData_Danger::setDefaults()
{
    m_Level = 0;
    m_PointRate = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_MusicTrigger_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the music-trigger values from a replay frame.
 *
 * Reads 4 bytes into m_Type, then 4 into m_wpTravelDistance (+0x0), then m_Value and m_wpTravelDistance again,
 * through the frame's slot 2 (read). The m_last targets are not restored; the writer stores the travel distance in
 * their place.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_MusicTrigger::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_Type, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_Value, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Mix_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads m_MixPreset and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's virtual
 * read (slot 2 of its vtable, cReplayFramePtr_read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl; the order matches the class's writeToReplayFrame (tWPInGameData_Mix_writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Mix::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_MixPreset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Ambience_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads m_BankID and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's virtual read
 * (slot 2 of its vtable, cReplayFramePtr_read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_Ambience_writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Ambience::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_BankID, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Speech_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads m_SpeechID and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's virtual read
 * (slot 2 of its vtable, cReplayFramePtr_read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_Speech_writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Speech::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SpeechID, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Camera_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads m_DrawDistance and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's virtual
 * read (slot 2 of its vtable, cReplayFramePtr_read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_Camera_writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Camera::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_DrawDistance, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Fog_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the six fog values from a replay frame.
 *
 * For density, near, far and colour R/G/B in turn, reads 4 bytes into the value and 4 into m_wpTravelDistance (+0x0),
 * through the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Fog::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_FogDensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogNear, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogFar, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogColourR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogColourG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogColourB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlow_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the seven light-glow values from a replay frame.
 *
 * For each value (+0x8 to +0x38 in steps of 8) reads 4 bytes into it and 4 into m_wpTravelDistance (+0x0), through
 * the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_LightGlow::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_LightGlowCutoff, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowCutoffScale, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowCopyIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowSourceIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowFrameIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowBlend2, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowBlend3, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTint_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the six screen-tint values from a replay frame.
 *
 * For scale R/G/B and offset R/G/B in turn, reads 4 bytes into the value and 4 into m_wpTravelDistance (+0x0),
 * through the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_ScreenTint::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_ScreenTintScaleR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintScaleG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintScaleB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintOffsetR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintOffsetG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintOffsetB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SkyBox_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads m_SkyBoxRotation and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's
 * virtual read (slot 2 of its vtable, cReplayFramePtr_read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_SkyBox_writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_SkyBox::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SkyBoxRotation, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Sun_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the nine sun values from a replay frame.
 *
 * For pitch, yaw, colour R/G/B, intensity, type, lens intensity and radius in turn, reads 4 bytes into the value and
 * 4 into m_wpTravelDistance (+0x0), through the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Sun::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SunPitchOffset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunYawOffset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunColorR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunColorG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunColorB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunType, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LensIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunRadius, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Surface_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads m_SnowSparkleDensity and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's
 * virtual read (slot 2 of its vtable, cReplayFramePtr_read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_Surface_writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Surface::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SnowSparkleDensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Lighting_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the lighting values from a replay frame.
 *
 * Reads the four 8-byte irradiance names (+0x8, +0x18, +0x28, +0x38) and the ambient and rim intensity offsets
 * (+0x48, +0x50), each followed by 4 bytes into m_wpTravelDistance (+0x0), through the frame's slot 2 (read); the
 * m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Lighting::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_LightIrradianceName, 8);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ShadowIrradianceName, 8);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_TunnelIrradianceName, 8);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ObjectIrradianceName, 8);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_AmbientLightIntensityOffset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_RimLightIntensityOffset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Weather_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the 19 weather values from a replay frame.
 *
 * For each value (+0x8 to +0x98 in steps of 8) reads 4 bytes into it and 4 into m_wpTravelDistance (+0x0), through
 * the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Weather::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SnowIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FlakeSize, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_WindIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_WindRotation, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_PlayerWindIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_Temperature, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlurries, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowGravityMultiplier, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffItensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffWindIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightningChance, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlakeColourA, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlakeColourR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlakeColourG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlakeColourB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffColourA, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffColourR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffColourG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffColourB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Danger_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the danger values from a replay frame.
 *
 * Reads 4 bytes into m_Level, 4 into m_wpTravelDistance (+0x0), then m_PointRate and m_wpTravelDistance again,
 * through the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Danger::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_Level, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_PointRate, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_MusicTrigger_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the music-trigger values to a replay frame.
 *
 * Writes m_Type, m_wpTravelDistance (+0x0), m_Value and m_wpTravelDistance again, 4 bytes each, through the frame's
 * slot 1 (write). The m_last targets are not saved: the second word of each pair is always the travel distance.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_MusicTrigger::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_Type, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_Value, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Mix_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes m_MixPreset and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual write
 * (slot 1 of its vtable, cReplayFramePtr_write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl; tWPInGameData_Mix_readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Mix::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_MixPreset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Ambience_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes m_BankID and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual write (slot
 * 1 of its vtable, cReplayFramePtr_write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl; tWPInGameData_Ambience_readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Ambience::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_BankID, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Speech_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes m_SpeechID and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual write
 * (slot 1 of its vtable, cReplayFramePtr_write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl; tWPInGameData_Speech_readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Speech::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SpeechID, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Camera_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes m_DrawDistance and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual write
 * (slot 1 of its vtable, cReplayFramePtr_write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl; tWPInGameData_Camera_readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Camera::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_DrawDistance, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Fog_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the six fog values to a replay frame.
 *
 * For density, near, far and colour R/G/B in turn, writes the value and then m_wpTravelDistance (+0x0), 4 bytes each,
 * through the frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Fog::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_FogDensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogNear, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogFar, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogColourR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogColourG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogColourB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_LightGlow_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the seven light-glow values to a replay frame.
 *
 * For each value (+0x8 to +0x38 in steps of 8) writes it and then m_wpTravelDistance (+0x0), 4 bytes each, through
 * the frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_LightGlow::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_LightGlowCutoff, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowCutoffScale, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowCopyIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowSourceIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowFrameIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowBlend2, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowBlend3, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_ScreenTint_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the six screen-tint values to a replay frame.
 *
 * For scale R/G/B and offset R/G/B in turn, writes the value and then m_wpTravelDistance (+0x0), 4 bytes each,
 * through the frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_ScreenTint::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_ScreenTintScaleR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintScaleG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintScaleB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintOffsetR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintOffsetG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintOffsetB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_SkyBox_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes m_SkyBoxRotation and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual
 * write (slot 1 of its vtable, cReplayFramePtr_write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl; tWPInGameData_SkyBox_readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_SkyBox::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SkyBoxRotation, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Sun_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the nine sun values to a replay frame.
 *
 * For pitch, yaw, colour R/G/B, intensity, type, lens intensity and radius in turn, writes the value and then
 * m_wpTravelDistance (+0x0), 4 bytes each, through the frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Sun::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SunPitchOffset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunYawOffset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunColorR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunColorG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunColorB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunType, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LensIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunRadius, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Surface_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes m_SnowSparkleDensity and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual
 * write (slot 1 of its vtable, cReplayFramePtr_write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl; tWPInGameData_Surface_readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Surface::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SnowSparkleDensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Lighting_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the lighting values to a replay frame.
 *
 * Writes the four 8-byte irradiance names (+0x8, +0x18, +0x28, +0x38) and the ambient and rim intensity offsets
 * (+0x48, +0x50), each followed by the 4-byte m_wpTravelDistance (+0x0), through the frame's slot 1 (write); the
 * m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Lighting::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_LightIrradianceName, 8);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ShadowIrradianceName, 8);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_TunnelIrradianceName, 8);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ObjectIrradianceName, 8);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_AmbientLightIntensityOffset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_RimLightIntensityOffset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Weather_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the 19 weather values to a replay frame.
 *
 * For each value (+0x8 to +0x98 in steps of 8) writes it and then m_wpTravelDistance (+0x0), 4 bytes each, through
 * the frame's slot 1 (write). The m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Weather::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SnowIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FlakeSize, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_WindIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_WindRotation, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_PlayerWindIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_Temperature, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlurries, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowGravityMultiplier, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffItensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffWindIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightningChance, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlakeColourA, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlakeColourR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlakeColourG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlakeColourB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffColourA, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffColourR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffColourG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffColourB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("bx/seg_1BA100", tWPInGameData_Danger_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the danger values to a replay frame.
 *
 * Writes m_Level, m_wpTravelDistance (+0x0), m_PointRate and m_wpTravelDistance again, 4 bytes each, through the
 * frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Danger::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_Level, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_PointRate, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif
