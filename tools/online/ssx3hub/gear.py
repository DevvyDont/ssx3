"""What a rider wears and rides with: the looks (shown gear), the uber tricks and the cheat characters a client sends, and,
with online Conquer the Mountain on, which of them its career owns.
"""
import json

from . import accounts, career, career_sessions, career_store, core


LOOK_MAX = 64          # a look's bolt ids (the client's kPcHubLookItems)


def look_ok(look):
    """A look: at most LOOK_MAX distinct bolt ids. Without --ctm online cosmetics are all unlocked (HUB.md section 11);
    round K7 (HUB.md 76): with --ctm each id must be one the rider's online career owns (riders_of, set_look)."""
    return (isinstance(look, list) and len(look) <= LOOK_MAX and len(set(look)) == len(look)
            and all(isinstance(i, int) and 0 <= i < 65535 for i in look))


UBER_VARIANTS = (6, 6, 6, 6, 11, 11)   # round DS: kGrabDB's uber variants of the grabs L2, L1, R1, R2, L2+L1, R1+R2


def uber_ok(u):
    """Round DS: one rider's uber tricks: [] (the character's defaults) or each grab's second-tier variant, one the
    career's uber-trick store offers (2 .. the grab's variants - 1; pc/net/race.cpp UberOk)."""
    return isinstance(u, list) and (not u or len(u) == 6 and all(
        isinstance(v, int) and not isinstance(v, bool) and 2 <= v < n for v, n in zip(u, UBER_VARIANTS)))


def riders_of(body, acc, strict=False):
    """The Riders list and (round H4) its looks, in rank order; round DS: each rank's career uber tricks ("ubers",
    a rank that is not valid: its defaults). Round K7 (--ctm): a looks list with an item the online career does not
    own for that rank's character is not taken (STRICT, PUT /v1/me/riders: refused, 403 not_owned), and ubers it does
    not own are the rank's defaults. @return True when the riders or looks changed."""
    before = (list(acc.riders), [list(x) for x in acc.looks])
    r = body.get("riders")
    if isinstance(r, list) and len(r) == 6 and len(set(r)) == 6 and all(isinstance(c, int) and 0 <= c < 10 for c in r):
        acc.riders = r
    looks = body.get("looks")
    owned = ctm_owned(acc)                      # round K7: with --ctm, only what the online career owns
    if isinstance(looks, list) and len(looks) == 6 and all(look_ok(x) for x in looks):
        bad = [(k, look_unowned(owned, acc.riders[k], x)) for k, x in enumerate(looks)] if owned is not None else []
        bad = [(k, b) for k, b in bad if b]
        if bad:
            core.log(
                f"career: {acc.name}'s looks refused: rank {bad[0][0] + 1} wears {len(bad[0][1])} item(s) the online "
                f"career does not own ({len(bad)} rank(s))")
            if strict:
                raise core.Fail(403, "not_owned", "That look has gear your online career doesn't own.")
        else:
            acc.looks = looks
    ubers = body.get("ubers")
    if isinstance(ubers, list) and len(ubers) == 6:
        acc.ubers = [list(u) if uber_ok(u) and ubers_owned(owned, acc.riders[k], u) else []
                     for k, u in enumerate(ubers)]
    return before != (acc.riders, acc.looks)


def set_look(body, acc):
    """PUT /v1/me/look (or the lobby's): {rider, cosmetics} sets that rider's look in the account's list."""
    rider, look = body.get("rider"), body.get("cosmetics")
    if not isinstance(rider, int) or rider not in acc.riders:
        raise core.Fail(400, "bad_rider", "That rider is not in your Riders list.")
    if not look_ok(look):
        raise core.Fail(400, "bad_look", "That look is not valid.")
    owned = ctm_owned(acc)                      # round K7: with --ctm, only what the online career owns
    bad = look_unowned(owned, rider, look) if owned is not None else []
    if bad:
        core.log(
            f"career: {acc.name}'s look of {career_store.career_rec().CHARACTERS[rider]} refused: {len(bad)} item(s) the online "
            "career does not own")
        raise core.Fail(403, "not_owned", "That look has gear your online career doesn't own.")
    k = acc.riders.index(rider)
    changed = acc.looks[k] != look
    acc.looks[k] = look
    return changed


def look_changed(acc):
    """A member's look changed: their lobby hears it (each client reloads only that rider)."""
    accounts.save_state()
    if acc.lobby is not None:
        acc.lobby.broadcast()


# ---- round K7: online looks, uber tricks and cheat characters only from the online career (--ctm; CTM3_DESIGN.md
# 10.4, CTM3_TECH.md 6.4, 9; HUB.md 76) ----

def ctm_template_summary():
    """A new career's summary (the new career job's template for the hub's exe: meta career_new), cached by its hash;
    None before the job ran once."""
    tmpl = career.CTM.store.meta("career_new") if career.CTM is not None else None
    if not tmpl:
        return None
    if career.CTM.tmpl_summary is None or career.CTM.tmpl_summary[0] != tmpl["hash"]:
        b = career.CTM.store.blob(tmpl["hash"])
        if b is None:
            return None
        career.CTM.tmpl_summary = (tmpl["hash"], career_store.career_rec().summary_of(b[0], ext_dict(b[1])))
    return career.CTM.tmpl_summary[1]


def ext_dict(ext):
    """A career's ext bytes ("key value" lines) as a dict."""
    return dict(ln.split(" ", 1) for ln in ext.decode("ascii", "replace").split("\n") if " " in ln)


def ctm_owned(acc):
    """Round K7: what ACC owns online, per character 0-9 (CTM3_DESIGN.md 10.4): {c: {"owned": item ids (the record's
    flag 2: store items bought for that rider, reward items won with it, and the free ones every new career owns),
    "ubers": per uber grab the variants it may ride (owned, or the record's own choice), "cheat": the chosen cheat
    character (one the account owns: round K18; 0 none)}}, from its online career's summary; with no career, a new
    career's (the template); before the new career job ever ran, nothing (only default looks pass). None without --ctm
    (no check)."""
    if career.CTM is None:
        return None
    row = career.CTM.store.row(acc.id)
    summ = json.loads(row["summary"]) if row else ctm_template_summary()
    out = {}
    for c, name in enumerate(career_store.career_rec().CHARACTERS):
        s = ((summ or {}).get("characters") or {}).get(name.lower()) or {}
        u = s.get("ubers") if isinstance(s.get("ubers"), dict) else {}
        chosen, owned = u.get("chosen", []), u.get("owned", [])
        out[c] = {"owned": set(s.get("owned", [])), "cheat": s.get("cheat", 0) or 0,
                  "ubers": [set(owned[g] if g < len(owned) else []) | ({chosen[g]} if g < len(chosen) else set())
                            for g in range(6)]}
    return out


def look_unowned(owned, character, look):
    """Round K7: the ids of LOOK that OWNED (ctm_owned) does not hold for CHARACTER; [] without --ctm."""
    if owned is None:
        return []
    have = owned.get(character, {}).get("owned", set())
    return [i for i in look if i not in have]


def ubers_owned(owned, character, u):
    """Round K7: uber tricks U ([] the defaults, or six second-tier variants) are ones CHARACTER's online career may
    ride (each owned, or its own choice); always without --ctm."""
    if owned is None or not u:
        return True
    allowed = owned.get(character, {}).get("ubers", [set()] * 6)
    return len(u) == 6 and all(v in allowed[g] for g, v in enumerate(u))


def looks_forward(acc):
    """Round K7: ACC's six looks as the hub forwards them (lobbies, parties, the profile, races): with --ctm a look
    with an item the online career does not own is the default ([]) and logged (the career may have been wiped or
    restored since the look came: never forwarded); as they are without --ctm."""
    owned = ctm_owned(acc)
    if owned is None:
        return acc.looks
    out = []
    for k, look in enumerate(acc.looks):
        ch = acc.riders[k] if k < len(acc.riders) else -1
        bad = look_unowned(owned, ch, look or [])
        if bad:
            core.log(f"career: {acc.name}'s rank {k + 1} look not forwarded: {len(bad)} item(s) not owned online (the "
                     "default look)")
        out.append([] if bad else look)
    return out


def ctm_cheat(acc, character):
    """Round K7: the cheat character ACC's online career chose for CHARACTER (owned; 0 none), what a race's slot line
    carries with --ctm (CTM_CHEATS_ONLINE); 0 without --ctm (as before: no cheat characters online)."""
    owned = ctm_owned(acc) if career_sessions.CTM_CHEATS_ONLINE else None
    return owned.get(character, {}).get("cheat", 0) if owned is not None else 0
