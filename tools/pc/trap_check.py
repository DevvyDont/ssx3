#!/usr/bin/env python3
"""trap_check: functions in a host binary that contain a trap (ud2), which clang emits where C++ code would be
undefined behaviour at run time.

    python3 tools/pc/trap_check.py OUT/ssx3_host [--baseline FILE] [-v]

The game units compile with -w (host_compile.py, host_win32.py), which also hides -Wreturn-type, and making that one
warning an error needs -Wno-everything, which silences clang's default-error diagnostics too. So the check runs on
the linked binary instead. At -O0 clang compiles a value-returning C++ function that flows off its end to
`jmp L; L: ud2` (race boot RACE.md, patch 16: four such helpers trapped). The complete-object (D1) and deleting (D0)
destructors of abstract classes are excluded: an abstract class is never a complete object, so clang emits a trap
for those two variants by design, and they can never run.

Data in code is skipped (round V1): a jump table the linker leaves inside a function's .text range (llvm-mingw's
i686 libunwind: `jmp *0x7e0ea4(,%eax,4)` in DwarfInstructions<...>::evaluateExpression) is disassembled like code,
and a table entry whose address bytes hold 0f 0b reads as ud2, so the count moved with the layout of each build.
Every `0xADDR(,%reg,4)` operand whose ADDR lies in its own function marks a table there: the 4-byte words from ADDR
on that are addresses inside the function. A ud2 that starts in such a table is data, not a trap.

Prints the count and, with -v or when it grows past the baseline, the functions. Exit 1 when the count is above
the baseline (default 0).
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

FUNC = re.compile(r"^([0-9a-f]+) <(.+)>:$")
LINE = re.compile(r"^\s*([0-9a-f]+):\t((?:[0-9a-f]{2} )+)\s*(?:\t(.*))?$")
TABLE = re.compile(r"0x([0-9a-f]+)\(,%e[a-z]{2},4\)")
# PE (mingw) names carry one more leading _; at -O2 (notes/port/O2.md) the this-adjusting thunks (_ZThn / _ZTv)
# inline the abstract-class destructor they call, so they hold its trap too
ABSTRACT_DTOR = re.compile(r"^_?_Z(?:N|T[hv]\S*?_N).*D[01]Ev$")


def table_ranges(start: int, end: int, code: dict, bases: set) -> list:
    """-> the (first, last) address ranges of the jump tables at @p bases inside the function [@p start, @p end):
    the 4-byte little-endian words from a base on, while each is an address inside the function (@p code: the
    function's bytes by address)."""
    ranges = []
    for b in sorted(bases):
        a = b
        while a + 4 <= end and all(a + k in code for k in range(4)):
            w = code[a] | code[a + 1] << 8 | code[a + 2] << 16 | code[a + 3] << 24
            if not start <= w < end:
                break
            a += 4
        if a > b:
            ranges.append((b, a))
    return ranges


def trapping_functions(binary: Path, skipped: list = None) -> list:
    """-> the sorted names of the functions in @p binary that contain ud2, abstract-class D0 / D1 excluded, and a ud2
    in a jump table inside its function (data) not counted; those go to @p skipped as (function, address)."""
    dis = subprocess.run(["objdump", "-d", str(binary)], capture_output=True, text=True, check=True).stdout
    found = set()
    fn, start, code, bases, traps = None, 0, {}, set(), []

    def close(end: int):
        if fn is None or not traps or ABSTRACT_DTOR.match(fn):
            return
        data = table_ranges(start, end, code, {b for b in bases if start <= b < end})
        for t in traps:
            if any(lo <= t < hi for lo, hi in data):
                if skipped is not None:
                    skipped.append((fn, t))
            else:
                found.add(fn)

    for ln in dis.splitlines():
        m = FUNC.match(ln)
        if m:
            close(int(m.group(1), 16))
            fn, start, code, bases, traps = m.group(2), int(m.group(1), 16), {}, set(), []
            continue
        m = LINE.match(ln)
        if not m or fn is None:
            continue
        addr = int(m.group(1), 16)
        for k, b in enumerate(m.group(2).split()):
            code[addr + k] = int(b, 16)
        insn = m.group(3) or ""
        if insn.startswith("ud2"):
            traps.append(addr)
        for t in TABLE.finditer(insn):
            bases.add(int(t.group(1), 16))
    close(max(code) + 1 if code else start)
    return sorted(found)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("binary", type=Path)
    ap.add_argument("--baseline", type=Path, help="a file holding the accepted count (default 0)")
    ap.add_argument("-v", action="store_true", help="list the functions")
    a = ap.parse_args()
    skipped = []
    fns = trapping_functions(a.binary, skipped)
    base = int(a.baseline.read_text().split()[0]) if a.baseline and a.baseline.exists() else 0
    print(f"traps: {len(fns)} functions with ud2 (abstract-class D0 / D1 excluded; baseline {base})"
          + (f"; {len(skipped)} ud2 in jump tables (data) skipped" if skipped else ""))
    if a.v or len(fns) > base:
        for f in fns:
            print(f"  {f}")
    if a.v:
        for f, t in skipped:
            print(f"  data, not a trap: {t:#x} in {f}")
    return 1 if len(fns) > base else 0


if __name__ == "__main__":
    sys.exit(main())
