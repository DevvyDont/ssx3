#!/usr/bin/env python3
"""The SSX3+ launcher's signed release manifest, its envelope, the release number and the release zips (round L1c1;
notes/launcher/DESIGN.md 2.2, 2.3, 2.9; notes/launcher/RELEASE.md). release.sh, sign_release.sh and the tests run it;
the launcher's C# twin is launcher/src/SSX3Plus.Core/ReleaseManifest.cs, and both pass the shared vectors in
launcher/tests/vectors/release/.

    release_manifest.py zip STAGE OUT                     a zip of STAGE's one top folder: members sorted, fixed time
    release_manifest.py launcher-zip PUBLISH VERSION OUT  the launcher's update zip from launcher/build.sh publish's
                                                          folder (round LT: SSX3Plus.exe and launcher/bin/), exactly
                                                          launcher/release_files.txt's members
    release_manifest.py write OUT --seq N --channel C --game-zip Z --game-id ID --label L --converter V
                        --launcher-zip Z --launcher-version V [--launcher-min V] [--notes FILE] [--notes-url URL]
                        [--issued T]                     the unsigned manifest (canonical JSON), from the two zips
    release_manifest.py reissue OLD OUT --seq N [--notes FILE] [--issued T]   OLD's release with a new seq
    release_manifest.py check MANIFEST [--zips DIR]       the schema, the canonical form, the paths; the zips in DIR
                                                          against it (size, sha256, members)
    release_manifest.py summary MANIFEST                  what sign_release.sh shows before the passphrase
    release_manifest.py verify MANIFEST SIG --keys DIR    prints the key that signed it (release or backup)
    release_manifest.py envelope MANIFEST SIG OUT         the envelope: the manifest's bytes and the signature
    release_manifest.py open ENVELOPE --keys DIR [--channel C]   parse, verify, check; prints a summary
    release_manifest.py first-install OUT --envelope E --game-zip Z --launcher-zip Z --readme R
                                                          the first-install zip (DESIGN.md 2.3)
    release_manifest.py next-seq LEDGER [--min N]         the next release number (tools/pc/MANIFESTS)
    release_manifest.py ledger-check LEDGER VERSION DIGEST   a launcher version is released with one set of bytes
    release_manifest.py ledger-add LEDGER SEQ CHANNEL GAME_ID VERSION DIGEST WHAT
    release_manifest.py digest MANIFEST                   the launcher files' digest (the ledger's column)
    release_manifest.py release-txt OUT ID LABEL CONVERTER   game\\<id>\\release.txt (launcher Core's ReleaseInfo)
    release_manifest.py vectors DIR --key-a K --key-b K --key-c K   the shared test vectors (throwaway keys only)
    release_manifest.py keys-check DIR                    round L1f: DIR's release.pub.pem and backup.pub.pem are two
                                                          different P-256 public keys; prints their fingerprints
    release_manifest.py exe-metadata DLL|DIR|ZIP          round L1f: the launcher's compiled-in keys kind
                                                          (release | test) and origin (SSX3PlusKeys, SSX3PlusOrigin);
                                                          round LT: from launcher/bin/SSX3Plus.dll (of a publish
                                                          folder or a launcher zip)

The manifest (DESIGN.md 2.2) is JSON in one canonical form: UTF-8, objects with their keys sorted and unique, one
space of indent per level (Python's json.dumps(sort_keys=True, indent=1)), a final newline; strings printable ASCII
plus newline; numbers non-negative integers. Anything else is refused even when signed: two JSON readers can't then
disagree on what was signed (a duplicate key, a number's spelling).

The envelope (R-8) is three LF-terminated lines: `ssx3plus-envelope 1`, `signature <base64 of the DER ECDSA P-256
signature over SHA-256 of the manifest's bytes>`, `manifest <base64 of the manifest's bytes>`; strict base64 with
padding. Signatures are made and checked with openssl (`dgst -sha256 -sign` / `-verify`), the passphrase read by
openssl from the terminal only (sign_release.sh).
"""
import argparse
import base64
import datetime
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

# The manifest's format, and the only one the readers take. 2 since round LT (notes/launcher/DESIGN.md 2.2): the
# launcher's files are a folder publish (SSX3Plus.exe at the root, launcher/bin/); the single-file launchers
# (1.0.0-1.1.2) read only format 1 and refuse a format-2 manifest before downloading anything.
FORMAT = 2
ZIP_TIME = (2026, 1, 1, 0, 0, 0)        # release.sh's fixed member time since round CL3
ENVELOPE_MAGIC = b"ssx3plus-envelope 1"
MAX_MANIFEST = 4 << 20                  # bytes
MAX_ENVELOPE = 8 << 20
MAX_FILES = 10_000
MAX_FILE = 1 << 30                      # one file
MAX_TOTAL = 4 << 30                     # all the files of a part; also a zip
MAX_NOTES = 4000
MAX_PATH = 240

GAME_ID = re.compile(r"^[0-9A-Za-z](?:[0-9A-Za-z.+\-]{0,62}[0-9A-Za-z])?$")      # Core Names.IsGameId
VERSION = re.compile(r"^(?:0|[1-9][0-9]{0,3})\.(?:0|[1-9][0-9]{0,3})\.(?:0|[1-9][0-9]{0,3})$")
CHANNEL = re.compile(r"^[a-z][a-z0-9\-]{0,31}$")
CONVERTER = re.compile(r"^[0-9a-f]{64}$")        # convert_pack.py --version: BLAKE2b-256
SHA256 = re.compile(r"^[0-9a-f]{64}$")
ISSUED = re.compile(r"^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z$")
ORIGIN = re.compile(r"^https://[a-z0-9](?:[a-z0-9.\-]{0,251}[a-z0-9])?(?::[0-9]{1,5})?$")
URL = re.compile(r"^https://[a-z0-9](?:[a-z0-9.\-]{0,251}[a-z0-9])?(?::[0-9]{1,5})?(?:/[!#-~]*)?$")
B64 = re.compile(rb"^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$")
DEVICES = {"CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$"} | {f"{p}{d}" for p in ("COM", "LPT") for d in "0123456789"}
PATH_BAD = set('\\:*?"<>|')


class Refused(Exception):
    """A manifest or envelope refused; .code is one of the shared vectors' codes: envelope, signature, canonical,
    schema, format, channel, path, seq."""

    def __init__(self, code: str, why: str):
        super().__init__(f"{code}: {why}")
        self.code, self.why = code, why


# ---- the canonical form ------------------------------------------------------------------------------------------

def canonical(obj) -> bytes:
    """The manifest's one byte form (the C# twin writes the same: ReleaseManifest.Canonical)."""
    return (json.dumps(obj, sort_keys=True, indent=1, ensure_ascii=True, allow_nan=False) + "\n").encode("ascii")


def _text_ok(s: str, newline=False) -> bool:
    return all(" " <= c <= "~" or (newline and c == "\n") for c in s)


def check_path(p: str) -> None:
    """R-9: a member path the launcher may write under its folder."""
    if not isinstance(p, str) or not 0 < len(p) <= MAX_PATH or not _text_ok(p):
        raise Refused("path", f"{p!r}: not 1 to {MAX_PATH} printable ASCII characters")
    for seg in p.split("/"):
        if seg in ("", ".", ".."):
            raise Refused("path", f"{p!r}: an empty, '.' or '..' part (absolute, or leaving the folder)")
        if PATH_BAD & set(seg):
            raise Refused("path", f"{p!r}: a character Windows refuses or reads specially (\\ : * ? \" < > |)")
        if seg[-1] in ". ":
            raise Refused("path", f"{p!r}: a part ending in a dot or a space (Windows drops them)")
        if seg.split(".")[0].upper() in DEVICES:
            raise Refused("path", f"{p!r}: a Windows device name")


def check_paths(paths) -> None:
    """Each path's rules, and no two equal ignoring case, nor a file where another needs a folder (NTFS)."""
    seen, dirs = {}, set()
    for p in paths:
        check_path(p)
        k = p.lower()
        if k in seen:
            raise Refused("path", f"{p!r} and {seen[k]!r} are one file on Windows (case)")
        seen[k] = p
        parts = k.split("/")
        dirs.update("/".join(parts[:i]) for i in range(1, len(parts)))
    clash = sorted(dirs & set(seen))
    if clash:
        raise Refused("path", f"{seen[clash[0]]!r} is a file and a folder")


def _obj(v, keys, where):
    if not isinstance(v, dict):
        raise Refused("schema", f"{where}: not an object")
    if set(v) != set(keys):
        raise Refused("schema", f"{where}: keys {sorted(v)}, not {sorted(keys)}")
    return v


def _int(v, lo, hi, where):
    if type(v) is not int or not lo <= v <= hi:
        raise Refused("schema", f"{where}: not an integer from {lo} to {hi}")
    return v


def _str(v, rx, where):
    if not isinstance(v, str) or not rx.fullmatch(v):
        raise Refused("schema", f"{where}: {v!r} is not {rx.pattern}")
    return v


def _files(v, where):
    if not isinstance(v, dict) or not 0 < len(v) <= MAX_FILES:
        raise Refused("schema", f"{where}: not an object of 1 to {MAX_FILES} files")
    check_paths(v)
    total = 0
    for p, e in v.items():
        e = _obj(e, ("sha256", "size"), f"{where}[{p}]")
        total += _int(e["size"], 0, MAX_FILE, f"{where}[{p}].size")
        _str(e["sha256"], SHA256, f"{where}[{p}].sha256")
    if total > MAX_TOTAL:
        raise Refused("schema", f"{where}: {total} bytes in all, more than {MAX_TOTAL}")


def _zipref(v, name, where):
    v = _obj(v, ("name", "sha256", "size"), where)
    if v["name"] != name:
        raise Refused("schema", f"{where}.name: {v['name']!r}, not {name!r}")
    _int(v["size"], 1, MAX_TOTAL, f"{where}.size")
    _str(v["sha256"], SHA256, f"{where}.sha256")


def _vkey(v):
    return tuple(int(x) for x in v.split("."))


def is_game_id(s) -> bool:
    return (isinstance(s, str) and bool(GAME_ID.fullmatch(s)) and ".." not in s
            and s.split(".")[0].upper() not in DEVICES)


def _pairs(pairs):
    d = {}
    for k, v in pairs:
        if k in d:
            raise ValueError(f"the key {k!r} twice")
        d[k] = v
    return d


def _int64(s):
    v = int(s)
    if not -(1 << 63) <= v < 1 << 63:
        raise ValueError(f"{s} is outside 64 bits")
    return v


def _no_number(s):
    raise ValueError(f"the number {s}")


def check_manifest(data: bytes, channel: str | None = None) -> dict:
    """The manifest's bytes -> its object; Refused unless the bytes are a canonical, valid format-1 manifest (and of
    CHANNEL when given). The order of the checks is the launcher's (ReleaseManifest.Parse)."""
    if len(data) > MAX_MANIFEST:
        raise Refused("schema", f"{len(data)} bytes, more than {MAX_MANIFEST}")
    try:
        m = json.loads(data.decode("ascii"), object_pairs_hook=_pairs, parse_int=_int64, parse_float=_no_number,
                       parse_constant=_no_number)
    except (UnicodeDecodeError, ValueError) as e:
        raise Refused("canonical", f"not JSON in ASCII, or a repeated key or a number that is not an integer ({e})")
    if not isinstance(m, dict) or "format" not in m:
        raise Refused("schema", "no format")
    if m["format"] != FORMAT or type(m["format"]) is not int:
        raise Refused("format", f"format {m['format']!r}, not {FORMAT}")
    try:
        if canonical(m) != data:
            raise Refused("canonical", "not the canonical form (key order, spacing, escapes or a repeated key)")
    except (TypeError, ValueError) as e:
        raise Refused("canonical", str(e))
    _obj(m, ("channel", "format", "game", "issued", "launcher", "moved_to", "seq"), "manifest")
    _str(m["channel"], CHANNEL, "channel")
    _int(m["seq"], 1, 10**18 - 1, "seq")
    _str(m["issued"], ISSUED, "issued")
    g = _obj(m["game"], ("converter", "files", "id", "label", "notes", "notes_url", "zip"), "game")
    if not is_game_id(g["id"]):
        raise Refused("schema", f"game.id {g['id']!r} is not a build id")
    if not isinstance(g["label"], str) or not 0 < len(g["label"]) <= 64 or not _text_ok(g["label"]):
        raise Refused("schema", "game.label: not 1 to 64 printable ASCII characters")
    _str(g["converter"], CONVERTER, "game.converter")
    if not isinstance(g["notes"], str) or len(g["notes"]) > MAX_NOTES or not _text_ok(g["notes"], newline=True):
        raise Refused("schema", f"game.notes: not up to {MAX_NOTES} printable ASCII characters and newlines")
    if g["notes_url"] is not None:
        _str(g["notes_url"], URL, "game.notes_url")
    _zipref(g["zip"], f"ssx3-game-{g['id']}.zip", "game.zip")
    _files(g["files"], "game.files")
    lp = _obj(m["launcher"], ("files", "min", "version", "zip"), "launcher")
    _str(lp["version"], VERSION, "launcher.version")
    _str(lp["min"], VERSION, "launcher.min")
    if _vkey(lp["min"]) > _vkey(lp["version"]):
        raise Refused("schema", f"launcher.min {lp['min']} is above launcher.version {lp['version']}")
    _zipref(lp["zip"], f"ssx3-launcher-{lp['version']}.zip", "launcher.zip")
    _files(lp["files"], "launcher.files")
    if m["moved_to"] is not None:
        mv = _obj(m["moved_to"], ("channel", "origin"), "moved_to")
        _str(mv["origin"], ORIGIN, "moved_to.origin")
        _str(mv["channel"], CHANNEL, "moved_to.channel")
    if channel is not None and m["channel"] != channel:
        raise Refused("channel", f"a {m['channel']!r} manifest, not {channel!r}")
    return m


# ---- the envelope ------------------------------------------------------------------------------------------------

def b64(data: bytes) -> bytes:
    return base64.b64encode(data)


def unb64(text: bytes, what: str) -> bytes:
    if not B64.fullmatch(text):
        raise Refused("envelope", f"{what}: not strict base64")
    raw = base64.b64decode(text, validate=True)
    if base64.b64encode(raw) != text:
        raise Refused("envelope", f"{what}: not canonical base64 (padding bits)")
    return raw


def envelope(manifest: bytes, sig: bytes) -> bytes:
    if not sig:
        raise ValueError("an empty signature")
    return ENVELOPE_MAGIC + b"\nsignature " + b64(sig) + b"\nmanifest " + b64(manifest) + b"\n"


def parse_envelope(data: bytes) -> tuple[bytes, bytes]:
    """-> (the manifest's bytes, the signature). Strict: exactly the three lines."""
    if len(data) > MAX_ENVELOPE:
        raise Refused("envelope", f"{len(data)} bytes, more than {MAX_ENVELOPE}")
    lines = data.split(b"\n")
    if len(lines) != 4 or lines[3] != b"" or lines[0] != ENVELOPE_MAGIC:
        raise Refused("envelope", "not three lines starting with 'ssx3plus-envelope 1'")
    if not lines[1].startswith(b"signature ") or not lines[2].startswith(b"manifest "):
        raise Refused("envelope", "the lines are not 'signature ...' then 'manifest ...'")
    sig = unb64(lines[1][len(b"signature "):], "signature")
    man = unb64(lines[2][len(b"manifest "):], "manifest")
    if not sig or not man:
        raise Refused("envelope", "an empty signature or manifest")
    return man, sig


# ---- keys and signatures (openssl) ---------------------------------------------------------------------------------

def load_keys(d: Path) -> list[tuple[str, Path]]:
    """DIR's public keys: release.pub.pem (signs every manifest) and backup.pub.pem (a recovery launcher only)."""
    keys = [(n, d / f"{n}.pub.pem") for n in ("release", "backup") if (d / f"{n}.pub.pem").is_file()]
    if not keys:
        raise SystemExit(f"no public keys in {d} (release.pub.pem, backup.pub.pem: notes/launcher/RELEASE.md 6)")
    return keys


def keys_check(d: Path) -> list[str]:
    """Round L1f: a release needs both public keys (RELEASE.md 6), each a P-256 public key, not the same one.
    -> the lines "<name> <SHA-256 of the key's DER>" (the fingerprints the key sitting reads out)."""
    out, ders = [], set()
    for name in ("release", "backup"):
        pem = d / f"{name}.pub.pem"
        if not pem.is_file():
            raise Refused("keys", f"{pem}: missing (the user's key sitting, notes/launcher/RELEASE.md 6)")
        text = subprocess.run(["openssl", "pkey", "-pubin", "-in", str(pem), "-noout", "-text"], capture_output=True)
        if text.returncode != 0 or not re.search(rb"ASN1 OID: prime256v1|NIST CURVE: P-256", text.stdout):
            raise Refused("keys", f"{pem}: not a P-256 public key")
        if b"PRIVATE" in pem.read_bytes():
            raise Refused("keys", f"{pem}: holds a private key")
        der = subprocess.run(["openssl", "pkey", "-pubin", "-in", str(pem), "-outform", "DER"], capture_output=True,
                             check=True).stdout
        if der in ders:
            raise Refused("keys", "release.pub.pem and backup.pub.pem are the same key")
        ders.add(der)
        out.append(f"{name} {hashlib.sha256(der).hexdigest()}")
    return out


APP_DLL = "launcher/bin/SSX3Plus.dll"   # round LT: the launcher's assembly in the folder publish (DESIGN.md 3.1)


def exe_metadata(exe: Path) -> dict[str, str]:
    """Round L1f: the launcher's AssemblyMetadata SSX3PlusKeys and SSX3PlusOrigin, read from its assembly (round LT:
    launcher/bin/SSX3Plus.dll of the folder publish; the single-file exe of 1.0.0-1.1.2 carried it uncompressed in
    its bundle): each custom attribute blob is the prolog 01 00, the key and the value as serialized strings (one
    length byte below 128), and no named arguments (00 00). Exactly one of each. EXE may be a launcher zip (its top
    folder's launcher/bin/SSX3Plus.dll), a publish folder (the same path in it) or the assembly itself."""
    if zipfile.is_zipfile(exe):
        with zipfile.ZipFile(exe) as z:
            names = [n for n in z.namelist() if n.count("/") == 3 and n.endswith("/" + APP_DLL)]
            if len(names) != 1:
                raise Refused("exe", f"{exe}: no top folder's {APP_DLL}")
            data = z.read(names[0])
    elif exe.is_dir():
        data = (exe / APP_DLL).read_bytes()
    else:
        data = exe.read_bytes()
    got = {}
    for key in ("SSX3PlusKeys", "SSX3PlusOrigin"):
        k = key.encode()
        hits = [m.start() for m in re.finditer(re.escape(b"\x01\x00" + bytes([len(k)]) + k), data)]
        if len(hits) != 1:
            raise Refused("exe", f"{exe}: {len(hits)} {key} attributes (1 expected)")
        at = hits[0] + 3 + len(k)
        n = data[at]
        if n >= 0x80 or data[at + 1 + n:at + 3 + n] != b"\x00\x00":
            raise Refused("exe", f"{exe}: {key}: not an AssemblyMetadata blob")
        got[key] = data[at + 1:at + 1 + n].decode("ascii")
    return got


def verify_sig(data: bytes, sig: bytes, keys) -> str | None:
    """The name of the key whose signature SIG is over DATA, or None."""
    with tempfile.TemporaryDirectory(prefix="ssx3-verify-") as t:
        (Path(t) / "m").write_bytes(data)
        (Path(t) / "s").write_bytes(sig)
        for name, pub in keys:
            r = subprocess.run(["openssl", "dgst", "-sha256", "-verify", str(pub), "-signature", str(Path(t) / "s"),
                                str(Path(t) / "m")], capture_output=True)
            if r.returncode == 0:
                return name
    return None


def open_envelope(data: bytes, keys, channel: str | None) -> tuple[dict, bytes, str]:
    """The launcher's order (DESIGN.md 2.2): the envelope's form, the signature, the format, the canonical form and
    schema, the channel. -> (manifest, its bytes, the key's name)."""
    man, sig = parse_envelope(data)
    who = verify_sig(man, sig, keys)
    if who is None:
        raise Refused("signature", "no trusted key's signature")
    return check_manifest(man, channel), man, who


def check_seq(floor: tuple[int, bytes] | None, seq: int, data: bytes) -> str:
    """The seq rule (R-3) against the highest accepted (its seq and bytes; the first-install zip's envelope seeds it):
    'newer', 'same' (equal seq, equal bytes); Refused otherwise."""
    if floor is None or seq > floor[0]:
        return "newer"
    if seq == floor[0] and data == floor[1]:
        return "same"
    if seq == floor[0]:
        raise Refused("seq", f"seq {seq} again with other bytes")
    raise Refused("seq", f"seq {seq} is below the highest accepted, {floor[0]}")


# ---- zips ----------------------------------------------------------------------------------------------------------

def sha256_of(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def write_zip(entries, out: Path) -> None:
    """ENTRIES [(member name, bytes)] -> OUT, in that order, fixed time and mode, deflate level 9 (release.sh's)."""
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in entries:
            info = zipfile.ZipInfo(name, date_time=ZIP_TIME)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            z.writestr(info, data, compresslevel=9)


def zip_dir(stage: Path, out: Path) -> None:
    """release.sh step 5: every file under STAGE (its top folder included in the names), sorted by path."""
    write_zip([(str(p.relative_to(stage)), p.read_bytes()) for p in sorted(stage.rglob("*")) if p.is_file()], out)


def launcher_zip(publish: Path, version: str, out: Path) -> None:
    """DESIGN.md 2.3: `ssx3-launcher-<version>/` holding exactly launcher/release_files.txt's members: the publish
    folder's files (ours, pin: a pin equal to its source) and the licence texts from their sources (copy)."""
    sys.path.insert(0, str(Path(__file__).absolute().parent))
    import clean_check as cc                            # the list and its sources: one reading for both tools
    if not VERSION.fullmatch(version):
        raise SystemExit(f"launcher-zip: {version!r} is not MAJOR.MINOR.PATCH")
    files = cc.launcher_list()
    published = sorted(p.relative_to(publish).as_posix() for p in publish.rglob("*") if p.is_file())
    want = sorted(m for m, (kind, _) in files.items() if kind in ("ours", "pin"))
    if published != want:
        raise SystemExit(f"launcher-zip: the publish folder holds {published}, release_files.txt names {want}")
    entries = []
    for member, (kind, src) in files.items():
        ref = cc.resolve_source(src)
        data = (publish / member).read_bytes() if kind in ("ours", "pin") else ref.read_bytes()
        if kind == "pin" and ref.read_bytes() != data:
            raise SystemExit(f"launcher-zip: {member} is not {src} byte for byte")
        entries.append((f"ssx3-launcher-{version}/{member}", data))
    check_paths([e[0].split("/", 1)[1] for e in entries])
    write_zip(sorted(entries), out)


def zip_members(z: Path) -> tuple[str, dict]:
    """A release zip's one top folder and its files {path under it: (size, sha256, bytes)}; refuses directories,
    symlinks and members outside one top folder."""
    files, top = {}, None
    with zipfile.ZipFile(z) as zf:
        for m in zf.infolist():
            if m.is_dir() or (m.external_attr >> 16) & 0o170000 == 0o120000:
                raise SystemExit(f"{z.name}: {m.filename} is a folder or a link entry")
            t, _, rest = m.filename.partition("/")
            if not rest or (top is not None and t != top):
                raise SystemExit(f"{z.name}: {m.filename} is not under the zip's one top folder")
            top = t
            data = zf.read(m)
            files[rest] = (len(data), sha256_of(data), data)
    if top is None:
        raise SystemExit(f"{z.name}: empty")
    return top, files


def file_map(files: dict) -> dict:
    return {p: {"sha256": h, "size": n} for p, (n, h, _) in files.items()}


def zipref(z: Path) -> dict:
    data = z.read_bytes()
    return {"name": z.name, "sha256": sha256_of(data), "size": len(data)}


def digest(launcher_files: dict) -> str:
    """The launcher's files digest: SHA-256 of their canonical map (names, sizes, hashes); the ledger's column."""
    return sha256_of(canonical(launcher_files))


def now_utc() -> str:
    return datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def make_manifest(a) -> dict:
    gtop, gfiles = zip_members(a.game_zip)
    ltop, lfiles = zip_members(a.launcher_zip)
    if gtop != f"ssx3-game-{a.game_id}" or ltop != f"ssx3-launcher-{a.launcher_version}":
        raise SystemExit(f"the zips' top folders ({gtop}, {ltop}) don't name the game {a.game_id} and the launcher "
                         f"{a.launcher_version}")
    notes = a.notes.read_text().replace("\r\n", "\n").strip("\n") if a.notes else ""
    m = {"format": FORMAT, "channel": a.channel, "seq": a.seq, "issued": a.issued or now_utc(),
         "game": {"id": a.game_id, "label": a.label, "converter": a.converter, "zip": zipref(a.game_zip),
                  "files": file_map(gfiles), "notes": notes, "notes_url": a.notes_url},
         "launcher": {"version": a.launcher_version, "min": a.launcher_min or a.launcher_version,
                      "zip": zipref(a.launcher_zip), "files": file_map(lfiles)},
         "moved_to": None}
    check_manifest(canonical(m))
    return m


def check_zips(m: dict, d: Path) -> list[str]:
    """The manifest's two zips in D: their size and sha256, their members exactly its files. -> problems."""
    bad = []
    for part in ("game", "launcher"):
        p = m[part]
        z = d / p["zip"]["name"]
        if not z.is_file():
            bad.append(f"{z}: missing")
            continue
        if zipref(z) != p["zip"]:
            bad.append(f"{z.name}: its size or sha256 is not the manifest's")
            continue
        _, files = zip_members(z)
        if file_map(files) != p["files"]:
            extra = sorted(set(files) - set(p["files"]))
            miss = sorted(set(p["files"]) - set(files))
            bad.append(f"{z.name}: its members are not the manifest's files (extra {extra[:3]}, missing {miss[:3]}, "
                       "or a hash)")
    return bad


def first_install(out: Path, env: bytes, game_zip: Path, launcher_zip: Path, readme: bytes) -> None:
    """DESIGN.md 2.3: `ssx3-<id>/` holding the launcher's files at its root, launcher/manifest.txt (the envelope),
    game/<id>/ (the game's update zip's files) and README.txt (the launcher's edition)."""
    m = check_manifest(parse_envelope(env)[0])
    gid = m["game"]["id"]
    _, g = zip_members(game_zip)
    _, lf = zip_members(launcher_zip)
    top = f"ssx3-{gid}"
    entries = {f"{top}/{p}": data for p, (_, _, data) in lf.items()}
    entries.update({f"{top}/game/{gid}/{p}": data for p, (_, _, data) in g.items()})
    for p, data in ((f"{top}/launcher/manifest.txt", env), (f"{top}/README.txt", readme)):
        if p in entries:
            raise SystemExit(f"{p}: in a zip already")
        entries[p] = data
    check_paths([e.split("/", 1)[1] for e in entries])
    write_zip(sorted(entries.items()), out)


# ---- the ledger: tools/pc/MANIFESTS --------------------------------------------------------------------------------

def ledger_rows(path: Path) -> list[list[str]]:
    if not path.is_file():
        return []
    rows = []
    for n, ln in enumerate(path.read_text().splitlines(), 1):
        if not ln.strip() or ln.startswith("#"):
            continue
        f = ln.split("\t")
        if len(f) != 7 or not f[0].isdigit():
            raise SystemExit(f"{path}:{n}: not seq, channel, date, game id, launcher version, digest, what")
        rows.append(f)
    return rows


def next_seq(path: Path, at_least: int = 1) -> int:
    return max([int(r[0]) + 1 for r in ledger_rows(path)] + [at_least, 1])


def ledger_check(path: Path, version: str, dig: str) -> str:
    """R-15: a launcher version is released with one set of bytes. -> 'new' or 'reused'; exits when they differ."""
    old = {r[5] for r in ledger_rows(path) if r[4] == version}
    if not old:
        return "new"
    if old == {dig}:
        return "reused"
    raise SystemExit(f"the launcher {version} was released with other bytes (tools/pc/MANIFESTS): bump "
                     "launcher/VERSION in its own commit first")


# ---- the shared test vectors ---------------------------------------------------------------------------------------

def _sign(key: Path, data: bytes) -> bytes:
    with tempfile.TemporaryDirectory(prefix="ssx3-sign-") as t:
        (Path(t) / "m").write_bytes(data)
        r = subprocess.run(["openssl", "dgst", "-sha256", "-sign", str(key), "-out", str(Path(t) / "s"),
                            str(Path(t) / "m")], capture_output=True)
        if r.returncode:
            raise SystemExit(f"openssl: {r.stderr.decode().strip()}")
        return (Path(t) / "s").read_bytes()


def _pub(key: Path) -> bytes:
    return subprocess.run(["openssl", "pkey", "-in", str(key), "-pubout"], capture_output=True, check=True).stdout


SAMPLE_CONVERTER = "4e6e217ebe42cc1f0c879ff0b97fdb077fbf51cd1d77a8c6536b88905d056b9b"     # 0.7.3's


def sample_manifest(seq=7, channel="alpha") -> dict:
    h = sha256_of
    gid = "0.8.0-alpha+3f2a91c0"
    return {"format": FORMAT, "channel": channel, "seq": seq, "issued": "2026-12-20T14:00:00Z",
            "game": {"id": gid, "label": "ALPHA 0.8.0 (3f2a91c0)", "converter": SAMPLE_CONVERTER,
                     "zip": {"name": f"ssx3-game-{gid}.zip", "size": 16512345, "sha256": h(b"game zip")},
                     "files": {"ssx3.exe": {"size": 7627264, "sha256": h(b"ssx3.exe")},
                               "SDL3.dll": {"size": 5130000, "sha256": h(b"SDL3.dll")},
                               "converter/tools/tracks/convert_pack.py": {"size": 41000, "sha256": h(b"cp")},
                               "release.txt": {"size": 140, "sha256": h(b"release.txt")}},
                     "notes": "Fixes:\n- the \"Update needed\" popup\n- paths like C:\\ in a note are text",
                     "notes_url": "https://example.test/news/alpha-0-8-0"},
            "launcher": {"version": "1.0.0", "min": "1.0.0",
                         "zip": {"name": "ssx3-launcher-1.0.0.zip", "size": 27779539, "sha256": h(b"launcher zip")},
                         "files": {"SSX3Plus.exe": {"size": 136192, "sha256": h(b"exe")},
                                   "launcher/bin/SSX3Plus.dll": {"size": 1355776, "sha256": h(b"dll")},
                                   "launcher/licenses/SDL3_zlib.txt": {"size": 900, "sha256": h(b"zlib")}}},
            "moved_to": None}


def make_vectors(d: Path, ka: Path, kb: Path, kc: Path) -> None:
    """The cases both readers must agree on (launcher/tests/vectors/release/cases.txt): each envelope, the channel
    the launcher expects, and the outcome: ok:<key role> or refused:<code>. Key A is the trusted release key, B the
    trusted backup key, C nobody's."""
    d.mkdir(parents=True, exist_ok=True)
    for n, k in (("a", ka), ("b", kb), ("c", kc)):
        (d / f"test_key_{n}.pub.pem").write_bytes(_pub(k))
    cases = []

    def put(name, env, channel, want, why):
        (d / f"{name}.txt").write_bytes(env)
        cases.append(f"{name}.txt\t{channel}\t{want}\t{why}")

    def signed(m, key=ka, raw=None):
        data = raw if raw is not None else canonical(m)
        return data, envelope(data, _sign(key, data))

    good, env = signed(sample_manifest())
    put("ok_release", env, "alpha", "ok:release", "signed by the release key")
    (d / "ok_release.manifest.json").write_bytes(good)
    put("ok_backup", signed(sample_manifest(), kb)[1], "alpha", "ok:backup", "signed by the backup key")
    moved = {"origin": "https://example.test", "channel": "public"}
    put("ok_moved", signed(dict(sample_manifest(), moved_to=moved))[1], "alpha", "ok:release",
        "moved_to names a new source")
    put("ok_no_notes_url", signed(dict(sample_manifest(), game=dict(sample_manifest()["game"], notes_url=None)))[1],
        "alpha", "ok:release", "notes_url null")
    put("bad_key_c", signed(sample_manifest(), kc)[1], "alpha", "refused:signature", "signed by an untrusted key")
    man, sig = parse_envelope(env)
    flip = bytearray(man)
    flip[len(flip) // 2] ^= 0x01
    put("bad_byte_manifest", envelope(bytes(flip), sig), "alpha", "refused:signature", "one manifest byte changed")
    seq8 = man.replace(b'"seq": 7', b'"seq": 8')
    put("bad_seq_edit", envelope(seq8, sig), "alpha", "refused:signature", "the seq changed after signing")
    chan = man.replace(b'"channel": "alpha"', b'"channel": "beta1"')
    put("bad_channel_edit", envelope(chan, sig), "alpha", "refused:signature", "the channel changed after signing")
    sflip = bytearray(sig)
    sflip[-1] ^= 0x01
    put("bad_byte_signature", envelope(man, bytes(sflip)), "alpha", "refused:signature", "one signature byte changed")
    put("bad_channel", signed(sample_manifest(channel="public"))[1], "alpha", "refused:channel",
        "a public manifest offered to an alpha launcher")
    put("ok_release_as_public", env, "public", "refused:channel", "the alpha manifest offered to a public launcher")
    put("bad_envelope_magic", env.replace(b"envelope 1", b"envelope 2"), "alpha", "refused:envelope", "version 2")
    put("bad_envelope_crlf", env.replace(b"\n", b"\r\n"), "alpha", "refused:envelope", "CRLF lines")
    put("bad_envelope_extra", env + b"extra\n", "alpha", "refused:envelope", "a fourth line")
    put("bad_envelope_space", env.replace(b"signature ", b"signature  "), "alpha", "refused:envelope",
        "a space inside the base64")
    put("bad_envelope_b64", env.replace(b"\nmanifest ", b"\nmanifest *"), "alpha", "refused:envelope",
        "a character outside base64")
    put("bad_envelope_order", ENVELOPE_MAGIC + b"\nmanifest " + b64(man) + b"\nsignature " + b64(sig) + b"\n",
        "alpha", "refused:envelope", "the lines swapped")
    # signed, but not acceptable: canonical form, schema, format, paths
    fmt = f'"format": {FORMAT}'.encode()
    put("bad_canonical_order", signed(None, raw=man.replace(b'"channel": "alpha",\n ' + fmt,
                                                            fmt + b',\n "channel": "alpha"'))[1],
        "alpha", "refused:canonical", "keys out of order (signed)")
    put("bad_canonical_compact", signed(None, raw=json.dumps(sample_manifest(), sort_keys=True).encode())[1],
        "alpha", "refused:canonical", "another spacing (signed)")
    put("bad_canonical_dup", signed(None, raw=man.replace(b'"seq": 7', b'"seq": 9,\n "seq": 7'))[1],
        "alpha", "refused:canonical", "seq given twice (signed)")
    put("bad_canonical_number", signed(None, raw=man.replace(b'"seq": 7', b'"seq": 7.0'))[1],
        "alpha", "refused:canonical", "a number spelled 7.0 (signed)")
    put("bad_canonical_unicode", signed(None, raw=man.replace(b'"Fixes:', b'"Fixes \\u00e9:'))[1],
        "alpha", "refused:schema", "a non-ASCII character in the notes, escaped (signed)")
    put("bad_format", signed(dict(sample_manifest(), format=FORMAT + 1))[1], "alpha", "refused:format",
        f"format {FORMAT + 1}")
    put("bad_format_old", signed(dict(sample_manifest(), format=1))[1], "alpha", "refused:format",
        "format 1 (the single-file launchers' manifests, round LT)")
    put("bad_schema_extra", signed(dict(sample_manifest(), keys={"next": "x"}))[1], "alpha", "refused:schema",
        "an unknown key (v2's keys.next)")
    put("bad_schema_seq0", signed(sample_manifest(seq=0))[1], "alpha", "refused:schema", "seq 0")
    put("bad_schema_zipname", signed(dict(sample_manifest(), game=dict(
        sample_manifest()["game"], zip=dict(sample_manifest()["game"]["zip"], name="ssx3-game-other.zip"))))[1],
        "alpha", "refused:schema", "the game zip's name is not its id's")
    put("bad_schema_min", signed(dict(sample_manifest(), launcher=dict(sample_manifest()["launcher"], min="1.1.0")))[1],
        "alpha", "refused:schema", "launcher.min above its version")
    put("bad_schema_http", signed(dict(sample_manifest(), game=dict(sample_manifest()["game"],
                                                                     notes_url="http://example.test/x")))[1],
        "alpha", "refused:schema", "notes_url not https")
    for name, path, why in (("dotdot", "../ssx3.exe", "'..'"), ("abs", "/ssx3.exe", "an absolute path"),
                            ("drive", "C:/ssx3.exe", "a drive"), ("ads", "ssx3.exe:evil", "an alternate data stream"),
                            ("backslash", "converter\\x.py", "a backslash"),
                            ("dot", "prompts./a.png", "a trailing dot"),
                            ("space", "ssx3.exe ", "a trailing space"), ("device", "prompts/aux.txt", "a device name"),
                            ("case", "sdl3.dll", "two names equal ignoring case"),
                            ("filedir", "ssx3.exe/x", "a file that is also a folder"),
                            ("empty", "prompts//a.png", "an empty part")):
        g = dict(sample_manifest()["game"])
        g["files"] = dict(g["files"], **{path: {"size": 1, "sha256": sha256_of(b"x")}})
        put(f"bad_path_{name}", signed(dict(sample_manifest(), game=g))[1], "alpha", "refused:path", why)
    # the seq rule: the floor (the stored or first-install envelope) and a candidate
    seqs = []
    for s in (6, 8):
        (d / f"seq{s}.txt").write_bytes(signed(sample_manifest(seq=s))[1])
    other7 = dict(sample_manifest(), issued="2026-12-21T09:00:00Z")
    (d / "seq7_other.txt").write_bytes(signed(other7)[1])
    (d / "seq7.txt").write_bytes(env)
    for floor, cand, want in (("-", "seq7.txt", "newer"), ("seq7.txt", "seq8.txt", "newer"),
                              ("seq7.txt", "seq7.txt", "same"), ("seq7.txt", "seq7_other.txt", "refused:seq"),
                              ("seq7.txt", "seq6.txt", "refused:seq"), ("seq8.txt", "seq7.txt", "refused:seq")):
        seqs.append(f"{floor}\t{cand}\t{want}")
    (d / "cases.txt").write_text(
        "# The release manifest's shared vectors (tools/pc/release_manifest.py vectors; round L1c1): envelope, the\n"
        "# launcher's channel, the outcome (ok:<key role> or refused:<code>), why. Trusted: test_key_a (release),\n"
        "# test_key_b (backup); test_key_c is nobody's. TEST KEYS ONLY: their private halves were thrown away.\n"
        + "\n".join(cases) + "\n")
    (d / "seq_cases.txt").write_text(
        "# The seq rule (R-3): the highest accepted envelope ('-': none), a candidate, the outcome.\n"
        + "\n".join(seqs) + "\n")
    (d / "release_txt.txt").write_bytes(release_txt("0.8.0-alpha+3f2a91c0", "ALPHA 0.8.0 (3f2a91c0)",
                                                    SAMPLE_CONVERTER))


def release_txt(gid: str, label: str, conv: str) -> bytes:
    """game\\<id>\\release.txt as the launcher's ReleaseInfo.Format writes it (DESIGN.md 3.1)."""
    if not is_game_id(gid) or not CONVERTER.fullmatch(conv) or not 0 < len(label) <= 64 or not _text_ok(label):
        raise SystemExit(f"release.txt: an invalid id, label or converter ({gid!r}, {label!r}, {conv!r})")
    return (f"# SSX 3 PC: this version (made by tools/pc/release.sh; notes/launcher/DESIGN.md 3.1)\n"
            f"id={gid}\nlabel={label}\nconverter={conv}\n").encode("ascii")


def run_vectors(d: Path) -> int:
    """Runs cases.txt and seq_cases.txt with the Python reader -> the number of failures."""
    keys = [("release", d / "test_key_a.pub.pem"), ("backup", d / "test_key_b.pub.pem")]
    bad = n = 0
    for ln in (d / "cases.txt").read_text().splitlines():
        if not ln or ln.startswith("#"):
            continue
        f, channel, want, _ = ln.split("\t")
        try:
            _, _, who = open_envelope((d / f).read_bytes(), keys, channel)
            got = f"ok:{who}"
        except Refused as e:
            got = f"refused:{e.code}"
        n += 1
        if got != want:
            bad += 1
            print(f"  FAIL {f}: {got}, not {want}")
    for ln in (d / "seq_cases.txt").read_text().splitlines():
        if not ln or ln.startswith("#"):
            continue
        floor, cand, want = ln.split("\t")
        fl = None
        if floor != "-":
            m, data, _ = open_envelope((d / floor).read_bytes(), keys, "alpha")
            fl = (m["seq"], data)
        m, data, _ = open_envelope((d / cand).read_bytes(), keys, "alpha")
        try:
            got = check_seq(fl, m["seq"], data)
        except Refused as e:
            got = f"refused:{e.code}"
        n += 1
        if got != want:
            bad += 1
            print(f"  FAIL seq {floor} -> {cand}: {got}, not {want}")
    print(f"vectors: {n} cases, {n - bad} as expected, {bad} not")
    return bad


# ---- the command line ----------------------------------------------------------------------------------------------

def summary(m: dict) -> str:
    g, lp = m["game"], m["launcher"]
    return "\n".join([
        f"  channel {m['channel']}, seq {m['seq']}, issued {m['issued']}",
        f"  game {g['id']} ({g['label']}), converter {g['converter']}",
        f"    {g['zip']['name']}: {g['zip']['size']:,} bytes, sha256 {g['zip']['sha256']}; {len(g['files'])} files",
        f"  launcher {lp['version']} (min {lp['min']})",
        f"    {lp['zip']['name']}: {lp['zip']['size']:,} bytes, sha256 {lp['zip']['sha256']}; {len(lp['files'])} files",
        f"  notes: {len(g['notes'])} characters" + (f", {g['notes_url']}" if g["notes_url"] else ""),
        f"  moved_to: {m['moved_to']}"])


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("zip")
    p.add_argument("stage", type=Path)
    p.add_argument("out", type=Path)
    p = sub.add_parser("launcher-zip")
    p.add_argument("publish", type=Path)
    p.add_argument("version")
    p.add_argument("out", type=Path)
    p = sub.add_parser("write")
    p.add_argument("out", type=Path)
    for k in ("--channel", "--game-id", "--label", "--converter", "--launcher-version"):
        p.add_argument(k, required=True)
    p.add_argument("--seq", type=int, required=True)
    p.add_argument("--game-zip", type=Path, required=True)
    p.add_argument("--launcher-zip", type=Path, required=True)
    p.add_argument("--launcher-min")
    p.add_argument("--notes", type=Path)
    p.add_argument("--notes-url")
    p.add_argument("--issued")
    p = sub.add_parser("reissue")
    p.add_argument("old", type=Path)
    p.add_argument("out", type=Path)
    p.add_argument("--seq", type=int, required=True)
    p.add_argument("--notes", type=Path)
    p.add_argument("--issued")
    p = sub.add_parser("check")
    p.add_argument("manifest", type=Path)
    p.add_argument("--zips", type=Path)
    p = sub.add_parser("summary")
    p.add_argument("manifest", type=Path)
    p = sub.add_parser("verify")
    p.add_argument("manifest", type=Path)
    p.add_argument("sig", type=Path)
    p.add_argument("--keys", type=Path, required=True)
    p = sub.add_parser("envelope")
    p.add_argument("manifest", type=Path)
    p.add_argument("sig", type=Path)
    p.add_argument("out", type=Path)
    p = sub.add_parser("open")
    p.add_argument("envelope", type=Path)
    p.add_argument("--keys", type=Path, required=True)
    p.add_argument("--channel")
    p = sub.add_parser("first-install")
    p.add_argument("out", type=Path)
    for k in ("--envelope", "--game-zip", "--launcher-zip", "--readme"):
        p.add_argument(k, type=Path, required=True)
    p = sub.add_parser("next-seq")
    p.add_argument("ledger", type=Path)
    p.add_argument("--min", type=int, default=1)
    p = sub.add_parser("ledger-check")
    p.add_argument("ledger", type=Path)
    p.add_argument("version")
    p.add_argument("digest")
    p = sub.add_parser("ledger-add")
    p.add_argument("ledger", type=Path)
    p.add_argument("fields", nargs=6)
    p = sub.add_parser("digest")
    p.add_argument("manifest", type=Path)
    p = sub.add_parser("release-txt")
    p.add_argument("out", type=Path)
    p.add_argument("fields", nargs=3)
    p = sub.add_parser("vectors")
    p.add_argument("dir", type=Path)
    p.add_argument("--key-a", type=Path)
    p.add_argument("--key-b", type=Path)
    p.add_argument("--key-c", type=Path)
    p.add_argument("--run", action="store_true", help="run the vectors in DIR instead of writing them")
    p = sub.add_parser("keys-check")
    p.add_argument("dir", type=Path)
    p = sub.add_parser("exe-metadata")
    p.add_argument("exe", type=Path)
    a = ap.parse_args()

    def refused(e):
        sys.exit(f"release_manifest: refused: {e}")
    try:
        if a.cmd == "zip":
            tops = [p for p in a.stage.iterdir()]
            if len(tops) != 1 or not tops[0].is_dir():
                sys.exit(f"{a.stage}: not one top folder")
            zip_dir(a.stage, a.out)
        elif a.cmd == "launcher-zip":
            launcher_zip(a.publish, a.version, a.out)
        elif a.cmd == "write":
            a.out.write_bytes(canonical(make_manifest(a)))
            print(f"manifest: {a.out} (seq {a.seq})")
        elif a.cmd == "reissue":
            m = check_manifest(a.old.read_bytes())
            if a.seq <= m["seq"]:
                sys.exit(f"reissue: seq {a.seq} is not above the old manifest's {m['seq']}")
            m["seq"], m["issued"] = a.seq, a.issued or now_utc()
            if a.notes:
                m["game"]["notes"] = a.notes.read_text().replace("\r\n", "\n").strip("\n")
            data = canonical(m)
            check_manifest(data)
            a.out.write_bytes(data)
            print(f"manifest: {a.out} (seq {a.seq}, a re-issue of seq {check_manifest(a.old.read_bytes())['seq']})")
        elif a.cmd == "check":
            m = check_manifest(a.manifest.read_bytes())
            bad = check_zips(m, a.zips) if a.zips else []
            for b in bad:
                print(f"  BAD {b}")
            if bad:
                sys.exit(1)
            print(f"manifest: OK (seq {m['seq']}, {m['channel']})" + (", the zips match" if a.zips else ""))
        elif a.cmd == "summary":
            print(summary(check_manifest(a.manifest.read_bytes())))
        elif a.cmd == "verify":
            who = verify_sig(a.manifest.read_bytes(), a.sig.read_bytes(), load_keys(a.keys))
            if who is None:
                sys.exit("verify: no trusted key's signature")
            print(who)
        elif a.cmd == "envelope":
            data = a.manifest.read_bytes()
            check_manifest(data)
            a.out.write_bytes(envelope(data, a.sig.read_bytes()))
        elif a.cmd == "open":
            m, _, who = open_envelope(a.envelope.read_bytes(), load_keys(a.keys), a.channel)
            print(f"envelope: OK, signed by the {who} key")
            print(summary(m))
        elif a.cmd == "first-install":
            first_install(a.out, a.envelope.read_bytes(), a.game_zip, a.launcher_zip, a.readme.read_bytes())
        elif a.cmd == "next-seq":
            print(next_seq(a.ledger, a.min))
        elif a.cmd == "ledger-check":
            print(ledger_check(a.ledger, a.version, a.digest))
        elif a.cmd == "ledger-add":
            seq, channel, gid, ver, dig, what = a.fields
            ledger_rows(a.ledger)
            if int(seq) < next_seq(a.ledger) or not CHANNEL.fullmatch(channel) or not is_game_id(gid) \
                    or not VERSION.fullmatch(ver) or not SHA256.fullmatch(dig):
                sys.exit(f"ledger-add: refused ({a.fields})")
            with a.ledger.open("a") as f:
                f.write("\t".join([seq, channel, datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d"),
                                   gid, ver, dig, what]) + "\n")
        elif a.cmd == "digest":
            print(digest(check_manifest(a.manifest.read_bytes())["launcher"]["files"]))
        elif a.cmd == "release-txt":
            a.out.write_bytes(release_txt(*a.fields))
        elif a.cmd == "keys-check":
            print("\n".join(keys_check(a.dir)))
        elif a.cmd == "exe-metadata":
            for k, v in exe_metadata(a.exe).items():
                print(f"{'keys' if k == 'SSX3PlusKeys' else 'origin'}={v}")
        elif a.cmd == "vectors":
            if a.run:
                sys.exit(1 if run_vectors(a.dir) else 0)
            if not (a.key_a and a.key_b and a.key_c):
                sys.exit("vectors: --key-a, --key-b and --key-c (throwaway keys)")
            make_vectors(a.dir, a.key_a, a.key_b, a.key_c)
            print(f"vectors: {a.dir}")
    except Refused as e:
        refused(e)


if __name__ == "__main__":
    os.umask(0o022)
    main()
