"""Online Conquer the Mountain (--ctm): its calls (/v1/career/...), a new career, the lodge's shop and gear, a partner's
join, and the start, recovery and stop of its sessions (docs/online/CTM3_TECH.md).
"""
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
import urllib.error
import urllib.parse
import urllib.request

from . import (
    accounts, achievement_store, achievements, career_boards, career_sessions, career_store, core, gear, parties,
    records)


CTM = None                  # the CtmHub with --ctm (None: no career calls)


def ctm_new_career(acc):
    """The new career job (CTM3_TECH.md 3.3): the release's server makes it from the box's disc (SSX3_CTM_NEW_CAREER:
    the boot's profile 0, then it exits), once per exe (meta career_new: the template's hash and the exe's size and
    time); the job's totals line (each location's peak, collectibles and Big Challenges) into meta career_totals.
    Not under LOCK. @return (True, "") or (False, why)"""
    with CTM.job:
        st = os.stat(core.ARGS.exe)
        ident = f"{st.st_size}:{int(st.st_mtime)}"
        tmpl = CTM.store.meta("career_new")
        data = CTM.store.file(tmpl["hash"]) if tmpl and tmpl.get("exe") == ident else None
        if data is None:
            data, why = ctm_new_career_job(ident)
            if data is None:
                return False, why
        try:
            row = CTM.store.create(acc.id, data, records.RECORDS.epoch if records.RECORDS is not None else "-")
        except ValueError as e:
            return False, f"the new career job's file: {e}"
    core.log(f"ctm: a new career for {acc.name}" + (f": {row['hash'][:12]}" if row else " (it has one)"))
    return True, ""


def ctm_new_career_job(ident):
    """The server with SSX3_CTM_NEW_CAREER in a folder of its own (sandboxed as a race server). @return (career file
    bytes, "") or (None, why)"""
    d = os.path.join(core.ARGS.runs, "ctm_new_career" + time.strftime("_%Y%m%d-%H%M%S"))
    t0 = time.monotonic()
    code, text = ctm_job(d, {"SSX3_CTM_NEW_CAREER": os.path.join(d, "new.ssx3car")})
    if code is None:
        return None, f"the new career job did not run ({text})"
    m = re.search(r"\[ctm\] new career ([0-9a-f]{64}) file ", text)
    if code != 0 or not m:
        return None, f"the new career job failed (exit {code}; see {d}/server.log)"
    try:
        with open(os.path.join(d, "new.ssx3car"), "rb") as f:
            data = f.read(1 << 20)
        c = career_store.career_rec().parse(data)
    except (OSError, ValueError) as e:
        return None, f"the new career job's file: {e}"
    if c["hash"].hex() != m.group(1):
        return None, "the new career job's file is not the one it logged"
    t = re.search(r"\[ctm\] totals (.*)", text)
    totals = career_store.career_rec().totals_of(t.group(1)) if t else {}
    if totals:
        CTM.store.meta_set("career_totals", totals)
    with CTM.store.mu, CTM.store.tx():          # the template, kept as a blob (no account's commit)
        CTM.store.keep_blob(m.group(1),
                            c["records"] + data[career_store.career_rec().HEADER + career_store.career_rec().CAREER:],
                            time.time())
    CTM.store.meta_set("career_new", {"hash": m.group(1), "exe": ident})
    core.log(f"ctm: the new career job made {m.group(1)[:12]} in {time.monotonic() - t0:.1f} s"
             + (" (the totals kept)" if totals else " (no totals line)"))
    return data, ""


CTM_SOLD_RE = re.compile(r"\[ctm\] shop list: item (\d+) category -?\d+ store ([123]) price \$([1-9]\d*) ")


def ctm_sold_items():
    """Round ACHUB (Walk-in Closet): what the three lodges sell to each rider, from the box's disc: the shop job's list
    (SSX3_CTM_SHOP_LIST) on the new career's template, a job per rider, once (meta career_sold: {the rider's name as
    in a career's summary: item ids}), then the careers' achievements again. Without it the achievement stays at 0. In
    a thread of its own at the hub's start: about 5 s a rider. @return the table, or None"""
    key, tmpl = achievements.SOLD_META, CTM.store.meta("career_new")
    if CTM.store.meta(key) or not tmpl:
        return None                             # (kept; or no career made yet: the next start)
    data, sold, t0 = CTM.store.file(tmpl["hash"]), {}, time.monotonic()
    for c, name in enumerate(career_store.career_rec().CHARACTERS[:10]):
        d = os.path.join(core.ARGS.runs, f"ctm_sold{c}" + time.strftime("_%Y%m%d-%H%M%S"))
        careers, out = os.path.join(d, "careers"), os.path.join(d, "out")
        os.makedirs(careers, exist_ok=True)
        os.makedirs(out, exist_ok=True)
        with open(os.path.join(careers, tmpl["hash"] + ".ssx3car"), "wb") as f:
            f.write(data or b"")
        with open(os.path.join(d, "order.txt"), "w", newline="\n") as f:
            f.write(f"ssx3shop 1\nbase {tmpl['hash']}\ncharacter {c}\nstation 17\n")
        with CTM.job:                           # (a new rider's career waits for one job at most)
            code, text = ctm_job(d, {"SSX3_CTM_SHOP": os.path.join(d, "order.txt"), "SSX3_CAREER_DIR": careers,
                                     "SSX3_CAREER_OUT": out, "SSX3_CTM_SHOP_LIST": "1"})
        sold[name.lower()] = sorted({int(m.group(1)) for m in CTM_SOLD_RE.finditer(text or "")})
        if code != 0 or not sold[name.lower()]:
            core.log(f"ctm: what the lodges sell to {name}: the shop job failed (exit {code}; see {d}): Walk-in "
                     "Closet waits for the hub's next start")
            return None
        shutil.rmtree(d, ignore_errors=True)
    CTM.store.meta_set(key, sold)
    core.log(f"ctm: what the lodges sell: {min(map(len, sold.values()))} to {max(map(len, sold.values()))} items a "
             f"rider ({time.monotonic() - t0:.0f} s)")
    with CTM.store.mu:
        aids = [r[0] for r in CTM.store.db.execute("SELECT account_id FROM careers")]
    achievement_store.source_changed("career", aids)
    return sold


def ctm_order_check(body, sess, mine=None):
    """Round K6: an order's shape (POST /v1/career/orders {character, base, attributes: 7 counts, buy: item ids, worn?:
    the worn set}); the shop job checks what it buys. Round K7: ubers? (six second-tier variants, the uber grabs' chosen
    ones) and cheat? (the chosen cheat character, 0 none); an order of worn, ubers and cheat alone is an equip order
    (Customize: any rider, SESS None: no lodge). @return (order, "") or (None, why)"""
    if not isinstance(body, dict):
        return None, "an object"
    ch, base = body.get("character"), body.get("base")
    attrs, buy, worn = body.get("attributes", [0] * 7), body.get("buy", []), body.get("worn")
    ubers, cheat, buy_ubers = body.get("ubers"), body.get("cheat"), body.get("buy_ubers", [])

    def ints(v, lo, hi, most):
        return isinstance(v, list) and len(v) <= most and all(isinstance(x, int) and not isinstance(x, bool)
                                                              and lo <= x <= hi for x in v)
    if ubers is not None and (not isinstance(ubers, list) or len(ubers) != 6 or not gear.uber_ok(ubers)):
        return None, "ubers: six second-tier variants (2 to the grab's variants - 1)"
    if not isinstance(buy_ubers, list) or len(buy_ubers) > 60 or not all(
            ints(x, 0, 15, 2) and len(x) == 2 and x[0] <= 5 and 2 <= x[1] < gear.UBER_VARIANTS[x[0]]
            for x in buy_ubers) \
            or len({tuple(x) for x in buy_ubers}) != len(buy_ubers):
        return None, "buy_ubers: [grab 0-5, a second-tier variant] pairs, each once"
    if cheat is not None and (not isinstance(cheat, int) or isinstance(cheat, bool)
                              or not (cheat == 0 or 10 <= cheat < 34)):
        return None, "cheat: 0 or a cheat character (10-33)"
    if sess is None:
        if not isinstance(ch, int) or isinstance(ch, bool) or not 0 <= ch < 10:
            return None, "character: 0-9"
        if any(attrs) if isinstance(attrs, list) else True:
            return None, "attributes are bought at a lodge"
        if buy or buy_ubers:
            return None, "gear and uber tricks are bought at a lodge"
    elif not isinstance(ch, int) or ch != (sess.character if mine is None else mine):
        return None, "character: the session's rider"
    if not isinstance(base, str) or not re.fullmatch(r"[0-9a-f]{64}", base):
        return None, "base: the career's hash (64 hex digits)"
    if not ints(attrs, 0, 50, 7) or len(attrs) != 7:
        return None, "attributes: 7 counts, 0-50"
    if not ints(buy, 0, 65535, 600) or len(set(buy)) != len(buy):
        return None, "buy: item ids, 0-65535, each once, at most 600"
    if worn is not None and (not ints(worn, 0, 65535, 128) or len(set(worn)) != len(worn)):
        return None, "worn: item ids, 0-65535, each once, at most 128"
    if not any(attrs) and not buy and worn is None and ubers is None and cheat is None and not buy_ubers:
        return None, "nothing ordered"
    return {"character": ch, "base": base, "attributes": attrs, "buy": buy, "worn": worn, "ubers": ubers,
            "cheat": cheat, "buy_ubers": buy_ubers}, ""


def ctm_job(d, extra, timeout=120):
    """Rounds K4 / K6: the release's server as a one-shot job in folder D (sandboxed as a race server): a descriptor
    it reads but never races (the job exits at the boot's profile copy), EXTRA's variables. Not under LOCK.
    @return (exit code, its log), or (None, why it did not run)"""
    os.makedirs(os.path.join(d, "server"), exist_ok=True)
    with open(os.path.join(d, "race.txt"), "w", newline="\n") as f:     # (read, not raced: the job exits first)
        f.write("ssx3race 1\nlocation 0\npath 2\nmode 0\nevent 0\ndifficulty 0\nrace_time 0\nbam 1\nhumans 1\n"
                "mission 0\nai 0\nriders 1\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\nseed 0x00000001\nintro 0\n"
                "rider_streams 1\nstats_max 1\nslot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name "
                + "0" * 24 + "\n")
    env = dict(os.environ)
    env.update({"SSX3_RACE": os.path.join(d, "race.txt"), "SSX3_HIDDEN": "1", "SSX3_AUDIO": "null",
                "SSX3_GFX": "null", "SSX3_MOVIES": "0", "SSX3_INTRO_MOVIES": "0",
                "SSX3_SAVE_DIR": os.path.join(d, "server"), "SSX3_SETTINGS": os.path.join(d, "server", "settings.ini"),
                "SSX3_CRASH_DIR": d})
    for k in [k for k in env if k.startswith(("DISCORD_", "SSX3_NET_", "SSX3_CTM_")) or k in
              ("SSX3_SERVER", "SSX3_CONNECT", "SSX3_DEDICATED", "SSX3_CAREER_DIR", "SSX3_CAREER_OUT")]:
        env.pop(k)
    for kv in core.ARGS.server_env:
        k, _, v = kv.partition("=")
        env[k] = v
    env.update(extra)
    argv = [core.ARGS.exe]
    if core.ARGS.sandbox:
        ro = [os.path.dirname(os.path.abspath(env["SSX3_ISO"]))] if env.get("SSX3_ISO") else []
        argv = [sys.executable, "-I", core.ARGS.sandbox, "--race", d] + [x for p in ro + core.ARGS.sandbox_ro
                                                                          for x in ("--ro", p)] \
            + (["--optional"] if core.ARGS.sandbox_optional else []) + ["--", core.ARGS.exe]
    try:
        r = subprocess.run(argv, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL,
                           cwd=os.path.dirname(core.ARGS.exe), timeout=timeout)
    except (OSError, subprocess.TimeoutExpired) as e:
        return None, type(e).__name__
    text = r.stderr.decode("ascii", "replace")
    with open(os.path.join(d, "server.log"), "w") as f:
        f.write(text)
    return r.returncode, text


CTM_SHOP_OK_RE = re.compile(r"\[ctm\] shop ok base ([0-9a-f]{64}) hash ([0-9a-f]{64}) file (\S+) ")
CTM_SHOP_REFUSED_RE = re.compile(r"\[ctm\] shop refused: (.*)")


def ctm_shop(sess, order, n, acc=None):
    """Round K6, the shop job (CTM3_TECH.md 5.5): the release's server with SSX3_CTM_SHOP applies ORDER (number N of
    SESS) to the stored career through the game's own functions behind the store's checks, or refuses it whole; the
    result is stored as a commit of kind shop on the career's hash. Not under LOCK (the job runs seconds).
    Round K7: SESS None is ACC's equip order (Customize: worn, ubers, cheat; no lodge), its state in CTM.equip and
    pushed as career.order; a parked session's career follows it."""
    t0 = time.monotonic()
    acc = acc or sess.acc
    d = os.path.join(core.ARGS.runs, (f"ctm{sess.id}_shop{n:02d}" if sess is not None else f"ctm_equip{n:03d}")
                     + time.strftime("_%Y%m%d-%H%M%S"))
    careers, out = os.path.join(d, "careers"), os.path.join(d, "out")
    os.makedirs(careers, exist_ok=True)
    os.makedirs(out, exist_ok=True)
    data = CTM.store.file(order["base"])
    state, why, done = "refused", "", None
    if data is None:
        why = "the career is not stored"
    else:
        with open(os.path.join(careers, order["base"] + ".ssx3car"), "wb") as f:
            f.write(data)
        lines = ["ssx3shop 1", f"base {order['base']}", f"character {order['character']}"]
        if sess is not None:                    # (round K12: a co-op member's own lodge)
            lines.append(f"station {(ctm_lodge_of(sess, acc) or sess.station or {'location': 17})['location']}")
        lines += [f"attribute {a} {k}" for a, k in enumerate(order["attributes"]) if k]
        lines += [f"buy {i}" for i in order["buy"]]
        if order["worn"] is not None:
            lines.append("worn " + " ".join(str(i) for i in order["worn"]))
        lines += [f"buyuber {g} {v}" for g, v in order.get("buy_ubers", [])]    # round K7: the lodge's ubers
        if order.get("ubers") is not None:      # round K7: the chosen uber tricks, the chosen cheat character
            lines += [f"uber {g} {v}" for g, v in enumerate(order["ubers"])]
        if order.get("cheat") is not None:
            lines.append(f"cheat {order['cheat']}")
        with open(os.path.join(d, "order.txt"), "w", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
        code, text = ctm_job(d, {"SSX3_CTM_SHOP": os.path.join(d, "order.txt"), "SSX3_CAREER_DIR": careers,
                                 "SSX3_CAREER_OUT": out})
        m, r = (CTM_SHOP_OK_RE.search(text), CTM_SHOP_REFUSED_RE.search(text)) if code is not None else (None, None)
        if code is None:
            why = f"the shop job did not run ({text})"
        elif code == 0 and m and m.group(1) == order["base"] \
                and os.path.dirname(os.path.abspath(m.group(3))) == os.path.abspath(out):
            try:
                with open(m.group(3), "rb") as f:
                    result = f.read(1 << 20)
                got = career_store.career_rec().parse(result)["hash"].hex()
            except (OSError, ValueError) as e:
                result, got = None, f"({e})"
            if got != m.group(2):
                why = "the shop job's file is not the one it logged"
            else:
                done, why = CTM.store.shop(acc.id, order["base"], order["character"], result,
                                           os.path.basename(d))
                state = "done" if done else "refused"
        elif r:
            why = r.group(1).strip()
        else:
            why = f"the shop job failed (exit {code}; see {d}/server.log)"
    with core.LOCK:
        if sess is None:                        # round K7: an equip order
            st = {"id": n, "state": state}
            if done:
                st.update(hash=done["hash"], delta=done["delta"])
                ps = CTM.sessions.get(acc.id)
                if ps is not None and ps.state == "parked":
                    if acc is ps.partner:       # (round K9: a co-op partner's career)
                        ps.hash2 = done["hash"]
                    else:
                        ps.hash = done["hash"]  # (a parked session rides on from the career as now)
            else:
                st["why"] = why
            CTM.equip[acc.id] = st
            core.log(f"ctm: equip order {n} ({acc.name}) {state} in {time.monotonic() - t0:.1f} s"
                     + (f": {done['hash'][:12]}" if done else f": {why}"))
            core.S.push(acc, "career.order", {"order": st})
            return
        coop = sess.partner is not None and acc in sess.members() and acc.id in sess.order_by
        last = sess.order_by.get(acc.id) if coop else sess.order
        if last is None or last.get("id") != n:
            return
        o = {"id": n, "state": state}
        if done:
            sess.set_hash(acc, done["hash"])    # (round K12: the member's own career)
            o.update(hash=done["hash"], delta=done["delta"])
        else:
            o["why"] = why
        if coop:
            sess.order_by[acc.id] = o
        else:
            sess.order = o
        core.log(f"ctm {sess.id}: order {n} {state} in {time.monotonic() - t0:.1f} s"
                 + (f": {done['hash'][:12]} {done['delta']}" if done else f": {why}"))
        core.S.push(acc, "career.session", {"session": sess.json(acc)})
        if sess.shared is not None:             # round COLODGE: the partner sees what is new; both ready: they go
            other = sess.other(acc)
            core.S.push(other, "career.session", {"session": sess.json(other)})
            sess.lodge_step()


def ctm_route(method, p, acc, body):
    """Round K4's calls (with --ctm; under LOCK): GET /v1/me/career (the summary; null before the first session),
    POST /v1/career/sessions {character} (a solo session: the new career first when none), GET /v1/career/session,
    POST /v1/career/session/continue {location?, start?} (a parked session's next segment), POST
    /v1/career/session/ready {segment} (round COSCREEN: co-op: done with that event's results), POST
    /v1/career/session/lodge {menu, ready, alone?} (round COLODGE: both in the lodge: where, ready to go back), POST
    /v1/career/session/rider {character} (round K18: who rides on from a lodge's door), DELETE
    /v1/career/session (the session ends after its segment's end commit: the hub's end), GET
    /v1/career/file?hash=H (the player's own career file, read only). @return the reply, or None (not a CTM call)"""
    if p == ["v1", "me", "career"] and method in ("GET", "POST"):
        row = CTM.store.row(acc.id)
        out = {"career": None if row is None else {"hash": row["hash"], "seq": row["seq"], "epoch": row["epoch"],
                                                   "summary": json.loads(row["summary"]),
                                                   "rider": CTM.store.last_rider(acc.id),
                                                   "updated_at": row["updated_at"]}}
        if row is not None and records.RECORDS is not None:  # round K19: the medals each rider has won
            with records.RECORDS.mu:
                out["career"]["medals_won"] = career_boards.ctm_medals_json(records.RECORDS.db, acc.id)
        if acc.id in CTM.equip:                 # round K7: the last equip order (Customize)
            out["order"] = dict(CTM.equip[acc.id])
        if method == "POST" and row is None:    # round K7: Customize's first: the new career (a thread: the job)
            if core.S.maintenance:
                raise core.Fail(503, "maintenance", core.S.maintenance)
            if acc.id not in CTM.making:
                CTM.making.add(acc.id)

                def make(a=acc):
                    ok, why = ctm_new_career(a)
                    with core.LOCK:
                        CTM.making.discard(a.id)
                        r = CTM.store.row(a.id)
                        if not ok:
                            core.log(f"ctm: {a.name}'s new career for Customize failed: {why}")
                        core.S.push(a, "career.order", {"made": r["hash"] if r else None})
                threading.Thread(target=make, daemon=True).start()
            out["making"] = True
        return out
    if p[:2] != ["v1", "career"]:
        return None
    sess = CTM.sessions.get(acc.id)
    if p == ["v1", "career", "sessions"] and method == "POST":
        if core.S.maintenance:
            raise core.Fail(503, "maintenance", core.S.maintenance)
        if sess is not None:
            raise core.Fail(409, "in_session", "Your career session is still on.")
        if ctm_elsewhere(acc):
            raise core.Fail(409, "busy", "Leave your lobby or event first.")
        if (CTM.equip.get(acc.id) or {}).get("state") == "running" or acc.id in CTM.making:
            raise core.Fail(409, "order_running", "Your last order is still being checked.")  # round K7
        ch = body.get("character", acc.riders[0] if acc.riders else 4)
        if not isinstance(ch, int) or not 0 <= ch < 10:
            raise core.Fail(400, "bad_request", "character: 0-9")
        if body.get("party"):                   # round K12: ride together with the party's other rider
            return ctm_party_start(acc, ch)
        if body.get("coop") is not None:        # round K9: a co-op session
            return ctm_pair(acc, ch, body.get("coop"))
        parties.vote_withdraw(acc)
        sess = career_sessions.CtmSession(acc, ch)
        CTM.sessions[acc.id] = sess
        CTM.queue.append(sess)
        core.log(f"ctm {sess.id}: {acc.name}'s solo session, character {ch}")
        career_sessions.ctm_pool_step()
        return {"session": sess.json()}
    if p == ["v1", "career", "session"] and method == "GET":
        out = {"session": sess.json(acc) if sess is not None else None}
        if acc.id in CTM.pairs:                 # round K9: a co-op request waiting for the partner's
            out["pairing"] = dict(CTM.pairs[acc.id])
        return out
    if p == ["v1", "career", "orders"] and method == "POST":
        atts = body.get("attributes", [0] * 7) if isinstance(body, dict) else [1]
        equip = isinstance(body, dict) and not body.get("buy") and not body.get("buy_ubers") and not any(
            atts if isinstance(atts, list) else [1])
        if equip and isinstance(body, dict) and "attributes" not in body:
            body = dict(body, attributes=[0] * 7)
        st = ctm_lodge_of(sess, acc)            # (round K12: a co-op member's own lodge, the partner riding on)
        lodge = st is not None
        mine = sess.char_of(acc) if sess is not None else None
        if equip and not (lodge and isinstance(body, dict) and body.get("character") == mine):
            return ctm_equip_order(acc, sess, body)     # round K7: Customize's equip order (no lodge)
        if not lodge:
            raise ctm_order_refused(acc, 409, "not_at_lodge", "The lodge opens at a lodge's door.")
        last = sess.order_by.get(acc.id) if sess.partner is not None else sess.order
        if last is not None and last.get("state") == "running":
            raise ctm_order_refused(acc, 409, "order_running", "Your last order is still being checked.")
        if core.S.maintenance:
            raise ctm_order_refused(acc, 503, "maintenance", core.S.maintenance)
        order, why = ctm_order_check(body, sess, mine)
        if order is None:
            raise ctm_order_refused(acc, 400, "bad_request", why)
        if order["base"] != sess.hash_of(acc):
            raise ctm_order_refused(acc, 409, "stale", "Your career changed since the lodge opened.")
        sess.orders += 1
        if sess.partner is not None:            # (round K12: each co-op member's order its own)
            sess.order_by[acc.id] = {"id": sess.orders, "state": "running"}
        else:
            sess.order = {"id": sess.orders, "state": "running"}
        core.log(
            f"ctm {sess.id}: order {sess.orders}: {len(order['buy'])} item(s), {sum(order['attributes'])} attribute "
            f"point(s), worn {'set' if order['worn'] is not None else 'unchanged'}: the shop job")
        threading.Thread(target=ctm_shop, args=(sess, order, sess.orders, acc), daemon=True).start()
        return {"session": sess.json(acc)}
    if p[:3] == ["v1", "career", "session"] and p[3:] in (["continue"], ["regroup"]) and method == "POST" \
            and sess is not None and sess.partner is not None and sess.away.get(acc.id) in ("dropped", "lodge"):
        if (sess.order_by.get(acc.id) or {}).get("state") == "running":     # round K12: an away member rejoins
            raise core.Fail(409, "order_running", "Your order is still being checked.")
        if core.S.maintenance:
            raise core.Fail(503, "maintenance", core.S.maintenance)
        sess.regroup(acc, "its Continue")
        return {"session": sess.json(acc)}
    if p == ["v1", "career", "session", "regroup"] and method == "POST":
        raise core.Fail(409, "not_away", "You are riding.")
    if p == ["v1", "career", "session", "ready"] and method == "POST":
        # round COSCREEN: a co-op player is done with an event's results (its segment's number); both screens then go on
        n = body.get("segment")
        if not isinstance(n, int) or isinstance(n, bool) or n < 1:
            raise core.Fail(400, "bad_request", "segment: 1 up")
        if sess is None or sess.partner is None or n > len(sess.segments):
            raise core.Fail(409, "not_together", "No results to wait for.")
        if n > sess.ready.get(acc.id, 0):
            sess.ready[acc.id] = n
            other = sess.other(acc)
            core.S.push(other, "career.session", {"session": sess.json(other)})
        return {"session": sess.json(acc)}
    if p == ["v1", "career", "session", "lodge"] and method == "POST":
        # round COLODGE: where this co-op player is in the lodge, ready to go back or not, or going on alone
        menu, ready, alone = body.get("menu"), body.get("ready"), body.get("alone", False)
        if menu not in career_sessions.CTM_LODGE_MENUS or not isinstance(ready, bool) or not isinstance(alone, bool):
            raise core.Fail(400, "bad_request", "menu, ready, alone")
        if sess is None or sess.shared is None or sess.state != "parked":
            raise core.Fail(409, "not_together", "You are not in the lodge together.")
        if ready and core.S.maintenance:
            raise core.Fail(503, "maintenance", core.S.maintenance)
        if ready and ctm_elsewhere(acc):
            raise core.Fail(409, "busy", "Leave your lobby or event first.")
        why = sess.lodge_call(acc, menu, ready, alone)
        if why:
            raise core.Fail(409, "not_ready", why)
        return {"session": sess.json(acc)}
    if p == ["v1", "career", "session", "continue"] and method == "POST":
        if sess is not None and sess.partner is not None and acc.id not in sess.away \
                and sess.state in ("waiting", "starting", "running"):
            # round CTMPOL1 (CTM_PLAY2.md B3): the partner's Continue came first (this player's page still showed the
            # session parked): the session it asked for is on its way, no refusal
            return {"session": sess.json(acc)}
        if sess is None or sess.state != "parked":
            raise core.Fail(409, "not_parked", "No career session waits.")
        if sess.shared is not None:             # round COLODGE: nobody is taken out of the lodge by the other's Continue
            raise core.Fail(409, "together", "You leave the lodge together.")
        if any(ctm_elsewhere(a) for a in sess.members()):       # (round K15)
            raise core.Fail(409, "busy", "Leave your lobby or event first." if ctm_elsewhere(acc)
                            else "Your partner is busy.")
        if (sess.order or {}).get("state") == "running" \
                or any((x or {}).get("state") == "running" for a in sess.members()     # (round K15: either player's)
                       for x in (sess.order_by.get(a.id), CTM.equip.get(a.id))):
            raise core.Fail(409, "order_running", "Your order is still being checked.")
        if core.S.maintenance:
            raise core.Fail(503, "maintenance", core.S.maintenance)
        loc, start = body.get("location", sess.next["location"]), body.get("start", sess.next["start"])
        if not isinstance(loc, int) or not 0 <= loc < career_sessions.CTM_LOCATIONS or not isinstance(start, int) \
                or not -1 <= start <= 250:
            raise core.Fail(400, "bad_request", "location 0-21, start -1-250")
        for a in sess.members():
            parties.vote_withdraw(a)
        sess.next = {"kind": "world", "location": loc, "start": start}
        st = sess.station                       # round K6: ride on from a station's menu: past its door once
        if st is not None and loc == st["location"] and start == -1:
            sess.next["skip"] = (st["arg"], st["location"])
        sess.state, sess.why, sess.station = "waiting", "", None
        CTM.queue.append(sess)
        career_sessions.ctm_pool_step()
        return {"session": sess.json(acc)}      # (round K15: a co-op partner's own view)
    if p == ["v1", "career", "session", "rider"] and method == "POST":
        # round K18 (CTM3_DESIGN.md 2.2 B): at a lodge's door another rider rides the session on: the account's career,
        # that rider's own attributes and gear. A co-op member at its own lodge too (the partner rides on).
        if ctm_lodge_of(sess, acc) is None:
            raise core.Fail(409, "not_at_lodge", "The rider changes at a lodge's door.")
        if ((sess.order_by.get(acc.id) if sess.partner is not None else sess.order) or {}).get("state") == "running":
            raise core.Fail(409, "order_running", "Your order is still being checked.")
        ch = body.get("character")
        if not isinstance(ch, int) or isinstance(ch, bool) or not 0 <= ch < 10:
            raise core.Fail(400, "bad_request", "character: 0-9")
        if ch != sess.char_of(acc):
            sess.set_char(acc, ch)
            core.log(f"ctm {sess.id}: {acc.name} rides on as {career_store.career_rec().CHARACTERS[ch]}")
            ctm_sessions_keep()
            for a in sess.members():
                if a is not acc:                # (the partner's page names the rider)
                    core.S.push(a, "career.session", {"session": sess.json(a)})
        return {"session": sess.json(acc)}
    if p == ["v1", "career", "session"] and method == "DELETE":
        pair = CTM.pairs.pop(acc.id, None) if sess is None else None
        if pair is not None:                    # (round K9: a co-op request withdrawn)
            other = core.S.accounts.get(pair["partner"])
            party = parties.party_of(acc)
            if other is not None and party is not None and parties.party_of(other) is party:
                core.S.push(other, "career.invite", {"from": ""})  # round K15: its invite taken back
            return {"session": None}
        if sess is None:
            raise core.Fail(404, "not_found", "No career session.")
        if sess.partner is not None:            # round K12: a co-op member leaves; the other rides on solo
            sess.leave(acc, "its End session")
            if sess.state == "parked" or sess.state == "waiting":
                sess.push_all()
            return {"session": None}
        if sess.state == "running" and sess.cur is not None and sess.cur.state in ("starting", "running"):
            sess.leaving = True                 # (its end commit first: the session ends after the segment's end)
            if sess.cur.proc is not None and sess.cur.proc.poll() is None:
                ctm_end_segment(sess.cur)
            return {"session": sess.json()}
        sess.end("the player left")
        return {"session": sess.json()}
    if p == ["v1", "career", "file"] and method == "GET":
        raise core.Fail(400, "bad_request", "GET /v1/career/file?hash=H")
    raise core.Fail(404, "not_found", f"No call {method} /{'/'.join(p)}.")


def ctm_order_refused(acc, status, word, text):
    """Round CTMDROP1: a lodge order (or an equip order) refused before its job: said in the hub's log too."""
    core.log(f"ctm: {acc.name}'s order refused ({word}): {text}")
    return core.Fail(status, word, text)


def ctm_lodge_of(sess, acc):
    """Round K12: the lodge's door ACC stands at ({location, arg 4}): its co-op lodge while the partner rides on, or
    the parked session's station at a lodge's door. @return it, or None"""
    if sess is None:
        return None
    if sess.partner is not None and sess.away.get(acc.id) == "lodge" and acc.id in sess.lodge:
        return sess.lodge[acc.id]
    st = sess.station
    if sess.state == "parked" and st is not None and st.get("arg") == 4 and st.get("location",
                                                                                   -1) in career_sessions.CTM_LODGES:
        return st
    return None


def ctm_elsewhere(acc):
    """ACC is in a lobby or its event is under way: no career session starts. A lobby's finished event stays in acc.race
    (social.in_race), so only the race's state tells; an open Race Again vote is left at the start (vote_withdraw)."""
    return acc.lobby is not None or parties.race_running(acc)


def ctm_party_start(acc, ch):
    """Round K12 (CTM3_DESIGN.md 2.3; SOCIAL.md 4): POST /v1/career/sessions {character, party: true}: ride together
    with the other rider of ACC's party of two: when that rider rides a solo session, ACC drops in (its next segment
    at the host's place: a world segment ends for the regroup, an event first ends); else the pair as round K9's (the
    first request waits for the other's; career.invite tells the other). Under LOCK. @return the reply"""
    pt = parties.party_of(acc)
    if pt is None or pt.size() != 2:
        raise core.Fail(409, "no_party", "Ride together needs a party of two.")
    other = next(a for a in pt.accs() if a is not acc)
    host = CTM.sessions.get(other.id)
    if host is not None:
        if host.partner is not None or host.state == "ended":
            raise core.Fail(409, "partner_busy", "Your partner is busy.")
        parties.vote_withdraw(acc)
        host.partner, host.character2, host.hash2 = acc, ch, None
        host.away[acc.id] = "joining"
        CTM.sessions[acc.id] = host
        CTM.pairs.pop(acc.id, None)
        core.log(f"ctm {host.id}: {acc.name} drops in on {other.name}'s session (character {ch})")
        threading.Thread(target=ctm_join_career, args=(host, acc), daemon=True).start()
        core.S.push(other, "career.session", {"session": host.json(other)})
        return {"session": host.json(acc)}
    r = ctm_pair(acc, ch, other.id)
    if r.get("session") is None:
        core.S.push(other, "career.invite", {"from": acc.name, "character": ch})
    return r


def ctm_join_career(sess, acc):
    """Round K12: a friend's drop-in: its career (the new career job first when it has none), then the regroup."""
    row = CTM.store.row(acc.id)
    if row is None:
        ok, _ = ctm_new_career(acc)
        row = CTM.store.row(acc.id) if ok else None
    with core.LOCK:
        if sess.partner is not acc or sess.state == "ended":
            return
        if row is None:
            sess.leave(acc, "no career")
            return
        sess.hash2 = row["hash"]
        sess.regroup(acc, "a friend drops in")


def ctm_pair(acc, ch, pid):
    """Round K9: POST /v1/career/sessions {character, coop: ACCOUNT}: a co-op session (the partner's request's player
    the host: slot 0, its mountain) when the partner asked for this player in the last 10 minutes, else this request
    waits for the partner's (CTM.pairs). A stand-in: the party's invite replaces it (CTM3_TECH.md, round K12). Under
    LOCK. @return the reply"""
    if not isinstance(pid, int) or isinstance(pid, bool) or pid == acc.id:
        raise core.Fail(400, "bad_request", "coop: the partner's account id")
    other = core.S.accounts.get(pid)
    if other is None:
        raise core.Fail(404, "not_found", "No such player.")
    want = CTM.pairs.get(pid)
    if want is None or want["partner"] != acc.id or time.time() - want["at"] > 600:
        CTM.pairs[acc.id] = {"partner": pid, "character": ch, "at": time.time()}
        core.log(f"ctm: {acc.name} asks for a co-op session with {other.name} (character {ch})")
        return {"session": None, "pairing": dict(CTM.pairs[acc.id])}
    if CTM.sessions.get(pid) is not None or ctm_elsewhere(other):
        raise core.Fail(409, "partner_busy", "Your partner is busy.")
    del CTM.pairs[pid]
    CTM.pairs.pop(acc.id, None)
    for a in (other, acc):
        parties.vote_withdraw(a)
    sess = career_sessions.CtmSession(other, want["character"], acc, ch)
    CTM.sessions[other.id] = CTM.sessions[acc.id] = sess
    CTM.queue.append(sess)
    core.log(f"ctm {sess.id}: a co-op session: {other.name} (character {want['character']}, the host) and {acc.name} "
             f"(character {ch})")
    career_sessions.ctm_pool_step()
    return {"session": sess.json(acc)}


def ctm_equip_order(acc, sess, body):
    """Round K7 (CTM3_TECH.md 6.4): an equip order (POST /v1/career/orders with worn, ubers and cheat alone): Customize
    on the online record, any rider, no lodge; the shop job applies it with the game's equip rules on the stored
    career (owned items, uber tricks and cheat characters only). Refused while a segment runs (its commits would find
    the career moved) or another order is checked. Under LOCK. @return the reply"""
    if sess is not None and sess.state != "parked":
        raise core.Fail(409, "in_session", "Your career session is still on.")
    if (CTM.equip.get(acc.id) or {}).get("state") == "running" or \
            (sess is not None and (sess.order or {}).get("state") == "running"):
        raise core.Fail(409, "order_running", "Your last order is still being checked.")
    if core.S.maintenance:
        raise core.Fail(503, "maintenance", core.S.maintenance)
    order, why = ctm_order_check(body, None)
    if order is None:
        raise core.Fail(400, "bad_request", why)
    row = CTM.store.row(acc.id)
    if row is None:
        raise core.Fail(409, "no_career", "Your online career isn't made yet.")
    if order["base"] != row["hash"]:
        raise core.Fail(409, "stale", "Your career changed since Customize opened.")
    CTM.equips += 1
    CTM.equip[acc.id] = {"id": CTM.equips, "state": "running"}
    core.log(f"ctm: equip order {CTM.equips} ({acc.name}, character {order['character']}): worn "
             f"{'set' if order['worn'] is not None else 'unchanged'}, ubers {'set' if order['ubers'] is not None else '-'}, "
             f"cheat {order['cheat'] if order['cheat'] is not None else '-'}: the shop job")
    threading.Thread(target=ctm_shop, args=(None, order, CTM.equips, acc), daemon=True).start()
    return {"order": dict(CTM.equip[acc.id])}


LOOKS_NOTICE = "Your online looks were reset: online gear now comes from Conquer the Mountain. Alpha Tester title " \
               "unlocked."


def ctm_migrate_looks(dry_run=False, force=False):
    """Round K7 (CTM3.md answer 3, CTM3_DESIGN.md 10.4 A, CTM3_TECH.md 9): the looks' migration, a job the operator runs
    once when online CTM ships (the hub stopped; never at a hub's start): every account's six looks keep only the items
    its online career owns for that rider (with no career, a new career's: the free items), the others reset to the
    default; every account (the alpha's testers) gets the Alpha Tester title (RANKED.md 5.5: it stays once earned);
    an account whose looks changed gets a one-time notice. Logged per account; meta ctm_looks_migrated in the records
    file (a second run needs --force). @return 0, or 1"""
    done = CTM.store.meta("ctm_looks_migrated")
    if done and not force:
        core.log(f"career: looks: the migration ran already ({done}); --force to run it again")
        return 1
    if gear.ctm_template_summary() is None:
        st = os.stat(core.ARGS.exe) if core.ARGS.exe and os.path.isfile(core.ARGS.exe) else None
        if st is None:
            core.log("career: looks: no new career template yet: --exe (the release's server) makes one")
            return 1
        data, why = ctm_new_career_job(f"{st.st_size}:{int(st.st_mtime)}")
        if data is None:
            core.log(f"career: looks: {why}")
            return 1
    now, checked, items, marked = time.time(), 0, 0, 0
    for acc in sorted(core.S.accounts.values(), key=lambda a: a.id):
        if acc.provider == "dev":
            continue
        owned = gear.ctm_owned(acc)
        new, reset = [], 0
        for k, look in enumerate(acc.looks):
            ch = acc.riders[k] if k < len(acc.riders) else -1
            bad = set(gear.look_unowned(owned, ch, look or []))
            new.append([i for i in (look or []) if i not in bad])
            reset += len(bad)
        checked += 1
        items += reset
        if reset:
            core.log(f"career: looks: {reset} item(s) {'to reset' if dry_run else 'reset'} for account {acc.id}")
            if not dry_run:
                acc.looks, acc.notice = new, LOOKS_NOTICE
        if records.RECORDS is not None and dry_run:  # (what a run would mark)
            with records.RECORDS.mu:
                marked += records.RECORDS.db.execute(
                    "SELECT 1 FROM unlocks WHERE account_id = ? AND kind = 'title' AND "
                    "id = 'alpha-tester'", (acc.id,)).fetchone() is None
        elif records.RECORDS is not None:
            with records.RECORDS.mu, records.RECORDS.tx():
                c = records.RECORDS.db.execute("INSERT OR IGNORE INTO unlocks VALUES (?, 'title', 'alpha-tester', ?)",
                                               (acc.id, now)).rowcount
            marked += c
            if c and not reset:
                acc.notice = acc.notice or "Alpha Tester title unlocked."
    if not dry_run:
        accounts.save_state()
        CTM.store.meta_set("ctm_looks_migrated", {"at": round(now), "accounts": checked, "items_reset": items,
                                                  "marked": marked})
    core.log(f"career: looks: {'(dry run) ' if dry_run else ''}{checked} account(s), {items} item(s) "
             f"{'to reset' if dry_run else 'reset'}, {marked} {'to mark' if dry_run else 'marked'} Alpha Tester")
    return 0


def ctm_file_call(acc, query):
    """GET /v1/career/file?hash=H: the career file of H when it is the player's own (its career now, or one in its
    commits), as bytes (the client's segment reads it). @return (status, bytes or error object)"""
    h = (urllib.parse.parse_qs(query).get("hash") or [""])[0]
    if not re.fullmatch(r"[0-9a-f]{64}", h):
        return 400, {"error": "bad_request", "message": "hash: 64 hex digits"}
    with CTM.store.mu:
        mine = CTM.store.db.execute("SELECT 1 FROM career_commits WHERE account_id = ? AND hash_after = ? LIMIT 1",
                                    (acc.id, h)).fetchone()
    if not mine:                                # round K9: the partner's career that the co-op segment rides
        sess = CTM.sessions.get(acc.id)
        mine = sess is not None and sess.partner is not None and sess.cur is not None \
            and h in [part.loaded for part in sess.cur.parts]
        if not mine and sess is not None and sess.shared is not None:   # round COLODGE: the partner's in the lodge
            other = sess.other(acc)
            mine = h in (sess.hash_of(other), sess.shared["from"][other.id])
    data = CTM.store.file(h) if mine else None
    if data is None:
        return 404, {"error": "not_found", "message": "No such career of yours."}
    return 200, data


def ctm_end_segment(seg):
    """The hub's end of segment SEG: "end" in its control file (the server commits and ends: the boundary hub), and
    its exit after --end-grace seconds if it has not ended (no commit then: the career as last stored)."""
    ctl = os.path.join(seg.dir, "server.ctl")
    with open(ctl, "w") as f:                   # (round K15: one still loading has nothing to commit: its exit)
        f.write("end\n" if seg.rode else "exit\n")
    core.log(
        f"ctm {seg.sess.id}: segment {seg.number}: the hub ends it ('{'end' if seg.rode else 'exit'}' to its server)")

    def fallback():
        time.sleep(core.ARGS.end_grace)
        if seg.proc is not None and seg.proc.poll() is None:
            with open(ctl, "w") as f:
                f.write("exit\n")
            core.log(f"ctm {seg.sess.id}: segment {seg.number}: no end in {core.ARGS.end_grace} s: told to exit")
    threading.Thread(target=fallback, daemon=True).start()


def ctm_stop_all():
    """The hub's stop: every running segment ends with its end commit (the players resume from it)."""
    if CTM is None:
        return
    with core.LOCK:
        CTM.closing = True
        segs = [s.cur for s in {id(s): s for s in CTM.sessions.values()}.values() if s.state == "running"
                and s.cur is not None and s.cur.proc is not None and s.cur.proc.poll() is None]
        for seg in segs:
            ctm_end_segment(seg)
    end = time.monotonic() + core.ARGS.end_grace + 5
    while time.monotonic() < end and any(seg.proc.poll() is None for seg in segs):
        time.sleep(0.2)


def ctm_sessions_keep():
    """Round K15, under LOCK: the sessions as they stand (who rides which character, where) into the store, at each
    change: a restarted hub has them parked (ctm_sessions_back), so its players only press Continue."""
    out = []
    for s in {id(s): s for s in CTM.sessions.values()}.values():
        if s.state == "ended" or s.hash is None:
            continue
        seg = s.cur
        place = s.next["location"] if s.next is not None else 17 if seg is None else seg.where if seg.kind == "world" \
            else seg.location
        out.append({"host": s.acc.id, "character": s.character, "partner": s.partner.id if s.partner else None,
                    "character2": s.character2, "location": place if 0 <= place < career_sessions.CTM_LOCATIONS else 17,
                    "lodge": {str(a): h for a, h in s.shared["from"].items()} if s.shared else None,
                    "at": int(time.time())})
    CTM.store.meta_set("career_sessions", out)


def ctm_sessions_back(max_age=86400):
    """Round K15: at the hub's start, the sessions its last run had, parked at the place they were (a day old at most).
    @return how many"""
    n = 0
    for k in CTM.store.meta("career_sessions") or []:
        acc, partner = core.S.accounts.get(k["host"]), core.S.accounts.get(k["partner"]) if k["partner"] else None
        rows = [CTM.store.row(a.id) if a is not None else None for a in (acc, partner)]
        if acc is None or rows[0] is None or time.time() - k["at"] > max_age or acc.id in CTM.sessions:
            continue
        coop = partner is not None and rows[1] is not None and partner.id not in CTM.sessions
        s = career_sessions.CtmSession(acc, k["character"], partner if coop else None, k["character2"] if coop
                                       else None)
        s.hash, s.hash2 = rows[0]["hash"], rows[1]["hash"] if coop else None
        s.state, s.why, s.note = "parked", "the hub restarted", "The service restarted"
        s.next = {"kind": "world", "location": k["location"], "start": -1}
        for a in s.members():
            CTM.sessions[a.id] = s
        if coop and k.get("lodge") and k["location"] in career_sessions.CTM_LODGES:     # round COLODGE: in the lodge still
            s.lodge_open(k["location"], {int(a): h for a, h in k["lodge"].items()})
        n += 1
        core.log(
            f"ctm {s.id}: {' and '.join(a.name for a in s.members())}'s session from before the restart: parked at "
            f"location {k['location']}")
    return n


class _CtmGone:
    """Round K15: the session of a segment whose hub died: what CtmSegment's log reading asks of one."""

    def __init__(self):
        self.id, self.snapjoin = 0, {}

    def on_park(self, *_):
        pass

    on_unpark = set_hash = on_park


def ctm_recover():
    """Round K15: at the hub's start, the segments its last run left behind (killed or crashed: a segment's end takes
    its meta key away): the commits their servers wrote and no hub stored, from their folders in ARGS.runs, through the
    same checks as a running segment's (the career still at the segment's last stored commit, or at its start), so a
    career never moves back and no commit counts twice. @return the commits stored"""
    n = 0
    for key in CTM.store.meta_keys(career_sessions.CTM_OPEN):
        riders, d = CTM.store.meta(key), os.path.join(core.ARGS.runs, key[len(career_sessions.CTM_OPEN):])
        seg = career_sessions.CtmSegment.__new__(career_sessions.CtmSegment)
        seg.sess, seg.dir, seg.run_key, seg.number = _CtmGone(), d, os.path.basename(d), 0
        seg.log_path, seg.read_at, seg.parts, seg.pend = os.path.join(d, "server.log"), 0, [], {}
        seg.stray = set()
        seg.parked, seg.stored, seg.refused, seg.rode = {}, [], [], False
        seg.boundary, seg.result, seg.where = None, "", -1
        for account, slot, character, start in riders:
            part = seg if slot == 0 else career_sessions.CtmPart(None, start, slot, character, seg.run_key)
            part.acc = core.S.accounts.get(account)
            part.slot, part.character, part.start_hash, part.last_hash, part.last_seq = slot, character, start, start, 0
            for c in CTM.store.commits(account):
                if c["run_key"] == seg.run_key and c["kind"] in ("interim", "segment"):
                    part.last_hash, part.last_seq = c["hash_after"], json.loads(c["delta"]).get("commit", 0)
            seg.parts.append(part)
        if all(p.acc is not None for p in seg.parts) and os.path.isdir(d):
            core.log(f"ctm: {seg.run_key}: left behind by the last hub: what its server wrote since is read now")
            for line in seg.read_log():
                seg.take(line)
            seg.sweep()
            n += len(seg.stored)
        CTM.store.meta_del(key)
    if n:
        core.log(f"ctm: {n} commit(s) of the segments left behind stored")
    return n


def ctm_setup_store(records):
    """Round K7's offline jobs without --exe: the store only (no pool). @return "" or why it cannot run"""
    global CTM
    try:
        career_store.career_rec()
    except (OSError, ImportError, SyntaxError) as e:
        return f"--ctm: career_rec.py beside the hub: {e}"
    CTM = career_sessions.CtmHub(career_store.CareerStore(records), [], 1)
    career_boards.ctm_records_on(records)       # round K8: races.kind, the rows' career tag
    return ""


def ctm_setup(records):
    """--ctm: the store on the records file (or in memory), the pool's ports. @return "" or why it cannot run"""
    global CTM
    m = re.fullmatch(r"(\d+)-(\d+)", core.ARGS.ctm_ports)
    if not m or not 1024 <= int(m.group(1)) <= int(m.group(2)) <= min(65535, int(m.group(1)) + 63):
        return "--ctm-ports A-B (1024-65535, at most 64 ports)"
    ports = list(range(int(m.group(1)), int(m.group(2)) + 1))
    if core.ARGS.race_hi is not None and set(ports) & set(range(core.ARGS.race_lo, core.ARGS.race_hi + 1)) \
            or core.ARGS.race_hi is None and core.ARGS.race_lo in ports:
        return "--ctm-ports: not the race ports"
    if not core.ARGS.exe:
        return "--ctm needs --exe"
    try:
        career_store.career_rec()
    except (OSError, ImportError, SyntaxError) as e:
        return f"--ctm: career_rec.py beside the hub: {e}"
    CTM = career_sessions.CtmHub(career_store.CareerStore(records), ports, max(1, min(core.ARGS.max_ctm, len(ports))))
    career_boards.ctm_records_on(records)       # round K8: races.kind, the rows' career tag
    core.log(
        f"ctm: online Conquer the Mountain on (round K4): {CTM.cap} session(s) at once on ports {core.ARGS.ctm_ports}; "
        f"careers in {'the records file' if records is not None else 'memory (no --records)'}")
    return ""


# ---- the operator's view, and an account's removal (notes/online/OPS.md 20) ----

def ctm_place(loc):
    """A career location's name for the operator (the courses, then the five stations: 17-21)."""
    names = records.COURSE_TITLES + ("Green Base Station", "Green Station", "Blue Station", "Red Station",
                                     "Top Station")
    return names[loc] if isinstance(loc, int) and 0 <= loc < len(names) else f"location {loc}"


def ctm_admin_line():
    """`status`'s line: the sessions riding (a port each), waiting for a port, paused. Under LOCK."""
    ss = list({id(s): s for s in CTM.sessions.values()}.values())
    n = {k: sum(s.state in v for s in ss) for k, v in (("riding", ("running", "starting")), ("waiting", ("waiting",)),
                                                       ("paused", ("parked",)))}
    return f"Conquer the Mountain: {n['riding']} of {CTM.cap} riding, {n['waiting']} waiting, {n['paused']} paused"


def ctm_admin_out(acc, why):
    """Under LOCK: ACC out of its career session (kicked, banned, deleted, or `ctm end`): its running segment ends
    with its last commit (the hub's end), as End session does; a co-op partner's session stays, paused."""
    if CTM is None:
        return
    CTM.pairs.pop(acc.id, None)
    s = CTM.sessions.get(acc.id)
    if s is None:
        return
    g = s.cur if s.state == "running" else None
    if s.partner is not None:
        s.leave(acc, why)
    elif g is not None and g.state in ("starting", "running"):
        s.leaving = True                        # (the session ends once the segment has: CtmSession.after)
    else:
        return s.end(why)
    if g is not None and g.proc is not None and g.proc.poll() is None:
        ctm_end_segment(g)


def ctm_export(acc):
    """Round K17: ACC's online career for its data export: the summary (the account's money, medals, scores,
    collectibles; each rider's attributes and gear), the progress boards' values and its commits; None: no career, or no
    career tables yet."""
    if records.RECORDS is None:
        return None
    with records.RECORDS.mu:
        db = records.RECORDS.db
        if not db.execute("SELECT 1 FROM sqlite_master WHERE name = 'careers'").fetchone():
            return None
        c = db.execute("SELECT created_at, updated_at, epoch, summary FROM careers WHERE account_id = ?",
                       (acc.id,)).fetchone()
        if c is None:
            return None
        return {"created_at": records.iso(c[0]), "updated_at": records.iso(c[1]), "epoch": c[2],
                "summary": json.loads(c[3]),
                "medals_won": career_boards.ctm_medals_json(db, acc.id),  # round K19
                "progress": [{"board": b, "value": v, "reached_at": records.iso(t)} for b, v, t in db.execute(
                    "SELECT board, value, reached_at FROM career_progress WHERE account_id = ? ORDER BY board",
                    (acc.id,))],
                "saves": [{"at": records.iso(t), "kind": k, "run_key": r, "changes": json.loads(d) if d else None}
                          for t, k, r, d in db.execute("SELECT at, kind, run_key, delta FROM career_commits WHERE "
                                                       "account_id = ? ORDER BY seq", (acc.id,))]}


def ctm_forget(acc):
    """Round K17 (CTM3_TECH.md 12): a deleted account's online career: its row, commits, progress, and the stored
    versions no other career has, once no server still writes it. The tables are there after one start with --ctm;
    none before."""
    segs = [] if CTM is None else [s.cur for s in {id(x): x for x in list(CTM.sessions.values()) + CTM.done}.values()
                                   if s.cur is not None and acc in [x.acc for x in s.cur.parts]]

    def drop():
        end = time.monotonic() + core.ARGS.end_grace + 10
        while time.monotonic() < end and any(g.state in ("starting", "running") for g in segs):
            time.sleep(0.5)
        try:
            with records.RECORDS.mu, records.RECORDS.tx():
                db = records.RECORDS.db
                if not db.execute("SELECT 1 FROM sqlite_master WHERE name = 'careers'").fetchone():
                    return
                gone = [r[0] for r in db.execute("SELECT hash_after FROM career_commits WHERE account_id = ?",
                                                 (acc.id,))]
                for t in ("career_commits", "career_progress", "careers"):
                    db.execute(f"DELETE FROM {t} WHERE account_id = ?", (acc.id,))
                tmpl = db.execute("SELECT value FROM meta WHERE key = 'career_new'").fetchone()
                keep = (json.loads(tmpl[0]) or {}).get("hash") if tmpl else None
                for h in set(gone) - {keep}:
                    db.execute("DELETE FROM career_blobs WHERE hash = ? AND NOT EXISTS (SELECT 1 FROM career_commits "
                               "WHERE hash_after = ?)", (h, h))
            if gone:
                core.log(f"admin: account {acc.id}: its online career deleted ({len(gone)} commit(s))")
        except Exception as e:
            core.log(f"admin: account {acc.id}: its online career: {type(e).__name__}: {e}")
    if any(g.state in ("starting", "running") for g in segs):
        threading.Thread(target=drop, daemon=True).start()      # (not under LOCK: the segment's thread needs it)
    else:
        drop()
