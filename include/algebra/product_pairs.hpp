#pragma once
// ── Product-pair decomposition ────────────────────────────────────────────────
// Enumerate the structural decompositions f = g*h of an expression, so that
// downstream consumers (and a human evaluating candidate factorisations) can
// see every pair the tree itself suggests — no search over scalings, which
// would be infinite ((c·f, 1/c) is always a valid pair).
//
// Two sources of pairs, unioned and deduplicated:
//   1. Structural flattening: the multiplicative bag of f, where every factor
//      carries its position on the fraction line:
//        - Mul(a,b) contributes the bags of a and b;
//        - Neg(a)  contributes -1 and the bag of a;
//        - Div(n,d) places n's factors in numerator position and d's in
//          denominator position;
//        - Pow(b,k) with integer |k| >= 2 contributes base b with count |k|
//          (x^3 splits as x * x^2, x^2 * x, ...); non-integer exponents stay
//          atomic, documented limits;
//        - anything else (Add/Sub/Apply/leaves) is an atomic factor.
//      Every split of the bag's multiplicities into two non-empty sides yields
//      one pair. Each side is rebuilt AS A FRACTION when it has denominator
//      factors — "x/(x²+1)", never the redundant reciprocal wrap
//      "x*(1/(x²+1))". Sides that come out as 1 or as a bare reciprocal carry
//      no information and are dropped: an irreducible fraction with nothing to
//      split honestly yields an empty list.
//   2. fact(f): when polynomial factoring changes the shape (x^2-1 ->
//      (x-1)(x+1)), the factored tree contributes its own splits.
//   3. factor_terms(f, v) per free variable: common-monomial extraction
//      (x^3+x -> x*(x^2+1)) — a GCD pass factor() does not reach.
//
// Each pair carries a `verified` flag: together(simplify(g*h)) has the same
// printed form as together(simplify(f)) — the normalisation makes fraction
// products agree with single-fraction forms.
//
// When f admits EXACTLY ONE decomposition, that pair is the answer itself:
// only_product_pair(f) returns it directly (nullopt when zero or ambiguous —
// both are facts about the expression, never errors).
//
// Honest limitation: an input deeper than kMaxTransformDepth yields no pairs at
// all, never a stack blow-up.

#include <algebra/manipulation/product_pairs.hpp>