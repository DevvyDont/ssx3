"""The website's internal API."""
import http.server
import json
import os
import shutil
import socket
import stat
import sys
import tempfile
import threading
import urllib.error
import urllib.parse
import urllib.request

from .. import accounts, core, courses, discord_signin, fixture, http_server, internal_api, records, signin


def internal_self_test():
    """Round LB2 (fork issue #20; WEB.md 3.5 H6): the fixture (built twice: the same data) and the internal API on
    it over a real Unix socket: the socket (off without a secret or with a short one, a file in the way, a stale
    socket replaced, 0660); the bearer (none, wrong: the same 401); writes off (403 writes_off); a write's headers
    (X-Actor, X-Reason, X-Request-Id; 400 actor_required); an unknown body field; every endpoint's answer and its
    main errors; the records the same as /v1's (bodies and ETags; 304); the fixture's cases (a deleted, a renamed, a
    banned rider; more than 50 rows, a tie, an empty board; two epochs; a removed and a restored run; AI and DNF
    riders; a heats event); idempotent writes; the invite's code never in the log."""
    import http.client
    import io
    if internal_api.InternalServer is None:
        print("internal self-test: skipped (no Unix sockets here)")
        return 0
    tmp = tempfile.mkdtemp(prefix="ssx3_internal_test_")
    keep = {k: getattr(core.ARGS, k) for k in ("state", "crash_dir", "name_cooldown", "alpha", "builds", "data", "rate",
                                         "internal_sock", "internal_secret", "internal_writes", "test_force_event")}
    out, real = io.StringIO(), sys.stdout
    fails = []
    srv = httpd = None
    secret = "s3cret-" + "ab" * 20

    def check(what, cond):
        if not cond:
            fails.append(what)

    class Unix(http.client.HTTPConnection):
        def __init__(self, path):
            super().__init__("localhost", timeout=10)
            self.path_ = path

        def connect(self):
            self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            self.sock.settimeout(10)
            self.sock.connect(self.path_)

    sock = os.path.join(tmp, "internal.sock")

    def call(method, path, body=None, token=secret, actor="1001", reason="a%20test", headers=None):
        h = {} if token is None else {"Authorization": "Bearer " + token}
        if method != "GET":
            h.update({k: v for k, v in (("X-Actor", actor), ("X-Reason", reason)) if v is not None})
        h.update(headers or {})
        c = Unix(sock)
        try:
            c.request(method, path, body=None if body is None else (body if isinstance(body, bytes)
                                                                     else json.dumps(body).encode()), headers=h)
            resp = c.getresponse()
            raw = resp.read()
        finally:
            c.close()
        try:
            data = json.loads(raw) if raw else None
        except ValueError:
            data = None
        return resp.status, data, resp.headers

    def v1(path):
        with urllib.request.urlopen(f"http://127.0.0.1:{httpd.server_address[1]}{path}", timeout=5) as resp:
            return json.loads(resp.read()), resp.headers.get("ETag")

    try:
        # 1. the fixture, twice: the same state file, the same rows
        fa, fb = os.path.join(tmp, "a"), os.path.join(tmp, "b")
        fixture.records_fixture(fa)
        fixture.records_fixture(fb)
        import sqlite3

        def dump(d):
            db = sqlite3.connect(os.path.join(d, "state", "results.db"))
            try:
                return list(db.iterdump())
            finally:
                db.close()
        with open(os.path.join(fa, "state", "hub_state.json"), "rb") as f1, \
                open(os.path.join(fb, "state", "hub_state.json"), "rb") as f2:
            check("fixture: deterministic (state, records)", f1.read() == f2.read() and dump(fa) == dump(fb))
        sys.stdout = out
        # 2. a hub on it (as `--state DIR/state/hub_state.json --crash-dir DIR/crash`)
        core.S = core.State()
        core.ARGS.state, core.ARGS.crash_dir = os.path.join(fa, "state", "hub_state.json"), os.path.join(fa, "crash")
        core.ARGS.name_cooldown, core.ARGS.alpha, core.ARGS.builds, core.ARGS.data = fixture.FIXTURE_COOLDOWN, False, "", ""
        core.ARGS.test_force_event, core.ARGS.rate = None, (1000.0, 1000.0)
        accounts.load_state()
        records.RECORDS = records.Records(os.path.join(fa, "state", "results.db"), "alpha")
        httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), http_server.Handler)
        httpd.daemon_threads = True
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        # 3. the socket: off without a secret, with a short one, with a file in its way; a stale socket replaced
        sf = os.path.join(tmp, "secret.env")
        core.ARGS.internal_sock, core.ARGS.internal_secret, core.ARGS.internal_writes = sock, sf, True
        for text in ("# none\n", "SSX3_INTERNAL_SECRET=short\n"):
            with open(sf, "w") as f:
                f.write(text)
            check(f"socket: off ({text.strip()})", internal_api.internal_start() is None and not os.path.exists(sock))
        with open(sf, "w") as f:
            f.write(f"DISCORD_CLIENT_ID=1\nSSX3_INTERNAL_SECRET=\"{secret}\"\n")
        open(sock, "w").close()
        check("socket: a file in the way: off", internal_api.internal_start() is None and os.path.isfile(sock))
        os.remove(sock)
        stale = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        stale.bind(sock)
        stale.close()
        srv = internal_api.internal_start()
        check("socket: a stale socket replaced, 0660", srv is not None and stat.S_IMODE(os.stat(sock).st_mode) == 0o660)
        # 4. the bearer; writes off; a write's headers; an unknown field
        st1, d1, _ = call("GET", "/i/v1/status", token=None)
        st2, d2, _ = call("GET", "/i/v1/status", token="wrong")
        check("auth: none and a wrong one: the same 401", st1 == st2 == 401 and d1 == d2
              and d1.get("error") == "unauthorized")
        # round P12b: --internal-uid: another uid's connection is closed with no answer; its own uid's is answered
        core.ARGS.internal_uid = [os.getuid() + 1]
        try:
            call("GET", "/i/v1/status")
            closed = False
        except (http.client.HTTPException, OSError):
            closed = True
        core.ARGS.internal_uid = [os.getuid()]
        st3 = call("GET", "/i/v1/status")[0]
        core.ARGS.internal_uid = []
        check(f"--internal-uid: another uid closed at once, its own answered ({st3})", closed and st3 == 200)
        st, d, _ = call("GET", "/i/v1/status")
        check("status", st == 200 and d["internal_writes"] is True and d["records"]["epoch"] == "alpha"
              and d["achievements"] == 1 and d["accounts"] == 60 and d["maintenance"]["on"] is False and "status" in d)
        internal_api.INTERNAL["writes"] = False
        st, d, _ = call("POST", "/i/v1/accounts/1002/kick")
        check("writes off: 403 writes_off", st == 403 and d["error"] == "writes_off")
        internal_api.INTERNAL["writes"] = True
        check("write: no X-Actor", call("POST", "/i/v1/accounts/1002/kick", actor=None)[1]["error"] == "actor_required")
        check("write: no X-Reason", call("POST", "/i/v1/accounts/1002/kick", reason=None)[1]["error"]
              == "actor_required")
        for a, rsn, rid in (("ops", "x", None), ("1001", "%0Aline", None), ("1001", "x" * 201, None),
                            ("1001", "%FF", None), ("1001", "%20", None), ("1001", "x", "bad id!")):
            st, d, _ = call("POST", "/i/v1/accounts/1002/kick", actor=a, reason=rsn,
                            headers={"X-Request-Id": rid} if rid else None)
            check(f"write: bad headers ({a!r}, {rsn[:8]!r}, {rid!r}) 400", st == 400 and d["error"] == "bad_request")
        st, d, _ = call("PUT", "/i/v1/maintenance", {"message": "x", "junk": 1})
        check("write: an unknown field 400", st == 400 and d["error"] == "bad_request")
        # 5. accounts: the list (keyset), one, by Discord id, by name
        st, d, _ = call("GET", "/i/v1/accounts?limit=2")
        st2, d2, _ = call("GET", "/i/v1/accounts?limit=2&after=" + (d or {}).get("next", ""))
        check("accounts: keyset pages", st == 200 and [a["id"] for a in d["items"]] == [1001, 1002]
              and [a["id"] for a in d2["items"]] == [1003, 1004] and d["items"][0]["discord_id"])
        st, d, _ = call("GET", "/i/v1/accounts?query=slope5&limit=100")
        check("accounts: the query", [a["name"] for a in d["items"]] == [f"Slope{i}" for i in range(50, 55)]
              and d["next"] is None)
        st, d, _ = call("GET", "/i/v1/accounts/1001")
        acc = (d or {}).get("account", {})
        check("account: one (two devices, no hash, no Discord)", st == 200 and len(acc.get("families", [])) == 2
              and "discord_id" not in acc and "current" not in json.dumps(acc))
        rd = acc.get("riders", [])                # round RD: the Riders list, rank order, with the characters' names
        check("account: its Riders list", len(rd) == 6 and len({r["character"] for r in rd}) == 6
              and all(r["name"] == courses.NAMES[r["character"]] for r in rd)
              and [r["character"] for r in rd] == core.S.accounts[1001].riders)
        check("account: errors", call("GET", "/i/v1/accounts/999")[0] == 404
              and call("GET", "/i/v1/accounts/x")[0] == 400)
        check("by-discord", call("GET", "/i/v1/accounts/by-discord/100000000000001001")[1] == {"status": "ok",
                                                                                              "id": 1001}
              and call("GET", "/i/v1/accounts/by-discord/100000000000001005")[1] == {"status": "banned", "id": 1005}
              and call("GET", "/i/v1/accounts/by-discord/100000000000009999")[1] == {"status": "banned"}
              and call("GET", "/i/v1/accounts/by-discord/5")[1] == {"status": "none"})
        check("by-name", call("GET", "/i/v1/accounts/by-name/zEPHYR")[1] == {"status": "ok", "id": 1001,
                                                                            "name": "Zephyr"}
              and call("GET", "/i/v1/accounts/by-name/Hailstorm")[1]["status"] == "banned"
              and call("GET", "/i/v1/accounts/by-name/Gone_Rider")[1] == {"status": "none"}
              and call("GET", "/i/v1/accounts/by-name/Glacier")[1] == {"status": "none"})
        # 6. names and the rename (H3: name_verdict, the check PUT /v1/me/name uses)
        words = {n: call("GET", f"/i/v1/names/{n}")[1].get("status") for n in ("Fresh", "zephyr", "admin", "a")}
        cd = call("GET", "/i/v1/names/Glacier2?account=1004")[1]
        check("names: free, taken, reserved, invalid, cooldown", words == {"Fresh": "free", "zephyr": "taken",
                                                                          "admin": "reserved", "a": "invalid"}
              and cd["status"] == "cooldown" and cd["until"] and call("GET", "/i/v1/names/Kestrel")[1]["suggestions"])
        st, d, _ = call("PUT", "/i/v1/accounts/1004/name", {"name": "Glacier2"})
        check("rename: cooldown 409", st == 409 and d["error"] == "cooldown" and d["until"])
        st, d, _ = call("PUT", "/i/v1/accounts/1004/name", {"name": "Zephyr", "force": True})
        check("rename: taken 409", st == 409 and d["error"] == "taken" and d["suggestions"])
        check("rename: invalid 400, reserved 409", call("PUT", "/i/v1/accounts/1004/name", {"name": "a b"})[0] == 400
              and call("PUT", "/i/v1/accounts/1004/name", {"name": "Staff1", "force": True})[1]["error"]
              == "reserved")
        st, d, _ = call("PUT", "/i/v1/accounts/1004/name", {"name": "Glacier2", "force": True})
        st2, d2, _ = call("PUT", "/i/v1/accounts/1004/name", {"name": "Glacier2", "force": True})
        check("rename: forced, then the same (changed false)", st == 200 and d["changed"] is True
              and d["account"]["name"] == "Glacier2" and st2 == 200 and d2["changed"] is False)
        check("rename: a missing name 400", call("PUT", "/i/v1/accounts/1004/name", {"force": True})[0] == 400)
        st, d, _ = call("PUT", "/i/v1/accounts/1007/name", {"name": "Twelve_Char2"})
        check("rename: no cooldown before (name_changed 0), one after", st == 200 and d["changed"]
              and d["account"]["name_cooldown_until"] and call("PUT", "/i/v1/accounts/1007/name",
                                                               {"name": "Twelve_Char3"})[1].get("error") == "cooldown")
        # (round S2: taking back its own name, still held, is a revert: no cooldown; the social suite tests it)
        # 7. the records: /v1's bodies and ETags, plus around= and viewer=
        st, d, hd = call("GET", "/i/v1/records/race-ara1?limit=50")
        d1, tag1 = v1("/v1/records/race-ara1?limit=50")
        check("records: the board as /v1 (body, ETag)", st == 200 and d == d1 and hd.get("ETag") == tag1)
        check("records: more than 50 rows, a page of 50", d["total"] > 50 and len(d["rows"]) == 50)
        check("records: 304", call("GET", "/i/v1/records/race-ara1?limit=50", headers={"If-None-Match": tag1})[0]
              == 304)
        rows = {x["name"]: x for x in d["rows"] + call("GET", "/i/v1/records/race-ara1?page=2&limit=50")[1]["rows"]}
        check("records: deleted, renamed, the tie, the removed run", rows.get("Deleted rider", {}).get("deleted")
              is True and rows.get("Glacier2", {}).get("deleted") is False and rows["Slope20"]["rank"] ==
              rows["Slope21"]["rank"] and "Slope54" not in rows and "Slope53" in rows)
        st, d, _ = call("GET", "/i/v1/records/race-ara1?around=1002&viewer=1002")
        check("records: around and viewer", st == 200 and [x["you"] for x in d["around"]].count(True) == 1
              and d["viewer_row"]["name"] == "Kestrel")
        d2 = call("GET", "/i/v1/records/race-bra2")[1]
        check("records: the tie at #1", [x["rank"] for x in d2["rows"][:2]] == [1, 1])
        st, d, hd = call("GET", "/i/v1/records")
        d1, tag1 = v1("/v1/records")
        ent = {b["id"]: b["entries"] for b in d["boards"]}
        check("records: the boards as /v1; an empty board; two epochs", d == d1 and hd.get("ETag") == tag1
              and ent["superpipe-ehp3"] == 0 and [(e["id"], e["current"]) for e in d["epochs"]]
              == [("preview", False), ("alpha", True)])
        check("records: the preview epoch", call("GET", "/i/v1/records/race-ara1?epoch=preview")[1]["total"] == 2)
        st, d, hd = call("GET", "/i/v1/records?top=3")         # round WLB: each board's top 3, as /v1's
        d1, tag1 = v1("/v1/records?top=3")
        tops = {b["id"]: b["top"] for b in d["boards"]}
        check("records: top=3 as /v1, each board's as its page's, an empty board's []", st == 200 and d == d1
              and hd.get("ETag") == tag1 and all(tops[b] == call("GET", f"/i/v1/records/{b}?limit=3")[1]["rows"]
                                                 for b in tops) and tops["superpipe-ehp3"] == []
              and [x["rank"] for x in tops["race-bra2"][:2]] == [1, 1]
              and call("GET", "/i/v1/records?top=3&epoch=preview")[1]["boards"][0]["top"]
              == call("GET", "/i/v1/records/race-ara1?limit=3&epoch=preview")[1]["rows"])
        check("records: top= 0-3", call("GET", "/i/v1/records?top=9")[0] == 400)
        st, d, _ = call("GET", "/i/v1/accounts/1001/records")
        check("records: an account's bests", st == 200 and d == records.bests_json(1001) and
              {b["board"] for b in d["bests"]} == {"race-ara1", "race-bra2", "bigair-aba1"})
        check("records: errors", call("GET", "/i/v1/records/nope")[0] == 404 and
              call("GET", "/i/v1/records?epoch=nope")[0] == 404 and
              call("GET", "/i/v1/records/race-ara1?limit=51")[0] == 400 and
              call("GET", "/i/v1/records/race-ara1?around=me")[0] == 400)
        # 8. the races: history (keyset, filters), one race (ETag)
        st, d, _ = call("GET", "/i/v1/races?limit=5")
        st2, d2, _ = call("GET", "/i/v1/races?limit=5&after=" + (d or {}).get("next", ""))
        keys = [x["run_key"] for x in d["items"] + d2["items"]]
        check("races: keyset pages, newest first", st == st2 == 200 and len(keys) == 10 and len(set(keys)) == 10
              and d["items"][0]["started_at"] >= d2["items"][0]["started_at"])
        mine = call("GET", "/i/v1/races?account=1004&limit=100")[1]["items"]
        check("races: an account's (the renamed rider: the old name raced, the new name)", len(mine) == 2
              and all(any(r["name"] == "Glacier2" and r["name_at_time"] == "Glacier" for r in x["riders"])
                      for x in mine))
        bigair = call("GET", "/i/v1/races?track=aba1")[1]["items"]
        check("races: by track", len(bigair) == 1 and bigair[0]["event"] == "bigair")
        st, d, hd = call("GET", "/i/v1/races/" + bigair[0]["run_key"])
        race = (d or {}).get("race", {})
        z = next((x for x in race.get("riders", []) if x["name"] == "Zephyr"), {})
        check("races: one (the heats event)", st == 200 and race["heats"] == 2 and len(z.get("heats", [])) == 2
              and len(z.get("runs", [])) == 2 and race["rules"].get("heats") == 2)
        check("races: 304", call("GET", "/i/v1/races/" + bigair[0]["run_key"],
                                 headers={"If-None-Match": hd.get("ETag", "")})[0] == 304)
        last = call("GET", "/i/v1/races?limit=1")[1]["items"][0]
        gone = [x for x in last["riders"] if x["deleted"]]
        check("races: AI, DNF and a deleted rider", any(x["ai"] and x["dnf"] for x in last["riders"])
              and gone and gone[0]["name"] == gone[0]["name_at_time"] == "Deleted rider")
        check("races: errors", call("GET", "/i/v1/races/nope")[0] == 404 and
              call("GET", "/i/v1/races?track=xx")[0] == 400 and call("GET", "/i/v1/races?after=junk")[0] == 400)
        # 9. moderation: one run, an account's runs, the log
        st, d, _ = call("GET", "/i/v1/runs?removed=true")
        check("runs: the removed one", st == 200 and [x["name_at_time"] for x in d["items"]] == ["Slope54"])
        rid = d["items"][0]["run_id"]
        st, d, _ = call("POST", f"/i/v1/runs/{rid}/restore", reason="back%20on")
        st2, d2, _ = call("POST", f"/i/v1/runs/{rid}/restore", reason="again")
        check("runs: restore, then again (changed false)", st == 200 and d["changed"] and d["run"]["removed"] is None
              and d["run"]["best"] and st2 == 200 and d2["changed"] is False)
        st, d, _ = call("POST", "/i/v1/accounts/1002/runs/remove", {"board": "all"}, reason="cheating%3F")
        check("runs: an account's on every board", st == 200 and d["runs"] == 5 and d["changed"])
        st, d, _ = call("POST", "/i/v1/accounts/1002/runs/restore", {"board": "race-bra2"})
        check("runs: an account's on one board", st == 200 and d["runs"] == 2)
        check("runs: errors", call("POST", "/i/v1/accounts/1002/runs/remove", {})[0] == 400
              and call("POST", "/i/v1/runs/999999/remove")[0] == 404
              and call("POST", "/i/v1/accounts/1002/runs/remove", {"board": "nope"})[0] == 404)
        st, d, _ = call("GET", "/i/v1/runs/log?limit=3")
        check("runs: the log (newest first; the actor, the parsed target)", st == 200 and
              [(x["action"], x["actor"]) for x in d["items"]] == [("restore", "1001"), ("remove", "1001"),
                                                                  ("restore", "1001")]
              and d["items"][1]["account_id"] == 1002 and d["items"][1]["board"] == "all" and d["next"])
        # 10. the account verbs, idempotent; a device signed out; the invites; maintenance; races
        st, d, _ = call("POST", "/i/v1/accounts/1003/ban", reason="spam")
        st2, d2, _ = call("POST", "/i/v1/accounts/1003/ban", reason="spam")
        check("ban, then again (changed false)", st == st2 == 200 and d["changed"] and d["account"]["banned"]
              and d2["changed"] is False)
        check("unban", call("POST", "/i/v1/accounts/1003/unban")[1]["changed"] is True
              and call("POST", "/i/v1/accounts/1003/unban")[1]["changed"] is False)
        st, d, _ = call("POST", "/i/v1/accounts/discord:100000000000007777/ban")
        check("ban a Discord id with no account", st == 200 and d == {"discord_id": "100000000000007777",
                                                                     "status": "banned", "changed": True})
        check("kick, revoke", call("POST", "/i/v1/accounts/1002/kick")[0] == 200
              and call("POST", "/i/v1/accounts/1002/revoke")[1]["changed"] is False)
        st, d, _ = call("DELETE", "/i/v1/accounts/1001/families/fx1001b")
        check("a device signed out", st == 200 and d["changed"] and len(d["account"]["families"]) == 1
              and call("DELETE", "/i/v1/accounts/1002/families/fx1001a")[0] == 404)
        st, d, _ = call("POST", "/i/v1/invites", {"note": "selftest"})
        code = (d or {}).get("invite", {}).get("code", "")
        inv = call("GET", "/i/v1/invites")[1]["items"]
        check("invites: made (the code once), listed", st == 200 and len(code) == 11 and
              any(i["note"] == "selftest" and not i["used"] for i in inv) and code not in json.dumps(inv))
        check("invites: withdrawn", call("DELETE", "/i/v1/invites/selftest")[1]["withdrawn"] == 1
              and call("DELETE", "/i/v1/invites/selftest")[1]["changed"] is False)
        # 10b. round WR: an invite redeemed on the website (the device flow's invite and name rules, shared code)
        def made(note):
            return call("POST", "/i/v1/invites", {"note": note})[1]["invite"]["code"]

        def redeem_(did, code, name, **more):
            return call("POST", "/i/v1/accounts/redeem", dict({"discord_id": did, "discord_username": "WR tester",
                                                               "invite": code, "name": name}, **more),
                        actor="0", reason="redeem%20on%20the%20website")
        wr_codes = [made("wr-ok"), made("wr-names"), made("wr-tries")]
        new_id = core.S.next_id
        st, d, _ = redeem_("200000000000000001", wr_codes[0].lower().replace("-", ""), "Newbie_1")
        acc = (d or {}).get("account", {})
        inv = {i["note"]: i for i in call("GET", "/i/v1/invites")[1]["items"]}
        check(f"redeem: made, named, bound, the invite spent ({st} {d})", st == 200 and d["changed"] is True
              and acc["id"] == new_id and acc["name"] == "Newbie_1" and acc["name_set"] and acc["invite"] == "wr-ok"
              and acc["provider"] == "discord" and call("GET", "/i/v1/accounts/by-discord/200000000000000001")[1]
              == {"status": "ok", "id": new_id} and inv["wr-ok"]["used_by"]["id"] == new_id
              and core.S.accounts[new_id].discord_name == "WR tester" and core.S.accounts[new_id].name_changed > 0)
        st, d, _ = redeem_("200000000000000001", wr_codes[1], "Other_1")
        check("redeem: an id with an account: that account, nothing spent (changed false)", st == 200
              and d["changed"] is False and d["account"]["id"] == new_id and d["account"]["name"] == "Newbie_1")
        st, d, _ = redeem_("200000000000000002", wr_codes[0], "Newbie_2")
        st2, d2, _ = redeem_("200000000000000002", "ZZZZZ-ZZZZZ", "Newbie_2")
        check(f"redeem: a used code 409, an unknown one 400 ({st} {st2})", st == 409 and d["error"] == "invite_used"
              and st2 == 400 and d2["error"] == "invite_invalid")
        res = {n: redeem_("200000000000000003", wr_codes[1], n) for n in ("a", "a b", "admin", "zephyr", "Avalanche")}
        inv = {i["note"]: i for i in call("GET", "/i/v1/invites")[1]["items"]}
        check(f"redeem: the name rules, nothing spent ({ {n: r[1].get('error') for n, r in res.items()} })",
              [r[0] for r in res.values()] == [400, 400, 409, 409, 409]
              and [r[1]["error"] for r in res.values()] == ["invalid", "invalid", "reserved", "taken", "taken"]
              and res["zephyr"][1]["suggestions"] and not inv["wr-names"]["used"]
              and call("GET", "/i/v1/accounts/by-discord/200000000000000003")[1] == {"status": "none"})
        check("redeem: banned ids 403", all(redeem_(i, wr_codes[1], "Newbie_3")[1].get("error") == "banned"
                                            for i in ("100000000000009999", "100000000000001005")))
        wrong = [redeem_("200000000000000004", "AAAAA-BBBBB", "Newbie_4")[0] for _ in range(5)]
        st, d, _ = redeem_("200000000000000004", wr_codes[2], "Newbie_4")
        check(f"redeem: 5 wrong codes, then 429 with until, a good code too ({wrong} {st})",
              wrong == [400, 400, 400, 400, 429] and st == 429 and d["error"] == "too_many_tries" and d["until"]
              and not {i["note"]: i for i in call("GET", "/i/v1/invites")[1]["items"]}["wr-tries"]["used"])
        core.S.redeem_tries["200000000000000004"][1] -= discord_signin.REDEEM_LOCK
        check("redeem: the lock ends", redeem_("200000000000000004", wr_codes[2], "Newbie_4")[0] == 200
              and "200000000000000004" not in core.S.redeem_tries)
        core.ARGS.alpha, ip_codes = True, []
        try:
            for n in range(6):
                ip_codes.append(redeem_(f"20000000000000001{n}", "CCCCC-DDDDD", "Newbie_5", addr="198.51.100.7")[0])
        finally:
            core.ARGS.alpha = False
        check(f"redeem: 5 invite tries a minute per address in alpha mode ({ip_codes})",
              ip_codes == [400] * 5 + [429])
        bad = [redeem_("x1", wr_codes[1], "Newbie_6"), redeem_("200000000000000020", wr_codes[1], "Newbie_6", x=1),
               call("POST", "/i/v1/accounts/redeem", {"discord_id": "200000000000000020", "invite": "x"}, actor="0")]
        internal_api.INTERNAL["writes"] = False
        off = redeem_("200000000000000020", wr_codes[1], "Newbie_6")
        internal_api.INTERNAL["writes"] = True
        check("redeem: a bad id, an unknown field, no name 400; writes off 403",
              [b[0] for b in bad] == [400, 400, 400] and off[0] == 403 and off[1]["error"] == "writes_off")
        check("redeem: no code in the log", not any(c in out.getvalue() or c.replace("-", "") in out.getvalue()
                                                    for c in wr_codes))
        st, d, _ = call("PUT", "/i/v1/maintenance", {"message": "Back soon"})
        check("maintenance on", st == 200 and d["maintenance"] == {"on": True, "message": "Back soon"}
              and call("GET", "/i/v1/status")[1]["maintenance"]["on"] is True)
        check("maintenance off", call("DELETE", "/i/v1/maintenance")[1]["maintenance"]["on"] is False
              and call("PUT", "/i/v1/maintenance", {"message": " "})[0] == 400)
        check("races: live, end", call("GET", "/i/v1/races/live")[1] == {"items": []}
              and call("POST", "/i/v1/races/all/end")[1] == {"ended": [], "changed": False}
              and call("POST", "/i/v1/races/7/end")[0] == 404)
        # 11. crash reports, the data export, deletion
        st, d, _ = call("GET", "/i/v1/crashes")
        cid = (d or {}).get("items", [{}])[0].get("id", "")
        st2, d2, _ = call("GET", "/i/v1/crashes/" + cid)
        check("crashes: the list, one", st == st2 == 200 and d["items"][0]["account_id"] == 1001
              and "made-up crash" in d2["crash"]["text"] and call("GET", "/i/v1/crashes/..%2Fx")[0] == 404)
        st, d, _ = call("GET", "/i/v1/accounts/1001/export")
        ex = (d or {}).get("export", {})
        check("export", st == 200 and ex["account"]["discord_id"] and len(ex["runs"]) >= 4 and len(ex["races"]) >= 4
              and len(ex["crash_reports"]) == 1 and signin.digest("fixture refresh fx1001a") not in json.dumps(ex)
              and "career" in ex)
        st, d, _ = call("POST", "/i/v1/accounts/1003/delete")
        check("delete", st == 200 and d["changed"] and call("GET", "/i/v1/accounts/by-name/Nimbus")[1]["status"]
              == "none" and call("POST", "/i/v1/accounts/1003/delete")[0] == 404)
        check("errors: no such call", call("GET", "/i/v1/nope")[0] == 404 and call("GET", "/v1/status")[0] == 404
              and call("PATCH", "/i/v1/status")[0] == 404)
        try:                                    # the public API never serves /i/v1, even with the secret
            req = urllib.request.Request(f"http://127.0.0.1:{httpd.server_address[1]}/i/v1/status",
                                         headers={"Authorization": "Bearer " + secret})
            urllib.request.urlopen(req, timeout=5).read()
            fails.append("the public API answers /i/v1")
        except urllib.error.HTTPError as e:
            check(f"the public API: /i/v1 not served ({e.code})", e.code in (401, 404))
        check("the log: no invite code, the actor and reason", code not in out.getvalue()
              and "actor 1001" in out.getvalue() and "reason 'cheating?'" in out.getvalue())
    except Exception as e:                      # (a test's own bug: reported, not a traceback)
        import traceback
        fails.append(f"{type(e).__name__}: {e} ({traceback.format_exc().strip().splitlines()[-3].strip()})")
    finally:
        sys.stdout = real
        if srv is not None:
            internal_api.internal_stop(srv)
        if httpd is not None:
            httpd.shutdown()
            httpd.server_close()
        if records.RECORDS is not None:
            records.RECORDS.db.close()
        records.RECORDS, core.S = None, core.State()
        for k, v in keep.items():
            setattr(core.ARGS, k, v)
        internal_api.INTERNAL.update(secret=b"", writes=False, started=0.0, path="")
        shutil.rmtree(tmp, ignore_errors=True)
    for f in fails:
        print("internal self-test FAILED:", f)
    if fails:
        print(out.getvalue()[-3000:])
    print(f"internal self-test: {'OK' if not fails else 'FAILED'} (the fixture, the socket, the secret, writes and "
          "their headers, every endpoint, the records as /v1's)")
    return 1 if fails else 0
