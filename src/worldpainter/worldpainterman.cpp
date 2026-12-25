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
INCLUDE_ASM("worldpainter/worldpainterman", operatorNotEqual__12tWPNameFieldP12tWPNameField);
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
INCLUDE_ASM("worldpainter/worldpainterman", __16cWorldPainterMan);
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
INCLUDE_ASM("worldpainter/worldpainterman", _$_16cWorldPainterMan);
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
INCLUDE_ASM("worldpainter/worldpainterman", init__16cWorldPainterMani);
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
INCLUDE_ASM("worldpainter/worldpainterman", update__16cWorldPainterMan);
#ifdef SKIP_ASM
extern "C" void update__20cWorldPainterSection(cWorldPainterSection*);
/**
 * Updates every world-painter section: calls cWorldPainterSection::update on each of the m_uiNumSections entries of m_pCache.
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
INCLUDE_ASM("worldpainter/worldpainterman", cWorldPainterMan_load);
#ifdef SKIP_ASM
/**
 * Starts loading a section's world-painter file: m_pCache[@p sectionId].load(@p fileName) via cWorldPainterSection::load.
 *
 * @param sectionId  the section index into m_pCache (12-byte cWorldPainterSection entries)
 * @param fileName  the file name (a cBXString, passed through to cWorldPainterSection::load)
 */
void cWorldPainterMan::load(unsigned int sectionId, const cBXString& fileName)
{
    m_pCache[sectionId].load(fileName);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterman", load1__16cWorldPainterManUiP9tWPHeader);
#ifdef SKIP_ASM
extern "C" void load1__20cWorldPainterSectionUiP9tWPHeader(cWorldPainterSection* section, int sectionId, tWPHeader* wpData);
/**
 * Installs already-loaded world-painter data for a section: m_pCache[@p sectionId] gets it through cWorldPainterSection::load1.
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
INCLUDE_ASM("worldpainter/worldpainterman", __20cWorldPainterSection);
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
INCLUDE_ASM("worldpainter/worldpainterman", _$_20cWorldPainterSection);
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
INCLUDE_ASM("worldpainter/worldpainterman", update__20cWorldPainterSection);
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
INCLUDE_ASM("worldpainter/worldpainterman", load__20cWorldPainterSectionRC9cBXString);
#ifdef SKIP_ASM
extern "C" int ASYNCFILE_load_B4D8(const char*, int) __asm__("ASYNCFILE_load");
/**
 * Starts an asynchronous load of a section's world-painter file.
 *
 * Clears m_iStreamed, builds the path str_bar_d + the name (cBXString_operatorPlus2), appends str_swp (".swp", cBXString_operatorPlus1)
 * and opens it with ASYNCFILE_load; the handle goes to m_iAsyncHandle. m_iState becomes 1 (loading, finished by
 * cWorldPainterSection::update) for a positive handle, else 2 (kWPSection_Loaded, with no data).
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
INCLUDE_ASM("worldpainter/worldpainterman", load1__20cWorldPainterSectionUiP9tWPHeader);
#ifdef SKIP_ASM
extern "C" void resolve__20cWorldPainterSection(cWorldPainterSection*);

/**
 * Installs already-loaded data in a section and resolves it.
 *
 * Sets m_iStreamed (the section does not own the data), m_iState to 2 (kWPSection_Loaded) and m_pWPHeader to
 * @p wpData, then relocates it with cWorldPainterSection::resolve. @p sectionId is not used.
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
INCLUDE_ASM("worldpainter/worldpainterman", unload__20cWorldPainterSection);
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
INCLUDE_ASM("worldpainter/worldpainterman", resolve__20cWorldPainterSection);
#ifdef SKIP_ASM
extern "C" void cWorldPainterLayer_resolve_B5F0(int p) __asm__("resolve__18cWorldPainterLayer");

struct sReloc_B5F0 {
    int magic;          // 0x0 (0x10 once relocated)
    int count;          // 0x4
    int offs[1];        // 0x8
};


/**
 * Relocates a section's loaded data and marks it resolved.
 *
 * A header whose version word is not tWPHeader::kVersion is dropped (freed with cMemMan_free unless m_iStreamed). For a
 * valid header, each of its layer slots becomes header + offset and is resolved with cWorldPainterLayer::resolve, or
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
INCLUDE_ASM("worldpainter/worldpainterman", cWorldPainterManRender);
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
INCLUDE_ASM("worldpainter/worldpainterman", cWorldPainterMan_render);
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
extern "C" void cWorldPainterMan_render1_B6E0(cWorldPainterMan_B6E0*, cQuadTree_B6E0*, char*, tBxVertex_B6E0*, t4Vector_B6E0*, t4Vector_B6E0*) __asm__("render1__16cWorldPainterManP9cQuadTreePC13tQuadTreeNodeP9tBxVertexR8t4VectorT4");

extern "C" void cWorldPainterMan_render_impl(cWorldPainterMan_B6E0* self) __asm__("cWorldPainterMan_render");
/**
 * Debug-draws the quad tree of the current section's selected world-painter layer.
 *
 * Only while cVisualEffectsTest::m_Enable is set. Takes m_pCache[cWorldPainterMan::m_iCurrSection] and its layer
 * cVisualEffectsTest::m_LayerId (clamped to the header's layer count). If that layer has a quad tree, pushes a default
 * draw state on cGraphicsMan_TheGraphicsMan, fills five green opaque vertices, builds the tree's corner rectangle
 * (min = the tree's min x/y; max = min + 32768 / scale, all truncated to whole numbers) and walks the tree from its
 * root with cWorldPainterMan::render1, then pops the draw state.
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
INCLUDE_ASM("worldpainter/worldpainterman", render1__16cWorldPainterManP9cQuadTreePC13tQuadTreeNodeP9tBxVertexR8t4VectorT4);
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
        t4Vector mid = (lo + hi) / 2.0f;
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
        verts[0].p = corner;
        corner.x = hi.x;
        corner.y = lo.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        verts[1].p = corner;
        corner.x = hi.x;
        corner.y = hi.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        verts[2].p = corner;
        corner.x = lo.x;
        corner.y = hi.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        verts[3].p = corner;
        corner.x = lo.x;
        corner.y = lo.y;
        corner.z = cam.z;
        corner.w = 1.0f;
        verts[4].p = corner;
        ps2GraphicsMan->RenderLineStrip(5, verts, 0);
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterman", func_002BBBF8);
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
INCLUDE_ASM("worldpainter/worldpainterman", func_002BBC38);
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
INCLUDE_ASM("worldpainter/worldpainterman", func_002BC4E0);
#ifdef SKIP_ASM
extern "C" void func_002BBC38(int, int);

/**
 * Runs func_002BBC38(1, 0xFFFF): a global constructor entry.
 */
extern "C" void func_002BC4E0(void) {
    func_002BBC38(1, 0xFFFF);
}
#endif
