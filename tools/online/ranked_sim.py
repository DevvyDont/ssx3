#!/usr/bin/env python3
"""ranked_sim.py: the tuning simulation behind 0.9.0's ranked ladders and rider levels (rounds R0 and R0b; the
workspace's docs/online/RANKED.md v2, sections 3-5 and 11). Python's standard library only; nothing here touches the
hub.

The rating is Weng and Lin's Bayesian approximation (R. C. Weng, C.-J. Lin, "A Bayesian Approximation Method for
Online Ranking", Journal of Machine Learning Research 12 (2011) 267-300): the Bradley-Terry full-pair model (the
paper's Algorithm 1; RANKED.md 3.2's choice) and the Plackett-Luce model (its Algorithm 4, as the MIT-licensed
openskill.py builds it; v0's idea). The formulas are written out here so the hub (also standard library only) can
copy them with no dependency; `self-test` checks them against hand values, openskill.py's README numbers and an
independent transcription of Algorithm 1.

Simulated riders have a true skill; a match's finishing order comes from skill plus noise (DNFs and leavers last).
The visible rank points (RANKED.md 3.3's RP; `rr` here) follow the hidden rating. The queue itself (its windows, the
60 s fill, the early start, the rematch cap) isn't modelled: groups are riders near each other in rating, with some
mixing. What it reports, as Markdown tables (RANKED.md 11 pastes them):

    ranked_sim.py self-test            the rating maths (exit 1 on a failure)
    ranked_sim.py examples             the visible points' worked examples (3, 4, 6 humans; 1v1)
    ranked_sim.py models               Plackett-Luce against Bradley-Terry: the scale by lobby size, and tracking on
                                       the shared mapping and at an equal scale
    ranked_sim.py tracking             how fast the visible rank tracks true skill, by population and lobby size
    ranked_sim.py placement            placement accuracy after 3, 5 and 10 matches
    ranked_sim.py season               inflation / deflation over a season, Champion's gate, the soft reset
    ranked_sim.py sweep                the points formula's and tau's parameters
    ranked_sim.py alpha                today's three riders on the ladders; small ladders' extremes (a dominant
                                       rider, two riders letting the third win)
    ranked_sim.py levels               the XP rules: XP an hour by match (v1 and v2), the level curve, the backfill
                                       on a synthetic alpha history (the box's aggregates of 2026-12-15: no names)
    ranked_sim.py v3                   v3 (RANKED.md 19): the gap rule, the lobby guard, an alpha-sized population
    ranked_sim.py signs                rounds RP and RP2: can a win lose points or a loss gain them (the box's
                                       lopsided 1v1 and lopsided wins above target: v3 against round RP; each place
                                       against the lobby's expectation, a census on both ladders and RP's drift from
                                       the hidden rating: round RP against round RP2, and RP2's counterweight)
    ranked_sim.py all                  every table (RANKED.md v2 section 11: `all --reps 40 --seeds 3`)

Options: --reps N (repetitions per table cell, default 20), --seed S (the first seed, default 1), --seeds K (run
every table with seeds S .. S+K-1 and print each number as their mean, then +- half their range: the spread a
difference between two rows must beat), --model bt|pl (every table's model), --set NAME=VALUE (any Params default,
e.g. --set tau=0.0833 or --set gamma=1/k). Deterministic for given seeds. Run time: `all --reps 40` takes about 50 s
per seed on the dev PC (Python 3.12), so `--seeds 3` about two and a half minutes; round RR timed v1's `all --reps 40`
at 72 s on its machine against about 20 s here, so allow three times as long on a slower one.
"""
import argparse
import math
import random
import statistics
import sys

# ---- the rating: Weng-Lin -----------------------------------------------------------------------------------------

MU0 = 25.0              # a new rider's mean skill
SIGMA0 = 25.0 / 3.0     # a new rider's uncertainty
BETA = 25.0 / 6.0       # the performance noise of one match
KAPPA = 0.0001          # the floor of a variance's shrink factor (keeps sigma positive)
TAU = 25.0 / 300.0      # the dynamics: added to sigma (in quadrature) before every match, so ratings keep moving


DEFAULTS = {}           # main()'s --model and --set overrides, applied to every Params


class Params:
    """The rating's and the visible points' parameters (RANKED.md 3.2-3.3; the defaults are v1's choices)."""

    def __init__(self, **kw):
        self.model = "bt"           # bt (Bradley-Terry full pair: v1's and v2's) | pl (Plackett-Luce)
        self.gamma = "paper"        # gamma_q: paper (sigma_i / c, the paper's own) | 1/k (its Table 3: k riders)
        self.mu, self.sigma, self.beta, self.kappa, self.tau = MU0, SIGMA0, BETA, KAPPA, 0.2
        # the visible rank points: W(n) * (s - lam * e) + alpha * (T - RR), clamped
        self.w0, self.w1 = 14.0, 2.0        # W(n) = w0 + w1 * n: 18 (1v1), 20 (3 humans), 22 (4), 26 (6)
        self.lam = 0.75                     # how much the lobby's expected order scales the place table (v2;
                                            # v1 had 0.5: RANKED.md 3.3, the review's S8)
        self.alpha = 0.15                   # the pull toward the hidden rating's target, per match
        self.min_gain = 3                   # a sole first place gains at least this; a last loses at least this
        self.max_step = 60
        self.placement = 5                  # matches before a rank shows
        self.place_k = 0.5                  # placement puts RR at the target of mu - place_k * sigma
        self.place_cap = 1200               # ... at most Diamond I (round LM: divisions count upward)
        self.rr_per_mu = 40.0               # one division (100 RR) per 2.5 points of mu (0.3 sigma0)
        self.mu_floor = 6.25                # Bronze I 0 RR at this mu: Gold II's middle (750 RR) at mu 25,
                                            # Champion (1500) at 43.75 = 25 + 2.25 sigma0
        self.champ_opp = 8                  # Champion shows only with this many distinct rated opponents ...
        self.champ_matches = 20             # ... and this many rated matches in the season (v2: the review's S2)
        self.gap_p = 0.95                   # v3 (RANKED.md 19.2, the gap rule): a winner the model gave P >= gap_p of
        self.gap_cap = 5                    # finishing ahead of every other rated human gains gap_cap at most (no
                                            # min_gain); gap_cap None: v2 (no cap)
        self.gap_min = 1                    # round RP: ... and a sole first among them gap_min at least (None: v3 as
                                            # round UR built it, no floor: the pull could turn a win into a loss)
        self.half_min = 1                   # round RP2 (the user's rule): a place above the middle (s > 0) gains at
                                            # least half_min, one below it (s < 0) loses at least half_min; the exact
                                            # middle (s = 0) swings (None: round RP's rule, 3.3's middle unclamped)
        self.half_cap = None                # round RP2's counterweight, measured and not adopted (RANKED.md 23.3):
                                            # RP above its target, a place above the middle gains half_cap at most
                                            # (or its floor); below its target, one below the middle loses half_cap
                                            # at most (or a last place's min_gain)
        self.guard_day = 5                  # v3 (19.2, the lobby guard): a pair's first 5 lobby results a day count
        for k, v in dict(DEFAULTS, **kw).items():
            if not hasattr(self, k):
                raise KeyError(k)
            setattr(self, k, v)

    def w(self, n):
        return self.w0 + self.w1 * n


def rate(teams, ranks, p, tau=None, mask=None):
    """One match. TEAMS: a list of teams, each a list of (mu, sigma); RANKS: each team's place (1 best; equal places
    tie). @return the teams' new (mu, sigma), in the same shape. Each rider is a team of one in RANKED.md's ladders;
    teams are here for openskill.py's README check. MASK (v3's lobby guard; Bradley-Terry only): mask[i][q] False
    leaves the pair out of both teams' sums."""
    t = p.tau if tau is None else tau
    teams = [[(m, math.sqrt(s * s + t * t)) for m, s in team] for team in teams]
    tmu = [sum(m for m, _ in team) for team in teams]
    tsq = [sum(s * s for _, s in team) for team in teams]
    n = len(teams)
    b2 = p.beta * p.beta
    omega, delta = [0.0] * n, [0.0] * n
    if p.model == "pl":
        # Weng-Lin Algorithm 4 (Plackett-Luce): c over every team; C_q = the teams placed at q or below
        c = math.sqrt(sum(tsq[i] + b2 for i in range(n)))
        e = [math.exp(tmu[i] / c) for i in range(n)]
        sum_q = [sum(e[i] for i in range(n) if ranks[i] >= ranks[q]) for q in range(n)]
        a = [sum(1 for i in range(n) if ranks[i] == ranks[q]) for q in range(n)]
        for i in range(n):
            om = de = 0.0
            for q in range(n):
                if ranks[q] <= ranks[i]:            # q placed ahead of i, or tied with it
                    pr = e[i] / sum_q[q]
                    de += pr * (1.0 - pr) / a[q]
                    om += ((1.0 - pr) if q == i else -pr) / a[q]
            gamma = math.sqrt(tsq[i]) / c if p.gamma == "paper" else 1.0 / n
            omega[i] = om * tsq[i] / c
            delta[i] = de * tsq[i] / (c * c) * gamma
    else:
        # Weng-Lin Algorithm 1 (Bradley-Terry, full pairing): every pair compared on its own c_iq
        for i in range(n):
            for q in range(n):
                if q == i or (mask is not None and not mask[i][q]):
                    continue
                ciq = math.sqrt(tsq[i] + tsq[q] + 2.0 * b2)
                piq = 1.0 / (1.0 + math.exp((tmu[q] - tmu[i]) / ciq))
                score = 1.0 if ranks[q] > ranks[i] else 0.5 if ranks[q] == ranks[i] else 0.0
                gamma = math.sqrt(tsq[i]) / ciq if p.gamma == "paper" else 1.0 / n
                omega[i] += tsq[i] / ciq * (score - piq)
                delta[i] += gamma * tsq[i] / (ciq * ciq) * piq * (1.0 - piq)
    out = []
    for i, team in enumerate(teams):
        new = []
        for m, s in team:
            share = s * s / tsq[i]
            new.append((m + share * omega[i], s * math.sqrt(max(1.0 - share * delta[i], p.kappa))))
        out.append(new)
    return out


def rate_riders(ratings, ranks, p, mask=None):
    """RANKED.md's case: each rider alone. RATINGS: [(mu, sigma)]; @return the new [(mu, sigma)]."""
    return [t[0] for t in rate([[r] for r in ratings], ranks, p, mask=mask)]


def win_prob(a, b, p):
    """P(rider a ahead of rider b) under the model's pairwise form: logistic((mu_a - mu_b) / c_ab)."""
    c = math.sqrt(a[1] ** 2 + b[1] ** 2 + 2.0 * p.beta ** 2)
    return 1.0 / (1.0 + math.exp((b[0] - a[0]) / c))


# ---- the visible rank (RANKED.md 3.1, 3.3) ------------------------------------------------------------------------

TIERS = ["Bronze", "Silver", "Gold", "Platinum", "Diamond"]
CHAMPION_RR = 1500


def label(rr):
    """'Gold II' for 750 RR; 'Champion' from 1500."""
    if rr >= CHAMPION_RR:
        return "Champion"
    d = int(rr) // 100
    return f"{TIERS[d // 3]} {['I', 'II', 'III'][d % 3]}"


def division(rr):
    """0 (Bronze I) .. 14 (Diamond III), 15 Champion."""
    return min(15, max(0, int(rr) // 100))


def target(mu, sigma, p, k=0.0):
    """The visible rank a hidden rating points at: rr_per_mu RR per point of mu - k * sigma above mu_floor (never
    below 0)."""
    return max(0.0, p.rr_per_mu * (mu - k * sigma - p.mu_floor))


def place_scores(ranks):
    """Each rated human's place score s in [-1, 1]: (n - 2p + 1) / (n - 1), p the place among the humans (ties share
    their places' mean). 1st +1, last -1; 3 humans: +1, 0, -1; 6: +1, +0.6, +0.2, -0.2, -0.6, -1."""
    n = len(ranks)
    out = []
    for r in ranks:
        ahead = sum(1 for x in ranks if x < r)
        tied = sum(1 for x in ranks if x == r)
        pl = ahead + (tied + 1) / 2.0
        out.append((n - 2.0 * pl + 1.0) / (n - 1.0))
    return out


def expected_scores(ratings, p):
    """Each human's expected place score from the hidden ratings: mean over the others of 2 P(ahead) - 1."""
    n = len(ratings)
    return [sum(2.0 * win_prob(ratings[i], ratings[j], p) - 1.0 for j in range(n) if j != i) / (n - 1.0)
            for i in range(n)]


def points(rr, s, e, n, tgt, p, sole_first, last, capped=False):
    """The visible change for one rider: W(n) * (s - lam * e) + alpha * (target - RR), rounded and clamped (a sole
    first place gains, a last place loses, at least min_gain; no step past max_step; RR never below 0). v3's gap rule:
    CAPPED (a winner the model gave P >= gap_p) at most +gap_cap in all, no min_gain; round RP: a capped sole first
    gap_min at least (None: no floor, as round UR built it). Round RP2 (RANKED.md 23, the user's rule): a place above
    the middle (S > 0) gains half_min at least and one below it (S < 0) loses half_min at least, whatever the pull and
    the lobby's strength; the exact middle (S = 0) is not clamped (half_min None: round RP's rule). HALF_CAP (the
    counterweight round RP2 measured, off): with RR above TGT a place above the middle gains at most half_cap (or its
    floor), with RR below TGT one below the middle loses at most half_cap (or a last place's min_gain)."""
    raw = p.w(n) * (s - p.lam * e) + p.alpha * (tgt - rr)
    d = int(round(raw))
    if capped:
        d = min(d, p.gap_cap)
    lo = None
    if sole_first:
        lo = p.gap_min if capped else p.min_gain
        if lo is not None:
            d = max(d, lo)
    if p.half_min is not None:
        if s > 1e-9:
            d = max(d, p.half_min)
        elif s < -1e-9:
            d = min(d, -p.half_min)
    if last:
        d = min(d, -p.min_gain)
    if p.half_cap is not None and p.half_min is not None:
        if s > 1e-9 and rr > tgt:
            d = min(d, max(p.half_cap, p.half_min if lo is None else lo))
        elif s < -1e-9 and rr < tgt:
            d = max(d, -max(p.half_cap, p.min_gain if last else p.half_min))
    d = max(-p.max_step, min(p.max_step, d))
    return max(-int(rr), d)


class Ladder:
    """One rider's place on one ladder: the hidden rating, the visible RR, placement."""

    __slots__ = ("mu", "sigma", "rr", "matches", "placed", "peak", "opp", "opp_at")

    def __init__(self, p):
        self.mu, self.sigma, self.rr, self.matches, self.placed, self.peak = p.mu, p.sigma, 0.0, 0, False, 0.0
        self.opp = set()                    # the distinct rated opponents met this season (Champion's gate)
        self.opp_at = None                  # the match at which they reached champ_opp


def shown_rr(x, p):
    """The RR the rank shows: Champion (1500 and up) only past its gate (champ_opp distinct opponents and
    champ_matches matches this season); below the gate the rank stops at Diamond III (1499)."""
    if x.rr >= CHAMPION_RR and (len(x.opp) < p.champ_opp or x.matches < p.champ_matches):
        return CHAMPION_RR - 1.0
    return x.rr


def play(ladders, ranks, p, mask=None):
    """A rated match: LADDERS (the humans' Ladder), RANKS their places among the humans (DNFs and leavers tied
    last). Updates the hidden ratings, then the visible points of placed riders; placement at its last match. v3
    (RANKED.md 19.2): MASK (the lobby guard: mask[i][j] False) leaves a pair out of both riders' update, their s, e and
    W(n) (n the rider and its counted opponents), a rider with no counted pair out of the match (unchanged, delta
    None); the gap rule (a rider nobody counted finished ahead of, given P >= gap_p of finishing ahead of all of them:
    the pairs' product) gains gap_cap at most (round RP: a sole first gap_min at least; round RP2: points' halves).
    Without a mask: v2's place scores, unchanged. @return each rider's visible change (None in placement, at
    placement, or left out)"""
    n = len(ladders)
    opp = [[j for j in range(n) if j != i and (mask is None or mask[i][j])] for i in range(n)]
    live = [i for i in range(n) if opp[i]]
    before = {i: (ladders[i].mu, ladders[i].sigma) for i in live}
    sub = None if mask is None else [[mask[i][j] for j in live] for i in live]
    after = dict(zip(live, rate_riders([before[i] for i in live], [ranks[i] for i in live], p, sub)))
    deltas = [None] * n
    for i in live:
        x = ladders[i]
        sc = [1.0 if ranks[j] > ranks[i] else 0.5 if ranks[j] == ranks[i] else 0.0 for j in opp[i]]
        pw = [win_prob(before[i], before[j], p) for j in opp[i]]
        s_i = sum(2.0 * v - 1.0 for v in sc) / len(sc)
        e_i = sum(2.0 * v - 1.0 for v in pw) / len(pw)
        sole, last = all(v == 1.0 for v in sc), all(v <= 0.5 for v in sc) and any(v == 0.0 for v in sc)
        capped = p.gap_cap is not None and all(v >= 0.5 for v in sc) and math.prod(pw) >= p.gap_p
        x.mu, x.sigma = after[i]
        x.matches += 1
        x.opp.update(id(ladders[j]) for j in opp[i])
        if x.opp_at is None and len(x.opp) >= p.champ_opp:
            x.opp_at = x.matches
        if x.placed:
            d = points(x.rr, s_i, e_i, len(sc) + 1, target(x.mu, x.sigma, p), p, sole, last, capped)
            x.rr += d
            deltas[i] = d
        elif x.matches >= p.placement:
            x.placed = True
            x.rr = min(float(p.place_cap), target(x.mu, x.sigma, p, p.place_k))
        x.peak = max(x.peak, x.rr) if x.placed else x.peak
    return deltas


def guard_mask(counts, key, ids, p):
    """v3's lobby guard (RANKED.md 19.2): a lobby result's mask for riders IDS (any hashable) from COUNTS {(key, a,
    b): results} (KEY: the day, or anything a day stands for): a pair counts while it has fewer than guard_day."""
    return [[i != j and counts.get((key,) + tuple(sorted((a, b), key=str)), 0) < p.guard_day for j, b in
             enumerate(ids)] for i, a in enumerate(ids)]


def guard_count(counts, key, ids):
    """Each pair of IDS (the riders rated in a lobby result) counted once more for KEY."""
    for i, a in enumerate(ids):
        for b in ids[i + 1:]:
            k = (key,) + tuple(sorted((a, b), key=str))
            counts[k] = counts.get(k, 0) + 1


def soft_reset(x, p, keep=0.75, sigma_min=4.0, placement=3, centre=None):
    """A new season (RANKED.md 3.5): the hidden mean keeps KEEP of its distance from CENTRE (v2: the ladder's mean mu,
    which drifts a little from MU0 with unequal sigmas; MU0 when not given), sigma grows to at least SIGMA_MIN, the
    rank hides again for PLACEMENT matches (counted on from the ladder's usual placement), the opponents start
    again."""
    c = p.mu if centre is None else centre
    x.mu = c + keep * (x.mu - c)
    x.sigma = max(x.sigma, sigma_min)
    x.placed, x.matches, x.rr, x.peak = False, p.placement - placement, 0.0, 0.0
    x.opp, x.opp_at = set(), None


# ---- the simulated world ------------------------------------------------------------------------------------------

class World:
    """N riders with true skills (mean MU0, sd SPREAD); a match's order is true skill + Normal(0, PERF) per rider,
    with DNFs and leavers (each with their chance) tied last. LEARN: the share of riders still learning (their true
    skill starts LEARN_GAP lower and closes with a half-life of LEARN_HALF of their own matches)."""

    def __init__(self, rng, n, spread=BETA, perf=BETA, dnf=0.03, leave=0.01, learn=0.0, learn_gap=2.0,
                 learn_half=30):
        self.rng, self.perf, self.dnf, self.leave = rng, perf, dnf, leave
        self.base = [rng.gauss(MU0, spread) for _ in range(n)]
        self.gap = [learn_gap * spread if rng.random() < learn else 0.0 for _ in range(n)]
        self.half = learn_half
        self.played = [0] * n

    def true(self, i):
        return self.base[i] - self.gap[i] * 0.5 ** (self.played[i] / self.half)

    def add(self, spread=BETA):
        self.base.append(self.rng.gauss(MU0, spread))
        self.gap.append(0.0)
        self.played.append(0)
        return len(self.base) - 1

    def order(self, group):
        """The humans' places (1 best) for GROUP (rider indexes); DNFs and leavers share the last place."""
        perf = []
        for i in group:
            u = self.rng.random()
            gone = u < self.dnf + self.leave
            perf.append(-1e9 if gone else self.true(i) + self.rng.gauss(0.0, self.perf))
        srt = sorted(range(len(group)), key=lambda k: -perf[k])
        ranks = [0] * len(group)
        place = 0
        for pos, k in enumerate(srt):
            if pos == 0 or perf[k] != perf[srt[pos - 1]]:
                place = pos + 1
            ranks[k] = place
        for i in group:
            self.played[i] += 1
        return ranks


def groups_of(online, size_lo, size_hi, key, rng, matched=True, window=4.0):
    """The ranked queue's groups (RANKED.md 4.1) from the riders ONLINE: sorted by KEY (the hidden rating: riders near
    each other) plus Normal(0, WINDOW) (the queue's window and who arrives when mix neighbours), or shuffled (MATCHED
    false); cut into as few groups of SIZE_LO..SIZE_HI as hold them, sizes even."""
    riders = list(online)
    rng.shuffle(riders)
    if matched:
        jit = {i: key(i) + rng.gauss(0.0, window) for i in riders}
        riders.sort(key=lambda i: jit[i])
    if len(riders) < size_lo:
        return []
    g = math.ceil(len(riders) / size_hi)
    while g > 1 and len(riders) // g < size_lo:
        g -= 1
    out, at = [], 0
    for k in range(g):
        n = len(riders) // g + (1 if k < len(riders) % g else 0)
        if n > size_hi:                         # (the leftovers of a too-small last group sit out)
            n = size_hi
        out.append(riders[at:at + n])
        at += n
    return [x for x in out if len(x) >= size_lo]


def spearman(xs, ys):
    def ranks(v):
        idx = sorted(range(len(v)), key=lambda i: v[i])
        r = [0.0] * len(v)
        i = 0
        while i < len(v):
            j = i
            while j + 1 < len(v) and v[idx[j + 1]] == v[idx[i]]:
                j += 1
            for k in range(i, j + 1):
                r[idx[k]] = (i + j) / 2.0
            i = j + 1
        return r
    if len(xs) < 3:
        return float("nan")
    rx, ry = ranks(xs), ranks(ys)
    mx, my = statistics.fmean(rx), statistics.fmean(ry)
    num = sum((a - mx) * (b - my) for a, b in zip(rx, ry))
    den = math.sqrt(sum((a - mx) ** 2 for a in rx) * sum((b - my) ** 2 for b in ry))
    return num / den if den else float("nan")


_CAL = {}


def calibrate(p, size, spread, perf, rng_seed=99):
    """The converged hidden rating per true skill, for lobbies of SIZE humans: mu ~ MU0 + k (true - MU0). Fitted on 30
    riders x 400 matches each, three times, random groups (the order's information doesn't depend on who meets whom).
    The 'true rank' of a rider is target(MU0 + k (true - mean true)): where the ladder ends up."""
    key = (p.model, p.gamma, p.beta, p.tau, size, round(spread, 3), round(perf, 3))
    if key in _CAL:
        return _CAL[key]
    rng = random.Random(rng_seed)
    xs, ys = [], []
    for _ in range(3):
        w = World(rng, 30, spread, perf, dnf=0.0, leave=0.0)
        lad = [Ladder(p) for _ in range(30)]
        lo, hi = (size, size) if isinstance(size, int) else size
        for _ in range(400 * 30 // ((lo + hi) // 2)):
            n = rng.randint(lo, hi)
            g = rng.sample(range(30), n)
            ranks = w.order(g)
            new = rate_riders([(lad[i].mu, lad[i].sigma) for i in g], ranks, p)
            for k, i in enumerate(g):
                lad[i].mu, lad[i].sigma = new[k]
        mt = statistics.fmean(w.base)
        xs += [b - mt for b in w.base]
        ys += [x.mu - statistics.fmean(y.mu for y in lad) for x in lad]
    k = sum(a * b for a, b in zip(xs, ys)) / sum(a * a for a in xs)
    _CAL[key] = k
    return k


def run_season(rng, p, n_riders, size, matches, spread=BETA, perf=BETA, p_on=0.6, matched=True, learn=0.0,
               join=None, dnf=0.03, leave=0.01):
    """One season: rounds in which each rider is online with chance P_ON and the online riders queue; groups of SIZE
    humans (an int, or (lo, hi)) are rated. Runs until the riders average MATCHES matches. JOIN: (at_round_share,
    count) new riders joining part way. @return a dict of per-rider snapshots and population series"""
    w = World(rng, n_riders, spread, perf, dnf, leave, learn)
    lad = [Ladder(p) for _ in range(n_riders)]
    lo, hi = (size, size) if isinstance(size, int) else size
    k = calibrate(p, size, spread, perf)
    marks = [3, 5, 10, 20, 40, 80, 150, 300]
    per = {m: [] for m in marks}            # per rider at its own m-th match: |division error|
    hid = {m: [] for m in marks}            # ... of the hidden rating's own target (no visible points)
    place_err = []
    series = []                             # (mean matches, mean RR of placed originals, mean mu, spearman)
    joined = False
    orig = n_riders
    rounds = 0
    while True:
        rounds += 1
        mean_m = statistics.fmean(x.matches for x in lad[:orig])
        if mean_m >= matches:
            break
        if join and not joined and mean_m >= join[0] * matches:
            for _ in range(join[1]):
                w.add(spread)
                lad.append(Ladder(p))
            joined = True
        online = [i for i in range(len(lad)) if rng.random() < p_on]
        for g in groups_of(online, lo, hi, lambda i: lad[i].mu, rng, matched):
            ranks = w.order(g)
            play([lad[i] for i in g], ranks, p)
            mt = statistics.fmean(w.true(j) for j in range(len(lad)))
            for i in g:
                x = lad[i]
                true_div = division(target(MU0 + k * (w.true(i) - mt), 0.0, p))
                if x.matches == p.placement and x.placed:
                    place_err.append(abs(division(x.rr) - true_div))
                if x.matches in per and x.placed:
                    per[x.matches].append(abs(division(x.rr) - true_div))
                if x.matches in hid:
                    hid[x.matches].append(abs(division(target(x.mu, 0.0, p)) - true_div))
        if rounds % 5 == 0:
            placed = [i for i in range(orig) if lad[i].placed]
            if placed:
                series.append((mean_m, statistics.fmean(lad[i].rr for i in placed),
                               statistics.fmean(x.mu for x in lad[:orig]),
                               spearman([lad[i].rr for i in placed], [w.true(i) for i in placed])))
    mt = statistics.fmean(w.true(j) for j in range(len(lad)))
    final = [(lad[i].rr, target(MU0 + k * (w.true(i) - mt), 0.0, p), w.true(i)) for i in range(len(lad))
             if lad[i].placed]
    return {"per": per, "hid": hid, "place": place_err, "series": series, "final": final, "k": k, "ladders": lad,
            "world": w}


# ---- the report: Markdown lines whose numbers merge over --seeds ----------------------------------------------------

class Num:
    """A number in the report, with its format (a format string, or a function of the value); None or NaN prints
    '-'. With --seeds N, render() prints the mean over the seeds and ' +-' half their range."""

    __slots__ = ("v", "fmt")

    def __init__(self, v, fmt="{:.2f}"):
        self.v, self.fmt = v, fmt


LINES = []              # the report being made: each line a tuple of strings and Nums


def out(*parts):
    LINES.append(parts)


def row(*cells):
    """A Markdown table row: each cell a string, a Num, or a tuple of them."""
    parts = ["| "]
    for k, c in enumerate(cells):
        if k:
            parts.append(" | ")
        parts.extend(c if isinstance(c, tuple) else (c,))
    parts.append(" |")
    out(*parts)


def render(reports):
    """Print the reports of one or more seeds as one: each Num is the mean over the seeds, then ' +-' half their
    range when the seeds differ (the spread a table's differences must beat)."""
    for lines in zip(*reports):
        if len({len(x) for x in lines}) != 1:
            raise RuntimeError(f"the seeds' reports differ in shape at: {lines[0]}")
        text = []
        for parts in zip(*lines):
            a = parts[0]
            if not isinstance(a, Num):
                text.append(a)
                continue
            vals = [x.v for x in parts if x.v is not None and x.v == x.v]
            if not vals:
                text.append("-")
                continue
            m = statistics.fmean(vals)
            text.append(a.fmt(m) if callable(a.fmt) else a.fmt.format(m))
            half = (max(vals) - min(vals)) / 2.0
            if half > 0:
                sp = "{:.0f}" if callable(a.fmt) else a.fmt.replace("+", "").replace("%", "")
                text.append(" +-" + sp.format(half))
        print("".join(text))


def rng_for(args, *key):
    """A table's own random stream from the seed and the table's key. Rows that compare variants share a key, so
    they see the same simulated riders (common random numbers): their differences are the variants', not luck's."""
    return random.Random("/".join(str(k) for k in (args.seed,) + key))


def mean_or_dash(v, fmt="{:.2f}"):
    v = [x for x in v if x == x]
    return Num(statistics.fmean(v) if v else None, fmt)


def median_or_dash(v, fmt="{:.0f}"):
    return Num(statistics.median(v) if v else None, fmt)


def share_le(v, lim):
    return Num(100.0 * sum(1 for x in v if x <= lim) / len(v) if v else None, "{:.0f}%")


def pct(a, b, fmt="{:.0f}%"):
    return Num(100.0 * a / b if b else None, fmt)


def rr_label(v):
    """'Gold II (742)' for a (mean) RP."""
    return f"{label(v)} ({v:.0f})"


def size_name(size):
    if size == 2:
        return "1v1 (Showoff)"
    return f"{size[0]}-{size[1]}" if isinstance(size, tuple) else str(size)


def true_div(w, i, k, mt, p):
    """The division rider I's true skill converges to (the calibrated scale K around the population's mean MT)."""
    return division(target(MU0 + k * (w.true(i) - mt), 0.0, p))


# ---- the reports --------------------------------------------------------------------------------------------------

def cmd_self_test(_args):
    """The maths against hand values, openskill.py's README (its 2v2 example; MIT; numbers only) and an independent
    Bradley-Terry vector (round RR's own transcription of the paper's Algorithm 1)."""
    fails = 0

    def check(name, got, want, tol=1e-9):
        nonlocal fails
        ok = abs(got - want) <= tol
        fails += not ok
        print(f"- {'ok  ' if ok else 'FAIL'} {name}: {got:.12f} (want {want:.12f})")

    p = Params(model="pl", tau=TAU)
    # openskill.py README: two teams of two default riders, the first team wins (tau applied in rate(), as there)
    (w1, w2), (l1, _) = rate([[(MU0, SIGMA0), (MU0, SIGMA0)], [(MU0, SIGMA0), (MU0, SIGMA0)]], [1, 2], p)
    check("2v2 winner mu (openskill README)", w1[0], 26.964294621803063)
    check("2v2 loser mu (openskill README)", l1[0], 23.035705378196937)
    check("2v2 sigma (openskill README)", w1[1], 8.177962604389991)
    # 1v1 by hand: c = sqrt(2 (sigma^2 + beta^2)), p = 1/2, omega = sigma^2 / (2c), sigma'^2 = sigma^2 (1 - g/4 ...)
    c = math.sqrt(2.0 * (SIGMA0 ** 2 + BETA ** 2))
    a, b = [t[0] for t in rate([[(MU0, SIGMA0)], [(MU0, SIGMA0)]], [1, 2], p, tau=0.0)]
    check("1v1 winner mu (by hand)", a[0], MU0 + 0.5 * SIGMA0 ** 2 / c)
    check("1v1 loser mu (by hand)", b[0], MU0 - 0.5 * SIGMA0 ** 2 / c)
    check("1v1 sigma (by hand)", a[1], SIGMA0 * math.sqrt(1.0 - 0.25 * SIGMA0 ** 2 / c ** 2 * SIGMA0 / c))
    # a tie between equals moves no mean; a three-way order is zero-sum for equal sigmas; ranks keep their order
    t = rate_riders([(MU0, SIGMA0), (MU0, SIGMA0)], [1, 1], p)
    check("1v1 draw between equals: mu unchanged", t[0][0], MU0)
    t3 = rate_riders([(MU0, SIGMA0)] * 3, [1, 2, 3], p)
    check("3 riders: the means' sum unchanged", sum(m for m, _ in t3), 3 * MU0)
    ok = t3[0][0] > t3[1][0] > t3[2][0]
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} 3 riders: 1st > 2nd > 3rd after the match")
    t6 = rate_riders([(MU0, SIGMA0)] * 4 + [(MU0, SIGMA0)] * 2, [1, 2, 3, 4, 5, 5], p)
    check("6 riders, two DNFs tied last: the DNFs' means equal", t6[4][0], t6[5][0])
    pb = Params(model="bt", tau=0.0)
    tb = rate_riders([(MU0, SIGMA0), (MU0, SIGMA0)], [1, 2], pb)
    cb = math.sqrt(2.0 * SIGMA0 ** 2 + 2.0 * BETA ** 2)
    check("Bradley-Terry 1v1 winner mu (by hand)", tb[0][0], MU0 + SIGMA0 ** 2 / cb * 0.5)
    check("Bradley-Terry 1v1 = Plackett-Luce 1v1", tb[1][1], b[1])
    tb3 = rate_riders([(MU0, SIGMA0)] * 3, [1, 2, 3], pb)
    check("Bradley-Terry, 3 riders: the means' sum unchanged", sum(m for m, _ in tb3), 3 * MU0)
    check("Bradley-Terry, 3 riders: 2nd unchanged between equals", tb3[1][0], MU0)
    tb4 = rate_riders([(MU0, SIGMA0)] * 4, [1, 2, 3, 3], pb)
    check("Bradley-Terry, two DNFs tied last: their means equal", tb4[2][0], tb4[3][0])
    # v2 (the review's nit 11): 4 riders of unequal ratings with a tie for 2nd, tau 0.2, against the review's own
    # transcription of Algorithm 1 (rr/work/scen/verify_bt.py; it agreed with rate() to 7e-15 on 20,000 lobbies)
    want = [(30.94365796832646, 4.662736447096922), (25.898798873906117, 6.780943955229222),
            (22.678977193582856, 2.9586644385504624), (29.19463641772682, 1.80431292042111)]
    got = rate_riders([(27.0, 5.0), (25.0, SIGMA0), (22.0, 3.0), (30.0, 1.8)], [1, 2, 2, 4], Params(model="bt",
                                                                                                    tau=0.2))
    for k, ((gm, gs), (wm, ws)) in enumerate(zip(got, want)):
        check(f"Bradley-Terry, 4 riders with a tie, rider {k + 1} mu (independent)", gm, wm, 1e-12)
        check(f"Bradley-Terry, 4 riders with a tie, rider {k + 1} sigma (independent)", gs, ws, 1e-12)
    # the visible points' table
    s = place_scores([1, 2, 3, 4, 5, 6])
    check("place score, 6 humans, 2nd", s[1], 0.6)
    s = place_scores([1, 2, 2])
    check("place score, a tie for 2nd of 3", s[1], -0.5)
    check("target: mu 25 -> Gold II's middle", target(25.0, 0.0, p), 750.0)
    ok = label(750) == "Gold II" and label(1499) == "Diamond III" and label(0) == "Bronze I" and label(1500) == \
        "Champion"
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} labels: Bronze I .. Diamond III, Champion")
    # Champion's gate: 1600 RP with 2 opponents shows Diamond III; with 8 opponents and 20 matches, Champion
    x = Ladder(Params())
    x.rr, x.matches, x.opp = 1600.0, 30, {1, 2}
    ok = label(shown_rr(x, Params())) == "Diamond III"
    x.opp = set(range(8))
    ok = ok and label(shown_rr(x, Params())) == "Champion"
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} Champion's gate: 2 opponents -> Diamond III; 8 opponents, 30 matches -> "
          "Champion")
    # v3 (RANKED.md 19.2): the lobby guard's mask and the gap rule
    pb = Params()
    r3 = [(27.0, 3.0), (24.0, 4.0), (22.0, 2.5)]
    full = rate_riders(r3, [2, 1, 3], pb)
    allm = rate_riders(r3, [2, 1, 3], pb, [[i != j for j in range(3)] for i in range(3)])
    check("guard: an all-true mask = no mask (rider 0's mu)", allm[0][0], full[0][0], 0.0)
    cut = rate_riders(r3, [2, 1, 3], pb, [[False, False, True], [False, False, True], [True, True, False]])
    one = rate_riders([r3[0], r3[2]], [1, 2], pb)
    check("guard: pair (0, 1) masked = rider 0's 1v1 against rider 2 (mu)", cut[0][0], one[0][0], 1e-12)
    check("guard: ... and sigma", cut[0][1], one[0][1], 1e-12)
    lads = [Ladder(pb) for _ in range(3)]
    for x, (m, sg) in zip(lads, r3):
        x.mu, x.sigma, x.placed, x.rr, x.matches = m, sg, True, 700.0, 10
    d = play(lads, [2, 1, 3], pb, [[False, False, True], [False, False, True], [True, True, False]])
    check("guard: play's masked mu = the 1v1's", lads[0].mu, one[0][0], 1e-12)
    ok = d[0] is not None and d[1] is not None and d[2] is not None
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} guard: every rider with a counted pair rated ({d})")
    hi, lo = Ladder(pb), Ladder(pb)
    hi.mu, hi.sigma, hi.placed, hi.rr, hi.matches = 45.0, 1.75, True, 1100.0, 30
    lo.mu, lo.sigma, lo.placed, lo.rr, lo.matches = 22.0, 1.75, True, 600.0, 30
    pw = win_prob((45.0, 1.75), (22.0, 1.75), pb)
    d = play([hi, lo], [1, 2], pb)
    ok = pw >= 0.95 and d[0] == 5
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} gap rule: a {pw:.3f} favourite's win {d[0]:+d} (want +5: the pull capped)")
    v2 = Params(gap_cap=None)
    hi2, lo2 = Ladder(v2), Ladder(v2)
    hi2.mu, hi2.sigma, hi2.placed, hi2.rr, hi2.matches = 45.0, 1.75, True, 1100.0, 30
    lo2.mu, lo2.sigma, lo2.placed, lo2.rr, lo2.matches = 22.0, 1.75, True, 600.0, 30
    d2 = play([hi2, lo2], [1, 2], v2)
    ok = d2[0] > 5 and d2[1] == d[1] and abs(hi2.mu - hi.mu) < 1e-12
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} gap rule off (v2): {d2[0]:+d}; the loser's side and the hidden rating "
          "unchanged by the cap")
    # round RP (RANKED.md 19.2): the box's lopsided 1v1 (BOX_RP): v3 without a floor gave the winner -10 .. -3
    dw0, dl0, w0, l0 = box_walk(Params(gap_min=None, half_min=None))
    dw1, dl1, w1, l1 = box_walk(Params())
    ok = dw0 == [-10, -8, -6, -4, -3] and dl0 == [-3] * 5 and w0.rr == 1421 and l0.rr == 136
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} round RP: the box's five 1v1 wins without the floor {dw0} (the box's -10 .. "
          f"-3), the loser {dl0}")
    ok = all(d >= 1 for d in dw1) and all(d <= -1 for d in dl1) and dl1 == dl0 and w1.rr == 1457 \
        and (w1.mu, w1.sigma, l1.mu, l1.sigma) == (w0.mu, w0.sigma, l0.mu, l0.sigma)
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} round RP: with the floor the winner {dw1} (+1 at least), the loser {dl1} "
          "(-1 at most), the hidden ratings unchanged")
    hi3 = settled(Params(), 60.0)
    hi3.rr += 150.0
    tie = settled(Params(), 25.0)
    d3 = play([hi3, tie], [1, 1], Params())
    ok = d3[0] < 0
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} round RP: a capped draw (a tied first, RP 150 above target) is no win: no "
          f"floor ({d3[0]:+d})")
    # round RP2 (RANKED.md 23, the user's rule): above the middle gains, below it loses; the exact middle is free
    rp, rp2 = Params(half_min=None), Params()

    def lobby(q, mus, rr_off, ranks):
        """Settled riders at MUS (the first one RR_OFF above its target) through one match; @return (the first
        rider's change, its Ladder)."""
        lad = [settled(q, m) for m in mus]
        lad[0].rr += rr_off
        return play(lad, ranks, q)[0], lad[0]
    fav = [lobby(q, [40.0] + [25.0] * 5, 50.0, [2, 1, 3, 4, 5, 6]) for q in (rp, rp2)]
    dog = [lobby(q, [12.0] + [25.0] * 5, -50.0, [5, 1, 2, 3, 4, 6]) for q in (rp, rp2)]
    ok = fav[0][0] < 0 and fav[1][0] >= 1 and dog[0][0] > 0 and dog[1][0] <= -1 \
        and (fav[0][1].mu, fav[0][1].sigma, dog[0][1].mu) == (fav[1][1].mu, fav[1][1].sigma, dog[1][1].mu)
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} round RP2: a heavy favourite's 2nd of 6 (RP 50 above target) {fav[1][0]:+d} "
          f"(round RP {fav[0][0]:+d}); an underdog's 5th of 6 (RP 50 below) {dog[1][0]:+d} (round RP {dog[0][0]:+d}); "
          "the hidden rating unchanged")
    mid = [[lobby(q, [m] + [25.0] * 4, off, [3, 1, 2, 4, 5])[0] for q in (rp, rp2)]
           for m, off in ((40.0, 50.0), (12.0, -50.0))]
    tie = [[lobby(q, [m] + [25.0] * 3, off, [2, 1, 2, 4])[0] for q in (rp, rp2)] for m, off in ((40.0, 50.0),
                                                                                                 (12.0, -50.0))]
    ok = all(a == b for a, b in mid + tie) and mid[0][1] < 0 < mid[1][1] and tie[0][1] < 0 < tie[1][1]
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} round RP2: the 3rd of 5 ({[m[1] for m in mid]}) and a tie at the middle of 4 "
          f"({[x[1] for x in tie]}) free, as round RP")
    one = [[lobby(q, [m, 25.0], off, rk)[0] for q in (rp, rp2)] for m in (10.0, 25.0, 45.0)
           for off in (-150.0, 0.0, 150.0) for rk in ([1, 2], [2, 1], [1, 1])]
    ok = all(a == b for a, b in one)
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} round RP2: a 1v1 as before ({len(one)} cases: wins, losses, draws)")
    cw = Params(half_cap=2)
    ok = points(800.0, 0.6, 0.1, 6, 750.0, cw, False, False) == 2 and points(800.0, 1.0, 0.1, 6, 750.0, cw, True,
                                                                             False) == 3 \
        and points(700.0, -0.6, -0.1, 6, 750.0, cw, False, False) == -2 \
        and points(700.0, -1.0, -0.1, 6, 750.0, cw, False, True) == -3 \
        and points(700.0, 0.6, 0.1, 6, 750.0, cw, False, False) == points(700.0, 0.6, 0.1, 6, 750.0, rp2, False, False)
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} round RP2's counterweight (half_cap 2, off): above target a top-half gain "
          "+2 at most (a sole first +3), below target a bottom-half loss 2 at most (a last 3)")
    print(f"\n{'FAILED: ' + str(fails) if fails else 'self-test: all passed'}")
    return 1 if fails else 0


TRACK_POPS = [(3, 3), (6, (3, 6)), (12, (3, 6)), (30, (3, 6)), (30, 3), (30, 4), (30, 6), (2, 2), (6, 2), (30, 2)]


def cmd_tracking(args):
    p = Params()
    out("### Tracking: the visible division against the true one (|division error| at each rider's Nth match)")
    out("")
    out("Riders online 60% of the time; matched groups; 3% DNF, 1% leave per rider per match; true skill spread = "
        "beta. Division error 0 = the right division; 3 divisions make a tier. 'within 1': the share of riders "
        "within one division.")
    out("")
    out("| Riders | Humans per match | after 5 | after 10 | after 20 | after 40 | after 80 | within 1 at 20 | "
        "within 1 at 80 | rank corr. at 80 | hidden alone at 20 / 80 |")
    out("|---|---|---|---|---|---|---|---|---|---|---|")
    for n_riders, size in TRACK_POPS:
        rng = rng_for(args, "tracking", n_riders, size)
        per = {m: [] for m in (5, 10, 20, 40, 80)}
        hid = {20: [], 80: []}
        corr = []
        for _ in range(args.reps):
            r = run_season(rng, p, n_riders, size, 90)
            for m in per:
                per[m] += r["per"][m]
            for m in hid:
                hid[m] += r["hid"][m]
            fin = r["final"]
            if len(fin) >= 3:
                corr.append(spearman([f[0] for f in fin], [f[2] for f in fin]))
        row(str(n_riders), size_name(size), *[mean_or_dash(per[m]) for m in (5, 10, 20, 40, 80)],
            share_le(per[20], 1), share_le(per[80], 1), mean_or_dash(corr),
            (mean_or_dash(hid[20]), " / ", mean_or_dash(hid[80])))
    out("")
    out("Learners (half the riders start 2 spreads lower and close half the gap every 30 of their matches):")
    out("")
    out("| Riders | Humans | tau | after 20 | after 40 | after 80 | within 1 at 80 |")
    out("|---|---|---|---|---|---|---|")
    for tau in (TAU, 0.2, 0.4):
        pt = Params(tau=tau)
        rng = rng_for(args, "learners")
        per = {m: [] for m in (20, 40, 80)}
        for _ in range(args.reps):
            r = run_season(rng, pt, 12, (3, 6), 90, learn=0.5)
            for m in per:
                per[m] += r["per"][m]
        row("12", "3-6", f"{tau:.3f}", *[mean_or_dash(per[m]) for m in (20, 40, 80)], share_le(per[80], 1))
    out("")


def cmd_placement(args):
    out("### Placement: the division shown after the placement matches against the true one")
    out("")
    out("| Placement matches | Placed at | Riders | Humans | mean error | exact | within 1 | 2+ too high | "
        "2+ too low |")
    out("|---|---|---|---|---|---|---|---|---|")
    for n_pl, k in [(3, 1.0), (5, 0.0), (5, 0.5), (5, 1.0), (10, 1.0)]:
        for n_riders, size in [(12, (3, 6)), (30, 2)]:
            p = Params(placement=n_pl, place_k=k)
            rng = rng_for(args, "placement", n_riders, size)
            errs, hi, lo, n_placed = [], 0, 0, 0
            for _ in range(args.reps):
                r = run_season(rng, p, n_riders, size, max(12, n_pl + 2))
                lad, w = r["ladders"], r["world"]
                mt = statistics.fmean(w.true(j) for j in range(len(lad)))
                errs += r["place"]
                # the signed errors, a couple of matches after placement (the run's end)
                for i, x in enumerate(lad):
                    if not x.placed:
                        continue
                    d = division(x.rr) - true_div(w, i, r["k"], mt, p)
                    n_placed += 1
                    hi += d >= 2
                    lo += d <= -2
            row(str(n_pl), "mu" if k == 0 else f"mu - {k:g} sigma", str(n_riders), "1v1" if size == 2 else
                size_name(size), mean_or_dash(errs), share_le(errs, 0), share_le(errs, 1), pct(hi, n_placed),
                pct(lo, n_placed))
    out("")
    out("(The last two columns are measured a couple of matches after placement.)")
    out("")


def cmd_season(args):
    p = Params()
    out("### A season: inflation and deflation (fixed true skills; the mean visible RP of the placed riders)")
    out("")
    out("| Riders | Humans | mean RP at 10 | at 40 | at 80 | at 150 | drift 40 -> 150 | mean mu drift | "
        "tiers at the end (B / S / G / P / D / C) |")
    out("|---|---|---|---|---|---|---|---|---|")
    gate_rows = []
    for n_riders, size, join, spread in [(3, 3, None, BETA), (12, (3, 6), None, BETA), (30, (3, 6), None, BETA),
                                         (30, (3, 6), (0.5, 15), BETA), (30, 2, None, BETA),
                                         (30, (3, 6), None, BETA / 2), (30, (3, 6), None, 2 * BETA)]:
        rng = rng_for(args, "season", n_riders, size, join, spread)
        at = {10: [], 40: [], 80: [], 150: []}
        mud, tiers = [], [0] * 6
        opp_at, never, champ, champ_gated, placed = [], 0, 0, 0, 0
        for _ in range(args.reps):
            r = run_season(rng, p, n_riders, size, 152, join=join, spread=spread)
            for m in at:
                pts = [s for s in r["series"] if s[0] >= m]
                if pts:
                    at[m].append(pts[0][1])
            if r["series"]:
                mud.append(r["series"][-1][2] - MU0)
            for rr, _, _ in r["final"]:
                tiers[min(5, division(rr) // 3)] += 1
            for x in r["ladders"]:
                if x.opp_at is None:
                    never += 1
                else:
                    opp_at.append(x.opp_at)
                if x.placed:
                    placed += 1
                    champ += x.rr >= CHAMPION_RR
                    champ_gated += shown_rr(x, p) >= CHAMPION_RR
        tot = max(1, sum(tiers))
        sz = "1v1" if size == 2 else size_name(size)
        name = f"{n_riders}" + (f" (+{join[1]} at half)" if join else "") + \
            (f" (spread {spread / BETA:g} beta)" if spread != BETA else "")
        dr = (statistics.fmean(at[150]) - statistics.fmean(at[40])) if at[150] and at[40] else None
        tier_cells = []
        for k, t in enumerate(tiers):
            tier_cells += ([" / "] if k else []) + [pct(t, tot)]
        row(name, sz, *[mean_or_dash(at[m], "{:.0f}") for m in (10, 40, 80, 150)], Num(dr, "{:+.0f}"),
            mean_or_dash(mud, "{:+.2f}"), tuple(tier_cells))
        n_lad = len(opp_at) + never
        gate_rows.append((name, sz, median_or_dash(opp_at), pct(never, n_lad), pct(champ, placed, "{:.1f}%"),
                          pct(champ_gated, placed, "{:.1f}%")))
    out("")
    out(f"### Champion's gate: {p.champ_opp} distinct rated opponents and {p.champ_matches} matches in the season "
        "(the same seasons, 150 matches)")
    out("")
    out(f"| Riders | Humans | match at which a rider has met {p.champ_opp} opponents (median) | riders who never "
        "do | Champion at the end, no gate | Champion at the end, with the gate |")
    out("|---|---|---|---|---|---|")
    for g in gate_rows:
        row(*g)
    out("")
    out("### The soft reset into season 2 (12 riders, 3-6 humans; 80 matches, then the reset, then 3 placements)")
    out("")
    out("| Reset | division error at season 2's placement | within 1 | mean RP before -> after placement |")
    out("|---|---|---|---|")
    for keep, smin, name in [(1.0, 0.0, "none (carry the rank)"), (0.75, 4.0, "keep 75%, sigma >= 4 (v1, v2)"),
                             (0.5, 5.0, "keep 50%, sigma >= 5"), (0.0, SIGMA0, "full (a new rider)")]:
        rng = rng_for(args, "reset")
        errs, before, after = [], [], []
        for _ in range(args.reps):
            r = run_season(rng, p, 12, (3, 6), 80)
            lad, w, k = r["ladders"], r["world"], r["k"]
            before.append(statistics.fmean(x.rr for x in lad if x.placed) if any(x.placed for x in lad) else 0)
            if keep < 1.0:
                centre = statistics.fmean(x.mu for x in lad)
                for x in lad:
                    soft_reset(x, p, keep, smin, 3, centre)
            # season 2: 12 more matches each
            target_m = statistics.fmean(x.matches for x in lad) + 12
            while statistics.fmean(x.matches for x in lad) < target_m:
                online = [i for i in range(len(lad)) if rng.random() < 0.6]
                for g in groups_of(online, 3, 6, lambda i: lad[i].mu, rng):
                    play([lad[i] for i in g], w.order(g), p)
            mt = statistics.fmean(w.true(j) for j in range(len(lad)))
            for i, x in enumerate(lad):
                if x.placed:
                    errs.append(abs(division(x.rr) - true_div(w, i, k, mt, p)))
            after.append(statistics.fmean(x.rr for x in lad if x.placed) if any(x.placed for x in lad) else 0)
        row(name, mean_or_dash(errs), share_le(errs, 1), (mean_or_dash(before, "{:.0f}"), " -> ",
                                                          mean_or_dash(after, "{:.0f}")))
    out("")


def cmd_sweep(args):
    out("### The points formula: W(n) * (s - lam * e) + alpha * (T - RP)")
    out("")
    out("12 riders, 3-6 humans, 90 matches each; every row sees the same simulated riders. 'jitter': the sd of RP - T "
        "over the last 40 matches (RP's noise around where the hidden rating points); 'top offset': the mean RP - T "
        "of the best quarter; 'small wins': the share of sole first places worth under +8; 'sign flips': the share "
        "of placed results that gain for a place below the middle or lose for one above it.")
    out("")
    out("| lam | alpha | W(3) / W(6) | error at 20 | error at 80 | jitter (RP) | top offset | small wins | "
        "sign flips |")
    out("|---|---|---|---|---|---|---|---|---|")
    for lam, alpha, w0, w1 in [(0.0, 0.15, 14, 2), (0.5, 0.15, 14, 2), (0.75, 0.05, 14, 2), (0.75, 0.1, 14, 2),
                               (0.75, 0.15, 14, 2), (0.75, 0.2, 14, 2), (1.0, 0.15, 14, 2), (0.75, 0.15, 20, 0),
                               (0.75, 0.15, 10, 3)]:
        p = Params(lam=lam, alpha=alpha, w0=w0, w1=w1)
        rng = rng_for(args, "sweep")
        e20, e80, jit, top, small, firsts, flips, results = [], [], [], [], 0, 0, 0, 0
        for _ in range(args.reps):
            w = World(rng, 12)
            lad = [Ladder(p) for _ in range(12)]
            k = calibrate(p, (3, 6), BETA, BETA)
            hist = [[] for _ in range(12)]
            while statistics.fmean(x.matches for x in lad) < 90:
                online = [i for i in range(12) if rng.random() < 0.6]
                for g in groups_of(online, 3, 6, lambda i: lad[i].mu, rng):
                    ranks = w.order(g)
                    s = place_scores(ranks)
                    ds = play([lad[i] for i in g], ranks, p)
                    mt = statistics.fmean(w.base)
                    for j, i in enumerate(g):
                        x = lad[i]
                        td = true_div(w, i, k, mt, p)
                        if x.placed:
                            if x.matches == 20:
                                e20.append(abs(division(x.rr) - td))
                            if x.matches == 80:
                                e80.append(abs(division(x.rr) - td))
                            if x.matches > 50:
                                hist[i].append(x.rr - target(x.mu, x.sigma, p))
                        if ds[j] is not None:
                            results += 1
                            flips += (s[j] < 0 < ds[j]) or (s[j] > 0 > ds[j])
                            if ranks[j] == 1 and ranks.count(1) == 1:
                                firsts += 1
                                small += ds[j] < 8
            for h in hist:
                if len(h) > 5:
                    jit.append(statistics.pstdev(h))
            order = sorted(range(12), key=lambda i: -w.base[i])[:3]
            top += [statistics.fmean(hist[i]) for i in order if hist[i]]
        bold = lam == 0.75 and alpha == 0.15 and w0 == 14
        row(f"**{lam:g}**" if bold else f"{lam:g}", f"**{alpha:g}**" if bold else f"{alpha:g}",
            f"{w0 + 3 * w1:g} / {w0 + 6 * w1:g}", mean_or_dash(e20), mean_or_dash(e80), mean_or_dash(jit, "{:.0f}"),
            mean_or_dash(top, "{:+.0f}"), pct(small, firsts), pct(flips, results, "{:.1f}%"))
    out("")
    out("### tau (the dynamics) and the hidden rating's sigma")
    out("")
    out("| tau | sigma after 20 | after 80 | after 150 | error at 80 (fixed skills) | error at 80 (learners) |")
    out("|---|---|---|---|---|---|")
    for tau in (TAU, 0.2, 0.4):
        p = Params(tau=tau)
        rng = rng_for(args, "tau")
        sig = {20: [], 80: [], 150: []}
        ef, el = [], []
        for learn, sink in ((0.0, ef), (0.5, el)):
            for _ in range(args.reps):
                w = World(rng, 12, learn=learn)
                lad = [Ladder(p) for _ in range(12)]
                k = calibrate(p, (3, 6), BETA, BETA)
                while statistics.fmean(x.matches for x in lad) < 150:
                    online = [i for i in range(12) if rng.random() < 0.6]
                    for g in groups_of(online, 3, 6, lambda i: lad[i].mu, rng):
                        play([lad[i] for i in g], w.order(g), p)
                        mt = statistics.fmean(w.true(j) for j in range(12))
                        for i in g:
                            x = lad[i]
                            if learn == 0.0 and x.matches in sig:
                                sig[x.matches].append(x.sigma)
                            if x.matches == 80 and x.placed:
                                sink.append(abs(division(x.rr) - true_div(w, i, k, mt, p)))
        row(f"{tau:.3f}", *[mean_or_dash(sig[m]) for m in (20, 80, 150)], mean_or_dash(ef), mean_or_dash(el))
    out("")


def cmd_models(args):
    out("### Plackett-Luce against Bradley-Terry: the converged rating's scale by lobby size")
    out("")
    out("k: the converged hidden mean's slope on true skill (mu - 25 ~ k (true - 25)); one division is 2.5 points "
        "of mu, so k sets how far apart the same riders' ranks sit. The ladder's lobbies run 3-6 humans: a k that "
        "moves with the size moves everyone's rank as the alpha grows.")
    out("")
    out("| Model | k at 2 (1v1) | k at 3 | k at 4 | k at 6 | 6 vs 3 |")
    out("|---|---|---|---|---|---|")
    for model in ("pl", "bt"):
        p = Params(model=model)
        ks = [calibrate(p, n, BETA, BETA) for n in (2, 3, 4, 6)]
        row("Plackett-Luce" if model == "pl" else "Bradley-Terry (full pairs)", *[f"{x:.2f}" for x in ks],
            f"{ks[3] / ks[1]:.2f}x")
    out("")
    out("### The same, tracking true skill: Plackett-Luce on the shared mapping, and on a mapping narrowed to "
        "Bradley-Terry's scale (40 x kBT / kPL RP per point of mu, Gold II's middle kept at mu 25)")
    out("")
    out("| Riders | Humans | model and mapping | error at 20 | error at 80 | within 1 at 80 | rank corr. at 80 |")
    out("|---|---|---|---|---|---|---|")
    for n_riders, size in [(3, 3), (6, (3, 6)), (12, (3, 6)), (30, (3, 6))]:
        kb = calibrate(Params(model="bt"), size, BETA, BETA)
        kp = calibrate(Params(model="pl"), size, BETA, BETA)
        rpm = 40.0 * kb / kp
        for name, p in [("Bradley-Terry", Params(model="bt")),
                        ("Bradley-Terry, gamma_q = 1/k (the paper's Table 3)", Params(model="bt", gamma="1/k")),
                        ("Plackett-Luce, the same mapping", Params(model="pl")),
                        (f"Plackett-Luce, mapping x{kb / kp:.2f} (the same k)",
                         Params(model="pl", rr_per_mu=rpm, mu_floor=MU0 - 750.0 / rpm))]:
            rng = rng_for(args, "models", n_riders, size)
            e20, e80, corr = [], [], []
            for _ in range(args.reps):
                r = run_season(rng, p, n_riders, size, 90)
                e20 += r["per"][20]
                e80 += r["per"][80]
                if len(r["final"]) >= 3:
                    corr.append(spearman([f[0] for f in r["final"]], [f[2] for f in r["final"]]))
            row(str(n_riders), size_name(size), name, mean_or_dash(e20), mean_or_dash(e80), share_le(e80, 1),
                mean_or_dash(corr))
    out("")


def cmd_examples(_args):
    """RANKED.md 3.3's worked examples: the points each place gets, by lobby."""
    p = Params()
    settled = 3.0                               # a settled rider's sigma (about 80 matches in)

    def ex(name, mus, rr_gap=0.0, you=0):
        n = len(mus)
        rat = [(m, settled) for m in mus]
        e = expected_scores(rat, p)
        cells = []
        for place in range(1, n + 1):
            ranks = [0] * n
            ranks[you] = place
            others = [r for r in range(1, n + 1) if r != place]
            for j, k in enumerate(k for k in range(n) if k != you):
                ranks[k] = others[j]
            s = place_scores(ranks)
            t = target(mus[you], settled, p)
            d = points(t - rr_gap, s[you], e[you], n, t, p, place == 1, place == n)
            cells.append(f"{d:+d}")
        row(name, str(n), f"{e[you]:+.2f}", " / ".join(cells))
    out(f"### Worked examples: the points for each place (you, then the rest; settled ratings, sigma 3; lam {p.lam:g}, "
        f"alpha {p.alpha:g})")
    out("")
    out("| Lobby | Humans | your e | 1st / 2nd / ... / last |")
    out("|---|---|---|---|")
    ex("even (everyone Gold II), your RP on target", [25.0] * 3)
    ex("even, your RP on target", [25.0] * 4)
    ex("even, your RP on target", [25.0] * 6)
    ex("even, 1v1 (Showoff)", [25.0] * 2)
    ex("you 2 divisions above the others (mu 30 vs 25)", [30.0, 25.0, 25.0])
    ex("you 2 divisions below the others (mu 20 vs 25)", [20.0, 25.0, 25.0])
    ex("you 2 divisions above (6 humans)", [30.0] + [25.0] * 5)
    ex("even, your RP 150 below where your rating points", [25.0] * 3, rr_gap=150.0)
    ex("even, your RP 150 above where your rating points", [25.0] * 3, rr_gap=-150.0)
    ex("1v1, you 2 divisions below your rival", [20.0, 25.0])
    out("")


def cmd_alpha(args):
    """Today's alpha: three riders, every ranked Race all three (Q-R2: from 3 humans), Showoff between two of them;
    then small ladders' extremes (the review's S2): a dominant rider, and two riders letting the third win."""
    p = Params()
    out("### The alpha's three riders on the ladders (made-up true skills +1, 0 and -1 spread; medians of the runs)")
    out("")
    out("Every ranked Race is the same three humans (+ 3 AI riders, not rated); a Showoff pairs two of them at "
        "random. The ladder can only say who is better among the three: their mean stays at Gold II.")
    out("")
    out("| Ladder | Rider | after 5 (placed) | after 10 | after 20 | after 40 | after 80 |")
    out("|---|---|---|---|---|---|---|")
    for ladder in ("Race", "Showoff"):
        rng = rng_for(args, "alpha", ladder)
        rows = [[[] for _ in range(5)] for _ in range(3)]
        for _ in range(args.reps * 5):
            w = World(rng, 3)
            w.base = [MU0 + BETA, MU0, MU0 - BETA]
            lad = [Ladder(p) for _ in range(3)]
            for _m in range(1, 81 if ladder == "Race" else 121):
                g = [0, 1, 2] if ladder == "Race" else rng.sample([0, 1, 2], 2)
                play([lad[i] for i in g], w.order(g), p)
                for i in range(3):
                    for c, mark in enumerate((5, 10, 20, 40, 80)):
                        if lad[i].matches == mark and i in g:
                            rows[i][c].append(lad[i].rr)
        for i, name in enumerate(("+1", "0", "-1")):
            row(ladder, name, *[median_or_dash(v, rr_label) for v in rows[i]])
    out("")
    out("### Small ladders: one dominant rider, or two riders letting the third win (3 riders; medians of the runs)")
    out("")
    out("Honest rows: A's true skill G spreads above B's, C half a spread below B. 'Let A win': every Race A first, B "
        "and C taking turns at 2nd; every Showoff A against B or C, A winning. 1500 RP is where Champion starts; "
        f"its gate ({p.champ_opp} distinct opponents) can't open in a 3-rider ladder, so the rank shows Diamond III at "
        "most.")
    out("")
    out("| Ladder | Scenario | A wins | A's RP at 20 / 40 / 80 | runs where A passes 1500 RP by match 80 | at match "
        "(median) | A's rank shown at 80 |")
    out("|---|---|---|---|---|---|---|")
    for ladder, scen, gap in [("Race", "honest, A 1 spread above", 1.0), ("Race", "honest, A 2 spreads above", 2.0),
                              ("Race", "honest, A 3 spreads above", 3.0), ("Race", "B and C let A win", None),
                              ("Showoff", "honest, A 2 spreads above", 2.0), ("Showoff", "B and C let A win", None)]:
        rng = rng_for(args, "small", ladder, gap)
        wins, games, rr = 0, 0, {20: [], 40: [], 80: []}
        passed, when, shown = 0, [], []
        runs = args.reps * 5
        for _ in range(runs):
            w = World(rng, 3)
            if gap is not None:
                w.base = [MU0 + gap * BETA, MU0, MU0 - 0.5 * BETA]
            lad = [Ladder(p) for _ in range(3)]
            first = None
            for m in range(1, 81):
                if ladder == "Race":
                    g = [0, 1, 2]
                    ranks = ([1, 2, 3] if m % 2 else [1, 3, 2]) if gap is None else w.order(g)
                else:
                    g = [0, 1 + (m % 2 if gap is None else rng.randrange(2))]
                    ranks = [1, 2] if gap is None else w.order(g)
                games += 1
                wins += ranks[0] == 1 and ranks.count(1) == 1
                play([lad[i] for i in g], ranks, p)
                if first is None and lad[0].placed and lad[0].rr >= CHAMPION_RR:
                    first = m
                if m in rr:
                    rr[m].append(lad[0].rr)
            passed += first is not None
            if first is not None:
                when.append(first)
            shown.append(shown_rr(lad[0], p))
        row(ladder, scen, pct(wins, games), (median_or_dash(rr[20]), " / ", median_or_dash(rr[40]), " / ",
                                             median_or_dash(rr[80])),
            pct(passed, runs), median_or_dash(when), median_or_dash(shown, rr_label))
    out("")


def settled(p, mu, rr=None):
    """A settled, placed rider at MU (sigma 1.75, tau's steady state), its RP on target unless RR."""
    x = Ladder(p)
    x.mu, x.sigma, x.placed, x.matches = mu, 1.75, True, 40
    x.rr = target(mu, x.sigma, p) if rr is None else rr
    return x


def cmd_v3(args):
    """v3 (RANKED.md 19): every match of 2+ humans rated; the gap rule, the lobby guard, boosting and farming, and an
    alpha-sized population playing Quick Match and private lobbies."""
    p, v2 = Params(), Params(gap_cap=None)
    out("### v3: the gap rule (a 1v1 win and a 3-human first place; settled riders, sigma 1.75, RP on target)")
    out("")
    out("P: the model's chance that the winner finishes ahead of every other rated human (the pairs' product). The "
        "cap applies from P >= 0.95; the hidden rating moves as before.")
    out("")
    out("| Lobby | winner's gap (mu; divisions) | P | win, v2 | win, v3 | the loser(s), both |")
    out("|---|---|---|---|---|---|")
    for n in (2, 3):
        for gap in (0.0, 5.0, 10.0, 15.0, 20.0, 25.0):
            res = []
            for q in (v2, p):
                lad = [settled(q, MU0 + gap)] + [settled(q, MU0) for _ in range(n - 1)]
                res.append(play(lad, list(range(1, n + 1)), q))
            pw = math.prod(win_prob((MU0 + gap, 1.75), (MU0, 1.75), p) for _ in range(n - 1))
            row("1v1" if n == 2 else "3 humans", f"{gap:g}; {gap / 2.5:g}", f"{pw:.3f}", f"{res[0][0]:+d}",
                f"{res[1][0]:+d}", " / ".join(f"{d:+d}" for d in res[1][1:]))
    out("")
    out("### v3: the lobby guard against boosting (a strong friend loses on purpose, 20 private matches a day)")
    out("")
    out("Two settled, placed riders: S at mu 35 (Platinum II), W at mu 20 (Silver II). Every day S lets W win 20 "
        "lobby matches. RP of W at the end of each day; the guard counts a pair's first 5 lobby results a day.")
    out("")
    out("| Rule | W's RP: start | after day 1 | day 2 | day 3 | day 5 | day 10 | W's shown rank at day 10 |")
    out("|---|---|---|---|---|---|---|---|")
    for name, guard in (("no guard", False), ("the guard (5 a day)", True)):
        s_, w_ = settled(p, 35.0), settled(p, 20.0)
        start, marks = w_.rr, {}
        for day in range(1, 11):
            counts = {}
            for _ in range(20):
                m = guard_mask(counts, day, ["S", "W"], p) if guard else None
                d = play([s_, w_], [2, 1], p, m)
                if d[0] is not None or not guard:
                    guard_count(counts, day, ["S", "W"])
            marks[day] = w_.rr
        row(name, f"{start:.0f}", *[f"{marks[d]:.0f}" for d in (1, 2, 3, 5, 10)], label(marks[10]))
    out("")
    out("### v3: farming a weaker rider (50 private wins in a row)")
    out("")
    out("S (settled at mu 35, RP on target) beats W every time. S's RP change per win; 'settles': the last ten wins' "
        "mean. The guard spreads the 50 over 10 days (5 a day); the points are the same.")
    out("")
    out("| W's mu (gap) | P (first win) | first win, v2 | first win, v3 | wins 1-10, v3 (mean) | wins 41-50, v3 "
        "(mean) | largest, v3 | S's RP after 50, v2 / v3 |")
    out("|---|---|---|---|---|---|---|---|")
    for wmu in (25.0, 15.0, 10.0):
        got = {}
        for q in (v2, p):
            s_, w_ = settled(q, 35.0), settled(q, wmu)
            start, ds = s_.rr, []
            for k in range(50):
                ds.append(play([s_, w_], [1, 2], q)[0])
            got[id(q)] = (ds, s_.rr - start)
        d2, dv3 = got[id(v2)], got[id(p)]
        row(f"{wmu:g} ({35 - wmu:g})", f"{win_prob((35.0, 1.75), (wmu, 1.75), p):.3f}", f"{d2[0][0]:+d}",
            f"{dv3[0][0]:+d}", f"{statistics.fmean(dv3[0][:10]):+.1f}", f"{statistics.fmean(dv3[0][-10:]):+.1f}",
            f"{max(dv3[0]):+d}", f"{d2[1]:+.0f} / {dv3[1]:+.0f}")
    out("")
    out("### v3: an alpha-sized population, every match rated (Quick Match and private lobbies)")
    out("")
    out("Riders with true skills spread beta; friend groups of 2-3. Each of 14 days a rider is online with chance 0.6; "
        "each friend group with 2+ online plays 8 lobby matches, then the online riders play 3 rounds of Quick Match "
        "(random groups of 2-6; a lone rider waits). v2: no cap, no guard; v3: both. Division error: the shown "
        "division against the true one (the calibrated scale), at the end, placed riders only. Rated per rider: the "
        "median; the division error: the mean.")
    out("")
    out("| Riders | Rules | rated per rider | lobby results the guard left out | division error | within 1 | "
        "tiers B / S / G / P / D / C |")
    out("|---|---|---|---|---|---|---|")
    k = calibrate(p, (2, 6), BETA, BETA)
    for n in (8, 12):
        for name, q, guard in (("v2", v2, False), ("v3", p, True)):
            rng = rng_for(args, "v3pop", n)
            errs, within, rated, dropped, total, tiers = [], [], [], 0, 0, [0] * 6
            for _ in range(args.reps):
                w = World(rng, n, dnf=0.03, leave=0.01)
                lad = [Ladder(q) for _ in range(n)]
                ids = list(range(n))
                rng.shuffle(ids)
                friends, i = [], 0
                while i < n:
                    size = 3 if n - i in (3, 5) or (n - i > 3 and rng.random() < 0.4) else 2
                    friends.append(ids[i:i + size])
                    i += size
                for day in range(14):
                    on = [r for r in range(n) if rng.random() < 0.6]
                    counts = {}
                    for fg in friends:
                        g = [r for r in fg if r in on]
                        if len(g) < 2:
                            continue
                        for _m in range(8):
                            ranks = w.order(g)
                            m = guard_mask(counts, day, g, q) if guard else None
                            d = play([lad[r] for r in g], ranks, q, m)
                            live = [r for r, row_ in zip(g, m or [[True]] * len(g)) if any(row_)]
                            total += len(g)
                            dropped += len(g) - len(live)
                            if guard:
                                guard_count(counts, day, live)
                    for _rnd in range(3):
                        pool = list(on)
                        rng.shuffle(pool)
                        while len(pool) >= 2:
                            size = min(len(pool), rng.randint(2, 6))
                            g, pool = pool[:size], pool[size:]
                            play([lad[r] for r in g], w.order(g), q)
                mt = statistics.fmean(w.base)
                for r in range(n):
                    rated.append(lad[r].matches)
                    if lad[r].placed:
                        e = abs(division(shown_rr(lad[r], q)) - true_div(w, r, k, mt, q))
                        errs.append(e)
                        within.append(e <= 1)
                        t = 5 if shown_rr(lad[r], q) >= CHAMPION_RR else min(4, int(lad[r].rr) // 300)
                        tiers[t] += 1
            tot = sum(tiers) or 1
            row(str(n), name, median_or_dash(rated), pct(dropped, total) if guard else "-", mean_or_dash(errs),
                pct(sum(within), len(within)), " / ".join(f"{100 * t / tot:.0f}" for t in tiers))
    out("")


BOX_RP = ((39.82, 5.06, 1452), (12.12, 4.89, 151))     # round RP: the box's 1v1 Trick pair before its 5 matches
                                                        # of 2026-12-20 (mu, sigma, RP; the winner first; no names)


def box_walk(p):
    """Round RP: the box's lopsided pair (BOX_RP) through its five 1v1 Trick matches, the favourite winning each.
    @return (the winner's changes, the loser's, the winner's Ladder, the loser's)"""
    w, lo = Ladder(p), Ladder(p)
    for x, (m, sg, rr) in zip((w, lo), BOX_RP):
        x.mu, x.sigma, x.rr, x.placed, x.matches = m, sg, float(rr), True, 50
    ds = [play([w, lo], [1, 2], p) for _ in range(5)]
    return [d[0] for d in ds], [d[1] for d in ds], w, lo


def sign_census(rng, n, spread, ladder, rules, days=14, rounds=6, p_on=0.6):
    """Rounds RP and RP2: one alpha-sized population (N riders, true skills sd SPREAD, DNFs 3 %, leavers 1 %) riding
    DAYS days of ROUNDS random groups (the online riders shuffled and cut; a lone rider waits): LADDER race (2-6
    humans) or trick (half Showoff 1v1, half Jam 2-6). Every rule in RULES rates the same orders on its own ladders
    (common random numbers). @return per rule the counts {sole, sole_lost, capped, floored, last, last_gained, above,
    above_lost, above_pull, above_held, below, below_gained, below_pull, below_held, middle, middle_gained,
    middle_lost} over placed results (_pull: turned by the pull or a clamp, the place term alone kept the place's
    sign; _held: a change of exactly +1 above the middle, -1 below it: where round RP2's rule holds it, or the formula
    gave it), and the ladders and the world at the end"""
    w = World(rng, n, spread=spread, dnf=0.03, leave=0.01)
    lads = [[Ladder(q) for _ in range(n)] for q in rules]
    keys = ("sole", "sole_lost", "capped", "floored", "last", "last_gained", "above", "above_lost", "above_pull",
            "above_held", "below", "below_gained", "below_pull", "below_held", "middle", "middle_gained",
            "middle_lost")
    cnt = [dict.fromkeys(keys, 0) for _ in rules]
    for _day in range(days):
        on = [r for r in range(n) if rng.random() < p_on]
        for _rnd in range(rounds):
            pool = list(on)
            rng.shuffle(pool)
            while len(pool) >= 2:
                hi = 2 if ladder == "trick" and rng.random() < 0.5 else 6
                size = min(len(pool), rng.randint(2, hi))
                g, pool = pool[:size], pool[size:]
                ranks = w.order(g)
                s = place_scores(ranks)
                for q, lad, c in zip(rules, lads, cnt):
                    xs = [lad[r] for r in g]
                    before = [(x.mu, x.sigma) for x in xs]
                    caps = []
                    for i in range(len(g)):
                        others = [j for j in range(len(g)) if j != i]
                        caps.append(q.gap_cap is not None and all(ranks[j] > ranks[i] for j in others)
                                    and math.prod(win_prob(before[i], before[j], q) for j in others) >= q.gap_p)
                    e = expected_scores(before, q)
                    ds = play(xs, ranks, q)
                    for i, d in enumerate(ds):
                        if d is None:
                            continue
                        sole = all(ranks[j] > ranks[i] for j in range(len(g)) if j != i)
                        last = all(ranks[j] <= ranks[i] for j in range(len(g))) and \
                            any(ranks[j] < ranks[i] for j in range(len(g)))
                        if sole:
                            c["sole"] += 1
                            c["sole_lost"] += d <= 0
                            c["capped"] += caps[i]
                            c["floored"] += caps[i] and q.gap_min is not None and d == q.gap_min
                        elif last:
                            c["last"] += 1
                            c["last_gained"] += d > 0
                        elif s[i] > 1e-9:       # (_pull: the place term kept s's sign; the pull or a clamp turned it)
                            c["above"] += 1
                            c["above_lost"] += d < 0
                            c["above_pull"] += d < 0 and round(q.w(len(g)) * (s[i] - q.lam * e[i])) >= 0
                            c["above_held"] += d == 1
                        elif s[i] < -1e-9:
                            c["below"] += 1
                            c["below_gained"] += d > 0
                            c["below_pull"] += d > 0 and round(q.w(len(g)) * (s[i] - q.lam * e[i])) <= 0
                            c["below_held"] += d == -1
                        else:
                            c["middle"] += 1
                            c["middle_gained"] += d > 0
                            c["middle_lost"] += d < 0
    return cnt, lads, w


SIGN_POPS = (("race", 8, 1.0, 14), ("race", 8, 3.0, 14), ("race", 12, 2.0, 14), ("race", 8, 1.0, 42),
             ("trick", 8, 1.0, 14), ("trick", 8, 3.0, 14), ("trick", 12, 2.0, 14))


def cmd_signs(args):  # noqa: C901
    """Rounds RP and RP2 (RANKED.md 19.2, 22, 23): can a win lose points or a loss gain them? Round RP: the box's
    lopsided 1v1 and lopsided wins with the RP above the hidden rating, v3 as round UR built it (the gap rule without a
    floor) against round RP's (a capped sole first gains gap_min, +1, at least). Round RP2: the places against the
    lobby's expectation, round RP against round RP2's rule (above the middle +1 at least, below it -1 at most, the exact
    middle free), and a census over alpha-sized populations on both ladders with the drift of RP from the hidden
    rating: round RP, round RP2, and round RP2 with the counterweight it measured (half_cap 2: not adopted)."""
    ur, rp, rp2, cw = Params(gap_min=None, half_min=None), Params(half_min=None), Params(), Params(half_cap=2)
    out("### Round RP: the box's lopsided 1v1 (five Trick matches of 2026-12-20, the favourite winning each)")
    out("")
    out("From the pair's rating before the first (the winner mu 39.82, sigma 5.06, RP 1452, its target 1343: RP 109 "
        "above it after a 4-human Jam's DNF; the loser mu 12.12, RP 151). The hidden ratings move alike under both.")
    out("")
    out("| Rule | the winner's changes | the winner's RP after | the loser's changes | the loser's RP after |")
    out("|---|---|---|---|---|")
    for name, q in (("v3 (round UR: no floor)", ur), ("round RP (+1 at least)", rp)):
        dw, dl, x, y = box_walk(q)
        row(name, " / ".join(f"{d:+d}" for d in dw), f"{x.rr:.0f}", " / ".join(f"{d:+d}" for d in dl), f"{y.rr:.0f}")
    out("")
    out("### Round RP: a lopsided first place with the winner's RP on or above its target (settled sigma 1.75)")
    out("")
    out("The winner's change for a sole first place, v3 / round RP, by how far its RP sits above where its hidden "
        "rating points (an upset or a DNF leaves it there: the pull then takes 15 % of the gap a match); the "
        "losers' changes are the same under both. P: the model's chance of finishing ahead of every other human.")
    out("")
    out("| Lobby | the winner's gap (mu) | P | RP on target | 25 above | 50 above | 100 above | 150 above |")
    out("|---|---|---|---|---|---|---|---|")
    for n, gap in ((2, 20.0), (2, 30.0), (3, 25.0), (3, 35.0), (6, 35.0), (6, 45.0)):
        pw = math.prod(win_prob((MU0 + gap, 1.75), (MU0, 1.75), rp) for _ in range(n - 1))
        cells = []
        for off in (0.0, 25.0, 50.0, 100.0, 150.0):
            got = []
            for q in (ur, rp):
                x = settled(q, MU0 + gap)
                x.rr += off
                lad = [x] + [settled(q, MU0) for _ in range(n - 1)]
                got.append(play(lad, list(range(1, n + 1)), q)[0])
            cells.append(f"{got[0]:+d} / {got[1]:+d}")
        row("1v1" if n == 2 else f"{n} humans", f"{gap:g}", f"{pw:.3f}", *cells)
    out("")
    out("### Round RP2: each place against the lobby's expectation (settled riders, sigma 1.75)")
    out("")
    out("You against equal others (mu 25), your change for each place, round RP / round RP2; 'RP 50 above': your RP "
        "50 above where your hidden rating points (an upset or a DNF leaves it there). The exact middle (3rd of 5) is "
        "free under both.")
    out("")
    out("| Lobby | you (mu) | your RP | your e | 1st | 2nd | 3rd | 4th | 5th | 6th |")
    out("|---|---|---|---|---|---|---|---|---|---|")
    for n, mu, off in ((6, 35.0, 0.0), (6, 35.0, 50.0), (6, 40.0, 50.0), (6, 15.0, 0.0), (6, 15.0, -50.0),
                       (6, 10.0, -50.0), (5, 35.0, 50.0), (5, 15.0, -50.0), (4, 35.0, 50.0), (4, 15.0, -50.0)):
        cells = []
        e = expected_scores([(mu, 1.75)] + [(MU0, 1.75)] * (n - 1), rp)[0]
        for place in range(1, n + 1):
            got = []
            for q in (rp, rp2):
                lad = [settled(q, mu)] + [settled(q, MU0) for _ in range(n - 1)]
                lad[0].rr += off
                got.append(play(lad, [place] + [r for r in range(1, n + 1) if r != place], q)[0])
            cells.append(f"{got[0]:+d} / {got[1]:+d}")
        row(f"{n} humans", f"{mu:g}", "on target" if not off else f"{abs(off):g} {'above' if off > 0 else 'below'}",
            f"{e:+.2f}", *cells, *(["-"] * (6 - n)))
    out("")
    out("### Round RP2: the sign of a result's change, alpha-sized populations on both ladders")
    out("")
    out("8 or 12 riders, true skills spread 1-3 beta (3 beta: pairs as lopsided as the box's), 14 days (one row 42) "
        "online with chance 0.6, 6 rounds a day of random groups (Race: 2-6 humans; Trick: half Showoff 1v1, half Jam "
        "2-6), DNFs 3 %, leavers 1 %. Placed results only; every rule rates the same orders. 'lost': a change below +1 "
        "for a sole first (0 or less); 'gained': above 0 for a last place. Above / below the middle (4-6 humans): in "
        "brackets the part the pull (or a clamp) turned, the place term alone keeping the place's sign; 'held': a "
        "change of exactly +1 above the middle (-1 below), where round RP2's rule holds it. The middle: 3rd of 5, "
        "a tie at the middle. The counterweight: RP above its target, a place above the middle gains +2 at most (a "
        "sole first +3); below it, one below the middle loses 2 at most (a last place 3).")
    out("")
    out("| Ladder | riders, spread, days | rule | sole firsts that lost | lasts that gained | above the middle: lost | "
        "... held at +1 | below the middle: gained | ... held at -1 | the middle: gained / lost |")
    out("|---|---|---|---|---|---|---|---|---|---|")
    names = ("round RP", "round RP2", "RP2 + counterweight")
    drift = []
    for ladder, n, sp, days in SIGN_POPS:
        spread = sp * BETA
        k = calibrate(rp, (2, 6), spread, BETA)
        tot = [dict() for _ in names]
        m = {key: [[] for _ in names] for key in ("best", "worst", "abs", "div", "err", "mean")}
        for _rep in range(args.reps):
            key = ("signs", ladder, n, sp, _rep) if days == 14 else ("signs", ladder, n, sp, days, _rep)
            cnt, lads, w = sign_census(rng_for(args, *key), n, spread, ladder, (rp, rp2, cw), days=days)
            mt = statistics.fmean(w.base)
            order = sorted(range(n), key=lambda r: -w.true(r))
            best, worst = order[:max(1, n // 4)], order[-max(1, n // 4):]
            for v, q in enumerate((rp, rp2, cw)):
                for kk, val in cnt[v].items():
                    tot[v][kk] = tot[v].get(kk, 0) + val
                lad = lads[v]
                gap = {r: lad[r].rr - target(lad[r].mu, lad[r].sigma, q) for r in range(n) if lad[r].placed}
                m["best"][v] += [gap[r] for r in best if r in gap]
                m["worst"][v] += [gap[r] for r in worst if r in gap]
                m["abs"][v] += [abs(g) for g in gap.values()]
                m["div"][v] += [division(shown_rr(lad[r], q)) != division(target(lad[r].mu, lad[r].sigma, q))
                                for r in gap]
                m["err"][v] += [abs(division(shown_rr(lad[r], q)) - true_div(w, r, k, mt, q)) for r in gap]
                if gap:
                    m["mean"][v].append(statistics.fmean(gap.values()))
        pop = f"{n}, {sp:g} beta, {days}"
        for v, name in enumerate(names):
            c = tot[v]
            row(ladder.capitalize(), pop, name, pct(c["sole_lost"], c["sole"], "{:.1f}%"),
                pct(c["last_gained"], c["last"], "{:.1f}%"),
                (pct(c["above_lost"], c["above"], "{:.1f}%"), " (", pct(c["above_pull"], c["above"], "{:.1f}%"), ")"),
                pct(c["above_held"], c["above"], "{:.1f}%"),
                (pct(c["below_gained"], c["below"], "{:.1f}%"), " (", pct(c["below_pull"], c["below"], "{:.1f}%"),
                 ")"),
                pct(c["below_held"], c["below"], "{:.1f}%"),
                (pct(c["middle_gained"], c["middle"]), " / ", pct(c["middle_lost"], c["middle"])))
            drift.append((ladder.capitalize(), pop, name, mean_or_dash(m["best"][v], "{:+.0f}"),
                          mean_or_dash(m["worst"][v], "{:+.0f}"), mean_or_dash(m["mean"][v], "{:+.1f}"),
                          mean_or_dash(m["abs"][v], "{:.0f}"), pct(sum(m["div"][v]), len(m["div"][v])),
                          mean_or_dash(m["err"][v])))
    out("")
    out("### Round RP2: the drift of RP from the hidden rating (the same populations and rules, at the end)")
    out("")
    out("RP minus the hidden rating's target (3.1): over the quarter of riders with the best true skill, the worst "
        "quarter, every placed rider (the mean: inflation if above 0) and its size; 'another division': the share of "
        "placed riders whose shown division is not their hidden rating's; the division error: the shown division "
        "against the true one (11.8).")
    out("")
    out("| Ladder | riders, spread, days | rule | best quarter's RP - target | worst quarter's | every rider's "
        "(mean) | mean size | another division | division error |")
    out("|---|---|---|---|---|---|---|---|---|")
    for d in drift:
        row(*d)
    out("")


# ---- rider levels (RANKED.md 5) -----------------------------------------------------------------------------------

XP = {                       # v2 (RANKED.md 5.1; the review's S4): a match's lines in proportion to its minutes
    "per_min": 20,           # each minute the player rode (not the bot, not idle) in an event
    "finish_share": 0.30,    # a finished heat: + this share of the heat's riding XP
    "beat_share": 0.15,      # each human finished ahead of in a heat: + this share of the heat's riding XP
    "win_share": 0.25,       # first among 2+ humans in a heat: + this share of the heat's riding XP
    "match": 50,             # a finished match (any event but Free Ride): pays the match's loading and results
    "freeride_per_min": 10,  # Free Ride with another human, per minute ...
    "freeride_cap_min": 30,  # ... up to 30 minutes a day (the day: from 10:00 UTC)
    "day_first": 100,        # the first finished match of the day with another human
    "day_win": 150,          # the first win among 2+ humans of the day
    "discovery": 100,        # the first finished run on a board, once per board for ever
    "rank_up": 50,           # a run that lifts the rider's place on a board: at most once per board a day
    "humans_step": 0.10,     # x (1 + 0.1 per other human) on the match lines: 2 humans x1.1 .. 6 x1.5
    "solo": 0.5,             # no other human: riding, finishing and the match at half, no beat / win / day bonuses
    "ranked": 1.25,          # a ranked match: the match lines x1.25
}

XP_V1 = {                    # v1's table (per heat whatever its length; kept for the XP-an-hour comparison)
    "per_min": 25, "finish": 50, "beat": 15, "win": 25, "freeride_per_min": 10, "freeride_cap_min": 30,
    "day_first": 100, "day_win": 150, "discovery": 100, "new_best": 50, "humans_step": 0.10, "solo": 0.5,
    "ranked": 1.25,
}


def level_req(level):
    """XP from LEVEL to LEVEL + 1: 400, 500, ... rising 100 a level to 2,500 (level 22), then 2,500 each."""
    return min(400 + 100 * (level - 1), 2500)


def level_of(xp):
    lv, need = 1, level_req(1)
    while xp >= need:
        xp -= need
        lv += 1
        need = level_req(lv)
    return lv, xp, need


def xp_total_for(level):
    return sum(level_req(lv) for lv in range(1, level))


def match_xp(minutes, humans, place, finished, event, heats=1, ranked=False, table=None):
    """One match's XP for a rider before the day / discovery / rank-up bonuses: (xp, won). MINUTES ridden in all its
    HEATS; PLACE among the humans (1 best, the same in every heat here; None: Free Ride); FINISHED: every heat.
    TABLE: XP (v2, the default) or XP_V1."""
    t = XP if table is None else table
    others = humans - 1
    if event == "freeride":
        if others == 0:
            return 0, False
        return t["freeride_per_min"] * min(minutes, t["freeride_cap_min"]), False
    mult = 1.0 + t["humans_step"] * others if others else t["solo"]
    mult *= t["ranked"] if ranked else 1.0
    ride = t["per_min"] * minutes
    xp = ride
    if finished and "finish_share" in t:            # v2: shares of the riding XP, and the match
        xp += ride * t["finish_share"] + t["match"]
        if others:
            xp += ride * t["beat_share"] * (humans - place)
            if place == 1:
                xp += ride * t["win_share"]
    elif finished:                                  # v1: per heat
        xp += t["finish"] * heats
        if others:
            xp += t["beat"] * (humans - place) * heats
            if place == 1:
                xp += t["win"] * heats
    return xp * mult, finished and others > 0 and place == 1


# The box's aggregates (2026-12-15; races since 0.6.0, no names): 60 races, 46 finished / 13 ended early / 1 failed;
# events race 25, slopestyle 18, freeride 6, superpipe 4, bigair 4, peak race 1, peak jam 1, backcountry jam 1; humans
# per race 1 x6, 2 x39, 3 x14; three riders with 59, 53 and 14 races; finished races median 4.9 min, p90 10.8, 5.8 h.
ALPHA_EVENTS = ["race"] * 25 + ["slopestyle"] * 18 + ["freeride"] * 6 + ["superpipe"] * 4 + ["bigair"] * 4 + \
    ["peakrace", "peakjam", "bcjam"]
BOARDS_OF = {"race": 8, "slopestyle": 3, "superpipe": 3, "bigair": 3, "peakrace": 3, "peakjam": 3, "bcjam": 3,
             "freeride": 0}
HEATS_OF = {"bigair": 2, "superpipe": 2}


def alpha_history(rng, days=(6, 6, 3)):
    """A synthetic history fitting the aggregates: riders A, B, C (59, 53, 14 races: 14 races of all three, 39 of A
    and B, 6 of A alone); the events shuffled; durations: Free Ride lognormal(median 20 min, s 0.4), the rest
    lognormal(median 4.6 min, s 0.5), rescaled so the finished races total 5.8 h; 13 ended early (half their minutes,
    no finish), 1 failed (none); each race on one of each rider's play DAYS (A and B on 6 days, C on 3: assumed)."""
    lineups = [(0, 1, 2)] * 14 + [(0, 1)] * 39 + [(0,)] * 6
    lineups.append((0, 1))                      # (the 60th: the failed race)
    rng.shuffle(lineups)
    events = ALPHA_EVENTS[:]
    rng.shuffle(events)
    outcome = ["finished"] * 46 + ["ended"] * 13 + ["failed"]
    rng.shuffle(outcome)
    mins = [rng.lognormvariate(math.log(20.0), 0.4) if e == "freeride" else rng.lognormvariate(math.log(4.6), 0.5)
            for e in events]
    fin_total = sum(m for m, o in zip(mins, outcome) if o == "finished")
    mins = [m * 348.0 / fin_total for m in mins]
    races = []
    for i in range(60):
        day = {r: rng.randrange(days[r]) for r in lineups[i]}
        board = rng.randrange(BOARDS_OF[events[i]]) if BOARDS_OF[events[i]] else None
        races.append({"riders": lineups[i], "event": events[i], "minutes": mins[i], "outcome": outcome[i],
                      "board": board, "day": day})
    races.sort(key=lambda r: min(r["day"].values()))
    return races


def backfill(races, rng):
    """The XP rules over a history (in order; RANKED.md 7.2): per rider (xp, minutes, played days). Discovery comes
    from the races (every event since 0.6.0), never from the boards' runs; no rank-up XP (the boards' history isn't
    the same for every event); Free Ride's cap per day."""
    xp = [0.0, 0.0, 0.0]
    minutes = [0.0, 0.0, 0.0]
    seen = [set(), set(), set()]
    day_first, day_win = [set(), set(), set()], [set(), set(), set()]
    fr_used = [dict(), dict(), dict()]
    for r in races:
        if r["outcome"] == "failed":
            continue
        n = len(r["riders"])
        fin = r["outcome"] == "finished"
        order = list(r["riders"])
        rng.shuffle(order)                      # (the riders' places: unknown, so even)
        heats = HEATS_OF.get(r["event"], 1)
        m = r["minutes"] if fin else r["minutes"] * 0.5
        for rid in r["riders"]:
            finished = fin and rng.random() > 0.05      # (a few DNFs)
            place = order.index(rid) + 1 if r["event"] != "freeride" else None
            d = r["day"][rid]
            mm = m
            if r["event"] == "freeride" and n > 1:
                mm = min(m, max(0.0, XP["freeride_cap_min"] - fr_used[rid].get(d, 0.0)))
                fr_used[rid][d] = fr_used[rid].get(d, 0.0) + m
            got, won = match_xp(mm, n, place, finished, r["event"], heats)
            minutes[rid] += m
            if finished and r["event"] != "freeride":
                if d not in day_first[rid] and n > 1:
                    day_first[rid].add(d)
                    got += XP["day_first"]
                if won and d not in day_win[rid]:
                    day_win[rid].add(d)
                    got += XP["day_win"]
                key = (r["event"], r["board"])
                if key not in seen[rid]:
                    seen[rid].add(key)
                    got += XP["discovery"]
            xp[rid] += got
    return [(xp[i], minutes[i], len(day_first[i])) for i in range(3)]


def steady_rider(rng, hours, per_day=1.0):
    """A rider who plays like the alpha's (2 humans per race mostly, its event mix) for HOURS, PER_DAY hours a day:
    @return [(hours played, xp)] after each match. Rank-ups: a board's place starts at 1-3 (the alpha's boards hold
    about three riders) and a later run on it lifts it by one with chance 1/3, once per board a day."""
    out_, xp, t = [], 0.0, 0.0
    place_on = {}
    day, day_t, firsts, wins, ups, fr_used = 0, 0.0, set(), set(), set(), {}
    while t < hours * 60.0:
        e = rng.choice(ALPHA_EVENTS)
        humans = rng.choices([1, 2, 3], weights=[6, 39, 14])[0]
        m = rng.lognormvariate(math.log(20.0), 0.4) if e == "freeride" else rng.lognormvariate(math.log(4.6), 0.5)
        m *= 1.27                               # (alpha_history's rescale to the box's 5.8 h)
        ended = rng.random() < 13 / 59
        fin = not ended and rng.random() > 0.05
        mm = m * 0.5 if ended else m
        place = rng.randint(1, humans)
        paid = mm
        if e == "freeride" and humans > 1:
            paid = min(mm, max(0.0, XP["freeride_cap_min"] - fr_used.get(day, 0.0)))
            fr_used[day] = fr_used.get(day, 0.0) + mm
        got, won = match_xp(paid, humans, place, fin, e, HEATS_OF.get(e, 1))
        if fin and e != "freeride":
            if day not in firsts and humans > 1:
                firsts.add(day)
                got += XP["day_first"]
            if won and day not in wins:
                wins.add(day)
                got += XP["day_win"]
            key = (e, rng.randrange(BOARDS_OF[e]))
            if key not in place_on:
                place_on[key] = rng.randint(1, 3)
                got += XP["discovery"]
            elif place_on[key] > 1 and (key, day) not in ups and rng.random() < 1.0 / 3.0:
                place_on[key] -= 1
                ups.add((key, day))
                got += XP["rank_up"]
        xp += got
        t += mm + 1.0                           # (a minute between matches: loading, the results)
        day_t += mm + 1.0
        if day_t >= per_day * 60.0:
            day, day_t = day + 1, 0.0
        out_.append((t / 60.0, xp))
    return out_


# XP an hour by match (RANKED.md 5.1): (name, event, heats, minutes a heat, humans, ranked). Heat lengths and the
# overheads are assumptions (the review's): Big Air's 60 s clock, Super Pipe 2 min, Slopestyle 90 s, a race 5 min;
# 60 s a match for loading and the results, 20 s between heats.
RATE_ROWS = [("Race, 2 humans", "race", 1, 5.0, 2, False), ("Race, 3 humans", "race", 1, 5.0, 3, False),
             ("Race, 6 humans", "race", 1, 5.0, 6, False), ("Race, solo with 5 AI", "race", 1, 5.0, 1, False),
             ("Big Air, 2 humans, 2 heats (Quick Match, Showoff)", "bigair", 2, 1.0, 2, False),
             ("Big Air, 2 humans, 3 heats (a private lobby)", "bigair", 3, 1.0, 2, False),
             ("Super Pipe, 2 humans, 2 heats", "superpipe", 2, 2.0, 2, False),
             ("Slopestyle, 2 humans", "slopestyle", 1, 1.5, 2, False),
             ("Slopestyle Jam, 4 humans", "slopestyle", 1, 1.5, 4, False),
             ("Big Air Jam alone, 3 heats", "bigair", 3, 1.0, 1, False),
             ("Super Pipe Jam alone, 3 heats", "superpipe", 3, 2.0, 1, False),
             ("Free Ride with others, the first 30 min of the day", "freeride", 1, 30.0, 2, False),
             ("Ranked Race, 3 humans", "race", 1, 5.0, 3, True),
             ("Ranked Showoff, Big Air", "bigair", 2, 1.0, 2, True)]


def cmd_levels(args):
    out("### XP an hour by match (each place equally likely; before the day, discovery and rank-up bonuses)")
    out("")
    out("Assumed: a race 5 min, Big Air heats 60 s, Super Pipe 2 min, Slopestyle 90 s; 60 s a match for loading and "
        "the results, 20 s between heats.")
    out("")
    out("| Match | minutes (with overheads) | XP a match, v1 / v2 | XP an hour, v1 | XP an hour, v2 |")
    out("|---|---|---|---|---|")
    for name, ev, heats, heat_min, humans, ranked in RATE_ROWS:
        mins = heats * heat_min + 1.0 + (heats - 1) * 20.0 / 60.0
        places = [None] if ev == "freeride" else list(range(1, humans + 1))
        v = []
        for table in (XP_V1, XP):
            v.append(statistics.fmean(match_xp(heats * heat_min, humans, pl, True, ev, heats, ranked, table)[0]
                                      for pl in places))
        row(name, f"{mins:.1f}", f"{v[0]:.0f} / {v[1]:.0f}", f"{v[0] * 60.0 / mins:,.0f}",
            f"{v[1] * 60.0 / mins:,.0f}")
    out("")
    out("### The level curve")
    out("")
    out("| Level | XP for the next | total XP to reach it | hours to reach it (alpha-like play, 1 h a day; "
        "median of the runs) |")
    out("|---|---|---|---|")
    runs = [steady_rider(random.Random(args.seed * 1000 + i), 200) for i in range(max(10, args.reps))]

    def hours_to(xp_need):
        hs = [next((t for t, x in run if x >= xp_need), float("nan")) for run in runs]
        hs = [h for h in hs if h == h]
        return statistics.median(hs) if hs else None
    for lv in (2, 3, 5, 10, 15, 20, 25, 30, 40, 50, 75, 100):
        row(str(lv), f"{level_req(lv):,}", f"{xp_total_for(lv):,}", Num(hours_to(xp_total_for(lv)), "{:.1f}"))
    rates = []
    for run in runs:
        (t1, x1) = next((t, x) for t, x in run if t >= 20)
        (t2, x2) = next((t, x) for t, x in run if t >= 60)
        rates.append((x2 - x1) / (t2 - t1))
    out("")
    out("After the first bonuses run out (hours 20-60): ", Num(statistics.fmean(rates), "{:,.0f}"), " XP an hour.")
    out("")
    out("### Backfill: today's three riders (synthetic histories fitting the box's aggregates)")
    out("")
    out("Riders A, B, C raced 59, 53 and 14 races (14 of all three, 39 of A and B, 6 of A alone). Their places are "
        "unknown, so they are drawn evenly; A and B are assumed to have played on 6 days and C on 3. "
        f"{args.reps * 5} histories.")
    out("")
    out("| Rider | races | hours (est.) | XP (median) | level (median) | level range (10th-90th) | "
        "XP short of level 5 / 10 |")
    out("|---|---|---|---|---|---|---|")
    res = [[], [], []]
    for i in range(args.reps * 5):
        h = alpha_history(random.Random(args.seed * 7919 + i))
        for rid, (x, m, _) in enumerate(backfill(h, random.Random(args.seed * 104729 + i))):
            res[rid].append((x, m))
    for rid, name, n in ((0, "A", 59), (1, "B", 53), (2, "C", 14)):
        xs = sorted(x for x, _ in res[rid])
        lv = sorted(level_of(x)[0] for x, _ in res[rid])
        mx = statistics.median(xs)
        row(name, str(n), Num(statistics.median(m for _, m in res[rid]) / 60.0, "{:.1f}"), Num(mx, "{:,.0f}"),
            Num(statistics.median(lv), "{:.0f}"),
            (Num(lv[int(0.1 * len(lv))], "{:.0f}"), "-", Num(lv[min(len(lv) - 1, int(0.9 * len(lv)))], "{:.0f}")),
            (Num(max(0.0, xp_total_for(5) - mx), "{:,.0f}"), " / ", Num(max(0.0, xp_total_for(10) - mx),
                                                                         "{:,.0f}")))
    out("")
    out("### XP of typical matches (v2; before the day, discovery and rank-up bonuses)")
    out("")
    out("| Match | XP |")
    out("|---|---|")
    for name, args_ in [("Race, 5 min, 1 human + 5 AI, finished", (5, 1, 1, True, "race")),
                        ("Race, 5 min, 3 humans, 1st", (5, 3, 1, True, "race")),
                        ("Race, 5 min, 3 humans, 3rd", (5, 3, 3, True, "race")),
                        ("Race, 5 min, 3 humans, DNF", (5, 3, 3, False, "race")),
                        ("Race, 5 min, 6 humans, 1st", (5, 6, 1, True, "race")),
                        ("Race, 5 min, 6 humans, 6th", (5, 6, 6, True, "race")),
                        ("Ranked Race, 5 min, 3 humans, 1st", (5, 3, 1, True, "race", 1, True)),
                        ("Showoff Big Air, 2 heats of 60 s, win", (2, 2, 1, True, "bigair", 2)),
                        ("Showoff Big Air, 2 heats of 60 s, loss", (2, 2, 2, True, "bigair", 2)),
                        ("Slopestyle Jam, 3 min, 4 humans, 2nd", (3, 4, 2, True, "slopestyle")),
                        ("Free Ride, 45 min with others (the day's first)", (45, 3, None, True, "freeride")),
                        ("Free Ride, alone", (45, 1, None, True, "freeride"))]:
        row(name, f"{match_xp(*args_)[0]:.0f}")
    out("")


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["self-test", "examples", "tracking", "placement", "season", "sweep", "models",
                                     "alpha", "levels", "v3", "signs", "all"])
    ap.add_argument("--reps", type=int, default=20, help="repetitions per table cell (default 20)")
    ap.add_argument("--seed", type=int, default=1, help="the first random seed (default 1)")
    ap.add_argument("--seeds", type=int, default=1, help="run every table with this many seeds (seed, seed + 1 ...) "
                    "and print each number as their mean +- half their range (default 1)")
    ap.add_argument("--model", choices=["pl", "bt"], help="the rating model for every table (default: v2's)")
    ap.add_argument("--set", action="append", default=[], metavar="NAME=VALUE",
                    help="override a Params default (e.g. --set tau=0.0833 --set lam=1)")
    args = ap.parse_args(argv)
    if args.seeds < 1 or args.reps < 1:
        ap.error("--seeds and --reps take a positive number")
    if args.model:
        DEFAULTS["model"] = args.model
    for kv in args.set:
        k, _, v = kv.partition("=")
        if not hasattr(Params(), k) or not v:
            ap.error(f"--set {kv}: not NAME=VALUE with a Params name")
        DEFAULTS[k] = v if k in ("model", "gamma") else float(v)
    cmds = {"tracking": cmd_tracking, "placement": cmd_placement, "season": cmd_season, "sweep": cmd_sweep,
            "models": cmd_models, "alpha": cmd_alpha, "levels": cmd_levels, "examples": cmd_examples, "v3": cmd_v3,
            "signs": cmd_signs}
    if args.what == "self-test":
        return cmd_self_test(args)
    rc = 0
    if args.what == "all":
        rc = cmd_self_test(args)
        print()
    names = ["examples", "models", "tracking", "placement", "season", "sweep", "alpha", "levels", "v3", "signs"] \
        if args.what == "all" else [args.what]
    first = args.seed
    if args.seeds > 1:
        print(f"(seeds {first}-{first + args.seeds - 1}, --reps {args.reps} each: every number is the mean over the "
              "seeds, then +- half their range when they differ)\n")
    reports = []
    for k in range(args.seeds):
        args.seed = first + k
        del LINES[:]
        for name in names:
            cmds[name](args)
        reports.append(list(LINES))
    render(reports)
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
