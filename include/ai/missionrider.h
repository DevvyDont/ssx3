#ifndef AI_MISSIONRIDER_H
#define AI_MISSIONRIDER_H
#pragma interface

// cMissionRider: the scripted "mission" rider of a big challenge / mission event (at most one: cAI::MissionRiders[1],
// ai/ai.h +0x70). It is a cPlayer driven by the playback input (cAI::initMissionRiders sets Input = PlaybackMan +0x6C,
// Pad = 0) and adds no data of its own.
// EA's source file is not known (no preview assert names it; On Tour has it in ai/all_in_one_ai.cpp); the header path
// follows the units that use it (ai/ai.cpp builds it, ai/control/handplantcontrol.cpp holds its destructor).
// Size 0x1950 [R]: cAI::initMissionRiders allocates it with cMemMan_alloc(6480, "MissionRider", 0x80000000, 0) and runs
// its (inlined) constructor: the 31 virtual-base pointers = this + 0xE10, cRider::cRider(this + 0xE10), cPlayer_cPlayer(this, 0),
// then the cRider base's vtables _vt$13cMissionRider$6cRider (cMissionRider_cRider_vtbl, at Rider + 0x6C0), cRider_cScriptObjRider_vtbl (+0x6D0) and
// _vt$13cMissionRider$13cScriptObject (cMissionRider_cScriptObject_vtbl, +0x6E8), and cPlayer's own vtable cPlayer_vtbl at 0xDE8 (cMissionRider
// overrides none of cPlayer's three virtuals). Destructor cMissionRider__cMissionRider (0x1446F8).
// Bases (On Tour: class cMissionRider : cPlayer; cPlayer : cRiderHandler with cRider a virtual base): cPlayer's layout
// (ai/player.h), nothing of its own. [R] the inlined ctor in cAI::initMissionRiders and the dtor
// cMissionRider__cMissionRider (sw cPlayer_vtbl at 0xDE8), the allocation size.

#include "layout.h"
#include "vtable.h"
#include "ai/player.h"

class cMissionRider : public cPlayer {
public:
    // [R] the constructor is inline: cAI::initMissionRiders expands it (written out, as `#pragma interface` would
    // not synthesize the implicit one here). [R] _$_13cMissionRider (ai/control/handplantcontrol.cpp).
    cMissionRider() {}
    ~cMissionRider();
};

CHECK_SIZE(cMissionRider, 0x1950);
RETAIL_VTABLE_ALIAS("_vt$13cMissionRider", "cPlayer_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cMissionRider$6cRider", "cMissionRider_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cMissionRider$13cScriptObject", "cMissionRider_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cMissionRider$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif /* AI_MISSIONRIDER_H */
