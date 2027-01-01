#!/usr/bin/env python3
"""The game's and the website's tables of the achievements and the rewards, made from the hub's list
(ssx3hub/achievements.json, and levels.py's titles, frames and banners by level): pc/hub/achievements.inc and
web/src/Ssx3Web/Components/Site/AchievementList.g.cs. Ids, names, goals and texts only.

    gen_achievements.py            writes the files
    gen_achievements.py --check    says whether the files agree with the list (exit 1: run it again)

The hub's self-test (ssx3hub/tests/test_achievements.py) and the website's (AchievementTests.cs) run the check too.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from ssx3hub import achievement_list, levels        # noqa: E402

OUT = os.path.join(HERE, "..", "..", "pc", "hub", "achievements.inc")
WEB_OUT = os.path.join(HERE, "..", "..", "web", "src", "Ssx3Web", "Components", "Site", "AchievementList.g.cs")
GROUPS = ("mountain", "races", "tricks", "freeride", "others", "haul", "packs")
BARS = ("main", "tricky", "ssx")
SIGNS = ("green", "blue", "black", "double")
UNITS = {"cm": "Cm", "ms": "Ms", "cm/s": "Speed", "m": "M", "percent": "Percent", "": "None"}
SLOT_COLOURS = ("Blue", "Green", "Orange", "Pink", "Yellow", "Cyan")      # banners 0-5 (pc/net/colours)
KINDS = ("title", "trail", "nameplate", "mark", "banner", "frame", "card")
# one goal of several in a text: "10 minutes / 1 hour / 5 hours", "Peak 1 / Peak 2", "1 course / all 11 courses"
ONE = r"(?:all \d+ (?:courses|boards)|\d[\d,]*(?: (?:minutes|hours?|km|million|items|course))?|Peak \d|All Peaks|every item)"
GOALS = re.compile(rf"{ONE}(?: / {ONE})+")


def plain(a):
    """Achievement A's text with each goal of a list whole ("Peak 2 / 3" is "Peak 2 / Peak 3")."""
    return a["text"].replace("Peak 2 / 3", "Peak 2 / Peak 3")


def step_text(a, k):
    """Achievement A's sentence for its step K alone: the list's has every step's goal ("10 / 50 / 200")."""
    t, n = plain(a), len(a["steps"])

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


def render_web():
    """The website's file: the achievements with each step's goal in words, the special ones, the Track Packs' titles
    and the level frames' names."""
    L = achievement_list.LIST

    def rewards(rows):
        return "[" + ", ".join(f"new({q(r['kind'])}, {q(r['id'])}, {q(r['name'])})" for r in rows) + "]"

    def flag(v):
        return "true" if v else "false"
    achs, late = [], {b: False for b in BARS}
    for a in L["achievements"]:
        many = len(a["steps"]) > 1
        goals = GOALS.search(plain(a)).group(0).split(" / ") if many else [""]
        achs.append(f"        new({q(a['id'])}, {q(a['name'])}, {q(a['group'])}, {q(a['bar'] or '')},\n"
                    f"            {q(plain(a).replace('(s)', 's'))},\n            [")
        for k, s in enumerate(a["steps"]):
            if a["bar"]:
                late[a["bar"]] |= later(a, k)
            achs.append(f"                new({s['at'] or 0}, {q(s['unit'])}, {q(s['sign'])}, {flag(later(a, k))}, "
                        f"{q(goals[k])},\n                    {q(step_text(a, k))},\n"
                        f"                    {rewards(s.get('rewards', []))}),")
        achs.append("            ]),")
    special = []
    for s in L["special"]:
        rows = s.get("rewards", []) + ([{"kind": "title", "id": s["id"], "name": s["name"]}]
                                       if s["id"] in levels.PLAY_TITLES else [])
        special.append(f"        new({q(s['id'])}, {q(s['name'])}, {q(s['text'])}, "
                       f"{flag(s['id'] in NOT_YET or s['id'] == 'last-chair' and late['main'])},\n"
                       f"            {rewards(rows)}),")
    both = late["tricky"] or late["ssx"]
    bars = [f"        new({q(b)}, {q(n)}, {q(t)}, {flag(v)}, {rewards(L['bar_titles'][b])})," for b, n, t, v in (
        ("tricky", "SSX Tricky", "Every SSX Tricky achievement.", late["tricky"]),
        ("ssx", "SSX (2000)", "Every SSX (2000) achievement.", late["ssx"]),
        ("both", "Track Packs", "Every Track Packs achievement.", both))]
    frames = [(levels.FRAME_PLAIN, "Plain")] + [f[1:] for f in levels.FRAMES]
    frames = ", ".join(f"({q(i)}, {q(n)})" for i, n in frames)
    xp = ", ".join(f"[{q(s)}] = {L['xp'][s]}" for s in SIGNS)
    return "\n".join([
        "// <auto-generated>",
        "// Generated by tools/online/gen_achievements.py from tools/online/ssx3hub/achievements.json and levels.py.",
        "// Do not edit: change the list and run it again (the website's tests compare them).",
        "// </auto-generated>", "#nullable enable", "namespace Ssx3Web.Components.Site;", "",
        "public static partial class AchievementList", "{",
        f"    public const int Set = {L['set']};", "",
        f"    public static readonly IReadOnlyDictionary<string, int> SignXp = new Dictionary<string, int> {{ {xp} }};", "",
        "    public static readonly IReadOnlyList<Achievement> All =", "    [", *achs, "    ];", "",
        "    public static readonly IReadOnlyList<SpecialAchievement> Special =", "    [", *special, "    ];", "",
        "    public static readonly IReadOnlyList<PackBar> Packs =", "    [", *bars, "    ];", "",
        "    public static readonly IReadOnlyList<(string Id, string Name)> LevelFrames =", f"        [{frames}];",
        "}", ""])


def files():
    """(name, path, text) of each file made. The website's only where its folder is (not on a server)."""
    out = [("pc/hub/achievements.inc", OUT, render())]
    if os.path.isdir(os.path.dirname(WEB_OUT)):
        out.append(("web's AchievementList.g.cs", WEB_OUT, render_web()))
    return out


def check():
    """"" when the files are what the list makes, else what is wrong with one."""
    for name, path, want in files():
        try:
            with open(path, encoding="utf-8") as f:
                have = f.read()
        except OSError as e:
            return str(e)
        if have != want:
            a, b = have.split("\n"), want.split("\n")
            at = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
            return f"{name}: line {at + 1} differs from the list"
    return ""


def main():
    if sys.argv[1:] == ["--check"]:
        wrong = check()
        print(f"{wrong or ', '.join(n for n, _, _ in files()) + ': agree with the list'} "
              f"({render().count('kPcHubReward')} rewards, {len(achievement_list.ACH)} achievements)")
        return 1 if wrong else 0
    if sys.argv[1:]:
        print(__doc__)
        return 2
    for _, path, text in files():
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
