# Phase 5 — Elementary Functions, Identities, and Symbolic Differentiation

## 1. Purpose

Extend the existing C++20 `algebra` library with a coherent collection of elementary mathematical functions and their most useful **local identities, domain constraints, evaluations, and derivative rules**.

This phase builds on the existing expression trees, parser, canonicalization, `EqualityContext`, domain guards, polynomial equality, and planned rational-function equality. The existing derivative support for `sin`, `cos`, `exp`, `log`, and `sqrt` should be retained and extended rather than rewritten.

**Out of scope:** unrestricted mathematical theorem proving, automatic derivation of rewrite rules, e-graphs, general symbolic integration, and a complete solver for transcendental equations.

## 2. Design principles

1. **Mathematical semantics first.** Each function has a precisely defined real-domain contract; use a separate context for complex arithmetic if it is ever added.
2. **Separate identities from simplifications.** A known equation does not imply that either rewrite direction is always useful or safe.
3. **Never discard domain restrictions.** Simplifying `x/x` to `1` does not make the original expression defined at `x=0`.
4. **Exact before approximate.** Preserve symbolic constants such as `pi` and `e`; numerical approximation is a different operation.
5. **Conservative equality.** Unsupported transformations should leave an expression unchanged or yield `Unknown`, not an unverified claim.
6. **Avoid rewrite loops and expression blow-up.** Assign each automatic normalization rule a direction and a cost/complexity limit.
7. **Keep differentiation local.** Apply derivative rules recursively, then pass the result to the existing conservative simplifier.
8. **Do not confuse numeric representation with mathematical semantics.** The `Real` (`double`) storage type does not by itself authorize exact reassociation under IEEE 754 policies.

## 3. Functional groups and scope

| Group | Functions | Priority | Notes |
|---|---|---|---|
| Core algebraic | `abs`, `sqrt`, integer/rational `pow` | P0 | `sqrt` already exists; extend safe rules |
| Exponential/logarithmic | `exp`, `log` (natural), optionally `log10`, `log2` | P0 | `log` must have a documented base |
| Trigonometric | `sin`, `cos`, `tan` | P0 | Radian semantics |
| Inverse trigonometric | `asin`, `acos`, `atan` | P1 | Principal branches and restricted ranges |
| Hyperbolic | `sinh`, `cosh`, `tanh` | P1 | Elementary derivatives and identities |
| Rounding / sign | `floor`, `ceil`, `sign` | P2 | Piecewise and nondifferentiable points |
| Additional | `atan2`, `min`, `max` | Later | Multiple arguments / piecewise behavior |

All functions should be representable using the existing `Apply(name, args...)` node, with a function registry declaring name, arity, domain, and supported transformations. A dedicated node type is not required in this phase.

## 4. Constants and evaluation

Support symbolic mathematical constants `pi` and `e` as **distinguished constants**, not ordinary unconstrained variables. They must not accidentally be replaced as free variables. If the current tree supports only `Number` and `Variable` leaves, choose an explicit convention for reserved constant symbols before extending the parser.

Examples of exact symbolic evaluation:

| Input | Expected result | Condition |
|---|---|---|
| `sin(0)` | `0` | Exact |
| `cos(0)` | `1` | Exact |
| `tan(0)` | `0` | Exact |
| `sin(pi/2)` | `1` | `pi` is a mathematical constant |
| `cos(pi)` | `-1` | Exact |
| `exp(0)` | `1` | Exact |
| `log(1)` | `0` | Natural logarithm |
| `log(e)` | `1` | Exact |
| `sqrt(16)` | `4` | Exact |
| `abs(-3)` | `3` | Exact |

Avoid replacing exact results with rounded floating-point values merely because an approximate evaluator is available.

## 5. Domains and ranges (real semantics)

| Function | Real input domain | Range / special note |
|---|---|---|
| `sin(x)`, `cos(x)` | All real `x` | `[-1, 1]` |
| `tan(x)` | `cos(x) != 0` | All real values |
| `exp(x)` | All real `x` | Strictly positive |
| `log(x)` | `x > 0` | All real values |
| `sqrt(x)` | `x >= 0` | Nonnegative principal root |
| `abs(x)` | All real `x` | Nonnegative |
| `asin(x)`, `acos(x)` | `-1 <= x <= 1` | Principal branches |
| `atan(x)` | All real `x` | `(-pi/2, pi/2)` |
| `sinh(x)`, `cosh(x)`, `tanh(x)` | All real `x` | `cosh(x) >= 1` |
| `floor(x)`, `ceil(x)` | All real `x` | Integer-valued |

Function registration should distinguish an **unknown function domain** from a total function. For inverse trig functions, a general predicate mechanism is needed for interval constraints. If that mechanism is not yet present, defer domain-dependent rewrites rather than silently assume an unrestricted domain.

## 6. Safe local simplifications

These rules are candidates for the existing `simplify` / `normalize` infrastructure. Their applicability assumes exact real semantics and retention of original-domain guards when required.

### 6.1 Trigonometric

| Input | Output | Notes |
|---|---|---|
| `sin(-u)` | `-sin(u)` | Odd function |
| `cos(-u)` | `cos(u)` | Even function |
| `tan(-u)` | `-tan(u)` | Domain preserved |
| `sin(0)` | `0` | Exact |
| `cos(0)` | `1` | Exact |
| `tan(0)` | `0` | Exact |
| `sin(u)^2 + cos(u)^2` | `1` | Local identity, matching the **same** argument |
| `2*sin(u)*cos(u)` | `sin(2*u)` | Optional orientation; do not apply back and forth |

The Pythagorean identity should support a recognized algebraic arrangement, e.g. `sin(u)^2 + cos(u)^2 - 1 -> 0`, without requiring a general proof-search engine. Do not treat `sin(u)^2 + cos(v)^2` as `1` unless equality of `u` and `v` has been established.

### 6.2 Exponentials and logarithms

| Input | Output | Conditions |
|---|---|---|
| `exp(0)` | `1` | Always |
| `log(1)` | `0` | Always |
| `log(exp(u))` | `u` | Real `u` |
| `exp(log(u))` | `u` | `u > 0`; original domain must remain |
| `exp(u+v)` | `exp(u)*exp(v)` | Valid over reals; **optional** expansion rule |
| `log(u*v)` | `log(u)+log(v)` | Require `u>0` and `v>0`; not a universal rewrite |
| `log(u^n)` | `n*log(u)` | For real `n`, require `u>0`; handle other cases separately |

In particular, `log(x*y)` and `log(x)+log(y)` have different real domains if both `x` and `y` are negative.

### 6.3 Roots, absolute value, and powers

| Input | Output | Conditions |
|---|---|---|
| `sqrt(u^2)` | `abs(u)` | Real `u` |
| `sqrt(u)^2` | `u` | `u>=0`; keep the input-domain restriction |
| `abs(-u)` | `abs(u)` | Always |
| `abs(abs(u))` | `abs(u)` | Always |
| `abs(u)` | `u` | Proven `u>=0` |
| `abs(u)` | `-u` | Proven `u<=0` |
| `u^0` | `1` | Follow library's explicitly documented `0^0 := 1` convention, if retained |

Do not simplify `sqrt(u*v)` to `sqrt(u)*sqrt(v)` without suitable sign conditions.

## 7. Symbolic derivative rules

Use `D_x[f]` for differentiation with respect to `x`, and let `u = u(x)`.

### 7.1 Core functions

| Expression | Derivative | Conditions |
|---|---|---|
| `sin(u)` | `cos(u)*u'` | All real `u` |
| `cos(u)` | `-sin(u)*u'` | All real `u` |
| `tan(u)` | `u'/cos(u)^2` | `cos(u) != 0` |
| `exp(u)` | `exp(u)*u'` | All real `u` |
| `log(u)` | `u'/u` | `u > 0` |
| `sqrt(u)` | `u'/(2*sqrt(u))` | Valid where `u>0`; boundary requires separate analysis |
| `abs(u)` | `sign(u)*u'` | Where `u != 0` and `u` differentiable |
| `u^n` (constant `n`) | `n*u^(n-1)*u'` | Domain-sensitive for noninteger `n` |

### 7.2 Inverse trigonometric functions

| Expression | Derivative | Conditions |
|---|---|---|
| `asin(u)` | `u'/sqrt(1-u^2)` | `-1<u<1` |
| `acos(u)` | `-u'/sqrt(1-u^2)` | `-1<u<1` |
| `atan(u)` | `u'/(1+u^2)` | Real `u` |

### 7.3 Hyperbolic functions

| Expression | Derivative |
|---|---|
| `sinh(u)` | `cosh(u)*u'` |
| `cosh(u)` | `sinh(u)*u'` |
| `tanh(u)` | `u'/cosh(u)^2` |

`floor` and `ceil` have derivative zero away from integers and are not differentiable at integer arguments in general. Do not globally return zero without recording the exceptional points. Likewise, `abs` requires special attention at its zeros.

## 8. Conceptual algorithm: derivative dispatch

```text
Derivative(expression, variable, context):
    if expression is a Number or a constant symbol:
        return 0
    if expression is a Variable:
        return 1 if names match, otherwise 0
    if expression is an algebraic operator:
        apply existing sum/product/quotient/power rule
    if expression is Apply(function, arguments):
        lookup function in registry
        check supported arity
        if derivative rule exists:
            recursively differentiate argument(s)
            instantiate the derivative rule
            retain derivative-domain conditions
            return conservative_simplify(result)
        otherwise:
            report UnsupportedDerivative (do not invent a formula)
```

Derivative validity is different from expression validity: `sqrt(x)` exists at `x=0`, but its ordinary real derivative does not exist there.

## 9. Conceptual algorithm: safe local rewriting

```text
SimplifyElementary(expr, context, policy):
    simplify children first
    look up indexed local rules for the node's function/operator
    for each rule in deterministic priority order:
        match exact symbolic pattern
        verify side conditions using context + known function properties
        if conditions proven:
            apply one oriented rewrite
            preserve original domain information
            simplify algebraically
            ensure complexity budget is not exceeded
            continue until stable or budget reached
    return expression
```

**Important:** inability to prove a side condition is not proof that it is false. Skip that rewrite. Preserve `Unknown` for equality queries where the rule set is insufficient.

## 10. Equality Engine integration

This phase does **not** require arbitrary `Proof Search`.

Recommended first integration:

1. Canonicalize each expression conservatively.
2. Apply safe local elementary identities to a bounded fixed point.
3. Use the existing structural/canonical/polynomial/rational equality tiers.
4. Optionally simplify the difference `A-B` with the same bounded local rules.
5. Return `Equal` only if a domain-correct identity is established; return `NotEqual` only with a valid counterexample or other sound refutation; otherwise `Unknown`.

Keep a distinct proof-method label (e.g. `ElementaryIdentity`) if the result depended on elementary-function rewrites. Do not mislabel it as polynomial proof.

### Example: local identity without theorem proving

```text
Equal(sin(x)^2, 1-cos(x)^2)
    -> form difference
       sin(x)^2 + cos(x)^2 - 1
    -> apply local Pythagorean identity
       1 - 1
    -> simplify
       0
    -> Equal (under real arithmetic)
```

This is a **targeted local rule**, not a promise that all trig identities can be discovered automatically.

## 11. Acceptance tests — simplification

| ID | Input | Expected result / behavior |
|---|---|---|
| SF-01 | `sin(-x)` | `-sin(x)` |
| SF-02 | `cos(-x)` | `cos(x)` |
| SF-03 | `tan(-x)` | `-tan(x)` |
| SF-04 | `sin(0)+cos(0)` | `1` |
| SF-05 | `sin(x)^2+cos(x)^2` | `1` |
| SF-06 | `sin(x)^2+cos(y)^2` | Must **not** automatically yield `1` |
| SF-07 | `log(exp(x))` | `x` over reals |
| SF-08 | `exp(log(x))` | `x`, preserving `x>0` |
| SF-09 | `sqrt(x^2)` | `abs(x)` over reals |
| SF-10 | `sqrt(x^2)` with `x>=0` | `x` |
| SF-11 | `abs(-x)` | `abs(x)` |
| SF-12 | `log(x*y)` | Must not automatically become `log(x)+log(y)` without sign assumptions |
| SF-13 | `sqrt(x*y)` | Must not automatically become `sqrt(x)*sqrt(y)` without assumptions |
| SF-14 | `sin(pi/2)` | `1` if symbolic `pi` implemented |
| SF-15 | `exp(0)*log(e)` | `1` if symbolic `e` implemented |

## 12. Acceptance tests — derivatives

| ID | Expression | Variable | Expected derivative |
|---|---|---|---|
| DF-01 | `sin(x)` | `x` | `cos(x)` |
| DF-02 | `cos(x)` | `x` | `-sin(x)` |
| DF-03 | `tan(x)` | `x` | `1/cos(x)^2` |
| DF-04 | `sin(x^2)` | `x` | `2*x*cos(x^2)` |
| DF-05 | `exp(3*x)` | `x` | `3*exp(3*x)` |
| DF-06 | `log(x^2+1)` | `x` | `2*x/(x^2+1)` |
| DF-07 | `sqrt(x)` | `x` | `1/(2*sqrt(x))`, valid for `x>0` |
| DF-08 | `asin(x)` | `x` | `1/sqrt(1-x^2)`, for `-1<x<1` |
| DF-09 | `acos(x)` | `x` | `-1/sqrt(1-x^2)`, for `-1<x<1` |
| DF-10 | `atan(x)` | `x` | `1/(1+x^2)` |
| DF-11 | `sinh(x^2)` | `x` | `2*x*cosh(x^2)` |
| DF-12 | `cosh(x)` | `x` | `sinh(x)` |
| DF-13 | `tanh(x)` | `x` | `1/cosh(x)^2` |
| DF-14 | `abs(x)` | `x` | `sign(x)` for `x!=0`; undefined at `x=0` |
| DF-15 | `sin(y)` | `x` | `0`, assuming `y` independent of `x` |

For derivative tests, compare expressions by a sound equivalence mechanism or by a documented canonical form; do not require a particular formatting choice. Supplement with finite-difference checks on valid interior points as a **test oracle**, not as an algebraic proof.

## 13. Acceptance tests — equality and domains

| ID | A | B | Context / policy | Expected |
|---|---|---|---|---|
| EF-01 | `sin(x)^2` | `1-cos(x)^2` | Real | `Equal` once Pythagorean rule enabled |
| EF-02 | `sin(-x)` | `-sin(x)` | Real | `Equal` |
| EF-03 | `cos(-x)` | `cos(x)` | Real | `Equal` |
| EF-04 | `exp(log(x))` | `x` | SameDomain, no assumption | `NotEqual` if a certified domain witness is found; otherwise `Unknown` |
| EF-05 | `exp(log(x))` | `x` | `x>0`, SameDomain | `Equal` |
| EF-06 | `log(x*y)` | `log(x)+log(y)` | `x>0, y>0` | `Equal` if log-product rule enabled |
| EF-07 | `log(x*y)` | `log(x)+log(y)` | SameDomain, unrestricted real | `NotEqual` via e.g. `x=y=-1` domain witness |
| EF-08 | `sqrt(x^2)` | `x` | Unrestricted real | `NotEqual` (e.g. `x=-1`) |
| EF-09 | `sqrt(x^2)` | `x` | `x>=0` | `Equal` |
| EF-10 | `tan(x)` | `sin(x)/cos(x)` | Real, SameDomain | `Equal` if both domains are shown equal |
| EF-11 | `sin(x)^2` | `1-cos(y)^2` | Unrelated `x,y` | Do not conclude `Equal` |
| EF-12 | `log(x)` | `log(x)` | Structural identity | `Equal`, while preserving definedness conditions |

For `CommonDomain`, specify whether an **empty common domain** is treated as vacuous equality or as an undetermined/invalid query. Document the decision before enabling conditional rewrites.

## 14. Development sequence

### Milestone A — Registry and semantics

- Enumerate supported functions, arities, and real-domain predicates.
- Reserve `pi` and `e` with unambiguous symbolic-constant semantics.
- Ensure unknown functions remain uninterpreted unless registered.
- Add tests for parser, printer, and exact special values.

### Milestone B — Conservative elementary simplification

- Implement odd/even rules, zero/one special values, and safe `abs`/`sqrt`/`exp`/`log` compositions.
- Add Pythagorean identity as an explicitly scoped local rule.
- Preserve domains during transformations; verify idempotence and termination.

### Milestone C — Complete standard derivative table

- Extend existing derivative dispatch to `tan`, inverse trigonometric and hyperbolic functions, and `abs` where valid.
- Track conditions under which a derivative expression represents the derivative.
- Test chain-rule compositions and nondifferentiability boundaries.

### Milestone D — Equality integration

- Introduce a bounded `ElementaryIdentity` proof tier (or controlled subpass).
- Ensure domain policies and proof methods are respected.
- Add sound equalities, counterexamples, and `Unknown` cases.

## 15. Definition of done

This phase is complete when:

- Every supported function has a documented domain and arity.
- Its applicable local simplifications are mathematically sound under the active context.
- Derivative rules are correct on explicitly stated regions of differentiability.
- Original-domain guards survive rewrites, including cancellation/composition.
- Tests demonstrate exact elementary constants and common identities without numerical guessing.
- Existing structural/canonical/polynomial/rational tests continue to pass.
- Unsupported or ambiguous cases degrade to `Unknown` or an explicit unsupported-operation result.
- No general theorem prover or e-graph is required for successful completion.
