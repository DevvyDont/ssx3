#!/usr/bin/env python3
"""Track import round R2A1: SSX 3's world scripts (type-16 ColdSpell blocks) and their Luno bytecode.

    python3 -I tools/tracks/wscript.py [--iso ISO | --big BIG | --file F.ws] COMMAND [args]

COMMAND is one of:
    dis [--section S] [-o OUT]      a world-script file as text: the tables, the bindings and every script, disassembled
    asm TEXT --base BASE -o OUT     text -> a world-script file; BASE (a file) gives the header words and the collide
                                    tables (records, handles, entries, splines); the text's bindings are applied to them
    strip [--section S] -o OUT      the script-less form of a file (what the track compiler writes)
    check                           every retail type-16 block: parse / re-encode, and dis -> asm onto the stripped
                                    block, byte-identical; exits 1 on a failure
    inject --section S TEXT -o OUT  (--big) a compiled world with section S's world-script file rebuilt from TEXT
    funcs                           the script C functions (gLunoCFunctions) and their parameter fields

--iso reads /DATA/WORLDS/BAM.BIG from the user's own SSX 3 (NTSC-U) image, read only; --big reads a BIGF world;
--file reads one type-16 block. Disassemblies of retail scripts describe game data: keep them in scratch.

The file (tScriptFileHeader, include/wscript/wscriptcache.h; cWScriptCacheEntry::resolve, src/world/wscriptcache.cpp):
    0x00  the header (0x5C): cookie (halfword 0x1000), coldfusion, scriptcookie, the world checksum, then count + offset
          pairs of the global script ids (4 bytes each), the instance rows (0x18: six script ids: init, focus, collide,
          lose focus, expire, frame update), the missions (0x54), the processes (0x40), the tasks (0x38) and the script
          table (4 bytes: an offset per script), the collide records' offset, the handle count + offset, the record
          count + entry-table offset, the spline count + offset
    retail order, each table right after the previous: globals, instances, tasks, missions, processes, script table;
          zeros to 16; the scripts (Luno chunks), back to back; zeros to 16; the collide tables (FORMAT.md 15)
A script id (tResourceID) is section | index << 8: the index into the script table. A collide record's InstanceScriptId
(+8) is section | row << 8: the instance row of the instance(s) whose handle names the record (the binding).

A Luno chunk (tChunkHeader, include/luno/lunofunc.h; cLunoVM::execute, src/luno/lunovm.cpp):
    0x00  "LUN\\0", FunctionOffset, LiteralOffset, ChunkSize (retail: LiteralOffset = ChunkSize, no literals)
    0x10  the instruction words, up to FunctionOffset
    FunctionOffset: 16 bytes per function: -(the entry's offset in the chunk), the first instruction, the register
          count, the argument-stack depth. luno::cLunoVM::run sizes the registers from function 0's count, so function 0's
          is the largest. The world-script manager runs function 0 (cWScriptMan::runScript); register 0 holds the
          section's global table, register 1 the argument (nil).
An instruction word is op | A << 8 | B << 16 | C << 24; jumps keep a 16-bit target (an instruction index) in B-C; some
ops take the next word as an operand (OPS below).
"""
import argparse
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))    # -I leaves the script's folder out of sys.path
import sdb as S  # noqa: E402

HEAD = 0x5C
COOKIE = 0x1000
LUNO_SIG = 0x004E554C       # "LUN\0" (luno_cLunoFunc_init's kLunoChunkSignature)
NONE = 0xFFFFFFFF           # tResourceID::Invalid()
INSTANCE_EVENTS = ("init", "focus", "collide", "losefocus", "expire", "frame")   # eWScriptInstanceScript 0-5
SEC_COUNT = struct.Struct("<4s4s4sI19I")                # the header: 3 x 4 bytes, the checksum, 19 words

# The op codes (eLunoOpCode, src/luno/lunovm.cpp): mnemonic and operand form. Form letters, in operand order:
#   A / B / C  a register in byte A / B / C        K  a C-function argument key (field index) in byte A
#   b          a small value in byte B             T  a jump target in bytes B-C (16 bits)
#   X / R / I / F / N / L  the next word: hex (a hash index), a resource id, an int, a float32, a function of this
#              chunk, a jump target
# callc is A (result), its C function in byte B, its argument count in byte C. Unused bytes are 0, except retnil's A
# (0xFF): every retail word.
OPS = {
    0: ("jmp", "T"), 1: ("jt", "AT"), 2: ("jf", "AT"), 3: ("eq", "ABC"), 4: ("ne", "ABC"), 5: ("ge", "ABC"),
    6: ("gt", "ABC"), 7: ("le", "ABC"), 8: ("lt", "ABC"), 9: ("or", "ABC"), 10: ("and", "ABC"), 11: ("move", "AB"),
    12: ("add", "ABC"), 13: ("sub", "ABC"), 14: ("mul", "ABC"), 15: ("div", "ABC"), 16: ("pow", "ABC"),
    17: ("mod", "ABC"), 18: ("tset", "ABC"), 19: ("move2", "AB"), 20: ("loadx", "AX"), 21: ("loadid", "AR"),
    22: ("loadi", "AI"), 23: ("loadf", "AF"), 24: ("tget", "ABC"), 25: ("newtable", "A"), 27: ("call", "ABC"),
    28: ("tappend", "ABC"), 29: ("loadfn", "AN"), 30: ("loadnil", "A"), 31: ("ret", "A"), 32: ("push", "KB"),
    33: ("callc", "A"), 34: ("not", "AB"), 35: ("neg", "AB"), 36: ("forstep", "ABCL"), 37: ("pushi", "KI"),
    38: ("pushf", "KF"), 39: ("pushid", "KR"), 40: ("pushsi", "Kb"), 41: ("pushsf", "Kb"), 42: ("retnil", ""),
}
MNEMONIC = {m: (op, form) for op, (m, form) in OPS.items()}
PUSHES = (32, 37, 38, 39, 40, 41)

# The script C functions, gLunoCFunctions (D_00441F38) in index order: name (the retail symbol less "Func") and the
# parameter block's fields in field-index order (the key a push names; ":f" a float field, "[n]" an array, "k=" a
# field at index k). From the matched C (src/seg/seg_1FBE38.cpp, include/object/*.h: On Tour's t<Name>Data structs).
_PARTICLE = ("NumParticles NumBlur Duration:f Damp:f Size:f Life:f SizeR:f LifeR:f BlurStep:f OffX:f OffY:f OffZ:f "
             "R0X:f R0Y:f R0Z:f R1X:f R1Y:f R1Z:f VelX:f VelY:f VelZ:f R0VX:f R0VY:f R0VZ:f R1VX:f R1VY:f R1VZ:f "
             "R2VX:f R2VY:f R2VZ:f ForceX:f ForceY:f ForceZ:f StartColA:f StartColR:f StartColG:f StartColB:f "
             "EndColA:f EndColR:f EndColG:f EndColB:f R0A:f R0R:f R0G:f R0B:f R1A:f R1R:f R1G:f R1B:f TextureId "
             "BlendMode SizeFinal:f NumFlipTextures FlipTextureRate:f")
_ANIM = "InstId Type Dir FromTime:f ToTime:f Speed:f SpeedRange:f StartTime:f RandomStart ForceVisible"
_RAIL8 = ("InstId InstId1 InstId2 InstId3 InstId4 InstId5 InstId6 InstId7 InstId8 Mesh1 Mesh2 Mesh3 Mesh4 Mesh5 "
          "Mesh6 Mesh7 Mesh8 Flags")
CFUNCS = (
    ("MakeObject", "InstId Solid ForceVisible"), ("MakeDebounce", "InstId Time:f Type Visible"),
    ("MakeDead", "InstId Type"), ("MakeAnimObject", _ANIM), ("MakeAnimDelta", _ANIM),
    ("MakeAnimCombo", _ANIM + " FromTime2:f ToTime2:f Speed2:f Stop"),
    ("MakeAnimTeeter", "InstId TorqueScale:f BounceFactor:f MaxSpeed:f Spring:f PivotTime:f Damp:f AnimSign "
                       "FromTime:f ToTime:f"),
    ("MakeBoost", "InstId Type BoostTime:f Drag:f MaxSpeed:f BoostX:f BoostY:f BoostZ:f"),
    ("MakeConveyor", "InstId Vel:f UScroll:f VScroll:f Rotate0 Rotate1 Rotate2 Rotate3 Rotate4 Rotate5 Rotate6 "
                     "Rotate7"),
    ("MakeCounter", "InstId StartCount"), ("MakeFence", "InstId Type Flexibility:f"),
    ("MakeFlexBridge", "LSpring:f LDamp:f ASpring:f ADamp:f ForceScale:f TorqueScale:f LengthScale:f Width InstId"),
    ("MakeFlag", "InstId BaseSideHeld OppositeSideHeld PerpSideHeld Speed1:f Magnitude1:f Frequency1:f Speed2:f "
                 "Magnitude2:f Frequency2:f Speed3:f Magnitude3:f Frequency3:f Speed4:f Magnitude4:f Frequency4:f "
                 "LowWindX:f LowWindY:f LowWindZ:f HighWindX:f HighWindY:f HighWindZ:f MinWindFactor:f UScroll:f "
                 "VScroll:f OverSaturate"),
    ("MakeMeshAnim", "InstId Type Drag:f VelScale:f Life:f DisperseX:f DisperseY:f DisperseZ:f VelX:f VelY:f VelZ:f "
                     "AngVel:f FadeTime:f RootInstId RootMesh"),
    ("MakeFloating", "InstId LSpring:f LDamp:f ASpring:f ADamp:f ForceScale:f TorqueScale:f"),
    ("AddRoller", "InstId Mass:f Elast:f Friction:f"), ("MakeParticle", _PARTICLE + " InstId"),
    ("AddParent", "InstId ParentId Mesh OffsetX:f OffsetY:f OffsetZ:f"),
    ("AddChild", "InstId ChildId Mesh OffsetX:f OffsetY:f OffsetZ:f"),
    ("AddSpline", "InstId SplineId Sequence Orient Speed:f Heading:f StartDistance:f RandomDistance:f Start Force:f "
                  "ForceTime:f"),
    ("AddMultiSpline", "InstId SplineId Orient Speed:f Heading:f StartDistance:f ColourA:f ColourR:f ColourG:f "
                       "ColourB:f DrawSpline NumModels"),
    ("AddUVScroll", "InstId Type UStart:f VStart:f UScroll:f VScroll:f TimeOn:f TimeOff:f AngVel:f AxisX:f AxisY:f "
                    "AxisZ:f"),
    ("AddTexFlip", "InstId Type StartId Dir Speed:f"),
    ("AddRiderPosition", "InstId Being OffsetX:f OffsetY:f OffsetZ:f"),
    ("AddBoost", "InstId Type BoostTime:f Drag:f MaxSpeed:f BoostX:f BoostY:f BoostZ:f"),
    ("AddParticle", _PARTICLE + " InstId"),
    ("AddDynamicParticle", _PARTICLE + " InstId Mesh OffsetX:f OffsetY:f OffsetZ:f"),
    ("AIEvent", "Being EventId Arg:f"), ("Signal", "InstId Signal Arg:f"), ("HideInstance", "InstId"),
    ("PlayAudio", "InstId SoundId"), ("AttachAudio", "InstId SoundId Mesh"), ("Expire", "InstId Type"),
    ("LoseFocus", "InstId"), ("Transport", "InstId"), ("Rail", "SplineId Cmd"), ("NIS", "ScriptId Cmd"),
    ("CollectPool", "PoolId PoolSize"),
    ("CollectInst", "PoolId InstId1 InstId2 InstId3 InstId4 InstId5 InstId6 InstId7 InstId8 InstId9 InstId10 "
                    "InstId11 InstId12 InstId13 InstId14 InstId15 InstId16 InstId17 InstId18 InstId19 InstId20"),
    ("Collect", "PoolId InstId"), ("Mission", "MissionId Cmd"), ("Movie", "InstId Cmd"), ("IsGamePath", "Path"),
    ("IsGameMode", "Mode"), ("SetCurrentInstance", "InstId"), ("Process", "ProcessId Cmd"),
    ("EndProcess", "ProcessId"), ("EndTask", "ProcessId"), ("AddRail", "InstId SplineId Mesh"),
    ("MakeFloatRail", _RAIL8 + " LSpring:f LDamp:f ForceScale:f"), ("RiderAction", "Type"),
    ("EndMission", "MissionId"), ("HasActiveObject", ""), ("CollectCount", "PoolId"), ("AnimFrame", "InstId"),
    ("FrameUpdateEvent", "InstId Frame:f"), ("GotoTask", "TaskId"), ("AdvanceToTask", "TaskId"),
    ("ShowInstance", "InstId"), ("RiderDistance", ""), ("RiderSpeed", ""), ("CurrentInstance", ""),
    ("CurrentTask", ""), ("CurrentRail", ""), ("SetupMissionRider", "InstId"), ("RiderInVolume", "InstId"),
    ("SetGamePath", "Path"), ("SetGameMode", "Mode Cmd"), ("Section", "Location Cmd Mode"),
    ("RemoveModifier", "InstId Type"), ("MakeSpringRail", _RAIL8 + " ASpring:f ADamp:f TorqueScale:f"),
    ("MakeDeadFade", "InstId Type FadeTime:f ZVel:f"), ("RiderIsHuman", ""), ("DetachAudio", "InstId SoundId Mesh"),
    ("RiderInTunnel", ""), ("UpdateDisplayCount", "Count Max"), ("UpdateDisplayTicks", "Ticks Dir"),
    ("AIRandom", "Lo:f Hi:f"), ("CurrentTrick", "Cmd"), ("RiderMetric", "Cmd"), ("Crowd3d", "InstId Cmd"),
    ("UpdateDisplayHeight", "InstId"), ("PassthroughGate", "GateId"),
    ("UpdateDisplayTrick", "Rail RailSpin TakeOff Orient Spin Reps Flip Special PostSpin UberGrind Grab ToLate "
                           "LateGrab HandPlant Land Press"),
    ("AddFade", "InstId Fade:f"), ("Replay", "Cmd"), ("RiderHeight", ""), ("AddDebounce", "InstId Time:f"),
    ("Crowd2d", "InstId Cmd Mesh Context"), ("Camera", "Cmd Type"), ("AddMagnet", "InstId Radius:f Speed:f"),
    ("CameraShake", "Type Proximity InstId Scale:f"), ("Lightning", "InstId"),
    ("MiniAvalanche", "AvalancheId InstId[8] Type[8] Life:f[8] FadeIn:f[8] FadeOut:f[8] Speed:f[8]"),
    ("TriggerMiniAvalanche", "AvalancheId"), ("AddAvaSpline", "InstId"), ("SetAvalancheEmitterData", ""),
    ("AddHalo", "InstId Type Mesh ColourA:f ColourR:f ColourG:f ColourB:f Radius:f Speed"),
    ("UpdateDisplayPoints", "Points Goal"), ("IsIconEnabled", "Type"), ("MessageCenter", "TitleId MsgId"),
    ("DangerStart", "InstId Radius:f Delay:f"), ("DangerEnd", "InstId"), ("EnableDangerZone", "InstId Level"),
    ("DisableDangerZone", "InstId"), ("MultiParticle", _PARTICLE + " Id MaxInst"),
    ("MultiParticleInst", "Id InstId Cmd"),
    ("CheckGate", "InstId1 InstId2 InstId3"), ("IsGameEvent", "Event"), ("AnimDir", "InstId"),
    ("ShowMessageIcon", "TitleId MsgId"),
)


def _fields(spec):
    """{key: (name, is float)} of a CFUNCS field list."""
    out, k = {}, 0
    for tok in spec.split():
        if "=" in tok:
            k, tok = int(tok.split("=")[0]), tok.split("=")[1]
        m = re.fullmatch(r"(\w+)(:f)?(?:\[(\d+)\])?", tok)
        n = int(m.group(3) or 0)
        for i in range(max(n, 1)):
            out[k] = ("%s[%d]" % (m.group(1), i) if n else m.group(1), bool(m.group(2)))
            k += 1
    return out


FIELDS = [_fields(spec) for _, spec in CFUNCS]
CFUNC_INDEX = {name: i for i, (name, _) in enumerate(CFUNCS)}


class WScriptError(Exception):
    pass


# ---- values ---------------------------------------------------------------------------------------------------------

def f32_bits(v):
    return struct.unpack("<I", struct.pack("<f", v))[0]


def fmt_f32(bits):
    """The shortest decimal that packs back to @p bits (float32), with a '.'; 'f32:0x...' for inf / NaN."""
    v = struct.unpack("<f", struct.pack("<I", bits))[0]
    if v != v or v in (float("inf"), float("-inf")):
        return "f32:0x%08X" % bits
    for p in range(1, 10):
        s = "%.*g" % (p, v)
        if f32_bits(float(s)) == bits:
            break
    return s if re.search(r"[.en]", s) else s + ".0"


def parse_f32(tok):
    if tok.startswith("f32:"):
        return int(tok[4:], 16)
    return f32_bits(float(tok))


def fmt_id(v):
    """A tResourceID as section:index; '-' = Invalid()."""
    return "-" if v == NONE else "%d:%d" % (v & 0xFF, v >> 8)


def parse_id(tok):
    if tok in ("-", "-1"):
        return NONE
    if ":" in tok:
        sec, idx = tok.split(":")
        return int(sec, 0) | int(idx, 0) << 8
    return int(tok, 0) & 0xFFFFFFFF


def parse_int(tok):
    return int(tok, 0) & 0xFFFFFFFF


# ---- Luno chunks ----------------------------------------------------------------------------------------------------

class Chunk:
    """A compiled Luno chunk: the instruction words and the function table [(first instruction, registers, argument
    depth)]."""

    def __init__(self, code, funcs):
        self.code, self.funcs = code, funcs

    @staticmethod
    def decode(d, o=0):
        sig, fo, lo, size = struct.unpack_from("<4I", d, o)
        if sig != LUNO_SIG or fo < 16 or fo % 4 or (lo - fo) % 16 or size != lo:
            raise WScriptError("not a Luno chunk (or one with literals) at 0x%X" % o)
        code = list(struct.unpack_from("<%dI" % ((fo - 16) // 4), d, o + 16))
        funcs = []
        for k in range((lo - fo) // 16):
            name, start, regs, args = struct.unpack_from("<iIII", d, o + fo + 16 * k)
            if name != -(fo + 16 * k):
                raise WScriptError("a function entry's chunk offset at 0x%X" % (o + fo + 16 * k))
            funcs.append((start, regs, args))
        return Chunk(code, funcs)

    def encode(self):
        fo = 16 + 4 * len(self.code)
        size = fo + 16 * len(self.funcs)
        out = struct.pack("<4I", LUNO_SIG, fo, size, size) + struct.pack("<%dI" % len(self.code), *self.code)
        for k, (start, regs, args) in enumerate(self.funcs):
            out += struct.pack("<iIII", -(fo + 16 * k), start, regs, args)
        return out

    def instructions(self):
        """[(pc, op, a, b, c, extra word or None)]."""
        out, pc = [], 0
        while pc < len(self.code):
            w = self.code[pc]
            op, a, b, c = w & 0xFF, w >> 8 & 0xFF, w >> 16 & 0xFF, w >> 24
            if op not in OPS:
                raise WScriptError("op code %d at instruction %d" % (op, pc))
            extra = None
            if OPS[op][1][-1:] in ("X", "R", "I", "F", "N", "L"):
                if pc + 1 >= len(self.code):
                    raise WScriptError("an operand word past the code's end")
                extra = self.code[pc + 1]
            out.append((pc, op, a, b, c, extra))
            pc += 1 if extra is None else 2
        return out


def _cfunc_name(i):
    return CFUNCS[i][0] if i < len(CFUNCS) else "cfunc%d" % i


def dis_chunk(ch):
    """The chunk as text lines: func lines at the entry points, labels at the jump targets, one instruction a line,
    with the C functions' field names (from the argument stack) and the resource ids in comments."""
    ins = ch.instructions()
    targets = set()
    for pc, op, a, b, c, x in ins:
        form = OPS[op][1]
        if "T" in form:
            targets.add(b | c << 8)
        if "L" in form:
            targets.add(x)
    starts = {}
    for k, (start, regs, args) in enumerate(ch.funcs):
        starts.setdefault(start, []).append(k)
    # the argument stack: each push names a field of the C function whose callc consumes it
    notes, stack = {}, []
    for pc, op, a, b, c, x in ins:
        if pc in starts:
            stack = []
        if op in PUSHES:
            stack.append((pc, a))
        elif op == 33:
            used = stack[len(stack) - c:] if c else []
            del stack[len(stack) - c:]
            fl = FIELDS[b] if b < len(FIELDS) else {}
            for p, key in used:
                notes[p] = fl.get(key, ("k%d" % key, False))[0]
    lines = []
    for pc, op, a, b, c, x in ins:
        for k in starts.get(pc, []):
            lines.append("func %d regs=%d args=%d" % (k, ch.funcs[k][1], ch.funcs[k][2]))
        if pc in targets:
            lines.append("L%d:" % pc)
        m, form = OPS[op]
        ops, comment = [], notes.get(pc, "")
        if op == 33:
            ops = ["r%d" % a, _cfunc_name(b), str(c)]
        else:
            for f in form:
                if f in "ABC":
                    ops.append("r%d" % {"A": a, "B": b, "C": c}[f])
                elif f == "K":
                    ops.append(str(a))
                elif f == "b":
                    ops.append(str(b))
                elif f == "T":
                    ops.append("L%d" % (b | c << 8))
                elif f == "X":
                    ops.append("0x%08X" % x)
                elif f == "R":
                    ops.append(fmt_id(x))
                elif f == "I":
                    ops.append(str(x - (1 << 32) if x & 0x80000000 else x))
                elif f == "F":
                    ops.append(fmt_f32(x))
                elif f == "N":
                    ops.append("fn%d" % x)
                elif f == "L":
                    ops.append("L%d" % x)
        text = "    %-8s %s" % (m, ", ".join(ops))
        lines.append(text.rstrip() + ("  ; " + comment if comment else ""))
    return lines


def _reg(tok):
    if not re.fullmatch(r"r\d+", tok) or int(tok[1:]) > 255:
        raise WScriptError("a register: %r" % tok)
    return int(tok[1:])


def _byte(tok):
    v = int(tok, 0)
    if not 0 <= v <= 255:
        raise WScriptError("a byte operand: %r" % tok)
    return v


def _call_macro(rest):
    """'NAME field=value ... [-> rN]' -> [(op, a, b, c, extra)]: the shortest pushes, then the callc. A value is a
    resource id (section:index, or '-'), an int, or a float (with '.' or 'e'); an int on a float field is pushed as an
    int (the C function converts it, as retail scripts do)."""
    m = re.fullmatch(r"(\w+)((?:\s+[\w\[\]]+=\S+)*)\s*(?:->\s*(r\d+))?", rest.strip())
    if not m or m.group(1) not in CFUNC_INDEX:
        raise WScriptError("call: %r" % rest)
    fi = CFUNC_INDEX[m.group(1)]
    names = {n: k for k, (n, _) in FIELDS[fi].items()}
    out = []
    for tok in m.group(2).split():
        name, val = tok.split("=", 1)
        key = int(name[1:]) if re.fullmatch(r"k\d+", name) else names.get(name)
        if key is None:
            raise WScriptError("call %s: no field %s" % (m.group(1), name))
        if ":" in val or val == "-":
            out.append((39, key, 0, 0, parse_id(val)))
        elif re.search(r"[.e]", val) and not val.startswith("0x"):
            bits = parse_f32(val)
            f = struct.unpack("<f", struct.pack("<I", bits))[0]
            if f == int(f) and 0 <= f <= 255 and bits != 0x80000000:
                out.append((41, key, int(f), 0, None))
            else:
                out.append((38, key, 0, 0, bits))
        else:
            v = int(val, 0)
            if 0 <= v <= 255:
                out.append((40, key, v, 0, None))
            else:
                out.append((37, key, 0, 0, v & 0xFFFFFFFF))
    ret = _reg(m.group(3)) if m.group(3) else 2
    out.append((33, ret, fi, len(out), None))
    return out


def asm_chunk(lines):
    """Text lines (dis_chunk's form, plus the call macro) -> a Chunk. func lines may leave out regs= / args=: the
    registers then count from the highest one the function uses (at least 2: the table and the argument) and function
    0 takes the largest; the depth is the function's deepest argument stack."""
    code, fixups, labels, funcs = [], [], {}, {}
    for raw in lines:
        line = raw.split(";", 1)[0].strip()
        if not line:
            continue
        m = re.fullmatch(r"func\s+(\d+)((?:\s+\w+=\d+)*)", line)
        if m:
            opts = dict(t.split("=") for t in m.group(2).split())
            funcs[int(m.group(1))] = [len(code), opts.get("regs"), opts.get("args")]
            continue
        m = re.fullmatch(r"(\w+):", line)
        if m:
            labels[m.group(1)] = len(code)
            continue
        mn, _, rest = line.partition(" ")
        if mn == "call":
            for op, a, b, c, x in _call_macro(rest):
                code.append(op | a << 8 | b << 16 | c << 24)
                if x is not None:
                    code.append(x)
            continue
        if mn not in MNEMONIC:
            raise WScriptError("unknown instruction: %r" % raw)
        op, form = MNEMONIC[mn]
        args = [t.strip() for t in rest.split(",")] if rest.strip() else []
        a = b = c = 0
        extra = None
        if op == 33:
            if len(args) != 3:
                raise WScriptError("callc rN, FUNC, COUNT: %r" % raw)
            a = _reg(args[0])
            b = CFUNC_INDEX[args[1]] if args[1] in CFUNC_INDEX else int(args[1].replace("cfunc", ""), 0)
            c = _byte(args[2])
        else:
            if len(args) != len(form):
                raise WScriptError("%s takes %d operands: %r" % (mn, len(form), raw))
            for f, t in zip(form, args):
                if f in "ABC":
                    v = _reg(t)
                    if f == "A":
                        a = v
                    elif f == "B":
                        b = v
                    else:
                        c = v
                elif f == "K":
                    a = _byte(t)
                elif f == "b":
                    b = _byte(t)
                elif f == "T":
                    fixups.append((len(code), "T", t))
                elif f == "X" or f == "I":
                    extra = parse_int(t)
                elif f == "R":
                    extra = parse_id(t)
                elif f == "F":
                    extra = parse_f32(t)
                elif f == "N":
                    extra = int(t[2:] if t.startswith("fn") else t, 0)
                elif f == "L":
                    fixups.append((len(code) + 1, "L", t))
                    extra = 0
        if op == 42:
            a = 0xFF
        code.append(op | a << 8 | b << 16 | c << 24)
        if extra is not None:
            code.append(extra)
    for at, kind, name in fixups:
        if name not in labels:
            raise WScriptError("no label %s" % name)
        if kind == "T":
            if labels[name] > 0xFFFF:
                raise WScriptError("a jump past instruction 65535")
            code[at] |= labels[name] << 16
        else:
            code[at] = labels[name]
    if sorted(funcs) != list(range(len(funcs))):
        raise WScriptError("functions must be numbered 0..n-1")
    ch = Chunk(code, [None] * len(funcs))
    order = sorted(funcs, key=lambda k: funcs[k][0])
    ins = ch.instructions()
    for k in funcs:
        start, regs, args = funcs[k]
        ends = [funcs[j][0] for j in order if funcs[j][0] > start]
        end = min(ends) if ends else len(code)
        top, depth, cur = 1, 0, 0
        for pc, op, a, b, c, x in ins:
            if not start <= pc < end:
                continue
            form = OPS[op][1]
            for f, v in (("A", a), ("B", b), ("C", c)):
                if f in form and op != 33:
                    top = max(top, v)
            if op == 33:
                top = max(top, a)
                cur -= c
            elif op in PUSHES:
                cur += 1
                depth = max(depth, cur)
        funcs[k] = [start, int(regs) if regs is not None else top + 1, int(args) if args is not None else depth]
    if funcs and lines and not any(re.search(r"func\s+0\s.*regs=", ln) for ln in lines):
        funcs[0][1] = max(f[1] for f in funcs.values())
    ch.funcs = [tuple(funcs[k]) for k in range(len(funcs))]
    return ch


# ---- the world-script file ------------------------------------------------------------------------------------------

class WFile:
    """A world-script file: the header words, the script tables, the chunks, and the collide tables (kept as parsed:
    raw records, handles, splines) with the records' InstanceScriptIds as the bindings."""

    def __init__(self):
        self.head = None            # (cookie, coldfusion, scriptcookie) raw 4 bytes each, checksum
        self.globals, self.instances, self.tasks, self.missions, self.processes = [], [], [], [], []
        self.chunks = []
        self.records, self.handles, self.splines = [], [], b""

    @staticmethod
    def decode(d):
        d = bytes(d)
        if len(d) < HEAD or struct.unpack_from("<H", d, 0)[0] != COOKIE:
            raise WScriptError("not a world-script file (cookie)")
        h = SEC_COUNT.unpack_from(d, 0)
        w = WFile()
        w.head = (h[0], h[1], h[2], h[3])
        (ng, og, ni, oi, nm, om, np_, op_, nt, ot, ns, os_, oc, nh, oh, nr, orr, nsp, osp) = h[4:]
        cur = HEAD
        for o, n, size in ((og, ng, 4), (oi, ni, 0x18), (ot, nt, 0x38), (om, nm, 0x54), (op_, np_, 0x40),
                           (os_, ns, 4)):
            if o != cur:
                raise WScriptError("a table out of the retail order at 0x%X (0x%X expected)" % (o, cur))
            cur = o + n * size
        w.globals = list(struct.unpack_from("<%dI" % ng, d, og))
        w.instances = [list(struct.unpack_from("<6I", d, oi + 0x18 * i)) for i in range(ni)]
        w.tasks = [(r[0], list(r[1:4]), list(r[4:14])) for r in
                   (struct.unpack_from("<14I", d, ot + 0x38 * i) for i in range(nt))]

        def taskref(n, off):
            k, r = divmod(off - ot, 0x38)
            return ("idx", k) if r == 0 and 0 <= k and k + n <= nt else ("raw", off)

        for i in range(nm):
            r = struct.unpack_from("<3I13I4Ii", d, om + 0x54 * i)
            w.missions.append((r[0], r[1], taskref(r[1], r[2]), list(r[3:6]), list(r[6:16]), list(r[16:20]), r[20]))
        for i in range(np_):
            r = struct.unpack_from("<3I13I", d, op_ + 0x40 * i)
            w.processes.append((r[0], r[1], taskref(r[1], r[2]), list(r[3:6]), list(r[6:16])))
        offs = struct.unpack_from("<%dI" % ns, d, os_)
        if ns:
            cur = (cur + 15) & ~15
        for o in offs:
            if o != cur:
                raise WScriptError("a script at 0x%X, 0x%X expected" % (o, cur))
            ch = Chunk.decode(d, o)
            w.chunks.append(ch)
            cur = o + len(ch.encode())
        if ns:
            cur = (cur + 15) & ~15
        if any(d[cur if ns else HEAD:oc]) or oc != (cur if ns else oc):
            raise WScriptError("the collide records at 0x%X, 0x%X expected" % (oc, cur))
        # the collide tables (FORMAT.md 15): records in entry order, back to back; handles; zeros to 4; entries; splines
        ent = struct.unpack_from("<%di" % nr, d, orr)
        at = 0
        for k, e in enumerate(ent):
            end = ent[k + 1] if k + 1 < nr else oh - oc
            if e != at or end < e + 16:
                raise WScriptError("collide record %d out of order" % k)
            w.records.append(bytearray(d[oc + e:oc + end]))
            at = end
        w.handles = list(struct.unpack_from("<%dH" % nh, d, oh))
        hend = oh + 2 * nh
        if orr != (hend + 3) & ~3 or any(d[hend:orr]) or osp != orr + 4 * nr or len(d) != osp + 4 * nsp:
            raise WScriptError("the collide tables are not in the retail form")
        w.splines = d[osp:]
        if w.encode() != d:
            raise WScriptError("the file does not re-encode")
        return w

    def binds(self):
        """{record: InstanceScriptId} of the records that have one."""
        out = {}
        for k, r in enumerate(self.records):
            v = struct.unpack_from("<I", r, 8)[0]
            if v != NONE:
                out[k] = v
        return out

    def encode(self):
        out = bytearray(HEAD)
        offs = []
        for rows, size, pack in ((self.globals, 4, lambda r: struct.pack("<I", r)),
                                 (self.instances, 0x18, lambda r: struct.pack("<6I", *r))):
            offs.append((len(rows), len(out)))
            for r in rows:
                out += pack(r)
        ot = len(out)
        for tid, ts, ev in self.tasks:
            out += struct.pack("<14I", tid, *ts, *ev)

        def toff(ref):
            return ot + 0x38 * ref[1] if ref[0] == "idx" else ref[1]

        om = len(out)
        for pid, n, ref, ps, ev, ms, scope in self.missions:
            out += struct.pack("<3I13I4Ii", pid, n, toff(ref), *ps, *ev, *ms, scope)
        op_ = len(out)
        for pid, n, ref, ps, ev in self.processes:
            out += struct.pack("<3I13I", pid, n, toff(ref), *ps, *ev)
        os_ = len(out)
        blobs = [c.encode() for c in self.chunks]
        out += bytes(4 * len(blobs))
        if blobs:
            out += bytes(-len(out) % 16)
        for k, b in enumerate(blobs):
            struct.pack_into("<I", out, os_ + 4 * k, len(out))
            out += b
        if blobs:
            out += bytes(-len(out) % 16)
        oc = len(out)
        ent = []
        for r in self.records:
            ent.append(len(out) - oc)
            out += r
        oh = len(out)
        out += struct.pack("<%dH" % len(self.handles), *self.handles)
        out += bytes(-len(out) % 4)
        orr = len(out)
        out += struct.pack("<%di" % len(ent), *ent)
        osp = len(out)
        out += self.splines
        (ng, og), (ni, oi) = offs
        SEC_COUNT.pack_into(out, 0, *self.head, ng, og, ni, oi, len(self.missions), om, len(self.processes), op_,
                            len(self.tasks), ot, len(blobs), os_, oc, len(self.handles), oh, len(self.records), orr,
                            len(self.splines) // 4, osp)
        return bytes(out)

    def stripped(self):
        """The script-less form: no tables, no scripts, every record's InstanceScriptId -1 (the compiler's form)."""
        w = WFile()
        w.head = self.head
        w.records = [bytearray(r) for r in self.records]
        for r in w.records:
            struct.pack_into("<I", r, 8, NONE)
        w.handles, w.splines = list(self.handles), self.splines
        return w

    def bind_instance(self, inst, sid, method=None, init=None, surface=None):
        """Gives instance @p inst (its handle) a record whose InstanceScriptId is @p sid and, when given, whose collide
        method, InitFlags and only surface are @p method, @p init and @p surface (bounce, grip, flags, type): retail's
        box trigger is method 2, InitFlags 0x200000 (0x210000 drawn), one surface (0, 0, 2, -1). The instance keeps its
        own record when no other instance shares it, takes an equal record when one exists, else a copy (appended; the
        compiler shares one record between equal instances)."""
        r = self.handles[inst]
        rec = bytearray(self.records[r])
        struct.pack_into("<I", rec, 8, sid)
        if method is not None:
            struct.pack_into("<i", rec, 0, method)
        if init is not None:
            struct.pack_into("<i", rec, 4, init)
        if surface is not None:
            rec = rec[:16] + struct.pack("<ffHh", *surface)
        if rec == self.records[r]:
            return
        for k, other in enumerate(self.records):
            if other == rec:
                self.handles[inst] = k
                return
        if self.handles.count(r) == 1:
            self.records[r] = rec
            return
        self.records.append(rec)
        self.handles[inst] = len(self.records) - 1


# ---- text -----------------------------------------------------------------------------------------------------------

def _ids(v):
    return ",".join(fmt_id(x) for x in v)


def _taskref(ref):
    return "%d" % ref[1] if ref[0] == "idx" else "raw:0x%X" % ref[1]


def dis_file(w, title=""):
    out = ["wscript 1" + ("  ; " + title if title else "")]
    out += ["global %s" % fmt_id(g) for g in w.globals]
    for i, row in enumerate(w.instances):
        out.append(("instance %d " % i + " ".join("%s=%s" % (n, fmt_id(v)) for n, v in zip(INSTANCE_EVENTS, row)
                                                 if v != NONE)).rstrip())
    for i, (tid, ts, ev) in enumerate(w.tasks):
        out.append("task %d id=0x%X scripts=%s events=%s" % (i, tid, _ids(ts), _ids(ev)))
    for i, (pid, n, ref, ps, ev, ms, scope) in enumerate(w.missions):
        out.append("mission %d id=0x%X tasks=%d@%s scripts=%s events=%s mission=%s scope=%d" % (
            i, pid, n, _taskref(ref), _ids(ps), _ids(ev), _ids(ms), scope))
    for i, (pid, n, ref, ps, ev) in enumerate(w.processes):
        out.append("process %d id=0x%X tasks=%d@%s scripts=%s events=%s" % (i, pid, n, _taskref(ref), _ids(ps),
                                                                           _ids(ev)))
    for k, v in sorted(w.binds().items()):
        users = [i for i, h in enumerate(w.handles) if h == k]
        out.append("bind %d %s  ; instances %s" % (k, fmt_id(v), ",".join(map(str, users[:8])) +
                                                  (",..%d" % len(users) if len(users) > 8 else "")))
    for k, ch in enumerate(w.chunks):
        out.append("script %d" % k)
        out += dis_chunk(ch)
        out.append("end")
    return "\n".join(out) + "\n"


def asm_file(text, base):
    """Text -> a WFile on @p base (a WFile: the header and the collide tables): the base's script part is replaced
    and the bindings set: `bind RECORD ID` sets a record's InstanceScriptId; `bind-instance INSTANCE ID [method=M]
    [init=F] [surface=B,G,F,T]` binds one instance (bind_instance)."""
    w = WFile()
    w.head = base.head
    w.records = [bytearray(r) for r in base.records]
    w.handles, w.splines = list(base.handles), base.splines
    lines = text.split("\n")
    i = 0
    if not lines or not lines[0].startswith("wscript 1"):
        raise WScriptError("the text does not start with 'wscript 1'")

    def kv(rest):
        return dict(t.split("=", 1) for t in rest.split())

    def idl(s, n):
        v = [parse_id(t) for t in s.split(",")]
        if len(v) != n:
            raise WScriptError("%d ids expected: %r" % (n, s))
        return v

    def tref(s):
        n, ref = s.split("@")
        return int(n), ("raw", int(ref[4:], 0)) if ref.startswith("raw:") else ("idx", int(ref))

    inst_binds = []
    while i + 1 < len(lines):
        i += 1
        line = lines[i].split(";", 1)[0].strip()
        if not line:
            continue
        word, _, rest = line.partition(" ")
        if word == "global":
            w.globals.append(parse_id(rest.strip()))
        elif word == "instance":
            k, _, rest = rest.strip().partition(" ")
            if int(k) != len(w.instances):
                raise WScriptError("instance rows in order: %r" % line)
            d = kv(rest)
            w.instances.append([parse_id(d.pop(n, "-")) for n in INSTANCE_EVENTS])
            if d:
                raise WScriptError("unknown instance events: %s" % ",".join(d))
        elif word == "task":
            k, _, rest = rest.strip().partition(" ")
            d = kv(rest)
            w.tasks.append((parse_int(d["id"]), idl(d["scripts"], 3), idl(d["events"], 10)))
        elif word == "mission":
            k, _, rest = rest.strip().partition(" ")
            d = kv(rest)
            n, ref = tref(d["tasks"])
            w.missions.append((parse_int(d["id"]), n, ref, idl(d["scripts"], 3), idl(d["events"], 10),
                               idl(d["mission"], 4), int(d["scope"], 0)))
        elif word == "process":
            k, _, rest = rest.strip().partition(" ")
            d = kv(rest)
            n, ref = tref(d["tasks"])
            w.processes.append((parse_int(d["id"]), n, ref, idl(d["scripts"], 3), idl(d["events"], 10)))
        elif word == "bind":
            k, v = rest.split()
            if not 0 <= int(k) < len(w.records):
                raise WScriptError("bind: no collide record %s" % k)
            struct.pack_into("<I", w.records[int(k)], 8, parse_id(v))
        elif word == "bind-instance":
            k, v, *opts = rest.split()
            d = kv(" ".join(opts))
            sf = d["surface"].split(",") if "surface" in d else None
            inst_binds.append((int(k), parse_id(v), int(d["method"], 0) if "method" in d else None,
                               int(d["init"], 0) if "init" in d else None,
                               (float(sf[0]), float(sf[1]), int(sf[2], 0), int(sf[3], 0)) if sf else None))
        elif word == "script":
            if int(rest) != len(w.chunks):
                raise WScriptError("scripts in order: %r" % line)
            body = []
            while True:
                i += 1
                if i >= len(lines):
                    raise WScriptError("script %s has no end" % rest)
                if lines[i].split(";", 1)[0].strip() == "end":
                    break
                body.append(lines[i])
            try:
                w.chunks.append(asm_chunk(body))
            except WScriptError as e:
                raise WScriptError("script %s: %s" % (rest, e))
        else:
            raise WScriptError("unknown line: %r" % lines[i])
    for k, v, method, init, surface in inst_binds:
        if not 0 <= k < len(w.handles):
            raise WScriptError("bind-instance: no instance %d" % k)
        w.bind_instance(k, v, method, init, surface)
    return w


# ---- sources --------------------------------------------------------------------------------------------------------

def read_big(args):
    if args.iso:
        off, size = S.iso_extent(args.iso, S.SOURCE)
        with open(args.iso, "rb") as f:
            f.seek(off)
            return f.read(size)
    return open(args.big, "rb").read()


def big_entries(big):
    """[(name, offset, size)] of a BIGF directory, and the trailer after it."""
    count, hsize = struct.unpack_from(">II", big, 8)
    out, o = [], 16
    for _ in range(count):
        off, size = struct.unpack_from(">II", big, o)
        end = big.index(b"\0", o + 8)
        out.append((big[o + 8:end].decode("latin-1"), off, size))
        o = end + 1
    return out, big[o:hsize]


def world_of(big):
    m = S.big_members(big)
    return S.World([v for k, v in m.items() if k.endswith(".sdb")][0],
                   [v for k, v in m.items() if k.endswith(".ssb")][0])


def script_blocks(w):
    """[(section, page, block)] of every type-16 block in its section's global page."""
    out = []
    for i in range(len(w.sdb.sections)):
        pg = w.hull_page(w.sdb.sections[i]["global_hull"])
        for b in w.blocks(pg):
            if b[0] == 16:
                out.append((i, pg, b))
    return out


def pick(w, name):
    blocks = script_blocks(w)
    for i, pg, b in blocks:
        if name is None or w.sdb.name(i) == name.upper() or name == str(i):
            return i, pg, b
    sys.exit("wscript: no world-script block for section %s" % name)


# ---- commands -------------------------------------------------------------------------------------------------------

def load_one(args):
    if args.file:
        return open(args.file, "rb").read(), Path(args.file).name
    big = read_big(args)
    w = world_of(big)
    i, pg, b = pick(w, args.section)
    return w.block_data(pg, b), "section %d %s" % (i, w.sdb.name(i))


def cmd_dis(args):
    d, title = load_one(args)
    text = dis_file(WFile.decode(d), title)
    if args.o:
        open(args.o, "w").write(text)
    else:
        sys.stdout.write(text)


def cmd_asm(args):
    base = WFile.decode(open(args.base, "rb").read())
    out = asm_file(open(args.text).read(), base).encode()
    open(args.o, "wb").write(out)
    print("wscript: %d bytes" % len(out))


def cmd_strip(args):
    d, _ = load_one(args)
    open(args.o, "wb").write(WFile.decode(d).stripped().encode())


def cmd_check(args):
    big = read_big(args)
    w = world_of(big)
    bad = n = zero = scripts = ins = inferred = 0
    for i, pg, b in script_blocks(w):
        d = w.block_data(pg, b)
        if not any(d):
            zero += 1
            continue
        n += 1
        try:
            wf = WFile.decode(d)
            text = dis_file(wf)
            out = asm_file(text, wf.stripped()).encode()
            if out != d:
                raise WScriptError("dis -> asm differs")
            # the register / depth inference against retail's numbers
            for ch in wf.chunks:
                scripts += 1
                ins += len(ch.instructions())
                bare = [re.sub(r"\s+(regs|args)=\d+", "", ln) for ln in dis_chunk(ch)]
                inferred += asm_chunk(bare).funcs == ch.funcs
        except WScriptError as e:
            bad += 1
            print("FAIL section %d %s: %s" % (i, w.sdb.name(i), e))
    print("wscript check: %d files round trip byte-identical (%d scripts, %d instructions; %d of the scripts' "
          "register / depth counts inferred as retail's), %d zero blocks, %d failures" % (
              n - bad, scripts, ins, inferred, zero, bad))
    sys.exit(1 if bad else 0)


def cmd_inject(args):
    import repack as R
    big = open(args.big, "rb").read()
    w = world_of(big)
    i, pg, blk = pick(w, args.section)
    base = WFile.decode(w.block_data(pg, blk))
    wf = asm_file(open(args.text).read(), base)
    data = wf.encode()
    page = w.ssb.page(pg)
    blocks = w.blocks(pg)
    new_page = b"".join(S.BLOCK.pack(t | (len(data) if x == blk else sz) << 8, rid) +
                        (data if x == blk else page[o:o + sz]) for x in blocks for t, rid, o, sz in [x])
    ssb, hulls = bytearray(), []
    for h in range(len(w.sdb.hulls)):
        p = w.hull_page(h)
        if p == pg:
            enc = R.encode_page(new_page)
            bl = S.parse_blocks(new_page)
        else:
            a, b = w.ssb.pages[p]
            enc = b"".join(w.ssb.raw[o:o + size] for o, tag, size in w.ssb.chunks[a:b])
            bl = w.blocks(p)
        hulls.append(S.hull_from_blocks(w.sdb.hulls[h]["index"], len(ssb), bl))
        ssb += enc
    d = w.sdb
    sdb = R.encode_sdb(d, len(d.sections), len(d.nodes), hulls, [s["table"] for s in d.sections],
                       [s["name"] for s in d.sections])
    entries, trailer = big_entries(big)
    members = [(n, sdb if n.lower().endswith(".sdb") else bytes(ssb) if n.lower().endswith(".ssb") else
                big[o:o + size]) for n, o, size in entries]
    open(args.o, "wb").write(R.write_big(trailer, members))
    print("wscript: section %d %s: %d -> %d bytes, %d scripts, %d records" % (
        i, d.name(i), blk[3], len(data), len(wf.chunks), len(wf.records)))


def cmd_funcs(args):
    for i, (name, spec) in enumerate(CFUNCS):
        fl = FIELDS[i]
        print("%3d %-24s %s" % (i, name, " ".join("%d:%s%s" % (k, n, "/f" if f else "") for k, (n, f) in
                                                 sorted(fl.items()))))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--iso")
    ap.add_argument("--big")
    ap.add_argument("--file")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("dis")
    p.add_argument("--section")
    p.add_argument("-o")
    p = sub.add_parser("asm")
    p.add_argument("text")
    p.add_argument("--base", required=True)
    p.add_argument("-o", required=True)
    p = sub.add_parser("strip")
    p.add_argument("--section")
    p.add_argument("-o", required=True)
    sub.add_parser("check")
    p = sub.add_parser("inject")
    p.add_argument("--section", required=True)
    p.add_argument("text")
    p.add_argument("-o", required=True)
    sub.add_parser("funcs")
    args = ap.parse_args()
    if args.cmd in ("check", "inject") and not (args.iso or args.big):
        sys.exit("wscript: %s needs --iso or --big" % args.cmd)
    try:
        {"dis": cmd_dis, "asm": cmd_asm, "strip": cmd_strip, "check": cmd_check, "inject": cmd_inject,
         "funcs": cmd_funcs}[args.cmd](args)
    except WScriptError as e:
        sys.exit("wscript: %s" % e)


if __name__ == "__main__":
    main()
