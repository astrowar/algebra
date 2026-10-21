#pragma once
// ── Equality engine — Phase 1 + 2 + 3 + 4 + 5 + 6A + 6B + 6C + 6D + 6E ───────
// Context-aware equality query over Expr.
//
// Implements the interface and the structural / canonical / polynomial /
// rational / elementary tiers of the layered design
// (Algebra_Equality_Engine_Design.md) under the
// context/policy model of Algebra_Equality_Context_and_Policies.md:
//
//   1. Context validation  — contradictory assumptions ⇒ Unknown (PL-04).
//   2. Structural tier     — valid under ANY arithmetic semantics (identical
//                             trees share meaning and domain under any
//                             interpretation).
//   3. Domain analysis     — original-domain guards (domain.hpp); a verified
//                             domain witness (one side undefined, the other
//                             defined) proves NotEqual under SameDomain at
//                             ANY tier — it is a policy argument, not a value
//                             proof method, and is exact (rational
//                             valuation), so it stays sound under IEEE 754
//                             (0/0 → NaN ≠ value).
//   4. Canonical tier      — only under exact arithmetic (the canonicalizer
//                             is an exact-arithmetic primitive; under IEEE 754
//                             reassociation is not semantics-preserving —
//                             CT-02 Equal vs CT-03 Unknown).
//   5. Polynomial tier     — only under exact arithmetic. Exact coefficient
//                             maps (polynomial.hpp): equal maps prove Equal
//                             (total domains); distinct maps prove NotEqual
//                             at a verified rational witness.
//   6. Rational tier       — only under exact arithmetic. Exact (num, den)
//                             polynomial pairs (rational.hpp): a zero cross
//                             product P1Q2 − P2Q1 proves value equality on
//                             the common domain, subject to the domain
//                             obligation (SameDomain equivalence or
//                             CommonDomain nonemptiness); a nonzero cross
//                             product is disproved only at a verified
//                             value witness. Original-domain guards are read
//                             from the original trees, so no extraction can
//                             erase an exclusion (§3.3).
//   7. Elementary tier     — only under exact arithmetic (Phase 5,
//                             elementary.hpp). Reached when rational
//                             extraction fails on a function application:
//                             context-aware identity normalization (exact
//                             rational rewriting — Pythagorean, parity,
//                             constant folds, sign-justified abs/log/sqrt
//                             rules) proves value equality; value mismatch
//                             is disproved only at a verified grid witness
//                             where both originals are defined, the universe
//                             holds, and the exact values differ.
//
// Soundness contract (Phase 1+2+3+4+5+6):
//   - A value-level NotEqual requires a verified rational witness: either a
//     domain witness (Phase 2), a point where both polynomials evaluate to
//     exact, different values (Phase 3), a point where both rational
//     expressions are defined and evaluate to exact, different values
//     (Phase 4), or a grid point where both function-bearing originals are
//     defined and evaluate to exact, different values (Phase 5). A
//     canonical-form mismatch, a nonzero cross product, or a normalization
//     mismatch alone is Unknown, never "disproved".
//   - Equal under SameDomain requires proven domain equivalence: identical
//     guard sets, or all guards of both sides discharged (trivially true
//     mathematical facts, or implied by the context), or both sides
//     polynomials (total domains). Unresolved domains (uncharacterizable
//     functions, symbolic exponents) or unproven guard equivalences block
//     Equal (PL-10).
//   - Equal under CommonDomain requires a verified nonempty common domain
//     and carries the common-domain guards not discharged by the context as
//     explicit conditions.
//   - Elementary tier: every context rewrite is valid under a proved sign
//     fact (elementary.hpp §4d); failure to prove is Unknown, never a false
//     proof. Guard-implication theorems beyond the context and trivial
//     facts (e.g. NonZero(x)∧NonZero(y) ⇔ NonZero(x·y)) remain Unknown.
//
// Split per concern (each header ≤ 200 lines):
//   equality_types.hpp    §1 context / §2 options / §3 result types
//                         + §3b evidence types (Trace, Certificate,
//                         VerificationReport; Phases 6C/6D)
//   equality_detail.hpp   §4 context helpers (+ polynomial/rational tiers)
//   elementary.hpp        §4d elementary tier (sign, rules, tier)
//   equality_check.hpp    §5 check_equality + equals (the query pipeline)
//   proof_recorder.hpp    §6C detailed proof recorder (internal)
//   proof_verify.hpp      §6D independent certificate checker
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/domain/domain_witness.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/rational/rational.hpp>

// §4 (context helpers, tiers) and §4d (elementary tier) are pulled in after
// the §1–§3 types above; §5 (the entry point) last.
#include <algebra/equality/equality_detail.hpp>
#include <algebra/elementary/elementary.hpp>
#include <algebra/equality/equality_check.hpp>

// §6C/§6D: the recorder is internal (pulled in by the tiers); the
// certificate checker is public API and needs everything above.
#include <algebra/proof/proof_verify.hpp>
