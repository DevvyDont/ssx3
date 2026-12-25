#!/usr/bin/env python3
"""The clean build's proof (round CL, notes/online/ALPHA.md section 2.4): a `host_build.py --clean` build holds no
bytes of the retail ELF, and the player's disc fills in exactly the default build's data.

    python3 tools/pc/clean_check.py --build OUT [--exe EXE]... [--zip ZIP]... [--elf ELF]
    python3 tools/pc/clean_check.py --zip ssx3-launcher-<version>.zip...                # the launcher's zips alone
    python3 tools/pc/clean_check.py --build OUT --hashes FILE --default EXE      # the fill's equivalence

--build OUT: a --clean build directory. Its hostdata/hostdata.s and vutext.s must hold no data bytes (only `.zero`
  runs and `.long` pointer words), and each executable (--exe, default OUT's ssx3_host, ssx3_server and
  ssx3_host.exe) is read back label by label: every byte of every hostdata / vutext label is zero, but the pointer
  words, which must hold their target symbol's address + addend (the symbol table: nm, llvm-nm for the .exe).
Then a scan of each executable (and of every member of each --zip) for 32-byte windows of the retail ELF's
  .vutext, .data, .vudata, .rodata, .gcc_except_table, .lit4 and .sdata. Windows of fewer than 8 distinct byte values
  (zeros, fills, repeated words) are left out. Each hit is traced to its origin: a build object (OUT's, but the data
  objects: hostdata, vutext, the recipe) holding the same bytes names the source they were compiled from (src_*: a
  game unit's C, host_* / pc_*: host/ and pc/, drafts: host/drafts, libmpeg2_* / monocypher_*: those libraries, whose
  tables some retail code shares); else a printable text that a fork source file (src/, include/, host/, pc/) holds.
  Any other hit fails the check, and is listed with its retail address.
--zip ZIP (release.sh's): also fails on an .iso, .elf, .big, .bin, .chd, .cso, .ssh, .json, .loc or .bat member, and
  on a member named SLUS_207.72. Round TP (docs/tracks/PACKAGING.md): the Track Packs converter's members are listed:
  converter/python/ must be the pinned embeddable CPython byte for byte (DEPS/python-embed: not scanned), and each
  converter/tools/ member a .py file of the fork's commit (tools/tracks, tools/pc/track_fe.py) byte for byte, holding
  no absolute path of this machine (/home/..., /mnt/..., a Windows user folder). Converted tracks never ship: they are
  made on the player's PC from the player's disc.
Round L1c1 (notes/launcher/RELEASE.md 4; DESIGN.md 2.3, 2.9, R-16): a --zip is read by its layout. The launcher's
  update zip (top folder ssx3-launcher-<version>/) must hold exactly launcher/release_files.txt's members: the
  launcher's own files (round LT: the folder publish's two apphosts, its trimmed and ReadyToRun assemblies and the
  host's two .json files, the only .json members allowed; scanned, their hits traced to the .NET runtime and apphost
  packs of the pinned SDK and the locked packages' assemblies, launcher_objects), the third-party binaries (equal byte for byte to their pinned sources: the
  x86-64 SDL3.dll of DEPS, the natives of the locked NuGet restore and the runtime pack; not scanned) and the licence texts (equal to their
  sources; scanned). The game's update zip (ssx3-game-<id>/) is checked as the checks above say. The first-install
  zip (ssx3-<id>/ holding SSX3Plus.exe) holds the launcher's members at its root, launcher/manifest.txt and README.txt
  (scanned), and the game under game/<id>/ (as the game's zip); any other member fails. A link entry fails in all
  three. Any other zip fails (round CU2: the 0.7.x one zip, ssx3-<id>/ without SSX3Plus.exe, is no release any more).
  The packages are read from NUGET_PACKAGES (else ~/.nuget/packages), where launcher/build.sh restores them.
--hashes FILE --default EXE: FILE is a clean executable's SSX3_DISC_HASHES output (host/clean/discdata.c: one line
  per recipe run after the fill: index, retail address, size, BLAKE2b-64), EXE a default build of the same commit
  (Linux ELF or Windows PE). Each run's bytes in EXE (at the same label + offset: OUT/discdata_recipe.tsv) must hash
  the same: the filled data equals the default build's.
Writes nothing but its report (stdout). Exit 0 when every check passes, 1 otherwise.
"""
import argparse
import collections
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import DEPS, FORK  # noqa: E402  (tools/pc/paths.py)
LLVM_NM = DEPS / "llvm-mingw/bin/llvm-nm"
SCAN_SECTIONS = (".vutext", ".data", ".vudata", ".rodata", ".gcc_except_table", ".lit4", ".sdata")
WINDOW = 32
MIN_DISTINCT = 8
COFF_RESERVED = {"__CTOR_LIST__": "ee_CTOR_LIST__", "__DTOR_LIST__": "ee_DTOR_LIST__"}   # host_win32's
BANNED = re.compile(r"\.(iso|elf|big|bin|chd|cso|bat|ssh|json|loc)$|(^|/)SLUS_207\.72$", re.I)
# round TP: the converter's sources hold no machine paths
MACHINE_PATH = re.compile(rb"/home/[a-z]|/mnt/[a-z]/|[A-Za-z]:\\{1,2}Users\\{1,2}", re.I)


# ---- images: symbols and bytes by address -----------------------------------------------------------------------

class Image:
    """An executable (i386 ELF or PE): bytes at a virtual address, symbol addresses by ELF name."""

    def __init__(self, path: Path):
        self.path, self.b = path, path.read_bytes()
        self.pe = self.b[:2] == b"MZ"
        self.segs = []                      # (vaddr, vsize, file offset, file size)
        if self.pe:
            pe, = struct.unpack_from("<I", self.b, 0x3C)
            nsec, = struct.unpack_from("<H", self.b, pe + 6)
            opt, = struct.unpack_from("<H", self.b, pe + 20)
            base, = struct.unpack_from("<I", self.b, pe + 24 + 28)
            for i in range(nsec):
                h = pe + 24 + opt + 40 * i
                vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", self.b, h + 8)
                self.segs.append((base + va, vsize, rawptr, min(rawsize, vsize)))
        else:
            phoff, = struct.unpack_from("<I", self.b, 0x1C)
            phentsize, phnum = struct.unpack_from("<HH", self.b, 0x2A)
            for i in range(phnum):
                typ, off, va, _, filesz, memsz = struct.unpack_from("<IIIIII", self.b, phoff + i * phentsize)
                if typ == 1:
                    self.segs.append((va, memsz, off, filesz))
        nm = [str(LLVM_NM)] if self.pe else ["nm"]
        out = subprocess.run(nm + ["--defined-only", str(path)], capture_output=True, text=True).stdout
        self.sym = {}
        for ln in out.splitlines():
            f = ln.split(None, 2)
            if len(f) == 3:
                name = f[2][1:] if self.pe and f[2].startswith("_") else f[2]
                self.sym.setdefault(name, int(f[0], 16))

    def addr(self, name):
        return self.sym.get(COFF_RESERVED.get(name, name) if self.pe else name)

    def read(self, va, n):
        for sva, vsize, off, fsize in self.segs:
            if sva <= va and va + n <= sva + vsize:
                k = va - sva
                got = self.b[off + k: off + min(fsize, k + n)] if k < fsize else b""
                return got + bytes(n - len(got))
        return None


# ---- the generated .s: each label's items ------------------------------------------------------------------------

def labels_of(path: Path):
    """hostdata.s / vutext.s -> [(name, size, [(kind, n_or_expr)])]: kind 'zero' (n bytes) or 'long' (an expression),
    or 'data' for any data directive a clean build must not have."""
    res, cur, size = [], None, {}
    for raw in path.read_text().splitlines():
        ln = raw.split("#", 1)[0].strip() if not raw.lstrip().startswith("#") else ""
        if "dropped object's place" in raw:
            cur = None
            continue
        if not ln:
            continue
        m = re.match(r"\.size\s+(\S+),\s*(\d+)", ln)
        if m:
            size[m.group(1).strip('"')] = int(m.group(2))
            continue
        m = re.match(r'("[^"]+"|[A-Za-z_.$][\w.$]*):$', ln)
        if m:
            cur = (m.group(1).strip('"'), [])
            res.append(cur)
            continue
        if re.match(r"\.(p2align|globl|section|data|bss|text)\b", ln):
            if not ln.startswith(".globl"):
                cur = None
            continue
        if re.match(r"\.(type|set)\b", ln):
            continue
        m = re.match(r"\.zero\s+(\d+)$", ln)
        if m:
            if cur:
                cur[1].append(("zero", int(m.group(1))))
            continue
        m = re.match(r"\.long\s+(.+)$", ln)
        if m and cur:
            cur[1].append(("long", m.group(1).strip()))
            continue
        if cur or re.match(r"\.(byte|short|ascii|asciz|string|long|word|quad|int)\b", ln):
            if not cur:
                cur = ("(outside a label)", [])
                res.append(cur)
            cur[1].append(("data", ln[:60]))
    return [(n, size.get(n), items) for n, items in res]


def check_labels(img: Image, labels, what: str, report):
    """Every byte of each label in IMG: zero, or a pointer word holding its target's address + addend."""
    bad, words, unver, nbytes = 0, 0, 0, 0
    for name, size, items in labels:
        if any(k == "data" for k, _ in items):
            bad += 1
            report(f"  BAD {what} {name}: a data directive ({next(v for k, v in items if k == 'data')})")
            continue
        total = sum(v if k == "zero" else 4 for k, v in items)
        if size is not None and size != total:
            bad += 1
            report(f"  BAD {what} {name}: .size {size} != its items' {total}")
            continue
        a = img.addr(name)
        if a is None:
            continue                                        # not linked (the probe's extra labels)
        got = img.read(a, total)
        if got is None:
            bad += 1
            report(f"  BAD {what} {name}: {a:#x} is outside the image's segments")
            continue
        nbytes += total
        i = 0
        for k, v in items:
            if k == "zero":
                if any(got[i:i + v]):
                    bad += 1
                    report(f"  BAD {what} {name}+{i:#x}: {v} bytes should be zero")
                i += v
                continue
            w, = struct.unpack_from("<I", got, i)
            words += 1
            m = re.fullmatch(r'("[^"]+"|[A-Za-z_.$][\w.$]*)\s*(?:\+\s*(0x[0-9a-fA-F]+|\d+))?', v)
            if v == "0":
                ok = w == 0
            elif m and img.addr(m.group(1).strip('"')) is not None:
                ok = w == (img.addr(m.group(1).strip('"')) + (int(m.group(2), 0) if m.group(2) else 0)) & 0xFFFFFFFF
            else:
                ok, unver = True, unver + 1
            if not ok:
                bad += 1
                report(f"  BAD {what} {name}+{i:#x}: the word {w:#x} is not {v}'s address")
            i += 4
    report(f"{img.path.name}: {what}: {len(labels)} labels, {nbytes:,} bytes read back: zero but {words} pointer words "
           f"({unver} with a target the symbol table lacks, so unchecked); {bad} bad")
    return bad


# ---- the scan: 32-byte windows of the retail data -----------------------------------------------------------------

def retail_windows(elf: Path):
    """-> ({window: retail address}, retail sections [(name, addr, bytes)])."""
    b = elf.read_bytes()
    shoff, = struct.unpack_from("<I", b, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 0x2E)
    hdr = [struct.unpack_from("<IIIIII", b, shoff + i * shentsize) for i in range(shnum)]
    stroff = hdr[shstrndx][4]
    secs = []
    for name, typ, flags, addr, off, size in hdr:
        n = b[stroff + name:b.index(b"\0", stroff + name)].decode()
        n = ".data" if n.startswith(".gnu.linkonce.d.") else n
        if n in SCAN_SECTIONS and typ != 8 and size:
            secs.append((n, addr, b[off:off + size]))
    index = {}
    for n, addr, data in secs:
        for i in range(len(data) - WINDOW + 1):
            w = data[i:i + WINDOW]
            if len(set(w)) >= MIN_DISTINCT:
                index.setdefault(w, addr + i)
    return index, secs


def source_texts():
    """The fork's source files' bytes (src/, include/, host/, pc/), for tracing printable hits."""
    fork = FORK
    res = []
    for d in ("src", "include", "host", "pc"):
        for p in sorted((fork / d).rglob("*")):
            if p.is_file() and p.suffix in (".c", ".cpp", ".h", ".inc", ".txt", ".tsv", ".md"):
                res.append((p.relative_to(fork), p.read_bytes()))
    return res


DATA_OBJECTS = re.compile(r"^(hostdata|vutext|discdata_recipe|aliasrefs|gamemark[A-D])(_coff)?\.o$")


# third-party binaries a release zip carries as fetched (tools/pc/fetch_deps.sh): SDL's own build of SDL3.dll
PINNED = (DEPS / "SDL3/i686-w64-mingw32/bin/SDL3.dll",)
# round TP: the embeddable CPython the Track Packs converter runs on, unchanged (converter/python/<name>)
PYTHON_EMBED = DEPS / "python-embed"
# the Windows link's static runtime (llvm-mingw): its own tables (e.g. libmingwex's gdtoa powers of ten, which EA's
# libc shares) are in a win32 image too
RUNTIME = DEPS / "llvm-mingw"
RUNTIME_LIBS = ("i686-w64-mingw32/lib/libmingwex.a", "i686-w64-mingw32/lib/libucrt.a", "i686-w64-mingw32/lib/libc++.a",
                "i686-w64-mingw32/lib/libunwind.a")


def build_objects(out: Path):
    """-> (the bytes of every compiled object in OUT but the data objects, then of a win32 build's static runtime,
    joined; [(start, name)]): where hits come from."""
    seen, parts, starts, at = set(), [], [], 0
    extra = [RUNTIME / x for x in RUNTIME_LIBS] if (out / "ssx3_host.exe").exists() else []
    for p in sorted(out.rglob("*.o")) + [x for x in extra if x.exists()]:
        r = p.resolve()
        if r in seen or DATA_OBJECTS.match(p.name) or not r.is_file():
            continue
        seen.add(r)
        b = r.read_bytes()
        starts.append((at, str(r.relative_to(out)) if r.is_relative_to(out) else "toolchain " + r.name))
        parts.append(b)
        at += len(b) + 1
        parts.append(b"\0")
    return b"".join(parts), starts


def merged_constants(out: Path):
    """{16-byte constant: the object it was compiled into}: the entries of the Linux objects' .rodata.cst16 sections.
    The linker makes one table of them all, so two constants of two files can stand side by side (2026-12-25: a zero, then
    BXrandom's seeds 0xF22D0E56 ..., as in the retail .data)."""
    res = {}
    for p in sorted(out.rglob("*.o")):
        b = p.read_bytes() if p.is_file() and not DATA_OBJECTS.match(p.name) else b""
        if b[:5] != b"\x7fELF\x01":
            continue
        shoff, = struct.unpack_from("<I", b, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 0x2E)
        hdr = [struct.unpack_from("<IIIIII", b, shoff + i * shentsize) for i in range(shnum)]
        for name, _, _, _, off, size in hdr:
            at = hdr[shstrndx][4] + name
            if b[at:b.index(b"\0", at)] == b".rodata.cst16":
                for i in range(off, off + size - 15, 16):
                    res.setdefault(b[i:i + 16], str(p.relative_to(out)))
    return res


def merged_origin(run: bytes, off: int, constants: dict):
    """-> the objects of RUN's constants when it is whole entries of the merged table, every one of them compiled from
    a source file, else None. (OFF: its file offset; the table is 16-aligned there.)"""
    if off % 16 or len(run) % 16:
        return None
    parts = [constants.get(run[i:i + 16]) for i in range(0, len(run), 16)]
    return sorted(set(parts)) if all(parts) else None


def origin(run: bytes, blob: bytes):
    """-> the offset in BLOB (the build's objects) of the bytes RUN came from, or -1: the run less at most 4 bytes at
    either end (neighbours that match the retail bytes by chance) found whole; or, for text, each of its NUL-separated
    strings found whole with its NUL (the linker merges and reorders strings)."""
    for i in range(5):
        for j in range(5):
            if len(run) - i - j >= WINDOW:
                k = blob.find(run[i:len(run) - j])
                if k >= 0:
                    return k
    parts = [x for x in run.split(b"\0")]
    inner = parts[1:-1] if len(parts) > 2 else parts
    if inner and all(x == b"" or (all(32 <= c < 127 or c in (9, 10, 13) for c in x) and blob.find(x + b"\0") >= 0)
                     for x in inner) and sum(len(x) for x in inner) >= WINDOW // 2:
        return blob.find(max(inner, key=len) + b"\0")
    return -1


def scan(name: str, data: bytes, index, secs, sources, objects, report):
    """Hits of INDEX's windows in DATA, merged into runs and traced -> the count of unexplained runs."""
    hits = []
    i, n = 0, len(data) - WINDOW + 1
    while i < n:
        a = index.get(data[i:i + WINDOW])
        if a is None:
            i += 1
            continue
        j = i + 1                                   # the run: consecutive windows that hit
        while j < n and data[j:j + WINDOW] in index:
            j += 1
        hits.append((i, j - i + WINDOW - 1, a))
        i = j
    bad = 0
    blob, starts, constants = (*objects, {})[:3]        # (the launcher's have no such table)
    for off, length, a in hits:
        run = data[off:off + length]
        k = origin(run, blob)
        if k >= 0:
            obj = starts[max(i for i, (s, _) in enumerate(starts) if s <= k)][1]
            report(f"  explained: {name}+{off:#x}, {length} B = retail {a:#x}: compiled into {obj}")
            continue
        m = merged_origin(run, off, constants)
        if m:
            report(f"  explained: {name}+{off:#x}, {length} B = retail {a:#x}: the linker's table of constants, each "
                   f"compiled into {', '.join(m)}")
            continue
        text = run.split(b"\0")
        printable = [t for t in text if len(t) >= 8 and all(32 <= c < 127 or c in (9, 10, 13) for c in t)]
        where = next((str(p) for p, src in sources if printable and all(t in src or t.replace(b"\\", b"\\\\") in src
                                                                          for t in printable)), None)
        sec = next((s for s, sa, sd in secs if sa <= a < sa + len(sd)), "?")
        if where:
            report(f"  explained: {name}+{off:#x}, {length} B = retail {sec} {a:#x}: text in the fork's {where} "
                   f"({printable[0][:40]!r})")
        else:
            bad += 1
            report(f"  UNEXPLAINED: {name}+{off:#x}, {length} B = retail {sec} {a:#x}: {run[:24].hex()}"
                   + (f" ({printable[0][:40]!r})" if printable else ""))
    report(f"{name}: scanned {len(data):,} bytes for {WINDOW}-byte windows of the retail data: {len(hits)} runs, "
           f"{len(hits) - bad} explained, {bad} unexplained")
    return bad


# ---- equivalence: the fill against a default build -----------------------------------------------------------------

def check_hashes(hashes: Path, recipe: Path, default: Image, report):
    rows = {}
    for ln in recipe.read_text().splitlines()[1:]:
        i, label, off, va, size = ln.split("\t")
        rows[int(i)] = (label, int(off), int(va, 16), int(size))
    bad = seen = 0
    for ln in hashes.read_text().split("\n"):
        if not ln.strip():
            continue
        i, va, size, h = ln.split()
        label, off, rva, rsize = rows[int(i)]
        seen += 1
        a = default.addr(label)
        got = default.read(a + off, rsize) if a is not None else None
        if int(va, 16) != rva or int(size) != rsize or got is None \
                or hashlib.blake2b(got, digest_size=8).hexdigest() != h:
            bad += 1
            if bad <= 10:
                report(f"  DIFFERENT: run {i} ({label}+{off:#x}, {rsize} B)")
    if seen != len(rows):
        bad += 1
        report(f"  {hashes.name} lists {seen} runs, the recipe {len(rows)}")
    report(f"equivalence: {seen} runs of the clean build's fill against {default.path.name}: {seen - bad} equal, "
           f"{bad} different")
    return bad


# ---- round L1c1: the launcher's files (notes/launcher/RELEASE.md 4; DESIGN.md 2.9, R-16) -------------------------

LAUNCHER = FORK / "launcher"
LAUNCHER_FILES = LAUNCHER / "release_files.txt"
LAUNCHER_LOCK = LAUNCHER / "src/SSX3Plus.Launcher/packages.lock.json"
FIRST_INSTALL_EXTRA = ("launcher/manifest.txt", "README.txt")


def nuget_root() -> Path:
    """The restored packages: NUGET_PACKAGES, else NuGet's default folder (what launcher/build.sh restores into)."""
    return Path(os.environ.get("NUGET_PACKAGES") or Path.home() / ".nuget/packages")


def locked_packages() -> dict:
    """{package id, lower case: (version, contentHash)} from the launcher's lock file, every target."""
    out = {}
    for deps in json.loads(LAUNCHER_LOCK.read_text())["dependencies"].values():
        for k, v in deps.items():
            if v.get("resolved"):
                out[k.lower()] = (v["resolved"], v.get("contentHash"))
    return out


def sdk_runtime_version() -> str:
    """The runtime packs' version the pinned SDK (launcher/global.json) publishes with: its bundled version."""
    sdk = json.loads((LAUNCHER / "global.json").read_text())["sdk"]["version"]
    props = DEPS / f"dotnet-sdk-{sdk}/sdk/{sdk}/Microsoft.NETCoreSdk.BundledVersions.props"
    m = re.search(r"<BundledNETCoreAppPackageVersion>([^<]+)<", props.read_text()) if props.is_file() else None
    if not m:
        sys.exit(f"clean_check: no bundled runtime version in {props}")
    return m.group(1)


def package_dir(pkg: str) -> Path:
    """A restored package's folder: the version the lock file names, NuGet's own record of its content hash equal to
    the lock file's; or, for the SDK's packs (Microsoft.NETCore.App.*), the version the pinned SDK bundles (the SDK's
    pin covers them, not the lock files)."""
    key = pkg.lower()
    locked = locked_packages()
    if key in locked:
        ver, h = locked[key]
        d = nuget_root() / key / ver
        meta = d / ".nupkg.metadata"
        if not meta.is_file() or json.loads(meta.read_text()).get("contentHash") != h:
            sys.exit(f"clean_check: {pkg} {ver} in {nuget_root()} is not the locked package (contentHash)")
        return d
    if key.startswith("microsoft.netcore.app."):
        return nuget_root() / key / sdk_runtime_version()
    sys.exit(f"clean_check: {pkg} is neither locked (launcher's packages.lock.json) nor an SDK pack")


def resolve_source(src: str) -> Path | None:
    kind, _, rest = src.partition(":")
    if kind == "deps":
        return DEPS / rest
    if kind == "fork":
        return FORK / rest
    if kind == "nuget":
        pkg, _, path = rest.partition("/")
        return package_dir(pkg) / path
    if src == "publish":
        return None
    sys.exit(f"clean_check: {LAUNCHER_FILES}: unknown source {src!r}")


def launcher_list() -> dict:
    """launcher/release_files.txt: {member: (kind, source)}, in the file's order. Kinds: ours (the launcher's own
    exe: scanned, its hits traced), pin (a third-party binary equal to its pinned source: not scanned), copy (a text
    equal to its source: scanned)."""
    rows = {}
    for n, ln in enumerate(LAUNCHER_FILES.read_text().splitlines(), 1):
        if not ln.strip() or ln.startswith("#"):
            continue
        f = ln.split("\t")
        if len(f) != 3 or f[1] not in ("ours", "pin", "copy") or f[0] in rows:
            sys.exit(f"clean_check: {LAUNCHER_FILES}:{n}: not member, kind (ours|pin|copy), source")
        rows[f[0]] = (f[1], f[2])
    return rows


def launcher_objects():
    """Where the launcher's files' hits come from (R-16): the .NET runtime pack and the apphost of the apphost pack
    the pinned SDK publishes with (round LT: the folder publish's two apphosts; the single-file host before), every
    locked package's assemblies, the launcher's own sources (fonts, images). -> (bytes joined, [(start, name)]), as
    build_objects."""
    files = [package_dir("Microsoft.NETCore.App.Host.win-x64") / "runtimes/win-x64/native/apphost.exe"]
    rt = package_dir("Microsoft.NETCore.App.Runtime.win-x64") / "runtimes/win-x64"
    files += sorted(p for p in (rt / "native").rglob("*") if p.is_file() and p.suffix in (".dll", ".exe"))
    files += sorted(p for p in (rt / "lib").rglob("*.dll") if p.is_file())
    for key, (ver, _) in sorted(locked_packages().items()):
        lib = nuget_root() / key / ver / "lib"
        files += sorted(lib.rglob("*.dll")) if lib.is_dir() else []
    files += sorted(p for p in (LAUNCHER / "src").rglob("*")
                    if p.is_file() and not {"bin", "obj"} & set(p.relative_to(LAUNCHER).parts))
    parts, starts, at = [], [], 0
    for p in files:
        if not p.is_file():
            sys.exit(f"clean_check: {p} missing (the launcher's restore: launcher/build.sh publish)")
        b = p.read_bytes()
        name = str(p.relative_to(nuget_root())) if p.is_relative_to(nuget_root()) else str(p.relative_to(FORK))
        starts.append((at, name))
        parts += [b, b"\0"]
        at += len(b) + 1
    return b"".join(parts), starts


def zip_layout(z: Path, names: list) -> tuple:
    """-> (top folder, layout, the game part's prefix under it or None): 'launcher' (ssx3-launcher-<v>.zip: the
    launcher's files only), 'game' (ssx3-game-<id>.zip: the game folder), 'first-install' (ssx3-<id>.zip holding
    SSX3Plus.exe: the launcher's files, launcher/manifest.txt, README.txt, game/<id>/), 'other' (none of them: it
    fails, the 0.7.x one zip included)."""
    tops = {n.split("/", 1)[0] for n in names}
    if len(tops) != 1:
        return None, "other", None
    top = tops.pop()
    if top.startswith("ssx3-launcher-"):
        return top, "launcher", None
    if top.startswith("ssx3-game-"):
        return top, "game", ""
    if f"{top}/SSX3Plus.exe" in names:
        return top, "first-install", f"game/{top[len('ssx3-'):]}/"
    return top, "other", None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--build", type=Path, help="a host_build.py --clean output directory (needed but for --zip of "
                                               "launcher zips only)")
    ap.add_argument("--exe", type=Path, action="append", help="the executables to check (default: OUT's)")
    ap.add_argument("--zip", type=Path, action="append", default=[], help="a release zip to scan (repeatable)")
    ap.add_argument("--elf", type=Path, default=FORK / "disc/SLUS_207.72", help="the retail ELF")
    ap.add_argument("--hashes", type=Path, help="SSX3_DISC_HASHES output of a clean executable")
    ap.add_argument("--default", type=Path, help="a default build's executable (with --hashes)")
    a = ap.parse_args()
    bad = 0

    def report(s):
        print(s)
    layouts = {}
    for z in a.zip:
        with zipfile.ZipFile(z) as zf:
            layouts[z] = zip_layout(z, [m.filename for m in zf.infolist()])
    if not a.build and (a.exe or a.hashes or not a.zip or any(lay != "launcher" for _, lay, _ in layouts.values())):
        sys.exit("clean_check: --build is needed (but for --zip of launcher zips only)")
    out = a.build.resolve() if a.build else None
    if a.hashes:
        if not a.default:
            sys.exit("--hashes needs --default")
        bad += check_hashes(a.hashes, out / "discdata_recipe.tsv", Image(a.default), report)
        sys.exit(1 if bad else 0)
    index, secs = None, None
    if out:
        hd = labels_of(out / "hostdata/hostdata.s")
        vt = labels_of(out / "vutext.s") if (out / "vutext.s").exists() else []
        if not (out / "discdata_recipe.s").exists():
            sys.exit(f"{out}: not a --clean build (no discdata_recipe.s)")
        for what, labels in (("hostdata.s", hd), ("vutext.s", vt)):
            n = sum(1 for _, _, items in labels for k, _ in items if k == "data")
            bad += n
            report(f"{what}: {len(labels)} labels, {n} data directives" + (" (BAD)" if n else ""))
        exes = a.exe or [p for p in (out / "ssx3_host", out / "ssx3_server", out / "ssx3_host.exe") if p.exists()]
    else:
        hd = vt = exes = []
    index, secs = retail_windows(a.elf)
    report(f"retail windows: {len(index):,} distinct {WINDOW}-byte windows of {', '.join(s for s, _, _ in secs)} "
           f"(at least {MIN_DISTINCT} distinct byte values)")
    sources = source_texts()
    objects = (*build_objects(out), merged_constants(out)) if out else (b"", [(0, "(no build)")])
    for exe in exes:
        img = Image(exe)
        bad += check_labels(img, hd, "hostdata", report)
        bad += check_labels(img, vt, "vutext", report)
        bad += scan(exe.name, img.b, index, secs, sources, objects, report)
    lobjects = None
    for z in a.zip:
        top, layout, gprefix = layouts[z]
        if layout == "other":
            bad += 1
            report(f"  BAD {z.name}: not a release zip (one top folder: ssx3-game-<id>/, ssx3-launcher-<version>/, or "
                   "ssx3-<id>/ holding SSX3Plus.exe)")
            continue
        lfiles = launcher_list() if layout in ("launcher", "first-install") else {}
        lseen = set()
        with zipfile.ZipFile(z) as zf:
            conv = {"python": 0, "python_bytes": 0, "py": 0, "py_bytes": 0}
            for m in zf.infolist():
                rel = m.filename.split("/", 1)[-1]
                # round LT: the launcher's folder publish carries the .NET host's two .json files, listed by name in
                # launcher/release_files.txt (and scanned as ours); every other banned name stays banned
                if BANNED.search(m.filename) and not (rel in lfiles and lfiles[rel][0] == "ours"
                                                      and rel.startswith("launcher/bin/SSX3Plus.")):
                    bad += 1
                    report(f"  BAD {z.name}: {m.filename} may not be in a release")
                if m.is_dir():
                    continue
                data = zf.read(m)
                if (m.external_attr >> 16) & 0o170000 == 0o120000:
                    bad += 1
                    report(f"  BAD {z.name}: {m.filename} is a link entry")
                    continue
                if rel in lfiles:                                               # round L1c1: the launcher's files
                    lseen.add(rel)
                    kind, src = lfiles[rel]
                    ref = resolve_source(src)
                    if kind == "ours":
                        if lobjects is None:
                            lobjects = launcher_objects()
                        bad += scan(f"{z.name}:{m.filename}", data, index, secs, sources, lobjects, report)
                    elif ref is None or not ref.is_file() or ref.read_bytes() != data:
                        bad += 1
                        report(f"  BAD {z.name}: {m.filename} is not {src} byte for byte")
                    elif kind == "pin":
                        report(f"{z.name}:{m.filename}: the pinned {src}, byte for byte (a third-party binary; its "
                               "tables match the retail ones by nature): not scanned")
                    else:
                        bad += scan(f"{z.name}:{m.filename}", data, index, secs, sources, objects, report)
                    continue
                if layout == "first-install" and rel in FIRST_INSTALL_EXTRA:
                    bad += scan(f"{z.name}:{m.filename}", data, index, secs, sources, objects, report)
                    continue
                if gprefix is None or not rel.startswith(gprefix):
                    bad += 1
                    report(f"  BAD {z.name}: {m.filename} is not one of the launcher's files "
                           "(launcher/release_files.txt)" + (" nor under game/<id>/" if gprefix else ""))
                    continue
                rel = rel[len(gprefix):]
                if rel.startswith("converter/"):                                # round TP
                    rel = rel[len("converter/"):]
                    if rel.startswith("python/"):
                        ref = PYTHON_EMBED / rel[len("python/"):]
                        if ref.is_file() and ref.read_bytes() == data:
                            conv["python"] += 1
                            conv["python_bytes"] += len(data)
                            continue
                        bad += 1
                        report(f"  BAD {z.name}: {m.filename} is not the pinned embeddable CPython's file")
                        continue
                    src = FORK / rel
                    if not (rel.startswith(("tools/tracks/", "tools/pc/track_fe.py")) and rel.endswith(".py")
                            and src.is_file() and src.read_bytes() == data):
                        bad += 1
                        report(f"  BAD {z.name}: {m.filename} is not a converter source of the fork's commit")
                        continue
                    if MACHINE_PATH.search(data):
                        bad += 1
                        report(f"  BAD {z.name}: {m.filename} holds a machine path")
                        continue
                    conv["py"] += 1
                    conv["py_bytes"] += len(data)
                pinned = next((p for p in PINNED if p.is_file() and p.read_bytes() == data), None)
                if pinned:
                    report(f"{z.name}:{m.filename}: the pinned {pinned.relative_to(DEPS)}, byte for byte (a "
                           "third-party release binary; its libc tables match the retail ones by nature): not scanned")
                    continue
                bad += scan(f"{z.name}:{m.filename}", data, index, secs, sources, objects, report)
            if conv["python"] or conv["py"]:
                report(f"{z.name}: the Track Packs converter: converter/python/, {conv['python']} files "
                       f"({conv['python_bytes']:,} bytes), the pinned embeddable CPython byte for byte (not scanned); "
                       f"converter/tools/, {conv['py']} .py sources ({conv['py_bytes']:,} bytes) of the fork's commit, "
                       "no machine paths, scanned")
        for miss in [f for f in lfiles if f not in lseen]:
            bad += 1
            report(f"  BAD {z.name}: {top}/{miss} is missing (launcher/release_files.txt)")
        if lfiles:
            report(f"{z.name}: the launcher's files: {len(lseen)} of the {len(lfiles)} launcher/release_files.txt "
                   f"lists ({layout} zip)")
    report(f"clean_check: {'FAILED' if bad else 'OK'} ({bad} problems)")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
