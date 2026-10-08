# Next Development Stage — Canonicalization Foundation

**Project:** `algebra` — C++20 symbolic algebra library
**Document type:** Implementation-oriented specification (no C++ implementation)
**Stage:** Complete canonicalization before extending the Equality Engine
**Status:** Implemented 2026-10-08 — Phases A–F complete (see §12); decisions recorded in the README `canonicalize` section ("Frozen semantic decisions")

## 1. Purpose

The next milestone is to establish a **reliable, deterministic canonical representation** for algebraic expression trees. A canonicalizer transforms syntactically different but equivalent expressions into the same structural form **within a deliberately limited set of equivalence rules**.

For example:

- `x+y` and `y+x` should canonicalize identically.
- `(x+y)+z` and `x+(y+z)` should canonicalize identically.
- `x*(y*z)` and `(z*x)*y` should canonicalize identically.

This stage does **not** attempt to prove every mathematical identity. In particular, it need not make `sin(x)^2` equal to `1-cos(x)^2`, or expand `(x+1)^2` into a polynomial.

## 2. Starting Point

The existing project documentation describes:

- `Expr<N>`: move-only tree with `Number`, `Variable`, `Neg`, `Add`, `Sub`, `Mul`, `Div`, `Pow`, and variadic `Apply` nodes.
- `parse`, `evaluate`, `print`.
- `simplify`: numeric folding, arithmetic identities, and like-term collection.
- `expand` / `normalize`: distribution followed by simplification.
- `structurally_equal` and `match`: order-sensitive structural comparison and pattern matching.
- Numeric backends `int`, `Rational`, and `Real` (`double`).

The implementation of `normalize` currently serves a different purpose from the proposed canonicalizer: **expansion is not required for canonicalization**. Preserve the established public behavior unless an explicit API migration is intended.

## 3. Scope and Non-goals

### In scope

1. Choose and document a canonical ordering for variables, numeric constants, terms, and composite expressions.
2. Canonicalize children before parent expressions.
3. Normalize nested associative sums and products (flattening logically, whether or not the AST gains n-ary nodes).
4. Apply commutative ordering to sums and products only when the mathematical context allows it.
5. Establish one consistent handling of subtraction, unary minus, signs, and multiplicative coefficients.
6. Define the boundary between canonicalization and optional simplification.
7. Make canonical forms stable for structural equality and future hashing/indexing.
8. Test equivalence preservation, idempotence, determinism, and resource behavior.

### Out of scope

- General polynomial expansion as part of canonicalization.
- Trigonometric, logarithmic, and special-function identities.
- New equation-solving techniques.
- General algebraic factoring.
- AC-pattern matching, e-graphs, proof search, or automatic rule derivation.
- Claiming two expressions are mathematically unequal merely because their canonical forms differ.

## 4. Required Mathematical Contract

Let `C(e, context)` denote canonicalization.

**Determinism**: the same input and context must produce a structurally identical result.

**Idempotence**: `structurally_equal(C(C(e)), C(e))` must hold.

**Soundness**: every transformation must preserve the expression's meaning **under the stated domain and numeric semantics**.

**AC completeness for supported nodes**: if two sums (or products) differ only by association and operand permutation, their canonical representations should be structurally identical.

**No false completeness claim**: `C(a) != C(b)` does not imply `a != b` mathematically.

**Domain preservation**: canonicalization must not silently remove singularities or alter where an expression is defined.

## 5. Expression Tree Conventions

This stage can retain the existing binary AST or later introduce n-ary `Add` and `Mul`. The *external mathematical contract* should not depend on that choice.

| Concern | Required decision |
|---|---|
| Sum | Define a single internal canonical association / reconstruction order. |
| Product | Define a single internal canonical association / reconstruction order. |
| Subtraction | Decide whether to represent as `Add(a, Neg(b))` during canonicalization. |
| Division | Keep division explicit by default to preserve domain information. |
| Negative coefficients | Normalize sign placement so `-x`, `(-1)*x`, and `0-x` are consistent, when justified. |
| Power | Canonicalize base and exponent recursively; do not freely rearrange exponentiation. |
| Apply | Canonicalize each argument; preserve function name, arity, and positional argument order. |

A canonical comparator must be a **total, deterministic ordering over supported expression structures**. It should be independent of pointer addresses, hash iteration order, process locale, and incidental tree allocation.

## 6. Phased Work Plan

### Phase A — Freeze semantics

Document accepted numeric interpretations (exact integers/rationals vs floating-point evaluation), the handling of undefined expressions, and the operator families declared associative/commutative. Decide whether `Real` canonicalization uses symbolic-real algebra or exact machine evaluation semantics.

**Exit condition:** arithmetic laws and domain-preservation policy are explicit.

### Phase B — Stable structural order

Define ordering for leaves and composite nodes, including nested expressions and function calls. Avoid relying on `print()` strings as the sole canonical key: printed forms may depend on formatting and may be ambiguous.

**Exit condition:** two independently constructed equivalent operands sort in the same order.

### Phase C — Recursive canonicalization

Canonicalize child expressions before rebuilding the parent. For `Add` and `Mul`, collect logically nested operands, impose a stable order, and rebuild in one fixed shape. Preserve argument order for noncommutative operators and functions.

**Exit condition:** arbitrary nesting and permutation of supported sums/products produces one structure.

### Phase D — Sign and coefficient conventions

Choose a single representation for unary minus, subtraction, negative constants, and numeric factors. Integrate only those constant folds and term combinations that are safe for the chosen numeric context.

**Exit condition:** alternative syntactic spellings of the same basic linear combination canonicalize alike.

### Phase E — Integration boundary

Keep `simplify`, `expand`, `normalize`, and `canonicalize` conceptually distinct. Decide whether canonicalization invokes a *restricted* simplifier, rather than automatically invoking expansion. Preserve `structurally_equal` as an exact structural operation.

**Exit condition:** existing tests continue to pass and users can deliberately select canonicalization without polynomial expansion.

### Phase F — Equality integration

Use structural comparison of canonical results as a **sound positive equality check**. If the canonical forms differ, return **Unknown** at this tier and let later polynomial/rational/identity methods continue.

**Exit condition:** the Equality Engine can use this stage without treating a mismatch as proof of inequality.

## 7. Conceptual Procedure (Pseudocode)

```text
Canonicalize(expression, context):
    check expression/context compatibility
    canonicalize each child recursively

    if node is Add or Mul and operation is AC in context:
        gather nested operands of the same operator
        normalize signs and safe numeric coefficients
        apply explicitly allowed identities
        sort operands by the canonical structural order
        rebuild using the chosen stable tree shape
        return result

    if node is Neg or Sub:
        apply the chosen safe sign convention
        return canonicalized result

    if node is Div or Pow:
        preserve operator and relevant domain restrictions
        perform only context-safe local reductions
        return rebuilt result

    if node is Apply:
        preserve function name and argument positions
        return rebuilt function node

    return canonical leaf or rebuilt expression
```

This is a behavioral outline, not an instruction to flatten operations that are not associative in the selected semantics.

## 8. Acceptance Tests — Core

For each row, `Same C` means the two canonicalized trees must be **structurally equal**. The exact printed ordering is deliberately not prescribed.

| ID | Expression A | Expression B | Expected | Reason |
|---|---|---|---|---|
| CAN-01 | `x+y` | `y+x` | Same C | Addition commutativity |
| CAN-02 | `(x+y)+z` | `x+(y+z)` | Same C | Addition associativity |
| CAN-03 | `z+(x+y)` | `(y+z)+x` | Same C | AC combined |
| CAN-04 | `x*y` | `y*x` | Same C | Multiplication commutativity |
| CAN-05 | `(x*y)*z` | `x*(y*z)` | Same C | Multiplication associativity |
| CAN-06 | `z*(x*y)` | `(y*z)*x` | Same C | AC combined |
| CAN-07 | `x+0` | `x` | Same C | Additive identity |
| CAN-08 | `1*x` | `x` | Same C | Multiplicative identity |
| CAN-09 | `x-x` | `0` | Same C | Exact algebraic cancellation where defined |
| CAN-10 | `0-x` | `-x` | Same C | Sign normalization |
| CAN-11 | `(-1)*x` | `-x` | Same C | Sign normalization |
| CAN-12 | `2*x+3*x` | `5*x` | Same C if coefficient collection included | Optional simplification boundary |
| CAN-13 | `x*x` | `x^2` | Same C if power collection included | Optional simplification boundary |
| CAN-14 | `f(x+y,z)` | `f(y+x,z)` | Same C | Normalize inside calls |
| CAN-15 | `f(x,y)` | `f(y,x)` | Not required | Function arguments are positional |
| CAN-16 | `x-y` | `y-x` | Not required | Subtraction is not commutative |
| CAN-17 | `x/y` | `y/x` | Not required | Division is not commutative |
| CAN-18 | `x^y` | `y^x` | Not required | Exponentiation is not commutative |
| CAN-19 | `(x+1)*(x+2)` | `x^2+3*x+2` | Not required | Expansion is outside core canonicalization |
| CAN-20 | `sin(x)^2` | `1-cos(x)^2` | Not required | Trigonometric proof is a future milestone |

**Important:** “Not required” is not a claim of mathematical inequality. Some pairs are equivalent through methods outside this stage.

## 9. Property and Regression Tests

| ID | Property | Expected |
|---|---|---|
| PROP-01 | `C(C(e))` vs `C(e)` | Structurally identical for all supported inputs |
| PROP-02 | Re-run `C(e)` after a fresh parse | Same structure |
| PROP-03 | Reorder every operand of an exact sum/product | Same structure |
| PROP-04 | Reassociate deeply nested exact sums/products | Same structure |
| PROP-05 | `C(f(e1,...,en))` | Argument order and arity preserved |
| PROP-06 | Compare `evaluate(e)` with `evaluate(C(e))` on valid sample assignments | Agreement under the declared numeric semantics; **testing is not a proof** |
| PROP-07 | Canonicalize a deeply nested expression within configured limits | No unbounded recursion or uncontrolled blow-up |
| PROP-08 | Canonicalize expressions with repeated subtrees | No accidental sharing mutation or aliasing bugs |
| PROP-09 | Canonicalize an expression with a restricted domain | No invalid cancellation that expands its domain |
| PROP-10 | Run canonicalization before/after serialization or printing/parsing | Stable structure when the representation round-trip is supported |

## 10. Safety and Domain Tests

| ID | Input / comparison | Requirement |
|---|---|---|
| DOM-01 | `x/x` vs `1` | Must not erase the exclusion `x=0` under strict same-domain semantics. |
| DOM-02 | `0*(1/x)` vs `0` | Must not erase the exclusion `x=0` unless the expression semantics explicitly permit it. |
| DOM-03 | `x^0` vs `1` | Resolve `0^0` policy before applying universally. |
| DOM-04 | `sqrt(x^2)` vs `x` | Do not canonicalize alike for arbitrary real `x`. |
| DOM-05 | `sqrt(x^2)` vs `abs(x)` | May be a later context-aware identity, not a mandatory core rewrite. |
| DOM-06 | `(x^2-1)/(x-1)` vs `x+1` | Do not erase the singularity at `x=1` under same-domain policy. |
| DOM-07 | `(a+b)+c` vs `a+(b+c)` with IEEE-754 evaluation semantics | Reassociation is **not** automatically sound. |
| DOM-08 | `a+b` vs `b+a` with NaN, signed zero, or observable FP exceptions | Specify and test the exact floating-point policy. |

## 11. Interaction with the Equality Engine

The canonical tier should behave like this:

```text
CanonicalEquality(A, B, context):
    CA = Canonicalize(A, context)
    CB = Canonicalize(B, context)
    if StructurallyEqual(CA, CB):
        return Equal (with canonicalization justification)
    return Unknown
```

A future polynomial tier can prove `(x+1)^2 == x^2+2*x+1`, and a later identity-rule tier can prove `sin(x)^2 == 1-cos(x)^2`. Neither proof belongs in the core canonicalization milestone.

## 12. Completion Checklist

- [x] Canonical arithmetic assumptions and domain policy documented.
- [x] Deterministic structural order established.
- [x] Associativity and commutativity handled consistently for supported operators.
- [x] Sign and numeric normalization conventions agreed upon.
- [x] Idempotence and deterministic output verified.
- [x] Domain-changing rewrites excluded or explicitly guarded.
- [x] Core tests and property tests passing.
- [x] Existing `simplify`, `expand`, `normalize`, `match`, and `solve` behaviors preserved.
- [x] Canonical Equality returns `Unknown`, not `NotEqual`, on mismatches.

Completed 2026-10-08. Notes: `normalize` was removed 2026-10-08 (unused alias of
`expand`), so its behavior is trivially preserved. CAN-12/13 (coefficient
collection, power collection) remain deliberately excluded from `canonicalize` —
they stay in `simplify`, per the CA-07 boundary. CAN-09's `a - a → 0` is
implemented with the division-free guard of §10 (DOM-02/PROP-09).

## 13. Following Milestone

Once these conditions hold, proceed to **Equality Engine integration**: structural equality, canonical equality, exact polynomial equality, and later rational equality under `EqualityContext` and `EqualityOptions`. Rule derivation, proof search, and trigonometric identities remain separate future stages.

---

**Companion specifications:** `Expression_Tree_Canonicalization_Specification.md`, `Algebra_Equality_Engine_Design.md`, and `Algebra_Equality_Context_and_Policies.md`.
