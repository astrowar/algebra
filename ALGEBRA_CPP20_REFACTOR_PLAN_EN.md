# `algebra` (C++20) — Foundation Review, Refactoring Plan, and Test Strategy

**Document type:** Engineering design, implementation roadmap, and acceptance criteria  
**Source reviewed:** Project API Reference (`Pasted markdown.md`, approximately 2,078 lines)  
**Scope:** Strengthen **Part I — Basic Algebra** without compromising **Part II — Equality & Proof Engine**.  
**Status:** Architectural proposal, **not** a confirmed source-code bug audit. The assessment is based on API documentation rather than compiled project headers.

> **Status (2026-10-24) — historical design record.** The Part I strengthening this plan proposed is now **implemented** rather than merely proposed: the checked GCD (`GcdStatus`/`polynomial_gcd_checked`), the domain-contract equality engine, the shared resource budgets, the Phase 6A–6E proof tiers (budgets, explanations, traces, certificates, independent verification), and the bottom-up rewrite engine are all in the tree, each with its own living status doc (`TODO_*`) and reference entry in `API.md`. This file is retained as the rationale for *why* the architecture is shaped as it is — not as a live checklist. Where its sketches diverged from what was built (e.g. §6's copyable `Expr` handle vs. the actual move-only `UExpr`), the current `API.md` is authoritative.

> **Guiding principle:** Reject an unsafe transformation rather than return a shorter but mathematically incorrect expression. `Unknown` is a legitimate and necessary proof result.

## 0. Executive summary

The library already exposes parsing, expression trees, integer/rational/real numbers, `simplify`, `expand`, `replace`, `canonicalize`, `match`, `solve`, and `derivative`. Part II adds domain-aware equality checking, exact witnesses, resource budgets, traces, and verifiable certificates. The architectural imbalance is that Part II contains rigorous mathematical infrastructure that is not yet shared by Part I.

**Recommended implementation order:**

1. Freeze the current mathematical contract and establish regression tests.
2. Introduce a safe, shareable expression representation and an ergonomic public C++ API.
3. Centralize domains, assumptions, exact arithmetic, and function semantics.
4. Reuse a common polynomial/rational core across basic algebra and proofs.
5. Separate structural canonicalization, algebraic normalization, and mathematical rewriting.
6. Complete integer-power expansion; incrementally add `collect`, `factor`, and symbolic `solve` results.
7. Migrate the proof engine through adapters while preserving soundness, certificates, and budgets.

**Explicit non-goals for the initial refactor:** general integration, a universal `FullSimplify`, advanced multivariate factorization, Gröbner bases, and e-graphs. Those features depend on the foundations below. E-graphs may later be introduced as an optional candidate-search backend.

### 0.1. Documented behavior versus proposed design

| Area | Documented current API | Proposed direction |
|---|---|---|
| `Expr` | Mutable `unique_ptr` tree; binary `Add`/`Mul` | Copyable value handle; immutable nodes; n-ary associative operators |
| `Rational` | `int64_t`; normalized fractions; cross-product comparison | Checked overflow throughout; optional future arbitrary precision |
| `simplify` | Bottom-up pass with algebraic and function rules | Layered pipeline with explicit domain policy |
| `expand` | Product distribution; no general `(x+y)^n` expansion | Sparse polynomial expansion for nonnegative integer powers |
| `canonicalize` | Flattening, sorting, identities | Shared canonicalization core; audit partial-function domains |
| `match` | Positional structural matching | Retain structural matcher; add conditional rewrite engine |
| Polynomials | Exact `CoefficientMap` inside Part II | Shared internal polynomial/rational engine |
| Domains | Guards from original AST in Part II | Reusable `MathContext` and `DomainInfo` |
| `solve` | `vector<string>` roots | Symbolic roots, explicit statuses, conditions |
| Proofs | `Equal/NotEqual/Unknown`, exact witnesses, certificates | Preserve existing guarantees throughout migration |

### 0.2. Compatibility constraints

- Keep **C++20**, **header-only** delivery, and `namespace algebra` in the public API.
- Place implementation internals under `algebra::detail`.
- Preserve compatibility for `parse`, `simplify`, `check_equality`, `equals`, and `verify_result` where practical.
- Favor exact real algebra with checked `int64_t` initially. Complex numbers and IEEE-754 exceptional values need explicit, separate semantics.
- Never use pretty-printed strings as the sole correctness oracle.
- Version certificate protocols when their mathematical meaning or serialization changes.

---

## 1. Detailed problem statements and solutions

### P01 — Mutable, move-only expression tree (critical / structural)

**Evidence:** The documented `Expr` exposes public `num`, `name`, `op`, `lhs`, `rhs`, and `args`; uses `UExpr` (`std::unique_ptr<Expr>`) and `clone()`; `Add` and `Mul` are binary; `Apply` supports argument vectors.

**Problems:** Repeated subtrees are cloned; clients must use `std::move`; clients can mutate invariants or construct invalid nodes (e.g., `Pow` with no right operand); deep binary chains complicate normalization and matching.

**Solution, in two migrations:**

1. Introduce immutable `detail::Node` and a copyable `Expr` handle, initially backed by `std::shared_ptr<const Node>`. Store associative operators as n-ary nodes with contiguous children. Centralize node construction and validation.
2. Only after benchmarks and tests stabilize, evaluate `NodeId` + arena allocation, hash-consing, cached hashes, and compact child storage. Do not assume shared pointers are always the fastest solution.

```cpp
namespace algebra {
class Expr {
public:
    Expr(const Expr&) noexcept = default;
    Expr(Expr&&) noexcept = default;
    Expr& operator=(const Expr&) noexcept = default;
    Expr& operator=(Expr&&) noexcept = default;

    [[nodiscard]] NodeKind kind() const noexcept;
    [[nodiscard]] std::size_t hash() const noexcept;
    [[nodiscard]] std::string str() const;
private:
    std::shared_ptr<const detail::Node> node_;
    explicit Expr(std::shared_ptr<const detail::Node>);
};
}
```

**Invariants:** Every node is valid and immutable; hash equality is **not** structural equality; sharing never grants mutation rights; no ownership cycles. Provide legacy adapters temporarily instead of maintaining two permanent algebra engines.

### P02 — Domain semantics are not integrated into Part I (critical / correctness)

**Evidence:** Part II extracts `NonZero`, `Positive`, and `NonNegative` guards from the original tree and supports `SameDomain`/`CommonDomain`. Basic `simplify`/`canonicalize` operate separately. Restricting `a-a -> 0` to expressions without division is insufficient: partial functions such as `log` and `sqrt` also matter.

| Original | Tempting rewrite | Condition that must survive |
|---|---|---|
| `x/x` | `1` | `x != 0` |
| `(x^2-1)/(x-1)` | `x+1` | `x != 1` |
| `log(x)-log(x)` | `0` | `x > 0` over the reals |
| `sqrt(x)-sqrt(x)` | `0` | `x >= 0` |
| `0*(1/x)` | `0` | `x != 0` |
| `0*tan(x)` | `0` | `cos(x) != 0` |

**Solution:** Define one explicit mathematical contract before adding rules:

- `simplify(expr)` is conservative: return an ordinary `Expr` only if value **and domain** are preserved. Otherwise retain the partial expression.
- `transform(expr, context, policy)` may return a candidate together with conditions, or an explicitly restricted expression whose domain is part of its semantics.
- `check_equality` must continue checking guards extracted from the **original** input trees, even after normalization.

```cpp
struct TransformResult {
    Expr value;
    std::vector<Condition> conditions;
    DomainPolicy policy;
    ProofStatus justification;
};
```

**Critical distinction:** Equality on the common domain is not equality of partial functions with the same domain. A rewrite like `2*tan(x)/(1+tan(x)^2) -> sin(2*x)` needs `cos(x) != 0` retained when appropriate.

### P03 — Canonicalization overlaps with simplification (high)

**Problem:** Flattening, ordering, constant folding, coefficient collection, and function identities can occur in multiple paths, producing divergent normal forms or oscillating rewrites.

**Solution:** Make canonicalization deterministic, terminating, and idempotent. Separate:

1. **Structural normalization:** flatten associative nodes; sort commutative operands using a total order; remove strictly safe neutral elements.
2. **Algebraic normalization:** combine exact coefficients, powers, and polynomial terms using shared representations.
3. **Mathematical rewriting:** domain-checked identities, conditional rules, and candidate selection.

Never perform unrestricted expand/factor cycles inside the canonicalizer. Define the intended behavior for unknown function heads and argument order.

### P04 — Exact arithmetic limited to `int64_t` (critical / correctness)

**Problem:** Rational arithmetic and comparisons may overflow even if their final reduced result fits in 64 bits. Cross multiplication (`a*d` versus `b*c`) is a particularly important case. The documentation describes some overflow checks but does not establish comprehensive coverage.

**Solution:** Check every add/subtract/multiply/divide/negate/comparison path; use GCD-based cross-cancellation where possible; avoid undefined behavior for `INT64_MIN`; return explicit failure or promote to big integers. Future backend: `boost::multiprecision::cpp_int`, optionally with a small-integer fast path. Keep exact rationals distinct from floating approximations. Do not let floating calculations silently certify exact equalities.

### P05 — Parser syntax and mathematical semantics are intertwined (medium/high)

**Problem:** Surface syntax such as binary subtraction, unary negation, implicit multiplication, function application, and precedence is not the same as the ideal internal algebra representation.

**Solution:** Parse to a well-defined syntax tree, then lower to a validated mathematical AST. Preserve source information when useful for diagnostics. Normalize subtraction as addition of a negated term and, where appropriate, division as multiplication by inverse **without discarding domain guards**. Test right-associative powers and unary-minus precedence explicitly.

### P06 — Polynomial logic is not a shared foundation (high / architecture)

**Evidence:** Part II already has exact `CoefficientMap`/monomial machinery, while Part I uses separate term collection and `solve` extracts coefficient vectors.

**Solution:** Move polynomial operations to `algebra::detail::polynomial`, exposing internal conversions and algorithms to both parts. Support sparse multivariate monomials, exact rational coefficients, explicit monomial ordering, addition, multiplication, derivative, degree, and exact division where supported. Make conversion fail clearly for non-polynomial inputs rather than treating `sin(x)` as a polynomial in `x` without an explicit opaque-atom mapping.

```cpp
namespace algebra::detail {
struct Polynomial;
std::optional<Polynomial> to_polynomial(const Expr&, const Symbol&);
Expr from_polynomial(const Polynomial&);
Polynomial add(const Polynomial&, const Polynomial&);
Polynomial multiply(const Polynomial&, const Polynomial&);
}
```

### P07 — `expand` does not expand integer powers (high / basic functionality)

**Problem:** `(x+y)^3` should expand, but documented `expand` only distributes products.

**Solution:** Convert supported expressions to sparse polynomials; implement exponentiation by squaring for nonnegative integer exponents; enforce term/node/operation budgets and overflow checks. Negative and symbolic exponents must not be treated as ordinary polynomial powers.

### P08 — Structural matcher has no unified rewrite layer (high)

**Problem:** Positional matching is useful but does not provide rule ordering, conditions, rewrite strategies, termination control, or associative/commutative matching.

**Solution:** Keep the existing structural matcher stable. Add `RewriteRule`, `RuleSet`, `Bindings`, `RewriteContext`, and bounded top-down/bottom-up/fixed-point strategies. Canonicalization handles common commutative cases first. More general AC matching should be a separate, explicitly bounded feature. Conditional rules must consult the same assumptions/domain engine as proofs.

### P09 — Simplification lacks controlled alternative search (high/medium)

**Problem:** A single bottom-up pass may miss identities requiring an intermediate increase in expression size. Repeated blind rewriting can loop or explode.

**Solution:** Provide deterministic `simplify` first; later add candidate generation with a complexity function, memoization keyed by expression **and assumptions**, and resource limits. Use optional advanced search only after the core is sound. An e-graph backend is a future optimization, not a prerequisite.

### P10 — `solve` returns roots as strings (medium)

**Problem:** String roots cannot be safely substituted, differentiated, compared, or verified symbolically. A single boolean `solved` cannot distinguish no solution from unsupported/unknown cases.

**Solution:** Introduce `SolveStatus {Finite, All, None, Partial, Unknown}` and `vector<Expr>` roots plus conditions. Retain a legacy formatting adapter. Verify every returned root against the original equation and its domain.

### P11 — Proofs, simplifier, certificates, and serialization are coupled (critical regression risk)

**Problem:** Changing canonicalization, domain guards, AST structure, or ordering can invalidate assumptions made by the existing equality engine and certificate verifier.

**Solution:** Establish independent proof regression tests **before** migrating internals. Keep the original-input domain guard path, preserve `Equal/NotEqual/Unknown` semantics, validate witnesses exactly, and version certificates if their meaning changes. Never convert `Unknown` into `Equal` because a heuristic produced a plausible candidate.

### P12 — Public API is harder to use than necessary (medium)

**Problem:** Exposing `unique_ptr` and move ownership in ordinary algebra expressions burdens clients.

**Solution:** Expose a small copyable `Expr` value type with operator overloads, `symbol`, `parse`, `simplify`, `expand`, `factor`, `collect`, `derivative`, and `solve`. Keep advanced contexts and proof options opt-in. Maintain adapters during migration.

---

## 2. Mandatory mathematical contracts

**C1 — Universe and interpretation.** Define the default mathematical universe (initially exact real arithmetic), behavior of partial functions, and semantics of approximate numbers. Complex-domain extensions must be explicit.

**C2 — Equality of partially defined expressions.** Distinguish `SameDomain` (equal values and equal domains) from `CommonDomain` (equal where both are defined). State how empty common domains are handled; do not accept vacuous results as unconditional equality without an explicit contract.

**C3 — Transformations.** Every transformation must be sound under its declared policy, and any required guards must be preserved or reported. Unsupported conditions yield `Unknown` or no rewrite.

**C4 — Canonicalization.** Canonicalization is deterministic, idempotent, terminating, and structurally valid. Hashes accelerate lookup but never replace equality checks.

**C5 — Exactness.** Integer/rational operations must not silently overflow; approximate calculations cannot establish exact symbolic identities.

**C6 — Proof soundness.** A result of `Equal` requires valid justification; `NotEqual` requires a valid counterexample or other sound refutation; `Unknown` is preferable to an unsound claim. Certificate verification must not trust an unverified producer.

---

## 3. Target architecture

```text
                         PUBLIC API
                      algebra/algebra.hpp
                              |
                    IMMUTABLE EXPRESSION CORE
                    Expr / Node / Symbol / Numeric
                              |
                    MATHEMATICAL SEMANTICS
                    Domains / Conditions / Context
                              |
                  +-----------+------------+
                  |                        |
            ALGEBRAIC CORE             REWRITE CORE
         Sparse Polynomial /          Pattern / Rules /
           Rational Function          Guards / Strategies
                  |                        |
                  +-----------+------------+
                              |
                      TRANSFORMATIONS
                Canonicalize / Simplify / Expand /
                Collect / Factor / Solve / Derivative
                              |
                     EQUALITY & PROOFS
                Exact Witnesses / Certificates /
                 Verification / Resource Budgets
```

The dependency direction is intentional: proof code depends on shared mathematical primitives, not the reverse. The public header remains lightweight; implementation details stay private and header-only compatible.

---

## 4. Incremental implementation plan and stage tests

**Test classifications:** `BASELINE` works against the documented API; `TARGET` describes a future contract and may not compile yet; `PROPERTY` is generated/property-based; `SAFETY` permits `Unknown`/`Unsupported`/`ResourceLimit`, but never an incorrect definitive result.

**Independent oracles:** normalized structural comparison, existing `check_equality`/`verify_result` under the appropriate domain policy, exact rational evaluations at valid points, AST invariants, and sanitizer checks. Printed strings are diagnostics, not the only oracle.

### Stage 0 — Baseline freeze and instrumentation

**Goal:** Capture current behavior before changing implementation.

**Deliverables:** Baseline branch/tag; `baseline_part1.cpp`, `baseline_part2.cpp`; CTest; ASan/UBSan; benchmark timing and memory records without arbitrary performance thresholds.

| ID | Test | Expected behavior |
|---|---|---|
| E0-01 | Parse `-x^2` | `Neg(Pow(x,2))` |
| E0-02 | Parse `x^y^z` | Right-associative `Pow(x,Pow(y,z))` |
| E0-03 | Parse `x(y+1)` | Implicit multiplication, not function application |
| E0-04 | Parse `f(x,y)` | Function application with ordered arguments |
| E0-05 | Normalize `Rational(2,4)` | Exact `1/2` |
| E0-06 | Simplify `2+x+x+x*x` | Equivalent to `x^2+2*x+2` |
| E0-07 | Expand `(x+1)*(x+2)` | `x^2+3*x+2` |
| E0-08 | Differentiate `x^3+2*x` | `3*x^2+2` |
| E0-09 | Solve `x^2-5*x+6=0` | Verify roots 2 and 3 |
| E0-10 | Prove `(x+1)^2 = x^2+2*x+1` | `Equal` with verified certificate |
| E0-11 | Compare `x/x` and `1` under `SameDomain` | `NotEqual` with verified witness or `Unknown`, never unconditional `Equal` |
| E0-12 | Compare `x+1` to itself | `Equal` with valid certificate |

**Exit gate:** Baseline tests pass or existing failures are explicitly recorded as issues; no silent expectation changes.

### Stage 1 — Expression core, immutability, and simple API

**Goal:** Replace the representation without changing the mathematics.

| ID | TARGET / PROPERTY test | Expected behavior |
|---|---|---|
| E1-01 | Share `a=x+1` in `b=a*a`, `c=a*a`; destroy `a` | `b`, `c` remain valid; no use-after-free |
| E1-02 | `Expr b=a` | Constant-time handle copy; no subtree cloning |
| E1-03 | Construct `x+y+z+w` | One normalized n-ary `Add` |
| E1-04 | Construct `x*y*z` | One normalized n-ary `Mul` |
| E1-05 | Construct `x+y`, `y+x` | Same canonical structure in exact real context |
| E1-06 | Compare `f(x,y)` and `f(y,x)` | Structurally distinct |
| E1-07 | Force hash collision | Different expressions never become equal solely by hash |
| E1-08 | Concurrent copies and reads | No races (TSan where available) |
| E1-09 | Deep expression near resource limit | Controlled failure, no unhandled stack overflow |
| E1-10 | Compare legacy/new fixed corpus | Same mathematical results and domain policies |

**Exit gate:** Both parts compile through adapters; proof results unchanged; clean sanitizers.

### Stage 2 — Numeric core and exactness

**Goal:** Prevent arithmetic corruption and undefined behavior.

| ID | Test | Expected behavior |
|---|---|---|
| E2-01 | Normalize `2/4` | `1/2` |
| E2-02 | Normalize `-2/-4` | `1/2` |
| E2-03 | Normalize `2/-4` | `-1/2` |
| E2-04 | Construct `0/0` | Explicit error/undefined result |
| E2-05 | Add fractions with large common factors | Correct reduced exact result |
| E2-06 | Multiply fractions allowing cross-cancellation | Correct exact result without intermediate overflow |
| E2-07 | Cross-product comparison near `INT64_MAX` | Correct result or explicit overflow handling |
| E2-08 | Negate `INT64_MIN` | No undefined behavior |
| E2-09 | Divide by zero | Explicit failure/undefined status |
| E2-10 | Exact integer versus approximate real | No accidental promotion in proof paths |
| E2-11 | Random rational arithmetic vs big-int oracle | Exact agreement for supported operations |
| E2-12 | Compile/run with UBSan | No signed-overflow UB |

**Exit gate:** All exact paths are overflow-safe; errors are explicit and tested.

### Stage 3 — Mathematical semantics, domains, and assumptions

**Goal:** Make domain-aware transformations a shared foundation.

| ID | Test | Expected behavior |
|---|---|---|
| E3-01 | `x/x` | Preserve `x!=0` |
| E3-02 | `(x^2-1)/(x-1)` | Preserve `x!=1` |
| E3-03 | `log(x)-log(x)` | Preserve `x>0` in real context |
| E3-04 | `sqrt(x)-sqrt(x)` | Preserve `x>=0` |
| E3-05 | `0*(1/x)` | Preserve `x!=0` |
| E3-06 | `0*tan(x)` | Preserve `cos(x)!=0` |
| E3-07 | `sqrt(x^2)` with real `x` | May yield `abs(x)` under documented semantics |
| E3-08 | `sqrt(x^2)` with `x>=0` | May yield `x` |
| E3-09 | `sqrt(x^2)` with `x<0` | May yield `-x` |
| E3-10 | `log(exp(x))` for real `x` | Simplifies to `x` under the chosen real semantics |
| E3-11 | `SameDomain` vs `CommonDomain` on `x/x` and `1` | Different, correctly interpreted policies |
| E3-12 | Contradictory assumptions | Explicit inconsistency or `Unknown`, never arbitrary proof |
| E3-13 | Unsupported function domain | Conservative result, no invented guard |
| E3-14 | Guard propagation through nested expressions | All original constraints retained |
| E3-15 | Generated partial-function expressions | Domain-aware soundness checks |

**Exit gate:** No domain-losing simplification is accepted as unconditional `SameDomain` equality.

### Stage 4 — Structural canonicalization and algebraic normalization

**Goal:** Produce stable, predictable normal forms.

| ID | Test | Expected behavior |
|---|---|---|
| E4-01 | `x+y` vs `y+x` | Same canonical structure |
| E4-02 | `(x+y)+z` vs `x+(y+z)` | Same n-ary `Add` |
| E4-03 | `(x*y)*z` vs `x*(y*z)` | Same n-ary `Mul` |
| E4-04 | `x+0` | `x`, when domain-safe |
| E4-05 | `x*1` | `x`, when domain-safe |
| E4-06 | `2*x+3*x` | `5*x` |
| E4-07 | `x*y+y*x` | `2*x*y` |
| E4-08 | `x^2*x^3` | `x^5` under valid assumptions |
| E4-09 | `f(x,y)` vs `f(y,x)` | Preserve argument order |
| E4-10 | `canonicalize(canonicalize(e))` | Structurally identical to `canonicalize(e)` |
| E4-11 | Generated permutation of sum/product operands | Canonical structure independent of ordering |
| E4-12 | Partial functions inside `0*e` or `e-e` | Domain conditions not lost |

**Exit gate:** Deterministic, idempotent, terminating normalization with documented domains.

### Stage 5 — Unified polynomial and rational core

**Goal:** Eliminate duplicate polynomial machinery and expose reusable internal algorithms.

| ID | Test | Expected behavior |
|---|---|---|
| E5-01 | Convert `3*x^2+2*x+1` | Correct sparse coefficient map |
| E5-02 | Convert `x*y+y*x` | One monomial with coefficient 2 |
| E5-03 | Convert a constant | Degree and coefficients correct |
| E5-04 | Convert `sin(x)` as polynomial in `x` | Explicit unsupported result without atom mapping |
| E5-05 | Polynomial addition | Coefficients combine exactly |
| E5-06 | Polynomial multiplication | Exact expected coefficients |
| E5-07 | Polynomial derivative | Matches symbolic derivative |
| E5-08 | Zero polynomial | Well-defined zero/degree behavior |
| E5-09 | Polynomial-to-AST round trip | Algebraic equality preserved |
| E5-10 | Rational-function normalization | Exact numerator/denominator handling |
| E5-11 | Polynomial extraction near numeric limits | Safe failure or exact result |
| E5-12 | Part II polynomial proof corpus | Same verified results as baseline |

**Exit gate:** Both parts use the same internal representation without proof regressions.

### Stage 6 — Expand, collect, factor, and rational operations

**Goal:** Complete the fundamental algebraic transformation API.

| ID | Test | Expected behavior |
|---|---|---|
| E6-01 | `expand((x+1)^2)` | `x^2+2*x+1` |
| E6-02 | `expand((x+y)^3)` | `x^3+3*x^2*y+3*x*y^2+y^3` |
| E6-03 | `expand((x+y+z)^2)` | All six expected monomials |
| E6-04 | `expand((x+1)^0)` | `1`, subject to power/domain contract |
| E6-05 | `expand((x+1)^1)` | `x+1` |
| E6-06 | `expand((x+1)^(-1))` | No invalid polynomial expansion |
| E6-07 | `collect(x*y+x*z,x)` | Correct collection of common `x` |
| E6-08 | `factor(x^2-1)` | `(x-1)*(x+1)` or equivalent supported factorization |
| E6-09 | `factor` on unsupported polynomial | Explicit unchanged/unsupported result |
| E6-10 | `cancel((x^2-1)/(x-1))` | Retains `x!=1` condition |
| E6-11 | Large expansion under budget | Resource limit without corrupting AST |
| E6-12 | `expand(factor(p))` on supported polynomials | Exactly equivalent to original `p` |

**Exit gate:** Supported transformations pass exact algebra and domain checks, with bounded resource usage.

### Stage 7 — Pattern matching and rewrite engine

**Goal:** Make rewrite rules composable, conditional, and bounded.

| ID | Test | Expected behavior |
|---|---|---|
| E7-01 | Match `f(a,a)` against `f(x,x)` | Consistent binding of repeated metavariable |
| E7-02 | Match `f(a,b)` against `f(x,x)` for distinct `a,b` | No match |
| E7-03 | Match positional `f(a,b)` and `f(b,a)` | No accidental commutative matching |
| E7-04 | Match `x+0` and `0+x` after canonicalization | Same applicable rule |
| E7-05 | Rewrite `a+a -> 2*a` | Correct substitution |
| E7-06 | Conditional `sqrt(x^2) -> x` with `x>=0` | Allowed |
| E7-07 | Same rule without assumptions | Rejected or conditional result |
| E7-08 | Rewrite a nested subexpression | Correct parent reconstruction |
| E7-09 | Rules `a<->b` | Bounded execution; no infinite loop |
| E7-10 | Exceed rule budget | Explicit resource-limit result |
| E7-11 | Generated binding/substitution cases | No variable capture or malformed AST |

**Exit gate:** Rule application is sound, deterministic under its strategy, and bounded.

### Stage 8 — Deterministic simplification and optional search

**Goal:** Improve simplification without introducing nontermination or unsound equivalences.

| ID | Test | Expected behavior |
|---|---|---|
| E8-01 | `sin(x)^2+cos(x)^2` | `1` |
| E8-02 | `2*sin(x)*cos(x)` | `sin(2*x)` if trig rules enabled |
| E8-03 | `2*tan(x)/(1+tan(x)^2)` | `sin(2*x)` as a domain-qualified candidate |
| E8-04 | `tan(x)` alone | Avoid gratuitous expansion to `sin(x)/cos(x)` |
| E8-05 | `simplify(simplify(e))` | Stable result and domain contract |
| E8-06 | Equivalent candidates with different AST sizes | Select according to documented cost |
| E8-07 | Candidate temporarily grows before shrinking | Search can find shorter valid final form |
| E8-08 | Cache with different assumptions | No cross-context contamination |
| E8-09 | Reversible rules | No unbounded oscillation |
| E8-10 | Search resource exhaustion | Preserve sound baseline expression |

**Exit gate:** Every selected candidate is justified under its declared domain policy; cost is not treated as proof.

### Stage 9 — Solve, derivatives, and symbolic results

**Goal:** Return mathematical objects, not presentation strings.

| ID | Test | Expected behavior |
|---|---|---|
| E9-01 | Solve `x^2-5*x+6=0` | Symbolic roots 2 and 3 |
| E9-02 | Solve `x^2-2=0` | Symbolic `±sqrt(2)` |
| E9-03 | Solve `x+1=0` | Root `-1` |
| E9-04 | Solve `0=0` | `All` |
| E9-05 | Solve `1=0` | `None` |
| E9-06 | Unsupported equation | `Unknown`, not `None` |
| E9-07 | Substitute each returned root | Satisfies original equation on its domain |
| E9-08 | Differentiate `x^3+2*x` | `3*x^2+2` |
| E9-09 | Differentiate `sin(x)` | `cos(x)` |
| E9-10 | Differentiate a product | Product rule verified |
| E9-11 | Legacy root-string adapter | Compatible display without sacrificing symbolic roots |

**Exit gate:** Solver statuses are unambiguous; roots are reusable and validated.

### Stage 10 — Part II migration, certificates, benchmarks, and release

**Goal:** Preserve the soundness of the proof engine while adopting shared internals.

| ID | Test | Expected behavior |
|---|---|---|
| E10-01 | Polynomial identity with certificate | `Equal`, verified |
| E10-02 | Rational identity with guards | Correct policy-dependent result |
| E10-03 | `x/x` vs `1` under `SameDomain` | Never unconditional `Equal` |
| E10-04 | `x/x` vs `1` under `CommonDomain` | Correct domain-aware behavior |
| E10-05 | Distinct constants | `NotEqual` with valid witness |
| E10-06 | Unsupported identity | `Unknown` |
| E10-07 | Verify unmodified valid certificate | Accepted |
| E10-08 | Tamper with certificate | Rejected |
| E10-09 | Tamper with witness | Rejected |
| E10-10 | Change assumption set | Revalidation required |
| E10-11 | Change domain policy | Revalidation required |
| E10-12 | Exceed proof resource budget | `ResourceLimit`/`Unknown`, no false proof |
| E10-13 | Serialize and deserialize certificate | Semantics preserved or versioned incompatibility detected |
| E10-14 | Repeat proof deterministically | Stable documented outcome |
| E10-15 | Generated exact polynomial identities | Verified soundly |
| E10-16 | Benchmark against baseline | Time/memory reported, regressions reviewed |
| E10-17 | Sanitizer and public-header compilation matrix | Clean supported build configurations |

**Exit gate:** No regressions in verified proofs, counterexamples, domain policy, certificate checking, or supported public builds.

---

## 5. Test suite organization and execution

### 5.1. Suggested layout

```text
tests/
  baseline/
    baseline_part1.cpp
    baseline_part2.cpp
  core/
    expression_test.cpp
    numeric_test.cpp
    parser_test.cpp
  semantics/
    domain_test.cpp
    assumptions_test.cpp
  algebra/
    canonicalization_test.cpp
    polynomial_test.cpp
    rational_test.cpp
    expand_test.cpp
    factor_collect_test.cpp
  rewrite/
    matching_test.cpp
    rewriting_test.cpp
    simplify_test.cpp
  symbolic/
    solve_test.cpp
    derivative_test.cpp
  proof/
    equality_test.cpp
    certificate_test.cpp
  property/
    generated_ast_test.cpp
    generated_polynomial_test.cpp
  benchmarks/
    baseline_bench.cpp
```

### 5.2. Test layers and independent oracles

- **Unit tests:** AST invariants, numeric operations, parser precedence, rewrite conditions.
- **Integration tests:** parser → canonicalizer → transformation → proof engine.
- **Property tests:** randomized ASTs with controlled depth; normalized idempotence; commutative operand permutations; polynomial round trips; exact evaluation at domain-valid rational points.
- **Differential tests:** compare old and new implementations on a frozen corpus during migration; classify intentional changes explicitly.
- **Safety tests:** ASan, UBSan, TSan where feasible, fuzzing, resource budgets, malformed inputs.
- **Proof tests:** independently verify certificates and witnesses; never use the candidate-generating simplifier as its own sole oracle.

**Important:** Numerical sampling can find counterexamples but does not prove general symbolic equality. Randomized tests complement, rather than replace, exact reasoning.

### 5.3. Property-based test pseudocode

```cpp
for (std::uint64_t seed = 0; seed < seed_count; ++seed) {
    Expr e = generate_valid_expr(seed, /*max_depth=*/6);
    Expr once = canonicalize(e);
    Expr twice = canonicalize(once);
    REQUIRE(structurally_equal(once, twice));
    REQUIRE(validate_ast(once));
}
```

Use reproducible seeds, bounded depth/size, and shrinking of failing inputs. Generate partial functions with valid and invalid sample points deliberately; do not discard all domain-edge cases.

### 5.4. Assertions and result policies

For transformations, assert the result's **structure or exact equivalence**, domain guards, and status. For proofs, assert the expected tri-state result and certificate verification when applicable. For unsupported inputs, assert a safe explicit result rather than assuming success. Avoid checking only `to_string()` output, except in dedicated formatting tests.

### 5.5. Build and CI matrix

| Configuration | Purpose |
|---|---|
| GCC, C++20, Debug | Main development correctness |
| Clang, C++20, Debug | Compiler portability |
| GCC/Clang, Release | Optimized build correctness and benchmarks |
| ASan + UBSan | Memory and undefined-behavior detection |
| TSan (when supported) | Concurrent immutable expression access |
| CTest | Reproducible staged suites |
| Fuzz/property runners | Parser, AST, arithmetic, and rewrite robustness |

Example:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The exact CMake options may need adaptation to the actual repository.

---

## 6. Proposed public API (historical target contract)

> As of 2026-10-24 this is a *historical* target, not the live signature: the built
> public API uses a move-only `UExpr` (not the copyable `Expr` handle sketched here) and
> `simplify` (not a `simplify_checked` wrapper). See `API.md` for what actually ships.

```cpp
#include <algebra/algebra.hpp>
using namespace algebra;

int main() {
    Expr x = symbol("x");
    Expr y = symbol("y");
    Expr f = (x + 1) * (x + 2);

    Expr expanded = expand(f);
    Expr reduced  = simplify(expanded);
    Expr grouped  = collect(expanded, x);
    Expr df       = derivative(f, x);

    auto roots = solve(x*x - 2, x);      // Symbolic roots, not strings
    auto proof = check_equality(df, 2*x + 3);
    auto checked = simplify_checked(f); // Conditions/domain policy available
}
```

`Expr` is a small, copyable public handle. Advanced assumptions, budgets, proof options, and conditional results are opt-in. `simplify_checked` is proposed rather than documented as existing.

---

## 7. Backward-compatible migration strategy

1. Tag the current baseline and run the existing API tests.
2. Introduce new internal node types behind a compatibility layer.
3. Add value-style `Expr` operations while preserving legacy wrappers.
4. Move domain/assumption primitives into a shared internal module.
5. Extract Part II polynomial/rational code into a shared module without changing algorithms initially.
6. Switch basic algebra to the shared primitives, one operation at a time.
7. Add the rewrite engine and staged simplification pipeline.
8. Update `solve` with symbolic results while keeping a display adapter.
9. Migrate proofs and certificate serialization only after differential regression tests are green.
10. Remove obsolete adapters only at a documented compatibility boundary.

**Suggested PR order:** baseline tests → immutable nodes → exact numeric safety → shared domain semantics → canonicalization → polynomial extraction → expansion/collect/factor → rewrite rules → simplification search → symbolic solve → proof migration and release.

Each PR should include its corresponding stage tests and run all previously accepted stages.

---

## 8. Continuous system-health requirements

- All previous stages remain green after every change.
- No silent overflow, undefined behavior, invalid AST, or use-after-free.
- No rule silently drops original-domain restrictions.
- `Equal`, `NotEqual`, and `Unknown` remain semantically distinct.
- Certificates and exact counterexamples remain independently verifiable.
- Canonicalization is idempotent and deterministic.
- Unsupported operations return explicit status or preserve the original expression.
- Rewrite/search/proof budgets prevent unbounded work.
- Public headers compile standalone in supported C++20 toolchains.
- Benchmarks record time, peak memory, expression-node count, and proof outcomes; performance improvements must not trade away correctness.

---

## 9. Risks, trade-offs, and decisions to settle

1. **Domain policy:** Should plain `simplify` be strictly `SameDomain`, or should it return domain-qualified results by default? Recommend conservative plain `Expr` plus explicit checked API.
2. **Memory representation:** `shared_ptr<const Node>` is easy to migrate to; arenas and interning require measurements and careful lifetime handling.
3. **Exact numeric backend:** Checked `int64_t` is simpler; arbitrary precision improves coverage but increases implementation complexity.
4. **Canonical form:** Decide the total ordering and how unknown functions participate; avoid encoding unjustified mathematical identities into structure.
5. **Matching:** Full associative-commutative matching can be expensive; begin with canonicalized structural matching.
6. **Proof independence:** Reusing algebra code reduces duplication but creates correlated-failure risk; retain independent oracles and certificate verification.
7. **Compatibility:** Move-only public expression APIs and string roots may have downstream users; deprecate incrementally.
8. **Advanced search:** E-graphs can discover better representations but can expand dramatically and require a rigorous policy for conditional equalities.

---

## 10. Global definition of done

The refactor is complete when the public C++20 API supports simple expression construction, deterministic canonicalization, exact and domain-safe transformations, shared polynomial/rational algorithms, and symbolic results; the Part II proof engine retains its tri-state semantics and verifiable certificates; all stage gates pass; sanitizer and supported compiler builds are clean; and baseline performance changes are measured and documented.

The acceptance tables above specify **134 staged checks** (12 + 10 + 12 + 15 + 12 + 12 + 12 + 11 + 10 + 11 + 17). These are **test specifications**, not a claim that all tests are already implemented or passing.

## 11. Sources and limitations

- Project-provided `API Reference` (`Pasted markdown.md`), approximately 2,078 lines; Part I — Basic Algebra; Part II — Equality & Proof Engine.
- Prior Portuguese engineering plan: `ALGEBRA_CPP20_REFACTOR_PLAN.md`.
- Wolfram Language documentation discussed in the design review: *Algebraic Manipulation*, *Formula Manipulation*, *Algebraic Calculations*, and *Some Notes on Internal Implementation*.

**Scope limitation:** This is an English adaptation of the proposed refactoring plan grounded in the documented API. Specific runtime bugs, actual performance, and exact compatibility of proposed signatures require inspection and compilation against the repository's source headers.
