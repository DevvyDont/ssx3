"""The achievements' list (achievements.json beside this file) and what is read straight from it: names, steps, signs,
rewards, the fixed lists. Imports nothing of the hub: levels reads it as it loads.
"""
import json
import os

with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "achievements.json"), encoding="utf-8") as _f:
    LIST = json.load(_f)
LISTS = LIST["lists"]
ACH = {a["id"]: a for a in LIST["achievements"]}
SPECIAL = {s["id"]: s for s in LIST["special"]}


def _rewards():
    """Every reward of the list, {(kind, id): name}."""
    out = {}
    for r in [r for a in LIST["achievements"] for s in a["steps"] for r in s.get("rewards", [])] \
            + [r for s in LIST["special"] for r in s.get("rewards", [])] + sum(LIST["bar_titles"].values(), []):
        out[(r["kind"], r["id"])] = r["name"]
    return out


REWARDS = _rewards()


def step_xp(aid, step):
    """What step STEP (1 on) of achievement AID pays."""
    return LIST["xp"][ACH[aid]["steps"][step - 1]["sign"]] if aid in ACH else 0
