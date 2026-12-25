#ifndef WORLDPAINTER_WORLDPAINTERMAN_H
#define WORLDPAINTER_WORLDPAINTERMAN_H

// cWorldPainterMan: the world painter's manager, one per world (cWorld::m_pWorldPainterMan, world/world.h; reached
// in retail as SSXApp->Game->World->m_pWorldPainterMan or cWorld::m_pTheWorld->m_pWorldPainterMan). It owns one
// cWorldPainterSection per world section (m_pCache, sized by cWorld::load through init); each section holds that
// section's streamed world-painter data (tWPHeader, worldpainter/worldpainterlayer.h). Queries
// (cWorldPainterQuery, worldpainter/worldpainterquery.h) read the section in cWorldPainterMan::m_iCurrSection.
//
// Sizes [R]: cWorldPainterMan 0x8 (cWorld::cWorld: cMemMan_alloc(8, "cWorldPainterMan")); cWorldPainterSection 0xC
// (init's new[]: n * 12 + 0x10 bytes, tag "cWorldPainterMan", 12-byte stride everywhere). On Tour: 0x8 / 0xC, same
// members and offsets. No vtables, no bases. EA's source: d:/ssx/code/source/worldpainter/worldpainterman.h and
// worldpainterman.cpp (preview asserts "m_pWPHeader", "m_pCache", "( uiSectionID >= 0 ) && ( uiSectionID <
// m_uiNumSections )", "m_iStreamed == false", "!m_pWPHeader", "m_iState == kWPSection_Unloaded",
// "( m_iState == kWPSection_Resolved ) || ( m_iState == kWPSection_Loaded )", "m_iState == kWPSection_Loaded",
// "getNumWPLayers() == kWPLT_NumLayers", "SSXApp->getGame()->getWorld()->getWorldPainterMan()").
// Methods (both classes, worldpainterman.cpp = retail 0x002BB100-0x002BC500 in worldpainter/worldpainterman, plus
// reset and getQuery
// in the worldpainter splits): see methods.txt.
//
// Statics (not declared here: the .cpp files declare these D_ symbols with differing types):
//   cWorldPainterMan::m_iCurrSection = cWorldPainterMan_m_iCurrSection (unsigned int; [O] static member; [U] read by queryPosition
//   cWorldPainterQuery_queryPosition and render cWorldPainterMan_render; cRenderStateMan_update reads it too).
//
// A FLAT layout, like main/game.h. Evidence tags:
//   [R] retail's constructors cWorldPainterMan::cWorldPainterMan and cWorldPainterSection_cWorldPainterSection, init
//       cWorldPainterMan_init, the allocation sizes above;
//   [P] the July 2003 preview's assert strings (worldpainterman.h / worldpainterman.cpp);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (cWorldPainterMan, cWorldPainterSection): same members, same offsets.

#include "layout.h"
#include "bx/memory.h"

struct cBXString;
#include "worldpainter/worldpainterlayer.h"

// cWorldPainterSection::m_iState values ([P] names; 1 is set while the async file read runs, name unknown).
//   0 kWPSection_Unloaded   ctor, unload
//   1 (loading)             load(szFileName) with a valid async handle
//   2 kWPSection_Loaded     update when the read completes, load(pData), load(szFileName) on a failed open
//   3 kWPSection_Resolved   resolve
enum eWPSectionState {
    kWPSection_Unloaded = 0,
    kWPSection_Loading = 1,         // name ours
    kWPSection_Loaded = 2,
    kWPSection_Resolved = 3
};


struct cWorldPainterSection {
    short m_iState;                 // 0x0 [O]; [P] "m_iState == kWPSection_Unloaded" etc.; [R] ctor 0; [U] update,
                                    //       load, unload, resolve; queryPosition requires 3 (kWPSection_Resolved)
    short m_iStreamed;              // 0x2 [O]; [P] "m_iStreamed == false"; [R] ctor 0; [U] load(szFileName) 0,
                                    //       load(pData) 1; unload/dtor free m_pWPHeader only when 0
    int m_iAsyncHandle;             // 0x4 [O]; [R] ctor -1; [U] load(szFileName) stores the async file handle,
                                    //       update polls and releases it
    tWPHeader* m_pWPHeader;         // 0x8 [O]; [P] "m_pWPHeader", "!m_pWPHeader"; [R] ctor 0; [U] update allocates it,
                                    //       load(pData) stores pData, resolve relocates it, queryPosition/render read it

    // Methods bound to their retail symbols by asm labels.
    void load1(unsigned int sectionId, tWPHeader* wpData) __asm__("cWorldPainterSection_load1");
    void unload() __asm__("cWorldPainterSection_unload");
    void resolve() __asm__("cWorldPainterSection_resolve");
    void update() __asm__("cWorldPainterSection_update");
    void load(const cBXString& fileName) __asm__("cWorldPainterSection_load");

    // Constructor (bound to its retail symbol) / destructor (g++ 2.95 names it _$_<n>cX).
    cWorldPainterSection() __asm__("cWorldPainterSection_cWorldPainterSection");
    ~cWorldPainterSection();
    static void operator delete(void* p) { operator_delete((int*)p); }
    // [R] cWorldPainterMan_init allocates the sections with operator_new__FUi (size, tag, flags, d), behind an array
    // cookie 0x10 bytes before them; delete[] frees the block with cMemMan_free.
    static void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
    static void operator delete[](void* p) { cMemMan_free(p); }
};

CHECK_OFFSET(cWorldPainterSection, m_iState, 0x0);
CHECK_OFFSET(cWorldPainterSection, m_iStreamed, 0x2);
CHECK_OFFSET(cWorldPainterSection, m_iAsyncHandle, 0x4);
CHECK_OFFSET(cWorldPainterSection, m_pWPHeader, 0x8);
CHECK_SIZE(cWorldPainterSection, 0xC);

struct cQuadTree;
struct t4Vector;
struct tBxVertex;
struct tQuadTreeNode;
struct tWorldPainterQuery;
struct tWorldPainterRegionType;


struct cWorldPainterMan {
    unsigned int m_uiNumSections;   // 0x0 [O]; [P] "( uiSectionID >= 0 ) && ( uiSectionID < m_uiNumSections )";
                                    //       [R] init stores iNumSections; [U] update's loop bound (unsigned compare)
    cWorldPainterSection* m_pCache; // 0x4 [O]; [P] "m_pCache"; [R] ctor 0, init new[] (count cookie at m_pCache[-0x10 bytes]);
                                    //       [U] load/unload index it by section id; queryPosition/render use m_pCache[m_iCurrSection]

    // Methods bound to their retail symbols by asm labels.
    void init(int n) __asm__("cWorldPainterMan_init");
    void update() __asm__("cWorldPainterMan_update");
    void load(unsigned int sectionId, const cBXString& fileName) __asm__("cWorldPainterMan_load");
    void load1(unsigned int sectionId, tWPHeader* wpData) __asm__("cWorldPainterMan_load1");
    void render1(cQuadTree* tree, const tQuadTreeNode* node, tBxVertex* verts, t4Vector& lo, t4Vector& hi)
        __asm__("cWorldPainterMan_render1");
    static void reset() __asm__("cWorldPainterMan_reset__FPv");
    tWorldPainterQuery* getQuery(const tWorldPainterRegionType& type)
        __asm__("cWorldPainterMan_getQuery__FPvP19cWorldPainterManArg");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cWorldPainterMan();
    ~cWorldPainterMan();
    static void operator delete(void* p) { operator_delete((int*)p); }

    static int m_iCurrSection __asm__("cWorldPainterMan_m_iCurrSection");
};

CHECK_OFFSET(cWorldPainterMan, m_uiNumSections, 0x0);
CHECK_OFFSET(cWorldPainterMan, m_pCache, 0x4);
CHECK_SIZE(cWorldPainterMan, 0x8);

extern "C" void cWorldPainterManRender();

#endif /* WORLDPAINTER_WORLDPAINTERMAN_H */
