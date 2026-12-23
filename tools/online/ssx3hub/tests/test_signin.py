"""Sign-in, rider names, lobbies' settings and the first release's calls, in one process."""
import http.server
import json
import os
import re
import sys
import threading
import urllib.error
import urllib.parse
import urllib.request

from .. import accounts, admin, core, courses, gear, http_server, races, server_exe, signin


def auth_self_test():
    """Round H5: the sign-in calls end to end on a loopback port of this process (in memory; no --state)."""
    import io
    import urllib.request
    core.ARGS.state, core.ARGS.builds, core.ARGS.data = None, "", ""
    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
    httpd.daemon_threads = True
    core.S.port = hport = httpd.server_address[1]
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    out, real = io.StringIO(), sys.stdout
    secrets_seen, fails = [], []

    def call(method, path, body=None, token="", form=None):
        data = json.dumps(body).encode() if body is not None else None
        headers = {"Content-Type": "application/json"} if body is not None else {}
        if form is not None:
            data, headers = urllib.parse.urlencode(form).encode(), {}
        if token:
            headers["Authorization"] = "Bearer " + token
        req = urllib.request.Request(f"http://127.0.0.1:{core.S.port}{path}", data=data, method=method, headers=headers)
        try:
            with urllib.request.urlopen(req, timeout=5) as r:
                st, raw = r.status, r.read()
        except urllib.error.HTTPError as e:
            st, raw = e.code, e.read()
        try:
            obj = json.loads(raw)
        except ValueError:
            obj = {"html": raw.decode(errors="replace")}
        for k in ("access", "refresh", "device_code"):
            if isinstance(obj, dict) and obj.get(k):
                secrets_seen.append(obj[k])
        return st, obj

    def check(what, cond):
        if not cond:
            fails.append(what)

    def sign_in(identity, approve_by_page=False):
        st, d = call("POST", "/v1/auth/device", {"provider": "email"})
        check("device: the page on the address called", d.get("verify_url") == f"http://127.0.0.1:{hport}/device")
        check("device: 200 and a code", st == 200 and re.fullmatch(r"[B-Z]{4}-[B-Z]{4}", d.get("user_code", "")))
        st, t = call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
        check("device: pending 428", st == 428 and t.get("error") == "authorization_pending")
        if approve_by_page:
            st, pg = call("POST", "/device", form={"code": d["user_code"].lower(), "identity": identity,
                                                  "action": "approve"})
            check("page: approved", st == 200 and "Go back to the game" in pg.get("html", ""))
        else:
            with core.LOCK:
                check("ctl approve", admin.ctl_command(
                    f"approve {d['user_code']} {identity}").startswith("approve: Signed"))
        st, t = call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
        check("device: tokens", st == 200 and t.get("access") and t.get("refresh"))
        st2, _ = call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
        check("device: a code signs in once", st2 == 410)
        return t

    sys.stdout = out
    try:
        st, pg = call("GET", "/device?code=BCDF-GHJK")
        check("page: GET", st == 200 and 'value="BCDF-GHJK"' in pg.get("html", ""))
        a = sign_in("tester-a", approve_by_page=True)
        check("a: name not set", a["me"]["name_set"] is False and a["me"]["name"] == "")
        st, r = call("POST", "/v1/queue", {}, a["access"])
        check("a: no queue without a name", st == 403 and r.get("error") == "name_required")
        for bad, word in (("ab", "name_invalid"), ("thirteenchars", "name_invalid"), ("bad name", "name_invalid"),
                          ("_lead", "name_invalid"), ("Zoe", "name_reserved"), ("Rider1042", "name_reserved"),
                          ("SuperAdmin", "name_reserved")):
            st, r = call("GET", "/v1/names/" + urllib.parse.quote(bad), token=a["access"])
            check(f"name {bad!r}: {word}", st == 400 and r.get("error") == word)
        check("name free", call("GET", "/v1/names/Tester-1", token=a["access"])[0] == 200)
        st, r = call("PUT", "/v1/me/name", {"name": "Tester-1"}, a["access"])
        check("a: named", st == 200 and r["me"]["name"] == "Tester-1" and r["me"]["name_set"])
        check("a: cooldown", call("PUT", "/v1/me/name", {"name": "Tester-2"}, a["access"])[0] == 429)
        b = sign_in("tester-b")
        st, r = call("GET", "/v1/names/TESTER-1", token=b["access"])
        sug = r.get("suggestions", [])
        check("b: taken (any case), 3 free suggestions", st == 409 and r.get("error") == "name_taken" and len(sug) == 3
              and all(not accounts.name_problem(s) and not accounts.name_owner(s) for s in sug))
        check("b: the taken name refused", call("PUT", "/v1/me/name", {"name": "tester-1"}, b["access"])[0] == 409)
        check("b: named", call("PUT", "/v1/me/name", {"name": sug[0]}, b["access"])[0] == 200)
        a2 = sign_in("Tester-A")                                  # the same identity (any case): the same account
        check("same identity, same account", a2["me"]["id"] == a["me"]["id"] and a2["me"]["name"] == "Tester-1")
        # refresh rotation: the old token is spent; the newest spent one within the grace gives a new pair; an older
        # spent one revokes the family
        st, r1 = call("POST", "/v1/auth/refresh", {"refresh": a["refresh"]})
        check("refresh: rotated", st == 200 and r1["refresh"] != a["refresh"] and r1["access"] != a["access"])
        st, r2 = call("POST", "/v1/auth/refresh", {"refresh": r1["refresh"]})
        check("refresh again", st == 200)
        st, r3 = call("POST", "/v1/auth/refresh", {"refresh": r1["refresh"]})
        check("the newest spent one within the grace", st == 200)
        st, r = call("POST", "/v1/auth/refresh", {"refresh": a["refresh"]})
        check("an older spent one: 401", st == 401)
        check("... and the family is revoked", call("POST", "/v1/auth/refresh", {"refresh": r3["refresh"]})[0] == 401)
        check("... with its access tokens", call("GET", "/v1/me", token=r3["access"])[0] == 401)
        check("another sign-in of the account lives", call("GET", "/v1/me", token=a2["access"])[0] == 200)
        # logout
        check("logout", call("POST", "/v1/auth/logout", {"refresh": b["refresh"]}, b["access"])[0] == 200)
        check("logged out: refresh 401", call("POST", "/v1/auth/refresh", {"refresh": b["refresh"]})[0] == 401)
        check("logged out: access 401", call("GET", "/v1/me", token=b["access"])[0] == 401)
        # expire and revoke by the --ctl commands
        with core.LOCK:
            admin.ctl_command("expire Tester-1")
        st, r = call("POST", "/v1/auth/refresh", {"refresh": a2["refresh"]})
        check("expired: 401 with the words", st == 401 and "expired" in r.get("message", ""))
        c = sign_in("tester-c")
        call("PUT", "/v1/me/name", {"name": "Tester-C"}, c["access"])
        with core.LOCK:
            check("revoke", admin.ctl_command("revoke tester-c") == "revoke: Tester-C")
        check("revoked: access 401", call("GET", "/v1/me", token=c["access"])[0] == 401)
        check("revoked: refresh 401", call("POST", "/v1/auth/refresh", {"refresh": c["refresh"]})[0] == 401)
        # decline and expiry
        st, d = call("POST", "/v1/auth/device", {"provider": "discord"})
        with core.LOCK:
            signin.approve(d["user_code"], deny=True)
        check("declined: 403", call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})[1].get(
            "error") == "access_denied")
        core.ARGS.device_ttl = 0.0
        st, d = call("POST", "/v1/auth/device", {"provider": "discord"})
        check("expired code: 410", call("POST", "/v1/auth/device/token", {"device_code": d["device_code"]})[0] == 410)
        check("the dev sign-in cannot take a signed-in name",
              call("POST", "/v1/auth/dev", {"name": "Tester-1"})[0] == 409)
        check("the dev sign-in still works", call("POST", "/v1/auth/dev", {"name": "devtest"})[0] == 200)
        # round OL1b: a lobby's rules (fitted to the event), Showoff's two riders, the host's calls
        tok = [call("POST", "/v1/auth/dev", {"name": n})[1].get("access", "") for n in ("rulesA", "rulesB", "rulesC")]
        big = {"pack": -1, "location": 8, "engine": "", "title": "", "mode": 2}
        st, d = call("POST", "/v1/lobbies", {"settings": {"track": big}}, tok[0])
        lb = d.get("lobby", {})
        lid, code = lb.get("id"), lb.get("code", "")
        check("rules: a new Big Air lobby has Big Air's defaults (Jam, 2 heats, best, contact off)",
              st == 200 and lb.get("settings", {}).get("rules") == courses.rules_default("bigair"))
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": big, "rules": {"format": "showoff",
                                                                                     "heats": 3, "contact": 1}}, tok[0])
        r = d.get("lobby", {}).get("settings", {}).get("rules", {})
        check("rules: Showoff over 3 heats", st == 200 and r.get("format") == "showoff" and r.get("heats") == 3)
        check("rules: a member cannot set them",
              call("PATCH", f"/v1/lobbies/{lid}/settings", {"rules": {}}, tok[1])[0] == 409)
        check("rules: a second rider joins the Showoff", call("POST", f"/v1/lobbies/{code}/join", {}, tok[1])[0] == 200)
        st, d = call("POST", f"/v1/lobbies/{code}/join", {}, tok[2])
        check("rules: a third rider cannot join a Showoff (409 full)", st == 409 and d.get("error") == "full")
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"rules": {"format": "jam", "heats": 9}}, tok[0])
        r = d.get("lobby", {}).get("settings", {}).get("rules", {})
        check("rules: heats kept to 1-3", st == 200 and r.get("heats") == 3 and r.get("format") == "jam")
        check("rules: the third joins the Jam", call("POST", f"/v1/lobbies/{code}/join", {}, tok[2])[0] == 200)
        check("rules: Showoff refused with three riders", call("PATCH", f"/v1/lobbies/{lid}/settings",
                                                              {"rules": {"format": "showoff"}}, tok[0])[0] == 409)
        fr = {"pack": -1, "location": 14, "engine": "", "title": "", "mode": 4}
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": fr, "rules": {"start": 9, "session": 1800,
                                                                                    "finish": 0, "heats": 3}}, tok[0])
        r = d.get("lobby", {}).get("settings", {}).get("rules", {})
        check("rules: Free Ride's start, timer, finish zones (no heats, no format)",
              st == 200 and (r.get("start"), r.get("session"), r.get("finish"), r.get("heats"), r.get("format"))
              == (9, 1800, 0, 1, ""))
        check("rules: Free Ride's lines",
              courses.rules_lines(r, "freeride") == ["freeride 1", "start 9", "session 1800",
                                                       "finish 0"])
        check("rules: a race's lines",
              courses.rules_lines(courses.rules_fit({"heats": 2, "race_score": "time"}, "race", 0), "race")
              == ["heats 2", "race_score time", "contact 1"])
        check("rules: a Slopestyle Jam's lines (no contact line: round PM)",
              courses.rules_lines(courses.rules_default("slopestyle"),
                                  "slopestyle") == ["format jam", "heats 1", "heat_score best"])
        check("rules: a Jam's contact is always off (round PM, fork issue #50)",
              courses.rules_fit({"format": "jam", "contact": 1}, "bigair", 8)["contact"] == 0
              and courses.rules_fit({"format": "showoff", "contact": 1}, "bigair", 8)["contact"] == 1)
        check("rules: AI riders, a race's only (round PM, fork issue #49)",
              courses.rules_fit({}, "race", 0)["ai"] == 1 and courses.rules_fit({"ai": 0}, "race", 0)["ai"] == 0
              and courses.rules_fit({"ai": 1}, "bigair", 8)["ai"] == 0
              and courses.rules_fit({"ai": 1}, "peakrace", 15)["ai"] == 0
              and courses.rules_log(courses.rules_fit({"ai": 0}, "race", 0), "race")[-1] == "AI riders off")
        check("rules: AI riders off by default on the backcountry's Race, the host's ai kept (round HUI, fork #83)",
              [courses.rules_fit({}, "race", x)["ai"] for x in (0, 7, 14, 15, 16, 22)] == [1, 1, 0, 0, 0, 1]
              and courses.rules_fit({"ai": 1}, "race", 16)["ai"] == 1
              and courses.rules_fit({"ai": 0}, "race", 0)["ai"] == 0
              and courses.rules_default("race", place=15)["ai"] == 0 and courses.rules_default("race")["ai"] == 1
              and courses.preset_settings("bcrace")["rules"]["ai"] == 0
              and courses.preset_settings("event=race/loc=14/ai=1")["rules"]["ai"] == 1)
        # round HL2: an event only on its own courses; the presets; the race server's check on a descriptor
        m2m = {"pack": -1, "location": 10, "engine": "", "title": "Much-2-Much", "mode": 0}
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": m2m, "event": "race"}, tok[0])
        check("courses: a Race on Much-2-Much (Big Air's) refused (409, the reason)",
              st == 409 and "doesn't run on Much-2-Much" in d.get("message", ""))
        check("courses: the lobby kept its Free Ride", core.S.lobbies[code].settings["track"]["location"] == 14)
        for bad, word in (({"pack": 0, "location": 0, "engine": "x", "title": "", "mode": 0}, "Track Packs"),
                          ({"pack": -1, "location": 17, "engine": "", "title": "", "mode": 4}, "not an online"),
                          ({"pack": -1, "location": 99, "engine": "", "title": "", "mode": 0}, "not an online")):
            st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": bad}, tok[0])
            check(f"courses: {word} refused", st == 409 and word in d.get("message", ""))
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": m2m, "event": "bigair"}, tok[0])
        check("courses: Big Air on Much-2-Much taken (event bigair)",
              st == 200 and d.get("lobby", {}).get("settings", {}).get("event") == "bigair")
        def desc(loc, path, ev):
            mode, event = courses.event_codes(ev, loc)
            return f"ssx3race 1\nlocation {loc}\npath {path}\nmode {mode}\nevent {event}\nhumans 1\nriders 1\n" + \
                ("freeride 1\n" if ev == "freeride" else "")
        check("courses: the descriptor check refuses a Race at 10 and Big Air at 0",
              races.descriptor_problem(desc(10, 2, "race")) and races.descriptor_problem(desc(0, 2, "bigair")))
        check("courses: the descriptor check takes each event's courses, 22, and path 1's anything",
              not any(races.descriptor_problem(desc(loc, 0 if e == "freeride" or e in courses.MARATHON else 2, e))
                      for e, locs in courses.EVENT_LOCATIONS.items()
                      for loc in locs + ([] if e in courses.MARATHON else [22]))
              and not races.descriptor_problem(desc(10, 1, "race")))
        pre = courses.preset_settings("bigair-showoff")
        check("presets: bigair-showoff", pre["track"]["location"] == 8 and pre["rules"]["format"] == "showoff")
        pre = courses.preset_settings("loc=12/format=showoff/heats=3/score=total/contact=0")
        check("presets: keys", (pre["track"]["location"], pre["rules"]["heats"], pre["rules"]["heat_score"],
                                pre["rules"]["contact"]) == (12, 3, "total", 0))
        for spec in ("event=race/loc=10", "loc=17", "colour=red", "event=halfpipe", "event=bcjam/loc=5"):
            try:
                courses.preset_settings(spec)
                check(f"presets: {spec} refused", False)
            except ValueError:
                pass
        # round EV (fork issue #19): the backcountry's three events, by its track's mode
        bc = {"pack": -1, "location": 15, "engine": "", "title": "", "mode": 0}
        check("backcountry: the track's mode names the event (0 Race, 1 Jam, 4 Free Ride; no mode: Free Ride)",
              [courses.track_event(dict(bc, mode=m)) for m in (0, 1, 4)] == ["race", "bcjam", "freeride"]
              and courses.track_event({"pack": -1, "location": 16}) == "freeride")
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": dict(bc, mode=1), "event": "bcjam",
                                                              "rules": {"format": "jam", "heats": 2}}, tok[0])
        r = d.get("lobby", {}).get("settings", {})
        check("backcountry: a Jam on Ruthless taken (event bcjam, Jam, 2 heats)",
              st == 200 and r.get("event") == "bcjam" and r.get("rules", {}).get("format") == "jam"
              and r.get("rules", {}).get("heats") == 2)
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": dict(bc, mode=0), "event": "bcjam"}, tok[0])
        check("backcountry: an event the track's mode does not name refused", st == 409)
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": dict(bc, mode=0), "event": "race"}, tok[0])
        r = d.get("lobby", {}).get("settings", {})
        check("backcountry: a Race on Ruthless taken (race rules: no format)",
              st == 200 and r.get("event") == "race" and r.get("rules", {}).get("format") == "")
        check("backcountry: the descriptor check takes a Race and a Jam at 14-16, not a Jam at 5 or a Race at 17",
              not any(races.descriptor_problem(desc(loc, 2, e)) for e in ("race", "bcjam")
                      for loc in courses.BACKCOUNTRY)
              and races.descriptor_problem(desc(5, 2, "bcjam")) and races.descriptor_problem(desc(17, 2, "race")))
        check("backcountry: the Jam's lines", courses.rules_lines(courses.rules_default("bcjam", "showoff"), "bcjam")
              == ["format showoff", "heats 1", "heat_score best", "contact 1"])
        pre = [courses.preset_settings(x) for x in ("bcrace", "bcjam", "bcjam-showoff", "loc=16")]
        check("backcountry: presets bcrace, bcjam, bcjam-showoff (Happiness), loc=16 (Free Ride)",
              [(x["track"]["location"], courses.track_event(x["track"]), x["rules"]["format"]) for x in pre]
              == [(14, "race", ""), (14, "bcjam", "jam"), (14, "bcjam", "showoff"), (16, "freeride", "")])
        two = [m[0] for m in core.S.lobbies[code].members][:2]
        port = core.S.port
        # (round HUI, fork issue #83: the backcountry's Race takes AI riders only when the host turns them on)
        texts = [races.Race(two, dict(bc, mode=m), None, {"ai": 1} if m == 0 else None).descriptor().splitlines()
                 for m in (0, 1)]
        bcdef = races.Race(two, dict(bc, mode=0), None).descriptor().splitlines()
        # round PM (fork issue #49): the lobby's AI riders off: no AI in a race's descriptor
        noai = races.Race(two, dict(bc, mode=0), None,
                          courses.rules_fit({"ai": 0}, "race", 15)).descriptor().splitlines()
        core.S.next_race, core.S.port = core.S.next_race - 4, port  # (not started: no race id or port spent)
        check("AI riders off: a Race's descriptor has no AI (ai 0, riders 2; round PM; round HUI: the backcountry "
              "Race's default)", all("ai 0" in x and "riders 2" in x and "humans 2" in x for x in (noai, bcdef)))
        # round DS: the humans' career uber tricks: an invalid rank is its defaults; "ubers" lines only with a race
        # server that takes them and every human's client having sent its own (a client before DS refuses the key)
        keep, port = (server_exe.SERVER_KEYS.get("ubers"), [a.ubers for a in two]), core.S.port
        gear.riders_of({"ubers": [[2, 2, 3, 3, 2, 10], [], [1, 2, 3, 3, 2, 9], [2, 2, 3, 3, 2], [2, 2, 3, 3, 2, 11],
                                  [2, 2, 3, True, 2, 9]]}, two[0])
        check("ubers: the riders' body's ranks kept when valid, else the defaults ([])",
              two[0].ubers == [[2, 2, 3, 3, 2, 10], [], [], [], [], []])
        server_exe.SERVER_KEYS["ubers"], two[0].ubers, two[1].ubers = True, [[2, 2, 3, 3, 2, 10]] * 6, None
        ur = races.Race(two, dict(bc, mode=0), None)
        lines = [ur.uber_lines()]
        two[1].ubers = [[]] * 6
        lines.append(ur.uber_lines())
        two[1].ubers = [[5, 4, 3, 2, 10, 2]] * 6
        lines.append([x for x in ur.descriptor().splitlines() if x.startswith("ubers")])
        server_exe.SERVER_KEYS["ubers"] = False
        lines.append(ur.uber_lines())
        core.S.next_race, core.S.port = core.S.next_race - 1, port  # (not started: no race id or port spent)
        server_exe.SERVER_KEYS["ubers"], (two[0].ubers, two[1].ubers) = keep[0], keep[1]
        check(f"ubers: the descriptor's lines (none while a client sent none, or for the defaults, or for a server "
              f"before DS) {lines}", lines == [[], ["ubers 0 2 2 3 3 2 10"],
                                               ["ubers 0 2 2 3 3 2 10", "ubers 1 5 4 3 2 10 2"], []])
        # round HB3 (fork issue #82): the drop-in start, only on the backcountry's Race, with a race server whose
        # drop-in is HB3's and every human's client on that server's build
        keep, port, sb = dict(server_exe.SERVER_KEYS), core.S.port, "0.8.2-alpha+0000ab3c"
        server_exe.SERVER_KEYS.update(dropin=True, dropin_heats=False, builds={sb})
        builds = [a.build for a in two]
        for a in two:
            a.build = sb

        def key(track, rules=None):
            r = races.Race(two, track, None, rules)
            core.S.next_race -= 1
            return [x for x in r.descriptor().splitlines() if x.startswith("dropin")]

        def has(track, rules=None):
            return key(track, rules) == ["dropin 1"]
        got = [has(dict(bc, mode=0)), has(dict(bc, location=14, mode=0)), has(dict(bc, location=16, mode=0)),
               has(dict(bc, mode=1)), has(dict(bc, mode=4)), has(dict(bc, location=0, mode=0)),
               has(dict(bc, mode=0, type="marathon"))]
        two[1].build = "0.8.1-alpha+aac82203"
        got.append(has(dict(bc, mode=0)))
        two[1].build = sb
        server_exe.SERVER_KEYS["dropin"] = False
        got.append(has(dict(bc, mode=0)))
        check(f"drop-in: dropin 1 on the backcountry's Race (15, 14, 16) only; not a Jam, Free Ride, a front-country "
              f"Race, a Marathon; not with a client of another build or a server without HB3's drop-in "
              f"{got}", got == [True, True, True] + [False] * 6)
        # round HB4 (0.8.3): a race server of round HB4 (DROPIN_HEATS_MARK): "dropin 2" for the backcountry's Race
        # (every heat) and the Marathon runs (Race, Jam, Showoff on each peak), only when every client is its build;
        # 0.8.2's server (HB3's mark alone) keeps "dropin 1" for the Race and none for the Marathon
        sb4 = "0.8.3-alpha+0000ab4c"
        server_exe.SERVER_KEYS.update(dropin=True, dropin_heats=True, builds={sb4})
        for a in two:
            a.build = sb4
        mt = dict(bc, type="marathon")
        got4 = [key(dict(bc, mode=0)), key(dict(bc, location=14, mode=0), {"heats": 3}),
                key(dict(bc, location=16, mode=0), {"heats": 2})]
        got4 += [key(dict(mt, location=x, mode=m)) for x in (14, 15, 16) for m in (0, 1)]
        got4.append(key(dict(mt, location=14, mode=1, format="showoff")))
        got4 += [key(dict(bc, mode=1)), key(dict(bc, mode=4)), key(dict(bc, location=0, mode=0)),
                 key(dict(mt, mode=4))]
        two[1].build = sb                               # a 0.8.2 client with a 0.8.3 race server: no key
        got4 += [key(dict(bc, mode=0)), key(dict(mt, location=14, mode=0))]
        for a in two:
            a.build = sb
        server_exe.SERVER_KEYS.update(dropin=True, dropin_heats=False, builds={sb})  # 0.8.2's race server and clients
        got4 += [key(dict(bc, mode=0), {"heats": 3}), key(dict(mt, location=14, mode=0)),
                 key(dict(mt, location=15, mode=1))]
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keep)
        for a, b in zip(two, builds):
            a.build = b
        core.S.port = port
        want4 = [["dropin 2"]] * 10 + [[]] * 6 + [["dropin 1"], [], []]
        check(f"drop-in (round HB4): dropin 2 on the backcountry's Race (15; 14 of 3 heats; 16 of 2) and each Marathon "
              f"run (Race, Jam on 14, 15, 16; a Showoff) with an HB4 server and clients; none for a Jam, Free Ride, a "
              f"front-country Race, the Marathon's Free Ride, a 0.8.2 client; 0.8.2's server: dropin 1 for the Race "
              f"only {got4}", got4 == want4)
        # round DT (0.9.2, fork issue #102): a race server of round DT (DROPIN_TRICK_MARK): "dropin 3" for the
        # backcountry's trick event (Jam and Showoff, 1-3 heats, on 14, 15, 16) when every client is its build; the
        # Race and the Marathon keep "dropin 2"; none for a front-country trick event, Free Ride, a Track Packs track,
        # a 0.9.1 client, or a 0.9.1 race server (HB4's marks alone: the trick event's own start, the Race's dropin 2)
        keep, port, sb5 = dict(server_exe.SERVER_KEYS), core.S.port, "0.9.2-alpha+0000ab5d"
        server_exe.SERVER_KEYS.update(dropin=True, dropin_heats=True, dropin_trick=True, builds={sb5})
        for a in two:
            a.build = sb5
        got5 = [key(dict(bc, location=x, mode=1), {"heats": h}) for x, h in ((14, 1), (15, 2), (16, 3))]
        got5 += [key(dict(bc, location=x, mode=1, format="showoff"), {"heats": h}) for x, h in ((14, 3), (16, 1))]
        got5 += [key(dict(bc, location=14, mode=0), {"heats": 3}), key(dict(mt, location=14, mode=1)),
                 key(dict(mt, location=16, mode=0))]
        got5 += [key(dict(bc, location=x, mode=1)) for x in (5, 8, 11)] + [key(dict(bc, location=14, mode=4))]
        pr = races.Race(two, dict(bc, location=14, mode=1), None)
        core.S.next_race -= 1
        got5.append(pr.dropin_lines({"pack": 0, "engine": "x"}, 6))     # a Track Packs track's row
        two[1].build = sb4                              # a 0.9.1 client with a 0.9.2 race server
        got5 += [key(dict(bc, location=14, mode=1)), key(dict(bc, location=16, mode=1, format="showoff"))]
        two[1].build = sb5
        server_exe.SERVER_KEYS["dropin_trick"] = False  # a 0.9.1 race server (HB4's marks alone)
        got5 += [key(dict(bc, location=14, mode=1)), key(dict(bc, location=14, mode=0))]
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keep)
        for a, b in zip(two, builds):
            a.build = b
        core.S.port = port
        want5 = [["dropin 3"]] * 5 + [["dropin 2"]] * 3 + [[]] * 4 + [[]] + [[], []] + [[], ["dropin 2"]]
        check(f"drop-in (round DT): dropin 3 on the backcountry's Jam (14 of 1 heat, 15 of 2, 16 of 3) and Showoff "
              f"(14, 16) with a DT server and clients; the Race and the Marathon dropin 2; none for a front-country "
              f"trick event (5, 8, 11), Free Ride, a Track Packs track, a 0.9.1 client; a 0.9.1 server: none for the "
              f"Jam, dropin 2 for the Race {got5}", got5 == want5)
        check("backcountry: a Race's descriptor with AI riders on (path 2, mode 0, event 0, 4 AI) and a Jam's (mode 6, "
              "event 5, no AI)",
              all(x in texts[0] for x in ("location 15", "path 2", "mode 0", "event 0", "ai 4", "riders 6"))
              and all(x in texts[1] for x in ("location 15", "path 2", "mode 6", "event 5", "ai 0", "riders 2")))
        # round FC (fork issue #27): Free Ride on every SSX 3 course, by the course's track mode 4
        crs = {"pack": -1, "location": 8, "engine": "", "title": "", "mode": 4}
        check("courses' Free Ride: mode 4 names it at 0, 5, 8, 11; the courses' own modes their events",
              [courses.track_event(dict(crs, location=x)) for x in (0, 5, 8, 11)] == ["freeride"] * 4
              and [courses.track_event(dict(crs, location=x, mode=m)) for x, m in ((0, 0), (5, 1), (8, 2), (13, 1))]
              == ["race", "slopestyle", "bigair", "superpipe"])
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": crs, "event": "freeride",
                                                              "rules": {"start": 3, "session": 300, "finish": 1}},
                     tok[0])
        r = d.get("lobby", {}).get("settings", {})
        check("courses' Free Ride: taken on Crow's Nest (the start the course's gate: -1; the timer kept)",
              st == 200 and r.get("event") == "freeride" and (r.get("rules", {}).get("start"),
                                                             r.get("rules", {}).get("session")) == (-1, 300))
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"rules": {"finish": 0}}, tok[0])
        check("courses' Free Ride: the finish zones switch off on a course too (round FZ, fork issue #80)",
              st == 200 and d.get("lobby", {}).get("settings", {}).get("rules", {}).get("finish") == 0
              and courses.rules_fit({"finish": 0}, "freeride", 15)["finish"] == 0
              and courses.rules_fit({"finish": 0}, "freeride", 22)["finish"] == 0
              and courses.rules_fit({"finish": 1}, "freeride", 8)["finish"] == 1)
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"rules": {"finish": 1}}, tok[0])
        st, d = call("PATCH", f"/v1/lobbies/{lid}/settings", {"track": dict(crs, mode=2), "event": "freeride"},
                     tok[0])
        check("courses' Free Ride: refused on a course track whose mode names its own event", st == 409)
        port = core.S.port
        text = races.Race([m[0] for m in core.S.lobbies[code].members][:3], crs, None,
                          courses.rules_fit({"session": 300}, "freeride", 8)).descriptor().splitlines()
        core.S.next_race, core.S.port = core.S.next_race - 1, port  # (not started: no race id or port spent)
        check("courses' Free Ride: the descriptor (path 0, mode 4, event 12, no AI, the gate, the timer)",
              all(x in text for x in ("location 8", "path 0", "mode 4", "event 12", "ai 0", "riders 3",
                                      "freeride 1", "start -1", "session 300", "finish 1")))
        check("courses' Free Ride: the descriptor check takes it at 0-13, not at 99",
              not any(races.descriptor_problem(desc(loc, 0, "freeride")) for loc in range(14))
              and races.descriptor_problem(desc(5, 0, "race")) is None
              and races.descriptor_problem(desc(99, 0, "freeride")))
        pre = [courses.preset_settings(x) for x in ("freeride-race", "freeride-bigair", "event=freeride/loc=11")]
        check("courses' Free Ride: presets freeride-race (Snow Jam), freeride-bigair, event=freeride/loc=11",
              [(x["track"]["location"], courses.track_event(x["track"]), x["rules"]["start"]) for x in pre]
              == [(0, "freeride", -1), (8, "freeride", -1), (11, "freeride", -1)])
        # round TB (fork issue #26): the track table decides: every row's modes taken, every other mode refused (a
        # lobby of two, so Showoff is open); a track's type; a mode the row lacks (mode_problem); presets' mode=
        tb = [call("POST", "/v1/auth/dev", {"name": n})[1].get("access", "") for n in ("tableA", "tableB")]
        st, d = call("POST", "/v1/lobbies", {"settings": {"track": {"pack": -1, "location": 0}}}, tb[0])
        tlid, tcode = d.get("lobby", {}).get("id"), d.get("lobby", {}).get("code", "")
        check("table: a lobby of two", call("POST", f"/v1/lobbies/{tcode}/join", {}, tb[1])[0] == 200)
        foreign = {"race": "race", "jam": "slopestyle", "showoff": "slopestyle", "freeride": "freeride"}
        took = bad = 0
        for c in courses.COURSES:
            for m in courses.MODES:
                ev = courses.TYPE_EVENTS[c.type].get(m) or foreign[m]
                if ev == foreign[m] and m not in c.modes and c.type == "slopestyle":
                    ev = "bigair"           # (a trick event that is not the course's own)
                t = {"pack": -1, "location": c.location, "engine": "", "title": f"row {c.location}",
                     "mode": courses.pack_mode(ev), "type": c.type}
                st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings",
                             {"track": t, "event": ev, "rules": {"format": "showoff" if m == "showoff" else "jam"}},
                             tb[0])
                got = d.get("lobby", {}).get("settings", {})
                ok = (st == 200 and courses.lobby_mode(got.get("event"), got.get("rules", {}).get("format")) == m
                      and got.get("track", {}).get("type") == c.type) if m in c.modes else st == 409
                took += st == 200
                bad += not ok
        check(f"table: each row's modes taken, the rest refused ({took} taken, {bad} wrong)",
              bad == 0 and took == sum(len(c.modes) for c in courses.COURSES))
        bc14 = {"pack": -1, "location": 14, "engine": "", "title": "Happiness", "mode": 0}
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(bc14, type="slopestyle"),
                                                               "event": "race"}, tb[0])
        check("table: a type with no row there refused (409)", st == 409 and "not a Slopestyle" in d.get("message", ""))
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(bc14, type="nope")}, tb[0])
        check("table: an unknown type refused (400)", st == 400)
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": bc14, "event": "race"}, tb[0])
        check("table: no type (a client before TB): the location's row (backcountry), its Race",
              st == 200 and d.get("lobby", {}).get("settings", {}).get("track", {}).get("type") == "backcountry"
              and d.get("lobby", {}).get("settings", {}).get("event") == "race")
        rb = {"pack": -1, "location": 5, "engine": "", "title": "R&B", "mode": 1, "type": "slopestyle"}
        keep = courses.COURSES[5]
        courses.COURSES[5] = courses.Course(5, "slopestyle", 1, ("jam",))  # (a row with Jam only, for the check)
        try:
            st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings",
                         {"track": rb, "event": "slopestyle", "rules": {"format": "showoff"}}, tb[0])
            check("table: a mode the row lacks refused (Showoff on a Jam-only R&B: 409, the reason)",
                  st == 409 and d.get("message") == "Showoff doesn't run on R&B.")
            st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings",
                         {"track": rb, "event": "slopestyle", "rules": {"format": "jam"}}, tb[0])
            check("table: ... and its Jam taken", st == 200)
        finally:
            courses.COURSES[5] = keep
        pre = [courses.preset_settings(x) for x in ("loc=5/mode=showoff", "loc=14/mode=jam", "loc=14", "loc=10",
                                                    "loc=0/mode=freeride")]
        check("table: presets with mode= (R&B Showoff, Happiness Jam, Snow Jam's Free Ride: round FC's); loc=14 Free "
              "Ride, loc=10 Big Air Jam",
              [(x["track"]["location"], courses.track_event(x["track"]), x["rules"]["format"], x["track"]["type"])
               for x in pre] == [(5, "slopestyle", "showoff", "slopestyle"), (14, "bcjam", "jam", "backcountry"),
                                 (14, "freeride", "", "backcountry"), (10, "bigair", "jam", "bigair"),
                                 (0, "freeride", "", "race")])
        for spec in ("loc=0/mode=jam", "loc=5/mode=race", "loc=0/mode=solo"):
            try:
                courses.preset_settings(spec)
                check(f"table: preset {spec} refused", False)
            except ValueError:
                pass
        # round MR (fork issue #24): the Marathon runs (the table's Marathon rows; the lobby of two above)
        mt = {"pack": -1, "location": 15, "engine": "", "title": "Peak 2", "mode": 0, "type": "marathon"}
        check("marathon: a Marathon track's mode names the run (0 Race, 1 Jam / Showoff, 4 Free Ride)",
              [courses.track_event(dict(mt, mode=m)) for m in (0, 1, 4)] == ["peakrace", "peakjam", "freeride"])
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(mt, mode=0), "event": "peakrace",
                                                               "rules": {"heats": 3}}, tb[0])
        r = d.get("lobby", {}).get("settings", {})
        check("marathon: a Marathon Race from Ruthless taken (one heat, no format)",
              st == 200 and r.get("event") == "peakrace" and r.get("rules", {}).get("heats") == 1
              and r.get("rules", {}).get("format") == "")
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(mt, mode=1), "event": "peakjam",
                                                               "rules": {"format": "showoff", "heats": 2}}, tb[0])
        r = d.get("lobby", {}).get("settings", {})
        check("marathon: a Marathon Showoff from Ruthless taken (one heat); the rules' lines",
              st == 200 and r.get("event") == "peakjam" and r.get("rules", {}).get("format") == "showoff"
              and r.get("rules", {}).get("heats") == 1
              and courses.rules_lines(r.get("rules", {}), "peakjam") == ["format showoff", "heats 1", "heat_score best",
                                                                         "contact 1"]
              and courses.rules_lines(courses.rules_fit({}, "peakrace", 15), "peakrace") == ["heats 1", "contact 1"])
        st, d = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(mt, mode=0), "event": "peakjam"}, tb[0])
        st2, _ = call("PATCH", f"/v1/lobbies/{tlid}/settings", {"track": dict(mt, location=5), "event": "peakrace"},
                      tb[0])
        check("marathon: a run the track's mode does not name, and a Marathon track at 5, refused",
              st == 409 and st2 == 409)
        pre = [courses.preset_settings(x) for x in ("peak1race", "peak2race", "allpeaksjam", "peak1showoff")]
        check("marathon: presets peak1race, peak2race, allpeaksjam, peak1showoff",
              [(x["track"]["location"], x["track"]["type"], courses.track_event(x["track"]), x["rules"]["format"])
               for x in pre] == [(14, "marathon", "peakrace", ""), (15, "marathon", "peakrace", ""),
                                 (16, "marathon", "peakjam", "jam"), (14, "marathon", "peakjam", "showoff")])
        port = core.S.port
        two = [m[0] for m in core.S.lobbies[tcode].members][:2]
        runs = [races.Race(two, dict(mt, mode=m), None) for m in (0, 1)]
        texts = [r.descriptor().splitlines() for r in runs]
        core.S.next_race, core.S.port = core.S.next_race - 2, port  # (not started: no race id or port spent)
        check("marathon: the race server's limit is the run's clock and 10 min (Peak 2 Race 55, Peak 2 Jam 22); every "
              "run has its clock (round MH)",
              [r.limit_minutes() for r in runs] == [55.0, 22.0]
              and set(courses.MARATHON_CLOCK) == {(e, loc) for e in courses.MARATHON for loc in courses.BACKCOUNTRY})
        keep = dict(server_exe.SERVER_KEYS)             # round DR2: a Race on a server that ends it itself
        port, limits = core.S.port, []
        for has in (True, False):
            server_exe.SERVER_KEYS["finish_clock"] = has
            for spec in ({}, {"heats": 3}, {"format": "jam"}):
                tr = {"pack": -1, "location": 8 if spec.get("format") else 0, "engine": "", "title": "",
                      "mode": 2 if spec.get("format") else 0}
                limits.append(round(races.Race(two, tr, None, spec).limit_minutes(), 2))
        core.S.next_race, core.S.port = core.S.next_race - len(limits), port
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keep)
        check(f"round DR2: a Race's limit: its server's 15:03 a heat and 5; else, and a Jam's, 12 a heat ({limits})",
              limits == [20.05, 50.15, 24.0, 12.0, 36.0, 24.0])
        check("marathon: a Race's descriptor (path 0, mode 5, event 7, no AI) and a Jam's (mode 6, event 10)",
              all(x in texts[0] for x in ("location 15", "path 0", "mode 5", "event 7", "ai 0", "riders 2"))
              and all(x in texts[1] for x in ("location 15", "path 0", "mode 6", "event 10", "ai 0", "riders 2")))
        check("marathon: the descriptor check takes each run at its start, refuses another start, AI, heats, path 2",
              not any(races.descriptor_problem(desc(loc, 0, e)) for e in courses.MARATHON
                      for loc in courses.BACKCOUNTRY)
              and races.descriptor_problem(desc(14, 0, "peakrace").replace("event 6", "event 7"))
              and races.descriptor_problem(desc(14, 0, "peakrace") + "ai 2\n")
              and races.descriptor_problem(desc(16, 0, "peakjam") + "heats 2\n")
              and races.descriptor_problem(desc(14, 2, "peakrace")))
        # round SJ: one human, every format a private lobby offers: the start is refused only where the race server
        # would refuse it (Showoff), in the player's words; else it reaches the race server (503: no --exe here)
        keys = dict(server_exe.SERVER_KEYS)
        server_exe.SERVER_KEYS.update(ol1a=True, jam=True, jam_two=False)  # (a race server of round SJ)
        solo = call("POST", "/v1/auth/dev", {"name": "soloA"})[1].get("access", "")
        st, d = call("POST", "/v1/lobbies", {"settings": {"track": {"pack": -1, "location": 0}}}, solo)
        slid, scode = d.get("lobby", {}).get("id"), d.get("lobby", {}).get("code", "")
        refuse = "Showoff is a 1v1: exactly 2 riders."
        took, wrong = 0, []
        for spec, want in (("race", None), ("loc=0/ai=0", None), ("bcrace", None), ("freeride", None),
                           ("freeride-race", None), ("freeride-bigair", None), ("slopestyle", None), ("bigair", None),
                           ("superpipe", None), ("bcjam", None), ("peak1race", None), ("peak2race", None),
                           ("allpeaksrace", None), ("peak1jam", None), ("peak2jam", None), ("allpeaksjam", None),
                           ("loc=16", None), ("slopestyle-showoff", refuse), ("bigair-showoff", refuse),
                           ("superpipe-showoff", refuse), ("bcjam-showoff", refuse), ("peak1showoff", refuse)):
            pre = courses.preset_settings(spec)
            st1, _ = call("PATCH", f"/v1/lobbies/{slid}/settings", {"track": pre["track"], "rules": pre["rules"],
                                                                    "event": courses.track_event(pre["track"])}, solo)
            call("POST", f"/v1/lobbies/{slid}/ready", {"ready": True}, solo)
            st, d = call("POST", f"/v1/lobbies/{slid}/start", {}, solo)
            lb1 = core.S.lobbies[scode]
            port = core.S.port
            r1 = races.Race([lb1.members[0][0]], lb1.settings["track"], lb1, lb1.settings["rules"])
            core.S.next_race, core.S.port = core.S.next_race - 1, port  # (not started: no race id or port spent)
            dp = races.descriptor_problem(r1.descriptor())
            ok = st1 == 200 and ((st == 503 and d.get("error") == "no_server" and dp is None) if want is None
                                 else (st == 409 and d.get("message") == want and dp is not None
                                       and "takes exactly 2 humans" in dp))
            took += ok and want is None
            if not ok:
                wrong.append(f"{spec}: {st1} {st} {d.get('message')} / {dp}")
        check(f"solo: Race (AI on, off), Free Ride, every Jam (Marathon's too) start alone; every Showoff refused in "
              f"words ({took} taken; wrong: {'; '.join(wrong) or 'none'})", not wrong and took == 17)
        # one table: the race server's kLineups (pc/net/format.cpp, beside this file in the fork) has LINEUPS' rows
        src = os.path.join(core.HERE, "..", "..", "pc", "net", "format.cpp")
        if os.path.exists(src):
            m = re.search(r"const Lineup kLineups\[\] = \{(.*?)\n\};", open(src, encoding="utf-8").read(), re.S)
            rows = [(f, int(lo), int(hi), int(ai)) for f, lo, hi, ai in
                    re.findall(r"\{kPcRaceFormat(\w+),\s*(\d+),\s*(\d+),\s*(\d)\}", m.group(1) if m else "")]
            mine = [(f.capitalize() or "None", lo, hi, int(ai)) for f, (lo, hi, ai, _) in races.LINEUPS.items()]
            check(f"lineups: the race server's table equals the hub's ({rows} / {mine})", rows == mine)
        else:
            print(f"lineups: no {src} here (not the fork's tree): the comparison with the server's table is skipped")
        check("lineups: Quick Match takes two humans for every format (round MF: a Race too; a lobby's starts alone)",
              races.LINEUPS["jam"][3] == 2 and races.LINEUPS["showoff"][3] == 2 and races.LINEUPS[""][3] == 2)
        server_exe.SERVER_KEYS["jam_two"] = True  # a race server before round SJ: its Jam 2-6 only
        jam1 = desc(6, 2, "slopestyle") + "format jam\n"
        check("lineups: an older race server's Jam: 2-6 (the start's words, its descriptor refused)",
              races.lineup_problem("jam", 1) == "Jam takes 2-6 riders on this game server."
              and races.lineup_problem("jam", 2) is None and races.descriptor_problem(jam1))
        server_exe.SERVER_KEYS.clear()
        server_exe.SERVER_KEYS.update(keys)
        check("lineups: the descriptor check: a Jam of 1 and 6, not 7 or with AI; Showoff of 2 only",
              races.descriptor_problem(jam1) is None and races.descriptor_problem(jam1 + "humans 6\nriders 6\n") is None
              and races.descriptor_problem(jam1 + "humans 7\nriders 7\n")
              and races.descriptor_problem(jam1 + "ai 1\nriders 2\n")
              and races.descriptor_problem(desc(6, 2, "slopestyle") + "format showoff\nhumans 2\nriders 2\n") is None
              and races.descriptor_problem(desc(6, 2, "slopestyle") + "format showoff\n"))
        check("lineups: a race server's refusal in words (race.results' reason)",
              races.refusal_words("format jam takes 2-6 humans and no AI (humans 1, ai 0, mission 0, riders 1)")
              == "The game server can't run this event: Jam needs 2-6 riders there."
              and races.refusal_words("format showoff takes exactly 2 humans and no AI (humans 1, ai 0)")
              == races.refusal_words("format showoff is a 1v1: exactly 2 humans and no AI (humans 1)")
              == "The game server can't run this event: Showoff is a 1v1, exactly 2 riders."
              and races.refusal_words("format jam: location 3 is not a Slopestyle course")
              == "The game server can't run this event with these settings."
              and all(len(races.refusal_words(x)) < 96 for x in ("format jam takes 2-6 humans", "format showoff takes "
                                                                 "exactly 2 humans", "x")))
        call("POST", f"/v1/lobbies/{slid}/leave", {}, solo)
        # six humans: the descriptor every member gets carries the lobby's rules (the text only: no server started)
        six = [call("POST", "/v1/auth/dev", {"name": f"six{i}"})[1].get("access", "") for i in range(6)]
        st, d = call("POST", "/v1/lobbies", {"settings": {"track": {"pack": -1, "location": 2, "engine": "",
                                                                    "title": "", "mode": 0},
                                                          "rules": {"heats": 3, "race_score": "time", "contact": 0}}},
                     six[0])
        code6 = d.get("lobby", {}).get("code", "")
        joined = [call("POST", f"/v1/lobbies/{code6}/join", {}, k)[0] for k in six[1:]]
        lb6 = core.S.lobbies.get(code6)
        ok = st == 200 and joined == [200] * 5 and lb6 is not None and len(lb6.members) == 6
        if ok:
            port = core.S.port
            race6 = races.Race([m[0] for m in lb6.members], lb6.settings["track"], lb6, lb6.settings["rules"])
            core.S.next_race, core.S.port = core.S.next_race - 1, port  # (not started: no race id or port spent)
            text = race6.descriptor().splitlines()
            ok = "humans 6" in text and "ai 0" in text and "riders 6" in text and \
                all(x in text or not server_exe.SERVER_KEYS.get("ol1a")
                    for x in ("heats 3", "race_score time", "contact 0"))
        check("rules: six humans' race descriptor carries the lobby's rules", ok)
        check("end: refused with no match under way", call("POST", f"/v1/lobbies/{lid}/end", {}, tok[0])[0] == 409)
        check("end: refused for a member", call("POST", f"/v1/lobbies/{lid}/end", {}, tok[1])[0] == 409)
    finally:
        sys.stdout = real
        httpd.shutdown()
    logged = out.getvalue()
    check("no token in the log", not any(s in logged for s in secrets_seen))
    for f in fails:
        print("auth self-test FAILED:", f)
    print(f"auth self-test: {'OK' if not fails else 'FAILED'} ({len(secrets_seen)} tokens issued, none logged)")
    return 1 if fails else 0
