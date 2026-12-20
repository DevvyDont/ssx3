#!/usr/bin/env python3
"""The release side of the SSX3+ launcher's update chain, tested (round L1c1; notes/launcher/RELEASE.md 9).

    python3 -I tools/pc/release_test.py                      the unit tests (no build): the manifest's canonical form,
                                                             the shared vectors, the seq rule and the ledger, the zips
    python3 -I tools/pc/release_test.py --launcher-zip ZIP [--first-install ZIP --build DIR]
                                                             clean_check's launcher pins: the zip passes; a planted
                                                             extra file, a changed pinned DLL, a missing member fail
    python3 -I tools/pc/release_test.py --e2e OUT ID         on a dry-run release folder OUT/ID (release.sh --launcher
                                                             --dry-run --out OUT): sign_release.sh under a scripted
                                                             terminal (one prompt), --finish, --reissue, sign, --finish

The end-to-end test makes throwaway keys in a private temporary folder (a release key and a backup key, each
passphrase-protected, and a stranger's key) and deletes them at the end; the passphrase is the test's own. It never
reads ~/.ssx3-release-key or launcher/keys.
"""
import argparse
import json
import os
import pty
import select
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import unittest
import zipfile
from pathlib import Path

HERE = Path(os.path.abspath(__file__)).parent
sys.path.insert(0, str(HERE))
import release_manifest as rm  # noqa: E402

FORK = HERE.parents[1]
VECTORS = FORK / "launcher/tests/vectors/release"


class Canonical(unittest.TestCase):
    def test_form(self):
        data = rm.canonical(rm.sample_manifest())
        self.assertTrue(data.startswith(b'{\n "channel": "alpha",\n "format": 2,\n "game": {\n  "converter"'))
        self.assertTrue(data.endswith(b'\n "seq": 7\n}\n'))
        self.assertEqual(rm.canonical(rm.check_manifest(data)), data)
        self.assertEqual((VECTORS / "ok_release.manifest.json").read_bytes(), data)

    def test_refused_forms(self):
        data = rm.canonical(rm.sample_manifest()).decode()
        for a, b in (('"seq": 7', '"seq":  7'), ('"seq": 7', '"seq": 7.0'), ('"seq": 7', '"seq": 1e1'),
                     ("\n}\n", "\n}"), ('"alpha"', '"\\u0061lpha"'), ("/news/", "\\/news\\/"),
                     ('"seq": 7', '"seq": 99999999999999999999'), ('"seq": 7', '"seq": 7, "seq": 7')):
            self.assertIn(a, data)
            with self.assertRaises(rm.Refused) as e:
                rm.check_manifest(data.replace(a, b, 1).encode())
            self.assertEqual(e.exception.code, "canonical", (a, b))

    def test_schema(self):
        m = rm.sample_manifest()
        # format 1: the single-file launchers' (to 1.1.2); 3: a later launcher's (round LT)
        for change, code in ((lambda m: m.update(format=1), "format"), (lambda m: m.update(format=3), "format"),
                             (lambda m: m.update(seq=0), "schema"),
                             (lambda m: m.update(channel="Alpha"), "schema"), (lambda m: m.update(extra=1), "schema"),
                             (lambda m: m["game"].update(id="../x"), "schema"),
                             (lambda m: m["game"].update(converter="4e6e217ebe42cc1f"), "schema"),
                             (lambda m: m["game"].update(notes="tab\there"), "schema"),
                             (lambda m: m["launcher"].update(min="9.0.0"), "schema"),
                             (lambda m: m["game"]["files"].update({"a\\b": {"size": 1, "sha256": "0" * 64}}), "path"),
                             (lambda m: m["game"]["files"].update({"x": {"size": 1 << 31, "sha256": "0" * 64}}),
                              "schema"),
                             (lambda m: m.update(moved_to={"origin": "http://x.test", "channel": "public"}),
                              "schema")):
            mm = json.loads(json.dumps(m))
            change(mm)
            with self.assertRaises(rm.Refused) as e:
                rm.check_manifest(rm.canonical(mm))
            self.assertEqual(e.exception.code, code, mm)
        with self.assertRaises(rm.Refused) as e:
            rm.check_manifest(rm.canonical(m), channel="public")
        self.assertEqual(e.exception.code, "channel")

    def test_paths(self):
        rm.check_paths(["ssx3.exe", "prompts/a.png", "Prompts/b.png", "COM10.txt"])
        for bad in (["../x"], ["/x"], ["C:x"], ["a:b"], ["a\\b"], ["a./b"], ["a /b"], ["nul"], ["lpt9.txt"],
                    ["a", "A"], ["a", "a/b"], ["a//b"], ["café"], ["x" * 241]):
            with self.assertRaises(rm.Refused, msg=bad):
                rm.check_paths(bad)


class Vectors(unittest.TestCase):
    def test_shared_vectors(self):
        self.assertEqual(rm.run_vectors(VECTORS), 0)

    def test_envelope(self):
        env = (VECTORS / "ok_release.txt").read_bytes()
        man, sig = rm.parse_envelope(env)
        self.assertEqual(rm.envelope(man, sig), env)
        self.assertEqual(man, (VECTORS / "ok_release.manifest.json").read_bytes())


class SeqAndLedger(unittest.TestCase):
    def test_seq(self):
        a, b = b"m7", b"m7 other"
        self.assertEqual(rm.check_seq(None, 7, a), "newer")
        self.assertEqual(rm.check_seq((7, a), 8, b), "newer")
        self.assertEqual(rm.check_seq((7, a), 7, a), "same")
        for seq, data in ((7, b), (6, a)):
            with self.assertRaises(rm.Refused) as e:
                rm.check_seq((7, a), seq, data)
            self.assertEqual(e.exception.code, "seq")

    def test_ledger(self):
        with tempfile.TemporaryDirectory() as t:
            led = Path(t) / "MANIFESTS"
            led.write_text("# header\n")
            self.assertEqual(rm.next_seq(led), 1)
            self.assertEqual(rm.next_seq(led, 5), 5)
            d1, d2 = "1" * 64, "2" * 64
            led.write_text(led.read_text() + f"3\talpha\t2026-12-20\t0.8.0-alpha+3f2a91c0\t1.0.0\t{d1}\trelease\n")
            self.assertEqual(rm.next_seq(led), 4)
            self.assertEqual(rm.ledger_check(led, "1.0.0", d1), "reused")
            self.assertEqual(rm.ledger_check(led, "1.0.1", d2), "new")
            with self.assertRaises(SystemExit):
                rm.ledger_check(led, "1.0.0", d2)            # R-15: other bytes under a released version
            r = subprocess.run([sys.executable, "-I", str(HERE / "release_manifest.py"), "ledger-add", str(led), "2",
                                "alpha", "0.8.0-alpha+3f2a91c0", "1.0.0", d1, "release"], capture_output=True)
            self.assertNotEqual(r.returncode, 0)              # a seq below the next is refused
            led.write_text(led.read_text() + "bad line\n")
            with self.assertRaises(SystemExit):
                rm.ledger_rows(led)


class Zips(unittest.TestCase):
    def setUp(self):
        self.t = tempfile.TemporaryDirectory()
        self.d = Path(self.t.name)

    def tearDown(self):
        self.t.cleanup()

    def _stage(self, top, files):
        for p, data in files.items():
            f = self.d / "stage" / top / p
            f.parent.mkdir(parents=True, exist_ok=True)
            f.write_bytes(data)

    def test_deterministic_and_members(self):
        self._stage("ssx3-game-0.8.0-alpha+3f2a91c0", {"ssx3.exe": b"exe", "prompts/a.png": b"png",
                                                        "release.txt": b"r"})
        rm.zip_dir(self.d / "stage", self.d / "a.zip")
        time.sleep(1.1)
        rm.zip_dir(self.d / "stage", self.d / "b.zip")
        self.assertEqual((self.d / "a.zip").read_bytes(), (self.d / "b.zip").read_bytes())
        top, files = rm.zip_members(self.d / "a.zip")
        self.assertEqual(top, "ssx3-game-0.8.0-alpha+3f2a91c0")
        self.assertEqual(sorted(files), ["prompts/a.png", "release.txt", "ssx3.exe"])
        with zipfile.ZipFile(self.d / "a.zip") as z:
            self.assertEqual([m.filename.split("/", 1)[1] for m in z.infolist()],
                             ["prompts/a.png", "release.txt", "ssx3.exe"])
            self.assertTrue(all(m.date_time == rm.ZIP_TIME for m in z.infolist()))

    def test_refused_members(self):
        for name, entries in (("dir", [("t/d/", b"")]), ("two", [("t/a", b"1"), ("u/b", b"2")]),
                              ("flat", [("a", b"1")])):
            with zipfile.ZipFile(self.d / f"{name}.zip", "w") as z:
                for n, data in entries:
                    z.writestr(n, data)
            with self.assertRaises(SystemExit, msg=name):
                rm.zip_members(self.d / f"{name}.zip")
        with zipfile.ZipFile(self.d / "link.zip", "w") as z:
            info = zipfile.ZipInfo("t/link")
            info.external_attr = 0o120777 << 16
            z.writestr(info, b"target")
        with self.assertRaises(SystemExit):
            rm.zip_members(self.d / "link.zip")

    def test_manifest_and_first_install(self):
        gid, lv = "0.8.0-alpha+3f2a91c0", "1.0.0"
        rm.write_zip([(f"ssx3-game-{gid}/ssx3.exe", b"exe"), (f"ssx3-game-{gid}/release.txt", b"r")],
                     self.d / f"ssx3-game-{gid}.zip")
        rm.write_zip([(f"ssx3-launcher-{lv}/SSX3Plus.exe", b"launcher"),
                      (f"ssx3-launcher-{lv}/launcher/licenses/README.txt", b"l")], self.d / f"ssx3-launcher-{lv}.zip")
        a = argparse.Namespace(game_zip=self.d / f"ssx3-game-{gid}.zip", launcher_zip=self.d / f"ssx3-launcher-{lv}.zip",
                               game_id=gid, launcher_version=lv, launcher_min=None, label="ALPHA 0.8.0 (3f2a91c0)",
                               converter=rm.SAMPLE_CONVERTER, channel="alpha", seq=3, notes=None, notes_url=None,
                               issued="2026-12-20T14:00:00Z")
        m = rm.make_manifest(a)
        self.assertEqual(m["game"]["files"]["ssx3.exe"], {"sha256": rm.sha256_of(b"exe"), "size": 3})
        self.assertEqual(m["launcher"]["min"], lv)
        self.assertEqual(rm.check_zips(m, self.d), [])
        env = rm.envelope(rm.canonical(m), b"\x30\x00")          # the form only: not verified here
        rm.first_install(self.d / "fi.zip", env, a.game_zip, a.launcher_zip, b"readme")
        top, files = rm.zip_members(self.d / "fi.zip")
        self.assertEqual(top, f"ssx3-{gid}")
        self.assertEqual(sorted(files), ["README.txt", "SSX3Plus.exe", f"game/{gid}/release.txt",
                                         f"game/{gid}/ssx3.exe", "launcher/licenses/README.txt",
                                         "launcher/manifest.txt"])
        self.assertEqual(files["launcher/manifest.txt"][2], env)
        rm.write_zip([(f"ssx3-game-{gid}/ssx3.exe", b"EXE"), (f"ssx3-game-{gid}/release.txt", b"r")],
                     self.d / f"ssx3-game-{gid}.zip")
        self.assertEqual(len(rm.check_zips(m, self.d)), 1)        # a changed zip no longer matches


# ---- clean_check's launcher pins --------------------------------------------------------------------------------

def clean_check(zips, build=None):
    cmd = [sys.executable, str(HERE / "clean_check.py")] + (["--build", str(build), "--exe",
                                                               str(build / "ssx3_host.exe")] if build else [])
    for z in zips:
        cmd += ["--zip", str(z)]
    r = subprocess.run(cmd, capture_output=True, text=True)
    return r.returncode, r.stdout.strip().splitlines()[-1] if r.stdout.strip() else r.stderr.strip()


def rewrite(src, dst, change):
    """DST: SRC's members through CHANGE([(name, bytes)]) -> [(name, bytes)]."""
    with zipfile.ZipFile(src) as z:
        entries = [(m.filename, z.read(m)) for m in z.infolist()]
    rm.write_zip(change(entries), dst)


def pins(launcher_zip: Path, first_install: Path | None, build: Path | None) -> int:
    bad = 0
    with tempfile.TemporaryDirectory(prefix="ssx3-pins-") as t:
        t = Path(t)
        top = rm.zip_members(launcher_zip)[0]
        cases = [("the launcher zip as built", launcher_zip, 0)]
        extra = t / launcher_zip.name
        rewrite(launcher_zip, extra, lambda e: e + [(f"{top}/extra.dll", b"MZ planted")])
        cases.append(("a planted extra file", extra, 1))
        lic = t / ("lic-" + launcher_zip.name)
        rewrite(launcher_zip, lic, lambda e: e + [(f"{top}/launcher/licenses/extra.txt", b"a planted text")])
        cases.append(("a planted extra licence text", lic, 1))
        pin = t / ("pin-" + launcher_zip.name)
        rewrite(launcher_zip, pin, lambda e: [(n, d[:-1] + bytes([d[-1] ^ 1]) if n.endswith("/libSkiaSharp.dll")
                                               else d) for n, d in e])
        cases.append(("libSkiaSharp.dll with one byte changed", pin, 1))
        miss = t / ("miss-" + launcher_zip.name)
        rewrite(launcher_zip, miss, lambda e: [(n, d) for n, d in e if not n.endswith("/ANGLE_BSD.txt")])
        cases.append(("ANGLE_BSD.txt missing", miss, 1))
        runs = [(what, [z], None, want) for what, z, want in cases]
        if first_install:
            ftop = rm.zip_members(first_install)[0]
            fx = t / first_install.name
            rewrite(first_install, fx, lambda e: e + [(f"{ftop}/notes.txt", b"planted at the root")])
            runs += [("the first-install zip as built", [first_install], build, 0),
                     ("the first-install zip with a planted root file", [fx], build, 1)]
        for what, zs, b, want in runs:
            rc, last = clean_check(zs, b)
            ok = (rc == 0) == (want == 0)
            bad += not ok
            print(f"  {'ok  ' if ok else 'FAIL'} {what}: clean_check exit {rc} ({last})")
    return bad


# ---- end to end: sign (a scripted terminal), finish, reissue -------------------------------------------------------

PASS = b"a test passphrase, thrown away"


def run_pty(cmd, passphrase: bytes | None, env, timeout=300):
    """Runs CMD in a new pseudo-terminal, answering each passphrase prompt -> (exit code, output, prompts)."""
    pid, fd = pty.fork()
    if pid == 0:
        os.execvpe(cmd[0], cmd, env)
    out, prompts, end = b"", 0, time.time() + timeout
    while time.time() < end:
        r, _, _ = select.select([fd], [], [], 1)
        if not r:
            continue
        try:
            chunk = os.read(fd, 4096)
        except OSError:
            break
        if not chunk:
            break
        out += chunk
        if out.lower().count(b"pass phrase") > prompts:
            prompts += 1
            os.write(fd, (passphrase if passphrase is not None else b"") + b"\n")
    else:
        os.kill(pid, signal.SIGKILL)
    _, status = os.waitpid(pid, 0)
    os.close(fd)
    return os.waitstatus_to_exitcode(status), out.decode(errors="replace"), prompts


def genkey(path: Path, passphrase: bytes | None):
    cmd = ["openssl", "genpkey", "-algorithm", "EC", "-pkeyopt", "ec_paramgen_curve:P-256", "-out", str(path)]
    if passphrase:
        cmd += ["-aes256", "-pass", "fd:0"]
    subprocess.run(cmd, input=passphrase, check=True, capture_output=True)
    os.chmod(path, 0o600)


def pubkey(key: Path, out: Path, passphrase: bytes | None):
    cmd = ["openssl", "pkey", "-in", str(key), "-pubout", "-out", str(out)] + (["-passin", "fd:0"] if passphrase else [])
    subprocess.run(cmd, input=passphrase, check=True, capture_output=True)


def e2e(out: Path, rid: str) -> int:
    R = out / rid
    bad = 0

    def expect(cond, what):
        nonlocal bad
        bad += not cond
        print(f"  {'ok  ' if cond else 'FAIL'} {what}")
    env = dict(os.environ)
    sign = [str(HERE / "sign_release.sh"), rid, "--out", str(out)]
    rel = ["bash", str(HERE / "release.sh")]
    keydir = Path(tempfile.mkdtemp(prefix="ssx3-testkeys-"))
    os.chmod(keydir, 0o700)
    try:
        k_rel, k_bak, k_other, k_plain = (keydir / n for n in ("release.pem", "backup.pem", "other.pem", "plain.pem"))
        genkey(k_rel, PASS)
        genkey(k_bak, PASS + b" (backup)")
        genkey(k_other, PASS)
        genkey(k_plain, None)
        pubs = keydir / "pub"
        pubs.mkdir()
        pubkey(k_rel, pubs / "release.pub.pem", PASS)
        pubkey(k_bak, pubs / "backup.pub.pem", PASS + b" (backup)")
        keys = ["--keys", str(pubs)]
        q1 = sorted(R.glob("seq-*"), key=lambda p: int(p.name[4:]))[-1]
        m1 = rm.check_manifest((q1 / "manifest.json").read_bytes())

        # refusals first: no terminal, an unprotected key, the wrong passphrase, a stranger's key
        r = subprocess.run(sign + ["--key", str(k_rel)] + keys, stdin=subprocess.DEVNULL, capture_output=True,
                           env=env)
        expect(r.returncode != 0 and b"own terminal" in r.stderr, "sign_release.sh without a terminal: refused")
        rc, o, n = run_pty(sign + ["--key", str(k_plain)] + keys, PASS, env)
        expect(rc != 0 and n == 0 and "passphrase-protected" in o, "an unprotected key: refused before any prompt")
        rc, o, n = run_pty(sign + ["--key", str(k_rel)] + keys, b"not the passphrase", env)
        expect(rc != 0 and n == 1 and not (q1 / "manifest.sig").exists(), "the wrong passphrase: no signature")
        rc, o, n = run_pty(sign + ["--key", str(k_other)] + keys, PASS, env)
        expect(rc != 0 and n == 1 and "does not verify" in o and not (q1 / "manifest.sig").exists(),
               "a stranger's key: signed, refused by the public keys, no signature kept")

        # the user's one command, one prompt
        t0 = time.time()
        rc, o, n = run_pty(sign + ["--key", str(k_rel)] + keys, PASS, env)
        expect(rc == 0 and n == 1 and (q1 / "manifest.sig").is_file() and "Signed with the release key" in o,
               f"sign_release.sh: exit {rc}, {n} passphrase prompt, {time.time() - t0:.1f} s")
        expect(f"seq {m1['seq']}" in o and m1["game"]["zip"]["sha256"] in o, "it showed the seq and the zip's hash")
        rc, o, n = run_pty(sign + ["--key", str(k_rel)] + keys, PASS, env)
        expect(rc != 0 and n == 0 and "no unsigned manifest" in o, "a second signing of the same seq: refused")

        # --finish
        r = subprocess.run(rel + ["--finish", rid, "--out", str(out)] + keys, capture_output=True, text=True, env=env)
        expect(r.returncode == 0, f"release.sh --finish: exit {r.returncode} {r.stderr.strip()[-300:]}")
        d1 = q1 / "downloads"
        want = sorted([f"ssx3-{rid}.zip", m1["game"]["zip"]["name"], m1["launcher"]["zip"]["name"]])
        got = sorted(p.name for p in d1.iterdir()) if d1.is_dir() else []
        expect(got == sorted(want + [w + ".sha256" for w in want] + ["README.txt", "manifest.txt"]),
               f"the box's folder: {', '.join(got)}")
        trusted = [("release", pubs / "release.pub.pem"), ("backup", pubs / "backup.pub.pem")]
        env1 = (d1 / "manifest.txt").read_bytes()
        mm, data1, who = rm.open_envelope(env1, trusted, "alpha")
        expect(who == "release" and data1 == (q1 / "manifest.json").read_bytes(), "the envelope opens: the release key")
        top, files = rm.zip_members(d1 / f"ssx3-{rid}.zip")
        gid = mm["game"]["id"]
        expect(files["launcher/manifest.txt"][2] == env1, "the first-install zip carries the envelope")
        game = {p[len(f"game/{gid}/"):]: v for p, v in files.items() if p.startswith(f"game/{gid}/")}
        root = {p: v for p, v in files.items() if not p.startswith("game/")}
        expect(rm.file_map(game) == mm["game"]["files"], f"its game/{gid}/: the manifest's {len(game)} files")
        expect(rm.file_map({p: v for p, v in root.items() if p not in ("launcher/manifest.txt", "README.txt")})
               == mm["launcher"]["files"], f"its root: the launcher's {len(mm['launcher']['files'])} files, "
               "launcher/manifest.txt and README.txt")
        for z in want:
            line = (d1 / f"{z}.sha256").read_text().split()
            expect(line == [rm.sha256_of((d1 / z).read_bytes()), z], f"{z}.sha256")

        # --reissue (a rollback): a new seq for the same zips, signed and finished as a release
        r = subprocess.run(rel + ["--reissue", rid, "--out", str(out), "--dry-run"], capture_output=True, text=True,
                           env=env)
        expect(r.returncode == 0, f"release.sh --reissue --dry-run: exit {r.returncode} {r.stderr.strip()[-300:]}")
        q2 = R / f"seq-{m1['seq'] + 1}"
        m2 = rm.check_manifest((q2 / "manifest.json").read_bytes()) if (q2 / "manifest.json").is_file() else {}
        expect(m2.get("seq") == m1["seq"] + 1 and m2.get("game") == m1["game"] and m2.get("launcher") == m1["launcher"],
               f"the re-issue: seq {m2.get('seq')}, the same game and launcher parts")
        rc, o, n = run_pty(sign + ["--key", str(k_rel)] + keys, PASS, env)
        expect(rc == 0 and n == 1 and (q2 / "manifest.sig").is_file(), "the re-issue signed: one prompt")
        r = subprocess.run(rel + ["--finish", rid, "--out", str(out)] + keys, capture_output=True, text=True, env=env)
        expect(r.returncode == 0 and (q2 / "downloads/manifest.txt").is_file(), "the re-issue finished")
        env2 = (q2 / "downloads/manifest.txt").read_bytes()
        m2v, data2, _ = rm.open_envelope(env2, trusted, "alpha")
        expect(rm.check_seq((m1["seq"], data1), m2v["seq"], data2) == "newer",
               "a launcher that took the release takes the re-issue (newer)")
        try:
            rm.check_seq((m2v["seq"], data2), m1["seq"], data1)
            expect(False, "the old envelope after the re-issue: refused")
        except rm.Refused as e:
            expect(e.code == "seq", "the old envelope after the re-issue: refused (seq)")
        expect(rm.zip_members(q2 / "downloads" / f"ssx3-{rid}.zip")[1]["launcher/manifest.txt"][2] == env2,
               "the re-issue's first-install zip carries its own envelope (its floor is the new seq)")

        # the backup key signs a recovery release: the envelope says so
        q3 = R / f"seq-{m1['seq'] + 2}"
        q3.mkdir()
        (q3 / "manifest.json").write_bytes(rm.canonical(dict(m2v, seq=m1["seq"] + 2)))
        rc, o, n = run_pty(sign + ["--key", str(k_bak)] + keys, PASS + b" (backup)", env)
        expect(rc == 0 and n == 1 and "the backup key" in o, "the backup key signs: one prompt, named as the backup")
        r = subprocess.run(rel + ["--finish", rid, "--out", str(out)] + keys, capture_output=True, text=True, env=env)
        expect(r.returncode == 0 and "recovery release" in r.stdout, "--finish names a recovery release")
        expect(rm.open_envelope((q3 / "downloads/manifest.txt").read_bytes(), trusted, "alpha")[2] == "backup",
               "its envelope opens with the backup key")
        shutil.rmtree(q3)
    finally:
        shutil.rmtree(keydir)
        print(f"  the throwaway keys deleted ({not keydir.exists()})")
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--launcher-zip", type=Path)
    ap.add_argument("--first-install", type=Path)
    ap.add_argument("--build", type=Path)
    ap.add_argument("--e2e", nargs=2, metavar=("OUT", "ID"))
    a = ap.parse_args()
    if a.launcher_zip:
        bad = pins(a.launcher_zip, a.first_install, a.build)
        print(f"pins: {'OK' if not bad else f'{bad} FAILED'}")
        sys.exit(1 if bad else 0)
    if a.e2e:
        bad = e2e(Path(a.e2e[0]).resolve(), a.e2e[1])
        print(f"e2e: {'OK' if not bad else f'{bad} FAILED'}")
        sys.exit(1 if bad else 0)
    unittest.main(argv=[sys.argv[0], "-v"])


if __name__ == "__main__":
    main()
