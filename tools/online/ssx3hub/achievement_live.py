"""Achievements earned in a ride, as its server counts them (round ACLIVE; docs/online/HUB.md 98)."""
import json
import re

from . import achievement_store, achievements, career_sessions, core, levels, records


# ---- how it works ----
# The race server writes a rider's `[feat]` line within a second of anything a step may hang on (pc/net/feats.cpp), else
# once a minute. The ride's own thread in the hub reads its log several times a second anyway; here the new lines are
# held against what the rider has, in memory. Only when a step is reached is the file written (achievement_store.
# live_bank) and the game told (news_ride): in that order, so nothing is shown that is not earned.
# A career's world has more: a copy of the career as it is now (`[feat] career`), written beside its commits when
# something a step may hang on has changed. It is never stored as the career.

LINE_RE = re.compile(r"\[feat\] (?:heat (\d+) )?slot (\d+)[: ]")
CAREER_RE = re.compile(r"\[feat\] career slot (\d) file (\S+)")


class Live:
    """A ride under way: ACCS by slot, RACE as achievements.live_facts' (None: a career's world)."""

    def __init__(self, run_key, accs, race):
        self.run_key, self.accs, self.race = run_key, list(accs), race
        self.rows, self.other, self.fresh = {}, [], set()
        self.base, self.banked = {}, {}         # slot -> (agg, steps); the facts in ach_live already
        self.at, self.rest = 0, b""             # (read: where in the log)
        rec = records.RECORDS
        self.on = rec is not None and not getattr(rec, "readonly", False)

    def read(self, path):
        """The log at PATH: its new whole lines taken, then the riders they are about looked at. Never raises."""
        if not self.on:
            return
        try:
            with open(path, "rb") as f:
                f.seek(self.at)
                data = f.read()
        except OSError:
            return
        self.at += len(data)
        *lines, self.rest = (self.rest + data).split(b"\n")
        for line in lines:
            self.line(line.decode("ascii", "replace"))
        self.look()

    def line(self, line):
        """One line of the server's log."""
        m = LINE_RE.search(line)
        if m:
            slot = int(m.group(2))
            if m.group(1):
                self.rows[(int(m.group(1)), slot)] = line    # (a heat's last line has its numbers so far)
            else:
                self.other.append(line)
            self.fresh.add(slot)
        elif "[net] server: slot" in line and levels.AWAY_RE.search(line):
            self.other.append(line)
        elif "[match] restart" in line:         # (the run starts again: what was earned stays, the rest is gone)
            self.rows, self.other, self.fresh = {}, [], set()

    def look(self):
        """The riders with new lines: what they have earned by now, stored, then told. Never raises."""
        fresh, self.fresh = self.fresh, set()
        for slot in sorted(fresh):
            if not self.on or slot >= len(self.accs):
                continue
            acc = self.accs[slot]
            try:
                self.rider(slot, acc)
            except Exception as e:              # (never stops a ride; its end counts it again)
                core.log(f"achievements: {self.run_key}: {type(e).__name__}: {e}")

    def rider(self, slot, acc):
        text = "\n".join(list(self.rows.values()) + self.other)
        feats = {h: v[slot] for h, v in achievements.feat_lines(text).items() if slot in v}
        if not feats:
            return
        end = max(f.get("ms", 0) for f in feats.values()) * 60 // 1000
        way = achievements.way_lines(text, end).get(slot)
        if way:
            feats[0] = way                      # (heat 0: where it rode, as the store keeps it)
        facts = achievements.live_facts(self.race, feats)
        if not facts:
            return
        rec = records.RECORDS
        if slot not in self.base:
            self.base[slot] = achievement_store.live_base(rec, acc.id)
        if not achievement_store.live_new(*self.base[slot], facts, self.banked.get(slot, [])):
            return
        new = achievement_store.live_bank(rec, self.run_key, acc.id, facts)
        del self.base[slot]                     # (read again: it has changed, here or behind this ride's back)
        if new:
            self.banked[slot] = facts
            if self.race is None:
                achievement_store.live_xp(self.run_key, acc.id)     # (a career's world has no results to show it)
            self.tell(acc, new)

    def career(self, slot, got):
        """Career file GOT (career_store's parsed one, checked), as SLOT's rider has it now. Never raises."""
        acc = self.accs[slot]
        try:
            new = self.on and achievement_store.career_live(records.RECORDS, acc.id, json.loads(got["summ"]),
                                                            got["records"])
            if new:
                self.tell(acc, new)
        except Exception as e:                  # (the next commit gives the same steps)
            core.log(f"achievements: {self.run_key}: {type(e).__name__}: {e}")

    def tell(self, acc, new):
        achievement_store.earned_log(acc.id, new, " in the ride")
        achievement_store.news_ride(acc, new)


def of_race(race):
    """A lobby's or Quick Match's event (races.Race)."""
    t = race.track
    return Live(race.run_key, race.humans, {
        "event": race.event, "location": int(t.get("location", 0)), "pack": int(t.get("pack", -1)),
        "engine": str(t.get("engine", "")), "board_why": race.board_why})


def of_segment(seg):
    """A career's part (career_sessions.CtmSegment): an event, or the world."""
    if seg.kind != "event":
        return Live(seg.run_key, [p.acc for p in seg.parts], None)
    return Live(seg.run_key, [p.acc for p in seg.parts], {
        "event": career_sessions.ctm_board_event(seg.event, seg.location), "location": seg.location, "pack": -1,
        "engine": "", "board_why": ""})
