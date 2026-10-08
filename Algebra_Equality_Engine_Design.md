# Equality Engine for a Symbolic Algebra Library

**Design and implementation guide — C++20 symbolic algebra**  
**Status:** Proposed architecture and pseudocode; not a production implementation.

## 1. Purpose and scope

An equality engine answers whether two expressions represent the same mathematical object **under a specified interpretation and assumptions**. This is distinct from comparing expression-tree shapes or merely arranging operands in a canonical order.

The existing library already exposes an `Expr<N>` move-only tree, `structurally_equal`, `simplify`, `expand`, `normalize`, `replace`, and strict structural `match`. The proposed design **reuses** these components and introduces equality as a separate service. It does not require replacing the existing parser, matcher, or simplifier.

**Primary goals:**

1. Fast structural equality for identical trees.
2. Deterministic canonical equality for a deliberately limited set of transformations.
3. Exact polynomial and rational-function equivalence where supported.
4. Carefully scoped mathematical rewrite rules (e.g., trig identities).
5. Sound reporting of `Equal`, `NotEqual`, or `Unknown`, with domain conditions and evidence.
6. Predictable work limits to avoid runaway transformations.

**Non-goal:** A complete, universally deciding algorithm for arbitrary symbolic identities. Such a general procedure is not available for the full class of expressions involving unrestricted elementary functions.

## 2. Define the meaning of equality first

Three different questions must not be conflated:

- **Structural equality:** Are the AST nodes and their ordered children identical?
- **Canonical equality:** Do both expressions yield the same normal form under *a specified set of safe transformations*?
- **Mathematical equality:** Can we prove that the expressions have equal values on a specified domain?

Two possible policies for the last question:

| Policy | Definition | Example: `(x^2-1)/(x-1)` vs `x+1` |
|---|---|---|
| **Same-domain equality** | Both expressions have the same domain and agree everywhere on it. | Not equal as partial functions on the reals: one is undefined at `x=1`. |
| **Common-domain equality** | They agree wherever **both** are defined. | Equal on `x != 1`; the missing point must be reported. |

**Recommended default:** use **same-domain equality** when calling something unconditionally `Equal`. Support common-domain equality through an explicit option and return the domain qualification. This prevents silent cancellation of singularities.

Additional policies to declare in the evaluation context:

- Number domain: integers, rationals, reals, or complex values.
- Variable assumptions: real, positive, nonzero, integer, etc.
- Whether functions are interpreted as known built-ins (`sin`, `sqrt`, `log`) or opaque uninterpreted functions.
- Whether arithmetic is **exact symbolic mathematics** or machine arithmetic (`double`, overflow-prone `int`). Rules such as reassociation are not generally semantics-preserving for floating-point evaluation or finite-width integer overflow.
- Branch conventions for powers, logarithms, and square roots.

For `Expr<int>`, avoid using `int` evaluation as mathematical justification for division, fractional coefficients, or overflow-sensitive identities. An exact polynomial/rational representation should use safe integer arithmetic with overflow checking or a wider/arbitrary-precision integer type.

## 3. Result model

Do not expose only a boolean `equals(a, b)` for full mathematical equality.

```text
EqualityStatus = Equal | NotEqual | Unknown

EqualityResult:
    status                // one of the three statuses
    policy                // SameDomain or CommonDomain
    assumptions           // mathematical context used
    conditions            // e.g., x != 1; may be empty
    proof_method          // Structural, Canonical, Polynomial, Rational, Rewrite, Counterexample
    evidence              // optional normal forms, trace, or verified counterexample
    diagnostic            // unsupported function, budget exceeded, domain unresolved, etc.
```

Interpret the statuses precisely:

- **Equal:** the selected equality proposition has been established under the stated assumptions and conditions.
- **NotEqual:** the proposition has been disproved by a valid counterexample or by an exact procedure that proves non-equivalence. Under same-domain policy, a proven domain mismatch also suffices.
- **Unknown:** the engine cannot establish either result with the enabled algorithms and available assumptions.

**Important:** `canonical_form(a) != canonical_form(b)` does **not** imply mathematical inequality. It merely means the canonical procedure did not recognize the identity.

## 4. Proposed architecture

```text
                    Equality Query (a, b, context, options)
                                      |
                              Validate assumptions
                                      |
                              Domain analysis
                                      |
                      +---------------+---------------+
                      |                               |
               Structural equality               Fast counterchecks
                      |                               |
               Canonical equality                       |
                      |                               |
               Polynomial normalization                 |
                      |                               |
               Rational normalization                   |
                      |                               |
               Targeted rewrite / identity search      |
                      |                               |
                      +---------------+---------------+
                                      |
                          Equal / NotEqual / Unknown
                          + conditions + explanation
```

Keep the modules conceptually separate:

| Component | Responsibility | May establish `NotEqual`? |
|---|---|---|
| `structurally_equal` | Direct node comparison | No, except as a structural comparison result. |
| Canonicalizer | Flatten/sort AC nodes, normalize signs and identities when valid | No, if forms differ. |
| Polynomial normalizer | Compare exact coefficient maps of polynomials | Yes, for polynomials over a specified infinite domain, or using a verified evaluation counterexample. |
| Rational normalizer | Compare exact reduced rational-function forms and domain restrictions | Yes, provided the policy and domains are accounted for. |
| Rewrite prover | Apply sound rules with guards | Can prove equality; non-proof means `Unknown`. |
| Numerical counterexample finder | Find a point where both are defined and values provably differ | Only if computations/interval bounds certify the mismatch; ordinary floating-point differences are heuristic. |

A rewrite engine must never use its own nontrivial equality prover recursively as an unconditional matcher: this would introduce circular dependencies and nontermination risks. Begin with structural matching and guarded, local algebraic predicates.

## 5. Layer 1 — structural equality

Two trees are structurally equal when their node kinds, literal values, operator/function names, child counts, and corresponding ordered children match. This is already implemented in the library.

```text
FUNCTION StructuralEqual(a, b):
    IF node_kind(a) != node_kind(b): RETURN false
    IF leaf(a) AND leaf(b): RETURN same_literal_or_name(a, b)
    IF operation_or_function_metadata(a) != operation_or_function_metadata(b):
        RETURN false
    IF arity(a) != arity(b): RETURN false
    FOR each corresponding ordered child pair (ac, bc):
        IF NOT StructuralEqual(ac, bc): RETURN false
    RETURN true
```

Example: `x+y` and `y+x` are *not* structurally equal; this should not be called a failure of mathematical equality.

## 6. Layer 2 — canonical equality

Canonicalization gives equivalent expressions **within a chosen equivalence theory** a stable tree shape. It is fast and intentionally incomplete.

### Recommended canonical form for addition/multiplication

- Recursively canonicalize children.
- Flatten nested associative `Add` / `Mul` nodes.
- Sort operands by a stable structural comparator (not human-readable printing).
- Fold exact constants when mathematically valid.
- Normalize subtraction as addition with negation, if desired.
- Normalize negation and neutral elements (`+0`, `*1`) under the declared semantics.
- Optionally collect integer-exponent monomial factors and like terms, but document that this broadens the canonicalization contract.
- Do **not** expand all products: expansion can cause exponential growth.

```text
FUNCTION Canonicalize(node, context):
    IF node is a leaf: RETURN normalized_leaf(node)
    children = [Canonicalize(child, context) for child in node.children]

    IF node is Add OR Mul AND arithmetic_rules_allowed(context):
        children = FlattenSameAssociativeOperator(node.kind, children)
        children = ApplySoundLocalIdentities(node.kind, children, context)
        children = SortByStableStructuralKey(children)
        RETURN BuildCanonicalNode(node.kind, children)

    RETURN RebuildWithCanonicalChildren(node, children)
```

**Parser/AST compatibility:** Your current representation uses binary `lhs`/`rhs` nodes. A canonicalizer can operate on temporary operand lists and rebuild deterministic binary trees; n-ary AST nodes are an optional later optimization, not a prerequisite.

Canonicalization must satisfy:

- **Idempotence:** `C(C(e)) = C(e)` structurally.
- **Determinism:** identical context and expression always yield the same representation.
- **Soundness:** `C(e)` has the same meaning and domain as `e`, unless a policy explicitly permits reporting side conditions.
- **Bounded complexity:** canonicalization should avoid broad expansion and search.

```text
FUNCTION CanonicalEqual(a, b, context):
    ca = Canonicalize(a, context)
    cb = Canonicalize(b, context)
    RETURN StructuralEqual(ca, cb)
```

Use a well-defined total order over node kinds, names, numeric literals, arities, and children; do not rely on hash alone for equality because collisions exist.

## 7. Layer 3 — exact algebraic equality

### 7.1 Polynomial comparison

Represent a polynomial as an exact map:

```text
MonomialKey(exponents: variable -> nonnegative integer) -> ExactCoefficient
```

For example:

```text
2*x^2*y - 3*y + 7
  {x:2, y:1} -> 2
  {y:1}      -> -3
  {}         -> 7
```

```text
FUNCTION TryPolynomialEqual(a, b, context):
    pa = TryToPolynomial(a, context)
    pb = TryToPolynomial(b, context)
    IF either conversion fails: RETURN Unknown
    delta = SubtractCoefficientMaps(pa, pb)
    RemoveZeroCoefficients(delta)
    IF delta is empty: RETURN Equal
    IF context guarantees a suitable infinite variable domain:
        RETURN NotEqual  // distinct formal polynomials differ somewhere
    RETURN Unknown OR prove a domain-valid counterexample
```

A nonzero formal polynomial is not automatically a valid counterexample on an arbitrary constrained domain (e.g., `x` restricted to `{0,1}` or assumptions forcing `x=0`). Respect the assumptions.

### 7.2 Rational-function comparison

For expressions representable as polynomial fractions, compute exact numerator/denominator pairs. Cross-multiply:

\[
\frac{P}{Q} = \frac{R}{S}\quad\Longleftrightarrow\quad PS-RQ=0
\]

This establishes equality **where both denominators are nonzero**, not automatically equality of domains.

```text
FUNCTION TryRationalEqual(a, b, context, domain_policy):
    fa = TryToRationalFunction(a)  // (Pa, Qa), plus ORIGINAL domain guards
    fb = TryToRationalFunction(b)  // (Pb, Qb), plus ORIGINAL domain guards
    IF either fails: RETURN Unknown

    delta = PolySubtract(PolyMultiply(Pa, Qb), PolyMultiply(Pb, Qa))
    identity = IsZeroPolynomial(delta)

    IF identity:
        IF domain_policy == CommonDomain:
            RETURN Equal with guards Domain(a) INTERSECT Domain(b)
        IF ProveSameDomain(Domain(a), Domain(b), context):
            RETURN Equal
        IF ProveDomainDifference(Domain(a), Domain(b), context):
            RETURN NotEqual with domain witness
        RETURN Unknown with explanation "domain equivalence unresolved"

    IF ProveDifferenceOnAllowedCommonDomain(delta, context, guards):
        RETURN NotEqual
    RETURN Unknown
```

Preserve restrictions accumulated *before* cancellation: `(x^2-1)/(x-1)` still excludes `x=1`, even if its normalized value is `x+1`.

## 8. Layer 4 — guarded rewrite proofs

Use selected identities only when their prerequisites are satisfied. Example:

```text
sin(t)^2 + cos(t)^2  ->  1
sqrt(t^2)            ->  abs(t)       // when t is real
log(a*b)             ->  log(a)+log(b) // when a,b>0 for real log
```

Do not blindly apply rules such as `x/x -> 1` without the guard `x != 0`, or `sqrt(x^2) -> x` without `x >= 0`.

Search should be **bounded and directed**. E-graphs/equality saturation are a possible future extension, but are not needed for the first implementation.

```text
FUNCTION TryRewriteProof(a, b, context, budget):
    frontier = PriorityQueue({Canonicalize(a)})
    seen = HashSet()  // hashes + structural collision checks
    target = Canonicalize(b)

    WHILE frontier not empty AND budget remains:
        state = PopLowestCost(frontier)
        IF StructuralEqual(state, target): RETURN Equal with rule trace
        IF state already seen: CONTINUE
        Record state

        FOR each applicable rule at each eligible subtree:
            IF rule.guard is PROVED under context:
                next = Canonicalize(ApplyRule(state, rule))
                IF complexity(next) <= budget.max_size:
                    Push(next, rule trace)

    RETURN Unknown  // exhaustion does not prove inequality
```

To keep proofs auditable, each step should record the rule and proven preconditions. Rules applied in both directions may cause loops; deduplication and budgets are mandatory.

## 9. Counterexamples and numerical checks

Numeric sampling is useful to **suggest** non-equivalence, but floating-point agreement is never a proof of identity, and floating-point disagreement is not automatically a sound proof due to rounding/cancellation.

Prefer exact rational substitutions when expressions support exact evaluation. For transcendental functions, certified interval arithmetic with precision escalation can establish a nonzero difference.

```text
FUNCTION TryCertifiedCounterexample(a, b, context, budget):
    FOR each candidate assignment satisfying assumptions:
        IF either expression undefined at assignment: CONTINUE
        va = TryExactOrCertifiedEvaluate(a, assignment)
        vb = TryExactOrCertifiedEvaluate(b, assignment)
        IF results prove va != vb: RETURN NotEqual with assignment
    RETURN Unknown
```

Use approximate evaluation as **diagnostic evidence**, not a conclusive equality verdict.

## 10. Top-level decision procedure

The engine returns early when it has a valid proof; otherwise it continues to stronger procedures.

```text
FUNCTION CheckEquality(a, b, context, options):
    AssertContextIsConsistentOrReturnUnknown(context)
    domainA = AnalyzeDomain(a, context)
    domainB = AnalyzeDomain(b, context)

    IF StructuralEqual(a, b):
        RETURN Equal(Structural, applicable_domain_policy)

    ca = Canonicalize(a, context)
    cb = Canonicalize(b, context)
    IF StructuralEqual(ca, cb):
        RETURN Equal(Canonical, applicable_domain_policy)

    result = TryPolynomialEqual(a, b, context)
    IF result has a justified decisive answer:
        RETURN FinalizeWithDomains(result, domainA, domainB, options)

    result = TryRationalEqual(a, b, context, options.domain_policy)
    IF result is decisive: RETURN result

    result = TryRewriteProof(a, b, context, options.rewrite_budget)
    IF result proves equality:
        RETURN FinalizeWithDomains(result, domainA, domainB, options)

    result = TryCertifiedCounterexample(a, b, context, options.numeric_budget)
    IF result proves non-equivalence: RETURN result

    RETURN Unknown("No proof or certified counterexample found")
```

**Domain caveat:** Even early structural/canonical successes must respect the selected semantics. Structural equality implies the expressions share the same domain; canonical success requires domain-preserving canonical rules. Polynomial conversion success should preserve or separately check original domain restrictions.

## 11. Integration plan for the existing library

**Phase 1 — Semantics and interface.** Define equality policy, assumption context, exact numeric semantics, tri-state result and proof metadata. Preserve existing `structurally_equal` behavior.

**Phase 2 — Deterministic canonicalization.** Extract operand lists from existing binary `Add`/`Mul` trees, normalize and rebuild in a fixed order. Add idempotence and property-based tests. Do not require a new AST layout initially.

**Phase 3 — Polynomial normal forms.** Reuse ideas from the existing like-term key, but represent monomials and exact coefficients structurally instead of relying on printed strings. Detect expressions outside the polynomial grammar and return `Unknown` at this layer.

**Phase 4 — Rational functions and domain guards.** Support exact fraction conversions and preserve every divisor-nonzero constraint from the original expression. Explicitly test holes introduced by cancellation.

**Phase 5 — Small guarded rewrite registry.** Start with identities that do not complicate domains; add trigonometric and logarithmic rules only after assumption handling exists.

**Phase 6 — Proof traces and performance limits.** Track which method proved a result and enforce limits on nodes, depth, rewrite steps and time. Optimize only after correctness tests pass.

**Phase 7 — Optional advanced features.** AC-aware pattern matching, hash-consing, DAG sharing, e-graphs, expression-cost extraction, and certified interval evaluation.

## 12. Acceptance tests

Unless noted, assume **exact real arithmetic** and unconstrained real variables; the default policy is **SameDomain**. `Equal`, `NotEqual`, and `Unknown` below indicate expected outcomes for a fully implemented applicable layer, not necessarily the first development phase.

| ID | Expression A | Expression B | Expected | Required capability / note |
|---|---|---|---|---|
| EQ-01 | `x+y` | `y+x` | Equal | AC canonicalization |
| EQ-02 | `(x+y)+z` | `x+(z+y)` | Equal | Associativity + commutativity |
| EQ-03 | `x+0` | `x` | Equal | Neutral element |
| EQ-04 | `x*1` | `x` | Equal | Neutral element |
| EQ-05 | `x*x` | `x^2` | Equal | Exact polynomial normalization |
| EQ-06 | `(x+1)^2` | `x^2+2*x+1` | Equal | Polynomial normalization |
| EQ-07 | `(x+y)*(x-y)` | `x^2-y^2` | Equal | Multivariate polynomial normalization |
| EQ-08 | `2*x+3*x` | `5*x` | Equal | Coefficient collection |
| EQ-09 | `x^2+1` | `x^2+2` | NotEqual | Exact polynomial comparison |
| EQ-10 | `x^2` | `x` | NotEqual | Exact polynomial comparison on unrestricted reals |
| EQ-11 | `sin(x)^2+cos(x)^2` | `1` | Equal | Guarded trig identity |
| EQ-12 | `sqrt(x^2)` | `abs(x)` | Equal | Real-domain identity |
| EQ-13 | `sqrt(x^2)` | `x` | NotEqual | Counterexample `x=-1` |
| EQ-14 | `(x^2-1)/(x-1)` | `x+1` | NotEqual | Same-domain policy; hole at `x=1` |
| EQ-15 | `(x^2-1)/(x-1)` | `x+1` | Equal if `x!=1` | Common-domain policy with explicit condition |
| EQ-16 | `x/x` | `1` | NotEqual | Same-domain policy; `x=0` excluded on left |
| EQ-17 | `x/x` | `1` | Equal if `x!=0` | Common-domain policy with explicit condition |
| EQ-19 | `log(x*y)` | `log(x)+log(y)` | NotEqual | Same-domain policy: left defined also when `x<0,y<0` |
| EQ-20 | `log(x*y)` | `log(x)+log(y)` | Equal if `x>0 && y>0` | Context constrains both positive |
| EQ-21 | `exp(log(x))` | `x` | NotEqual | Same-domain policy over unrestricted reals (`x<=0` missing) |
| EQ-22 | `exp(log(x))` | `x` | Equal if `x>0` | Under positive-domain assumption |
| EQ-23 | `f(x+y)` | `f(y+x)` | Equal | Canonical arguments, same opaque function symbol |
| EQ-24 | `f(x)` | `g(x)` | Unknown | Opaque functions; no assumed relationship |
| EQ-25 | `sqrt(x)^2` | `x` | NotEqual | Same-domain policy over all reals |
| EQ-26 | `sqrt(x)^2` | `x` | Equal if `x>=0` | With real-domain assumption |
| EQ-27 | `x*(y+z)` | `x*y+x*z` | Equal | Polynomial normalization; expansion not needed in `C` |
| EQ-28 | `x^0` | `1` | NotEqual or Unknown | Depends on interpretation of `0^0`; state policy explicitly |
| EQ-29 | `x^2+1` | `x^2+1` | Equal | Structural fast path |
| EQ-30 | `sin(x)` | `cos(x)` | NotEqual | Certified counterexample, e.g. `x=0` |

**Correction to an easy-to-miss trap:** For real logarithms, `log(x*y)` is defined when `x*y>0` (both positive **or both negative**), whereas `log(x)+log(y)` is defined only when both are positive. Consequently, the unrestricted same-domain result is **NotEqual**. The conditional identity is valid for positive `x` and `y`.

Add a negative assertion that the engine **must not** report unconditional `Equal` for the logarithm product identity. The authoritative unrestricted same-domain expectation is EQ-19.

### Canonicalizer invariants

Test these independently of full equality:

```text
CAN-01  StructuralEqual(C(C(e)), C(e))                 // idempotence
CAN-02  C(x+y) structurally equals C(y+x)            // commutativity
CAN-03  C((x+y)+z) structurally equals C(x+(y+z))    // associativity
CAN-04  C(f(x+y)) structurally equals C(f(y+x))      // canonicalize children
CAN-05  C(x*(y+z)) need not equal C(x*y+x*z)         // no mandatory expansion
CAN-06  C(e) does not silently enlarge e's domain   // soundness
CAN-07  Repeated C(e) produces the same result      // determinism
CAN-08  No change in meaning under declared numeric semantics
```

### Regression and stress tests

- A large expression with 1,000 permuted additions must produce the same canonical key (within configured limits).
- A deeply nested expression must respect depth limits rather than overflow the call stack.
- Rewrite cycles such as `a+b ↔ b+a` must terminate under the chosen budget.
- Different expressions with colliding hashes must still compare correctly.
- `x/x`, `(x^2-1)/(x-1)`, `sqrt(x)^2`, and logarithm products must preserve domain guards.
- `Real`/`double` arithmetic must not accidentally inherit exact-arithmetic reassociation rules.
- Every successful equality proof should provide a reproducible method or rewrite trace.

## 13. Recommended first milestone

A realistic first milestone is:

1. Define the tri-state equality API, context, and policies.
2. Canonicalize `Add`/`Mul` in exact arithmetic without redesigning `Expr<N>`.
3. Implement exact multivariate polynomial coefficient maps.
4. Expose `CheckEquality`, initially supporting structural/canonical/polynomial results.
5. Return `Unknown` for functions and rational expressions that have not been proved.
6. Pass EQ-01–EQ-10, EQ-23, EQ-27, EQ-29 and all applicable canonicalizer invariants; make unsupported cases return `Unknown` rather than unsound answers.

Only then add rational functions, explicit domain analysis, and the rewrite prover. **A smaller sound engine is substantially more useful than a broad engine that sometimes claims false identities.**
