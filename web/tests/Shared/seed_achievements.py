#!/usr/bin/env python3
"""Round ACWEB: riders with achievements on the hub's fixture (hub_stub.py --fixture DIR), for the website's tests and
pictures, with the hub's own code for the steps, their XP and the rewards. Before the hub starts on it.

    seed_achievements.py DIR

Account 1061 is half way with a name of twelve wide letters, 1060 has everything, 1059 hides their stats; the others
stay as the fixture makes them.
"""
import json
import os
import sqlite3
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools", "online"))
from ssx3hub import achievement_list, achievement_store, achievements, levels      # noqa: E402

HALF, FULL, HIDDEN = 1061, 1060, 1059
DAY = 86400
T0 = 1796083200                         # (2026-12-01; the fixture's days)
# the half-way rider's events, as the hub sums them up, and their career's steps
AGG = {"events": 361, "podiums": 131, "points": 74250000, "jams": 31, "air": 2400000, "rail": 720000,
       "freeride": 7560000, "duel": 2, "with-friend": 12, "showoffs": 9, "people": 5, "drop-ft": 210000,
       "together": ["a", "b", "c"], "top": 3100, "best-score": 720000, "peak-race": 2, "ubers": 40, "snow": 2,
       "photo": 1, "won-races": ["a", "b", "c", "d", "e"], "scratch": ["a", "b", "c", "d", "e"], "monsters": 0x3FFF,
       "beat-gold": ["a", "b", "c", "d"], "cast": [0, 1, 2, 3, 4, 5, 6], "golds": {"zoe": 61},
       "freeride-at": {str(i): 200000 for i in range(12)}}
CAREER = {"first-chair": 1, "going-up": 2, "trophy-shelf": 2, "no-hard-feelings": 2, "long-way-down": 1,
          "pocketful-of-snow": 2, "dare-accepted": 2, "every-corner": 1, "fully-tuned": 1, "signature-moves": 2,
          "walk-in-closet": 1, "all-rounder": 2, "home-movies": 1, "tricky-tourist": 1}


def steps_half(db):
    c = achievements.Ctx(db, HALF, AGG)
    return [(a, s + 1) for a in achievement_list.ACH for s in range(
        CAREER[a] if a in CAREER else 0 if a in achievements.KEPT else achievements.progress(c, a)[0])]


def seed(db, aid, steps, agg, at):
    db.execute("DELETE FROM ach_steps WHERE account_id = ?", (aid,))
    for i, key in enumerate(steps):
        achievement_store.step_put(db, aid, key, at + i * 2 * 3600, seen=1)
    achievement_store.state_write(db, aid, agg, achievement_store.run_sig(db, aid), at)
    levels.level_write(db, aid, at)


def main():
    state = os.path.join(sys.argv[1], "state", "hub_state.json")
    db = sqlite3.connect(os.path.join(sys.argv[1], "state", "results.db"))
    db.row_factory = sqlite3.Row
    everything = [(a["id"], s + 1) for a in achievement_list.ACH.values() for s in range(len(a["steps"]))]
    with db:
        seed(db, HALF, steps_half(db), AGG, T0)
        seed(db, FULL, everything + [("last-chair", 1)], dict(AGG, events=5210), T0)
        seed(db, HIDDEN, steps_half(db)[:24], AGG, T0)
    db.close()
    with open(state, encoding="utf-8") as f:
        data = json.load(f)
    looks = {
        HALF: {"nameplate": "brushed-steel", "mark": "signature", "banner_id": "three-peaks",
               "shown": ["feet-off-the-board", "fully-tuned", "podium-regular"]},
        FULL: {"nameplate": "rope", "mark": "two-up", "banner_id": "snowfall", "frame": "last-chair",
               "trail": "prism", "card": "trail-map", "title": "perfectionist",
               "shown": ["last-chair", "field-guide", "whole-mountain"]},
        HIDDEN: {"hidden": True, "shown": ["fully-tuned"]},
    }
    for a in data["accounts"]:
        if a["id"] in looks:
            a["prefs"] = dict(a.get("prefs") or {}, **looks[a["id"]])
            a["name"] = {HALF: "WWWWMMMMWWWW", FULL: "Everything", HIDDEN: "Keeps_Quiet"}[a["id"]]
    with open(state, "w", encoding="utf-8") as f:
        json.dump(data, f)


if __name__ == "__main__":
    main()
