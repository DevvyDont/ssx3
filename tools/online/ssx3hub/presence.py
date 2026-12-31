"""Who is still there: the riders gone silent leave their queue, party and lobby (presence_tick), and what a restarted
game left behind is dropped.
"""
import time

from . import career_sessions, core, parties, trackvote


def leave_everything(acc):
    if acc.pending is not None:                 # round TV1: a vote (its party whole)
        trackvote.pending_leave(acc)
    if acc.ticket:
        core.S.queue[:] = [e for e in core.S.queue if e[0] is not acc]
        acc.ticket = None
    if acc.lobby:
        acc.lobby.remove(acc)


def drop_stale(acc, why, keep_race=True, boot=False):
    """Round HL (fork issue #6): what the account was in before this game (a restart, or a call made from the hub
    while the service still lists it elsewhere): its Quick Match search and its lobby, which passes to another member
    (or closes). With @p keep_race, a lobby whose race is under way with the account in it is kept for that race
    (Rejoin Race), and left at the race's end (the client no longer shows it). Round S2 (SOCIAL.md 4.8): @p boot (a
    restarted game) leaves its party (its search stops), unless the party's race it is in runs: kept for Rejoin event,
    it leaves at the race's end, before any vote (party_race_end). The hub's own calls never drop a party member here:
    a member's search, create and join are refused, a leader's from a lobby too (party_queue, lobby_join)."""
    p = getattr(acc, "party", None)
    if boot and p is not None:
        if keep_race and parties.race_running(acc) and p.leader.race is acc.race:
            acc.party_boot = True
            core.log(f"party {p.id}: {acc.id}'s game restarted ({why}); kept for its race, leaves at its end")
        else:
            parties.party_leave(acc, f"{acc.name} left the party", "You left the party: your game restarted")
    if acc.pending is not None:                 # round TV1: the vote it was in
        core.log(f"match {acc.pending.id}: {acc.name} leaves the vote ({why})")
        trackvote.pending_leave(acc)
    if acc.ticket:
        core.S.queue[:] = [e for e in core.S.queue if e[0] is not acc]
        acc.ticket = None
        core.log(f"queue: {acc.name}'s search from before dropped ({why})")
    lb = acc.lobby
    if lb is None:
        return
    if keep_race and lb.race is not None and (acc in lb.race.humans or acc in getattr(lb.race, "spectators", ())):
        acc.stale_lobby = lb
        core.log(f"lobby {lb.code}: {acc.name} is back ({why}); kept for the race under way, leaves at its end")
        return
    core.log(f"lobby {lb.code}: {acc.name}'s membership from before cleared ({why})")
    lb.remove(acc)


def presence_tick():
    """Round HL (fork issue #6): every second, an account with no event stream for --member-timeout s (a game
    closed, or its link lost) leaves its lobby (the host's part passes on: Lobby.remove) and its search. A lobby's
    race under way keeps its members (the race's own connection may be what is live: Rejoin Race); after it ends,
    they have the time-out again to come back."""
    while not core.STOP.is_set():
        time.sleep(1)
        with core.LOCK:
            career_sessions.ctm_lodge_sweep(time.monotonic())   # round COLODGE
        if core.ARGS.member_timeout > 0:
            with core.LOCK:
                presence_sweep(time.monotonic())


def presence_sweep(now):
    """presence_tick's work at time @p now (under LOCK; round PT: the monotonic clock's, as Account.seen). Round S2:
    the parties' time-outs first (party_timeouts: a member leaves its party, its search stops), then the lobbies' and
    the queue's (a party member's: its party's search stops, never part of an entry)."""
    for a in core.S.accounts.values():
        if a.events is not None:
            a.seen = now
    parties.party_timeouts(now)
    for lb in list(core.S.lobbies.values()):
        if lb.race is not None:
            continue
        for a in [m[0] for m in lb.members]:
            since = max(a.seen, lb.race_ended)
            if a.events is None and now - since > core.ARGS.member_timeout and a.lobby is lb:
                core.log(f"lobby {lb.code}: {a.name} removed: not connected for {now - since:.0f} s")
                lb.remove(a, why="You were away too long and left the lobby.")
    for a, _ in list(core.S.queue):
        if a.events is None and now - a.seen > core.ARGS.member_timeout and a.ticket and parties.party_of(a) is not None:
            core.log(f"queue: {a.id} removed: not connected for {now - a.seen:.0f} s (its party's search stops)")
            parties.party_leave(a, f"{a.name} lost connection", "You were away too long and left the party")
        if a.events is None and now - a.seen > core.ARGS.member_timeout and a.ticket:
            core.log(f"queue: {a.name} removed: not connected for {now - a.seen:.0f} s")
            core.S.queue[:] = [e for e in core.S.queue if e[0] is not a]
            a.ticket = None
