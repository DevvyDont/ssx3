"""The ranked rating: the model's math, rank points and tiers, the seasons, the rating of a race when it ends, and the
replay of a season from the records (docs/online/RANKED.md 3, 7).
"""
import json
import math
import time

from . import core, courses, levels, matchmaking, parties, ranked_queue, records


RANKED_GATE = 5                         # the ranked unlock's level in the alpha season (Q-R2b; 10 from the public)
RANKED_PARAMS = {"model": "bt", "mu0": 25.0, "sigma0": 25.0 / 3, "beta": 25.0 / 6, "kappa": 0.0001, "tau": 0.2,
                 "tau_idle": 1.0, "rp_per_mu": 40.0, "mu_at_0": 6.25, "lam": 0.75, "alpha": 0.15, "w0": 14, "w1": 2,
                 "placement": 5, "champion_rp": 1500, "gate_opponents": 8, "gate_matches": 20,
                 "ranked_level": RANKED_GATE,   # a season's parameters (RANKED.md 3.2-3.5; seasons.params; R2 rates)
                 "min_gain": 3, "max_step": 60, "place_k": 0.5, "place_cap": 1200,     # round R2: the points' clamps,
                 "placement_reset": 3, "reset_keep": 0.75, "reset_sigma": 4.0,         # placement, the soft reset
                 "gap_p": 0.95, "gap_cap": 5,   # round UR (19.2): a winner given P >= gap_p gains gap_cap at most
                 "gap_min": 1,                  # round RP (19.2): ... and at least gap_min (None: UR's, no floor)
                 "half_min": 1,                 # round RP2 (23): above the middle +half_min at least, below it
                                                # -half_min at most; the exact middle free (None: 3.3's, round RP's)
                 "guard_day": 5}                # round UR (19.2): a pair's first 5 lobby results a day count


# ---- round R2 (docs/online/RANKED.md v2 sections 3, 4, 6.2, 7.3, 7.5): ranked ------------------------------------
# Two ladders, Race (3-6 humans, AI filling to six) and Showoff (1v1), each with a hidden rating (Weng and Lin's
# Bayesian approximation, Bradley-Terry full pair: wl_rate, tools/online/ranked_sim.py's `rate`), visible rank points
# (rp_points), placement, Champion's gate and seasons with their own ids. One function orders a match's rated humans
# from the records (ranked_order) and one applies a match (ranked_apply): the live rating at a race's end
# (ranked_record, after the race's rows and XP are in, before race.results) and the replay (ranked_run: a season again
# from its stored inputs, voids applied; ranked_replay writes it) both use them, so a replay of unchanged inputs gives
# the live numbers. The ranked queue (ranked_plan, pure: windows, the split, the start rules) runs in queue_step from
# memory (RM: ratings, levels, cooldowns, recent courses and opponents, loaded at the start and after each write). The
# race server's part (pc/net, round R2): the descriptor's `min_humans N`; at the go it logs each slot with no player as
# a no-show and, with fewer than N connected, exits as called off (CALLED_OFF_EXIT); a server without it (its exe lacks
# MIN_HUMANS_MARK) runs no ranked match (the search is refused).

LADDERS = ("race", "freestyle")                 # round UR (RANKED.md 19.1): Race, and Freestyle (Jam and Showoff;
#                                                 round LM: was `trick`)
LADDER_NAMES = {"race": "Race", "freestyle": "Freestyle"}
# v2's `showoff` (round UR) and 0.9.0's `trick` (round LM), still read for one release (GET, the queue's bodies)
LADDER_ALIAS = {"showoff": "freestyle", "trick": "freestyle"}
RANKED_MIN_HUMANS = {"race": 3, "freestyle": 2}     # the ranked queue's descriptor min_humans (RANKED.md 3.6)
RANKED_SIZE = {"race": 6, "freestyle": 2}
RANKED_RACE_POOL = (0, 1, 2, 3, 4, 14, 15, 16)  # SSX 3's 8 race courses: the five and the backcountry's three (4.1)
RANKED_SHOWOFF_EVENTS = ("slopestyle", "bigair", "superpipe")    # one at random, then one of its 3 courses (4.2)
RANKED_COOLDOWN_S = (300, 900, 3600)            # the ranked queue's leave or no-show: the first in 24 h, ... (3.6)
QM_COOLDOWN_S = (0, 300, 900, 3600)             # round UR (19.3): Quick Match's, from the second leave in 24 h
RANKED_NO_SHOW_RP = 20                          # a placed no-show's RP (3.6)
RANKED_BOT_SHARE = (30000, 0.15)                # the bot's share: over 30 s or 15 % of the rider's race (3.2)
RANKED_FEW = 10                                 # under this many placed riders: "ranks among N riders" (3.1)
RANKED_TIERS = ("Bronze", "Silver", "Gold", "Platinum", "Diamond")


class RankedMem:
    """What the ranked queue and the profile's gate read without SQLite (RANKED.md 4.3; the review's nit 16): the open
    season and its gate, each rider's (mu, sigma) per ladder, level, cooldown, last ranked courses per ladder and last
    Showoff opponents. Loaded at the start (ranked_mem_load) and again for the riders of each write."""

    def __init__(self):
        self.season, self.gate, self.mu0 = None, None, RANKED_PARAMS["mu0"]
        self.ratings, self.levels, self.cooldown, self.recent, self.opps = {}, {}, {}, {}, {}
        self.rp, self.params = {}, {}           # placed riders' RP per (account, ladder); the open season's params


RM = RankedMem()


def ranked_gate():
    """The ranked unlock's level: the open season's (its params' ranked_level; --ranked-level sets it)."""
    return RM.gate if RM.gate is not None else RANKED_GATE


def season_params(raw, ladder=None):
    """A season's parameters (seasons.params over RANKED_PARAMS: a season stored before R2 lacks R2's keys); LADDER:
    with that ladder's mapping (mu_at_0_ladder, the soft reset's re-centring: RANKED.md 3.5)."""
    p = dict(RANKED_PARAMS)
    try:
        p.update(json.loads(raw) if isinstance(raw, str) else (raw or {}))
    except ValueError:
        pass
    if ladder is not None and ladder in (p.get("mu_at_0_ladder") or {}):
        p["mu_at_0"] = p["mu_at_0_ladder"][ladder]
    return p


# ---- the rating (RANKED.md 3.2; ranked_sim.py's rate, win_prob, place_scores, expected_scores, points) ----

def wl_rate_teams(teams, ranks, p, tau=None, mask=None):
    """One match (ranked_sim.py `rate`, operation for operation): TEAMS [[(mu, sigma)]], RANKS each team's place (1
    best; equal places tie). tau added to each sigma first; P's model bt (Weng-Lin Algorithm 1, every pair of teams on
    its own c) or pl (Algorithm 4); gamma the paper's (sigma / c). @return the teams' new [(mu, sigma)], same shape.
    The ladders' teams are one rider each (wl_rate); teams are here for openskill.py's README check. Round UR: MASK
    (bt only) mask[i][q] False leaves the pair out of both teams' sums (19.2's lobby guard)."""
    t = p["tau"] if tau is None else tau
    teams = [[(m, math.sqrt(s * s + t * t)) for m, s in team] for team in teams]
    tmu = [sum(m for m, _ in team) for team in teams]
    tsq = [sum(s * s for _, s in team) for team in teams]
    n, b2 = len(teams), p["beta"] * p["beta"]
    omega, delta = [0.0] * n, [0.0] * n
    if p["model"] == "pl":
        c = math.sqrt(sum(tsq[i] + b2 for i in range(n)))
        e = [math.exp(tmu[i] / c) for i in range(n)]
        sum_q = [sum(e[i] for i in range(n) if ranks[i] >= ranks[q]) for q in range(n)]
        a = [sum(1 for i in range(n) if ranks[i] == ranks[q]) for q in range(n)]
        for i in range(n):
            om = de = 0.0
            for q in range(n):
                if ranks[q] <= ranks[i]:
                    pr = e[i] / sum_q[q]
                    de += pr * (1.0 - pr) / a[q]
                    om += ((1.0 - pr) if q == i else -pr) / a[q]
            omega[i] = om * tsq[i] / c
            delta[i] = de * tsq[i] / (c * c) * (math.sqrt(tsq[i]) / c)
    else:
        for i in range(n):
            for q in range(n):
                if q == i or (mask is not None and not mask[i][q]):
                    continue
                ciq = math.sqrt(tsq[i] + tsq[q] + 2.0 * b2)
                piq = 1.0 / (1.0 + math.exp((tmu[q] - tmu[i]) / ciq))
                score = 1.0 if ranks[q] > ranks[i] else 0.5 if ranks[q] == ranks[i] else 0.0
                gamma = math.sqrt(tsq[i]) / ciq
                omega[i] += tsq[i] / ciq * (score - piq)
                delta[i] += gamma * tsq[i] / (ciq * ciq) * piq * (1.0 - piq)
    out = []
    for i, team in enumerate(teams):
        new = []
        for m, s in team:
            share = s * s / tsq[i]
            new.append((m + share * omega[i], s * math.sqrt(max(1.0 - share * delta[i], p["kappa"]))))
        out.append(new)
    return out


def wl_rate(ratings, ranks, p, tau=None, mask=None):
    """wl_rate_teams with each rider a team of one: RATINGS [(mu, sigma)]. @return [(mu, sigma)]"""
    return [x[0] for x in wl_rate_teams([[r] for r in ratings], ranks, p, tau, mask)]


def wl_win(a, b, p):
    """P(rider A ahead of rider B): logistic((mu_a - mu_b) / c_ab)."""
    c = math.sqrt(a[1] ** 2 + b[1] ** 2 + 2.0 * p["beta"] ** 2)
    return 1.0 / (1.0 + math.exp((b[0] - a[0]) / c))


def place_scores(ranks):
    """Each rated human's place score (n - 2p + 1) / (n - 1), tied places sharing their mean (RANKED.md 3.3)."""
    n = len(ranks)
    out = []
    for r in ranks:
        pl = sum(1 for x in ranks if x < r) + (sum(1 for x in ranks if x == r) + 1) / 2.0
        out.append((n - 2.0 * pl + 1.0) / (n - 1.0))
    return out


def expected_scores(ratings, p):
    """Each human's expected place score: the mean over the others of 2 P(ahead) - 1 (the lobby's strength, e)."""
    n = len(ratings)
    return [sum(2.0 * wl_win(ratings[i], ratings[j], p) - 1.0 for j in range(n) if j != i) / (n - 1.0)
            for i in range(n)]


def rp_target(mu, sigma, p, k=0.0):
    """The RP a hidden rating points at: rp_per_mu RP per point of mu - k sigma above mu_at_0 (never below 0)."""
    return max(0.0, p["rp_per_mu"] * (mu - k * sigma - p["mu_at_0"]))


def rp_points(rp, s, e, n, tgt, p, sole_first, last, capped=False):
    """A placed rider's change (RANKED.md 3.3): W(n) (s - lam e) + alpha (target - RP), rounded, clamped (a sole first
    at least +min_gain, a last at most -min_gain, no step past max_step, RP never below 0). Round UR (19.2's gap
    rule): CAPPED (a winner the model gave P >= gap_p) at most +gap_cap in all, no +min_gain. Round RP: a capped sole
    first still gains at least +gap_min (UR's rule let the pull turn a lopsided win into a loss; gap_min None: UR's).
    Round RP2 (the user's rule, RANKED.md 23): a place above the middle (S > 0) gains at least +half_min and one below
    it (S < 0) loses at least half_min, whatever the pull and the lobby's strength; the exact middle (S = 0, an odd
    count's middle or ties averaging to it) is not clamped (half_min None: round RP's rule).
    @return (change, place, catch-up): place the first term rounded (round RP2: held to the place's half, +half_min
    at least above the middle and -half_min at most below it, so the lobby's strength never shows a 2nd of 6 as a
    loss), catch-up the rest (the pull and any clamp)."""
    w = p["w0"] + p["w1"] * n
    raw = w * (s - p["lam"] * e) + p["alpha"] * (tgt - rp)
    d = int(round(raw))
    if capped:
        d = min(d, p["gap_cap"])
    if sole_first:
        lo = p.get("gap_min") if capped else p["min_gain"]
        if lo is not None:
            d = max(d, lo)
    half = p.get("half_min")
    if half is not None:
        if s > 1e-9:
            d = max(d, half)
        elif s < -1e-9:
            d = min(d, -half)
    if last:
        d = min(d, -p["min_gain"])
    d = max(-p["max_step"], min(p["max_step"], d))
    d = max(-int(rp), d)
    place = int(round(w * (s - p["lam"] * e)))
    if half is not None:
        if s > 1e-9:
            place = max(place, half)
        elif s < -1e-9:
            place = min(place, -half)
    return d, place, d - place


def rank_label(rp, p, gate_open=True):
    """'Gold II' for 750 RP; Champion from champion_rp, behind a closed gate Diamond III (RANKED.md 3.1). Round LM:
    the divisions count upward, I the tier's first 100 RP and III its best (the badges' pips: III three)."""
    if rp >= p["champion_rp"]:
        return "Champion" if gate_open else "Diamond III"
    d = int(rp) // 100
    return f"{RANKED_TIERS[d // 3]} {('I', 'II', 'III')[d % 3]}"


def rank_division(rp, p, gate_open=True):
    """0 (Bronze I) .. 14 (Diamond III), 15 Champion (past its gate)."""
    return 15 if rp >= p["champion_rp"] and gate_open else min(14, max(0, int(rp) // 100))


def gate_open(st, p):
    """Champion's gate (RANKED.md 3.1): gate_opponents distinct rated opponents and gate_matches matches this season."""
    return st["opponents"] >= p["gate_opponents"] and st["matches"] >= p["gate_matches"]


class RState:
    """One rider on one ladder in one season, as the rating walks (ranked_apply): the hidden rating, RP, placement
    (NEED: the matches it takes: 5, or 3 after a soft reset), matches, wins (sole firsts), the distinct opponents met
    (account ids), the peak and the last rated match's time."""
    __slots__ = ("mu", "sigma", "rp", "placed", "matches", "wins", "opp", "peak_rp", "peak_at", "last_at", "need")

    def __init__(self, p, need=None):
        self.mu, self.sigma, self.rp, self.placed, self.matches, self.wins = p["mu0"], p["sigma0"], 0, False, 0, 0
        self.opp, self.peak_rp, self.peak_at, self.last_at = set(), None, None, None
        self.need = p["placement"] if need is None else need

    def copy(self):
        x = RState.__new__(RState)
        for k in RState.__slots__:
            setattr(x, k, getattr(self, k))
        x.opp = set(self.opp)
        return x


def ranked_apply(states, aids, ranks, p, at, mask=None):
    """One rated result (ranked_sim.py `play`, as the hub stores it): STATES the rated humans' RState (AIDS their
    account ids), RANKS their places among them, AT the match's end. Idle weeks first (tau_idle per full week since the
    rider's last rated match on the ladder, sigma at most sigma0), then the rating (wl_rate with tau); the place scores
    and the lobby's strength from the ratings before the match; a placed rider's points (rp_points, the target from
    the new rating); placement at the rider's last placement match (RP = target(mu - place_k sigma), at most
    place_cap, rounded to a whole point: the hub stores whole RP); the peak. Round UR (RANKED.md 19.2): MASK
    (mask[i][j] False: the lobby guard's pair past its day) leaves the pair out of both riders' update, their s, e and
    W(n) (n the rider and its counted opponents); a rider with no counted pair is left out (None, unchanged). The gap
    rule: a rider nobody counted finished ahead of, given P >= gap_p of finishing ahead of all of them (the pairs'
    product), gains gap_cap at most (no min_gain; round RP: a sole first gap_min at least). Round RP2: a place above
    the middle (s > 0) gains half_min at least, one below it loses half_min at least (rp_points). @return per rider
    {mu0, sigma0, mu1, sigma1, rp0, rp1, expected, rp_place, rp_catch_up, placed_now, capped} or None (rp0 / rp1 None
    while not placed)"""
    n = len(states)
    opp = [[j for j in range(n) if j != i and (mask is None or mask[i][j])] for i in range(n)]
    live = [i for i in range(n) if opp[i]]
    before = {}
    for i in live:
        x = states[i]
        sig = x.sigma
        if x.last_at is not None and p["tau_idle"] > 0:
            weeks = int((at - x.last_at) // (7 * 86400))
            if weeks > 0:
                sig = min(p["sigma0"], math.sqrt(sig * sig + weeks * p["tau_idle"] ** 2))
        before[i] = (x.mu, sig)
    sub = None if mask is None else [[mask[i][j] for j in live] for i in live]
    after = dict(zip(live, wl_rate([before[i] for i in live], [ranks[i] for i in live], p, mask=sub)))
    out = [None] * n
    for i in live:
        x = states[i]
        sc = [1.0 if ranks[j] > ranks[i] else 0.5 if ranks[j] == ranks[i] else 0.0 for j in opp[i]]
        pw = [wl_win(before[i], before[j], p) for j in opp[i]]
        s_i = sum(2.0 * v - 1.0 for v in sc) / len(sc)
        e_i = sum(2.0 * v - 1.0 for v in pw) / len(pw)
        sole, last = all(v == 1.0 for v in sc), all(v <= 0.5 for v in sc) and any(v == 0.0 for v in sc)
        capped = all(v >= 0.5 for v in sc) and math.prod(pw) >= p["gap_p"]
        ev = {"mu0": x.mu, "sigma0": x.sigma, "rp0": x.rp if x.placed else None, "expected": e_i, "rp_place": None,
              "rp_catch_up": None, "placed_now": False, "capped": False}
        x.mu, x.sigma = after[i]
        x.matches += 1
        x.wins += sole
        x.opp.update(aids[j] for j in opp[i])
        if x.placed:
            d, pl, cu = rp_points(x.rp, s_i, e_i, len(sc) + 1, rp_target(x.mu, x.sigma, p), p, sole, last, capped)
            x.rp += d
            ev.update(rp_place=pl, rp_catch_up=cu, capped=capped)
        elif x.matches >= x.need:
            x.placed = True
            x.rp = int(round(min(float(p["place_cap"]), rp_target(x.mu, x.sigma, p, p["place_k"]))))
            ev["placed_now"] = True
        if x.placed and (x.peak_rp is None or x.rp > x.peak_rp):
            x.peak_rp, x.peak_at = x.rp, at
        x.last_at = at
        ev.update(mu1=x.mu, sigma1=x.sigma, rp1=x.rp if x.placed else None)
        out[i] = ev
    return out


def rated_ladder(event, board_why=""):
    """Round UR (RANKED.md 19.1): the ladder a match of EVENT counts toward when 2 or more humans ride it: race for
    every race (the backcountry's, a Marathon's, a Track Packs course's), trick for the trick events (Jam and
    Showoff); "" for Free Ride and a test race (--test-force-event, never rated nor paid)."""
    if not event or event == "freeride" or (board_why or "").startswith(levels.XP_TEST_RACE):
        return ""
    return "race" if event in records.TIME_EVENTS else "freestyle" if event in courses.TRICK else ""


def _left(r):
    """A race_riders row's leave: left_match (R1), or before 0.9.0's line AUTO at the finish."""
    v = r["left_match"]
    return bool(r["auto"]) if v is None else bool(v)


def ranked_order(fmt, riders):
    """A match's rated humans and their places among them (RANKED.md 3.2), from its race_riders rows (live and in a
    replay alike): the humans who started it less the no-shows. A Race or a Jam: the finishers by place, then everyone
    else tied last (a DNF, a rider who left: AUTO at the end or the bot's share, both left_match). FMT showoff (two
    humans): a rider who left loses (both: a draw); else the format's result (MODES_ONLINE.md 9.1: both DNF a draw,
    one DNF loses, the higher score wins, equal scores draw). @return [(account id, slot, place, outcome)] (outcome
    finished | dnf | left, or win | loss | draw)"""
    rated = sorted([r for r in riders if r["account_id"] is not None and not r["no_show"]], key=lambda r: r["slot"])
    if fmt == "showoff":
        if len(rated) != 2:
            return []
        a, b = rated
        return _showoff_order(a, b, _left(a), _left(b), a["dnf"], b["dnf"], a["score"] or 0, b["score"] or 0)
    fin = sorted([r for r in rated if r["finished"] and not _left(r)], key=lambda r: (r["place"], r["slot"]))
    out = [(r["account_id"], r["slot"], k + 1, "finished") for k, r in enumerate(fin)]
    out += [(r["account_id"], r["slot"], len(fin) + 1, "left" if _left(r) else "dnf")
            for r in rated if r not in fin]
    return out


def _showoff_order(a, b, la, lb, da, db, sa, sb):
    """The 1v1's places (ranked_order's rule) for rows A and B: left LA / LB, DNF DA / DB, scores SA / SB."""
    if la or lb:
        res = 0 if la and lb else -1 if la else 1
    elif da or db:
        res = 0 if da and db else -1 if da else 1
    else:
        res = (sa > sb) - (sa < sb)
    places = (1, 1) if res == 0 else (1, 2) if res > 0 else (2, 1)
    words = ("draw", "draw") if res == 0 else ("win", "loss") if res > 0 else ("loss", "win")
    return [(r["account_id"], r["slot"], places[k], words[k]) for k, r in enumerate((a, b))]


def ranked_results(race, riders, heats):
    """Round UR (RANKED.md 19.1): a match's rated results, from its races row RACE, race_riders RIDERS and race_heats
    HEATS: one result (heat 0) for a single heat or a Marathon (ranked_order on the rows); a heats series (2 or more
    heats played) one per heat, each its own race: a heat's riders are the humans who rode it (its riding line not all
    the bot's: a rider who joined late or came back rides the heats it rode), less the no-shows; in each, a rider who
    left (the bot crossed its finish, drove its end or rode over the bot's share of the heat; without a riding line
    the race's left_match in its last heat) is last (a Showoff loses), a DNF last, the rest by the heat's place (a
    Showoff: the 1v1's rule on the heat's scores). @return [(heat, [(account id, slot, place, outcome)])], results
    of fewer than 2 riders left out"""
    fmt = race["format"] or ""
    played = sorted({h["heat"] for h in heats})
    if len(played) < 2:
        order = ranked_order(fmt, riders)
        return [(0, order)] if len(order) >= 2 else []
    by_slot = {r["slot"]: r for r in riders if r["account_id"] is not None and not r["no_show"]}
    out = []
    for h in played:
        rows = []
        for x in sorted([x for x in heats if x["heat"] == h and x["slot"] in by_slot], key=lambda x: x["slot"]):
            r = by_slot[x["slot"]]
            ride, bot, idle, end = (x[k] if k in x.keys() else None for k in ("ride_ms", "bot_ms", "idle_ms",
                                                                               "bot_end"))
            if ride is not None and (ride or 0) + (idle or 0) == 0:
                continue                        # (the bot rode all of it: not in this heat)
            left = x["auto"] == 1 or bool(end) or bot_share_left(ride, bot, idle) or (
                ride is None and h == played[-1] and _left(r))  # (no riding line: the race's own leave, last heat)
            rows.append({"account_id": r["account_id"], "slot": x["slot"], "place": x["place"] or 99,
                         "dnf": bool(x["dnf"]), "left": left, "value": x["value"] or 0})
        if fmt == "showoff":
            order = _showoff_order(*rows, *(r["left"] for r in rows), *(r["dnf"] for r in rows),
                                   *(r["value"] for r in rows)) if len(rows) == 2 else []
        else:
            fin = sorted([r for r in rows if not r["dnf"] and not r["left"]], key=lambda r: (r["place"], r["slot"]))
            order = [(r["account_id"], r["slot"], k + 1, "finished") for k, r in enumerate(fin)]
            order += [(r["account_id"], r["slot"], len(fin) + 1, "left" if r["left"] else "dnf")
                      for r in rows if r not in fin]
        if len(order) >= 2:
            out.append((h, order))
    return out


def bot_share_left(ride, bot, idle):
    """The bot's share (RANKED.md 3.2): the bot rode the slot for more than 30 s or 15 % of its race, the lesser."""
    if bot is None:
        return False
    return bot > min(RANKED_BOT_SHARE[0], RANKED_BOT_SHARE[1] * ((ride or 0) + bot + (idle or 0)))


# ---- the records' side: states, seasons, the replay (RANKED.md 3.5, 7.1, 7.3) ----

def ranked_voided(db):
    """The whole matches voided now (voids kind 'match', not undone)."""
    return {r[0] for r in db.execute("SELECT run_key FROM voids WHERE kind = 'match' AND account_id = 0 AND undone_at "
                                     "IS NULL")}


def ranked_inputs(db, season, include_failed=False):
    """SEASON's rated matches and its no-shows' penalties, in the replay's order: races.ended_at, then run_key (a
    match before its own no-shows' RP). @return [(kind 'match' | 'no_show', row)]"""
    evs = [((r["ended_at"] or 0, r["run_key"], 0), "match", r) for r in db.execute(
        "SELECT * FROM races WHERE season = ? AND ranked IS NOT NULL AND outcome = 'finished' AND (rated = 'ok' OR "
        "(? AND rated = 'failed'))", (season, int(bool(include_failed))))]
    evs += [((r["rend"] or 0, r["run_key"], 1), "no_show", r) for r in db.execute(
        "SELECT p.*, r.ended_at AS rend FROM penalties p JOIN races r ON r.run_key = p.run_key WHERE r.season = ? AND "
        "p.kind = 'no_show'", (season,))]
    return [(k, r) for _, k, r in sorted(evs, key=lambda x: x[0])]


def ranked_start_states(db, srow, memo=None):
    """SROW's (a season row) riders as it starts: none, or the soft reset (RANKED.md 3.5) of its carried_from
    season's final ratings, that season walked again in memory (ranked_run: deleted riders too, for their opponents'
    sake): mu <- m + reset_keep (mu - m), m the closing season's mean mu over its placed riders on that ladder; sigma
    at least reset_sigma; RP 0, placement 3 (placement_reset) for a rider placed then, else 5; the opponents again.
    @return ({(account id, ladder): RState}, {ladder: m})"""
    if srow is None or not srow["carried_from"]:
        return {}, {}
    old = db.execute("SELECT * FROM seasons WHERE id = ?", (srow["carried_from"],)).fetchone()
    if old is None:
        return {}, {}
    final, _ = ranked_run(db, old["id"], memo=memo)
    p = season_params(srow["params"])
    out, centre = {}, {}
    for lad in LADDERS:
        placed = [x.mu for (a, lg), x in sorted(final.items()) if lg == lad and x.placed]
        m = sum(placed) / len(placed) if placed else p["mu0"]
        centre[lad] = m
        for (aid, lg), x in sorted(final.items()):
            if lg != lad:
                continue
            y = RState(p, p["placement_reset"] if x.placed else p["placement"])
            y.mu, y.sigma, y.last_at = m + p["reset_keep"] * (x.mu - m), max(x.sigma, p["reset_sigma"]), x.last_at
            out[(aid, lad)] = y
    return out, centre


def ranked_run(db, season, include_failed=False, model=None, memo=None):
    """SEASON walked again in memory from its stored inputs (RANKED.md 7.3): its start (ranked_start_states), its
    rated matches in order (voided ones left out; 'failed' ones only with INCLUDE_FAILED), each ordered by
    ranked_order from its race_riders and applied by ranked_apply with the season's params (MODEL: another model, for
    Q-R9), the no-shows' RP (once placed) in their place. Deleted riders are walked too (their race rows keep their
    id); the caller never writes them. @return ({(account id, ladder): RState}, {(run_key, account id): (event
    numbers, slot, place, humans, outcome, ladder, at)}); round UR: keyed (run_key, heat, account id), each heat of
    a series its own result (ranked_results), the lobby guard's pairs counted as the walk goes"""
    memo = {} if memo is None else memo
    if (season, include_failed, model) in memo:
        return memo[(season, include_failed, model)]
    srow = db.execute("SELECT * FROM seasons WHERE id = ?", (season,)).fetchone()
    start, _ = ranked_start_states(db, srow, memo)
    states = {k: v.copy() for k, v in start.items()}
    voided, evs, pairs = ranked_voided(db), {}, {}
    for kind, r in ranked_inputs(db, season, include_failed):
        if r["run_key"] in voided:
            continue
        lad = r["ladder"] if kind == "no_show" else r["ranked"]
        p = season_params(srow["params"] if srow else None, lad)
        if model:
            p["model"] = model
        if kind == "no_show":                   # (round UR: only the ranked queue's no-shows took RP: penalties.rp)
            x = states.get((r["account_id"], lad))
            if x is not None and x.placed and r["rp"]:
                x.rp = max(0, x.rp - RANKED_NO_SHOW_RP)
            continue
        riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (r["run_key"],)).fetchall()
        heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot", (r["run_key"],)).fetchall()
        at = r["ended_at"] or 0
        for heat, order in ranked_results(r, riders, heats):
            mask = ranked_guard_mask(pairs, lad, at, [o[0] for o in order], p) if r["from_lobby"] else None
            sts = [states.setdefault((aid, lad), RState(p)) for aid, _, _, _ in order]
            got = ranked_apply(sts, [o[0] for o in order], [o[2] for o in order], p, at, mask)
            if r["from_lobby"]:
                ranked_guard_count(pairs, lad, at, [o[0] for o, g in zip(order, got) if g is not None])
            for (aid, slot, place, word), ev in zip(order, got):
                if ev is not None:
                    evs[(r["run_key"], heat, aid)] = (ev, slot, place, len(order), word, lad, at)
    memo[(season, include_failed, model)] = (states, evs)
    return states, evs


def ranked_guard_mask(pairs, lad, at, aids, p):
    """Round UR (RANKED.md 19.2): a lobby result's pairs that count: mask[i][j] False once the pair has guard_day
    results counted on LAD in AT's day (the XP day, 10:00 UTC). PAIRS {(ladder, day, a, b): results}. @return mask"""
    day, lim = levels.xp_day(at), p["guard_day"]
    return [[i != j and pairs.get((lad, day) + tuple(sorted((a, b))), 0) < lim for j, b in enumerate(aids)]
            for i, a in enumerate(aids)]


def ranked_guard_count(pairs, lad, at, aids):
    """A lobby result's riders who were rated (AIDS): each pair's count for the day + 1 (the replay's and the live
    count alike: a rider left out had every pair past the limit already, so counting it or not changes nothing)."""
    day = levels.xp_day(at)
    for i, a in enumerate(aids):
        for b in aids[i + 1:]:
            k = (lad, day) + tuple(sorted((a, b)))
            pairs[k] = pairs.get(k, 0) + 1


def ranked_state_load(db, aid, lad, srow, p):
    """AID's RState on LAD in the season SROW as the records hold it (live), or a new one: its opponents from the
    season's rated, non-voided matches it rode (race_riders: deleted opponents count, as in a replay), its placement
    3 when it was placed in the season this one carried from."""
    r = db.execute("SELECT * FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                   (aid, lad, srow["id"])).fetchone()
    need = p["placement"]
    if srow["carried_from"]:
        c = db.execute("SELECT placed FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                       (aid, lad, srow["carried_from"])).fetchone()
        need = p["placement_reset"] if c is not None and c[0] else need
    x = RState(p, need)
    if r is not None:
        x.mu, x.sigma, x.rp, x.placed, x.matches, x.wins = r["mu"], r["sigma"], r["rp"], bool(r["placed"]), \
            r["matches"], r["wins"]
        x.peak_rp, x.peak_at, x.last_at = r["peak_rp"], r["peak_at"], r["last_at"]
    voided = ranked_voided(db)
    for k, o in db.execute("SELECT rr.run_key, rr.account_id FROM race_riders rr JOIN rating_events e ON e.run_key = "
                           "rr.run_key AND e.account_id = ? WHERE e.season = ? AND e.ladder = ? AND rr.account_id IS "
                           "NOT NULL AND rr.account_id != ? AND COALESCE(rr.no_show, 0) = 0",
                           (aid, srow["id"], lad, aid)):
        if k not in voided:
            x.opp.add(o)
    return x


def ranked_state_write(db, aid, lad, season, x):
    db.execute("INSERT OR REPLACE INTO ratings VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
               (aid, lad, season, x.mu, x.sigma, x.rp, int(x.placed), x.matches, x.wins, len(x.opp), x.peak_rp,
                x.peak_at, x.last_at))


def ranked_penalize(db, aid, run_key, lad, srow, kind, now):
    """A leave or a no-show (RANKED.md 3.6), in the caller's transaction: the cooldown on both ranked queues (the first
    in 24 h 5 min, the second 15, then 60) and, for a placed no-show, -20 RP (never below 0; the hidden rating
    unchanged). @return the RP taken (0 or less)"""
    n = db.execute("SELECT COUNT(*) FROM penalties WHERE account_id = ? AND at > ?", (aid, now - 86400)).fetchone()[0]
    rp = 0
    if kind == "no_show":
        r = db.execute("SELECT rp, placed FROM ratings WHERE account_id = ? AND ladder = ? AND season = ?",
                       (aid, lad, srow["id"])).fetchone()
        if r is not None and r["placed"]:
            rp = -min(RANKED_NO_SHOW_RP, r["rp"])
            db.execute("UPDATE ratings SET rp = ? WHERE account_id = ? AND ladder = ? AND season = ?",
                       (r["rp"] + rp, aid, lad, srow["id"]))
    db.execute("INSERT INTO penalties (account_id, run_key, ladder, kind, rp, at, until) VALUES (?, ?, ?, ?, ?, ?, ?)",
               (aid, run_key, lad, kind, -RANKED_NO_SHOW_RP if kind == "no_show" and rp else 0, now,
                now + RANKED_COOLDOWN_S[min(n, len(RANKED_COOLDOWN_S) - 1)]))
    return rp


def ranked_season_open(db, epoch, label, now, carried_from):
    """A new season (RANKED.md 3.5; Records' new epoch with --ranked-season new): its row (the epoch's id, the params
    with the gate's level and each ladder's mapping re-centred on the closing season's mean) and its riders' soft
    reset (ranked_start_states) written as their first ratings (live accounts only: a deleted rider's stay in memory).
    In the caller's transaction."""
    p = dict(RANKED_PARAMS, ranked_level=ranked_level_setting())
    db.execute("INSERT OR IGNORE INTO seasons VALUES (?, ?, ?, NULL, ?, ?)",
               (epoch, label or epoch.capitalize(), now, carried_from, json.dumps(p, sort_keys=True)))
    srow = db.execute("SELECT * FROM seasons WHERE id = ?", (epoch,)).fetchone()
    if not carried_from:
        return
    start, centre = ranked_start_states(db, srow)
    p["mu_at_0_ladder"] = {lad: centre[lad] - 750.0 / p["rp_per_mu"] for lad in LADDERS}
    db.execute("UPDATE seasons SET params = ? WHERE id = ?", (json.dumps(p, sort_keys=True), epoch))
    live = ranked_live_ids(db)
    for (aid, lad), x in sorted(start.items()):
        if aid in live:
            ranked_state_write(db, aid, lad, epoch, x)
    core.log(f"records: ranked season {epoch} opened from {carried_from}'s ratings (soft reset of {len(start)} rider "
             f"ladder(s); the mapping re-centred: " + ", ".join(f"{lad} mean mu {centre[lad]:.2f}"
                                                                for lad in LADDERS) + ")")


def ranked_level_setting():
    return core.ARGS.ranked_level if core.ARGS is not None and getattr(core.ARGS, "ranked_level", None) else RANKED_GATE


def ranked_season_mode():
    return getattr(core.ARGS, "ranked_season", "new") if core.ARGS is not None else "new"


def ranked_live_ids(db):
    """The accounts a replay may write (never a deleted rider's): the hub's accounts, else (a records file alone)
    those with a level row (deletion removes it)."""
    if core.S is not None and core.S.accounts:
        return set(core.S.accounts)
    return {r[0] for r in db.execute("SELECT account_id FROM levels")}


def ranked_replay(rec, season, model=None, include_failed=False, dry_run=False, names=None, say=print):
    """--ranked-replay SEASON (and a void's): the season walked again (ranked_run); prints each rider's before and
    after; then (not DRY_RUN) rewrites the season's ratings and the numeric columns of its rating_events (a voided
    match's numbers cleared), nothing else; INCLUDE_FAILED inserts the 'failed' matches' events and marks them 'ok'.
    Deleted riders are walked, never written. @return the number of rider ladders changed, or -1 (no such season)"""
    with rec.mu:
        db = rec.db
        if not db.execute("SELECT 1 FROM seasons WHERE id = ?", (season,)).fetchone():
            say(f"ranked replay: no season {season!r}")
            return -1
        states, evs = ranked_run(db, season, include_failed, model)
        old = {(r["account_id"], r["ladder"]): r for r in db.execute("SELECT * FROM ratings WHERE season = ?",
                                                                     (season,))}
        live = ranked_live_ids(db)
    changed = 0
    for key in sorted(set(old) | {k for k in states if k[0] in live}):
        o, x = old.get(key), states.get(key)
        a = "none" if o is None else f"mu {o['mu']:.3f} sigma {o['sigma']:.3f} rp {o['rp']} matches {o['matches']}"
        b = "none" if x is None else f"mu {x.mu:.3f} sigma {x.sigma:.3f} rp {x.rp} matches {x.matches}"
        same = a == b
        changed += not same
        who = f"account {key[0]}" + (f" ({names[key[0]]})" if names and key[0] in names else "")
        say(f"{who} {key[1]}: {a} -> {b}" + (": unchanged" if same else ""))
    say(f"ranked replay {season}: {len(evs)} rated rider results, {changed} rider ladder(s) changed"
        + (" (dry run: nothing written)" if dry_run else ""))
    if dry_run:
        return changed
    with rec.mu, rec.tx():
        db.execute("DELETE FROM ratings WHERE season = ?", (season,))
        for (aid, lad), x in sorted(states.items()):
            if aid in live:
                ranked_state_write(db, aid, lad, season, x)
        have = set()
        for r in db.execute("SELECT run_key, heat, account_id FROM rating_events WHERE season = ?",
                            (season,)).fetchall():
            have.add((r[0], r[1], r[2]))
            got = evs.get((r[0], r[1], r[2]))
            ev = got[0] if got else {}
            db.execute("UPDATE rating_events SET mu0 = ?, sigma0 = ?, mu1 = ?, sigma1 = ?, rp0 = ?, rp1 = ?, "
                       "expected = ?, rp_place = ?, rp_catch_up = ? WHERE run_key = ? AND heat = ? AND account_id = ?",
                       tuple(ev.get(k) for k in ("mu0", "sigma0", "mu1", "sigma1", "rp0", "rp1", "expected",
                                                 "rp_place", "rp_catch_up")) + (r[0], r[1], r[2]))
        for (k, heat, aid), got in sorted(evs.items()):
            if (k, heat, aid) not in have and aid in live:     # (--include-failed: a match whose write had failed;
                rating_event_write(db, k, heat, aid, season, got)    # round UR: the backfill's matches)
                db.execute("UPDATE races SET rated = 'ok' WHERE run_key = ?", (k,))
    return changed


def ranked_backfill(rec):
    """Round UR (RANKED.md 19.5): once per file (meta ranked_backfill), the matches recorded before v3 rated as v3
    rates them: each finished race (not a test race, not Free Ride) with 2 or more riders with accounts and no ladder
    gets its event's ladder (rated_ladder), its epoch's season (else the open one) and rated 'ok'; then each such
    season is replayed (ranked_replay: oldest first, the lobby guard and the gap rule as live; the ratings and the
    events written; riders with 5 such matches placed). A file with no such race is only marked. @return the races
    rated"""
    with rec.mu:
        db = rec.db
        if db.execute("SELECT 1 FROM meta WHERE key = 'ranked_backfill'").fetchone():
            return 0
        cur = db.execute("SELECT id FROM seasons WHERE ended_at IS NULL").fetchone()
        rows = db.execute("SELECT r.run_key, r.event, r.board_why, e.season, (SELECT COUNT(*) FROM race_riders rr "
                          "WHERE rr.run_key = r.run_key AND rr.account_id IS NOT NULL) AS n FROM races r LEFT JOIN "
                          "epochs e ON e.id = r.epoch WHERE r.outcome = 'finished' AND r.ranked IS NULL AND r.rated IS "
                          "NULL").fetchall()
    marks = [(rated_ladder(r["event"], r["board_why"]), r["season"] or (cur[0] if cur else None), r["run_key"])
             for r in rows if r["n"] >= 2]
    marks = [m for m in marks if m[0] and m[1]]
    with rec.mu, rec.tx():
        for lad, season, k in marks:
            rec.db.execute("UPDATE races SET ranked = ?, season = ?, rated = 'ok' WHERE run_key = ?", (lad, season, k))
        rec.db.execute("INSERT OR REPLACE INTO meta VALUES ('ranked_backfill', ?)",
                       (json.dumps({"at": time.time(), "races": len(marks)}),))
    for season in sorted({m[1] for m in marks}):
        ranked_replay(rec, season, say=lambda line: None)
    if marks:
        with rec.mu:
            n = rec.db.execute("SELECT COUNT(*), COUNT(DISTINCT account_id), SUM(placed) FROM ratings").fetchone()
        core.log(
            f"records: rating backfill (round UR): {len(marks)} past match(es) with 2+ humans rated; {n[1]} rider(s) "
            f"rated, {n[2] or 0} ladder(s) placed")
    return len(marks)


def rating_event_write(db, run_key, heat, aid, season, got):
    ev, slot, place, humans, word, lad, at = got
    db.execute("INSERT OR REPLACE INTO rating_events (run_key, heat, ladder, season, account_id, slot, place, humans, "
               "outcome, mu0, sigma0, mu1, sigma1, rp0, rp1, expected, rp_place, rp_catch_up, at) VALUES (?, ?, ?, ?, "
               "?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
               (run_key, heat, lad, season, aid, slot, place, humans, word, ev["mu0"], ev["sigma0"], ev["mu1"],
                ev["sigma1"], ev["rp0"], ev["rp1"], ev["expected"], ev["rp_place"], ev["rp_catch_up"], at))


# ---- the live rating at a race's end (RANKED.md 3.6, 6.2, 7.1's writes) ----

def ranked_ladder_line(x, p, before_rp, before_placed, before_gate, ev):
    """race.results' `ladder` on a rated human's row (RANKED.md 6.2)."""
    st = {"opponents": len(x.opp), "matches": x.matches}
    g = gate_open(st, p)
    out = {"label": rank_label(x.rp, p, g) if x.placed else None, "rp": x.rp if x.placed else None,
           "change": x.rp - before_rp if x.placed and before_placed else None, "place": ev.get("rp_place"),
           "catch_up": ev.get("rp_catch_up"),
           "before": rank_label(before_rp, p, before_gate) if before_placed else None,
           "promoted": False, "demoted": False, "placement": {"played": min(x.matches, x.need), "of": x.need},
           "placed_now": bool(ev.get("placed_now"))}
    if x.placed and before_placed:
        a, b = rank_division(before_rp, p, before_gate), rank_division(x.rp, p, g)
        out["promoted"], out["demoted"] = b > a, b < a
    return out


def ranked_guard_load(db, lad, season, at, ids):
    """Round UR (RANKED.md 19.2): the lobby guard's counts so far in AT's day for the pairs of IDS on LAD in SEASON,
    from the rated lobby results' events (voided matches out), as ranked_guard_count keeps them in a replay."""
    day = levels.xp_day(at)
    t0 = day * 86400 + levels.XP_DAY_OFFSET
    voided, pairs, q = ranked_voided(db), {}, ",".join("?" * len(ids))
    for k, a, b in db.execute(
            "SELECT e1.run_key, e1.account_id, e2.account_id FROM rating_events e1 JOIN rating_events e2 ON "
            "e2.run_key = e1.run_key AND e2.heat = e1.heat AND e2.account_id > e1.account_id JOIN races r ON "
            f"r.run_key = e1.run_key WHERE r.from_lobby = 1 AND e1.ladder = ? AND e1.season = ? AND e1.at >= ? AND "
            f"e1.at < ? AND e1.account_id IN ({q}) AND e2.account_id IN ({q})",
            (lad, season, t0, t0 + 86400) + tuple(ids) + tuple(ids)):
        if k not in voided:
            pairs[(lad, day, a, b)] = pairs.get((lad, day, a, b), 0) + 1
    return pairs


def ranked_rate(db, race, lad, srow, p, res, lines, aids, now):
    """ranked_record's rating of a finished match (inside its transaction): ranked_results on the race's rows (one
    result, or each heat of a series), ranked_apply on each rider's stored state in turn (a lobby's pairs through the
    guard), ratings and rating_events written, races.rated 'ok'. Fills RES (`rated`, or `why`), LINES {slot: race.
    results' ladder, the match's change over its heats} and AIDS."""
    row = db.execute("SELECT * FROM races WHERE run_key = ?", (race.run_key,)).fetchone()
    at = row["ended_at"] if row["ended_at"] else now
    riders = db.execute("SELECT * FROM race_riders WHERE run_key = ? ORDER BY slot", (race.run_key,)).fetchall()
    heats = db.execute("SELECT * FROM race_heats WHERE run_key = ? ORDER BY heat, slot", (race.run_key,)).fetchall()
    results = ranked_results(row, riders, heats)
    if not results:
        res["why"] = "too few riders"
        return
    ids = sorted({o[0] for _, order in results for o in order})
    sts = {aid: ranked_state_load(db, aid, lad, srow, p) for aid in ids}
    was = {aid: (x.rp, x.placed, gate_open({"opponents": len(x.opp), "matches": x.matches}, p))
           for aid, x in sts.items()}
    lobby = bool(row["from_lobby"])
    pairs = ranked_guard_load(db, lad, srow["id"], at, ids) if lobby else {}
    sums = {}
    for heat, order in results:
        who = [o[0] for o in order]
        mask = ranked_guard_mask(pairs, lad, at, who, p) if lobby else None
        got = ranked_apply([sts[a] for a in who], who, [o[2] for o in order], p, at, mask)
        if lobby:
            ranked_guard_count(pairs, lad, at, [a for a, g in zip(who, got) if g is not None])
        for (aid, slot, place, word), ev in zip(order, got):
            if ev is None:
                continue
            rating_event_write(db, race.run_key, heat, aid, srow["id"], (ev, slot, place, len(order), word, lad, at))
            agg = sums.setdefault(aid, {"slot": slot, "rp_place": None, "rp_catch_up": None, "placed_now": False,
                                        "capped": False, "results": 0})
            for k in ("rp_place", "rp_catch_up"):
                if ev[k] is not None:
                    agg[k] = (agg[k] or 0) + ev[k]
            agg["placed_now"] = agg["placed_now"] or ev["placed_now"]
            agg["capped"] = agg["capped"] or ev["capped"]
            agg["results"] += 1
    for aid, agg in sorted(sums.items()):
        ranked_state_write(db, aid, lad, srow["id"], sts[aid])
        lines[agg["slot"]] = ranked_ladder_line(sts[aid], p, *was[aid], agg)
        aids.append(aid)
    db.execute("UPDATE races SET rated = 'ok' WHERE run_key = ?", (race.run_key,))
    if sums:
        res["rated"] = True
    else:
        res["why"] = "the day's limit"          # (every pair past the lobby guard's 5 results today)


def qm_penalize(db, aid, run_key, lad, kind, now):
    """Round UR (RANKED.md 19.3): a Quick Match leave or no-show, in the caller's transaction: no RP; the cooldown from
    the second in 24 h (5 min, then 15, then 60). @return the cooldown's end (now: none)"""
    n = db.execute("SELECT COUNT(*) FROM penalties WHERE account_id = ? AND at > ?", (aid, now - 86400)).fetchone()[0]
    until = now + QM_COOLDOWN_S[min(n, len(QM_COOLDOWN_S) - 1)]
    db.execute("INSERT INTO penalties (account_id, run_key, ladder, kind, rp, at, until) VALUES (?, ?, ?, ?, 0, ?, ?)",
               (aid, run_key, lad, kind, now, until))
    return until


def qm_cooldown_check(accs):
    """Round UR (RANKED.md 19.3): a Quick Match search refused while a leave's cooldown runs (409 cooldown with
    `until`; a party member's: 409 party_cooldown, no end time). ACCS: the searcher first, then its party."""
    now = time.time()
    for k, a in enumerate(accs):
        until = RM.cooldown.get(a.id, (0, ""))[0]
        if until > now:
            if k:
                raise core.Fail(409, "party_cooldown", f"{a.name} can't search right now.")
            raise core.Fail(409, "cooldown", "You left matches today: matchmaking opens again soon.",
                            {"until": records.iso(until)})


def ranked_record(race, outcome):
    """Round R2: a rated match's end in the records (RANKED.md 3.2, 3.6, 7.1; round UR: 19's every match of 2 or more
    humans), after race_end and the XP, before race.results: the no-shows (never rated; the ranked queue's: v2's
    cooldown and -20 RP once placed; Quick Match's: a leave toward its cooldown, no RP); a finished match rated
    (ranked_rate), each leaver's penalty (the ranked queue's, or Quick Match's from the second; a lobby's none),
    races.rated 'ok'; or not rated (ended by the host, called off, crashed, failed; fewer than 2 rated humans) with
    the reason, races.ranked cleared. One transaction; a failed write marks races.rated 'failed' (a replay leaves it
    out unless asked) and never stops the race or its results. Sets race.results' `ranked` and each human's
    `ladder`."""
    lad, rec, now = race.ladder, records.RECORDS, time.time()
    res = {"ladder": lad, "season": race.season, "rated": False}
    race.results["ranked"] = res
    lines, aids = {}, []
    qm = race.lobby is None and not race.ranked
    try:
        with rec.mu, rec.tx():
            db = rec.db
            srow = db.execute("SELECT * FROM seasons WHERE id = ?", (race.season,)).fetchone()
            if srow is None:
                raise ValueError(f"no season {race.season!r}")
            p = season_params(srow["params"], lad)
            for s in sorted(race.no_shows):
                if 0 <= s < len(race.humans):
                    aid = race.humans[s].id
                    aids.append(aid)
                    if race.ranked:
                        took = ranked_penalize(db, aid, race.run_key, lad, srow, "no_show", now)
                        r = db.execute("SELECT rp, placed FROM ratings WHERE account_id = ? AND ladder = ? AND "
                                       "season = ?", (aid, lad, srow["id"])).fetchone()
                        lines[s] = {"no_show": True, "change": took if r is not None and r["placed"] else None,
                                    "rp": r["rp"] if r is not None and r["placed"] else None}
                    else:
                        if qm:
                            qm_penalize(db, aid, race.run_key, lad, "no_show", now)
                        lines[s] = {"no_show": True, "change": None, "rp": None}
            if outcome != "finished":
                res["why"] = {"called_off": "called off", "ended": "ended by the host"}.get(outcome, outcome)
            else:
                ranked_rate(db, race, lad, srow, p, res, lines, aids, now)
                for r in db.execute("SELECT slot, account_id FROM race_riders WHERE run_key = ? AND account_id IS NOT "
                                    "NULL AND left_match = 1 AND COALESCE(no_show, 0) = 0", (race.run_key,)).fetchall():
                    if race.ranked:
                        ranked_penalize(db, r[1], race.run_key, lad, srow, "leave", now)
                    elif qm:
                        qm_penalize(db, r[1], race.run_key, lad, "leave", now)
                    aids.append(r[1])
            if not res["rated"] and res.get("why") != "the day's limit":
                db.execute("UPDATE races SET ranked = NULL WHERE run_key = ?", (race.run_key,))
    except Exception as e:                      # (the records never stop a race or its results)
        core.log(f"race {race.id}: records: the rating: {type(e).__name__}: {e}")
        res.update(rated=False, why="a records error")
        lines = {}
        try:
            with rec.mu, rec.tx():
                rec.db.execute("UPDATE races SET rated = 'failed' WHERE run_key = ?", (race.run_key,))
        except Exception as e2:
            core.log(f"race {race.id}: records: marking the rating failed: {type(e2).__name__}: {e2}")
    for r in race.results.get("riders", []):
        if r.get("slot") in lines and 0 <= r["slot"] < len(race.humans):
            r["ladder"] = lines[r["slot"]]
    ranked_queue.ranked_mem_load(aids or [a.id for a in race.humans])
    core.log(f"race {race.id}: ladder {lad} ({race.season}): " + (
             "rated: " + ", ".join(f"{race.humans[s].name} {v['label'] or 'placement'} "
                                   f"{'' if v.get('change') is None else format(v['change'], '+d')}".rstrip()
                                   for s, v in sorted(lines.items()) if not v.get("no_show"))
             if res["rated"] else f"not rated ({res.get('why')})")
             + "".join(f"; {race.humans[s].name}: a no-show" for s in sorted(race.no_shows) if s < len(race.humans)))


def ranked_after(race, outcome):
    """A ranked race's end for its humans (RANKED.md 3.6): no Race Again vote (each goes back to the hub); after a
    call-off every human but the no-shows goes back to the front of its ladder's queue, keeping its search time."""
    back = []
    for slot, a in enumerate(race.humans):
        if a.race is race:
            a.race = None
        if outcome == "called_off" and slot not in race.no_shows and a.events is not None and not a.ticket \
                and a.lobby is None and not a.banned:
            back.append(a)
    for a in race.humans:
        a.ranked_mate = None
    pairs = {i: j for d in race.duos for i, j in (d, d[::-1])}
    for a in reversed(back):
        # round MM: back in every ladder it searched (a solo's Race and Showoff; a duo's Race)
        a.queue_keys = getattr(race, "keys", {}).get(a.id) or [("ranked", "", race.ranked)]
        mate = next((b for b in back if b.id == pairs.get(a.id)), None)    # a duo both back: one ticket again
        if mate is not None and mate.ticket:
            a.ticket, a.ranked_mate, mate.ranked_mate = mate.ticket, mate, a
        else:
            a.ticket = core.S.next_ticket
            core.S.next_ticket += 1
        core.S.queue.insert(0, (a, race.joined.get(a.id, time.monotonic())))
    for a in back:
        core.S.push(a, "queue.status", {"queue": matchmaking.queue_json(a)})
    if back:
        core.log(f"race {race.id}: called off: {', '.join(a.name for a in back)} back in the ranked queue")
    parties.party_ranked_after(race, back)      # round S2 (SOCIAL.md 4.6, Q-S12): a duo's no-show ends its party
