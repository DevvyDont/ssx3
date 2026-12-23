"""Made-up data for tests: --fixture's records, state and careers for the website's tests, and --fixture-packs' Track
Packs. The self-tests use some of it too.
"""
import hashlib
import json
import os
import random
import shutil
import struct
import sys
import tempfile
import time
import types

from . import (
    accounts, career, career_boards, career_store, core, courses, levels, lobbies, races, ranked_queue, ranked_rating,
    records, replays, signin, trackpacks)


# ---- round TO: the Track Packs' made-up pack set (the self-test's, --fixture-packs') and the self-test ------------

def packs_fixture_set(root, second=False, keep=False):
    """A made-up pack set at ROOT (ROOT/{ssx,tricky}/manifest.json and DATA/WORLDS/ files of a few made-up bytes: no
    game data), shaped as tools/tracks/convert_pack.py writes one: SSX (2000)'s Snow Dream (Race, Slopestyle, Free
    Ride) and Untracked (round BC1: a backcountry course: its manifest's freestyle, rival and freeride); SSX Tricky's
    Garibaldi (all three), Snowdream (no freestyle world: Race and Free Ride), Untracked (as SSX (2000)'s) and Trick
    Tutorial (round BC1: a Big Air course: its manifest's bigair and freeride). SECOND: Garibaldi as another
    conversion (its content hash differs). KEEP (round AK): Garibaldi as a third conversion that keeps the second's
    boards (the manifest's `board`: it changed only what is drawn). @return ROOT"""
    tracks = {"ssx": [("OG_SNOW", "Snow Dream", 2, 8845, "RSF"), ("OG_UNTRACK", "Untracked", 9, 66000, "RSF")],
              "tricky": [("TRK_GARI", "Garibaldi", 1, 12000, "RSF"), ("TRK_SNOW", "Snowdream", 2, 0, "RF"),
                         ("TRK_UNTRACK", "Untracked", 9, 0, "RSF"), ("TRK_TRICK", "Trick Tutorial", 11, 0, "RSF")]}
    kinds_modes = {"backcountry": ["freestyle", "rival", "freeride"], "bigair": ["bigair", "freeride"]}
    names = {"R": "race", "S": "freestyle", "F": "freeride"}
    for game, rows in tracks.items():
        worlds = os.path.join(root, game, "DATA", "WORLDS")
        os.makedirs(worlds, exist_ok=True)
        for f in os.listdir(worlds):
            os.remove(os.path.join(worlds, f))
        out = {}
        for engine, title, order, clock, kinds in rows:
            nth = ("third" if keep else "second") if second and engine == "TRK_GARI" else "first"
            label = f"{engine} {nth} conversion"
            files = {f"{engine}.JSON": json.dumps({"engine": engine, "title": title, "order": order}).encode()}
            files.update({f"{engine}_{k}.BIG": f"made-up {names[k]} world of {label}".encode() for k in kinds})
            for n, data in files.items():
                with open(os.path.join(worlds, n), "wb") as f:
                    f.write(data)
            out[engine] = {"title": title,
                           "modes": kinds_modes.get(courses.pack_type(engine), [names[k] for k in kinds]),
                           "order": order, "clock": clock,
                           "hash": hashlib.blake2b(label.encode(), digest_size=32).hexdigest(),
                           "files": {n: hashlib.blake2b(d, digest_size=32).hexdigest()
                                     for n, d in sorted(files.items())}}
            if nth == "third":
                out[engine]["board"] = hashlib.blake2b(f"{engine} second conversion".encode(),
                                                       digest_size=32).hexdigest()
        with open(os.path.join(root, game, "manifest.json"), "w", newline="\n") as f:
            json.dump({"format": 1, "pack": game, "converter": "0" * 64, "serial": "", "tracks": out, "missing": []},
                      f, indent=1, sort_keys=True)
    return root


# ---- round LB2: the website's test data (--fixture DIR; WEB.md 3.5 H6) and the internal API's self-test ----

FIXTURE_T0 = 1796126400                 # 2026-12-01T12:00:00Z: the fixture's clock starts here
FIXTURE_EXPIRES = 2082758400            # 2036-01-01T00:00:00Z: its sign-ins' end (past any test's date)
FIXTURE_BUILD = "0.6.0-alpha+f1x7u4e0"
FIXTURE_NEXT_BUILD = "0.6.1-alpha+f1x7u4e1"    # round RP2: the release check's verdicts on the next release
FIXTURE_COOLDOWN = 4000000000           # --name-cooldown for tests of the renamed rider's cooldown (127 years)


def replay_fixture_log(path, race, ticks):
    """Round RP2: a made-up input log (version 1, the fixture's build; its header and sum as pc/net/inputlog.cpp
    writes them) for RACE, the same bytes each run; a Track Packs race's descriptor carries its course's hash."""
    hum = len(race.humans)
    tr = race.track or {}
    desc = (f"ssx3race 1\nrun {race.run_key}\nslots {hum}\n"
            + (f"track pack{tr.get('pack')} {tr.get('engine')} race {tr.get('hash')}\n" if tr.get("hash") else "")
            ).encode()
    frames = bytes((race.id * 7 + k) & 0xFF for k in range(64 * hum))
    hashes = b"".join(records.fnv64(f"{race.run_key} {k}".encode()).to_bytes(8, "little")
                      for k in range(ticks // 30 // 60))
    bid = 0x811C9DC5                            # (FNV-1a 32 of the build: pc/net's build id)
    for b in FIXTURE_BUILD.encode():
        bid = ((bid ^ b) * 0x01000193) & 0xFFFFFFFF
    head = (f"ssx3inputlog 1\nbuild {FIXTURE_BUILD}\nbuild_id {bid:08x}\ndata 2cec1430\n"
            f"tables 0\nepoch {records.RECORDS.epoch}\nslots {hum}\nticks {ticks}\nheats 1 0\nend -1 -1\nfinish 0\n"
            f"hash_every 30\nhashes {len(hashes) // 8}\ndesc {len(desc)}\nframes {len(frames)}\n"
            f"sum {records.fnv64(desc + frames + hashes):016x}\n.\n")
    with open(path, "wb") as f:
        f.write(head.encode() + desc + frames + hashes)


def records_fixture(out, announce=False):
    """--fixture DIR (round LB2; WEB.md 3.5 H6): the website's test data, made through the hub's own code paths
    (Race.records_start / record_heats / finish on made-up server logs, Records.moderate, the admin verbs) on a fixed
    clock with fixed ids, so two runs give the same data and the same ETags: DIR/state/hub_state.json, DIR/state/
    results.db, DIR/crash/. No game data. HUB.md 40.7 lists what it holds; a hub on it: --state
    DIR/state/hub_state.json --crash-dir DIR/crash. @return 0"""
    import io
    out = os.path.abspath(out)
    sd, cd = os.path.join(out, "state"), os.path.join(out, "crash")
    for d in ("replays", "replays-saved"):     # round RP2: the replays' files (state/replays/: a hub's default)
        shutil.rmtree(os.path.join(sd, d), ignore_errors=True)
    os.makedirs(sd, exist_ok=True)
    os.makedirs(cd, mode=0o700, exist_ok=True)
    for f in ("hub_state.json", "results.db", "results.db-wal", "results.db-shm"):
        if os.path.exists(os.path.join(sd, f)):
            os.remove(os.path.join(sd, f))
    for f in os.listdir(cd):
        if f.endswith(".txt"):
            os.remove(os.path.join(cd, f))
    tmp = tempfile.mkdtemp(prefix="ssx3_fixture_")
    clock = [float(FIXTURE_T0)]
    keep = {k: getattr(core.ARGS, k) for k in ("state", "alpha", "test_force_event", "builds", "data", "replays",
                                               "replays_cap")}
    real_time, real_out, real_rm, real_rng = time.time, sys.stdout, ranked_rating.RM, replays.REPLAY_RNG
    core.ARGS.replays, core.ARGS.replays_cap = None, 2048.0
    replays.REPLAY_RNG = random.Random(20261217)  # (round RP2: the same replay codes each run)
    time.time = lambda: clock[0]
    sys.stdout = io.StringIO()
    core.S, ranked_rating.RM = core.State(), ranked_rating.RankedMem()  # (round R4: the fixture's ranked matches read
                                                                        # and fill their own RM)
    core.ARGS.state, core.ARGS.alpha, core.ARGS.test_force_event, core.ARGS.builds, core.ARGS.data = (os.path.join(sd,
                                                                                                                   "hub_state.json"),
                                                                                                       False, None, "",
                                                                                                      "")
    try:
        def rider(name, devices=1):
            a = accounts.Account(core.S.next_id, name, "discord")
            core.S.next_id += 1
            a.discord_id, a.discord_name, a.invite = str(100000000000000000 + a.id), f"fixture_{a.id}", "fixture"
            a.created, a.name_changed = clock[0], 0.0    # (named before the cooldown: free to rename)
            a.riders = [(a.id + k) % 10 for k in range(6)]     # (each its own first pick: varied characters)
            core.S.accounts[a.id] = a
            core.S.identities[signin.digest("discord:" + a.discord_id)] = a
            core.S.invites[signin.digest(f"FIXTURE-{a.id}")] = {"note": "fixture", "created": clock[0], "used_by": a.id,
                                                                "used_at": clock[0], "discord": ""}
            for k in range(devices):
                fam = signin.Family(a, "Discord", f"fx{a.id}{'abc'[k]}")
                fam.current, fam.expires = signin.digest("fixture refresh " + fam.id), float(FIXTURE_EXPIRES)
                fam.created = fam.used = clock[0] + 60 * k
                core.S.families[fam.id] = fam
                core.S.refresh[fam.current] = fam
            clock[0] += 60
            return a

        def ride(humans, loc, rows, mode=0, rules=None, text="", minutes=4, track=None, ranked=""):
            """One race through the hub's code: ROWS (slot, place, ticks or points, finished; humans first, then AI
            riders); TEXT: more server lines (a match's heats). The characters: the hub's own picks (Race.chars,
            Race.ai_chars), as a race server's log says them. TRACK (round TO): a Track Packs track instead. RANKED
            (round R4): a Quick Match's ladder (no lobby: Quick Match's rules). Round UR: every race of 2 or more
            humans is rated at its end as live (a lobby's through the guard)."""
            lobby = None if ranked else types.SimpleNamespace(code="FIXTUR", host=humans[0],
                                                              settings={"empty_slots": 0})
            r = races.Race(humans, track or {"pack": -1, "location": loc, "engine": "",
                                             "title": records.COURSE_TITLES[loc],
                                             "mode": mode}, lobby, rules)
            r.seed = 2 * r.id + 1                # (fixed: the AI riders' characters the same each time)
            r.ai_chars = lobbies.assign_ai(r.chars, r.ai, r.seed)
            r.run_key = f"race{r.id}_{r.port}_" + time.strftime("%Y%m%d-%H%M%S", time.gmtime(clock[0]))
            r.dir = os.path.join(tmp, r.run_key)
            os.makedirs(r.dir)
            r.log_path = os.path.join(r.dir, "server.log")
            log_text = f"[build] ALPHA 0.6.0 (f1x7u4e0), build id {FIXTURE_BUILD}\n" + text
            if not text:
                log_text += "".join(f"[net] server: slot {s} crossed the finish line at race tick {v} (the player "
                                    f"driving; the bot drove 0 ticks)\n" for s, _, v, fin in rows
                                    if fin and s < len(humans))
            log_text += ("[race] race 1 standings (rider: place, final score): " + "; ".join(
                f"{s}: place {p}, score {v}{'' if fin else ' (did not finish)'}" for s, p, v, fin in rows) + "\n"
                + "[race] race 1 characters (rider: character): " + "; ".join(
                    f"{s}: {c}" for s, c in enumerate(r.chars + r.ai_chars)
                    if any(x[0] == s for x in rows)) + "\n")
            with open(r.log_path, "w") as f:
                f.write(log_text)
            r.proc = None
            for a in humans:
                a.race = r
            r.records_start()
            clock[0] += minutes * 60
            r.record_heats()
            r.finish()
            if r.replay:                        # round RP2: the race server's input log at its exit (made up)
                replay_fixture_log(os.path.join(r.dir, races.INPUTLOG_NAME), r, minutes * 60 * 60)
                r.keep_replay()
            for a in humans:
                a.race = None
            clock[0] += 120
            return r

        zephyr = rider("Zephyr", devices=2)
        kestrel, nimbus, glacier = rider("Kestrel"), rider("Nimbus"), rider("Glacier")
        hail, gone, twelve = rider("Hailstorm"), rider("Gone_Rider"), rider("Twelve_Chars")
        slopes = [rider(f"Slope{i:02d}") for i in range(1, 55)]
        # the epoch "preview" (ended): Snow Jam (2 humans, 4 AI: one AI a DNF), Metro-City
        records.RECORDS = records.Records(os.path.join(sd, "results.db"), "preview", "Preview")
        ranked_queue.ranked_mem_load()          # (round UR: the open season, as the hub's start loads it)
        ride([zephyr, glacier], 0, [(0, 1, 7010, 1), (1, 2, 7100, 1), (2, 3, 7200, 1), (3, 4, 7260, 1),
                                    (4, 5, 7300, 1), (5, 6, 0, 0)])
        ride([kestrel, nimbus], 1, [(1, 1, 8000, 1), (0, 2, 8100, 1), (2, 3, 8200, 1), (3, 4, 8300, 1),
                                    (4, 5, 8400, 1), (5, 6, 8500, 1)])
        clock[0] = FIXTURE_T0 + 86400.0
        records.RECORDS.db.close()
        records.RECORDS = records.Records(os.path.join(sd, "results.db"), "alpha", "Alpha")  # (the preview ends)
        ranked_queue.ranked_mem_load()
        # the epoch "alpha": Snow Jam of 6 humans (Twelve_Chars a DNF), then 54 riders in 9 races (more than 50
        # rows; Slope20 and Slope21 tie), Metro-City (Zephyr and Kestrel tie at #1), a 2-heat Big Air Jam, and a
        # Snow Jam of 3 humans and 3 AI (an AI a DNF)
        ride([zephyr, kestrel, glacier, hail, gone, twelve], 0, [(0, 1, 6950, 1), (1, 2, 7000, 1), (2, 3, 7050, 1),
                                                               (3, 4, 7100, 1), (4, 5, 7150, 1), (5, 6, 0, 0)])
        for k in range(9):
            group = slopes[6 * k:6 * k + 6]
            ticks = [7200 + 5 * (6 * k + j + 1) - (5 if 6 * k + j + 1 == 21 else 0) for j in range(6)]
            ride(group, 0, [(j, j + 1, ticks[j], 1) for j in range(6)])
        ride([zephyr, kestrel, nimbus], 1, [(0, 1, 6900, 1), (1, 2, 6900, 1), (2, 3, 7000, 1), (3, 4, 7100, 1),
                                            (4, 5, 7200, 1), (5, 6, 7300, 1)])
        jam = ("[net] server: slot 0 crossed the finish line at race tick 1200 (the player driving; the bot drove 0 "
               "ticks)\n[net] server: slot 1 crossed the finish line at race tick 1300 (the player driving; the bot "
               "drove 0 ticks)\n[net] server: slot 2 crossed the finish line at race tick 1400 (the player driving; "
               "the bot drove 0 ticks)\n[match] heat 1 of 2 over at race tick 1434: 0: place 2, score 30000, dnf 0; "
               "1: place 1, score 41000, dnf 0; 2: place 3, score 20000, dnf 0\n[net] server: slot 0 crossed the "
               "finish line at race tick 3000 (the player driving; the bot drove 0 ticks)\n[net] server: slot 1 "
               "crossed the finish line at race tick 3100 (the bot driving; the bot drove 900 ticks)\n[match] heat 2 "
               "of 2 over at race tick 3434: 0: place 2, score 35000, dnf 0; 1: place 1, score 90000, dnf 0; 2: "
               "place 3, score 0, dnf 1\n[race] race 1 format jam: event bigair, location 8, outcome win, winner 1; "
               "0: score 35000, dnf 0, auto 0, bot_ticks 0, spells 0, place 2, checkpoints 0, clock_ext 0; 1: score "
               "90000, dnf 0, auto 1, bot_ticks 900, spells 1, place 1, checkpoints 0, clock_ext 0; 2: score 0, dnf "
               "1, auto 0, bot_ticks 0, spells 0, place 3, checkpoints 0, clock_ext 0\n")
        ride([zephyr, kestrel, twelve], 8, [(1, 1, 131000, 1), (0, 2, 65000, 1), (2, 3, 20000, 1)], mode=2,
             rules={"format": "jam", "heats": 2}, text=jam, minutes=8)
        ride([kestrel, gone, hail], 0, [(0, 1, 6990, 1), (3, 2, 7050, 1), (1, 3, 7080, 1), (2, 4, 7120, 1),
                                        (4, 5, 7400, 1), (5, 6, 0, 0)])
        # what happened since: a rename, a deletion, a ban; a removed run, and a run removed and restored
        accounts.name_take(glacier, "Avalanche")
        accounts.account_delete(gone)
        accounts.account_ban(hail, "fixture: a ban")
        clock[0] += 600
        with records.RECORDS.mu:
            r54, r53 = (records.RECORDS.db.execute(
                "SELECT id FROM runs WHERE board = 'race-ara1' AND epoch = 'alpha' AND "
                "account_id = ?", (s.id,)).fetchone()[0] for s in (slopes[53], slopes[52]))
        records.RECORDS.moderate("remove", "ops", "fixture: a removed run", run_id=r54)
        clock[0] += 60
        records.RECORDS.moderate("remove", str(zephyr.id), "fixture: removed, then restored", run_id=r53)
        clock[0] += 60
        records.RECORDS.moderate("restore", str(zephyr.id), "fixture: restored", run_id=r53)
        # round R4 (RANKED.md 8's R4 row): ranked for the website: Slope01-03 in six rated Race matches (3 humans, 3
        # AI; each placed at the fifth: a ladder of 3, "ranks among 3 riders") on Ruthless Ridge, Intimidator and
        # Gravitude, and Slope01 and Slope02 in two rated Showoff matches on Launch Time (Big Air; both in placement,
        # 2 of 5), dated on the alpha's first afternoon between its other races (the newest race stays the Snow Jam
        # above). Round UR: Quick Matches now; every other race of 2 or more humans above is rated too (lobbies).
        ranked_queue.ranked_mem_load()
        later, clock[0] = clock[0], FIXTURE_T0 + 86400.0 + 900
        trio = slopes[:3]
        for loc, order in ((2, (0, 1, 2)), (3, (1, 0, 2)), (4, (0, 2, 1)), (2, (0, 1, 2)), (3, (2, 0, 1)),
                           (4, (1, 2, 0))):
            place = {s: k + 1 for k, s in enumerate(order)}
            ride(trio, loc, [(s, place[s], 9000 + 120 * place[s] + 7 * s, 1) for s in range(3)]
                 + [(s, s + 1, 9500 + 90 * s, 1) for s in range(3, 6)], ranked="race")
        for pts in ((52000, 47000), (38000, 61000)):
            fin = "".join(f"[net] server: slot {s} crossed the finish line at race tick {1500 + 10 * s} (the player "
                          f"driving; the bot drove 0 ticks)\n" for s in range(2))
            win = 0 if pts[0] > pts[1] else 1
            fin += f"[race] race 1 format showoff: event bigair, location 9, outcome win, winner {win}; " + "; ".join(
                f"{s}: score {v}, dnf 0, auto 0, bot_ticks 0, spells 0, place {1 if s == win else 2}, checkpoints 0, "
                f"clock_ext 0" for s, v in enumerate(pts)) + "\n"
            ride(trio[:2], 9, [(s, 1 if s == win else 2, v, 1) for s, v in enumerate(pts)], mode=2,
                 rules={"format": "showoff"}, text=fin, minutes=6, ranked="showoff")
        clock[0] = later
        for season in ("preview", "alpha"):     # round UR: the ratings as the time order gives them (the Quick
            ranked_rating.ranked_replay(records.RECORDS, season, say=lambda line: None)  # Matches above are dated
                                                                                         # between the lobbies)
        if getattr(core.ARGS, "fixture_packs", False):  # round TO (HUB.md 47.8): opt-in, the default data unchanged
            pk = os.path.join(out, "packs")
            packs_fixture_set(pk)
            trackpacks.packs_load(pk)

            def pack_track(pack, engine, mode):
                return trackpacks.pack_track_clean({"pack": pack, "engine": engine, "mode": mode, "title": "",
                                                    "location": 22})
            # Garibaldi (SSX Tricky) Race, 2 humans and 2 AI; Snow Dream (SSX (2000)) Slopestyle: a Jam of 3, a
            # Showoff (its runs on the Jam board, tagged)
            ride([zephyr, kestrel], 22, [(0, 1, 9000, 1), (1, 2, 9400, 1), (2, 3, 9500, 1), (3, 4, 0, 0)],
                 rules={"ai": True}, track=pack_track(1, "TRK_GARI", 0))
            for humans, fmt, pts in (([nimbus, zephyr, twelve], "jam", (52000, 48000, 0)),
                                     ([kestrel, nimbus], "showoff", (61000, 30000))):
                fin = "".join(f"[net] server: slot {s} crossed the finish line at race tick {1500 + 10 * s} (the "
                              f"player driving; the bot drove 0 ticks)\n" for s in range(len(humans)) if pts[s])
                fin += f"[race] race 1 format {fmt}: event slopestyle, location 22, outcome win, winner 0; " + \
                    "; ".join(f"{s}: score {v}, dnf {0 if v else 1}, auto 0, bot_ticks 0, spells 0, place {s + 1}, "
                              f"checkpoints 0, clock_ext 0" for s, v in enumerate(pts)) + "\n"
                ride(humans, 22, [(s, s + 1, v, 1 if v else 0) for s, v in enumerate(pts)],
                     rules={"format": fmt}, text=fin, minutes=6, track=pack_track(0, "OG_SNOW", 1))
            # another conversion of Garibaldi: its first boards stay (current false); a race on the new one
            packs_fixture_set(pk, second=True)
            trackpacks.packs_load(pk)
            ride([glacier, kestrel], 22, [(0, 1, 8900, 1), (1, 2, 9100, 1)], rules={"ai": False},
                 track=pack_track(1, "TRK_GARI", 0))
        # round RP2 (REPLAYS.md 8): every race above has a replay; Zephyr saves the alpha's first Snow Jam's (and the
        # release check found it plays on 0.6.1), the 2-heat Big Air Jam's is removed by a moderator, the Metro-City
        # tie's changed on 0.6.1 at race tick 1234; none expires (FIXTURE_EXPIRES: past any test's date)
        with records.RECORDS.mu, records.RECORDS.tx():
            records.RECORDS.db.execute("UPDATE replays SET expires_at = ?", (float(FIXTURE_EXPIRES),))
        by_run = {}
        with records.RECORDS.mu:
            for row in records.RECORDS.db.execute("SELECT r.code, x.location, x.humans FROM replays r JOIN races x ON "
                                                  "x.run_key = r.run_key WHERE x.epoch = 'alpha' ORDER BY x.started_at, "
                                                  "r.run_key"):
                by_run.setdefault((row["location"], row["humans"]), []).append(row["code"])
        snow, metro, jam2 = by_run[(0, 6)][0], by_run[(1, 3)][0], by_run[(8, 3)][0]
        clock[0] += 60
        replays.replay_save(zephyr, snow, True)
        replays.replay_checked(FIXTURE_NEXT_BUILD, snow, "plays")
        replays.replay_checked(FIXTURE_NEXT_BUILD, metro, "changed", 1234, "the state hash of race tick 1234 differs")
        clock[0] += 60
        replays.replay_moderate("remove", jam2, "ops", "fixture: a removed replay")
        # round R1: the website's profile prefs imported (RANKED.md 6.5), Nimbus hidden (its stats null to others)
        core.S.prefs_imported_at = clock[0]
        nimbus.prefs = dict(levels.PREFS_DEFAULT, hidden=True)
        # an unused invite, a Discord id banned before it had an account, a made-up crash report
        core.S.invites[signin.digest("FIXTURE-UNUSED")] = {"note": "fixture-unused", "created": clock[0], "used_by": 0,
                                                           "used_at": 0.0, "discord": ""}
        core.S.bans["100000000000009999"] = "fixture: a banned Discord id"
        name = "20261202-130000_acc%d_1" % zephyr.id
        with open(os.path.join(cd, name + ".txt"), "w", newline="\n") as f:
            f.write(f"crash report: account {zephyr.id} (Zephyr), kind crash, build {FIXTURE_BUILD}, data 2cec1430, "
                    "received 2026-12-02 13:00:00\n\nA made-up crash text for the website's tests.\n"
                    "  at FixtureFunction (fixture.cpp:1)\n")
        os.chmod(os.path.join(cd, name + ".txt"), 0o600)
        os.utime(os.path.join(cd, name + ".txt"), (FIXTURE_T0 + 90000.0, FIXTURE_T0 + 90000.0))
        if core.ARGS.ctm:                       # round K8: the career boards' data (HUB.md 77)
            ctm_fixture([zephyr, kestrel], tmp, clock)
        accounts.save_state()
        with records.RECORDS.mu:
            records.RECORDS.db.execute("PRAGMA wal_checkpoint(TRUNCATE)")
        records.RECORDS.db.close()
    finally:
        time.time, sys.stdout, ranked_rating.RM, replays.REPLAY_RNG = real_time, real_out, real_rm, real_rng
        for k, v in keep.items():
            setattr(core.ARGS, k, v)
        records.RECORDS = career.CTM = None     # (round K8: the career boards' store with --ctm)
        career_boards.ctm_records_off()
        core.S = core.State()
        shutil.rmtree(tmp, ignore_errors=True)
    if announce:
        with open(os.path.join(sd, "hub_state.json")) as f:
            n = len(json.load(f)["accounts"])
        print(f"fixture: {out}: state/hub_state.json ({n} accounts), state/results.db, crash/ (HUB.md 40.7)")
    return 0


def ctm_made_up_records(medals=(), flakes=0, missions=0, money=0, character=4):
    """Round K8's tests and fixture: made-up career records (never the game's): CHARACTER (4: Zoe) with MEDALS
    [(score type, medal 0-3)], FLAKES collectibles at location 0, MISSIONS Big Challenges done, MONEY; every character
    with attribute points 5-35, gear 7 owned and worn. @return the records' bytes"""
    CR = career_store.career_rec()
    r = bytearray(CR.CAREER)
    for c in range(10):
        b = c * CR.RECORD
        r[b + 0xBDF:b + 0xBE6] = bytes([5, 10, 15, 20, 25, 30, 35])
        for i in range(CR.SCORE_TYPES):
            struct.pack_into("<bbHI", r, b + 0xAD0 + 8 * i, 0, -1, 0, 0)
        struct.pack_into("<i", r, b + 0x28C, 1)
        struct.pack_into("<hH", r, b + 0x290, 7, 6)
    b = character * CR.RECORD
    for i, m in medals:
        struct.pack_into("<bbHI", r, b + 0xAD0 + 8 * i, 1, m, 1, 100)
    struct.pack_into("<b", r, b + 0x004, flakes)
    for m in range(missions):
        struct.pack_into("<I", r, b + 0x118 + 4 * m, 8)
    struct.pack_into("<iI", r, b + 0xAC4, money, money)
    return CR.share(bytes(r), character)        # (round K18: one career for the account)


def ctm_fixture(accs, tmp, clock):
    """--fixture DIR --ctm (round K8; HUB.md 77): the website's career test data on the fixture's records file, through
    the hub's own paths on made-up records (never the game's): ACCS[0]'s and ACCS[1]'s online careers (the progress
    boards: medal points 9 and 3, collectibles, Big Challenges, completion from made-up totals), ACCS[0]'s career
    event at Snow Jam (two heats; heat 1 a run on race-ara1 tagged solo) and the medals it has won with two riders
    (round K19). CLOCK: the fixture's."""
    why = career.ctm_setup_store(records.RECORDS)
    if why:
        raise RuntimeError(why)
    career.CTM.store.meta_set("career_totals", {"peaks": [0] * 6 + [1] * 6 + [2] * 5 + [-1] * 5,
                                                "collectibles": [10] * 22, "big_challenges": [4] * 22})
    CR = career_store.career_rec()
    a, b = accs[0], accs[1]
    career.CTM.store.create(b.id, CR.build(ctm_made_up_records(medals=[(12, 1), (13, 0), (14, 2)], flakes=6,
                                                               missions=3)),
                            records.RECORDS.epoch)
    clock[0] += 60
    car0 = CR.build(ctm_made_up_records())
    h0 = CR.parse(car0)["hash"].hex()
    career.CTM.store.create(a.id, car0, records.RECORDS.epoch)
    clock[0] += 60
    d = os.path.join(tmp, "ctm1_02_event0_37490_20261202-140000")
    os.makedirs(d, exist_ok=True)
    riders = lambda me, t0: "; ".join([f"0: c4 p{me} t{t0}"] + [f"{s}: c{s} p{s + (s >= me)} t{12000 + 100 * s}"  # noqa
                                                                for s in range(1, 6)])
    with open(os.path.join(d, "server.log"), "w") as f:
        f.write(f"[build] ALPHA 0.6.0 (f1x7u4e0), build id {FIXTURE_BUILD}\n"
                "[net] server: slot 0 crossed the finish line at race tick 12950 (the player driving; the bot drove 0 "
                "ticks)\n[ctm] event heat 1 (segment heat 1) over at race tick 12951: place 2, time 12050; next heat "
                f"2; another heat; riders {riders(2, 12050)}\n"
                "[ctm] event heat 2 (segment heat 2) over at race tick 25901: place 6, time 0; next heat 3; another "
                f"heat; riders {riders(6, 0)}\n"
                "[ctm] event over: a quit in heat 3 of the segment (the event not decided); medal no medal, cash $0\n")
    car1 = CR.build(ctm_made_up_records(medals=[(12, 1)], money=500), b"", 2, 1, 25950, 0, 4, bytes.fromhex(h0), 1)
    seg = types.SimpleNamespace(kind="event", sess=types.SimpleNamespace(id=1, acc=a), number=2, location=0,
                                character=4, run_key=os.path.basename(d), wire_id=1002, dir=d,
                                log_path=os.path.join(d, "server.log"), result="a quit in heat 3 of the segment (the "
                                "event not decided); medal no medal, cash $0", stored=[{"kind": "segment"}],
                                start_hash=h0, last_hash=CR.parse(car1)["hash"].hex(), started_at=clock[0] - 600,
                                records=None, xp=None)
    career.CTM.store.commit(a.id, types.SimpleNamespace(start_hash=h0, last_hash=h0, last_seq=0, slot=0, character=4,
                                                        run_key=seg.run_key), car1)
    career_boards.ctm_record_event(seg)
    clock[0] += 60
    # round K19: the medals ACCS[0] has won, with two riders (Snow Jam's gold twice, a platinum, a rival event, a peak
    # run); no crossing lines, so no runs
    for k, (loc, ev, ch, medal) in enumerate(((0, 0, 4, "gold"), (0, 0, 4, "gold"), (10, 0, 4, "platinum"),
                                              (14, 4, 5, "gold"), (14, 6, 4, "bronze"))):
        run_key = f"ctm1_{k + 3:02d}_event{loc}_37490_20261202-15{k:02d}00"
        with open(os.path.join(tmp, run_key + ".log"), "w") as f:
            f.write("[ctm] event heat 1 (segment heat 1) over at race tick 9000: place 1, time 8000; next heat 0; the "
                    f"event decided; riders 0: c{ch} p1 t8000\n")
        career_boards.ctm_record_event(types.SimpleNamespace(
            kind="event", event=ev, sess=types.SimpleNamespace(id=1, acc=a), number=k + 3, location=loc, character=ch,
            run_key=run_key, wire_id=1003 + k, dir=tmp, log_path=os.path.join(tmp, run_key + ".log"),
            result=f"the event's end: {medal}, place 1 in the final (heat 1 of the segment); medal {medal}, cash "
            "$10000",
            stored=[{"kind": "segment"}], start_hash=h0, last_hash=h0, started_at=clock[0], records=None, xp=None))
        clock[0] += 60
