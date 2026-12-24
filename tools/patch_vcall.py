#!/usr/bin/env python3
"""Make SN ee-gcc 2.95.3 V1.36 load the address of a vtable reference into a register, as the compiler that built SSX 3
evidently did. It runs after tools/patch_vecmark.py; the result is the game's compiler.

What retail shows, with vt an object's vtable pointer (vptr):
- A virtual call whose argument calls or branches. V1.36 keeps the slot's address and reads the function 4 bytes on:
      addiu s0,vt,72 / jal (an argument) / lw v1,4(s0)
  Retail reads the function straight off the vtable, or, after a branch, through the function word's own address:
      jal (an argument) / lw v1,76(vt)                addiu s0,vt,76 / ... a branch ... / lw v1,0(s0)
- The vptr of a base or a member object: retail has it relative to the whole object (`lw v0,32(s0)`) where V1.36 has it
  relative to the part (`addiu a1,s0,20 / lw v0,12(a1)`); a destructor keeps the vptr's address across a branch.
All of it is what gcc makes when the address of the vptr and of a slot's function word gets a register of its own first:
cse folds it back into the access unless a branch lies between. -fforce-addr does that to every address of the unit, which
retail does not show: 149 functions that match without the flag stop matching with it (tools/cc/README.md has the counts).

So only these two kinds of access get it. The flag's variable (flag_force_addr) is set while expand_expr or
expand_assignment (gcc-2.95.3 expr.c) works on a COMPONENT_REF whose field is a vptr (DECL_VIRTUAL_P) or a vtable entry's
`__pfn`, and cleared for every other expression, nested ones too. Both functions' first five bytes become a jump to a stub
in the unused tail of .text that does this, makes the call with the four arguments again and puts the variable back. With
the option -fforce-addr itself (the variable is 1; the stub writes 2) it does nothing: every address is forced as before.

usage: tools/patch_vcall.py SRC_COMPILER_DIR DST_COMPILER_DIR   (SRC: patch_vecmark.py's result; copies it to DST and
                                                                 patches DST's cc1plus)
"""
import hashlib
import shutil
import struct
import sys
from pathlib import Path

SRC_SHA1 = "7410088eab8c39f86ce38fff509be769cd94db77"         # patch_vecmark.py's PATCHED_SHA1
PATCHED_SHA1 = "5eb45cf8cda6da2398d870e9c6dfdedc52fadb28"
CC1PLUS = "lib/gcc-lib/ee/2.95.3/cc1plus.exe"

TEXT_VA, TEXT_OFF = 0x401000, 0x1000
EXPAND_EXPR = 0x4BFF50        # (exp, target, tmode, modifier): sub esp,0x30; push ebx; push ebp
EXPAND_ASSIGNMENT = 0x4BE300  # (to, from, want_value, suggest_reg): sub esp,0x28; push ebx; push ebp
FLAG_FORCE_ADDR = 0x617B30
PFN_IDENTIFIER = 0x62A794     # get_identifier ("__pfn")
CAVE = 0x5AEF20               # .text's zero padding, after patch_vecmark.py's stub (0x5AEEE0, 0x20 bytes)
CAVE_END = 0x5AF000
COMPONENT_REF = 0x26


def off(va: int) -> int:
    return TEXT_OFF + va - TEXT_VA


def stub(at: int, function: int, first: bytes) -> bytes:
    """The stub for one function, placed at `at`; `first`: the function's first five bytes."""
    flag, pfn = struct.pack("<I", FLAG_FORCE_ADDR), struct.pack("<I", PFN_IDENTIFIER)
    code = b"\x83\x3d" + flag + b"\x01"                   # cmp dword [flag_force_addr], 1     the option itself is on
    code += b"\x74\x4c"                                     # je original
    code += b"\x8b\x4c\x24\x04"                            # mov ecx, [esp+4]       the expression
    code += b"\x31\xc0"                                     # xor eax, eax
    code += b"\x80\x79\x08" + bytes([COMPONENT_REF])       # cmp byte [ecx+8], COMPONENT_REF    TREE_CODE
    code += b"\x75\x16"                                     # jne set
    code += b"\x8b\x49\x14"                                 # mov ecx, [ecx+20]      its field
    code += b"\xf6\x41\x1d\x20"                             # test byte [ecx+29], 0x20             DECL_VIRTUAL_P
    code += b"\x75\x0b"                                     # jnz yes
    code += b"\x8b\x51\x28"                                 # mov edx, [ecx+40]                    DECL_NAME
    code += b"\x3b\x15" + pfn                               # cmp edx, [pfn_identifier]
    code += b"\x75\x02"                                     # jne set
    code += b"\xb0\x02"                                     # yes: mov al, 2
    code += b"\xff\x35" + flag                              # set: push dword [flag_force_addr]
    code += b"\xa3" + flag                                  # mov [flag_force_addr], eax
    code += b"\xff\x74\x24\x14" * 4                        # push dword [esp+20], four times: the arguments again
    code += b"\xe8" + struct.pack("<i", 10)                 # call original
    code += b"\x83\xc4\x10"                                 # add esp, 16
    code += b"\x8f\x05" + flag                              # pop dword [flag_force_addr]
    code += b"\xc3"                                         # ret
    code += first                                           # original: the function's own start, then the rest of it
    code += b"\xe9" + struct.pack("<i", function + 5 - (at + len(code) + 5))
    return code


def patch(data: bytearray) -> None:
    at = CAVE
    for function, first in ((EXPAND_EXPR, b"\x83\xec\x30\x53\x55"), (EXPAND_ASSIGNMENT, b"\x83\xec\x28\x53\x55")):
        assert data[off(function):off(function) + 5] == first, f"unexpected bytes at {function:#x}"
        code = stub(at, function, first)
        assert at + len(code) <= CAVE_END and not any(data[off(at):off(at) + len(code)]), "cave not empty"
        data[off(at):off(at) + len(code)] = code
        data[off(function):off(function) + 5] = b"\xe9" + struct.pack("<i", at - (function + 5))
        at += len(code)


def main() -> None:
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    src, dst = Path(sys.argv[1]), Path(sys.argv[2])
    data = bytearray((src / CC1PLUS).read_bytes())
    if hashlib.sha1(data).hexdigest() != SRC_SHA1:
        sys.exit(f"{src / CC1PLUS}: not patch_vecmark.py's cc1plus (sha1 mismatch)")
    patch(data)
    if hashlib.sha1(data).hexdigest() != PATCHED_SHA1:
        sys.exit(f"patched cc1plus has an unexpected sha1 {hashlib.sha1(data).hexdigest()}")
    tmp = dst.with_name(dst.name + ".tmp")
    shutil.rmtree(tmp, ignore_errors=True)
    shutil.copytree(src, tmp)
    (tmp / CC1PLUS).write_bytes(data)
    shutil.rmtree(dst, ignore_errors=True)
    tmp.rename(dst)
    print(f"{dst}: the game's compiler (cc1plus sha1 {PATCHED_SHA1})")


if __name__ == "__main__":
    main()
