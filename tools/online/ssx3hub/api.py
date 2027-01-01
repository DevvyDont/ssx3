"""The game's HTTP API, /v1: every call but the topics' own (route), the status and the caller's own account, and the
checks of what a client sends. docs/online/HUB.md sections 5 and 6; the server under it is http_server.py.
"""
import hashlib
import json
import os
import re
import time
import urllib.error
import urllib.parse
import urllib.request

from . import (
    accounts, achievement_store, career, core, courses, gear, lobbies, matchmaking, parties, presence, profiles, races,
    ranked_queue, ranked_rating, server_exe, signin, social, trackpacks, trackvote)


BODY_MAX, CRASH_MAX, CRASH_PER_DAY = 64 * 1024, 256 * 1024, 3


def crash_intake(acc, body):
    """Round AH: POST /v1/crash {text, kind}: a tester's text crash report (opt-in, ALPHA.md 6.7) into --crash-dir."""
    if not core.ARGS.crash_dir:
        raise core.Fail(404, "not_found", "No crash reports here.")
    text, kind = body.get("text"), str(body.get("kind") or "crash")[:32]
    if not isinstance(text, str) or not text.strip():
        raise core.Fail(400, "bad_request", "A crash report is text.")
    day = time.strftime("%Y%m%d")
    n = core.S.crashes.get((acc.id, day), 0)
    if n >= CRASH_PER_DAY:
        raise core.Fail(429, "rate_limited", "Thanks: three crash reports a day is plenty.")
    core.S.crashes = {k: v for k, v in core.S.crashes.items() if k[1] == day}
    core.S.crashes[(acc.id, day)] = n + 1
    clean = "".join(ch for ch in text if ch in "\n\t" or (ch.isprintable() and ch != "\x7f"))[:CRASH_MAX]
    name = f"{time.strftime('%Y%m%d-%H%M%S')}_acc{acc.id}_{n + 1}"
    head = (f"crash report: account {acc.id} ({acc.name or 'no name'}), kind {re.sub(r'[^a-z0-9_-]', '', kind)}, "
            f"build {core.BUILD.get()[:40]}, data {core.DATA.get()[:16]}, received {time.strftime('%Y-%m-%d %H:%M:%S')}\n\n")
    fd = os.open(os.path.join(core.ARGS.crash_dir, name + ".txt"), os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8", errors="replace") as f:
        f.write(head + clean)
    core.log(f"crash: a report from account {acc.id} ({len(clean)} characters): {name}.txt")
    return {"crash": {"id": name}}


# Round AH: the request bodies' fields and their types (any other key is ignored); a wrong type is 400
FIELD_TYPES = {"name": str, "provider": str, "device_code": str, "refresh": str, "boot": (bool, int),
               "ready": (bool, int), "again": (bool, int), "member": int, "mode": int, "format": str, "rider": int,
               "event": str, "visibility": (int, str), "region": (int, str), "pool": int, "empty_slots": int,
               "riders": list, "looks": list, "cosmetics": list,
               "settings": dict, "track": dict, "rules": dict, "text": str, "kind": str, "tracks": dict}
TRACK_KEYS = {"pack": int, "location": int, "engine": str, "title": str, "mode": int, "format": str,
              "type": str}             # round TB: an SSX 3 track's type (TYPES), its track table row with the location
SETTINGS_KEYS = ("track", "rules", "empty_slots", "visibility", "region")


def check_fields(body):
    for k, t in FIELD_TYPES.items():
        if k in body and body[k] is not None and not isinstance(body[k], t):
            raise core.Fail(400, "bad_request", f"Bad field {k}.")
        if isinstance(body.get(k), str) and len(body[k]) > (CRASH_MAX if k == "text" else 512):
            raise core.Fail(400, "bad_request", f"Field {k} is too long.")


def clean_track(t):
    """A client's track: its known keys only, typed, strings short (round AH: it is stored and sent to everyone)."""
    if not isinstance(t, dict):
        raise core.Fail(400, "bad_request", "Bad track.")
    out = {}
    for k, typ in TRACK_KEYS.items():
        v = t.get(k)
        if v is None:
            continue
        if not isinstance(v, typ) or (typ is int and not -1000 <= v <= 1000):
            raise core.Fail(400, "bad_request", f"Bad track field {k}.")
        out[k] = v[:48] if typ is str else v
    out.setdefault("pack", -1)
    out.setdefault("location", 0)
    out.setdefault("engine", "")
    out.setdefault("title", "")
    if "type" in out and out["type"] not in courses.TYPES:
        raise core.Fail(400, "bad_request", "Bad track field type.")
    c = courses.course_of(out)          # round TB: a client before the track's type: its location's first row
    if c is not None:
        out.setdefault("type", c.type)
    # round EV: a backcountry track (14-16) with no mode is the Free Ride it was before its mode named the event (TB:
    # its row's default mode)
    out.setdefault("mode", courses.pack_mode(courses.course_event(c, courses.course_default(c))) if c is not None
                   else 0)
    return out


def clean_settings(st):
    """A lobby's settings from a client: the known keys, typed (round AH)."""
    if not isinstance(st, dict):
        raise core.Fail(400, "bad_request", "Bad settings.")
    out = {k: st[k] for k in SETTINGS_KEYS if k in st and st[k] is not None}
    check_fields(out)
    if "track" in out:
        out["track"] = clean_track(out["track"])
    for k in ("visibility", "region"):         # (the client sends numbers; a string is kept short)
        if isinstance(out.get(k), str):
            out[k] = out[k][:24]
    return out


def status_json():
    """/v1/status. Round S1 (SOCIAL.md 3.3, 7.2, 7.7): `features` ("social" with --social on), `instance` (random at
    each start: a client tells a restart by it); Appear offline riders are left out of `online.riders`."""
    racing = sum(r.state == "racing" for r in core.S.races.values())
    # round SV2: "spectate", lobby spectators (a 0.9.6 client shows the Spectate / Ride toggle only then)
    # round K5: "ctm" with --ctm (a client shows its Conquer the Mountain entry only then: CTM3_TECH.md 11)
    extra = {"features": (["social"] if social.social_on()
                          else []) + [lobbies.SPECTATE_FEATURE] + (["ctm"] if career.CTM is not None else []),
             "instance": core.S.instance}
    if core.ARGS is not None and core.ARGS.alpha:  # round AH: the alpha's message, maintenance and build
        return dict({"message": core.S.maintenance or core.ARGS.message, "region": core.ARGS.region, "ping_ms": 0,
                     "maintenance": bool(core.S.maintenance), "min_build": core.ARGS.builds.split(",")[0]
                     if core.ARGS.builds != "*"
                     else "", "online": {"riders": sum(a.events is not None and not social.appear_offline(a)
                                                       for a in core.S.accounts.values()),
                                         "races": racing, "searching": len(core.S.queue)}}, **extra)
    return dict({"message": "SSX 3 Online stand-in (hub_stub.py, loopback)", "region": "Local (stub)", "ping_ms": 1,
                 "maintenance": False, "min_build": "",
                 "online": {"riders": sum(not social.appear_offline(a) for a in core.S.accounts.values()),
                            "races": racing,
                            "searching": len(core.S.queue)}}, **extra)


def me_json(acc, packs=False):
    """The account as its client sees it. Round TO: PACKS, the hub's Track Packs tracks (`tracks`, in the menu's
    order, each with what this account lacks for it), on GET /v1/me and PUT /v1/me/tracks."""
    racing = acc.race is not None and acc.race.state == "racing"
    watching = racing and acc in getattr(acc.race, "spectators", ())   # round SV2: Watch again, not Rejoin event
    out = {"id": acc.id, "name": acc.name if acc.name_set else "", "name_set": acc.name_set,
           "account": signin.PROVIDERS.get(acc.provider, "Test name"), "level": 0, "progress": 0, "riders": acc.riders,
           "looks": gear.looks_forward(acc), "look": achievement_store.look_json(acc),    # (its own trail, for the game)
           "lobby": acc.lobby.code if acc.lobby else None,
           "active_race": acc.race.id if racing else None,
           "party": parties.party_json(acc.party, acc) if social.social_on() else None}  # round S2 (SOCIAL.md 7.2)
    if watching:
        out["active_spectate"] = True
    if acc.notice:                              # round K7: once, until DELETE /v1/me/notice (the looks' migration)
        out["notice"] = acc.notice
    if packs:
        out["tracks"] = [trackpacks.pack_track_json(r, acc) for r in trackpacks.PACKS["tracks"]]
    return out


def check_client(acc, build, data, gated):
    """Round H3: the build (426 old_build: Update needed) and, for queue and lobby calls, the game data (409
    data_mismatch: S17). --builds / --data list what the service accepts; unset, anything goes. Round VS: the account
    keeps the build of its newest call (the admin's status / accounts), and the 426 names both builds: the message
    and "need" / "need_label" (the first --builds id, the current release)."""
    if acc is not None:
        acc.build, acc.data = build[:64], data[:16]
        acc.features = trackvote.features_of(core.FEATURES.get())  # round TV1: its client's features (X-SSX3-Features)
    if core.ARGS.builds and core.ARGS.builds != "*" and build not in core.ARGS.builds.split(","):
        need = core.ARGS.builds.split(",")[0]
        raise core.Fail(426, "old_build",
                        f"You have {core.build_label(build)}; the server needs {core.build_label(need)}. "
                        "Update the game." + (f" {core.ARGS.download}" if core.ARGS.download else ""),
                        {"need": need, "need_label": core.build_label(need), "have_label": core.build_label(build)})
    if gated and core.ARGS.data and core.ARGS.data != "*" and data.lower() not in core.ARGS.data.lower().split(","):
        raise core.Fail(409, "data_mismatch", "Your game data differs from SSX 3 Online's (the disc, or a Track Pack's "
                        "files).")


def route(method, path, acc, body):
    """One call. @return the reply object (200), or raises Fail."""
    p = path.strip("/").split("/")
    if p[:2] == ["v1", "status"]:
        check_client(None, core.BUILD.get(), "", False)
        return {"status": status_json()}
    if acc is None:
        raise core.Fail(401, "signed_out", "Sign in first.")
    acc.seen = time.monotonic()                 # round HL (fork issue #6): a call is a sign of life
    gated = (p == ["v1", "queue"] and method == "POST") or (p[:2] in (["v1", "lobbies"], ["v1", "friends"])
                                                            and method == "POST" and (p == ["v1", "lobbies"]
                                                                                      or p[-1] == "join")) \
        or (p[:2] == ["v1", "invites"] and method == "POST" and p[-1] == "accept")     # (round S2: into a place)
    check_client(acc, core.BUILD.get(), core.DATA.get(), gated)
    if core.S.maintenance and (gated or (p[:2] == ["v1", "lobbies"] and p[-1] == "start")
                               or (p[:2] == ["v1", "races"] and p[-1] == "vote")):
        raise core.Fail(503, "maintenance", core.S.maintenance)  # round AH: running races finish; nothing new starts
    if p == ["v1", "crash"] and method == "POST":       # round AH: a tester's text crash report (opt-in)
        return crash_intake(acc, body)
    if p == ["v1", "me"] and method == "GET":
        if acc.race is not None and getattr(acc.race, "vote_open", False):
            acc.race.vote_returned(acc)             # round URC2: back from the race: the vote counts from here
        return {"me": me_json(acc, packs=True)}     # (round S2: with its party)
    if p == ["v1", "me", "tracks"] and method == "PUT":     # round TO: the pack tracks this client has
        if trackpacks.tracks_of(body, acc) and acc.lobby is not None:
            acc.lobby.broadcast()                           # (its members' marks)
        return {"me": me_json(acc, packs=True)}
    if len(p) == 3 and p[:2] == ["v1", "names"] and method == "GET":   # round H5: is a name free?
        name = urllib.parse.unquote(p[2])
        bad = accounts.name_verdict(name, acc)  # round LB2 (H3): the check the internal API shares
        if bad:
            raise bad
        return {"name": name, "available": True}
    if p == ["v1", "me", "name"] and method == "PUT":
        name = str(body.get("name") or "")
        bad = accounts.name_verdict(name, acc, renaming=True)
        if bad:
            raise bad
        accounts.name_take(acc, name)
        return {"me": me_json(acc)}
    if not acc.name_set and p[:2] != ["v1", "me"]:
        raise core.Fail(403, "name_required", "Choose your rider name first.")
    if career.CTM is not None:                  # round K4: online Conquer the Mountain's calls (--ctm)
        if gated and acc.id in career.CTM.sessions:
            sess = career.CTM.sessions[acc.id]
            if sess.state != "parked" or any((x or {}).get("state") == "running"
                                             for x in (sess.order, sess.order_by.get(acc.id))):
                raise core.Fail(409, "in_session", "Your career session is still on.")
            # round K15: a paused one ends (the career is stored) where the player goes on to something else
            if sess.partner is not None:
                sess.leave(acc, "another event")
            else:
                sess.end("another event")
        obj = career.ctm_route(method, p, acc, body)
        if obj is not None:
            return obj
    obj = social.social_route(method, p, acc, body)  # round S1: friends, requests, blocks, prefs (SOCIAL.md 7.2)
    if obj is None:
        obj = parties.party_route(method, p, acc, body)  # round S2: the party, invites, busy (SOCIAL.md 7.2)
    if obj is not None:
        return obj
    if p == ["v1", "me", "riders"] and method == "PUT":
        if gear.riders_of(body, acc, strict=True):
            gear.look_changed(acc)
        return {"me": me_json(acc)}
    if p == ["v1", "me", "profile", "prefs"] and method == "PUT":      # round R1 (RANKED.md 6.2)
        return {"prefs": profiles.prefs_set(acc, body)[0]}
    if p == ["v1", "me", "achievements", "seen"] and method == "POST":  # round ACHUB: the game showed the new ones
        return achievement_store.seen(acc, body)
    if p == ["v1", "me", "notice"] and method == "DELETE":     # round K7: the client showed it
        if acc.notice:
            acc.notice = ""
            accounts.save_state()
        return {"me": me_json(acc)}
    if p == ["v1", "me", "look"] and method == "PUT":
        if gear.set_look(body, acc):
            gear.look_changed(acc)
        return {"me": me_json(acc)}
    if p == ["v1", "queue"] and method == "POST":
        if parties.party_of(acc) is not None:   # round S2 (SOCIAL.md 4.4, 4.6): the leader takes the party
            return parties.party_queue(parties.party_of(acc), acc, body)
        if acc.lobby:                           # round HL (fork issue #6): the client searches from the hub only
            presence.drop_stale(acc, "Quick Match from the hub", keep_race=False)
        if acc.pending is not None:             # round TV1: a search from a vote leaves the vote first
            trackvote.pending_leave(acc)
        gear.riders_of(body, acc)
        picks = body.get("picks") is not None
        keys, ranked = matchmaking.queue_request(body)  # round MM (HUB.md 57): `picks`, or the old single search
        if picks and acc.ticket and set(matchmaking.qkeys(acc)) != set(keys):
            matchmaking.queue_cancel(acc)       # round MM: other picks: a new search (its time restarts)
        if ranked:                              # round R2 (RANKED.md 4.1, 4.3): {"ranked": "race" | "showoff"}
            lads = [k[2] for k in keys] if picks else keys[0][2]    # (round UR: keys read showoff as trick)
            if not picks and acc.ticket and acc.queue_key[2] != keys[0][2]:
                matchmaking.queue_cancel(acc)
            if body.get("duo") is not None:     # round R2: a test-only duo (--test-duos) until parties (SOCIAL.md S2)
                if not getattr(core.ARGS, "test_duos", False):
                    raise core.Fail(400, "bad_request", "Duos come with parties.")
                mate = next((a for a in core.S.accounts.values() if a.name_set and a.name == str(body["duo"])
                             and a.events is not None), None)
                if mate is None or mate is acc:
                    raise core.Fail(404, "not_found", "No such rider online.")
                return ranked_queue.ranked_search_group([acc, mate], lads)
            return ranked_queue.ranked_search(acc, lads)
        if acc.ticket and acc.queue_key[2]:     # round R2: from a ranked search to Quick Match
            matchmaking.queue_cancel(acc)
        if any(k[1] == "jam" for k in keys) and not server_exe.server_keys()["jam"] and core.ARGS.showoff is None:
            raise core.Fail(409, "not_allowed", "Jam is not available on this game server yet: pick Showoff.")
        ranked_rating.qm_cooldown_check([acc])  # round UR (RANKED.md 19.3): from the second leave in 24 h
        if not acc.ticket:
            if len(keys) > 1:
                courses.QUEUE_RNG.shuffle(keys)  # round MM: a tie between picks is a fair draw
            acc.queue_keys = keys
            acc.ticket = core.S.next_ticket
            core.S.next_ticket += 1
            core.S.queue.append((acc, time.monotonic()))  # (round PT: monotonic, as every time-out here)
            core.log(f"queue: {acc.name} ({len(core.S.queue)} searching)" + (
                     "; picks " + ", ".join(" ".join(x for x in k[:2] if x) for k in keys) if len(keys) > 1 else ""))
        return {"queue": matchmaking.queue_json(acc)}
    if p == ["v1", "queue", "unranked"] and method == "POST":     # round R2: "Race unranked with them?"
        return ranked_queue.ranked_unranked_yes(acc)
    if p[:2] == ["v1", "queue"] and method == "DELETE":
        if acc.pending is not None:             # round TV1: Back on the vote screen (an older client's Match found)
            trackvote.pending_leave(acc)
        matchmaking.queue_cancel(acc) if acc.ticket else None  # (round S2: any member cancels the party's entry)
        return {"queue": matchmaking.queue_json(acc)}
    if len(p) in (3, 4) and p[:2] == ["v1", "matches"]:      # round TV1 (HUB.md 63.3): a match voting
        mid = int(p[2]) if p[2].isascii() and p[2].isdigit() and len(p[2]) < 10 else -1
        if len(p) == 3 and method == "GET":
            pm = core.S.pending.get(mid)
            if pm is not None and acc in pm.humans:
                return {"match": pm.match_json(acc)}
            r = core.S.races.get(mid)
            if r is not None and acc in r.humans:
                return {"match": r.match_json()}
            raise core.Fail(404, "not_found", "No such match.")
        if len(p) == 4 and p[3] == "vote" and method == "POST":
            return trackvote.pending_vote(acc, mid, body)
        if len(p) == 4 and p[3] == "leave" and method == "POST":
            if acc.pending is None or acc.pending.id != mid:
                raise core.Fail(409, "not_allowed", "You are not in that match's vote.")
            trackvote.pending_leave(acc)
            return {"queue": matchmaking.queue_json(acc)}
    if p == ["v1", "lobbies"] and method == "POST":
        pt = parties.party_of(acc)
        if pt is not None:                      # round S2 (SOCIAL.md 4.5): the leader makes it, the party in it
            if acc is not pt.leader:
                raise core.Fail(409, "party", parties.PARTY_WORDS["lobby"])
            parties.party_move_check(pt)
            if pt.size() > core.ARGS.lobby_max:
                raise core.Fail(409, "party", f"Your party is {pt.size()}: a lobby holds {core.ARGS.lobby_max}.")
            if acc.ticket:
                parties.party_stop_search(pt, f"{acc.name} made a lobby")
            parties.party_vote_leave(pt)
        elif acc.lobby or acc.ticket:           # round HL (fork issue #6): the client creates from the hub only
            presence.drop_stale(acc, "a new lobby", keep_race=False)
        gear.riders_of(body, acc)
        settings = clean_settings(body.get("settings") or {})      # round AH: the known keys, typed
        settings.setdefault("track", courses.POOL[0])
        trackpacks.pack_track_clean(settings["track"])  # round TO: a Track Packs track as the catalogue names it
        if core.ARGS.track is not None:         # round N11: tests race the location they name (and at the start)
            settings["track"] = courses.POOL[core.ARGS.track]
        why = courses.track_problem(settings["track"])  # round HL2: a stored pick no longer offered (a Track Packs
                                                        # track)
        if why:
            core.log(f"lobby: {acc.name}'s track refused ({why}): {courses.POOL[0]['title']} instead")
            settings["track"], settings["rules"] = courses.POOL[0], None
        preset = None
        if core.ARGS.preset:                    # round HL2: the host launcher's preset (tests): every new lobby
            preset = courses.preset_settings(core.ARGS.preset)
            settings["track"], settings["rules"] = preset["track"], preset["rules"]
        settings.setdefault("empty_slots", 0)
        settings.setdefault("visibility", 1)    # round S1 (SOCIAL.md 4.5, Q-S3): new lobbies: friends can join
        settings["rules"] = courses.rules_fit(settings.get("rules"),
                                              courses.track_event(settings["track"]),  # round OL1b
                                              settings["track"])
        settings["event"] = courses.track_event(settings["track"])  # round HL2: the course's, for every member to read
        settings.pop("mode", None)
        notice = ""
        if pt is not None and pt.size() > 2 and settings["rules"]["format"] == "showoff":
            # round S2 (4.3): a party of 3+ can't play a Showoff (a 1v1): the new lobby plays Jam (a toast says so)
            settings["rules"] = courses.rules_fit(dict(settings["rules"], format="jam"), settings["event"],
                                                  settings["track"])
            notice = f"Showoff is a 1v1: your party of {pt.size()} plays Jam."
        lb = lobbies.Lobby(acc, settings, lobbies.new_code())
        core.S.lobbies[lb.code] = lb
        acc.lobby = lb
        core.log(f"lobby {lb.code}: created by {acc.name}" + (f" with its party ({pt.size()})" if pt is not None
                                                              else ""))
        if preset:
            core.log(f"lobby {lb.code}: preset {core.ARGS.preset!r}: {courses.settings_line(settings)}")
        if pt is not None:
            for a in pt.accs():
                if a is not acc:
                    lobbies.lobby_enter(lb, a, "with the host's party")
            lb.broadcast()
            parties.party_broadcast(pt)
            if notice:
                return {"lobby": lb.json(), "notice": notice}
        return {"lobby": lb.json()}
    if len(p) == 4 and p[:2] == ["v1", "lobbies"]:
        verb = p[3]
        if verb == "join":
            lb = core.S.lobbies.get(p[2].upper())
            if lb is None:
                raise core.Fail(404, "not_found", "No lobby has that code.")
            return social.lobby_join(lb, acc, body, "code")  # (round S1: one function with Friends' join)
        lb = acc.lobby
        if lb is None or str(lb.id) != p[2] or verb not in ("leave", "look", "ready", "settings", "kick", "start",
                                                             "end", "back", "again", "spectate"):
            raise core.Fail(409, "not_allowed", "You are not in that lobby.")
        if lb.matchmade and verb != "look":     # round TV1 (HUB.md 63.4): a match lobby: back, Go again, Leave
            if verb == "back" and method == "POST":
                return trackvote.mm_back(lb, acc, body.get("watching") is True)
            if verb == "again" and method == "POST":
                return trackvote.mm_again(lb, acc, bool(body.get("yes")))
            if verb == "leave":
                if acc.pending is not None:
                    trackvote.pending_leave(acc)
                elif lb.state == "open":
                    trackvote.mm_again(lb, acc, False)
                else:
                    lb.remove(acc)
                    core.log(f"lobby {lb.code}: {acc.name} left")
                return {"lobby": {"state": "none"}}
            if verb == "spectate":              # round SV2 (decision 4): private lobbies only
                raise core.Fail(409, "not_allowed", "Spectating is for private lobbies.")
            raise core.Fail(409, "not_allowed", "A match lobby has no host: Go again or Leave.")
        if verb in ("back", "again"):
            raise core.Fail(409, "not_allowed", "Only a match lobby has that.")
        if verb == "leave":
            pt = parties.party_of(acc)
            if pt is not None and acc is pt.leader:     # round S2 (SOCIAL.md 4.5): the party leaves with its leader
                parties.party_lobby_leave(pt, lb)
            else:                               # (a member leaves the lobby and its party: Lobby.remove)
                lb.remove(acc)
            core.log(f"lobby {lb.code}: {acc.name} left")
            return {"lobby": {"state": "none"}}
        if verb == "look":                     # round H4: PUT /v1/lobbies/{id}/look {rider, cosmetics}
            if gear.set_look(body, acc):
                gear.look_changed(acc)
            return {"lobby": lb.json()}
        if verb == "spectate" and method == "POST":     # round SV2: yourself, or the host anyone (decision 3)
            return lobbies.lobby_spectate(lb, acc, body)
        if verb == "ready":
            m = lb.find(acc)
            if lb.state != "open":
                raise core.Fail(409, "not_allowed", "The event is starting.")
            if lobbies.is_spectator(m):         # round SV2: a spectator rides nothing, so readies nothing
                raise core.Fail(409, "not_allowed", "You are spectating.")
            want = bool(body.get("ready"))
            if acc is lb.host:                  # round LU (fork issue #74): the host is always ready (a no-op)
                return {"lobby": lb.json()}
            if want and not m[2]:
                lb.ready_counter += 1
                m[3] = lb.ready_counter
            elif not want:
                m[3] = 0
            m[2] = want
            lb.broadcast()
            return {"lobby": lb.json()}
        if verb in ("settings", "kick", "start", "end") and acc is not lb.host:
            raise core.Fail(409, "not_allowed", "Only the host can do that.")
        if verb == "settings":
            new = dict(lb.settings)
            new.update(clean_settings(body))    # round AH: the known keys, typed
            # round HL2: an event only on its own courses (the client's `event`, or the course's); never stored
            why = courses.track_problem(new["track"], body.get("event") if "event" in body else None)
            if why:
                core.log(f"lobby {lb.code}: settings refused: {why}")
                raise core.Fail(409, "not_allowed", why)
            trackpacks.pack_track_clean(new["track"])  # round TO: a Track Packs track as the catalogue names it
            new["event"] = courses.track_event(new["track"])
            # round OL1b: the rules fit the track's event; Showoff only with two riders at most
            new["rules"] = courses.rules_fit(new.get("rules"), courses.track_event(new["track"]), new["track"])
            why = courses.mode_problem(new["track"], new["rules"])  # round TB: a mode the track table offers on the
                                                                    # track
            if why:
                core.log(f"lobby {lb.code}: settings refused: {why}")
                raise core.Fail(409, "not_allowed", why)
            if new["rules"]["format"] == "showoff" and len(lobbies.lobby_riders(lb)) > 2:  # (round SV2: riders only)
                raise core.Fail(409, "not_allowed",
                                f"Showoff is a 1v1: the lobby has {len(lobbies.lobby_riders(lb))} riders.")
            if lb.state != "open":
                raise core.Fail(409, "not_allowed", "The event is under way.")
            lb.settings = new
            core.log(f"lobby {lb.code}: {courses.settings_line(new)}")  # round TB: with the type and mode
            lb.broadcast()
            return {"lobby": lb.json()}
        if verb == "end":                       # round OL1b: the host's End match
            if lb.race is None or not lb.race.end_by_host():
                raise core.Fail(409, "not_allowed", "No match is under way.")
            return {"lobby": lb.json()}
        if verb == "kick":
            victim = next((a for a, *_ in lb.members if a.id == body.get("member") and a is not acc), None)
            if victim is None:
                raise core.Fail(409, "not_allowed", "No such member.")
            lb.removed.add(victim.id)           # round S1 (SOCIAL.md 4.5): kept out of this lobby by any path
            lb.remove(victim, "lobby.kicked", "The host removed you from the lobby.")
            return {"lobby": lb.json()}
        if verb == "start":
            # (LU: the host is ready; round SV2: the riders: a spectator needs no ready)
            if lb.state != "open" or not all(lb.is_ready(m) for m in lobbies.lobby_riders(lb)):
                raise core.Fail(409, "not_allowed", "Everyone must be ready.")
            humans = lobbies.lobby_order(lb)    # fork issue #54: the order its members' `assigned` came from
            watchers = [m[0] for m in lobbies.lobby_spectators(lb)]  # round SV2: the line-up counts riders only
            fmt = "showoff" if core.ARGS.showoff is not None else lb.settings["rules"]["format"]
            if fmt == "jam" and not server_exe.server_keys()["jam"]:
                raise core.Fail(409, "not_allowed", "Jam is not available on this game server yet: pick Showoff.")
            why = races.lineup_problem(fmt, len(humans))  # round SJ: the line-up the race server takes (LINEUPS)
            if why:
                core.log(f"lobby {lb.code}: start refused: {why} ({len(humans)} rider(s), format {fmt or 'none'})")
                raise core.Fail(409, "not_allowed", why)
            chosen = core.ARGS.track is not None or core.ARGS.showoff is not None      # (the hub's own track instead)
            why = None if chosen else courses.track_problem(lb.settings["track"])
            if why and not core.ARGS.test_force_event:     # round HL2: never start an impossible event
                core.log(f"lobby {lb.code}: start refused: {why}")
                raise core.Fail(409, "not_allowed", why)
            # (round SV2: a spectator's game loads the course too: it needs the Track Packs track as a rider does)
            needs = [(a, trackpacks.pack_need(a, lb.settings["track"])) for a in humans + watchers] \
                if core.ARGS.track is None and core.ARGS.showoff is None else []
            why = trackpacks.pack_need_words([x for x in needs if x[1]], lb.settings["track"])
            if why:                             # round TO: every rider has the lobby's Track Packs track, this one
                core.log(f"lobby {lb.code}: start refused: {why}")
                raise core.Fail(409, "track_missing", why)
            core.log(f"lobby {lb.code}: started by {acc.name}: {', '.join(a.name for a in humans)}"
                     + (f"; spectating: {', '.join(a.name for a in watchers)}" if watchers else ""))
            more = {"spectators": watchers} if watchers else {}     # (the suites' stand-ins take none)
            if core.ARGS.showoff is not None:
                races.start_race(humans, courses.showoff_track(), lb, **more)
            else:
                races.start_race(humans, courses.POOL[core.ARGS.track] if core.ARGS.track is not None
                                 else lb.settings.get("track") or courses.POOL[0],
                                 lb, lb.settings["rules"] if core.ARGS.track is None else None, **more)
            return {"lobby": lb.json()}
    if len(p) == 4 and p[:2] == ["v1", "races"]:
        r = core.S.races.get(int(p[2])) if p[2].isascii() and p[2].isdigit() and len(p[2]) < 10 else None
        if r is None:
            raise core.Fail(404, "not_found", "No such event.")
        if p[3] == "vote" and method == "POST":
            if acc not in r.humans or not r.vote(acc, bool(body.get("again"))):
                raise core.Fail(409, "not_allowed", "The vote is closed.")
            return {"vote": r.vote_json()}
        if p[3] == "results":
            return {"results": r.results_for(acc) if acc in r.humans else r.results}    # (round R1: own XP)
        if p[3] == "rejoin" and method == "POST":
            return r.rejoin(acc)
    raise core.Fail(404, "not_found", f"No call {method} {path}.")


def json_etag(obj):
    """A reply's ETag (strong, quoted): the records' reads on both APIs, and the internal API's race reads."""
    return '"' + hashlib.sha256(json.dumps(obj, sort_keys=True).encode()).hexdigest()[:32] + '"'
