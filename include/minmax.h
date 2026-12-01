#ifndef MINMAX_H
#define MINMAX_H

// MinOf(a, b) / MaxOf(a, b): the smaller / larger of two values, after the usual arithmetic conversions.
// The game was built with g++ 2.95's minimum and maximum operators `a <? b` and `a >? b` (the EE's min.s / max.s
// for floats, slt + movz / movn for integers). Only g++ (before 4.3) reads them, so under g++ 2.95 the macros
// expand to exactly the operator, and the PS2 build stays token-identical. Other compilers (clang for the
// readability scorer and the host port) get a statement expression that evaluates each argument once and has the
// operator's result type.
#if defined(__GNUC__) && __GNUC__ < 3 && !defined(__clang__)
#define MinOf(a, b) ((a) <? (b))
#define MaxOf(a, b) ((a) >? (b))
#else
#define MinOf(a, b) \
    ({ __typeof__(a) minLhs_ = (a); __typeof__(b) minRhs_ = (b); minLhs_ < minRhs_ ? minLhs_ : minRhs_; })
#define MaxOf(a, b) \
    ({ __typeof__(a) maxLhs_ = (a); __typeof__(b) maxRhs_ = (b); maxLhs_ > maxRhs_ ? maxLhs_ : maxRhs_; })
#endif

#endif
