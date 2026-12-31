// pc/ctm/eventvote.h: online Conquer the Mountain, a co-op career event's End Event and Restart Event: a vote of both
// riders (round COCHAL, 2026-12-30; docs/online/CTM3_TECH.md 11). Host build only; inert outside a co-op event segment.
#ifndef PC_CTM_EVENTVOTE_H
#define PC_CTM_EVENTVOTE_H

#ifdef __cplusplus
extern "C" {
#endif

struct PcCard;

/** What is asked. */
enum PcCtmEventVoteWhat { kPcCtmVoteNone = 0, kPcCtmVoteEnd = 1, kPcCtmVoteRestart = 2 };

/** An event's "boundary quit" argument when nobody leaves (ssx3hub/career_sessions.py: CTM_VOTE_END, _RESTART). */
enum PcCtmQuitArg { kPcCtmQuitVoteEnd = 16, kPcCtmQuitVoteRestart = 17 };

/** The vote: simulation state, in event.cpp's page (rolled back and hashed with it). */
struct PcCtmEventVote {
    int rider;                      ///< who asks (0, 1), -1 no vote open
    int what, tick;                 ///< PcCtmEventVoteWhat, the race tick it opened at
    int chord;                      ///< ticks in a row the partner has held Cross and Triangle together
    int tri;                        ///< the partner's Triangle: 0 up, 1 pressed alone, 2 not a No (held before, Cross too)
    int outRider, outWhat, outcome, end;    ///< the last one's: 1 yes / 2 no / 3 none, the race tick it closed at
    int apply, applyTick;           ///< an accepted one (PcCtmEventVoteWhat) and the race tick it is done at
};

/** A co-op event segment starts (@p v, cleared) or ends (null). */
void PcCtmEventVoteBegin(struct PcCtmEventVote* v);
/** 1 while the pause menu shows End Event and Restart Event (@p what; pc/net/pause.cpp). */
int PcCtmEventVoteRow(int what);
/**
 * The server (pc/net/netgame.cpp), before a frame closes: slot @p slot may ask @p what now. Its grant is the frame's
 * flag of that slot (kNetSlotRestart, kNetSlotEndEvent): simulation input, so the input log, a re-run and a player who
 * catches up have it. @return 1, or 0 with @p why (may be null) in words
 */
int PcCtmEventVoteCan(int slot, int what, const char** why);
/**
 * Race tick @p t's closed frame, its human slots' flags @p flags (every machine; the server, a client's confirmed
 * frames, a re-run's log): a vote opens kPcMatchCommitTicks later, past any tick a client predicts; with the partner's
 * rider on the server's bot in that frame it is accepted at once. @return 1 when a co-op event took the flags
 */
int PcCtmEventVoteSeen(const unsigned char* flags, int t);
/**
 * Each tick's end of a co-op event (event.cpp; re-simulated ones too): an ask due opens, the partner's answer is read
 * from its pad as the simulation fed it. Yes: Cross and Triangle held together half a second (each alone is the jump
 * and the handplant); No: Triangle alone; 15 s: no answer. @return what is done at this tick (PcCtmEventVoteWhat), or 0
 */
int PcCtmEventVoteTick(void);
/** The heat ended (a tick's end): a vote open or accepted goes with it. @return what an accepted one asked, or 0 */
int PcCtmEventVoteHeatEnd(void);
/** This screen's card of the vote (pc/net/teamui.h; world.cpp's PcCtmGateCard). @return 1 when it shows */
int PcCtmEventVoteCard(struct PcCard* c);

#ifdef __cplusplus
}
#endif

#endif /* PC_CTM_EVENTVOTE_H */
