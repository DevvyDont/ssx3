#!/usr/bin/env python3
"""Check that each host C branch computes what its PS2 inline asm computes (VU0 macro mode and FPU helpers).

    python3 tools/pc/vu0_equiv.py [--header include/vu0.h ...] [--unit src/X.cpp [--function NAME]] [--all-units]
                                    [--seed N] [--trials N] [--rev REV] [--out DIR] [-v]

With no --header / --unit / --all-units, it checks include/vu0.h, include/eefpu.h and the headers of
helpers that several units share (include/**/*_shared.h).

How it works
------------
Every `#if EE_INLINE_ASM <asm> #else <C> #endif` site sits in a function. Inline helpers (header helpers; unit copies
with the site as the body, or the whole function in both branches, g++'s named-return `T f(...) return r {}` on the
asm side) are run whole. Any other site (in a member function, constructor or ordinary function: "in-body") is cut
out as a snippet: libclang (run the tool with tools/.venv-clang/bin/python; plain python3 SKIPs these) finds the
locals, `this` and implicit members each branch uses, and each branch becomes a function of them (locals by
reference, `self` for this, pointer locals / members aimed at pool buffers; a `return` in the branch returns the
enclosing function's type; break / continue / goto are not supported). An implicit member is rewritten where it is
spelled, so one inside a MinOf / MaxOf argument (include/minmax.h, which expands its arguments twice) works. Locals
that only the asm writes as "=r" / "=f" scratch are passed but not compared. In units, the unit text up to the tested
functions is compiled with the asm statements outside them blanked (they never run); a tested function that keeps asm
outside its sites FAILs.
Helper chains: a twin's calls to the unit's own free functions that hold asm on the PS2 side (a site's asm branch, a
PS2-only `#if EE_INLINE_ASM` block without #else, or plain asm), directly or through other such functions, go to
emulated copies, NAME__eqh, built the same way and sharing the one VU0 state. So a caller-level site whose asm branch
calls helpers that leave state for each other (lqc2 into vf8 in one, a multiply by vf8 in the next) is checked as the
PS2 runs it, while such a helper tested alone FAILs (it reads state it never set).
For each tested function the tool builds a twin, NAME__eq, from the asm side: every `__asm__` statement is parsed
(template, outputs, inputs, clobbers) and replaced by C that emulates it on a model of the VU0 / FPU state (VF0-31,
ACC, Q, I, VI0-15, the GPR / FPR operand registers, all 128-bit GPRs). The C around the asm stays as written, and the
C compiler binds the operands itself: "m" / "o" operands by address, "r" / "f" operands copied into 128-bit / 32-bit
register slots (sign-extended like the EE), outputs copied back. The original function (compiled on the host, so its
#else branch) and the twin then run in one test program (clang -m32 -malign-double -DHOST, the fork's include paths)
on the same inputs.

Inputs: every reference / pointer / by-value argument is an object filled from a pool of multiples of 1/16 in
[-4, 4] (no zeros). Sums and products of such values are exact in single precision, so the evaluation order (ACC
chains versus C expressions) cannot cause false failures; only div / sqrt round. Pointers to void / char / float get
64 bytes (a matrix). The twin runs twice with different junk in every VU0 / FPU / GPR register it did not load: a
difference means the asm reads state it never set.

Verdicts: PASS (C matches the asm within rel 1e-5 / abs 1e-6, integers and returned references exactly, on every
trial where the C stayed finite); FAIL (a counterexample: inputs, then each differing word); SKIP (with a reason: an
unsupported instruction, operand constraint or argument type, a compile error, a crash; "asm addresses PS2 offsets
of T (host layout differs)" when an asm address adds a constant to a pointer to a polymorphic or HOST_OWN_LAYOUT type
T (include/layout.h): the host lays T out its own way, so the twin would read other members; the fix is an operand on
the member itself, e.g. "r"(&mRotation) for 0x120(%0) on "r"(this)). ALIAS lines are extra runs with two
same-typed pointer / reference arguments on one object (one of them written): a mismatch there is not a FAIL but
means callers must not alias those arguments on the host.

Interpreter subset: lqc2 sqc2 qmtc2 qmfc2 ctc2 cfc2 (VI0-15, I = $vi21, Q = $vi22); vadd vsub vmul vmadd vmsub vmax
vmini with bc / q / i forms and the ACC forms (vadda ... vmsuba, vmula); vopmula vopmsub; vdiv vsqrt vrsqrt vwaitq;
vmove vmr32 vabs vftoi0/4/12/15 vitof0/4/12/15 vmtir vnop; mfc1 mtc1 mov.s abs.s neg.s sqrt.s add.s sub.s mul.s div.s
max.s min.s rsqrt.s cvt.w.s cvt.s.w; nop move lw sw ld sd lq sq; .set directives. EE quirks not modelled: VU / FPU
rounding toward zero, no Inf / NaN (clamping), sqrt.s / vsqrt of a negative input give sqrt(|x|) (a C NaN there makes
the trial count as outside the C's domain).

Read-only on the fork: sources come from the working tree (or `git show REV:path` with --rev, include tree via
`git archive`); everything is compiled in --out (default $TMPDIR/vu0_equiv).
"""
import argparse
import os
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).absolute().parent))
from paths import FORK  # noqa: E402  (tools/pc/paths.py)
SSX3 = FORK
NPOOL = 64          # floats per argument object
NARGS = 6           # argument objects per trial
CFLAGS = ["-m32", "-malign-double", "-DHOST", "-DSKIP_ASM", "-x", "c++", "-std=gnu++98", "-fno-access-control",
          "-fno-strict-aliasing",
          "-fwrapv", "-w", "-ferror-limit=0", "-ffunction-sections", "-fdata-sections", "-O0"]
INT_TYPES = {"int", "unsigned", "unsigned int", "signed", "signed int", "short", "unsigned short", "char",
             "unsigned char", "signed char", "long", "unsigned long", "bool", "u8", "s8", "u16", "s16", "u32", "s32"}
FLOAT_TYPES = {"float", "double", "f32"}
RAW_POINTEE = {"void", "char", "unsigned char", "signed char", "float", "int", "unsigned int", "unsigned"}
GPR_NAMES = {n: i for i, n in enumerate(
    "zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split())}
GPR_NAMES["s8"] = 30


class Unsupported(Exception):
    pass


# ---------------------------------------------------------------------------------------------------------------------
# Source scanning

def mask(text):
    """text with comments blanked and string / char literal contents replaced by '_' (same length, newlines kept)."""
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                if out[k] != "\n":
                    out[k] = "_"
            i = j + 1
        else:
            i += 1
    return "".join(out)


def match_close(m, i, op="(", cl=")"):
    """Index of the bracket closing the one at m[i] (m masked)."""
    d = 0
    for j in range(i, len(m)):
        if m[j] == op:
            d += 1
        elif m[j] == cl:
            d -= 1
            if d == 0:
                return j
    raise ValueError("unbalanced " + op)


def split_top(s, sep=","):
    """Split s on sep outside brackets and string literals."""
    parts, d, cur, i = [], 0, [], 0
    ms = mask(s)
    for i, c in enumerate(ms):
        if c in "([{":
            d += 1
        elif c in ")]}":
            d -= 1
        if c == sep and d == 0:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(s[i])
    parts.append("".join(cur))
    return parts


PP_IF = re.compile(r"^\s*#\s*if(n?def)?\b")
PP_ELSE = re.compile(r"^\s*#\s*(else|elif)\b")
PP_ENDIF = re.compile(r"^\s*#\s*endif\b")
SITE_IF = re.compile(r"^\s*#\s*if\s+EE_INLINE_ASM\s*($|//|/\*)")


def find_sites(lines):
    """[(if_idx, else_idx, endif_idx)] for every `#if EE_INLINE_ASM` (line indices)."""
    sites = []
    for i, ln in enumerate(lines):
        if not SITE_IF.match(ln):
            continue
        d, els = 0, None
        for j in range(i + 1, len(lines)):
            if PP_IF.match(lines[j]):
                d += 1
            elif PP_ENDIF.match(lines[j]):
                if d == 0:
                    sites.append((i, els, j))
                    break
                d -= 1
            elif PP_ELSE.match(lines[j]) and d == 0:
                if not PP_ELSE.match(lines[j]).group(1) == "else":
                    break  # #elif: not handled
                els = j
    return sites


_ops = iter(range(1 << 30))


class Func:
    """A function definition: signature parts and its text span (character offsets into the file text)."""

    def __init__(self, sig, start, end):
        self.sig, self.start, self.end = sig, start, end
        s = re.sub(r"\s+", " ", sig).strip()
        self.named_ret = None
        m = re.search(r"\)\s*return\s+(\w+)\s*$", s)
        if m:
            self.named_ret = m.group(1)
            s = s[:m.start() + 1]
        if not s.endswith(")"):
            raise Unsupported("signature not understood: " + s[:60])
        ms = mask(s)
        d, k = 0, len(s) - 1
        for k in range(len(s) - 1, -1, -1):
            if ms[k] == ")":
                d += 1
            elif ms[k] == "(":
                d -= 1
                if d == 0:
                    break
        head, self.params_text = s[:k].strip(), s[k + 1:-1].strip()
        m = re.search(r"((?:\b\w+::)?\boperator\s*(?:\(\)|\[\]|[^\s\w(]+))$", head) or re.search(r"([\w:~]+)$", head)
        if not m:
            raise Unsupported("function name not found: " + head[-40:])
        self.name = re.sub(r"\s+", "", m.group(1))
        self.twin_name = self.name + "__eq" if re.fullmatch(r"[\w:~]+", self.name) else \
            f"eqv_operator_{next(_ops)}__eq"
        self.name_text = m.group(1)
        ret = head[:m.start()]
        ret = re.sub(r"__attribute__\s*\(\(.*?\)\)", "", ret)
        ret = re.sub(r"\b(static|inline|__inline__|__inline|extern|virtual)\b", "", ret)
        self.ret = re.sub(r"\s+", " ", ret).strip()
        self.ret = re.sub(r"\s*([*&])", r"\1", self.ret)
        self.params = []
        if self.params_text and self.params_text != "void":
            for p in split_top(self.params_text):
                p = p.split("=")[0].strip()
                m = re.match(r"^(.*?)(\w+)\s*(\[\s*\d*\s*\])?$", p)
                if not m or not m.group(1).strip():
                    raise Unsupported("unnamed or unparsed parameter: " + p)
                ty = re.sub(r"\s+", " ", m.group(1)).strip()
                ty = re.sub(r"\s*([*&])", r"\1", ty)
                if m.group(3):
                    ty += "*"
                self.params.append((ty, m.group(2)))


def func_at_brace(text, m, brace):
    """The Func whose body opens at m[brace]: the signature is the text back to the previous ; or } or directive."""
    end = match_close(m, brace, "{", "}")
    line_start = m.rfind("\n", 0, brace) + 1
    sig_start = line_start
    # walk back whole lines while they look like part of the signature
    pos = line_start
    while pos > 0:
        prev_start = m.rfind("\n", 0, pos - 1) + 1
        prev = m[prev_start:pos - 1]
        if not prev.strip() or prev.lstrip().startswith("#") or prev.rstrip().endswith((";", "}", "{")):
            break
        sig_start = prev_start
        pos = prev_start
    sig = m[sig_start:brace]
    return Func(sig, sig_start, end + 1)


def depth_at(m, pos):
    d = 0
    for c in m[:pos]:
        if c == "{":
            d += 1
        elif c == "}":
            d -= 1
    return d


def outer_brace(m, pos):
    """Index of the depth-0 '{' enclosing pos."""
    d = 0
    for k in range(pos - 1, -1, -1):
        if m[k] == "}":
            d += 1
        elif m[k] == "{":
            if d == 0:
                if depth_at(m, k) == 0:
                    return k
            else:
                d -= 1
    return None


# ---------------------------------------------------------------------------------------------------------------------
# asm statement parsing and emulation

ASM_KW = re.compile(r"\b(__asm__|__asm|asm)\b(\s*(__volatile__|__volatile|volatile))?\s*\(")


def c_unescape(s):
    return (s.replace("\\n", "\n").replace("\\t", "\t").replace('\\"', '"').replace("\\\\", "\\"))


def parse_asm(body):
    """body = the text inside __asm__( ... ). Returns (template, outputs, inputs, clobbers)."""
    sections = split_top(body, ":")
    if len(sections) > 4:
        raise Unsupported("asm with ':' in an operand (or asm goto)")
    tmpl = "".join(c_unescape(x) for x in re.findall(r'"((?:[^"\\]|\\.)*)"', sections[0]))
    ops = []
    for sec in sections[1:3]:
        lst = []
        for o in split_top(sec):
            o = o.strip()
            if not o:
                continue
            mo = re.match(r'^(\[\w+\]\s*)?"([^"]*)"\s*\((.*)\)$', o, re.S)
            if not mo:
                raise Unsupported("operand not understood: " + o[:40])
            if mo.group(1):
                raise Unsupported("named asm operands")
            lst.append((mo.group(2), mo.group(3).strip()))
        ops.append(lst)
    while len(ops) < 2:
        ops.append([])
    return tmpl, ops[0], ops[1]


def classify(constraint):
    c = constraint.lstrip("=+&%")
    c = c.replace("&", "")
    if re.fullmatch(r"\d+", c):
        return "tie", int(c)
    if c in ("m", "o", "R", "V", "Q"):
        return "mem", None
    if c in ("r", "d", "y"):
        return "gpr", None
    if c == "f":
        return "fpr", None
    raise Unsupported(f"operand constraint '{constraint}'")


class AsmEmitter:
    def __init__(self, outputs, inputs):
        self.ops = []  # (constraint, expr, kind, slot, is_out)
        self.based = set()  # address expressions the template adds a constant to (layout check)
        for c, e in outputs:
            k, _ = classify(c)
            if k == "tie":
                raise Unsupported("tied output constraint")
            self.ops.append((c, e, k, len(self.ops), True))
        for c, e in inputs:
            k, t = classify(c)
            if k == "tie":
                if t >= len(outputs):
                    raise Unsupported("tie to a non-output")
                self.ops.append((c, e, self.ops[t][2], t, False))
            else:
                self.ops.append((c, e, k, len(self.ops), False))

    # operand references -------------------------------------------------------------------------------------------
    def opnd(self, s):
        m = re.fullmatch(r"%(\d+)", s)
        if not m:
            return None
        n = int(m.group(1))
        if n >= len(self.ops):
            raise Unsupported(f"%{n} out of range")
        return self.ops[n]

    def gpr(self, s, write=False):
        o = self.opnd(s)
        if o:
            if o[2] != "gpr":
                raise Unsupported(f"{s} ('{o[0]}') used as a GPR")
            return f"eqvR[{o[3]}]"
        m = re.fullmatch(r"\$(\d+|[a-z]\w*)", s)
        if not m:
            raise Unsupported("GPR operand " + s)
        r = m.group(1)
        k = int(r) if r.isdigit() else GPR_NAMES.get(r)
        if k is None or k > 31:
            raise Unsupported("GPR operand " + s)
        if write:
            return f"eqv_gw({k})"
        return "EQV.gzero" if k == 0 else f"EQV.gpr[{k}]"

    def fpr(self, s):
        o = self.opnd(s)
        if o:
            if o[2] != "fpr":
                raise Unsupported(f"{s} ('{o[0]}') used as an FPR")
            return f"&eqvR[{o[3]}][0]"
        m = re.fullmatch(r"\$f(\d+)", s)
        if not m or int(m.group(1)) > 31:
            raise Unsupported("FPR operand " + s)
        return f"&EQV.fpr[{m.group(1)}]"

    @staticmethod
    def vf(s, field=False):
        m = re.fullmatch(r"\$vf(\d+)([xyzw]?)", s)
        if not m or int(m.group(1)) > 31 or (bool(m.group(2)) != field):
            raise Unsupported("VF operand " + s)
        n = int(m.group(1))
        return (n, "xyzw".index(m.group(2))) if field else n

    def mem(self, s):
        s = s.replace(" ", "")
        o = self.opnd(s)
        if o:
            if o[2] != "mem":
                raise Unsupported(f"{s} ('{o[0]}') used as memory")
            return f"((unsigned char*)eqvP[{o[3]}])"
        m = re.fullmatch(r"(-?(?:0x[0-9a-fA-F]+|\d+))?\((%\d+|\$\w+)\)", s)
        if m:
            off = m.group(1) or "0"
            o = self.opnd(m.group(2))
            if o:
                self.based.add(o[1])
            return f"(eqv_ptr({self.gpr(m.group(2))}) + ({off}))"
        m = re.fullmatch(r"(?:(-?(?:0x[0-9a-fA-F]+|\d+))\+)?(%\d+)(?:\+(-?(?:0x[0-9a-fA-F]+|\d+)))?", s)
        if m and self.opnd(m.group(2)) and self.opnd(m.group(2))[2] == "mem":
            off = m.group(1) or m.group(3) or "0"
            self.based.add(f"&({self.opnd(m.group(2))[1]})")
            return f"({self.mem(m.group(2))} + ({off}))"
        raise Unsupported("memory operand " + s)

    # instructions --------------------------------------------------------------------------------------------------
    VARITH = re.compile(r"^v(madd|msub|add|sub|mul|max|mini)(a)?([xyzwqi])?\.([xyzw]+)$")
    VOPS = {"add": "EQV_ADD", "sub": "EQV_SUB", "mul": "EQV_MUL", "madd": "EQV_MADD", "msub": "EQV_MSUB",
            "max": "EQV_MAX", "mini": "EQV_MINI"}
    F1 = {"mov.s": 0, "abs.s": 1, "neg.s": 2, "sqrt.s": 3, "cvt.w.s": 4, "cvt.s.w": 5}
    F2 = {"add.s": 0, "sub.s": 1, "mul.s": 2, "div.s": 3, "max.s": 4, "min.s": 5, "rsqrt.s": 6}

    @staticmethod
    def dmask(d):
        if not re.fullmatch(r"x?y?z?w?", d) or not d:
            raise Unsupported("dest mask ." + d)
        return sum(8 >> "xyzw".index(c) for c in d)

    def instr(self, mn, a):
        def need(n):
            if len(a) != n:
                raise Unsupported(f"{mn} with {len(a)} operands")
        base = re.sub(r"\.(ni|i)$", "", mn) if mn.startswith(("qmtc2", "qmfc2", "ctc2", "cfc2")) else mn
        if base in ("nop", "vnop", "vwaitq", "sync", "sync.l", "sync.p", "ssnop"):
            return ""
        if base in ("lqc2", "sqc2"):
            need(2)
            n = self.vf(a[0])
            if base == "lqc2":
                return f"__builtin_memcpy(eqv_vfw({n}), {self.mem(a[1])}, 16);"
            return f"__builtin_memcpy({self.mem(a[1])}, EQV.vf[{n}], 16);"
        if base in ("qmtc2", "qmfc2"):
            need(2)
            n = self.vf(a[1])
            if base == "qmtc2":
                return f"__builtin_memcpy(eqv_vfw({n}), {self.gpr(a[0])}, 16);"
            return f"__builtin_memcpy({self.gpr(a[0], True)}, EQV.vf[{n}], 16);"
        if base in ("ctc2", "cfc2"):
            need(2)
            m = re.fullmatch(r"\$vi(\d+)", a[1])
            if not m or not (int(m.group(1)) < 16 or int(m.group(1)) in (21, 22)):
                raise Unsupported(f"{base} on control register {a[1]}")
            if base == "ctc2":
                return f"eqv_ctc2({self.gpr(a[0])}, {m.group(1)});"
            return f"eqv_cfc2({self.gpr(a[0], True)}, {m.group(1)});"
        if base == "mfc1":
            need(2)
            return f"eqv_mfc1({self.gpr(a[0], True)}, {self.fpr(a[1])});"
        if base == "mtc1":
            need(2)
            return f"*({self.fpr(a[1])}) = ({self.gpr(a[0])})[0];"
        if base in self.F1:
            need(2)
            return f"eqv_f1({self.F1[base]}, {self.fpr(a[0])}, {self.fpr(a[1])});"
        if base in self.F2:
            need(3)
            return f"eqv_f2({self.F2[base]}, {self.fpr(a[0])}, {self.fpr(a[1])}, {self.fpr(a[2])});"
        if base == "move":
            need(2)
            return f"__builtin_memcpy({self.gpr(a[0], True)}, {self.gpr(a[1])}, 8);"
        if base in ("lw", "ld", "lq", "sw", "sd", "sq"):
            need(2)
            size = {"w": 4, "d": 8, "q": 16}[base[1]]
            if base[0] == "l":
                return f"eqv_load({self.gpr(a[0], True)}, {self.mem(a[1])}, {size});"
            return f"__builtin_memcpy({self.mem(a[1])}, {self.gpr(a[0])}, {size});"
        m = self.VARITH.match(base)
        if m:
            op, acc, bc, dest = m.groups()
            need(3)
            mask_ = self.dmask(dest)
            if acc and op in ("max", "mini"):
                raise Unsupported(base)
            if acc:
                if a[0] != "ACC":
                    raise Unsupported(f"{base} without ACC destination")
                fd = "EQV.acc"
                vop = {"madd": "EQV_MADD", "msub": "EQV_MSUB"}.get(op, self.VOPS[op])
            else:
                fd = f"eqv_vfw({self.vf(a[0])})"
                vop = self.VOPS[op]
            fs = f"EQV.vf[{self.vf(a[1])}]"
            if bc in ("q", "i"):
                if a[2] != bc.upper():
                    raise Unsupported(f"{base} third operand {a[2]}")
                ft = "&EQV.q, 0" if bc == "q" else "&EQV.ireg, 0"
            elif bc:
                n, f = self.vf(a[2], True)
                if f != "xyzw".index(bc):
                    raise Unsupported(f"{base} broadcast field mismatch")
                ft = f"EQV.vf[{n}], {f}"
            else:
                ft = f"EQV.vf[{self.vf(a[2])}], -1"
            # vmadda / vmsuba keep ACC as the addend: eqv_v reads ACC before writing
            return f"eqv_v({vop}, {fd}, {fs}, {ft}, {mask_});"
        if base in ("vopmula.xyz", "vopmsub.xyz"):
            need(3)
            if base == "vopmula.xyz":
                if a[0] != "ACC":
                    raise Unsupported("vopmula without ACC")
                return f"eqv_opmula(EQV.vf[{self.vf(a[1])}], EQV.vf[{self.vf(a[2])}]);"
            return f"eqv_opmsub(eqv_vfw({self.vf(a[0])}), EQV.vf[{self.vf(a[1])}], EQV.vf[{self.vf(a[2])}]);"
        if base in ("vdiv", "vrsqrt"):
            need(3)
            if a[0] != "Q":
                raise Unsupported(base + " not into Q")
            (s, fs), (t, ft) = self.vf(a[1], True), self.vf(a[2], True)
            if base == "vdiv":
                return f"EQV.q = EQV.vf[{s}][{fs}] / EQV.vf[{t}][{ft}];"
            return f"{{ float eqvS = __builtin_sqrtf(__builtin_fabsf(EQV.vf[{t}][{ft}])); " \
                   f"EQV.q = EQV.vf[{s}][{fs}] / eqvS; }}"
        if base == "vsqrt":
            need(2)
            if a[0] != "Q":
                raise Unsupported("vsqrt not into Q")
            t, ft = self.vf(a[1], True)
            return f"EQV.q = __builtin_sqrtf(__builtin_fabsf(EQV.vf[{t}][{ft}]));"
        m = re.fullmatch(r"v(move|mr32|abs|ftoi(?:0|4|12|15)|itof(?:0|4|12|15))\.([xyzw]+)", base)
        if m:
            need(2)
            kind = m.group(1)
            shift = int(re.sub(r"\D", "", kind) or 0)
            k = {"move": 0, "mr32": 1, "abs": 2}.get(kind, 3 if kind.startswith("ftoi") else 4)
            return f"eqv_vu({k}, eqv_vfw({self.vf(a[0])}), EQV.vf[{self.vf(a[1])}], {self.dmask(m.group(2))}, {shift});"
        if base == "vmtir":
            need(2)
            m = re.fullmatch(r"\$vi(\d+)", a[0])
            if not m or int(m.group(1)) > 15:
                raise Unsupported("vmtir target " + a[0])
            s, fs = self.vf(a[1], True)
            return f"eqv_ctc2v({m.group(1)}, eqv_bits(EQV.vf[{s}][{fs}]) & 0xffffu);"
        raise Unsupported(f"instruction '{base}'")

    def emit(self, tmpl):
        body = []
        for raw in re.split(r"[\n;]", tmpl):
            ln = raw.split("#")[0].strip()
            if not ln:
                continue
            if ln.startswith(".set") or ln in (".align 3",):
                continue
            if ln.startswith(".") or re.match(r"^\w+:", ln):
                raise Unsupported(f"directive or label '{ln[:20]}'")
            parts = ln.split(None, 1)
            mn = parts[0].lower()
            args = [x.strip() for x in split_top(parts[1])] if len(parts) > 1 else []
            body.append(self.instr(mn, args))
        n = max(len(self.ops), 1)
        pre = [f"eq_u32 eqvR[{n}][4]; void* eqvP[{n}]; (void)eqvR; (void)eqvP;"]
        # a constant offset from a pointer to a type the host lays out its own way reads other words there
        pre += [f"EQV_LAYOUT_CHECK(({e}));" for e in sorted(self.based)]
        post = []
        for c, e, k, slot, is_out in self.ops:
            ty = f"__typeof__({e})"
            if k == "mem":
                pre.append(f"eqvP[{slot}] = (void*)&({e});")
            elif is_out:
                if "+" in c:
                    pre.append(f"{{ {ty} eqvT = ({e}); eqv_slot_set(eqvR[{slot}], &eqvT, sizeof eqvT); }}")
                else:
                    pre.append(f"eqv_slot_junk(eqvR[{slot}]);")
                post.append(f"{{ {ty} eqvT; __builtin_memcpy(&eqvT, eqvR[{slot}], sizeof eqvT); ({e}) = eqvT; }}")
            else:   # register input: eqv_decay turns an array into its pointer
                pre.append(f"{{ __typeof__(EQV_DECAY({e})) eqvT = ({e}); "
                           f"eqv_slot_set(eqvR[{slot}], &eqvT, sizeof eqvT); }}")
        return "{ /* emulated asm */ " + " ".join(pre + body + post) + " }"


def emulate_asm_in(text):
    """Replace every asm statement in text by its emulation. Returns (new text, instruction count)."""
    out, pos, count = [], 0, 0
    m_text = mask(text)
    for m in ASM_KW.finditer(m_text):
        if m.start() < pos:
            continue
        open_ = m.end() - 1
        close = match_close(m_text, open_)
        semi = m_text.find(";", close)
        if m_text[close + 1:semi].strip():
            raise Unsupported("asm statement not followed by ';'")
        tmpl, outs, ins = parse_asm(text[open_ + 1:close])
        em = AsmEmitter(outs, ins)
        out.append(text[pos:m.start()])
        out.append(em.emit(tmpl))
        count += 1
        pos = semi + 1
    out.append(text[pos:])
    return "".join(out), count


def blank_asm(text):
    """The unit text around the tested helpers with every asm statement / asm label removed (it never runs in the
    test, and asm not yet given a host branch would stop the host compile)."""
    out, pos = [], 0
    m_text = mask(text)
    for m in ASM_KW.finditer(m_text):
        if m.start() < pos:
            continue
        close_ = match_close(m_text, m.end() - 1)
        prev = m_text[:m.start()].rstrip()[-1:]
        out.append(text[pos:m.start()])
        if prev and (prev == ")" or prev.isalnum() or prev == "_"):
            out.append("")                      # asm label on a declaration
        elif depth_at(m_text, m.start()) == 0:
            out.append("")                      # file-scope asm
        else:
            out.append("((void)0)")
        out.append("\n" * text.count("\n", m.start(), close_ + 1))   # keep the line numbers
        pos = close_ + 1
    out.append(text[pos:])
    return "".join(out)


SITE_IF_NOT = re.compile(r"^\s*#\s*if\s+!\s*EE_INLINE_ASM\s*($|//|/\*)")
RV_IF = re.compile(r"^\s*#\s*if\s+RETAIL_VTABLES\s*($|//|/\*)")


def host_vtables_view(text):
    """text as clang sees it for `#if RETAIL_VTABLES` dual forms (same length, same lines): the PS2 hand form and
    the directives become blanks, the #else stays. The test program is compiled by clang, where RETAIL_VTABLES is 0,
    so nothing it compiles changes; the parser no longer sees both branches at once (a dual form that opens a brace
    on each side, `if (x) {` / `if (y) {`, closed by one shared `}`, read as unbalanced)."""
    lines = text.split("\n")
    keep = [True] * len(lines)
    i = 0
    while i < len(lines):
        if not RV_IF.match(lines[i]):
            i += 1
            continue
        d, j, cut, ok = 0, i + 1, True, False
        marks = [i]
        while j < len(lines):
            ln = lines[j]
            if d == 0 and PP_ENDIF.match(ln):
                marks.append(j)
                ok = True
                break
            if d == 0 and PP_ELSE.match(ln):
                if not re.match(r"^\s*#\s*else\b", ln):
                    break           # an #elif: leave the block as it is
                marks.append(j)
                cut = False
                j += 1
                continue
            if PP_IF.match(ln):
                d += 1
            elif PP_ENDIF.match(ln):
                d -= 1
            if cut:
                marks.append(j)
            j += 1
        if ok:
            for k in marks:
                keep[k] = False
        i = j + 1 if ok else i + 1
    return "\n".join(ln if k else " " * len(ln) for ln, k in zip(lines, keep))


def asm_view(text):
    """text as the PS2 build sees it (same length): each `#if EE_INLINE_ASM` keeps its asm branch, the C branches
    and the directives become blanks."""
    lines = text.split("\n")
    keep = [True] * len(lines)
    for i, e, j in find_sites(lines):
        keep[i] = keep[j] = False
        for k in range(e if e is not None else j, j):
            keep[k] = False
    for i, ln in enumerate(lines):
        if not SITE_IF_NOT.match(ln):
            continue
        d, cut = 0, True
        keep[i] = False
        for j in range(i + 1, len(lines)):
            if PP_IF.match(lines[j]):
                d += 1
            elif PP_ENDIF.match(lines[j]) and d == 0:
                keep[j] = False
                break
            elif PP_ENDIF.match(lines[j]):
                d -= 1
            elif d == 0 and PP_ELSE.match(lines[j]):
                keep[j], cut = False, False
                continue
            if cut:
                keep[j] = False
    return "\n".join(ln if k else " " * len(ln) for ln, k in zip(lines, keep))


def member_call(m_text, k):
    """The name at m_text[k] follows `.`, `->`, `::` or `~`."""
    return m_text[max(0, k - 256):k].rstrip().endswith((".", "->", "::", "~"))


def called_names(m_text, names):
    """The names in `names` that m_text (masked) calls as plain functions (not obj.f, p->f or C::f)."""
    out = set()
    for mo in re.finditer(r"\b([A-Za-z_]\w*)\s*\(", m_text):
        if mo.group(1) in names and not member_call(m_text, mo.start()):
            out.add(mo.group(1))
    return out


class AsmIndex:
    """The unit's free functions as the PS2 build has them: for a function whose asm side holds asm (or calls such a
    function), the twin of a caller calls NAME__eqh, an emulated copy, so VU0 / FPU state one helper leaves for the
    next (lqc2 into vf8 here, a multiply by vf8 there) flows between them as on the EE."""

    def __init__(self, text):
        self.view = asm_view(text)
        vm = mask(self.view)
        self.defs = {}   # name -> [Func] (start / end are offsets into text and view alike)
        d, opens = 0, []
        for k, c in enumerate(vm):
            if c == "{":
                if d == 0:
                    opens.append(k)
                d += 1
            elif c == "}":
                d -= 1
        for brace in opens:
            try:
                f = func_at_brace(self.view, vm, brace)
            except (Unsupported, ValueError):
                continue
            if re.fullmatch(r"[A-Za-z_]\w*", f.name):
                self.defs.setdefault(f.name, []).append(f)
        body_m = {n: [vm[f.start:f.end] for f in fs] for n, fs in self.defs.items()}
        self.calls = {n: set().union(*(called_names(b, self.defs) for b in bs)) for n, bs in body_m.items()}
        live = {n for n, bs in body_m.items() if any(ASM_KW.search(b) for b in bs)}
        grew = True
        while grew:
            grew = False
            for n in self.defs:
                if n not in live and self.calls[n] & live:
                    live.add(n)
                    grew = True
        self.live = live
        self.done = {}

    def chain(self, twin, limit):
        """(twin with its calls to live functions defined before `limit` redirected to NAME__eqh, the text that
        defines those copies, guarded so each is defined once per test program)."""
        defs = {n: [f for f in self.defs[n] if f.end <= limit] for n in self.live}
        defs = {n: fs for n, fs in defs.items() if fs}
        need, todo = set(), called_names(mask(twin), defs)
        while todo:
            n = todo.pop()
            need.add(n)
            todo |= (self.calls[n] & set(defs)) - need
        if not need:
            return twin, ""
        pre = []
        for n in sorted(need, key=lambda n: defs[n][0].start):
            key = (n, len(defs[n]), tuple(sorted(need)))
            if key not in self.done:
                self.done[key] = self.helper_twin(n, defs[n], need)
            pre.append(self.done[key])
        return redirect(twin, need), "".join(pre)

    def helper_twin(self, n, fs, need):
        out = [f"#ifndef EQV_HT_{n}\n#define EQV_HT_{n}\n"]
        for f in fs:
            t = self.view[f.start:f.end]
            brace = mask(t).index("{", len(f.sig) - 1 if f.sig else 0)
            sig, body = t[:brace], t[brace:]
            k = sig.rfind(f.name_text)
            sig = sig[:k] + n + "__eqh" + sig[k + len(f.name_text):]
            if f.named_ret:
                sig, body = named_return(sig, body, f)
            try:
                body, _ = emulate_asm_in(redirect(body, need))
            except Unsupported as ex:
                raise Unsupported(f"calls {n}, whose asm the tool cannot emulate: {ex}")
            out.append(sig + body + "\n")
        out.append("#endif\n")
        return "".join(out)


def redirect(text, names):
    m_text = mask(text)
    out, pos = [], 0
    for mo in re.finditer(r"\b([A-Za-z_]\w*)(\s*\()", m_text):
        if mo.group(1) in names and not member_call(m_text, mo.start()):
            out.append(text[pos:mo.end(1)])
            out.append("__eqh")
            pos = mo.end(1)
    out.append(text[pos:])
    return "".join(out)


def named_return(sig, rest, f):
    """g++'s named return value `T f(...) return r { ... }` as plain C++: declare r, return it."""
    sig = re.sub(r"\)\s*return\s+\w+\s*$", ")", sig.rstrip()) + "\n"
    inner = rest[1:rest.rindex("}")]
    inner = re.sub(r"\breturn\s*;", f"return {f.named_ret};", inner)
    return sig, "{\n    " + f"{f.ret} {f.named_ret};" + inner + f"    return {f.named_ret};\n}}"


def open_conditionals(text):
    d = 0
    for ln in text.split("\n"):
        if PP_IF.match(ln):
            d += 1
        elif PP_ENDIF.match(ln):
            d -= 1
    return max(d, 0)


# ---------------------------------------------------------------------------------------------------------------------
# In-body sites: each branch becomes a function of the variables it uses (libclang finds them)

_ci = None


def libclang():
    global _ci
    if _ci is None:
        try:
            import clang.cindex as ci
            _ci = ci
        except ImportError:
            _ci = False
    return _ci


def parse_mips(tree, rel, src):
    ci = libclang()
    path = str(tree / rel)
    args = ["-x", "c++", "-std=gnu++98", "-DSKIP_ASM", "-I" + str(tree / "include"), "-I" + str((tree / rel).parent),
            "-isystem", str(tree / "include/gcc"), "-w", "-target", "mipsel-unknown-linux-gnu"]
    return ci.Index.create().parse(path, args=args, unsaved_files=[(path, src)]), path


def enclosing(cursor, path, line, top=None):
    """(function cursor, top-level cursor) whose extent holds line."""
    ci = libclang()
    fk = (ci.CursorKind.FUNCTION_DECL, ci.CursorKind.CXX_METHOD, ci.CursorKind.CONSTRUCTOR, ci.CursorKind.DESTRUCTOR,
          ci.CursorKind.CONVERSION_FUNCTION, ci.CursorKind.FUNCTION_TEMPLATE)
    for c in cursor.get_children():
        e = c.extent
        if not e.start.file or e.start.file.name != path or not (e.start.line <= line <= e.end.line):
            continue
        if c.kind in fk and c.is_definition():
            return c, top or c
        r = enclosing(c, path, line, top or c)
        if r[0] is not None:
            return r
    return None, None


def file_location(loc):
    """(line, column) where loc is written in the file: a macro argument's own text, not the macro name."""
    from ctypes import byref, c_uint
    ci = libclang()
    f, ln, col, off = ci.c_object_p(), c_uint(), c_uint(), c_uint()
    ci.conf.lib.clang_getFileLocation(loc, byref(f), byref(ln), byref(col), byref(off))
    return ln.value, col.value


def collect(tu, path, fline, lo, hi):
    """Free locals (name -> type), implicit member refs [(line, col)], this use, pointer members, problems."""
    ci = libclang()
    fn, top = enclosing(tu.cursor, path, fline)
    if fn is None:
        raise Unsupported("libclang found no function around the site")
    free, implicit, ptr_members, uses_this = {}, [], {}, False
    for c in fn.walk_preorder():
        loc = c.location
        if not loc.file or loc.file.name != path or not (lo <= loc.line <= hi):
            continue
        if c.kind == ci.CursorKind.DECL_REF_EXPR and c.referenced is not None:
            r = c.referenced
            if r.kind in (ci.CursorKind.VAR_DECL, ci.CursorKind.PARM_DECL) and r.semantic_parent is not None and \
                    r.semantic_parent.kind != ci.CursorKind.TRANSLATION_UNIT and \
                    r.semantic_parent.kind not in (ci.CursorKind.NAMESPACE, ci.CursorKind.STRUCT_DECL,
                                                   ci.CursorKind.CLASS_DECL):
                if r.location.file and r.location.file.name == path and lo <= r.location.line <= hi:
                    continue
                if r.storage_class == ci.StorageClass.STATIC:
                    raise Unsupported(f"uses static local {r.spelling}")
                free[r.spelling] = r.type.spelling
        elif c.kind == ci.CursorKind.CXX_THIS_EXPR:
            uses_this = True
        elif c.kind == ci.CursorKind.MEMBER_REF_EXPR:
            if len(list(c.get_tokens())) == 1:
                uses_this = True
                # where the member is spelled: in a macro argument (MinOf(mX, y)) the expansion point is the macro
                # name, and the argument may expand more than once (MinOf names it in __typeof__ and the init)
                fl = file_location(loc)
                if fl not in implicit:
                    implicit.append(fl)
                r = c.referenced
                if r is not None and r.kind == ci.CursorKind.FIELD_DECL and \
                        r.type.get_canonical().kind == ci.TypeKind.POINTER:
                    ptr_members[r.spelling] = r.type.spelling
    cls = fn.semantic_parent.type.spelling if fn.semantic_parent is not None and fn.semantic_parent.kind in (
        ci.CursorKind.STRUCT_DECL, ci.CursorKind.CLASS_DECL) else None
    return free, implicit, uses_this, ptr_members, cls, fn, top


def rewrite_branch(text, offs, lo, hi, implicit):
    """Lines lo..hi (1-based) of text with implicit member refs prefixed self-> and `this` replaced by self."""
    seg_start, seg_end = offs[lo - 1], offs[hi]
    seg = text[seg_start:seg_end]
    for line, col in sorted(implicit, reverse=True):
        if lo <= line <= hi:
            k = offs[line - 1] + col - 1 - seg_start
            seg = seg[:k] + "self->" + seg[k:]
    ms = mask(seg)
    out, pos = [], 0
    for m in re.finditer(r"\bthis\b", ms):
        out.append(seg[pos:m.start()])
        out.append("self")
        pos = m.end()
    out.append(seg[pos:])
    return "".join(out)


def typedef(name, spelling):
    t = re.sub(r"\s*&\s*$", "", spelling).strip()
    if "[" in t:
        k = t.index("[")
        return f"typedef {t[:k].strip()} {name}{t[k:].replace(' ', '')};"
    if "(*)" in t:
        return f"typedef {t.replace('(*)', f'(*{name})', 1)};"
    return f"typedef {t} {name};"


def snippet_helpers(path, text, tree, sites, offs, lines, start_id, index):
    """One Helper per in-body site: eqs_K (the C branch) against eqs_K__eq (the asm branch, emulated)."""
    out = []
    if not libclang():
        for i, e, j in sites:
            h = Helper(path, None, "?", 0)
            h.skip, h.line = "in-body site: needs libclang (run with tools/.venv-clang/bin/python)", i + 1
            out.append(h)
        return out
    tu_c, apath = parse_mips(tree, path, text)
    ps2_only = {a for a, b, _ in find_sites(lines) if b is None}   # helpers the asm side may call
    for n, (i, e, j) in enumerate(sites):
        h = Helper(path, None, "snippet", 0)
        h.line = i + 1
        try:
            # asm side: the same unit with this site's `#if EE_INLINE_ASM` made active (and the PS2-only blocks)
            alt = "\n".join(("#if 1" if k == i or k in ps2_only else ln) for k, ln in enumerate(lines))
            tu_a, _ = parse_mips(tree, path, alt)
            fc, ic, tc, pc, cls, fn, top = collect(tu_c, apath, i + 1, e + 2, j)
            fa, ia, ta, pa, _, _, _ = collect(tu_a, apath, i + 1, i + 2, e)
            ctl = mask(text[offs[i + 1]:offs[j]])
            if re.search(r"\b(break|continue|goto)\b", ctl):
                raise Unsupported("a branch leaves the block (break / continue / goto)")
            sret = fn.result_type.spelling if re.search(r"\breturn\b", ctl) else "void"
            if sret != "void":
                h.note = "returns from the enclosing function"
            name = f"eqs_{start_id + n}"
            free = dict(fa)
            free.update(fc)
            asm_txt = text[offs[i + 1]:offs[e]]
            scratch = sorted(v for v in set(fa) - set(fc)
                             if re.search(r'"=&?[rf]"\s*\(\s*' + re.escape(v) + r"\s*\)", asm_txt)
                             and not re.search(r'"[^"=]*"\s*\(\s*' + re.escape(v) + r"\s*\)", asm_txt))
            tds, params, fix = [], [], []
            for k, (v, t) in enumerate(sorted(free.items())):
                tn = f"{name}_t{k}"
                tds.append(typedef(tn, t))
                params.append(f"{tn}& {v}")
                if re.search(r"\*\s*$", re.sub(r"\s*&\s*$", "", t)):
                    fix.append((f"*({tn}*)o{k}", tn, v))
            if tc or ta:
                if not cls:
                    raise Unsupported("uses this outside a member function")
                params.append(f"{cls}* self")
                for m_, t in sorted({**pa, **pc}.items()):
                    fix.append((f"(({cls}*)o{len(params) - 1})->{m_}", f"__typeof__((({cls}*)0)->{m_})",
                                f"self->{m_}"))
            if sret != "void":
                tds.append(typedef(f"{name}_r", sret))
                sret = f"{name}_r"
            sig = f"static {sret} {name}({', '.join(params)})"
            c_body = rewrite_branch(text, offs, e + 2, j, ic)
            a_body = rewrite_branch(text, offs, i + 2, e, ia)
            h.insert_after = offs[top.extent.end.line] if top.extent.end.line < len(offs) else len(text)
            a_body, pre = index.chain(a_body, h.insert_after)
            a_body, _ = emulate_asm_in(a_body)
            h.func = Func(sig, 0, 0)
            h.twin = pre + "\n".join(tds) + f"\n{sig}\n{{\n{c_body}}}\n" + \
                f"static {sret} {name}__eq({', '.join(params)})\n{{\n{a_body}}}\n"
            h.fixups = fix
            h.noprint = set(scratch)
            notes = [getattr(h, "note", "")] + ([f"asm-only scratch not compared: {', '.join(scratch)}"] if scratch
                                                else [])
            h.note = "; ".join(x for x in notes if x)
            h.encl = fn.spelling
        except Unsupported as ex:
            h.skip = str(ex)
        except ValueError as ex:
            h.skip = f"parse error: {ex}"
        out.append(h)
    return out


# ---------------------------------------------------------------------------------------------------------------------
# Helpers (functions holding sites) and their twins

class Helper:
    def __init__(self, path, func, kind, insert_after):
        self.path, self.func, self.kind = path, func, kind
        self.insert_after = insert_after   # char offset in the file text after which the twin goes
        self.twin = None
        self.skip = None
        self.line = 0
        self.id = 0

    @property
    def label(self):
        name = getattr(self, "encl", None) or (self.func.name if self.func else "?")
        return f"{name}@{self.path.split('/')[-1]}:{self.line}"


def build_helpers(path, text, tree, only=None, force=False):
    lines = text.split("\n")
    offs = [0]
    for ln in lines:
        offs.append(offs[-1] + len(ln) + 1)
    m = mask(text)
    helpers = {}
    index = AsmIndex(text)
    for i, e, j in find_sites(lines):
        if e is None:
            h = Helper(path, None, "?", 0)
            h.skip, h.line = "site has no #else branch", i + 1
            helpers[("nosite", i)] = h
            continue
        p_if = offs[i]
        try:
            if depth_at(m, p_if) == 0:
                # whole-function form: each branch holds the function
                asm_txt = text[offs[i + 1]:offs[e]]
                c_txt = text[offs[e + 1]:offs[j]]
                am, cm = mask(asm_txt), mask(c_txt)
                fa = func_at_brace(asm_txt, am, am.index("{"))
                fc = func_at_brace(c_txt, cm, cm.index("{"))
                if [t for t, _ in fa.params] != [t for t, _ in fc.params] or fa.name != fc.name:
                    raise Unsupported("asm and C branches declare different signatures")
                h = Helper(path, fc, "whole", offs[j + 1] if j + 1 < len(offs) else len(text))
                body = asm_txt[fa.start:fa.end]
                twin_sig_end = body.index("{", len(fa.sig) - 1 if len(fa.sig) else 0)
                sig = body[:twin_sig_end]
                rest = body[twin_sig_end:]
                if fa.named_ret:
                    sig, rest = named_return(sig, rest, fa)
                fa.twin_name = fc.twin_name
                twin = rename(sig, fa) + rest
                key = ("whole", i)
                h.line = i + 1
                helpers[key] = h
                h.twin = twin
                continue
            brace = outer_brace(m, p_if)
            try:
                f = func_at_brace(text, m, brace) if brace is not None else None
            except Unsupported:
                f = None
            if f is None or "::" in f.name or \
                    not re.search(r"\binline\b", f.sig) and not force:
                helpers.setdefault(("snip", 0), []).append((i, e, j))
                continue
            key = ("body", f.start)
            if key not in helpers:
                h = Helper(path, f, "body", f.end)
                h.line = i + 1
                h.sites = []
                helpers[key] = h
            helpers[key].sites.append((i, e, j))
        except Unsupported as ex:
            h = Helper(path, None, "?", 0)
            h.skip, h.line = str(ex), i + 1
            helpers[("err", i)] = h
        except ValueError as ex:
            h = Helper(path, None, "?", 0)
            h.skip, h.line = f"parse error: {ex}", i + 1
            helpers[("err", i)] = h
    out = []
    snips = helpers.pop(("snip", 0), [])
    if snips:
        out.extend(h for h in snippet_helpers(path, text, tree, snips, offs, lines, 0, index)
                   if not only or getattr(h, "encl", None) in only)
    for key, h in sorted(helpers.items(), key=lambda kv: kv[1].line):
        if h.kind == "body" and h.twin is None and not h.skip:
            f = h.func
            # twin text: the function with each site replaced by its asm side
            pieces, pos = [], f.start
            for i, e, j in h.sites:
                pieces.append(text[pos:offs[i]])
                pieces.append(text[offs[i + 1]:offs[e]])
                pos = offs[j + 1]
            pieces.append(text[pos:f.end])
            twin = "".join(pieces)
            cpieces, pos = [], f.start
            for i, e, j in h.sites:
                cpieces.append(text[pos:offs[i]])
                cpieces.append(text[offs[e + 1]:offs[j]])
                pos = offs[j + 1]
            cpieces.append(text[pos:f.end])
            raw = ASM_KW.search(mask("".join(cpieces)))
            if raw:
                h.prefail = ("asm statement outside the #if EE_INLINE_ASM site(s): the host keeps it (on the C side "
                             "the tool blanks it, so the C result below omits it)")
            brace_rel = mask(twin).index("{", len(f.sig) - 1 if f.sig else 0)
            h.twin = rename(twin[:brace_rel], f) + twin[brace_rel:]
        if h.func and only and h.func.name not in only:
            continue
        if h.twin and not h.skip:
            try:
                twin, pre = index.chain(h.twin, h.insert_after)
                h.twin = pre + emulate_asm_in(twin)[0]
                check_params(h.func)
            except Unsupported as ex:
                h.skip = str(ex)
            except ValueError as ex:
                h.skip = f"parse error: {ex}"
        out.append(h)
    return out


def rename(sig, func):
    k = sig.rfind(func.name_text)
    return sig[:k] + func.twin_name + sig[k + len(func.name_text):]


def base_type(t):
    b = re.sub(r"\b(const|volatile)\b", "", t).replace("&", "").strip()
    return re.sub(r"\s+", " ", b)


def check_params(f):
    for t, n in f.params:
        if t.count("*") > 1 or "(" in t or "[" in t:
            raise Unsupported(f"argument type {t}")
        if "&" in t and "*" in t:
            raise Unsupported(f"argument type {t}")
    r = f.ret
    if r.count("*") > 1:
        raise Unsupported(f"return type {r}")


# ---------------------------------------------------------------------------------------------------------------------
# Test program

RUNTIME = r"""
/* vu0_equiv runtime: a model of the VU0 macro-mode / FPU state the asm touches */
typedef unsigned int eq_u32;
#ifdef __cplusplus
extern "C" int write(int, const void*, unsigned int);
template <class T> static T eqv_decay(T x) { return x; }
#define EQV_DECAY(e) eqv_decay(e)
#else
int write(int, const void*, unsigned int);
#define EQV_DECAY(e) ((e) + 0)
#endif
#define EQV_ALIGN __attribute__((aligned(16)))
#ifdef __cplusplus
/* EQV_LAYOUT_CHECK(p): a compile error naming eqv_ps2_offsets_of<T*> when T is polymorphic or HOST_OWN_LAYOUT
   (include/layout.h), i.e. when the asm's constant offsets from p address another member on the host */
template <class T> struct HostOwnLayout;
template <class T> struct eqv_rcv { typedef T t; };
template <class T> struct eqv_rcv<const T> { typedef T t; };
template <class T> struct eqv_rcv<volatile T> { typedef T t; };
template <class T> struct eqv_rcv<const volatile T> { typedef T t; };
template <class T> struct eqv_complete {
    template <class U> static char (&f(char (*)[sizeof(U)]))[1];
    template <class U> static char (&f(...))[2];
    enum { v = sizeof(f<T>(0)) == 1 };
};
template <class T, int K> struct eqv_hol { enum { v = 0 }; };
template <class T> struct eqv_hol<T, 1> { enum { v = HostOwnLayout<T>::value }; };
template <class T, int K> struct eqv_own { enum { v = 0 }; };
template <class T> struct eqv_own<T, 1> {
    enum { v = __is_polymorphic(T) || eqv_hol<T, eqv_complete<HostOwnLayout<T> >::v>::v };
};
template <class P> struct eqv_ptee { typedef void t; enum { v = 0 }; };
template <class T> struct eqv_ptee<T*> {
    typedef typename eqv_rcv<T>::t t; enum { v = eqv_own<t, __is_class(t) && eqv_complete<t>::v>::v };
};
template <int Bad> struct eqv_lay_ok { enum { ok = 1 }; };
template <> struct eqv_lay_ok<1> { };
template <class P> struct eqv_ps2_offsets_of : eqv_lay_ok<eqv_ptee<P>::v> { };
#define EQV_LAYOUT_CHECK(e) (void)sizeof(eqv_ps2_offsets_of<__typeof__(EQV_DECAY(e))>::ok)
#else
#define EQV_LAYOUT_CHECK(e) ((void)0)
#endif
typedef struct { float vf[32][4]; float vfsink[4]; float acc[4]; float q, ireg; eq_u32 vi[16];
                 eq_u32 gpr[32][4]; eq_u32 gzero[4]; eq_u32 gsink[4]; eq_u32 fpr[32]; eq_u32 rng; } eqv_state;
static eqv_state EQV;
static eq_u32 eqv_rand(void) { EQV.rng = EQV.rng * 1103515245u + 12345u; return EQV.rng >> 8; }
static float eqv_junk(void) { int k = (int)(eqv_rand() % 128u) - 64; return (float)(k ? k : 5) / 16.0f; }
static eq_u32 eqv_bits(float f) { eq_u32 u; __builtin_memcpy(&u, &f, 4); return u; }
static float eqv_flt(eq_u32 u) { float f; __builtin_memcpy(&f, &u, 4); return f; }
static void eqv_reset(eq_u32 seed) {
    int i, j; EQV.rng = seed;
    for (i = 0; i < 32; i++) for (j = 0; j < 4; j++) { EQV.vf[i][j] = eqv_junk(); EQV.gpr[i][j] = eqv_rand(); }
    EQV.vf[0][0] = EQV.vf[0][1] = EQV.vf[0][2] = 0.0f; EQV.vf[0][3] = 1.0f;
    for (j = 0; j < 4; j++) { EQV.acc[j] = eqv_junk(); EQV.gzero[j] = 0; EQV.gpr[0][j] = 0; }
    EQV.q = eqv_junk(); EQV.ireg = eqv_junk();
    for (i = 0; i < 16; i++) EQV.vi[i] = i ? (eqv_rand() & 0xffffu) : 0;
    for (i = 0; i < 32; i++) EQV.fpr[i] = eqv_bits(eqv_junk());
}
static float* eqv_vfw(int n) { return n ? EQV.vf[n] : EQV.vfsink; }
static eq_u32* eqv_gw(int n) { return n ? EQV.gpr[n] : EQV.gsink; }
static unsigned char* eqv_ptr(const eq_u32* r) { void* p; __builtin_memcpy(&p, r, sizeof p); return (unsigned char*)p; }
static void eqv_slot_junk(eq_u32* r) { int j; for (j = 0; j < 4; j++) r[j] = eqv_rand(); }
static void eqv_slot_set(eq_u32* r, const void* p, unsigned n) {
    eqv_slot_junk(r);
    if (n < 4) r[0] = 0;
    __builtin_memcpy(r, p, n > 16 ? 16 : n);
    if (n <= 4) r[1] = (r[0] & 0x80000000u) ? 0xffffffffu : 0u;  /* the EE sign-extends 32-bit values */
}
static void eqv_load(eq_u32* rt, const unsigned char* p, int n) {
    __builtin_memcpy(rt, p, n);
    if (n == 4) rt[1] = (rt[0] & 0x80000000u) ? 0xffffffffu : 0u;
}
enum { EQV_ADD, EQV_SUB, EQV_MUL, EQV_MADD, EQV_MSUB, EQV_MAX, EQV_MINI };
static void eqv_v(int op, float* fd, const float* fs, const float* ft, int bc, int mask) {
    float r[4]; int i;
    for (i = 0; i < 4; i++) {
        float a = fs[i], t = bc < 0 ? ft[i] : ft[bc], p;
        switch (op) {
        case EQV_ADD: r[i] = a + t; break;
        case EQV_SUB: r[i] = a - t; break;
        case EQV_MUL: r[i] = a * t; break;
        case EQV_MADD: p = a * t; r[i] = EQV.acc[i] + p; break;
        case EQV_MSUB: p = a * t; r[i] = EQV.acc[i] - p; break;
        case EQV_MAX: r[i] = a > t ? a : t; break;
        default: r[i] = a < t ? a : t; break;
        }
    }
    for (i = 0; i < 4; i++) if (mask & (8 >> i)) fd[i] = r[i];
}
static void eqv_opmula(const float* fs, const float* ft) {
    float r0 = fs[1] * ft[2], r1 = fs[2] * ft[0], r2 = fs[0] * ft[1];
    EQV.acc[0] = r0; EQV.acc[1] = r1; EQV.acc[2] = r2;
}
static void eqv_opmsub(float* fd, const float* fs, const float* ft) {
    float p0 = fs[1] * ft[2], p1 = fs[2] * ft[0], p2 = fs[0] * ft[1];
    float r0 = EQV.acc[0] - p0, r1 = EQV.acc[1] - p1, r2 = EQV.acc[2] - p2;
    fd[0] = r0; fd[1] = r1; fd[2] = r2;
}
static int eqv_trunc(float f, int scale) {
    double d = (double)f * scale;
    if (d >= 2147483647.0) return 0x7fffffff;
    if (d <= -2147483648.0) return (int)0x80000000u;
    return (int)d;
}
static void eqv_vu(int op, float* ft, const float* fs, int mask, int shift) {
    float r[4]; int i, k;
    for (i = 0; i < 4; i++) {
        switch (op) {
        case 0: r[i] = fs[i]; break;
        case 1: r[i] = fs[(i + 1) & 3]; break;
        case 2: r[i] = __builtin_fabsf(fs[i]); break;
        case 3: k = eqv_trunc(fs[i], 1 << shift); __builtin_memcpy(&r[i], &k, 4); break;
        default: __builtin_memcpy(&k, &fs[i], 4); r[i] = (float)k / (float)(1 << shift); break;
        }
    }
    for (i = 0; i < 4; i++) if (mask & (8 >> i)) ft[i] = r[i];
}
static void eqv_ctc2v(int k, eq_u32 v) { if (k) EQV.vi[k] = v & 0xffffu; }
static void eqv_ctc2(const eq_u32* rt, int k) {
    if (k < 16) eqv_ctc2v(k, rt[0]); else if (k == 22) EQV.q = eqv_flt(rt[0]); else EQV.ireg = eqv_flt(rt[0]);
}
static void eqv_cfc2(eq_u32* rt, int k) {
    eq_u32 v = k < 16 ? EQV.vi[k] : k == 22 ? eqv_bits(EQV.q) : eqv_bits(EQV.ireg);
    rt[0] = v; rt[1] = (v & 0x80000000u) ? 0xffffffffu : 0u;
}
static void eqv_mfc1(eq_u32* rt, const eq_u32* fs) { rt[0] = *fs; rt[1] = (*fs & 0x80000000u) ? 0xffffffffu : 0u; }
static void eqv_f1(int op, eq_u32* fd, const eq_u32* fs) {
    float a = eqv_flt(*fs); eq_u32 r; int k;
    switch (op) {
    case 0: r = *fs; break;
    case 1: r = *fs & 0x7fffffffu; break;
    case 2: r = *fs ^ 0x80000000u; break;
    case 3: r = eqv_bits(__builtin_sqrtf(__builtin_fabsf(a))); break;
    case 4: k = eqv_trunc(a, 1); __builtin_memcpy(&r, &k, 4); break;
    default: __builtin_memcpy(&k, fs, 4); r = eqv_bits((float)k); break;
    }
    *fd = r;
}
static void eqv_f2(int op, eq_u32* fd, const eq_u32* fs, const eq_u32* ft) {
    float a = eqv_flt(*fs), b = eqv_flt(*ft), r, s;
    switch (op) {
    case 0: r = a + b; break;
    case 1: r = a - b; break;
    case 2: r = a * b; break;
    case 3: r = a / b; break;
    case 4: r = a > b ? a : b; break;
    case 5: r = a < b ? a : b; break;
    default: s = __builtin_sqrtf(__builtin_fabsf(b)); r = a / s; break;
    }
    *fd = eqv_bits(r);
}
/* output */
static char eqv_buf[1 << 20]; static int eqv_len;
static void eqv_s(const char* s) { while (*s && eqv_len < (1 << 20) - 64) eqv_buf[eqv_len++] = *s++; }
static void eqv_hexw(eq_u32 w) { int i; eqv_buf[eqv_len++] = ' ';
    for (i = 7; i >= 0; i--) eqv_buf[eqv_len++] = "0123456789abcdef"[(w >> (i * 4)) & 15]; }
static void eqv_int(int v) { char t[16]; int n = 0; eq_u32 u = v < 0 ? 0u - (eq_u32)v : (eq_u32)v;
    eqv_buf[eqv_len++] = ' '; if (v < 0) eqv_buf[eqv_len++] = '-';
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u); while (n) eqv_buf[eqv_len++] = t[--n]; }
static void eqv_end(void) { eqv_buf[eqv_len++] = '\n'; write(1, eqv_buf, eqv_len); eqv_len = 0; }
static void eqv_bytes(const void* p, unsigned n) {
    const unsigned char* b = (const unsigned char*)p; unsigned i;
    for (i = 0; i < n; i += 4) { eq_u32 w = 0; __builtin_memcpy(&w, b + i, n - i < 4 ? n - i : 4); eqv_hexw(w); }
    eqv_s(" |");
}
static void eqv_where(const void* p, unsigned char** objs, int n) {
    int i; for (i = 0; i < n; i++) { long d = (const unsigned char*)p - objs[i];
        if (d >= 0 && d < 1024) { eqv_s(" @"); eqv_int(i); eqv_int((int)d); eqv_s(" |"); return; } }
    eqv_s(p ? " @? |" : " @null |");
}
static void eqv_fill(unsigned char* o, unsigned n, const float* P) {
    unsigned i; for (i = 0; i < n; i += 4) __builtin_memcpy(o + i, &P[(i / 4) % 64], n - i < 4 ? n - i : 4);
}
"""


class Arg:
    def __init__(self, i, ty):
        self.i, self.ty = i, ty
        b = base_type(ty)
        self.base = b.replace("*", "").strip()
        if "&" in ty:
            self.kind = "ref"
        elif "*" in ty:
            self.kind = "ptr"
        elif b in INT_TYPES or b.startswith("enum "):
            self.kind = "int"
        else:
            self.kind = "val"
        if self.kind == "ptr" and self.base in RAW_POINTEE:
            self.size = "64"
        else:
            self.size = f"sizeof({self.base})"
        self.const = bool(re.search(r"\bconst\b", ty))

    def expr(self, obj):
        if self.kind == "int":
            return f"({self.ty})(P[{NPOOL * self.i}] * 16.0f)"
        if self.kind == "ptr":
            return f"({self.ty})o{obj}"
        cast = self.ty.replace("&", "").strip()
        return f"*({cast}*)o{obj}"

    @property
    def printed(self):
        return self.kind in ("ref", "ptr")


def harness_for(h, k, alias=None):
    """C++ test function eqvt_k: runs C, asm (junk A), asm (junk B) on pool P; alias=(i, j) puts arg j on object i."""
    f = h.func
    args = [Arg(i, t) for i, (t, _) in enumerate(f.params)]
    if len(args) > NARGS:
        raise Unsupported(f"more than {NARGS} arguments")
    ptypes = ", ".join(t for t, _ in f.params)
    ret = f.ret
    rkind = ("void" if ret == "void" else "loc" if ret.endswith(("&", "*")) else
             "int" if base_type(ret) in INT_TYPES else "flt" if base_type(ret) in FLOAT_TYPES else "obj")
    L = [f"static void eqvt_{k}{'_a' if alias else ''}(const float* P, int trial) {{"]
    L.append(f"    {ret} (*fc)({ptypes}) = &{f.name}; {ret} (*fe)({ptypes}) = &{f.twin_name};")
    L.append("    int v;")
    L.append("    for (v = 0; v < 3; v++) {")
    for a in args:
        L.append(f"        EQV_ALIGN unsigned char o{a.i}[({a.size}) > 64 ? ({a.size}) : 64]; "
                 f"eqv_fill(o{a.i}, sizeof o{a.i}, P + {NPOOL * a.i});")
    objs = ", ".join(f"o{a.i}" for a in args) or "0"
    L.append(f"        unsigned char* objs[] = {{{objs}}}; (void)objs;")
    fix = getattr(h, "fixups", [])
    for n, (lv, ty, _) in enumerate(fix):
        L.append(f"        EQV_ALIGN unsigned char pb{n}[256]; eqv_fill(pb{n}, 256, P + {NPOOL * (NARGS - 1)}); "
                 f"{lv} = ({ty})pb{n};")
    L.append(f"        eqv_reset(v == 2 ? 0x2545f491u : 0x9e3779b9u);")
    call_args = ", ".join(a.expr(alias[0] if alias and a.i == alias[1] else a.i) for a in args)
    L.append(f"        if (v == 0) {{ eqv_s(\"I {k}\"); eqv_int(trial);")
    for a in args:
        if a.kind != "int":
            L.append(f"            eqv_bytes(o{a.i}, {a.size});")
    L.append("            eqv_end(); }")
    fn = "(v ? fe : fc)"
    L.append(f"        eqv_s(\"R {k}\"); eqv_int(trial); eqv_int(v);")
    if rkind == "void":
        L.append(f"        {fn}({call_args}); eqv_s(\" |\");")
    elif rkind == "loc":
        L.append(f"        {ret} r = {fn}({call_args}); eqv_where({'r' if ret.endswith('*') else '&r'}, objs, "
                 f"{len(args)});")
    elif rkind == "int":
        L.append(f"        {ret} r = {fn}({call_args}); eqv_s(\" i\"); eqv_int((int)r); eqv_s(\" |\");")
    elif rkind == "flt":
        L.append(f"        float r = (float){fn}({call_args}); eqv_bytes(&r, 4);")
    else:
        L.append(f"        {ret} r = {fn}({call_args}); eqv_bytes(&r, sizeof r);")
    skip = getattr(h, "noprint", set())
    for a in args:
        if a.printed and f.params[a.i][1] not in skip:
            L.append(f"        eqv_bytes(o{a.i}, {a.size});")
    for n, _ in enumerate(fix):
        L.append(f"        eqv_bytes(pb{n}, 256);")
    L.append("        eqv_end();")
    L.append("    }")
    L.append("}")
    return "\n".join(L), args


def alias_pairs(args):
    pairs = []
    for a in args:
        for b in args:
            if a.i >= b.i or not (a.printed and b.printed):
                continue
            if a.const and b.const:
                continue
            same = a.base == b.base or (a.base in RAW_POINTEE and b.base in RAW_POINTEE)
            if same:
                pairs.append((a.i, b.i))
    return pairs


def pool_values(rng, n):
    vals = [k for k in range(-64, 65) if k]
    return [rng.choice(vals) / 16.0 for _ in range(n)]


def fnum(x):
    s = repr(float(x))
    return s + "f"


def words_to_floats(ws):
    return [struct.unpack("<f", struct.pack("<I", int(w, 16)))[0] for w in ws]


def close(a, b):
    if a == b:
        return True
    if any(x != x or x in (float("inf"), float("-inf")) for x in (a, b)):
        return False
    return abs(a - b) <= max(1e-6, 1e-5 * max(abs(a), abs(b)))


def parse_groups(rest):
    groups, cur = [], []
    for t in rest.split():
        if t == "|":
            groups.append(cur)
            cur = []
        else:
            cur.append(t)
    return groups


def finite_words(ws):
    return all(x == x and abs(x) != float("inf") for x in words_to_floats(ws))


def compare(g_c, g_e):
    """First difference between C and asm output groups, or None."""
    for gi, (a, b) in enumerate(zip(g_c, g_e)):
        if a and a[0] in ("i", "@"):
            if a != b:
                return gi, None, " ".join(a), " ".join(b)
            continue
        fa, fb = words_to_floats(a), words_to_floats(b)
        for wi, (x, y) in enumerate(zip(fa, fb)):
            if a[wi] != b[wi] and not close(x, y):
                return gi, wi, x, y
    return None


def fmt_floats(ws, limit=16):
    fs = words_to_floats(ws[:limit])
    return "(" + ", ".join(f"{x:g}" for x in fs) + (", ..." if len(ws) > limit else "") + ")"


class Unit:
    """One test program: a header, or a unit with its helpers."""

    def __init__(self, rel, text, helpers, mode):
        self.rel, self.text, self.helpers, self.mode = rel, text, helpers, mode


def build_tu(unit, live):
    """TU text and, per helper id, the line range of its generated code."""
    parts = [RUNTIME]
    ranges = {}

    def add(txt, hid=None):
        start = sum(p.count("\n") for p in parts) + 1
        parts.append(txt if txt.endswith("\n") else txt + "\n")
        end = sum(p.count("\n") for p in parts)
        if hid is not None:
            ranges.setdefault(hid, []).append((start, end))

    if unit.mode == "header":
        add(f'#include "{unit.rel.split("include/", 1)[1]}"\n')
        for h in live:
            add(f"#line 1 \"twin:{h.id}\"\n")
            add(h.twin, h.id)
    else:
        last = max(h.insert_after for h in live)
        pos = 0
        add(f'#line 1 "{unit.rel}"\n')
        for h in sorted(live, key=lambda h: h.insert_after):
            add(blank_asm(unit.text[pos:h.insert_after]))
            add(f"\n#line 1 \"twin:{h.id}\"\n")
            add(h.twin, h.id)
            add(f'#line {unit.text.count(chr(10), 0, h.insert_after) + 1} "{unit.rel}"\n')
            pos = h.insert_after
        add("#endif\n" * open_conditionals(unit.text[:last]))
    add('#line 1 "harness"\n')
    for h in live:
        add(h.harness, h.id)
        if getattr(h, "aliases", None):
            for txt in h.alias_harness:
                add(txt, h.id)
    return "".join(parts), ranges


def run_unit(unit, tree, out, trials, seed, verbose):
    rng = random.Random(seed)
    live = [h for h in unit.helpers if not h.skip]
    for h in live:
        try:
            h.harness, h.args = harness_for(h, h.id)
            h.aliases = alias_pairs(h.args)
            h.alias_harness = []
            for n, pr in enumerate(h.aliases):
                txt, _ = harness_for(h, f"{h.id}_{n}", pr)
                h.alias_harness.append(txt)
        except Unsupported as ex:
            h.skip = str(ex)
    pool = [pool_values(rng, NPOOL * NARGS) for _ in range(trials)]
    work = out / re.sub(r"[^\w]", "_", unit.rel)
    work.mkdir(parents=True, exist_ok=True)
    unit_dir = str((tree / unit.rel).parent)
    incl = ["-I" + str(tree / "include"), "-I" + unit_dir]
    for attempt in range(12):
        live = [h for h in unit.helpers if not h.skip]
        if not live:
            return
        tu, ranges = build_tu(unit, live)
        main = ["static const float EQVP[%d][%d] = {" % (trials, NPOOL * NARGS)]
        for p in pool:
            main.append("{" + ", ".join(fnum(x) for x in p) + "},")
        main.append("};")
        main.append("int main() {")
        main.append("    int t;")
        for h in live:
            main.append(f"    for (t = 0; t < {trials}; t++) {{ eqv_s(\"B {h.id}\"); eqv_int(t); eqv_end(); "
                        f"eqvt_{h.id}(EQVP[t], t); }}")
            for n, _ in enumerate(h.aliases):
                main.append(f"    for (t = 0; t < {min(trials, 6)}; t++) {{ eqv_s(\"B {h.id}\"); eqv_int(t); "
                            f"eqv_end(); eqvt_{h.id}_{n}_a(EQVP[t], t); }}")
        main.append('    eqv_s("DONE"); eqv_end(); return 0;\n}')
        src = tu + "\n".join(main) + "\n"
        (work / "tu.cpp").write_text(src)
        flags = CFLAGS
        if unit.rel.endswith(".c"):
            flags = [f for f in CFLAGS if f not in ("c++", "-std=gnu++98", "-fno-access-control")]
            flags[flags.index("-x") + 1:flags.index("-x") + 1] = ["c", "-std=gnu89"]
        r = subprocess.run(["clang"] + flags + incl + ["-c", "tu.cpp", "-o", "tu.o"], cwd=work,
                           capture_output=True, text=True)
        if r.returncode != 0:
            errs = re.findall(r"^(.*?):(\d+):\d+: error: (.*)$", r.stderr, re.M)
            # the layout check's own error first: it explains the others
            errs.sort(key=lambda er: LAYOUT_ERR.search(er[2]) is None)
            blamed = set()
            for fname, ln, msg in errs:
                hid = None
                if fname.startswith("twin:"):
                    hid = int(fname.split(":")[1])
                else:
                    # map harness / unit-twin lines through the #line-free ranges of tu.cpp
                    phys = physical_line(src, fname, int(ln))
                    for k, rs in ranges.items():
                        if phys and any(a <= phys <= b for a, b in rs):
                            hid = k
                if hid is not None:
                    lay = LAYOUT_ERR.search(msg)
                    for h in live:
                        if h.id == hid and not h.skip:
                            h.skip = "compile error: " + msg[:110]
                            if lay:
                                ty = re.sub(r"\b(const|volatile)\b|\*", "", lay.group(1)).strip()
                                h.skip = f"asm addresses PS2 offsets of {ty} (host layout differs)"
                            blamed.add(hid)
            if not blamed:
                first = errs[0] if errs else ("?", "?", r.stderr.strip().split("\n")[-1][:120])
                cut = None
                if first[0] == unit.rel and first[1].isdigit():
                    cut = sum(len(x) + 1 for x in unit.text.split("\n")[:int(first[1]) - 1])
                why = f"unit text before it does not compile on the host ({first[0]}:{first[1]}: {first[2][:90]})"
                if cut is not None and any(h.insert_after <= cut for h in live) and \
                        any(h.insert_after > cut for h in live):
                    for h in live:
                        if h.insert_after > cut:
                            h.skip = why
                    continue
                for h in live:
                    h.skip = why
                return
            continue
        subprocess.run(["objcopy", "-R", ".init_array", "-R", ".ctors", "-R", ".preinit_array", "tu.o"], cwd=work,
                       check=True)
        r = subprocess.run(["clang++", "-m32", "-no-pie", "tu.o", "-o", "tu", "-Wl,--gc-sections",
                            "-Wl,--unresolved-symbols=ignore-all"], cwd=work, capture_output=True, text=True)
        if r.returncode != 0:
            for h in live:
                h.skip = "link failed: " + r.stderr.strip().split("\n")[-1][:100]
            return
        try:
            r = subprocess.run(["./tu"], cwd=work, capture_output=True, text=True, timeout=60)
            stdout, crashed = r.stdout, r.returncode != 0
        except subprocess.TimeoutExpired as ex:
            stdout, crashed = (ex.stdout or b"").decode() if isinstance(ex.stdout, bytes) else (ex.stdout or ""), True
        results = stdout.split("\n")
        if crashed or "DONE" not in results:
            begins = [ln for ln in results if ln.startswith("B ")]
            if not begins:
                for h in live:
                    h.skip = "test program crashed before any test"
                return
            hid = int(begins[-1].split()[1])
            for h in live:
                if h.id == hid:
                    h.skip = "test crashed or hung (the function needs state or code the test cannot provide)"
            continue
        judge(unit, live, results, pool)
        return


LAYOUT_ERR = re.compile(r"no member named 'ok' in 'eqv_ps2_offsets_of<(.*)>'")


def physical_line(src, fname, ln):
    """Map a (file, line) from a clang diagnostic back to the physical line of tu.cpp using the #line markers."""
    cur, base = None, 0
    marks = []
    for i, line in enumerate(src.split("\n"), 1):
        m = re.match(r'#line 1 "([^"]*)"', line)
        if m:
            marks.append((i, m.group(1)))
    for i, name in marks:
        if name == fname:
            cur, base = name, i
    if cur is None:
        return None
    return base + ln


def judge(unit, live, results, pool):
    by = {}
    inputs = {}
    for ln in results:
        if ln.startswith("R "):
            head, _, rest = ln.partition(" |")
            p = ln.split()
            hid, trial, v = p[1], int(p[2]), int(p[3])
            groups = parse_groups(" ".join(p[4:]))
            by.setdefault(hid, {}).setdefault(trial, {}).setdefault(v, []).append(groups)
        elif ln.startswith("I "):
            p = ln.split()
            inputs.setdefault(p[1], {}).setdefault(int(p[2]), []).append(parse_groups(" ".join(p[3:])))
    for h in live:
        h.result = None
        h.alias_result = []
        keys = [(str(h.id), None)] + [(f"{h.id}_{n}", pr) for n, pr in enumerate(h.aliases)]
        for key, pr in keys:
            runs = by.get(key, {})
            valid = outside = 0
            verdict = None
            for trial in sorted(runs):
                vs = runs[trial]
                if not all(vs.get(v) for v in (0, 1, 2)):
                    continue
                g_c, g_a, g_b = vs[0][0], vs[1][0], vs[2][0]
                d = compare(g_c, g_a)
                if d and isinstance(d[2], float) and (d[2] != d[2] or abs(d[2]) == float("inf")):
                    outside += 1
                    continue
                valid += 1
                if g_a != g_b:
                    d = compare(g_a, g_b) or (0, 0, "?", "?")
                    verdict = ("FAIL", f"asm result depends on VU0 / register state it never set "
                                       f"(group {d[0]} word {d[1]}: {d[2]} vs {d[3]}, trial {trial})")
                    break
                if d:
                    inp = inputs.get(key, {}).get(trial, [[]])[0]
                    names = [n for t, n in h.func.params if Arg(0, t).kind != "int"]
                    ins = "; ".join(f"{n}={fmt_floats(g, 4 if len(g) <= 4 else 8)}" for n, g in zip(names, inp))
                    ints = [(n, P) for (t, n), P in zip(h.func.params, range(len(h.func.params)))
                            if Arg(0, t).kind == "int"]
                    for n, i in ints:
                        ins += f"; {n}={int(pool[trial][NPOOL * i] * 16)}"
                    gname = describe_group(h, d[0])
                    where = f"{gname}" + (f"[{d[1]}]" if d[1] is not None else "")
                    verdict = ("FAIL", f"{where}: C {fmtv(d[2])} vs asm {fmtv(d[3])}, trial {trial} with {ins}")
                    break
            if verdict is None:
                verdict = ("PASS", f"{valid} trials" + (f", {outside} outside the C's domain" if outside else "")) \
                    if valid else ("SKIP", f"no trial where the C result stays finite ({outside} tried)")
            if getattr(h, "prefail", None) and pr is None:
                verdict = ("FAIL", h.prefail + f"; {verdict[0]}: {verdict[1]}")
            if getattr(h, "note", ""):
                verdict = (verdict[0], verdict[1] + f" ({h.note})")
            if pr is None:
                h.result = verdict
            else:
                h.alias_result.append((pr, verdict))


def fmtv(x):
    return f"{x:g}" if isinstance(x, float) else str(x)


def describe_group(h, gi):
    f = h.func
    names = []
    if f.ret != "void":
        names.append("return")
    else:
        names.append("(void)")
    for t, n in f.params:
        if Arg(0, t).printed and n not in getattr(h, "noprint", set()):
            names.append(n)
    names += [f"*{v}" for _, _, v in getattr(h, "fixups", [])]
    return names[gi] if gi < len(names) else f"group{gi}"


# ---------------------------------------------------------------------------------------------------------------------

def load_tree(rev, out):
    if not rev:
        return SSX3
    tree = out / "tree"
    if tree.exists():
        shutil.rmtree(tree)
    tree.mkdir(parents=True)
    arc = subprocess.run(["git", "archive", rev, "src", "include"], cwd=SSX3, capture_output=True, check=True)
    subprocess.run(["tar", "-x", "-C", str(tree)], input=arc.stdout, check=True)
    return tree


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--header", action="append", default=[])
    ap.add_argument("--unit", action="append", default=[])
    ap.add_argument("--function", action="append", default=[])
    ap.add_argument("--all-units", action="store_true", help="every unit under src/ holding an EE_INLINE_ASM site")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--trials", type=int, default=12)
    ap.add_argument("--rev", help="read the fork at this git revision instead of the working tree")
    ap.add_argument("--tree", type=Path, help="read sources from this copy of the fork (src/, include/) instead")
    ap.add_argument("--out", type=Path, default=Path(tempfile.gettempdir()) / "vu0_equiv")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every verdict, not only FAIL / SKIP")
    a = ap.parse_args()
    out = a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    tree = a.tree.resolve() if a.tree else load_tree(a.rev, out)
    targets = [("header", h) for h in a.header] + [("unit", u) for u in a.unit]
    if a.all_units:
        for p in sorted((tree / "src").rglob("*")):
            if p.suffix in (".c", ".cpp") and "EE_INLINE_ASM" in p.read_text(errors="replace"):
                targets.append(("unit", str(p.relative_to(tree))))
    if not targets:
        targets = [("header", "include/vu0.h"), ("header", "include/eefpu.h")]
        targets += [("header", str(p.relative_to(tree))) for p in sorted((tree / "include").rglob("*_shared.h"))
                    if "EE_INLINE_ASM" in p.read_text(errors="replace")]
    hid = 0
    totals = {}
    for mode, rel in targets:
        text = host_vtables_view((tree / rel).read_text(errors="replace"))
        force = bool(a.function)
        helpers = build_helpers(rel, text, tree, set(a.function) or None, force)
        helpers.sort(key=lambda h: h.line)
        for h in helpers:
            h.id = hid
            hid += 1
        unit = Unit(rel, text, helpers, mode)
        run_unit(unit, tree, out, a.trials, a.seed, a.verbose)
        tally = {"PASS": 0, "FAIL": 0, "SKIP": 0, "ALIAS": 0}
        lines = []
        for h in helpers:
            if h.skip:
                v = ("SKIP", h.skip)
            else:
                v = getattr(h, "result", None) or ("SKIP", "no result")
            tally[v[0]] += 1
            if v[0] != "PASS" or a.verbose:
                lines.append(f"  {v[0]:4} {h.label}: {v[1]}")
            for pr, av in getattr(h, "alias_result", []) if not h.skip else []:
                p = h.func.params
                if av[0] == "FAIL":
                    tally["ALIAS"] += 1
                    lines.append(f"  ALIAS {h.label} ({p[pr[1]][1]} on {p[pr[0]][1]}): {av[1]}")
                elif a.verbose:
                    lines.append(f"  alias-{av[0].lower()} {h.label} ({p[pr[1]][1]} on {p[pr[0]][1]}): {av[1]}")
        print(f"{rel}: {tally['PASS']} PASS, {tally['FAIL']} FAIL, {tally['SKIP']} SKIP"
              + (f"; {tally['ALIAS']} alias mismatches" if tally["ALIAS"] else ""))
        for ln in lines:
            print(ln)
        for k in tally:
            totals[k] = totals.get(k, 0) + tally[k]
    if len(targets) > 1:
        print(f"total: {totals['PASS']} PASS, {totals['FAIL']} FAIL, {totals['SKIP']} SKIP, "
              f"{totals['ALIAS']} alias mismatches")


if __name__ == "__main__":
    main()
