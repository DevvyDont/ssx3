#ifndef WORLD_RESOURCEID_H
#define WORLD_RESOURCEID_H

#include "layout.h"

// tResourceID: a world resource handle, one word: the section in the low 8 bits, the resource's index in that
// section's tables in the high 24 (0xFF = the shared table). Invalid() is 0xFFFFFFFF.
// Name and bitfield: [P] the preview's asserts "RID.m_bfRID.m_uiSectionID < cWorldCache::mp_DataHeader->
// m_uiNumSections" (an inline of this header), "instId.m_bfRID.m_uiUID < (unsigned int)NumInstances",
// "FlashInst[index] != tResourceID::Invalid()", "instanceid != tResourceID::Invalid()", and its mangled
// ...PC11tResourceID parameters; [O] On Tour struct tResourceID : _tResourceID (0x4, an anonymous union), with
// operator==, operator!=, tResourceID(), tResourceID(unsigned int rid),
// tResourceID(unsigned int sid, unsigned int uid),
// static Invalid(). Bit order: [U] the matched HandleToModel_229910 (src/main/ssxapp.cpp) and tResourceID_352810
// (src/object/instanceman.cpp) views read m_uiSectionID as the low byte. EA's header for it is not known; it sits here
// because the world cache resolves it (flattened: the base's union is inline).
// operator== / != compare the whole word ([U] cWorldLightMan's overlap-node search: one word compare against -1, the
// view tResourceID_5A70); the word member's name is not known (m_uiRID is ours; [U] cMultiParticle::render and
// cRailManNode::disableRail / enableRail split one loaded word into section (& 0xFF) and index (>> 8)).
struct tResourceID {
    union {
        struct {
            unsigned int m_uiSectionID : 8; // [P] asserts above; [U] the low byte (the section)
            unsigned int m_uiUID : 24;      // [P] asserts above; [U] the high 24 bits (the index)
        } m_bfRID;                          // 0x0 [P] "RID.m_bfRID.m_uiSectionID"
        unsigned int m_uiRID;               // 0x0 the whole word (On Tour tResourceID(unsigned int rid) stores it)
    };

    tResourceID() { m_uiRID = 0xFFFFFFFF; }             // [O]; [U] the script functions' blocks, cFloatRail's elements
    tResourceID(unsigned int rid) { m_uiRID = rid; }    // [O]
    tResourceID(unsigned int sid, unsigned int uid)     // [O]
    {
        m_bfRID.m_uiSectionID = sid;
        m_bfRID.m_uiUID = uid;
    }
    bool operator==(const tResourceID& a) const { return m_uiRID == a.m_uiRID; } // [O]
    bool operator!=(const tResourceID& a) const { return m_uiRID != a.m_uiRID; } // [O]
    static const tResourceID Invalid() { return tResourceID(0xFFFFFFFF); }      // [O] [P] "tResourceID::Invalid()"
    enum { kInvalidRID = 0xFFFFFFFF };                  // Invalid()'s word (name ours), for word compares
};

CHECK_OFFSET(tResourceID, m_bfRID, 0x0);
CHECK_OFFSET(tResourceID, m_uiRID, 0x0);
CHECK_SIZE(tResourceID, 0x4);

#endif /* WORLD_RESOURCEID_H */
