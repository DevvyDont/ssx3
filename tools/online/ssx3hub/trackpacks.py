"""The Track Packs (--packs): the catalogue of imported courses, and which of them a client has."""
import json
import os
import re

from . import core, courses, server_exe


# ---- round TO (alpha A7): the hub's Track Packs (docs/online/HUB.md section 47) -------------------------------------
# The box converts its own Tricky and SSX (2000) discs with the release's converter into a pack set (`ssx3-ops
# packs-build`: /srv/ssx3/packs/<converter>/{ssx,tricky}/, each pack's folder with its manifest.json, as
# tools/tracks/convert_pack.py writes it on a player's PC); --packs DIR names the set. At the start, and on the admin's
# `packs reload`, the hub reads each manifest: the tracks a private lobby offers, in the Track Packs menu's order (SSX
# (2000)'s, then SSX Tricky's: the client's PcPack order; each pack by its manifest's "order"), each with its game,
# engine, title, modes and content hash. What a pack track offers (row["modes"]): Race where it has a race world;
# Slopestyle as Jam or Showoff where it has a freestyle world and a Showoff clock (the manifest's "clock", 1/100 s;
# Tricky's Untracked has none); Free Ride (private lobbies only, as SSX 3's). Never Quick Match (SSX 3's only).
# Round BC1: a course of another kind (PACK_KINDS) offers that kind's modes instead (pack_modes): both Untracked
# courses Race (the manifest's "rival": the backcountry's race world), Jam and Showoff (the backcountry's trick event,
# "bcjam", on SSX 3's clock: no Showoff clock needed), Trick Tutorial Jam and Showoff (Big Air). A client before 0.9.11
# (no PACK_KINDS_FEATURE) sees their Free Ride only (pack_track_json) and cannot start their events (pack_need "game").
# A member says which pack tracks it has (PUT /v1/me/tracks: engine -> the first PACK_HASH_SHOWN hex digits of its
# content hash, from its manifests); a member without the lobby's pack track, or with another conversion, is marked
# (`needs`: "pack" or "update") and the host's start is refused with the reason. The race server mounts the track's
# pack folder (SSX3_MOUNTS; the sandbox reads it) and checks the descriptor's `track` line itself (SESSION.md 38).
PACK_GAMES = {"ssx": 0, "tricky": 1}            # a track's `pack`: the client's PcPack (kPcPackSsx 0, kPcPackTricky 1)
PACK_GAME_OF = {v: k for k, v in PACK_GAMES.items()}
PACK_NAMES = {"ssx": "SSX (2000)", "tricky": "SSX Tricky"}
PACK_WORLDS = {"race": "race", "slopestyle": "freestyle", "bcjam": "freestyle", "bigair": "freestyle",
               "freeride": "freeride"}          # event: the track line's world
PACK_HASH_SHOWN = 16                            # the hex digits of a content hash a client sends, and /v1 shows
PACK_TRACKS_MAX = 128                           # the tracks a client may name
ENGINE_RE = re.compile(r"[A-Z0-9_]{1,11}")
HEX_RE = re.compile(r"[0-9a-f]{8,64}")
PACKS = {"dir": "", "set": "", "tracks": [], "notes": []}   # the catalogue (packs_load); tracks in the menu's order


def pack_modes(engine, modes, has, clock):
    """The modes (MODES) Track Packs course ENGINE offers: from its manifest's MODES, its worlds (HAS: a suffix's
    world is there) and its Showoff CLOCK; round BC1: by its kind (PACK_KINDS) when the race server runs its events."""
    kind = courses.pack_type(engine)
    kinds = core.ARGS is None or not core.ARGS.exe or server_exe.server_keys().get("pack_kinds")
    out = []
    if kind == "pack":
        out += ["race"] if "race" in modes and has("R") else []
        out += ["jam", "showoff"] if "freestyle" in modes and has("S") and clock > 0 else []
    elif kinds:
        if "race" in courses.TYPE_EVENTS[kind] and "rival" in modes and has("R"):
            out.append("race")
        if ("bigair" if kind == "bigair" else "freestyle") in modes and has("S"):
            out += ["jam", "showoff"]
    return out + (["freeride"] if "freeride" in modes and has("F") else [])


def packs_load(root):
    """Reads the pack set ROOT (--packs: ROOT/<game>/manifest.json and ROOT/<game>/DATA/WORLDS, the converted
    folders) into PACKS, then the boards (boards_refresh). A track is listed with the modes whose worlds are there; a
    pack without a manifest, or one this hub cannot read, is left out (logged). None when this hub's race server
    has no imported tracks (before round TN). @return the tracks listed"""
    from . import records      # (here: records needs this file while it loads)
    real = os.path.realpath(root) if root else ""
    tracks, notes = [], []
    if real and core.ARGS is not None and core.ARGS.exe and not server_exe.server_keys().get("tracks"):
        notes.append("the race server takes no imported track (before round TN): no Track Packs")
        real = ""
    for game in sorted(PACK_GAMES, key=PACK_GAMES.get) if real else ():
        d = os.path.join(real, game)
        try:
            with open(os.path.join(d, "manifest.json"), "rb") as f:
                m = json.loads(f.read().decode("utf-8"))
        except FileNotFoundError:
            notes.append(f"{game}: no pack")
            continue
        except (OSError, ValueError) as e:
            notes.append(f"{game}: its manifest is unreadable ({e.__class__.__name__})")
            continue
        if not isinstance(m, dict) or m.get("format") != 1 or m.get("pack") != game \
                or not isinstance(m.get("tracks"), dict):
            notes.append(f"{game}: not a manifest of format 1 for this pack")
            continue
        worlds, rows = os.path.join(d, "DATA", "WORLDS"), []
        for engine, t in sorted(m["tracks"].items()):
            if not ENGINE_RE.fullmatch(str(engine)) or not isinstance(t, dict) \
                    or not HEX_RE.fullmatch(str(t.get("hash", ""))) or len(t["hash"]) != 64 \
                    or not isinstance(t.get("modes"), list) \
                    or not os.path.isfile(os.path.join(worlds, engine + ".JSON")):
                notes.append(f"{game}: {engine}: left out (its entry or its files)")
                continue
            has = lambda k: os.path.isfile(os.path.join(worlds, f"{engine}_{k}.BIG"))      # noqa: E731
            try:
                clock, order = int(t.get("clock") or 0), int(t.get("order") or 0)
            except (TypeError, ValueError):
                clock = order = 0
            modes = pack_modes(engine, t["modes"], has, clock)
            # round AK (LEADERBOARDS.md 14.5): "board", the content hash whose boards a conversion keeps (one that
            # changes only what is drawn: tools/tracks/convert_pack.py BOARDS_KEPT); else its own
            board = str(t.get("board", ""))
            board = board if HEX_RE.fullmatch(board) and len(board) == 64 else t["hash"]
            if modes:
                rows.append({"game": game, "pack": PACK_GAMES[game], "engine": engine,
                             "title": str(t.get("title") or engine)[:31], "modes": tuple(modes), "hash": t["hash"],
                             "board": board, "order": order, "clock": clock, "dir": d})
        rows.sort(key=lambda r: (r["order"] or 1 << 20, r["title"]))     # (the menu's: the JSON's order, the title)
        tracks += rows
    PACKS.update(dir=real, set=os.path.basename(real), tracks=tracks, notes=notes)
    records.boards_refresh()
    if root:
        core.log(f"packs: {real or root}: {len(tracks)} tracks ("
                 + ", ".join(f"{PACK_NAMES[g]} {sum(r['game'] == g for r in tracks)}" for g in sorted(PACK_GAMES))
                 + ")" + (f"; {'; '.join(notes)}" if notes else ""))
    return len(tracks)


def pack_row(track):
    """The catalogue's row of TRACK (a Track Packs track: its `pack` and `engine`), or None."""
    try:
        pack = int(track.get("pack", -1))
    except (TypeError, ValueError, AttributeError):
        return None
    eng = str(track.get("engine", ""))
    return next((r for r in PACKS["tracks"] if r["pack"] == pack and r["engine"] == eng), None) if pack >= 0 else None


def pack_problem(track, event=None):
    """track_problem's Track Packs half: why TRACK cannot run online with EVENT (None: its own), or None."""
    row = pack_row(track)
    title = str(track.get("title") or track.get("engine") or "That track")
    if row is None:
        return f"{title} isn't one of this hub's Track Packs tracks." if PACKS["tracks"] else \
            "Track Packs tracks can't be ridden on this hub yet."
    runs = [courses.TYPE_EVENTS[courses.pack_type(row["engine"])][m] for m in row["modes"]]
    if event is not None and event not in runs:
        return (f"{courses.EVENT_NAMES[event]} doesn't run on {row['title']} ({PACK_NAMES[row['game']]}): it offers "
                f"{', '.join(courses.MODE_NAMES[m] for m in row['modes'])}.")
    own = courses.track_event(track)
    if own not in runs:
        return f"{courses.EVENT_NAMES.get(own, own)} doesn't run on {row['title']} ({PACK_NAMES[row['game']]})."
    if event is not None and event != own:
        return f"{courses.EVENT_NAMES[event]} on {row['title']} needs the track's mode {courses.pack_mode(event)}."
    return None


def pack_track_clean(track):
    """A Track Packs track as the hub keeps it: the catalogue's title, location 22, type "pack" (a client's own
    title and location are not trusted). TRACK unchanged when it is not one."""
    row = pack_row(track)
    if row is not None:
        track.update(title=row["title"], location=22, type="pack")
    return track


def has_pack_kinds(acc):
    """ACC's client has the events of the courses in PACK_KINDS (its newest call's X-SSX3-Features): 0.9.11 on."""
    return acc is None or courses.PACK_KINDS_FEATURE in acc.features


def pack_need(acc, track):
    """What ACC lacks to race TRACK: "" (nothing; an SSX 3 track), "pack" (no such track: the pack is not added),
    "update" (another conversion: its content hash differs), or round BC1 "game": its game is older than the track's
    event (a Race, Jam or Showoff on a course in PACK_KINDS; need_wire gives a client "update" for it)."""
    row = pack_row(track)
    if row is None:
        return ""
    have = (acc.tracks or {}).get(row["engine"], "")
    if not have:
        return "pack"
    if row["hash"][:PACK_HASH_SHOWN] != have[:PACK_HASH_SHOWN]:
        return "update"
    return "game" if courses.pack_type(row["engine"]) != "pack" and "mode" in track and courses.track_event(track) != "freeride" \
        and not has_pack_kinds(acc) else ""


def need_wire(need):
    """NEED (pack_need) as the clients read it: "game" is "update" to them (a client before 0.9.11, the only one it is
    for, says "open the SSX3+ launcher to update", which updates the game too)."""
    return "update" if need == "game" else need


PACK_WORDS_MAX = 95     # the client's text field (pc/hub/hub.h kPcHubTextMax, 96 with its NUL)


def pack_need_words(needs, track):
    """The host's refusal (and the members' popup) for NEEDS ([(account, need)]) on TRACK, in the player's words: the
    names when they fit the client's text field (PACK_WORDS_MAX), else how many (each member's row has its mark)."""
    row = pack_row(track)
    pack = PACK_NAMES[row["game"]] if row else "the Track Pack"
    title = row["title"] if row else "this track"
    out = []
    for need, verb in (("pack", f"{pack} for {title}"), ("update", f"to update {pack}"),
                       ("game", f"the game's update for {title}")):
        names = [a.name for a, n in needs if n == need]
        if names:
            out.append(f"{', '.join(names)} {'needs' if len(names) == 1 else 'need'} {verb}")
    if not out:
        return ""
    words = "; ".join(out)
    for tail in (" (Track Packs).", "."):
        if len(words) + len(tail) <= PACK_WORDS_MAX:
            return words + tail
    return f"{len([1 for _, n in needs if n])} riders need {pack} for {title} (Track Packs): see the roster."


def tracks_of(body, acc):
    """PUT /v1/me/tracks: the pack tracks ACC's client has ({engine: content hash's first hex digits}, from its
    manifests). @return whether they changed"""
    t = body.get("tracks")
    if not isinstance(t, dict) or len(t) > PACK_TRACKS_MAX:
        raise core.Fail(400, "bad_request", "Bad tracks.")
    out = {}
    for k, v in t.items():
        if not isinstance(k, str) or not ENGINE_RE.fullmatch(k) or not isinstance(v, str) or not HEX_RE.fullmatch(v):
            raise core.Fail(400, "bad_request", "Bad tracks.")
        out[k] = v[:PACK_HASH_SHOWN]
    changed = out != acc.tracks
    acc.tracks = out
    return changed


def pack_track_json(row, acc=None):
    """A catalogue track as /v1 gives it (the lobby's track browser): its game, engine, title, modes, the content
    hash's first PACK_HASH_SHOWN hex digits, its place in the menu, and what ACC lacks for it (`needs`). Round BC1:
    a course in PACK_KINDS shows a client before 0.9.11 its Free Ride only."""
    t = {"pack": row["pack"], "engine": row["engine"]}
    modes = [m for m in row["modes"] if m == "freeride" or courses.pack_type(row["engine"]) == "pack"
             or has_pack_kinds(acc)]
    return {"game": row["game"], "pack": row["pack"], "engine": row["engine"], "title": row["title"],
            "modes": modes, "hash": row["hash"][:PACK_HASH_SHOWN], "order": row["order"],
            "needs": pack_need(acc, t) if acc is not None else ""}
