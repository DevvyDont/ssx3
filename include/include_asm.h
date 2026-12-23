#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

#if !defined(M2CTX) && !defined(PERMUTER) && !defined(SKIP_ASM)

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        "    .set noat\n" \
        "    .set noreorder\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        "    .set reorder\n" \
        "    .set at\n" \
    )
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME) \
    __asm__( \
        ".section .rodata\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        ".section .text" \
    )
#endif

#if INCLUDE_ASM_USE_MACRO_INC
__asm__(".include \"include/macro.inc\"\n");
#else
__asm__(".include \"include/labels.inc\"\n");
#endif

#else

#if defined(SKIP_ASM) && defined(ASM_OFFSETS) && !defined(M2CTX) && !defined(PERMUTER)
/* Position-faithful obj/current: place each function at its obj/target offset (tools/asm_offsets.py),
   because SN's assembler pads short loops depending on where they sit. */
__asm__(".include \"asm_offsets.inc\"\n");
#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        ".ifdef __off_" #NAME "\n" \
        ".org __off_" #NAME "\n" \
        ".endif\n" \
        ".previous\n" \
    )
#endif
#endif

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME)
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME)
#endif

#endif /* !defined(M2CTX) && !defined(PERMUTER) && !defined(SKIP_ASM) */

/* An inline function whose out-of-line copy g++ puts at the end of the unit (ai/all_in_one_ai.cpp): its C is in a
   header, so with SKIP_ASM there is nothing here, not even its offset: the copies follow each other from the unit's
   start. splat reads the name as it does INCLUDE_ASM's. */
#if !defined(M2CTX) && !defined(PERMUTER) && !defined(SKIP_ASM)
#define HEADER_INCLUDE_ASM(FOLDER, NAME) INCLUDE_ASM(FOLDER, NAME)
#else
#define HEADER_INCLUDE_ASM(FOLDER, NAME)
#endif

#endif /* INCLUDE_ASM_H */
