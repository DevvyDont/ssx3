"""The online careers in the records file: their bytes, their commits and restores (CareerStore). The format of a career
is tools/online/career_rec.py's.
"""
import json
import os
import threading
import time

from . import achievement_store, career_boards, core, gear, records


# ---- how careers and segments fit together (docs/online/CTM3_TECH.md 6, 11) ----
#
# Behind --ctm (off: no career calls, no career tables, career_rec.py not loaded). A CTM session is a chain of
# segments, each its own dedicated server from a descriptor with `career 1`: a world segment (free roam, `freeride
# 1`) or an event segment (a career Race at a course: round K3). The server pins the career the descriptor names (its
# file in the segment's careers/ folder, written from the store), writes its commits in the segment's out/ folder and
# logs each ("[ctm] commit N kind commit|end ... file F"); the hub stores each in results.db's career tables, refusing
# a commit not made on the career's current hash. A segment ends at a boundary ("[ctm] boundary KIND arg A location
# L ...", the end commit, then the server exits) and the hub starts the next: world -> event at a Race course's gate,
# event -> world at its course, a Transport -> world at its target. A station's menu, a long pause, the solo drop, an
# event no round runs yet, the hub's end or a crashed server park the session (POST /v1/career/session/continue starts
# the next segment from the last commit); a world segment's Quit ends it. The CTM servers have their own pool
# (--ctm-ports, --max-ctm: a session holds a port while it runs) and their own "waiting" state.

CAREER_REC = None           # tools/online/career_rec.py (round K4), loaded by its path beside hub_stub.py with --ctm


def career_rec():
    """career_rec.py from hub_stub.py's folder (the release copies it beside the hub), loaded once by its path."""
    global CAREER_REC
    if CAREER_REC is None:
        import importlib.util
        path = os.path.join(core.HERE, "career_rec.py")
        spec = importlib.util.spec_from_file_location("ssx3_career_rec", path)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        CAREER_REC = mod
    return CAREER_REC


def career_delta(old, new, character):
    """What changed between two summaries (career_rec.summary_of): the numbers' differences, the account's (money,
    earned, collectibles, Big Challenges, medals, completion) and the ridden CHARACTER's (attribute points, gear owned);
    {} when none."""
    name = career_rec().CHARACTERS[character].lower() if 0 <= character < 10 else ""
    a, b = ({**s["account"], **s["characters"][name]} if s and s.get("account") and name else None
            for s in (old, new))                # (round K18: the account's part, then the rider's)
    if not a or not b:
        return {}
    pick = {"money": lambda s: s["money"], "earned": lambda s: s["earned"],
            "collectibles": lambda s: s["collectibles_total"], "points": lambda s: sum(s["attributes"].values()),
            "owned": lambda s: len(s["owned"]), "big_challenges": lambda s: len(s["big_challenges"]),
            "medals": lambda s: sum(sum(p) for p in s["medals"]), "completion": lambda s: s.get("completion", 0)}
    return {k: f(b) - f(a) for k, f in pick.items() if f(b) != f(a)}


class CareerStore:
    """Round K4 (CTM3_TECH.md 6.1): the online careers in the records file (results.db; an in-memory one without
    --records): careers (one per account: the ten records, the ext, its commits' count, the hash, the summary, the
    epoch it was made in), career_commits (each change: the hashes before and after, its kind: new, interim (a
    segment's commit), segment (its end); a delta), career_blobs (each career's bytes by hash, zlib: what a descriptor
    names and a restore needs). One writer, this hub; a commit goes in only on the career's hash now. The records
    file's RECORDS_SCHEMA stays; these tables come with --ctm (meta career_schema; the schema bump when CTM ships).
    Round K18 (CTM3_TECH.md 6.1): one career per account: every stored career's ten records hold the same account part
    (career_rec.shared: the server and the shop job write it so, a file that does not is refused); schema 2 made the
    careers from before it so, once (one_career)."""

    VERSION = 2
    SCHEMA = """
    CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, value TEXT);
    CREATE TABLE IF NOT EXISTS careers (account_id INTEGER PRIMARY KEY, created_at REAL NOT NULL, epoch TEXT,
        format INTEGER NOT NULL, records BLOB NOT NULL, ext BLOB NOT NULL, seq INTEGER NOT NULL, hash TEXT NOT NULL,
        summary TEXT NOT NULL, updated_at REAL NOT NULL);
    CREATE TABLE IF NOT EXISTS career_commits (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INTEGER NOT NULL,
        seq INTEGER NOT NULL, run_key TEXT, kind TEXT NOT NULL, character INTEGER, hash_before TEXT,
        hash_after TEXT NOT NULL, delta TEXT, at REAL NOT NULL, UNIQUE (account_id, seq));
    CREATE TABLE IF NOT EXISTS career_blobs (hash TEXT PRIMARY KEY, bytes BLOB NOT NULL, kept_at REAL NOT NULL);
    CREATE TABLE IF NOT EXISTS career_progress (account_id INTEGER NOT NULL, board TEXT NOT NULL,
        value INTEGER NOT NULL, character INTEGER, reached_at REAL NOT NULL, PRIMARY KEY (account_id, board));
    """
    # round K8: career_progress, the progress boards' rows (CTM_PROGRESS: each account's value and when it got there,
    # written with every change of its career; CREATE IF NOT EXISTS: a K4-K7 file gains it on open; its character is
    # NULL since round K18: the value is the account's)

    def __init__(self, rec):
        import sqlite3
        if rec is not None and not getattr(rec, "readonly", False):
            self.db, self.mu, self.tx = rec.db, rec.mu, rec.tx
        else:
            self.db = sqlite3.connect(":memory:", check_same_thread=False, isolation_level=None)
            self.db.row_factory = sqlite3.Row
            self.mu = threading.Lock()
            self.tx = lambda: records.Records.tx(self)
        with self.mu:
            self.db.executescript(self.SCHEMA)
        self.one_career()
        with self.mu, self.tx():
            self.db.execute("INSERT OR REPLACE INTO meta VALUES ('career_schema', ?)", (str(self.VERSION),))
            # round K8: a career of a K4-K7 file without its progress rows gets them now (once: then every write)
            for r in self.db.execute("SELECT account_id, summary, updated_at FROM careers WHERE account_id NOT IN "
                                     "(SELECT account_id FROM career_progress)").fetchall():
                try:
                    self.progress_put(r["account_id"], r["summary"], r["updated_at"])
                except (ValueError, KeyError, TypeError):
                    pass

    def one_career(self):
        """Round K18: the store's open on a file of career_schema 1 (rounds K4-K17: each character its own career): each
        account's career made one (career_rec.join_riders: the best of its riders per field, the money added up; its
        last ridden character's last station), as a commit of kind 'migrate' (the career from before stays a stored
        version), the summaries in the new shape; logged per account. One transaction; nothing on a file of schema 2.
        Round K18b: each rider keeps the items its own golds won, and which medals those were (the ext's items_won).
        @return the careers joined"""
        CR, n = career_rec(), 0
        with self.mu:
            v = self.db.execute("SELECT value FROM meta WHERE key = 'career_schema'").fetchone()
            rows = self.db.execute("SELECT account_id FROM careers ORDER BY account_id").fetchall() \
                if v is not None and v[0] == "1" else []
        totals = self.meta("career_totals") if rows else None
        lines, now = [], time.time()
        with self.mu, self.tx():
            for (aid,) in rows:
                r = self.db.execute("SELECT * FROM careers WHERE account_id = ?", (aid,)).fetchone()
                last = self.db.execute("SELECT character FROM career_commits WHERE account_id = ? AND kind IN "
                                       "('interim', 'segment') ORDER BY seq DESC LIMIT 1", (aid,)).fetchone()
                recs, ext = CR.join_riders(r["records"], totals, last[0] if last else None), gear.ext_dict(r["ext"])
                if recs != r["records"] and "items_won" not in ext:     # round K18b: a rider's own golds gave its items
                    ext["items_won"] = CR.items_won_text(CR.golds_of(r["records"]))
                summ = json.dumps(CR.summary_of(recs, ext, totals), sort_keys=True, separators=(",", ":"))
                extb = "".join(f"{k} {v}\n" for k, v in sorted(ext.items())).encode("ascii")
                h, seq = CR.career_hash(recs, extb).hex(), r["seq"]
                if h != r["hash"]:
                    seq, n, a = seq + 1, n + 1, json.loads(summ)["account"]
                    self.db.execute("INSERT INTO career_commits (account_id, seq, run_key, kind, character, "
                                    "hash_before, hash_after, delta, at) VALUES (?, ?, NULL, 'migrate', NULL, ?, ?, "
                                    "NULL, ?)",
                                    (aid, seq, r["hash"], h, now))
                    self.keep_blob(h, recs + extb, now)
                    lines.append(f"career: account {aid}: its riders' careers made one: {r['hash'][:12]} -> {h[:12]}, "
                                 f"${a['money']}, {a['collectibles_total']} collectibles, {len(a['big_challenges'])} "
                                 f"Big Challenges, {sum(x['medal'] is not None for x in a['scores'])} medals")
                self.db.execute("UPDATE careers SET records = ?, ext = ?, seq = ?, hash = ?, summary = ? WHERE "
                                "account_id = ?", (recs, extb, seq, h, summ, aid))
                self.progress_put(aid, summ, now)
        for ln in lines:
            core.log(ln)
        if rows:
            core.log(f"career: one career per account (round K18): {n} of {len(rows)} career(s) joined")
        return n

    def meta(self, key):
        with self.mu:
            r = self.db.execute("SELECT value FROM meta WHERE key = ?", (key,)).fetchone()
        return json.loads(r[0]) if r else None

    def meta_del(self, key):
        with self.mu, self.tx():
            self.db.execute("DELETE FROM meta WHERE key = ?", (key,))

    def meta_keys(self, prefix):
        with self.mu:
            return [r[0] for r in self.db.execute("SELECT key FROM meta WHERE substr(key, 1, ?) = ? ORDER BY key",
                                                  (len(prefix), prefix))]

    def meta_set(self, key, value):
        with self.mu, self.tx():
            self.db.execute("INSERT OR REPLACE INTO meta VALUES (?, ?)", (key, json.dumps(value, sort_keys=True)))

    def row(self, account_id):
        with self.mu:
            r = self.db.execute("SELECT * FROM careers WHERE account_id = ?", (account_id,)).fetchone()
        return dict(r) if r else None

    def commits(self, account_id):
        with self.mu:
            return [dict(r) for r in self.db.execute("SELECT * FROM career_commits WHERE account_id = ? ORDER BY seq",
                                                     (account_id,))]

    def last_rider(self, account_id):
        """Round K15: the character the career last rode in a segment (the career page starts on it), or None."""
        with self.mu:
            r = self.db.execute("SELECT character FROM career_commits WHERE account_id = ? AND kind IN ('interim', "
                                "'segment') ORDER BY seq DESC LIMIT 1", (account_id,)).fetchone()
        return r[0] if r else None

    def blob(self, h):
        """The career of hash H as (records, ext bytes), or None."""
        import zlib
        with self.mu:
            r = self.db.execute("SELECT bytes FROM career_blobs WHERE hash = ?", (h,)).fetchone()
        if r is None:
            return None
        data = zlib.decompress(r[0])
        return data[:career_rec().CAREER], data[career_rec().CAREER:]

    def file(self, h):
        """The career file (kind 0) of hash H, what a segment's server reads (its careers/H.ssx3car); None: unknown."""
        b = self.blob(h)
        return career_rec().build(b[0], b[1]) if b else None

    def keep_blob(self, h, data, now):
        import zlib
        self.db.execute("INSERT OR IGNORE INTO career_blobs (hash, bytes, kept_at) VALUES (?, ?, ?)",
                        (h, zlib.compress(data, 6), now))

    def summary_json(self, records, ext):
        return json.dumps(career_rec().summary_of(records, ext, self.meta("career_totals")), sort_keys=True,
                          separators=(",", ":"))

    def progress_put(self, account_id, summ, now):
        """Round K8: ACCOUNT_ID's progress boards' rows from its career's summary SUMM (JSON text), under self.mu in
        the career's write transaction: a value that changed takes NOW as the time it was reached (the boards' tie
        order: the earlier first); the same value keeps its time; 0: no row."""
        tot = self.db.execute("SELECT value FROM meta WHERE key = 'career_totals'").fetchone()     # (self.mu held)
        vals = career_boards.ctm_progress_values(json.loads(summ), json.loads(tot[0]) if tot else None)
        for board, _, _ in career_boards.CTM_PROGRESS:
            v = vals.get(board, 0)
            old = self.db.execute("SELECT value FROM career_progress WHERE account_id = ? AND board = ?",
                                  (account_id, board)).fetchone()
            if v <= 0:
                if old is not None:
                    self.db.execute("DELETE FROM career_progress WHERE account_id = ? AND board = ?",
                                    (account_id, board))
            elif old is None:
                self.db.execute("INSERT INTO career_progress (account_id, board, value, character, reached_at) "
                                "VALUES (?, ?, ?, NULL, ?)", (account_id, board, v, now))
            elif old["value"] != v:
                self.db.execute("UPDATE career_progress SET value = ?, character = NULL, reached_at = ? WHERE "
                                "account_id = ? AND board = ?", (v, now, account_id, board))

    def create(self, account_id, data, epoch):
        """A new career for ACCOUNT_ID from career file DATA (the new career job's, kind 0). @return its row; the
        account's career stays when it has one (None)"""
        CR = career_rec()
        c = CR.parse(data)
        if c["kind"] != 0:
            raise ValueError(f"not a career (kind {c['kind']})")
        if not CR.shared(c["records"]):         # round K18
            raise ValueError("not one career for the account (its records differ in the account's part)")
        ext, h, now = data[CR.HEADER + CR.CAREER:], c["hash"].hex(), time.time()
        summ = self.summary_json(c["records"], c["ext"])
        with self.mu, self.tx():
            if self.db.execute("SELECT 1 FROM careers WHERE account_id = ?", (account_id,)).fetchone():
                return None
            self.db.execute("INSERT INTO careers (account_id, created_at, epoch, format, records, ext, seq, hash, "
                            "summary, updated_at) VALUES (?, ?, ?, ?, ?, ?, 0, ?, ?, ?)",
                            (account_id, now, epoch, CR.FORMAT, c["records"], ext, h, summ, now))
            self.db.execute("INSERT INTO career_commits (account_id, seq, run_key, kind, character, hash_before, "
                            "hash_after, delta, at) VALUES (?, 0, NULL, 'new', NULL, NULL, ?, NULL, ?)",
                            (account_id, h, now))
            self.keep_blob(h, c["records"] + ext, now)
            self.progress_put(account_id, summ, now)    # round K8
        achievement_store.source_changed("career", [account_id])    # round ACHUB (here, commit, commit_pair, shop)
        return self.row(account_id)

    def commit(self, account_id, seg, data):
        """Segment SEG's commit file DATA into ACCOUNT_ID's career: refused unless it parses (its hash holds), is a
        commit (kind 1 or 2) of SEG's slot and character, made from the career SEG started from (its base), newer than
        SEG's last, and the career is still at SEG's last stored hash (no other writer moved it). @return (dict: seq,
        kind, hash, delta; "") or (None, why)"""
        c, why = self.commit_check(seg, data)
        if c is None:
            return None, why
        with self.mu, self.tx():
            got = self.commit_apply(account_id, seg, c, data)
        if got[0] is not None:
            achievement_store.source_changed("career", [account_id])
        return got

    def commit_check(self, seg, data):
        """commit's checks of DATA against SEG that need no row (its parse, kind, base, slot, character, order).
        @return (the parsed file, "") or (None, why)"""
        CR = career_rec()
        try:
            c = CR.parse(data)
        except ValueError as e:
            return None, f"not a career file ({e})"
        if c["kind"] not in (1, 2):
            return None, f"not a commit (kind {c['kind']})"
        if c["base"].hex() != seg.start_hash:
            return None, f"made from career {c['base'].hex()[:12]}, the segment started from {seg.start_hash[:12]}"
        if c["slot"] != seg.slot or c["character"] != seg.character:
            return None, f"slot {c['slot']} character {c['character']}, the segment's {seg.slot} {seg.character}"
        if c["seq"] <= seg.last_seq:
            return None, f"commit {c['seq']}: not newer than the segment's {seg.last_seq}"
        if not CR.shared(c["records"]):         # round K18 (a server from before it)
            return None, "not one career for the account (its records differ in the account's part)"
        c["summ"] = self.summary_json(c["records"], c["ext"])     # (outside self.mu: it reads the meta)
        return c, ""

    def commit_apply(self, account_id, seg, c, data):
        """commit's write of checked file C (DATA) into ACCOUNT_ID's career, under self.mu in a transaction.
        @return as commit"""
        CR = career_rec()
        ext, h, now = data[CR.HEADER + CR.CAREER:], c["hash"].hex(), time.time()
        kind, summ = "segment" if c["kind"] == 2 else "interim", c["summ"]
        row = self.db.execute("SELECT seq, hash, summary FROM careers WHERE account_id = ?", (account_id,)).fetchone()
        if row is None:
            return None, "no career"
        if row["hash"] != seg.last_hash:
            return None, f"the career is at {row['hash'][:12]}, the segment's last {seg.last_hash[:12]}"
        delta = career_delta(json.loads(row["summary"]), json.loads(summ), seg.character)
        seq = row["seq"] + 1
        self.db.execute("INSERT INTO career_commits (account_id, seq, run_key, kind, character, hash_before, "
                        "hash_after, delta, at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
                        (account_id, seq, seg.run_key, kind, seg.character, row["hash"], h,
                         json.dumps(dict(delta, commit=c["seq"], tick=c["tick"]), sort_keys=True), now))
        if h != row["hash"]:
            self.keep_blob(h, c["records"] + ext, now)
            self.db.execute("UPDATE careers SET records = ?, ext = ?, seq = ?, hash = ?, summary = ?, updated_at = "
                            "? WHERE account_id = ?", (c["records"], ext, seq, h, summ, now, account_id))
            self.progress_put(account_id, summ, now)    # round K8
        else:
            self.db.execute("UPDATE careers SET seq = ?, updated_at = ? WHERE account_id = ?",
                            (seq, now, account_id))
        return {"seq": seq, "kind": kind, "hash": h, "delta": delta, "commit": c["seq"]}, ""

    class _Refused(Exception):
        pass

    def commit_pair(self, items):
        """Round K9: a co-op segment's commit of both careers, ITEMS = [(account_id, part, data)] (part: what commit
        checks for that career), in one transaction: both stored or neither (the first refusal's why). @return
        ([dict per item], "") or (None, why)"""
        checked = []
        for account_id, part, data in items:
            c, why = self.commit_check(part, data)
            if c is None:
                return None, f"slot {part.slot}: {why}"
            checked.append((account_id, part, c, data))
        got = []
        try:
            with self.mu, self.tx():
                for account_id, part, c, data in checked:
                    g, why = self.commit_apply(account_id, part, c, data)
                    if g is None:
                        raise CareerStore._Refused(f"slot {part.slot}: {why}")
                    got.append(g)
        except CareerStore._Refused as e:
            return None, str(e)
        achievement_store.source_changed("career", [x[0] for x in checked])
        return got, ""


    def shop(self, account_id, base, character, data, run_key):
        """Round K6: a shop job's result DATA (a career file of kind 3) into ACCOUNT_ID's career: refused unless it
        parses (its hash holds), is a shop result for CHARACTER made on BASE, and the career is still at BASE (no
        segment or other order moved it). @return (dict: seq, hash, delta; "") or (None, why)"""
        CR = career_rec()
        try:
            c = CR.parse(data)
        except ValueError as e:
            return None, f"not a career file ({e})"
        if c["kind"] != 3:
            return None, f"not a shop result (kind {c['kind']})"
        if c["base"].hex() != base or c["character"] != character:
            return None, f"made on {c['base'].hex()[:12]} for character {c['character']}, the order's {base[:12]} " \
                         f"{character}"
        if not CR.shared(c["records"]):         # round K18
            return None, "not one career for the account (its records differ in the account's part)"
        ext, h, now = data[CR.HEADER + CR.CAREER:], c["hash"].hex(), time.time()
        summ = self.summary_json(c["records"], c["ext"])
        with self.mu, self.tx():
            row = self.db.execute("SELECT seq, hash, summary FROM careers WHERE account_id = ?",
                                  (account_id,)).fetchone()
            if row is None:
                return None, "no career"
            if row["hash"] != base:
                return None, f"the career is at {row['hash'][:12]}, the order was made on {base[:12]}"
            delta = career_delta(json.loads(row["summary"]), json.loads(summ), character)
            seq = row["seq"] + 1
            self.db.execute("INSERT INTO career_commits (account_id, seq, run_key, kind, character, hash_before, "
                            "hash_after, delta, at) VALUES (?, ?, ?, 'shop', ?, ?, ?, ?, ?)",
                            (account_id, seq, run_key, character, row["hash"], h, json.dumps(delta, sort_keys=True),
                             now))
            self.keep_blob(h, c["records"] + ext, now)
            self.db.execute("UPDATE careers SET records = ?, ext = ?, seq = ?, hash = ?, summary = ?, updated_at = ? "
                            "WHERE account_id = ?", (c["records"], ext, seq, h, summ, now, account_id))
            self.progress_put(account_id, summ, now)    # round K8
        achievement_store.source_changed("career", [account_id])
        return {"seq": seq, "hash": h, "delta": delta}, ""
