"""The operator's commands: the lines of the --ctl file and of the admin socket (--admin-sock,
tools/online/hub_admin.py), their table (ADMIN_COMMANDS) and the socket itself. What a command does is in its topic's
file; here it is read, called and answered.
"""
import os
import re
import socket
import struct
import time

from . import (
    accounts, achievement_store, career, core, courses, discord_signin, races, ranked_queue, ranked_rating,
    records, replays, signin, social, trackpacks, trackvote)


def find_accounts(what):
    if what == "all":
        return list(core.S.accounts.values())
    return [a for a in core.S.accounts.values() if str(a.id) == what or (a.name and a.name.lower() == what.lower())]


def ctl_command(line):
    """One --ctl line (not exit), or one admin command (round AH: --admin-sock, tools/online/hub_admin.py). Under LOCK.
    @return what it did (an invite's code only here: never logged)"""
    w = line.split()
    if not w:
        return "nothing to do"
    if w[0] in ADMIN_COMMANDS:                  # round AH: the alpha's admin commands
        return ADMIN_COMMANDS[w[0]](w[1:], line.split(None, 1)[1] if len(w) > 1 else "")
    if w[0] == "approve" and core.ARGS.alpha:   # round AH: the alpha approves through Discord only
        return "approve: not in alpha mode (sign-ins go through Discord)"
    if w[0] == "approve" and len(w) >= 2:
        if w[1] == "all":
            codes = [d.user for d in core.S.devices.values() if d.status == "pending"]
            return f"approve all: {[signin.approve(c)[1] for c in codes]}"
        return f"approve: {signin.approve(w[1], ' '.join(w[2:]) or None)[1]}"
    if w[0] == "deny" and len(w) == 2:
        return f"deny: {signin.approve(w[1], deny=True)[1]}"
    if w[0] in ("revoke", "expire") and len(w) == 2:
        accs = find_accounts(w[1])
        for acc in accs:
            if w[0] == "revoke":
                accounts.account_revoke(acc)
            else:
                for fam in core.S.families.values():
                    if fam.acc is acc:
                        fam.expires = min(fam.expires, time.time())
                for k in [k for k, (a, _, _) in core.S.tokens.items() if a is acc]:
                    core.S.tokens[k] = (acc, 0.0, core.S.tokens[k][2])
        accounts.save_state()
        return f"{w[0]}: {', '.join(a.name or str(a.id) for a in accs) or 'no such account'}"
    if w[0] == "end":                           # round OL1b: end [CODE]: as each (or that) lobby's host's End match
        ended = [lb.code for lb in list(core.S.lobbies.values())
                 if (len(w) < 2 or w[1] == "all" or lb.code == w[1].upper())
                 and lb.race is not None and lb.race.end_by_host()]
        if len(w) >= 2 and w[1] == "all":       # round AH: and every Quick Match race (the kill switch's first level)
            for r in list(core.S.races.values()):
                if r.lobby is None and r.end_by_host():
                    ended.append(f"race {r.id}")
        return f"end: {', '.join(ended) or 'no match under way'}"
    if w[0] == "ctm-env" and career.CTM is not None and not core.ARGS.alpha:  # round K15 (tests): the next segments'
                                                                              # servers'
        if w[1:] == ["clear"]:                  # variables as --ctm-server-env's: ctm-env KIND:K=V, ctm-env clear
            core.ARGS.ctm_server_env[:] = []
        elif len(w) == 2 and re.fullmatch(r"(world|event|all):SSX3_[A-Z0-9_]+=\S*", w[1]):
            k = w[1].partition("=")[0]
            core.ARGS.ctm_server_env[:] = [x for x in core.ARGS.ctm_server_env if x.partition("=")[0] != k] + [w[1]]
        return f"ctm-env: {' '.join(core.ARGS.ctm_server_env) or 'none'}"
    if w[0] == "ctm-career" and career.CTM is not None and not core.ARGS.alpha and len(w) == 3:  # round K16 (tests): an
                                                                                                 # account
        acc, why = find_one(w[1])               # without a career starts on a career file's (ctm-career RIDER FILE)
        if acc is None:
            return f"ctm-career: {why}"
        if career.CTM.store.meta("career_totals") is None:  # (the summary's completion: the new career job's totals)
            st = os.stat(core.ARGS.exe)
            career.ctm_new_career_job(f"{st.st_size}:{int(st.st_mtime)}")
        try:
            with open(w[2], "rb") as f:
                row = career.CTM.store.create(acc.id, f.read(1 << 20), records.RECORDS.epoch
                                              if records.RECORDS is not None else "-")
        except (OSError, ValueError) as e:
            return f"ctm-career: {e}"
        return f"ctm-career: {acc.name}: {row['hash'][:12]}" if row else f"ctm-career: {acc.name} has one"
    return f"unknown command {line!r} (help: the commands)"


# ---- the commands ----

def when(t):
    return time.strftime("%Y-%m-%d %H:%M", time.localtime(t)) if t else "-"


def find_one(what):
    """An account by id, rider name or discord:ID. @return (account or None, message)"""
    if what.startswith("discord:"):
        accs = [a for a in core.S.accounts.values() if a.discord_id and a.discord_id == what[8:]]
    else:
        accs = find_accounts(what) if what != "all" else []
    if len(accs) != 1:
        return None, f"no single account {what!r} ({len(accs)} match)"
    return accs[0], ""


def adm_help(w, rest):
    return ("commands: status | invite [NOTE] | invites | uninvite NOTE | accounts | kick WHO | ban WHO [REASON] | "
            "unban WHO | delete WHO | revoke WHO|all | expire WHO|all | maintenance MESSAGE | maintenance off | "
            "max-races N | races | end CODE|all | records ... (round LB1: `records help`) | packs [reload] (round "
            "TO) | social WHO | social clear-requests WHO (round S1) | replays ... (round RP2: `replays help`) | "
            "ctm | ctm end WHO|all (round K17) | achievements WHO | cosmetics [WHO on|off]   "
            "(WHO: an account id, a rider name or discord:ID)")


def adm_status(w, rest):
    live = races.live_races()
    on = sorted((a for a in core.S.accounts.values() if a.events is not None), key=lambda a: a.id)
    accepted = ", ".join(core.build_label(b)
                         for b in core.ARGS.builds.split(",")) if core.ARGS.builds not in ("", "*") else "any"
    return (f"accounts {len(core.S.accounts)}, signed-in streams {len(on)}, "
            f"searching {len(core.S.queue)}, lobbies {len(core.S.lobbies)}, races {len(live)} of "
            f"{core.S.max_races or 'no cap'}, invites {sum(not i['used_by'] for i in core.S.invites.values())} unused; "
            f"maintenance: {core.S.maintenance or 'off'}\n"    # round VS: the builds
            + (career.ctm_admin_line() + "\n" if career.CTM is not None else "") +  # round K17
            f"builds accepted: {accepted}; signed in: {len(on) or 'none'}"
            + "".join(f"\n  {a.name or a.id}: {core.build_label(a.build)}" for a in on))


def maintenance_set(message):
    """The kill switch's first level: MESSAGE (200 characters) on, "" off. @return it changed"""
    message = message.strip()[:200]
    changed = message != core.S.maintenance
    core.S.maintenance = message
    accounts.save_state()
    core.log(f"admin: maintenance {'on: ' + core.S.maintenance if core.S.maintenance else 'off'}")
    return changed


def adm_invite(w, rest):
    code, note = discord_signin.invite_make(rest)
    return f"invite {code} ({note}): one sign-in binds it to that Discord account"


def adm_invites(w, rest):
    rows = []
    for i in sorted(core.S.invites.values(), key=lambda x: x["created"]):
        acc = core.S.accounts.get(i["used_by"])
        used = (f"used {when(i['used_at'])} by {acc.name or acc.id if acc else 'a deleted account'}"
                if i["used_by"] else "unused")
        rows.append(f"  {i['note']}: made {when(i['created'])}, {used}")
    return "invites:\n" + ("\n".join(rows) or "  none")


def adm_uninvite(w, rest):
    return f"uninvite: {discord_signin.invite_withdraw(rest)} unused invite(s) {rest.strip()!r} withdrawn"


def adm_accounts(w, rest):
    rows = [f"  {a.id} {a.name or '(no name yet)'}: Discord {a.discord_name or '-'} ({a.discord_id or '-'}), "
            f"since {when(a.created)}, invite {a.invite or '-'}{', BANNED: ' + a.banned if a.banned else ''}"
            f"{', in a lobby' if a.lobby else ''}{', racing' if a.race and a.race.state == 'racing' else ''}"
            f"{', signed in' if a.events is not None else ''}"
            f"{', build ' + core.build_label(a.build) if a.build else ''}"  # round VS: its newest call's
            for a in sorted(core.S.accounts.values(), key=lambda a: a.id) if a.provider != "dev"]
    return "accounts:\n" + ("\n".join(rows) or "  none")


def adm_kick(w, rest):
    acc, why = find_one(rest.strip())
    if acc is None:
        return f"kick: {why}"
    accounts.account_kick(acc)
    return f"kick: {acc.name or acc.id} signed out (they may sign in again: ban keeps them out)"


def adm_ban(w, rest):
    if not w:
        return "ban WHO [REASON]"
    reason = " ".join(w[1:])[:80] or "banned"
    acc, why = find_one(w[0])
    if acc is None and w[0].startswith("discord:") and w[0][8:].isdigit():
        accounts.discord_ban(w[0][8:], reason)  # a Discord id with no account yet
        return f"ban: Discord id {w[0][8:]} can't sign in ({core.S.bans[w[0][8:]]})"
    if acc is None:
        return f"ban: {why}"
    accounts.account_ban(acc, reason)
    return f"ban: {acc.name or acc.id} ({acc.banned})"


def adm_unban(w, rest):
    what = rest.strip()
    if what.startswith("discord:") and what[8:] in core.S.bans:
        accounts.discord_ban(what[8:], "", on=False)
        return f"unban: Discord id {what[8:]}"
    acc, why = find_one(what)
    if acc is None:
        return f"unban: {why}"
    accounts.account_unban(acc)
    return f"unban: {acc.name or acc.id}"


def adm_delete(w, rest):
    """Deletion on request (ALPHA.md 6.9): the account, its sign-ins and identity; its invite stays, used."""
    acc, why = find_one(rest.strip())
    if acc is None:
        return f"delete: {why}"
    accounts.account_delete(acc)
    return f"delete: account {acc.id} ({acc.name or 'no name'}) deleted"


def adm_maintenance(w, rest):
    maintenance_set("" if rest.strip() in ("", "off") else rest)
    return f"maintenance: {core.S.maintenance or 'off'} (running races finish; queue and lobby calls refused while on)"


def adm_max_races(w, rest):
    try:
        n = int(rest)
    except ValueError:
        return "max-races N"
    room = (core.ARGS.race_hi - core.ARGS.race_lo + 1) if core.ARGS.race_hi is not None else 100
    core.S.max_races = max(0, min(n, room))
    accounts.save_state()
    core.log(f"admin: max-races {core.S.max_races}")
    return f"max-races: {core.S.max_races} (the race ports hold {room})"


def adm_races(w, rest):
    rows = [f"  race {r.id} on :{r.port}: {r.state}, {courses.EVENT_NAMES.get(r.event, r.event)} at "
            f"{r.track.get('location')}, {', '.join(a.name for a in r.humans)}"
            f"{' (lobby ' + r.lobby.code + ')' if r.lobby else ''}" for r in races.live_races()]
    tv = trackvote.mm_admin_text()              # round TV1: the votes and the match lobbies
    return "races:\n" + ("\n".join(rows) or "  none") + (f"\nvotes and match lobbies:\n{tv}" if tv else "")


def adm_records(w, rest):
    """The admin's `records` command (round LB1; until the website's internal API): the boards, a board as the admin
    reads it (removed runs too; round L4: LOG on a run whose input log is kept), remove / restore (a run, or an
    account's runs on a board or every board), the moderation log, the consistent copy for the backup; round L4: the
    kept input logs (inputlogs [N]) and one run's (inputlog RUN_ID)."""
    if records.RECORDS is None:
        return "records: off"
    sub = w[0] if w else "help"
    try:
        if sub == "boards":
            d = records.boards_json(w[1] if len(w) > 1 else None)
            return f"records: epoch {d['epoch']}\n" + "\n".join(f"  {b['id']}: {b['entries']} entries ({b['name']})"
                                                                 for b in d["boards"] if b["entries"])
        if sub == "board" and len(w) >= 2 and w[1] in records.BOARDS:
            d = records.board_json(w[1], w[2] if len(w) > 2 else None, 0, 50, admin=True)
            with records.RECORDS.mu:            # round L4: the runs whose input log is kept
                logged = {x[0] for x in records.RECORDS.db.execute(
                    "SELECT id FROM runs WHERE board = ? AND input_log IS NOT "
                    "NULL", (w[1],))}
            return f"records: {w[1]}, epoch {d['epoch']}, {d['total']} rows\n" + "\n".join(
                f"  {r['rank'] or '-'}. run {r['run_id']} {r['name']} (account {r['account_id']}) {r['value']}"
                f" {r['run_key']} heat {r['heat']}" + ("  1v1" if r["format"] == "showoff" else "")
                + ("  LOG" if r["run_id"] in logged else "")
                + (f"  REMOVED {r['removed']['at']} by {r['removed']['by']}: {r['removed']['reason']}"
                   if r["removed"] else "") for r in d["rows"])
        if sub == "inputlogs":                  # round L4: the kept input logs, newest first
            n, total = records.RECORDS.inputlog_total()
            return (f"records inputlogs: {n} kept, {total:,} bytes (the cap {core.ARGS.input_logs_cap:g} MB) in "
                    f"{records.inputlogs_dir() or '(none: no --state or --input-logs)'}\n" + "\n".join(
                        f"  {records.iso(r['kept_at'])} {r['file']} {r['bytes']:,} bytes, {r['ticks']} ticks, {r['heats']} "
                        f"heat(s), epoch {r['epoch']}, build {r['build']}; runs {r['runs'] or '-'}"
                        for r in records.RECORDS.inputlog_rows(int(w[1]) if len(w) > 1 else 20)))
        if sub == "inputlog" and len(w) == 2 and w[1].isdigit():
            r = records.RECORDS.inputlog_of(int(w[1]))
            if r is None:
                return f"records inputlog: no run {w[1]}"
            if not r["input_log"]:
                return (f"records inputlog: run {r['id']} ({r['board']}, {r['run_key']} heat {r['heat']}) has no kept "
                        "input log")
            where = os.path.join(records.inputlogs_dir() or "", r["input_log"])
            return (f"records inputlog: run {r['id']} ({r['board']}, epoch {r['epoch']}, {r['run_key']} heat "
                    f"{r['heat']}, slot {r['slot']}, value {r['value']}): {where}, {r['bytes'] or 0:,} bytes, "
                    f"{r['ticks']} ticks, sha256 {r['sha256']}, kept {records.iso(r['kept_at'])}; its check: ssx3-ops "
                    f"inputlog-check {r['id']} (tools/online/inputlog_check.py)")
        if sub in ("remove", "restore") and len(w) >= 3:
            return f"records {sub}: {records.RECORDS.moderate(sub, 'ops', ' '.join(w[2:]), run_id=int(w[1]))} run(s)"
        if sub in ("remove-account", "restore-account") and len(w) >= 4:
            acc, why = find_one(w[1])
            aid = acc.id if acc is not None else int(w[1]) if w[1].isdigit() else None    # (a deleted account: its id)
            if aid is None:
                return f"records {sub}: {why}"
            if w[2] != "all" and w[2] not in records.BOARDS:
                return f"records {sub}: no board {w[2]!r}"
            n = records.RECORDS.moderate(sub.split("-")[0], "ops", " ".join(w[3:]), account_id=aid,
                                         board=None if w[2] == "all" else w[2])
            return f"records {sub}: {n} run(s) of account {aid}"
        if sub == "log":
            return "records log:\n" + "\n".join(
                f"  {m['at']} {m['actor']} {m['action']} {m['target']}: {m['runs']} run(s); {m['reason']}"
                for m in records.RECORDS.mod_log(int(w[1]) if len(w) > 1 else 20))
        if sub == "backup":
            if records.RECORDS.path == ":memory:":
                return "records backup: in memory (no file)"
            dest = os.path.join(os.path.dirname(records.RECORDS.path), "results.backup.db")
            return f"records backup: {records.RECORDS.backup(dest)}"
    except ValueError as e:
        return f"records {sub}: {e}"
    return ("records boards [EPOCH] | board BOARD [EPOCH] | remove RUN_ID REASON | restore RUN_ID REASON | "
            "remove-account WHO BOARD|all REASON | restore-account WHO BOARD|all REASON | log [N] | backup | "
            "inputlogs [N] | inputlog RUN_ID")


def adm_packs(w, rest):
    """Round TO: `packs`: the Track Packs catalogue (the pack set, its tracks and modes); `packs reload`: --packs read
    again (a lobby's stored pick no longer listed is refused at its next change or start)."""
    if w[:1] == ["reload"]:
        trackpacks.packs_load(core.ARGS.packs)
        core.log(f"admin: packs reload: {len(trackpacks.PACKS['tracks'])} tracks")
    lines = [f"packs: {trackpacks.PACKS['dir'] or 'none'} ({len(trackpacks.PACKS['tracks'])} tracks"
             + (f"; {'; '.join(trackpacks.PACKS['notes'])}" if trackpacks.PACKS["notes"] else "") + ")"]
    lines += [f"  {trackpacks.PACK_NAMES[r['game']]}: {r['engine']} {r['title']!r}: {', '.join(r['modes'])}; "
              f"{r['hash'][:12]}"
              + (f" (boards of {r['board'][:12]})" if r.get("board", r["hash"]) != r["hash"] else "")
              for r in trackpacks.PACKS["tracks"]]
    return "\n".join(lines)


def adm_replays(w, rest):
    """The admin's `replays` (round RP2): the folder against the cap and the newest replays (`replays [N]`); one
    replay (`replays CODE`); `replays remove CODE REASON` / `replays restore CODE REASON` (mod_log, actor ops);
    `replays checked BUILD CODE plays|changed [TICK] [DETAIL]` (ssx3-ops replays-check's verdicts); `replays sweep`."""
    if not replays.replays_on():
        return "replays: off"
    sub = w[0] if w else "20"
    try:
        if sub == "help":
            return ("replays [N] | replays CODE | replays remove CODE REASON | replays restore CODE REASON | replays "
                    "checked BUILD CODE plays|changed [TICK] [DETAIL] | replays sweep")
        if sub.isdigit():
            n, total = replays.replays_total()
            with records.RECORDS.mu:
                rows = records.RECORDS.db.execute(
                    "SELECT r.*, (SELECT COUNT(*) FROM replay_saves s WHERE s.code = r.code) AS saves FROM replays r "
                    "ORDER BY created_at DESC, code LIMIT ?", (min(int(sub), 500),)).fetchall()
                pending, nsaved, removed = records.RECORDS.db.execute(
                    "SELECT SUM(file IS NULL), SUM(EXISTS (SELECT 1 FROM replay_saves s WHERE s.code = r.code)), "
                    "SUM(removed_at IS NOT NULL) FROM replays r").fetchone()
            return (f"replays: {n} in {replays.replays_dir()}, {total:,} bytes (the cap {core.ARGS.replays_cap:g} MB); "
                    f"{pending or 0} saving, {nsaved or 0} saved, {removed or 0} removed\n" + "\n".join(
                        f"  {records.iso(r['created_at'])} {replays.replay_shown(r['code'])} {r['run_key']} "
                        + (f"{r['bytes']:,} bytes, {r['ticks']} ticks, build {r['build']}" if r["file"] else "saving")
                        + (f", saved by {r['saves']}" if r["saves"] else "")
                        + (f"  REMOVED by {r['removed_by']}: {r['removed_reason']}" if r["removed_at"] else "")
                        for r in rows))
        if sub in ("remove", "restore") and len(w) >= 3:
            changed, got = replays.replay_moderate(sub, replays.replay_code(w[1]), "ops", rest.split(None, 2)[2])
            return f"replays: {replays.replay_shown(replays.replay_code(w[1]))} {sub + 'd' if changed else 'unchanged'}"
        if sub == "checked" and len(w) >= 4:
            tick, detail = None, ""             # (TICK "-": none; the detail after it)
            if len(w) > 4:
                tick = int(w[4]) if re.fullmatch(r"-?\d+", w[4]) else None
                parts = rest.split(None, 5 if tick is not None or w[4] == "-" else 4)
                detail = parts[-1] if len(parts) > (5 if tick is not None or w[4] == "-" else 4) else ""
            ok = replays.replay_checked(w[1], replays.replay_code(w[2]), w[3], tick, detail)
            return f"replays: {replays.replay_shown(replays.replay_code(w[2]))} {w[3]} on {w[1]}" if ok else \
                f"replays: no replay {w[2]}"
        if sub == "sweep":
            return f"replays: {len(replays.replays_sweep())} dropped"
        got = replays.replay_lookup(replays.replay_code(sub), admin=True)
        if got is None:
            return f"replays: no replay {sub}"
        a = replays.replay_admin_json(got)
        where = os.path.join(replays.replays_dir(), got[0]["file"]) if got[0]["file"] else "(saving)"
        return (f"replays: {replays.replay_shown(a['code'])} {a['run_key']}, {a['state']}: {where}, "
                f"{a['bytes'] or 0:,} bytes, sha256 {a['sha256'] or '-'}, build {a['build'] or '-'}, made {a['created_at']}, expires "
                f"{a['expires_at']}, saved by {a['saves']}{' (kept)' if a['kept'] else ''}"
                + (f"; removed {a['removed']['at']} by {a['removed']['by']}: {a['removed']['reason']}"
                   if a["removed"] else "")
                + "".join(f"\n  {c['checked_at']} {c['build']}: {c['result']}"
                          + (f" at race tick {c['first_bad_tick']}" if c["first_bad_tick"] is not None else "")
                          + (f" ({c['detail']})" if c["detail"] else "") for c in a["checks"]))
    except (ValueError, IndexError) as e:
        return f"replays: {e or 'see replays help'}"
    except core.Fail as f:
        return f"replays: {f.message}"


def adm_ranked(w, rest):
    """The admin's `ranked` command (RANKED.md 7.5): void RUN_KEY REASON [--account N], unvoid RUN_KEY [--account N]
    REASON, void-account WHO SEASON REASON, replay SEASON [--dry-run], repeats [N], show WHO."""
    if records.RECORDS is None:
        return "ranked: the records are off"
    sub = w[0] if w else "help"
    acct = 0
    if "--account" in w:
        k = w.index("--account")
        try:
            acct = int(w[k + 1])
        except (IndexError, ValueError):
            return "ranked: --account N (an account id)"
        w = w[:k] + w[k + 2:]
    try:
        if sub in ("void", "unvoid") and len(w) >= 3:
            v, changed, season = ranked_queue.ranked_void(w[1], acct, "admin", " ".join(w[2:])[:200],
                                                          undo=sub == "unvoid")
            return f"ranked {sub} {w[1]}: " + ("done" if changed else "no change") + (
                f"; season {season} replayed" if season else "")
        if sub == "void-account" and len(w) >= 4:
            who = find_accounts(w[1])
            if len(who) != 1:
                return f"ranked void-account: {len(who)} accounts match {w[1]!r}"
            with records.RECORDS.mu:
                keys = [r[0] for r in records.RECORDS.db.execute(
                    "SELECT DISTINCT r.run_key FROM races r JOIN race_riders rr USING (run_key) WHERE r.season = ? AND "
                    "r.ranked IS NOT NULL AND rr.account_id = ? ORDER BY r.ended_at", (w[2], who[0].id))]
            n = sum(ranked_queue.ranked_void(k, 0, "admin", " ".join(w[3:])[:200])[1] for k in keys)
            return f"ranked void-account {who[0].name}: {n} of {len(keys)} match(es) voided in {w[2]}"
        if sub == "replay" and len(w) >= 2:
            lines = []
            n = ranked_rating.ranked_replay(records.RECORDS, w[1], dry_run="--dry-run" in w, say=lines.append,
                                            names={a.id: a.name for a in core.S.accounts.values()})
            if n >= 0 and "--dry-run" not in w:
                ranked_queue.ranked_mem_load()
            return "\n".join(lines)
        if sub == "repeats":
            n = int(w[1]) if len(w) > 1 else ranked_queue.RANKED_REPEATS
            got = ranked_queue.ranked_repeats(n)
            names = {a.id: a.name for a in core.S.accounts.values()}
            return f"ranked repeats ({n} or more in a row): {len(got)}\n" + "\n".join(
                f"  {lad}: {' > '.join(names.get(a, f'account {a}') for a in order)}: {best} in a row (last {records.iso(at)})"
                for lad, order, best, at in got)
        if sub == "show" and len(w) >= 2:
            who = find_accounts(w[1])
            if len(who) != 1:
                return f"ranked show: {len(who)} accounts match {w[1]!r}"
            with records.RECORDS.mu:
                rows = records.RECORDS.db.execute("SELECT * FROM ratings WHERE account_id = ? ORDER BY season, ladder",
                                                  (who[0].id,)).fetchall()
            cd = ranked_rating.RM.cooldown.get(who[0].id)
            return f"ranked {who[0].name}:" + "".join(
                f"\n  {r['season']} {r['ladder']}: mu {r['mu']:.2f} sigma {r['sigma']:.2f} rp {r['rp']} "
                f"{'placed' if r['placed'] else 'placement'} {r['matches']} matches, {r['wins']} wins, "
                f"{r['opponents']} opponents" for r in rows) + (f"\n  cooldown until {records.iso(cd[0])} ({cd[1]})"
                                                                 if cd and cd[0] > time.time() else "")
    except core.Fail as f:
        return f"ranked {sub}: {f.message}"
    except ValueError as e:
        return f"ranked {sub}: {e}"
    return ("ranked: void RUN_KEY REASON [--account N] | unvoid RUN_KEY REASON [--account N] | void-account WHO "
            "SEASON REASON | replay SEASON [--dry-run] | repeats [N] | show WHO")


def adm_achievements(w, rest):
    """Round ACHUB: `achievements WHO`: its steps and bars; `achievements set-back WHO UNIX`: after a moderator put its
    career back to how it was at UNIX: what the career gave since and no longer has goes, with its XP and rewards."""
    usage = "achievements: WHO | set-back WHO UNIX"
    if records.RECORDS is None:
        return "achievements: the records are off"
    back = bool(w) and w[0] == "set-back"
    if not w or back and (len(w) < 3 or not w[-1].isdigit()):
        return usage
    acc, why = find_one(" ".join(w[1:-1]) if back else rest.strip())
    if acc is None:
        return f"achievements: {why}"
    if back:
        gone = achievement_store.career_set_back(records.RECORDS, acc.id, int(w[-1]))
        return f"achievements set-back {acc.name or acc.id}: {len(gone)} step(s) gone" + "".join(
            f"\n  {a} {s}" for a, s in gone)
    with records.RECORDS.mu:
        got = achievement_store.achievements_json(records.RECORDS.db, acc.id, acc.prefs or {})
    bars = ", ".join(f"{b} {v['done']} of {v['of']} ({v['steps']} of {v['of_steps']} steps)"
                     for b, v in got["bars"].items())
    return f"achievements {acc.name or acc.id}: {bars}" + "".join(
        f"\n  {i}: {v['step']} done, {v['n']}" + (f" of {v['of']}" if v.get("of") else "")
        for i, v in got["list"].items() if v["step"] or v["n"])


def adm_cosmetics(w, rest):
    """`cosmetics WHO on|off`: WHO may wear every title, frame, banner, trail, nameplate, mark and card, to try
    them out; nothing counts as earned, and off puts back what it owns. `cosmetics`: who has it."""
    if records.RECORDS is None:
        return "cosmetics: the records are off"
    if not w:
        with records.RECORDS.mu:
            aids = achievement_store.lent(records.RECORDS.db)
        return "cosmetics: on for " + (", ".join(
            core.S.accounts[a].name or str(a) for a in sorted(aids) if a in core.S.accounts) or "nobody")
    if len(w) < 2 or w[-1] not in ("on", "off"):
        return "cosmetics: WHO on|off"
    acc, why = find_one(" ".join(w[:-1]))
    if acc is None:
        return f"cosmetics: {why}"
    achievement_store.lend(acc.id, w[-1] == "on")
    return f"cosmetics {acc.name or acc.id}: {w[-1]}"


def adm_social(w, rest):
    """`social WHO`: counts only (friends, requests in and out, blocks made, blocked by); `social clear-requests WHO`:
    the rider's outgoing requests dropped."""
    if not w:
        return "social WHO | social clear-requests WHO"
    if w[0] == "clear-requests":
        acc, why = find_one(" ".join(w[1:]))
        if acc is None:
            return f"social clear-requests: {why}"
        return f"social: {social.social_clear_requests(acc)} outgoing request(s) of {acc.name or acc.id} dropped"
    acc, why = find_one(rest.strip())
    if acc is None:
        return f"social: {why}"
    c = social.social_counts(acc)
    return (f"social {acc.name or acc.id}: friends {c['friends']}, requests in {c['requests_in']}, out "
            f"{c['requests_out']}, blocks made {c['blocks']}, blocked by {c['blocked_by']}"
            f"{', appear offline' if social.appear_offline(acc) else ''}")


def adm_ctm(w, rest):
    """Round K17: `ctm`: the career sessions (who, where, since when, the server's port and pid) and the store's size;
    `ctm end WHO|all`: ends WHO's session, or every one, after its server's last commit (nothing committed is lost)."""
    if career.CTM is None:
        return "ctm: Conquer the Mountain is off on this hub (hub.env SSX3_CTM; OPS.md 20)"
    ss = list({id(s): s for s in career.CTM.sessions.values()}.values())
    if w[:1] == ["end"] and len(w) >= 2:
        acc, why = (None, "") if w[1] == "all" else find_one(" ".join(w[1:]))
        if w[1] != "all" and acc is None:
            return f"ctm end: {why}"
        ends = ss if acc is None else [s for s in ss if acc in s.members()]
        for s in ends:
            core.log(f"admin: ctm {s.id} ended")
            for a in list(s.members())[1:] + [s.acc]:
                career.ctm_admin_out(a, "the admin")
        return f"ctm end: {len(ends)} session(s)"
    with career.CTM.store.mu:
        n = [career.CTM.store.db.execute(f"SELECT COUNT(*){x} FROM {t}").fetchone() for t, x in (
            ("careers", ""), ("career_commits", ""), ("career_blobs", ", COALESCE(SUM(LENGTH(bytes)), 0)"))]
    rows = []
    for s in ss:
        g = s.cur if s.state == "running" else None
        place = g.where if g is not None and g.kind == "world" else g.location if g is not None else \
            (s.next or {}).get("location")
        rows.append(f"  session {s.id}: {' and '.join(a.name or str(a.id) for a in s.members())}: "
                    + ("paused" if s.state == "parked" else s.state) + f" at {career.ctm_place(place)}"
                    + (f" ({s.why})" if s.why else "")
                    + (f", {g.kind} segment {g.number} for {max(0, int((time.time() - g.started_at) / 60))} min, "
                       f"{len(g.stored)} commit(s), port {g.port}, pid {g.proc.pid if g.proc else '-'}" if g else "")
                    + (f"; away: {', '.join(sorted(s.away.values()))}" if s.away else "")
                    + f"; the session {max(0, int((time.time() - s.started) / 60))} min")
    return (career.ctm_admin_line() + "\n" + ("\n".join(rows) or "  no sessions")
            + f"\ncareers {n[0][0]}, commits {n[1][0]}, stored versions {n[2][0]} ({n[2][1] / 1e6:.1f} MB)")


ADMIN_COMMANDS = {"help": adm_help, "status": adm_status, "invite": adm_invite, "invites": adm_invites,
                  "uninvite": adm_uninvite, "accounts": adm_accounts, "kick": adm_kick, "ban": adm_ban,
                  "unban": adm_unban, "delete": adm_delete, "maintenance": adm_maintenance,
                  "max-races": adm_max_races, "races": adm_races, "records": adm_records, "packs": adm_packs,
                  "replays": adm_replays, "ranked": adm_ranked, "social": adm_social, "ctm": adm_ctm,
                  "achievements": adm_achievements, "cosmetics": adm_cosmetics}


# ---- the admin socket ----

def admin_listen(path):
    """Round AH: --admin-sock PATH (Linux): a Unix socket (0600) for the admin's commands, one a connection
    (tools/online/hub_admin.py; on the alpha VPS `sudo ssx3-ops admin ...`). @return the listening socket"""
    try:
        os.unlink(path)
    except FileNotFoundError:
        pass
    srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    old = os.umask(0o177)
    try:
        srv.bind(path)
    finally:
        os.umask(old)
    os.chmod(path, 0o600)
    srv.listen(4)
    return srv


ADMIN_REFUSED = [0, 0.0]                        # round P12: refused connections, the last log line's time


def peer_uid_ok(conn, uids, refused, what, flag):
    """Rounds P12 / P12b: a Unix socket's peer (SO_PEERCRED) must be one of UIDS (empty: any its file mode lets in).
    Landlock cannot stop a race server's connect() to a pathname socket on the box's kernel (ABI 2; RESOLVE_UNIX is
    ABI 9), and the race servers run as the hub's uid: so the uid is the guard. A refusal is logged at most once a
    minute, with the count (REFUSED: [count, the last line's time]). @return True when the peer may go on"""
    if not uids:
        return True
    try:
        _, uid, _ = struct.unpack("3i", conn.getsockopt(socket.SOL_SOCKET, socket.SO_PEERCRED, struct.calcsize("3i")))
    except (OSError, AttributeError):
        uid = -1
    if uid in uids:
        return True
    refused[0] += 1
    if time.time() - refused[1] >= 60:
        refused[1] = time.time()
        core.log(f"{what}: refused a connection from uid {uid} ({flag} {','.join(map(str, uids))}; "
                 f"{refused[0]} refused so far)")
    return False


def admin_peer_ok(conn):
    """Round P12: --admin-uid: the admin socket's peer must be one of these uids (the alpha VPS: root, `sudo ssx3-ops
    admin`). @return True when the peer may send a command"""
    return peer_uid_ok(conn, core.ARGS.admin_uid, ADMIN_REFUSED, "admin", "--admin-uid")


def admin_serve(srv):
    while not core.STOP.is_set():
        try:
            conn, _ = srv.accept()
        except OSError:
            return
        with conn:
            if not admin_peer_ok(conn):
                continue
            try:
                conn.settimeout(5)
                data = b""
                while b"\n" not in data and len(data) < 4096:
                    chunk = conn.recv(4096)
                    if not chunk:
                        break
                    data += chunk
                line = (data.decode("utf-8", "replace").strip().splitlines() or ["help"])[0]
                with core.LOCK:
                    out = ctl_command(line) if line.split()[0] not in ("exit", "approve") else \
                        f"{line.split()[0]}: not over the admin socket"
                core.log(f"admin: {line.split()[0]}")
                conn.sendall(out.encode("utf-8", "replace") + b"\n")
            except (OSError, IndexError):
                pass
