#!/usr/bin/env python3
"""The room below the game arena (round B1; notes/port/BOOT.md, "Memory layout"): how far each host build's image
ends below the arena, so a round whose static data grows sees it here, not as "cannot map the game arena" at start-up.

    python3 tools/pc/layout_check.py OUT [OUT ...] [--mem MEM_C] [--min-kb KB] [--log LOG ...]
                                     [--baseline FILE] [--write-baseline]

OUT: a tools/pc/host_build.py output directory; its ssx3_host (Linux ELF), ssx3_server (the dedicated server) and
ssx3_host.exe (Windows PE) are read, whichever are there.
- Linux: the image ends at the end of its last writable LOAD segment (.bss), page aligned. The executable's .data /
  .bss must lie below the arena (host/plat/mem.c LayoutCheck), and the C library's brk heap starts right there.
- Windows: the image's `.arena` section starts right after .data / .bss; the arena is the part of it from ARENA_BASE
  up, so the section must start at or below ARENA_BASE (MemMapRam, host_win32.check_layout).
The arena's base and size come from MEM_C (host/plat/mem.c of the host tree that was built; default the fork's), and
tools/pc/host_win32.py's ARENA must agree with them, as its IMAGE_BASE must with MEM_C's (round B2; both hosts' base).
Static data (round B2): the five host/ and pc/ objects with the most .data + .bss (OUT/host/*.o, the Linux build's),
and the host/ and pc/ totals, so a round sees its own growth. An object whose static data grew by more than 256 KB
against the accepted baseline (tools/pc/layout_baseline.txt: KB per object of at least 16 KB; an object not listed
counts as 0) gets a WARNING line, not a failure: large host-only buffers belong on the heap (BOOT.md). After an
accepted growth: --write-baseline (from an -O0 build of the accepted tree).
--log: a Linux run's log (e.g. the classic race's): its start-up "[mem] game arena" line gives the brk heap's end when
the arena was mapped. That is reported, not gated: the arena's place is reserved before any constructor runs, so the
heap stops below it and the C library continues in mmap.
Round MEM1 (the arena past 64 MB: world cache tags far above it, include/world/wctag.h): the arena must end at or
below mem.c's GAME_LIMIT, and GAME_LIMIT at or below 0x08000000 (MEMSYS_validaddress's main memory); a Windows image
must end with room for its main stack below 0x10000000 (the hardware windows; LayoutCheck wants the stack below).
Prints a line per image; exits 1 when an image ends less than KB kilobytes (default 2048) below the arena, or when the
constants disagree, or on either MEM1 bound.
"""
import argparse
import os
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import FORK, HERE  # noqa: E402  (tools/pc/paths.py)
PAGE = 4096
BASELINE = HERE / "layout_baseline.txt"
BASELINE_MIN_KB = 16        # objects listed in the baseline
GROWTH_WARN_KB = 256        # a WARNING when one object's static data grew by more
MEMSYS_END = 0x08000000     # MEMSYS_validaddress: game memory 0x00100000-0x07FFFFFF
HW_WINDOWS = 0x10000000     # hwmap.c's hardware windows; mem.c LayoutCheck wants the main stack below


def arena(mem_c: Path):
    """host/plat/mem.c -> (ARENA_BASE, ARENA_SIZE in bytes)."""
    t = mem_c.read_text()
    base = re.search(r"^#define ARENA_BASE (0x[0-9A-Fa-f]+)u?\b", t, re.M)
    size = re.search(r"^#define ARENA_SIZE \((\d+)u \* 1024u \* 1024u\)", t, re.M)
    if not base or not size:
        sys.exit(f"layout: no ARENA_BASE / ARENA_SIZE in {mem_c}")
    return int(base.group(1), 16), int(size.group(1)) << 20


def game_limit(mem_c: Path):
    """host/plat/mem.c -> GAME_LIMIT (None in a host tree without one)."""
    m = re.search(r"^#define GAME_LIMIT (0x[0-9A-Fa-f]+)u?\b", mem_c.read_text(), re.M)
    return int(m.group(1), 16) if m else None


def pe_end(path: Path):
    """A PE32 image -> (ImageBase + SizeOfImage, SizeOfStackReserve): the image's end and its main stack's size."""
    b = path.read_bytes()[:4096]
    pe, = struct.unpack_from("<I", b, 0x3C)
    base, = struct.unpack_from("<I", b, pe + 24 + 28)
    size, = struct.unpack_from("<I", b, pe + 24 + 56)
    stack, = struct.unpack_from("<I", b, pe + 24 + 72)
    return base + size, stack


def image_base(mem_c: Path):
    """host/plat/mem.c -> IMAGE_BASE (None in a host tree before round B2, whose images started at 0x400000)."""
    m = re.search(r"^#define IMAGE_BASE (0x[0-9A-Fa-f]+)u?\b", mem_c.read_text(), re.M)
    return int(m.group(1), 16) if m else None


def elf_span(path: Path):
    """An i386 ELF executable -> (its first LOAD segment's address, the end of its last writable LOAD segment, page
    aligned)."""
    b = path.read_bytes()[:65536]
    if b[:4] != b"\x7fELF" or b[4] != 1:
        sys.exit(f"layout: {path} is not a 32-bit ELF")
    phoff, = struct.unpack_from("<I", b, 0x1C)
    phentsize, phnum = struct.unpack_from("<HH", b, 0x2A)
    start, end = None, 0
    for i in range(phnum):
        p_type, _, vaddr, _, _, memsz, flags, _ = struct.unpack_from("<8I", b, phoff + i * phentsize)
        if p_type == 1:                         # PT_LOAD
            start = vaddr if start is None else min(start, vaddr)
            if flags & 2:                       # PF_W
                end = max(end, vaddr + memsz)
    return start & ~(PAGE - 1), (end + PAGE - 1) & ~(PAGE - 1)


def pe_span(path: Path):
    """A PE32 image -> (its ImageBase, its `.arena` section's start or None without one)."""
    b = path.read_bytes()[:4096]
    pe, = struct.unpack_from("<I", b, 0x3C)
    nsec, = struct.unpack_from("<H", b, pe + 6)
    opt, = struct.unpack_from("<H", b, pe + 20)
    base, = struct.unpack_from("<I", b, pe + 24 + 28)
    for i in range(nsec):
        h = pe + 24 + opt + 40 * i
        if b[h:h + 8].rstrip(b"\0") == b".arena":
            return base, base + struct.unpack_from("<I", b, h + 12)[0]
    return base, None


def obj_static(path: Path) -> int:
    """An i386 ELF object's static data: the sizes of its writable allocated sections (.data*, .bss*, ...)."""
    b = path.read_bytes()
    if b[:4] != b"\x7fELF" or b[4] != 1:
        return 0
    shoff, = struct.unpack_from("<I", b, 0x20)
    shentsize, shnum = struct.unpack_from("<HH", b, 0x2E)
    total = 0
    for i in range(shnum):
        _, _, flags, _, _, size = struct.unpack_from("<6I", b, shoff + i * shentsize)
        if flags & 3 == 3:                      # SHF_WRITE | SHF_ALLOC
            total += size
    return total


def statics(out: Path) -> dict:
    """OUT/host/*.o (the Linux build's host/ and pc/ objects) -> {object name without .o: static data bytes}."""
    return {o.name[:-2]: obj_static(o) for o in sorted((out / "host").glob("*.o"))}


def read_baseline(path: Path) -> dict:
    """tools/pc/layout_baseline.txt -> {object: KB} ('#' comments)."""
    base = {}
    if path.exists():
        for line in path.read_text().splitlines():
            f = line.split("#")[0].split()
            if len(f) == 2:
                base[f[0]] = int(f[1])
    return base


def write_baseline(path: Path, sizes: dict):
    """The accepted static data per object (KB, objects of at least BASELINE_MIN_KB)."""
    rows = sorted(((s >> 10, n) for n, s in sizes.items() if s >> 10 >= BASELINE_MIN_KB), reverse=True)
    path.write_text("# tools/pc/layout_check.py: the accepted static data (.data + .bss) of each host/ and pc/ object"
                    f" of at least\n# {BASELINE_MIN_KB} KB, in KB, from an -O0 build of the accepted tree. A WARNING "
                    f"when one grows by more than {GROWTH_WARN_KB} KB.\n"
                    "# Rewrite after an accepted growth: python3 tools/pc/layout_check.py OUT --write-baseline\n"
                    + "".join(f"{n} {kb}\n" for kb, n in rows))


def report_statics(out: Path, base: dict) -> dict:
    """Prints the five largest host/ and pc/ objects' static data and the totals, and a WARNING line per object grown
    by more than GROWTH_WARN_KB against @p base. -> the sizes."""
    sizes = statics(out)
    if not sizes:
        return sizes
    top = sorted(sizes.items(), key=lambda kv: -kv[1])[:5]
    host = sum(s for n, s in sizes.items() if n.startswith("host_")) >> 10
    pc = sum(s for n, s in sizes.items() if n.startswith("pc_")) >> 10
    print(f"layout: {out.name} static data (.data + .bss): host/ {host:,} KB, pc/ {pc:,} KB; largest: "
          + ", ".join(f"{n} {s >> 10:,}" for n, s in top))
    for n, s in sorted(sizes.items()):
        was = base.get(n, 0)
        if base and (s >> 10) - was > GROWTH_WARN_KB:
            print(f"layout: WARNING: {out.name} {n}: static data {s >> 10:,} KB, {(s >> 10) - was:,} KB over the "
                  f"baseline's {was:,} KB{'' if n in base else ' (not listed)'}: host-only buffers belong on the "
                  "heap (notes/port/BOOT.md, Memory layout)")
    return sizes


def log_brk(path: Path):
    """A run's start-up line -> (brk heap end at start-up, at the arena's mapping), or None."""
    for line in path.read_text(errors="replace").splitlines():
        m = re.search(r"^\[mem\] game arena .*brk heap end (0x[0-9a-f]+) at start-up, (0x[0-9a-f]+) now", line)
        if m:
            return int(m.group(1), 16), int(m.group(2), 16)
    return None


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("out", type=Path, nargs="+", help="host_build.py output directories")
    ap.add_argument("--mem", type=Path, default=FORK / "host/plat/mem.c", help="the built tree's host/plat/mem.c")
    ap.add_argument("--min-kb", type=int, default=2048, help="the least room below the arena (default 2048 KB)")
    ap.add_argument("--log", type=Path, action="append", default=[], help="a Linux run's log (brk heap, reported)")
    ap.add_argument("--baseline", type=Path, default=BASELINE, help="the accepted static data per object")
    ap.add_argument("--write-baseline", action="store_true", help="write the first OUT's static data as the baseline")
    a = ap.parse_args()
    base, size = arena(a.mem)
    want_base = image_base(a.mem)
    bad = 0
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import host_win32
    if tuple(host_win32.ARENA) != (base, base + size):
        print(f"layout: FAIL: tools/pc/host_win32.py ARENA {host_win32.ARENA[0]:#x}..{host_win32.ARENA[1]:#x} "
              f"differs from {a.mem.name}'s {base:#x}..{base + size:#x}")
        bad = 1
    if want_base is not None and host_win32.IMAGE_BASE != want_base:
        print(f"layout: FAIL: tools/pc/host_win32.py IMAGE_BASE {host_win32.IMAGE_BASE:#x} differs from "
              f"{a.mem.name}'s {want_base:#x} (which sizes the Windows image's .arena section)")
        bad = 1
    limit = game_limit(a.mem)
    if limit is not None and (base + size > limit or limit > MEMSYS_END):
        print(f"layout: FAIL: the arena {base:#x}..{base + size:#x} must end at or below GAME_LIMIT {limit:#x}, and "
              f"GAME_LIMIT at or below {MEMSYS_END:#x} (MEMSYS_validaddress)")
        bad = 1
    seen = 0
    for out in a.out:
        tag = out.name
        for name, kind in (("ssx3_host", "linux"), ("ssx3_server", "server"), ("ssx3_host.exe", "win32")):
            exe = out / name
            if not exe.exists():
                continue
            seen += 1
            start, end = pe_span(exe) if kind == "win32" else elf_span(exe)
            if end is None:
                print(f"layout: {tag} {kind}: no .arena section (a host tree before round W0)")
                continue
            if kind == "win32":
                img_end, stack = pe_end(exe)
                high = img_end + stack > HW_WINDOWS
                bad |= high
                print(f"layout: {'FAIL: ' if high else ''}{tag} win32: the image ends at {img_end:#x}; with its "
                      f"{stack >> 20} MB main stack after it, {(HW_WINDOWS - img_end - stack) >> 20} MB below "
                      f"{HW_WINDOWS:#x}")
            room = (base - end) // 1024
            low = room < a.min_kb
            moved = want_base is not None and start != want_base
            bad |= low | moved
            print(f"layout: {'FAIL: ' if low or moved else ''}{tag} {kind}: the image {start:#x}..{end:#x}, "
                  f"{room:,} KB below the arena at {base:#x} ({size >> 20} MB)"
                  f"{f'; under {a.min_kb:,} KB' if low else ''}"
                  f"{f'; not at IMAGE_BASE {want_base:#x}' if moved else ''}")
    accepted = read_baseline(a.baseline)
    for i, out in enumerate(a.out):
        sizes = report_statics(out, {} if a.write_baseline else accepted)
        if a.write_baseline and i == 0 and sizes:
            write_baseline(a.baseline, sizes)
            print(f"layout: baseline written: {os.path.relpath(a.baseline)} ({len(accepted)} objects before)")
    for log in a.log:
        if not log.exists():
            continue
        brk = log_brk(log)
        if brk:
            print(f"layout: {log.parent.name} run: brk heap {brk[0]:#x} at start-up, {brk[1]:#x} when the arena was "
                  f"mapped ({(base - brk[1]) // 1024:,} KB below it; the heap continues in mmap)")
    if not seen:
        print("layout: FAIL: no host image in " + ", ".join(str(o) for o in a.out))
        return 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
