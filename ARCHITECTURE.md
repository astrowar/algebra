# Architecture

Internal overview of the symbolic algebra library. The README documents the
public API; this file documents how the pieces fit together and the invariants
they maintain.

## Two layers, one arithmetic rule

The library has two layers with a strict rule at the boundary:

- **Manipulation layer** — works on `Expr` trees with `NumValue` leaves
  (mixing `Int`, `Rational`, `Real` in one tree): parse, simplify, expand,
  replace, canonicalize, match, derivative, solve. Pure tree rewriting; no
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

## Module map (dependency direction)

```
L0  numeric
L1  expr (core / eval / print)
L2  parser ─ matching ─ rewrite_common ─ canonicalize
    domain ─ polynomial ─ rational ─ solve
L3  simplify ─ expand ─ replace        (manipulation umbrella)
L4  elementary (sign → rules → tier)   [depends on simplify, canonicalize, domain]
L5  equality (types → detail → poly/rational/elementary tiers → check)
    resource_budget (shared per-request budget, 6A) + proof_recorder (6C)
    feed the witness searches and tiers
L6  proof_verify (independent certificate checker — 6D)
```

Arrows point "depends on". L5 is the only consumer of L4's tier; user code
includes umbrellas (`<algebra/equality.hpp>`, `<algebra/domain.hpp>`,
`<algebra/polynomial.hpp>`, `<algebra/rational.hpp>`, `<algebra/solve.hpp>`,
`<algebra/elementary.hpp>`, `<algebra/expr.hpp>`, `<algebra/parser.hpp>`,
`<algebra/manipulation.hpp>`, `<algebra/canonicalize.hpp>`,
`<algebra/matching.hpp>`, `<algebra/derivative.hpp>`).

## Header organization conventions

- **One concern per header, ≤ 200 lines.** Oversized headers are split into
  an umbrella (core definitions) + part headers (bodies).
- **Umbrella + bottom include:** the umbrella defines its core, then
  `#include`s the part headers at the bottom (after the namespace close where
  possible). Parts include their dependencies one-directionally.
- `#pragma once` throughout; include cycles are safe but avoided.
- **CMake never lists headers** — the library target is header-only
  (`target_include_directories` only), so adding/renaming headers needs zero
  build changes.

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
7. `Sub → Add(a, Neg(b))`, then `Add`: flatten, combine like terms by
   canonical key (`term_key`, sorted `"x:1|y:2"`), sort by total degree
   descending, then the Pythagorean fold `sin(u)² + cos(u)² → 1`.

Like-term combining (`simplify_combine.hpp`) groups a flattened Add-tree by
monomial key and sums coefficients exactly.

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
formula, quadratic formula (exact `sqrt` check for `int`/`Rational`), and
rational-root theorem + synthetic division for higher degree. Exact `Rational`
roots; `if constexpr` branches give `Real` the floating-point path.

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
  rewrite fires **only under a proved sign fact**:
  `Pow(sqrt(u),2) → u` (u ≥ 0), `abs(u) → ±u` (u ≥ 0 / u ≤ 0),
  `log(u·v) → log(u)+log(v)` and `sqrt(u·v) → sqrt(u)·sqrt(v)`
  (both factors > 0, binary Mul only), `tan(u) → sin(u)/cos(u)`
  (unconditional — the `cos ≠ 0` guard is carried by the original domain).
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

```
tests/
├── framework.hpp              test::check, global failure counter
├── expression_framework.hpp   9 expect_* helpers (parse+compare, evaluate…)
├── equality_framework.hpp     expect / expect_method / run templates,
│                              print_witness
├── expression_{tree,evaluate,simplify,expand,match,derivative,factorial,
│              numeric,solve,canonicalize}_tests.cpp   (10 section files)
├── expression_tests.cpp       driver (runs all sections; main)
├── equality_{structural,canonical,polynomial,domain,rational,policy,budget,
│              explain,trace,certificate,robustness}_tests.cpp   (11 section files)
├── equality_adversarial_{ps,ct,cw,cp,bg,ns,mt,rm}_tests.cpp     (8 adversarial
│                              files; shared harness equality_adversarial.hpp)
└── equality_tests.cpp         driver (main)
```

Convention: one file per concern, each exposing a `run_*()` invoked by the
driver; checks are labeled with spec IDs (ET/CA, EQ/CT/PL/RF/RP) so failures
map back to the design docs at the repo root. Regression baselines used
during refactors: the expression suite output is a stable 218-line block
(byte-diffed), the equality suite prints exactly 378 `  ok:` lines.
