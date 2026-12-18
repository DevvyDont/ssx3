#!/usr/bin/env python3
"""hub_bots.py: HTTP-only humans for a hub's lobby (round AH; docs/online/HUB.md section 34; tests only).

Each bot is a rider with no game: it signs in (the alpha: the device flow through tools/online/fake_discord.py's
browser and an invite; else POST /v1/auth/dev), names itself, joins lobby CODE and readies (--queue: enters Quick
Match once a game client searches, and votes Race Again on the results), and holds the event stream, logging each
event (race.ready, race.results, lobby.updated). It never connects to the race server: the server's load
limit (60 s, sooner on a stall) starts its slot on AUTO, so a race of six humans runs with one or two game clients
(tools/online/hub_check.sh --bots N: this PC's limit of two game processes).

    hub_bots.py --hub http://127.0.0.1:P --roles partner1,partner2 (--join CODE | --queue)
                [--alpha --invites FILE] [--delay S] [--stop FILE]
                [--packs DIR --tracks ROLE=all|other|none,... [--tracks-fix S]]
                [--ranked race|freestyle [--matches N]]
                [--friends [--block A:B,...]] [--social [--lead-party N [--solo-gap S]] [--you NAME]]

Round TO (HUB.md section 47): --tracks says which Track Packs tracks each bot has (PUT /v1/me/tracks, as a 0.7.0
client does from its packs' manifests): all (the manifests' content hashes in DIR/<game>/manifest.json, --packs),
other (every hash changed: another conversion, "needs updating"), none (nothing sent: "needs" the pack); a role not
named sends nothing. --tracks-fix S: S seconds after its sign-in, every bot sends all (the lobby's marks clear).

Round R2 (RANKED.md 4, 8): --ranked LADDER searches that ranked ladder at once and again after each race.results (a
called-off match's riders are already back in the queue: the hub re-queues them); --matches N: each bot stops after N
rated matches and the script exits when every bot has (a made-up season on loopback: hub_stub.py's ranked
self-test; the hub's own race servers decide every place, as ever).

Round S1 (SOCIAL.md 9's S1 row; tests only): --friends: each bot sends a friend request to every other bot of
--roles (crossing requests are accepts), accepts what reaches it (friends.updated), and logs its friends' presence on
each friends.updated; the first role makes a lobby once it has every other bot as a friend, and the others join it
from Friends (POST /v1/friends/{name}/join), the n-th role about 3n seconds after the lobby shows. --block A:B: role A
blocks role B once friends (a block covers the social features only: B reads the lobby "Not open to join" when A is
in it, and B's join is refused).

Round S2 (SOCIAL.md 9's S2 row; tests only): --social: each bot friends every other bot of --roles (as --friends),
accepts the party invites that reach it (friends.updated's invites) and logs each party.updated. --lead-party N: the
first role leads a party of the first N roles: once friends, it invites the others; when the party holds N it searches
as one entry (Quick Match's race, or with --ranked race the duo's ranked search: N 2). The other roles search alone once
the hub counts the party searching, the k-th k * --solo-gap seconds later (a duo + 1 never starts; the 4th starts it).
On a Quick Match's results the leader votes Race Again for the party (its members' own votes: the hub answers 409 party;
round R5A: the leader votes once each member in the race has tried, so the vote is still open for them) and the solo
bots vote too (Race Again carries at a majority: a late solo may be left in the hub); --matches N: each bot
stops after N races (ranked: rated matches) and the script exits when the party's bots have (ranked: every bot).

Round S3 (SOCIAL.md 9's S3 row; tests only): --you NAME brings the game client in (tools/online/social_check.sh): the
first role sends NAME a friend request (a request from NAME is accepted as any other), --lead-party's party searches
once NAME has joined it from Friends (N + 1 riders), no bot votes on a race's results (the party stays in the hub),
and after its race the leader invites NAME back once NAME has left the party and shows in the hub (the client's
invite banner and acceptinvite); 3 s after NAME is back, the other members leave (a party move NAME reads as a toast).

Round TV1 (HUB.md 63; tests only): --trackvote FMT[:EVENTS] makes each bot a client with the vote's screens (it sends
X-SSX3-Features: trackvote) that searches matchmaking's FMT (race, jam, showoff; EVENTS: slopestyle.bigair.superpipe,
the default all three) once a game client searches (--queue's start); in each vote it votes --vote-for's choice
(comma-separated, one per vote, the last repeats: random, marathon (the Marathon card, else Random), 0, 1, none);
after each match it says its lobby screen opened (POST /v1/lobbies/{id}/back) and goes again --again times (then
Leave). It logs each match.found, match.vote, match.decided, match.cancelled and each match lobby's riders.
"""
import argparse
import json
import os
import sys
import threading
import time
import urllib.error
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fake_discord  # noqa: E402

MU = threading.Lock()
RATED = {}                                      # round R2: each bot's rated matches so far (--matches)
SOCIAL = {}                                     # round S1: each bot's state in --friends (blocked, lobby, joined)
RIDES = {}                                      # round S2: each bot's races so far (--lead-party --matches)
VOTES = {}                                      # round R5A: each race's party members that have voted themselves
VOTES_CV = threading.Condition()                # (the leader's vote waits on it: party_results)
PARTY_SEARCHED = threading.Event()              # round MF: the party's search was taken (the solos follow it)
QM_SEARCHED = threading.Event()                 # round MF: a bot's Quick Match search was taken (the others follow)
TV = {}                                         # round TV1: each bot's id, votes cast, lobbies gone again from
FEATURES = []                                   # round TV1: X-SSX3-Features' value (--trackvote)


def say(role, msg):
    with MU:
        print(time.strftime("%H:%M:%S"), f"[{role}] {msg}", flush=True)


def call(hub, method, path, body=None, token=""):
    h = {"Content-Type": "application/json", "X-SSX3-Build": "bot"}
    if FEATURES:
        h["X-SSX3-Features"] = ",".join(FEATURES)       # round TV1
    if token:
        h["Authorization"] = "Bearer " + token
    req = urllib.request.Request(hub + path, data=json.dumps(body).encode() if body is not None else None,
                                 method=method, headers=h)
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            return r.status, json.loads(r.read() or b"{}")
    except urllib.error.HTTPError as e:
        try:
            return e.code, json.loads(e.read() or b"{}")
        except ValueError:
            return e.code, {}
    except OSError:
        return -1, {}


def rider_name(role):
    return role[0].upper() + role[1:]


def sign_in(args, role):
    name = rider_name(role)
    if not args.alpha:
        st, t = call(args.hub, "POST", "/v1/auth/dev", {"name": name})
        return t.get("access", "") if st == 200 else ""
    st, d = call(args.hub, "POST", "/v1/auth/device", {"provider": "discord"})
    if st != 200:
        say(role, f"device: {st} {d.get('message', '')}")
        return ""
    invite = ""
    for _ in range(60):                         # (hub_check writes the invites file once the hub made them)
        try:
            invite = next((ln.split()[1] for ln in open(args.invites) if ln.split()[:1] == [role]), "")
        except (OSError, IndexError):
            invite = ""
        if invite:
            break
        time.sleep(1)
    st, msg, trail = fake_discord.browse(args.hub, d["user_code"], f"{fake_discord.discord_id(role)}:{role}", invite)
    say(role, f"Discord sign-in through the fake: {st} {msg} {trail}")
    for _ in range(30):
        st, t = call(args.hub, "POST", "/v1/auth/device/token", {"device_code": d["device_code"]})
        if st == 200:
            st, _ = call(args.hub, "PUT", "/v1/me/name", {"name": name}, t["access"])
            say(role, f"signed in, named {name} ({st})")
            return t["access"]
        time.sleep(1)
    return ""


def tracks_of(args, how):
    """Round TO: the tracks a bot says it has ({engine: hash}): HOW all / other (see the docstring)."""
    out = {}
    for game in ("ssx", "tricky"):
        try:
            with open(os.path.join(args.packs, game, "manifest.json"), "rb") as f:
                m = json.loads(f.read().decode("utf-8"))
        except (OSError, ValueError):
            continue
        for engine, t in m.get("tracks", {}).items():
            h = str(t.get("hash", ""))[:16]
            out[engine] = h if how == "all" else "%016x" % (int(h, 16) ^ 0xFFFF) if h else ""
    return {k: v for k, v in out.items() if v}


def send_tracks(args, role, token, how):
    if how not in ("all", "other"):
        return
    t = tracks_of(args, how)
    st, d = call(args.hub, "PUT", "/v1/me/tracks", {"tracks": t}, token)
    needs = sorted(f"{x['engine']}:{x['needs'] or 'ok'}" for x in d.get("me", {}).get("tracks", []))
    say(role, f"tracks: {how}, {len(t)} sent ({st}); the hub: {' '.join(needs)}")


def events(args, role, token):  # noqa: C901
    """Holds GET /v1/events, logging each event's kind (and the race's outcome)."""
    host, port = args.hub.split("//")[1].split(":")
    import http.client
    while not os.path.exists(args.stop):
        try:
            c = http.client.HTTPConnection(host, int(port), timeout=30)
            c.request("GET", "/v1/events", headers={"Authorization": "Bearer " + token})
            r = c.getresponse()
            if r.status != 200:
                time.sleep(2)
                continue
            kind = ""
            while not os.path.exists(args.stop):
                raw = r.readline()
                if not raw:                     # the stream ended (a new token, a restart): open it again
                    break
                line = raw.decode(errors="replace").strip()
                if line.startswith("event: "):
                    kind = line[7:]
                elif line.startswith("data: ") and kind:
                    d = json.loads(line[6:])
                    extra = ""
                    if kind == "race.results":
                        res = d.get("results", {})
                        extra = f": {res.get('outcome')}, {len(res.get('riders', []))} riders"
                        rk = res.get("ranked") or {}
                        if args.ranked and rk:      # round R2: a ranked match's end: count it, search again
                            with MU:
                                RATED[role] = RATED.get(role, 0) + bool(rk.get("rated"))
                                more = not args.matches or RATED[role] < args.matches
                            mine = [x.get("ladder") for x in res.get("riders", []) if x.get("ladder")]
                            extra += f"; ranked {rk.get('ladder')} rated {rk.get('rated')} ({len(mine)} rank lines)"
                            if more and party_role(args, role) == "member":
                                extra += "; the party's leader searches for the duo"    # (round S2)
                            elif more:
                                ranked_search(args, role, token)
                        elif args.social and args.lead_party and not res.get("from_lobby"):    # round S2
                            extra += party_results(args, role, token, res)
                        elif res.get("matchmade"):          # round TV1: the match lobby follows (no Race Again)
                            extra += "; matchmade"
                        elif args.queue and not res.get("from_lobby"):     # Quick Match: vote Race Again
                            st, _ = call(args.hub, "POST", f"/v1/races/{res.get('race_id')}/vote", {"again": True},
                                         token)
                            extra += f"; voted Race Again ({st})"
                    elif kind == "race.ready":
                        extra = f": race {d.get('race', {}).get('race_id')} slot {d.get('race', {}).get('slot')}"
                    elif kind in ("match.found", "match.vote", "match.decided") and args.trackvote \
                            and (d.get("match") or {}).get("vote"):
                        extra = tv_match(args, role, token, kind, d)        # round TV1
                    elif kind == "lobby.updated" and (d.get("lobby") or {}).get("matchmade"):
                        extra = tv_lobby(args, role, token, d["lobby"])     # round TV1
                    elif kind in ("match.cancelled", "lobby.left"):
                        extra = f": {d.get('reason', '')}"
                    elif kind == "lobby.updated":
                        extra = f": {d.get('lobby', {}).get('state')}, {len(d.get('lobby', {}).get('members', []))}"
                    elif kind == "friends.updated" and args.friends:    # round S1
                        extra = ": " + friends_seen(args, role, token, d.get("social", {}))
                    elif kind == "friends.updated" and args.social:     # round S2
                        extra = ": " + social_seen(args, role, token, d.get("social", {}))
                    elif kind == "party.updated":                       # round S2
                        pt = d.get("party") or {}
                        extra = (f": {d.get('reason') or '-'}; " + (f"party of {len(pt.get('members', []))} led by "
                                 f"{pt.get('leader')} ({pt.get('state')})" if pt else "no party"))
                        if args.social:
                            party_seen(args, role, token, pt)
                    elif kind == "queue.status" and d.get("queue", {}).get("reason") == "party":
                        extra = f": {d['queue'].get('message', '')}"
                    say(role, f"event {kind}{extra}")
        except (OSError, ValueError, http.client.HTTPException):
            time.sleep(1)


def tv_pick(args, n, vote):
    """Round TV1: --vote-for's choice for this bot's N-th vote (0-based) on VOTE: an option number, or None."""
    want = [x for x in args.vote_for.split(",") if x] or ["none"]
    w = want[min(n, len(want) - 1)]
    opts = vote.get("options", [])
    rnd = next((o["option"] for o in opts if o.get("random")), None)
    if w == "random":
        return rnd
    if w == "marathon":
        return next((o["option"] for o in opts if o.get("marathon")), rnd)
    if w.isdigit() and any(o["option"] == int(w) for o in opts):
        return int(w)
    return None


def tv_match(args, role, token, kind, d):
    """Round TV1: a vote's events: logs the ballot, the votes and the winner; votes once per match (--vote-for)."""
    m = d["match"]
    v = m["vote"]
    names = ["Random" if o.get("random") else (o.get("track") or {}).get("title", "?")
             + (" (Marathon)" if o.get("marathon") else "") for o in v.get("options", [])]
    me = TV.setdefault(role, {"voted": set(), "again": 0})
    t0 = me.setdefault(("t0", m.get("id")), time.monotonic())      # (the monotonic clock: WSL's wall clock steps)
    out = f": match {m.get('id')} {v.get('state')}, {len(m.get('riders', []))} riders, {' | '.join(names)}; " \
        f"votes {[(x['id'], x['option']) for x in v.get('votes', [])]}, {v.get('ends_in_ms')} ms left"
    if kind == "match.decided":
        return out + f"; the winner: option {d.get('option')}, {(d.get('track') or {}).get('title')}" \
            + (" (Random)" if d.get("random") else "") + f"; decided {time.monotonic() - t0:.1f} s after match.found"
    if v.get("state") == "voting" and m.get("id") not in me["voted"]:
        me["voted"].add(m.get("id"))
        pick = tv_pick(args, len(me["voted"]) - 1, v)
        if pick is not None:
            def cast():         # (round MF: the k-th bot 0.6 k s later: two votes in one event poll made the game's
                time.sleep(1.0 + 0.6 * [r for r in args.roles.split(",") if r].index(role))     # same line twice)
                st, _ = call(args.hub, "POST", f"/v1/matches/{m.get('id')}/vote", {"option": pick}, token)
                say(role, f"voted option {pick} in match {m.get('id')} ({st})")
            threading.Thread(target=cast, daemon=True).start()
    return out


def tv_lobby(args, role, token, lb):
    """Round TV1: a match lobby's update: logs each rider's `where`; on the results, says back (its lobby screen) and
    goes again (--again times, then leaves). Round TV2: once per event (another rider's change while this one is still
    on the results brings another update)."""
    me = TV.setdefault(role, {"voted": set(), "again": 0})
    picked = me.setdefault("picked", set())
    rows = [(x.get("name"), x.get("where")) for x in lb.get("members", [])]
    mine = next((x.get("where") for x in lb.get("members", []) if x.get("name") == rider_name(role)), "")
    if lb.get("state") == "open" and mine == "results" and (lb.get("id"), lb.get("last_race")) not in picked:
        picked.add((lb.get("id"), lb.get("last_race")))
        def pick():
            time.sleep(1.0)
            st, _ = call(args.hub, "POST", f"/v1/lobbies/{lb['id']}/back", {}, token)
            yes = me["again"] < args.again
            me["again"] += yes
            st2, _ = call(args.hub, "POST", f"/v1/lobbies/{lb['id']}/again", {"yes": yes}, token)
            say(role, f"match lobby {lb.get('code')}: back ({st}), {'Go again' if yes else 'Leave'} ({st2})")
        threading.Thread(target=pick, daemon=True).start()
    return f": match lobby {lb.get('code')} {lb.get('state')}, {rows}, next in {lb.get('next_in_ms')} ms"


def friends_seen(args, role, token, social):
    """Round S1 (--friends): a snapshot's requests accepted, the block made, the lobby made or joined from Friends.
    @return the log line's summary"""
    roles = [r for r in args.roles.split(",") if r]
    me = SOCIAL.setdefault(role, {"blocked": False, "lobby": False, "joined": False, "shown": 0.0})
    for r in social.get("requests_in", [])[:1]:     # (a call's reply is the snapshot: the stream skips what it held)
        st, d = call(args.hub, "POST", f"/v1/friends/requests/{r['name']}/accept", {}, token)
        say(role, f"friends: accepted {r['name']} ({st} {d.get('result', d.get('error', ''))})")
        if st == 200:
            return friends_seen(args, role, token, d.get("social", {}))
    friends = {f["name"]: f["presence"] for f in social.get("friends", [])}
    block = dict(x.split(":", 1) for x in args.block.split(",") if ":" in x)
    target = block.get(role, "")
    if target and not me["blocked"] and rider_name(target) in friends:
        st, d = call(args.hub, "POST", "/v1/blocks", {"name": rider_name(target)}, token)
        me["blocked"] = True
        say(role, f"friends: blocked {rider_name(target)} ({st})")
        if st == 200:
            return friends_seen(args, role, token, d.get("social", {}))
    if role == roles[0] and not me["lobby"] and len(friends) >= len(roles) - 1 - bool(target):
        st, d = call(args.hub, "POST", "/v1/lobbies", {}, token)
        me["lobby"] = True
        vis = d.get("lobby", {}).get("settings", {}).get("visibility")
        say(role, f"friends: made lobby ({st}; visibility {vis}: 1 is friends can join)")
    host = rider_name(roles[0])
    p = friends.get(host, {})
    if role != roles[0] and p.get("state") == "lobby" and not me["joined"]:
        me["shown"] = me["shown"] or time.time()
        if time.time() - me["shown"] >= 3 * roles.index(role):
            st, d = call(args.hub, "POST", f"/v1/friends/{host}/join", {}, token)
            me["joined"] = True
            say(role, f"friends: join {host}'s lobby from Friends (it read joinable {p.get('joinable')}, "
                      f"why {p.get('why')!r}): {st} {d.get('message', '') or 'joined'}")
        else:
            threading.Timer(3 * roles.index(role) - (time.time() - me["shown"]) + 0.1, lambda: friends_seen(
                args, role, token, call(args.hub, "GET", "/v1/friends", None, token)[1].get("social", {}))).start()
    return ", ".join(f"{n} {x.get('state')}" + (f" (joinable {x.get('joinable')}, why {x.get('why')!r})"
                                                  if x.get("state") == "lobby" else "")
                     for n, x in sorted(friends.items())) or "no friends"


def party_role(args, role):
    """Round S2 (--lead-party N): "leader" (the first role), "member" (the next N - 1) or "solo"."""
    roles = [r for r in args.roles.split(",") if r]
    if not args.lead_party or role not in roles:
        return "solo"
    i = roles.index(role)
    return "leader" if i == 0 else "member" if i < args.lead_party else "solo"


def social_seen(args, role, token, social):
    """Round S2 (--social): a snapshot's friend requests accepted, its party invites accepted (a member), the leader's
    invites to the party's roles not yet in it. @return the log line's summary"""
    roles = [r for r in args.roles.split(",") if r]
    me = SOCIAL.setdefault(role, {"searched": False, "invited": set(), "party": 0, "solo": False})
    for r in social.get("requests_in", [])[:1]:
        st, d = call(args.hub, "POST", f"/v1/friends/requests/{r['name']}/accept", {}, token)
        say(role, f"friends: accepted {r['name']} ({st} {d.get('result', d.get('error', ''))})")
        if st == 200:
            return social_seen(args, role, token, d.get("social", {}))
    for inv in social.get("invites", []):
        if inv.get("kind") != "party" or party_role(args, role) != "member" or inv.get("from") != rider_name(roles[0]):
            continue
        st, d = call(args.hub, "POST", f"/v1/invites/{inv['id']}/accept", {}, token)
        pt = d.get("party") or {}
        say(role, f"party: accepted {inv['from']}'s invite ({inv.get('party', {}).get('riders')} in it): {st} "
                  f"{d.get('result', d.get('message', ''))}; now {len(pt.get('members', []))}")
        if st == 200:
            return social_seen(args, role, token, d.get("social", {}))
    friends = {f["name"]: f for f in social.get("friends", [])}
    you = friends.get(args.you) if args.you else None
    if party_role(args, role) == "leader" and you is not None and RIDES.get(role) and not me.get("asked_you") \
            and not you["in_party"] and not you["invited"] and you["presence"].get("state") == "hub":
        st, d = call(args.hub, "POST", "/v1/party/invite", {"name": args.you}, token)     # round S3 (--you)
        me["asked_you"] = st == 200
        say(role, f"party: invited {args.you} back after the race: {st} {d.get('result', d.get('message', ''))}")
    if party_role(args, role) == "leader":
        for r in roles[1:args.lead_party]:
            f = friends.get(rider_name(r))
            if f is None or f["in_party"] or f["invited"] or r in me["invited"] \
                    or f["presence"].get("state") == "offline":
                continue
            st, d = call(args.hub, "POST", "/v1/party/invite", {"name": rider_name(r)}, token)
            if st == 200:
                me["invited"].add(r)
            say(role, f"party: invited {rider_name(r)}: {st} {d.get('result', d.get('message', ''))}")
    return ", ".join(f"{n} {x['presence'].get('state')}" + (" (in your party)" if x["in_party"] else "")
                     + (f" (party of {x['presence'].get('party')})" if x["presence"].get("party") else "")
                     for n, x in sorted(friends.items())) or "no friends"


def party_seen(args, role, token, pt):
    """Round S2: party.updated: the leader of a full party searches once (Quick Match's race, or the ranked duo)."""
    me = SOCIAL.setdefault(role, {"searched": False, "invited": set(), "party": 0, "solo": False})
    me["party"] = len(pt.get("members", []))
    there = any(m.get("name") == args.you for m in pt.get("members", []))
    if args.you and RIDES.get(role) and not there:
        me["you_out"] = True                    # (NAME left after the race)
    if args.you and party_role(args, role) == "member" and me.get("you_out") and there and not me.get("left"):
        me["left"] = True                       # round S3: back after the race, NAME sees a member leave (a toast)
        threading.Timer(3.0, lambda: say(role, "party: left after {} came back: {}".format(
            args.you, call(args.hub, "POST", "/v1/party/leave", {}, token)[0]))).start()
    want = args.lead_party + bool(args.you)         # round S3: --you joins the party from Friends first
    if party_role(args, role) != "leader" or me["searched"] or me["party"] < want:
        return
    me["searched"] = True
    threading.Thread(target=party_search, args=(args, role, token), daemon=True).start()


def party_search(args, role, token):
    body = {"ranked": args.ranked} if args.ranked else {"mode": 0}
    for _ in range(30):
        st, d = call(args.hub, "POST", "/v1/queue", body, token)
        q = d.get("queue", {})
        if st == 200:
            say(role, f"party: the party searches {'ranked ' + args.ranked if args.ranked else 'Quick Match'} as one "
                      f"entry ({q.get('found')} found{', a duo' if q.get('duo') else ''})")
            PARTY_SEARCHED.set()
            return
        say(role, f"party: search: {st} {d.get('error', '')} {d.get('message', '')}")
        time.sleep(1)


def solo_search(args, role, token):
    """Round S2: a solo role searches once the hub counts the party searching (round MF: or the party's search was
    taken: two humans make a match at once, out of the queue), the k-th solo k * --solo-gap s later. Round MF: with
    --you (social_check.sh) the solo searches at once and waits alone (no match of one): the party's search, an older
    client's match (no vote, no joining window), then takes it in."""
    roles = [r for r in args.roles.split(",") if r]
    k = 0 if args.you else roles.index(role) - args.lead_party + 1
    for _ in range(0 if args.you else 600):
        if os.path.exists(args.stop):
            return
        st, d = call(args.hub, "GET", "/v1/status", None, token)
        if PARTY_SEARCHED.is_set() or st == 200 and d.get("status", {}).get("online", {}).get("searching", 0) \
                >= args.lead_party:
            break
        time.sleep(0.5)
    time.sleep(args.solo_gap * k)
    if args.ranked:
        ranked_search(args, role, token)
        return
    st, d = call(args.hub, "POST", "/v1/queue", {"mode": 0}, token)
    say(role, f"Quick Match: searching alone ({st}; {d.get('queue', {}).get('found')} found)")


def party_results(args, role, token, res):
    """Round S2: a Quick Match's results: count the race; the leader and the solo bots vote Race Again (while
    --matches wants more), a member leaves it to its leader. @return the log line's addition"""
    with MU:
        RIDES[role] = RIDES.get(role, 0) + (res.get("outcome") == "finished")
        more = not args.matches or RIDES[role] < args.matches
    if not more:
        return f"; {RIDES[role]} race(s), done"
    if args.you:                                # round S3: the vote is left alone (the party stays in the hub)
        return f"; {RIDES[role]} race(s), no vote (--you)"
    rid = res.get("race_id")
    if party_role(args, role) == "member":
        st, d = call(args.hub, "POST", f"/v1/races/{rid}/vote", {"again": True}, token)
        with VOTES_CV:                          # round R5A: tried: the leader may vote now
            VOTES.setdefault(rid, set()).add(role)
            VOTES_CV.notify_all()
        return f"; the party's leader votes (a member's own vote: {st} {d.get('error', '')})"
    waited = ""
    if party_role(args, role) == "leader":
        # round R5A: the leader votes once each of its members in the race has tried its own vote (an event: the
        # leader's yes counts for them, and with a solo's it carries the vote, after which a member's own vote reads
        # 409 not_allowed, not the 409 party the self-test looks for: it flaked about one run in six under load)
        names = {x.get("name") for x in res.get("riders", [])}
        members = {r for r in args.roles.split(",")[1:args.lead_party] if rider_name(r) in names}
        with VOTES_CV:
            ok = VOTES_CV.wait_for(lambda: members <= VOTES.get(rid, set()), timeout=20.0)
        waited = f", after its {len(members)} member(s)" if ok else ", its members' votes not seen in 20 s"
    st, _ = call(args.hub, "POST", f"/v1/races/{rid}/vote", {"again": True}, token)
    return f"; voted Race Again ({st}{', for the party' if party_role(args, role) == 'leader' else ''}){waited}"


def ranked_search(args, role, token):
    """Round R2: POST /v1/queue {"ranked": LADDER} until it searches (a cooldown or a full queue: again in 2 s)."""
    for _ in range(60):
        st, d = call(args.hub, "POST", "/v1/queue", {"ranked": args.ranked}, token)
        if st == 200:
            q = d.get("queue", {})
            say(role, f"ranked {args.ranked}: searching ({q.get('found')} found, window {q.get('window')})")
            return True
        say(role, f"ranked {args.ranked}: {st} {d.get('error', '')}")
        if st in (400, 403, 503):
            return False
        time.sleep(2)
    return False


def bot(args, role):
    time.sleep(args.delay)
    token = sign_in(args, role)
    if not token:
        say(role, "FAILED: no sign-in")
        return
    threading.Thread(target=events, args=(args, role, token), daemon=True).start()
    if args.social:                             # round S2: friends, then the party (events does the rest)
        time.sleep(1.0)
        others = [rider_name(r) for r in args.roles.split(",") if r and r != role]
        if args.you and role == args.roles.split(",")[0]:
            others.append(args.you)                 # round S3: the first role asks the game client too
        for other in others:
            st, d = call(args.hub, "POST", "/v1/friends/requests", {"name": other}, token)
            say(role, f"friends: request to {other}: {st} {d.get('result', d.get('message', ''))}")
            if st == 200:
                say(role, "friends: " + social_seen(args, role, token, d.get("social", {})))
        if args.lead_party and party_role(args, role) == "solo":
            solo_search(args, role, token)
        return
    if args.friends:                            # round S1: requests to every other bot (events does the rest)
        time.sleep(1.0)
        for other in [r for r in args.roles.split(",") if r and r != role]:
            st, d = call(args.hub, "POST", "/v1/friends/requests", {"name": rider_name(other)}, token)
            say(role, f"friends: request to {rider_name(other)}: {st} {d.get('result', d.get('message', ''))}")
            if st == 200:
                say(role, "friends: " + friends_seen(args, role, token, d.get("social", {})))
        return
    if args.ranked:                             # round R2: the ranked queue, again after each match (events)
        time.sleep(0.5)
        if not ranked_search(args, role, token):
            say(role, "FAILED: no ranked search")
            with MU:
                RATED[role] = args.matches or 1
        return
    how = dict(x.split("=", 1) for x in args.tracks.split(",") if "=" in x).get(role, "all" if args.packs else "none")
    send_tracks(args, role, token, how)         # round TO: the Track Packs tracks it has
    if args.tracks_fix > 0:
        def fix():
            time.sleep(args.tracks_fix)
            send_tracks(args, role, token, "all")
        threading.Thread(target=fix, daemon=True).start()
    fmt, _, evs = args.trackvote.partition(":")     # round TV1: its picks (the client's shape: one per event)
    ticks = [e for e in (evs or "slopestyle.bigair.superpipe").split(".") if e]
    qm = {"mode": 0} if not args.trackvote or fmt == "race" else {"picks": [
        {"mode": ["race", "slopestyle", "bigair", "superpipe"].index(e), "format": fmt} for e in ticks]}
    for _ in range(300 if args.queue else 0):   # Quick Match: a race (mode 0), once a game client searches
        st, d = call(args.hub, "GET", "/v1/status", None, token)
        if not QM_SEARCHED.is_set() and (st != 200 or d.get("status", {}).get("online", {}).get("searching", 0) < 1):
            time.sleep(1)       # (round MF: or once another bot searched: two humans make a match at once, out of
            continue            # the queue, and the next joins its vote)
        st, d = call(args.hub, "POST", "/v1/queue", qm, token)
        if st == 200:
            say(role, f"Quick Match: searching ({d.get('queue', {}).get('found')} found)")
            QM_SEARCHED.set()
            return
        time.sleep(1)
    for _ in range(0 if args.queue else 300):
        st, d = call(args.hub, "POST", f"/v1/lobbies/{args.join}/join", {}, token)
        if st == 200:
            lid = d["lobby"]["id"]
            st, _ = call(args.hub, "POST", f"/v1/lobbies/{lid}/ready", {"ready": True}, token)
            say(role, f"joined lobby {args.join}, ready ({st})")
            return
        time.sleep(1)
    say(role, "FAILED: no lobby to join" if not args.queue else "FAILED: no Quick Match")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--hub", required=True)
    ap.add_argument("--roles", required=True)
    ap.add_argument("--join", default="K7M2QA")
    ap.add_argument("--alpha", action="store_true")
    ap.add_argument("--queue", action="store_true", help="Quick Match (a race) instead of joining; votes Race Again")
    ap.add_argument("--invites", default="")
    ap.add_argument("--delay", type=float, default=20)
    ap.add_argument("--stop", default="bots.stop")
    ap.add_argument("--packs", default="", help="round TO: the pack set --tracks reads (DIR/<game>/manifest.json)")
    ap.add_argument("--tracks", default="", help="round TO: ROLE=all|other|none,...: the Track Packs tracks each "
                    "bot says it has (a bot not named: all with --packs, else none)")
    ap.add_argument("--tracks-fix", type=float, default=0, help="round TO: S seconds after its sign-in, every bot "
                    "says it has all")
    ap.add_argument("--ranked", choices=("race", "freestyle", "trick", "showoff"), default="",
                    help="round R2: search this ranked ladder, again after each match (the hub's --ranked-queue; "
                         "round LM: freestyle, 0.9.0's trick and v2's showoff its aliases)")
    ap.add_argument("--matches", type=int, default=0, help="round R2: with --ranked, stop after N rated matches")
    ap.add_argument("--gap", type=float, default=1.0, help="the seconds between the bots' starts")
    ap.add_argument("--friends", action="store_true", help="round S1: friend every other bot, accept requests, the "
                    "first makes a lobby, the others join it from Friends")
    ap.add_argument("--block", default="", help="round S1: with --friends, A:B,...: role A blocks role B")
    ap.add_argument("--social", action="store_true", help="round S2: friend every other bot, accept requests and the "
                    "party invites of --lead-party's leader")
    ap.add_argument("--lead-party", type=int, default=0, metavar="N", help="round S2: with --social, the first role "
                    "leads a party of the first N roles, which searches as one entry (Quick Match, or --ranked race: "
                    "a duo); the other roles search alone after it")
    ap.add_argument("--solo-gap", type=float, default=3.0, help="round S2: with --lead-party, the seconds between the "
                    "solo roles' searches")
    ap.add_argument("--you", default="", metavar="NAME", help="round S3: with --social, the game client's rider NAME: "
                    "the first role sends it a friend request; --lead-party's party searches once NAME has joined it "
                    "from Friends (N + 1 riders), and after a race the leader invites NAME back once NAME has left")
    ap.add_argument("--trackvote", default="", metavar="FMT[:EVENTS]", help="round TV1: bots with the vote's screens "
                    "search matchmaking's FMT (race, jam, showoff; EVENTS slopestyle.bigair.superpipe) like --queue, "
                    "vote (--vote-for) and go again from the match lobby (--again)")
    ap.add_argument("--vote-for", default="none", help="round TV1: each vote's choice, comma-separated (the last "
                    "repeats): random, marathon, 0, 1, none")
    ap.add_argument("--again", type=int, default=1, help="round TV1: the match lobbies each bot goes again from, "
                    "then Leave")
    args = ap.parse_args()
    if args.trackvote:
        if args.trackvote.partition(":")[0] not in ("race", "jam", "showoff"):
            ap.error("--trackvote FMT[:EVENTS]: race, jam or showoff")
        args.queue = True
        FEATURES.append("trackvote")
    if args.lead_party and (not args.social or not 2 <= args.lead_party <= 6):
        ap.error("--lead-party N: 2-6, with --social")
    if args.lead_party and args.ranked and args.lead_party != 2:
        ap.error("--lead-party with --ranked: a duo (N 2)")
    roles = [r for r in args.roles.split(",") if r]
    for i, role in enumerate(roles):
        threading.Thread(target=bot, args=(args, role), daemon=True).start()
        time.sleep(args.gap)
    while not os.path.exists(args.stop):
        time.sleep(0.25)
        with MU:
            done = args.ranked and args.matches and len(RATED) == len(roles) and \
                all(v >= args.matches for v in RATED.values())
            party = roles[:args.lead_party]     # (Race Again may carry without a solo bot: the party's count)
            rode = args.lead_party and not args.ranked and args.matches and \
                all(RIDES.get(r, 0) >= args.matches for r in party)
        if done:
            say("bots", f"every bot rode {args.matches} rated match(es)")
            return 0
        if rode:
            say("bots", f"the party rode {args.matches} race(s)")
            return 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
