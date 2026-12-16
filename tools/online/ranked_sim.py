#!/usr/bin/env python3
"""ranked_sim.py: the tuning simulation behind 0.9.0's ranked ladders and rider levels (round R0; the workspace's
notes/online/RANKED.md v1, sections 3-5 and 11). Python's standard library only; nothing here touches the hub.

The rating is Weng and Lin's Bayesian approximation (R. C. Weng, C.-J. Lin, "A Bayesian Approximation Method for
Online Ranking", Journal of Machine Learning Research 12 (2011) 267-300): the Bradley-Terry full-pair model (the
paper's Algorithm 1; v1's choice, RANKED.md 3.2) and the Plackett-Luce model (its Algorithm 4, as the MIT-licensed
openskill.py builds it; v0's idea). The formulas are written out here so the hub (also standard library only) can
copy them with no dependency; `self-test` checks them against hand values and openskill.py's README numbers.

Simulated riders have a true skill; a match's finishing order comes from skill plus noise (DNFs and leavers last).
The visible rank points (RANKED.md 3.3's RP; `rr` here) follow the hidden rating. What it reports, as Markdown
tables:

    ranked_sim.py self-test            the rating maths (exit 1 on a failure)
    ranked_sim.py examples             the visible points' worked examples (3, 4, 6 humans; 1v1)
    ranked_sim.py tracking             how fast the visible rank tracks true skill, by population and lobby size
    ranked_sim.py placement            placement accuracy after 3, 5 and 10 matches
    ranked_sim.py season               inflation / deflation over a season, new riders joining, the soft reset
    ranked_sim.py sweep                the points formula's and tau's parameters
    ranked_sim.py models               Plackett-Luce against Bradley-Terry: the rating's scale by lobby size
    ranked_sim.py alpha                today's three riders on the ladders (every ranked Race all three)
    ranked_sim.py levels               the XP rules on a synthetic alpha history (the box's aggregates of
                                       2026-12-15: no names): backfilled levels, hours to each level
    ranked_sim.py all                  every table (RANKED.md v1 section 11 was made with `all --reps 40`)

Options: --reps N (repetitions per cell, default 20), --seed S (default 1), --model bt|pl (every table's model),
--set NAME=VALUE (any Params default, e.g. --set tau=0.0833). Deterministic for a given seed.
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
        self.model = "bt"           # bt (Bradley-Terry full pair: v1's) | pl (Plackett-Luce)
        self.mu, self.sigma, self.beta, self.kappa, self.tau = MU0, SIGMA0, BETA, KAPPA, 0.2
        # the visible rank points: W(n) * (s - lam * e) + alpha * (T - RR), clamped
        self.w0, self.w1 = 14.0, 2.0        # W(n) = w0 + w1 * n: 18 (1v1), 20 (3 humans), 22 (4), 26 (6)
        self.lam = 0.5                      # how much the lobby's expected order scales the place table
        self.alpha = 0.15                   # the pull toward the hidden rating's target, per match
        self.min_gain = 3                   # a sole first place gains at least this; a last loses at least this
        self.max_step = 60
        self.placement = 5                  # matches before a rank shows
        self.place_k = 0.5                  # placement puts RR at the target of mu - place_k * sigma
        self.place_cap = 1200               # ... at most Diamond III
        self.rr_per_mu = 40.0               # one division (100 RR) per 2.5 points of mu (0.3 sigma0)
        self.mu_floor = 6.25                # Bronze III 0 RR at this mu: Gold II's middle (750 RR) at mu 25,
                                            # Champion (1500) at 43.75 = 25 + 2.25 sigma0
        for k, v in dict(DEFAULTS, **kw).items():
            if not hasattr(self, k):
                raise KeyError(k)
            setattr(self, k, v)

    def w(self, n):
        return self.w0 + self.w1 * n


def rate(teams, ranks, p, tau=None):
    """One match. TEAMS: a list of teams, each a list of (mu, sigma); RANKS: each team's place (1 best; equal places
    tie). @return the teams' new (mu, sigma), in the same shape. Each rider is a team of one in RANKED.md's ladders;
    teams are here for openskill.py's README check."""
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
            gamma = math.sqrt(tsq[i]) / c
            omega[i] = om * tsq[i] / c
            delta[i] = de * tsq[i] / (c * c) * gamma
    else:
        # Weng-Lin Algorithm 1 (Bradley-Terry, full pairing): every pair compared on its own c_iq
        for i in range(n):
            for q in range(n):
                if q == i:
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
            new.append((m + share * omega[i], s * math.sqrt(max(1.0 - share * delta[i], p.kappa))))
        out.append(new)
    return out


def rate_riders(ratings, ranks, p):
    """RANKED.md's case: each rider alone. RATINGS: [(mu, sigma)]; @return the new [(mu, sigma)]."""
    return [t[0] for t in rate([[r] for r in ratings], ranks, p)]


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
    return f"{TIERS[d // 3]} {['III', 'II', 'I'][d % 3]}"


def division(rr):
    """0 (Bronze III) .. 14 (Diamond I), 15 Champion."""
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


def points(rr, s, e, n, tgt, p, sole_first, last):
    """The visible change for one rider: W(n) * (s - lam * e) + alpha * (target - RR), rounded and clamped (a sole
    first place gains, a last place loses, at least min_gain; no step past max_step; RR never below 0)."""
    raw = p.w(n) * (s - p.lam * e) + p.alpha * (tgt - rr)
    d = int(round(raw))
    if sole_first:
        d = max(d, p.min_gain)
    if last:
        d = min(d, -p.min_gain)
    d = max(-p.max_step, min(p.max_step, d))
    return max(-int(rr), d)


class Ladder:
    """One rider's place on one ladder: the hidden rating, the visible RR, placement."""

    __slots__ = ("mu", "sigma", "rr", "matches", "placed", "peak")

    def __init__(self, p):
        self.mu, self.sigma, self.rr, self.matches, self.placed, self.peak = p.mu, p.sigma, 0.0, 0, False, 0.0


def play(ladders, ranks, p):
    """A rated match: LADDERS (the humans' Ladder), RANKS their places among the humans (DNFs and leavers tied
    last). Updates the hidden ratings, then the visible points of placed riders; placement at its last match."""
    before = [(x.mu, x.sigma) for x in ladders]
    after = rate_riders(before, ranks, p)
    n = len(ladders)
    s = place_scores(ranks)
    e = expected_scores(before, p)
    worst, best = max(ranks), min(ranks)
    firsts = sum(1 for r in ranks if r == best)
    deltas = []
    for i, x in enumerate(ladders):
        x.mu, x.sigma = after[i]
        x.matches += 1
        if x.placed:
            d = points(x.rr, s[i], e[i], n, target(x.mu, x.sigma, p), p,
                       ranks[i] == best and firsts == 1, ranks[i] == worst and worst != best)
            x.rr += d
            deltas.append(d)
        elif x.matches >= p.placement:
            x.placed = True
            x.rr = min(float(p.place_cap), target(x.mu, x.sigma, p, p.place_k))
            deltas.append(None)
        else:
            deltas.append(None)
        x.peak = max(x.peak, x.rr) if x.placed else x.peak
    return deltas


def soft_reset(x, p, keep=0.75, sigma_min=4.0, placement=3):
    """A new season (RANKED.md 3.5): the hidden mean keeps KEEP of its distance from MU0, sigma grows to at least
    SIGMA_MIN, the rank hides again for PLACEMENT matches (counted on from the ladder's usual placement)."""
    x.mu = p.mu + keep * (x.mu - p.mu)
    x.sigma = max(x.sigma, sigma_min)
    x.placed, x.matches, x.rr, x.peak = False, p.placement - placement, 0.0, 0.0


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
    key = (p.model, p.beta, p.tau, size, round(spread, 3), round(perf, 3))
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


def mean_or_dash(v, fmt="{:.2f}"):
    v = [x for x in v if x == x]
    return fmt.format(statistics.fmean(v)) if v else "-"


def share_le(v, lim):
    return f"{100.0 * sum(1 for x in v if x <= lim) / len(v):.0f}%" if v else "-"


# ---- the reports --------------------------------------------------------------------------------------------------

def cmd_self_test(_args):
    """The maths against hand values and openskill.py's README (its 2v2 example; MIT; numbers only)."""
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
    # the visible points' table
    s = place_scores([1, 2, 3, 4, 5, 6])
    check("place score, 6 humans, 2nd", s[1], 0.6)
    s = place_scores([1, 2, 2])
    check("place score, a tie for 2nd of 3", s[1], -0.5)
    check("target: mu 25 -> Gold II's middle", target(25.0, 0.0, p), 750.0)
    ok = label(750) == "Gold II" and label(1499) == "Diamond I" and label(0) == "Bronze III" and label(1500) == \
        "Champion"
    fails += not ok
    print(f"- {'ok  ' if ok else 'FAIL'} labels: Bronze III .. Diamond I, Champion")
    print(f"\n{'FAILED: ' + str(fails) if fails else 'self-test: all passed'}")
    return 1 if fails else 0


def cmd_tracking(args):
    p = Params()
    rng = random.Random(args.seed)
    print("### Tracking: the visible division against the true one (|division error| at each rider's Nth match)\n")
    print("Riders online 60% of the time; matched groups; 3% DNF, 1% leave per rider per match; true skill spread = "
          "beta. Division error 0 = the right division; 3 divisions make a tier. 'within 1': the share of riders "
          "within one division.\n")
    print("| Riders | Humans per match | after 5 | after 10 | after 20 | after 40 | after 80 | within 1 at 20 | "
          "within 1 at 80 | rank corr. at 80 | hidden alone at 20 / 80 |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for n_riders, size in [(3, 3), (6, (3, 6)), (12, (3, 6)), (30, (3, 6)), (30, 3), (30, 4), (30, 6),
                           (2, 2), (6, 2), (30, 2)]:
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
        sz = f"{size[0]}-{size[1]}" if isinstance(size, tuple) else str(size)
        sz = "1v1 (Showoff)" if size == 2 else sz
        print(f"| {n_riders} | {sz} | " + " | ".join(mean_or_dash(per[m]) for m in (5, 10, 20, 40, 80)) +
              f" | {share_le(per[20], 1)} | {share_le(per[80], 1)} | {mean_or_dash(corr)} | "
              f"{mean_or_dash(hid[20])} / {mean_or_dash(hid[80])} |")
    print()
    print("Learners (half the riders start 2 spreads lower and close half the gap every 30 of their matches):\n")
    print("| Riders | Humans | tau | after 20 | after 40 | after 80 | within 1 at 80 |")
    print("|---|---|---|---|---|---|---|")
    for tau in (TAU, 0.2, 0.4):
        pt = Params(tau=tau)
        per = {m: [] for m in (20, 40, 80)}
        for _ in range(args.reps):
            r = run_season(rng, pt, 12, (3, 6), 90, learn=0.5)
            for m in per:
                per[m] += r["per"][m]
        print(f"| 12 | 3-6 | {tau:.3f} | " + " | ".join(mean_or_dash(per[m]) for m in (20, 40, 80)) +
              f" | {share_le(per[80], 1)} |")
    print()


def cmd_placement(args):
    rng = random.Random(args.seed)
    print("### Placement: the division shown after the placement matches against the true one\n")
    print("| Placement matches | Placed at | Riders | Humans | mean error | exact | within 1 | 2+ too high | "
          "2+ too low |")
    print("|---|---|---|---|---|---|---|---|---|")
    for n_pl, k in [(3, 1.0), (5, 0.0), (5, 0.5), (5, 1.0), (10, 1.0)]:
        for n_riders, size in [(12, (3, 6)), (30, 2)]:
            p = Params(placement=n_pl, place_k=k)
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
                    true_div = division(target(MU0 + r["k"] * (w.true(i) - mt), 0.0, p))
                    d = division(x.rr) - true_div
                    n_placed += 1
                    hi += d >= 2
                    lo += d <= -2
            tot = max(1, n_placed)
            sz = "1v1" if size == 2 else f"{size[0]}-{size[1]}"
            at = "mu" if k == 0 else f"mu - {k:g} sigma"
            print(f"| {n_pl} | {at} | {n_riders} | {sz} | {mean_or_dash(errs)} | {share_le(errs, 0)} | "
                  f"{share_le(errs, 1)} | {100.0 * hi / tot:.0f}% | {100.0 * lo / tot:.0f}% |")
    print("\n(The last two columns are measured a couple of matches after placement.)\n")


def cmd_season(args):
    rng = random.Random(args.seed)
    p = Params()
    print("### A season: inflation and deflation (fixed true skills; the mean visible RR of the placed riders)\n")
    print("| Riders | Humans | mean RR at 10 | at 40 | at 80 | at 150 | drift 40 -> 150 | mean mu drift | "
          "tiers at the end (B / S / G / P / D / C) |")
    print("|---|---|---|---|---|---|---|---|---|")
    for n_riders, size, join, spread in [(3, 3, None, BETA), (12, (3, 6), None, BETA), (30, (3, 6), None, BETA),
                                         (30, (3, 6), (0.5, 15), BETA), (30, 2, None, BETA),
                                         (30, (3, 6), None, BETA / 2), (30, (3, 6), None, 2 * BETA)]:
        at = {10: [], 40: [], 80: [], 150: []}
        mud, tiers = [], [0] * 6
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
        tot = max(1, sum(tiers))
        sz = "1v1" if size == 2 else (f"{size[0]}-{size[1]}" if isinstance(size, tuple) else str(size))
        name = f"{n_riders}" + (f" (+{join[1]} at half)" if join else "") + \
            (f" (spread {spread / BETA:g} beta)" if spread != BETA else "")
        dr = (statistics.fmean(at[150]) - statistics.fmean(at[40])) if at[150] and at[40] else float("nan")
        print(f"| {name} | {sz} | " + " | ".join(mean_or_dash(at[m], "{:.0f}") for m in (10, 40, 80, 150)) +
              f" | {dr:+.0f} | {mean_or_dash(mud, '{:+.2f}')} | " +
              " / ".join(f"{100.0 * t / tot:.0f}%" for t in tiers) + " |")
    print()
    print("### The soft reset into season 2 (12 riders, 3-6 humans; 80 matches, then the reset, then 3 placements)\n")
    print("| Reset | division error at season 2's placement | within 1 | mean RR before -> after placement |")
    print("|---|---|---|---|")
    for keep, smin, name in [(1.0, 0.0, "none (carry the rank)"), (0.75, 4.0, "keep 75%, sigma >= 4 (v1)"),
                             (0.5, 5.0, "keep 50%, sigma >= 5"), (0.0, SIGMA0, "full (a new rider)")]:
        errs, before, after = [], [], []
        for _ in range(args.reps):
            r = run_season(rng, p, 12, (3, 6), 80)
            lad, w, k = r["ladders"], r["world"], r["k"]
            before.append(statistics.fmean(x.rr for x in lad if x.placed) if any(x.placed for x in lad) else 0)
            if keep < 1.0:
                for x in lad:
                    soft_reset(x, p, keep, smin, 3)
            # season 2: 12 more matches each
            target_m = statistics.fmean(x.matches for x in lad) + 12
            while statistics.fmean(x.matches for x in lad) < target_m:
                online = [i for i in range(len(lad)) if rng.random() < 0.6]
                for g in groups_of(online, 3, 6, lambda i: lad[i].mu, rng):
                    play([lad[i] for i in g], w.order(g), p)
            mt = statistics.fmean(w.true(j) for j in range(len(lad)))
            for i, x in enumerate(lad):
                if x.placed:
                    errs.append(abs(division(x.rr) - division(target(MU0 + k * (w.true(i) - mt), 0.0, p))))
            after.append(statistics.fmean(x.rr for x in lad if x.placed) if any(x.placed for x in lad) else 0)
        print(f"| {name} | {mean_or_dash(errs)} | {share_le(errs, 1)} | {statistics.fmean(before):.0f} -> "
              f"{statistics.fmean(after):.0f} |")
    print()


def cmd_sweep(args):
    rng = random.Random(args.seed)
    print("### The points formula: W(n) * (s - lam * e) + alpha * (T - RR)\n")
    print("12 riders, 3-6 humans, 90 matches each. 'jitter': the sd of RR - T over the last 40 matches (RR's noise "
          "around where the hidden rating points); 'top offset': the mean RR - T of the best quarter; 'small wins': "
          "the share of sole first places worth under +8.\n")
    print("| lam | alpha | W(3) / W(6) | error at 20 | error at 80 | jitter (RR) | top offset | small wins |")
    print("|---|---|---|---|---|---|---|---|")
    for lam, alpha, w0, w1 in [(0.0, 0.15, 14, 2), (0.5, 0.05, 14, 2), (0.5, 0.1, 14, 2), (0.5, 0.15, 14, 2),
                               (0.5, 0.2, 14, 2), (0.75, 0.15, 14, 2), (1.0, 0.15, 14, 2), (0.5, 0.15, 20, 0),
                               (0.5, 0.15, 10, 3)]:
        p = Params(lam=lam, alpha=alpha, w0=w0, w1=w1)
        e20, e80, jit, top, small, firsts = [], [], [], [], 0, 0
        for _ in range(args.reps):
            w = World(rng, 12)
            lad = [Ladder(p) for _ in range(12)]
            k = calibrate(p, (3, 6), BETA, BETA)
            hist = [[] for _ in range(12)]
            while statistics.fmean(x.matches for x in lad) < 90:
                online = [i for i in range(12) if rng.random() < 0.6]
                for g in groups_of(online, 3, 6, lambda i: lad[i].mu, rng):
                    ranks = w.order(g)
                    ds = play([lad[i] for i in g], ranks, p)
                    mt = statistics.fmean(w.base)
                    for j, i in enumerate(g):
                        x = lad[i]
                        td = division(target(MU0 + k * (w.true(i) - mt), 0.0, p))
                        if x.placed:
                            if x.matches == 20:
                                e20.append(abs(division(x.rr) - td))
                            if x.matches == 80:
                                e80.append(abs(division(x.rr) - td))
                            if x.matches > 50:
                                hist[i].append(x.rr - target(x.mu, x.sigma, p))
                        if ds[j] is not None and ranks[j] == 1 and ranks.count(1) == 1:
                            firsts += 1
                            small += ds[j] < 8
            for h in hist:
                if len(h) > 5:
                    jit.append(statistics.pstdev(h))
            order = sorted(range(12), key=lambda i: -w.base[i])[:3]
            top += [statistics.fmean(hist[i]) for i in order if hist[i]]
        print(f"| {lam:g} | {alpha:g} | {w0 + 3 * w1:g} / {w0 + 6 * w1:g} | {mean_or_dash(e20)} | "
              f"{mean_or_dash(e80)} | {mean_or_dash(jit, '{:.0f}')} | {mean_or_dash(top, '{:+.0f}')} | "
              f"{100.0 * small / max(1, firsts):.0f}% |")
    print()
    print("### tau (the dynamics) and the hidden rating's sigma\n")
    print("| tau | sigma after 20 | after 80 | after 150 | error at 80 (fixed skills) | error at 80 (learners) |")
    print("|---|---|---|---|---|---|")
    for tau in (TAU, 0.2, 0.4):
        p = Params(tau=tau)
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
                                sink.append(abs(division(x.rr) - division(target(MU0 + k * (w.true(i) - mt), 0.0,
                                                                                    p))))
        print(f"| {tau:.3f} | " + " | ".join(mean_or_dash(sig[m]) for m in (20, 80, 150)) +
              f" | {mean_or_dash(ef)} | {mean_or_dash(el)} |")
    print()


def cmd_models(args):
    print("### Plackett-Luce against Bradley-Terry: the converged rating's scale by lobby size\n")
    print("k: the converged hidden mean's slope on true skill (mu - 25 ~ k (true - 25)); one division is 2.5 points "
          "of mu, so k sets how far apart the same riders' ranks sit. The ladder's lobbies run 3-6 humans: a k that "
          "moves with the size moves everyone's rank as the alpha grows.\n")
    print("| Model | k at 2 (1v1) | k at 3 | k at 4 | k at 6 | 6 vs 3 |")
    print("|---|---|---|---|---|---|")
    for model in ("pl", "bt"):
        p = Params(model=model)
        ks = [calibrate(p, n, BETA, BETA) for n in (2, 3, 4, 6)]
        print(f"| {'Plackett-Luce' if model == 'pl' else 'Bradley-Terry (full pairs)'} | " +
              " | ".join(f"{x:.2f}" for x in ks) + f" | {ks[3] / ks[1]:.2f}x |")
    print()


def cmd_examples(_args):
    """RANKED.md 3.3's worked examples: the points each place gets, by lobby."""
    p = Params()
    settled = 3.0                               # a settled rider's sigma (about 80 matches in)

    def row(name, mus, rr_gap=0.0, you=0):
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
        print(f"| {name} | {n} | {e[you]:+.2f} | " + " / ".join(cells) + " |")
    print("### Worked examples: the points for each place (you, then the rest; settled ratings, sigma 3)\n")
    print("| Lobby | Humans | your e | 1st / 2nd / ... / last |")
    print("|---|---|---|---|")
    row("even (everyone Gold II), your RR on target", [25.0] * 3)
    row("even, your RR on target", [25.0] * 4)
    row("even, your RR on target", [25.0] * 6)
    row("even, 1v1 (Showoff)", [25.0] * 2)
    row("you 2 divisions above the others (mu 31 vs 25)", [31.0, 25.0, 25.0])
    row("you 2 divisions below the others (mu 19 vs 25)", [19.0, 25.0, 25.0])
    row("you 2 divisions above (6 humans)", [31.0] + [25.0] * 5)
    row("even, your RR 150 below where your rating points", [25.0] * 3, rr_gap=150.0)
    row("even, your RR 150 above where your rating points", [25.0] * 3, rr_gap=-150.0)
    row("1v1, you 2 divisions below your rival", [19.0, 25.0])
    print()


def cmd_alpha(args):
    """Today's alpha: three riders, every ranked Race all three (Q-R2: from 3 humans), Showoff between two of them."""
    p = Params()
    rng = random.Random(args.seed)
    print("### The alpha's three riders on the ladders (made-up true skills +1, 0 and -1 spread; medians of the "
          "runs)\n")
    print("Every ranked Race is the same three humans (+ 3 AI riders, not rated); a Showoff pairs two of them at "
          "random. The ladder can only say who is better among the three: their mean stays at Gold II.\n")
    print("| Ladder | Rider | after 5 (placed) | after 10 | after 20 | after 40 | after 80 |")
    print("|---|---|---|---|---|---|---|")
    for ladder in ("Race", "Showoff"):
        rows = [[[] for _ in range(5)] for _ in range(3)]
        for _ in range(args.reps * 5):
            w = World(rng, 3)
            w.base = [MU0 + BETA, MU0, MU0 - BETA]
            lad = [Ladder(p) for _ in range(3)]
            for m in range(1, 81 if ladder == "Race" else 121):
                g = [0, 1, 2] if ladder == "Race" else rng.sample([0, 1, 2], 2)
                play([lad[i] for i in g], w.order(g), p)
                for i in range(3):
                    for c, mark in enumerate((5, 10, 20, 40, 80)):
                        if lad[i].matches == mark and i in g:
                            rows[i][c].append(lad[i].rr)
        for i, name in enumerate(("+1", "0", "-1")):
            cells = [label(statistics.median(v)) + f" ({statistics.median(v):.0f})" if v else "-" for v in rows[i]]
            print(f"| {ladder} | {name} | " + " | ".join(cells) + " |")
    print()


# ---- rider levels (RANKED.md 5) -----------------------------------------------------------------------------------

XP = {
    "per_min": 25,          # each minute ridden by the player (not the bot, not idle) in an event
    "freeride_per_min": 10,  # Free Ride with another human, per minute ...
    "freeride_cap_min": 30,  # ... up to 30 minutes a session
    "finish": 50,           # each finished heat
    "beat": 15,             # each human finished ahead of, per heat
    "win": 25,              # first among 2+ humans, per heat
    "day_first": 100,       # the first finished match of the day (UTC)
    "day_win": 150,         # the first win among 2+ humans of the day
    "discovery": 100,       # the first finished run on a board
    "new_best": 50,         # a run that betters the rider's best on its board
    "humans_step": 0.10,    # x (1 + 0.1 per other human) on ride, finish, beat and win: 2 humans x1.1 .. 6 x1.5
    "solo": 0.5,            # no other human (AI riders only): ride and finish at half, no beat / win / day bonuses
    "ranked": 1.25,         # a ranked match: ride, finish, beat and win x1.25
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


def match_xp(minutes, humans, place, finished, event, heats=1, ranked=False):
    """One match's XP for a rider before the day / discovery / best bonuses: (xp, beat_any). PLACE among the humans
    (1 best; None: no places, Free Ride)."""
    others = humans - 1
    if event == "freeride":
        if others == 0:
            return 0, False
        return XP["freeride_per_min"] * min(minutes, XP["freeride_cap_min"]), False
    mult = 1.0 + XP["humans_step"] * others if others else XP["solo"]
    mult *= XP["ranked"] if ranked else 1.0
    xp = XP["per_min"] * minutes
    if finished:
        xp += XP["finish"] * heats
        if others:
            xp += XP["beat"] * (humans - place) * heats
            if place == 1:
                xp += XP["win"] * heats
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
    """The XP rules over a history (in order): per rider [xp, minutes, played days]."""
    xp = [0.0, 0.0, 0.0]
    minutes = [0.0, 0.0, 0.0]
    seen = [set(), set(), set()]
    best = [dict(), dict(), dict()]
    day_first, day_win = [set(), set(), set()], [set(), set(), set()]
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
            got, won = match_xp(m, n, place, finished, r["event"], heats)
            minutes[rid] += m
            if finished and r["event"] != "freeride":
                d = r["day"][rid]
                if d not in day_first[rid]:
                    day_first[rid].add(d)
                    got += XP["day_first"] if n > 1 else 0
                if won and d not in day_win[rid]:
                    day_win[rid].add(d)
                    got += XP["day_win"]
                key = (r["event"], r["board"])
                if key not in seen[rid]:
                    seen[rid].add(key)
                    got += XP["discovery"]
                    best[rid][key] = rng.random()
                else:
                    v = rng.random()
                    if v > best[rid][key]:
                        best[rid][key] = v
                        got += XP["new_best"]
            xp[rid] += got
    return [(xp[i], minutes[i], len(day_first[i])) for i in range(3)]


def steady_rider(rng, hours, per_day=1.0):
    """A rider who plays like the alpha's (2 humans per race mostly, its event mix) for HOURS, PER_DAY hours a day:
    @return [(hours played, xp)] after each match"""
    out, xp, t = [], 0.0, 0.0
    seen, best = set(), {}
    day, day_t, firsts, wins = 0, 0.0, set(), set()
    while t < hours * 60.0:
        e = rng.choice(ALPHA_EVENTS)
        humans = rng.choices([1, 2, 3], weights=[6, 39, 14])[0]
        m = rng.lognormvariate(math.log(20.0), 0.4) if e == "freeride" else rng.lognormvariate(math.log(4.6), 0.5)
        m *= 1.27                               # (alpha_history's rescale to the box's 5.8 h)
        ended = rng.random() < 13 / 59
        fin = not ended and rng.random() > 0.05
        mm = m * 0.5 if ended else m
        place = rng.randint(1, humans)
        got, won = match_xp(mm, humans, place, fin, e, HEATS_OF.get(e, 1))
        if fin and e != "freeride":
            if day not in firsts and humans > 1:
                firsts.add(day)
                got += XP["day_first"]
            if won and day not in wins:
                wins.add(day)
                got += XP["day_win"]
            key = (e, rng.randrange(BOARDS_OF[e]))
            if key not in seen:
                seen.add(key)
                got += XP["discovery"]
                best[key] = rng.random()
            else:
                v = rng.random()
                if v > best[key]:
                    best[key] = v
                    got += XP["new_best"]
        xp += got
        t += mm + 1.0                           # (a minute between matches: loading, the results)
        day_t += mm + 1.0
        if day_t >= per_day * 60.0:
            day, day_t = day + 1, 0.0
        out.append((t / 60.0, xp))
    return out


def cmd_levels(args):
    rng = random.Random(args.seed)
    print("### The level curve\n")
    print("| Level | XP for the next | total XP to reach it | hours to reach it (alpha-like play, 1 h a day; "
          "median of the runs) |")
    print("|---|---|---|---|")
    runs = [steady_rider(random.Random(args.seed * 1000 + i), 200) for i in range(max(10, args.reps))]

    def hours_to(xp_need):
        hs = []
        for run in runs:
            h = next((t for t, x in run if x >= xp_need), float("nan"))
            hs.append(h)
        hs = [h for h in hs if h == h]
        return statistics.median(hs) if hs else float("nan")
    for lv in (2, 3, 5, 10, 15, 20, 25, 30, 40, 50, 75, 100):
        print(f"| {lv} | {level_req(lv):,} | {xp_total_for(lv):,} | {hours_to(xp_total_for(lv)):.1f} |")
    rates = []
    for run in runs:
        (t1, x1) = next((t, x) for t, x in run if t >= 20)
        (t2, x2) = next((t, x) for t, x in run if t >= 60)
        rates.append((x2 - x1) / (t2 - t1))
    print(f"\nAfter the first bonuses run out (hours 20-60): {statistics.fmean(rates):,.0f} XP an hour.\n")
    print("### Backfill: today's three riders (synthetic histories fitting the box's aggregates)\n")
    print("Riders A, B, C raced 59, 53 and 14 races (14 of all three, 39 of A and B, 6 of A alone). Their places are "
          "unknown, so they are drawn evenly; A and B are assumed to have played on 6 days and C on 3. "
          f"{args.reps * 5} histories.\n")
    print("| Rider | races | hours (est.) | XP (median) | level (median) | level range (10th-90th) | "
          "ranked (level 10) |")
    print("|---|---|---|---|---|---|---|")
    res = [[], [], []]
    for i in range(args.reps * 5):
        h = alpha_history(random.Random(args.seed * 7919 + i))
        for rid, (x, m, _) in enumerate(backfill(h, random.Random(args.seed * 104729 + i))):
            res[rid].append((x, m))
    for rid, name, n in ((0, "A", 59), (1, "B", 53), (2, "C", 14)):
        xs = sorted(x for x, _ in res[rid])
        lv = sorted(level_of(x)[0] for x, _ in res[rid])
        mm = statistics.median(m for _, m in res[rid]) / 60.0
        mx = statistics.median(xs)
        lo, hi = lv[int(0.1 * len(lv))], lv[min(len(lv) - 1, int(0.9 * len(lv)))]
        short = "yes" if level_of(mx)[0] >= 10 else f"no: {xp_total_for(10) - mx:,.0f} XP short"
        print(f"| {name} | {n} | {mm:.1f} | {mx:,.0f} | {statistics.median(lv):.0f} | {lo}-{hi} | {short} |")
    print()
    print("### XP of typical matches (before the day, discovery and best bonuses)\n")
    print("| Match | XP |")
    print("|---|---|")
    for name, args_ in [("Race, 5 min, 1 human + 5 AI, finished", (5, 1, 1, True, "race")),
                        ("Race, 5 min, 3 humans, 1st", (5, 3, 1, True, "race")),
                        ("Race, 5 min, 3 humans, 3rd", (5, 3, 3, True, "race")),
                        ("Race, 5 min, 6 humans, 1st", (5, 6, 1, True, "race")),
                        ("Race, 5 min, 6 humans, 6th", (5, 6, 6, True, "race")),
                        ("Race, 5 min, 3 humans, DNF", (5, 3, 3, False, "race")),
                        ("Showoff Big Air, 2 heats (3 min), win", (3, 2, 1, True, "bigair", 2)),
                        ("Showoff Big Air, 2 heats (3 min), loss", (3, 2, 2, True, "bigair", 2)),
                        ("Slopestyle Jam, 3 min, 4 humans, 2nd", (3, 4, 2, True, "slopestyle")),
                        ("Free Ride, 45 min with others", (45, 3, None, True, "freeride")),
                        ("Free Ride, alone", (45, 1, None, True, "freeride"))]:
        print(f"| {name} | {match_xp(*args_)[0]:.0f} |")
    print(f"| Ranked Race, 5 min, 3 humans, 1st | {match_xp(5, 3, 1, True, 'race', 1, True)[0]:.0f} |")
    print()


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["self-test", "examples", "tracking", "placement", "season", "sweep", "models",
                                     "alpha", "levels", "all"])
    ap.add_argument("--reps", type=int, default=20, help="repetitions per table cell (default 20)")
    ap.add_argument("--seed", type=int, default=1, help="the random seed (default 1)")
    ap.add_argument("--model", choices=["pl", "bt"], help="the rating model for every table (default: v1's)")
    ap.add_argument("--set", action="append", default=[], metavar="NAME=VALUE",
                    help="override a Params default (e.g. --set tau=0.0833 --set lam=1)")
    args = ap.parse_args(argv)
    if args.model:
        DEFAULTS["model"] = args.model
    for kv in args.set:
        k, _, v = kv.partition("=")
        if not hasattr(Params(), k) or not v:
            ap.error(f"--set {kv}: not NAME=VALUE with a Params name")
        DEFAULTS[k] = v if k == "model" else float(v)
    cmds = {"self-test": cmd_self_test, "tracking": cmd_tracking, "placement": cmd_placement, "season": cmd_season,
            "sweep": cmd_sweep, "models": cmd_models, "alpha": cmd_alpha, "levels": cmd_levels,
            "examples": cmd_examples}
    if args.what == "all":
        rc = cmd_self_test(args)
        print()
        for k in ("examples", "models", "tracking", "placement", "season", "sweep", "alpha", "levels"):
            cmds[k](args)
        return rc
    return cmds[args.what](args) or 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
