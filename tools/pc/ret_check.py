#!/usr/bin/env python3
"""Return-type puns: call sites that read a function's result as another type than its definition returns.

    python3 tools/pc/ret_check.py OUT/win/ll > ret_puns.tsv     # OUT: a host_build.py --target win32 build

Reads the win32 build's per-unit IR (OUT/win/ll/*.fix.ll: names fixed, before widen_returns) and prints one line per
(function, caller unit, call type): the definition's return type and unit, and the type the call reads. sret
mismatches would show as "sret" on one side only (none at fork b165e06f). The bulk (2026-12-03: 514 rows) is
bool / char / short definitions called as int (def i1 / i8 / i16, call i32), plus int vs pointer puns, which
are harmless on i386. The narrow-to-int rows are the ones the host depends on the callee widening for (clang 18
does, clang 23 does not: host_win32.widen_returns): each is a source declaration to correct (the caller's prototype
should say bool / char / short, or the definition int). Results that callers ignore, and void definitions read as
values (the same garbage on every target), are not listed.
"""
import collections
import glob
import re
import sys
DEF = re.compile(r'^define [^@]*?(\S+) @("[^"]+"|[\w.$]+)\((.*)\)[^)]*\{')
CALL = re.compile(r'(?:call|invoke) (?:[a-z_]+ )*?(void|i\d+|float|double|ptr|<[^>]+>|\{[^}]*\}|%[\w.]+) '
                  r'(?:\([^)]*\) )?@("[^"]+"|[\w.$]+)\(')
DBG = re.compile(r'!dbg !(\d+)')
defs = {}
calls = collections.defaultdict(list)
for f in sorted(glob.glob(sys.argv[1] + '/*.fix.ll')):
    unit = f.rsplit('/', 1)[1][:-7]
    for line in open(f, errors='replace'):
        if line.startswith('define '):
            m = DEF.match(line)
            if m:
                ret, name, params = m.groups()
                defs[name] = (ret, 'sret' in params.split(',')[0], unit)
        elif 'call ' in line or 'invoke ' in line:
            for m in CALL.finditer(line):
                ret, name = m.groups()
                rest = line[m.end():]
                first = rest.split(',')[0]
                calls[name].append((ret, 'sret' in first, unit))
out = collections.Counter()
rows = []
for name, cs in calls.items():
    if name not in defs:
        continue
    dret, dsret, dunit = defs[name]
    for cret, csret, cunit in cs:
        if (cret, csret) != (dret, dsret) and (dsret or csret or dret != cret):
            if dret == 'void' and cret != 'void' and not dsret and not csret:
                continue        # caller reads a result the callee never sets: same on Linux
            if cret == 'void' and not dsret and not csret:
                continue        # result ignored
            rows.append((name, dret, dsret, dunit, cret, csret, cunit))
seen = set()
for r in rows:
    k = (r[0], r[4], r[5], r[6])
    if k in seen:
        continue
    seen.add(k)
    print('%s\tdef %s%s (%s)\tcall %s%s (%s)' % (r[0], r[1], ' sret' if r[2] else '', r[3],
                                                 r[4], ' sret' if r[5] else '', r[6]))
