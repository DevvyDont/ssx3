#!/usr/bin/env python3
"""The game's tables of the achievements and the rewards, made from the hub's list (ssx3hub/achievements.json, and
levels.py's titles, frames and banners by level): pc/hub/achievements.inc. Ids, names, goals and texts only.

    gen_achievements.py            writes the file
    gen_achievements.py --check    says whether the file agrees with the list (exit 1: run it again)

The hub's self-test (ssx3hub/tests/test_achievements.py) runs the check too.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from ssx3hub import achievement_list, levels        # noqa: E402

OUT = os.path.join(HERE, "..", "..", "pc", "hub", "achievements.inc")
GROUPS = ("mountain", "races", "tricks", "freeride", "others", "haul", "packs")
BARS = ("main", "tricky", "ssx")
SIGNS = ("green", "blue", "black", "double")
UNITS = {"cm": "Cm", "ms": "Ms", "cm/s": "Speed", "m": "M", "percent": "Percent", "": "None"}
SLOT_COLOURS = ("Blue", "Green", "Orange", "Pink", "Yellow", "Cyan")      # banners 0-5 (pc/net/colours)
KINDS = ("title", "trail", "nameplate", "mark", "banner", "frame", "card")
# one goal of several in a text: "10 minutes / 1 hour / 5 hours", "Peak 1 / Peak 2", "1 course / all 11 courses"
ONE = r"(?:all \d+ (?:courses|boards)|\d[\d,]*(?: (?:minutes|hours?|km|million|items|course))?|Peak \d|All Peaks|every item)"
GOALS = re.compile(rf"{ONE}(?: / {ONE})+")


def step_text(a, k):
    """Achievement A's sentence for its step K alone: the list's has every step's goal ("10 / 50 / 200")."""
    t, n = a["text"].replace("Peak 2 / 3", "Peak 2 / Peak 3"), len(a["steps"])

    def pick(m):
        parts = m.group(0).split(" / ")
        if len(parts) != n:
            raise SystemExit(f"{a['id']}: {len(parts)} goals in the text, {n} steps: {m.group(0)}")
        return parts[k]
    if n > 1:
        t, found = GOALS.subn(pick, t)
        if found != 1:
            raise SystemExit(f"{a['id']}: {found} lists of goals in the text: {a['text']}")
        m = re.search(r"(\d[\d,]*)\D*\(s\)", t)
        t = t.replace("(s)", "" if m and m.group(1) == "1" else "s")
        t = re.sub(r"\b1 different (\w+ )?(\w+?)s?\b", r"1 \1\2", t).replace(" 1 time.", " once.")
        t = re.sub(r"\b(\d+) of the \1 ", r"all \1 ", t)                          # 6 of the 6 rival events
        t = re.sub(r"\b(\d+) of ((?:the )?[\w ]+'s|its) \1 ", r"all \1 of \2 ", t)  # 8 of SSX 3's 8 race courses
    if " / " in t or "(s)" in t or len(t) > 139:
        raise SystemExit(f"{a['id']}: step {k + 1}'s text: {t}")
    return t


NOT_YET = ("season-tier", "champion")       # (the hub gives neither yet: HUB.md 96)


def later(a, k):
    """Whether step K of A can't be earned yet: its courses' times or its places are not in the lists."""
    at, lists = a["steps"][k]["at"], achievement_list.LISTS
    if a["id"] == "postcards":
        return len(lists.get("lookouts") or []) < at
    have = {"tricky-machine": "machine_tricky_s", "ssx-machine": "machine_ssx_s"}.get(a["id"])
    return bool(have) and sum(v is not None for v in lists[have].values()) < at


def q(s):
    if not s.isascii() or '"' in s or "\\" in s:
        raise SystemExit(f"not plain: {s}")
    return f'"{s}"'


def cap(s):
    return s[:1].upper() + s[1:]


def render():
    L = achievement_list.LIST
    steps, achs, rewards, seen = [], [], {k: [] for k in KINDS}, {}

    def reward(kind, rid, name, src, arg=0, step=0, earn="", late=False):
        if (kind, rid) in seen:                 # (Collector: a second way to it)
            return
        seen[(kind, rid)] = 1
        if len(rid) > 23 or len(name) > 31:
            raise SystemExit(f"too long: {kind} {rid}")
        rewards[kind].append(f"    {{kPcHubReward{cap(kind)}, {q(rid)}, {q(name)}, kPcHubFrom{src}, {arg}, {step}, "
                             f"{q(earn)}, {'true' if late else 'false'}}},")

    reward("frame", levels.FRAME_PLAIN, "Plain", "Level", 1)
    for lv, i, n in levels.LEVEL_TITLES:
        reward("title", i, n, "Level", lv)
    for lv, i, n in levels.FRAMES:
        reward("frame", i, n, "Level", lv)
    for i in range(6):
        reward("banner", str(i), SLOT_COLOURS[i], "Level", 1)
    for i, lv in enumerate(levels.BANNER_LEVELS):
        reward("banner", str(6 + i), f"Banner {6 + i}", "Level", lv)
    for n, a in enumerate(L["achievements"]):
        if len(a["steps"]) > 3 or len(a["id"]) > 31:
            raise SystemExit(f"{a['id']}: more than the game keeps")
        bar = f"kPcHubAchBar{cap(a['bar'])}" if a["bar"] else "-1"
        achs.append(f"    {{{q(a['id'])}, {q(a['name'])}, kPcHubAchGroup{cap(a['group'])}, {bar}, {len(steps)}, "
                    f"{len(a['steps'])}}},")
        for k, s in enumerate(a["steps"]):
            unit = UNITS.get(s["unit"], "Count")
            steps.append(f"    {{{s['at'] or 0}, kPcHubAchUnit{unit}, kPcHubSign{cap(s['sign'])}, "
                         f"{'true' if later(a, k) else 'false'}, {q(step_text(a, k))}}},")
            for r in s.get("rewards", []):
                reward(r["kind"], r["id"], r["name"], "Ach", n, k + 1, "", later(a, k))
    late = any(later(a, k) for a in L["achievements"] if a["bar"] == "main" for k in range(len(a["steps"])))
    special = []
    for i, s in enumerate(L["special"]):
        special.append(f"    {{{q(s['id'])}, {q(s['name'])}, {q(s['text'])}, "
                       f"{'true' if s['id'] in NOT_YET or late and s['id'] == 'last-chair' else 'false'}}},")
        for r in s.get("rewards", []):
            reward(r["kind"], r["id"], r["name"], "Special", i, 0, "", late)
        if s["id"] in levels.PLAY_TITLES:
            reward("title", s["id"], s["name"], "Special", i)
    packs_late = {b: any(later(a, k) for a in L["achievements"] if a["bar"] == b for k in range(len(a["steps"])))
                  for b in ("tricky", "ssx")}
    for b, text in (("tricky", "Every SSX Tricky achievement."), ("ssx", "Every SSX (2000) achievement."),
                    ("both", "Every Track Packs achievement.")):
        for r in L["bar_titles"][b]:
            reward(r["kind"], r["id"], r["name"], "Bar", 0, 0, text,
                   packs_late[b] if b != "both" else any(packs_late.values()))
    for i, n in levels.PLAY_TITLES.items():     # (the titles of before that nothing gives any more)
        reward("title", i, n, "Old")
    xp = ", ".join(str(L["xp"][s]) for s in SIGNS)
    rows = [r for k in KINDS for r in rewards[k]]
    return "\n".join([
        "// Generated by tools/online/gen_achievements.py from tools/online/ssx3hub/achievements.json and levels.py.",
        "// Do not edit: change the list and run it again (the hub's self-test compares them).", "",
        f"const int kAchSet = {L['set']};", f"const int kSignXp[4] = {{{xp}}};", "",
        "const PcHubAchStep kSteps[] = {", *steps, "};", "",
        "const PcHubAch kAchs[] = {", *achs, "};", "",
        "const PcHubAchSpecial kSpecials[] = {", *special, "};", "",
        "const PcHubReward kRewards[] = {", *rows, "};", ""])


def check():
    """"" when the game's file is what the list makes, else what is wrong with it."""
    try:
        with open(OUT, encoding="utf-8") as f:
            have = f.read()
    except OSError as e:
        return str(e)
    want = render()
    if have == want:
        return ""
    a, b = have.split("\n"), want.split("\n")
    at = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
    return f"line {at + 1} differs from the list"


def main():
    if sys.argv[1:] == ["--check"]:
        wrong = check()
        print(f"pc/hub/achievements.inc: {wrong or 'agrees with the list'} ({render().count('kPcHubReward')} rewards, "
              f"{len(achievement_list.ACH)} achievements)")
        return 1 if wrong else 0
    if sys.argv[1:]:
        print(__doc__)
        return 2
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(render())
    return 0


if __name__ == "__main__":
    sys.exit(main())
