<!-- Published copy of the working note port/VU0_MICRO.md (privacy-scrubbed and regenerated): do not edit it here. -->

# VU0 microprograms: map, specification and host C (round vu0m)

*2026-12-01. Recon and tools only; nothing in the fork changed. [F] = checked against the code or by the checker,
[G] = inferred. The microcode and its disassembly are game code: they stay in the scratch directory, never in git.
This file describes them in prose.*

## 1. Where the code comes from [F]

- **One upload, at init.** `cPS2GraphicsMan_Init` calls `vu0_uploadProgramChainA` then `vu0_uploadProgramChainB`
  (`render/lightman.cpp`). Each kicks a VIF0 DMA in chain mode (D0_CHCR = 0x104: STR, MOD = chain, TTE off) from a
  label in `.vutext` and waits for it. Init then calls `sceDevVif0Reset` / `sceDevVu0Reset` (FBRST: registers, not
  memory). Nothing else sends VIF0 traffic: `dma_sendVif0Normal` has no callers, and no other code writes
  0x11000000-0x11003FFF.
- **`vu0_programChainA`** (0x43BD00, 4,000 bytes). Two `cnt` tags, then `end`.
  - VIF codes: STCYCL 4,4; STMASK 0; STMOD 0; MPG 256 instructions to 0x000; MPG 232 to 0x800.
  - Result: micro memory 0x000-0xF3F (488 pairs). The ELF's last two `.DVP.overlay` sections (0x800 + 0x740 bytes)
    are the assembler's records of the same span (their contents are zeros).
- **`vu0_programChainB`** (0x43CCA0, 208 bytes used). One UNPACK V4-32 of 10 quadwords to data qw 0x10-0x19.
  - Contents: basis[k] = (u^3, u^2, u, 1) for u = k/9.
  - The words are not a plain float computation: only 6 of the 10 rows match round-to-nearest of k/9.
    For example, 1/3 is stored as 0x3EAAAAAA. The host must carry the 40 words as they are.
- **The EE also writes VU0 data memory directly** (macro mode, `vsqi` through vi1):
  - `vu0_storeTwoMatrices` puts VFIntersect, then GFIntersect, at qw 0x40-0x47
    (`FrustumIntersector::FrustumIntersector`).
  - `vu0_storeVectorAndMatrix(i, ...)` puts occluder i at qw 0x50 + 5i (`cOcclusionMan_updateView`):
    `m_fvPlaneCoeffs`, then the 4 `m_fvVisFrustum` planes.
- **The EE reads it back** at 0x11004200 (`vu0_readDataMemory`: qw 0x20-0x83).

**Programs in micro memory.** Each one ends with an E bit.

| Entry | Program | Callers |
|---|---|---|
| 0x000 | patch tessellation | `vu0_runProgramWithMatrices` (CMSAR0 from a `lui/addiu` of VU address 0) |
| 0x278 | 4 vectors × matrix → vf9-vf12 | none |
| 0x320 | a second box-clip form (corners built with masked multiplies) | none |
| 0x570 | box clip | `cPS2GraphicsMan_ClipBoundBox` (D_570, vcallmsr), `FrustumCallback_operatorCall` (vcallms 0x570) |
| 0x6E0 | point in triangle | `gIsPointInsideTri` (D_6E0) |
| 0x828 | sphere inside an occluder volume | `cRider_renderClip`, `cObjectInterface_isSphereOccluded` (D_828) |
| 0x948 | sphere against an occluder volume, 3 ways | `FrustumCallback_operatorCall` (D_948, vcallmsr) |
| 0xAC8 | box-clip subroutine (`jr vi15`), the 0x570 body | 0xDB8 (bal) |
| 0xC18 | occluder-mask loop (`jr vi15`) | 0xDB8, 0xEF0 (bal) |
| 0xDB8 | object box + sphere classification | `FrustumIntersector_crossing{instance,patch,fogvolume}` |
| 0xEF0 | sphere against occluders only | `FrustumIntersector_AddAll{Instances,Patches,Typed}Inside` |

The vcallmsr sites load CMSAR0 (vi27) with `D_xxx >> 3`. Those symbols (`config/undefined_syms_auto.txt`) are VU
addresses, not EE ones.

## 2. The programs

Notation:

- A plane p and a sphere s = (centre c, radius r) give
  `dist = (((p.x c.x + p.y c.y) + p.z c.z) + p.w)`, evaluated in exactly that order.
- The test "x negative" means the S flag, i.e. the sign bit of the result.
- A matrix is the 4 quadwords q0-q3 as stored, and transforms a point as `((q3 + q2 z) + q1 y) + q0 x`.

**0x000 tessellatePatch** (`cAIFwdDiffCache_TesselatePatch`; the result is AI / collision data).

- **In:**
  - vf1-vf16: the patch's 16 coefficient vectors (`m_fBm0`, power basis; row i is vf(4i+1)..vf(4i+4)).
  - The basis table at qw 0x10-0x19.
- **Out:** 100 vertices at qw 0x20-0x83.
- **Computation:**
  - For t-row r: `row_i = sum_j coef[4i+j] * basis[r][j]`.
  - Vertex `out[r*10+c].xyz = sum_i row_i * basis[c][i]`.
  - w is always 1.0, from the basis table's w.
  - It is a direct power-basis evaluation on a 10 × 10 grid, not forward differencing.
- **Notes:**
  - vf20.w is never set, but it only reaches w lanes that are masked out (the junk test passes).
  - vi1 is not written. `vu0_waitReadVi1` uses its `cfc2.i` only to wait for the end.

**0x570 clipBox** (also reached as the 0xAC8 subroutine).

- **In:**
  - vf10-vf13: the matrix.
  - vf15.xyz: the box's lo corner; vf16.xyz: its hi corner. Their w is not read.
- **Out:**
  - vi1 = OR of the 8 corners' clip codes.
  - vi2 = AND of the 8 clip codes.
  - Clip code: CLIP xyz against |w|; bit 0 x > |w|, bit 1 x < -|w|, then y, z.
- **Callers:**
  - `ClipBoundBox`: vi2 ≠ 0 means `GM_CLIPCODE_OUTSIDE`; else vi1 ≠ 0 means `CROSSING`; else `INSIDE`.
  - `FrustumCallback`: the same codes (`boxResult_A830`).

**0x6E0 pointInTriangle** (`gIsPointInsideTri`, collision).

- **In:** vf10-vf13 = a, b, c, p.
- **Out:** vi2 = 1 inside, else 0.
- **Computation:**
  - e1 = b - a, e2 = c - a, ap = p - a. The cross products are OPMULA / OPMSUB.
  - n = e1 × e2, w = n × e2.
  - den = e1·w, u = (ap·w) · Q, v = (n·(ap × e1)) · Q, with Q = 1/den.
  - Degenerate (result 0) when CLIP finds |den| ≤ 1e-10. The bound is the I constant 0x2EDBE6FF.
  - Inside when u ≥ 0, v ≥ 0, u - 1 < 0 and (u - 1) + v < 0, all read from S flags.
  - The tolerance some callers pass in $f12 is not used.

**0x828 sphereInsideVolume.**

- **In:**
  - vf1 = curtain plane, vf2-vf5 = its 4 frustum planes.
  - vf6 = sphere.
- **Out:** vi1 = 1 when dist - r ≥ 0 for all 5 planes, else 0.
- **Meaning:** 1 = the occluder hides the sphere.
- **Naming:** `isSphereOccluded`'s parameter `box` is this sphere.

**0x948 sphereVsVolume** (`FrustumCallback` per occluder).

- **In:** as 0x828.
- **Out:**
  - vi1 = 1 when some plane has dist + r < 0: the sphere is wholly outside this volume, so the caller drops the
    occluder from the cell's mask.
  - Otherwise 0 when every plane has dist - r ≥ 0: hidden, the cell is culled.
  - Otherwise 2: straddles.

**0xDB8 classifyBoxSphere** (`FrustumIntersector_crossing*`).

- **In:**
  - Data qw 0x40-0x47 and the occluder slots.
  - vf20 / vf21 = box lo / hi (w 1), vf22 = bounding sphere.
  - vi14 = the cell's occluder mask, 16 bits.
- **Out (vi1):**

  | Value | Meaning | EE action |
  |---|---|---|
  | 1 | All corners outside one plane of VFIntersect | dropped |
  | 2 | A masked occluder wholly contains the sphere | dropped |
  | 0 | No corner outside the view | inside list |
  | 3 | Crosses the view but no corner crosses GFIntersect | inside list |
  | 4 | Crosses the guard band | crossing list |

- **Order:** it tests the view first, then the occluders (skipped when vi14 = 0), then the guard band.

**0xEF0 classifySphere.**

- **In:** the data, vf22 and vi14 as above.
- **Out:** vi1 = 2 when a masked occluder wholly contains the sphere, else 0.
- **Naming:** `kSphereTestOutside` (2) therefore means "hidden by an occluder".

**The occluder loop (0xC18)** visits the set bits of vi14 from bit 0 upwards. For bit k it loads slot k's
5 planes from qw 0x50 + 5k and applies the 0x828 test. It stops at the first volume that hides the sphere.

## 3. Timing [F, from the checker]

The programs are hand-scheduled and rely on exact pipeline timing. A C version must encode the intended
comparisons, not replay the instruction stream naively.

- **Flag latency 4.** Every FMAND / FSAND / FCAND / FCGET sits exactly 4 pairs after the op whose flags it means.
  - The checker's interpreter models flags as visible 4 cycles after issue. With that model every result matches the
    intended semantics.
  - With 3 or 5 cycles, 5 or 6 of the 7 programs fail, and with 5 two of them read junk.
  - Example: in 0x948, the `mul vf3` placed between a plane's two tests also sets the MAC flag. An FMAND one cycle
    early would read that `mul`'s flag instead.
- **DIV latency 7.** In 0x6E0, `mulq` reads Q exactly 7 cycles after the DIV (slack 0). A latency of 8 breaks it.
- **VI forwarding.** FMAND / FSAND are immediately followed by IBEQ / IBNE on the register they wrote. The branch
  must see the new value.
- **Stalls do not matter here.** 0x6E0 has 6 cycles of VF hazard stalls, all before the DIV. The results are the
  same with and without the stall model.
- **No M bits.** The EE never reads results early. Every result read is `cfc2.i` (it waits for the E bit), except
  the `cfc2.ni vi2` in `ClipBoundBox` and `FrustumCallback`, which comes right after a `cfc2.i`.
- **EE-side overlap**, which a host keeps as plain sequential code:
  - `crossing*` is one-deep pipelined. It reads vi1 for the previous node at the start of the call that tests the
    next one. A node that fails the residency check starts no test and leaves vi1 alone.
    - Host: compute at once and keep a pending result per intersector.
  - `FrustumCallback` computes the cell sphere on the EE while 0x570 runs.
  - `TesselatePatch` resets the cache node while 0x000 runs.
- **Entry padding.** The 4 NOPs at 0x570 give the macro-mode `vmaddw` results (vf15 / vf16) time to land before the
  program reads them [G].

## 4. What blocks or bends a faithful host version

- **Shared data memory.** The patch output (qw 0x20-0x83) overlaps:
  - the frustum matrices (0x40-0x47)
  - occluder slots 0-9 (0x50-0x81) and part of slot 10
  Faithful only while no tessellation runs between `FrustumIntersector`'s stores and its last 0xDB8 / 0xEF0 call [G].
  The host should give each its own storage. The basis table (0x10-0x19) is never overwritten.
- **16-bit VI.**
  - vi14 keeps only the mask's low 16 bits, so occluders 16 and up are never tested. The C needs `mask & 0xFFFF`.
  - vi1 / vi2 results are small, so their width doesn't matter.
- **Rounding.** The VU rounds toward zero, flushes denormals and has no Inf / NaN.
  - The C equivalents follow the microprogram's operation order. Under IEEE single with SSE math they match the
    interpreter bit for bit.
  - They can still differ from a PS2 at exact boundaries.
  - Build with `-mfpmath=sse` (not x87) and `-ffp-contract=off`, or FMA contraction will change results across
    hosts.
- **-0 and the S flag (unverified).** The model takes S from the sign bit.
  - In 0x6E0, a numerator of exactly 0 with a negative denominator gives u = -0, which then counts as outside.
  - This is plausible for axis-aligned triangles. It needs a hardware or PCSX2 check.
- **Q left behind.** 0x6E0 leaves Q = 1/den, which no EE code reads.
- **Flags and registers left behind.** All programs leave clip / MAC / status flags and scratch registers changed.
  - No EE code reads the flags.
  - The interpreter's junk test (two runs with different junk in every unset register, flag and data word) shows no
    program reads state it was not given.

## 5. Tools

- **`tools/port/vudis.py`** (ours) walks a DMA chain in the ELF and runs its VIF codes. It writes a listing and,
  optionally, micro / data images.
  - VU0: `--elf ssx3/disc/SLUS_207.72 --chain 0x43BD00 --chain 0x43CCA0 --images DIR --check -o FILE`
  - VU1 chains: `--tte --vu 1`
  - Output goes to scratch only.
  - All 488 VU0 pairs decode. So do all 6,817 pairs of the six VU1 chains (with TTE), and every branch lands in
    loaded code.
- **The checker** lives in the scratch directory `vu0m/` and is not committed:
  - `gen_prog.py`: decodes the image to a C table with vudis.
  - `vumicro.h`: the micro-mode interpreter on top of vu0_equiv's runtime.
  - `vu0_programs.c`: the C equivalents.
  - `test.c` and `build.sh [trials]`, plus `PLANT=n` for a planted bug, `CFLAGS_X=-DVM_FLAG_LAT=3` and so on.
- **Result.** 20,000 trials per program, all PASS, with every result code reached. Each planted bug FAILs within
  100 trials.

## Lead's note: the basis table (2026-12-01)
The 40 words of `vu0_programChainB` match (u³, u², u, 1) for u = k/9 except in the u lane, where k = 3, 5, 6, 7
are 1 ulp below round-to-nearest and k = 1, 2, 4, 8 are not (so not plain truncation either). No recipe tried (float
or double, any rounding mode, k·(1/9), summed steps) reproduces all 40. The host takes the table from the user's
own data, like every other data-only label (gen_hostdata, step 1), never committed.
