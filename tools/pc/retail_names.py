#!/usr/bin/env python3
"""The PS2's name of a member function from the host compiler's: `_ZN3cAI10setAIStateEi` -> `setAIState__3cAIi`.

The game's classes carry no asm labels: ee-gcc (g++ 2.95) and the host's clang each give a member their own name. The
retail name is the one everything else in the tree goes by (INCLUDE_ASM, config/, host/replaced_functions.txt, the sound
seam, the vtables in the retail data), so the host build gives each member of the game its retail name as soon as a
unit is compiled (host_compile.py, host_build.py, host_win32.ir_fix), and the source checkers do the same to libclang's
names (link_name). Only names the game has are touched: the g++ name must be a function's in config/.
Constructors and destructors keep clang's names (it makes two or three functions of each, g++ one).

    python3 -I tools/pc/retail_names.py [NAME...]    # translate; without names: the self-test
"""
import functools
import re
import subprocess
import sys
from pathlib import Path

_BASIC = {"v": "v", "b": "b", "c": "c", "a": "Sc", "h": "Uc", "s": "s", "t": "Us", "i": "i", "j": "Ui", "l": "l",
          "m": "Ul", "x": "x", "y": "Ux", "f": "f", "d": "d", "e": "r", "w": "w", "z": "e"}
_OPS = {"nw": "nw", "na": "vn", "dl": "dl", "da": "vd", "aS": "as", "eq": "eq", "ne": "ne", "lt": "lt", "gt": "gt",
        "le": "le", "ge": "ge", "pl": "pl", "mi": "mi", "ml": "ml", "dv": "dv", "rm": "md", "pL": "apl", "mI": "ami",
        "mL": "aml", "dV": "adv", "rM": "amd", "ix": "vc", "cl": "cl", "pt": "rf", "pm": "rm", "nt": "nt", "co": "co",
        "pp": "pp", "mm": "mm", "an": "ad", "or": "or", "eo": "er", "aa": "aa", "oo": "oo", "ls": "ls", "rs": "rs",
        "aN": "aad", "oR": "aor", "eO": "aer", "lS": "als", "rS": "ars", "cm": "cm", "ng": "mi", "de": "ml",
        "ad": "ad", "ps": "pl"}
# The EE's long has 64 bits: the host's headers spell it long long. tSongMask is a struct on the host where the game has
# a long, signed or not (sound/songmask.h).
_EE_TYPES = ({"x": "l", "y": "Ul", "9tSongMask": "Ul"}, {"x": "l", "y": "Ul", "9tSongMask": "l"}, {})
_NEVER = re.compile(r"[US]?[vcsilxfdrwe]")     # g++ never abbreviates a number type (bool is one it does)


class Unread(ValueError):
    """A construct this does not translate."""


def index(n: int) -> str:
    return str(n) if n < 10 else f"{n}_"


def fold(params: list, first: int) -> str:
    """g++'s parameter list with its T / N abbreviations; first: the index of the first parameter (checked against the
    names of the July 2003 preview: the workspace's tools/gnu2mangle.py --self-test)."""
    out, seen, i = [], {}, 0
    while i < len(params):
        p = params[i]
        if _NEVER.fullmatch(p):
            out.append(p)
            i += 1
            continue
        # the type itself or, seen before, T; then the run of the same type after it, T for one and N for more
        out.append(p if p not in seen else "T" + index(seen[p]))
        seen.setdefault(p, first + i)
        n = 1
        while i + n < len(params) and params[i + n] == p:
            n += 1
        if n > 1:
            out.append("T" + index(seen[p]) if n == 2 else f"N{index(n - 1)}{index(seen[p])}")
        i += n
    return "".join(out)


class _Reader:
    def __init__(self, s: str, ee: dict):
        self.s, self.i, self.subs, self.ee = s, 0, [], ee
        self.own = ""       # a member template's arguments: `1Z14SplineCallback`

    def peek(self, t: str) -> bool:
        if self.s.startswith(t, self.i):
            self.i += len(t)
            return True
        return False

    def number(self) -> int:
        m = re.compile(r"\d+").match(self.s, self.i)
        if not m:
            raise Unread(self.s)
        self.i = m.end()
        return int(m[0])

    def source(self) -> str:
        n = self.number()
        self.i += n
        return f"{n}{self.s[self.i - n:self.i]}"

    def sub(self):
        """After an S: the type or name it stands for."""
        m = re.compile(r"([0-9A-Z]*)_").match(self.s, self.i)
        if not m:
            raise Unread(self.s)        # St, Ss...: the host's library
        self.i = m.end()
        n = int(m[1], 36) + 1 if m[1] else 0
        if n >= len(self.subs):
            raise Unread(self.s)
        return self.subs[n]

    def targs(self) -> str:
        """After an I: a template's type arguments."""
        args = []
        while not self.peek("E"):
            if self.peek("L"):
                raise Unread(self.s)
            args.append("Z" + self.type())
        return f"{len(args)}{''.join(args)}"

    def nested(self, function: bool):
        """After an N: -> (const, [the names' codes]); for a function the last is its own (name, not a code)."""
        const = False
        while self.s[self.i] in "rVK":
            const |= self.s[self.i] == "K"
            self.i += 1
        parts = []
        while not self.peek("E"):
            if self.peek("S"):
                parts = list(self.sub())
                continue
            if self.peek("I"):
                args = self.targs()
                if function and self.s.startswith("E", self.i):
                    self.own = args         # the function's own arguments, not a class's
                    continue
                parts[-1] = "t" + parts[-1] + args
            elif self.s[self.i].isdigit():
                parts.append(self.source())
            else:
                op = self.s[self.i:self.i + 2]
                if not function or op not in _OPS:
                    raise Unread(self.s)
                self.i += 2
                parts.append("__" + _OPS[op])
                continue
            if not (function and self.s.startswith("E", self.i)):     # (a template's name counts, a function's not)
                self.subs.append(tuple(parts))
        return const, parts

    @staticmethod
    def join(parts) -> str:
        return parts[0] if len(parts) == 1 else f"Q{len(parts)}{''.join(parts)}" if len(parts) < 10 else \
            f"Q_{len(parts)}_{''.join(parts)}"

    def type(self) -> str:
        c = self.s[self.i]
        if c in _BASIC:
            self.i += 1
            return self.ee.get(c, _BASIC[c])
        if c == "S":
            self.i += 1
            t = self.sub()
            if self.s.startswith("I", self.i):
                raise Unread(self.s)
            return t if isinstance(t, str) else self.join(t)
        if c == "T":
            m = re.compile(r"T(\d*)_").match(self.s, self.i)
            if not m or not self.own:
                raise Unread(self.s)
            self.i = m.end()
            self.subs.append(f"X{int(m[1]) + 1 if m[1] else 0}1")
            return self.subs[-1]
        if c.isdigit() or c == "N":
            if c == "N":
                self.i += 1
                return self.join(self.nested(False)[1])
            n = self.source()
            n = self.ee.get(n, n)
            self.subs.append((n,))
            if self.peek("I"):
                n = "t" + n + self.targs()
                self.subs.append((n,))
            return n
        self.i += 1
        if c in "PRKV":
            if c == "K" and self.peek("V"):
                t = "CV" + self.type()
            elif c == "V" and self.peek("K"):
                t = "CV" + self.type()
            else:
                t = {"P": "P", "R": "R", "K": "C", "V": "V"}[c] + self.type()
        elif c == "F":
            result, params = self.type(), []
            while not self.peek("E"):
                params.append(self.type())
            t = "F" + ("v" if params == ["v"] else fold(params, 0)) + "_" + result
        elif c == "A":
            n = self.number()
            if not self.peek("_"):
                raise Unread(self.s)
            t = f"A{n - 1}_" + self.type()
        else:
            raise Unread(self.s)
        self.subs.append(t)
        return t


def member(name: str, ee: dict = _EE_TYPES[0]) -> str:
    """The g++ 2.95 name of the member function clang calls NAME (`_ZN...`), "" for anything else. ee: what the host's
    types are on the EE."""
    if not name.startswith("_ZN") or name.startswith("_ZNSt"):
        return ""
    r = _Reader(name, ee)
    r.i = 3
    try:
        const, parts = r.nested(True)
        if len(parts) < 2:
            return ""
        own = re.sub(r"^\d+", "", parts[-1])
        result, params = r.type() if r.own else "", []       # (only a template's name has the result's type)
        while r.i < len(name):
            params.append(r.type())
    except (Unread, IndexError):
        return ""
    rest = f"{'C' if const else ''}{r.join(parts[:-1])}{'' if params == ['v'] else fold(params, 1)}"
    return f"{own}__H{r.own}_{rest}_{result}" if r.own else f"{own}__{rest}"


CONFIG = Path(__file__).absolute().parents[2] / "config"


@functools.lru_cache(maxsize=None)
def game() -> frozenset:
    """The retail names of the game's functions."""
    out = set()
    for f in ("symbol_addrs.txt", "gap_symbol_addrs.txt"):
        out.update(re.findall(r"^([\w$.]+)\s*=[^\n]*\btype:func\b", (CONFIG / f).read_text(encoding="latin-1"), re.M))
    return frozenset(out)


_BY_VALUE = re.compile(r"G(?=\d+[A-Za-z_])")


@functools.lru_cache(maxsize=None)
def _game_plain() -> dict:
    """{the retail name without the G g++ marks a class passed by value with: the retail name}: clang's names do not
    tell a class from an enum."""
    return {_BY_VALUE.sub("", n): n for n in game() if _BY_VALUE.search(n)}


@functools.lru_cache(maxsize=None)
def retail(name: str) -> str:
    """NAME, or the retail name of the game's member function it is."""
    if not name.startswith("_ZN"):
        return name
    for ee in _EE_TYPES:
        m = member(name, ee)
        if m in game():
            return m
        if m and _BY_VALUE.sub("", m) in _game_plain():
            return _game_plain()[_BY_VALUE.sub("", m)]
    return name


def link_name(cursor) -> str:
    """The retail link name of a libclang function or variable: its asm label, else its (translated) own."""
    return retail((cursor.mangled_name or cursor.spelling).lstrip("\x01"))


def ir(text: str) -> str:
    """LLVM IR with the game's members under their retail names. A C declaration of the same function (`extern "C" int
    update__3cAI(void*)`) and the member become one, as clang makes one function of a C name and an equal asm label: the
    definition stays, or the first declaration."""
    found = set()

    def one(m):
        n = retail(m[2])
        if n != m[2]:
            found.add(n)
        return m[1] + n
    text = re.sub(r"([@$])(_ZN[\w$.]+)", one, text)
    if not found:
        return text
    func = re.compile(r"(define|declare)\b[^@]*@([\w$.]+)\(|@([\w$.]+) = (external)\b")    # (its address, as data's)
    lines = text.split("\n")
    at = {}
    for i, ln in enumerate(lines):
        if ln.startswith(("define ", "declare ", "@")):
            m = func.match(ln)
            if m and (m[2] or m[3]) in found:
                at.setdefault(m[2] or m[3], []).append((("define", "declare", None).index(m[1]), i))
    drop = {i for v in at.values() for _, i in sorted(v)[1:]}
    return "\n".join(ln for i, ln in enumerate(lines) if i not in drop)


def rename_object(path: Path) -> int:
    """An ELF object's members under their retail names, in place -> how many."""
    listed = subprocess.run(["nm", str(path)], capture_output=True, text=True, check=True).stdout.splitlines()
    new = {n: retail(n) for n in {ln.split()[-1] for ln in listed if ln.strip()} if retail(n) != n}
    if new:
        table = path.with_suffix(".names")
        table.write_text("".join(f"{n} {t}\n" for n, t in sorted(new.items())))
        subprocess.run(["objcopy", f"--redefine-syms={table}", str(path)], check=True)
        table.unlink()
    return len(new)


TEST = {"_ZN3cAI10setAIStateEi": "setAIState__3cAIi", "_ZNK3cAI12getDangerManEv": "getDangerMan__C3cAI",
        "_ZN3cAI14setPodiumActorEi13eBECharacters": "setPodiumActor__3cAIi13eBECharacters",
        "_ZN12cGraphicsMan11RenderModelEPK15tInstanceRecordPK8t4MatrixS5_i":
            "RenderModel__12cGraphicsManPC15tInstanceRecordPC8t4MatrixT2i",
        "_ZN4luno8cLunoVar7castIntEv": "castInt__Q24luno8cLunoVar",
        "_ZN6cRider13checkForPunchEbb": "checkForPunch__6cRiderbT1", "_ZN1a1fEP1bS1_S1_PFvS1_iE": "f__1aP1bN21PFP1bi_v", "_ZN9cBXStringaSERKS_": "__as__9cBXStringRC9cBXString",
        "_ZN4luno10cLunoTable3getERKNS_8cLunoVarE": "get__Q24luno10cLunoTableRCQ24luno8cLunoVar",
        "_ZN2tlIiE3addERKiPA4_f": "add__t2tl1ZiRCiPA3_f",
        "_ZN9cSSXAudio16SetRadioPlayListEx": "SetRadioPlayList__9cSSXAudiol",
        "_ZN1aC1Ev": "",
        "_ZNK4nash4Cell7descendI14SplineCallbackEEvRKT_": "descend__H1Z14SplineCallback_CQ24nash4CellRCX01_v",
        "_ZN4nash5privy11QueryHelperI14SplineCallbackS2_9tBoundBoxE5helpXERKS2_S6_RKS3_PKNS_4CellERKNS_7CellKeyE":
            "helpX__Q34nash5privyt11QueryHelper3Z14SplineCallbackZ14SplineCallbackZ9tBoundBoxRC14SplineCallbackT1"
            "RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey", "_ZNSt3fooEv": "", "_Z1fv": "", "f": ""}

if __name__ == "__main__":
    if len(sys.argv) > 1:
        for n in sys.argv[1:]:
            print(n, member(n) or "-")
        sys.exit(0)
    bad = [(k, member(k), v) for k, v in TEST.items() if member(k) != v]
    for b in bad:
        print("retail_names: %s -> %r, want %r" % b)
    print(f"retail_names: {len(TEST) - len(bad)} of {len(TEST)} names as g++ 2.95 has them")
    sys.exit(1 if bad else 0)
