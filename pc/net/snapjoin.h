// pc/net/snapjoin.h: a co-op career's snapshot join (round K12b; docs/online/CTM3_TECH.md 5.6). A co-op rider whose
// process died in a world segment comes back in a new process from its partner's newest hash-confirmed snapshot,
// relayed by the server, instead of both reloading; K12's regroup is the fallback whenever a step fails.
//
// The steps: the new process connects with its slot's token (kNetConnJoin) and the server, its rider drop-parked,
// answers kNetAcceptJoin and sends it no frames. It loads the segment from its descriptor, asks the server for the
// world's section commits and replays them from its own disc (the same sections in the same blocks: no section data
// travels), then sends the partner (through the server) the hashes of its rollback set's 4 KB blocks. The partner
// picks its newest snapshot past the park and the last commit's settle, sends its own hashes and copies the blocks
// that differ; the joiner sends the hashes of their 16-byte chunks, the partner the chunks that differ (a copy
// instruction for one the joiner holds in those blocks, a zero, or the bytes). The joiner checks every length and
// index, writes only its own set's blocks (never free section memory), refuses bytes in its section blocks that equal
// what its own load put there (disc bytes), checks every block's hash against the partner's, puts the state back at
// a frame's entry (PcRollbackJoinApply) and catches up from the snapshot's tick on the server's frames. The server
// then unparks the rider (kPcCtmCmdUnparkAt) once its player drives again.
#ifndef PC_NET_SNAPJOIN_H
#define PC_NET_SNAPJOIN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct PcNetServer;
struct PcNetClient;
struct PcNetJoinMsg;
struct cGame;

/** PcSnapJoinServerState's answers. */
enum {
    kPcSnapJoinNone = 0,
    kPcSnapJoinJoining = 1,         ///< its new process loads, replays or exchanges (the partner rides on)
    kPcSnapJoinRestored = 2,        ///< restored: its rider unparks once its player drives again
    kPcSnapJoinFailed = 3           ///< a step failed: the regroup (K12's fallback)
};

/** The server's JOIN messages from human slot @p slot (session.cpp's callback). */
void PcSnapJoinServerIn(struct PcNetServer* s, int slot, const struct PcNetJoinMsg* m, uint64_t nowNs);
/** 1 when slot @p slot's new process may take its slot back by a snapshot join (session.cpp's callback). */
int PcSnapJoinWanted(int slot);
/** The server's frame: time-outs, the end of a join once its rider rides again. */
void PcSnapJoinServerFrame(struct PcNetServer* s, uint64_t nowNs);
/** Slot @p slot's join on the server (kPcSnapJoin*). */
int PcSnapJoinServerState(int slot);

/** A client's JOIN messages from the server (session.cpp's callback): the joiner's and the partner's. */
void PcSnapJoinClientIn(struct PcNetClient* c, const struct PcNetJoinMsg* m, uint64_t nowNs);
/**
 * A started client's frame (pc/net/netgame.cpp ClientFrame): the joiner's steps and the partner's service.
 * @return 0 the frame runs as usual; 1 skipped (drawn, not simulated); 2 the joiner's replay: the tick runs on
 *         neutral pads (no input sent, no frame needed)
 */
int PcSnapJoinClientFrame(struct PcNetClient* c, struct cGame* game, uint64_t nowNs);
/** Round LODGE1: a lodge visit's longest in ticks (the server keeps its frames that long): past it, the regroup. */
int PcSnapJoinLodgeTicks(void);
/** A new session of this process (netgame.cpp's client open): no join under way, none done. */
void PcSnapJoinSessionNew(void);
/**
 * Round LODGE1: this client leaves its rider in the segment for the lodge: its newest hash-confirmed snapshot kept
 * whole, for its return to the same segment in the same process (nothing from the partner). @return 1 kept
 */
int PcSnapOwnKeep(struct PcNetClient* c, struct cGame* game);
/**
 * Round LODGE1, the server: rider @p p's visit @p ver (pc/ctm/ctm.h PcCtmSwapGive) goes to the game that rides on, and
 * to its own once that has restored its snapshot; PcSnapGivesHeld: 1 when both hold all they were told (the rider may
 * ride again); PcSnapGiveFailed: slot @p slot's career cannot come: its return is the regroup.
 */
void PcSnapGiveCareer(int p, int ver);
void PcSnapGiveFailed(int slot);
int PcSnapGivesHeld(void);
/** 1 while this process joins (its own ticks are not the session's yet: no inputs, hashes or snapshots). */
int PcSnapJoinJoining(void);
/** pc/net/freeride.cpp, a joiner's replay: its sections as its own disc loaded them (the section check's reference). */
void PcSnapJoinSectionsLoaded(struct cGame* game);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_SNAPJOIN_H */
