/**
 * @file jampickups.h
 * @brief A Jam's own pickups on SSX 3's courses (round JP; docs/online/MODES_ONLINE.md section 13). Host build only.
 *
 * The state lives in the format's page (pc/net/format.cpp, the rollback set): per pickup instance the slots that took
 * it in the heat, and the pickups in flight to a rider (the magnet's chase, one per rider and pickup).
 */
#ifndef PC_NET_JAMPICKUPS_H
#define PC_NET_JAMPICKUPS_H

enum {
    kPcJamPickups = 128,        ///< pickup instances a heat can track (a trick course has 6-51, collectibles 2-30)
    kPcJamFlights = 24,         ///< pickups in flight at once (a flight lasts about 0.2 s)
};

/** One pickup instance: the slots that took it in this heat. */
struct PcJamPickup {
    unsigned int rid;           ///< the instance's resource id (section | index << 8)
    unsigned int taken;         ///< bit k: slot k took it
};

/** A pickup in flight to one rider (cMagnetModifier's chase, per rider). */
struct PcJamFlight {
    unsigned int rid;           ///< the instance's resource id
    int slot;                   ///< the rider's slot + 1; 0: a free entry
    float off[3];               ///< the pickup's position in flight (the magnet's Offset)
    float time;                 ///< seconds since the catch (the magnet's Time)
    float speed;                ///< the magnet's Speed
};

/** The rollback state (inside the format's page). */
struct PcJamPickups {
    int n;                                  ///< entries used in pickup[]
    struct PcJamPickup pickup[kPcJamPickups];
    struct PcJamFlight flight[kPcJamFlights];
};

#ifdef __cplusplus
extern "C" {
#endif

/** pc/net/format.cpp: the state in a Jam, else null. */
struct PcJamPickups* PcNetFormatJamPickups(void);
/** pc/net/format.cpp: the slot of rider @p aiIndex in a Jam, else -1. */
int PcNetFormatJamSlot(int aiIndex);
/** pc/net/format.cpp: the slot whose view this machine shows in a Jam (the watched rider's, else the local), or -1. */
int PcNetFormatJamShownSlot(void);
/** pc/net/format.cpp: slot @p slot's rider index, or -1. */
int PcNetFormatJamRider(int slot);

/** Hook tick_end (pc/hooks.cpp; re-simulated ticks too): the flights step and land. */
void PcNetJamPickupsTick(struct cGame* game);
/** Hook track_particles_render (pc/tracks/particles.cpp): the shown rider's take bursts (round PM, fork issue #39). */
void PcNetJamPickupsRender(struct cGame* game);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_JAMPICKUPS_H */
