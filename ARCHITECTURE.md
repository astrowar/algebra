# Architecture

Internal overview of the symbolic algebra library. `README.md` documents what
each transformation does algebraically; `API.md` is the symbol-level reference
for the public surface; this file documents how the pieces fit together and
the invariants they maintain.

## Two layers, one arithmetic rule

The library has two layers with a strict rule at the boundary:

- **Manipulation layer** — works on `Expr` trees with `NumValue` leaves
  (mixing `Int`, `Rational`, `Real` in one tree): parse, condition parsing,
  simplify, expand, replace, canonicalize, match, derivative, solve, and the
  Phase 7 integer systems (`solve_systems`). Pure tree rewriting; no
  proof obligations.
- **Proof layer** — exact trees only (no `Real` leaves): domain analysis,
  polynomial/rational extraction, sign provers, witness search, and the
  equality engine.

**The rule:** anything that contributes to an `Equal`/`NotEqual` verdict runs
on exact `Rational` arithmetic. The equality engine checks its inputs with
`to_exact` (`domain_coerce.hpp`) before any exact tier runs and refuses
entirely (diagnostic + `Unknown`) when the context is IEEE 754 **or** when a
`Real` leaf is present (CT-03 gate) — reassociation is not
semantics-preserving for floating point, and a `double` constant is a machine
value, not an exact real, so the exact tiers simply do not engage.

Phase 7 reuses proof-layer *machinery* from the manipulation layer without
running the pipeline: `solve_systems` uses the exact polynomial extraction
(`polynomial.hpp`) as its atom grammar and the basis of its box arithmetic,
and the `simplify(e, assumptions)` channel reuses the context vocabulary
(`EqualityContext` / `Constraint`) plus the elementary context rules. Both
keep their own honesty contracts (below), and neither can produce an
equality verdict.

## Core data structure

`Expr` (`expr.hpp`) is a **move-only** expression tree:

- Leaves: `Number` (holds a `NumValue`) and `Variable` (a name).
- Binary ops: `Add`, `Sub`, `Mul`, `Div`, `Pow` (`lhs`/`rhs`).
- Unary: `Neg` (`lhs`).
- `Apply(name, args...)` — variadic function call (1+ args, positional).
- `Sub` is first-class, never rewritten to `Add(a, Neg(b))` — rewriting it
  would erase the domain information carried by the original tree.

`NumValue` (`num_value.hpp`) is the per-leaf numeric value: `Int` (int64),
`Rational` (exact p/q), or `Real` (double). Arithmetic promotes
`Int < Rational < Real`; `Int / Int` stays `Int` when exact, otherwise
promotes to `Rational` (no truncation); comparison is kind-agnostic.
`Rational` (`rational_number.hpp`) is a small self-contained `p/q` class
(int64, reduced, `q > 0`), fully `constexpr`. The tree is NOT templated on a
numeric type — that is a leaf property, so `1 + 3.14` is one valid tree.

Two things the representation guarantees, because both were bugs:

- **Exponents are int64 end to end.** Anything that accumulates or indexes a
  degree (`Mul` power combining, polynomial degrees, `collect`, the Sylvester
  matrix) either keeps the int64 width or refuses; narrowing one to `int`
  overflowed and produced `x^-2147483648` out of `x^2147483647 * x`.
- **Tree lifetime is iterative.** `~Expr`, `clone`, `free_variables` and `depth`
  walk with an explicit worklist, so a 100k-deep tree cannot overflow the stack
  while being built, copied or destroyed.

## Limits, refusals, and honesty invariants

The engine may stop, refuse, or hand back the input unchanged. What it may not do
is draw a conclusion it did not compute, crash, or change a value while rewriting
it. The three ways a computation ends are kept distinct:

| situation | who reports it | how |
|---|---|---|
| malformed or over-nested **input** | the parser | `std::runtime_error` parse error, bounded by `kMaxParseDepth` |
| a pass cannot finish or does not apply | the transform | refusal: input returned unchanged, `changed = false`, `std::nullopt`, or `Unknown` — never an exception for a value-producing transform |
| a ceiling would be crossed | the ceiling check, before the work | refusal rather than OOM or stack exhaustion |

### Ceilings (`core/limits.hpp`, exposed as `<algebra/limits.hpp>`)

| constant | value | bounds |
|---|---|---|
| `kDefaultMaxMonomials` | 4096 | monomials in an extracted polynomial |
| `kDefaultMaxPolyDegree` | 4096 | total degree of an extracted polynomial |
| `kMaxExpandMonomials` | 1024 | expansion through the polynomial backend |
| `kMaxExpandSteps` | 100000 | distribution steps in `expand` |
| `kMaxParseDepth` | 2000 | parser nesting |
| `kMaxReportedDepth` | 1<<20 | what `Expr::depth()` is allowed to report |
| `kMaxTransformDepth` | 4096 (1500 under ASan/TSan) | nesting a recursive pass may walk |

`kMaxTransformDepth` is build-dependent because sanitizer frames are ~2–3×
larger: a ceiling calibrated for an optimized build crashes the sanitizer build
it was supposed to protect (that was ISSUES R16). `PolyLimits` is a named struct,
not two positional `int`s, and a non-positive field means "use the library
ceiling" — never "unbounded", so untrusted input degrades to "not a polynomial"
instead of exhausting memory.

### Refusal points that exist for a reason

- `try_to_polynomial` / `try_to_rational_form` → `false` past their ceilings.
- every value-producing entry point calls `Expr::too_deep()` and returns the
  input unchanged past `kMaxTransformDepth` (`factor`/`cancel_checked`/
  `full_simplify` report `changed = false` and a method string; `coefficient`
  returns `nullopt`; `derivative` throws — it has no "not computed" channel).
- `RationalForm::zero_denominator()` → `together`/`cancel_checked`/`apart`
  refuse instead of rebuilding a numerator as if `1/0` were its numerator.
- `detail::collect::degree_in` returns `-1` for an exponent that cannot index a
  degree bucket; `collect` then leaves the sum alone.
- `combine_mul_terms` refuses the power merge when the int64 exponent sum
  overflows, leaving `x^9223372036854775807 * x` as a product.
- `detail::solve::polynomial_coefficients` refuses a degree past
  `detail::solve::kMaxSolveDegree` (4096) instead of sizing a dense coefficient
  vector from it; `solve` reports the same `Unknown / "not polynomial"` it uses
  for a non-polynomial input (`R25`: a degree read as `int` indexed that vector
  out of range and segfaulted on `solve(x^2147483648)`).
- `detail::polynomial::pow_map` has no degree ceiling of its own — `mul_map`
  already refuses what it cannot represent, and a second number in front of it
  would be a second ceiling to drift.

### Shared internal readers — one place per shape

The manipulation layer asks the same questions of an `Expr` over and over — *is this
`number^n`, is this `var^n`, is this `f(x)`, what is this coefficient map's degree?* — and
hand-written answers to those questions are separate chances to read the same field at two
different widths. They now exist once, in `detail::` headers that no umbrella re-exports:

| Helper | Header | Answers | Callers |
|---|---|---|---|
| `expr::as_int_power` | `expr/expr_shape.hpp` | `Pow(number, number)` → `optional<int64_t>` | `to_polynomial_form`, `simplify_term`, `apart_1`, `eliminate_resultant`, `rational_tier` |
| `expr::as_var_power` | `expr/expr_shape.hpp` | `Pow(Var, number)` → `optional<VarPower{var, exponent}>`; single-variable overload → `optional<int64_t>` | `collect`, `coefficient`, `expand`, `parts`, `horner_form`, `factor_terms`, `simplify_term`, `apart_2/3`, `eliminate_1`, `equality_poly_tier` |
| `expr::as_apply` | `expr/expr_shape.hpp` | unary `Apply(name, arg)` → `const Expr*` (name matched or ignored) | `trig_reduce_1`, `elementary_trig`, `simplify_elementary` — it recognizes the *shape*; whether e.g. `tan(sin(x))` is usable stays the caller's decision |
| `expr::num_key` | `expr/expr_print.hpp` | one exact round-trip key for a `NumValue` — key form, never display form | `canonicalize_detail` (structural keys), `simplify_term` (like-term keys), `apart_2` |
| `numeric::gcd_exact`, `numeric::rational_gcd` | `numeric/numeric_detail.hpp` | GCDs that **refuse** instead of wrapping (`nullopt`, and `Rational{1}` = "found nothing common") | `cancel` (`simplify_fractions`), `factor_terms`; the public `Rational::gcd` stays `constexpr` and cannot use them |
| `polynomial::degree_of_var`, `monomial_degree`, `max_total_degree`, `degree_in_var` | `polynomial/polynomial_detail.hpp` | degrees at `int64` width | `simplify_term`, `factor_terms`, `apart_2/3`, `rational_form` |
| `polynomial::pow_map` | `polynomial/polynomial_detail.hpp` | `map^k` through `mul_map` | `apart_3` (the hand-written repeated-`mul_map` loops are gone) |
| `polynomial::MonomialLess` | `polynomial/polynomial_detail.hpp` | the **total order** every `CoefficientMap` is keyed on — graded reverse lexicographic (`x ≻ y ≻ z`), a well order and translation invariant (R31). It is a *type* member of the map, so division, gcd, `from_polynomial` presentation and the equality poly tier all agree on the leading term for free | `CoefficientMap` itself, `divide`/`gcd`/`remainder`, `from_polynomial`, `equality_poly_tier` |

Two rules the set encodes:

- **A shape reader reports the width the tree stores.** Exponents are `int64` in the AST, so a
  reader hands back `int64`; whoever needs an `int` — an array index, a vector size, a printed
  degree — owns the ceiling and refuses past it. Where that ceiling was missing (`R24` in
  `simplify`, `R25` in `solve`) the narrowing itself was the defect.
- **A ceiling belongs next to the allocation it bounds**, not repeated at each caller.

### Invariants the types enforce

- `RationalForm` has **no default constructor**: a default of `1/1` silently
  turned `0` into `1` and `-x` into `1 - x`. Construction goes through
  `zero() / one() / constant() / from(num, den)`, the empty numerator map *is*
  the zero polynomial, an empty denominator map *is* undefined, and `invariant()`
  is asserted at the extraction boundary in debug builds.
- One `ResourceUsage` (equality) and one `RewriteUsage` (rewrite); one `Parser`
  in `algebra::detail::parser`, which the condition parser derives from.
  Duplicate names in one namespace used to make "include two headers" a
  compile error — the API gate (`algebra_api_gate`, 87 generated TUs) is what
  keeps that from coming back.

### Value contracts

- **`print()` is part of the value contract.** `parse(print(e))` must give back
  an expression of the same value, and printing must be stable under reparse.
  `Neg` participates in precedence (R13) and an engine-built `Rational` prints as
  a multiplicative expression, not glued text (R21: `x^1/2` re-parsed as `x/2`).
- **Unconditional transforms preserve value**: `simplify`, `expand`, `together`,
  `canonicalize`, `apart` are checked numerically against an oracle that uses no
  engine pass (`tests/expression_value_preservation_tests.cpp`).
- **Conditional rules carry obligations** (`Condition`s in `ProofCertificate`);
  a hypothesis the engine assumed is visible and checkable, not hidden in a heuristic.

### Bare-target contract (ESP32)

The library targets bare environments and enforces three rules by gate
(`tests/check_ownership.sh`), not by comment:

1. **Lock-free, one independent context per call** (§4): no mutex, atomic,
   thread or `thread_local` in `src/`/`include/`; no mutable global state.
   Every call owns its contexts — budgets, `ExprCons` tables, options.
2. **The core never touches a terminal** (§5): no `<iostream>` in library
   code (the demo lives in `src/frontend/demo_main.cpp`; the frontend layer is exempt). Numeric types have
   no stream operators; the only number→text path is
   `algebra::to_string(NumValue)`, and printing returns strings
   (`Expr::print`, `<sstream>` is in-memory).
3. **Size is a feature** (`ALGEBRA_EMBEDDED`, per-module gates):
   `-Os` + sections + no exceptions/RTTI for the library target (−26% text).
   Integration Engine v2 is gateable; the legacy table-driven integration module
   was **deleted** on 2026-12-11 (its ~391 KB never compiled by default since
   2026-12-08 — removing it removes the option, not the bytes). One shared sort
   body (`core/sort.hpp`, type-erased comparator) replaced three `std::sort`
   instantiations (sort-related text −72%). Measured totals on host: −45%
   library text with the size switches.


## Module map (dependency direction)

```
L0  numeric
L1  expr (core / eval / print / cons — ExprCons hash-consing, L1+matching)
L2  condition ─ matching      [parser MOVED OUT of the core: it is a boundary]
    rewrite_common ─ canonicalize
    domain ─ polynomial ─ rational ─ solve
L3  simplify ─ expand ─ replace ─ trig   (manipulation umbrella)
    simplify_context (assumptions channel — reuses L4 rules + L5 vocabulary)
    systems (normalize → bounds → linear → search; Phase 7 — reuses L2
    polynomial extraction and L2 solvers)
L4  elementary (sign → rules → tier)   [depends on simplify, canonicalize, domain]
L5  equality (types → detail → poly/rational/elementary tiers → check)
    resource_budget (shared per-request budget, 6A) + proof_recorder (6C)
    feed the witness searches and tiers
L6  proof_verify (independent certificate checker — 6D)
```

Arrows point "depends on". L5 is the only *pipeline* consumer of L4's tier
(the `simplify_context` assumptions channel is the one Part-I reuser of L4
rules and L5 vocabulary); user code includes umbrellas
(`<algebra/equality.hpp>`, `<algebra/domain.hpp>`,
`<algebra/polynomial.hpp>`, `<algebra/rational.hpp>`, `<algebra/solve.hpp>`,
`<algebra/elementary.hpp>`, `<algebra/condition.hpp>`,
`<algebra/systems.hpp>`, `<algebra/expr.hpp>`, `<algebra/parser.hpp>`,
`<algebra/manipulation.hpp>`, `<algebra/canonicalize.hpp>`,
`<algebra/matching.hpp>`, `<algebra/derivative.hpp>`).

## Directory and header organization conventions

- **Two archives, one rule (since 2026-12-11):** `algebra_core` builds every TU under
  `src/core/**`; `algebra_frontend` builds `src/frontend/**` (parser, the text-in APIs
  `make_axiom_from_text` / `simplify(e, assumptions)` / `refine`, plus the report layer)
  and links the core. `<algebra/algebra.hpp>` is the union umbrella — include it and link
  `algebra`. A bare-metal program includes `<algebra/core.hpp>` and links ONLY
  `algebra_core`: values, tree, transforms and the SYMBOL STORE (interning + id ↔ name) are
  all there, with no parser and no device coupling. The build proves it: ctest `core.only`
  links that archive alone and interns names, expands, differentiates and prints into a
  caller buffer — if any core TU reaches for frontend symbols again the LINK fails there,
  not on a board. Gate `hygiene.layer` enforces both halves (no core→boundary include, no
  stream/console I/O in core); formatting into memory (`snprintf`, `detail::text::Sink`) is
  the sanctioned way out.

- **Organization by LAYER first, namespace second (since 2026-12-11):**
  `src/` holds exactly two directories — `src/core/<module>/` (the library: every
  transformation/pipeline module) and `src/frontend/<module>/` (the boundaries that
  own text: `parser/`, plus the report/demo TUs). `include/algebra/` stays flat by
  namespace, because it is the public contract and consumers do not think in layers.
  The rule is enforced, not aspirational: gate `hygiene.layer` fails when a file under
  `src/core/**` or a non-parser public header includes `<algebra/parser/*>`; the debt
  is frozen in `tests/layer_allow.txt` (7 files — surfaces that still accept SOURCE
  TEXT and parse at runtime; the fix is dependency inversion, see TODO_PRIORITARIO.md).

- **Organization by namespace / functional area:**
  Both `include/algebra/` and `src/` are organized into matching subfolders
  corresponding to the C++ namespaces and architectural areas (under `src/core/`):
  - `canonicalize/` (`algebra::detail::canonicalize`)
  - `condition/` (`algebra::detail::condition`)
  - `derivative/` (`algebra::detail::derivative`)
  - `domain/` (`algebra::detail::domain`)
  - `elementary/` (`algebra::detail::elementary`)
  - `eliminate/` (`algebra::detail::eliminate`)
  - `equality/` (`algebra::detail::equality`)
  - `expr/` (`algebra::detail::expr`)
  - `manipulation/` (formula manipulation: `apart`, `cancel`, `collect`, `expand`, `factor`, `horner`, `refine`, etc.)
  - `matching/` (structural pattern matching)
  - `numeric/` (`NumValue`, `RationalNumber`)
  - `parser/` (`algebra::detail::parser`)
  - `polynomial/` (`algebra::detail::polynomial`, `algebra::detail::poly_ops`)
  - `proof/` (`algebra::detail::proof`)
  - `rational/` (`algebra::detail::rational`)
  - `rewrite/` (rule-based term rewrite engine)
  - `simplify/` (`algebra::detail::simplify`)
  - `solve/` (`algebra::detail::solve`)
  - `systems/` (`algebra::detail::systems`)
  - `trig/` (`algebra::detail::trig_rewrite`)
- **Forwarding headers:** Root headers in `include/algebra/*.hpp` forward to
  their respective subfolder header `<algebra/<area>/...>` via `#pragma once`,
  ensuring full backwards compatibility for public API clients and documentation.
- **One concern per header, ≤ 200 lines.** Oversized headers are split into
  an umbrella (core definitions) + part headers (bodies).
- **Umbrella + bottom include:** the umbrella defines its core, then
  `#include`s the part headers at the bottom (after the namespace close where
  possible). Parts include their dependencies one-directionally.
- `#pragma once` throughout; include cycles are safe but avoided.
- **Hybrid layout:** headers keep the types, constants and declarations; the
  function bodies live in `src/<area>/*.cpp` and are compiled once into the
  static `algebra` library. CMake lists those `.cpp` files under their subfolder
  paths (e.g. `src/domain/domain.cpp`). Adding or renaming headers needs no build
  changes.
- **Internal helpers live in the domain subfolder and are not re-exported.**
  `expr/expr_shape.hpp`, `numeric/numeric_detail.hpp` and
  `polynomial/polynomial_detail.hpp` are `detail::` headers included by the
  modules that need them; the umbrella headers stay the public surface, so a
  shared reader cannot become an API by accident.

## Subsystems

### Parser (`parser.hpp`, `parser_detail.hpp`)

Recursive descent:

```
expr    = term  (('+' | '-') term)*
term    = unary (('*' | '/') unary | implicit unary)*
unary   = '-' unary | power
power   = primary ('^' unary)?      right-associative
primary = '(' expr ')' | NUMBER | name  (+ postfix !)
```

Precedence: `!` > `^` > unary `-` > `* /` > `+ -` — so `-x^2` is `-(x^2)`
(ET-06). Integer literals are range-checked against `N` (out of range = parse
error, never silent wrap).

**Name disambiguation (ET-07):** a bare `name(` is a *function call* unless
`name` is in the variable set (default `x,y,z,w,a,b,c`), in which case it is
a variable and the `(` starts implicit multiplication: `x(y+1)` →
`Mul(x, y+1)`, `f(x)` → `Apply(f, [x])`. The set is an optional `parse()`
argument.

**Boolean levels (Phase 7, `parser_condition.hpp`):** three levels above
the arithmetic grammar produce `Condition` trees via `parse_condition`:
`boolean = and-chain ('||' and-chain)*`, `and = comparison ('&&'
comparison)*`, `comparison = '!' comparison | expr cmp-op expr | True |
False` — WL precedence (comparisons bind tighter than `&&`, `&&` tighter
than `||`, prefix `!` tighter than `&&` but looser than comparisons, so
`!a == b && c` is `And(Not(Eq(a,b)), c)`). A `'(' boolean ')'` group is
disambiguated from a `'(' expr ')'` group at the comparison level (the
boolean reading is tried first, the cursor rewound on failure, so
`(x + 1) == 2` stays arithmetic). Connectives are flattened into 2..n-ary
`And`/`Or` nodes — the shape NNF and the solver consume. `parse()`
(arithmetic) is a separate path: a comparison operator there is still
trailing characters.

### Simplify (`simplify.hpp` + `simplify_detail/` parts)

Single **bottom-up** pass with per-operator dispatch (the driver in
`simplify.hpp`):

1. Children first (post-order), then:
2. `Neg`: double negation, constant fold.
3. `Apply` (single-arg): `fact(n)`/`sqrt(n)` constant folds (perfect squares
   only for exact types), `sqrt(u^2) → abs(u)`, then `fold_elementary`
   (zero/±1/π-multiple values, log/exp inverses, odd/even symmetry, abs rules).
4. Zero/One identities for every operator.
5. Constant folding (both operands numeric).
6. `Mul`: combine like variables (`x*x → x^2`, via `combine_mul_terms`).
7. `Add`/`Sub`/`Neg` flatten into a flat list of signed terms
   (`simplify_flatten.hpp` — `Sub` stays first-class; flattening is an
   internal representation of the combine pass), then the combine pass
   (`simplify_combine.hpp`): like terms grouped by canonical key
   (`term_key`), fractions with identical denominators merged
   (`a/d + b/d → (a+b)/d`, grouped by denominator S-key), the result
   re-entered into the pass only when a merge changed the tree (so a fresh
   numerator — and any `a/a` it creates, folded to `1` — gets reduced), and
   the Pythagorean fold `sin(u)² + cos(u)² → 1`; the sum is sorted by total
   degree descending.
8. Unconditional trig identities (`elementary_trig.hpp`) fire per operator:
   on `Mul` the double-angle products (`2·sin(u)·cos(u) → sin(2u)`,
   `sin(u)·cos(u) → sin(2u)/2`), `tan(u)·cos(u) → sin(u)` and the
   `exp(u)·exp(v) → exp(u+v)` merge — on the **root node only** (a nested
   `sin(u)·cos(u)` factor may still merge with its siblings up the tree);
   on `Add` the Pythagorean differences and the sum-to-product pair;
   on `Div` `2·tan(u)/(1+tan(u)²) → sin(2u)` and `a/(1+tan(u)²) → a·cos(u)²`.

The **key discipline** (`simplify_term.hpp`): the *empty* key means "pure
number" — only `Number` leaves key to it, so constants are never pooled with
composite terms. Monomial terms key `name:exp` (products merge and sort
their factors); non-monomial composites (`Add`, `Sub`, `Div`, functions,
composite products or negations) key by their full S-expression
(`"s:" + skey`, or `"func:" + skey` for `Apply`) — so distinct composites
never combine with each other, let alone with plain constants.

### Canonicalize (`canonicalize.hpp` + `canonicalize_detail.hpp`)

Deterministic, idempotent, semantics-preserving standardization for `Add`/`Mul`
only (AC). Flattens, sorts operands by an injective structural key, drops
`0`/`1` identities, normalizes signs (`0-x → -x`, `a-a → 0` division-free,
`(-1)*x → -x`). Frozen decisions (2026-10-08): no expansion, no like-term
combination, no exponent rules, no conditional rules, no `Apply` reordering —
and it never erases a singularity. Full list in the README.

### Matching (`matching.hpp`)

Strictly structural, with metavariable bindings (third argument = the names
treated as metavariables). A metavariable bound in one position must bind to a
*structurally equal* tree in every other occurrence. No commutativity,
positional `Apply` args, any arity. Exports `structurally_equal` (also used as
the engine's fast path) and `clone`.

### Derivative (`derivative.hpp` + `derivative_detail.hpp`)

Post-order chain-rule walk; each `Apply` delegates the outer rule to
`detail::derivative::apply_outer_derivative`, which returns `nullopt` for constant
applications (whole derivative `0`) or throws for unknown / non-differentiable
functions. Result is passed through `simplify`.

### Solve (`solve.hpp` + `solve_detail/solve_solvers`)

Classifies the simplified expression into terms of the form `a*x^n`
(classification in `solve_detail.hpp`), then dispatches by degree: linear
formula, quadratic formula (exact `sqrt` check for `int`/`Rational`), and,
for degree ≥ 3, the rational-root theorem + synthetic division — a leftover
quadratic factor is handed to the exact quadratic solver, completing the
solve. Exact `Rational` roots; `if constexpr` branches give `Real` the
floating-point path.

### Conditions (`condition.hpp` + `condition_detail.hpp`, Phase 7)

The logical layer above `Expr`: boolean atoms (comparisons
`Eq/Ne/Lt/Le/Gt/Ge` between two owned `Expr` trees) combined with
`And`/`Or` (2..n, flattened) and `Not`, plus the `True`/`False` constants.
The arithmetic layer is untouched — atoms own `Expr` trees, so the whole
manipulation pipeline keeps working on the atom sides.

- **`to_nnf`** — De Morgan + double-negation elimination + atom flipping
  (`Eq<->Ne`, `Lt<->Ge`, `Le<->Gt`; the sides are never swapped — that
  would change the inequality's direction). Idempotent; the result
  contains no `Not` node.
- **`evaluate_condition`** — exact evaluation under a full integer
  valuation (`replace` + `evaluate`); `nullopt` while an atom has an
  unbound variable.
- **Printing** — precedence-aware (`||` < `&&` < prefix `!` < atoms).

The NNF shape is the contract the solver consumes: an `And` of conjuncts,
each conjunct one atom or an `Or` of atoms.

### Integer systems (`systems.hpp` + parts, Phase 7)

Diophantine solve over the integers — the WL parity of
`Solve[cond, vars, Integers]`. Four internal stages, driven by
`solve_systems`:

1. **`systems_normalize`** — NNF → conjuncts/atoms; every atom validates:
   no `Real` leaf, no mathematical constant, no free variable outside the
   query list (a programming error — throws), and both `lhs` and `lhs − rhs`
   must be exact polynomials (function calls, division by a variable, and
   overflow fail here). A support gap blocks the plan with a stable reason
   (`UnsupportedExpression` + human detail).
2. **`systems_bounds`** — box (interval) derivation to a fixpoint over
   pure-conjunct atoms only (atoms of a disjunct hold in one branch — using
   them globally would be unsound). Boxes are only ever *shrunk* by sound
   rules: the univariate Cauchy bound (`|v| ≤ 1 + max_i |b_i/a|` — a
   single-variable equation always yields a finite box), the
   dominant-monomial rule (`a·v^e = −R` where `R`'s range is computed
   exactly from the other variables' current boxes, and every monomial of
   `R` must avoid `v`), odd/even-power sign facts, and linear
   `c·v + d` bounds. All arithmetic is overflow-checked; an uncomputable
   bound widens to ±∞, never to a wrong value.
3. **`systems_linear`** — cross-atom rules over exact `Rational`:
   Gauss-Jordan elimination pins a pure-linear subsystem to point boxes
   (a non-integer point ⇒ infeasible), and a disjunction of linear atoms
   pinning one variable confines it to the finite union of integer roots.
4. **`systems_search`** — DFS over the derived boxes, most-constrained
   variable first. Candidate reduction collapses a sweep when an equation
   atom becomes univariate in the current variable (reusing the Part-I
   per-degree solvers: linear / quadratic / rational-root). Pruning rejects
   a candidate as soon as any evaluable pure-conjunct atom fails it.

**Invariants:** every recorded solution is independently verified against
the **original** pre-normalization condition (fresh substitution + exact
evaluation) before it is accepted — the search's own arithmetic is never
trusted as proof. The status contract mirrors the equality engine's
honesty: `Solved` only when every listed variable has a finite box and the
search covered it completely; `NoSolutions` only after a complete search
(or a derived contradiction); otherwise `Indeterminate` with a stable
reason code (`UnboundedVariable` / `UnsupportedExpression` /
`ResourceLimit`). Budgets (`max_search_states`, `max_solutions`) bound the
work, never the truth — a budget-stopped search keeps its partial solutions
and reports `ResourceLimit`.

### Assumptions channel (`simplify_context.hpp`, Phase 7)

The `simplify(e, assumptions)` overload (WL parity `Simplify[expr, x > 0]`):
the condition string is parsed and NNF'd; `And`-branches are processed
conjunctively and atoms comparing a (possibly negated) variable against an
exact constant are extracted into `EqualityContext` sign constraints
(`x > 0 → Positive`, `x >= 0 → NonNegative`, `x == 0 → Zero`,
`x != 0 → NonZero`, …; `Or`/`Not`/richer predicates prove nothing; a
constraint that forces no region is skipped; contradictory assumptions
throw, PL-04). One `context_rules_pass` (every rule fires only under a
proved sign fact), then the context-free `simplify`. A failed sign proof
leaves the sub-tree untouched — the result is always valid on the
assumption's domain.

## Equality engine

The engine is the reason the library exists. Invariants, in priority order:

1. **Soundness contract.** `NotEqual` is produced **only** by a verified
   witness: a concrete `Rational` valuation at which the two sides evaluate
   to distinct exact values (value witness), or a valuation where exactly one
   side is defined (domain witness). Every witness is re-verified by exact
   evaluation before the verdict is returned. `Unknown` is always honest —
   it means "no proof at the configured tier", never "probably not equal".
2. **Original-domain guards.** Domain information is taken from the *original*
   trees, never from a rewritten form; a simplification that cancels a
   singularity does not silently change the equality question.
3. **Context is authority, but only what it states.** Symbol constraints
   (`Positive`, `NonNegative`, `NonZero`, `Negative`), rich assumptions, and
   the function registry are validated up front (`context.validate()`,
   PL-04); a contradictory context returns `Unknown` immediately — it proves
   nothing, not even structural identity.
4. **Independent verification.** `proof_verify.hpp` re-derives a
   certificate's evidence from the *original* query using only a small
   trusted base (structural comparison, the canonicalizer, exact
   re-extraction, exact rational re-evaluation) under the caller-supplied
   context and policy — it never re-runs the decision pipeline. Binding
   guarantees: the method tag must match the evidence kind; an `Equal` claim
   is re-checked for domain soundness under the supplied policy (re-derived
   with the supplied function registry); a domain witness is accepted only
   under `SameDomain`; and an unknown schema/semantics version is `Unsupported`.
   Three outcomes, never merged: `Verified` / `Rejected` / `Unsupported`.

### The pipeline (`equality_check.hpp`, §5)

```
check_equality(a, b, context, options)
 1  context.validate()          → Unknown (diagnostic) if contradictory
 2  structurally_equal(a, b)    → Equal(Structural)      [sound under any N]
 3  analyze_domain(a), analyze_domain(b)
    SameDomain: find_domain_witness both directions
                                       → NotEqual(DomainWitness)
 4  CT-03 gate: context.arithmetic != Exact
                                       → Unknown (diagnostic)
 5  canonicalize(a) vs canonicalize(b)
    structural match:
      CommonDomain  → Equal(Canonical) + carried conditions (guards not
                                       discharged by the context)
      SameDomain    → Equal(Canonical) iff proven domain equivalence
                                       (same key, or every guard discharged)
    structural mismatch:
                                       → fall through (a mismatch is NOT a
                                         disproof — the theory is incomplete)
 6  try_polynomial_tier
      a-b polynomial?  equal coefficient maps → Equal(Polynomial)
                       distinct maps → value witness → NotEqual
      else (a side non-polynomial) → try_rational_tier
 7  try_rational_tier
      extract (num, den) pairs; zero cross product
                       → Equal(Rational) [+ conditions under CommonDomain]
      else value witness → NotEqual
      else if Rewrite tier enabled and an Apply is present
                       → try_elementary_tier
      else → Unknown (diagnostic names what is missing)
```

Tiers are an **upper bound** (`ProofTier::StructuralOnly / Canonical /
Polynomial / Rational / Rewrite`): capping `max_tier` can turn a provable
case into `Unknown`, never into a wrong answer.

### Domain analysis (`domain.hpp` + parts)

`analyze_domain(e, functions)` walks the original tree and collects
`DomainGuard`s — the conditions under which the expression is defined
(`log(x)` needs `x > 0`; `1/x` needs `x ≠ 0`; unregistered function calls
make the domain *unresolved*). The result is a `DomainInfo`: a `key`
(summarizing the guard set, for the "identical domains" shortcut), the guard
list, `empty_domain`, and `unresolved` (+ reason).

Guard discharge (`equality_detail.hpp`): a guard is **discharged** when it is
a context-free fact (`guard_trivially_true` — even powers ≥ 0, `sqrt`/`abs`
≥ 0, `exp` > 0) or **implied by the context** (literal match against symbol
constraints or rich assumptions). Discharged guards neither block `Equal`
nor appear in `conditions`. Undischarged guards are carried as explicit
`DomainGuard` conditions under `CommonDomain`.

Witness searches:

- **Domain witness** (`domain_witness.hpp`): bounded rational grid search for
  a valuation inside the context universe (`make_universe_filter`) where
  exactly one side is defined.
- **Polynomial witness** (`polynomial_witness.hpp`): for distinct coefficient
  maps, a bounded grid search for a context-admissible valuation where the
  polynomial evaluates nonzero; a missing symbol is unrestricted (completed
  to 0/1/−1), and every candidate is re-verified by exact evaluation.
- **Rational grid witness** (`rational_witness.hpp`): the same search for
  the rational cross product `p_a·q_b − p_b·q_a`; shared with the elementary
  tier for its `NotEqual` verdicts.

If a search exhausts its grid without a witness, the answer degrades to
`Unknown` with a diagnostic — a failed search is never read as evidence.

### Phase 5 — elementary tier (`elementary.hpp` + parts)

Handles function identities the polynomial/rational tiers cannot reach:
`sqrt(x)² == x` (under `x ≥ 0`), `abs(x) == x` (under `x ≥ 0`),
`log(a) + log(b) == log(a·b)` (under `a > 0, b > 0`), …

- **Sign provers** (`elementary_sign.hpp`): `sign_of(e, ctx, depth ≤ 8)`
  computes the *provable* subset of `{-, 0, +}` as a bitmask
  (`NEG = 1, ZERO = 2, POS = 4`). Constants fold exactly; variables read the
  context's constraint regions; arithmetic ops combine child bitmasks.
  Sound and deliberately incomplete — anything unprovable keeps all bits.
  `prove_positive` / `prove_nonnegative` / `prove_nonpositive` are the
  one-bit queries the rules use.
- **Context rules** (`elementary_rules.hpp`): one bottom-up pass where every
  sign-sensitive rewrite fires **only under a proved sign fact**:
  `Pow(sqrt(u),2) → u` (u ≥ 0), `abs(u) → ±u` (u ≥ 0 / u ≤ 0),
  `log(u·v) → log(u)+log(v)` and `sqrt(u·v) → sqrt(u)·sqrt(v)`
  (both factors > 0, binary Mul only), `log(u^k) → k·log(u)` (u > 0,
  integer k ≥ 1), `log(u) − log(v) → log(u/v)` (u, v > 0), the
  perfect-square trinomial `sqrt(u² ± 2uv + v²) → u ± v`,
  `tan(u) → sin(u)/cos(u)`
  (unconditional — the `cos ≠ 0` guard is carried by the original domain).
  Plus the **unconditional trig identity family** (`elementary_trig.hpp`):
  `1 + (sin u/cos u)² → 1/cos u²` (Pythagorean), `a/(1/c) → a·c`,
  `2·sin u·cos u → sin(2u)`, `(a/b)·b^k → a·b^(k-1)`,
  `sin u·cos u → sin(2u)/2`, `tan(u)·cos(u) → sin(u)`,
  `2·tan(u)/(1+tan(u)²) → sin(2u)`, `a/(1+tan(u)²) → a·cos(u)²`, the
  Pythagorean differences and the sum-to-product pair — each strictly shrinks
  the tree, so the fixed point terminates; together they close
  `2·tan(x)/(1+tan(x)²) == sin(2x)` (CommonDomain).
- **Bounded normalizer** (`elementary_normalize`): repeats
  `simplify` + `context_rules_pass` until the canonical sort key is stable or
  the budgets (`max_rewrite_steps`, `max_ast_nodes`) run out.
- **`try_elementary_tier`**: normalizes both sides (as exact trees via
  `to_exact`); structural equality → `Equal(ElementaryIdentity)`; otherwise
  the shared grid witness search may still produce `NotEqual`; else
  `Unknown`. Note the asymmetry that keeps it sound: rules can *prove*
  equality but only a witness can *disprove* it.

### Phase 6 — budgets, evidence, and independent verification

Four additions to the pipeline, each keeping the verdict logic untouched:

- **One shared budget per request** (`resource_budget.hpp`, 6A). A single
  `ResourceBudget` is constructed at the top of `check_equality` and passed
  by reference to every witness search and rewrite. All searches draw the
  same `max_search_states`; all normalizations share
  `max_rewrite_steps`/`max_ast_nodes`. A refused charge is *incompleteness* —
  it stops the search and is noted in the diagnostic, never read as a
  mathematical claim. `max_recursion_depth` is a preflight gate (6E) checked
  before any recursion, so depth blowups degrade to `Unknown(ResourceLimit)`
  rather than overflowing the stack.
- **The evidence recorder** (`proof_recorder.hpp`, 6C, internal). Enabled
  only in `Detailed` mode (off/summary pay nothing). The explanation is
  produced at the decision site (6B); detailed `TraceEvents` capture interned
  printed snapshots of the expressions the pipeline actually touched, bounded
  by `max_trace_events` (truncation marks the trace, never the verdict).
  Trace-mode independence (MT-20): recording never changes the verdict.
- **Certificates + independent checker** (`proof_verify.hpp`, 6D, public). A
  versioned `Certificate` (`kCertificateSchemaVersion`,
  `kMathSemanticsVersion`) captures the evidence for a decisive verdict.
  `verify_certificate` / `verify_result` replay it with the trusted base only
  (structural comparison, the canonicalizer, exact re-extraction, exact
  rational re-evaluation) under the caller-supplied context and policy, and
  never re-runs the pipeline. The three-way `VerifyStatus`
  (`Verified`/`Rejected`/`Unsupported`) is never merged; an
  `ElementaryRewrite` certificate has no checker yet and is honestly
  `Unsupported`, never `Verified`.

## Test architecture

63+ `.cpp` files under `tests/`, wired into two binaries (`algebra_tests`,
`algebra_equality_tests`) and **one ctest entry per section** — the drivers'
`SEC(...)` table is the single source of truth: CMake parses it, keeps the ids whose
`run_*()` body lands in the target, names the entry `<suite>.<tier>.<id>`, and
`<suite>.sections_listed` re-checks that list against `--list` at run time (see
`tools/check_section_registration.cmake`). The heavy tier is a labelled entry that
sets `ALGEBRA_STRESS=1` rather than a second pass over the whole binary. Plus
generated API-gate TUs and two shell/toolchain gates, themselves registered as
`hygiene.*`. Convention: one file per concern, each exposing a
`run_*()` invoked by the driver; checks are labeled with spec IDs (ET/CA, EQ/CT/PL/
RF/RP, S-xx, AC/FA/TR, ROB/VP/AP/DEF, plus the integration families IE/GF and the
decomposition/family matrix PP/HB/HR/HX/RG/IP/ID) so failures map back to the
design docs at the repo root.

The §2.02 acceptance matrix is **data-driven**: `tests/data/formulas_gerais_2_02.tsv`
is the source of truth and `tools/gen_formula_matrix.py` regenerates
`tests/integration_formula_matrix_tests.cpp` from it (the generated file is never
hand-edited). Rows tagged `stress`/`combined` run only under `ALGEBRA_STRESS=1`
(`test::level_enabled()` in `framework.hpp`); outside that they report through
`defer()`, so an expensive case is skipped visibly instead of silently. Details,
measured coverage and the profiling method live in `GENERAL_FORMULAS_INTEGRATION.md`
§6–§11.

```
tests/
├── framework.hpp              test::check, global failure counter
├── expression_framework.hpp   expect_* helpers + TEST_ASSERT (always live)
├── equality_framework.hpp     expect / expect_method / run templates, print_witness
├── expression_{tree,evaluate,simplify,expand,match,derivative,factorial,
│              numeric,solve,canonicalize,systems,collect_factor}_tests.cpp
├── expression_{formula,rewrite,rewrite_rules,trig,trig_nested,eliminate,
│              elementary,factorial}_tests.cpp        (CAS sections: FL/RW/TR/EL/FA)
├── expression_{match_200,match_stress_50,match_ac,match_integration,
│              simplify_100}_tests.cpp                (bulk suites)
├── expression_tests.cpp       driver (runs all sections; main)
├── equality_{structural,canonical,polynomial,domain,rational,policy,budget,
│              explain,trace,certificate,robustness}_tests.cpp
├── equality_adversarial_{ps,ct,cw,cp,bg,ns,mt,rm}_tests.cpp
├── equality_tests.cpp         driver (main)
├── expression_robustness_tests.cpp          ROB-01..08  ceilings, refusals, depth
├── expression_value_preservation_tests.cpp  VP + AP     property gate (numeric oracle)
├── expression_defensive_tests.cpp           DEF-01..08  the classes the audit violated
├── integration_engine_tests.cpp             IE-01..99 + GF (technique hub, §2.02 formulas)
├── integration_formula_matrix_tests.cpp     FG  (GENERATED from data/*.tsv — do not edit)
├── data/formulas_gerais_2_02.tsv           §2.02 case matrix: source of truth (431 rows)
├── product_pairs_tests.cpp                  PP-01..07   structural f = g·h decomposition
├── hyperbolic_inverse_trig_tests.cpp        HB/HR/HX/RG/IP/ID  family-parity matrix
├── api_isolation.allow.txt                  documented parent-first headers for gate B
└── check_ownership.sh                       grep gate for the R2 ownership pattern
```

The gates that are not test binaries:

- **`algebra_api_gate`** (CMake): one TU including every public header, plus one
  isolation TU per top-level public header (87 generated TUs; 5 parent-first
  headers allowlisted with a reason). Catches ODR/name collisions (R1, R7, R15)
  and headers that are not self-contained.
- **`tests/check_ownership.sh`**: rejects `std::move(*p.release())`, raw
  `new`/`delete` of engine objects, and a defaultable `RationalForm` — no
  toolchain needed, so it runs on every push.
- **`clang-tidy`** (CI job `static-analysis`, config `.clang-tidy`): the bugprone
  families the compiler cannot see. A `clang-diagnostic-error` in its output means
  the gate parsed nothing and must be treated as a failure, not as silence (R23).
- **ASan/UBSan** preset (`sanitize`) in CI: lifetime and UB class (it is what
  proved the R2 leak and the R16 depth-ceiling miscalibration).

Regression baselines used during refactors: the expression suite output is a
stable byte-diffed block (its length moves when a section is added) — currently
1784 `  ok:` lines — and the equality suite prints exactly 391.
