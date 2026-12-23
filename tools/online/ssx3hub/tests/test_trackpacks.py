"""The Track Packs: catalogue, lobbies, boards."""
import os
import queue
import re
import shutil
import subprocess
import sys
import tempfile
import types

from .. import accounts, api, core, courses, fixture, levels, races, records, server_exe, trackpacks, trackvote


def packs_kinds_self_test(check, call, T, tmp):
    """Round BC1 (HUB.md 88), for packs_self_test on its set loaded in PACKS (CHECK, CALL and T its helpers, TMP its
    folder): the courses in PACK_KINDS offer their kind's events (track_problem, the rules' defaults, the descriptor
    and its track line, the boards, the vote's pool), and a client before 0.9.11 sees and starts none of them."""
    import types
    send = call

    def call(acc, *a):                      # (as the HTTP handler: each call names its client's features)
        core.FEATURES.set(", ".join(sorted(acc.features)))
        try:
            return send(acc, *a)
        finally:
            core.FEATURES.set("")
    # the game's twin table (pc/tracks/packs.cpp kCourseKinds) and the race server's mark, when the fork is beside us
    src = os.path.join(core.HERE, "..", "..", "pc")
    if os.path.isdir(src):
        with open(os.path.join(src, "tracks", "packs.cpp"), encoding="utf-8") as f:
            rows = re.findall(r'\{"(\w+)", kPcCourse(\w+)\},', f.read())
        check(f"kinds: packs.cpp's kCourseKinds ({rows})", {e: k.lower() for e, k in rows} == courses.PACK_KINDS)
        with open(os.path.join(src, "net", "track.cpp"), encoding="utf-8") as f:
            check("kinds: the race server's mark is in its source", server_exe.PACK_KINDS_MARK.decode() in f.read())
        with open(os.path.join(src, "hub", "hubhttp.cpp"), encoding="utf-8") as f:
            check("kinds: the client sends the feature", re.search(r"X-SSX3-Features: [a-z, ]*\b"
                                                                   + courses.PACK_KINDS_FEATURE + r"\b", f.read()))
    U, O, K = T("TRK_UNTRACK"), T("OG_UNTRACK", 0, 0), T("TRK_TRICK")
    at = lambda t, m: dict(t, mode=m)       # noqa: E731
    check("kinds: each mode's event", [courses.track_event(at(t, m)) for t in (U, O, K) for m in (0, 1, 2, 4)]
          == ["race", "bcjam", "bigair", "freeride"] * 2 + ["race", "slopestyle", "bigair", "freeride"])
    ok = [(U, 0), (U, 1), (U, 4), (O, 0), (O, 1), (O, 4), (K, 2), (K, 4)]
    check("kinds: the courses' events run", not any(courses.track_problem(at(t, m)) for t, m in ok))
    check("kinds: no other does", all(courses.track_problem(at(t, m)) for t, m in ((U, 2), (O, 2), (K, 0), (K, 1)))
          and "Big Air doesn't run" not in (courses.track_problem(at(K, 2), "bigair") or "")
          and "Race doesn't run on Trick Tutorial" in (courses.track_problem(at(K, 0)) or ""))
    check("kinds: the Race's AI riders start off, a race course's on",
          [courses.rules_default("race", "", t)["ai"] for t in
          (U, O, T("TRK_GARI"), {"pack": -1, "location": 14}, {"pack": -1, "location": 0})] == [0, 0, 1, 0, 1])
    check("kinds: Big Air's default heats and format", (lambda r: (r["heats"], r["format"], r["contact"]))(
          courses.rules_fit({}, "bigair", K)) == (2, "jam", 0))
    new, old = accounts.Account(9300011, "Kind_New", "email"), accounts.Account(9300012, "Kind_Old", "email")
    hashes = {r["engine"]: r["hash"] for r in trackpacks.PACKS["tracks"]}
    for a, f in ((new, {courses.PACK_KINDS_FEATURE}), (old, {"trackvote", "spectate"})):
        a.name_set, a.features, a.tracks = True, frozenset(f), {e: h[:trackpacks.PACK_HASH_SHOWN] for e,
                                                                h in hashes.items()}
        core.S.accounts[a.id] = a
    shown = {a.name: {r["engine"]: tuple(trackpacks.pack_track_json(r, a)["modes"])
                      for r in trackpacks.PACKS["tracks"]} for a in (new, old)}
    check(f"kinds: an older client's catalogue ({shown['Kind_Old']})",
          all(shown["Kind_Old"][e] == ("freeride",) for e in courses.PACK_KINDS)
          and shown["Kind_Old"]["TRK_GARI"] == shown["Kind_New"]["TRK_GARI"]
          and shown["Kind_New"]["TRK_TRICK"] == ("jam", "showoff", "freeride")
          and shown["Kind_New"]["OG_UNTRACK"] == ("race", "jam", "showoff", "freeride"))
    check("kinds: what an older client lacks", [trackpacks.pack_need(old, at(*x)) for x in ok]
          == ["game", "game", "", "game", "game", "", "game", ""]
          and not any(trackpacks.pack_need(new, at(*x)) for x in ok)
          and trackpacks.pack_need(old, T("TRK_GARI", 1)) == "" and trackpacks.need_wire("game") == "update")
    # a lobby: the new client hosts Untracked's Jam; the older one is marked, and the start names it
    started, was, jam = [], races.start_race, server_exe.server_keys().get("jam")
    races.start_race = lambda humans, track, lobby, rules=None: started.append((track, rules))  # noqa: E731
    server_exe.SERVER_KEYS["jam"] = True
    try:
        st, got = call(new, "POST", "/v1/lobbies", {"settings": {"track": at(U, 1), "rules": {"format": "jam"}}})
        lb = new.lobby
        check(f"kinds: a lobby on Untracked's Jam ({st} {got.get('message')})", st == 200
              and lb.settings["event"] == "bcjam" and lb.settings["track"]["title"] == "Untracked")
        call(old, "POST", f"/v1/lobbies/{lb.code}/join")
        check("kinds: the older client's row is marked", {m["name"]: m["needs"] for m in lb.json()["members"]}
              == {"Kind_New": "", "Kind_Old": "update"})
        for t, m, ev, fmt, words in ((U, 1, "bcjam", "jam", "Untracked"), (U, 0, "race", "", "Untracked"),
                                     (O, 0, "race", "", "Untracked"), (K, 2, "bigair", "showoff", "Trick Tutorial")):
            st, got = call(new, "PUT", f"/v1/lobbies/{lb.id}/settings", {"track": at(t, m), "event": ev,
                                                                         "rules": {"format": fmt}})
            check(f"kinds: {ev} on {t['engine']} taken ({got.get('message')})", st == 200
                  and lb.settings["event"] == ev and lb.settings["rules"]["format"] == fmt)
            call(old, "POST", f"/v1/lobbies/{lb.id}/ready", {"ready": True})
            st, got = call(new, "POST", f"/v1/lobbies/{lb.id}/start")
            check(f"kinds: {ev} on {t['engine']} refused for the older client ({got.get('message')})", st == 409
                  and got.get("message") == f"Kind_Old needs the game's update for {words} (Track Packs)."
                  and not started)
        st, got = call(new, "PUT", f"/v1/lobbies/{lb.id}/settings", {"track": at(U, 4)})
        call(old, "POST", f"/v1/lobbies/{lb.id}/ready", {"ready": True})
        st, got = call(new, "POST", f"/v1/lobbies/{lb.id}/start")
        check(f"kinds: Free Ride starts with the older client ({got.get('message')})", st == 200 and len(started) == 1)
        lb.state = "open"
        call(old, "POST", f"/v1/lobbies/{lb.id}/leave")
        call(new, "POST", f"/v1/lobbies/{lb.id}/leave")
        # the older client hosts: its own words for such a track are another event's, refused
        call(old, "POST", "/v1/lobbies", {"settings": {"track": T("TRK_GARI")}})
        lb = old.lobby
        for t, m, ev in ((U, 1, "slopestyle"), (K, 1, "slopestyle")):
            st, got = call(old, "PUT", f"/v1/lobbies/{lb.id}/settings", {"track": at(t, m), "event": ev})
            check(f"kinds: an older host's {ev} on {t['engine']} refused", st == 409)
        call(old, "POST", f"/v1/lobbies/{lb.id}/leave")
    finally:
        races.start_race, server_exe.SERVER_KEYS["jam"] = was, jam
    # the descriptor: SSX 3's event and codes, the course's world, no drop-in; the boards
    for t, m, ev, fmt, codes, world in ((U, 0, "race", "", (0, 0), "race"), (O, 1, "bcjam", "jam", (6, 5), "freestyle"),
                                        (U, 1, "bcjam", "showoff", (6, 5), "freestyle"),
                                        (K, 2, "bigair", "jam", (2, 3), "freestyle")):
        r = races.Race([new, old], at(t, m), types.SimpleNamespace(code="KINDS", host=new, settings={}),
                       {"format": fmt})
        d, row = r.descriptor(), trackpacks.pack_row(t)
        check(f"kinds: the descriptor of {ev} {fmt} on {t['engine']} ({races.descriptor_problem(d)})",
              races.descriptor_problem(d) is None and "location 22\n" in d and "path 2\n" in d and "dropin" not in d
              and f"mode {codes[0]}\nevent {codes[1]}\n" in d and "ai 0\n" in d
              and f"track {row['game']} {row['engine']} {world} {row['hash']}\n" in d)
        check(f"kinds: its board ({records.board_of(r)})", records.board_of(r)[0] == records.pack_board_id(ev, row))
    b = records.BOARDS[records.pack_board_id("bcjam", trackpacks.pack_row(O))]
    check(f"kinds: the board's name and type ({b['name']})", b["name"] == "Untracked (SSX (2000)) - Backcountry"
          and b["kind"] == "score" and b["current"] and b["type"] == "backcountry"
          and records.BOARDS[records.pack_board_id("bigair", trackpacks.pack_row(K))]["type"] == "bigair"
          and records.BOARDS[records.pack_board_id("race", trackpacks.pack_row(T("TRK_GARI")))]["type"] == "")
    # Matchmaking's vote: as SSX 3's backcountry and Big Air for clients that all have them
    pool = lambda fmt, evs, who: {t["engine"] for t in trackvote.mm_pool(fmt, evs, who) if t["pack"] >= 0}  # noqa: E731
    check("kinds: the vote's pool", {"TRK_UNTRACK", "OG_UNTRACK"} <= pool("", {"race"}, [new])
          and {"TRK_UNTRACK", "OG_UNTRACK"} <= pool("jam", {"slopestyle"}, [new])
          and not {"TRK_UNTRACK", "OG_UNTRACK"} & (pool("", {"race"}, [new, old]) | pool("jam", {"slopestyle"}, [old])))
    air = [pool(f, {"bigair"}, who) for f in ("jam", "showoff") for who in ([new], [new, old], [old])]
    check(f"kinds: Trick Tutorial in the vote's Big Air ({air})", air == [{"TRK_TRICK"}, set(), set()] * 2
          and "TRK_TRICK" not in pool("jam", {"slopestyle", "superpipe"}, [new]) | pool("", {"race"}, [new]))
    t = next(t for t in trackvote.mm_pool("jam", {"bigair"}, [new]) if t["pack"] >= 0)
    check(f"kinds: its match ({t}, {trackvote.mm_rules(t, 'jam')})", courses.track_event(t) == "bigair"
          and not courses.track_problem(t, "bigair")
          and (trackvote.mm_rules(t, "jam")["heats"], trackvote.mm_rules(t, "jam")["format"]) == (2, "jam"))
    # a race server before round BC1 (no mark in its exe): the courses offer Free Ride only
    exe, keys = core.ARGS.exe, dict(server_exe.SERVER_KEYS)
    path = os.path.join(tmp, "old_server")
    with open(path, "wb") as f:
        f.write(server_exe.TRACK_MARK + b"\0")
    try:
        core.ARGS.exe = path
        server_exe.SERVER_KEYS.clear()
        trackpacks.packs_load(trackpacks.PACKS["dir"])
        check("kinds: an older race server's catalogue", {r["engine"]: r["modes"] for r in trackpacks.PACKS["tracks"]
                                                          if r["engine"] in courses.PACK_KINDS} == {e: ("freeride",)
                                                                                                    for e in courses.PACK_KINDS})
    finally:
        core.ARGS.exe = exe
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keys)
        trackpacks.packs_load(trackpacks.PACKS["dir"])
    for a in (new, old):
        core.S.accounts.pop(a.id, None)


def packs_self_test():
    """Round TO (alpha A7): the Track Packs on a made-up pack set (packs_fixture_set): the catalogue (the menu's
    order, the modes a track's worlds and Showoff clock allow), the lobby's checks (a member without the track or with
    another conversion marked; the host's start refused with their names, then allowed), PUT /v1/me/tracks, the
    descriptor's track line (Race, Slopestyle, Free Ride; the race server's own checks pass), the pack folder the race
    server mounts and its sandbox's --ro, the boards (ids, names, the order, an older conversion's kept with current
    false), board_of, the records of a pack race (Free Ride none) and the races' board filter."""
    import io
    import types
    core.S = core.State()
    keep = {k: getattr(core.ARGS, k)
            for k in ("state", "builds", "data", "alpha", "test_force_event", "track", "showoff",
                      "sandbox", "exe", "sandbox_ro", "sandbox_optional", "packs")}
    core.ARGS.state, core.ARGS.builds, core.ARGS.data, core.ARGS.alpha, core.ARGS.test_force_event = None, "", "", False, None
    core.ARGS.track = core.ARGS.showoff = None
    tmp = tempfile.mkdtemp(prefix="ssx3_packs_test_")
    out, real, real_start = io.StringIO(), sys.stdout, races.start_race
    fails, started = [], []

    def check(what, cond):
        if not cond:
            fails.append(what)

    def call(acc, method, path, body=None):
        try:
            return 200, api.route(method, path, acc, body or {})
        except core.Fail as e:
            return e.status, {"error": e.word, "message": e.message}

    def run(humans, track, rules=None, text=""):
        lb = types.SimpleNamespace(code="TOTEST", host=humans[0], settings={"empty_slots": 0})
        r = races.Race(humans, dict(track), lb, rules)
        r.dir = os.path.join(tmp, r.run_key)
        os.makedirs(r.dir, exist_ok=True)
        r.log_path = os.path.join(r.dir, "server.log")
        with open(r.log_path, "w") as f:
            f.write("[build] ALPHA 0.7.0 (0123abcd), build id 0.7.0-alpha+0123abcd\n" + text)
        r.proc = None
        for a in humans:
            a.race, a.events = r, queue.Queue()
        r.records_start()
        r.record_heats()
        r.finish()
        for a in humans:
            a.race = a.events = None
        return r

    sys.stdout = out
    try:
        records.RECORDS = records.Records(os.path.join(tmp, "results.db"), "alpha")
        root = fixture.packs_fixture_set(os.path.join(tmp, "set"))
        n = trackpacks.packs_load(root)
        engines = [r["engine"] for r in trackpacks.PACKS["tracks"]]
        check(f"catalogue: the menu's order ({engines})",
              engines == ["OG_SNOW", "OG_UNTRACK", "TRK_GARI", "TRK_SNOW", "TRK_UNTRACK", "TRK_TRICK"] and n == 6)
        modes = {r["engine"]: r["modes"] for r in trackpacks.PACKS["tracks"]}
        check(f"catalogue: the modes ({modes})", modes == {
            "OG_SNOW": ("race", "jam", "showoff", "freeride"), "OG_UNTRACK": ("race", "jam", "showoff", "freeride"),
            "TRK_GARI": ("race", "jam", "showoff", "freeride"), "TRK_SNOW": ("race", "freeride"),
            "TRK_UNTRACK": ("race", "jam", "showoff", "freeride"), "TRK_TRICK": ("jam", "showoff", "freeride")})
        gari = trackpacks.pack_row({"pack": 1, "engine": "TRK_GARI"})
        h16 = gari["hash"][:trackpacks.PACK_HASH_SHOWN]
        T = lambda e, m=0, p=1: {"pack": p, "engine": e, "mode": m, "title": "?", "location": 3, "type": "pack"}  # noqa
        check("track_problem: Garibaldi's Race, Slopestyle and Free Ride run",
              not courses.track_problem(T("TRK_GARI")) and not courses.track_problem(T("TRK_GARI", 1))
              and not courses.track_problem(T("TRK_GARI", 4)))
        packs_kinds_self_test(check, call, T, tmp)
        check("track_problem: no Slopestyle on Tricky's Untracked (a backcountry course)",
              "Slopestyle" in (courses.track_problem(T("TRK_UNTRACK", 1), "slopestyle") or ""))
        check("track_problem: no Big Air on a pack track", courses.track_problem(T("TRK_GARI", 2)) is not None)
        check("track_problem: a track the hub lacks",
              "isn't one of this hub's" in (courses.track_problem(T("TRK_ALASKA"))
                                               or ""))
        check("track_problem: SSX (2000) is pack 0", not courses.track_problem(T("OG_SNOW", 0, 0))
              and courses.track_problem(T("OG_SNOW", 0, 1)) is not None)
        # PUT /v1/me/tracks and GET /v1/me
        A, B, C, D = (accounts.Account(9300001 + i, f"Pack_{x}", "email") for i, x in enumerate("ABCD"))
        for a in (A, B, C, D):
            a.name_set = True
            core.S.accounts[a.id] = a
        for bad in ([], {"tracks": []}, {"tracks": {"trk gari": h16}}, {"tracks": {"TRK_GARI": "XYZ"}},
                    {"tracks": {f"E{i}": h16 for i in range(trackpacks.PACK_TRACKS_MAX + 1)}}):
            st, _ = call(A, "PUT", "/v1/me/tracks", bad) if isinstance(bad, dict) else (400, None)
            check(f"PUT /v1/me/tracks refuses {str(bad)[:40]}", st == 400)
        st, got = call(A, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": gari["hash"], "OG_SNOW": "00" * 8}})
        mine = {t["engine"]: t for t in got.get("me", {}).get("tracks", [])}
        check("PUT /v1/me/tracks: the catalogue with what A lacks", st == 200 and len(mine) == 6
              and mine["TRK_GARI"]["needs"] == "" and mine["OG_SNOW"]["needs"] == "update"
              and mine["TRK_SNOW"]["needs"] == "pack" and mine["TRK_GARI"]["hash"] == h16
              and mine["TRK_GARI"]["game"] == "tricky" and mine["TRK_GARI"]["modes"] == list(modes["TRK_GARI"]))
        check("GET /v1/me: the catalogue", len(call(A, "GET", "/v1/me")[1].get("me", {}).get("tracks", [])) == 6)
        call(C, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": "ab" * 8}})
        # a lobby on Garibaldi: B lacks it, C has another conversion
        st, got = call(A, "POST", "/v1/lobbies", {"settings": {"track": T("TRK_GARI")}})
        lt = got.get("lobby", {}).get("settings", {}).get("track", {})
        check(f"lobby: the catalogue's track ({lt})", st == 200 and lt.get("title") == "Garibaldi"
              and lt.get("location") == 22 and lt.get("type") == "pack" and lt.get("engine") == "TRK_GARI")
        lb = A.lobby
        for a in (B, C):
            call(a, "POST", f"/v1/lobbies/{lb.code}/join")
        needs = {m["name"]: m["needs"] for m in lb.json()["members"]}
        check(f"lobby: the marks ({needs})", needs == {"Pack_A": "", "Pack_B": "pack", "Pack_C": "update"})
        for a in (A, B, C):
            call(a, "POST", f"/v1/lobbies/{lb.id}/ready", {"ready": True})
        races.start_race = lambda humans, track, lobby, rules=None: started.append((humans, track, rules))  # noqa: E731
        st, got = call(A, "POST", f"/v1/lobbies/{lb.id}/start")
        check(f"start refused: {got.get('message')}", st == 409 and got.get("error") == "track_missing"
              and got.get("message") == "Pack_B needs SSX Tricky for Garibaldi; Pack_C needs to update SSX Tricky "
              "(Track Packs)." and not started)
        many = [(accounts.Account(9000 + i, f"Long_Name_{i:02d}"), "pack" if i % 2 else "update") for i in range(5)]
        words = trackpacks.pack_need_words(many, lb.settings["track"])
        check(f"start refused, five long names: {words!r}", len(words) <= trackpacks.PACK_WORDS_MAX
              and words.startswith("5 riders need SSX Tricky for Garibaldi"))
        call(B, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": gari["hash"]}})
        call(C, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": h16}})
        check("lobby: no marks once they have it", not any(m["needs"] for m in lb.json()["members"]))
        st, got = call(A, "POST", f"/v1/lobbies/{lb.id}/start")
        check(f"start allowed ({st} {got.get('message')})", st == 200 and len(started) == 1
              and started[0][1].get("engine") == "TRK_GARI")
        st, got = call(A, "PUT", f"/v1/lobbies/{lb.id}/settings", {"track": T("TRK_UNTRACK", 1), "event":
                                                                      "slopestyle"})
        check("settings: Slopestyle on Untracked refused", st == 409)
        st, got = call(A, "PUT", f"/v1/lobbies/{lb.id}/settings", {"track": T("TRK_UNTRACK", 4)})
        check("settings: Free Ride on Untracked", st == 200 and lb.settings["track"]["engine"] == "TRK_UNTRACK"
              and lb.settings["track"]["location"] == 22)
        races.start_race = real_start
        # the descriptor, the mount, the sandbox
        for mode, event, rules, world in ((0, "race", None, "race"), (1, "slopestyle", {"format": "jam", "heats": 2},
                                                                       "freestyle"), (4, "freeride", None, "freeride")):
            r = races.Race([A, B], T("TRK_GARI", mode), types.SimpleNamespace(code="TOTEST", host=A, settings={}),
                           rules)
            d = r.descriptor()
            check(f"descriptor {event}: location 22, path 2, the track line",
                  "location 22\n" in d and "path 2\n" in d and f"track tricky TRK_GARI {world} {gari['hash']}\n" in d)
            check(f"descriptor {event}: the race server's checks pass ({races.descriptor_problem(d)})",
                  races.descriptor_problem(d) is None)
            check(f"descriptor {event}: Free Ride's line", ("freeride 1\n" in d) == (event == "freeride"))
            check(f"board_of {event}", records.board_of(r)[0] == (None if event == "freeride"
                                                                  else records.pack_board_id(event, gari)))
        r = races.Race([A], T("TRK_GARI"), None, None)
        r.dir = os.path.join(tmp, "launch")
        os.makedirs(r.dir)
        r.log_path, r.pack_dir = os.path.join(r.dir, "server.log"), trackpacks.pack_row(r.track)["dir"]
        r.env = {"SSX3_CTL": os.path.join(r.dir, "server.ctl"), "SSX3_ISO": "/discs/ssx3_usa.iso"}
        argv = []

        class FakePopen:
            def __init__(self, a, **kw):
                argv.extend(a)
                self.pid = 0
        core.ARGS.sandbox, core.ARGS.exe, core.ARGS.sandbox_ro, core.ARGS.sandbox_optional = "race_sandbox.py", "/x/ssx3_server", [], False
        real_popen, subprocess.Popen = subprocess.Popen, FakePopen
        try:
            r.launch()
        finally:
            subprocess.Popen = real_popen
            core.ARGS.sandbox, core.ARGS.exe = keep["sandbox"], keep["exe"]
        check(f"the sandbox reads the pack ({argv})", r.pack_dir == os.path.join(os.path.realpath(root), "tricky")
              and argv[argv.index(r.pack_dir) - 1] == "--ro" and "--rw" not in argv)
        # the boards
        ids = [b for b in records.BOARDS]
        ssx3 = [b["id"] for b in records.board_catalogue()]
        snow = trackpacks.pack_row({"pack": 0, "engine": "OG_SNOW"})
        tsnow = trackpacks.pack_row({"pack": 1, "engine": "TRK_SNOW"})
        ogu, tun = (trackpacks.pack_row({"pack": p, "engine": e}) for p, e in ((0, "OG_UNTRACK"), (1, "TRK_UNTRACK")))
        want = [records.pack_board_id("race", snow), records.pack_board_id("slopestyle", snow),
                records.pack_board_id("race", ogu),
                records.pack_board_id("bcjam", ogu), records.pack_board_id("race", gari),
                records.pack_board_id("slopestyle", gari), records.pack_board_id("race", tsnow),
                records.pack_board_id("race", tun),
                records.pack_board_id("bcjam", tun),
                records.pack_board_id("bigair", trackpacks.pack_row({"pack": 1, "engine": "TRK_TRICK"}))]
        check(f"boards: SSX 3's, then the packs' in the menu's order ({ids[len(ssx3):]})",
              ids == ssx3 + want and all(re.fullmatch(r"[a-z0-9-]{1,40}", b) for b in ids))
        g = records.BOARDS[records.pack_board_id("race", gari)]
        check(f"boards: Garibaldi's ({g})", g["name"] == "Garibaldi (SSX Tricky) - Race" and g["game"] == "tricky"
              and g["pack"] == 1 and g["location"] == 22 and g["peak"] is None and g["engine"] == "TRK_GARI"
              and g["hash"] == gari["hash"][:12] and g["current"] is True and g["id"] == f"race-tricky-{g['hash']}")
        check("boards: SSX 3's current, no hash",
              all(records.BOARDS[b]["current"] and records.BOARDS[b]["hash"] == "" for b in ssx3))
        # the records: a Race and a Slopestyle Jam on Garibaldi count; Free Ride does not
        cross = "[net] server: slot {} crossed the finish line at race tick {} (the player driving; the bot drove " \
            "0 ticks)\n"
        txt = cross.format(0, 7000) + cross.format(1, 7300) + "[race] race 1 standings (rider: place, final score): " \
            "0: place 1, score 7000; 1: place 2, score 7300\n[race] race 1 characters (rider: character): 0: 1; 1: 2\n"
        r1 = run([A, B], T("TRK_GARI"), {"ai": False}, txt)
        jam = cross.format(0, 1200) + cross.format(1, 1300) + "[race] race 1 format jam: event slopestyle, " \
            "location 22, outcome win, winner 1; 0: score 30000, dnf 0, auto 0, bot_ticks 0, spells 0, place 2, " \
            "checkpoints 0, clock_ext 0; 1: score 41000, dnf 0, auto 0, bot_ticks 0, spells 0, place 1, " \
            "checkpoints 0, clock_ext 0\n[race] race 1 standings (rider: place, final score): 0: place 2, score " \
            "30000; 1: place 1, score 41000\n[race] race 1 characters (rider: character): 0: 1; 1: 2\n"
        run([A, B], T("TRK_GARI", 1), {"format": "jam"}, jam)
        run([A, B], T("TRK_GARI", 4), {"session": 300}, "")
        with records.RECORDS.mu:
            runs = records.RECORDS.db.execute("SELECT board, COUNT(*) FROM runs GROUP BY board ORDER BY board").fetchall()
            fr = records.RECORDS.db.execute("SELECT board, board_why FROM races WHERE event = 'freeride'").fetchone()
        check(f"records: Garibaldi's Race and Jam boards ({[tuple(x) for x in runs]})",
              [tuple(x) for x in runs] == sorted([(records.pack_board_id("race", gari), 2),
                                                  (records.pack_board_id("slopestyle", gari), 2)]))
        check(f"records: Free Ride none ({tuple(fr) if fr else None})", fr is not None and fr["board"] is None
              and "Free Ride" in (fr["board_why"] or ""))
        page = records.RECORDS.race_page(board=records.pack_board_id("race", gari))
        check("races: the board filter", [x["run_key"] for x in page] == [r1.run_key])
        bj = records.bests_json(A.id)["bests"]
        check(f"bests: the game ({[(x['board'], x['game']) for x in bj]})", len(bj) == 2
              and all(x["game"] == "tricky" for x in bj))
        # Collector (RANKED.md 5.5): a run on every board of the tracks a client has; it stays when it has more
        collector = lambda a: ("title", "collector") in {(u[0], u[1]) for u in records.RECORDS.db.execute(  # noqa: E731
            "SELECT kind, id FROM unlocks WHERE account_id = ?", (a.id,))}
        full = {row["engine"]: row["hash"] for row in trackpacks.PACKS["tracks"]}
        check("collector: earned on Garibaldi's two boards, the one track A has", collector(A))
        for a in (A, D):
            call(a, "PUT", "/v1/me/tracks", {"tracks": full})
        run([A, D], T("TRK_GARI"), {"ai": False}, txt)
        run([A, D], T("TRK_GARI", 1), {"format": "jam"}, jam)
        check(f"collector: kept with every track's boards to ride, not earned by a rider without it ({collector(A)}, "
              f"{collector(D)})", collector(A) and not collector(D))
        levels.level_write(records.RECORDS.db, A.id, 0, live=False)
        levels.level_write(records.RECORDS.db, D.id, 0, live=False)
        check("collector: a derivation again keeps it, and gives it to nobody", collector(A) and not collector(D))
        call(D, "PUT", "/v1/me/tracks", {"tracks": {"TRK_GARI": gari["hash"]}})
        run([A, D], T("TRK_GARI"), {"ai": False}, txt)
        check("collector: earned once every board D has is ridden", collector(D))
        # another conversion of Garibaldi: new boards; the old ones kept, current false, after the current ones
        fixture.packs_fixture_set(root, second=True)
        trackpacks.packs_load(root)
        gari2 = trackpacks.pack_row({"pack": 1, "engine": "TRK_GARI"})
        old = [b for b in records.BOARDS.values() if not b["current"]]
        check(f"reload: Garibaldi's new hash ({gari2['hash'][:12]})", gari2["hash"] != gari["hash"]
              and records.pack_board_id("race", gari2) in records.BOARDS)
        check(f"reload: the old boards kept, not current, last ({[b['id'] for b in old]})",
              sorted(b["id"] for b in old) == sorted([records.pack_board_id("race", gari),
                                                      records.pack_board_id("slopestyle", gari)])
              and list(records.BOARDS)[-2:] == [b["id"] for b in old])
        r = races.Race([A, B], T("TRK_GARI"), None, None)
        check("reload: a new race on the new board", records.board_of(r)[0] == records.pack_board_id("race", gari2))
        needs = {t["engine"]: t["needs"] for t in api.me_json(A, packs=True)["tracks"]}
        check(f"reload: A now needs an update ({needs['TRK_GARI']})", needs["TRK_GARI"] == "update")
        # round AK: a third conversion that changed only what is drawn keeps the second's boards (its `board`)
        before_old = sorted(b["id"] for b in records.BOARDS.values() if not b["current"])
        fixture.packs_fixture_set(root, second=True, keep=True)
        trackpacks.packs_load(root)
        gari3 = trackpacks.pack_row({"pack": 1, "engine": "TRK_GARI"})
        kept = [records.BOARDS.get(records.pack_board_id(ev, gari2), {}) for ev in ("race", "slopestyle")]
        check(f"keep: a new content hash ({gari3['hash'][:12]})", gari3["hash"] not in (gari["hash"], gari2["hash"]))
        check(f"keep: the second's boards ({[records.pack_board_id(ev, gari3) for ev in ('race', 'slopestyle')]})",
              [records.pack_board_id(ev, gari3) for ev in ("race", "slopestyle")]
              == [records.pack_board_id(ev, gari2) for ev in ("race", "slopestyle")]
              and all(b.get("current") and b.get("hash") == gari2["hash"][:12] for b in kept))
        check(f"keep: no board of its own, the old ones as before ({before_old})",
              sorted(b["id"] for b in records.BOARDS.values() if not b["current"]) == before_old
              and not any(b["hash"] == gari3["hash"][:12] for b in records.BOARDS.values()))
        r = races.Race([A, B], T("TRK_GARI"), None, None)
        check("keep: a new race on the kept board", records.board_of(r)[0] == records.pack_board_id("race", gari2))
        needs = {t["engine"]: t["needs"] for t in api.me_json(A, packs=True)["tracks"]}
        check(f"keep: racing it still needs this conversion ({needs['TRK_GARI']})", needs["TRK_GARI"] == "update")
        # no pack set: SSX 3's boards, the old pack boards not current; pack tracks refused
        trackpacks.packs_load("")
        check("no packs: pack tracks refused", courses.track_problem(T("TRK_GARI")) is not None
              and not trackpacks.PACKS["tracks"])
        check("no packs: SSX 3's boards current, the pack boards kept as not current",
              all(records.BOARDS[b]["current"] for b in ssx3) and not any(b["current"] for b in records.BOARDS.values()
                                                                            if b["game"] != "ssx3"))
    except Exception as e:                      # (a test's own error: reported, never hidden)
        import traceback
        fails.append(f"{e.__class__.__name__}: {e} ({traceback.format_exc().splitlines()[-3].strip()})")
    finally:
        races.start_race = real_start
        sys.stdout = real
        for k, v in keep.items():
            setattr(core.ARGS, k, v)
        trackpacks.PACKS.update(dir="", set="", tracks=[], notes=[])
        records.RECORDS = None
        records.BOARDS.clear()
        records.BOARDS.update((b["id"], b) for b in records.board_catalogue())
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("packs self-test FAILED:", f)
    print("packs self-test: OK (the catalogue, the lobby's marks and start, PUT /v1/me/tracks, the descriptor, the "
          "sandbox's --ro, the boards, the records, a reload)" if not fails else "packs self-test: FAILED")
    if fails:
        print(out.getvalue()[-3000:])
    return 1 if fails else 0
