#!/usr/bin/env python3
"""arena_scan.py: the "nothing host-owned inside the arena" check (round N0E, notes/online/ROLLBACK_HOST.md).

    python3 tools/pc/arena_scan.py --dump DIR [--dump2 DIR2] --exe EXE --objs BUILD [--brief]

DIR: an SSX3_ARENA_DUMP=TICK:DIR run's arena.bin / arena.txt (host/plat/mem.c PlatArenaDump). EXE: that run's host
executable (Linux ELF or Windows PE). DIR2: the same run again with SSX3_HEAPSHIFT=1024 (the differential scan, the
check proper). BUILD: its host_build.py --out directory (host/ holds the host_* / pc_* objects,
hc/obj and hc/replaced the game's). The dump stays in scratch (it is game memory: never commit or upload it).

The scan walks the game heap (dlmalloc 2.7 in the arena: chunks from the heap's start to malloc_state.top; free chunks,
fastbins included, are skipped: their bytes are stale) and classifies every aligned word of every allocated chunk:
- host vtable: the vptr of an object of a class defined in host/ or pc/ (its vtable symbol is defined only there),
  except the --allow classes (game data only: cPCGridMesh keeps the game's vertices; listed apart);
- host resource handle: with --dump2, a word that differs between the two runs, i.e. depends on where the host's
  heap, mmaps or DLLs lie (a host-heap buffer, a D3D / SDL object, a thread or file handle); without it, a 4-aligned
  pointer into the host's heap (candidates only, Linux: packed data can look like one; on Windows, where private
  memory lies all over the address space, use --dump2). Words pointing into a registered
  PlatHostObjectAlloc object (a persistent host singleton) are listed apart: allowed (keep them out of state hashes);
- game-stored stack address: a differing word that points into a thread stack (the game keeps such addresses, as on
  the PS2);
- host data / code: a pointer to a host/ or pc/ global or function (static, harmless to a restore: counted).
Each hit is attributed to its chunk's object: the class of the nearest vptr at or before it in the chunk.
Exit 0 when no host resource handle and no (non-allowed) host vtable is found (the check passes), 1 otherwise.
"""
import argparse
import bisect
import collections
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import DEPS  # noqa: E402  (tools/pc/paths.py)
LLVM_NM = DEPS / "llvm-mingw/bin/llvm-nm"     # (PE symbols; tools/pc/fetch_deps.sh)


def nm(paths, pe):
    """-> [(addr, size, type, name)] of the defined symbols in @p paths (one nm call per 400 files)."""
    out = []
    tool = [str(LLVM_NM)] if pe else ["nm"]
    paths = [str(p) for p in paths]
    for i in range(0, len(paths), 400):
        r = subprocess.run(tool + ["-S", "--defined-only", "-A"] + paths[i:i + 400], capture_output=True,
                           text=True, errors="replace")
        for ln in r.stdout.splitlines():
            m = re.match(r"(.*?):\s*([0-9a-f]+)\s+(?:([0-9a-f]+)\s+)?(\S)\s+(\S+)$", ln)
            if m:
                name = m.group(5)
                if pe and name.startswith("_"):
                    name = name[1:]
                out.append((int(m.group(2), 16), int(m.group(3) or "0", 16), m.group(4), name, m.group(1)))
    return out


def demangle(names):
    r = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True)
    return dict(zip(names, r.stdout.splitlines()))


def regions(txt):
    """-> [(lo, hi, kind)] from the dump's map: kind 'heap' (host heap), 'stack', 'image', 'arena', 'other'."""
    out = []
    for ln in txt:
        m = re.match(r"map ([0-9a-f]+)-([0-9a-f]+) (\S+) \S+ \S+ \S+\s*(.*)", ln)
        if m:
            lo, hi, perm, name = int(m.group(1), 16), int(m.group(2), 16), m.group(3), m.group(4).strip()
            if name == "[heap]" or (not name and perm == "rw-p"):
                kind = "heap"
            elif name.startswith("[stack"):
                kind = "stack"
            elif "memfd:ee-" in name:
                kind = "game"
            else:
                kind = "other"
            out.append((lo, hi, kind))
            continue
        m = re.match(r"vq ([0-9a-f]+) ([0-9a-f]+) ([0-9a-f]+) state (\S+) type (\S+) protect (\S+)\s*(.*)", ln)
        if m:
            lo, hi = int(m.group(1), 16), int(m.group(2), 16)
            state, typ, prot = int(m.group(4), 16), int(m.group(5), 16), int(m.group(6), 16)
            if state != 0x1000:                 # not committed
                kind = "other"
            elif typ == 0x20000 and prot in (0x04, 0x40):   # MEM_PRIVATE, read-write
                kind = "heap"
            elif typ == 0x1000000:
                kind = "image"
            else:
                kind = "other"
            out.append((lo, hi, kind))
    return sorted(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--dump", required=True)
    ap.add_argument("--exe", required=True)
    ap.add_argument("--objs", required=True)
    ap.add_argument("--dump2", help="a second dump of the same lockstep run with the host heap moved "
                    "(SSX3_HEAPSHIFT=1024): the words that differ are the host-dependent ones")
    ap.add_argument("--allow", default="cPCGridMesh,cNullGridMesh",
                    help="host classes whose objects hold only game data and stay in the arena (comma separated)")
    ap.add_argument("--brief", action="store_true", help="the summary only")
    a = ap.parse_args()
    d = Path(a.dump)
    txt = (d / "arena.txt").read_text(errors="replace").splitlines()
    kv = {ln.split()[0]: int(ln.split()[1], 16) for ln in txt if re.match(r"[a-z]+ 0x[0-9a-f]+$", ln)}
    mem = (d / "arena.bin").read_bytes()
    mem2 = (Path(a.dump2) / "arena.bin").read_bytes() if a.dump2 else None
    base = kv["base"]
    pe = Path(a.exe).read_bytes()[:2] == b"MZ"

    # the executable's symbols, and which are host/pc's (defined in host_* / pc_* objects and in no game object)
    syms = sorted((s for s in nm([a.exe], pe) if s[2] not in "Uw"), key=lambda s: s[0])
    for i, s in enumerate(syms):                # PE symbols carry no size: up to the next symbol
        if not s[1] and i + 1 < len(syms):
            syms[i] = (s[0], syms[i + 1][0] - s[0]) + s[2:]
    build = Path(a.objs)
    hostobjs = sorted((build / "host").glob("*.o"))
    gameobjs = sorted((build / "hc/obj").glob("*.o")) + sorted((build / "hc/replaced").glob("*.o"))
    hostnames = {s[3] for s in nm(hostobjs, False)}
    gamenames = {s[3] for s in nm(gameobjs, False)}
    hostonly = hostnames - gamenames
    addrs = [s[0] for s in syms]

    def symbol(v):
        i = bisect.bisect_right(addrs, v) - 1
        if i >= 0:
            s = syms[i]
            if s[0] <= v < s[0] + max(s[1], 4):
                return s
        return None

    hostobj = []
    for ln in txt:
        m = re.match(r"hostobj (0x[0-9a-f]+) (0x[0-9a-f]+) (0x[0-9a-f]+) (\S+)", ln)
        if m:
            hostobj.append((int(m.group(1), 16), int(m.group(1), 16) + int(m.group(2), 16), m.group(4)))
    regs = regions(txt)
    rlo = [r[0] for r in regs]

    def region(v):
        i = bisect.bisect_right(rlo, v) - 1
        return regs[i][2] if i >= 0 and v < regs[i][1] else None

    def word(addr):
        return struct.unpack_from("<I", mem, addr - base)[0]

    def word2(addr):
        return struct.unpack_from("<I", mem2, addr - base)[0] if addr - base + 4 <= len(mem2) else None

    # dlmalloc's chunks: first chunk at the heap's start (or +8 for 16-byte payload alignment), up to top
    state, top = kv["state"], None
    top = word(state + 0x30)
    free = set()
    for i in range(11):                         # fastbins: free, though their successors say "in use"
        c, n = word(state + 4 + 4 * i), 0
        while c and base <= c < base + len(mem) and n < 100000:
            free.add(c)
            c, n = word(c + 8), n + 1
    chunks = None
    for start in (kv["heap"], kv["heap"] + 8):
        p, out = start, []
        while base <= p < top and p + 8 <= base + len(mem):
            size = word(p + 4) & ~7
            if size < 16 or p + size > top:
                break
            out.append((p, size))
            p += size
        if p == top:
            chunks = out
            break
    if chunks is None:
        sys.exit("arena_scan: the chunk walk did not reach malloc_state.top (not a dlmalloc 2.7 heap?)")
    used = []
    for i, (p, size) in enumerate(chunks):
        nxt = chunks[i + 1][0] if i + 1 < len(chunks) else top
        inuse = word(nxt + 4) & 1
        if inuse and p not in free:
            used.append((p, size))

    vt = {}                                     # vtable symbol name -> host?
    hits = collections.defaultdict(list)        # category -> [(addr, value, owner, detail)]
    counts = collections.Counter()
    for p, size in used:
        owner = None
        for addr in range(p + 8, p + size, 4):
            v = word(addr)
            if v < 0x10000 or base <= v < kv["end"] or base + 0x20000000 <= v < kv["end"] + 0x30000000:
                continue
            s = symbol(v)
            # a vptr: 4-aligned, past the offset-to-top and RTTI words; PE symbols have no size, so there only the
            # primary vtable's address point (+8) counts
            if s and s[3].startswith("_ZTV") and v % 4 == 0 and (v == s[0] + 8 if pe else v >= s[0] + 8):
                owner = s[3]
                if s[3] in hostonly:
                    cls = s[3]
                    allowed = any(re.search(r"\d" + re.escape(c) + r"E?$", cls) for c in a.allow.split(","))
                    hits["host vtable, game data (allowed)" if allowed else "host vtable"].append((addr, v, cls, "", p))
                else:
                    counts["game vtable"] += 1
                continue
            if s:
                if s[3] in hostonly:
                    cat = "host code pointer" if s[2] in "Tt" else "host data pointer"
                    hits[cat].append((addr, v, owner, s[3], p))
                else:
                    counts["game data / code pointer"] += 1
                continue
            ho = next((h for h in hostobj if h[0] <= v < h[1]), None)
            if ho:
                if mem2 is None or word2(addr) != v:     # (a word equal in both runs only looks like one)
                    hits["registered host object pointer"].append((addr, v, owner, ho[2], p))
                continue
            kind = region(v)
            if mem2 is not None:
                if word2(addr) != v:
                    cat = "game-stored stack address" if kind == "stack" else "host resource handle"
                    hits[cat].append((addr, v, owner, f"{kind} / second run {word2(addr):#x}", p))
            elif kind == "heap" and v % 4 == 0:
                hits["host resource handle"].append((addr, v, owner, "candidate (no second run)", p))
            elif kind in ("stack", "other", "image"):
                counts[f"pointer-like into {kind}"] += 1
    names = sorted({h[2] for hs in hits.values() for h in hs if h[2]} | {h[3] for hs in hits.values()
                                                                       for h in hs if h[3]})
    dm = demangle(names) if names else {}
    sym = lambda n: dm.get(n, n).replace("vtable for ", "") if n else "?"
    print(f"arena_scan: {len(used)} allocated chunks of {len(chunks)} ({kv['heap']:#x}..{top:#x}); "
          f"{len(hostobj)} registered host objects")
    bad = 0
    for cat in ("host vtable", "host resource handle", "host vtable, game data (allowed)", "game-stored stack address",
                "registered host object pointer", "host data pointer", "host code pointer"):
        hs = hits.get(cat, [])
        if cat in ("host vtable", "host resource handle"):
            bad += len(hs)
        key = lambda h: (sym(h[2]), "" if cat in ("host resource handle", "game-stored stack address") else sym(h[3]))
        by = collections.Counter(key(h) for h in hs)
        print(f"  {cat}: {len(hs)}" + ("" if hs else ""))
        if not a.brief:
            for (o, det), n in by.most_common(25):
                ex = next(h for h in hs if key(h) == (o, det))
                print(f"    {n:6d}  in {o}{'  -> ' + det if det else ''}  (e.g. word {ex[0]:#x} = {ex[1]:#x}, "
                      f"chunk {ex[4]:#x})")
    if mem2 is not None:
        diff = sum(1 for i in range(0, min(len(mem), len(mem2)) - 3, 4) if mem[i:i + 4] != mem2[i:i + 4])
        print(f"  (words that differ between the two runs, anywhere in the dump: {diff}; arena sizes "
              f"{len(mem):#x} / {len(mem2):#x})")
    for k, n in sorted(counts.items()):
        print(f"  ({k}: {n})")
    print("arena_scan: " + ("CLEAN: no host resource handle and no host object in the arena (allowed: game-data "
                            f"classes {a.allow})" if not bad else
                            f"FOUND {bad} host resource handles / host objects in the arena"))
    return 0 if not bad else 1


if __name__ == "__main__":
    sys.exit(main())
